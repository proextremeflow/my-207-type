let sim=newState(), active=false, demo=false, windy=false, paused=false, camera=0, carry=0, last=0;
let draw3d, frameId=0, lastDraw=-Infinity;
const put=(key,text)=>{if(el(key).textContent!==text)el(key).textContent=text};
const num=(n,k=1)=>n.toFixed(k).replace('.',',');
const signed=(n,k=1)=>(n>0.0001?'+':'')+num(Math.abs(n)<.00001?0:n,k);
const course=()=>signed(sim.yaw/Rad)+'°';
const formatClock=t=>Math.floor(t/60)+':'+String(Math.floor(t%60)).padStart(2,'0');
const keys={KeyW:[1,1],KeyS:[-1,-1],KeyQ:[1,0],KeyA:[-1,0],KeyE:[0,1],KeyD:[0,-1]};
const held=new Set();
function controlsOff(){
  held.clear();sim.helm=0;
  document.querySelectorAll('.engaged').forEach(b=>b.classList.remove('engaged'));
}
function control(key,down){
  const arrow=key==='ArrowLeft'||key==='ArrowRight';
  if(!active||paused||demo||sim.phase!==Sailing)return;
  if(arrow){
    if(down)held.add(key);else held.delete(key);
    sim.helm=Number(held.has('ArrowRight'))-Number(held.has('ArrowLeft'));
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
  camera=draw3d?index%4:0;
  el('ocean').hidden=!camera;el('chart').hidden=!!camera;
  el('view').hidden=!draw3d;
  put('view',['Plan • 3D ↻','Z rufy ↻','Skrzydło ↻','Z burty ↻'][camera]);
  draw();
}
function draw(){
  if(!active)return;
  if(camera&&draw3d)draw3d(sim,camera);else chart(sim);
}
function start(isDemo=false){
  if(draw3d===undefined){
    try{draw3d=graphics()}catch(err){console.warn(err);draw3d=null}
  }
  controlsOff();sim=newState();active=true;paused=false;demo=isDemo;
  if(windy&&!demo){sim.wind=4;sim.currentX=.065}
  el('home').hidden=true;el('game').hidden=false;el('overlay').hidden=true;
  document.activeElement?.blur();window.scrollTo(0,0);
  carry=0;last=performance.now();lastDraw=-Infinity;
  setView(isDemo?1:0);instruments();
  cancelAnimationFrame(frameId);frameId=requestAnimationFrame(advance);
}
function menu(){
  controlsOff();cancelAnimationFrame(frameId);active=false;paused=false;demo=false;
  el('home').hidden=false;el('game').hidden=true;el('overlay').hidden=true;
  window.scrollTo(0,0)
}
function instruments(){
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
  carry+=Math.max(0,Math.min(.25,(t-last)/1000));last=t;
  while(carry>=Dt && sim.phase<Berth){
    if(demo)demoInput(sim);
    tick(sim);carry-=Dt;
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
    dialog('Pauza','W / S   Obie maszyny\nQ / A   Lewa maszyna\nE / D   Prawa maszyna\n← / →   Przytrzymanie steru\nX   Stop    •    Spacja   Cumy\nV   Widok    •    T   Pokaz','PROJEKT 207P',true)
  }else{
    el('overlay').hidden=true;last=performance.now();frameId=requestAnimationFrame(advance)
  }
}
function conditions(){
  windy=!windy;el('conditions').setAttribute('aria-pressed',String(windy));
  put('conditions',windy?'Wiatr 4 m/s i prąd 0,065 m/s  ⇄':'Spokojny basen  ⇄')
}
el('play').onclick=()=>start();el('show').onclick=()=>start(true);
el('back').onclick=el('menu').onclick=menu;el('again').onclick=()=>start();
el('view').onclick=()=>setView(camera+1);el('conditions').onclick=conditions;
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
  if(e.target.tagName==='BUTTON' && (k==='Enter'||(k==='Space'&&(!active||paused))) )return;
  if(['Space','ArrowLeft','ArrowRight'].includes(k))e.preventDefault();
  if(e.repeat)return;
  if(k==='KeyT')start(true);
  else if(k==='KeyM'||k==='Escape')menu();
  else if(k==='KeyR'||(k==='Enter'&&(!active||sim.phase>=Berth)))start();
  else if(k==='KeyN'&&!active)conditions();
  else if(k==='KeyP'&&active)pause();
  else if(k==='KeyV'&&active)setView(camera+1);
  else control(k,true);
});
window.addEventListener('keyup',e=>control(e.code,false));
window.addEventListener('blur',controlsOff);
document.addEventListener('visibilitychange',()=>{if(document.hidden&&active&&!paused&&sim.phase<Berth)pause()});
window.addEventListener('resize',()=>{if(active)draw()});
el('ocean').addEventListener('webglcontextlost',e=>{e.preventDefault();draw3d=null;setView(0)});
