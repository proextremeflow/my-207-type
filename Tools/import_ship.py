"""Import the generated textures and meshes (BuildLocal) into /Game/Baltic. UE PythonScript commandlet.

Order: build_ship_hd.py, make_textures.py, make_trees.py, pack_city_textures.py, build_city.py, build_harbour.py (Blender), this file, baltic_materials.py (UE).
BALTIC_ONLY=SM_Hull,T_Foam limits the run to the named assets; SM_City_* takes every block of the town.
"""
import os
from pathlib import Path
import unreal as u

ROOT = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))/'BuildLocal'
assets = u.EditorAssetLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
only = set(filter(None, os.environ.get('BALTIC_ONLY', '').split(',')))
TEX, MESH, CITY, STAGING = '/Game/Baltic/Tex', '/Game/Baltic/Mesh', '/Game/Baltic/City', '/Game/BalticImport'+os.environ.get('BALTIC_PART', '')
wanted = lambda name: not only or name in only or any(p.endswith('*') and name.startswith(p[:-1]) for p in only)

def bring(path, folder):
    task = u.AssetImportTask()
    task.filename, task.destination_path = str(path), folder
    task.automated = task.replace_existing = True
    task.save = False
    tools.import_asset_tasks([task])

for png in sorted((ROOT/'Textures').glob('T_*.png')):
    if not wanted(png.stem): continue
    bring(png, TEX)
    tex = assets.load_asset(f'{TEX}/{png.stem}')
    colour = png.stem == 'T_Leaves'
    tex.set_editor_property('srgb', False)
    # Data channels stay independent: no block format that mixes them in the slope and normal maps.
    tex.set_editor_property('compression_settings', u.TextureCompressionSettings.TC_DEFAULT if colour else u.TextureCompressionSettings.TC_BC7)
    tex.set_editor_property('lod_group', u.TextureGroup.TEXTUREGROUP_WORLD)
    if colour: tex.set_editor_property('address_x', u.TextureAddress.TA_CLAMP)
    assert assets.save_loaded_asset(tex, False)
    u.log('BALTIC texture '+png.stem)

for glb in sorted((ROOT/'ShipHD').glob('SM_*.glb'))+sorted((ROOT/'City').glob('SM_*.glb')):
    town = glb.parent.name == 'City'
    person = glb.stem.startswith(('SM_Czlowiek', 'SM_Zaloga'))
    if not wanted(glb.stem): continue
    bring(glb, STAGING)
    found = [assets.load_asset(a) for a in assets.list_assets(STAGING, True)]
    meshes = [m for m in found if isinstance(m, u.StaticMesh)]
    assert len(meshes) == 1, (glb.stem, [str(m) for m in found])
    source = meshes[0]
    slots = [str(s.get_editor_property('material_slot_name')) for s in source.get_editor_property('static_materials')]
    target = f'{CITY if town else MESH}/{glb.stem}'
    if assets.does_asset_exist(target): assert assets.delete_asset(target)
    assert assets.rename_loaded_asset(source, target)
    mesh = assets.load_asset(target)
    plain = u.load_asset('/Game/Baltic/M_People' if person else '/Game/Baltic/M_City' if town else '/Engine/EngineMaterials/DefaultMaterial') or u.load_asset('/Engine/EngineMaterials/DefaultMaterial')
    for i in range(len(slots)): mesh.set_material(i, plain)
    if town:                    # long facades and streets need more than half floats
        u.load_module('StaticMeshEditor')      # a commandlet does not start it by itself
        editor = u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
        build = editor.get_lod_build_settings(mesh, 0)
        build.use_full_precision_u_vs = True
        build.generate_lightmap_u_vs = False
        editor.set_lod_build_settings(mesh, 0, build)
    nanite = mesh.get_editor_property('nanite_settings')
    nanite.enabled = not glb.stem.startswith(('SM_Screen', 'SM_Flag')) and not person
    # Without Nanite (older cards) the fallback mesh must keep the shape of small fittings.
    nanite.fallback_target = u.NaniteFallbackTarget.RELATIVE_ERROR
    nanite.fallback_relative_error = .12
    if glb.stem.startswith('SM_Tree'): nanite.shape_preservation = u.NaniteShapePreservation.PRESERVE_AREA
    mesh.set_editor_property('nanite_settings', nanite)        # also rebuilds the mesh
    assert assets.save_loaded_asset(mesh, False)
    box = mesh.get_bounding_box()
    u.log(f'BALTIC mesh {glb.stem} slots {slots} min {box.min.x:.0f},{box.min.y:.0f},{box.min.z:.0f} max {box.max.x:.0f},{box.max.y:.0f},{box.max.z:.0f}')
    assets.delete_directory(STAGING)
u.log('BALTIC import finished')
