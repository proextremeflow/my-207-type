"""Outfit of a Project 207P hull (pennant 631), executed inside Tools/build_ship_hd.py.

Positions were read from public side, bow and stern photographs (Docs/Model.md) scaled by the published
38.47 m length. Expected accuracy is about 0.2 m. No photograph is copied into the model.
X forward, Y port, Z up, metres, origin amidships on the waterline.
Needs: box cyl tube path ring loft sweep emit sheer wide shell g islands Vector bpy.
"""

def turned(m, x, y, rows, n=40):
    """Body of revolution about a vertical axis from (z, radius) rows."""
    loft(m, [[(x+r*cos(2*pi*i/n), y+r*sin(2*pi*i/n), z) for i in range(n)] for z, r in rows], 0)

def inset(poly, d):
    """Shrink a counter-clockwise polygon by d."""
    out, n = [], len(poly)
    for i in range(n):
        (ax, ay), (bx, by), (cx, cy) = poly[i-1], poly[i], poly[(i+1) % n]
        u, v = Vector((bx-ax, by-ay)).normalized(), Vector((cx-bx, cy-by)).normalized()
        k = Vector((-u.y-v.y, u.x+v.x))
        q = max(.35, 1+u.dot(v))
        out.append((bx+d*k.x/q, by+d*k.y/q))
    return out

def slab(m, poly, half, r=.07, y0=0):
    """Side profile (x, z) given across the beam, with rounded edges."""
    if sum(a[0]*b[1]-b[0]*a[1] for a, b in zip(poly, poly[1:]+poly[:1])) < 0: poly = poly[::-1]
    rows = [(-half, r), (-half+.3*r, .3*r), (-half+r, 0), (half-r, 0), (half-.3*r, .3*r), (half, r)]
    loft(m, [[(x, y0+y, z) for x, z in inset(poly, d)] for y, d in rows], 0)

def outline(x0, x1, w, r, r0=.12):
    """Deck-house plan with round corners, counter-clockwise."""
    pts = []
    for cx, cy, rad, start in ((x1-r, w-r, r, 0), (x0+r0, w-r0, r0, 90), (x0+r0, -w+r0, r0, 180), (x1-r, -w+r, r, 270)):
        for k in range(7):
            a = radians(start+15*k)
            pts.append((cx+rad*cos(a), cy+rad*sin(a)))
    return pts

def block(m, rows, roof=.09):
    """Stack of outlines (z, x0, x1, half width, front radius). The top edge is rounded like laminate."""
    rows = list(rows)
    z, x0, x1, w, r = rows[-1]
    rows[-1] = (z-roof, x0, x1, w, r)
    rows += [(z-.3*roof, x0+.03, x1-.03, w-.03, r), (z, x0+roof, x1-roof, w-roof, max(.05, r-roof*.5))]
    loft(m, [[(x, y, zz) for x, y in outline(a, b, c, d)] for zz, a, b, c, d in rows], 0)

def lantern(x, y, z, glass='lens', k=1.):
    """The yellow cast navigation lantern that stands on every arm of the mast."""
    cyl('yellow', x, y, z, .1*k, .05*k)
    cyl(glass, x, y, z+.1*k, .07*k, .16*k)
    cyl('yellow', x, y, z+.2*k, .1*k, .05*k)
    turned('yellow', x, y, [(z+.22*k, .09*k), (z+.27*k, .05*k), (z+.3*k, .02*k)], 20)
    for i in range(4):
        a = pi*i/2+.4
        tube('yellow', (x+.095*k*cos(a), y+.095*k*sin(a), z), (x+.095*k*cos(a), y+.095*k*sin(a), z+.2*k), .011*k)

def flood(x, y, z, dx, dy=0):
    """White enamel deck lamp on a short arm."""
    tube('grey', (x, y, z), (x+dx, y+dy, z+.04), .022)
    turned('white', x+dx, y+dy, [(z-.05, .135), (z-.03, .13), (z+.02, .05), (z+.07, .03)], 20)
    cyl('lamp', x+dx, y+dy, z-.06, .05, .05)

def words(m, text, place, size, depth=.012):
    """Raised lettering. place(u, v, w) maps the text plane to the ship."""
    curve = bpy.data.curves.new('Text', 'FONT')
    curve.body, curve.size, curve.align_x, curve.align_y = text, size, 'CENTER', 'CENTER'
    curve.extrude, curve.offset, curve.resolution_u = depth, size*.018, 3
    obj = bpy.data.objects.new('Text', curve)
    bpy.context.scene.collection.objects.link(obj)
    bpy.context.view_layer.update()
    mesh = obj.evaluated_get(bpy.context.evaluated_depsgraph_get()).to_mesh()
    emit(m, [place(*v.co) for v in mesh.vertices], [tuple(p.vertices) for p in mesh.polygons], 0)
    bpy.data.objects.remove(obj)

def lifebuoy(x, y, z, u=(1, 0, 0)):
    ring('orange', (x, y, z), u, (0, 0, 1), .3, .065)
    for i in range(4):
        a = pi*i/2+pi/4
        c = Vector((x, y, z))+.3*(Vector(u)*cos(a)+Vector((0, 0, 1))*sin(a))
        box('white', c.x, c.y, c.z, .13 if u[0] else .15, .15 if u[0] else .13, .13)

# ---------------------------------------------------------------- hull fittings
g['section'] = '01 Kadłub • okucia'
def patch(m, side, rows, off):
    """Closed plate lying on the shell: rows of (z, x aft, x forward)."""
    verts, faces = [], []
    for z, a, b in rows:
        for x, o in ((a, off), (b, off), (b, -.03), (a, -.03)): verts.append((x, side*(shell(x, z)+o), z))
    n = len(rows)
    for i in range(n-1):
        for k in range(4): faces.append((4*i+k, 4*i+(k+1) % 4, 4*i+4+(k+1) % 4, 4*i+4+k))
    faces += [(0, 1, 2, 3), tuple(range(4*n-1, 4*n-5, -1))]
    emit(m, verts, faces, 0)
for s in (1, -1):
    # Black spray plates around the two exhausts of each side, upright edge forward.
    for x, w in ((-5.75, .86), (-9.4, .72)):
        patch('black', s, [(.09+.1*i, x-w*(1-i/10)-.004, x) for i in range(11)], .02)
        y = shell(x-.24, .36)
        tube('dark', (x-.24, s*(y-.1), .36), (x-.24, s*(y+.06), .36), .16)
        tube('black', (x-.24, s*(y+.04), .36), (x-.24, s*(y+.064), .36), .105)
    y = shell(-1.1, .2)
    tube('dark', (-1.1, s*(y-.05), .2), (-1.1, s*(y+.03), .2), .055)
    for x in (-15.6, 16.1):                                # draught marks
        for i, t in enumerate(('24', '28') if x > 0 else ('30', '32')):
            z = .3+.2*i
            words('white', t, lambda u, v, w, x=x, z=z: (x-s*u, s*(shell(x-s*u, z+v)+.012+w), z+v), .15, .004)
# One anchor housed on the stem between two dark pockets.
def stem(z): return 17.82+1.38*(z/3.05)**.9
for s in (1, -1):
    patch('black', s, [(2.0+.06*i, stem(2.0+.06*i)-.36-.025*i, stem(2.0+.06*i)-.12) for i in range(9)], .012)
    path('dark', [(stem(1.75)+.12, 0, 1.72), (stem(1.75)+.1, s*.24, 1.8), (stem(2.1)+.02, s*.36, 2.18)], .055)
    tube('dark', (stem(2.1)+.03, s*.33, 2.08), (stem(2.1), s*.39, 2.36), .1, r2=.015)
tube('dark', (stem(1.75)+.12, 0, 1.68), (stem(2.6)+.06, 0, 2.62), .065)
tube('dark', (stem(1.75)+.12, -.2, 1.72), (stem(1.75)+.12, .2, 1.72), .07)
box('hull', stem(2.75)+.02, 0, 2.72, .34, .3, .16)
# Stern: raised central roller, two overhanging platforms and the name.
TD = sheer(-18.2)
tube('rail', (-19.16, -1.45, TD+.02), (-19.16, 1.45, TD+.02), .115)
box('grey', -19.0, 0, TD-.16, .34, 3.1, .07)
for y in (-.95, -.32, .32, .95): box('grey', -19.08, y, TD-.1, .2, .04, .13)
for s in (1, -1):
    box('grey', -19.1, s*1.56, TD, .52, .1, .36)
    tube('rail', (-19.05, s*1.56, TD+.18), (-19.05, s*1.56, TD+.36), .05)
    box('deck', -18.9, s*2.17, TD+.03, 1.1, 1.06, .045)
    for y in (1.8, 2.5):
        slab('grey', [(-18.55, TD+.01), (-19.4, TD+.01), (-19.4, TD-.06), (-19.28, TD-.36), (-19.2, TD-.36)], .025, .006, s*y)
words('white', 'GARDNO', lambda u, v, w: (-19.25+.04*((.75+v)/1.2)-w, -u, .78+v), .42)

# ---------------------------------------------------------------- lower deck-house
g['section'] = '04 Nadbudówka • pokładówka'
H = 4.30                                                   # upper deck
block('grey', [(1.6, -4.72, 10.12, 2.56, .95), (H-.02, -4.72, 9.72, 2.50, .95)], .1)
loft('deck', [[(x, y, z) for x, y in outline(-4.55, 8.9, 2.34, .9)] for z in (H-.03, H+.012)], 0)
# Sloping shoulder which carries the raked front into the wheelhouse.
loft('grey', [[(x, y, z) for x, y in outline(a, b, w, r)] for z, a, b, w, r in
              ((H-.08, 7.4, 9.6, 2.36, .9), (H+.14, 7.4, 9.5, 2.28, .85), (H+.42, 7.4, 9.36, 2.1, .6), (H+.5, 7.4, 9.28, 1.99, .45))], 0)

CORNERS = ((1, 1, 0), (-1, 1, 90), (-1, -1, 180), (1, -1, 270))
def rounded(w, h, r):
    """Rounded rectangle around the origin, counter-clockwise."""
    return [(i*(w/2-r)+r*cos(radians(q+18*k)), j*(h/2-r)+r*sin(radians(q+18*k))) for i, j, q in CORNERS for k in range(6)]
def door(x, y, z, side, h=1.74, w=.68):
    """Watertight door with round corners, pressed panels and dogs."""
    def plate(m, ww, hh, r, a, b): loft(m, [[(x+u, side*(y+off), z+v) for u, v in rounded(ww, hh, r)] for off in (a, b)], .006)
    plate('grey', w+.14, h+.14, .2, -.03, .03)
    plate('hull', w, h, .16, 0, .075)
    plate('grey', w-.2, h*.42, .09, .07, .086)
    for dz in (-.6, 0, .6):
        tube('rail', (x+w*.43, side*(y+.08), z+dz-.06), (x+w*.43, side*(y+.08), z+dz+.06), .02)
        tube('dark', (x-w*.4, side*(y+.09), z+dz+.05), (x-w*.14, side*(y+.1), z+dz-.04), .015)
def porthole(x, y, z, side, r=.17, m='brass'):
    tube('grey', (x, side*(y-.05), z), (x, side*(y+.03), z), r+.06)
    ring(m, (x, side*(y+.035), z), (1, 0, 0), (0, 0, 1), r+.025, .028)
    tube('glass', (x, side*(y-.02), z), (x, side*(y+.036), z), r)
    for i in range(8):
        a, b = x+(r+.03)*cos(i*pi/4), z+(r+.03)*sin(i*pi/4)
        tube('rail', (a, side*(y+.05), b), (a, side*(y+.068), b), .011)
def side_ladder(x, y, z0, z1, side):
    for d in (-.2, .2): path('black', [(x+d, side*(y+.02), z0), (x+d, side*(y+.13), z0+.06), (x+d, side*(y+.13), z1), (x+d, side*(y-.22), z1+.02)], .022)
    for i in range(int((z1-z0)/.29)): tube('black', (x-.2, side*(y+.13), z0+.24+.29*i), (x+.2, side*(y+.13), z0+.24+.29*i), .016)
Y0 = 2.53
door(-.65, Y0, 2.98, 1)
door(-4.2, Y0, 2.98, 1, w=.6)
door(-1.0, Y0, 2.98, -1)
door(-4.2, Y0, 2.98, -1, w=.6)
for x in (7.75, 4.95): porthole(x, Y0-.03, 3.95, 1)
for x in (1.6, 2.7, 6.6): porthole(x, Y0-.03, 3.7, -1)
side_ladder(-1.95, Y0, 1.95, 4.4, -1)
for s in (1, -1):
    for a, b, z in ((.7, 4.5, 3.36), (4.7, 9.0, 3.52), (-1.5, -3.4, 3.3)):          # grab rails
        tube('black', (a, s*(Y0+.07), z), (b, s*(Y0+.07), z), .02)
        for k in range(5): tube('black', (a+(b-a)*k/4, s*(Y0-.03), z), (a+(b-a)*k/4, s*(Y0+.07), z), .016)
    path('grey', [(4.4, s*(Y0+.02), H-.22), (-4.5, s*(Y0+.02), H-.22)], .024)       # cable run
    for x in (-2.8, -3.35, 4.4): flood(x, s*Y0, 4.2, 0, s*.2)
    box('red', -3.75, s*(Y0+.05), 3.2, .28, .16, .38)
    box('grey', 6.35, s*(Y0+.02), 2.95, .4, .1, .5)
    path('grey', [(4.6, s*(Y0+.1), 2.0), (4.6, s*(Y0+.1), 2.7), (4.75, s*(Y0+.1), 2.86), (4.9, s*(Y0+.1), 2.7), (4.9, s*(Y0+.1), 2.55)], .035)
    # Forward bulkhead.
    y = s*1.45
    tube('grey', (9.7, y, 3.75), (9.86, y, 3.75), .24)
    ring('brass', (9.87, y, 3.75), (0, 1, 0), (0, 0, 1), .2, .03)
    tube('glass', (9.8, y, 3.75), (9.875, y, 3.75), .175)
    # Orange mooring lines on reels before the house.
    cx, cy, cz = 10.75, s*1.95, sheer(10.6)+.5
    for d in (-.36, .36): tube('grey', (cx, cy+d-.02, cz), (cx, cy+d+.02, cz), .4)
    for k in range(9): ring('orange', (cx, cy-.3+.075*k, cz), (1, 0, 0), (0, 0, 1), .27, .036)
    for d in (-.42, .42): box('grey', cx, cy+d, sheer(10.6)+.27, .3, .05, .54)
box('dark', 9.93, .2, 3.2, .14, .7, .6)
tube('light', (9.75, .75, 4.0), (10.08, .75, 3.98), .05, r2=.14)
lifebuoy(10.02, -.75, 3.3, (0, 1, 0))
# Aft bulkhead.
box('dark', -4.75, 0, 3.3, .07, 1.3, 1.1)
for i in range(9): box('grey', -4.8, 0, 2.84+.115*i, .05, 1.24, .05)
for y in (-1.5, 1.5): flood(-4.74, y, 4.1, -.2)

# ---------------------------------------------------------------- wheelhouse and chart room
g['section'] = '04 Nadbudówka • sterówka'
R1, R2 = 6.80, 6.28
block('grey', [(H-.02, 1.0, 6.6, 1.63, .1), (R2, 1.22, 6.6, 1.60, .1)], .08)
block('grey', [(H-.02, 4.3, 6.6, 1.63, .1), (R1, 4.42, 6.6, 1.60, .1)], .08)
block('grey', [(H+.42, 6.35, 9.31, 2.0, .36), (R1, 6.35, 8.86, 1.95, .34)], .09)
def front(z): return 9.31+(8.86-9.31)*(z-H-.42)/(R1-.09-H-.42)
def window(cy, cz, w, h):
    """Framed window on the raked front with a rotating clear-view screen. cy runs to port."""
    n = Vector((1, 0, .19)).normalized()
    up = Vector((-.19, 0, 1)).normalized()
    c = Vector((front(cz), cy, cz))
    def rect(ww, hh, r, off): return [c+Vector((0, u, 0))+up*v+n*off for u, v in rounded(ww, hh, r)]
    loft('rail', [rect(w+.14, h+.14, .12, -.03), rect(w+.14, h+.14, .12, .035)], .008)
    loft('rubber', [rect(w+.04, h+.04, .09, -.02), rect(w+.04, h+.04, .09, .042)], .004)
    loft('glass', [rect(w, h, .07, -.02), rect(w, h, .07, .047)], 0)
    for u, v in rounded(w+.09, h+.09, .1)[::3]:
        q = c+Vector((0, u, 0))+up*v
        tube('rail', q+n*.03, q+n*.047, .011)
    q = c+n*.05
    ring('rail', q, (0, 1, 0), up, .235, .012)
    tube('dark', q, q+n*.05, .055)
    tube('dark', q+up*-.23, q+up*.23, .012)
window(0, 5.98, .95, .72)
for s in (1, -1): window(s*1.08, 5.98, .56, .72)
box('white', front(6.52)+.015, 0, 6.52, .03, .26, .28); box('red', front(6.52)+.025, 0, 6.52, .03, .2, .22)
for s in (1, -1):
    W = 1.955
    door(8.0, W, 5.3, s, 1.8, .66)
    box('rail', 7.25, s*W, 5.95, .58, .07, .8)               # side window beside the door
    box('glass', 7.25, s*(W+.012), 5.95, .44, .07, .66)
    box('rail', 6.34, s*1.79, 5.95, .05, .28, .78)           # narrow window looking aft
    box('glass', 6.325, s*1.79, 5.95, .05, .18, .62)
    path('grey', [(8.88, s*1.9, R1-.04), (9.2, s*1.96, 5.5), (9.34, s*2.06, 4.85), (9.3, s*2.35, 4.5), (9.2, s*2.6, 4.2)], .032)     # washdown pipe
    path('grey', [(8.7, s*1.72, R1+.09), (6.5, s*1.72, R1+.09), (6.2, s*1.42, R1+.09), (4.6, s*1.42, R1+.09)], .026)
    for x, q in ((8.5, 1.72), (7.5, 1.72), (6.7, 1.72), (5.4, 1.42)): tube('grey', (x, s*(q-.04), R1-.04), (x, s*q, R1+.09), .015)
    porthole(5.9, 1.60, 5.98, s, .18, 'rail')
    for x, m in ((4.98, 'green'), (4.66, 'red')):            # daylight signal lanterns
        cyl('yellow', x, s*1.72, 6.52, .09, .26)
        cyl(m, x, s*1.745, 6.52, .075, .16)
        tube('grey', (x, s*1.58, 6.55), (x, s*1.7, 6.55), .02)
    for x, z0, z1 in ((3.75, 5.6, 6.05), (2.25, 5.6, 6.05), (2.65, 4.75, 5.4), (2.25, 4.95, 5.4)):       # louvres
        box('black', x, s*1.625, (z0+z1)/2, .3, .05, z1-z0)
        for k in range(int((z1-z0)/.07)): box('grey', x, s*1.655, z0+.05+.07*k, .3, .04, .022)
for x, y, z in ((6.28, 1.76, 6.45), (6.28, -1.76, 6.45), (7.6, 1.2, R1), (8.45, -1.4, R1)):                # whip aerials on cast brackets
    if abs(y) > 1.7: box('grey', x, y, z-.02, .24, .26, .08)
    turned('grey', x, y, [(z, .1), (z+.28, .085), (z+.36, .05), (z+.38, .11), (z+.43, .05), (z+.48, .02)], 24)
    tube('light', (x, y, z+.45), (x, y, z+5.6), .02, r2=.006)
path('grey', [(8.7, 1.72, R1+.09), (8.74, 1.4, R1+.09), (8.74, -1.4, R1+.09), (8.7, -1.72, R1+.09)], .026)
# Bridge wings: deep bulwark, cut away aft, deflector lip, recess for the side light.
WING = [(5.3, 3.32), (5.6, 3.32), (6.15, 3.32), (6.8, 3.32), (7.5, 3.32), (8.2, 3.32), (8.55, 3.26), (8.82, 3.06), (8.97, 2.75), (9.02, 2.4), (9.04, 1.94)]
TOPS = [4.78, 5.08, 5.72]+[5.74]*8
def outward(i):
    a, b = WING[max(0, i-1)], WING[min(len(WING)-1, i+1)]
    return Vector((a[1]-b[1], b[0]-a[0])).normalized()
def rail_post(x, y): tube('rail', (x, y, H), (x, y, H+1.02), .022)
def rail_line(pts):
    for h in (.36, .7, 1.02): path('rail', [(x, y, H+h) for x, y in pts], .02 if h > 1 else .014)
for s in (1, -1):
    rows = []
    for i, ((x, y), top) in enumerate(zip(WING, TOPS)):
        o = outward(i)
        a, b = x-.05*o.x, s*(y-.05*o.y)
        rows.append([(x, s*y, H-.02), (x, s*y, top), (a, b, top), (a, b, H-.02)])
    loft('grey', rows, 0)
    path('wood', [(x-.025*outward(i).x, s*(y-.025*outward(i).y), TOPS[i]+.02) for i, (x, y) in enumerate(WING) if i > 1], .042)
    rows = []
    for i, (x, y) in enumerate(WING[3:], 3):
        o = outward(i)
        rows.append([(x+o.x*d, s*(y+o.y*d), z) for d, z in ((.005, 5.40), (.06, 5.48), (.17, 5.56), (.34, 5.62), (.34, 5.65), (.15, 5.605), (.03, 5.54), (.005, 5.48))])
    loft('grey', rows, 0)
    plan = [(5.3, 2.3), (9.0, 2.3), (9.0, 2.7), (8.8, 3.04), (8.5, 3.25), (5.3, 3.3)]
    loft('grey', [[(x, s*y, z) for x, y in plan] for z in (H-.1, H)], .01)
    loft('deck', [[(5.3+(x-5.3)*.98, s*y, z) for x, y in plan] for z in (H, H+.015)], 0)
    for x in (5.5, 6.5, 7.5, 8.4): box('grey', x, s*2.9, H-.15, .05, .7, .12)
    box('black', 7.55, s*3.325, 4.93, 1.3, .02, .3)
    box('grey', 7.55, s*3.35, 4.77, 1.36, .1, .03)
    tube('navred' if s > 0 else 'navgreen', (7.12, s*3.37, 4.8), (7.12, s*3.37, 5.0), .06)
    box('wood', 6.45, s*3.33, 5.38, .62, .03, .18)
    words('brass', 'GARDNO', lambda u, v, w: (6.45-s*u, s*(3.35+w), 5.38+v), .12, .004)
    cyl('grey', 7.3, s*2.75, 4.85, .07, 1.1)                                                  # pelorus
    turned('dark', 7.3, s*2.75, [(5.38, .08), (5.42, .16), (5.56, .16), (5.58, .12)], 28)
    ring('rail', (7.3, s*2.75, 5.5), (1, 0, 0), (0, 1, 0), .22, .016)
    box('white', 8.5, s*2.6, 5.1, .3, .35, .28)
    box('lens', 9.1, s*2.45, 5.15, .06, .24, .17)
    # Rail of the upper deck, number board, rafts and lifebuoy.
    edge = 2.42
    for a, b in ((5.28, 4.55), (3.45, -4.55)):
        k = max(2, int(abs(a-b)/1.15)+1)
        line = [(a+(b-a)*i/(k-1), s*edge) for i in range(k)]
        for x, y in line: rail_post(x, y)
        rail_line(line)
    box('grey', 4.0, s*edge, H+.72, 1.06, .05, .66)
    words('white', '631', lambda u, v, w: (4.0-s*u, s*(edge+.035+w), H+.71+v), .66, .008)
    lifebuoy(4.96, s*(edge+.02), H+.62)
    turned('orange', 5.28, s*(edge-.08), [(H+.45, .05), (H+.8, .05), (H+.86, .03), (H+1.08, .03), (H+1.09, .01)], 16)
    for x in (2.75, 1.45):
        tube('dark', (x-.5, s*2.05, H+.55), (x+.5, s*2.05, H+.55), .33)
        for d in (-.56, .56): tube('grey', (x+d-.06, s*2.05, H+.55), (x+d+.06, s*2.05, H+.55), .3)
        tube('orange', (x-.19, s*2.05, H+.55), (x+.19, s*2.05, H+.55), .337)
        for d in (-.32, .32):
            ring('rail', (x+d, s*2.05, H+.55), (0, 1, 0), (0, 0, 1), .345, .016)
            box('grey', x+d, s*2.05, H+.13, .08, .62, .22)
    for x in (.3, -.5): turned('grey', x, s*2.0, [(H, .2), (H+.28, .2), (H+.3, .27), (H+.4, .27), (H+.44, .12)], 28)    # vents
# Lamp arch at the break of the upper deck and the tall aft aerial.
path('rail', [(-4.45, .15, H), (-4.45, .15, 6.15), (-4.25, .15, 6.38), (-4.05, .15, 6.3), (-2.75, .15, H+.05)], .03)
lantern(-4.3, .15, 6.32)
turned('grey', -2.9, 1.95, [(H, .12), (H+.3, .1), (H+.36, .05)], 24)
tube('light', (-2.9, 1.95, H+.3), (-2.9, 1.95, H+9.4), .026, r2=.007)
line = [(-4.55, y) for y in (2.42, 1.3, 0, -1.3, -2.42)]
for x, y in line: rail_post(x, y)
rail_line(line)
# Rope reel, engine-room ventilation and fenders behind the mast.
for d in (-.4, .4): tube('grey', (-3.75, 1.35+d-.02, H+.55), (-3.75, 1.35+d+.02, H+.55), .42)
for k in range(10): ring('orange', (-3.75, 1.02+.073*k, H+.55), (1, 0, 0), (0, 0, 1), .3, .036)
for d in (-.46, .46): box('grey', -3.75, 1.35+d, H+.27, .34, .05, .54)
box('grey', -1.4, 0, H+.45, 1.9, 1.7, .9); box('hull', -1.4, 0, H+.93, 2.0, 1.8, .08)
for s in (1, -1):
    for k in range(9): box('black', -1.4, s*.86, H+.16+.075*k, 1.5, .03, .04)
for y in (-1.5, -.5):
    loft('black', [[(x, y+r*cos(pi*i/14), H+.42+r*sin(pi*i/14)) for i in range(28)]
                   for x, r in ((-4.4, .05), (-4.34, .14), (-4.24, .25), (-4.1, .3), (-2.9, .3), (-2.76, .25), (-2.66, .14), (-2.6, .05))], 0)
# Bank of four ventilator trunks behind the chart room.
for j in range(4):
    y = -1.02+.68*j
    for z, h in ((4.95, 1.2), (5.95, .66)): box('grey', .84, y, z, .46, .6, h)
    for z in (4.75, 5.95):
        box('dark', .6, y, z, .03, .48, .42)
        for k in range(6): box('grey', .59, y, z-.17+.07*k, .05, .48, .022)
    turned('grey', .84, y, [(6.28, .2), (6.4, .2), (6.42, .3), (6.72, .31), (6.76, .27), (6.78, .05)], 36)
side_ladder(3.15, 1.6, H, 6.45, -1)

# ---------------------------------------------------------------- open bridge and mast
g['section'] = '05 Maszt • pomost odkryty'
line = [(1.75, 1.52), (3.0, 1.52), (4.36, 1.52), (4.4, .75), (4.4, 0), (4.4, -.75), (4.36, -1.52), (3.0, -1.52), (1.75, -1.52)]
for x, y in line: tube('rail', (x, y, R2-.02), (x, y, 7.42), .024)
for h in (6.65, 7.05, 7.42): path('rail', [(x, y, h) for x, y in line], .02)
for (a, b), (c, d) in zip(line, line[1:]):                 # canvas dodger laced outside the rail
    t = Vector((c-a, d-b, 0)).normalized()
    o = Vector((-t.y, t.x, 0))
    q = [Vector((a, b, 0))+o*.028, Vector((c, d, 0))+o*.028, Vector((c, d, 0))+o*.044, Vector((a, b, 0))+o*.044]
    loft('canvas', [[(p.x, p.y, z) for p in q] for z in (6.36, 7.40)], 0)
def searchlight(x, y, z, r, a):
    cyl('grey', x, y, (z-r+R2)/2, .06, z-r-R2)
    path('grey', [(x, y-r-.05, z), (x, y-r-.05, z-r-.04), (x, y+r+.05, z-r-.04), (x, y+r+.05, z)], .02)
    d, c = Vector((cos(a), 0, sin(a))), Vector((x, y, z))
    tube('grey', c-d*r*1.05, c+d*r*.85, r)
    tube('grey', c-d*r*1.35, c-d*r*1.05, r*.55, r2=r*.97)
    tube('dark', c+d*r*.8, c+d*r*.95, r*1.03)
    tube('lens', c+d*r*.94, c+d*r*.97, r*.9)
searchlight(3.75, .95, 7.95, .31, .25)
searchlight(3.75, -.95, 7.85, .24, 0)
box('grey', 2.2, -.35, 6.75, .6, .8, .95)
turned('grey', 2.95, .3, [(R2, .13), (6.95, .12), (7.0, .2), (7.2, .2), (7.3, .12), (7.34, .02)], 28)     # magnetic compass
box('grey', 2.0, .75, 6.95, .5, .55, 1.3)
COLUMN = [(1.50, 6.2), (1.42, 7.4), (1.32, 8.3), (1.20, 9.3), (1.22, 9.72), (1.34, 10.0), (1.56, 10.2), (1.86, 10.36), (2.12, 10.46), (2.16, 10.62),
          (1.30, 10.66), (.1, 10.70), (-.74, 10.70), (-.78, 10.58), (-.2, 10.42), (.14, 10.24), (.33, 9.98), (.40, 9.6), (.39, 8.2), (.36, 6.2)]
slab('grey', COLUMN, .33, .12)
slab('grey', [(.07, 10.6), (-.02, 13.0), (-.34, 13.0), (-.4, 10.6)], .15, .05)
slab('grey', [(1.3, 7.95), (1.55, 8.28), (2.22, 8.52), (2.24, 8.66), (1.2, 8.66)], .2, .04)                 # lower bracket
for s in (1, -1):
    # Swept signal yard with lanterns and halyards.
    loft('grey', [[(x+i*l/2, s*y, z+j*h/2) for i, j in ((-1, -1), (1, -1), (1, 1), (-1, 1))] for x, y, z, l, h in
                  ((.62, .25, 10.46, .62, .44), (.5, .75, 10.6, .5, .3), (.3, 1.62, 10.78, .34, .12))], .02)
    lantern(.28, s*1.55, 10.87, 'green' if s < 0 else 'red')
    lantern(.2, s*1.45, 9.95, 'red')
    tube('rubber', (.2, s*1.45, 10.25), (.28, s*1.5, 10.75), .006)
    for d in (0, .14, .28): tube('rope', (.22-d*.5, s*(1.25+d), 10.72), (-.2-d, s*(1.1+d), 7.05), .005)
    tube('rope', (-.32, s*.3, 12.95), (-.2, s*1.2, 7.05), .005)
    path('rail', [(1.0, s*1.45, 7.42), (-.1, s*1.45, 7.35), (-.3, s*1.0, 7.35)], .018)
    tube('blue', (.95, s*.32, 8.0), (.95, s*.52, 8.0), .07, r2=.17)                                      # loudspeakers
    ring('blue', (.95, s*.52, 8.0), (1, 0, 0), (0, 0, 1), .17, .018)
    path('grey', [(.95, s*.31, 7.1), (1.0, s*.55, 7.12), (1.0, s*.55, 7.3)], .025)
    tube('grey', (.86, s*.55, 7.42), (1.11, s*.55, 7.42), .15)
    tube('lens', (1.1, s*.55, 7.42), (1.14, s*.55, 7.42), .14)
for k in range(5): box('black', .375, 0, 7.15+.56*k, .05, .3, .38)                                        # climbing openings, aft face
for k in range(3): box('black', -.385+.018*k, 0, 11.1+.62*k, .05, .17, .38)
slab('grey', [(.52, 13.0), (.5, 13.1), (-.8, 13.1), (-.8, 12.94), (-.3, 12.9)], .17, .03)                   # masthead platform
box('grey', -.2, 0, 13.04, .32, 1.1, .07)
def cage(x, y, z):
    """Cage aerial: a lattice trunk with a wire basket on top."""
    for i in range(6):
        a, b = cos(i*pi/3), sin(i*pi/3)
        tube('rail', (x+.15*a, y+.15*b, z), (x+.12*a, y+.12*b, z+.95), .012)
        path('rail', [(x+r*a, y+r*b, z+h) for r, h in ((.1, 1.0), (.2, 1.14), (.21, 1.3), (.1, 1.44), (0, 1.47))], .011)
    for h in (.25, .5, .75): ring('rail', (x, y, z+h), (1, 0, 0), (0, 1, 0), .14, .011)
    turned('dark', x, y, [(z+.93, .15), (z+1.02, .15), (z+1.04, .08)], 24)
    cyl('dark', x, y, z+.5, .035, 1.)
def collar(x, y, z):
    """Broadband dipole: two flared collars on a tube."""
    for i in range(4): tube('rail', (x+.1*cos(i*pi/2), y+.1*sin(i*pi/2), z), (x+.07*cos(i*pi/2), y+.07*sin(i*pi/2), z+.4), .014)
    turned('light', x, y, [(z+.36, .1), (z+.42, .15), (z+.6, .15), (z+.68, .1), (z+.9, .1), (z+.98, .16), (z+1.16, .17), (z+1.18, .04)], 28)
cage(.22, 0, 13.1)
collar(1.0, .5, 10.68)
tube('light', (-.42, .1, 13.1), (-.42, .1, 17.1), .022, r2=.006)
for x, y, z, m in ((.46, .12, 13.1, 'lens'), (-.68, 0, 13.12, 'lamp'), (2.28, 0, 10.4, 'lamp'), (2.36, 0, 8.42, 'lamp'), (-.68, .16, 10.72, 'lamp'), (-.45, -.1, 9.95, 'red')):
    lantern(x, y, z, m)
path('grey', [(-.2, -.5, 13.08), (-.2, -.5, 13.5), (-.2, -.36, 13.62)], .016)                                # wind sensor
for i in range(3):
    a, b = -.2+.1*cos(2.1*i), -.5+.1*sin(2.1*i)
    tube('dark', (-.2, -.5, 13.52), (a, b, 13.52), .008); tube('dark', (a-.025, b, 13.52), (a+.025, b, 13.52), .03)
path('grey', [(.95, -.2, 10.7), (.95, -.2, 11.0), (.7, -.15, 11.2), (.0, 0, 11.25)], .03)
cyl('white', .5, -.1, 11.3, .05, .16)
loft('white', [[(x, y, z) for x, y in outline(1.42, 2.06, w, .1, .1)] for z, w in ((10.64, .26), (10.86, .28), (10.95, .2), (10.98, .12))], 0)     # radar gearbox
tube('white', (1.75, 0, 10.9), (1.75, 0, 11.0), .08)
loft('grey', [[(x, r*cos(pi*i/12), 8.95+r*sin(pi*i/12)) for i in range(24)] for x, r in ((1.6, .035), (2.2, .04), (2.36, .07), (2.45, .12), (2.5, .17))], 0)      # air horn
box('grey', 1.75, 0, 8.86, .26, .3, .4)

# ---------------------------------------------------------------- rails and deck gear
g['section'] = '03 Relingi i polery'
def rail_run(stations_, s, m, lean=0., ropes=None, h=1.0, off=.16):
    pts = [(x, s*(wide(x)-off), sheer(x)+.02) for x in stations_]
    for x, y, z in pts:
        tube(m, (x, y, z), (x, y+s*lean, z+h), .024)
        if lean: tube(m, (x, y-s*.22, z), (x, y+s*lean*.55, z+h*.55), .016)
    for k in (.34, .67, 1.):
        line = [(x, y+s*lean*k, z+h*k) for x, y, z in pts]
        if ropes:                                          # slack life-lines
            sag = []
            for a, b in zip(line, line[1:]):
                for t in (0, .25, .5, .75): sag.append((a[0]+(b[0]-a[0])*t, a[1]+(b[1]-a[1])*t, a[2]+(b[2]-a[2])*t-.16*t*(1-t)))
            path(ropes, sag+[line[-1]], .011)
        else: path('rubber' if k == 1 else m, line, .022 if k == 1 else .014)
for s in (1, -1):
    rail_run([-18.5+1.2*i for i in range(23)], s, 'rail')
    rail_run([8.3, 9.7, 11.2, 12.7, 14.2, 15.6, 16.9, 18.0], s, 'white', .07, 'orange', 1.05)
    z = sheer(-18.5)
    for h in (.35, .69, 1.02): path('rail', [(-18.5, s*(wide(-18.5)-.16), z+h), (-18.72, s*2.4, z+h), (-18.72, s*1.75, z+h)], .02 if h > 1 else .014)
    for y in (2.4, 1.75): tube('rail', (-18.72, s*y, z), (-18.72, s*y, z+1.02), .022)
    lifebuoy(-13.3, s*(wide(-13.3)-.09), sheer(-13.3)+.62)
    for x in (-18.0, -14.4, -2.2, 6.0, 12.2, 16.3):             # double bollards
        z, y = sheer(x), s*(wide(x)-.5)
        box('dark', x, y, z+.04, .74, .3, .06)
        for d in (-.2, .2):
            cyl('dark', x+d, y, z+.22, .09, .36)
            cyl('dark', x+d, y, z+.4, .115, .04)
    x, y, z = -16.9, s*2.35, sheer(-16.9)                     # hawser reels on the quarters
    for d in (-.4, 0, .4): tube('grey', (x+d-.015, y, z+.42), (x+d+.015, y, z+.42), .28)
    tube('rope', (x-.4, y, z+.42), (x+.4, y, z+.42), .17)
    for d in (-.46, .46): box('grey', x+d, y, z+.22, .05, .3, .44)
    for k in range(9):                                       # boat hook in black and white on the rail
        tube('white' if k % 2 else 'black', (-11.8+.42*k, s*(wide(-10)-.1), sheer(-10)+.86), (-11.38+.42*k, s*(wide(-10)-.1), sheer(-10)+.86), .03)
    path('white', [(18.75, s*.32, 3.05), (18.6, s*.02, 4.4)], .028)
tube('white', (17.95, 0, 3.0), (18.58, 0, 4.3), .024)
tube('white', (18.6, 0, 4.3), (18.6, 0, 4.95), .022)
turned('white', 18.6, 0, [(4.94, .02), (4.97, .045), (5.0, .045), (5.03, .01)], 16)

g['section'] = '07 Pokład dziobowy'
def lid(x, y, r=.36):
    z = sheer(x)+.03
    turned('grey', x, y, [(z-.02, r+.09), (z+.03, r+.07), (z+.05, r), (z+.17, r), (z+.22, r*.9), (z+.235, r*.3)], 40)
    path('dark', [(x-.14, y, z+.22), (x-.14, y, z+.29), (x+.14, y, z+.29), (x+.14, y, z+.22)], .014)
def mushroom(x, y, r, h):
    z = sheer(x)
    turned('grey', x, y, [(z, r*.5), (z+h, r*.5), (z+h+.02, r), (z+h+.14, r), (z+h+.18, r*.35)], 28)
lid(16.4, -.35); lid(12.9, 1.6); lid(13.6, -1.45, .3)
z = sheer(15)
turned('grey', 15.0, .45, [(z, .34), (z+.12, .33), (z+.14, .26)], 36)                                        # capstan
turned('brass', 15.0, .45, [(z+.14, .25), (z+.3, .2), (z+.42, .14), (z+.6, .13), (z+.68, .2), (z+.74, .19), (z+.78, .06)], 36)
for k in range(20):
    x = 15.45+.11*k
    ring('dark', (x, .4-.02*k, sheer(x)+.07), (1, 0, 0), (0, 1, 0) if k % 2 else (0, 0, 1), .055, .015)
z = sheer(17.6)
turned('dark', 17.6, 0, [(z, .16), (z+.2, .12), (z+.24, .05)], 24)
for x, y in ((14.0, -.95), (15.9, -.95), (10.7, 0)): mushroom(x, y, .18, .26)
for s in (1, -1):
    loft('grey', [[(x, s*y, sheer(x)-.02), (x-.2, s*y, sheer(x)-.02), (x-.12, s*y, sheer(x)+h)] for x, y, h in ((13.75, 0., .34), (13.2, .8, .3), (12.5, 1.75, .1))], 0)     # low V breakwater
    z = sheer(12.45)
    box('grey', 12.6, s*.95, z+.45, .55, .62, .86)                                                             # ready-use lockers
    box('hull', 12.6, s*.95, z+.9, .62, .7, .05)
    box('dark', 12.885, s*.95, z+.45, .03, .05, .8)
DG = sheer(11.52)
turned('grey', 11.52, 0, [(DG-.05, .98), (DG+.05, .98), (DG+.08, .84), (DG+.92, .82), (DG+.96, .86), (DG+1.0, .86)], 64)
path('black', [(11.52+.87*cos(radians(a)), .87*sin(radians(a)), DG+.52) for a in range(60, 121, 12)], .016)

g['section'] = '06 Pokład rufowy'
for s in (1, -1):                                         # flush tracks for the sweep gear
    for y in (1.62, 2.12): box('rail', -11.9, s*y, 1.855, 13.4, .07, .03)
def floater(m, x, y, a=0., h=2.15):
    """Otter float standing on its nose, tail fins up."""
    z = sheer(x)+.06
    prof = ((0, .05), (.12, .13), (.35, .2), (.75, .225), (1.15, .2), (1.6, .11), (1.95, .05), (h, .035))
    loft(m, [[(x+a*q+r*cos(pi*i/14), y+r*sin(pi*i/14), z+q) for i in range(28)] for q, r in prof], 0)
    box(m, x+a*1.82, y, z+1.82, .5, .025, .46); box(m, x+a*1.82, y, z+1.82, .025, .5, .46)
    box(m, x+a*1.82, y, z+2.05, .3, .3, .02)
def kite(m, x, y):
    """Sweep depressor: slanted vanes between two side plates."""
    z = sheer(x)
    for k in range(4):
        loft(m, [[(x-.5+.34*k+.2*t+o, y+w, z+.25+1.5*t) for o, w in ((0, -.48), (.03, -.48), (.03, .48), (0, .48))] for t in (0, .3, .6, 1.)], 0)
    for d in (-.5, .5): slab(m, [(x-.6, z+.2), (x+.7, z+.2), (x+.9, z+1.8), (x-.35, z+1.8)], .02, .006, y+d)
for s in (1, -1):
    floater('green', -5.15, s*1.95); floater('red', -5.2, s*1.4); floater('red', -5.75, s*.75, -.05)
    kite('red', -6.45, s*1.35)
    floater('green', -7.75, s*1.95, .05); floater('red', -7.8, s*1.45, .05)
    floater('green', -9.2, s*1.85); floater('green' if s > 0 else 'red', -9.8, s*1.85)
    for x in (-10.4, -10.75):
        cyl('rail', x, s*1.75, sheer(x)+.5, .155, 1.0)
        ring('dark', (x, s*1.75, sheer(x)+.35), (1, 0, 0), (0, 1, 0), .165, .012)
    loft('red', [[(x, s*2.2+r*cos(pi*i/12), 2.22+r*sin(pi*i/12)) for i in range(24)] for x, r in ((-5.6, .05), (-5.75, .15), (-5.95, .2), (-7.1, .2), (-7.75, .05))], 0)
    for x in (-6.2, -7.0): box('dark', x, s*2.2, 1.95, .1, .4, .16)
    for x in (-12.35, -12.98) if s > 0 else (-12.35,):       # oil drums
        cyl('blue', x, s*1.72, sheer(x)+.47, .29, .88)
        for z in (.18, .47, .76): ring('blue', (x, s*1.72, sheer(x)+z), (1, 0, 0), (0, 1, 0), .292, .012)
tube('green', (-11.95, -1.75, 2.15), (-11.2, -1.75, 2.15), .27)
RX, RZ = -9.15, 3.2                                        # main cable reel, axis athwart
tube('rubber', (RX, -.86, RZ), (RX, .86, RZ), .95)
for k in range(24): ring('rubber', (RX, -.82+.0713*k, RZ), (1, 0, 0), (0, 0, 1), .985, .036)
for s in (1, -1):
    tube('grey', (RX, s*.88, RZ), (RX, s*.94, RZ), 1.28)
    ring('grey', (RX, s*.92, RZ), (1, 0, 0), (0, 0, 1), 1.27, .035)
    ring('hull', (RX, s*.95, RZ), (1, 0, 0), (0, 0, 1), .8, .015)
    for k in range(12):
        a, b = RX+.92*cos(k*pi/6), RZ+.92*sin(k*pi/6)
        tube('rail', (a, s*.93, b), (a, s*.965, b), .026)
    tube('dark', (RX, s*.94, RZ), (RX, s*1.2, RZ), .17)
    slab('grey', [(RX-.75, 1.8), (RX+.75, 1.8), (RX+.2, RZ+.2), (RX-.2, RZ+.2)], .06, .02, s*1.1)
    slab('grey', [(-10.75, 1.8), (-10.35, 1.8), (-10.42, 3.9), (-10.68, 3.9)], .15, .03, s*1.12)              # cable-guide posts
    box('grey', -10.55, s*1.16, 4.06, .24, .16, .34)
tube('dark', (-10.55, -1.2, 4.08), (-10.55, 1.2, 4.08), .05); tube('rail', (-10.55, -1.2, 3.8), (-10.55, 1.2, 3.8), .035)
for d in (-.12, .12): tube('grey', (-10.55, .25+d-.02, 4.08), (-10.55, .25+d+.02, 4.08), .4)
ring('rail', (-10.55, 1.42, 4.0), (1, 0, 0), (0, 0, 1), .3, .018)
for k in range(4): tube('rail', (-10.55, 1.42, 4.0), (-10.55+.3*cos(k*pi/2), 1.42, 4.0+.3*sin(k*pi/2)), .012)
box('grey', -11.6, 0, 2.3, 1.3, 2.3, 1.1); box('hull', -11.6, 0, 2.87, 1.38, 2.38, .05)                  # auxiliary casing
for s in (1, -1):
    box('black', -11.6, s*1.16, 2.35, .6, .03, .55)
    for k in range(7): box('grey', -11.6, s*1.18, 2.12+.075*k, .6, .05, .025)
for y in (-.9, -.2, .55): box('dark', -12.27, y, 2.4, .04, .3, .5)
WX = -13.6                                                 # sweep winch with two wire drums
for y in (-.95, -.3, .3, .95):
    slab('grey', [(WX-.75, 1.8), (WX+.75, 1.8), (WX+.62, 2.5), (WX+.2, 2.95), (WX-.2, 2.95), (WX-.62, 2.5)], .035, .01, y)
for a, b in ((-.9, -.35), (.35, .9)):
    tube('rail', (WX, a, 2.62), (WX, b, 2.62), .36)
    for k in range(9): ring('rail', (WX, a+.04+.06*k, 2.62), (1, 0, 0), (0, 0, 1), .375, .03)
    for y in (a, b): tube('grey', (WX, y-.02, 2.62), (WX, y+.02, 2.62), .66)
for s in (1, -1):
    tube('dark', (WX, s*.95, 2.62), (WX, s*1.3, 2.62), .15)
    tube('grey', (WX, s*1.3, 2.62), (WX, s*1.36, 2.62), .22)
box('grey', WX-1.05, .55, 2.15, .55, .6, .7)
CX, CY = -16.25, -1.45                                     # stern crane on the starboard side
turned('grey', CX, CY, [(1.78, .46), (1.86, .46), (1.88, .3), (2.75, .28), (2.8, .36), (2.92, .36)], 40)
box('grey', CX, CY, 3.12, .55, .62, .5)
foot, tip = Vector((CX-.05, CY, 3.15)), Vector((-12.7, CY+.45, 5.75))
along = (tip-foot).normalized()
beam = Vector((0, 0, 1)).cross(along).normalized()
over = along.cross(beam)
loft('grey', [[foot+(tip-foot)*t+beam*a*w+over*b*h for a, b in ((-1, -1), (1, -1), (1, 1), (-1, 1))] for t, w, h in ((0, .15, .2), (.25, .14, .19), (1, .07, .08))], .02)
tube('grey', foot+beam*-.45+over*.2, foot+beam*.45+over*.2, .16); tube('rail', foot+beam*-.2+over*.2, foot+beam*.2+over*.2, .2)
tube('dark', foot+beam*.45+over*.2, foot+beam*.8+over*.2, .11)
tube('grey', (CX+.28, CY, 2.6), foot+(tip-foot)*.28-over*.15, .07)
tube('rail', tip-beam*.09, tip+beam*.09, .11)
tube('rubber', foot+over*.4, tip+over*.11, .009); tube('rubber', tip+Vector((.1, 0, 0)), tip+Vector((.1, 0, -.75)), .009)
box('dark', tip.x+.1, tip.y, tip.z-.8, .1, .07, .2); ring('dark', (tip.x+.1, tip.y, tip.z-.98), (1, 0, 0), (0, 0, 1), .07, .018)
FX = -17.75                                                # four-roller cable frame
for s in (1, -1):
    slab('grey', [(FX-.22, 1.8), (FX+.26, 1.8), (FX+.16, 3.05), (FX-.16, 3.05)], .035, .01, s*.66)
    tube('rail', (FX, s*.45, 1.95), (FX, s*.45, 2.4), .13); tube('wood', (FX, s*.45, 2.4), (FX, s*.45, 2.98), .135)
    tube('rail', (FX+.1, s*.95, 1.82), (FX+.1, s*.95, 2.2), .06); box('grey', FX+.1, s*.95, 1.86, .34, .42, .1)
tube('wood', (FX+.2, -.62, 2.75), (FX+.2, .62, 2.75), .12); tube('rail', (FX+.2, -.62, 2.02), (FX+.2, .62, 2.02), .1)
tube('rail', (FX, -.7, 3.05), (FX, .7, 3.05), .045)
cyl('navred', FX, -.75, 3.12, .05, .1)
tube('white', (-18.45, .62, 1.8), (-18.8, .62, 4.35), .035); lantern(-18.82, .62, 4.36)                     # ensign staff
for x, y in ((-15.2, .3), (-15.1, 1.2)): lid(x, y, .32)
for x, y in ((-7.4, 2.85), (-12.6, -2.75), (-15.4, 1.95), (-5.1, -2.85)): mushroom(x, y, .22, .24)

# ---------------------------------------------------------------- twin gun, rotates about (11.52, 0)
g['section'] = '07 Wieżyczka'
GX, GZ = 11.52, DG+1.0
first = len(islands)
turned('brass', GX, 0, [(GZ-.01, .83), (GZ+.02, .83)], 64)
turned('light', GX, 0, [(GZ+.02, .86), (GZ+.07, .86), (GZ+.08, .5)], 64)
def cab(z, x0, x1, w, c): return [(GX+x, y, GZ+z) for x, y in ((x0+c, -w), (x1-c, -w), (x1, -w+c), (x1, w-c), (x1-c, w), (x0+c, w), (x0, w-c), (x0, -w+c))]
loft('light', [cab(*row) for row in ((-.1, -1.18, -.2, .36, .12), (.02, -1.3, .1, .54, .16), (.4, -1.42, .3, .7, .2), (.95, -1.3, .3, .7, .2))], .012)
HOOD = [(.88, 1.0), (1.1, .985), (1.3, .93), (1.48, .82), (1.62, .65), (1.7, .46), (1.75, .24), (1.765, .04)]
hood = [[(GX-.5+.78*k*cos(q*pi/24), .68*k*sin(q*pi/24), GZ+h) for q in range(48)] for h, k in HOOD]
loft('hood', hood, 0)
for y in (-.3, .3):                                        # frames running fore and aft over the hood
    k = (1-(y/.68)**2)**.5
    path('light', [(GX-.5+.79*k*cos(pi*i/16), y, GZ+.93+.8*sin(pi*i/16)) for i in range(17)], .022)
for q in (0, 12, 24, 36): path('light', [Vector(r[q])+Vector((0, 0, .008)) for r in hood], .016)
path('light', [Vector(p) for p in hood[0]]+[Vector(hood[0][0])], .026)
for s in (1, -1):                                          # cab door
    slab('light', [(GX-.95, GZ+.14), (GX-.3, GZ+.14), (GX-.3, GZ+.9), (GX-.95, GZ+.9)], .02, .008, s*.685)
    tube('dark', (GX-.42, s*.71, GZ+.62), (GX-.56, s*.725, GZ+.6), .014)
aim = Vector((cos(.2), 0, sin(.2)))
for s in (1, -1):
    path('light', [(GX-.5+.93*cos(pi*i/14), s*.5, GZ+.9+.98*sin(pi*i/14)) for i in range(15)], .02)            # guard rails
    tube('light', (GX+.52, s*.3, GZ+.72), (GX+.52, s*.37, GZ+.72), .37)                            # elevation quadrants
    tube('dark', (GX+.52, s*.37, GZ+.72), (GX+.52, s*.39, GZ+.72), .12)
    slab('light', [(GX+.25, GZ+.06), (GX+.85, GZ+.06), (GX+.7, GZ+.72), (GX+.35, GZ+.72)], .035, .008, s*.28)
    box('light', GX+.48, s*.5, GZ+.72, .36, .22, .34); box('black', GX+.5, s*.5, GZ+.9, .28, .18, .04)
    o = Vector((GX+.45, s*.13, GZ+.78))
    box('dark', GX+.62, s*.13, GZ+.82, .75, .13, .18)
    tube('black', o, o+aim*1.15, .05); tube('black', o+aim*1.15, o+aim*2.35, .032, r2=.027)
    tube('black', o+aim*2.32, o+aim*2.62, .034, r2=.058); tube('dark', o+aim*.9, o+aim*1.5+Vector((0, 0, -.06)), .016)
    path('rubber', [(GX+.5, s*.4, GZ+.55), (GX+.42, s*.5, GZ+.32), (GX+.2, s*.5, GZ+.2)], .016)
loft('light', [[o+Vector((0, y, z)) for y, z in ((-.2, -.07), (.2, -.07), (.2, -.12), (-.2, -.12))] for o in (Vector((GX+.5, 0, GZ+.78)), Vector((GX+1.65, 0, GZ+1.02)))], .006)
gun_parts = islands[first:]
del islands[first:]
first = len(islands)
box('light', 1.75, 0, 11.07, .13, 2.15, .11); box('white', 1.82, 0, 11.07, .02, 2.1, .08); cyl('white', 1.75, 0, 11.0, .06, .06)
bar_parts = islands[first:]
del islands[first:]
