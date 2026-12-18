"""Surfaces of the bridge room and the chart on its table.

blender -b --factory-startup --python-exit-code 1 -P Tools/pack_room_textures.py -- <folder with the 1k jpg files>
T_Room*: RG slope of the surface, B roughness, A light and dark of the paint, from CC0 photographs of Poly Haven.
T_RoomChart: drawn here from the coastline of the game (Content/Data/Swina.nav, OpenStreetMap data, ODbL).
The depths on it are invented. It is a prop, never a chart for navigation.
"""
import struct, sys
from pathlib import Path
import bpy
import numpy as np

SOURCE = Path(sys.argv[sys.argv.index('--')+1])
ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT/'BuildLocal'/'Textures'

def read(name):
    image = bpy.data.images.load(str(SOURCE/(name+'.jpg'))); image.colorspace_settings.name = 'Non-Color'
    w, h = image.size; px = np.empty(w*h*4, np.float32); image.pixels.foreach_get(px)
    return px.reshape(h, w, 4)[..., :3]
def write(name, art):
    h, w = art.shape[:2]; image = bpy.data.images.new(name, w, h, alpha=True, is_data=True); image.alpha_mode = 'CHANNEL_PACKED'
    image.pixels.foreach_set(art.astype(np.float32).ravel()); image.filepath_raw = str(OUT/(name+'.png')); image.file_format = 'PNG'; image.save(); print('TEXTURE', name, w, h)

for name, source, gain in (('T_RoomFloor', 'dashed_anti_skid_tiles', .16), ('T_RoomMetal', 'blue_metal_plate', .10), ('T_RoomLeather', 'leather_white', .10), ('T_RoomWood', 'teak_veneer', .16)):
    y = read(source+'_diff')@np.array([.3, .59, .11], np.float32); n = read(source+'_nor'); r = read(source+'_rough')
    write(name, np.dstack([n[..., 0], n[..., 1], r[..., 0], np.clip(.5+(y-y.mean())/max(y.std(), 1e-4)*gain, 0, 1)]))

# --- chart: north up, 1500 x 1030 pixels over 15 x 10.3 km ------------------------------------------
raw = (ROOT/'Content/Data/Swina.nav').read_bytes()
count, marks = struct.unpack_from('<II', raw, 4)
edges = np.array([struct.unpack_from('<4h', raw, 20+8*i) for i in range(count)], float)
trail = np.array([struct.unpack_from('<2h', raw, 20+8*count+4*i) for i in range(marks)], float)
W, H, M = 1500, 1030, 8.0                    # metres per pixel
north, west = 3600., -5200.
X = north-(np.arange(H)+.5)*M; Y = west+(np.arange(W)+.5)*M
land = np.zeros((H, W), bool)
for i, x in enumerate(X):
    e = edges[(edges[:, 0] > x) != (edges[:, 2] > x)]
    c = np.sort(e[:, 1]+(x-e[:, 0])*(e[:, 3]-e[:, 1])/(e[:, 2]-e[:, 0]))
    land[i] = (np.searchsorted(c, Y) % 2) == 1
def grow(m, n):
    for k in range(n):                       # squares and diamonds in turn make an even circle
        q = np.pad(m, 1, mode='edge'); o = m | q[2:, 1:-1] | q[:-2, 1:-1] | q[1:-1, 2:] | q[1:-1, :-2]
        m = o | q[2:, 2:] | q[:-2, 2:] | q[2:, :-2] | q[:-2, :-2] if k % 5 < 2 else o
    return m
art = np.ones((H, W, 3))*np.array([.97, .975, .96])
for n, tone in ((95, (.86, .93, .96)), (38, (.72, .86, .93))): art[grow(land, n) & ~land] = tone
art[land] = (.93, .86, .64)
ink = np.array([.12, .13, .15])
for n in (95, 38): m = grow(land, n); art[m & ~grow(land, n-1) & ~land] = (.45, .60, .70)
art[(land ^ grow(land, 1)) | (land & ~(np.roll(land, 1, 0) & np.roll(land, 1, 1)))] = ink
def dot(x, y, col, r=1):
    i, j = int((north-x)/M), int((y-west)/M)
    if 0 <= i < H and 0 <= j < W: art[max(0, i-r+1):i+r, max(0, j-r+1):j+r] = col
magenta = (.72, .12, .45)
run = 0.
for a, b in zip(trail, trail[1:]):           # recommended track, dashed
    L = np.hypot(*(b-a))
    for s in np.arange(0, L, 4.):
        if (run+s) % 190 < 120: dot(*(a+(b-a)*s/L), magenta, 2)
    run += L
DIGITS = {'0': '111101101101111', '1': '010110010010111', '2': '111001111100111', '3': '111001111001111', '4': '101101111001001', '5': '111100111001111', '6': '111100111101111', '7': '111001010010010', '8': '111101111101111', '9': '111101111001111'}
def number(i, j, text, k=2, col=ink):
    for c in text:
        for q, bit in enumerate(DIGITS[c]):
            if bit == '1': art[i+q//3*k:i+q//3*k+k, j+q % 3*k:j+q % 3*k+k] = col
        j += 4*k
far = np.zeros((H, W)); m = land.copy()
for step in range(1, 26): far[~m] = step; m = grow(m, 9)
rng = np.random.default_rng(207)
for i in range(30, H-30, 46):
    for j in range(30+(i//46 % 2)*28, W-40, 57):
        a, b = i+rng.integers(-8, 8), j+rng.integers(-9, 9)
        if not grow(land[a-14:a+20, b-14:b+26], 1).any(): number(a, b, str(int(1+.55*far[a, b]+rng.integers(0, 2))))
for k in range(0, W, 250): art[:, k:k+1] = art[:, k:k+1]*.6+.2*ink
for k in range(0, H, 250): art[k:k+1] = art[k:k+1]*.6+.2*ink
ci, cj = 250, 1180                            # compass rose
for a in np.arange(0, 360, .25):
    s, c = np.sin(np.radians(a)), np.cos(np.radians(a))
    for r in ([118, 119] + (list(range(104, 118)) if a % 10 == 0 else []) + (list(range(111, 118)) if a % 5 == 0 else []) + (list(range(0, 104)) if a % 90 == 0 else [])): art[int(ci-r*c), int(cj+r*s)] = magenta
for text, a, b in (('0', -140, -3), ('90', -6, 126), ('180', 128, -10), ('270', -6, -150)): number(ci+a, cj+b, text, 2, magenta)
edge = np.zeros((H, W), bool); edge[:26] = edge[-26:] = True; edge[:, :26] = edge[:, -26:] = True
art[edge] = (.98, .98, .965)
for i, j in ((8, 8), (22, 22), (26, 26)):
    art[i, i:W-i] = art[H-1-i, i:W-i] = ink; art[i:H-i, i] = art[i:H-i, W-1-i] = ink
for k in range(26, W-26, 40): art[[9, H-22], k:k+20] = ink; art[10:21, k:k+20] = art[H-21:H-10, k:k+20] = ink*.0+.1
for k in range(26, H-26, 40): art[k:k+20, 10:21] = art[k:k+20, W-21:W-10] = .1
y, x = np.mgrid[0:H, 0:W]
fold = 1-.05*np.exp(-((x-W/2)/5.)**2)-.04*np.exp(-((y-H/2)/5.)**2)   # creases and use
art = art*fold[..., None]*(.985+.015*rng.random((H, W, 1)))
pencil = lambda a, b: [art.__setitem__((int(a[0]+(b[0]-a[0])*t), int(a[1]+(b[1]-a[1])*t)), (.25, .25, .28)) for t in np.linspace(0, 1, 1500)]
pencil((275, 612), (205, 840)); pencil((205, 840), (150, 1080))
write('T_RoomChart', np.dstack([art[::-1], np.ones((H, W))]))
