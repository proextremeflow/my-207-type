let sim=newState(), active=false, demo=false, windy=false, paused=false, camera=0, carry=0, last=0;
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
  camera=draw3d?(sim.voyage?(index===2?2:1):index%4):0;
  el('ocean').hidden=!camera;el('chart').hidden=!!camera;
  el('view').hidden=!draw3d;
  put('view',['Plan • 3D ↻','Z rufy ↻','Skrzydło ↻','Z burty ↻'][camera]);
  if(sim.voyage)updateDeck();
  draw();
}
function swapView(){
  if(!active||paused||!draw3d)return;
  if(sim.voyage){
    controlsOff();pan=0;zoom=1;
    if(gun||overview){gun=false;overview=false;setView(camera)}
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
function start(isDemo=false,preset=0){
  if(draw3d===undefined){
    try{draw3d=graphics()}catch(err){console.warn(err);draw3d=null}
  }
  controlsOff();sim=newState();active=true;paused=false;demo=isDemo;
  if(windy&&!demo){sim.wind=4;sim.currentX=.065}
  el('home').hidden=true;el('game').hidden=false;el('overlay').hidden=true;
  document.activeElement?.blur();window.scrollTo(0,0);
  carry=0;last=performance.now();lastDraw=-Infinity;
  initVoyage(preset);
  setView(isDemo||preset?1:0);instruments();
  cancelAnimationFrame(frameId);frameId=requestAnimationFrame(advance);
}
function menu(){
  controlsOff();cancelAnimationFrame(frameId);active=false;paused=false;demo=false;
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
  while(carry>=Dt && sim.phase<Berth){
    if(demo)demoInput(sim);
    if(sim.voyage)voyageTick(sim,coast,Number(held.has('KeyL'))-Number(held.has('KeyJ')),held.has('Space'));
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
function finish(){
  controlsOff();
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
    let help='W/S   Obie maszyny    ·    X   Stop\nQ/Z   Lewa    ·    E/C   Prawa\nA/D   Ster w lewo i w prawo\nV   Widok    ·    R   Od nowa    ·    M   Menu';
    help+=sim.voyage?'\nTab   Mapa    ·    B   Radar    ·    H   Czas\nU/O   Rozglądanie    ·    Y   Na wprost\nF   Lornetka    ·    K   UKF    ·    I   Wywołanie\nG   Działko    ·    J/L   Obrót\nSpacja / LPM   Ogień\n\nMapa i sonda są symulowane. Sterówka jest uproszczona.':'\nSpacja   Cumy    ·    T   Pokaz';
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
el('back').onclick=el('menu').onclick=menu;el('again').onclick=()=>start(false,sim.voyage);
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
  else if(onboard(k))return;
  else if(k==='KeyT')start(true);
  else if(k==='KeyM'||k==='Escape')menu();
  else if(k==='KeyR'||(k==='Enter'&&(!active||sim.phase>=Berth)))start(false,active?sim.voyage:0);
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
for(const [id,key] of Object.entries({fast:'KeyH',mapKey:'Tab',deck:'KeyG',scope:'KeyF',ukf:'KeyK',call:'KeyI',rangeKey:'KeyB'})){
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
