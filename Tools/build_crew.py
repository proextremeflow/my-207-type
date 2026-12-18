"""The crew at work and the rescue helicopter.

blender -b --factory-startup --python-exit-code 1 -P Tools/build_crew.py -- <folder with the CC0 models> [preview.png]
Writes BuildLocal/City/SM_Zaloga_*.glb, SM_ZalogaZima_*.glb, SM_Smiglowiec*.glb and SM_Nosze.glb. The sailor is a CC0 model by
Quaternius (Docs/SOURCES.md), dressed here in navy working dress with a life vest, for summer and for winter, and
set to work with two-bone limbs. Every mesh keeps one cycle of its motion as a first harmonic, like the walkers of the town.
The helicopter is modelled here after public photographs of naval rescue machines; number and fittings are invented.
Axes: X forward, Y starboard, Z up, metres.
"""
import sys
from math import sin, cos, pi, hypot, radians, sqrt
from pathlib import Path
import bpy, bmesh
from mathutils import Vector, Matrix
sys.path.insert(0, str(Path(__file__).resolve().parent))
from city_mesh import *

ARGS = sys.argv[sys.argv.index('--')+1:]
PACK = Path(ARGS[0])
SUMMER, WINTER, RESCUE = 0, 1, 2                # what a sailor wears

def clear():
    for o in list(bpy.data.objects): bpy.data.objects.remove(o)
    for a in list(bpy.data.actions): bpy.data.actions.remove(a)

# --- sailors --------------------------------------------------------------------------------------
W = lambda p: Vector((p[1], -p[0], p[2]))      # (forward, left, up) to the axes of the pack, which looks along -Y
clear(); bpy.ops.import_scene.gltf(filepath=str(PACK/'casual.glb'))
arm = next(o for o in bpy.data.objects if o.type == 'ARMATURE')
parts = [o for o in bpy.data.objects if o.type == 'MESH' and not o.name.startswith('Icosphere')]
walk = next(a for a in bpy.data.actions if a.name.endswith('|Walk'))
for t in list(arm.animation_data.nla_tracks): t.mute = True
arm.animation_data.action = None
for b in arm.pose.bones: b.matrix_basis = Matrix()
bpy.context.view_layer.update()
AW = arm.matrix_world.copy()
REST = {b.name: AW@b.bone.matrix_local for b in arm.pose.bones}
HEAD = {n: m.translation.copy() for n, m in REST.items()}
ANKLE = {s: HEAD['Foot.'+s]+Vector((0, .0, .085)) for s in 'LR'}

def material_name(o, p): return o.material_slots[p.material_index].material.name if o.material_slots else ''
pick = lambda word: next(o for o in parts if word in o.name)
body, head, legs, feet = (pick(w) for w in ('Body', 'Head', 'Legs', 'Feet'))
for o in (body, legs):                             # close the seams, so that the cloth can be pushed outwards
    bm = bmesh.new(); bm.from_mesh(o.data); bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=2e-4/o.matrix_world.to_scale()[0]); bm.to_mesh(o.data); bm.free()

# --- clothing ------------------------------------------------------------------------------------
# The regulations (Docs/SOURCES.md) give the working dress of ship crews: navy blue blouse, trousers and
# peaked cap, in the cold a black woollen cap. Black winter jacket, brown boots and orange vests as worn today.
NAVY, SEAM, BLACKS, BOOT, SOLE, ORANGE_V, SILVER = '1d2740', '141b2e', '1c1e21', '604327', '1a1512', 'ee5a12', 'c9ced0'
from mathutils.kdtree import KDTree
from mathutils.bvhtree import BVHTree
skin_at = []                                        # rest position and weights of every vertex of the figure
for o in (body, legs, feet):
    names = {g.index: g.name for g in o.vertex_groups}
    for v in o.data.vertices: skin_at.append((o.matrix_world@v.co, {names[g.group]: g.weight for g in v.groups if g.weight > .01}))
near = KDTree(len(skin_at))
for k, (q, _) in enumerate(skin_at): near.insert(q, k)
near.balance()
TRUNK = ('Body', 'Hips', 'Abdomen', 'Torso', 'Chest', 'Neck', 'UpperLeg')

def wear(name, v, f, colour, bones=None, only=None, thick=0):
    """A piece of clothing that moves like the figure under it. bones limits the bones, only names a single one."""
    me = bpy.data.meshes.new(name); me.from_pydata([Vector(p) for p in v], [], f); me.validate()
    o = bpy.data.objects.new(name, me); bpy.context.scene.collection.objects.link(o)
    bm = bmesh.new(); bm.from_mesh(me); bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-5); bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    if thick:
        bmesh.ops.solidify(bm, geom=list(bm.faces), thickness=thick); bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bm.to_mesh(me); bm.free()
    groups = {}
    for q in me.vertices:
        if only: mix_ = {only: 1.}
        else:
            mix_ = {}
            for _co, k, d in near.find_n(q.co, 24 if bones else 6):
                w = {n: x for n, x in skin_at[k][1].items() if not bones or n.startswith(bones)}
                for n, x in w.items(): mix_[n] = mix_.get(n, 0)+x/(d+.01)
                if bones and len(mix_) and d > .12: break
            if not mix_: mix_ = {'Chest': 1.}
        total = sum(mix_.values())
        for n, x in mix_.items():
            if n not in groups: groups[n] = o.vertex_groups.new(name=n)
            groups[n].add([q.index], x/total, 'REPLACE')
    o['paint'] = colour; o.modifiers.new('Arm', 'ARMATURE').object = arm
    return o

def grid(rows, closed=False):
    n = len(rows[0]); f = []
    for j in range(len(rows)-1):
        for i in range(n if closed else n-1): k = (i+1) % n; f.append((j*n+i, j*n+k, (j+1)*n+k, (j+1)*n+i))
    return [p for r in rows for p in r], f

# Half width, front and back of the trunk over height.
TRUNK_AT = [(.74, .185, -.160, .070), (.90, .172, -.165, .066), (1.0, .150, -.178, .056), (1.08, .141, -.176, .050), (1.16, .134, -.168, .036), (1.26, .136, -.168, .040), (1.35, .150, -.174, .050), (1.43, .166, -.166, .060)]
def trunk(z):
    for (z0, *a), (z1, *b) in zip(TRUNK_AT, TRUNK_AT[1:]):
        if z <= z1: t = max(0, (z-z0)/(z1-z0)); return [p+(q-p)*t for p, q in zip(a, b)]
    return TRUNK_AT[-1][1:]
def around(z, off, n=44, e=2.7, folds=0):
    """One ring round the trunk. off is the distance from the body, a number or a function of (sin, cos)."""
    w, y0, y1 = trunk(z); r = []
    for i in range(n):
        a = 2*pi*i/n; s, c = sin(a), cos(a); t = off(s, c) if callable(off) else off
        t += folds*(sin(5*a+z*37)+.6*sin(9*a-z*61))
        k = lambda u: abs(u)**(2/e)*(1 if u > 0 else -1)
        r.append((k(s)*(w+t), (y0+y1)/2-k(c)*((y1-y0)/2+t), z))      # c > 0 is the front
    return r
def barrel(name, zs, off, colour, thick=0, folds=0, part=None):
    rows = [around(z, off(z) if callable(off) else off, folds=folds*(1 if 0 < j < len(zs)-1 else .4)) for j, z in enumerate(zs)]
    v, f = grid(rows, True); return wear(name, v, f, colour, TRUNK, thick=thick)
def slab(name, z0, z1, x0, x1, off, colour, side=1, rows=5, cols=5):
    """A patch on the front (side 1) or back (-1) of the trunk."""
    R = []
    for j in range(rows):
        z = z0+(z1-z0)*j/(rows-1); w, y0, y1 = trunk(z); r = []
        for i in range(cols):
            x = x0+(x1-x0)*i/(cols-1); h = (max(0, 1-(abs(x)/(w+off))**2.7))**(1/2.7)
            r.append((x, (y0+y1)/2-side*h*((y1-y0)/2+off), z))
        R.append(r)
    v, f = grid(R); return wear(name, v, f, colour, TRUNK)
def tube(name, rings, colour, n=16, only=None, bones=None, e=2):
    """Rings given as (centre, half axis A, half axis B)."""
    k = lambda u: abs(u)**(2/e)*(1 if u > 0 else -1)
    v, f = grid([[tuple(Vector(c)+Vector(A)*k(cos(2*pi*i/n))+Vector(B)*k(sin(2*pi*i/n))) for i in range(n)] for c, A, B in rings], True)
    return wear(name, v, f, colour, bones, only)
def brick(name, c, h, colour, **kw):
    v = [(c[0]+a*h[0], c[1]+b*h[1], c[2]+d*h[2]) for a in (-1, 1) for b in (-1, 1) for d in (-1, 1)]
    return wear(name, v, [(0, 1, 3, 2), (4, 6, 7, 5), (0, 4, 5, 1), (2, 3, 7, 6), (0, 2, 6, 4), (1, 5, 7, 3)], colour, **kw)
def padded(o, name, colour, size, keep, cuts=()):
    """The figure's own surface, pushed outwards as cloth. size and keep are functions of the rest position."""
    c = o.copy(); c.data = o.data.copy(); c.name = name; bpy.context.scene.collection.objects.link(c)
    bm = bmesh.new(); bm.from_mesh(c.data); mw = o.matrix_world; k = 1/mw.to_scale()[0]; back = mw.inverted()
    for axis, at in cuts:                            # clean edges instead of whole facets
        no = Vector((axis == 0, 0, axis == 2)); bmesh.ops.bisect_plane(bm, geom=bm.verts[:]+bm.edges[:]+bm.faces[:], dist=1e-6, plane_co=back@(no*at), plane_no=(mw.to_3x3().transposed()@no).normalized())
    bmesh.ops.delete(bm, geom=[f for f in bm.faces if not keep(mw@f.calc_center_median())], context='FACES'); bm.normal_update()
    for v in bm.verts: v.co += v.normal*size(mw@v.co)*k
    bm.to_mesh(c.data); bm.free(); c['paint'] = colour
    return c

def shoulders(name, off, colour, x0, x1, thick, neck=True, front=(0, 1)):
    """Cloth that goes from the chest over the shoulders to the back, with a scooped neckline."""
    tree = shoulder_tree; centre = Vector((0, -.052, 1.27)); rows = []; cols = 17; N = 20; out = []
    for half in (0, 1):                             # 0 chest, 1 back
        R = []
        for i in range(cols):
            x = x0+(x1-x0)*i/(cols-1); scoop = 1 if not neck else smooth(.052, .082, abs(x)); top = radians(([47, 66][half])+([43, 24][half])*scoop)
            r, far = [], .13
            for j in range(N+1):
                a = radians(-6)+(top-radians(-6))*j/N; d = Vector((0, -cos(a) if half == 0 else cos(a), sin(a))); o = centre+Vector((x, 0, 0))
                hit = tree.ray_cast(o, d)[0]; far = (hit-o).length if hit else far; r.append(o+d*(far+off))
            for _ in range(3): r = [r[0]]+[(r[j-1]+r[j]*2+r[j+1])/4 for j in range(1, N)]+[r[N]]
            R.append(r)
        out.append(R)
    v, f = [], []
    for R in out: a, b = grid(R); f += [tuple(q+len(v) for q in t) for t in b]; v += a
    return wear(name, v, f, colour, TRUNK, thick=thick)
def smooth(a, b, x): t = min(1, max(0, (x-a)/(b-a))); return t*t*(3-2*t)
_bm = bmesh.new(); _bm.from_mesh(body.data); _bm.transform(body.matrix_world); shoulder_tree = BVHTree.FromBMesh(_bm); _bm.free()

_bm = bmesh.new(); _bm.from_mesh(legs.data); _bm.transform(legs.matrix_world); leg_tree = BVHTree.FromBMesh(_bm); _bm.free()
def leg_side(s, z): return leg_tree.ray_cast(Vector((s*.5, -.055, z)), Vector((-s, 0, 0)))[0].x+s*.008

top = max((head.matrix_world@v.co).z for v in head.data.vertices)
zc = top-.135; hy = HEAD['Head'].y-.005
def dome(name, rows, colour, n=28):
    """Rings of a hat: (height, half width, front, back)."""
    v, f = grid([[(w*cos(2*pi*i/n), (a+b)/2+(b-a)/2*sin(2*pi*i/n), z+tilt*sin(2*pi*i/n)) for i in range(n)] for z, w, a, b, tilt in rows], True)
    f.append(tuple(range(len(v)-n, len(v)))); return wear(name, v, f, colour, only='Head')

def outfit(kind):
    cold, rescue = kind == WINTER, kind == RESCUE
    cloth, shirt = ('d9480f', 'd9480f') if rescue else (NAVY, BLACKS if cold else NAVY)
    boots = BLACKS if rescue else BOOT
    P = [head, feet]
    arm_pad = .030 if cold else .013
    fold = lambda p, k: k*(.0035*sin(p.x*95+p.y*40)+.0025*sin(p.x*61-p.z*70))
    P.append(padded(body, 'Sleeves', shirt, lambda p: arm_pad*(1-.35*smooth(.46, .57, abs(p.x)))+fold(p, 1.3 if cold else 1) if abs(p.x) > .18 else arm_pad*smooth(.06, .18, abs(p.x)), lambda p: abs(p.x) < .572 and p.z > 1.27, [(0, .572), (0, -.572), (2, 1.27)]))
    P.append(padded(body, 'Hands', None, lambda p: .001, lambda p: abs(p.x) >= .56, [(0, .56), (0, -.56)]))
    P.append(padded(legs, 'Trousers', cloth, lambda p: .011+.0035*sin(p.z*63+p.y*35)*smooth(.95, .8, p.z)+.012*smooth(.42, .30, p.z), lambda p: p.z > .29, [(2, .29)]))
    hem = .80 if cold else .845
    P.append(barrel('Blouse', [hem, hem+.015]+[hem+.05+(1.37-hem-.05)*j/12 for j in range(13)], lambda z: ((.048 if z > hem+.04 else .038) if cold else (.021 if z > hem+.01 else .018))-(.034 if cold else .017)*smooth(1.27, 1.37, z), shirt, folds=.0035 if not cold else .005))
    for s in (-1, 1):                                # cuffs, trouser legs over the boots, boot shafts, pockets
        w = .055 if cold else .046; P.append(tube('Cuff', [((s*x, -.080, 1.437), (0, w*k, 0), (0, 0, w*k*.95)) for x, k in ((.535, .9), (.54, 1.06), (.578, 1.04), (.580, .8))], SEAM if not cold else '0c0d0f', only='LowerArm.'+'RL'[s > 0]))
        side = 'RL'[s > 0]
        P.append(tube('Blousing', [((s*.121, -.062, z), (r, 0, 0), (0, r*1.05, 0)) for z, r in ((.232, .058), (.238, .071), (.262, .081), (.30, .083), (.34, .077), (.37, .066))], cloth, only='LowerLeg.'+side))
        P.append(tube('Shaft', [((s*.121, y, z), (r, 0, 0), (0, r*1.12, 0)) for z, r, y in ((.10, .058, -.066), (.14, .056, -.062), (.20, .057, -.058), (.262, .061, -.058), (.268, .052, -.058))], boots, only='LowerLeg.'+side))
        for j in range(5): P.append(brick('Lace', (s*.121, -.134+.004*j, .115+.026*j), (.030, .006, .004), SOLE, only='LowerLeg.'+side if j > 1 else 'Foot.'+side))
        if not rescue:
            x = leg_side(s, .665)
            P.append(brick('Cargo', (x+s*.010, -.055, .665), (.012, .062, .075), cloth, only='UpperLeg.'+side)); P.append(brick('Flap', (x+s*.013, -.055, .728), (.0125, .065, .022), SEAM, only='UpperLeg.'+side))
    if not rescue:                                   # collar, belt line, front edge, shoulder marks
        r = .012 if cold else 0; hi = 1.585 if cold else 1.545
        P.append(tube('Collar', [((0, -.045+.010*k, z-.0), (w+r, 0, 0), (0, d+r, -.018)) for z, w, d, k in ((1.470, .098, .092, 0), (1.505, .080, .078, 0), (hi, .079, .076, .5), (hi+.003, .073, .070, .5), (1.50, .070, .068, 0))], shirt if cold else SEAM, n=24, bones=('Neck', 'Chest')))
        P.append(slab('Placket', hem+.005, 1.40, -.012, .012, .054 if cold else .026, SEAM if not cold else '0a0b0c', rows=14, cols=2))
        for s in (-1, 1): P.append(slab('Pocket', .865 if cold else .88, .955, s*.05, s*.125, .057 if cold else .028, SEAM if not cold else '0c0d0f', rows=4))
    # The life vest: foam panels round the chest and over the shoulders, reflective bands, webbing and a buckle.
    base = .050 if cold else .022
    if not rescue:
        full = lambda z: (lambda s, c: base+.018+.020*max(0, c)**.6+.010*max(0, -c)**.6-.013*smooth(.06, 0, min(z-1.0, 1.335-z+.012)))
        P.append(barrel('Vest', [1.000, 1.006, 1.03, 1.06, 1.10, 1.14, 1.18, 1.22, 1.26, 1.29, 1.31], full, ORANGE_V, thick=.028))
        P.append(shoulders('VestTop', base+.040, ORANGE_V, -.106, .106, .036))
        for z in (1.055, 1.205): P.append(barrel('Band', [z-.020, z+.020], lambda q: (lambda s, c: full(z)(s, c)+.0035), SILVER))
        P.append(barrel('Webbing', [1.118, 1.146], lambda q: (lambda s, c: full(1.13)(s, c)+.004), BLACKS))
        P.append(slab('Zip', 1.006, 1.33, -.008, .008, base+.0445, '20160f', rows=10, cols=2)); P.append(slab('Buckle', 1.108, 1.156, -.034, .034, base+.052, '2b2e31', rows=3, cols=4))
        for s in (-1, 1): P.append(slab('Seam', 1.015, 1.30, s*.066-.0025, s*.066+.0025, base+.0405, 'a53c0a', rows=10, cols=2))
    else:
        P.append(shoulders('Harness', base+.004, BLACKS, .058, .098, .008, neck=False)); P.append(shoulders('Harness', base+.004, BLACKS, -.098, -.058, .008, neck=False))
        P.append(barrel('Webbing', [1.20, 1.25], base+.006, BLACKS)); P.append(barrel('Webbing', [.93, .98], base+.010, BLACKS))
    # Cropped hair under the hat, instead of the long hair of the pack.
    n = 24; c = (0, -.012, 1.732); rows = []
    for j in range(9):
        a = radians(-62+152*j/8); rows.append([(c[0]+.1035*cos(a)*cos(2*pi*i/n), c[1]+.118*cos(a)*sin(2*pi*i/n), c[2]+.108*sin(a)) for i in range(n)])
    v, f = grid(rows, True); f.append(tuple(range(n))[::-1]); P.append(wear('Crop', v, f, '2c211a', only='Head'))
    if rescue: P.append(dome('Helmet', [(zc-.022, .146, hy-.195, hy+.168, 0), (zc-.012, .130, hy-.154, hy+.152, 0)]+[(zc-.012+.155*sin(a), .128*cos(a), hy-.152*cos(a), hy+.152*cos(a), 0) for a in (j/7*pi/2*.97 for j in range(1, 8))], 'eceeea'))
    elif cold:                                       # black woollen cap with a turned-up edge
        P.append(dome('Wool', [(1.716, .112, -.160, .122, -.030), (1.714, .121, -.171, .131, -.030), (1.722, .125, -.175, .135, -.030), (1.772, .124, -.172, .133, -.026), (1.777, .117, -.164, .126, -.024), (1.815, .111, -.150, .118, -.014), (1.846, .092, -.122, .098, -.006), (1.868, .060, -.080, .064, 0), (1.876, .022, -.035, .022, 0)], '131416'))
    else:                                            # navy peaked cap with a metal eagle
        P.append(dome('Cap', [(1.738, .112, -.164, .120, -.012), (1.736, .117, -.170, .126, -.012), (1.766, .118, -.170, .128, -.010), (1.806, .116, -.163, .124, -.002), (1.842, .104, -.140, .108, .0), (1.866, .076, -.100, .078, 0), (1.878, .038, -.052, .034, 0), (1.881, .010, -.018, .000, 0)], NAVY))
        R = []
        for k in range(6):                           # the peak
            t = k/5; r = []
            for i in range(13):
                a = radians(-66+132*i/12); reach = t*.082*cos(a)**.8
                r.append((sin(a)*(.112+.012*t), -.024-cos(a)*.143-reach, 1.7585-.017*t-.024*(sin(a)**2)*(.3+.7*t)))
            R.append(r)
        v, f = grid(R); P.append(wear('Peak', v, f, SEAM, only='Head', thick=.005))
        P.append(tube('Eagle', [((0, -.168, 1.797), (.0125, 0, 0), (0, 0, .015)), ((0, -.1745, 1.797), (.0125, 0, 0), (0, 0, .015)), ((0, -.1755, 1.797), (.002, 0, 0), (0, 0, .002))], 'd5d8da', n=10, only='Head'))
    for o in P[2:]:
        for m in o.modifiers:
            if m.type == 'ARMATURE': m.object = arm
    return P

def glasses():
    """Binoculars, held by the head."""
    v, f = [], []
    for s in (-1, 1):
        for y, r in ((-.075, .019), (-.13, .021), (-.135, .03), (-.205, .031)):
            v += [(s*.034+r*cos(2*pi*i/10), hy-.055+y, zc-.055+r*sin(2*pi*i/10)) for i in range(10)]
        b = len(v)-40
        for j in range(3): f += [(b+j*10+i, b+j*10+(i+1) % 10, b+j*10+10+(i+1) % 10, b+j*10+10+i) for i in range(10)]
        f.append(tuple(b+30+i for i in range(10)))
    me = bpy.data.meshes.new('Glass'); me.from_pydata(v, [], f); o = bpy.data.objects.new('Glass', me); bpy.context.scene.collection.objects.link(o)
    o.vertex_groups.new(name='Head').add(list(range(len(v))), 1, 'REPLACE'); o.modifiers.new('Arm', 'ARMATURE').object = arm; o['paint'] = '14171a'
    return o

def put(name, m):
    arm.pose.bones[name].matrix = AW.inverted()@m; bpy.context.view_layer.update()
def now(name): return AW@arm.pose.bones[name].matrix
def follow(name, rest_point): return now(name)@REST[name].inverted()@rest_point
def spin(name, q):
    h = now(name).translation; put(name, Matrix.Translation(h)@q.to_matrix().to_4x4()@Matrix.Translation(-h)@now(name))
def limb(upper, lower, tip, target, pole):
    s = now(upper).translation; a = (HEAD[lower]-HEAD[upper]).length; b = (tip-HEAD[lower]).length
    d = target-s; L = min(d.length, (a+b)*.998); w = d.normalized(); x = (a*a-b*b+L*L)/(2*L)
    side = (pole-w*pole.dot(w)).normalized(); joint = s+w*x+side*sqrt(max(0, a*a-x*x)); end = s+w*L
    spin(upper, (follow(upper, HEAD[lower])-s).rotation_difference(joint-s))
    h = now(lower).translation; spin(lower, (follow(lower, tip)-h).rotation_difference(end-h))
    return end

def pose(hips=(0, 0, 0), lean=0, twist=0, nod=0, look=0, L=(.03, .27, .82), R=(.03, -.27, .82), foot_l=(.02, .13, 0), foot_r=(-.02, -.13, 0), heel_l=0, heel_r=0, elbow=(-.5, .5, -.7), grip=45):
    for b in arm.pose.bones: b.matrix_basis = Matrix()
    bpy.context.view_layer.update()
    m = now('Body'); put('Body', Matrix.Translation(W(hips))@m)
    X, Z = Vector((1, 0, 0)), Vector((0, 0, 1))
    from mathutils import Quaternion as Q
    for b, part in (('Abdomen', .4), ('Torso', .35), ('Chest', .25)):
        spin(b, Q(Z, radians(twist*part))@Q(X, radians(lean*part)))
    spin('Head', Q(Z, radians(look))@Q(X, radians(nod-lean*.8)))
    for s, sign, hand, foot, heel in (('L', 1, L, foot_l, heel_l), ('R', -1, R, foot_r, heel_r)):
        limb('UpperArm.'+s, 'LowerArm.'+s, HEAD['Wrist.'+s], W(hand), W((elbow[0], sign*elbow[1], elbow[2])))
        reach = now('Wrist.'+s).translation-now('LowerArm.'+s).translation          # the hand continues the forearm
        spin('Wrist.'+s, (follow('Wrist.'+s, HEAD['Middle2.'+s])-now('Wrist.'+s).translation).rotation_difference(reach))
        for finger in ('Index', 'Middle', 'Ring', 'Pinky'):
            for j in (1, 2, 3):
                name = f'{finger}{j}.{s}'
                if name in arm.pose.bones:
                    p = arm.pose.bones[name]; axis = (REST[name].to_3x3().inverted()@Vector((0, sign, 0))).normalized(); p.matrix_basis = Matrix.Rotation(radians(grip), 4, axis)
        bpy.context.view_layer.update()
        ankle = W(foot)+Vector((0, 0, .085))+Vector((0, -.0, .16*sin(radians(heel))))
        end = limb('UpperLeg.'+s, 'LowerLeg.'+s, ANKLE[s], ankle, W((1, sign*.12, .1)))
        put('Foot.'+s, Matrix.Translation(end)@Matrix.Rotation(radians(heel), 4, 'X')@Matrix.Translation(-ANKLE[s])@REST['Foot.'+s])

mix = lambda a, b, t: tuple(p+(q-p)*t for p, q in zip(a, b))
def wave(i): return .5-.5*cos(2*pi*i/12)
def p_stand(t): pose(lean=1.5*t, look=8*t-4, L=(.05, .33, .85), R=(.05, -.33, .85))
def p_throw(t):
    pose(hips=(-.10+.26*t, 0, -.07), lean=-12+34*t, twist=-48+78*t, nod=-12, R=mix((-.50, -.42, 1.28), (.66, -.16, 1.72), t), L=mix((.42, .16, 1.30), (.02, .42, 1.02), t),
         foot_l=(.34, .12, 0), foot_r=(-.30, -.16, 0), heel_r=32*t, grip=40)
def p_haul(t):
    pose(hips=(-.16, 0, -.13), lean=-13+5*t, nod=6, L=mix((.22, .07, 1.06), (.60, .05, 1.16), t), R=mix((.60, -.05, 1.16), (.22, -.07, 1.06), t),
         foot_l=(.30, .15, 0), foot_r=(-.34, -.16, 0), heel_r=8, elbow=(-.6, .7, -.4), grip=75)
def p_kneel(t):
    pose(hips=(.0, 0, -.44), lean=30+9*t, nod=14, L=mix((.50, .20, .62), (.60, .10, .48), t), R=mix((.50, -.20, .62), (.60, -.10, .48), t),
         foot_l=(.34, .14, 0), foot_r=(-.36, -.12, .03), heel_r=62, grip=60)
def p_watch(t): pose(lean=-2, twist=-26+52*t, look=-14+28*t, L=(.215, .105, 1.60), R=(.215, -.105, 1.60), elbow=(-.1, .75, -.8), grip=60)
def p_signal(t): pose(lean=-4, nod=-18, L=mix((.12, .34, 1.98), (.10, .62, 1.72), t), R=mix((.12, -.34, 1.98), (.10, -.62, 1.72), t), elbow=(0, 1, .1), grip=10)
def p_carry(t): pose(hips=(0, 0, -.05), lean=9+2*t, nod=-4, L=(.16, .29, .70), R=(.16, -.29, .70), foot_l=(.16, .14, 0), foot_r=(-.14, -.14, 0), grip=80)
def p_hang(t): pose(lean=-8, nod=-10, L=(.20, .06, 1.62+.02*t), R=(.22, -.05, 1.46), foot_l=(.10+.08*t, .09, -.05), foot_r=(-.12-.08*t, -.09, -.02), heel_l=28, heel_r=34, elbow=(.2, .8, -.6), grip=80)
def p_catch(t): pose(hips=(.0, 0, -.10), lean=8, nod=-14, L=mix((.40, .26, 1.30), (.34, .24, 1.66), t), R=mix((.40, -.26, 1.30), (.34, -.24, 1.66), t), foot_l=(.22, .15, 0), foot_r=(-.20, -.16, 0), grip=20)

def tone(o, p, gloves, boots):
    if o.get('paint'): return rgb(o['paint'])
    n = material_name(o, p)
    if o is feet: return rgb(SOLE if (o.matrix_world@p.center).z < .022 else boots)
    if o.name.startswith('Hands') and gloves: return rgb('17181a')
    if 'Eye' in n: return rgb('241c18')
    return rgb('bb8565' if 'Darker' in n else 'c99676')

def sailor(name, move, dress, extra=(), gloves=False, boots=None):
    use = dress+list(extra); N = 12; frames = []
    for i in range(N):
        if callable(move): move(wave(i)); frame = None
        else:
            arm.animation_data.action = move
            if getattr(move, 'slots', None): arm.animation_data.action_slot = move.slots[0]
            a, b = move.frame_range; at = a+(b-a)*i/N; bpy.context.scene.frame_set(int(at), subframe=at % 1)
        dg = bpy.context.evaluated_depsgraph_get(); snap = []
        for o in use:
            e = o.evaluated_get(dg); me = e.to_mesh(); snap += [e.matrix_world@q.co for q in me.vertices]; e.to_mesh_clear()
        frames.append(snap)
    arm.animation_data.action = None
    faces, cols, base = [], [], 0
    for o in use:
        for p in o.data.polygons:
            if o is head and ('Hair' in material_name(o, p)): continue
            faces.append([base+i for i in p.vertices]); cols.append(tone(o, p, gloves, boots or BOOT))
        base += len(o.data.vertices)
    T = lambda q: (-q.y, q.x, q.z)
    mean = [sum((f[i] for f in frames), Vector())/N for i in range(base)]
    C = [sum((frames[j][i]*cos(2*pi*j/N) for j in range(N)), Vector())*2/N for i in range(base)]
    S = [sum((frames[j][i]*sin(2*pi*j/N) for j in range(N)), Vector())*2/N for i in range(base)]
    mesh = bpy.data.meshes.new(name); mesh.from_pydata([T(p) for p in mean], [], faces); mesh.validate(verbose=False)
    sets = [mesh.uv_layers.new(name='U%d' % i) for i in range(4)]
    paint = mesh.color_attributes.new('Col', 'FLOAT_COLOR', 'CORNER'); mesh.color_attributes.active_color = paint
    for p in mesh.polygons:
        p.use_smooth = True
        for l in p.loop_indices:
            q = mesh.loops[l].vertex_index; c, s = T(C[q]), T(S[q])
            for layer, uv in zip(sets, ((c[0], c[1]), (c[2], s[0]), (s[1], s[2]), (0, 0))): layer.data[l].uv = (uv[0], 1-uv[1])
            paint.data[l].color = (*cols[p.index], 1)
    obj = bpy.data.objects.new(name, mesh); bpy.context.scene.collection.objects.link(obj)
    bpy.ops.object.select_all(action='DESELECT'); obj.select_set(True); bpy.context.view_layer.objects.active = obj
    bm = bmesh.new(); bm.from_mesh(mesh); bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=2e-4); bm.to_mesh(mesh); bm.free()
    mat = bpy.data.materials.get('People') or bpy.data.materials.new('People'); mesh = obj.data; mesh.materials.clear(); mesh.materials.append(mat)
    bpy.ops.export_scene.gltf(filepath=str(OUT/(name+'.glb')), export_format='GLB', use_selection=True, export_yup=True, export_vertex_color='ACTIVE', export_all_vertex_colors=False, export_tangents=False)
    hands = {s: tuple(round(t, 2) for t in T(sum((f for f in [now('Wrist.'+s).translation]), Vector()))) for s in 'LR'}
    print('CREW', name, len(mesh.polygons), 'faces', hands); return obj

done = []; WORK = ('Rzut', 'Ciagnie', 'Kleka', 'Niesie', 'Lapie')       # jobs done in gloves
JOBS = (('Stoi', p_stand), ('Idzie', walk), ('Rzut', p_throw), ('Ciagnie', p_haul), ('Kleka', p_kneel), ('Lornetka', p_watch), ('Sygnal', p_signal), ('Niesie', p_carry), ('Lapie', p_catch))
for kind, prefix in ((SUMMER, 'SM_Zaloga_'), (WINTER, 'SM_ZalogaZima_')):
    dress = outfit(kind)
    for name, move in JOBS:
        extra = [glasses()] if name == 'Lornetka' else []
        done.append(sailor(prefix+name, move, dress, extra, gloves=kind == WINTER or name in WORK))
        for o in extra: bpy.data.objects.remove(o)
done.append(sailor('SM_Zaloga_Lina', p_hang, outfit(RESCUE), gloves=True, boots=BLACKS))

if len(ARGS) > 1:                                  # contact sheet to judge the poses
    for o in bpy.data.objects: o.hide_render = o not in done
    for i, o in enumerate(done): o.location = (0, (i % 10)*1.2, (1-i//10)*2.3); o.rotation_euler = (0, 0, radians(35))
    s = bpy.context.scene; s.render.engine = 'BLENDER_WORKBENCH'; s.display.shading.color_type = 'VERTEX'; s.display.shading.light = 'STUDIO'
    cam = bpy.data.objects.new('c', bpy.data.cameras.new('c')); s.collection.objects.link(cam); s.camera = cam
    cam.data.type = 'ORTHO'; cam.data.ortho_scale = 12.2; cam.location = (20, 5.4, 2.1); cam.rotation_euler = (radians(90), 0, radians(90))
    s.render.resolution_x, s.render.resolution_y = 2000, 800; s.render.filepath = ARGS[1]; bpy.ops.render.render(write_still=True)
clear()

# --- helicopter -----------------------------------------------------------------------------------
GREY, DARKER, ORANGE, BLACK = '80898e', '4a5156', 'f0531c', '15181a'
def fuselage():
    m = Mesh('SM_Smiglowiec')
    # x, bottom, top, half width, squareness
    S = [(4.62, 1.04, 1.16, .05, 2), (4.45, .86, 1.36, .30, 2.1), (4.1, .72, 1.58, .52, 2.3), (3.6, .60, 1.86, .70, 2.6), (3.0, .55, 2.30, .82, 2.9), (2.4, .54, 2.62, .89, 3.2), (1.6, .54, 2.74, .91, 3.6), (-1.4, .54, 2.74, .91, 3.6),
         (-2.2, .62, 2.72, .88, 3.2), (-2.9, .95, 2.66, .70, 2.6), (-3.6, 1.30, 2.60, .50, 2.2), (-4.4, 1.56, 2.54, .38, 2), (-6.4, 1.80, 2.46, .27, 2), (-8.4, 1.98, 2.40, .17, 2), (-8.9, 2.06, 2.34, .08, 2)]
    def at(x):
        for a, b in zip(S, S[1:]):
            if b[0] <= x <= a[0]:
                t = (a[0]-x)/(a[0]-b[0]); t = t*t*(3-2*t) if a[0] < 3.2 else t
                return [p+(q-p)*t for p, q in zip(a, b)]
        return S[-1]
    xs = [4.62, 4.55, 4.45, 4.3]+[4.1-.1*i for i in range(131)]
    xs = [x for x in xs if x >= -8.9]; n = 48
    def loop(x):
        _, lo, hi, w, e = at(x); q = []
        for i in range(n):
            a = 2*pi*i/n; c, s = cos(a), sin(a)
            q.append((x, w*abs(c)**(2/e)*(1 if c > 0 else -1), (lo+hi)/2+(hi-lo)/2*abs(s)**(2/e)*(1 if s > 0 else -1)))
        return q
    L = [loop(x) for x in xs]
    for j in range(len(L)-1):
        A, B = L[j], L[j+1]; x = (xs[j]+xs[j+1])/2; _, lo, hi, w, _e = at(x)
        for i in range(n):
            k = (i+1) % n; q = [A[i], A[k], B[k], B[i]]; y, z = sum(p[1] for p in q)/4, sum(p[2] for p in q)/4
            col, style = GREY, GLOSS
            side = abs(y) > .62*w
            if x > 2.95 and z < 1.28+.16*(4.6-x): col = ORANGE
            if -7.9 < x < -6.1: col = ORANGE
            if 2.55 < x < 3.95 and z > 1.42+.10*(3.95-x) and not (abs(y) < .05 or side and 3.02 < x < 3.12): col, style = BLACK, GLASS
            if 3.35 < x < 4.05 and .80 < z < 1.2 and side: col, style = BLACK, GLASS
            if 1.75 < x < 2.45 and 1.42 < z < 2.32 and side: col, style = BLACK, GLASS
            for a in (-1.5, -.1, .95):
                if a < x < a+.62 and 1.62 < z < 2.22 and side: col, style = BLACK, GLASS
            mid = (0, y, z-(lo+hi)/2)
            if hypot(*[A[i][t]-A[k][t] for t in range(3)]) < 1e-6: q = q[1:]
            m.face(q, (.3 if x > 2.4 else 0, *mid[1:]) if x < 4.4 else (1, *mid[1:]), col, style, smooth=True)
    for x, r in ((4.62, 1),): m.face(L[0], (1, 0, 0), ORANGE, GLOSS)
    for s in (-1, 1):                              # frame of the sliding door, text, chequerboard
        y = s*.925
        for a, b in (((-1.62, .78), (1.5, .78)), ((1.5, .78), (1.5, 2.42)), ((1.5, 2.42), (-1.62, 2.42)), ((-1.62, 2.42), (-1.62, .78))): m.beam((a[0], y, a[1]), (b[0], y, b[1]), .014, ORANGE, 4)
        m.beam((-3.0, s*.86, 2.46), (1.5, s*.93, 2.46), .02, DARKER, 4)
        word(m, 'RATOWNICTWO', (-.1, y, 1.12), .25, s, ORANGE); word(m, '0207', (-5.2, s*.36, 2.16), .40, s, BLACK)
        for i in range(2):
            for j in range(2): yy = s*(.66-.055*i-.05); m.face([(-3.0-.2*i, s*(.70-.10*i), 1.9+.2*j), (-3.2-.2*i, s*(.60-.10*i), 1.9+.2*j), (-3.2-.2*i, s*(.60-.10*i), 2.1+.2*j), (-3.0-.2*i, s*(.70-.10*i), 2.1+.2*j)], (0, s, 0), 'f2f2f0' if (i+j) % 2 else 'c8202c', GLOSS)
        m.beam((-.4, s*1.0, .62), (-.4+1.1, s*1.0, .62), .13, '1f3b78', 10); m.beam((2.0, s*.9, .58), (3.0, s*.86, .60), .12, '1f3b78', 10)     # emergency floats
        # main gear, engine intake, exhaust, tail plane
        m.beam((-1.2, s*.8, .75), (-2.0, s*1.52, .42), .06, GREY, 8); m.beam((-2.4, s*.75, 1.1), (-2.0, s*1.52, .42), .045, GREY, 8)
        wheel(m, (-2.0, s*1.62, .33), .33, .2); m.beam((2.25, s*.40, 3.12), (2.62, s*.40, 3.12), .27, ORANGE, 18, .20); ball(m, (2.6, s*.40, 3.12), .21, ORANGE)
        m.beam((-1.2, s*.62, 3.15), (-1.75, s*.98, 3.2), .17, DARKER, 12)
        m.face([(-7.2, s*.1, 2.1), (-7.2, s*1.6, 2.1), (-7.75, s*1.6, 2.1), (-7.95, s*.1, 2.1)], (0, 0, 1), GREY, GLOSS); m.face([(-7.2, s*.1, 2.06), (-7.2, s*1.6, 2.08), (-7.75, s*1.6, 2.08), (-7.95, s*.1, 2.06)], (0, 0, -1), GREY, GLOSS)
    # engine deck
    P = [(2.35, 2.62, 2.8, .5), (2.2, 2.6, 3.36, .70), (1.0, 2.6, 3.52, .74), (-1.0, 2.6, 3.50, .70), (-2.2, 2.6, 3.2, .52), (-3.4, 2.5, 2.72, .2)]
    m.rings([[(x, w*abs(cos(2*pi*i/24))**.6*(1 if cos(2*pi*i/24) > 0 else -1), (a+b)/2+(b-a)/2*abs(sin(2*pi*i/24))**.6*(1 if sin(2*pi*i/24) > 0 else -1)) for i in range(24)] for x, a, b, w in P], GREY, GLOSS)
    m.tower(0, 0, [(3.4, .34), (3.8, .16), (3.96, .16)], DARKER, 16); m.tower(0, 0, [(3.9, .42), (3.98, .5), (4.12, .46), (4.18, .2)], DARKER, 20)
    # fin with the tail rotor on the starboard side
    for s in (-1, 1): m.face([(-7.7, s*.09, 2.35), (-8.9, s*.06, 2.1), (-10.0, s*.04, 3.95), (-9.45, s*.05, 4.0)], (0, s, 0), GREY, GLOSS)
    for a, b in (((-7.7, 2.35), (-9.45, 4.0)), ((-9.45, 4.0), (-10.0, 3.95)), ((-10.0, 3.95), (-8.9, 2.1))): m.face([(a[0], -.07, a[1]), (a[0], .07, a[1]), (b[0], .05, b[1]), (b[0], -.05, b[1])], (a[1]-b[1], 0, b[0]-a[0]) if a[0] > b[0] else (-1, 0, -.4), DARKER)
    m.beam((-9.5, 0, 3.7), (-9.5, .32, 3.7), .09, DARKER, 10)
    # nose wheel, hoist boom on the starboard side, searchlight, aerials
    m.beam((3.2, 0, .8), (3.2, 0, .3), .05, GREY, 8)
    for s in (-1, 1): wheel(m, (3.2, s*.14, .24), .24, .12)
    m.beam((.9, .7, 2.82), (.9, 1.45, 2.88), .07, DARKER, 10); m.box((.9, 1.42, 2.82), (.42, .3, .3), DARKER, 0, GLOSS)
    m.beam((4.0, 0, .72), (4.1, 0, .52), .14, BLACK, 12); m.beam((-4.6, 0, 2.5), (-4.75, 0, 3.0), .015, BLACK, 4); m.beam((-3.6, 0, 1.3), (-3.75, 0, .95), .015, BLACK, 4)
    for x, y, z, c in ((-10.0, 0, 4.0, 'ffffff'), (-.3, -.95, .5, 'ff2211'), (-.3, .95, .5, '22ff66')): m.box((x, y, z), (.09, .09, .09), c, 0, LAMP)
    m.save()

def wheel(m, at, r, w):
    m.beam((at[0], at[1]-w/2, at[2]), (at[0], at[1]+w/2, at[2]), r, BLACK, 20); m.beam((at[0], at[1]-w/2-.01, at[2]), (at[0], at[1]+w/2+.01, at[2]), r*.5, ORANGE, 14)
def ball(m, at, r, col):
    m.rings([[(at[0]+r*sin(a), at[1]+r*cos(a)*cos(2*pi*i/14), at[2]+r*cos(a)*sin(2*pi*i/14)) for i in range(14)] for a in (0, .4, .8, 1.2, 1.5)], col, GLOSS)
def word(m, words, at, size, s, col):
    curve = bpy.data.curves.new('t', 'FONT'); curve.body, curve.size, curve.align_x, curve.align_y, curve.resolution_u = words, size, 'CENTER', 'CENTER', 2
    o = bpy.data.objects.new('t', curve); bpy.context.scene.collection.objects.link(o); bpy.context.view_layer.update()
    me = bpy.data.meshes.new_from_object(o.evaluated_get(bpy.context.evaluated_depsgraph_get()))
    for p in me.polygons: m.face([(at[0]+s*me.vertices[i].co.x, at[1]+s*.012, at[2]+me.vertices[i].co.y) for i in p.vertices], (0, s, 0), col, GLOSS)
    bpy.data.objects.remove(o); bpy.data.meshes.remove(me)

def rotor(name, blades, r, chord, hub, droop, axis):
    m = Mesh(name)
    for b in range(blades):
        a = 2*pi*b/blades+.3; c, s = cos(a), sin(a); P = lambda u, v, z: (u*c-v*s, u*s+v*c, z)
        F = (lambda p: p) if axis == 'z' else (lambda p: (p[0], p[2], p[1]))
        n = 10
        for i in range(n):
            u0, u1 = hub+(r-hub)*i/n, hub+(r-hub)*(i+1)/n; z0, z1 = [droop*(.6*sin(pi*.5*u/r)-.9*(u/r)**2) for u in (u0, u1)]
            col = ORANGE if i == n-1 else '2b2f32'
            for z, o in ((.02, 1), (-.02, -1)): m.face([F(P(u0, -chord/2, z0+z)), F(P(u1, -chord/2, z1+z)), F(P(u1, chord/2, z1+z*.3)), F(P(u0, chord/2, z0+z*.3))], F((0, 0, o)), col, PLAIN)
        m.beam(F(P(0, 0, 0)), F(P(hub, 0, 0)), .05*r/4, DARKER, 6)
    m.save()

def litter():
    """Basket stretcher with the patient under a blanket."""
    m = Mesh('SM_Nosze')
    for s in (-1, 1): m.beam((-1.05, s*.28, .08), (1.05, s*.28, .08), .022, 'e8641a', 8); m.beam((-.95, s*.28, -.04), (.95, s*.28, -.04), .016, 'e8641a', 8)
    for x in (-1.05, 1.05): m.beam((x, -.28, .08), (x, .28, .08), .022, 'e8641a', 8)
    m.box((0, 0, -.03), (1.95, .5, .03), 'd8571a')
    m.rings([[(x, w*cos(pi*i/12), .0+h*sin(pi*i/12)) for i in range(13)] for x, w, h in ((-.92, .14, .2), (-.6, .17, .17), (-.1, .2, .2), (.35, .23, .22), (.5, .2, .18))], '8d949c', PLAIN)
    ball(m, (.66, 0, .12), .1, 'c99676'); m.box((.72, 0, .04), (.34, .36, .07), 'e9eae4')
    for x in (-.5, .05, .4): m.box((x, 0, .21), (.05, .34, .012), 'c8202c')
    m.save()
fuselage(); rotor('SM_SmiglowiecWirnik', 4, 7.85, .44, .7, .45, 'z'); rotor('SM_SmiglowiecOgon', 3, 1.45, .2, .2, 0, 'y'); litter()
print('CREW ready')
