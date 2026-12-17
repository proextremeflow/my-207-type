let sim=newState(), active=false, demo=false, windy=false, paused=false, camera=0, carry=0, last=0;
let clean=false, launch={mission:0,preset:0,level:0,count:0,random:0,seed:0};
// Settings survive reloads. Storage can be missing in some embedded viewers.
const settings=(()=>{let v={};try{v=JSON.parse(localStorage.getItem('p207.settings')||'{}')}catch{}return v})();
function save(){try{localStorage.setItem('p207.settings',JSON.stringify(settings))}catch{}}
const presets={low:{ratio:1,grid:40,half:150,far:3200,rain:50,spray:6},medium:{ratio:1.35,grid:64,half:180,far:4800,rain:120,spray:12},
  high:{ratio:1.65,grid:80,half:200,far:4800,rain:200,spray:18}};
const quality=()=>presets[settings.quality]||presets.high;
const steady=()=>settings.motion??.5;
// One table drives the controls screen, the pause help and the conflict test.
const bindings=[
  ['KeyW','W','Obie maszyny o stopień naprzód','Ster'],['KeyS','S','Obie maszyny o stopień wstecz','Ster'],
  ['KeyQ','Q','Lewa maszyna więcej','Ster'],['KeyZ','Z','Lewa maszyna mniej','Ster'],
  ['KeyE','E','Prawa maszyna więcej','Ster'],['KeyC','C','Prawa maszyna mniej','Ster'],
  ['KeyX','X','Obie maszyny stop, okręt zachowuje rozpęd','Ster'],
  ['KeyA','A lub ←','Ster w lewo','Ster'],['KeyD','D lub →','Ster w prawo','Ster'],
  ['ArrowLeft','←','Ster w lewo, w działku obrót w lewo','Ster'],['ArrowRight','→','Ster w prawo, w działku obrót w prawo','Ster'],
  ['KeyV','V','Widok z rufy / ze sterówki, powrót z mapy i działka','Kamera'],
  ['KeyU','U','Rozglądanie w lewo','Kamera'],['KeyO','O','Rozglądanie w prawo','Kamera'],['KeyY','Y','Widok na wprost','Kamera'],
  ['KeyF','F','Lornetka ×1, ×2, ×4','Kamera'],['Digit8','8','Kamera operatora trału','Kamera'],['Digit9','9','Czysty obraz bez HUD','Kamera'],
  ['Tab','Tab','Mapa akwenu','Rejs'],['KeyB','B','Zasięg radaru','Rejs'],['KeyH','H','Tempo ×1, ×5, ×20','Rejs'],
  ['KeyK','K','Kanał UKF','Rejs'],['KeyI','I','Wywołanie UKF','Rejs'],['KeyN','N','Trał: wystaw lub podnieś','Rejs'],
  ['KeyG','G','Działko 2 × 23 mm','Działko'],['KeyJ','J','Obrót działka w lewo','Działko'],['KeyL','L','Obrót działka w prawo','Działko'],
  ['Space','Spacja / LPM','Ogień w widoku działka, w basenie podanie cum','Działko'],
  ['Minus','−','Pogoda o stopień słabiej','Pogoda'],['Equal','=','Pogoda o stopień silniej','Pogoda'],
  ['Comma',',','Wiatr 15° w lewo (niezależny kierunek)','Pogoda'],['Period','.','Wiatr 15° w prawo (niezależny kierunek)','Pogoda'],
  ['Digit0','0','Pogoda losowa','Pogoda'],
  ['KeyP','P','Pauza','Gra'],['KeyR','R','Powtórz scenę lub misję','Gra'],['KeyM','M','Menu','Gra'],
  ['KeyT','T','Pokaz cumowania','Gra'],['Enter','Enter','W menu własna próba cumowania','Gra']
];
const padButtons=[['A','Ogień w działku, w basenie cumy'],['B','Stop maszyn, w pauzie wznowienie'],['X','Trał: wystaw lub podnieś'],['Y','Działko, w pauzie restart misji'],
  ['Krzyżak ↑ / ↓','Obie maszyny o stopień, z LB lewa, z RB prawa'],['Krzyżak → / ←','Widok / kamera operatora'],
  ['LT + krzyżak ← / →','Pogoda słabiej / silniej'],['RT + krzyżak ← / →','Wiatr 15° w lewo / w prawo'],
  ['Lewa gałka ↔','Ster płynnie'],['Prawa gałka ↔','Rozglądanie, w działku obrót'],
  ['L3 / R3','Lornetka / widok na wprost'],['View / Back','Mapa'],['Menu / Start','Pauza']];
let draw3d, frameId=0, lastDraw=-Infinity;
const put=(key,text)=>{if(el(key).textContent!==text)el(key).textContent=text};
const num=(n,k=1)=>n.toFixed(k).replace('.',',');
const signed=(n,k=1)=>(n>0.0001?'+':'')+num(Math.abs(n)<.00001?0:n,k);
const course=()=>signed(sim.yaw/Rad)+'°';
const formatClock=t=>Math.floor(t/60)+':'+String(Math.floor(t%60)).padStart(2,'0');
const keys={KeyW:[1,1],KeyS:[-1,-1],KeyQ:[1,0],KeyZ:[-1,0],KeyE:[0,1],KeyC:[0,-1]};
const held=new Set();
function controlsOff(){
  held.clear();sim.helm=0;
  document.querySelectorAll('.engaged').forEach(b=>b.classList.remove('engaged'));
}
function control(key,down){
  if(key==='ArrowLeft')key=sim.voyage&&gun?'KeyJ':'KeyA';
  if(key==='ArrowRight')key=sim.voyage&&gun?'KeyL':'KeyD';
  const arrow=key==='KeyA'||key==='KeyD';
  if(!active||paused||demo||sim.phase!==Sailing)return;
  if(sim.voyage&&gun&&!overview&&['KeyJ','KeyL','Space'].includes(key)){
    if(down)held.add(key);else held.delete(key);
    if(key==='Space'&&down)shoot(sim);
  }else if(arrow){
    if(down)held.add(key);else held.delete(key);
    sim.helm=Number(held.has('KeyD'))-Number(held.has('KeyA'));
  }else if(down){
    if(keys[key])order(sim,...keys[key]);
    else if(key==='KeyX')neutral(sim);
    else if(key==='Space')sendLines(sim);
  }
  const b=document.querySelector('[data-key="'+key+'"]');
  if(b)b.classList.toggle('engaged',down);
  if(sim.phase===Securing)controlsOff();
  instruments();
}
function setView(index){
  camera=draw3d?(sim.voyage?(index===2||index===3?index:1):index%4):0;
  el('ocean').hidden=!camera;el('chart').hidden=!!camera;
  el('view').hidden=!draw3d;
  put('view',sim.voyage&&camera===3?'Operator trału ↻':['Plan • 3D ↻','Z rufy ↻','Skrzydło ↻','Z burty ↻'][camera]);
  if(sim.voyage)updateDeck();
  draw();
}
function swapView(){
  if(!active||paused||!draw3d)return;
  if(sim.voyage){
    controlsOff();pan=0;zoom=1;
    if(gun||overview||operator){gun=false;overview=false;operator=false;setView(1)}
    else setView(camera===1?2:1);
    instruments();
  }else setView(camera+1);
}
function draw(){
  if(!active)return;
  if(sim.voyage){
    if(camera&&draw3d&&!overview)draw3d(sim,camera);
    glass(sim);
  }else if(camera&&draw3d)draw3d(sim,camera);else chart(sim);
}
function start(isDemo=false,preset=0,config=null){
  if(draw3d===undefined){
    try{draw3d=graphics()}catch(err){console.warn(err);draw3d=null}
  }
  controlsOff();sim=newState();active=true;paused=false;demo=isDemo;
  if(windy&&!demo){sim.wind=4;sim.currentX=.065}
  launch=config||{mission:0,preset,level:demo?0:menuWeather(),count:0,random:0,seed:0};
  if(launch.mission)startMission(sim,launch.mission,launch.preset,launch.level,launch.count);
  else if(!demo){sim.sea=sim.seaGoal=sim.maxSea=launch.level}
  el('missionsPanel').hidden=el('keysPanel').hidden=el('padPanel').hidden=true;
  sim.randomWeather=launch.random;
  if(launch.seed)sim.seed=launch.seed;
  if(launch.mission===6&&launch.seed)sim.areaSeed=launch.seed;
  if(launch.mission)preset=sim.voyage;
  el('home').hidden=true;el('game').hidden=false;el('overlay').hidden=true;
  document.activeElement?.blur();window.scrollTo(0,0);
  carry=0;last=performance.now();lastDraw=-Infinity;
  initVoyage(preset);syncSky();
  setView(isDemo||preset?1:0);instruments();
  cancelAnimationFrame(frameId);frameId=requestAnimationFrame(advance);
}
function restart(){
  if(launch.mission)start(false,0,launch);
  else start(false,active?sim.voyage:0,active&&!demo?launch:null);
}
function menu(){
  controlsOff();cancelAnimationFrame(frameId);active=false;paused=false;demo=false;hush();el('sky').hidden=true;
  el('home').hidden=false;el('game').hidden=true;el('overlay').hidden=true;
  window.scrollTo(0,0)
}
function instruments(){
  if(sim.voyage){
    voyagePanel(sim);
    for(const b of document.querySelectorAll('[data-key]'))b.disabled=sim.phase!==Sailing;
    return;
  }
  const s=sim, gateId=gate(s), ready=gateId===0 && s.phase===Sailing;
  put('sog',num(sog(s)/Knot,2)+' w.');put('yaw',course());put('target',signed(-s.x)+' m');
  put('bow',num(bowGap(s))+' m');put('aft',num(sternGap(s))+' m');
  for(const [id,ok] of [['sog',sog(s)<=.32],['yaw',Math.abs(s.yaw)<=6*Rad],['target',Math.abs(s.x)<=4],['bow',bowGap(s)<=2.65],['aft',sternGap(s)<=2.65]]){
    el(id).className=ok?'mint':'';
  }
  put('lc',signed(s.portCmd*100,0)+'%');put('rc',signed(s.stbdCmd*100,0)+'%');
  put('rud',signed(s.rudder/Rad,0)+'°');
  put('mode',demo?'POKAZ':s.wind?'WIATR 4 m/s':'BASEN 01');
  put('clock',formatClock(s.time)+' / 3:00');
  put('rate','Ruch poprz. '+num(closing(s),2)+' m/s');
  const help=[
    ['Cumownicy gotowi','Podaj obie cumy. Klawisz spacji lub przycisk obok.'],
    [s.x<0?'Śródokręcie na wysokości białej kreski':'Cel za rufą. Wróć do białej kreski.','Ustaw środek okrętu do 4 m od kreski. Okręt zachowuje rozpęd.'],
    ['Wyrównaj kurs do ±6°','Ster działa przy przepływie wody. Można też różnicować obroty śrub.'],
    ['Zbliż oba końce okrętu','Obie odległości od nabrzeża muszą spaść do 2,65 m.'],
    ['Wytrać prędkość i obrót','Do 0,62 w. • Ruch poprzeczny do 0,19 m/s • Obrót do 0,55°/s'],
    ['Ustaw maszyny na zero','Przycisk Stop odcina napęd. Pozostaje bezwładność.']
  ];
  let [step,hint]=help[gateId];
  if(demo&&s.phase===Sailing){
    step=s.time<8?'Podejście rozpędem':s.time<14?'Ster w lewo':s.time<20?'Ster na zero':s.time<26?'Obie maszyny wstecz':'Stop i podanie cum';
    hint='Pokaz • L '+signed(s.portCmd*100,0)+'%   /   P '+signed(s.stbdCmd*100,0)+'%   /   Ster '+signed(s.rudder/Rad,0)+'°';
  }else if(s.phase===Securing||s.phase===Berth){
    step='Cumownicy wybierają liny';
    hint='Dziób '+num(s.bowForce/1000)+' kN  •  Rufa '+num(s.sternForce/1000)+' kN  •  Stabilnie '+num(s.held)+' / 3 s';
  }
  put('step',step);put('hint',hint);
  el('rope').disabled=!ready||demo;put('rope',s.hauling?'Cumy podane':'Podaj cumy');
  for(const b of document.querySelectorAll('[data-key]'))b.disabled=demo||s.phase!==Sailing;
}
function advance(t){
  if(!active||paused)return;
  carry+=factor*Math.max(0,Math.min(.25,(t-last)/1000));last=t;
  padAxes();
  while(carry>=Dt && sim.phase<Berth){
    if(demo)demoInput(sim);
    if(sim.voyage)voyageTick(sim,coast,clampTo(Number(held.has('KeyL'))-Number(held.has('KeyJ'))+(gun?pad.look:0),-1,1),held.has('Space')||(gun&&pad.fire));
    else tick(sim);
    carry-=Dt;
  }
  if(t-lastDraw>=1000/45||sim.phase>=Berth){instruments();draw();lastDraw=t}
  if(sim.phase>=Berth){finish();return}
  frameId=requestAnimationFrame(advance);
}
function dialog(title,detail,flag,isPause){
  el('overlay').hidden=false;el('continue').hidden=!isPause;
  put('outcome',title);put('detail',detail);put('flag',flag);
  put('again',demo?'Zagraj samodzielnie':'Nowa próba');
  el('again').className=isPause?'':'primary';
  (isPause?el('continue'):el('again')).focus();
}
function report(s){
  const shots=s.trainingShots,acc=shots?Math.round(100*clearedCount(s)/shots):0;
  return 'Czas  '+formatClock(s.time)+'   •   Droga  '+num(s.dist/1852,1)+' Mm\n'+
    (s.targets?'Cele wykryte  '+foundCount(s)+' / '+s.targets+'   •   zaliczone  '+clearedCount(s)+'\nStrzały  '+shots+'   •   celność  '+acc+'%\n':'')+
    (s.faults||s.maxStrain>0?'Awarie trału  '+s.faults+'   •   max obciążenie  '+Math.round(100*s.maxStrain)+'%\n':'')+
    'Najsilniejsza pogoda  '+num(s.maxSea,1)+' B\nPostęp  '+Math.round(100*missionProgress(s))+'%';
}
function finish(){
  controlsOff();hush();
  if(sim.mission){
    const ok=sim.phase===Complete;
    dialog(ok?'Misja wykonana':sim.phase===Outside?'Granica mapy':'Kontakt z brzegiem',
      (ok?'Ćwiczenie zakończone. Wszystkie zasady są fikcyjne i służą wyłącznie grze.\n\n':'Misję można powtórzyć klawiszem R.\n\n')+report(sim),
      'RAPORT  •  '+missionNames[sim.mission].toUpperCase(),false);
    return;
  }
  if(sim.voyage){
    const t=sim.phase===Outside?'Granica mapy':'Kontakt z brzegiem';
    dialog(t,'Czas rejsu  '+formatClock(sim.time)+'\nTrafione tarcze  '+hitCount(sim)+' / 3\n\nMapa gry kończy się za wyjściem na zalew. Z menu można rozpocząć rejs w innym miejscu.',labels[sim.voyage],false);
    return;
  }
  const reasons=['','','Zacumowano','Zbyt mocny kontakt','Poza basenem','Koniec czasu','Zerwana cuma'];
  const tips=['','','Obie cumy podane. Kadłub utrzymał pozycję przez 3 sekundy.',
    'Za duża prędkość przy odbijaczu. W kolejnej próbie wcześniej rozpocznij hamowanie.',
    'Okręt opuścił obszar ćwiczenia.','Minęły 3 minuty. Warto obejrzeć pokaz.','Naprężenie przekroczyło limit gry. Zmniejsz dryf przed podaniem cum.'];
  dialog(reasons[sim.phase],tips[sim.phase]+'\n\nCzas  '+num(sim.time)+' s\nKontakt poprzeczny  '+num(sim.worst,2)+' m/s\nWynik  '+Math.round(sim.score)+' / 100',demo?'Koniec pokazu':'Koniec manewru',false);
}
function pause(){
  if(!active||sim.phase>=Berth)return;
  paused=!paused;controlsOff();
  if(paused){
    cancelAnimationFrame(frameId);
    let help='W/S   Obie maszyny    ·    X   Stop\nQ/Z   Lewa    ·    E/C   Prawa\nA/D   Ster w lewo i w prawo\nV   Widok    ·    R   Od nowa    ·    M   Menu\n−/=   Pogoda    ·    9   Czysty obraz';
    help+=sim.voyage?'\nTab   Mapa    ·    B   Radar    ·    H   Czas\nU/O   Rozglądanie    ·    Y   Na wprost\nF   Lornetka    ·    K   UKF    ·    I   Wywołanie\nG   Działko    ·    J/L   Obrót\nSpacja / LPM   Ogień\nN   Trał    ·    8   Operator    ·    ,/.   Wiatr    ·    0   Losowa\n\nGamepad: Start wznawia, Y powtarza misję.\nMapa i sonda są symulowane. Trałowanie jest fikcyjne.':'\nSpacja   Cumy    ·    T   Pokaz';
    dialog('Pauza',help,'PROJEKT 207P',true)
  }else{
    el('overlay').hidden=true;last=performance.now();frameId=requestAnimationFrame(advance)
  }
}
function conditions(){
  windy=!windy;el('conditions').setAttribute('aria-pressed',String(windy));
  put('conditions',windy?'Wiatr 4 m/s i prąd 0,065 m/s  ⇄':'Spokojna woda  ⇄')
}
el('play').onclick=()=>start();el('show').onclick=()=>start(true);
el('back').onclick=el('menu').onclick=menu;el('again').onclick=()=>demo?start(false,0):restart();
el('view').onclick=swapView;el('conditions').onclick=conditions;
el('hold').onclick=el('continue').onclick=pause;
el('rope').onclick=()=>control('Space',true);
for(const b of document.querySelectorAll('[data-key]')){
  b.onpointerdown=e=>{e.preventDefault();b.setPointerCapture(e.pointerId);control(b.dataset.key,true)};
  b.onpointerup=b.onpointercancel=b.onlostpointercapture=()=>control(b.dataset.key,false);
  b.onclick=e=>{if(e.detail===0){control(b.dataset.key,true);control(b.dataset.key,false)}};
  b.oncontextmenu=e=>e.preventDefault();
}
window.addEventListener('keydown',e=>{
  if(e.ctrlKey||e.altKey||e.metaKey)return;
  const k=e.code;
  if(e.target.tagName==='SELECT')return;
  if(e.target.tagName==='BUTTON' && (k==='Enter'||(k==='Space'&&(!active||paused))) )return;
  if(['Space','ArrowLeft','ArrowRight'].includes(k))e.preventDefault();
  if(e.repeat)return;
  if(k==='Tab'&&active&&sim.voyage&&!paused)e.preventDefault();
  if(!active&&/^Digit[1-7]$/.test(k))start(false,Number(k.at(-1)));
  else if(!active&&k==='KeyF')start(false,+el('port').value);
  else if(weatherKey(k))return;
  else if(onboard(k))return;
  else if(k==='KeyT')start(true);
  else if(k==='KeyM'||k==='Escape')menu();
  else if((k==='KeyR'&&active)||(k==='Enter'&&active&&sim.phase>=Berth))restart();
  else if((k==='Enter'||k==='KeyR')&&!active)start(false,0);
  else if(k==='KeyN'&&!active)conditions();
  else if(k==='KeyP'&&active)pause();
  else if(k==='KeyV'&&active)swapView();
  else control(k,true);
});
window.addEventListener('keyup',e=>control(e.code,false));
window.addEventListener('blur',controlsOff);
document.addEventListener('visibilitychange',()=>{if(document.hidden&&active&&!paused&&sim.phase<Berth)pause()});
window.addEventListener('resize',()=>{if(active)draw()});
el('ocean').addEventListener('webglcontextlost',e=>{e.preventDefault();draw3d=null;setView(0)});

el('sail').onclick=()=>start(false,+el('port').value);
el('range').onclick=()=>start(false,4);
for(const [id,key] of Object.entries({fast:'KeyH',mapKey:'Tab',deck:'KeyG',scope:'KeyF',ukf:'KeyK',call:'KeyI',rangeKey:'KeyB',gearKey:'KeyN',opsCam:'Digit8'})){
  el(id).onclick=()=>onboard(key);
}
let drag=null;
el('scene').addEventListener('pointerdown',e=>{
  if(!sim.voyage||paused||overview||e.target.tagName!=='CANVAS'||e.button!==0)return;
  e.target.setPointerCapture(e.pointerId);
  if(gun)control('Space',true);
  else drag={x:e.clientX,pan,id:e.pointerId};
});
el('scene').addEventListener('pointermove',e=>{
  if(drag?.id===e.pointerId && !paused&&!overview&&!gun)
    pan=clampTo(drag.pan+(drag.x-e.clientX)*3/el('scene').clientWidth/zoom,-Math.PI,Math.PI);
});
for(const evt of ['pointerup','pointercancel','lostpointercapture'])el('scene').addEventListener(evt,e=>{
  if(e.target.tagName!=='CANVAS')return;
  if(drag?.id===e.pointerId)drag=null;
  if(gun)control('Space',false);
});
el('scene').addEventListener('dblclick',e=>{if(e.target.tagName==='CANVAS')onboard('KeyY')});

// Weather can change before a voyage (menu slider) and at any time during play.
function menuWeather(){return +el('menuSea').value}
function weatherKey(k){
  if(k==='Digit9'&&active){toggleClean();return true}
  if(!active||paused||sim.phase>=Berth)return false;
  if(k==='Minus'||k==='Equal'){if(!sim.rampTime)setWeather(sim,sim.seaGoal+(k==='Equal'?1:-1));}
  else if(k==='Comma'||k==='Period'){setWind(sim,sim.windGoal+(k==='Period'?15:-15)*Rad);el('windOwn').checked=true}
  else if(k==='Digit0'){sim.randomWeather=sim.randomWeather?0:1;sim.nextWeather=sim.time+5}
  else return false;
  syncSky();instruments();return true;
}
function syncSky(){
  el('skySea').value=Math.round(sim.seaGoal);el('skySea').disabled=!!sim.rampTime;
  put('skyValue',num(sim.seaGoal,0)+' B'+(sim.rampTime?' • misja':''));
  el('skyWind').value=Math.round(((sim.windGoal/Rad)%360+360)%360);
  el('skyWind').disabled=!el('windOwn').checked;put('windValue',el('skyWind').value+'°  '+fromName(sim.windGoal));
  el('skyRandom').checked=!!sim.randomWeather;
}
el('skySea').oninput=()=>{if(!sim.rampTime)setWeather(sim,+el('skySea').value);syncSky()};
el('skyWind').oninput=()=>{setWind(sim,+el('skyWind').value*Rad);syncSky()};
el('windOwn').onchange=syncSky;
el('skyRandom').onchange=()=>{sim.randomWeather=el('skyRandom').checked?1:0;sim.nextWeather=sim.time+5;syncSky()};
el('skyKey').onclick=()=>{el('sky').hidden=!el('sky').hidden;syncSky();updateDeck()};
el('skyClose').onclick=()=>{el('sky').hidden=true;updateDeck()};
function toggleClean(){clean=!clean;document.body.classList.toggle('clean',clean);draw()}

// Missions and sandbox from the menu.
function missionConfig(){
  const mission=+el('missionSel').value;
  return {mission,preset:+el('port').value,level:menuWeather(),count:+el('menuTargets').value,
          random:el('menuRandom').checked?1:0,seed:mission===6?+el('menuSeed').value||0:0};
}
function syncMenu(){
  const m=+el('missionSel').value;
  el('sandbox').hidden=m!==6;
  put('menuSeaValue',el('menuSea').value+' B');put('menuTargetsValue',el('menuTargets').value);
  const notes=['','Z Międzyzdrojów wzdłuż brzegu do portu w Świnoujściu. Cztery punkty.','Pogoda rośnie od 2 do 8 B. Schroń się za falochronami.',
    'Cztery fikcyjne cele ćwiczebne, stan 1 B. Wystaw trał (N), wykryj cele, zalicz je z działka.','Pięć celów, stan 6 B. Trał pracuje ciężej, celowanie wymaga wyczucia przechyłu.',
    'Wyjście z portu, trałowanie, ogień i powrót z podniesionym trałem.','Własna pogoda, liczba celów, miejsce startu i ziarno losowania.'];
  put('missionNote',notes[m]);
}
for(const id of ['missionSel','menuSea','menuTargets'])el(id).oninput=syncMenu;
el('launch').onclick=()=>start(false,0,missionConfig());
el('perfSel').value=settings.quality||'high';
el('motionSel').value=String(settings.motion??.5);
el('perfSel').onchange=()=>{settings.quality=el('perfSel').value;save()};
el('motionSel').onchange=()=>{settings.motion=+el('motionSel').value;save()};
syncMenu();

// Controls screen generated from the binding table.
function showKeys(){
  const groups={};
  for(const [,label,action,group] of bindings)(groups[group]??=[]).push(label.padEnd(14,' ')+action);
  let text='';
  for(const [g,rows] of Object.entries(groups))text+=g.toUpperCase()+'\n'+rows.join('\n')+'\n\n';
  text+='GAMEPAD\n'+padButtons.map(([b,a])=>b.padEnd(20,' ')+a).join('\n');
  put('keysText',text);el('keysPanel').hidden=false;el('keysClose').focus();
}
el('keysOpen').onclick=showKeys;el('keysClose').onclick=()=>{el('keysPanel').hidden=true};

// Gamepad: standard mapping, per-axis dead zone, sensitivity and inversion.
const pad={helm:0,look:0,fire:false,prev:[],live:[0,0,0,0],connected:false};
const padCal=Object.assign({rudder:{dead:.12,gain:1,invert:false},look:{dead:.15,gain:1,invert:false}},settings.pad||{});
function shapeAxis(v,c){
  const a=Math.abs(v);if(a<c.dead)return 0;
  const k=clampTo((a-c.dead)/(1-c.dead)*c.gain,0,1);
  return (v<0?-k:k)*(c.invert?-1:1);
}
function readPad(){
  if(window.padOverride)return window.padOverride;
  const list=navigator.getGamepads?navigator.getGamepads():[];
  for(const g of list)if(g&&g.connected)return g;
  return null;
}
function padAxes(){
  const g=readPad();pad.connected=!!g;
  if(!g)return;
  pad.live=[0,1,2,3].map(i=>g.axes[i]||0);
  pad.helm=shapeAxis(pad.live[0],padCal.rudder);pad.look=shapeAxis(pad.live[2],padCal.look);
  pad.fire=!!g.buttons[0]?.pressed;
  if(active&&!paused&&!demo&&sim.phase===Sailing){
    if(pad.helm!==0||pad.wasHelm){sim.helm=held.has('KeyA')||held.has('KeyD')?sim.helm:pad.helm;pad.wasHelm=pad.helm!==0}
    if(sim.voyage&&!gun&&!overview&&pad.look)pan=clampTo(pan+pad.look*.03,-Math.PI,Math.PI);
  }
}
function padButtonsTick(){
  const g=readPad();
  if(!g){pad.prev=[];return}
  const down=i=>!!g.buttons[i]?.pressed, edge=i=>down(i)&&!pad.prev[i];
  const send=code=>window.dispatchEvent(new KeyboardEvent('keydown',{code}));
  if(!active){if(edge(9)||edge(0))start(false,0,missionConfig())}
  else if(paused){if(edge(9)||edge(1))pause();else if(edge(3)){restart()}}
  else{
    if(edge(9))pause();
    if(sim.phase>=Berth){if(edge(3)||edge(0))restart()}
    else{
      const lb=down(4),rb=down(5),lt=(g.buttons[6]?.value||0)>.5,rt=(g.buttons[7]?.value||0)>.5;
      for(const [i,step] of [[12,1],[13,-1]])if(edge(i)){order(sim,rb&&!lb?0:step,lb&&!rb?0:step);instruments()}
      if(edge(1))neutral(sim);
      if(edge(2))send('KeyN');
      if(edge(3))send('KeyG');
      if(edge(8))send('Tab');
      if(edge(10))send('KeyF');
      if(edge(11))send('KeyY');
      if(edge(0)&&!sim.voyage)sendLines(sim);
      if(edge(14))send(lt?'Minus':rt?'Comma':'Digit8');
      if(edge(15))send(lt?'Equal':rt?'Period':'KeyV');
    }
  }
  pad.prev=g.buttons.map(b=>b.pressed);
  if(!el('padPanel').hidden)calView();
}
setInterval(padButtonsTick,50);
function calView(){
  const g=readPad();
  put('padState',g?'Połączono: '+(g.id||'gamepad').slice(0,48):'Brak gamepada. Podłącz i naciśnij dowolny przycisk.');
  const raw=g?[g.axes[0]||0,g.axes[2]||0]:[0,0];
  [['rudder',raw[0]],['look',raw[1]]].forEach(([k,v])=>{
    el(k+'Raw').style.width=Math.round(50+50*v)+'%';el(k+'Out').style.width=Math.round(50+50*shapeAxis(v,padCal[k]))+'%';
    put(k+'Dead',num(padCal[k].dead,2));put(k+'Gain',num(padCal[k].gain,2));
    el(k+'Invert').checked=padCal[k].invert;
  });
}
for(const k of ['rudder','look']){
  el(k+'DeadIn').oninput=e=>{padCal[k].dead=+e.target.value;settings.pad=padCal;save();calView()};
  el(k+'GainIn').oninput=e=>{padCal[k].gain=+e.target.value;settings.pad=padCal;save();calView()};
  el(k+'Invert').onchange=e=>{padCal[k].invert=e.target.checked;settings.pad=padCal;save();calView()};
}
el('padOpen').onclick=()=>{
  for(const k of ['rudder','look']){el(k+'DeadIn').value=padCal[k].dead;el(k+'GainIn').value=padCal[k].gain}
  el('padPanel').hidden=false;calView();
};
el('padClose').onclick=()=>{el('padPanel').hidden=true};
el('more').onclick=()=>{el('missionsPanel').hidden=false;syncMenu();el('launch').focus()};
el('missionsClose').onclick=()=>{el('missionsPanel').hidden=true};
