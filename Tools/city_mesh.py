"""Small mesh kit for the harbour scenery. Runs inside Blender 5.3.

Coordinates are the game's own: X north or forward, Y east or starboard, Z up, metres.
The glTF axes of the ship pipeline (Y to port) are applied once, in save().
One material, M_City, serves every mesh. A vertex carries its paint in COLOR_0, pattern coordinates in
UV0 and (pattern number, random seed) in UV1. city() in Tools/baltic_materials.py draws the patterns.
"""
from math import sin, cos, pi, hypot, sqrt, floor
from pathlib import Path
import bpy
from mathutils import Vector
from mathutils.geometry import tessellate_polygon

OUT = Path(__file__).resolve().parents[1]/'BuildLocal'/'City'
PLAIN, HOUSE, PANEL, MODERN, BRICK, TILE, SHEET, CONCRETE, ASPHALT, PAVERS, GLASS, CABIN, LAMP, ROCK, GLOSS, GRASS, SAND, BRICKHOUSE, SHED, TINT = range(20)

METRES = (BRICK, TILE, SHEET, CONCRETE, ASPHALT, PAVERS, ROCK, GRASS, SAND)

def plain(c):
    """Screen colour to linear light, as glTF wants it. Unreal encodes it again into eight bits."""
    return tuple(t/12.92 if t <= .04045 else ((t+.055)/1.055)**2.4 for t in c[:3])

def rgb(h):
    return tuple(int(h[i:i+2], 16)/255 for i in (0, 2, 4))

class Mesh:
    def __init__(self, name, origin=(0, 0, 0)):
        self.name, self.o = name, origin
        self.v, self.f, self.c, self.uv, self.uv1, self.smooth = [], [], [], [], [], []

    def face(self, pts, out, col, style=PLAIN, uv=None, seed=0., smooth=False, normals=None):
        """One flat polygon. `out` is any vector on its visible side, so the caller need not care about winding."""
        if isinstance(col, str): col = rgb(col)
        n = [0., 0., 0.]
        for i in range(len(pts)):
            a, b = pts[i-1], pts[i]
            n[0] += (a[1]-b[1])*(a[2]+b[2]); n[1] += (a[2]-b[2])*(a[0]+b[0]); n[2] += (a[0]-b[0])*(a[1]+b[1])
        pts = list(pts)
        if uv is None: uv = self.flat(pts, n)
        uv = list(uv)
        if style in METRES:       # Nanite keeps 14 bits of a coordinate: stay near zero, in steps of every texture period
            du, dv = (floor(min(t[i] for t in uv)/24)*24 for i in (0, 1)); uv = [(a-du, b-dv) for a, b in uv]
        if n[0]*out[0]+n[1]*out[1]+n[2]*out[2] < 0: pts.reverse(); uv.reverse()
        # Y changes sign on export, which mirrors the mesh: reverse again.
        pts.reverse(); uv.reverse()
        k = len(self.v)
        self.v += [(p[0]-self.o[0], -(p[1]-self.o[1]), p[2]-self.o[2]) for p in pts]
        self.f.append(tuple(range(k, k+len(pts))))
        self.c.append(col); self.uv.append(uv); self.uv1.append((style, seed)); self.smooth.append(smooth)

    @staticmethod
    def flat(pts, n):
        a = [abs(t) for t in n]
        if a[2] >= max(a[0], a[1]): return [(p[0], p[1]) for p in pts]
        return [(p[1], p[2]) for p in pts] if a[0] > a[1] else [(p[0], p[2]) for p in pts]

    def box(self, at, size, col, yaw=0., style=PLAIN, seed=0., skip='', top=None, frame=None):
        """Box centred on `at`. yaw in radians, clockwise seen from above like the game's headings."""
        c, s = cos(yaw), sin(yaw)
        def P(x, y, z):
            if frame: return frame(at[0]+x*c-y*s, at[1]+x*s+y*c, at[2]+z)
            return (at[0]+x*c-y*s, at[1]+x*s+y*c, at[2]+z)
        x, y, z = size[0]/2, size[1]/2, size[2]/2
        mid = P(0, 0, 0)
        for name, q in (('+x', ((x, -y, -z), (x, y, -z), (x, y, z), (x, -y, z))), ('-x', ((-x, -y, -z), (-x, y, -z), (-x, y, z), (-x, -y, z))),
                        ('+y', ((-x, y, -z), (x, y, -z), (x, y, z), (-x, y, z))), ('-y', ((-x, -y, -z), (x, -y, -z), (x, -y, z), (-x, -y, z))),
                        ('+z', ((-x, -y, z), (x, -y, z), (x, y, z), (-x, y, z))), ('-z', ((-x, -y, -z), (x, -y, -z), (x, y, -z), (-x, y, -z)))):
            if name in skip: continue
            w = [P(*t) for t in q]
            m = [sum(t[i] for t in w)/4-mid[i] for i in range(3)]
            h = z*2
            uv = [(t[0] if name[1] == 'y' else t[1], t[2]+z) for t in q] if name[1] != 'z' else [(t[0], t[1]) for t in q]
            self.face(w, m, top if name == '+z' and top else col, style if name[1] != 'z' or style not in (HOUSE, PANEL, MODERN, CABIN) else PLAIN, uv, seed)

    def rings(self, loops, col, style=PLAIN, caps=(True, True), smooth=True, seed=0., sides=None):
        """Skin between closed loops of equal length. Axis order decides the sides: normals point away from the loop centres."""
        n = len(loops[0])
        for j in range(len(loops)-1):
            A, B = loops[j], loops[j+1]
            ca = [sum(p[i] for p in A)/n for i in range(3)]; cb = [sum(p[i] for p in B)/n for i in range(3)]
            run = 0.
            color = sides[j] if sides else col
            for i in range(n):
                k = (i+1) % n
                step = max(hypot(A[k][0]-A[i][0], A[k][1]-A[i][1], A[k][2]-A[i][2]), hypot(B[k][0]-B[i][0], B[k][1]-B[i][1], B[k][2]-B[i][2]))
                q = [A[i], A[k], B[k], B[i]]
                mid = [sum(p[t] for p in q)/4-(ca[t]+cb[t])/2 for t in range(3)]
                ha, hb = 0., hypot(cb[0]-ca[0], cb[1]-ca[1], cb[2]-ca[2])
                if abs(cb[2]-ca[2]) > .7*hb: ha, hb = ca[2], cb[2]
                uv = [(run, ha), (run+step, ha), (run+step, hb), (run, hb)]
                run += step
                if hypot(*[A[i][t]-A[k][t] for t in range(3)]) < 1e-5: q, uv = q[1:], uv[1:]
                elif hypot(*[B[i][t]-B[k][t] for t in range(3)]) < 1e-5: q, uv = q[:3], uv[:3]
                self.face(q, mid, color, style, uv, seed, smooth)
        for end, loop, other in ((0, loops[0], loops[1]), (1, loops[-1], loops[-2])):
            if caps[end]:
                d = [sum(p[t] for p in loop)/n-sum(p[t] for p in other)/n for t in range(3)]
                self.face(loop, d, (sides[0 if end == 0 else -1] if sides else col), style if style not in (HOUSE, CABIN) else PLAIN, None, seed)

    def tower(self, x, y, levels, col, n=20, style=PLAIN, seed=0., caps=(False, True), colors=None, turn=0., smooth=True):
        """Solid of revolution: levels are (z, radius)."""
        self.rings([[(x+r*cos(2*pi*i/n+turn), y+r*sin(2*pi*i/n+turn), z) for i in range(n)] for z, r in levels], col, style, caps, smooth, seed, colors)

    def beam(self, a, b, r, col, n=6, r2=None, style=PLAIN):
        a, b = Vector(a), Vector(b)
        if (b-a).length < 1e-5: return
        u = (b-a).orthogonal().normalized(); w = (b-a).normalized().cross(u)
        self.rings([[tuple(p+rad*(cos(2*pi*i/n+pi/n)*u+sin(2*pi*i/n+pi/n)*w)) for i in range(n)] for p, rad in ((a, r), (b, r if r2 is None else r2))], col, style, smooth=n > 5)

    def slab(self, poly, z, col, style=PLAIN, seed=0., up=1):
        """Horizontal polygon of any shape."""
        pts = [Vector((p[0], p[1], 0)) for p in poly]
        for t in tessellate_polygon([pts]):
            self.face([(poly[i][0], poly[i][1], z) for i in t], (0, 0, up), col, style, None, seed)

    def prism(self, poly, z0, z1, col, style=PLAIN, seed=0., top=None, top_style=PLAIN):
        sign = 1 if area(poly) > 0 else -1
        for i in range(len(poly)):
            a, b = poly[i-1], poly[i]
            L = hypot(b[0]-a[0], b[1]-a[1])
            if L < .02: continue
            out = (sign*(b[1]-a[1]), -sign*(b[0]-a[0]), 0)
            self.face([(*a, z0), (*b, z0), (*b, z1), (*a, z1)], out, col, style, [(0, z0), (L, z0), (L, z1), (0, z1)], seed)
        if top: self.slab(poly, z1, top, top_style, seed)

    def save(self, folder=OUT):
        folder.mkdir(parents=True, exist_ok=True)
        mesh = bpy.data.meshes.new(self.name)
        mesh.from_pydata(self.v, [], self.f)
        loops = len(mesh.loops)
        flat = [t for uv in self.uv for p in uv for t in (p[0], 1-p[1])]
        mesh.uv_layers.new(name='UVMap').data.foreach_set('uv', flat)
        flat = [t for uv, s in zip(self.uv, self.uv1) for _ in uv for t in (s[0], 1-s[1])]
        mesh.uv_layers.new(name='Kind').data.foreach_set('uv', flat)
        paint = mesh.color_attributes.new('Col', 'FLOAT_COLOR', 'CORNER')
        paint.data.foreach_set('color', [t for uv, c in zip(self.uv, self.c) for _ in uv for t in (*plain(c), 1.)])
        mesh.color_attributes.active_color = paint
        mesh.polygons.foreach_set('use_smooth', self.smooth)
        if any(self.smooth):      # weld smooth neighbours only; flat faces keep their own corners
            import bmesh
            bm = bmesh.new(); bm.from_mesh(mesh)
            vs = {v for f in bm.faces if f.smooth for v in f.verts}
            bmesh.ops.remove_doubles(bm, verts=list(vs), dist=1e-4)
            for e in bm.edges:
                if len(e.link_faces) == 2 and e.calc_face_angle(0) > .9: e.smooth = False
            bm.to_mesh(mesh); bm.free()
        mat = bpy.data.materials.get('City') or bpy.data.materials.new('City')
        mesh.materials.append(mat)
        obj = bpy.data.objects.new(self.name, mesh)
        bpy.context.scene.collection.objects.link(obj)
        bpy.ops.object.select_all(action='DESELECT')
        obj.select_set(True)
        bpy.context.view_layer.objects.active = obj
        bpy.ops.export_scene.gltf(filepath=str(folder/(self.name+'.glb')), export_format='GLB', use_selection=True, export_yup=True,
                                  export_vertex_color='ACTIVE', export_all_vertex_colors=False, export_materials='EXPORT', export_tangents=False)
        print('CITY', self.name, sum(len(f)-2 for f in self.f), 'triangles', flush=True)
        return obj

def area(p):
    return sum(p[i-1][0]*p[i][1]-p[i][0]*p[i-1][1] for i in range(len(p)))/2

def inside(x, y, p):
    hit = False
    for i in range(len(p)):
        a, b = p[i-1], p[i]
        if (a[1] > y) != (b[1] > y) and x < (b[0]-a[0])*(y-a[1])/(b[1]-a[1])+a[0]: hit = not hit
    return hit

def inset(poly, d):
    """Mitred inner offset. Returns None when the shape is too narrow for it."""
    sign, n, out = (1 if area(poly) > 0 else -1), len(poly), []
    for i in range(n):
        a, b, c = poly[i-1], poly[i], poly[(i+1) % n]
        u = (b[0]-a[0], b[1]-a[1]); v = (c[0]-b[0], c[1]-b[1])
        lu, lv = hypot(*u), hypot(*v)
        if lu < .05 or lv < .05: return None
        nu, nv = (-sign*u[1]/lu, sign*u[0]/lu), (-sign*v[1]/lv, sign*v[0]/lv)
        k = 1+nu[0]*nv[0]+nu[1]*nv[1]
        if k < .25: return None
        out.append((b[0]+d*(nu[0]+nv[0])/k, b[1]+d*(nu[1]+nv[1])/k))
    for i in range(n):
        a, b, p, q = poly[i-1], poly[i], out[i-1], out[i]
        if (b[0]-a[0])*(q[0]-p[0])+(b[1]-a[1])*(q[1]-p[1]) <= 0: return None
    return out if sign*area(out) > 1 else None

def tidy(poly, gap=.35):
    """Drop repeated and collinear corners."""
    p = [tuple(q) for q in poly]
    again = True
    while again and len(p) > 3:
        again = False
        for i in range(len(p)):
            a, b, c = p[i-1], p[i], p[(i+1) % len(p)]
            d = hypot(c[0]-a[0], c[1]-a[1])
            off = abs((c[0]-a[0])*(b[1]-a[1])-(c[1]-a[1])*(b[0]-a[0]))/d if d > 1e-6 else 0
            if hypot(b[0]-a[0], b[1]-a[1]) < gap or off < .12: del p[i]; again = True; break
    return p

def rect(poly):
    """Smallest rectangle around the polygon: centre, long axis, half length, half width, fill factor."""
    best = None
    for i in range(len(poly)):
        a, b = poly[i-1], poly[i]
        L = hypot(b[0]-a[0], b[1]-a[1])
        if L < .5: continue
        u = ((b[0]-a[0])/L, (b[1]-a[1])/L)
        s = [p[0]*u[0]+p[1]*u[1] for p in poly]; t = [-p[0]*u[1]+p[1]*u[0] for p in poly]
        w, h = max(s)-min(s), max(t)-min(t)
        if best is None or w*h < best[0]: best = (w*h, u, (max(s)+min(s))/2, (max(t)+min(t))/2, w/2, h/2)
    A, u, s, t, w, h = best
    c = (s*u[0]-t*u[1], s*u[1]+t*u[0])
    if h > w: u, w, h = (-u[1], u[0]), h, w
    return c, u, w, h, abs(area(poly))/max(A, 1e-6)
