"""Pack eight CC0 photographs from Poly Haven into two grey detail textures for the town.

blender -b --factory-startup --python-exit-code 1 -P Tools/pack_city_textures.py -- <folder with the 1k jpg files>
T_CityA: R brick, G roof tiles, B plaster, A rock. T_CityB: R asphalt, G pavers, B grass, A concrete.
Only the light and dark of each photograph survives, centred on one half; the paint comes from the mesh.
"""
import sys
from pathlib import Path
import bpy
import numpy as np

SOURCE = Path(sys.argv[sys.argv.index('--')+1])
OUT = Path(__file__).resolve().parents[1]/'BuildLocal'/'Textures'

def grey(name, gain):
    image = bpy.data.images.load(str(SOURCE/(name+'.jpg')))
    w, h = image.size
    px = np.empty(w*h*4, np.float32); image.pixels.foreach_get(px)
    y = px.reshape(h, w, 4)[..., :3]@np.array([.3, .59, .11], np.float32)
    k = np.hypot(*np.meshgrid(np.fft.fftfreq(w, 1/w), np.fft.fftfreq(h, 1/h)))
    f = np.fft.fft2(y); f *= 1-np.exp(-(k/3)**2)                # no large patches, they would show the repeat
    y = np.fft.ifft2(f).real
    return np.clip(.5+y/max(y.std(), 1e-4)*gain, 0, 1)

for name, parts in (('T_CityA', (('brick_wall_006', .16), ('clay_roof_tiles_02', .17), ('plastered_wall_03', .12), ('rock_wall_08', .18))),
                    ('T_CityB', (('asphalt_02', .13), ('concrete_pavers_02', .16), ('sparse_grass', .17), ('concrete_floor_02', .12)))):
    art = np.dstack([grey(*p) for p in parts]).astype(np.float32)
    h, w = art.shape[:2]
    image = bpy.data.images.new(name, w, h, alpha=True, is_data=True)
    image.alpha_mode = 'CHANNEL_PACKED'
    image.pixels.foreach_set(art.ravel())
    image.filepath_raw = str(OUT/(name+'.png')); image.file_format = 'PNG'; image.save()
    print('TEXTURE', name, w, h)
