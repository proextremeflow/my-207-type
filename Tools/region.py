"""Prepare projected polygons for the game. OpenFreeMap © OpenMapTiles, data
© OpenStreetMap contributors, ODbL 1.0. See Docs/Swina.md. Coordinates E,N in metres.
"""
import math,json,subprocess
from pathlib import Path
from collections import defaultdict
import mapbox_vector_tile as mvt
from shapely import box, Polygon, MultiPolygon, union_all, make_valid
from shapely.geometry import shape
from shapely.affinity import affine_transform

ROOT=Path(__file__).resolve().parents[1]
CACHE=ROOT/'BuildLocal/geo'
AREA=box(-8850,-14400,15450,21300)
def geo(lon,lat):
    return ((lon-14.28)*65500,(lat-53.93)*111300)
def corner(x,y,z):
    return geo(360*x/2**z-180, math.degrees(math.atan(math.sinh(math.pi*(1-2*y/2**z)))))
def polygons(g):
    if g.geom_type=='Polygon':
        if not g.is_empty:yield g
    elif hasattr(g,'geoms'):
        for sub in g.geoms:yield from polygons(sub)

def fetch():
    CACHE.mkdir(exist_ok=True,parents=True)
    metadata=CACHE/'planet'
    if not metadata.exists():
        subprocess.run(['curl','-fsSL','https://tiles.openfreemap.org/planet','-o',str(metadata)],check=True)
    src=json.loads(metadata.read_text())['tiles'][0]
    for z,x0,x1,y0,y1 in [(12,2208,2213,1315,1319),(14,8839,8842,5265,5269),(14,8848,8850,5264,5266)]:
        for x in range(x0,x1+1):
            for y in range(y0,y1+1):
                file=CACHE/f'{z}_{x}_{y}.pbf'
                if not file.exists():
                    subprocess.run(['curl','-fsSL','--compressed','--retry','2',src.format(x=x,y=y,z=z),'-o',str(file)],check=True)
                yield file,z,x,y

def layers():
    layers=defaultdict(list)
    for file,z,x,y in fetch():
        left,top=corner(x,y,z)
        right,base=corner(x+1,y+1,z)
        clip=box(left,base,right,top).intersection(AREA)
        if clip.is_empty:continue
        tile=mvt.decode(file.read_bytes())
        for key in (('water','landcover','landuse') if z==12 else ('building','transportation','poi')):
            if key not in tile:continue
            k=tile[key]['extent']
            for f in tile[key]['features']:
                prop=f['properties']
                kind=prop.get('class')
                if key=='transportation' and kind!='pier':continue
                if key=='poi' and not any(w in prop.get('name','').lower() for w in ['stawa','latarnia','molo','radisson','hilton','wieża']):continue
                g=affine_transform(shape(f['geometry']),[(right-left)/k,0,0,(top-base)/k,left,base])
                if not g.is_valid:g=make_valid(g)
                if key=='building':
                    for p in polygons(g):
                        if p.area>170 and clip.contains(p.centroid):
                            layers['building'].append((p,prop.get('render_height',5)))
                elif key=='poi':
                    layers['poi'].append((g.centroid,prop.get('name')))
                elif key=='transportation':
                    layers['pier'].append(g.intersection(clip))
                else:
                    layers['water' if key=='water' else kind].extend(polygons(g.intersection(clip)))
    return layers

def join(groups,minimum=100):
    return union_all([g for g in groups if g.area>minimum],grid_size=.1)

def coastline(l):
    # All tiles north of the coastal band are open Baltic. Delete inland ponds.
    south=AREA.intersection(box(-9000,-15000,16000,corner(2208,1315,12)[1]-.5))
    water=join(l['water'],1000).buffer(1.0).buffer(-1.0)
    water=join([p for p in polygons(water) if p.area>1500000])
    land=join([g for g in polygons(south.difference(water)) if g.area>780])
    return land.simplify(3.2)

