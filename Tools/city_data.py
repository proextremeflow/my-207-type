"""Extract the part of Świnoujście seen from the water into Art/City/swinoujscie.json.

Input: two Overpass answers (out geom) for 53.890,14.235,53.932,14.305:
  b.json  way/relation["building"]        h.json  way["highway"], way["railway"], way["barrier"]
Run:    python Tools/city_data.py <folder with b.json and h.json>
Data © OpenStreetMap contributors, ODbL 1.0. See Docs/Swina.md.

Left out on purpose: military areas, fuel and gas infrastructure, names, addresses and interiors.
Positions in game metres, X north, Y east, origin 53.93 N 14.28 E.
"""
import json, math, struct, sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BAND, SOUTH, NORTH, WEST, EAST = 300, -3330, 260, -2950, 1150

def xy(p): return round((p['lat']-53.93)*111300, 1), round((p['lon']-14.28)*65500, 1)
def ring(e):
    if e['type'] == 'way': return [xy(p) for p in e.get('geometry', [])]
    outer = [m for m in e.get('members', []) if m.get('role') != 'inner' and m.get('geometry')]
    return [xy(p) for p in max(outer, key=lambda m: len(m['geometry']))['geometry']] if outer else []
def number(text, default=None):
    try: return float(str(text).split(';')[0].replace(',', '.').split()[0])
    except (ValueError, IndexError): return default

raw = (ROOT/'Content/Data/Swina.nav').read_bytes()
count, _ = struct.unpack_from('<II', raw, 4)
edges = [struct.unpack_from('<4h', raw, 20+8*i) for i in range(count)]
# Grid of shoreline points: the distance test only looks at the neighbouring cells.
shore = {}
for a, b, c, d in edges:
    n = int(math.hypot(c-a, d-b)/15)+1
    for i in range(n):
        x, y = a+(c-a)*i/n, b+(d-b)*i/n
        if SOUTH-50 < x < NORTH+50 and WEST < y < EAST: shore.setdefault((int(x//BAND), int(y//BAND)), []).append((x, y))
def near(x, y):
    i, j = int(x//BAND), int(y//BAND)
    return min((math.hypot(x-a, y-b) for u in (-1, 0, 1) for v in (-1, 0, 1) for a, b in shore.get((i+u, j+v), [])), default=1e9)

def round_tank(p):
    if len(p) < 9: return False
    cx, cy = sum(q[0] for q in p[:-1])/(len(p)-1), sum(q[1] for q in p[:-1])/(len(p)-1)
    r = [math.hypot(x-cx, y-cy) for x, y in p[:-1]]
    return min(r) > 4 and max(r)-min(r) < .08*max(r)

folder = Path(sys.argv[1])
buildings, roads = [], []
for e in json.loads((folder/'b.json').read_text('utf-8'))['elements']:
    t, p = e['tags'], ring(e)
    if len(p) < 4: continue
    if p[0] != p[-1]: p.append(p[0])
    x, y = sum(q[0] for q in p[:-1])/(len(p)-1), sum(q[1] for q in p[:-1])/(len(p)-1)
    if not (SOUTH < x < NORTH and WEST < y < EAST): continue
    kind = t.get('building')
    if 'military' in t or kind in ('bunker', 'guardhouse', 'storage_tank', 'silo', 'construction', 'ruins'): continue
    if round_tank(p) and y > -450: continue
    if y > 560 and x < -1500: continue                         # industrial back land, behind the trees
    levels = number(t.get('building:levels'), 0) or 0
    height = number(t.get('height'), 0) or 0
    d = near(x, y)
    if d > BAND and levels < 5 and height < 16 and kind != 'church': continue
    buildings.append([kind, levels, height, number(t.get('roof:levels'), 0) or 0, t.get('roof:shape', ''), round(min(d, 999)), [list(q) for q in p[:-1]]])
WIDTH = dict(trunk=8, primary=8, tertiary=7, residential=6, unclassified=6, living_street=5.5, service=4.2, pedestrian=5, footway=2.2, cycleway=2.4, path=1.8, rail=2.8)
for e in json.loads((folder/'h.json').read_text('utf-8'))['elements']:
    t = e['tags']
    kind = t.get('highway') or ('rail' if t.get('railway') == 'rail' else None)
    if kind not in WIDTH or t.get('tunnel') or t.get('bridge') or t.get('indoor'): continue
    keep, part = [], []
    for q in ring(e)+[None]:
        if q and SOUTH < q[0] < NORTH and WEST < q[1] < EAST and near(*q) < BAND+40 and not (q[1] > 560 and q[0] < -1500): part.append(list(q))
        else:
            if len(part) > 1: keep.append(part)
            part = []
    roads += [[kind, number(t.get('width'), WIDTH[kind]), k] for k in keep]
out = ROOT/'Art/City/swinoujscie.json'
out.parent.mkdir(parents=True, exist_ok=True)
out.write_text(json.dumps(dict(source='© OpenStreetMap contributors, ODbL 1.0, https://www.openstreetmap.org/copyright', buildings=buildings, roads=roads), ensure_ascii=False, separators=(',', ':')), 'utf-8')
print(len(buildings), 'buildings', len(roads), 'roads', out.stat().st_size, 'bytes')
