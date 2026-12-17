"""Export tagged objects in the open .blend to one compact, engine-independent mesh."""
from collections import defaultdict
from pathlib import Path
import bpy, bmesh, struct
from mathutils import Vector
ROOT=Path(__file__).resolve().parents[1]
batches=defaultdict(bytearray)
deps=bpy.context.evaluated_depsgraph_get()
for obj in bpy.context.scene.objects:
    if obj.type != 'MESH' or not obj.get('Export207'): continue
    e=obj.evaluated_get(deps)
    mesh=e.to_mesh()
    bm=bmesh.new()
    bm.from_mesh(mesh)
    bm.transform(e.matrix_world)
    bmesh.ops.triangulate(bm,faces=list(bm.faces))
    for f in bm.faces:
        rgb=mesh.materials[f.material_index].diffuse_color[:3]
        key=bytes(round(min(1,max(0,c))**(1/2.2)*255) for c in rgb)
        triplet=[tuple(round(v*1000) for v in node.co) for node in f.verts]
        a,b,c=map(Vector,triplet)
        if (b-a).cross(c-a).length_squared<.1: continue
        batches[key].extend(struct.pack('<9h',*(k for p in triplet for k in p)))
    bm.free()
    e.to_mesh_clear()
count=sum(len(t)//18 for t in batches.values())
assert 1000<count<150000
with (ROOT/'Content'/'Data'/'Gardno.ship').open('wb') as out:
    out.write(struct.pack('<4sI',b'P207',len(batches)))
    for rgb,tris in sorted(batches.items()):
        out.write(struct.pack('<3sxI',rgb,len(tris)//18))
        out.write(tris)
print('Baked',count,'triangles in',len(batches),'materials')
