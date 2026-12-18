"""Świnoujście as seen from the river: buildings, streets, quays, breakwaters and the plant list.

blender -b --factory-startup --python-exit-code 1 -P Tools/build_city.py
Reads Art/City/swinoujscie.json (© OpenStreetMap contributors, ODbL 1.0, see Tools/city_data.py) and the
game's own shoreline. Writes BuildLocal/City/SM_City_*.glb, one mesh per 420 m cell, and
Content/Data/Swina.city, a plain list of everything Unreal places as instances.
Facades are interpretations: only outlines, heights and roof shapes come from the map.
"""
import json, struct, sys
from collections import defaultdict
from math import cos, sin, pi, hypot, atan2, floor
from pathlib import Path
from random import Random
sys.path.insert(0, str(Path(__file__).resolve().parent))
from city_mesh import *

ROOT = Path(__file__).resolve().parents[1]
CELL, GROUND = 420., 1.55
SOUTH, NORTH, WEST, EAST = -3330, 260, -2950, 1150
data = json.loads((ROOT/'Art/City/swinoujscie.json').read_text('utf-8'))
rng = Random(1765)
things = []                                   # lines of Swina.city
cells = {}

def cell(x, y):
    k = (floor(x/CELL), floor(y/CELL))
    if k not in cells: cells[k] = Mesh('SM_City_%d_%d' % (k[0]+20, k[1]+20), ((k[0]+.5)*CELL, (k[1]+.5)*CELL, 0))
    return cells[k]

# --- shoreline and land cover -------------------------------------------------------------------
raw = (ROOT/'Content/Data/Swina.nav').read_bytes()
count, marks = struct.unpack_from('<II', raw, 4)
edges = [struct.unpack_from('<4h', raw, 20+8*i) for i in range(count)]
trail = [struct.unpack_from('<2h', raw, 20+8*count+4*i) for i in range(marks)]
rows = defaultdict(list)
for e in edges:
    for k in range(int(min(e[0], e[2])//64), int(max(e[0], e[2])//64)+1): rows[k].append(e)

def wet(x, y):
    water = True
    for a, b, c, d in rows[int(x//64)]:
        if (a > x) != (c > x) and y < b+(x-a)*(d-b)/(c-a): water = not water
    return water

near_shore = defaultdict(list)
for (a, b, c, d) in edges:
    n = int(hypot(c-a, d-b)/6)+1
    for j in range(n+1):
        x, y = a+(c-a)*j/n, b+(d-b)*j/n
        near_shore[int(x//40), int(y//40)].append((x, y))

def shore(x, y, reach=80):
    best, r = reach, int(reach//40)+1
    i, j = int(x//40), int(y//40)
    for u in range(-r, r+1):
        for v in range(-r, r+1):
            for a, b in near_shore.get((i+u, j+v), ()):
                best = min(best, hypot(x-a, y-b))
    return best

covers = {}
raw = (ROOT/'Content/Data/Swina.map3').read_bytes()
at = 8
for _ in range(struct.unpack_from('<I', raw, 4)[0]):
    r, g, b, tier, n, m = struct.unpack_from('<4BII', raw, at); at += 12
    p = struct.unpack_from('<%dh' % (3*n), raw, at); at += 6*n
    q = struct.unpack_from('<%dH' % m, raw, at); at += 2*m
    name = {(0xee, 0xd4, 0x9e): 'sand', (0x43, 0x6d, 0x58): 'wood'}.get((r, g, b))
    if not name: continue
    grid = covers.setdefault(name, defaultdict(list))
    for i in range(0, m, 3):
        t = [(p[3*k], -p[3*k+1]) for k in q[i:i+3]]
        if abs(area(t)) < .5: continue
        for u in range(int(min(a[0] for a in t)//200), int(max(a[0] for a in t)//200)+1):
            for v in range(int(min(a[1] for a in t)//200), int(max(a[1] for a in t)//200)+1): grid[u, v].append(t)

def cover(name, x, y):
    return any(inside(x, y, t) for t in covers[name].get((int(x//200), int(y//200)), ()))

def eastern(x, y):
    """Which bank: compare with the fairway."""
    def gap(i):
        (a, b), (c, d) = trail[i], trail[i+1]
        t = max(0, min(1, ((x-a)*(c-a)+(y-b)*(d-b))/((c-a)**2+(d-b)**2)))
        return hypot(x-a-(c-a)*t, y-b-(d-b)*t)
    (a, b), (c, d) = (lambda i: (trail[i], trail[i+1]))(min(range(len(trail)-1), key=gap))
    return (c-a)*(y-b)-(d-b)*(x-a) < 0

def west_mole(x, y): return -720 < x < -395 and -200 < y < -40
def east_mole(x, y): return -1020 < x < 240 and -160 < y < 330
def seaside(x, y): return x > -1000 and y < -760      # the bathing beach west of the breakwater
BERTHS = [(-2537, -1578.5), (-2536.5, -1493.5), (-2695.7, -852), (-2718.7, -859)]

# --- buildings ----------------------------------------------------------------------------------
PLASTER = ['efe3c8', 'f2ead8', 'e8d3a8', 'e9c9a4', 'f0d9b8', 'dfe6da', 'f4efe6', 'e6b99a', 'd9c79c', 'f3e2a9', 'c9d8dd', 'e3a98c', 'f6f2ea', 'd8d2c4']
BLOCKS = ['f0e2c4', 'f3ece0', 'f1d7a6', 'e9e6dd', 'efcfb6', 'dfe7e6', 'f2e7b8']
ACCENT = ['b4552f', 'd98a3d', 'a8413c', '5f8a99', 'c9a227', '7c9c6a']
ROOFS = ['b4532f', 'a4492c', 'bd6038', '9c4a35', 'b85a3b', '8d4433']
SHEETS = ['8fa1aa', 'c9d0d2', '5c7f95', 'b6b9b2', '7b8c8a', 'd8d6cc', '466b86']
DARK, TRIM = '3a4247', 'ece8df'
solid = defaultdict(list)                     # footprints by 40 m squares, for the plants

def occupied(x, y, gap=0.):
    for p in solid.get((int(x//40), int(y//40)), ()):
        if inside(x, y, p): return True
        if gap and min(hypot(x-a[0], y-a[1]) for a in p) < gap: return True
    return False

def blind(poly, i):
    """A gable: a short wall between two long ones. Every other wall of a block has windows."""
    L = [hypot(poly[j % len(poly)][0]-poly[j % len(poly)-1][0], poly[j % len(poly)][1]-poly[j % len(poly)-1][1]) for j in (i-1, i, i+1)]
    return L[1] < 14 and min(L[0], L[2]) > 1.25*L[1]

def walls(m, poly, z0, levels, high, col, style, seed, bay):
    """Facade in bays and storeys, so windows always meet the corners of the wall."""
    sign = 1 if area(poly) > 0 else -1
    for i in range(len(poly)):
        a, b = poly[i-1], poly[i]
        L = hypot(b[0]-a[0], b[1]-a[1])
        if L < .05: continue
        out = (sign*(b[1]-a[1])/L, -sign*(b[0]-a[0])/L, 0)
        n = max(1, round(L/bay))
        kind = style if L > 2.2 else PLAIN
        if kind == PANEL and levels >= 5 and blind(poly, i): kind = PLAIN                 # blind gable of a block
        u, v = (n, levels) if kind != PLAIN else (L, levels*high)
        m.face([(*a, z0), (*b, z0), (*b, z0+levels*high), (*a, z0+levels*high)], out, col, kind, [(0, 0), (u, 0), (u, v), (0, v)], seed)
        yield a, b, L, out, 0 if style == PANEL and kind == PLAIN else n

def gable(m, c, u, w, h, z, rise, col, wall, hip=0., over=.45, style=PLAIN, seed=0., skin=TILE):
    """Pitched roof over a rectangle. hip is the length the ridge loses at each end."""
    v = (-u[1], u[0])
    P = lambda s, t, k: (c[0]+u[0]*s+v[0]*t, c[1]+u[1]*s+v[1]*t, k)
    drop = rise*over/h
    W, H, e = w+over*(1 if hip else .6), h+over, z-drop
    r = w-hip if hip else W
    slope = hypot(H, rise+drop)
    for side in (-1, 1):
        m.face([P(-W, side*H, e), P(W, side*H, e), P(r, 0, z+rise), P(-r, 0, z+rise)], (v[0]*side*.3, v[1]*side*.3, 1), col, skin, [(-W, 0), (W, 0), (r, slope), (-r, slope)], seed)
        m.face([P(-W, side*H, e-.16), P(W, side*H, e-.16), P(W, side*H, e), P(-W, side*H, e)], (v[0]*side, v[1]*side, 0), TRIM)
        if hip: m.face([P(side*W, -H, e), P(side*W, H, e), P(side*r, 0, z+rise)], (u[0]*side, u[1]*side, .6), col, skin, [(-H, 0), (H, 0), (0, slope)], seed)
        else:
            m.face([P(side*w, -h, z), P(side*w, h, z), P(side*w, 0, z+rise)], (u[0]*side, u[1]*side, 0), wall, style)
            for s in (-1, 1): m.face([P(side*W, s*H, e), P(side*w, s*H, e), P(side*w, 0, z+rise), P(side*W, 0, z+rise)], (0, 0, -1), DARK)
    m.face([P(-W, -H, e-.16), P(W, -H, e-.16), P(W, H, e-.16), P(-W, H, e-.16)], (0, 0, -1), TRIM)

SPECIAL = {'water tower': (-2278, -995), 'church': (-2207, -1916), 'radisson': (-1171, -1316), 'hilton': (-1105, -1304)}
made = defaultdict(int)
for kind, levels, height, attic, shape, dist, poly in data['buildings']:
    poly = tidy(poly)
    if len(poly) < 3 or abs(area(poly)) < 9: continue
    cx, cy = sum(p[0] for p in poly)/len(poly), sum(p[1] for p in poly)/len(poly)
    size, east = abs(area(poly)), eastern(cx, cy)
    near = min(SPECIAL, key=lambda k: hypot(cx-SPECIAL[k][0], cy-SPECIAL[k][1]))
    special = near if hypot(cx-SPECIAL[near][0], cy-SPECIAL[near][1]) < 22 else ''
    if hypot(cx+1547, cy-260) < 30 or hypot(cx+1692, cy+423) < 26 or hypot(cx+422, cy+170) < 20: continue      # modelled separately
    for i in range(int(min(p[0] for p in poly)//40), int(max(p[0] for p in poly)//40)+1):
        for j in range(int(min(p[1] for p in poly)//40), int(max(p[1] for p in poly)//40)+1): solid[i, j].append(poly)
    if special == 'water tower': continue
    m, seed = cell(cx, cy), rng.random()
    (c, u, w, h, fill) = rect(poly)
    turn = atan2(u[1], u[0])
    boxy = fill > .86 and len(poly) <= 8
    hall = hypot(cx+2707, cy+845) < 14                          # Warszów landing: cars drive to the ferries under this roof
    if hall and kind != 'transportation': continue
    if hall or kind == 'roof' or kind == 'veranda' and size > 60:       # canopies: a slab on posts
        z = 7.2 if hall else 5.6 if size > 250 else 3.4
        m.prism(poly, GROUND+z, GROUND+z+.35, 'd9dcd9', PLAIN, seed, 'b9bfbe'); m.slab(poly, GROUND+z, 'a9afb0', PLAIN, 0, -1)
        v = (-u[1], u[0])
        if hall:
            m.box((c[0], c[1], GROUND+.05), (2*w+2, 2*h+9, .1), '74767a', turn, ASPHALT)
            m.prism(poly, GROUND+z-.5, GROUND+z+.7, '2f5f86', PLAIN, seed)
        for s in (-.985, .04, .985) if hall else (-.88, 0, .88) if w > 9 else (-.85, .85):
            for t in (-.8, .8):
                x, y = c[0]+u[0]*w*s+v[0]*h*t, c[1]+u[1]*w*s+v[1]*h*t
                if inside(x, y, poly): m.beam((x, y, GROUND), (x, y, GROUND+z), .14, '4a6f8f' if size > 250 else '8b9396')
        made['canopy'] += 1
        continue
    minor = kind in ('garage', 'garages', 'shed', 'outbuilding', 'service', 'hut', 'greenhouse', 'toilets', 'kiosk', 'veranda', 'carport') or size < 45
    works = kind in ('industrial', 'warehouse', 'hangar', 'transportation') or (east and size > 1400 and levels < 4) or (cy > 60 and cx < -1400 and size > 260 and levels < 2)
    if minor and levels < 2:
        z = rng.uniform(2.6, 3.3)
        col = rng.choice(['b9b4a8', 'd5cdbd', 'c7b49a', '9aa0a0', 'a8846a'])
        m.prism(poly, 1.2, GROUND+z, col, PLAIN, seed)
        if boxy and h > 1.6 and rng.random() < .5: gable(m, c, u, w, h, GROUND+z, h*.45, rng.choice(ROOFS+['6b6f70']), col, over=.25, seed=seed)
        else: m.prism(poly, GROUND+z, GROUND+z+.2, '6d7375', PLAIN, seed, '565c5f', CONCRETE)
        made['minor'] += 1
        continue
    if works:
        z = height if height > 4 else rng.uniform(7, 10.5) if size > 900 else rng.uniform(4.5, 6.5)
        col = rng.choice(SHEETS)
        for _ in walls(m, poly, GROUND, 1, z, col, SHED, seed, 6.): pass
        m.prism(poly, 1.2, GROUND+.02, '8c8c86', CONCRETE, seed)
        if boxy and h > 4: gable(m, c, u, w, h, GROUND+z, min(3.2, h*.16), 'a9b1b3' if seed < .6 else '6c8798', col, over=.2, style=SHEET, seed=seed, skin=SHEET)
        else: m.prism(poly, GROUND+z, GROUND+z+.5, DARK, PLAIN, seed); m.slab(poly, GROUND+z+.3, '8f9697', CONCRETE, seed)
        made['works'] += 1
        continue
    if not levels: levels = 2 if size < 300 else 3
    levels = int(max(1, round(levels)))
    if height > 15 and levels < 4: levels = int(height/3)
    if special in ('radisson', 'hilton'): levels = max(levels, 14)
    if kind == 'church' or special == 'church':
        z = 13 if size > 250 else 8
        brick = '8d4a34' if cx < -1500 else 'b98a6a'
        for _ in walls(m, poly, GROUND, 2, z/2, brick, BRICKHOUSE, seed, 5.): pass
        if fill > .55: gable(m, c, u, w*.97, h*.8, GROUND+z, h*1.15, '6e3b2c', brick, over=.3, style=BRICK, seed=seed)
        else: m.slab(poly, GROUND+z, '6e3b2c', TILE)
        if special == 'church':                # the slim spire over the roofs of the centre
            x, y = c[0]-u[0]*w*.9, c[1]-u[1]*w*.9
            m.box((x, y, GROUND+15), (8, 8, 30), brick, turn, BRICK)
            m.tower(x, y, [(GROUND+30, 5.2), (GROUND+33, 3.5), (GROUND+62, .1)], '39474b', 8, SHEET, smooth=False)
            for q in range(4):
                a = turn+pi/4+q*pi/2
                m.tower(x+5*cos(a), y+5*sin(a), [(GROUND+29, .9), (GROUND+31, .9), (GROUND+36, .05)], '39474b', 6, SHEET, smooth=False)
        made['church'] += 1
        continue
    modern = levels >= 6 and cx > -1700 or kind == 'hotel' and levels >= 5 or special in ('radisson', 'hilton')
    block = not modern and levels >= 5 or kind in ('school', 'hospital', 'office', 'public', 'civic', 'university') and levels >= 3
    high = 3.15 if modern else 2.85 if block else 3.3 if not east and levels >= 3 else 3.
    top = GROUND+.3+levels*high
    m.prism(poly, 1.2, GROUND+.3, '8f8a80' if not modern else '7d8488', CONCRETE, seed)
    if modern or block:
        col = rng.choice(['f4f2ec', 'eceae3', 'f1ebe0', 'dfe3e3']) if modern else rng.choice(BLOCKS)
        accent = rng.choice(ACCENT)
        for a, b, L, out, n in walls(m, poly, GROUND+.3, levels, high, col, MODERN if modern else PANEL, seed, 3.6 if modern else 3.1):
            ux, uy, yaw = (b[0]-a[0])/L, (b[1]-a[1])/L, atan2(b[1]-a[1], b[0]-a[0])
            if not n or L < (8 if block else 12) or dist > 900:
                if block and not n and L > 5:       # coloured gable stripe
                    q = [(a[0]+ux*t+out[0]*.03, a[1]+uy*t+out[1]*.03) for t in (.22*L, .78*L)]
                    m.face([(*q[0], GROUND+3), (*q[1], GROUND+3), (*q[1], top-1.2), (*q[0], top-1.2)], out, accent)
                continue
            for i in range(1, n, 2) if block else [0]:
                if block and n > 5 and i % 4 == 3: continue
                s, wide = ((i+.5)*L/n, 2.7) if block else (L/2, L-1.2)
                for k in range(1, levels):
                    z = GROUND+.3+k*high
                    m.box((a[0]+ux*s+out[0]*.62, a[1]+uy*s+out[1]*.62, z-.08), (wide, 1.24, .16), 'dcdad2' if block else 'f2f1ec', yaw)
                    at = (a[0]+ux*s+out[0]*1.22, a[1]+uy*s+out[1]*1.22, z+.51)
                    if block: m.box(at, (wide, .06, 1.02), accent if seed > .55 else col, yaw)
                    else: m.box(at, (wide, .05, 1.02), '6f8c98', yaw, GLASS)
        rim = inset(poly, .3)
        m.prism(poly, top, top+.7, accent if block and seed > .5 else col, PLAIN, seed)
        if rim:
            m.prism(rim, top+.15, top+.7, col, PLAIN)
            m.slab(poly, top+.15, '5d6366', CONCRETE, seed)
        else: m.slab(poly, top+.7, '5d6366', CONCRETE)
        for s in ((-.5, .1) if w > 16 else (0,)):      # lift houses
            x, y = c[0]+u[0]*w*s, c[1]+u[1]*w*s
            if inside(x, y, poly): m.box((x, y, top+1.8), (5.2, min(4.2, h*1.2), 3.4), accent if seed > .5 and block else 'd9d6ce', turn)
        made['modern' if modern else 'block'] += 1
        continue
    col = rng.choice(PLASTER) if rng.random() < .87 else '9c5a40'
    for a, b, L, out, n in walls(m, poly, GROUND+.3, levels, high, col, HOUSE if col != '9c5a40' else BRICKHOUSE, seed, 2.7 if levels >= 3 else 3.2):
        if levels >= 3 and L > 5:                       # cornice and string course
            for z, d, t in ((top-.15, .38, .34), (GROUND+.3+high, .12, .18)):
                m.box(((a[0]+b[0])/2+out[0]*d/2, (a[1]+b[1])/2+out[1]*d/2, z), (L+d, d, t), TRIM, atan2(b[1]-a[1], b[0]-a[0]))
    roof = rng.choice(ROOFS)
    flat = shape == 'flat' or size > 1500 and not boxy
    if not flat and boxy:
        rise = min(5.5, h*rng.uniform(.62, .85))
        hip = h*.9 if shape in ('hipped', 'pyramidal', 'half-hipped') or seed < .3 else 0
        gable(m, c, u, w, h, top, rise, roof, col, min(hip, w*.98), seed=seed)
        v = (-u[1], u[0])
        for i in range(int(w//4)):                       # dormers and chimneys
            s, side = -w+4+i*8+rng.uniform(-1, 1), rng.choice((-1, 1))
            if abs(s) > w-2: continue
            x, y = c[0]+u[0]*s+v[0]*h*.45*side, c[1]+u[1]*s+v[1]*h*.45*side
            if levels >= 2 and rng.random() < .7:
                m.box((x, y, top+rise*.55+.35), (1.7, 2.2, 1.5), TRIM, turn)
                m.box((x+v[0]*side*1.12, y+v[1]*side*1.12, top+rise*.55+.35), (1.1, .06, 1.), DARK, turn, GLASS)
                m.box((x, y, top+rise*.55+1.16), (2., 2.5, .14), roof, turn, TILE)
            else: m.box((c[0]+u[0]*s, c[1]+u[1]*s, top+rise+.5), (.7, .6, 1.9), '8d5341', turn, BRICK)
    else:
        ring = None if flat else inset(poly, 3.4) or inset(poly, 1.9)
        if ring:                                        # mansard with a flat crown on irregular plans
            sign = 1 if area(poly) > 0 else -1
            for i in range(len(poly)):
                a, b, q, p = poly[i-1], poly[i], ring[i], ring[i-1]
                L = hypot(b[0]-a[0], b[1]-a[1])
                m.face([(*a, top), (*b, top), (*q, top+2.9), (*p, top+2.9)], (sign*(b[1]-a[1])/L, -sign*(b[0]-a[0])/L, 1), roof, TILE, [(0, 0), (L, 0), (L, 4.2), (0, 4.2)], seed)
            m.slab(ring, top+2.9, '6d5048', CONCRETE)
        else:
            m.prism(poly, top, top+.55, TRIM, PLAIN, seed); m.slab(poly, top+.3, '666b6c', CONCRETE)
        for _ in range(2):
            x, y = c[0]+u[0]*w*rng.uniform(-.6, .6), c[1]+u[1]*w*rng.uniform(-.6, .6)
            if inside(x, y, poly): m.box((x, y, top+(3.4 if ring else 1)), (.8, .7, 1.8), '8d5341', 0, BRICK)
    made['house'] += 1
print('CITY buildings', dict(made))

# --- streets ------------------------------------------------------------------------------------
LOOK = dict(rail=('6d655c', ROCK, 0), path=('a9977b', SAND, 1), footway=('b9b2a6', PAVERS, 2), cycleway=('a5645a', ASPHALT, 3), pedestrian=('c3b9a9', PAVERS, 4),
            service=('6a6c6e', ASPHALT, 5), living_street=('a79b90', PAVERS, 6), residential=('66696c', ASPHALT, 7), unclassified=('66696c', ASPHALT, 7), tertiary=('5f6265', ASPHALT, 8),
            primary=('5a5d60', ASPHALT, 9), trunk=('5a5d60', ASPHALT, 9))
street = defaultdict(list)

def on_street(x, y, gap):
    for (a, b, c, d, w) in street.get((int(x//40), int(y//40)), ()):
        L2 = (c-a)**2+(d-b)**2
        t = max(0, min(1, ((x-a)*(c-a)+(y-b)*(d-b))/L2)) if L2 else 0
        if hypot(x-a-(c-a)*t, y-b-(d-b)*t) < w/2+gap: return True
    return False

drives = []
for kind, width, line in data['roads']:
    col, style, rank = LOOK[kind]
    z = GROUND+.035+rank*.012
    pts = [tuple(line[0])]
    for p in line[1:]:
        if hypot(p[0]-pts[-1][0], p[1]-pts[-1][1]) > .8: pts.append(tuple(p))
    if len(pts) < 2: continue
    side = []
    for i, p in enumerate(pts):
        a, b = pts[max(0, i-1)], pts[min(len(pts)-1, i+1)]
        L = hypot(b[0]-a[0], b[1]-a[1]) or 1
        side.append((-(b[1]-a[1])/L*width/2, (b[0]-a[0])/L*width/2))
    for i in range(len(pts)-1):
        (a, b), (c, d) = pts[i], pts[i+1]
        L = hypot(c-a, d-b)
        for k in range(int(min(a, c)//40)-1, int(max(a, c)//40)+2):
            for j in range(int(min(b, d)//40)-1, int(max(b, d)//40)+2): street[k, j].append((a, b, c, d, width))
        if wet((a+c)/2, (b+d)/2): continue
        s, t = side[i], side[i+1]
        m = cell((a+c)/2, (b+d)/2)
        m.face([(a-s[0], b-s[1], z), (c-t[0], d-t[1], z), (c+t[0], d+t[1], z), (a+s[0], b+s[1], z)], (0, 0, 1), col, style)
        if rank >= 7 and L > 8:                          # broken centre line
            for q in range(int(L//9)):
                f = (q*9+4)/L
                m.box((a+(c-a)*f, b+(d-b)*f, z+.008), (3., .13, .012), 'e6e6e0', atan2(d-b, c-a), skip='-z')
        if rank in (5, 7) and L > 9:                     # kerb-side parking
            for q in range(int(L//6.2)):
                if rng.random() > (.34 if rank == 7 else .16): continue
                o, f = rng.choice((-1, 1)), (q*6.2+4)/L
                x, y = a+(c-a)*f+s[0]*o*1.28, b+(d-b)*f+s[1]*o*1.28
                if occupied(x, y, 2.4) or wet(x, y) or shore(x, y, 12) < 9: continue
                yaw = atan2(d-b, c-a)*180/pi+(180 if o < 0 else 0)+rng.uniform(-2, 2)
                things.append('car %d %.1f %.1f %.2f %.1f' % (rng.choice((0, 0, 1, 1, 2, 2, 3, 4, 5)), x, y, GROUND+.09, yaw))
        if rank == 2 and L > 30 and rng.random() < .3: things.append('walk %.1f %.1f %.1f %.1f' % (a, b, c, d))
    if rank == 8: drives.append(pts)
seen = set()
for pts in drives:
    key = tuple(pts[0]+pts[-1])
    length = sum(hypot(pts[i+1][0]-pts[i][0], pts[i+1][1]-pts[i][1]) for i in range(len(pts)-1))
    if key in seen or length < 90: continue
    seen.add(key)
    things.append('drive '+' '.join('%.0f %.0f' % p for p in pts))

# --- quays, breakwaters, beaches ----------------------------------------------------------------
quay, lamps, rocks, walks, last = [], 0, 0, [], None

def inland_side(a, b, c, d):
    L = hypot(c-a, d-b); n = (-(d-b)/L, (c-a)/L); x, y = (a+c)/2, (b+d)/2
    return n if not wet(x+n[0]*1.2, y+n[1]*1.2) else (-n[0], -n[1])

def sandy(a, b, c, d):
    x, y, n = (a+c)/2, (b+d)/2, inland_side(a, b, c, d)
    return not west_mole(x, y) and not east_mole(x, y) and (seaside(x, y) or cover('sand', x+n[0]*7, y+n[1]*7))
# Neighbouring strips of the beach share one direction at their common corner, so no wedge stays open.
bends = defaultdict(list)
for e in edges:
    if hypot(e[2]-e[0], e[3]-e[1]) >= .5 and SOUTH-99 < e[0] < NORTH+99 and WEST-99 < e[1] < EAST+99 and sandy(*e):
        for p in (e[:2], e[2:]): bends[p].append(inland_side(*e))
def bend(p):
    n = bends[p]; x, y = sum(q[0] for q in n), sum(q[1] for q in n); L = hypot(x, y) or 1
    k = 1/max(.55, (x*n[0][0]+y*n[0][1])/L)
    return x/L*k, y/L*k

for a, b, c, d in edges:
    L = hypot(c-a, d-b)
    x, y = (a+c)/2, (b+d)/2
    if L < .5 or not (SOUTH < x < NORTH+1 and WEST < y < EAST): last = None; continue
    n = inland_side(a, b, c, d); ux, uy = (c-a)/L, (d-b)/L
    east, m, yaw = eastern(x, y), cell(x, y), atan2(d-b, c-a)
    P = lambda s, t, z: (a+ux*s+n[0]*t, b+uy*s+n[1]*t, z)              # s along the edge, t inland
    out = (-n[0], -n[1], 0)
    mole = west_mole(x, y) or east_mole(x, y)
    if sandy(a, b, c, d):                                                      # the beach slopes into the sea
        na, nb = bend((a, b)), bend((c, d))
        B = lambda s, t, z: (a+ux*s+(na[0]*(1-s/L)+nb[0]*s/L)*t, b+uy*s+(na[1]*(1-s/L)+nb[1]*s/L)*t, z)
        k = max(1, round(L/12))
        for i in range(k):
            s0, s1 = L*i/k, L*(i+1)/k
            # The sand of the map keeps some distance from the water here and there.
            deep = [48, 2.13] if all(not wet(*B((s0+s1)/2, t, 0)[:2]) for t in (12, 30, 48)) and cover('sand', *B((s0+s1)/2, 58, 0)[:2]) else [5, 2.16]
            for (t0, z0), (t1, z1) in ((deep, (4.9, 2.16)), ((5, 2.16), (-.25, 2.13)), ((-.25, 2.13), (-13, .25)), ((-13, .25), (-26, -.9)), ((-26, -.9), (-75, -3.2))):
                if t0-t1 > .2: m.face([B(s0, t0, z0), B(s1, t0, z0), B(s1, t1, z1), B(s0, t1, z1)], (0, 0, 1), 'e9d6ad', SAND)
        last = None
        continue
    if mole or (not east and -1380 < x < -700 and y > -330) or x > -1250 and east:
        seaward = mole and (east and n[1] < 0 or not east and n[1] > 0)
        k = max(1, int(L/2.6))
        for i in range(k):                                   # pitched stone with an uneven toe
            s0, s1 = L*i/k, L*(i+1)/k
            j0, j1 = [(int(round(q[0]*3)*7919+round(q[1]*3)*104729) % 100)/100 for q in (P(s0, 0, 0), P(s1, 0, 0))]
            slope = (-n[0]*.5, -n[1]*.5, 1)
            m.face([P(s0, .4, 1.72), P(s1, .4, 1.72), P(s1, -1.9-j1*.5, .55+j1*.25), P(s0, -1.9-j0*.5, .55+j0*.25)], slope, '8c8577', ROCK, None, j0)
            m.face([P(s0, -1.9-j0*.5, .55+j0*.25), P(s1, -1.9-j1*.5, .55+j1*.25), P(s1, -5.2-j1, -1.6), P(s0, -5.2-j0, -1.6)], slope, '5f5d50', ROCK, None, j1)
            for _ in range(2 if mole else 1):
                t = rng.uniform(-4.6, -1.2)
                x1, y1, _z = P(rng.uniform(s0, s1), t, 0)
                pod = mole and east and seaward and rng.random() < .6
                things.append('rock %d %.1f %.1f %.2f %.0f %.2f' % (3 if pod else rng.randrange(3), x1, y1, .95+t*.34, rng.uniform(0, 360), rng.uniform(.5, 1.15)))
                rocks += 1
        if not mole: last = None; continue
        m.box(P(L/2, .35, 1.8), (L+.3, .7, .5), 'b9b4a8', yaw, CONCRETE)       # the crown: a paved walk
        m.face([P(-.3, .6, 1.74), P(L+.3, .6, 1.74), P(L+.3, 7, 1.74), P(-.3, 7, 1.74)], (0, 0, 1), 'a39c8e', PAVERS)
    else:
        port = east or y < -1990
        deep = 15 if port else 10
        k = max(1, int(L/9))
        for i in range(k):                                   # apron, cut where the land is narrower
            s0, s1 = L*i/k-.25, L*(i+1)/k+.25
            for t0, t1 in ((0, deep*.5), (deep*.5, deep)):
                if any(wet(*P(s, t, 0)[:2]) for s in (s0+1, s1-1) for t in (max(t0, 1), t1)): break
                m.face([P(s0, t0, GROUND+.045), P(s1, t0, GROUND+.045), P(s1, t1, GROUND+.045), P(s0, t1, GROUND+.045)], (0, 0, 1), '9b9a93' if port else 'b5ab9c', CONCRETE if port else PAVERS)
        berth = min(hypot(x-p[0], y-p[1]) for p in BERTHS) < 14
        m.box(P(L/2, .42, GROUND+(.02 if berth else .16)), (L+.2, .95, .22 if berth else .5), 'bdbab0', yaw, CONCRETE)
        m.face([P(0, -.07, -1.6), P(L, -.07, -1.6), P(L, -.07, 1.5), P(0, -.07, 1.5)], out, '9d9a8f', CONCRETE, [(0, -1.6), (L, -1.6), (L, 1.5), (0, 1.5)])
        m.face([P(0, -.1, -1.6), P(L, -.1, -1.6), P(L, -.1, .12), P(0, -.1, .12)], out, '3f4436', ROCK)
        if not berth:
            for s in range(4, int(L), 9):
                q = P(s, -.32, 0); m.beam((q[0], q[1], -.1), (q[0], q[1], 1.5), .3, '1c1e20', 8)
            for s in range(7, int(L), 18):
                q = P(s, .5, 0); m.tower(q[0], q[1], [(1.8, .24), (2.16, .19), (2.2, .34), (2.34, .34)], 'd8a51f' if not port else '2b2f31', 10)
            for s in range(13, int(L), 54):
                for off in (-.22, .22): m.beam(P(s+off, -.16, -.6), P(s+off, -.16, 1.9), .035, 'd3b32c', 5)
                for z in range(9): m.beam(P(s-.22, -.16, -.4+z*.27), P(s+.22, -.16, -.4+z*.27), .022, 'd3b32c', 4)
        quay.append((a, b, c, d, n, L, port))
        step = 46 if port else 27
        for s in range(step//3, int(L) if L > 12 else 0, step):
            q = P(s, 8. if port else 3.4, 0)
            if occupied(q[0], q[1], 1) or wet(q[0], q[1]): continue
            things.append('lamp %d %.1f %.1f %.2f %.0f' % (1 if port else 0, q[0], q[1], GROUND, atan2(-n[1], -n[0])*180/pi)); lamps += 1
    if not mole and east: last = None; continue
    inland = 4.6 if mole else 6.
    p, q = P(0, inland, 0)[:2], P(L, inland, 0)[:2]
    if not wet(*p) and not wet(*q) and not occupied(*p) and not occupied(*q):
        if last and hypot(last[0]-p[0], last[1]-p[1]) < 16: walks[-1].append(q)
        else: walks.append([p, q])
        last = q
    else: last = None
for line in walks:
    if sum(hypot(line[i+1][0]-line[i][0], line[i+1][1]-line[i][1]) for i in range(len(line)-1)) > 45:
        things.append('walk '+' '.join('%.1f %.1f' % p for p in line))

# Ferry slips: marked decks in front of both landing places.
for (x, y), (ux, uy), wide in (((-2537, -1578.5), (.22, -.975), 13), ((-2536.5, -1493.5), (.11, -.99), 13), ((-2695.7, -852), (-.292, .956), 12), ((-2718.7, -859), (-.292, .956), 12)):
    m, yaw = cell(x, y), atan2(uy, ux)
    m.box((x+ux*9, y+uy*9, GROUND+.12), (18, wide, .1), '6b6d6e', yaw, ASPHALT)
    for i in range(6):
        t = (i-2.5)*wide/6
        m.box((x+ux*1.1-uy*t, y+uy*1.1+ux*t, GROUND+.18), (1.1, wide/6, .02), 'e0b21f' if i % 2 else '1e2022', yaw)
    for s in (-1, 1):
        q = (x-ux*2-uy*s*(wide/2+2.4), y-uy*2+ux*s*(wide/2+2.4))
        m.tower(*q, [(-2, .75), (4.2, .75), (4.2, .95), (4.7, .95)], '3a3f42', 14)
        m.tower(*q, [(3.2, .78), (3.9, .78)], 'd9b021', 14)
        q = (x+ux*2.5-uy*s*(wide/2+1), y+uy*2.5+ux*s*(wide/2+1))
        m.beam((*q, GROUND), (*q, GROUND+7), .11, '5d666a'); m.box((q[0], q[1], GROUND+6.6), (.3, .5, 1.1), '24282a', yaw)
        m.box((q[0]-ux*.18, q[1]-uy*.18, GROUND+6.3), (.06, .3, .3), '2bd66a' if s > 0 else 'ff2a18', yaw, LAMP)

# --- landmarks that only matter as silhouettes ---------------------------------------------------
m = cell(-2278, -995)                                        # water tower, red brick
m.tower(-2278, -995, [(GROUND, 6.6), (GROUND+4, 6.1), (GROUND+25, 5.2)], '8a4530', 20, BRICK)
m.tower(-2278, -995, [(GROUND+25, 5.3), (GROUND+28, 7.3), (GROUND+37, 7.3)], '93492f', 20, BRICK)
m.tower(-2278, -995, [(GROUND+37, 7.9), (GROUND+41, 4.5), (GROUND+45, 2.), (GROUND+48.5, 1.5), (GROUND+49.5, .1)], '4b3a35', 20, SHEET)
x, y = -1692, -423                                           # Fort Anioła: a round brick tower behind a ring wall
m = cell(x, y)
m.tower(x, y, [(1.2, 15), (10.5, 14.6)], 'a4563c', 36, BRICK); m.tower(x, y, [(10.5, 15.1), (11.6, 15.1)], '8a4530', 36, BRICK)
m.tower(x, y, [(11.6, 9.4), (16, 9.2)], 'a4563c', 28, BRICK); m.tower(x, y, [(16, 9.8), (17, 9.8)], '8a4530', 28, BRICK)
m.tower(x, y, [(17, 4.4), (20.5, 4.2), (20.5, 4.8), (23, .2)], '5b4a42', 20, SHEET)
for i in range(30):
    a = i*2*pi/30; m.box((x+14.7*cos(a), y+14.7*sin(a), 12), (1., 1.7, 1.), 'a4563c', a, BRICK)
    if i % 3 == 0: m.box((x+14.7*cos(a), y+14.7*sin(a), 6), (.8, 1.3, 1.8), '1d2123', a, GLASS)
m = cell(-937, -81)                                          # Stawa Galeriowa
m.tower(-937, -81, [(1.2, 2.6), (3, 2.4), (10.5, 1.75)], 'f1efe8', 20); m.tower(-937, -81, [(1.2, 2.75), (2.6, 2.7)], '3b4145', 20, ROCK)
for z in (6.2, 10.5):
    m.tower(-937, -81, [(z, 2.5), (z+.22, 2.5)], '3d474b', 20, caps=(True, True)); m.tower(-937, -81, [(z+1.1, 2.48), (z+1.16, 2.48)], '3d474b', 20, caps=(False, False))
    for i in range(16): a = i*pi/8; m.beam((-937+2.45*cos(a), -81+2.45*sin(a), z+.2), (-937+2.45*cos(a), -81+2.45*sin(a), z+1.13), .025, '3d474b', 4)
m.tower(-937, -81, [(10.7, 1.1), (12.6, 1.1)], '2d3437', 14, GLASS); m.tower(-937, -81, [(12.6, 1.4), (13.8, .1)], '3d6b58', 14)
m = cell(-1452, -314)                                        # harbour master's tower, white and flared
m.tower(-1452, -314, [(1.2, 3.4), (4, 2.7), (22, 2.6), (27, 5.4), (28, 5.6)], 'f3f4f2', 28)
m.tower(-1452, -314, [(28, 5.2), (31.2, 5.9)], '27343b', 28, GLASS); m.tower(-1452, -314, [(31.2, 6.2), (32, 6.2), (32.4, 5)], 'f3f4f2', 28)
m.beam((-1452, -314, 32), (-1452, -314, 44), .16, 'c8cccc'); m.box((-1452, -314, 35), (.3, 3.4, .4), 'f3f4f2', .6)
for z in (36.5, 39, 41.5): m.beam((-1453.3, -314, z), (-1450.7, -314, z), .05, 'c8cccc')
for x, y, col, lamp in ((178, -152, 'b7352b', 'ff2a18'), (205, 170, 'b7352b', 'ff2a18'), (-1784, -389, '2f8a55', '2bd66a'), (-2642, -1405, '2f8a55', '2bd66a')):      # pier head lights
    if wet(x, y):
        sites = [(a+n[0]*4, b+n[1]*4) for a, b, c, d in edges if hypot(c-a, d-b) > 1 and hypot(a-x, b-y) < 90 for n in [inland_side(a, b, c, d)]]
        x, y = min(sites, key=lambda p: hypot(p[0]-x, p[1]-y), default=(x, y))
    m = cell(x, y)
    m.tower(x, y, [(1.2, 1.5), (2.4, 1.4), (2.4, .95), (8.6, .8), (8.6, 1.5), (8.9, 1.5)], col, 18)
    m.tower(x, y, [(5., .93), (6.6, .89)], 'f2f0ea', 18); m.tower(x, y, [(8.9, .42), (10, .42)], lamp, 12, LAMP); m.tower(x, y, [(10, .6), (10.6, .1)], col, 12)
    things.append('beacon %d %.1f %.1f 9.5' % (lamp[0] != 'f', x, y))
x, y = -2960, -240                                           # tall white and red chimney on the skyline
m = cell(x, y)
for i in range(8): m.tower(x, y, [(1+i*9, 3.1-i*.16), (10+i*9, 2.94-i*.16)], 'c2392e' if i % 2 else 'efece6', 20)

# --- port equipment ------------------------------------------------------------------------------
cranes, used = 0, []
for a, b, c, d, n, L, port in quay:
    if not port or not eastern((a+c)/2, (b+d)/2) or L < 30: continue
    if not (-2080 < a < -1560 or -2560 < a < -2180 or -3250 < a < -2960): continue
    s = 22
    while s < L-12:
        x, y = a+(c-a)*s/L+n[0]*9, b+(d-b)*s/L+n[1]*9
        if all(hypot(x-p[0], y-p[1]) > 62 for p in used) and not occupied(x, y, 6) and not wet(x+n[0]*8, y+n[1]*8):
            things.append('crane %d %.1f %.1f %.2f %.0f' % (cranes % 2, x, y, GROUND, atan2(-n[1], -n[0])*180/pi+rng.uniform(-38, 38)))
            cranes += 1; used.append((x, y))
            for k in range(14):
                t, o = round(rng.uniform(16, 34)/2.7)*2.7, round(rng.uniform(-24, 24)/6.6)*6.6
                x1, y1 = x+n[0]*t-n[1]*o, y+n[1]*t+n[0]*o
                if occupied(x1, y1, 5) or on_street(x1, y1, 2) or wet(x1, y1) or ('b', round(x1), round(y1)) in seen: continue
                seen.add(('b', round(x1), round(y1)))
                for level in range(rng.randint(1, 3)): things.append('box %d %.1f %.1f %.2f %.1f' % (rng.randrange(6), x1, y1, GROUND+.05+level*2.6, atan2(d-b, c-a)*180/pi))
        s += 18

# --- greenery ------------------------------------------------------------------------------------
# --- dunes ----------------------------------------------------------------------------------------
# Behind the sand lies a belt of dunes with marram grass and low bushes, then the promenade and the park.
# Steps of 6 m from the nearest sand, spread outwards over the land.
D, dune = 6, {}
front = [(i, j) for i in range(-1300//D, -300//D) for j in range(WEST//D, -800//D) if cover('sand', i*D, j*D)]
for q in front: dune[q] = 0
while front:
    i, j = front.pop(0)
    if dune[i, j] >= 34: continue
    for q in ((i+1, j), (i-1, j), (i, j+1), (i, j-1)):
        if q not in dune and not wet(q[0]*D, q[1]*D): dune[q] = dune[i, j]+1; front.append(q)
def sand_gap(x, y): return dune.get((int(round(x/D)), int(round(y/D))), 99)*D
BELT = 9
def mound(i, j):
    k = dune.get((i, j))
    if k == 0: return 2.04                                  # under the edge of the sand
    if k is None or k > BELT or shore(i*D, j*D, 60) < 56 or occupied(i*D, j*D, 3) or on_street(i*D, j*D, 2.5): return None
    ridge = sin(pi*(k+.3)/(BELT+.6))
    return 1.50+(.62 if k < 2 else .1)+ridge*(1.5+1.1*sin(i*.83+1.7*sin(j*.31))+.8*sin(j*.57+i*.21))
tufts = 0
for (i, j), k in sorted(dune.items()):
    if k > BELT or max(dune.get((i+u, j+v), 99) for u in (0, 1) for v in (0, 1)) < 1: continue
    q = [(i, j), (i+1, j), (i+1, j+1), (i, j+1)]; z = [mound(*t) for t in q]
    if None in z: continue
    m = cell(i*D, j*D); bare = rng.random() < (.55 if k < 3 else .10)
    for a, b, c in ((0, 1, 2), (0, 2, 3)):
        m.face([(q[t][0]*D, q[t][1]*D, z[t]) for t in (a, b, c)], (0, 0, 1), 'e9d6ad' if bare else rng.choice(('a5a06c', '9c9a66', 'b0a878')), SAND if bare else GRASS)
    for _ in range(0 if k < 1 else 3 if k < 3 else 6):
        u, v = rng.random(), rng.random()
        x, y = (i+u)*D, (j+v)*D
        h = (z[0]*(1-u)+z[1]*u)*(1-v)+(z[3]*(1-u)+z[2]*u)*v-.12
        for _ in range(7):                                # marram: stiff blades bent by the sea wind
            a, tall, w = rng.uniform(0, 2*pi), rng.uniform(.55, 1.05), rng.uniform(.05, .09)
            r = rng.uniform(0, .38); ox, oy = x+r*cos(a), y+r*sin(a); lx, ly = .34*tall*cos(a)-.22*tall, .34*tall*sin(a)
            tone = rng.choice(('8f9a5c', 'a3a468', 'b9b07c', '7f8c54'))
            for s in (1, -1):
                m.face([(ox-w*sin(a), oy+w*cos(a), h), (ox+w*sin(a), oy-w*cos(a), h), (ox+lx, oy+ly, h+tall)], (s*cos(a), s*sin(a), .3), tone, PLAIN)
        tufts += 1
print('CITY dunes', len([k for k in dune.values() if k <= BELT]), 'tufts', tufts)

trees, step, gx = 0, 8.5, SOUTH
while gx < NORTH:
    gy = WEST
    while gy < EAST:
        x, y = gx+rng.uniform(0, step), gy+rng.uniform(0, step)
        gy += step
        if wet(x, y): continue
        far = shore(x, y, 320)
        if far < 7 or far >= 320 or cover('sand', x, y) or west_mole(x, y) or east_mole(x, y): continue
        wood = cover('wood', x, y)
        gap = sand_gap(x, y)
        park = not eastern(x, y) and -2180 < x < -860 and -1900 < y < -240
        chance = .8 if wood else .62 if park else .13 if y < 620 else .5
        if far > 130: chance *= .55 if wood or park else .8
        bush = gap <= BELT*D
        if bush:                                             # sea buckthorn and wild rose on the dunes
            if gap < 2*D: continue
            chance = .16
        elif gap < 130: chance *= .42                        # the promenade stays open towards the sea
        if rng.random() > chance or occupied(x, y, 4.5) or on_street(x, y, 1.7) or min(hypot(x-p[0], y-p[1]) for p in BERTHS) < 34: continue
        if any(hypot(x-p[0], y-p[1]) < 17 for p in used) or far < 17 and not (wood or park): continue
        if hypot(x+1547, y-260) < 24 or hypot(x+1692, y+423) < 22 or hypot(x+1452, y+314) < 9: continue
        kind = rng.choice((3, 4, 4)) if x > -1150 or wood and rng.random() < .45 else rng.randrange(3)
        tall = rng.uniform(9, 17) if wood or park else rng.uniform(5.5, 11.5)
        if bush: kind, tall = rng.randrange(3), rng.uniform(1.6, 3.2)
        elif gap < 150: tall *= rng.uniform(.5, .85)         # trees by the sea stay low
        things.append('tree %d %.1f %.1f %.2f %.1f' % (kind, x, y, 2.0 if bush else 1.45, tall)); trees += 1
    gx += step

# Approach roads of the four ferry slips, traced over the streets of the map: slip first, town last.
for k, side, line in ((1, 0, ((-2537, -1578.5), (-2531, -1605), (-2519, -1640), (-2517, -1668), (-2522, -1700), (-2531, -1760), (-2531, -1840))),
                      (8, 0, ((-2536.5, -1493.5), (-2533, -1520), (-2524, -1550), (-2509, -1600), (-2505, -1650), (-2514, -1695), (-2523, -1760), (-2523, -1840))),
                      (1, 1, ((-2718.7, -859), (-2725, -838), (-2728, -820), (-2722, -806), (-2690, -772), (-2657, -740), (-2652, -722), (-2668, -706), (-2702, -697))),
                      (8, 1, ((-2695.7, -852), (-2702, -831), (-2706, -819), (-2701, -808), (-2655, -760), (-2648, -749), (-2646, -738), (-2652, -717), (-2676, -701), (-2702, -692)))):
    things.append('slip %d %d ' % (k, side)+' '.join('%.1f %.1f' % p for p in line))

# Craft at their moorings: yachts in the northern basin, tugs at the east bank, boats in the small harbour.
def floating(x, y, yaw, L, B):
    c, s = cos(yaw), sin(yaw)
    return all(wet(x+c*u*L/2-s*v*B/2, y+s*u*L/2+c*v*B/2) for u in (-1, -.5, 0, .5, 1) for v in (-1, 1))
moored = defaultdict(list)
def moor(name, x, y, yaw, L, B, most):
    if len(moored[name]) >= most or not floating(x, y, yaw, L+1, B+.6): return
    if any(hypot(x-a, y-b) < (max(L, l)*.62 if n != name or L > 12 else B+1.4) for n in moored for a, b, l in moored[n]): return
    moored[name].append((x, y, L)); things.append('moor %s %.1f %.1f %.1f' % (name, x, y, yaw*180/pi))
for a, b, c, d, n, L, port in quay:
    ux, uy = (c-a)/L, (d-b)/L
    x, y = (a+c)/2, (b+d)/2
    for s in range(6, int(L)-4, 6):
        q = (a+ux*s, b+uy*s)
        if -2080 < x < -1770 and -900 < y < -330 and rng.random() < .62: moor('SM_Jacht', q[0]-n[0]*8, q[1]-n[1]*8, atan2(n[1], n[0]), 11, 3.6, 46)
        if -1460 < x < -1400 and y > -300: moor('SM_Kuter', q[0]-n[0]*3.9, q[1]-n[1]*3.9, atan2(uy, ux), 17, 5.6, 2); moor('SM_Pilot', q[0]-n[0]*3.2, q[1]-n[1]*3.2, atan2(uy, ux), 14.5, 4.6, 1)
        if port and eastern(x, y) and -2300 < x < -1850 and s > 16: moor('SM_Holownik', q[0]-n[0]*5.6, q[1]-n[1]*5.6, atan2(uy, ux), 28, 9.4, 2)
        if not eastern(x, y) and -2480 < x < -2150 and s > 18: moor('SM_Wycieczkowy', q[0]-n[0]*4.8, q[1]-n[1]*4.8, atan2(uy, ux), 32, 8, 2)
print('CITY moored', {k: len(v) for k, v in moored.items()})

for k, mesh in sorted(cells.items()):
    mesh.save()
    things.append('cell %s %.1f %.1f' % (mesh.name, mesh.o[0], mesh.o[1]))
head = '# Scenery of Swinoujscie for Unreal, made by Tools/build_city.py. Contains data (c) OpenStreetMap contributors, ODbL 1.0.\n'
(ROOT/'Content/Data/Swina.city').write_text(head+'\n'.join(things)+'\n', 'utf-8', newline='\n')
print('CITY lamps', lamps, 'rocks', rocks, 'cranes', cranes, 'trees', trees, 'cells', len(cells),
      {k: sum(t.startswith(k+' ') for t in things) for k in ('car', 'walk', 'drive', 'box')})
