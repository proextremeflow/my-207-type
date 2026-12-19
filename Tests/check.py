"""Smoke tests on Linux/macOS (g++) and Windows (MSVC), using Python and Node."""
from pathlib import Path
import subprocess as sp
import re, json, struct, os, csv, sys
root=Path(__file__).resolve().parents[1]
os.chdir(root)
def run(*args):
    args=list(args)
    if os.name=='nt':
        if args[0]=='python3':
            args[0]=sys.executable
        elif args[0]=='g++':
            output=args[args.index('-o')+1]
            source=next(arg for arg in args if arg.endswith('.cpp'))
            args=['cl','/nologo','/std:c++17','/EHsc','/W4','/WX','/O2',
                  f'/Fo:BuildLocal{os.sep}',f'/Fe:{output}.exe',source]
        elif args[0].replace('\\','/').startswith('BuildLocal/'):
            executable=Path(args[0]+'.exe')
            if executable.is_file():
                args[0]=str(executable)
    return sp.check_output(args,text=True)
project=json.loads(Path('Tralowiec207.uproject').read_text(encoding='utf-8'))
assert project['Modules'][0]['Name']=='Tralowiec207'
raw=Path('Content/Data/Gardno.ship').read_bytes()
magic,count=struct.unpack_from('<4sI',raw)
assert magic==b'P207' and 1<=count<=128
offset=8
points=[]
for _ in range(count):
    n,=struct.unpack_from('<I',raw,offset+4)
    assert 0<n<=150000
    offset+=8
    points.extend(struct.iter_unpack('<3h',raw[offset:offset+18*n]))
    offset+=18*n
assert offset==len(raw)
x,y,z=zip(*points)
assert min(x)<=-19235 and max(x)>=19235 and min(y)<=-3670 and max(y)>=3670
assert -2000<min(z)<-1600 and 15000<max(z)<18000
print(len(points)//3,'triangles,',count,'materials')
print(run('python3','Tools/build_preview.py'))
print(run('g++','-std=c++17','-Wall','-Wextra','-Werror','-pedantic','-O2','Tests/sim.cpp','-o','BuildLocal/tests'))
output=run('BuildLocal/tests')
print(output)
expected=list(map(float,re.search('DEMO (.*)',output).group(1).split()))
core=Path('BuildLocal/model.js').read_text(encoding='utf-8')
test=core+"""
const s=newState();
for(let i=0;i<21601 && s.phase<Berth;i++){demoInput(s); tick(s)}
if(s.phase!==Berth)process.exit(1);
console.log(JSON.stringify([s.time,s.x,s.y,s.yaw,s.score]));
"""
Path('BuildLocal/parity.js').write_text(test,encoding='utf-8')
actual=json.loads(run('node','BuildLocal/parity.js'))
assert len(actual)==len(expected) and max(abs(a-b) for a,b in zip(actual,expected))<1e-7,(actual,expected)
html=Path('BuildLocal/Swina207.html').read_text(encoding='utf-8')
assert '@@' not in html
Path('BuildLocal/preview.js').write_text(html.split('<script>')[1].split('</script>')[0],encoding='utf-8')
run('node','--check','BuildLocal/preview.js')
print('OK  C++ and JS tutorial trajectories agree at finish. Preview syntax valid.')

run('g++','-std=c++17','-Wall','-Wextra','-Werror','-pedantic','-O2','Tools/trials.cpp','-o','BuildLocal/trials')
trials=run('BuildLocal/trials')
rows=list(csv.DictReader(trials.splitlines()))
assert {r['scenario'] for r in rows}=={'coast','brake','split','turn','wind','demo'}
assert rows[-1]['phase']=='2'
Path('BuildLocal/trials.csv').write_text(trials,encoding='utf-8')
print('OK  six synthetic trials · BuildLocal/trials.csv')

# Region stream and cruise regression. Use the same binary data as both renderers.
import base64
geo=Path('Content/Data/Swina.map3').read_bytes()
magic,groups=struct.unpack_from('<4sI',geo)
assert magic==b'SWA2' and 0<groups<=128
offset=8
triangles=0
for _ in range(groups):
    r,g,b,tier,n,ni=struct.unpack_from('<4BII',geo,offset)
    assert tier in (0,1) and 0<n<65536 and ni%3==0 and 0<ni<500000
    offset+=12+6*n
    assert max(struct.unpack_from(f'<{ni}H',geo,offset))<n
    offset+=2*ni
    triangles+=ni//3
assert offset==len(geo)
print(triangles,'triangles in',groups,'region groups')
run('g++','-std=c++17','-Wall','-Wextra','-Werror','-pedantic','-O2','Tests/voyage.cpp','-o','BuildLocal/voyage')
out=run('BuildLocal/voyage')
print(out)
expected=list(map(float,re.search('VOYAGE (.*)',out).group(1).split()))
nav=base64.b64encode(Path('Content/Data/Swina.nav').read_bytes()).decode()
test=core+Path('Preview/region.js').read_text(encoding='utf-8')+"\nconst m=loadCoast('"+nav+"');"+"""
const s=newState();
embark(s,2);
for(let i=0;i<1200;i++){
    s.helm=i<430 ? 1 : 0;
    voyageTick(s,m,-1,i<180);
}
console.log(JSON.stringify([s.x,s.y,s.yaw,echo(s,m),s.shots,s.splashY]));
for(const p of m.trail)if(!wet(m,...p))throw Error('trail');
"""
Path('BuildLocal/sea.js').write_text(test,encoding='utf-8')
actual=json.loads(run('node','BuildLocal/sea.js'))
assert len(actual)==len(expected) and max(abs(a-b) for a,b in zip(actual,expected))<1e-7,(actual,expected)
print('OK  C++ and JS cruise, echo, shots and splash position agree.')

# 0.3: weather, fictional sweep, training targets and missions in C++, then the same sample in JS.
run('g++','-std=c++17','-Wall','-Wextra','-Werror','-pedantic','-O2','Tests/missions.cpp','-o','BuildLocal/missions')
out=run('BuildLocal/missions')
print('\n'.join(l for l in out.splitlines() if l.startswith('OK')))
expected=list(map(float,re.search('WEATHER (.*)',out).group(1).split()))
test=core+Path('Preview/region.js').read_text(encoding='utf-8')+"\nconst m=loadCoast('"+nav+"');"+"""
const s=newState();
startMission(s,4,0,0,0);
toggleGear(s);
for(let i=0;i<120*90;i++){
    s.helm=i<120*30 ? 0.6 : i<120*50 ? -1 : 0.2;
    if(i===120*60)setWind(s,30*Rad);
    if(i===120*70)setWeather(s,8);
    if(i===120*80)setFog(s,0.35);
    voyageTick(s,m,i%240<120 ? 1 : -1,i%97===0);
}
console.log(JSON.stringify([s.x,s.y,s.yaw,s.roll,s.pitch,s.heave,s.sea,s.windFrom,s.strain,s.gearOut,s.shots,s.dist,sunElevation(1000.5,40),sunAzimuth(333.3,250),sunElevation(1234,355),visibility(s)]));
"""
Path('BuildLocal/weather.js').write_text(test,encoding='utf-8')
actual=json.loads(run('node','BuildLocal/weather.js'))
assert len(actual)==len(expected) and max(abs(a-b) for a,b in zip(actual,expected))<1e-7,(actual,expected)
print('OK  C++ and JS weather, sea fog, sun position, wave motion, sweep gear and gunnery agree.')

# 0.5: systemic world (seabirds, civilian traffic) in C++, then the same sample in JS.
run('g++','-std=c++17','-Wall','-Wextra','-Werror','-pedantic','-O2','Tests/world.cpp','-o','BuildLocal/world')
out=run('BuildLocal/world')
print(out.strip())
expected=list(map(float,re.search('WORLD (.*)',out).group(1).split()))
test=core+Path('Preview/region.js').read_text(encoding='utf-8')+"\nconst m=loadCoast('"+nav+"');"+"""
const a=newState();
embark(a,1);setWeather(a,4);a.sea=a.seaGoal;a.maxSea=a.sea;setClock(a,1200);
const u=newWorld();initWorld(u,a);
let hx=0,hy=0,hz=0,cx=0,cy=0;
for(let k=0;k<120*120;k++){
    a.helm=k<120*60?0.4:-0.4;
    if(k===120*10)a.shotTime=a.time;
    voyageTick(a,m,0,false);worldTick(u,a,m);
    if(k===120*25)for(let i=0;i<MaxBirds;i++){hx+=u.bx[i];hy+=u.by[i];hz+=u.bz[i];}
}
for(let k=0;k<MaxCivil;k++){cx+=u.cx[k];cy+=u.cy[k];}
console.log(JSON.stringify([hx,hy,hz,cx,cy,u.flushed,u.warnings,u.horns]));
"""
Path('BuildLocal/world.js').write_text(test,encoding='utf-8')
actual=json.loads(run('node','BuildLocal/world.js'))
# Flocking is chaotic: last-bit differences between libm and V8 trigonometry grow over minutes.
# Bird sums are taken at 25 s and must agree to 1e-7 relative; traffic and counters at 120 s exactly.
assert len(actual)==len(expected),(actual,expected)
assert all(abs(a-b)<=1e-7*max(1.0,abs(b)) for a,b in zip(actual[:3],expected[:3])),(actual,expected)
assert all(abs(a-b)<1e-6 for a,b in zip(actual[3:],expected[3:])),(actual,expected)
print('OK  C++ and JS seabirds (1e-7 relative) and civilian traffic (exact) agree.')

# 1.0: campaign layer (sweep types, boundaries, placement, MAYDAY, smoke, score) in C++, then JS.
run('g++','-std=c++17','-Wall','-Wextra','-Werror','-pedantic','-O2','Tests/campaign.cpp','-o','BuildLocal/campaign')
out=run('BuildLocal/campaign')
print(out.strip())
expected=list(map(float,re.search('GAME (.*)',out).group(1).split()))
test=core+Path('Preview/region.js').read_text(encoding='utf-8')+"\nconst m=loadCoast('"+nav+"');"+"""
const step=(p,s)=>{voyageTick(s,m,0,false);playTick(p,s,m);};
const s=newState(),p=newPlay();
startCampaign(p,s,8,4,0,0);p.smokeOn=1;
for(let k=0;k<120*150;k++){s.helm=k<120*40?0.5:-0.3;step(p,s);}
const a=newState(),q=newPlay();
startCampaign(q,a,7,3,0,0);
for(let k=0;k<120*100;k++){step(q,a);if(q.stage===1)radioCall(q,a,1);}
let sx=0,sy=0;for(let i=0;i<Puffs;i++)if(p.pa[i]>=0){sx+=p.px[i];sy+=p.py[i];}
console.log(JSON.stringify([sx,sy,p.coverage,q.stage,q.heliX,q.heliY,q.zoneX,p.dropX[2],s.x]));
"""
Path('BuildLocal/campaign.js').write_text(test,encoding='utf-8')
actual=json.loads(run('node','BuildLocal/campaign.js'))
assert len(actual)==len(expected) and all(abs(a-b)<=1e-7*max(1.0,abs(b)) for a,b in zip(actual,expected)),(actual,expected)
print('OK  C++ and JS campaign layer agree.')

# Integrated bridge: controls, sensors, devices and alarms from the one ship state.
run('g++','-std=c++17','-Wall','-Wextra','-Werror','-pedantic','-O2','Tests/bridge.cpp','-o','BuildLocal/bridge')
out=run('BuildLocal/bridge')
print(out.strip())
expected=list(map(float,re.search('BRIDGE (.*)',out).group(1).split()))
test=core+Path('Preview/region.js').read_text(encoding='utf-8')+"\nconst m=loadCoast('"+nav+"');"+"""
const s=newState();embark(s,4);setWeather(s,3);s.sea=s.seaGoal;s.maxSea=s.sea;
const b=newBridge();initBridge(b,s);
s.yaw=-20*Rad;s.portCmd=0.8;s.stbdCmd=0.4;setCourseTo(b,30*Rad);b.autopilot=1;b.wipers=1;
for(let k=0;k<120*120;k++){voyageTick(s,m,0,false);bridgeTick(b,s,m);}
console.log(JSON.stringify([headingDeg(s.yaw),sog(s),headingDeg(cog(s)),latitude(s),longitude(s),apparentAngle(s),b.fuel,b.tempPort,b.wheel,b.leverStbd,b.wiperAngle,b.alarms]));
"""
Path('BuildLocal/bridge.js').write_text(test,encoding='utf-8')
actual=json.loads(run('node','BuildLocal/bridge.js'))
assert len(actual)==len(expected) and all(abs(a-b)<=1e-7*max(1.0,abs(b)) for a,b in zip(actual,expected)),(actual,expected)
print('OK  C++ and JS integrated bridge agree.')

# Singularity core: Resonance, Ghost, bus and seed, generic and game-independent.
run('g++','-std=c++17','-Wall','-Wextra','-Wshadow','-Werror','-pedantic','-O2','Tests/singularity.cpp','-o','BuildLocal/singularity')
out=run('BuildLocal/singularity')
print(out.strip())
expected=list(map(float,re.search('SINGULARITY (.*)',out).group(1).split()))
test=core+"""
const g=newSingularity();initCore(g,2027);
defineKind(g,0,300,200,0.01);setProfile(g,0,Discovery,1);setProfile(g,0,Uncertainty,.6);setSignature(g,0,2,1);
defineKind(g,1,300,0,0.005);setProfile(g,1,Chaos,1);setProfile(g,1,Survival,.4);setSignature(g,1,3,1);
defineKind(g,2,300,0,0.002);setProfile(g,2,Survival,1);setSignature(g,2,4,-1);
g.need[0]=g.need[1]=g.need[2]=1;
for(let t=0;t<3000*120;++t){
  observe(g,2,5+20*g.severity[0]+sgRandom(g));observe(g,3,g.severity[1]*40);observe(g,4,30-20*g.severity[2]);
  coreTick(g,1/120);
  if(g.seen[1]>0&&g.time-g.seen[1]>60)resolve(g,1);
}
console.log(JSON.stringify([g.seed,g.starts,g.resolvedCount,g.fadedCount,g.busCount,g.intent[Chaos],g.intent[Stabilisation],g.suspect[0],g.z[2],dependency(g,2,4)]));
"""
Path('BuildLocal/singularity.js').write_text(test,encoding='utf-8')
actual=json.loads(run('node','BuildLocal/singularity.js'))
assert len(actual)==len(expected) and all(abs(a-b)<=1e-7*max(1.0,abs(b)) for a,b in zip(actual,expected)),(actual,expected)
print('OK  C++ and JS Singularity core agree.')

# Singularity on the ship: long play with three kinds of player, several seeds; JS replays 20 min.
run('g++','-std=c++17','-Wall','-Wextra','-Wshadow','-Werror','-pedantic','-O2','Tests/shipmind.cpp','-o','BuildLocal/shipmind')
out=run('BuildLocal/shipmind')
print(out.strip())
expected=list(map(float,re.search('SHIPMIND (.*)',out).group(1).split()))
test=core+Path('Preview/region.js').read_text(encoding='utf-8')+"\nconst m=loadCoast('"+nav+"');"+"""
const s=newState(),b=newBridge(),g=newSingularity(),l=newLife();
embark(s,4);setWeather(s,3);s.sea=s.seaGoal;s.maxSea=s.sea;setClock(s,18*60);
initBridge(b,s);initMind(g,l,2027);
s.yaw=0;setCourseTo(b,0);b.autopilot=1;telegraph(s,0,3);telegraph(s,1,3);
for(let k=0;k<1200*120;++k){
  if(k%(120*900)===0)setCourseTo(b,Math.trunc(k/(120*900))%2===0?0:Pi);
  voyageTick(s,m,0,false);bridgeTick(b,s,m);lifeTick(g,l,s,b,1/120);
  if(k%120!==0)continue;
  for(let room=RoomEngine;room<=RoomTech;++room){const f=faultIn(g,room);if(f<0)continue;if(g.seen[f]>0&&g.time-g.seen[f]>45)startRepair(g,l,room);}
}
console.log(JSON.stringify([g.seed,g.starts,l.repaired,g.busCount,s.x,s.y,b.tempPort,l.bilge,s.fog,g.intent[Chaos],g.suspect[FaultFuelFilter]]));
"""
Path('BuildLocal/shipmind.js').write_text(test,encoding='utf-8')
actual=json.loads(run('node','BuildLocal/shipmind.js'))
assert len(actual)==len(expected) and all(abs(a-b)<=1e-7*max(1.0,abs(b)) for a,b in zip(actual,expected)),(actual,expected)
print('OK  C++ and JS Singularity ship adapter agree.')

# First-person walk: doors, stairs, walls and panels of the fictional interior.
run('g++','-std=c++17','-Wall','-Wextra','-Wshadow','-Werror','-pedantic','-O2','Tests/walk.cpp','-o','BuildLocal/walk')
out=run('BuildLocal/walk')
print(out.strip().split('\n')[0])
expected=list(map(float,re.search('WALK (.*)',out).group(1).split()))
test=core+"""
function goTo(w,x,y,sec){w.yaw=Math.atan2(-(y-w.y),x-w.x);let t=0;while(t<sec&&Math.hypot(x-w.x,y-w.y)>0.05){walkStep(w,1,0,0,1/60);t+=1/60;}return Math.hypot(x-w.x,y-w.y);}
function wait(w,sec){for(let t=0;t<sec;t+=1/60)walkStep(w,0,0,0,1/60);}
const w=newWalk();initWalk(w,-12,0,DeckFloor,0);
goTo(w,-6,0,10);toggleDoor(w,doorNear(w));wait(w,1);goTo(w,-5,0,10);goTo(w,-7.4,0,5);goTo(w,-5,0,5);toggleDoor(w,0);wait(w,1);
goTo(w,-4.2,1.6,5);goTo(w,-4.2,0,5);toggleDoor(w,1);wait(w,1);goTo(w,-4.2,1.6,5);goTo(w,-4.2,0,5);
goTo(w,1.2,0,20);w.yaw=0;for(let i=0;i<200;++i)walkStep(w,1,0,0,1/60);
goTo(w,6.6,0,10);goTo(w,12,0,5);goTo(w,3.0,0,10);goTo(w,1.0,0,10);toggleDoor(w,2);wait(w,1);
goTo(w,1.0,-1.5,5);goTo(w,2.6,-1.5,5);goTo(w,-0.95,-1.5,10);goTo(w,-4.5,-1.5,10);goTo(w,-9,0,10);goTo(w,-4.5,-1.5,10);goTo(w,0.5,-1.5,10);
const o=newWalk();initWalk(o,-12,-3,DeckFloor,0);for(let i=0;i<60*25;++i)walkStep(o,1,0,0,1/60);
const e=newWalk();initWalk(e,-12,0,DeckFloor,-1.5707963267948966);for(let i=0;i<60*10;++i)walkStep(e,1,0,0,1/60);
console.log(JSON.stringify([w.x,w.y,w.z,o.x,o.y,e.y]));
"""
Path('BuildLocal/walk.js').write_text(test,encoding='utf-8')
actual=json.loads(run('node','BuildLocal/walk.js'))
assert len(actual)==len(expected) and all(abs(a-b)<=1e-9*max(1.0,abs(b)) for a,b in zip(actual,expected)),(actual,expected)
print('OK  C++ and JS ship walk agree.')

# Coastal modes. Re-run the night passage from the same helm commands in generated JS.
run('g++','-std=c++17','-Wall','-Wextra','-Wshadow','-Werror','-pedantic','-O2','Tests/coastal.cpp','-o','BuildLocal/coastal')
out=run('BuildLocal/coastal')
print(out.strip())
expected=list(map(float,re.search('COASTAL (.*)',out).group(1).split()))
test=core+Path('Preview/region.js').read_text(encoding='utf-8')+"\nconst m=loadCoast('"+nav+"');"+"""
const s=newState(),p=newPlay(),w=newWorld();
startCampaign(p,s,NightReturn,0,0,0);initWorld(w,s);
let next=1;
for(let k=0;k<120*1600 && s.phase===Sailing;k++){
    if(k%30===0){
        let [x,y]=m.trail[next];
        if(norm2d(x-s.x,y-s.y)<145&&next+1<m.trail.length)[x,y]=m.trail[++next];
        const e=wrapPi(Math.atan2(y-s.y,x-s.x)-s.yaw)-8*s.r;
        s.helm=e>1.5*Rad?1:e< -1.5*Rad?-1:0;
    }
    voyageTick(s,m,0,false);worldTick(w,s,m);playTick(p,s,m);
    if(p.restore)throw Error('restore');
}
if(s.phase!==Complete||portCue(s,w)!==5)throw Error('night');
console.log(JSON.stringify([s.time,s.x,s.y,homeCourse(s),homeDistance(s),s.step,airTemperature(s),cloudOf(s),beachCount(s,3)]));
"""
Path('BuildLocal/coastal.js').write_text(test,encoding='utf-8')
actual=json.loads(run('node','BuildLocal/coastal.js'))
assert len(actual)==len(expected) and max(abs(a-b) for a,b in zip(actual,expected))<1e-7,(actual,expected)
print('OK  four seasons, postcard recovery and entire night return C++/JS')
