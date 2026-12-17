"""Bake the offline projection of Świna. Data provenance and rebuild notes in Docs/Swina.md."""
from region import AREA, ROOT, coastline, join, layers, polygons
from collections import defaultdict
from math import cos, sin, pi
from random import Random
from struct import pack
import numpy as np
from shapely import LineString, Point, orient_polygons, set_precision
from mapbox_earcut import triangulate_float64

OUT = ROOT / 'Content/Data'
# E,N game hints through open polygons. No surveyed depths, aids or instructions for navigation.
TRAIL = [(-300,1400),(-250,390),(-235,160),(-132,-92),(-30,-280),(78,-530),
         (128,-870),(102,-1190),(5,-1510),(-215,-1950),(-498,-2250),(-922,-2500),
         (-1280,-2750),(-1510,-3000),(-1690,-3330),(-1740,-3600),(-1700,-3930),
         (-1525,-4300),(-990,-5000),(-665,-5500),(-410,-6000),(-222,-6750),
         (-100,-7450),(95,-8300),(216,-8760),(433,-9250),(1020,-10000),
         (2010,-11250),(3830,-13550),(4130,-13950)]
rng = Random(207)
batches = defaultdict(list)

def face(col, a,b,c, d=None, tier=0):
    # Right-handed surface in east, north, up. Store north, west, up for the renderer.
    dst=batches[(*bytes.fromhex(col), tier)]
    dst.append((a,b,c))
    if d is not None: dst.append((a,c,d))

def slab(points,z0,z1,col,top=None,tier=0,cap=None):
    low=[(*p,z0) for p in points]
    high=[(*p,z1) for p in (cap or points)]
    for i in range(len(points)):
        face(col,low[i-1],low[i],high[i],high[i-1],tier=tier)
    for i in range(2,len(high)):
        face(top or col,high[0],high[i-1],high[i],tier=tier)

def block(e,n,w,h,z0,z1,col,angle=0):
    slab([(e+cos(angle)*a-sin(angle)*b,n+sin(angle)*a+cos(angle)*b)
          for a,b in [(-w,-h),(w,-h),(w,h),(-w,h)]],z0,z1,col)

def tower(e,n,r,r2,lo,hi,col,k=12):
    def ring(d):
        return [(e+d*cos(i*2*pi/k), n+d*sin(i*2*pi/k)) for i in range(k)]
    slab(ring(r),lo,hi,col,cap=ring(r2))

def surface(p,height,color,wall,base=-1):
    ends=[]
    pts=[]
    for ring in [p.exterior,*p.interiors]:
        for a,b in zip(ring.coords,list(ring.coords)[1:]):
            pts.append((*a,height(*a)))
            if wall:
                face(wall,(*a,base),(*b,base),(*b,height(*b)),(*a,height(*a)))
        ends.append(len(pts))
    idx=triangulate_float64(np.array(pts)[:,:2],np.array(ends,dtype='uint32'))
    for i,j,k in idx.reshape(-1,3):
        face(color,pts[i],pts[j],pts[k])

def coast(l):
    # Round once so even the collision outline and the triangles agree at tile edges.
    land=orient_polygons(set_precision(coastline(l), 1))
    edges=[]
    for p in polygons(land):
        surface(p,lambda e,n:1.55,'91a671','858579')
        for ring in [p.exterior,*p.interiors]:
            pts=[(int(n),int(e)) for e,n in ring.coords]
            edges.extend((*a,*b) for a,b in zip(pts,pts[1:]))
    gap=LineString(TRAIL).distance(land)
    print('Route clearance in game',round(gap,1),'m')
    assert gap>30
    with (OUT/'Swina.nav').open('wb') as f:
        f.write(pack('<4sII4h',b'NAV2',len(edges),len(TRAIL),*map(int,AREA.bounds)))
        for edge in edges:f.write(pack('<4h',*edge))
        for e,n in TRAIL:f.write(pack('<2h',n,e))
    return land

def scenery(l,land):
    boundary=land.boundary
    # Low sand apron and a higher tree line, with a distant bluff on Wolin.
    for key,h,col in [('sand',2.1,'eed49e'),('industrial',2.4,'979b99'),('wood',14,'436d58')]:
        mask=orient_polygons(set_precision(join(l[key],3600).simplify(13).intersection(land),1))
        def z(e,n):
            if key!='wood':return h
            hill=max(0,min(1,(e-11400)/2900))*max(0,min(1,(n+650)/1900))
            return h+4*sin(.17*e+.11*n)+hill*68
        for p in polygons(mask):
            if p.area<2100:continue
            surface(p,z,col,col,-.2 if key=='sand' else 1.4)
            if key!='wood':continue
            # Sparse crowns concentrated along the water-facing edges.
            for e,n in list(p.exterior.coords)[::2]:
                if boundary.distance(Point(e,n))>320:continue
                for j in range(2):
                    a=e+rng.uniform(-7,7)
                    b=n+rng.uniform(-6,6)
                    tower(a,b,6,1,z(e,n)*.32,z(e,n)+rng.uniform(1,8),
                          rng.choice(['406454','547857','365c4e']),k=4)
    for p in l['pier']:
        for g in polygons(orient_polygons(set_precision(p,1))):
            if g.area>180:surface(g,lambda e,n:2.9,'b7aa91','766f62')
    count=0
    for p,h in l['building']:
        e,n=p.centroid.coords[0]
        if h<12 and p.area<320:continue
        if not land.contains(p.centroid) or (e-260)**2+(n+1547)**2<270:continue
        if p.area>7000 and 750<e<1300 and -2200<n<-1900:
            tower(e,n,(p.area/pi)**.5,(p.area/pi)**.5,1,29,'c9ced0',16)
            continue
        rect=orient_polygons(p.minimum_rotated_rectangle)
        pts=list(rect.exterior.coords)[:-1]
        height=max(h,rng.choice([8,10,12,15]))+2
        tint=rng.choice(['f1dfbf','dbd9cd','d7c3ad','c6d0d5','f5f0e2'])
        # Keep high skyline visible, drop smaller facades at distance.
        tier=1 if height<24 else 0
        slab(pts,1.3,height,tint,'866757' if height<19 else '637884',tier)
        if height>26:
            for z in range(7,int(height)-1,4):
                balcony=[(e+(a-e)*1.03,n+(b-n)*1.03) for a,b in pts]
                slab(balcony,z,z+1.55,'506e7b',tier=1)
        count+=1
    print(count,'building proxies')
    # Waterfront cranes, light towers, and the Młyny silhouette. Approximate decoration.
    dark='344552'
    white='f6f1dc'
    amber='d77d39'
    for e,n in [(-300,-2325),(-191,-2243),(-54,-2120),(43,-2030),(124,-1905),
                (-1450,-3670),(-1380,-3710),(-1080,-3890)]:
        for i in [-1,1]:
            block(e+i*6,n,1.5,5,1,16,dark)
        block(e,n,10,6,15,20,amber)
        block(e,n,3,3,20,42,amber)
        block(e-8,n+9,36,2,31,34,amber,-.73)
        block(e+9,n-8,6,4,26,32,dark)
        block(e-31,n+28,.65,.65,13,31,dark)
    for r,r2,z,b,c in [(10,10,1,15,'e1c298'),(7,4.6,15,59,'cf8954'),
                       (6,6,59,61,dark),(4,4,61,65,white),(5,1,65,68,dark)]:
        tower(260,-1547,r,r2,z,b,c)
    tower(-176,-413,3.8,2,1.5,10.5,white)
    tower(-176,-413,3.5,.4,10.5,13,dark)
    for j in range(4):
        a=j*pi/2+.5
        blade=[(-176+cos(a)*x-sin(a)*y,-410,9+sin(a)*x+cos(a)*y)
               for x,y in [(0,-.55),(5,-.55),(5,.55),(0,.55)]]
        face(white,*blade)
        face(white,*blade[::-1])
    for e,n in [(-145,178),(20,797),(160,209),(3760,-13660),(3980,-13380)]:
        tower(e,n,3,2,0,9,'ba4a35',8)
        tower(e,n,2,2,7,9,white,8)

def save():
    with (OUT/'Swina.map3').open('wb') as f:
        f.write(pack('<4sI',b'SWA2',len(batches)))
        total=0
        for color,tris in sorted(batches.items()):
            positions={}
            indices=[]
            for tri in tris:
                points=[(round(n),-round(e),round(z*10)) for e,n,z in tri]
                if len(set(points))==3:
                    indices.extend(positions.setdefault(p,len(positions)) for p in points)
            assert len(positions)<65536 and indices
            total+=len(indices)//3
            f.write(pack('<4BII',*color,len(positions),len(indices)))
            f.write(np.asarray(list(positions),dtype='<i2').tobytes())
            f.write(np.asarray(indices,dtype='<u2').tobytes())
        print(total,'triangles in',len(batches),'materials/tiers,',f.tell(),'bytes')

if __name__=='__main__':
    data=layers()
    scenery(data,coast(data))
    save()
