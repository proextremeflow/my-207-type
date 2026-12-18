"""Original broadleaf and pine trees for the riverside. Blender 5.3, no external assets.

blender -b --factory-startup --python-exit-code 1 -P Tools/make_trees.py
Writes BuildLocal/ShipHD/SM_Tree*.glb. Trees are 1 m tall units scaled per instance: the
height is 10 m here. Leaves are cards cut from T_Leaves (left half broadleaf, right half pine).
"""
from math import sin, cos, pi, radians
from pathlib import Path
import random
import bpy
from mathutils import Vector, Quaternion

OUT = Path(__file__).resolve().parents[1]/'BuildLocal'/'ShipHD'
OUT.mkdir(parents=True, exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
MATS = {}
for name in ('bark', 'leaf'):
    MATS[name] = bpy.data.materials.new(name)

class Tree:
    def __init__(self, seed):
        self.rng = random.Random(seed)
        self.v, self.f, self.uv, self.slot, self.n = [], [], [], [], []

    def limb(self, points, radii, n=7):
        base, u = len(self.v), None
        for i, (p, r) in enumerate(zip(points, radii)):
            t = (points[min(i+1, len(points)-1)]-points[max(i-1, 0)]).normalized()
            u = t.orthogonal().normalized() if u is None else (u-t*u.dot(t)).normalized()
            w = t.cross(u)
            for k in range(n):
                d = cos(2*pi*k/n)*u+sin(2*pi*k/n)*w
                self.v.append(p+d*r)
                self.n.append(d)
        for i in range(len(points)-1):
            for k in range(n):
                a, b = base+i*n+k, base+i*n+(k+1) % n
                self.f.append((a, b, b+n, a+n))
                self.uv.append([(k/n, i), ((k+1)/n, i), ((k+1)/n, i+1), (k/n, i+1)])
                self.slot.append(0)

    def card(self, at, up, size, pine, centre):
        """Two crossed quads. Normals point away from the crown for soft, even shading."""
        up = up.normalized()
        side = up.orthogonal().normalized()
        side.rotate(Quaternion(up, self.rng.uniform(0, 2*pi)))
        u0, u1 = (.51, .99) if pine else (.01, .49)
        for turn in (0, 1):
            s = side if not turn else up.cross(side)
            base = len(self.v)
            quad = [at-s*size*.5, at+s*size*.5, at+s*size*.5+up*size, at-s*size*.5+up*size]
            for p in quad:
                self.v.append(p)
                self.n.append(((p-centre).normalized()+Vector((0, 0, .45))).normalized())
            self.f.append((base, base+1, base+2, base+3))
            self.uv.append([(u0, .02), (u1, .02), (u1, .98), (u0, .98)])
            self.slot.append(1)

    def bend(self, start, direction, length, steps, wander, lift):
        pts, d = [start], direction.normalized()
        for _ in range(steps):
            d = (d+Vector((self.rng.uniform(-1, 1), self.rng.uniform(-1, 1), self.rng.uniform(-.6, 1)))*wander+Vector((0, 0, lift))).normalized()
            pts.append(pts[-1]+d*length/steps)
        return pts

    def broadleaf(self, width, first):
        rng = self.rng
        trunk = self.bend(Vector((0, 0, -.2)), Vector((0, 0, 1)), 7.6, 9, .07, .05)
        self.limb(trunk, [.24*(1-.83*i/9)+.03 for i in range(10)], 10)
        centre = Vector((0, 0, 6.2))
        for i in range(19):
            t = first+(1-first)*i/18
            p = trunk[min(8, int(t*9))].lerp(trunk[min(9, int(t*9)+1)], t*9 % 1)
            a = i*2.4+rng.uniform(-.3, .3)
            reach = width*(.5+.7*sin(pi*min(1, (t-first)/(1-first)*.82+.14)))
            limb = self.bend(p, Vector((cos(a), sin(a), rng.uniform(.25, .75))), reach, 5, .16, .07)
            self.limb(limb, [.085*(1-.8*k/5)*(1.2-t*.6) for k in range(6)], 6)
            for q in range(5):
                at = limb[1+q].copy()
                for _ in range(3):
                    d = Vector((cos(a), sin(a), .5))+Vector((rng.uniform(-1, 1), rng.uniform(-1, 1), rng.uniform(-.35, 1)))
                    self.card(at+Vector([rng.uniform(-.35, .35) for _ in range(3)]), d, rng.uniform(1.15, 1.85), False, centre)
        for _ in range(14):
            self.card(trunk[-1]+Vector((rng.uniform(-.8, .8), rng.uniform(-.8, .8), rng.uniform(-.9, .6))),
                      Vector((rng.uniform(-1, 1), rng.uniform(-1, 1), 1.1)), rng.uniform(1.2, 1.8), False, centre)

    def pine(self, width, first):
        """Scots pine of the Baltic coast: bare trunk and an irregular upper crown."""
        rng = self.rng
        trunk = self.bend(Vector((0, 0, -.2)), Vector((0, 0, 1)), 10.0, 10, .045, .05)
        self.limb(trunk, [.2*(1-.8*i/10)+.02 for i in range(11)], 10)
        for i in range(30):
            t = first+(1-first)*i/29
            p = trunk[min(9, int(t*10))].lerp(trunk[min(10, int(t*10)+1)], t*10 % 1)
            a = i*2.4+rng.uniform(-.4, .4)
            reach = width*(1.15-.95*(t-first)/(1-first))*rng.uniform(.65, 1.1)
            limb = self.bend(p, Vector((cos(a), sin(a), rng.uniform(-.05, .35))), reach, 4, .13, .05)
            self.limb(limb, [.045*(1-.75*k/4) for k in range(5)], 5)
            centre = p-Vector((0, 0, .8))
            for q in range(1, 5):
                for _ in range(3):
                    d = Vector((cos(a), sin(a), .55))+Vector((rng.uniform(-.9, .9), rng.uniform(-.9, .9), rng.uniform(-.2, .7)))
                    self.card(limb[q], d, rng.uniform(.8, 1.25), True, centre)
        for _ in range(8): self.card(trunk[-1]-Vector((0, 0, .4)), Vector((rng.uniform(-.5, .5), rng.uniform(-.5, .5), 1)), 1.05, True, trunk[-3])

    def export(self, name):
        mesh = bpy.data.meshes.new(name)
        mesh.from_pydata(self.v, [], self.f)
        layer = mesh.uv_layers.new(name='UVMap')
        for poly, uv, slot in zip(mesh.polygons, self.uv, self.slot):
            poly.use_smooth, poly.material_index = True, slot
            for loop, value in zip(poly.loop_indices, uv): layer.data[loop].uv = value
        for m in ('bark', 'leaf'): mesh.materials.append(MATS[m])
        mesh.normals_split_custom_set_from_vertices([n.normalized() for n in self.n])
        obj = bpy.data.objects.new(name, mesh)
        bpy.context.scene.collection.objects.link(obj)
        bpy.ops.object.select_all(action='DESELECT')
        obj.select_set(True)
        bpy.context.view_layer.objects.active = obj
        bpy.ops.export_scene.gltf(filepath=str(OUT/(name+'.glb')), export_format='GLB', use_selection=True, export_yup=True)
        print('TREE', name, len(self.f), 'faces')

for index, (kind, seed, width, first) in enumerate((('broadleaf', 3, 2.5, .24), ('broadleaf', 8, 3.0, .3), ('broadleaf', 21, 2.0, .18),
                                                    ('pine', 5, 2.3, .5), ('pine', 13, 1.9, .42))):
    tree = Tree(seed)
    getattr(tree, kind)(width, first)
    tree.export(f'SM_Tree{index}')
