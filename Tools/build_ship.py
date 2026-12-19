"""Generate the lightweight fictional DZIERZGOŃ (647) ship study. Blender 5.3, no external assets.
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
colors = dict(hull='939fa3', deck='39454b', bottom='853d32', boot='1a2831', grey='95a2a8',
              light='bec9cd', dark='364852', rubber='1a242e', brass='aa8755', glass='11212c',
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
          (-7,3.61,1.57,.98),(1,3.67,1.69,1.),(7,3.5,2.14,.96),
          (13,2.61,2.64,.79),(17,1.28,3.03,.50),(19.235,.04,3.34,.15)]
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
    path('hull',[(x,side*w,z-.085) for x,w,z,d in stations],.095,14)
    # A continuous rubbing band and small scuppers replace the oversized bow stencil.
    for x in [-16,-12,-6,-2,2,5,9,13,16]:
        tube('dark',(x,side*(at(x,1)-.14),at(x,2)-.29),(x,side*(at(x,1)+.012),at(x,2)-.29),.046,12)
    for x in [-12.5,-9.5,15]:
        for i in range(5):
            box('white',x,side*(at(x,1)*.983),.25+i*.12,.09,.028,.027)
    for x in [-12.4,-9.1]:
        tube('dark',(x,side*(at(x,1)-.18),.44),(x,side*at(x,1),.44),.124,14)
    tube('panel',(18.7,side*.14,2.43),(18.7,side*.46,2.43),.12,12)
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
def railing(pts,h=1.05):
    for x,y,z in pts:
        tube('rail',(x,y,z),(x,y,z+h),.026,6)
    for scale in [.22,.46,.70,1.0]:
        path('rubber' if scale==1.0 else 'rail',[(x,y,z+h*scale) for x,y,z in pts],.027 if scale==1 else .012,5)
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
# Compact stepped silhouette with solid bridge wings, individual window frames and vents.
house('grey',1.53,4.14,-6.84,8.92,2.38,.67,.06)
house('deck',4.14,4.22,-6.87,8.97,2.43,.67)
house('grey',4.21,6.42,-.8,8.34,2.12,.44,.07)
house('grey',6.42,6.51,-.85,8.39,2.16,.45)
for i in range(-2,3):
    y=i*.66
    box('panel',8.315,y,5.62,.085,.594,.91)
    box('glass',8.36,y,5.62,.045,.505,.80)
    box('light',8.395,y,6.113,.13,.61,.039)
    tube('rubber',(8.392,y+.14,5.34),(8.392,y-.13,5.98),.017,6)
    box('panel',8.91,y,3.64,.06,.53,.64)
    box('glass',8.95,y,3.64,.039,.47,.54)
box('grey',9.01,0,4.19,.7,3.84,.11)
for s in [-1,1]:
    def port(x,y,z,r):
        tube('panel',(x,s*(y-.07),z),(x,s*(y+.027),z),r,20)
        tube('glass',(x,s*(y+.022),z),(x,s*(y+.041),z),r*.78,20)
        ring('rail',(x,s*(y+.05),z),(1,0,0),(0,0,1),r*.93,.017,16)
    def door(x,y,z):
        box('panel',x,y*s,z,.827,.07,1.83)
        box('grey',x,s*(y+.038),z,.75,.07,1.73)
        for k in [-.58,0,.58]:
            box('rail',x+.37,s*(y+.077),z+k,.119,.052,.09)
        path('light',[(x-.31,s*(y+.08),z),(x-.31,s*(y+.13),z+.04),(x-.07,s*(y+.13),z+.04)],.025)
    for x in [5.82,6.64,7.46]:
        box('rail',x,s*2.09,5.67,.66,.09,.88)
        box('panel',x,s*2.135,5.67,.59,.049,.79)
        box('glass',x,s*2.164,5.67,.526,.026,.713)
        box('grey',x,s*2.209,6.13,.73,.19,.04)
    door(4.79,2.11,5.18)
    port(3.38,2.11,5.59,.23)
    for x in [6.64,4,0,-1.7,-4.99]:
        port(x,2.35,3.57,.183)
    for x in [5.22,1.51,-3.69,-6.02]:
        door(x,2.36,2.98)
    box('deck',5.96,2.68*s,4.18,4.45,1.24,.14)
    for z,col in [(4.32,'grey'),(5.41,'rail')]:
        box(col,6.0,3.22*s,z,4.41,.148,.082)
    loft('grey',[[(3.72,3.21*s,4.25),(8.19,3.21*s,4.25),(8.19,3.29*s,4.25),(3.72,3.29*s,4.25)],
                 [(4.37,3.21*s,5.4),(8.19,3.21*s,5.4),(8.19,3.29*s,5.4),(4.37,3.29*s,5.4)]])
    box('grey',8.15,2.69*s,4.84,.1,1.26,1.19)
    box('dark',7.54,s*3.303,4.72,1.06,.04,.32)
    box('red' if s>0 else 'green',7.26,s*3.355,4.73,.14,.12,.21)
    box('grey',7.5,s*3.23,5.43,1.76,.46,.055)
    railing([(x,s*2.4,4.22) for x in [-6.75,-5.7,-4.42,-3,-1.6,-.21,1.12,2.39,3.82]],.99)
    for x in [-5.59,3.62]:
        for y in [2.54,3.12]:
            tube('rail',(x-1.6,s*y,1.66),(x,s*y,4.21),.041)
            tube('rail',(x-1.6,s*y,2.47),(x,s*y,5.03),.023)
        for i in range(11):
            box('panel',x-1.62+i*.16,s*2.84,1.75+i*.247,.22,.62,.053)
    for x in [-5.58,3.2]:
        ring('orange',(x,s*2.47,4.76),(1,0,0),(0,0,1),.32,.072,22)
        for j in range(4):
            a=pi*.5*j
            box('white',x+.32*cos(a),s*2.474,4.76+.32*sin(a),.128,.158,.126)
    for x in [-2.2,-3.9]:
        tube('grey',(x-.77,s*1.72,4.79),(x+.77,s*1.72,4.79),.39,24)
        for d in [-.48,.48]:
            box('dark',x+d,s*1.72,4.36,.16,.79,.27)
            tube('rail',(x+d-.04,s*1.72,4.79),(x+d+.04,s*1.72,4.79),.42,20)
    # Small bridge identification plate. Coordinates run from bow to stern on the port side.
    box('panel',1.55,2.44*s,4.84,1.63,.085,.78)
    for i,digit in enumerate('647'):
        for seg in {'6':'acdefg','4':'bcfg','7':'abc'}[digit]:
            a,b,c,d={'a':(0,1,1,1),'b':(1,1,1,.5),'c':(1,.5,1,0),'d':(0,0,1,0),
                     'e':(0,0,0,.5),'f':(0,.5,0,1),'g':(0,.5,1,.5)}[seg]
            def mark(u,v):return (1.55+s*(.64-i*.5-u*.285),s*2.495,4.57+v*.54)
            tube('white',mark(a,b),mark(c,d),.039,6)
    for x in [.12,2.2]:
        for i in range(6):
            box('panel',x,s*2.095,5.48+.071*i,.43,.112,.041)
    for x in [1.4,4.31,7.58]:
        cyl('grey',x,1.94*s,6.78,.116,.61)
        tube('rail',(x,1.94*s,7.075),(x,1.94*s,12.95),.024,8,.01)
    path('rail',[(8.21,1.8*s,6.64),(-.74,1.8*s,6.64)],.035)
    for x in range(8): cyl('grey',x,1.8*s,6.57,.022,.16)
    box('panel',.18,1.7*s,6.98,3.12,.08,.97)
    tube('grey',(-4.76,1.34*s,4.24),(-4.76,1.34*s,11.86),.047,8,.013)

section='04 Rufa • okucia, włazy i pomost'
for x,z,label in [(-6.86,2.0,'lower'),(-.87,4.32,'upper')]:
    # Raised frames, handles, pipework and side vents on both aft bulkheads.
    box('panel',x,.18,z+.92,.086,.89,1.84)
    box('grey',x-.065,.18,z+.92,.09,.79,1.76)
    box('hull',x-.119,.18,z+.92,.043,.66,1.56)
    path('light',[(x-.13,-.08,z+.9),(x-.20,-.08,z+.9),(x-.20,.15,z+.9)],.032,8)
    for dz in [.34,.87,1.42]:
        box('rail',x-.11,.61,z+dz,.088,.128,.088)
    for side in (-1,1):
        for j in range(7):
            box('panel',x,side*1.36,z+.57+j*.069,.17,.48,.034)
        path('rail',[(x-.085,side*1.84,z),(x-.085,side*1.84,z+1.66),(x-.085,side*1.74,z+1.77),
                     (x-.085,side*.88,z+1.77)],.036)
        tube('panel',(x+.036,side*1.34,z+1.38),(x-.047,side*1.34,z+1.38),.191,24)
        tube('glass',(x-.048,side*1.34,z+1.38),(x-.067,side*1.34,z+1.38),.152,24)
        ring('rail',(x-.074,side*1.34,z+1.38),(0,1,0),(0,0,1),.178,.016,20)
    box('dark',x-.08,0,z+1.96,.21,.53,.13)
    box('white',x-.20,0,z+1.96,.074,.43,.076)
for y in [-.86,-.42]:
    path('rail',[(-1.06,y,4.25),(-1.06,y,6.65),(-.74,y,6.8),(-.43,y,6.8)],.032)
for j in range(9):tube('grey',(-1.063,-.85,4.39+.255*j),(-1.063,-.426,4.39+.255*j),.023)
railing([(-6.78,y,4.22) for y in [-2.4,-1.47,-.55,.59,1.47,2.4]],.96)
for side in [-1,1]:
    path('panel',[(8.58,side*2.,3.96),(7.94,side*2.445,3.98),(-6.72,side*2.445,4.01)],.044)
    for x in [-5.64,-3.69,1.51,5.22]:
        for d in [-.29,.29]:
            for z in [2.26,2.94,3.7]:
                tube('rail',(x+d,2.482*side,z),(x+d,2.51*side,z),.028,8)
    for x in [-16.95,-15.58]:
        cyl('panel',x,side*.42,1.73,.27,.25,18)
        cyl('rubber',x,side*.42,1.86,.31,.064,18)
    for j in range(5):
        path('rope',[(-16.94,side*.42,1.83+j*.034),(-16.8,side*.79,1.84+j*.034),
                    (-15.55,side*.77,1.85+j*.034),(-15.27,side*.43,1.82+j*.034),
                    (-15.52,side*.16,1.82+j*.034),(-16.99,side*.16,1.82+j*.034),
                    (-17.21,side*.45,1.82+j*.034),(-16.8,side*.79,1.84+j*.034)],.024)
    tube('grey',(-18.9,side*2.29,1.65),(-18.98,side*2.29,2.64),.034)
    for z in [1.97,2.28,2.61]:
        tube('rail',(-18.98,side*2.29,z),(-19.1,side*.53,z),.019,8)
    for x in [-18.79,-18.48]:
        cyl('rubber',x,side*1.65,1.77,.11,.38,16)
        cyl('panel',x,side*1.65,1.989,.147,.062,16)
    path('dark',[(-19.25,side*.47,.52),(-19.31,side*.47,1.54),(-19.09,side*.47,1.81)],.024)
    for j in range(4):
        tube('rail',(-19.32,0,.68+.23*j),(-19.32,side*.47,.68+.23*j),.023)
section='05 Maszt i platformy'
# Solid pale column with offset upper tier and a pair of cantilevered platforms.
house('grey',6.51,7.13,-1.16,1.74,1.55,.18,.1)
tube('grey',(.27,0,7.12),(-.01,0,10.63),.495,30,.37)
for side in [-1,1]:
    tube('grey',(.2,side*.26,7.31),(-.37,side*.26,10.4),.15,12)
    tube('grey',(-.35,side*.21,7.14),(-.59,side*.21,10.48),.032,10)
    path('panel',[(.1,side*.44,7.32),(.03,side*.48,8.65),(-.1,side*.45,10.55)],.036)
    tube('light',(-1.59,side*.34,13.43),(-1.59,side*.34,14.01),.035)
    cyl('white',-1.59,side*.34,14.08,.074,.14)
box('grey',.06,0,8.24,2.01,1.24,.117)
box('grey',-.31,0,10.53,3.12,1.42,.235)
tube('grey',(-1.32,0,10.55),(-1.47,0,13.41),.286,12,.134)
box('grey',-1.45,0,13.43,1.11,1.14,.136)
tube('rail',(-1.46,0,13.47),(-1.46,0,16.78),.052,10,.014)
for z in [8.44,10.84,12.13,13.77]:
    x=.78 if z<11 else -1.32
    cyl('dark',x,0,z,.127,.21)
    cyl('white',x,0,z+.19,.096,.165)
for s in [-1,1]:
    tube('grey',(.01,.22*s,9.83),(1.04,.45*s,10.48),.088)
    tube('grey',(.01,.22*s,9.83),(-1.36,.45*s,10.48),.088)
    tube('panel',(-1.45,s*.49,13.47),(-.91,s*1.66,6.58),.012,5)
    box('grey',-1.04,.65*s,11.74,.35,1.15,.095)
    cyl('red',-1.04,s*1.06,11.94,.092,.32)
    cyl('brass',.75,.54*s,8.49,.128,.3)
for i in range(12): box('panel',-.35-.02*i,0,7.23+.251*i,.12,.46,.036)
box('light',.9,0,11.06,.16,2.47,.146)
tube('grey',(.84,0,11.14),(.84,0,11.94),.101)
cyl('panel',.84,0,12.05,.145,.22)
section='06 Pokład rufowy'
for s in [-1,1]:
    for y in [1.32,1.98]:
        box('dark',-12.31,s*y,1.624,12.6,.126,.112)
        box('rail',-12.31,s*y,1.70,12.6,.138,.047)
    # Aft davits and pulleys
    for x in [-15.72]:
        y=s*(2.3 if x>-12 else 2.12)
        cyl('hull',x,y,1.86,.27,.54)
        path('grey',[(x,y,2.),(x,y,3.76),(x-.24,y+s*.23,4.19),(x+1.85,y+s*.45,4.95)],.136,8)
        path('panel',[(x,y,2.6),(x+1.55,y+s*.42,4.82)],.067)
        tube('dark',(x+1.85,y+s*.45,4.92),(x+1.85,y+s*.45,3.16),.017,6)
        cyl('brass',x+1.85,y+s*.45,3.11,.085,.19)
    for i,x in enumerate([-10.37]):
        box('hull',x,s*2.08,1.99,2.46,.92,.62)
        tube('grey',(x-1.26,s*2.07,2.68),(x+.91,s*2.07,2.68),.397,14)
        tube('grey',(x+.91,s*2.07,2.68),(x+1.53,s*2.07,2.68),.397,14,.095)
        tube('orange',(x-1.26,s*2.07,2.68),(x-1.16,s*2.07,2.68),.413,14)
        box('dark',x-.78,s*2.07,2.7,.74,.075,1.15)
    for x in [-17.62,-15.08,-11.8,-7.0]:
        box('hull',x,s*2.64,1.8,.74,.49,.5)
for x,r in [(-8.33,1.12),(-11.49,.62),(-14.21,.46)]:
    z=1.81+r
    tube('rubber',(x,-.85,z),(x,.85,z),r*.82,24)
    for s in [-1,1]:
        box('grey',x,s*.98,z-.25,1.5,.17,r*1.71)
        tube('hull',(x,s*.78,z),(x,s*.94,z),r,20)
        tube('dark',(x,s*1.,z),(x,s*1.19,z),r*.41,16)
    for k in range(25):
        y=-.79+.065*k
        tube('panel',(x,y,z),(x,y+.044,z),r*.839,18)
tube('grey',(-18.13,0,1.57),(-19.1,0,5.34),.043)
for s in [-1,1]:
    box('red',-7.57,s*1.85,2.38,1.17,.97,1.47)
    for k in range(4):
        tube('green',(-8.55,s*(1.46+k*.34),1.81),(-8.17,s*(1.46+k*.34),3.29),.13,12,.061)
    for x in [-12.9,-16.87]:
        cyl('dark',x,s*1.26,1.95,.32,.71,16)
        for j in range(9): cyl('rail',x,s*1.26,1.73+.06*j,.345,.024,16)
    ring('orange',(-14.37,s*2.7,2.48),(1,0,0),(0,0,1),.29,.072,16)
    for i in range(4):
        path('rope',[(3.7,s*3.23,2.96),(4.18+i*.156,s*3.38,2.4),(4.72+i*.083,s*3.28,2.94)],.029)
for i,col in enumerate(['red','white']):
    def flag(t,z):
        return (-18.98-t*1.34,.14*sin(9*t)+.18*t,z-.21*t+.025*sin(t*12))
    z=4.46+.33*i
    for j in range(16):
        a,b=j/16,(j+1)/16
        loft(col,[[flag(t,z),flag(t,z+.33),Vector(flag(t,z+.33))+Vector((0,.012,0)),
                   Vector(flag(t,z))+Vector((0,.012,0))] for t in (a,b)])
section='07 Pokład dziobowy • atrapa'
cyl('panel',11.52,0,2.26,1.43,.34,24)
cyl('grey',11.52,0,2.53,.91,.32,20)
loft('hull',[[(11.52+r*cos(i*pi/12),r*sin(i*pi/12),z) for i in range(24)]
             for z,r in [(2.61,.91),(3.1,.94),(3.39,.86),(3.67,.66),(3.81,.36),(3.85,.1)]])
for s in [-1,1]:
    box('grey',11.55,s*.81,3.04,1.25,.25,.58)
    box('glass',11.4,s*.726,3.44,.55,.055,.23)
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
scene['Source']='Fikcyjna jednostka DZIERZGOŃ 647 | sylwetka inspirowana 207P | 1 BU = 1 m'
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
bpy.ops.wm.save_as_mainfile(filepath=str(ROOT/'Art'/'Gardno207P_Baltyk.blend'),compress=True)
exec(compile((ROOT/'Tools'/'bake_ship.py').read_text(encoding='utf-8'),'bake_ship.py','exec'))
