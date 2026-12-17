"""Art direction for the shared map. Coordinates are fictional game metres (east, north).
Use directly with a legacy SWA2 stream on stdin or call add_scenery during a new bake.
The NAV2 coast, base triangles and collision bands are independent of this dressing.
"""
from math import sin, cos, pi
from random import Random


def retain(e, n):
    # Keep the town and the distant resort. The entire eastern port is a park.
    return e < -300 or e > 5200 or n < -5100


def add_scenery(block, tower, slab):
    rng = Random(1974)
    cream, blue, brick, chalk = 'f7e6cb', '4c7283', 'b75e46', 'f6f1dc'
    # Galeriowa, a slender open gallery in the park, behind the mill.
    tower(-246, -1060, 4, 2.8, 1, 21, chalk)
    for z in (12, 19, 21):
        tower(-246, -1060, 5, 5, z, z+.8, '344552')
    tower(-246, -1060, 2, 1, 21, 24, brick)
    # Dunes, awnings on the promenade, balconies and staggered rooflines.
    for i in range(50):
        e = -2400 + 29*i
        n = -844 + .00029*max(0, -1600-e)**2
        tower(e, n-57, 34, 8, 1.6, rng.uniform(4.5, 8), 'e5cb91', 7)
        block(e, n-148, 15, 5, 1.5, 3.2, 'b29575')
        if i%3 == 0:
            block(e, n-147, 6, 5, 3, 7, cream)
            block(e, n-147, 7, 6, 7, 8, brick)
    for i, (e, n, h) in enumerate([(-2260,-1030,28),(-1970,-1120,33),(-1590,-1110,49),
                                    (-1460,-1090,60),(-1300,-1080,37),(-1110,-1075,31)]):
        block(e, n, 39, 19, 2, h, cream)
        block(e+29, n, 9, 21, 2, h+4, blue)
        for z in range(7, h, 4):
            block(e-5, n+20, 33, 2, z, z+1.6, blue)
        block(e, n, 41, 22, h, h+1, chalk)
        block(e-14, n, 10, 7, h+1, h+4, brick if i%2 else blue)
    # A tourist fort, an earthen rampart and a second low brick curtain wall.
    tower(-563, -1635, 23, 23, 2, 14, brick, 14)
    tower(-563, -1635, 24, 21, 14, 16, '74483b', 14)
    for i in range(12):
        a = i*pi/6
        block(-563+21*cos(a), -1635+21*sin(a), 3, 2, 16, 18, brick, a)
    block(-410, -1290, 59, 12, 2, 9, brick, .18)
    block(-410, -1290, 61, 14, 9, 10, '648858', .18)
    # Marina silhouette from the channel. Decorative, shallow detail only.
    for i in range(12):
        e = -661 + 11*i
        n = -1936 - (i%2)*16
        block(e, n, 2, 6, .2, 1.7, chalk)
        block(e, n, .6, .6, 1, 11+i%6, blue)
    # Soft skyline across the channel. All groves are procedural.
    for i in range(240):
        e = rng.uniform(480, 2500)
        n = rng.uniform(-3180, -1810)
        tower(e, n, rng.uniform(14,32), 3, 1, rng.uniform(9,24),
              rng.choice(['406454','547857','365c4e','648858']), 5, tier=1)
    # A small abstract quayside in place of detailed plant silhouettes.
    for i in range(12):
        block(335+i*55, -2340, 19, 24, 2, 9+i%3*3, cream)
        block(335+i*55, -2340, 20, 25, 9+i%3*3, 10+i%3*3, brick)


if __name__ == '__main__':
    import sys
    from struct import unpack
    from build_region import batches, block, tower, slab, save
    stream = sys.stdin.buffer
    magic, count = unpack('<4sI', stream.read(8))
    if magic != b'SWA2':
        raise ValueError('Expected the original SWA2 stream on stdin')
    for _ in range(count):
        r,g,b,tier,n,ni = unpack('<4BII', stream.read(12))
        color = bytes([r,g,b]).hex()
        pts = [unpack('<3h',stream.read(6)) for j in range(n)]
        pts = [(-y,x,z/10) for x,y,z in pts]
        ind = unpack(f'<{ni}H', stream.read(2*ni))
        # Strip the legacy grey overlay, cylindrical proxies and quayside cranes.
        if color in ('979b99','c9ced0','d77d39'):
            continue
        for j in range(0, ni, 3):
            tri = [pts[k] for k in ind[j:j+3]]
            e,n,_ = tri[0]
            if color=='344552' and n < -1750:
                continue
            if color in ('f1dfbf','dbd9cd','d7c3ad','c6d0d5','f5f0e2','866757',
                         '637884','ad6247','506e7b','b7aa91','766f62') and not retain(e,n):
                continue
            batches[(r,g,b,tier)].append(tri)
    add_scenery(block,tower,slab)
    save()
