"""High-detail 207P for Unreal (Nanite). Blender 5.3, no external assets.

blender -b --factory-startup --python-exit-code 1 -P Tools/build_ship_hd.py

The underwater body and the propulsion come from Tools/build_ship.py, the light model of the browser
version. The deck outline here and the outfit in Tools/ship_207p.py follow photographs of the class.
This file skins a smooth hull, rounds every edge, adds the bridge interior and splits the moving parts. Axes: X forward, Y port, Z up, metres.
Results: Art/Gardno207P_HD.blend and BuildLocal/ShipHD/*.glb (imported by Tools/import_ship.py).
"""
from collections import defaultdict
from math import sin, cos, pi, radians, hypot, atan2
from pathlib import Path
import bpy, bmesh
from mathutils import Vector, Matrix

ROOT = Path(__file__).resolve().parents[1]
SOURCE = (ROOT/'Tools'/'build_ship.py').read_text(encoding='utf-8')
A, B, C = '# Visible outline at deck level', "section='02 Napęd", '# One object per editable group'
assert all(SOURCE.count(mark) == 1 for mark in (A, B, C)), 'build_ship.py changed, check the cut marks'

# Every emitted solid is one island: (section, material, vertices, faces, smooth angle, bevel).
islands = []
solving = True
g = {'__file__': str(ROOT/'Tools'/'build_ship.py'), '__name__': 'base'}
exec(compile(SOURCE[:SOURCE.index(A)], 'build_ship.py', 'exec'), g)

def emit(mat, verts, faces, bevel=.014):
    islands.append([g['section'], mat, [tuple(v) for v in verts], [tuple(f) for f in faces], bevel])
    if solving: g['parts'][(g['section'], mat)] = [list(verts), list(faces)]      # volume() reads it back

def sides(r):
    return 8 if r < .02 else 12 if r < .05 else 18 if r < .1 else 28 if r < .3 else 56

def tube(m, a, b, r, n=10, r2=None):
    a, b = Vector(a), Vector(b)
    if (b-a).length < 1e-6: return
    n = sides(max(r, r2 or 0))
    axis = (b-a).normalized()
    u = axis.orthogonal().normalized()
    v = axis.cross(u)
    loft(m, [[p+rad*(cos(2*pi*i/n)*u+sin(2*pi*i/n)*v) for i in range(n)]
             for p, rad in [(a, r), (b, r if r2 is None else r2)]])

def loft(mat, rings, bevel=.014):
    n = len(rings[0])
    faces = [list(range(n-1, -1, -1))]
    for j in range(len(rings)-1):
        for i in range(n):
            a, b = j*n+i, j*n+(i+1) % n
            faces.append((a, b, b+n, a+n))
    faces.append(list(range((len(rings)-1)*n, len(rings)*n)))
    emit(mat, [p for r in rings for p in r], faces, bevel)

def sweep(m, pts, r, n, closed=False):
    """One continuous pipe with a frame carried along the path."""
    rings, u = [], None
    count = len(pts)
    for i, p in enumerate(pts):
        before = pts[i-1] if i or closed else p
        after = pts[(i+1) % count] if i < count-1 or closed else p
        t = (after-before).normalized()
        u = t.orthogonal().normalized() if u is None else (u-t*u.dot(t)).normalized()
        v = t.cross(u)
        rings.append([p+r*(cos(2*pi*k/n)*u+sin(2*pi*k/n)*v) for k in range(n)])
    if not closed:
        loft(m, rings, 0)
        return
    # Align the last frame with the first one before closing the ring.
    faces = []
    last, first = rings[-1], rings[0]
    shift = min(range(n), key=lambda s: (last[s]-first[0]).length)
    for j in range(count-1):
        for k in range(n):
            faces.append((j*n+k, j*n+(k+1) % n, (j+1)*n+(k+1) % n, (j+1)*n+k))
    for k in range(n):
        a, b = (count-1)*n+(k+shift) % n, (count-1)*n+(k+1+shift) % n
        faces.append((a, b, (k+1) % n, k))
    emit(m, [p for ring in rings for p in ring], faces, 0)

def path(m, pts, r=.02, n=6):
    """Bent pipe: the corners get a small radius instead of overlapping cylinders."""
    pts = [Vector(p) for p in pts]
    out = [pts[0]]
    for a, b, c in zip(pts, pts[1:], pts[2:]):
        inward, outward = a-b, c-b
        cut = min(3.2*r, .42*inward.length, .42*outward.length)
        if inward.normalized().dot(outward.normalized()) < -.998 or cut < 1e-4:
            out.append(b)
            continue
        start, end = b+inward.normalized()*cut, b+outward.normalized()*cut
        for k in range(5):
            t = k/4
            out.append(start*(1-t)**2+b*2*t*(1-t)+end*t*t)
    out.append(pts[-1])
    sweep(m, out, r, sides(r))

def ring(m, center, u, v, r, t, n=24):
    c = Vector(center)
    n = 56 if r > .25 else 40
    sweep(m, [c+r*(Vector(u)*cos(i*2*pi/n)+Vector(v)*sin(i*2*pi/n)) for i in range(n)], t, max(10, sides(t)), True)

g.update(emit=emit, tube=tube, loft=loft, path=path, ring=ring)
exec(compile(SOURCE[SOURCE.index(A):SOURCE.index(B)], 'build_ship.py', 'exec'), g)
# volume() measured the old hull through parts, so keep that solver intact but discard its solids.
islands[:] = [i for i in islands if i[1] not in ('hull', 'deck', 'boot', 'bottom', 'panel')]
solving = False
islands.clear()
RAILS = "section='03 Relingi"
assert SOURCE.count(RAILS) == 1
exec(compile(SOURCE[SOURCE.index(B):SOURCE.index(RAILS)], 'build_ship.py', 'exec'), g)
box, cyl = g['box'], g['cyl']
stations, wet_rings, factor = g['stations'], g['wet_rings'], g['mid']

# ---------------------------------------------------------------- smooth hull
def spline(xs, ys):
    """Monotone cubic (PCHIP): smooth, passes through every station, never overshoots."""
    h = [b-a for a, b in zip(xs, xs[1:])]
    d = [(b-a)/w for a, b, w in zip(ys, ys[1:], h)]
    m = [d[0]]
    for i in range(1, len(xs)-1):
        if d[i-1]*d[i] <= 0: m.append(0.)
        else:
            w1, w2 = 2*h[i]+h[i-1], h[i]+2*h[i-1]
            m.append((w1+w2)/(w1/d[i-1]+w2/d[i]))
    m.append(d[-1])
    def f(x):
        x = min(max(x, xs[0]), xs[-1])
        i = next((k for k in range(len(h)) if x <= xs[k+1]), len(h)-1)
        t = (x-xs[i])/h[i]
        return ((1+2*t)*(1-t)**2*ys[i]+t*(1-t)**2*h[i]*m[i]+t*t*(3-2*t)*ys[i+1]+t*t*(t-1)*h[i]*m[i+1])
    return f

X = [s[0] for s in stations]
# Deck edge read from photographs: full round bow, low flat stern, lowest at the transom.
EDGE = [(-19.235, 2.28, 1.50), (-19.1, 2.52, 1.58), (-18.8, 2.72, 1.70), (-18.2, 2.90, 1.79), (-17, 3.06, 1.81), (-13, 3.38, 1.81),
        (-7, 3.60, 1.86), (1, 3.67, 1.98), (7, 3.52, 2.22), (11, 3.12, 2.49), (13, 2.78, 2.65), (15, 2.28, 2.80), (17, 1.58, 2.94),
        (18.2, 1.0, 3.02), (18.8, .62, 3.05), (19.1, .33, 3.07), (19.235, .04, 3.08)]
wide, sheer = [spline([e[0] for e in EDGE], [e[k] for e in EDGE]) for k in (1, 2)]
wet = wet_rings(factor)
under = [[spline(X, [row[k][axis] for row in wet]) for axis in range(3)] for k in range(5)]

ROWS = 14
def station(x, rows=ROWS):
    """Half section from the deck edge to the keel, y positive."""
    top, half = Vector((x, wide(x), sheer(x))), []
    water = Vector([f(x) for f in under[0]])
    flare = 1+.75*max(0, min(1, (x-4)/13))          # hollow bow sections, straight sides aft
    for i in range(rows):
        t = 1-i/rows
        half.append(Vector((water.x+(top.x-water.x)*t, water.y+(top.y-water.y)*t**flare, top.z*t)))
    ctrl = [Vector([f(x) for f in row]) for row in under]
    depth = [0, .22, .67, .9, 1.]
    parts = [spline(depth, [c[a] for c in ctrl]) for a in range(3)]
    for i in range(rows+1):
        t = i/rows
        half.append(Vector([f(t) for f in parts]))
    return half

xs = sorted({round(x, 4) for x in [-19.235+38.47*i/150 for i in range(151)]+[19.22, 19.2, 19.16, 19.1, 19.0, 18.9, -19.2, -19.16, -19.1, -19.0]})
sections = [station(x, ROWS) for x in xs]
n = len(sections[0])
g['section'] = '01 Kadłub'
def skin(mat, lo, hi):
    """Plating between two waterlines for both sides, with outward faces."""
    verts, faces = [], []
    for side in (1, -1):
        base = len(verts)
        for s in sections: verts += [(p.x, side*p.y, p.z) for p in s[lo:hi+1]]
        w = hi-lo+1
        for i in range(len(sections)-1):
            for k in range(w-1):
                a = base+i*w+k
                quad = (a, a+w, a+w+1, a+1)
                faces.append(quad if side > 0 else quad[::-1])
    # Transom: close the stern.
    w = hi-lo+1
    other = len(sections)*w
    for k in range(w-1): faces.append((k, k+1, other+k+1, other+k))
    if hi == n-1:      # keel strip
        for i in range(len(sections)-1):
            a, b = i*w+w-1, other+i*w+w-1
            faces.append((a, a+w, b+w, b))
    emit(mat, verts, faces, 0)
# The black boot top follows a constant height, so move one row of points onto it.
for s in sections:
    top, water = s[0], s[ROWS]
    t = min(.9, .16/top.z)
    s[ROWS-1] = Vector((water.x+(top.x-water.x)*t, water.y+(s[ROWS-2].y-water.y)*(t*top.z/s[ROWS-2].z), .16))
skin('hull', 0, ROWS-1)
skin('boot', ROWS-1, ROWS+1)
skin('bottom', ROWS+1, n-1)
deck, faces = [], []
for s in sections:
    p = s[0]
    for k in range(9):
        y = (1-k/4)*(p.y-.02)
        deck.append((p.x, y, p.z+.035*(1-(1-k/4)**2)))     # slight camber sheds water
for i in range(len(sections)-1):
    for k in range(8):
        a = i*9+k
        faces.append((a, a+1, a+10, a+9))
emit('deck', deck, faces, 0)
for side in (-1, 1):
    # Thick half-round rubbing strake directly under the deck edge, the most visible line of the class.
    edge = [Vector((s[0].x, side*max(0, s[0].y-.035), s[0].z-.13)) for s in sections]
    sweep('hull', edge, .155, 20)
    # Bilge keel.
    keel = [Vector((s[ROWS+9].x, side*(s[ROWS+9].y+.02), s[ROWS+9].z)) for s in sections if -9 < s[0].x < 7]
    for a, b in zip(keel, keel[1:]): tube('bottom', a, b, .045)

s0 = sections[0][0]                                                  # the strake continues across the transom
sweep('hull', [Vector((s0.x-.02, y, s0.z-.13)) for y in (s0.y-.03, s0.y*.5, 0, -s0.y*.5, -s0.y+.03)], .155, 20)
def shell(x, z):
    """Half breadth of the plating at a height above the waterline."""
    half = station(x)[:ROWS+1]
    for a, b in zip(half, half[1:]):
        if b.z <= z <= a.z: return b.y+(a.y-b.y)*(z-b.z)/(a.z-b.z)
    return half[0].y if z > 0 else half[-1].y

exec(compile((ROOT/'Tools'/'ship_207p.py').read_text(encoding='utf-8'), 'ship_207p.py', 'exec'))
MOVERS = {'Turret': gun_parts, 'Radar': bar_parts}

# ---------------------------------------------------------------- bridge interior
hull_parts = islands[:]
islands.clear()
g['section'] = '10 Mostek • wnętrze'
F, TOP = 4.24, 6.40
front = 8.30
def panel(m, x, y, z, l, w, h, b=.012):
    c = [(x+i*l/2, y+j*w/2) for i, j in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
    loft(m, [[(a, b2, z+k*h/2) for a, b2 in c] for k in (-1, 1)], b)
panel('floor', 6.1, 0, F-.02, 4.5, 4.3, .04, 0)
for i in range(7): panel('rubber', 4.35+.55*i, 0, F+.006, .46, 1.5, .012, .004)
panel('ceiling', 6.1, 0, TOP+.02, 4.5, 4.3, .04, 0)
for i in range(5): panel('ceiling', 4.3+.9*i, 0, TOP-.04, .07, 4.2, .08)
# Front and side walls with real openings.
panel('wall', front, 0, (F+5.17)/2, .09, 4.24, 5.17-F)
panel('wall', front, 0, (6.07+TOP)/2, .09, 4.24, TOP-6.07)
for y, w in ((.66, .16), (-.66, .16), (1.83, .58), (-1.83, .58)):
    panel('wall', front, y, 5.62, .09, w, .9)
for s in (-1, 1):
    y = s*2.08
    panel('wall', 6.75, y, (F+5.31)/2, 3.1, .07, 5.31-F)
    panel('wall', 6.75, y, (6.03+TOP)/2, 3.1, .07, TOP-6.03)
    for x, w in ((8.03, .59), (7.05, .29), (6.23, .29), (5.38, .35)): panel('wall', x, y, 5.67, w, .07, .72)
    for x in (5.82, 6.64, 7.46):
        path('rubber', [(x-.265, y-s*.03, 5.32), (x+.265, y-s*.03, 5.32), (x+.265, y-s*.03, 6.02), (x-.265, y-s*.03, 6.02), (x-.265, y-s*.03, 5.32)], .012)
    panel('wall', 4.55, y, (F+TOP)/2, 1.35, .07, TOP-F)
    panel('door', 4.79, y-s*.05, 5.2, .74, .05, 1.85)
    tube('rail', (4.5, y-s*.08, 5.1), (4.5, y-s*.16, 5.1), .016)
    tube('rail', (4.5, y-s*.15, 5.1), (4.64, y-s*.15, 5.1), .014)
    path('rail', [(5.3, y-s*.09, 5.2), (8.0, y-s*.09, 5.2)], .018)
    for x in (5.35, 6.23, 7.05, 7.95): tube('rail', (x, y, 5.2), (x, y-s*.09, 5.2), .01)
for y, w in ((0, .57), (1.14, .39), (-1.14, .39)):
    path('rubber', [(front-.04, y-w, 5.18), (front-.04, y+w, 5.18), (front-.04, y+w, 6.06), (front-.04, y-w, 6.06), (front-.04, y-w, 5.18)], .013)
    panel('dark', front-.07, y, 6.12, .05, 1.9*w, .05)                # roller blind
panel('wall', 3.9, 0, (F+TOP)/2, .08, 4.24, TOP-F)
# Main console: a raked desk with four display bays.
half = 1.86
profile = [(7.42, F), (8.24, F), (8.24, 5.08), (8.02, 5.15), (7.78, 5.02), (7.36, 4.97), (7.34, 4.90), (7.50, 4.84)]
verts = [(x, y, z) for y in (-half, half) for x, z in profile]
k = len(profile)
emit('console', verts, [tuple(range(k)), tuple(range(2*k-1, k-1, -1))]+[(i, (i+1) % k, k+(i+1) % k, k+i) for i in range(k)][::1], .012)
SCREENS = []
for i, y in enumerate((1.38, .46, -.46, -1.38)):
    # Screen plane leans away from the operator. Screens are numbered from port to starboard.
    low, high = Vector((7.83, y, 5.00)), Vector((7.98, y, 5.30))
    up = (high-low)
    normal = Vector((-up.z, 0, up.x)).normalized()
    half_w = .335
    def corner(a, b, off): return tuple(low+up*b+Vector((0, a*half_w, 0))+normal*off)
    for off, grow, mat in ((0, 1.09, 'dark'),):
        back = [corner(a*grow, .5+(b-.5)*1.13, -.05) for a, b in ((1, 0), (-1, 0), (-1, 1), (1, 1))]
        face = [corner(a*grow, .5+(b-.5)*1.13, .004) for a, b in ((1, 0), (-1, 0), (-1, 1), (1, 1))]
        loft(mat, [back, face], .008)
    SCREENS.append([corner(a, b, .0065) for a, b in ((1, 0), (-1, 0), (-1, 1), (1, 1))])
    for j in range(8): panel('key', 7.71, y+.26-.074*j, 5.012, .042, .052, .02, .004)
    cyl('dark', 7.58, y-.2, 4.995, .042, .03)                       # trackball
    loft('rail', [[(7.58+.03*cos(a)*cos(q*pi/12), y-.2+.03*cos(a)*sin(q*pi/12), 5.01+.026*sin(a)) for q in range(24)] for a in (0, .5, 1., 1.45)], 0)
    panel('keydark', 7.56, y+.08, 4.995, .15, .3, .014, .004)
panel('rail', 7.345, 0, 4.93, .03, 3.6, .03)
panel('console', 7.42, -.72, 5.02, .26, .34, .1)                  # engine lever pedestal
for y in (-.62, -.82): panel('dark', 7.42, y, 5.075, .2, .022, .012, .002)
panel('console', 7.2, 0, 4.62, .22, .3, .78)                      # helm column, wheel moves separately
# Overhead gear between windows and ceiling.
panel('console', 8.08, 0, 6.27, .3, 3.5, .2)
for i, y in enumerate((1.45, 1.05, .65, .25, -.25, -.65, -1.05, -1.45)):
    ring('rail', (7.925, y, 6.27), (0, 1, 0), (0, 0, 1), .066, .006)
    tube('gauge', (7.932, y, 6.27), (7.925, y, 6.27), .062)
    tube('key', (7.924, y, 6.27), (7.923, y+.035*cos(i), 6.27+.035*sin(i+.6)), .003)
for y in (.95, -.95):                                              # VHF sets with handsets
    panel('dark', 7.75, y, 6.3, .2, .3, .1)
    path('rubber', [(7.7, y+.11, 6.25), (7.62, y+.12, 6.05), (7.66, y+.1, 5.98), (7.7, y+.1, 6.2)], .008)
    tube('dark', (7.64, y+.02, 6.235), (7.64, y+.2, 6.235), .022)
for x in (5.0, 6.6):                                               # ceiling lamps
    panel('light', x, 0, TOP-.05, .26, 1.1, .05)
    panel('lamp', x, 0, TOP-.078, .2, 1.02, .008, .002)
path('rail', [(7.0, -1.7, TOP-.16), (7.0, 1.7, TOP-.16)], .016)
for y in (-1.6, 0, 1.6): tube('rail', (7.0, y, TOP), (7.0, y, TOP-.16), .01)
def chair(x, y):
    cyl('dark', x, y, F+.03, .26, .05)
    cyl('rail', x, y, F+.3, .05, .5)
    panel('seat', x, y, F+.6, .5, .5, .12, .04)
    c = [(x-.2, y-.23, F+.62), (x-.29, y-.23, F+.62), (x-.29, y+.23, F+.62), (x-.2, y+.23, F+.62)]
    loft('seat', [c, [(a-.07, b, z+.36) for a, b, z in c], [(a-.13, b*.96+y*.04, z+.64) for a, b, z in c]], .035)
    panel('seat', x-.385, y, F+1.36, .08, .28, .18, .03)
    for s in (-1, 1):
        panel('seat', x+.0, y+s*.3, F+.84, .34, .07, .05, .02)
        path('dark', [(x-.18, y+s*.27, F+.6), (x-.12, y+s*.3, F+.82)], .016)
chair(6.1, 1.22)
chair(6.1, -1.22)
# Chart table, cabinets and small things on the aft bulkhead.
panel('console', 4.3, 1.2, F+.45, .7, 1.3, .9)
panel('wood', 4.32, 1.2, F+.92, .78, 1.38, .04)
panel('paper', 4.34, 1.15, F+.944, .55, .8, .003, 0)
for j in range(3): panel('rail', 4.66, 1.2, F+.22+.25*j, .015, .3, .02, .004)
panel('console', 4.2, -1.25, F+.9, .5, 1.2, 1.8)
for j in range(4):
    for q in range(6): panel('key', 4.455, -.82-.17*q, F+.5+.3*j, .012, .05, .03, .003)
    panel('dark', 4.452, -1.25, F+.36+.3*j, .01, 1.05, .015, .002)
ring('brass', (3.95, .05, 6.05), (0, 1, 0), (0, 0, 1), .15, .02)
tube('white', (3.94, .05, 6.05), (3.955, .05, 6.05), .14)
tube('black', (3.96, .05, 6.05), (3.96, .05, 6.15), .006)
tube('black', (3.962, .05, 6.05), (3.962, -.02, 6.02), .007)
tube('red', (4.12, 2.3-.42, F+.12), (4.12, 1.88, F+.5), .07)
cyl('dark', 4.12, 1.88, F+.56, .03, .1)
for y, m in ((1.72, 'white'),):                                    # mug by the port window
    cyl(m, 7.5, y, 5.04, .04, .1)
    ring(m, (7.5, y-.05, 5.04), (0, 1, 0), (0, 0, 1), .028, .007)
for s in (-1, 1):                                                  # binoculars on the desk
    tube('black', (7.5, -1.72+s*.035, 5.03), (7.66, -1.72+s*.045, 5.035), .027, r2=.036)
# Fittings of a working wheelhouse: cable runs, instruments, papers and safety gear.
for i, (y, r, m) in enumerate(((1.55, .022, 'wall'), (1.48, .022, 'wall'), (1.40, .03, 'grey'), (-1.45, .03, 'wall'), (-1.53, .018, 'red'), (-1.59, .018, 'wall'))):
    path(m, [(3.95, y, TOP-.1), (8.0, y, TOP-.1)], r)
    for x in (4.5, 5.4, 6.3, 7.2): panel('rail', x, y, TOP-.1, .035, 2.6*r, 2.7*r, .003)
for y in (1.4, -1.45): path('rubber', [(3.97, y, TOP-.1), (3.96, y, 5.9), (3.97, y+.06, 5.5)], .014)
tube('grey', (7.0, .36, TOP), (7.0, .36, 6.06), .045); tube('black', (7.0, .36, 6.06), (6.93, .36, 5.98), .058, r2=.07)     # periscope of the magnetic compass
ring('brass', (7.0, .36, 6.2), (1, 0, 0), (0, 1, 0), .05, .009)
for s in (-1, 1):
    for x in (6.23, 7.05):                                         # rivets of the window frames
        for k in range(4): cyl('rail', x, s*2.036, 5.36+.2*k, .008, .012)
    panel('grey', 5.38, s*2.0, 5.62, .18, .09, .26); ring('dark', (5.38, s*1.95, 5.67), (1, 0, 0), (0, 0, 1), .055, .006)   # loudspeaker
    for k in range(5): panel('dark', 5.38, s*1.952, 5.54+.022*k, .1, .006, .006, 0)
    panel('canvas', 5.62, s*1.99, 5.68, .1, .07, .78, .02)        # curtain drawn back
panel('grey', 4.95, -1.98, 5.55, .2, .1, .24); path('black', [(4.88, -1.9, 5.62), (4.88, -1.86, 5.66), (5.02, -1.86, 5.66), (5.02, -1.9, 5.62)], .018)     # ship telephone
path('rubber', [(4.88, -1.88, 5.6), (4.84, -1.87, 5.4), (4.93, -1.87, 5.33), (4.98, -1.9, 5.45)], .007)
# Aft bulkhead: door, barometer, heel indicator, notice board, first aid.
panel('door', 3.96, -.42, F+.95, .05, .54, 1.86)
for z in (F+.3, F+1.6): panel('rail', 3.99, -.68, z, .03, .05, .12)
ring('rail', (4.02, -.25, F+1.0), (0, 1, 0), (0, 0, 1), .085, .011)
for a in range(3): tube('rail', (4.02, -.25, F+1.0), (4.02, -.25+.085*cos(a*2.094), F+1.0+.085*sin(a*2.094)), .006)
ring('brass', (3.96, .52, 5.98), (0, 1, 0), (0, 0, 1), .1, .016); tube('white', (3.945, .52, 5.98), (3.957, .52, 5.98), .095); tube('black', (3.961, .52, 5.98), (3.961, .57, 6.03), .004)
panel('brass', 3.95, .05, 5.78, .02, .3, .1, .006); tube('white', (3.962, -.07, 5.775), (3.962, .17, 5.775), .012)
panel('wood', 3.95, 1.35, 5.78, .025, .86, .56); panel('canvas', 3.965, 1.35, 5.78, .012, .8, .5, 0)
for y, z, w, h, m in ((1.6, 5.86, .21, .29, 'white'), (1.34, 5.82, .21, .29, 'light'), (1.08, 5.9, .15, .2, 'white'), (1.1, 5.66, .2, .14, 'yellow')): panel(m, 3.974, y, z, .003, w, h, 0)
for k in range(9): panel('keydark', 3.9765, 1.6, 5.95-.022*k, .001, .15-.03*(k % 3), .006, 0)
for k in range(7): panel('keydark', 3.9765, 1.34, 5.91-.026*k, .001, .16-.04*(k % 2), .006, 0)
panel('white', 3.99, 1.92, 5.35, .12, .2, .28); panel('green', 4.052, 1.92, 5.35, .003, .12, .035, 0); panel('green', 4.053, 1.92, 5.35, .003, .035, .12, 0)
# Switchboard face: meters, breakers with labels, pilot lamps.
for j in range(3):
    y = -.87-.24*j
    panel('dark', 4.455, y, F+1.62, .02, .2, .2); panel('white', 4.467, y, F+1.64, .004, .16, .12, 0); tube('black', (4.471, y, F+1.59), (4.471, y+.03-.02*j, F+1.68), .003)
for j in range(4):
    for q in range(6):
        panel('white', 4.457, -.82-.17*q, F+.555+.3*j, .004, .09, .018, 0); tube(('green', 'green', 'red', 'green')[(q*5+j*3) % 4], (4.45, -.82-.17*q, F+.6+.3*j), (4.466, -.82-.17*q, F+.6+.3*j), .011)
# Chart table: lamp, parallel rule, dividers, pencils, pilot books on a fiddled shelf.
cyl('black', 4.12, 1.76, F+.95, .05, .03); path('rail', [(4.12, 1.76, F+.95), (4.1, 1.74, F+1.25), (4.18, 1.6, F+1.38), (4.26, 1.48, F+1.33)], .009); tube('black', (4.27, 1.47, F+1.35), (4.3, 1.43, F+1.27), .025, r2=.06); tube('lamp', (4.299, 1.431, F+1.272), (4.302, 1.428, F+1.266), .045)
for d in (0, .052): panel('yellow', 4.42, 1.2+d, F+.952, .035, .42, .006, .002)
for s in (-1, 1): path('brass', [(4.3, .98, F+.958), (4.39, .98+s*.035, F+.955)], .004)
for k, m in enumerate(('red', 'black', 'yellow')): tube(m, (4.56, 1.3+.03*k, F+.953), (4.58+.02*k, 1.46+.03*k, F+.953), .0045)
panel('wood', 4.05, 1.2, F+1.28, .2, 1.2, .022); panel('wood', 4.145, 1.2, F+1.33, .015, 1.2, .04)
for k in range(17):
    h = .19+.04*((k*7) % 5)/4; panel(('blue', 'dark', 'canvas', 'grey', 'dark', 'white')[(k*5+k//4) % 6], 4.05, .66+.052*k, F+1.292+h/2, .15, .036+.01*(k % 3), h, .004)
# The log sheet on the desk.
panel('white', 7.56, .92, 5.004, .2, .15, .004, 0); path('rail', [(7.48, .92, 5.01), (7.48, .97, 5.012)], .006)
for k in range(8): panel('keydark', 7.62-.018*k, .92, 5.0075, .004, .11, .001, 0)
bridge_parts = islands[:]
islands.clear()
g['section'] = '11 Koło sterowe'
ring('rubber', (0, 0, 0), (0, 1, 0), (0, 0, 1), .2, .017)
tube('rail', (-.03, 0, 0), (.16, 0, 0), .03)
for i in range(3): tube('rail', (0, 0, 0), (0, .19*cos(i*2.094+pi/2), .19*sin(i*2.094+pi/2)), .012)
wheel_parts = islands[:]
islands.clear()
tube('rail', (0, 0, 0), (0, 0, .15), .009)
loft('red', [[(q*cos(i*pi/12), q*sin(i*pi/12), z) for i in range(24)] for z, q in ((.14, .012), (.15, .026), (.18, .03), (.205, .02), (.212, .006))], 0)
lever_parts = islands[:]
islands.clear()

# ---------------------------------------------------------------- meshes
extra = dict(yellow='e2c33a', blue='1f4fb0', canvas='6f6049', hood='9fb0b8', lamp='fff1d6', lens='cfe2ea', navred='ff2a1c', navgreen='28ff86', floor='2c3237', ceiling='c9cfce',
             wall='a9b3b1', door='8e9a98', console='39434a', key='8fa3a8', keydark='171c20', gauge='10202a',
             seat='23282d', wood='6d4a30', paper='e9e3d0', screen='0b1a20')
mats = g['mats']
for key, hx in extra.items():
    m = bpy.data.materials.new(key)
    rgb = [(v/255)**2.2 for v in bytes.fromhex(hx)]
    m.diffuse_color = (*rgb, 1)
    m.use_nodes = True
    m.node_tree.nodes['Principled BSDF'].inputs['Base Color'].default_value = (*rgb, 1)
    m.node_tree.nodes['Principled BSDF'].inputs['Roughness'].default_value = .5
    mats[key] = m

def solid(mat, verts, faces, bevel):
    """One island with rounded edges. The radius adapts to the thinnest side."""
    bm = bmesh.new()
    vs = [bm.verts.new(v) for v in verts]
    for f in faces:
        try: bm.faces.new([vs[i] for i in f])
        except ValueError: pass
    bmesh.ops.remove_doubles(bm, verts=list(bm.verts), dist=1e-5)
    bmesh.ops.dissolve_degenerate(bm, edges=list(bm.edges), dist=1e-6)
    closed = all(e.is_manifold for e in bm.edges)
    if closed: bmesh.ops.recalc_face_normals(bm, faces=list(bm.faces))
    if bevel and closed:
        size = [max(v.co[k] for v in bm.verts)-min(v.co[k] for v in bm.verts) for k in range(3)]
        big = sorted(size)
        width = min(bevel*(2.2 if big[1] > 1.5 else 1.), .22*min(e.calc_length() for e in bm.edges), .2*big[0] if big[0] > 1e-4 else 1)
        sharp = [e for e in bm.edges if len(e.link_faces) == 2 and e.calc_face_angle(0) > radians(34)]
        if width > .0012 and sharp and len(sharp) < 400:
            bmesh.ops.bevel(bm, geom=sharp, offset=width, offset_type='OFFSET', segments=2, profile=.6, affect='EDGES', clamp_overlap=True)
    for f in bm.faces: f.smooth = True
    for e in bm.edges: e.smooth = len(e.link_faces) != 2 or e.calc_face_angle(0) < radians(38)
    return bm

def build(name, parts, offset=(0, 0, 0)):
    """Join the islands of one exported asset. Face-weighted normals keep the flats flat."""
    slots, total = [], bmesh.new()
    uv = total.loops.layers.uv.new('UVMap')
    for section, mat, verts, faces, bevel in parts:
        if mat not in slots: slots.append(mat)
        bm = solid(mat, verts, faces, bevel)
        index = slots.index(mat)
        remap = {v: total.verts.new(v.co-Vector(offset)) for v in bm.verts}
        for f in bm.faces:
            try: nf = total.faces.new([remap[v] for v in f.verts])
            except ValueError: continue
            nf.material_index, nf.smooth = index, True
            nn = f.normal
            for loop in nf.loops:
                p = loop.vert.co
                loop[uv].uv = (p.x, p.y) if abs(nn.z) > .7 else ((p.y, p.z) if abs(nn.x) > abs(nn.y) else (p.x, p.z))
        total.edges.ensure_lookup_table()
        for e in bm.edges:
            if not e.smooth:
                other = total.edges.get([remap[v] for v in e.verts])
                if other: other.smooth = False
        bm.free()
    mesh = bpy.data.meshes.new(name)
    total.to_mesh(mesh)
    total.free()
    for mat in slots: mesh.materials.append(mats[mat])
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.scene.collection.objects.link(obj)
    mod = obj.modifiers.new('Normals', 'WEIGHTED_NORMAL')
    mod.keep_sharp = True
    print('HD', name, sum(len(p.vertices)-2 for p in mesh.polygons), 'triangles', len(slots), 'materials')
    return obj

INSIDE = ('04', '05')
meshes = {
    'SM_Hull': build('SM_Hull', [p for p in hull_parts if p[0][:2] not in INSIDE]),
    'SM_House': build('SM_House', [p for p in hull_parts if p[0][:2] in INSIDE]),
    'SM_Turret': build('SM_Turret', MOVERS['Turret'], (11.52, 0, 0)),
    'SM_Radar': build('SM_Radar', MOVERS['Radar'], (1.75, 0, 11.05)),
    'SM_Bridge': build('SM_Bridge', bridge_parts),
    'SM_Wheel': build('SM_Wheel', wheel_parts),
    'SM_Lever': build('SM_Lever', lever_parts),
}
def card(name, quads, material, divisions=1):
    """Flat sheet with a clean 0-1 UV: displays and the ensign."""
    verts, faces, uvs = [], [], []
    for q in quads:
        base = len(verts)
        a, b, c, d = map(Vector, q)
        for j in range(divisions+1):
            for i in range(divisions+1):
                u, v = i/divisions, j/divisions
                verts.append((a*(1-u)+b*u)*(1-v)+(d*(1-u)+c*u)*v)
                uvs.append((u, v))
        for j in range(divisions):
            for i in range(divisions):
                k = base+j*(divisions+1)+i
                faces.append((k, k+1, k+divisions+2, k+divisions+1))
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata(verts, [], faces)
    layer = mesh.uv_layers.new(name='UVMap')
    for loop in mesh.loops: layer.data[loop.index].uv = uvs[loop.vertex_index]
    for p in mesh.polygons: p.use_smooth = True
    mesh.materials.append(material)
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.scene.collection.objects.link(obj)
    return obj
for i, quad in enumerate(SCREENS): meshes[f'SM_Screen{i}'] = card(f'SM_Screen{i}', [quad], mats['screen'])
# Ensign: U runs from the staff to the fly, V upwards. The material moves it in the wind.
meshes['SM_Flag'] = card('SM_Flag', [[(0, 0, -.45), (-1.45, 0, -.45), (-1.45, 0, .45), (0, 0, .45)]], mats['white'], 28)

bpy.context.preferences.filepaths.save_version = 0
bpy.context.scene['Source'] = 'Fikcyjny DZIERZGOŃ 647 | sylwetka inspirowana 207P | 1 BU = 1 m'
bpy.ops.wm.save_as_mainfile(filepath=str(ROOT/'Art'/'Gardno207P_HD.blend'), compress=True)
out = ROOT/'BuildLocal'/'ShipHD'
out.mkdir(parents=True, exist_ok=True)
for name, obj in meshes.items():
    bpy.ops.object.select_all(action='DESELECT')
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    bpy.ops.export_scene.gltf(filepath=str(out/(name+'.glb')), export_format='GLB', use_selection=True,
                              export_apply=True, export_yup=True, export_materials='EXPORT', export_tangents=False)
print('HD ready', out)
