"""Original tiling textures for the sea, the ship and the trees. Uses numpy bundled with Blender.

blender -b --factory-startup --python-exit-code 1 -P Tools/make_textures.py
Writes BuildLocal/Textures/*.png, imported by Tools/import_ship.py. Every image is computed here
from formulas and fixed seeds, so there is no third-party licence attached to them.
"""
from pathlib import Path
import bpy
import numpy as np

OUT = Path(__file__).resolve().parents[1]/'BuildLocal'/'Textures'
OUT.mkdir(parents=True, exist_ok=True)
TAU = 2*np.pi

def save(name, rgba):
    rgba = np.clip(np.asarray(rgba, dtype=np.float32), 0, 1)
    if rgba.shape[2] == 3: rgba = np.dstack([rgba, np.ones(rgba.shape[:2], np.float32)])
    h, w = rgba.shape[:2]
    image = bpy.data.images.new(name, w, h, alpha=True, is_data=True)
    image.alpha_mode = 'CHANNEL_PACKED'
    image.pixels.foreach_set(rgba.ravel())
    image.filepath_raw = str(OUT/(name+'.png'))
    image.file_format = 'PNG'
    image.save()
    print('TEXTURE', name, w, h)

def waves(n):
    k = np.fft.fftfreq(n, 1/n)
    return np.meshgrid(k, k, indexing='xy')

def noise(n, slope, lo, hi, seed, stretch=(1, 1)):
    """Tiling noise with a power-law spectrum between two frequencies, scaled to 0-1."""
    kx, ky = waves(n)
    k = np.hypot(kx*stretch[0], ky*stretch[1])
    rng = np.random.default_rng(seed)
    amp = np.where((k >= lo) & (k <= hi), np.maximum(k, 1e-6)**-slope, 0)
    f = np.fft.ifft2(amp*np.exp(1j*TAU*rng.random((n, n)))).real
    lo_, hi_ = np.percentile(f, [.5, 99.5])
    return np.clip((f-lo_)/(hi_-lo_), 0, 1)

def normals(height, strength):
    """Height in texture widths. OpenGL-free convention used by Unreal: +X right, +Y down."""
    dx = (np.roll(height, -1, 1)-np.roll(height, 1, 1))*.5*strength
    dy = (np.roll(height, -1, 0)-np.roll(height, 1, 0))*.5*strength
    z = 1/np.sqrt(1+dx*dx+dy*dy)
    return np.dstack([-dx*z*.5+.5, dy*z*.5+.5, z*.5+.5])

def cells(n, count, seed):
    """Distance to the nearest and second nearest feature point on a torus."""
    rng = np.random.default_rng(seed)
    grid = rng.random((count, count, 2))
    y, x = np.mgrid[0:n, 0:n]/n*count
    ix, iy = x.astype(int), y.astype(int)
    near = np.full((2, n, n), 9.)
    for oy in (-1, 0, 1):
        for ox in (-1, 0, 1):
            cx, cy = ix+ox, iy+oy
            p = grid[cy % count, cx % count]
            d = np.hypot(cx+p[..., 0]-x, cy+p[..., 1]-y)
            second = np.minimum(near[1], np.maximum(near[0], d))
            near[0], near[1] = np.minimum(near[0], d), second
    return near

def ocean():
    """Short wind sea on a 24 m tile: wavelengths from 5 m down to centimetres."""
    n, tile = 1024, 24.
    kx, ky = waves(n)
    qx, qy = kx*TAU/tile, ky*TAU/tile
    q = np.maximum(np.hypot(qx, qy), 1e-6)
    peak = TAU/3.4
    spread = .22+.78*np.maximum(0, qx/q)**2                        # mostly downwind, some cross sea
    spectrum = np.exp(-1.25*(peak/q)**2)*q**-3.62*spread*np.exp(-(q/95)**2)
    rng = np.random.default_rng(207)
    phase = np.exp(1j*TAU*rng.random((n, n)))*np.sqrt(-np.log(np.maximum(rng.random((n, n)), 1e-9)))
    h = np.sqrt(spectrum)*phase
    sx = np.fft.ifft2(1j*qx*h).real
    sy = np.fft.ifft2(1j*qy*h).real
    height = np.fft.ifft2(h).real
    scale = .16/np.sqrt((sx*sx+sy*sy).mean())                      # RMS slope
    sx, sy = sx*scale, sy*scale
    crest = np.fft.ifft2(-(q**2)*h*np.exp(-(q/16)**2)).real
    crest = (crest/crest.std()*-.16+.5)
    # Slopes are stored directly; the shader adds layers as slopes, not as normals.
    height = height/height.std()*.16+.5
    save('T_Ocean', np.dstack([sx*.8+.5, sy*.8+.5, height, np.clip(crest, 0, 1)]))

def foam():
    n = 1024
    out = np.zeros((n, n))
    for count, weight, seed in ((12, .5, 1), (27, .34, 2), (61, .22, 3), (120, .13, 4)):
        f1, f2 = cells(n, count, seed)
        out += weight*np.clip(1-(f2-f1)*3.1, 0, 1)**1.6
    lace = np.clip(out/np.percentile(out, 99), 0, 1)
    patches = noise(n, 1.65, 2, 64, 11)
    bubbles = np.zeros((n, n))
    for count, seed in ((90, 5), (150, 6)):
        f1, _ = cells(n, count, seed)
        bubbles = np.maximum(bubbles, np.clip(1-np.abs(f1-.36)*9, 0, 1))
    streaks = noise(n, 1.5, 2, 180, 12, (1, 5))
    save('T_Foam', np.dstack([lace, patches, bubbles, streaks]))

def grime():
    n = 1024
    blotch = noise(n, 1.75, 1, 90, 21)
    drip = noise(n, 1.35, 3, 260, 22, (1, 22))                     # long vertical runs
    grit = noise(n, .45, 40, 500, 23)
    rng = np.random.default_rng(24)
    scratch = np.zeros((n, n))
    for _ in range(420):
        x, y, a, l = rng.random()*n, rng.random()*n, rng.normal(0, .45), rng.integers(12, 130)
        t = np.arange(l)
        scratch[(y+np.sin(a)*t).astype(int) % n, (x+np.cos(a)*t).astype(int) % n] = rng.random()*np.sin(np.pi*t/l)
    scratch = np.maximum(scratch, .5*np.roll(scratch, 1, 0))
    save('T_Grime', np.dstack([blotch, drip, grit, scratch]))

def plates():
    """Welded shell plating on a 4 m tile: frames every 0.5 m show through the thin plate."""
    n = 1024
    y, x = np.mgrid[0:n, 0:n]/n
    rng = np.random.default_rng(31)
    frames, stringers = 8, 10
    amp = rng.uniform(.25, 1., (stringers, frames))*rng.choice([1, 1, 1, -.5], (stringers, frames))
    fx, fy = x*frames, y*stringers
    cell = amp[(fy.astype(int)) % stringers, (fx.astype(int)) % frames]
    dish = -cell*np.sin(np.pi*(fx % 1))**2*np.sin(np.pi*(fy % 1))**2*.0042      # metres
    seam = np.zeros((n, n))
    def weld(d): return np.exp(-(d/.0026)**2)
    for at in (.0,): seam += weld(np.minimum(np.abs(x-at), 1-np.abs(x-at)))
    for at in (.0, .4): seam += weld(np.minimum(np.abs(y-at), 1-np.abs(y-at)))
    butt = np.minimum(np.abs(x-.47), 1)
    seam += weld(butt)*((y > .4))
    bead = 1+.35*np.sin(TAU*(x+y)*150)
    roller = (noise(n, 1.1, 60, 420, 32)-.5)*.0007                               # paint texture
    height = dish+.0022*np.clip(seam, 0, 1)*bead+roller
    rgb = normals(height, n/4.)
    save('T_Plates', np.dstack([rgb[..., 0], rgb[..., 1], np.clip(seam, 0, 1), np.clip(.5+height*90, 0, 1)]))

def nonskid():
    n = 512
    f1, f2 = cells(n, 70, 41)
    h = np.clip(1-f1*1.5, 0, 1)**1.4*.0016+(noise(n, .6, 30, 250, 42)-.5)*.0010
    rgb = normals(h, n/1.)
    save('T_Nonskid', np.dstack([rgb[..., 0], rgb[..., 1], np.clip(h/.0022, 0, 1), np.ones((n, n))]))

def leaves():
    """Broadleaf spray (left half) and pine twig (right half) with a cut-out alpha."""
    n = 1024
    art = np.zeros((n, n, 4), np.float32)
    art[..., :3] = (.10, .17, .055)
    yy, xx = np.mgrid[0:n, 0:n].astype(np.float32)
    rng = np.random.default_rng(51)
    def leaf(cx, cy, angle, length, width, tint, x0, x1):
        a0, a1 = max(x0, int(cx-length)), min(x1, int(cx+length))
        b0, b1 = max(0, int(cy-length)), min(n, int(cy+length))
        if a0 >= a1 or b0 >= b1: return
        dx, dy = xx[b0:b1, a0:a1]-cx, yy[b0:b1, a0:a1]-cy
        u = (dx*np.cos(angle)+dy*np.sin(angle))/length
        v = (-dx*np.sin(angle)+dy*np.cos(angle))/width
        inside = (u > 0) & (u < 1) & (np.abs(v) < np.sin(np.pi*np.clip(u, 0, 1)**.82))
        vein = 1+.45*np.exp(-(v*7)**2)+.12*np.sin(u*34+np.abs(v)*8)
        region = art[b0:b1, a0:a1]
        for c in range(3): region[..., c] = np.where(inside, tint[c]*vein*(.82+.2*u), region[..., c])
        region[..., 3] = np.where(inside, 1, region[..., 3])
    half = n//2
    def twig(x, y, a, l, r, x0, x1):
        for t in np.linspace(0, l, int(l)*2):
            px, py = int(x+np.cos(a)*t), int(y+np.sin(a)*t)
            rr = max(1, int(r*(1-.7*t/l)))
            if x0 <= px-rr and px+rr < x1 and 0 <= py-rr and py+rr < n:
                art[py-rr:py+rr, px-rr:px+rr] = (.12, .085, .05, 1)
    for branch in range(9):
        a = np.pi/2+rng.uniform(-.75, .75)
        l = rng.uniform(420, 900)
        twig(half/2, 30, a, l, 5, 0, half)
        for t in np.linspace(.12, 1, 22):
            x, y = half/2+np.cos(a)*l*t, 30+np.sin(a)*l*t
            for s in (-1, 1):
                g = rng.uniform(.75, 1.25)
                leaf(x, y, a+s*rng.uniform(.4, 1.15), rng.uniform(54, 88), rng.uniform(15, 24),
                     (.115*g, .205*g, .052*g), 4, half-4)
    for branch in range(7):
        a = np.pi/2+rng.uniform(-.55, .55)
        l = rng.uniform(520, 960)
        twig(half*1.5, 20, a, l, 5, half, n)
        for t in np.linspace(.08, 1, 130):
            x, y = half*1.5+np.cos(a)*l*t, 20+np.sin(a)*l*t
            for s in (-1, 1):
                g = rng.uniform(.75, 1.2)
                leaf(x, y, a+s*rng.uniform(.25, 1.05), rng.uniform(46, 78), 2.6, (.062*g, .125*g, .058*g), half+4, n-4)
    save('T_Leaves', art)

for make in (ocean, foam, grime, plates, nonskid, leaves): make()
