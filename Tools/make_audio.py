"""Sounds of the sea, the port and the menu. Everything is mixed here once and only played back in the game,
so a slow frame can never leave a gap in the sound.

blender -b --factory-startup --python-exit-code 1 -P Tools/make_audio.py -- <folder with the recordings>
Writes BuildLocal/Audio/S_*.wav; Tools/import_audio.py brings them into Unreal. Recordings and licences: Docs/SOURCES.md.
"""
import sys, wave
from pathlib import Path
import aud
import numpy as np

SRC = Path(sys.argv[sys.argv.index('--')+1])
OUT = Path(__file__).resolve().parents[1]/'BuildLocal/Audio'
OUT.mkdir(parents=True, exist_ok=True)
R = 44100
rng = np.random.default_rng(207)

def load(name, start=None, length=None, rate=R, mono=True):
    s = aud.Sound.file(str(SRC/name))
    if start is not None: s = s.limit(start, start+length)
    s = s.resample(rate, aud.RESAMPLE_QUALITY_HIGH) if hasattr(aud, 'RESAMPLE_QUALITY_HIGH') else s.resample(rate, False)
    d = np.asarray(s.data(), dtype=np.float64)
    return d.mean(axis=1) if mono and d.ndim > 1 else d

def save(name, x, peak=None, rms=None, rate=R):
    x = np.asarray(x, dtype=np.float64)
    x = x-x.mean(axis=0)
    if rms: x = x*rms/np.sqrt((x**2).mean())
    top = np.abs(x).max()
    if peak: x = x*peak/top
    elif top > .96: x = np.tanh(x/top*1.4)/np.tanh(1.4)*.96
    with wave.open(str(OUT/(name+'.wav')), 'wb') as f:
        f.setnchannels(1 if x.ndim == 1 else x.shape[1]); f.setsampwidth(2); f.setframerate(rate)
        f.writeframes((x*32767).astype('<i2').tobytes())
    seam = np.abs(x[0]-x[-1]).max()
    print('AUDIO %-12s %6.1f s  peak %.2f  rms %.3f  seam %.4f' % (name, len(x)/rate, np.abs(x).max(), np.sqrt((x**2).mean()), seam))

def loop(x, fade):
    """Equal power cross-fade of the tail into the head."""
    n = int(fade*R); t = np.linspace(0, np.pi/2, n)
    head = x[:n]*np.sin(t)+x[-n:]*np.cos(t)
    return np.concatenate([head, x[n:-n]])

def noise(seconds, curve):
    """Seamless noise: random phases under a spectrum curve(frequency in Hz)."""
    n = int(seconds*R); f = np.fft.rfftfreq(n, 1/R)
    s = np.fft.irfft(curve(np.maximum(f, 1))*np.exp(2j*np.pi*rng.random(len(f))), n)
    return s/np.sqrt((s**2).mean())

def swell(seconds, parts):
    """Slow seamless modulation about 1: parts are (whole cycles per loop, depth)."""
    t = np.arange(int(seconds*R))/(seconds*R)
    return 1+sum(d*np.sin(2*np.pi*(k*t+rng.random())) for k, d in parts)

def band(lo, hi, slope=1.):
    return lambda f: f**(-slope/2)/(1+(lo/f)**4)/(1+(f/hi)**4)

# Water along the hull: the calmest minute of the recording of the Vistula.
best = None
for start in range(30, 600, 60):
    try: x = load('Vistula.mp3', start, 34) if (SRC/'Vistula.mp3').exists() else load('../vist/Vistula.mp3', start, 34)
    except Exception as e: print('skip', start, e); break
    if len(x) < 33*R: break
    part = np.sqrt((x[:len(x)//R*R].reshape(-1, R)**2).mean(axis=1))
    unrest = part.std()/part.mean()+np.abs(x).max()/(12*part.mean())*.2
    if best is None or unrest < best[0]: best = (unrest, start, x)
print('AUDIO river segment', best[1], 'unrest %.2f' % best[0])
water = loop(best[2], 3)
save('S_Woda', water, rms=.10)

T = 30
save('S_Wiatr', noise(T, band(140, 700, 1.4))*swell(T, ((2, .16), (5, .12), (11, .07)))+.35*noise(T, band(900, 2600, 1))*swell(T, ((3, .3), (7, .2))), rms=.10)
surf = noise(T, band(250, 5200, .9))                      # breakers on the beach, one every six seconds
t = np.arange(T*R)/R
phase = (t % 6)/6
save('S_Przyboj', surf*(.16+np.where(phase < .28, (phase/.28)**2, np.exp(-(phase-.28)*4.2)))+.4*noise(T, band(60, 260, 1)), rms=.09)

# Two medium-speed diesels: firing strokes of slightly uneven cylinders over a broad rumble. Whole cycles keep the loop seamless.
T = 12
t = np.arange(T*R)/(T*R)
engine = np.zeros(T*R)
for cycles, level in ((T*25, 1.), (T*25+3, .8)):          # 25 Hz, and the second shaft that beats with it
    for k, a in enumerate((.35, .5, 1, .55, .7, .34, .42, .22, .26, .13, .15, .08, .09), 1): engine += level*a*np.sin(2*np.pi*(cycles*k/2*t if cycles*k % 2 == 0 else (cycles*k//2)*t)+rng.random()*6.28)
engine /= np.sqrt((engine**2).mean())
knock = .5+.5*np.cos(2*np.pi*T*25*t)
save('S_Maszyny', engine*.75+noise(T, band(70, 900, 1.3))*(.25+.5*knock**3)+.10*noise(T, band(900, 3800, .6))*knock**6, rms=.13)

# The port: a distant rumble, gulls far away, now and then a steel plate.
T = 44
gulls = load('gulls_dawn.ogg')
gulls = np.tile(gulls, int(np.ceil((T+3)*R/len(gulls))))[:(T+3)*R]
port = loop(gulls/np.sqrt((gulls**2).mean()), 3)[:T*R]
port = port[:T*R]*.34+noise(len(port)/R, band(38, 240, 1.2))[:len(port)]*.9
for at, f, a in ((6.1, 410, .5), (17.4, 530, .32), (18.2, 530, .24), (31.9, 360, .4), (39, 610, .2)):
    n = int(1.6*R); u = np.arange(n)/R
    ring = sum(np.sin(2*np.pi*f*m*u+m)*np.exp(-u*(3+2.2*m))/m for m in (1, 2.76, 5.4, 8.9))*a
    ring[:200] *= np.linspace(0, 1, 200)
    port[int(at*R):int(at*R)+n] += ring
save('S_Port', port, rms=.07)

for i, name in enumerate(['gull%d.wav' % k for k in range(1, 8)]+['cgull1.ogg', 'cgull2.ogg'], 1):      # single calls without the silence around them
    x = load(name)
    level = np.convolve(np.abs(x), np.ones(1500)/1500, 'same'); loud = np.nonzero(level > .06*level.max())[0]
    x = x[max(0, loud[0]-800):loud[-1]+6000][:int(4.5*R)]
    x[:300] *= np.linspace(0, 1, 300); x[-5000:] *= np.linspace(1, 0, 5000)
    save('S_Mewa%d' % i, x, peak=.8)
x = load('horn.ogg')
level = np.convolve(np.abs(x), np.ones(4000)/4000, 'same'); loud = np.nonzero(level > .05*level.max())[0]
x = x[max(0, loud[0]-1500):loud[-1]+9000][:int(7*R)]
x[:400] *= np.linspace(0, 1, 400); x[-20000:] *= np.linspace(1, 0, 20000)
save('S_Syrena', x, peak=.85)

# Rescue helicopter: four blades at 290 rpm beat the air about 19 times a second, over gears and turbines.
T = 4; t = np.arange(T*R)/R; beats = 77
beat = np.maximum(0, np.cos(2*np.pi*beats*t/T))**5
tail = .5+.5*np.cos(2*np.pi*beats*4*t/T+.7)
whine = sum(a*np.sin(2*np.pi*round(f*T)*t/T+i) for i, (f, a) in enumerate(((612, .5), (1224, .22), (2410, .16), (3630, .07))))
save('S_Smiglowiec', noise(T, band(45, 260, 1.3))*(.25+1.5*beat)+.5*noise(T, band(260, 1500, 1.2))*(.35+.9*beat)+.18*noise(T, band(900, 4200, .8))*(.6+.4*tail)+.10*whine, rms=.13)

# Menu: an open sea, then a naval call to stations from the same suite, joined under a cross-fade. A quiet end lets it repeat.
M = 32000
def cut(x):                                                # without the silence at both ends
    loud = np.nonzero(np.abs(x).max(axis=1) > .004)[0]; return x[loud[0]:loud[-1]+1]
def even(x, level): return x*level/np.sqrt((x**2).mean())
calm, march = even(cut(load('01_exploring_the_ocean.wav', rate=M, mono=False)), .10), even(cut(load('07_ready_cannons_and_fire.wav', rate=M, mono=False)), .13)
def join(a, b, s):
    n = int(s*M); w = np.linspace(0, np.pi/2, n)[:, None]
    return np.concatenate([a[:-n], a[-n:]*np.cos(w)+b[:n]*np.sin(w), b[n:]])
x = join(join(calm, march, 2.5), march, .04)
x[:M//4] *= np.linspace(0, 1, M//4)[:, None]; x[-4*M:] *= np.linspace(1, 0, 4*M)[:, None]**1.5
save('S_Muzyka', np.concatenate([x, np.zeros((M, x.shape[1]))]), peak=.8, rate=M)
