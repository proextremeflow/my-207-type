"""Generate an original, editable 207P study. Blender 4.3+, no external assets.
blender -b --factory-startup --python-exit-code 1 -P Tools/build_ship.py
Blender axes X forward, Y port, Z up. All distances in metres.
"""
from pathlib import Path
from math import sin, cos, pi, radians
from collections import defaultdict
import struct
import bpy, bmesh
from mathutils import Vector

ROOT = Path(__file__).resolve().parents[1]
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
scene.unit_settings.system = 'METRIC'
scene.render.engine = 'CYCLES'
scene.cycles.samples = 12
scene.cycles.use_denoising = False
scene.view_settings.view_transform = 'AgX'
colors = dict(hull='85949d', deck='465860', bottom='853d32', boot='1a2831', grey='9ba9b0',
              light='bec9cd', dark='364852', rubber='1a242e', brass='aa8755', glass='153440',
              black='111a20', white='f3f5ef', red='cd3336', orange='f77820', green='288377',
              rail='abbac0', rope='c6b194', rust='88443b', panel='566d78')
mats = {}
for key, hx in colors.items():
    m = bpy.data.materials.new(key)
    rgb = [(v/255.)**2.2 for v in bytes.fromhex(hx)]
    m.diffuse_color = (*rgb, 1)
    m.use_nodes = True
    p = m.node_tree.nodes.get('Principled BSDF')
    p.inputs['Base Color'].default_value = (*rgb, 1)
    p.inputs['Roughness'].default_value = .18 if key == 'glass' else .55
    p.inputs['Metallic'].default_value = .42 if key in ['brass','rail','glass'] else .12
    mats[key] = m

parts = defaultdict(lambda: [[],[]])
section = '01 Kadłub'
def emit(mat, verts, faces):
    vs, fs = parts[(section,mat)]
    offset = len(vs)
    vs.extend(verts)
    fs.extend([tuple(i+offset for i in f) for f in faces])

def loft(mat, rings):
    n = len(rings[0])
    faces = [list(range(n-1,-1,-1))]
    for j in range(len(rings)-1):
        for i in range(n):
            a, b = j*n+i, j*n+(i+1)%n
            faces.append((a,b,b+n,a+n))
    faces.append(list(range((len(rings)-1)*n,len(rings)*n)))
    emit(mat, [p for r in rings for p in r], faces)

def box(m,x,y,z,l,w,h,ang=0):
    c,s = cos(ang),sin(ang)
    loft(m,[[(x+(i*l*c-j*w*s)/2, y+(i*l*s+j*w*c)/2,z+k*h/2)
             for i,j in [(-1,-1),(1,-1),(1,1),(-1,1)]] for k in (-1,1)])

def tube(m,a,b,r,n=10,r2=None):
    a,b = Vector(a),Vector(b)
    axis = (b-a).normalized()
    u = axis.orthogonal().normalized()
    v = axis.cross(u)
    loft(m,[[p+rad*(cos(2*pi*i/n)*u + sin(2*pi*i/n)*v) for i in range(n)]
            for p,rad in [(a,r),(b,r if r2 is None else r2)]])

def cyl(m,x,y,z,r,h,n=12):
    tube(m,(x,y,z-h/2),(x,y,z+h/2),r,n)

def path(m,pts,r=.02,n=6):
    for a,b in zip(pts,pts[1:]):
        tube(m,a,b,r,n)

def ring(m,center,u,v,r,t,n=24):
    c=Vector(center)
    p=[c+r*(Vector(u)*cos(i*2*pi/n)+Vector(v)*sin(i*2*pi/n)) for i in range(n+1)]
    path(m,p,t,8)

# Visible outline at deck level. The same nine stations are contact supports.
stations=[(-19.235,2.65,1.56,0.40),(-17,3.02,1.56,.66),(-13,3.36,1.56,.88),
          (-7,3.61,1.57,.98),(1,3.67,1.69,1.),(7,3.5,1.91,.96),
          (13,2.61,2.23,.79),(17,1.28,2.57,.50),(19.235,.04,2.90,.15)]
def at(x,k):
    for a,b in zip(stations,stations[1:]):
        if x <= b[0]:
            return a[k]+(b[k]-a[k])*(x-a[0])/(b[0]-a[0])
    return stations[-1][k]

# Loft a watertight submerged body. Solve a single bilge factor for assumed
# displacement, at fixed draft. This is a geometric constraint, not a lines plan.
def wet_rings(f):
    result=[]
    for x,w,z,d in stations:
        xx = x-1.42*max(x/19.235,0)**3 + .24*max(-x/19.235,0)**4
        ww = w*(.97-.11*max(0,x/19.235)**3)
        dd = 1.64*d
        half=[(xx,ww,0.),(xx,.99*ww,-.22*dd),(xx,ww*(.3+.66*f),-.67*dd),
              (xx,ww*(.08+.68*f),-.9*dd),(xx,ww*.13,-dd)]
        result.append(half+[(a,-b,c) for a,b,c in half[::-1]])
    return result

def mesh_for(verts,faces):
    mesh=bpy.data.meshes.new("207P")
    mesh.from_pydata(verts,[],faces)
    mesh.update()
    bm=bmesh.new()
    bm.from_mesh(mesh)
    bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces))
    return bm,mesh

def volume(f):
    parts.clear()
    loft('bottom',wet_rings(f))
    bm,me=mesh_for(*next(iter(parts.values())))
    assert all(e.is_manifold for e in bm.edges)
    bmesh.ops.triangulate(bm, faces=list(bm.faces))
    vol=bm.calc_volume()
    bm.free()
    bpy.data.meshes.remove(me)
    return vol
lo,hi=0.,1.
target=199000/1005
assert volume(lo)<target<volume(hi), (volume(lo),target,volume(hi))
for _ in range(24):
    mid=(lo+hi)/2
    if volume(mid)<target: lo=mid
    else: hi=mid
print('VOLUME',volume(mid),'m³, bilge',mid)
# Keep the solved submerged body in parts.
def level(i,t):
    x,w,z,_=stations[i]
    xx,ww,_=wet_rings(mid)[i][0]
    return (xx+(x-xx)*t,ww+(w-ww)*t,z*t)
def band(m,t1,t2):
    rows=[]
    for i in range(len(stations)):
        a,b,c=level(i,t1)
        x,y,z=level(i,t2)
        rows.append([(a,b,c),(a,-b,c),(x,-y,z),(x,y,z)])
    loft(m,rows)
band('boot',0,.085)
band('hull',.085,.968)
band('deck',.968,1.)
for side in [-1,1]:
    path('dark',[(x,side*w,z-.10) for x,w,z,d in stations],.045,8)
    path('rail',[(x,side*w,z) for x,w,z,d in stations],.034)
    # White side numbers use a custom polygonal stencil that follows the flare.
    for i,digit in enumerate('631'):
        segs={'6':'acdefg','3':'abcdg','1':'bc'}[digit]
        edges={'a':(0,1,.6,1),'b':(.6,1,.6,.5),'c':(.6,.5,.6,0),'d':(0,0,.6,0),
               'e':(0,0,0,.5),'f':(0,.5,0,1),'g':(0,.5,.6,.5)}
        for e in segs:
            u,v,p,q=edges[e]
            def label(a,b):
                xx=11.2 + side*(1.16-i*.88-a)
                zz=.54+b*1.08
                # interpolate the side surface at this height
                t=zz/at(xx,2)
                for k in range(3):
                    x0,y0,_=level(5,t)
                    x1,y1,_=level(6,t)
                    ratio=(xx-x0)/(x1-x0)
                    t=zz/(at(7,2)+(at(13,2)-at(7,2))*ratio)
                return (xx,side*(y0+(y1-y0)*ratio+.017),zz)
            tube('white',label(u,v),label(p,q),.067,6)
    for x in [-15,-12,-9,-6,-3,0,3,6,9,14.4]:
        z=at(x,2)-.37
        tube('dark',(x,side*(at(x,1)-.14),z),(x,side*(at(x,1)+.022),z),.073,10)
    # Holes and fittings at bow
    tube('dark',(15.55,side*1.13,1.30),(15.55,side*1.91,1.30),.27,12)
    path('rubber',[(16.02,side*1.71,1.11),(15.42,side*1.94,1.26),(15.02,side*2.,1.61)],.055)
section='02 Napęd • przybliżony'
for s in [-1,1]:
    y=s*1.62
    tube('dark',(-10,y,-.55),(-16.5,y,-1.03),.095)
    ring('hull',(-16.25,y,-1.0),(0,1,0),(0,0,1),.59,.065)
    ring('hull',(-16.60,y,-1.0),(0,1,0),(0,0,1),.58,.06)
    for i in range(5):
        a=i*pi*2/5
        tube('brass',(-16.4,y,-1.),(-16.4,y+.50*cos(a),-1+.5*sin(a)),.067,8,.105)
    box('bottom',-17.5,y,-.99,1.12,.13,1.11)

section='03 Relingi i polery'
def railing(pts,h=.91):
    for x,y,z in pts:
        tube('rail',(x,y,z),(x,y,z+h),.026,6)
    for scale in [.40,.71,1.0]:
        path('rail' if scale==1.0 else 'panel',[(x,y,z+h*scale) for x,y,z in pts],.018 if scale==1 else .011,5)
for s in [-1,1]:
    for coords in [[-19,-17.5,-16,-14.5],[-11.9,-10.4,-9,-7.5,-6,-4.5,-3,-1.5,0,1.5,3,4.5,6,7.5,9,10.5,11.9],[14.1,15.4,16.7,17.75,18.6,19.1]]:
        railing([(x,s*(at(x,1)-.09),at(x,2)) for x in coords])
    for x in [-17.2,-13,0,13,16.4]:
        z=at(x,2)
        y=s*(at(x,1)-.44)
        box('rubber',x,y,z+.055,.79,.43,.11)
        for t in [-.20,.20]:
            cyl('dark',x+t,y,z+.22,.106,.36)
            cyl('rubber',x+t,y,z+.4,.135,.044)
for x in [17.6,16.74,9.7,-8.25]:
    cyl('grey',x,0,at(x,2)+.18,.36,.39)
    cyl('dark',x,0,at(x,2)+.4,.4,.06)
section='04 Nadbudówka • mostek'
def house(m,z0,z1,a,b,w,corner,inset=0):
    rings=[]
    for z,o in [(z0,0),(z1,inset)]:
        rings.append([(a+o,-w+o,z),(b-corner-o,-w+o,z),(b-o,-w+corner+o,z),
                      (b-o,w-corner-o,z),(b-corner-o,w-o,z),(a+o,w-o,z)])
    loft(m,rings)
house('grey',1.57,3.99,-5.75,8.85,2.38,.8,.10)
house('light',3.98,4.12,-6.,9.,2.55,.8)
house('grey',4.12,4.99,.1,8.14,2.11,.8)
house('glass',4.99,5.86,1.24,8.14,2.11,.8,-.12)
house('grey',5.86,6.12,1.03,8.29,2.30,.81)
house('light',6.12,6.26,.94,8.43,2.41,.84)
for y in [-1.34,-.81,-.27,.27,.81,1.34]:
    tube('light',(8.15,y,4.98),(8.28,y*1.07,5.88),.042,6)
for s in [-1,1]:
    for x in [1.27,2.,2.8,3.65,4.5,5.35,6.2,6.92,7.34]:
        tube('light',(x,s*2.12,4.98),(x,s*2.25,5.91),.046,6)
    box('grey',2.45,s*2.08,5.42,2.52,.46,1.16)
    box('light',5.13,s*2.61,4.09,5.41,1.1,.14)
    box('grey',5.57,s*3.07,4.51,4.6,.12,.87)
    box('dark',5.57,s*3.07,4.96,4.67,.147,.06)
    railing([(x,s*2.47,4.12) for x in [-5.8,-4.7,-3.6,-2.5,-1.4,-.3,.8,1.9,3.2]],.89)
    for x in [-5.13,-3.47,-2.67,-1.2,.9,1.65,2.4,4.76,5.6,6.5,7.43]:
        tube('dark',(x,s*2.27,3.31),(x,s*2.41,3.31),.178,16)
        tube('glass',(x,s*2.4,3.31),(x,s*2.43,3.31),.13,16)
    for x in [-4.26,-.04,3.5]:
        box('panel',x,s*2.36,2.90,.83,.09,1.83)
        box('grey',x,s*2.42,2.90,.73,.08,1.7)
        box('light',x,s*2.47,2.97,.34,.05,.058)
        tube('glass',(x,s*2.46,3.39),(x,s*2.5,3.39),.13)
    for x in [-4.93,2.29,6.7]:
        ring('orange',(x,s*(3.18 if x>4 else 2.58),4.56 if x>4 else 3.03),(1,0,0),(0,0,1),.29,.072,16)
    for x in [1.12,7.71]:
        path('grey',[(x,s*2.78,4.15),(x,s*2.78,5.1),(x,s*2.05,5.17)],.051)
    for x in [-5.08,3.93]:
        for y in [2.54,3.14]:
            tube('rail',(x-1.63,s*y,1.66),(x,s*y,4.09),.048)
            tube('rail',(x-1.63,s*y,2.47),(x,s*y,4.9),.022)
        for i in range(10):
            box('panel',x-1.63+i*.18,s*2.84,1.74+i*.26,.22,.62,.053)
    # white emergency raft containers and orange marker buoy
    for x in [-4.52,-2.56]:
        for d in [-.64,.64]:
            box('dark',x+d,s*1.80,4.36,.16,.84,.42)
        tube('white',(x-.89,s*1.8,4.91),(x+.89,s*1.8,4.91),.42,16)
        for d in [-.54,.54]:
            tube('grey',(x+d-.04,s*1.8,4.91),(x+d+.04,s*1.8,4.91),.434,16)
    cyl('orange',.19,s*1.87,4.69,.32,1.)
for y in [-1.3,-.67,0,.67,1.3]:
    tube('glass',(8.76,y,3.36),(8.87,y,3.36),.168,14)
for x in [5.51,7.68]:
    cyl('light',x,0,6.38,.24,.25)
    cyl('dark',x,0,6.58,.16,.17)

section='05 Maszt, komin i anteny'
# White slanted lower mast, dark upper mast, radar bar and open platforms.
box('hull',-1.10,0,5.23,1.96,2.24,2.22)
box('rubber',-1.10,0,6.42,2.03,2.31,.32)
for s in [-1,1]:
    cyl('black',-1.4,s*.5,6.66,.35,.47)
    for i in range(7):
        box('dark',-1.1,s*1.14,5.04+.135*i,1.42,.062,.07)
    for x in [2.26,3.54]:
        tube('grey',(x,s*.85,6.2),(x-.84,s*.34,9.21),.09,8)
    for i in range(4):
        tube('light',(2.26-.2*i,s*(.85-i*.13),6.3+i*.69),
             (3.3-.2*i,s*(.72-i*.13),6.99+i*.69),.04,6)
    tube('dark',(2.38,s*.8,6.3),(1.83,s*1.87,8.48),.035,6)
    tube('grey',(6.34,s*1.81,6.24),(6.34,s*1.81,6.7),.12)
    tube('black',(6.34,s*1.81,6.7),(6.24,s*1.82,8.06),.031)
    cyl('white',2.24,s*2.42,8.70,.22,.33)
    cyl('dark',2.41,s*1.88,10.26,.15,.23)
    tube('black',(2.41,s*1.88,10.36),(2.41,s*1.88,11.43),.022,6)
    tube('panel',(2.18,s*2.38,8.35),(1.67,s*.1,12.86),.016,6)
    tube('panel',(1.66,s*.20,12.92),(-5.45,s*2.17,4.14),.012,5)
    tube('black',(3.4,s*1.76,6.19),(2.49,s*1.76,13.43),.035,6,.009)
    tube('black',(-5.14,s*1.19,4.18),(-6.48,s*1.19,14.2),.037,6,.008)
    cyl('dark',4.72,s*1.45,6.54,.136,.59)
    cyl('light',4.72,s*1.45,6.89,.23,.22)
tube('grey',(3.06,0,6.23),(2.11,0,9.53),.36,8,.27)
tube('black',(2.16,0,9.1),(1.42,0,13.62),.278,9,.139)
tube('black',(1.42,0,13.5),(1.42,0,16.5),.062,8,.028)
box('grey',2.24,0,8.42,.44,5.31,.15)
box('grey',2.4,0,9.19,2.19,2.1,.18)
box('black',2.4,0,10.11,.48,4.27,.14)
box('black',1.8,0,11.93,.35,2.18,.08)
for s in [-1,1]:
    path('black',[(1.98,0,10.96),(2.4,s*1.79,10.12)],.055)
    path('rail',[(1.62,s*.98,9.32),(1.62,s*.98,9.89),(2.9,s*.98,9.89),(2.9,s*.98,9.32)],.021)
    for j in range(3):
        cyl('black',1.8,s*(.32+j*.29),12.19,.027,.45)
cyl('white',3.09,0,9.55,.29,.45)
box('white',3.09,0,9.89,.23,3.27,.21)
for z in [12.83,13.32,14.33,15.10,16.10]:
    cyl('dark',1.41,0,z,.13,.105)
    cyl('red' if z>15 else 'white',1.41,0,z+.115,.094,.126)
section='06 Pokład rufowy'
for s in [-1,1]:
    for y in [1.32,1.98]:
        box('dark',-12.31,s*y,1.624,12.6,.126,.112)
        box('rail',-12.31,s*y,1.70,12.6,.138,.047)
    # Aft davits and pulleys
    for x in [-9.55,-16.50]:
        y=s*(2.3 if x>-12 else 2.12)
        cyl('hull',x,y,1.86,.27,.54)
        path('grey',[(x,y,2.),(x,y,3.76),(x-.24,y+s*.23,4.19),(x-1.19,y+s*.45,4.39)],.136,8)
        path('panel',[(x,y,2.6),(x-.96,y+s*.42,4.32)],.067)
        tube('dark',(x-1.1,y+s*.45,4.34),(x-1.1,y+s*.45,3.16),.017,6)
        cyl('brass',x-1.1,y+s*.45,3.11,.085,.19)
    for i,x in enumerate([-13.28,-7.59]):
        box('hull',x,s*2.08,1.99,2.46,.92,.62)
        tube('grey',(x-1.26,s*2.07,2.68),(x+.91,s*2.07,2.68),.397,14)
        tube('grey',(x+.91,s*2.07,2.68),(x+1.53,s*2.07,2.68),.397,14,.095)
        tube('orange',(x-1.26,s*2.07,2.68),(x-1.16,s*2.07,2.68),.413,14)
        box('dark',x-.78,s*2.07,2.7,.74,.075,1.15)
    for x in [-17.62,-15.08,-11.8,-7.0]:
        box('hull',x,s*2.64,1.8,.74,.49,.5)
for x,r in [(-7.09,.86),(-10.52,.72),(-14.21,.66)]:
    z=1.81+r
    tube('rope',(x,-.85,z),(x,.85,z),r*.82,24)
    for s in [-1,1]:
        box('grey',x,s*.98,z-.25,1.5,.17,r*1.71)
        tube('hull',(x,s*.78,z),(x,s*.94,z),r,20)
        tube('dark',(x,s*1.,z),(x,s*1.19,z),r*.41,16)
    for k in range(8):
        y=-.7+.2*k
        tube('brass',(x,y,z),(x,y+.055,z),r*.839,18)
tube('grey',(-18.13,0,1.57),(-19.1,0,5.34),.043)
for i,col in enumerate(['red','white']):
    box(col,-19.67,0,4.694+.375*i,1.44,.027,.375)
section='07 Pokład dziobowy • atrapa'
cyl('panel',11.52,0,2.26,1.43,.34,24)
cyl('grey',11.52,0,2.53,.91,.32,20)
box('hull',11.58,0,2.95,1.48,1.81,.68)
for s in [-1,1]:
    box('grey',11.69,s*.75,3.28,1.66,.41,.83)
    box('dark',11.39,s*.75,3.66,.41,.39,.19)
    tube('dark',(11.46,s*.23,3.25),(14.31,s*.23,3.87),.086,8,.05)
    tube('black',(14.27,s*.23,3.86),(14.53,s*.23,3.93),.074,8)
tube('rail',(18.72,0,2.65),(18.72,0,4.86),.031)

# One object per editable group and material. Non-destructive manual edits can
# be baked again with Tools/bake_ship.py, without rerunning this generator.
collections={}
for (group,mat),(verts,faces) in parts.items():
    if group not in collections:
        collections[group]=bpy.data.collections.new(group)
        scene.collection.children.link(collections[group])
    bm,mesh=mesh_for(verts,faces)
    bm.to_mesh(mesh)
    bm.free()
    mesh.update()
    name=group.split()[0]+'_'+mat
    mesh.name=name
    mesh.materials.append(mats[mat])
    obj=bpy.data.objects.new(name,mesh)
    collections[group].objects.link(obj)
    obj['Export207']=True
scene['Source']='207P | Studium sylwetki 631 | 1 BU = 1 m'
scene['Design_Displacement_m3']=target
for area in bpy.context.screen.areas:
    if area.type=='VIEW_3D':
        region=area.spaces.active.region_3d
        region.view_location=(0,0,4.4)
        region.view_distance=40
        region.view_rotation=Vector((-30,50,-19)).to_track_quat('-Z','Y')
        area.spaces.active.clip_end=5000
        area.spaces.active.shading.color_type='MATERIAL'
        area.spaces.active.overlay.show_overlays=False
bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=str(ROOT/'Art'/'Gardno207P.blend'),compress=True)
exec(compile((ROOT/'Tools'/'bake_ship.py').read_text(encoding='utf-8'),'bake_ship.py','exec'))
