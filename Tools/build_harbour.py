"""Landmarks, civilian ships, port equipment, cars, people and birds for the Świna scenery.

blender -b --factory-startup --python-exit-code 1 -P Tools/build_harbour.py [-- <folder with the CC0 models>]
Writes BuildLocal/City/SM_*.glb. Everything is modelled here from photographs used only as a reference,
except cars and people: these are CC0 models by Quaternius (see Docs/SOURCES.md), repainted into
vertex colours. People get their walk cycle as a first harmonic in UV0-UV2, so the graphics card animates them.
Axes: X forward, Y starboard, Z up, waterline at zero, metres. Ship names are fictional, apart from the ferry.
"""
import sys
from math import sin, cos, pi, hypot, atan2, radians
from pathlib import Path
from random import Random
import bpy
from mathutils import Vector, Matrix, noise
sys.path.insert(0, str(Path(__file__).resolve().parent))
from city_mesh import *

PACK = Path(sys.argv[sys.argv.index('--')+1]) if '--' in sys.argv else OUT.parent/'Pack'
WHITE, GREY, BLACK, STEEL = 'f1f3f2', '8d979b', '1a1e21', '5f6b71'

def text(m, words, at, size, out, right, col, up=(0, 0, 1), align='CENTER', wrap=None):
    """Lettering on a plane: `right` is the reading direction, `out` the visible side. `wrap` is a hull to follow."""
    curve = bpy.data.curves.new('t', 'FONT')
    curve.body, curve.size, curve.align_x, curve.align_y = words, size, align, 'CENTER'
    curve.resolution_u = 2
    obj = bpy.data.objects.new('t', curve)
    bpy.context.scene.collection.objects.link(obj)
    mesh = obj.evaluated_get(bpy.context.evaluated_depsgraph_get()).to_mesh()
    bpy.context.view_layer.update()
    mesh = bpy.data.meshes.new_from_object(obj.evaluated_get(bpy.context.evaluated_depsgraph_get()))
    for p in mesh.polygons:
        pts = [tuple(at[i]+right[i]*mesh.vertices[v].co.x+up[i]*mesh.vertices[v].co.y+out[i]*.02 for i in range(3)) for v in p.vertices]
        if wrap:                                  # half(x, z) moves the station along X a little: undo it, then sit on the shell
            pts = [(x, (1 if out[1] > 0 else -1)*(wrap(2*x-wrap(x, z)[0], z)[1]+.05), z) for x, _, z in pts]
        m.face(pts, out, col)
    bpy.data.objects.remove(obj); bpy.data.meshes.remove(mesh)

def rail(m, pts, h=1.05, col='e6e9e8', closed=False, gap=1.8):
    """Guard rail along a deck edge."""
    line = list(pts)+([pts[0]] if closed else [])
    for a, b in zip(line, line[1:]):
        L = hypot(b[0]-a[0], b[1]-a[1])
        for k in (1, .55): m.beam((a[0], a[1], a[2]+h*k), (b[0], b[1], b[2]+h*k), .028, col, 4)
        n = max(1, int(L/gap))
        for i in range(n+1):
            p = [a[j]+(b[j]-a[j])*i/n for j in range(3)]
            m.beam(p, (p[0], p[1], p[2]+h), .025, col, 4)

def hull(m, half, zs, colors, xs, deck, style=GLOSS):
    """Sides from half-breadths half(x, z); both ends must close. Deck cap at the last level."""
    for j in range(len(zs)-1):
        for i in range(len(xs)-1):
            for s in (-1, 1):
                q = []
                for x, z in ((xs[i], zs[j]), (xs[i+1], zs[j]), (xs[i+1], zs[j+1]), (xs[i], zs[j+1])):
                    X, b = half(x, z); q.append((X, s*b, z))
                if max(abs(p[1]) for p in q) < .02: continue
                m.face(q, (0, s, -.1), colors[j], style, smooth=True)
    top = [half(x, zs[-1]) for x in xs]
    for i in range(len(xs)-1):
        (a, p), (b, q) = top[i], top[i+1]
        if p+q > .05: m.face([(a, -p, zs[-1]), (b, -q, zs[-1]), (b, q, zs[-1]), (a, p, zs[-1])], (0, 0, 1), deck)
    for x, z0, z1 in ((xs[0], zs[0], zs[-1]),):                 # flat transom
        for j in range(len(zs)-1):
            (a, p), (b, q) = half(x, zs[j]), half(x, zs[j+1])
            if p+q > .05: m.face([(a, -p, zs[j]), (a, p, zs[j]), (b, q, zs[j+1]), (b, -q, zs[j+1])], (-1, 0, 0), colors[j], style)

def ship_half(L, B, D, full=.72, rake=.16, transom=.75, bulb=0., bow=2.1):
    """Cargo ship form: parallel middle body, raked flared bow, tucked stern."""
    def half(x, z):
        t = x/(L/2); up = max(0, min(1, z/D)); deep = max(0, -z)/4
        f = full+.10*up
        b = 1.
        if t > f: b = max(0, 1-((t-f)/(1-f))**(bow+1.2*up))
        if t < -.72: b = transom*(.55+.45*up)+(1-transom*(.55+.45*up))*(1-((-t-.72)/.28)**2)
        X = x+rake*z*max(0, t)**6*1.1-(.35*(D-z)*max(0, -t)**12*-.4)
        return X, B/2*b*(1-.12*deep**2)
    return half

def spread(L, n=26):
    """Stations, denser at the ends."""
    return [L/2*(-cos(pi*i/n)*.55+(-1+2*i/n)*.45) for i in range(n+1)]

def windows(m, x0, x1, y, z, n, w, h, side, col='20282e', lit=CABIN):
    for i in range(n):
        x = x0+(x1-x0)*(i+.5)/n
        m.face([(x-w/2, y, z-h/2), (x+w/2, y, z-h/2), (x+w/2, y, z+h/2), (x-w/2, y, z+h/2)], (0, side, 0), col, lit, [(i, 0), (i+1, 0), (i+1, 1), (i, 1)], (i*.37) % 1)

def front_windows(m, x, y0, y1, z, n, w, h, way, col='20282e'):
    for i in range(n):
        y = y0+(y1-y0)*(i+.5)/n
        m.face([(x, y-w/2, z-h/2), (x, y+w/2, z-h/2), (x, y+w/2, z+h/2), (x, y-w/2, z+h/2)], (way, 0, 0), col, CABIN, [(i, 0), (i+1, 0), (i+1, 1), (i, 1)], (i*.43) % 1)

def lattice(m, x, y, z0, z1, r, col, bays=6, arms=()):
    P = lambda i, z, k: (x+k*cos(pi/4+i*pi/2), y+k*sin(pi/4+i*pi/2), z)
    for i in range(4):
        m.beam(P(i, z0, r), P(i, z1, r*.45), .06, col, 4)
        for j in range(bays):
            a, b = j/bays, (j+1)/bays
            m.beam(P(i, z0+(z1-z0)*a, r*(1-.55*a)), P(i+1, z0+(z1-z0)*b, r*(1-.55*b)), .035, col, 4)
    for z, w in arms:
        m.beam((x, y-w, z), (x, y+w, z), .05, col, 4)
        for s in (-1, 1): m.box((x, y+s*w, z+.18), (.22, .22, .3), BLACK)

def radar(m, x, y, z, w=2.6):
    m.beam((x, y, z-1), (x, y, z), .1, WHITE); m.box((x, y, z+.1), (.25, w, .22), WHITE)

# --- Bielik ---------------------------------------------------------------------------------------
def bielik(name, words, trim):
    m = Mesh(name)
    blue, navy = '1f4f96', '17305f'
    def half(x, z):
        t = abs(x)/24.9; up = max(0, min(1, z/1.9))
        end = 20.2+4.7*up                                       # both ends rise out of the water
        X = max(-end, min(end, x))
        b = 8.1*(1-.10*(1-up)) if t < .62 else (8.1-((t-.62)/.38)**2*1.9)*(1-.10*(1-up))
        return X, b
    xs = [-24.9+49.8*i/28 for i in range(29)]
    hull(m, half, [-1.6, -.25, .12, 1.45, 1.9], ['6e2f28', '8c3a2e', blue, blue], xs, '565d60')
    for s in (-1, 1):
        for q in ((24.9, 1), (-24.9, -1)): pass
    m.face([(24.9, -6.2, 1.9), (24.9, 6.2, 1.9), (20.2, 5.4, -1.6), (20.2, -5.4, -1.6)], (1, 0, -.6), blue, GLOSS)
    for s in (-1, 1):                                            # black rubbing strake
        for i in range(28):
            (a, p), (b, q) = half(xs[i], 1.9), half(xs[i+1], 1.9)
            m.face([(a, s*(p+.14), 1.55), (b, s*(q+.14), 1.55), (b, s*(q+.14), 1.95), (a, s*(p+.14), 1.95)], (0, s, 0), BLACK)
            m.face([(a, s*p, 1.95), (b, s*q, 1.95), (b, s*(q+.14), 1.95), (a, s*(p+.14), 1.95)], (0, 0, 1), BLACK)
        # Side casing: full height amidships, stepping down towards the ramps.
        prof = [(-23.6, 1.9), (23.6, 1.9), (23.6, 3.75), (18.2, 3.75), (15.6, 5.25), (-15.6, 5.25), (-18.2, 3.75), (-23.6, 3.75)]
        Y = lambda x, inner: s*((half(x, 1.9)[1]-.05) if not inner else 5.95 if abs(x) < 20 else 5.6)
        for inner in (0, 1):
            cuts = [-23.6, -18.2, -15.6, -8, 0, 8, 15.6, 18.2, 23.6]
            top = lambda x: 5.25 if abs(x) <= 15.6 else 3.75 if abs(x) >= 18.2 else 5.25-(abs(x)-15.6)/2.6*1.5
            for a, b in zip(cuts, cuts[1:]):
                m.face([(a, Y(a, inner), 1.9), (b, Y(b, inner), 1.9), (b, Y(b, inner), top(b)), (a, Y(a, inner), top(a))], (0, -s if inner else s, 0), WHITE if not inner else 'dfe3e2', GLOSS)
                if not inner: m.face([(a, Y(a, 0), top(a)), (b, Y(b, 0), top(b)), (b, Y(b, 1), top(b)), (a, Y(a, 1), top(a))], (0, 0, 1), '6f7a7d')
        for x in (-23.6, 23.6): m.face([(x, Y(x, 0), 1.9), (x, Y(x, 1), 1.9), (x, Y(x, 1), 3.75), (x, Y(x, 0), 3.75)], (x, 0, 0), WHITE)
        y = s*8.07
        windows(m, -14.5, -4.5, y, 3.85, 7, .92, .72, s); windows(m, 4.5, 14.5, y, 3.85, 7, .92, .72, s); windows(m, -3, 3, y, 3.85, 3, .92, .72, s)
        for x in range(-12, 13, 2): m.tower(x, s*7.3, [(1.2, .16), (1.25, .16)], BLACK, 6)
        # Sloping dark-blue panel with the name, below the wheelhouse.
        q = [(-6.6, 5.25), (6.6, 5.25), (3.7, 7.75), (-3.7, 7.75)]
        m.face([(a, y, z) for a, z in q], (0, s, 0), WHITE, GLOSS); m.face([(a, s*7.6, z) for a, z in q], (0, -s, 0), WHITE)
        for i in range(1, 4): m.face([(q[i][0], y, q[i][1]), (q[(i+1) % 4][0], y, q[(i+1) % 4][1]), (q[(i+1) % 4][0], s*7.6, q[(i+1) % 4][1]), (q[i][0], s*7.6, q[i][1])], (q[i][0] if i != 2 else 0, 0, .5), WHITE)
        m.face([(a, y+s*.02, z) for a, z in ((-5.2, 6.35), (5.2, 6.35), (3.75, 7.6), (-3.75, 7.6))], (0, s, 0), navy, GLOSS)
        m.face([(1.15*cos(i*pi/10), y+s*.04, 6.95+1.15*sin(i*pi/10)) for i in range(20)], (0, s, 0), navy)
        m.face([(.95*cos(i*pi/10), y+s*.05, 6.95+.95*sin(i*pi/10)) for i in range(20)], (0, s, 0), WHITE)
        m.face([(.8*cos(i*pi/10), y+s*.06, 6.95+.8*sin(i*pi/10)) for i in range(20)], (0, s, 0), navy)
        for a, z in ((0, 7.25), (0, 6.65)): m.box((a, y+s*.07, z), (.9, .02, .14), WHITE)
        m.beam((-.4, y+s*.07, 6.65), (.4, y+s*.07, 7.25), .07, WHITE, 4)
        text(m, words, (0, y+s*.03, 5.12), .95, (0, s, 0), (s, 0, 0), navy)
        def casing(x, z):                                        # the flat plating between two frames of the casing
            t = (abs(x)-18.2)/5.4
            return x, half(18.2, 1.9)[1]*(1-t)+half(23.6, 1.9)[1]*t
        for x in (-20.9, 20.9): text(m, 'Świnoujście', (x, s*7, 2.95), .74, (0, s, 0), (s, 0, 0), navy, wrap=casing)
        rail(m, [(-15.4, s*8, 5.3), (-6.7, s*8, 5.3)], 1.1, '3c7a58' if trim == '2f8a5c' else 'e8ecea'); rail(m, [(6.7, s*8, 5.3), (15.4, s*8, 5.3)], 1.1, 'e8ecea')
        rail(m, [(15.4, s*8, 5.3), (15.4, 0, 5.3)], 1.1); rail(m, [(-15.4, s*8, 5.3), (-15.4, 0, 5.3)], 1.1)
        rail(m, [(18.4, s*7.4, 3.8), (23.4, s*6.6, 3.8)]); rail(m, [(-18.4, s*7.4, 3.8), (-23.4, s*6.6, 3.8)])
        for x in (-13.4, -11.6, 11.6, 13.4): m.beam((x-.65, s*6.9, 5.95), (x+.65, s*6.9, 5.95), .34, 'f6f6f2', 10)
        for x in (-19.4, 19.4): m.beam((x, s*7, 3.75), (x*1.03, s*7, 7.6), .09, WHITE); m.box((x*1.03, s*6.7, 7.6), (.4, .7, .25), 'fff3d8', 0, LAMP)
        for x in (-9.5, -5, 5, 9.5): m.box((x, s*5.92, 4.5), (1.2, .06, .22), 'fff0cf', 0, LAMP)
        for x in (-17.5, 17.5): m.rings([[(x+.42*cos(a)*1, s*8.1+s*.0, 4.2+.42*sin(a)) for a in [k*pi/8 for k in range(16)]], [(x+.42*cos(a), s*8.16, 4.2+.42*sin(a)) for a in [k*pi/8 for k in range(16)]]], 'e8541e', smooth=False)
    m.box((0, 0, 5.12), (31, 16, .3), '7a8588', top='4f7d6a')            # passenger deck over the cars
    for x in range(-14, 15, 4): m.box((x, 0, 4.9), (.25, 12, .3), 'd2d8d8')
    for x in (-13, -10.6, 10.6, 13):
        for y in (-4.5, -1.5, 1.5, 4.5): m.box((x, y, 5.7), (.5, 2.3, .08), '8a5a34'); m.box((x-.25, y, 5.98), (.06, 2.3, .5), '8a5a34')
    m.box((0, 0, 6.5), (11.4, 10.6, 2.5), WHITE, style=GLOSS)                                        # saloon under the wheelhouse
    for s in (-1, 1): windows(m, -5, 5, s*5.32, 6.7, 7, .95, .8, s); front_windows(m, s*5.72, -4.6, 4.6, 6.7, 6, .95, .8, s)
    m.box((0, 0, 7.86), (12.6, 15.6, .24), trim); rail(m, [(-6.2, -7.7, 7.95), (6.2, -7.7, 7.95), (6.2, 7.7, 7.95), (-6.2, 7.7, 7.95)], 1.05, trim, True)
    m.rings([[(a*(3.3+k), b*(4.9+k), z) for a, b in ((-1, -1), (1, -1), (1, 1), (-1, 1))] for z, k in ((7.95, 0), (8.85, 0), (10.1, .45), (10.35, .45))], WHITE, GLOSS, smooth=False)
    for s in (-1, 1):
        n = 10
        for i in range(n):                                                       # leaning wheelhouse glass
            y0, y1 = -4.75+9.5*i/n+.08, -4.75+9.5*(i+1)/n-.08
            m.face([(s*3.34, y0, 8.9), (s*3.34, y1, 8.9), (s*3.78, y1*1.04, 10.02), (s*3.78, y0*1.04, 10.02)], (s, 0, -.3), '1d262c', CABIN, [(i, 0), (i+1, 0), (i+1, 1), (i, 1)], i*.1)
        for i in range(6):
            x0, x1 = -3.1+6.2*i/6+.08, -3.1+6.2*(i+1)/6-.08
            m.face([(x0, s*4.94, 8.9), (x1, s*4.94, 8.9), (x1*1.06, s*5.38, 10.02), (x0*1.06, s*5.38, 10.02)], (0, s, -.3), '1d262c', CABIN, [(i, 0), (i+1, 0), (i+1, 1), (i, 1)], i*.13)
    m.box((0, 0, 10.47), (8.6, 11.6, .26), trim); m.box((0, 0, 10.66), (8, 11, .12), WHITE); rail(m, [(-3.8, -5.3, 10.7), (3.8, -5.3, 10.7), (3.8, 5.3, 10.7), (-3.8, 5.3, 10.7)], .95, 'dfe4e3', True)
    m.box((-5.2, 6.3, 8.2), (1.5, 1.1, 6), BLACK); m.box((-5.2, 6.3, 10.6), (1.6, 1.2, .5), WHITE); m.beam((-5.2, 6.3, 11.2), (-5.2, 6.3, 12), .25, '2a2d2f', 10)
    lattice(m, 0, 0, 10.7, 18.6, .75, '2a2f33', 7, ((13.2, 1.7), (14.6, 2.1), (16.2, 1.4), (17.6, .8)))
    m.beam((0, 0, 18.6), (0, 0, 20), .03, '2a2f33', 4); radar(m, 1.7, 0, 12.4, 2.2)
    for z, c in ((13.5, 'fff6e0'), (16.5, 'fff6e0'), (17.9, 'fff6e0')): m.box((.3, 0, z), (.22, .22, .26), c, 0, LAMP)
    for x in (-24.7, 24.7): m.box((x, 0, 1.94), (.5, 12.2, .12), 'd8b023')
    for y in (-3, 0, 3): m.box((0, y, 1.93), (44, .12, .03), 'e9e7df')
    m.save()
bielik('SM_Bielik2', 'BIELIK - II', '2f8a5c')
bielik('SM_Bielik3', 'BIELIK - III', 'd98b2b')
m = Mesh('SM_BielikRampa')                    # origin on the hinge, plate along +X
m.box((2.9, 0, 0), (5.8, 11.4, .18), '23272a', top='3a3f42')
m.face([(5.8, -5.7, .09), (5.8, 5.7, .09), (6.9, 5.4, -.16), (6.9, -5.4, -.16)], (0, 0, 1), '3a3f42'); m.face([(5.8, -5.7, -.09), (5.8, 5.7, -.09), (6.9, 5.4, -.2), (6.9, -5.4, -.2)], (0, 0, -1), '23272a')
for i in range(9): m.box((2.9, -5.3+i*1.325, -.28), (5.7, .16, .42), '1b1e20')
for x in (.8, 2.2, 3.6, 5.): m.box((x, 0, -.22), (.14, 11.2, .28), '1b1e20')
for i in range(12): m.box((5.55, -5.2+i*.945, .1), (.35, .48, .03), 'dcb325' if i % 2 else '1b1e20')
m.save()

# --- merchant ships -------------------------------------------------------------------------------
def house(m, x, w, b, z0, decks, h=2.75, col=WHITE, n=7, wheel=True, way=1):
    for k in range(decks):
        z = z0+k*h
        m.box((x, 0, z+h/2), (w, b, h), col, style=GLOSS)
        m.box((x, 0, z+h), (w+.5, b+.5, .14), 'dfe3e2')
        for s in (-1, 1):
            windows(m, x-w/2+.6, x+w/2-.6, s*(b/2+.02), z+h*.56, max(2, int(w/2.4)), .75, .85, s); front_windows(m, x+s*(w/2+.02), -b/2+.8, b/2-.8, z+h*.56, n, .75, .85, s)
    z = z0+decks*h
    if wheel:
        m.box((x+way*.4, 0, z+1.4), (w*.72, b+5, 2.8), col, style=GLOSS)
        front_windows(m, x+way*(.4+w*.36+.02), -b/2-2, b/2+2, z+1.75, 14, (b+4)/14*.86, 1.15, way); front_windows(m, x-way*(w*.36-.4+.02), -b/2-2, b/2+2, z+1.75, 8, 1.1, .9, -way)
        for s in (-1, 1): windows(m, x-w*.3, x+w*.36, s*(b/2+2.52), z+1.75, 3, 1.2, 1.1, s)
        m.box((x+way*.4, 0, z+2.9), (w*.8, b+5.6, .18), 'e2e6e5'); z += 3
        lattice(m, x, 0, z, z+9, .8, 'e6e9e8', 5, ((z+4, 2.4), (z+6.5, 1.6))); radar(m, x+way*1.6, 0, z+3.4, 3.4)
        m.box((x+.3, 0, z+9.1), (.3, .3, .35), 'fff6e0', 0, LAMP)
    for s in (-1, 1): m.box((x, s*(b/2+.2), z0+1.9), (w*.7, .12, .16), 'ffe9bf', 0, LAMP)
    return z

def lifeboat(m, x, y, z):
    m.rings([[(x+t*3.4, y+r*1.15*cos(a), z+r*1.2*sin(a)) for a in [k*pi/5 for k in range(10)]] for t, r in ((-1, .15), (-.75, .85), (0, 1), (.75, .85), (1, .1))], 'e8641c')

BOXES = ['9c3b2e', '2d5f8a', '3f7d62', 'c98a2c', 'd5d2c8', '6b3f5c', '4c6672', 'b4562f']
def feeder():
    rng = Random(41); L, B, D = 139., 21.8, 7.6
    m = Mesh('SM_Kontenerowiec'); half = ship_half(L, B, D, .70, .5)
    hull(m, half, [-3, .4, .9, 5.4, 6.2, D], ['7d2f2a', '7d2f2a', '1d3557', '1d3557', WHITE], spread(L), '6b3b34')
    bow = ship_half(L, B, D, .70, .5)
    xs = [x for x in spread(L) if x > 48]
    for a, b in zip(xs, xs[1:]):
        for s in (-1, 1):
            (p, u), (q, v) = bow(a, D), bow(b, D)
            m.face([(p, s*u, D), (q, s*v, D), (q+.6, s*v, D+2), (p+.6, s*u, D+2)], (0, s, 0), '1d3557', GLOSS); m.face([(p, s*u, D), (q, s*v, D), (q+.6, s*v, D+2), (p+.6, s*u, D+2)], (0, -s, 0), WHITE)
    for s in (-1, 1):
        text(m, 'ODRA TRADER', (51, s*10.15, 4.3), 1.5, (.28, s, 0), (s, -.28, 0), WHITE, wrap=half); text(m, 'BALTIC LINES', (4, s*10.92, 3.2), 3.1, (0, s, 0), (s, 0, 0), 'e9eef0', wrap=half)
    for i in range(14):
        x = -38+i*6.45
        if i % 2 == 0: m.box((x+3.2, 0, D+.55), (12.4, 19, 1.1), '8a4a3c')
        for j in range(8):
            for k in range(rng.randint(2, 4) if i < 12 else rng.randint(1, 2)):
                if i % 2 and rng.random() < .0: continue
                m.box((x, (j-3.5)*2.5, D+2.42+k*2.6), (6.06, 2.44, 2.59), rng.choice(BOXES), 0, SHEET, rng.random())
    z = house(m, -55, 12, 17, D, 5, way=1); m.box((-63, 0, D+6), (6, 6, 12), '1d3557', style=GLOSS); m.box((-63, 0, D+11), (6.1, 6.1, 1.6), 'e9eef0'); m.beam((-63, 0, D+12), (-63, 0, D+14), .7, BLACK, 12)
    for s in (-1, 1): lifeboat(m, -52, s*10, D+5.5)
    m.beam((62, 0, D), (62, 0, D+12), .25, WHITE); m.box((62.3, 0, D+11.5), (.3, .3, .35), 'fff6e0', 0, LAMP); m.box((63, 0, D+1), (4, 5, 1), '6b3b34')
    m.save()

def bulker():
    L, B, D = 152., 23., 8.2
    m = Mesh('SM_Masowiec'); half = ship_half(L, B, D, .76, .42)
    hull(m, half, [-3, .6, 1., 6.6, D], ['8c3328', '8c3328', '2c5a4a', '2c5a4a'], spread(L), '7f4236')
    for s in (-1, 1): text(m, 'POMERANIA STAR', (54, s*10.9, 6.2), 1.5, (.22, s, 0), (s, -.22, 0), WHITE, wrap=half); rail(m, [(-44, s*11.2, D), (56, s*11.2, D)], 1.1, 'd9d6c6', gap=4)
    for i in range(5):
        x = -34+i*19.5; m.box((x, 0, D+1.2), (14.5, 14.5, 2.4), '8a4d3e'); m.box((x, 0, D+2.7), (15.2, 15.2, .7), '97594a')
        for t in range(-6, 7, 3): m.box((x+t, 0, D+3.1), (.25, 15.2, .22), '7c463a')
        if i < 4:
            q = x+9.75; m.tower(q, 0, [(D, 1.5), (D+9, 1.25)], 'd9b24a', 14); m.box((q, 0, D+10.4), (3, 3, 3), 'd9b24a')
            for s in (-.7, .7): m.beam((q+1, s, D+10.4), (q+16, s*.4, D+6.6), .22, 'd9b24a', 5)
            m.beam((q, 0, D+12), (q+16, 0, D+6.7), .05, BLACK, 4)
    house(m, -60, 13, 19, D, 4); m.box((-69, 0, D+6), (5, 6, 12), '2c5a4a', style=GLOSS); m.box((-69, 0, D+10), (5.1, 6.1, 1.4), WHITE)
    for s in (-1, 1): lifeboat(m, -57, s*11, D+4.5)
    m.beam((68, 0, D), (68, 0, D+11), .25, 'd9b24a'); m.box((68.3, 0, D+10.6), (.3, .3, .35), 'fff6e0', 0, LAMP)
    m.save()

def ropax():
    L, B, D = 158., 24., 9.4
    m = Mesh('SM_Prom'); half = ship_half(L, B, D, .62, .55, .92)
    hull(m, half, [-3, .3, .7, 5.2, 6.4, D], ['1b2f55', '1b2f55', WHITE, '2464a8', WHITE], spread(L, 30), '4f6b62')
    def block(x0, x1, b, z0, z1, n, cut=3.):
        """White superstructure with a raked front."""
        lo = [(x0, -b), (x1, -b), (x1+cut*0, b), (x0, b)]
        m.rings([[(x0, -b, z0), (x1, -b, z0), (x1, b, z0), (x0, b, z0)], [(x0, -b, z1), (x1-cut, -b*.985, z1), (x1-cut, b*.985, z1), (x0, b, z1)]], WHITE, GLOSS, smooth=False)
        for s in (-1, 1): windows(m, x0+4, x1-cut-3, s*(b+.03), (z0+z1)/2+.2, n, 1.05, 1.0, s)
        for i in range(12):
            y = -b+1.6+(2*b-3.2)*(i+.5)/12; q = lambda z: x1-cut*(z-z0)/(z1-z0)+.04
            a, c = (z0+z1)/2-.4, (z0+z1)/2+.75
            m.face([(q(a), y-.65, a), (q(a), y+.65, a), (q(c), y+.65, c), (q(c), y-.65, c)], (1, 0, .3), '20282e', CABIN, [(i, 0), (i+1, 0), (i+1, 1), (i, 1)], i*.2)
    block(-74, 57, 11.9, D, D+3, 54, 2); block(-70, 54, 11.6, D+3, D+6, 50, 2.5); block(-40, 50, 11.2, D+6, D+9, 34, 3)
    m.box((42, 0, D+10.5), (9, 27, 3), WHITE, style=GLOSS); front_windows(m, 46.55, -13, 13, D+10.8, 20, 1.1, 1.2, 1); front_windows(m, 37.45, -11, 11, D+10.8, 10, 1.4, .9, -1)
    m.box((42, 0, D+12.1), (10, 27.6, .2), 'dfe4e3'); lattice(m, 40, 0, D+12, D+23, .9, WHITE, 6, ((D+17, 3), (D+20, 2))); radar(m, 43, 0, D+15.5, 4)
    m.rings([[(-30+a*7+k, b*4.2, z) for a, b in ((-1, -1), (1, -1), (1, 1), (-1, 1))] for z, k in ((D+9, 0), (D+18, -2.5))], '2464a8', GLOSS, smooth=False); m.box((-32, 0, D+15.5), (14.6, 8.6, 1.6), WHITE)
    for y in (-2, 0, 2): m.beam((-33, y, D+18), (-34, y, D+20), .5, BLACK, 10)
    for s in (-1, 1):
        for x in (-12, 0, 12, 24): lifeboat(m, x, s*11.9, D+7.6)
        text(m, 'WYSPA WOLIN', (46, s*11.15, 8), 1.7, (.16, s, 0), (s, -.16, 0), '1b2f55', wrap=half); text(m, 'BALTIC FERRIES', (-20, s*12.03, 3), 3.4, (0, s, 0), (s, 0, 0), '2464a8', wrap=half)
        rail(m, [(-70, s*11.4, D+6.05), (-41, s*11.4, D+6.05)], 1.1, gap=3); rail(m, [(-39, s*11, D+9.05), (36, s*11, D+9.05)], 1.1, gap=3)
    m.box((-79.1, 0, 4.2), (.3, 17, 5.2), '39434a'); m.box((-77, 0, D+1.4), (3, 20, 2.6), 'dfe4e3')
    m.box((40.4, 0, D+22.6), (.4, .4, .4), 'fff6e0', 0, LAMP)
    m.save()
feeder(); bulker(); ropax()

def small(name, L, B, D, colors, deck, body, full=.45, transom=.82, rake=.45, sheer=0.):
    m = Mesh(name)
    base = ship_half(L, B, D, full, rake, transom, bow=1.7)
    def half(x, z):
        X, b = base(x, z); return X, b
    n = len(colors)
    hull(m, half, [-.12*L**.5-.2, .12, .3]+[.3+(D-.3)*k/(n-2) for k in range(1, n-1)], colors, spread(L, 18), deck)
    xs = spread(L, 18)                                     # bulwark that rises to the bow
    for a, b in zip(xs, xs[1:]):
        for s in (-1, 1):
            (p, u), (q, v) = half(a, D), half(b, D); h = lambda x: .55+sheer*max(0, x/L*2)**2
            f = [(p, s*u, D), (q, s*v, D), (q+.1*max(0, b/L), s*v, D+h(b)), (p+.1*max(0, a/L), s*u, D+h(a))]
            m.face(f, (0, s, 0), colors[-1], GLOSS, smooth=True); m.face(f, (0, -s, 0), 'd5d8d6', smooth=True)
    body(m, D, half)
    m.save()

def tug(m, D, half):
    for s in (-1, 1):
        for x in range(-11, 12, 2): X, b = half(x, D); m.rings([[(x+.45*cos(a), s*(b+.1), D-.35+.45*sin(a)) for a in [k*pi/5 for k in range(10)]], [(x+.45*cos(a), s*(b+.4), D-.35+.45*sin(a)) for a in [k*pi/5 for k in range(10)]]], BLACK)
        m.box((-3.6, s*2.3, D+4.6), (1.1, 1, 4.4), 'd8812a'); m.box((-3.6, s*2.3, D+6.6), (1.2, 1.1, .7), BLACK)
    m.box((2, 0, D+1.4), (9, 6.4, 2.8), 'f2ede0', style=GLOSS); m.box((2.8, 0, D+4), (5.6, 5, 2.5), 'f2ede0', style=GLOSS); m.box((3, 0, D+6.6), (4, 4.2, 2.5), 'f2ede0', style=GLOSS)
    for s in (-1, 1): windows(m, -1.8, 5.8, s*3.22, D+1.8, 5, .6, .6, s); front_windows(m, 3+s*2.02, -2, 2, D+6.9, 5, .72, 1.2, s); windows(m, 1.2, 4.8, s*2.12, D+6.9, 4, .78, 1.2, s)
    m.box((3, 0, D+7.95), (4.6, 4.8, .16), 'd8812a'); lattice(m, 2, 0, D+8, D+13, .5, WHITE, 4, ((D+10.5, 1.1),)); radar(m, 3.4, 0, D+9.3, 1.8); m.box((2.3, 0, D+12.9), (.2, .2, .25), 'fff6e0', 0, LAMP)
    m.tower(-7.5, 0, [(D, 1), (D+1.3, 1)], STEEL, 14); m.beam((-9.6, -2, D), (-9.6, -2, D+1.7), .12, STEEL); m.beam((-9.6, 2, D), (-9.6, 2, D+1.7), .12, STEEL); m.beam((-9.6, -2, D+1.7), (-9.6, 2, D+1.7), .14, STEEL)
small('SM_Holownik', 28, 9.6, 2.1, ['7d2f2a', BLACK, '1f4f96', '1f4f96'], '6f4038', tug, sheer=1.1)
def pilot(m, D, half):
    m.box((.4, 0, D+1.2), (5.4, 3, 2.4), 'e4571b', style=GLOSS); m.box((.4, 0, D+2.5), (5.8, 3.3, .14), WHITE)
    for s in (-1, 1): windows(m, -1.6, 2.8, s*1.52, D+1.7, 4, .8, .75, s); front_windows(m, .4+s*2.72, -1.4, 1.4, D+1.7, 3, .82, .8, s); text(m, 'PILOT', (-3.6, s*half(-3.6, D)[1]+s*.05, D-.35), .7, (0, s, 0), (s, 0, 0), WHITE, wrap=half)
    lattice(m, -.6, 0, D+2.5, D+5.4, .3, WHITE, 3, ((D+4.3, .7),)); radar(m, .8, 0, D+3.4, 1.2); m.box((-.6, 0, D+5.5), (.2, .2, .25), 'fff6e0', 0, LAMP); rail(m, [(3.4, -1.5, D), (5.2, 0, D+.2), (3.4, 1.5, D)], 1)
small('SM_Pilot', 14.5, 4.4, 1.35, ['23272a', '23272a', '23272a', 'e4571b'], '8d979b', pilot, sheer=.4)
def cutter(m, D, half):
    m.box((-2.8, 0, D+1.2), (4.2, 3, 2.4), WHITE, style=GLOSS); m.box((-2.5, 0, D+2.5), (4.4, 3.3, .14), '1f5f9a')
    for s in (-1, 1): windows(m, -4.3, -1.2, s*1.52, D+1.6, 3, .6, .6, s); front_windows(m, -2.8+s*2.12, -1.3, 1.3, D+1.7, 3, .7, .7, s); m.beam((-6.6, s*1.7, D), (-6.6, s*1.7, D+3.6), .09, 'd8812a'); text(m, 'ŚWI-112', (4.4, s*half(4.4, D)[1]+s*.05, D-.4), .62, (.28, s, 0), (s, -.28, 0), WHITE, wrap=half)
    m.beam((-6.6, -1.7, D+3.6), (-6.6, 1.7, D+3.6), .1, 'd8812a'); m.beam((1.4, 0, D), (1.4, 0, D+7), .1, 'e2d9c2'); m.beam((1.4, 0, D+1.4), (-1.2, 0, D+5.6), .07, 'e2d9c2'); m.beam((1.4, 0, D+7), (7.6, 0, D+1.2), .02, BLACK, 4); m.beam((1.4, 0, D+7), (-6.6, 0, D+3.6), .02, BLACK, 4)
    m.beam((-5.7, -1.1, D+.9), (-5.7, 1.1, D+.9), .55, '2c8a6a', 10); m.box((4, 0, D+.35), (2.4, 1.6, .6), '9a6a3c'); m.box((1.4, 0, D+6.6), (.2, .2, .25), 'fff6e0', 0, LAMP)
    for i in range(6): m.box((3.2-i*.75, 1.1 if i % 2 else -1.1, D+.3), (.6, .45, .4), 'e07a2a' if i % 3 else '2f6da8')
small('SM_Kuter', 17, 5.4, 1.55, ['7d2f2a', '7d2f2a', '1f5f9a', '1f5f9a'], '7a5a44', cutter, sheer=1.)
def tour(m, D, half):
    m.box((-1, 0, D+1.3), (22, 6.8, 2.6), WHITE, style=GLOSS); m.box((-2, 0, D+2.7), (24, 7.4, .18), 'e7e9e6', top='4d7f8f')
    for s in (-1, 1): windows(m, -11.5, 9.5, s*3.43, D+1.5, 15, 1.1, 1.1, s); rail(m, [(-13.5, s*3.6, D+2.8), (2, s*3.6, D+2.8)], 1.05); text(m, 'ADMIRAŁ', (11.2, s*half(11.2, D)[1]+s*.05, D-.4), .9, (.2, s, 0), (s, -.2, 0), 'b5342c', wrap=half)
    m.box((4.8, 0, D+4), (4.4, 4.8, 2.4), WHITE, style=GLOSS); m.box((4.8, 0, D+5.3), (5.2, 5.4, .16), 'b5342c'); front_windows(m, 7.03, -2.2, 2.2, D+4.4, 5, .8, 1., 1)
    for s in (-1, 1): windows(m, 3, 6.6, s*2.43, D+4.4, 3, 1, 1, s)
    for x in range(-12, 2, 2):
        for y in (-2, 0, 2): m.box((x, y, D+3.2), (.5, 1.4, .08), '2f6da8'); m.box((x-.25, y, D+3.45), (.06, 1.4, .45), '2f6da8')
    for x in (-12, -5, 1): m.beam((x, -3.3, D+2.8), (x, -3.3, D+5), .04, WHITE, 4); m.beam((x, 3.3, D+2.8), (x, 3.3, D+5), .04, WHITE, 4)
    m.box((-5.6, 0, D+5.05), (14, 7, .1), 'f0e6cf'); m.beam((3, 0, D+5.3), (3, 0, D+10), .08, WHITE); m.box((3, 0, D+9.9), (.2, .2, .25), 'fff6e0', 0, LAMP)
small('SM_Wycieczkowy', 32, 7.8, 1.9, ['23395d', '23395d', WHITE, WHITE], '8b7a62', tour, sheer=.6)
def yacht(m, D, half):
    m.rings([[(a, b*s, z) for a, b, s in ((-2.6, -1, .9), (2.2, -1, .55), (2.2, 1, .55), (-2.6, 1, .9))] for z in (D, D+.42)], WHITE, GLOSS, smooth=False)
    for s in (-1, 1): m.face([(-1.8, s*.9, D+.1), (1.2, s*.66, D+.1), (1.0, s*.66, D+.33), (-1.8, s*.9, D+.33)], (0, s, .1), '20282e', GLASS); rail(m, [(-5, s*1.3, D), (0, s*1.6, D), (4.8, s*.35, D)], .6, 'cfd6d8')
    m.box((-3.8, 0, D+.1), (2, 1.5, .12), '9a7248'); m.tower(-4.4, 0, [(D, .05), (D+.9, .05)], STEEL, 6); m.beam((.7, 0, D), (.7, 0, D+14), .075, 'dfe3e4', 8); m.beam((.6, 0, D+1.4), (-4.2, 0, D+1.3), .06, 'dfe3e4', 6)
    for s in (-1, 1): m.beam((.7, 0, D+13.8), (.6, s*1.55, D), .012, STEEL, 3)
    m.beam((.7, 0, D+13.8), (5.3, 0, D+.2), .012, STEEL, 3); m.beam((.7, 0, D+13.8), (-5.2, 0, D+.2), .012, STEEL, 3); m.box((.7, 0, D+14), (.12, .12, .16), 'fff6e0', 0, LAMP)
small('SM_Jacht', 11, 3.5, 1.1, ['7d2f2a', '23395d', WHITE, WHITE], 'b59a72', yacht, transom=.6, sheer=.0)
m = Mesh('SM_Zagle')                           # sails of the yacht, separate so they vanish in port
def sail(a, b, c, belly):
    n = 9
    P = lambda u, v: tuple(a[i]*(1-u)+(b[i]*(1-v)+c[i]*v)*u+(belly*sin(pi*u)*sin(pi*v)**.8 if i == 1 else 0) for i in range(3))
    for i in range(n):
        for j in range(n):
            q = [P(i/n, j/n), P((i+1)/n, j/n), P((i+1)/n, (j+1)/n), P(i/n, (j+1)/n)]
            for s in (-1, 1): m.face(q[1:] if i == 0 else q, (0, s, 0), 'f5f3ec' if s > 0 else 'e9e7de', smooth=True)
sail((.55, 0, 14.6), (.55, 0, 2.6), (-4.2, .5, 2.5), .55); sail((.9, 0, 14.2), (5.2, 0, 1.5), (-.2, .9, 1.9), .7)
m.save()

# --- landmarks --------------------------------------------------------------------------------------
m = Mesh('SM_Mlyny')                           # Stawa Młyny, about 10 m tower, origin on the mole
m.tower(0, 0, [(-.6, 2.62), (1.35, 2.55)], '3b3f41', 32, ROCK); m.tower(0, 0, [(1.35, 2.42), (9.2, 1.86)], 'f3f2ec', 32)
m.tower(0, 0, [(9.2, 1.95), (9.5, 2.12), (9.62, 2.12)], 'e4e2d8', 32); m.tower(0, 0, [(9.62, 2.2), (9.74, 2.2), (11.1, .25), (11.3, .2)], '30383a', 32, SHEET)
m.beam((0, 0, 11.2), (0, 0, 13.4), .035, '30383a', 6); m.box((0, 0, 11.62), (.34, .34, .5), 'fff2cf', 0, LAMP)
for a, z, w, h in ((0, 1.35, .95, 2.1), (0, 5.2, .5, .7), (pi, 7.3, .5, .7), (pi/2, 4.1, .5, .7), (-pi/2, 6.2, .5, .7), (0, 8., .62, .62)):
    r = 2.44-(z+h/2-1.35)*.0713
    m.box((r*cos(a), r*sin(a), z+h/2), (.12, w+.22, h+.2), 'd9d7cd', a); m.box((r*cos(a)+.05*cos(a), r*sin(a)+.05*sin(a), z+h/2), (.12, w, h), '2b3336', a, GLASS if h < 1 else PLAIN)
m.save()
m = Mesh('SM_Smigi')                           # the lattice sails, turning about X at the hub
m.beam((-.55, 0, 0), (.25, 0, 0), .16, '4a5153', 10)
for k in range(4):
    a = pi/4+k*pi/2
    P = lambda r, t, d=0.: (.1+d, r*cos(a)-t*sin(a), r*sin(a)+t*cos(a))
    m.beam(P(0, 0), P(4.3, 0), .055, 'f3f2ec', 5)
    for t0, t1 in ((-.12, -.22), (.5, .86), (.24, .4)): m.beam(P(1.15, t0), P(4.3, t1), .03, 'f3f2ec', 4)
    for i in range(13): r = 1.15+i*.2625; f = i/12; m.beam(P(r, -.12-.1*f), P(r, .5+.36*f), .026, 'f3f2ec', 4)
m.save()

m = Mesh('SM_Latarnia')                        # Świnoujście lighthouse: 65 m of yellow brick, origin at its foot
Y, R, D_ = 'dcc093', '8f5240', '2c3234'
m.tower(0, 0, [(0, 6.1), (13.2, 5.35)], Y, 8, BRICK, turn=pi/8, smooth=False)
for z in (1.2, 4.6, 8.2): r = 6.12-z*.057; m.tower(0, 0, [(z, r+.06), (z+.5, r+.04)], R, 8, BRICK, turn=pi/8, smooth=False, caps=(True, True))
m.tower(0, 0, [(13.2, 5.5), (15.2, 6.6), (15.6, 6.9), (16.9, 6.9)], Y, 8, BRICK, turn=pi/8, smooth=False)
m.tower(0, 0, [(15.4, 6.97), (15.75, 6.97)], R, 8, BRICK, turn=pi/8, smooth=False)
for k in range(8):                             # arcaded corbels of the lower gallery
    a0 = k*pi/4
    for j in range(5):
        t = (j-2)*.98; x, y = 6.05*cos(a0)-t*sin(a0), 6.05*sin(a0)+t*cos(a0)
        m.box((x, y, 14.35), (.9, .3, 1.7), R, a0, BRICK)
    for j in range(4):
        t = (j-1.5)*1.25; m.box((6.45*cos(a0)-t*sin(a0), 6.45*sin(a0)+t*cos(a0), 17.25), (.35, .72, .7), Y, a0, BRICK)
m.tower(0, 0, [(16.9, 4.75), (19, 4.65)], R, 36, BRICK); m.tower(0, 0, [(19, 4.65), (53, 3.5)], Y, 36, BRICK)
for z in (19.6, 20.6, 51.2, 52.1): r = 4.65-(z-19)*.0338; m.tower(0, 0, [(z, r+.03), (z+.45, r+.02)], R, 36, BRICK, caps=(True, True))
m.tower(0, 0, [(53, 3.55), (55, 4.5), (55.5, 4.75), (56.7, 4.75)], Y, 36, BRICK); m.tower(0, 0, [(55.1, 4.8), (55.5, 4.82)], R, 36, BRICK, caps=(True, True))
for k in range(22): a = k*pi/11; m.box((4.15*cos(a), 4.15*sin(a), 54.2), (.75, .26, 1.5), R, a, BRICK); m.box((4.5*cos(a), 4.5*sin(a), 57), (.3, .7, .55), Y, a, BRICK)
for k, z in ((0, 24), (1, 30), (2, 36), (3, 42), (0, 48), (2, 22), (1, 46)): a = k*pi/2+pi; r = 4.66-(z-19)*.0338; m.box((r*cos(a), r*sin(a), z), (.14, .75, 1.35), '20272a', a, GLASS); m.box((r*cos(a), r*sin(a), z+.85), (.2, 1.05, .25), R, a, BRICK)
m.tower(0, 0, [(56.7, 2.7), (59.2, 2.7)], '5b4038', 24, BRICK); m.tower(0, 0, [(59.2, 3.6), (59.45, 3.6)], D_, 24, caps=(True, True))
rail(m, [(3.5*cos(k*pi/8), 3.5*sin(k*pi/8), 59.45) for k in range(16)], 1.05, D_, True, 9); rail(m, [(4.6*cos(k*pi/8), 4.6*sin(k*pi/8), 56.7) for k in range(16)], 1.1, D_, True, 9)
m.tower(0, 0, [(59.45, 1.9), (60.3, 1.9)], D_, 16)
m.tower(0, 0, [(60.3, 1.82), (63, 1.82)], '8fa3a8', 16, GLASS); m.tower(0, 0, [(60.6, .78), (61.1, .98), (62.2, .98), (62.7, .78)], 'fff0c8', 16, LAMP, caps=(True, True))
for k in range(16): a = k*pi/8; m.beam((1.88*cos(a), 1.88*sin(a), 60.3), (1.88*cos(a), 1.88*sin(a), 63), .045, D_, 4)
m.tower(0, 0, [(63, 2.2), (63.2, 2.2), (64.3, 1.1), (64.9, .5), (65.4, .42), (65.8, .1)], D_, 16, SHEET); m.beam((0, 0, 65.7), (0, 0, 68), .04, D_, 4)
def wing(cx, cy, L, W, H, yaw):                # the keeper's house: red brick with pale plaster panels
    c, s = cos(yaw), sin(yaw); T = lambda x, y, z: (cx+x*c-y*s, cy+x*s+y*c, z)
    for side in (-1, 1):
        m.face([T(-L/2, side*W/2, 0), T(L/2, side*W/2, 0), T(L/2, side*W/2, H), T(-L/2, side*W/2, H)], (-s*side, c*side, 0), R, BRICKHOUSE, [(0, 0), (round(L/3.2), 0), (round(L/3.2), 2), (0, 2)], .3)
        m.face([T(side*L/2, -W/2, 0), T(side*L/2, W/2, 0), T(side*L/2, W/2, H), T(side*L/2, 0, H+W*.42), T(side*L/2, -W/2, H)], (c*side, s*side, 0), R, BRICK)
        m.face([T(side*(L/2+.03), -W*.33, H-.6), T(side*(L/2+.03), W*.33, H-.6), T(side*(L/2+.03), 0, H+W*.28)], (c*side, s*side, 0), 'e6e0d0')
        m.face([T(-L/2-.7, side*(W/2+.7), H-.55), T(L/2+.7, side*(W/2+.7), H-.55), T(L/2+.7, 0, H+W*.45), T(-L/2-.7, 0, H+W*.45)], (-s*side*.4, c*side*.4, 1), '9a4631', TILE, [(0, 0), (L, 0), (L, W*.65), (0, W*.65)])
        for q in (-.3, 0, .3): m.box(T(L*q, side*(W/2+.04), H*.5), (2, .06, .5), 'e6e0d0', yaw)
wing(9.5, 0, 17, 10, 7.2, 0.); wing(-2, 10.5, 12, 8, 6.4, pi/2)
m.save()

# --- port equipment and street furniture --------------------------------------------------------------
for k, (A, B_) in enumerate((('d9982c', '6a7479'), ('3f6f8e', 'c9cdc9'))):
    m = Mesh('SM_Zuraw%d' % k)                 # level-luffing portal crane looking along +X
    for x in (-5, 5):
        for y in (-5, 5): m.beam((x, y, .6), (x*.45, y*.45, 13), .42, A, 6); m.box((x, y, .45), (2.4, .8, .9), BLACK)
        m.beam((x, -5, 1.4), (x, 5, 1.4), .3, A, 6); m.beam((-5, x, 5.2), (5, x, 5.2), .22, A, 4)
    m.box((0, 0, 13.2), (6, 6, 1), A); m.tower(0, 0, [(13.7, 2.2), (14.6, 2.2)], STEEL, 18)
    m.box((-2, 0, 17), (8.4, 4.4, 4.2), B_, style=SHEET); m.box((-2, 0, 19.2), (8.8, 4.8, .25), BLACK); m.box((2.9, 2.9, 16.4), (2.4, 1.7, 2.6), A); m.box((4.14, 2.9, 16.7), (.06, 1.5, 1.5), '20282e', 0, GLASS)
    for s in (-1, 1): m.beam((.5, s*1.8, 19), (-1.2, s*.5, 31), .26, A, 5); m.beam((-5.5, s*1.8, 19), (-1.2, s*.5, 31), .2, A, 5)
    m.box((-6.6, 0, 22.5), (3.6, 2.8, 2.4), '44494b')
    P = lambda t, y, z: (2.4+t*25, y*(1-.72*t), 18.6+t*17+z*(1-.75*t))
    for i in range(12):
        a, b = i/12, (i+1)/12
        for y in (-1.5, 1.5):
            m.beam(P(a, y, -.9), P(b, y, -.9), .13, A, 4); m.beam(P(a, y, .9), P(b, y, .9), .13, A, 4); m.beam(P(a, y, -.9), P(b, y, .9), .07, A, 4)
        m.beam(P(a, -1.5, .9), P(b, 1.5, .9), .06, A, 4); m.beam(P(a, -1.5, -.9), P(b, 1.5, -.9), .06, A, 4)
    tip = P(1, 0, 0); m.beam((-1.2, 0, 31), tip, .09, BLACK, 4); m.beam((-1.2, 0, 31), P(.55, 0, .6), .08, BLACK, 4)
    m.beam(tip, (tip[0], 0, 9), .05, BLACK, 4); m.box((tip[0], 0, 8.5), (.9, .6, 1.3), 'd8b023'); m.box((tip[0], 0, tip[2]+.5), (.35, .35, .4), 'ff2a18', 0, LAMP); m.box((-1.2, 0, 31.5), (.35, .35, .4), 'ff2a18', 0, LAMP)
    for y in (-1.6, 1.6): m.box((2.4, y, 15), (.5, .7, .4), 'ffe2ae', 0, LAMP)
    m.save()
for k, col in enumerate(('9c3b2e', '2d5f8a', '3f7d62', 'c98a2c', 'c9c8c0', '4c6672')):
    m = Mesh('SM_Skrzynia%d' % k); m.box((0, 0, 1.3), (6.06, 2.44, 2.59), col, 0, SHEET, k*.15)
    for x in (-3.03, 3.03):
        for y in (-1.2, 1.2): m.box((x, y, 1.3), (.16, .16, 2.6), col)
    m.save()
m = Mesh('SM_Lampa0')                          # promenade lamp, light towards +X
m.tower(0, 0, [(0, .16), (.9, .13), (.95, .07), (5.6, .055)], '2c3537', 10); m.beam((0, 0, 5.5), (1.1, 0, 6.1), .04, '2c3537', 6); m.beam((0, 0, 5.5), (-1.1, 0, 6.1), .04, '2c3537', 6)
for s in (-1, 1): m.tower(s*1.1, 0, [(5.96, .12), (6.02, .3), (6.2, .16), (6.28, .05)], '2c3537', 12); m.tower(s*1.1, 0, [(5.86, .16), (5.97, .24)], 'ffd9a0', 12, LAMP, caps=(True, False))
m.save()
m = Mesh('SM_Lampa1')                          # port mast with floodlights
lattice(m, 0, 0, 0, 21, .9, '8d979b', 11); m.box((0, 0, 21.2), (1.6, 4.4, .2), '8d979b')
for y in (-1.8, -.6, .6, 1.8): m.box((.8, y, 21.5), (.3, .8, .6), '3a4043'); m.box((.97, y, 21.45), (.05, .7, .5), 'ffd9a0', 0, LAMP)
m.save()
for k in range(3):
    m = Mesh('SM_Glaz%d' % k); rng = Random(k+5)
    bpy.ops.mesh.primitive_ico_sphere_add(subdivisions=2, radius=1); obj = bpy.context.object
    pts = [v.co*(.75+.5*noise.noise(v.co*1.1+Vector((k*7, 0, 0)))) for v in obj.data.vertices]
    for p in obj.data.polygons: q = [(pts[i].x*1.25, pts[i].y, pts[i].z*.75) for i in p.vertices]; m.face(q, tuple(sum(c[j] for c in q)/3 for j in range(3)), ('8b857a', '77736b', '9a9285')[k], ROCK, None, rng.random())
    bpy.data.objects.remove(obj); m.save()
m = Mesh('SM_Glaz3')                           # tetrapod
for d in ((0, 0, 1), (.943, 0, -.333), (-.471, .816, -.333), (-.471, -.816, -.333)): m.beam((0, 0, 0), tuple(1.55*t for t in d), .52, 'a9a69c', 10, .34, CONCRETE)
m.save()
for k, (col, lamp) in enumerate((('b92f27', 'ff2a18'), ('1f8a4c', '2bd66a'))):     # lateral buoys: 0 red can, 1 green cone
    m = Mesh('SM_Boja%d' % k)
    m.tower(0, 0, [(-.9, .9), (-.4, 1.25), (.65, 1.25), (.9, .9)], col, 20); lattice(m, 0, 0, .8, 3.5, .62, col, 3)
    m.box((0, 0, 2.2), (.06, 1.1, 1.2), col, pi/4); m.box((0, 0, 2.2), (.06, 1.1, 1.2), col, -pi/4); m.tower(0, 0, [(3.5, .5), (3.6, .5)], STEEL, 12, caps=(True, True)); m.tower(0, 0, [(3.6, .14), (3.95, .14)], lamp, 10, LAMP)
    m.tower(0, 0, [(4.05, .35), (4.7, .35)] if k == 0 else [(4.05, .42), (4.8, .02)], col, 14, caps=(True, True)); m.save()

# --- the beach in summer ------------------------------------------------------------------------------
STRIPES = (('e8542f', 'f6efe0'), ('2a7fb8', 'f6efe0'), ('f1b72c', 'f6efe0'), ('2f9c83', 'f6efe0'))
for k, (a, b) in enumerate(STRIPES):
    m = Mesh('SM_Parasol%d' % k); m.beam((0, 0, 0), (0, 0, 2.2), .025, 'e9e6dc', 6)
    for i in range(16):
        p, q = [(1.35*cos(t*pi/8), 1.35*sin(t*pi/8), 1.82) for t in (i, i+1)]; c = a if i//2 % 2 else b
        m.face([p, q, (0, 0, 2.3)], (p[0]+q[0], p[1]+q[1], 3), c); m.face([p, q, (0, 0, 2.26)], (0, 0, -1), c)
    m.face([(.4, -.5, .03), (2.3, -.5, .03), (2.3, .5, .03), (.4, .5, .03)], (0, 0, 1), a); m.save()
    m = Mesh('SM_Parawan%d' % k)               # the striped windbreak of every Polish beach
    for i in range(10):
        x = -2.5+i*.5; y = .5*sin(i*.6); y1 = .5*sin((i+1)*.6)
        for s in (-1, 1): m.face([(x, y+s*.01, .1), (x+.5, y1+s*.01, .1), (x+.5, y1+s*.01, .95), (x, y+s*.01, .95)], (0, s, 0), a if i % 2 else b)
        if i % 2 == 0: m.beam((x, y, -.2), (x, y, 1.15), .02, 'c9a66e', 4)
    m.save()
m = Mesh('SM_Kosz')                            # wicker beach chair
m.box((0, 0, .35), (.95, 1.25, .5), 'c9a163', 0, PAVERS); m.box((-.42, 0, 1.05), (.14, 1.25, 1.1), 'c9a163', 0, PAVERS); m.box((-.05, 0, 1.6), (.95, 1.3, .12), '2a7fb8')
for s in (-1, 1): m.box((-.05, s*.6, 1.05), (.8, .08, 1.1), 'c9a163', 0, PAVERS)
m.box((.1, 0, .64), (.7, 1.05, .1), 'f1ede2'); m.box((-.32, 0, 1.05), (.06, 1.05, .85), '2a7fb8'); m.save()

# --- birds --------------------------------------------------------------------------------------------
m = Mesh('SM_MewaTulow')                       # herring gull, 0.6 m long
m.rings([[(x, r*cos(a), z+r*.9*sin(a)) for a in [k*pi/5 for k in range(10)]] for x, r, z in ((-.30, .02, .02), (-.17, .055, .01), (0, .088, 0), (.13, .08, .015), (.20, .05, .045), (.25, .052, .065), (.30, .03, .06))], 'f4f5f4')
m.rings([[(x, r*cos(a), z+r*sin(a)) for a in [k*pi/3 for k in range(6)]] for x, r, z in ((.295, .022, .055), (.375, .006, .04))], 'e9b32c'); m.face([(-.28, -.02, .03), (-.28, .02, .03), (-.42, .09, .02), (-.42, -.09, .02)], (0, 0, 1), 'f4f5f4'); m.face([(-.28, -.02, .025), (-.28, .02, .025), (-.42, .09, .015), (-.42, -.09, .015)], (0, 0, -1), 'f4f5f4')
m.box((-.02, 0, .085), (.22, .1, .02), 'a9b4ba')
for s in (-1, 1): m.box((.26, s*.045, .08), (.015, .01, .015), BLACK)
m.save()
for s, name in ((-1, 'SM_MewaLewe'), (1, 'SM_MewaPrawe')):
    m = Mesh(name); line = [(0, .10, -.10, 0), (.22, .13, -.09, .035), (.42, .08, -.10, .03), (.58, -.02, -.14, .01), (.72, -.16, -.2, -.02)]
    for i, (p, q) in enumerate(zip(line, line[1:])):
        f = [(p[1], s*p[0], p[3]), (q[1], s*q[0], q[3]), (q[2], s*q[0], q[3]-.012), (p[2], s*p[0], p[3]-.012)]
        m.face(f, (0, 0, 1), '9fabb2' if i < 3 else '22272a', smooth=False); m.face([(a, b, c-.008) for a, b, c in f], (0, 0, -1), 'f1f3f3' if i < 3 else '3a4043')
    m.save()
m = Mesh('SM_Labedz')                          # mute swan afloat
m.rings([[(x, r*cos(a), z+r*.72*sin(a)) for a in [k*pi/6 for k in range(12)]] for x, r, z in ((-.62, .03, .30), (-.45, .16, .2), (-.1, .27, .14), (.25, .24, .14), (.45, .08, .2))], 'fbfbf8')
neck = [(.38, .2), (.5, .36), (.5, .56), (.43, .74), (.5, .88), (.6, .86)]
for (a, b), (c, d) in zip(neck, neck[1:]): m.beam((a, 0, b), (c, 0, d), .055, 'fbfbf8', 8, .05)
m.beam((.6, 0, .86), (.76, 0, .8), .04, 'e2762a', 6, .015); m.box((.61, 0, .88), (.06, .05, .05), BLACK)
for s in (-1, 1): m.rings([[(x, s*(.16+.09*sin(pi*t)), z+h*k) for k, h in ((0, 0), (1, .2*sin(pi*t)+.01), (1, .2*sin(pi*t)+.02))] for t, x, z in ((0.02, .3, .22), (.4, .0, .24), (.75, -.35, .26), (.98, -.6, .32))], 'ffffff')
m.save()

# --- cars and people from the CC0 packs ------------------------------------------------------------------
def linear(c):
    return tuple(max(0, min(1, (1.055*t**(1/2.4)-.055) if t > .0031308 else 12.92*t)) for t in c[:3])
def clear():
    for o in list(bpy.data.objects): bpy.data.objects.remove(o)
    for a in list(bpy.data.actions): bpy.data.actions.remove(a)
def paint_of(mat):
    for n in mat.node_tree.nodes:
        if n.type == 'BSDF_PRINCIPLED': return linear(n.inputs['Base Color'].default_value)
    return (.5, .5, .5)
def picture(mat):
    """Palette texture of the packs: returns a function from UV to colour, or None."""
    for n in mat.node_tree.nodes:
        if n.type == 'BSDF_PRINCIPLED' and n.inputs['Base Color'].is_linked:
            image = next((t.image for t in mat.node_tree.nodes if t.type == 'TEX_IMAGE' and t.image), None)
            if image:
                w, h = image.size; px = image.pixels[:]
                return lambda u, v: px[(int(v % 1*h)*w+int(u % 1*w))*4:][:3]
    return None

BODY = {'pickup': ((.31, .54, .67),), 'truck': ((.46, .48, .42), (.58, .62, .24))}      # body shades in the palette texture
for k, (pack, length) in enumerate((('suv', 4.55), ('car1', 4.35), ('car2', 4.4), ('pickup', 5.2), ('truck', 6.4), ('sport', 4.3))):
    if not (PACK/(pack+'.glb')).exists(): print('CITY missing', pack); continue
    clear(); bpy.ops.import_scene.gltf(filepath=str(PACK/(pack+'.glb'))); bpy.context.view_layer.update()
    parts = [o for o in bpy.data.objects if o.type == 'MESH' and not o.name.startswith('Icosphere')]
    pts = [o.matrix_world@v.co for o in parts for v in o.data.vertices]
    lo = Vector([min(p[i] for p in pts) for i in range(3)]); hi = Vector([max(p[i] for p in pts) for i in range(3)])
    front = [sum((o.matrix_world@v.co for v in o.data.vertices), Vector())/len(o.data.vertices) for o in parts if 'front' in o.name.lower()]
    mid = (lo+hi)/2; f = length/(hi.y-lo.y); way = -1 if front and front[0].y < mid.y else 1
    m = Mesh('SM_Auto%d' % k); names = set(); shades = {}
    for o in parts:
        mats = [s.material for s in o.material_slots]; pics = [picture(t) for t in mats]
        for p in o.data.polygons:
            q = [o.matrix_world@o.data.vertices[i].co for i in p.vertices]
            q = [((v.y-mid.y)*f*way, (v.x-mid.x)*f*way, (v.z-lo.z)*f) for v in q]
            n = (o.matrix_world.to_3x3()@p.normal); out = (n.y*way, n.x*way, n.z)
            mat = mats[p.material_index]; name = mat.name.lower(); names.add(mat.name); col, style = paint_of(mat), GLOSS
            if pics[p.material_index]:
                uv = [o.data.uv_layers.active.data[l].uv for l in p.loop_indices]
                col = tuple(pics[p.material_index](sum(t.x for t in uv)/len(uv), sum(t.y for t in uv)/len(uv))); shades[tuple(round(t, 2) for t in col)] = shades.get(tuple(round(t, 2) for t in col), 0)+p.area
            if 'window' in name or 'glass' in name: col, style = rgb('161c20'), GLASS
            elif 'headlight' in name: col, style = rgb('f4f0dc'), LAMP
            elif 'tail' in name: col, style = rgb('a3150f'), LAMP
            elif 'black' in name or 'grey' in name or 'gray' in name: style = PLAIN
            elif pics[p.material_index]:
                if any(sum(abs(a-b) for a, b in zip(col, body)) < .1 for body in BODY.get(pack, ())): col, style = rgb('ffffff'), TINT
            elif o is max(parts, key=lambda t: len(t.data.polygons)) and not any(t in name for t in ('yellow', 'orange', 'plate')): col, style = rgb('ffffff'), TINT
            m.face(q, out, col, style)
    print('CITY car', pack, sorted(names), 'front', way, sorted(shades.items(), key=lambda t: -t[1])[:12]); m.save()

def person(name, pack, height, girl=False):
    clear(); bpy.ops.import_scene.gltf(filepath=str(PACK/(pack+'.glb')))
    arm = next(o for o in bpy.data.objects if o.type == 'ARMATURE')
    parts = [o for o in bpy.data.objects if o.type == 'MESH' and not o.name.startswith('Icosphere')]
    print('CITY actions', pack, [a.name for a in bpy.data.actions][-6:]) if not any(a.name.endswith('Walk') for a in bpy.data.actions) else None
    action = next(a for a in bpy.data.actions if a.name.endswith('Walk') or a.name.endswith('Walking'))
    arm.animation_data_create(); arm.animation_data.action = action
    if getattr(action, 'slots', None): arm.animation_data.action_slot = action.slots[0]
    for t in list(arm.animation_data.nla_tracks): t.mute = True
    a, b = action.frame_range; N = 12; frames = []
    for i in range(N):
        bpy.context.scene.frame_set(int(a+(b-a)*i/N), subframe=(a+(b-a)*i/N) % 1)
        dg = bpy.context.evaluated_depsgraph_get(); snap = []
        for o in parts:
            e = o.evaluated_get(dg); me = e.to_mesh(); snap += [e.matrix_world@v.co for v in me.vertices]; e.to_mesh_clear()
        frames.append(snap)
    faces, cols, kinds, base = [], [], [], 0
    pics = {t.name: picture(t) for o in parts for t in [q.material for q in o.material_slots]}
    for o in parts:
        for p in o.data.polygons:
            mat = o.material_slots[p.material_index].material; n = mat.name.lower()
            col = paint_of(mat)
            if pics[mat.name]:
                uv = [o.data.uv_layers.active.data[l].uv for l in p.loop_indices]; col = tuple(pics[mat.name](sum(t.x for t in uv)/len(uv), sum(t.y for t in uv)/len(uv)))
            faces.append([base+i for i in p.vertices]); cols.append(col)
            kinds.append(0 if any(t in n for t in ('skin', 'eye', 'hair', 'brow', 'sock', 'brown', 'earring')) and 'light' not in n else 1 if 'body' in o.name.lower() or 'shirt' in n else 2)
        base += len(o.data.vertices)
    mean = [sum((f[i] for f in frames), Vector())/N for i in range(base)]
    C = [sum((frames[k][i]*cos(2*pi*k/N) for k in range(N)), Vector())*2/N for i in range(base)]
    S = [sum((frames[k][i]*sin(2*pi*k/N) for k in range(N)), Vector())*2/N for i in range(base)]
    lo = min(p.z for p in mean); f = height/(max(p.z for p in mean)-lo); cx = sum(p.x for p in mean)/base; cy = sum(p.y for p in mean)/base
    # The pack looks along -Y in Blender. Game: X forward, Y starboard; glTF export wants Y to port.
    T = lambda v: (-v.y*f, v.x*f, v.z*f)
    pos = [((-(p.y-cy))*f, (p.x-cx)*f, (p.z-lo)*f) for p in mean]
    mesh = bpy.data.meshes.new(name); mesh.from_pydata(pos, [], faces); mesh.validate(verbose=False)
    sets = [mesh.uv_layers.new(name='U%d' % i) for i in range(4)]
    paint = mesh.color_attributes.new('Col', 'FLOAT_COLOR', 'CORNER'); mesh.color_attributes.active_color = paint
    for p in mesh.polygons:
        p.use_smooth = True
        for l in p.loop_indices:
            v = mesh.loops[l].vertex_index; c, s = T(C[v]), T(S[v])
            for layer, uv in zip(sets, ((c[0], c[1]), (c[2], s[0]), (s[1], s[2]), (kinds[p.index], 0))): layer.data[l].uv = (uv[0], 1-uv[1])
            paint.data[l].color = (*plain(cols[p.index]), 1)
    obj = bpy.data.objects.new(name, mesh); bpy.context.scene.collection.objects.link(obj)
    bpy.ops.object.select_all(action='DESELECT'); obj.select_set(True); bpy.context.view_layer.objects.active = obj
    import bmesh        # the packs split every flat face: weld first, or the decimation tears the body apart
    bm = bmesh.new(); bm.from_mesh(mesh); bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=2e-4); bm.to_mesh(mesh); bm.free()
    mod = obj.modifiers.new('Light', 'DECIMATE'); mod.ratio = min(1, 2000/max(1, len(faces)*1.7)); bpy.ops.object.modifier_apply(modifier='Light')
    mat = bpy.data.materials.get('People') or bpy.data.materials.new('People'); mesh = obj.data; mesh.materials.clear(); mesh.materials.append(mat)
    bpy.ops.export_scene.gltf(filepath=str(OUT/(name+'.glb')), export_format='GLB', use_selection=True, export_yup=True, export_vertex_color='ACTIVE', export_all_vertex_colors=False, export_tangents=False)
    print('CITY', name, pack, len(mesh.polygons), 'faces, stride', round(max(hypot(*T(c)) for c in C), 2), action.name)
for k, (pack, height) in enumerate((('casual', 1.80), ('wom1', 1.68), ('hoodie', 1.78), ('wom2', 1.66), ('beach', 1.80), ('wom4', 1.70))):
    if (PACK/(pack+'.glb')).exists(): person('SM_Czlowiek%d' % k, pack, height)
print('CITY harbour ready')
