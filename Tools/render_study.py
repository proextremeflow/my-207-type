"""Non-destructive render of the currently loaded .blend for the README."""
from pathlib import Path
from mathutils import Vector
import bpy, math
root=Path(__file__).resolve().parents[1]
s=bpy.context.scene
s.render.engine='CYCLES'
s.cycles.samples=32
s.cycles.max_bounces=4
s.cycles.use_denoising=False
s.render.resolution_x=1480
s.render.resolution_y=820
s.render.resolution_percentage=100
s.render.image_settings.file_format='JPEG'
s.render.image_settings.quality=90
s.render.filepath=str(root/'Docs'/'Gardno.jpg')
s.world=bpy.data.worlds.new('Baltic')
s.world.use_nodes=True
nodes=s.world.node_tree.nodes
sky=nodes.new('ShaderNodeTexSky')
sky.sky_type='NISHITA'
sky.sun_rotation=math.radians(186)
sky.sun_elevation=math.radians(26)
sky.air_density=1.38
sky.dust_density=2.3
sky.sun_size=math.radians(3.1)
bg=nodes.get('Background')
bg.inputs['Strength'].default_value=.40
s.world.node_tree.links.new(sky.outputs[0],bg.inputs['Color'])
s.view_settings.exposure=-2.35
bpy.ops.object.camera_add(location=(43,-61,22.1))
cam=bpy.context.object
cam.data.lens=62
cam.data.clip_end=4000
cam.rotation_euler=(Vector((1.0,0,6.35))-cam.location).to_track_quat('-Z','Y').to_euler()
s.camera=cam
bpy.ops.mesh.primitive_plane_add(size=4000,location=(0,0,.03))
water=bpy.data.materials.new('Akwen')
water.use_nodes=True
p=water.node_tree.nodes.get('Principled BSDF')
p.inputs['Base Color'].default_value=(.006,.046,.078,1)
p.inputs['Roughness'].default_value=.20
p.inputs['Metallic'].default_value=.47
n=water.node_tree.nodes
link=water.node_tree.links.new
tc=n.new('ShaderNodeTexCoord')
mapping=n.new('ShaderNodeMapping')
mapping.inputs['Scale'].default_value=(.88,2.4,1.)
link(tc.outputs['Object'],mapping.inputs['Vector'])
noise=n.new('ShaderNodeTexNoise')
noise.inputs['Scale'].default_value=1.7
noise.inputs['Detail'].default_value=4.
noise.inputs['Roughness'].default_value=.57
link(mapping.outputs['Vector'],noise.inputs['Vector'])
bump=n.new('ShaderNodeBump')
bump.inputs['Distance'].default_value=.052
bump.inputs['Strength'].default_value=.47
link(noise.outputs['Fac'],bump.inputs['Height'])
link(bump.outputs[0],p.inputs['Normal'])
bpy.context.object.data.materials.append(water)
bpy.ops.render.render(write_still=True)
