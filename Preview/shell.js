// Trałowiec: Świnoujście – Nowa Generacja. Product shell for the browser build:
// title screen with a live scene, main and pause menus, players, saves with checksums,
// campaign briefings, HUD, scoring, achievements, audio buses and procedural music.
// The campaign rules live in GameSim.h (shared with Unreal); this file only presents them.

const VERSION=credits.version;
const DISCLAIMER=credits.disclaimer;
const testMode=!!window.TEST_MODE;

// ---------- Storage with checksums, temp write and backup ----------
const store={
  get(k,d){try{const v=localStorage.getItem('tsw.'+k);return v===null?d:JSON.parse(v)}catch{return d}},
  set(k,v){try{localStorage.setItem('tsw.'+k,JSON.stringify(v));return true}catch{return false}},
  del(k){try{localStorage.removeItem('tsw.'+k)}catch{}}
};
function fnv(text){let h=2166136261;for(let i=0;i<text.length;i++){h^=text.charCodeAt(i);h=Math.imul(h,16777619)>>>0}return h.toString(16)}
function writeSafe(key,data){
  const body=JSON.stringify(data),rec={sum:fnv(body),body};
  if(!store.set(key+'.tmp',rec))return false;
  const prev=store.get(key,null);
  if(prev)store.set(key+'.bak',prev);
  const ok=store.set(key,rec);
  store.del(key+'.tmp');
  return ok;
}
function readSafe(key){
  for(const k of [key,key+'.bak']){
    const rec=store.get(k,null);
    if(rec&&rec.body&&fnv(rec.body)===rec.sum){try{return JSON.parse(rec.body)}catch{}}
  }
  return null;
}

// ---------- Profiles ----------
let players=store.get('players',{list:[],current:''});
function saveProfiles(){store.set('players',players)}
function newProfileData(name){return {name,created:Date.now(),playSeconds:0,missions:{},targets:0,score:0,achievements:[],awarded:[],controls:null}}
function profile(){
  if(!players.current||!readSafe('profile.'+players.current))createProfile('Kapitan');
  return readSafe('profile.'+players.current);
}
function saveProfile(p){writeSafe('profile.'+players.current,p)}
function createProfile(name){
  const id='p'+Date.now().toString(36)+Math.floor(Math.random()*1e4).toString(36);
  players.list.push({id,name});players.current=id;saveProfiles();
  writeSafe('profile.'+id,newProfileData(name));
  return id;
}
function switchProfile(id){
  players.current=id;saveProfiles();
  const p=profile();
  if(p.controls&&typeof applyProfile==='function')applyProfile(p.controls);
}
function deleteProfile(id){
  players.list=players.list.filter(x=>x.id!==id);
  for(const k of ['profile.'+id,'profile.'+id+'.bak','save.'+id+'.auto','save.'+id+'.1','save.'+id+'.2','save.'+id+'.3'])store.del(k);
  if(players.current===id)players.current=players.list[0]?.id||'';
  saveProfiles();
}
function rememberControls(){
  const p=profile();
  p.controls={keys:{...keymap},pad:{...padMap},cal:JSON.parse(JSON.stringify(padCal))};
  saveProfile(p);
}

// ---------- Campaign data ----------
const missions=[null,
  {title:'Pierwszy rejs',goal:'Przeprowadź okręt z Międzyzdrojów wzdłuż brzegu do portu w Świnoujściu przez cztery punkty.',
   start:'Zatoka Pomorska przy Międzyzdrojach, 2 B, popołudnie.',keys:'W/S maszyny · A/D ster · Tab mapa · V widok',
   win:'Wszystkie cztery punkty osiągnięte.',lose:'Pięć powrotów do punktu kontrolnego.'},
  {title:'Kontakt',goal:'Wystaw trał kontaktowy, przeszukaj sektor ćwiczebny i zalicz cztery wynurzone cele działkiem.',
   start:'Sektor na Zatoce Pomorskiej, 1 B.',keys:'N trał · G działko · Num 4/6 obrót · Num 0 ogień',
   win:'Wszystkie cele zaliczone.',lose:'Pięć powrotów do punktu kontrolnego.'},
  {title:'Echo',goal:'Trał akustyczny (fikcyjny) odsłania cele w okręgu za rufą. Moc 3 daje większy zasięg, ale przegrzewa źródło.',
   start:'Ten sam sektor, inne ziarno, 1 B.',keys:'N trał · [ / ] moc · G działko',
   win:'Wszystkie cele zaliczone.',lose:'Pięć powrotów do punktu kontrolnego.'},
  {title:'Indukcja',goal:'Trał elektromagnetyczny (fikcyjny) działa impulsami. Płyń wolno i wyzwalaj impuls, gdy ładunek jest pełny.',
   start:'Sektor ćwiczebny, 1 B.',keys:'N trał · ] impuls · G działko',
   win:'Wszystkie cele zaliczone.',lose:'Pięć powrotów do punktu kontrolnego.'},
  {title:'Oczyszczenie akwenu',goal:'Wyjdź z portu, oczyść sektor z czterech celów i wróć z podniesionym trałem.',
   start:'Port w Świnoujściu, 3 B.',keys:'N trał · G działko · Tab mapa',
   win:'Cele zaliczone i powrót do portu z trałem na pokładzie.',lose:'Pięć powrotów do punktu kontrolnego.'},
  {title:'Pole ćwiczebne',goal:'Rozmieść sześć nieuzbrojonych obiektów ćwiczebnych w oznaczonych punktach syntetycznego sektora. Zwolnij poniżej 3 m/s i naciśnij N.',
   start:'Syntetyczny sektor szkoleniowy na otwartym morzu, 2 B.',keys:'N opuść obiekt · Tab mapa',
   win:'Sześć obiektów rozmieszczonych. Punkty za dokładność.',lose:'Pięć powrotów do punktu kontrolnego.'},
  {title:'MAYDAY',goal:'Podczas ćwiczenia członek załogi ulega urazowi. Wezwij pomoc, doprowadź okręt do strefy podjęcia i utrzymaj go stabilnie podczas ewakuacji.',
   start:'Sektor ćwiczebny, 3 B.',keys:'1/2/3 komunikat radiowy · płyń pod wiatr 3–8 w.',
   win:'Marynarz ewakuowany, meldunek końcowy.',lose:'Pięć powrotów do punktu kontrolnego.'},
  {title:'Zasłona dymna',goal:'Postaw zasłonę dymną na linii między dwiema bojami. Wiatr niesie dym: zacznij po nawietrznej.',
   start:'Zatoka Pomorska, 4 B, wiatr z zachodu.',keys:'4 wytwornica dymu · Tab mapa',
   win:'60 % linii pokryte przez łącznie 20 s.',lose:'Pięć powrotów do punktu kontrolnego.'},
  {title:'Sztorm',goal:'Pogoda rośnie od 2 do 8 B. Doprowadź okręt w bezpieczne miejsce za falochronami.',
   start:'Zatoka Pomorska, pogoda pogarsza się przez 7 minut.',keys:'W/S · A/D · trzymaj dziób na fali',
   win:'Oba punkty osiągnięte.',lose:'Pięć powrotów do punktu kontrolnego.'},
  {title:'Swobodny rejs',goal:'Bez celu i bez pośpiechu. Pogoda, pora dnia, ruch cywilny i ptaki żyją własnym życiem.',
   start:'Zatoka Pomorska, ustawienia z panelu pogody.',keys:'P wszystkie klawisze · Pogoda −/=',
   win:'Brak. Zaliczone cele liczą się do profilu.',lose:'Brak.'},
  {title:'Pocztówka ze Świnoujścia',goal:'Widok na plażę i dzielnicę uzdrowiskową. Swobodny rejs bez ćwiczeń, punktów i limitu czasu.',
   start:'Maszyny zatrzymane. Panel Pogoda zmienia światło, porę roku, wiatr i mgłę.',keys:'W/S maszyny · A/D ster · F lornetka · V kamera · J zdjęcie · 9 ukrywa HUD',win:'Dowolna trasa.',lose:'Po kontakcie z lądem okręt wraca na wodę.'},
  {title:'Powrót do Świnoujścia',goal:'Po zmroku przepłyń przez cztery punkty na mapie gry. Za wiatrakiem otworzy się widok na światła nabrzeży.',
   start:'Zatoka Pomorska, 23:00, lekki wiatr.',keys:'A/D ster · Tab mapa · H tempo · K/I radio · L język VTS',win:'Cztery punkty po zmroku, ostatni w porcie.',lose:'Pięć powrotów do punktu kontrolnego.'}];
const achievementsList=[
  ['first-voyage','Pierwszy rejs','Ukończ misję 01.'],['first-target','Pierwszy zaliczony cel','Zalicz pierwszy cel ćwiczebny.'],
  ['rescuer','Ratownik Bałtyku','Ukończ misję MAYDAY.'],['helmsman','Mistrz manewrowania','Rozmieść obiekty ze średnią dokładnością lepszą niż 25 m albo zdobądź 3 gwiazdki w misji 01.'],
  ['storm','Kapitan sztormu','Ukończ misję Sztorm.'],['smoke','Zasłona','Ukończ misję Zasłona dymna.'],
  ['three','Trzy gwiazdki','Zdobądź 3 gwiazdki w dowolnej misji.'],['all','Wszystkie ćwiczenia ukończone','Ukończ misje 01–09.']];
const unlocked=(p,c)=>c===1||c>=10||!!p.missions[c-1]?.done;
const pad2=n=>String(n).padStart(2,'0');

// ---------- Audio buses and procedural music ----------
window.buses=null;
const mix=Object.assign({master:.9,music:.6,engines:.8,sea:.8,radio:.8,equip:.8,ui:.7,musicOn:true,musicInGame:true},store.get('audio',{}));
function ensureAudio(){
  try{if(!audio&&window.AudioContext)audio=new AudioContext();audio?.resume()}catch{}
  if(!audio||window.buses)return;
  const master=audio.createGain();master.connect(audio.destination);
  window.buses={master};
  for(const k of ['music','engines','sea','radio','equip','ui']){const g=audio.createGain();g.connect(master);buses[k]=g}
  applyMix();
}
function applyMix(){
  if(!window.buses)return;
  buses.master.gain.value=mix.master;
  for(const k of ['engines','sea','radio','equip','ui'])buses[k].gain.value=mix[k];
  buses.music.gain.value=mix.musicOn&&(!active||attract||mix.musicInGame)?mix.music*(active&&!attract?.45:1):0;
}
// Original generative music: a slow D-dorian progression with pad, bass and a bell line.
const music={next:0,bar:0,seed:20261224,timer:null};
function musicRand(){music.seed=lcg(music.seed);return music.seed/2147483647}
function note(f,t,len,type,vol,cut){
  const o=audio.createOscillator(),g=audio.createGain(),fl=audio.createBiquadFilter();
  o.type=type;o.frequency.value=f;fl.type='lowpass';fl.frequency.value=cut;
  g.gain.setValueAtTime(0,t);g.gain.linearRampToValueAtTime(vol,t+Math.min(.6,len*.2));g.gain.setTargetAtTime(0,t+len*.7,len*.15);
  o.connect(fl);fl.connect(g);g.connect(buses.music);o.start(t);o.stop(t+len*1.3);
}
function musicTick(){
  if(!audio||!window.buses||audio.state!=='running')return;
  const beat=60/62,bar=4*beat;
  if(music.next<audio.currentTime)music.next=audio.currentTime+.1;
  while(music.next<audio.currentTime+2*bar){
    const t=music.next,chords=[[50,57,62,65],[46,53,58,62],[53,60,65,69],[48,55,60,64]],c=chords[music.bar%4];
    const hz=m=>440*Math.pow(2,(m-69)/12);
    for(const m of c.slice(1))for(const d of [-4,4])note(hz(m)*Math.pow(2,d/1200),t,bar,'sawtooth',.018,700);
    note(hz(c[0]-12),t,bar,'triangle',.06,400);
    const scale=[62,64,65,67,69,72,74,76];
    for(let i=0;i<4;i++)if(musicRand()<.55){const m=scale[Math.floor(musicRand()*scale.length)];note(hz(m+12),t+i*beat,beat*1.6,'sine',.035,3000);note(hz(m+24),t+i*beat,beat*.8,'sine',.008,4000)}
    music.next+=bar;music.bar++;
  }
}
function startMusic(){ensureAudio();if(!music.timer)music.timer=setInterval(musicTick,500);applyMix()}

// ---------- Styles and DOM ----------
const css=document.createElement('style');
css.textContent=`
:root{--navy:#061a2b;--deep:#020c16;--brass:#e3b04b;--foam:#eaf5f7;--sea:#2b8fa5}
#title{position:fixed;inset:0;z-index:20;display:grid;grid-template-columns:min(calc(50vh + 180px),100%) 1fr;background:linear-gradient(90deg,#020c16f2 0%,#020c16cc 38%,#020c1610 75%);color:var(--foam);font-family:"Segoe UI",Arial,sans-serif}
#title nav{padding:3vh 2.8vw;display:grid;grid-template-columns:repeat(2,minmax(0,1fr));grid-auto-rows:max-content;align-content:start;gap:7px;overflow:auto}
#title nav>*{grid-column:1/-1}
#title nav button[id]{font-size:clamp(14px,2vh,17px);padding:clamp(6px,1.3vh,12px) 12px;min-height:36px}
#title nav button.pairButton{grid-column:auto}
#title nav .logo{margin-bottom:0;width:min(380px,40vh);height:auto;aspect-ratio:600/230}
#title nav .who{margin-top:8px}
#title #tPostcard{background:#105261;border-color:#76cfca88}
#title nav .profileTag{margin:0 0 7px}
@media(max-width:600px){#title{grid-template-columns:100%!important}#title nav{padding:16px 20px}}

#title .logo{width:380px;max-width:100%;flex:none;margin-bottom:2vh;filter:drop-shadow(0 4px 18px #0008)}
#title nav button,.tsw button{font:600 17px "Segoe UI",Arial,sans-serif;text-align:left;padding:11px 16px;border-radius:10px;border:1px solid #ffffff1f;background:#0b2a3ccc;color:var(--foam);cursor:pointer;transition:.15s}
#title nav button:hover,#title nav button:focus,.tsw button:hover,.tsw button:focus{background:#13405a;border-color:var(--brass);outline:none;transform:translateX(3px)}
#title nav button.main{background:linear-gradient(90deg,#b07a22,#e3b04b);color:#1b1202;border:0}
#title nav button:disabled{opacity:.4;transform:none}
#title .who{margin-top:auto;font-size:12px;opacity:.7;line-height:1.5}
#title .profileTag{font-size:13px;color:var(--brass);margin:-4px 0 6px}
.tsw{position:fixed;inset:0;z-index:30;display:grid;place-items:center;background:#020c16d8;color:var(--foam);font-family:"Segoe UI",Arial,sans-serif;padding:12px}
.tsw>div{width:min(860px,100%);max-height:calc(100dvh - 24px);overflow:auto;background:linear-gradient(160deg,#0a2638,#061a2b);border:1px solid #e3b04b55;border-radius:16px;padding:24px 28px;box-shadow:0 20px 60px #000a}
.tsw h2{margin:0 0 6px;font-size:30px;letter-spacing:.5px}.tsw .kicker{color:var(--brass);font:700 12px/1 "Segoe UI";letter-spacing:2px;text-transform:uppercase;margin-bottom:8px}
.tsw p{line-height:1.55;font-size:15px}.tsw .row{display:flex;gap:10px;flex-wrap:wrap;margin-top:16px}
.tsw .grid{display:grid;grid-template-columns:repeat(auto-fill,minmax(150px,1fr));gap:10px}
.tsw .card{padding:12px;border-radius:12px;background:#0b2a3c;border:1px solid #ffffff18;text-align:left;font:600 15px "Segoe UI"}
.tsw .card small{display:block;font-weight:400;opacity:.75;margin-top:4px}.tsw .card.lock{opacity:.4}
.tsw table{width:100%;border-collapse:collapse;font-size:14px}.tsw td,.tsw th{padding:6px 8px;border-bottom:1px solid #ffffff14;text-align:left}
.tsw label{display:flex;justify-content:space-between;align-items:center;gap:12px;margin:8px 0;font-size:14px}.tsw input[type=range]{flex:1;max-width:300px}
.tsw select,.tsw input[type=text]{font:600 14px "Segoe UI";color:var(--foam);background:#102a37;border:1px solid #477282;border-radius:8px;height:36px;padding:0 8px}
.stars{color:var(--brass);letter-spacing:2px}
#camp{position:absolute;right:16px;bottom:16px;z-index:3;max-width:min(430px,calc(100% - 32px));background:#061a24e6;border:1px solid #e3b04b44;border-radius:10px;padding:10px 12px;font:600 12px/1.5 ui-monospace,Consolas,monospace;color:#e6f2f5;display:grid;gap:4px}
#camp .bar{height:6px;background:#ffffff1a;border-radius:3px;overflow:hidden}#camp .bar i{display:block;height:100%;background:var(--brass)}
#camp .opts{display:grid;gap:4px}#camp .opts button{text-align:left;padding:6px 8px;font:600 12px ui-monospace,Consolas;background:#0b2a3c;color:#fff;border:1px solid #ffffff30;border-radius:6px}
#alert{position:absolute;left:50%;top:22%;transform:translateX(-50%);z-index:4;text-align:center;font:800 34px/1.2 "Segoe UI",Arial;color:#ffd166;text-shadow:0 2px 12px #000;letter-spacing:2px;pointer-events:none;white-space:pre}
#alert.red{color:#ff6b5b}#alert small{display:block;font-size:18px;color:#fff;letter-spacing:1px}
body.attract #glass,body.attract #top,body.attract #controls,body.attract #guide,body.attract #nav,body.attract #ops,body.attract #scene .row,body.attract #credit,body.attract #camp,body.attract #sky{display:none!important}
body.attract #game{position:fixed;inset:0}body.attract #scene{position:fixed;inset:0;height:100dvh}
`;
document.head.appendChild(css);
const logoSvg=`<svg class="logo" viewBox="0 0 600 230" role="img" aria-label="Trałowiec: Świnoujście, Nowa Generacja">
<defs><linearGradient id="lg" x1="0" x2="0" y1="0" y2="1"><stop offset="0" stop-color="#f6d27a"/><stop offset="1" stop-color="#c58b2a"/></linearGradient></defs>
<g fill="none" stroke="#e3b04b" stroke-width="3"><circle cx="70" cy="86" r="58" opacity=".9"/><circle cx="70" cy="86" r="48" opacity=".4"/></g>
<path d="M34 98 L48 98 52 88 60 88 62 70 66 70 68 52 72 52 74 70 80 70 82 88 98 88 104 98 106 98 100 112 40 112Z" fill="#eaf5f7"/>
<path d="M22 120 q12 8 24 0 t24 0 t24 0 t24 0" fill="none" stroke="#2bb3cf" stroke-width="4" stroke-linecap="round"/>
<text x="148" y="92" font-family="Segoe UI,Arial" font-weight="800" font-size="62" fill="url(#lg)" letter-spacing="2">TRAŁOWIEC:</text>
<text x="150" y="140" font-family="Segoe UI,Arial" font-weight="300" font-size="40" fill="#eaf5f7" letter-spacing="9">ŚWINOUJŚCIE</text>
<text x="151" y="176" font-family="Segoe UI,Arial" font-weight="600" font-size="17" fill="#e3b04b" letter-spacing="5">NOWA GENERACJA</text>
</svg>`;
function panel(id,html){
  let p=el(id);
  if(!p){p=document.createElement('div');p.id=id;p.className='tsw';document.body.appendChild(p)}
  p.innerHTML='<div role="dialog" aria-modal="true">'+html+'</div>';p.hidden=false;
  p.querySelector('button')?.focus();
  return p;
}
function closePanel(id){if(el(id))el(id).hidden=true}
const title=document.createElement('section');title.id='title';title.hidden=true;document.body.appendChild(title);
const camp=document.createElement('div');camp.id='camp';camp.hidden=true;
const alertBox=document.createElement('div');alertBox.id='alert';alertBox.hidden=true;
el('scene').append(camp,alertBox);

// ---------- Title screen with a live scene behind it ----------
let attract=false;
function showTitle(){
  const p=profile();
  closeAllPanels();
  title.innerHTML=`<nav>${logoSvg}
  <div class="profileTag">Profil: ${escapeHtml(p.name)} · ${p.score} pkt</div>
  <button id="tPostcard">Pocztówka ze Świnoujścia</button>
  <button id="tNight">Powrót do Świnoujścia · noc</button>
  <button class="main" id="tNew">Nowa gra</button>
  <button class="pairButton" id="tCont">Kontynuuj</button>
  <button class="pairButton" id="tLoad">Wczytaj grę</button>
  <button class="pairButton" id="tMissions">Wybór misji</button>
  <button class="pairButton" id="tFree">Swobodny rejs</button>
  <button class="pairButton" id="tStorm">Rejs w trudnych warunkach</button>
  <button class="pairButton" id="tTour">Zwiedzanie okrętu</button>
  <button class="pairButton" id="tEmergent">Tryb emergentny</button>
  <button class="pairButton" id="tProfile">Profil gracza</button>
  <button class="pairButton" id="tSettings">Ustawienia</button>
  <button class="pairButton" id="tControls">Sterowanie</button>
  <button class="pairButton" id="tAbout">O grze</button>
  <button class="pairButton" id="tClassic">Cumowanie (tryb klasyczny)</button>
  <button class="pairButton" id="tQuit">Wyjście</button>
  <div class="who">Autor: Szymon Kowalczyk · HAURATRONS<br>Fikcyjna modernizacja · wersja ${VERSION}<br>© OpenStreetMap contributors · ODbL 1.0</div></nav><div></div>`;
  title.hidden=false;
  el('tCont').disabled=!readSafe('save.'+players.current+'.auto')&&!anySave();
  el('tNew').onclick=()=>{const next=[1,2,3,4,5,6,7,8,9].find(c=>!profile().missions[c]?.done)||1;briefing(next)};
  el('tPostcard').onclick=()=>briefing(Postcard);
  el('tNight').onclick=()=>briefing(NightReturn);
  el('tCont').onclick=continueGame;
  el('tLoad').onclick=()=>loadPanel(false);
  el('tMissions').onclick=missionSelect;
  el('tFree').onclick=()=>briefing(10);
  el('tStorm').onclick=()=>launchMode('storm');
  el('tTour').onclick=()=>launchMode('tour');
  el('tEmergent').onclick=()=>launchMode('emergent');
  el('tProfile').onclick=profilePanel;
  el('tSettings').onclick=()=>settingsPanel(false);
  el('tControls').onclick=()=>{showKeys();keyTable();profileList()};
  el('tAbout').onclick=aboutPanel;
  el('tClassic').onclick=()=>{leaveAttract();menu()};
  el('tQuit').onclick=quitGame;
  el('tNew').focus();
  startAttract();
  startMusic();
}
function anySave(){return [1,2,3].some(i=>readSafe('save.'+players.current+'.'+i))}
function startAttract(){
  attract=true;document.body.classList.add('attract');
  start(false,0,{campaign:10,level:3,count:0,random:0,seed:0});
  setClock(sim,1265);syncSky();
  sim.x=-178;sim.y=-1000;sim.yaw=149*Rad;pan=0;
  order(sim,0,0);
  el('home').hidden=true;
}
function leaveAttract(){attract=false;document.body.classList.remove('attract');title.hidden=true;applyMix()}
function attractStep(){
  if(!attract)return;
  sim.helm=.18;
  if(sim.portCmd<.4)order(sim,1,1);
  pan=(pan+.0006)%(2*Math.PI);
  if(edgeDistance(sim,coast)<1500||play.depth<8){sim.x=-178;sim.y=-1000;sim.yaw=149*Rad;pan=0}
}
function escapeHtml(t){return String(t).replace(/[&<>"]/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;'}[c]))}
function closeAllPanels(){for(const p of document.querySelectorAll('.tsw'))p.hidden=true}

// ---------- Briefing, mission select, profile, settings, about ----------
function stars(n){return '★'.repeat(n)+'☆'.repeat(3-n)}
function missionSelect(){
  const p=profile();
  const cards=missions.map((m,c)=>!m?'':`<button class="card ${unlocked(p,c)?'':'lock'}" data-c="${c}" ${unlocked(p,c)?'':'disabled'}>${pad2(c)} · ${m.title}<small><span class="stars">${stars(p.missions[c]?.stars||0)}</span> ${p.missions[c]?.best?p.missions[c].best+' pkt':unlocked(p,c)?'nowa':'zablokowana'}</small></button>`).join('');
  const box=panel('selectPanel',`<div class="kicker">Kampania · fikcyjne ćwiczenia</div><h2>Wybór misji</h2><div class="grid">${cards}</div><div class="row"><button id="selBack">Wróć</button></div>`);
  for(const b of box.querySelectorAll('[data-c]'))b.onclick=()=>briefing(+b.dataset.c);
  el('selBack').onclick=()=>closePanel('selectPanel');
}
function briefing(c){
  closeAllPanels();
  const m=missions[c],p=profile(),best=p.missions[c];
  panel('briefPanel',`<div class="kicker">${c===Postcard?'Turystyka':c===NightReturn?'Nocny rejs':'Odprawa · misja '+pad2(c)}</div><h2>${m.title}</h2>
  <p>${m.goal}</p><table>
  <tr><th>Warunki początkowe</th><td>${m.start}</td></tr>
  <tr><th>${c===Postcard?'Trasa':'Sukces'}</th><td>${m.win}</td></tr><tr><th>${c===Postcard?'Brzeg':'Niepowodzenie'}</th><td>${m.lose}</td></tr>
  <tr><th>Sterowanie</th><td>${m.keys}</td></tr>
  ${c===Postcard?'':'<tr><th>Punkty kontrolne</th><td>Co 20 s bezpiecznej żeglugi. Granica mapy i mielizny dają 10 s na reakcję.</td></tr>'}
  ${best?`<tr><th>Najlepszy wynik</th><td><span class="stars">${stars(best.stars)}</span> ${best.best} pkt</td></tr>`:''}
  </table><p class="small" style="opacity:.7">Wszystkie zasady ćwiczeń są fikcyjne i służą wyłącznie grze.</p>
  <div class="row"><button id="bGo" style="background:#e3b04b;color:#1b1202">Rozpocznij &nbsp;→</button><button id="bBack">Wróć</button></div>`);
  el('bGo').onclick=()=>launchCampaign(c);
  el('bBack').onclick=()=>{closePanel('briefPanel');if(!active||attract)showTitle()};
}
let runId='',sessionMark=0;
function launchCampaign(c,saved=null,mode=null){
  closeAllPanels();leaveAttract();
  const level=c===10?menuWeather():c===Postcard?(menuWeather()||2):3,count=c===10?+el('menuTargets').value:0;
  const cfg=saved?saved.launch:mode||{campaign:c,level,count,random:c===10&&el('menuRandom').checked?1:0,seed:c===10?+el('menuSeed').value:0};
  lastAuto=c===Postcard?performance.now():0; start(false,0,cfg);
  runId=saved?saved.runId:Date.now().toString(36)+Math.random().toString(36).slice(2,7);
  if(saved){
    Object.assign(sim,saved.sim);
    if(saved.bridge){bridge=newBridge();for(const k in saved.bridge)bridge[k]=Array.isArray(saved.bridge[k])?Float64Array.from(saved.bridge[k]):saved.bridge[k];route=saved.route||[]}
    for(const [dst,src] of [[world,saved.world],[play,saved.play]])for(const k in src)dst[k]=Array.isArray(src[k])?Float64Array.from(src[k]):src[k];
    if(saved.mind){for(const [dst,src] of [[mind,saved.mind],[life,saved.life]])for(const k in src)dst[k]=Array.isArray(src[k])?Float64Array.from(src[k]):src[k];mindSeen=mind.busCount}
    deck=null;if(saved.deck){deck=newWalk();for(const k in saved.deck)deck[k]=Array.isArray(saved.deck[k])?Float64Array.from(saved.deck[k]):saved.deck[k]}
    checkpoint=cloneRun();syncSky();draw();
  }
  camp.hidden=false;sessionMark=performance.now();
  ensureAudio();applyMix();instruments();
}

function profilePanel(){
  const p=profile();
  const rows=missions.map((m,c)=>!m?'':`<tr><td>${pad2(c)} ${m.title}</td><td class="stars">${stars(p.missions[c]?.stars||0)}</td><td>${p.missions[c]?.best||'–'}</td><td>${p.missions[c]?.bestTime?formatClock(p.missions[c].bestTime):'–'}</td><td>${p.missions[c]?.plays||0}</td></tr>`).join('');
  const ach=achievementsList.map(([k,n,d])=>`<div class="card ${p.achievements.includes(k)?'':'lock'}">${p.achievements.includes(k)?'🏅':'○'} ${n}<small>${d}</small></div>`).join('');
  const others=players.list.map(x=>`<option value="${x.id}" ${x.id===players.current?'selected':''}>${escapeHtml(x.name)}</option>`).join('');
  const done=Object.values(p.missions).filter(x=>x.done).length;
  panel('profilePanel',`<div class="kicker">Profil gracza</div><h2>${escapeHtml(p.name)}</h2>
  <p>Czas gry ${Math.floor(p.playSeconds/3600)} h ${Math.floor(p.playSeconds%3600/60)} min · ukończone misje ${done} · zaliczone cele ${p.targets} · punkty ${p.score}</p>
  <table><tr><th>Misja</th><th>Ocena</th><th>Najlepszy</th><th>Czas</th><th>Podejścia</th></tr>${rows}</table>
  <h3>Osiągnięcia</h3><div class="grid">${ach}</div>
  <h3>Profile</h3><div class="row"><select id="pSel">${others}</select><button id="pUse">Wybierz</button><input type="text" id="pName" maxlength="20" placeholder="Pseudonim"><button id="pNew">Nowy profil</button><button id="pDel">Usuń wybrany</button></div>
  <div class="row"><button id="pBack">Wróć</button></div>`);
  el('pUse').onclick=()=>{switchProfile(el('pSel').value);profilePanel();refreshTitle()};
  el('pNew').onclick=()=>{const n=el('pName').value.trim();if(!n)return;createProfile(n);profilePanel();refreshTitle()};
  el('pDel').onclick=()=>{const id=el('pSel').value;if(players.list.length<2)return;if(!confirm('Usunąć profil i jego zapisy?'))return;deleteProfile(id);profilePanel();refreshTitle()};
  el('pBack').onclick=()=>closePanel('profilePanel');
}
function refreshTitle(){if(!title.hidden){const t=title.querySelector('.profileTag'),p=profile();if(t)t.textContent='Profil: '+p.name+' · '+p.score+' pkt'}}

const presetNames={auto:'Automatyczny',low:'Niski',medium:'Średni',high:'Wysoki',ultra:'Ultra',custom:'Własny'};
function settingsPanel(inGame){
  const custom=Object.assign({},presets.high,settings.custom||{});
  const vol=(k,n)=>`<label>${n} <input type="range" min="0" max="1" step=".05" value="${mix[k]}" data-vol="${k}"></label>`;
  panel('settingsPanel',`<div class="kicker">Ustawienia</div><h2>Grafika i dźwięk</h2>
  <label>Preset grafiki <select id="sPreset">${Object.entries(presetNames).map(([k,n])=>`<option value="${k}" ${settings.preset===k||(!settings.preset&&settings.quality===k)?'selected':''}>${n}</option>`).join('')}</select></label>
  <p class="small" id="sBench">${settings.bench?`Ostatni test: ${settings.bench.ms.toFixed(1)} ms na klatkę, wybrano „${presetNames[settings.bench.pick]}”.`:'Test sprzętu jeszcze się nie odbył.'}</p>
  <div id="sCustom" ${settings.preset==='custom'?'':'hidden'}>
  <label>Rozdzielczość renderowania <input type="range" min=".6" max="2" step=".05" value="${custom.ratio}" data-c="ratio"></label>
  <label>Siatka fal <input type="range" min="24" max="112" step="8" value="${custom.grid}" data-c="grid"></label>
  <label>Zasięg rysowania (m) <input type="range" min="2000" max="7000" step="200" value="${custom.far}" data-c="far"></label>
  <label>Dym (cząstki) <input type="range" min="16" max="128" step="8" value="${custom.smoke}" data-c="smoke"></label>
  <label>Bryzgi <input type="range" min="0" max="30" step="2" value="${custom.spray}" data-c="spray"></label>
  <label>Deszcz <input type="range" min="0" max="300" step="10" value="${custom.rain}" data-c="rain"></label></div>
  <label>Czułość myszy (mostek, spacer) <input type="range" min=".25" max="3" step=".05" value="${settings.mouse??1}" id="sMouse"></label>
  <label>Pole widzenia na mostku i w spacerze (0 = automatycznie) <input type="range" min="0" max="100" step="5" value="${settings.fov??0}" id="sFov"> <span id="sFovVal">${settings.fov?settings.fov+'°':'auto'}</span></label>
  <label>Ruch kamery zewnętrznej <select id="sMotion"><option value="0.25">Stabilizowana</option><option value="0.5">Umiarkowana</option><option value="1">Pełna</option></select></label>
  <h3>Dźwięk</h3>${vol('master','Głośność główna')}${vol('music','Muzyka')}${vol('engines','Silniki')}${vol('sea','Morze i pogoda')}${vol('radio','Radio')}${vol('equip','Efekty wyposażenia')}${vol('ui','Interfejs')}
  <label><span><input type="checkbox" id="sMusic" ${mix.musicOn?'checked':''}> Muzyka włączona</span><span><input type="checkbox" id="sMusicGame" ${mix.musicInGame?'checked':''}> Muzyka podczas rejsu</span></label>
  <div class="row"><button id="sBenchRun">Uruchom test sprzętu</button><button id="sBack">Wróć</button></div>`);
  el('sMotion').value=String(steady());
  el('sPreset').onchange=e=>{setPreset(e.target.value);el('sCustom').hidden=e.target.value!=='custom'};
  for(const r of document.querySelectorAll('[data-c]'))r.oninput=()=>{settings.custom=Object.assign({},presets.high,settings.custom||{},{[r.dataset.c]:+r.value});presets.custom=settings.custom;save();draw()};
  for(const r of document.querySelectorAll('[data-vol]'))r.oninput=()=>{mix[r.dataset.vol]=+r.value;store.set('audio',mix);ensureAudio();applyMix()};
  el('sMusic').onchange=e=>{mix.musicOn=e.target.checked;store.set('audio',mix);applyMix()};
  el('sMusicGame').onchange=e=>{mix.musicInGame=e.target.checked;store.set('audio',mix);applyMix()};
  el('sMotion').onchange=e=>{settings.motion=+e.target.value;save()};
  el('sMouse').oninput=e=>{settings.mouse=+e.target.value;save()};
  el('sFov').oninput=e=>{settings.fov=+e.target.value;put('sFovVal',settings.fov?settings.fov+'°':'auto');save();if(active)draw()};
  el('sBenchRun').onclick=()=>benchmark(true);
  el('sBack').onclick=()=>{closePanel('settingsPanel');if(inGame)pausePanel()};
}
function setPreset(name){
  settings.preset=name;
  if(name==='custom'){presets.custom=Object.assign({},presets.high,settings.custom||{});settings.quality='custom'}
  else if(name==='auto')settings.quality=settings.bench?.pick||'high';
  else settings.quality=name;
  save();if(active)draw();
}
// Short real-scene benchmark: draws the live scene and picks the highest preset that keeps
// the measured frame time inside budget. The browser cannot read the GPU directly.
function benchmark(show){
  if(!draw3d||!active||photo)return null;
  const keep=settings.quality;settings.quality='high';
  draw();
  const t0=performance.now();for(let i=0;i<4;i++)draw();
  const ms=(performance.now()-t0)/4;
  const pick=ms<6?'ultra':ms<12?'high':ms<22?'medium':'low';
  settings.bench={ms,pick,at:Date.now()};
  settings.quality=keep;
  if(!settings.preset||settings.preset==='auto'){settings.preset='auto';settings.quality=pick}
  save();
  if(show&&el('sBench'))put('sBench',`Test: ${ms.toFixed(1)} ms na klatkę, wybrano „${presetNames[pick]}”.`);
  return settings.bench;
}
function aboutPanel(){
  panel('aboutPanel',`${logoSvg}<div class="kicker">O grze · wersja ${VERSION}</div><h2>Trałowiec: Świnoujście</h2>
  <p>${escapeHtml(credits.titleen)}</p><p>Rejsy, fotografia i fikcyjne ćwiczenia na artystycznej mapie wybrzeża. Fikcyjna modernizacja okrętu. Mapa służy wyłącznie do gry.</p>
  <p>${escapeHtml(DISCLAIMER)}</p>
  <table><tr><th>Autor</th><td>Szymon Kowalczyk</td></tr><tr><th>Wydawca</th><td>HAURATRONS</td></tr>
  <tr><th>HAURATRONS</th><td>${credits.website.startsWith('https://')?'<a target="_blank" rel="noopener" href="'+escapeHtml(credits.website)+'">'+escapeHtml(credits.website)+'</a>':'Do uzupełnienia'}</td></tr>
  <tr><th>Kontakt autora</th><td>${escapeHtml(credits.contact||'Do uzupełnienia')}</td></tr>
  <tr><th>Podziękowania</th><td>Twórcom OpenStreetMap i osobom testującym rejsy. Inspiracje turystyczne · Visit Świnoujście.</td></tr>
  <tr><th>Mapa</th><td>© OpenStreetMap contributors, ODbL 1.0 · OpenFreeMap © OpenMapTiles</td></tr>
  <tr><th>Muzyka i dźwięk</th><td>Generowane proceduralnie w grze, bez nagrań.</td></tr>
  <tr><th>Grafika</th><td>Własny model okrętu i proceduralna sceneria (Docs/Model.md).</td></tr>
  <tr><th>Źródła i licencje</th><td><a href="https://github.com/proextremeflow/my-207-type/blob/codex/next-generation/Docs/SOURCES.md" target="_blank" rel="noopener">Źródła w repozytorium</a></td></tr></table>
  <p class="small">Mechaniki trałowania, rozmieszczania obiektów, ewakuacji i zasłony dymnej są umowne i fikcyjne. Gra nie odwzorowuje rzeczywistego wyposażenia, procedur ani parametrów.</p>
  <div class="row"><button id="aBack">Wróć</button></div>`);
  el('aBack').onclick=()=>closePanel('aboutPanel');
}
function quitGame(){
  if(window.chrome?.webview){window.chrome.webview.postMessage('quit');return}
  window.close();
  panel('quitPanel',`<h2>Do zobaczenia na morzu</h2><p>Możesz zamknąć to okno.</p><div class="row"><button id="qBack">Wróć</button></div>`);
  el('qBack').onclick=()=>closePanel('quitPanel');
}

// Playable-release modes on top of the free voyage (campaign 10): storm, ship tour, emergent.
// The Singularity engine (faults with causes and symptoms) runs only in the emergent mode.
function launchMode(kind,saved=null){
  const cfg=saved?saved.launch:{campaign:10,level:kind==='storm'?6:kind==='tour'?1:3,count:0,random:0,seed:0,mode:kind,
    emergent:kind==='emergent'?1:0,mindSeed:1+Math.floor(Math.random()*2147483645)};
  launchCampaign(10,saved,cfg);
  if(saved)return;
  // Open water east of the entrance, heading north; the patrol step below keeps her off the coast.
  sim.x=3900;sim.y=-3400;sim.yaw=0;sim.u=2;
  // Under way on autopilot, so the ship keeps sailing while the player walks or watches.
  telegraph(sim,0,kind==='storm'?3:2);telegraph(sim,1,kind==='storm'?3:2);setCourseTo(bridge,sim.yaw);bridge.autopilot=1;
  if(kind==='tour'){deck=startWalk();setView(1);walkSay('Zwiedzanie: W/S krok, A/D obrót, mysz rozglądanie, E drzwi i panele.',8)}
  else{setView(4);if(kind==='emergent')walkSay('Tryb emergentny: usterki mają przyczyny i objawy. Szukaj ich w siłowni i pomieszczeniu technicznym (7 — spacer, F8 — diagnostyka).',10)}
  updateDeck();instruments();draw();
}

// Long walks and emergent play: while the autopilot steers, turn away from land or the map edge
// seen 700 m ahead (the player can always take over). Game helper, not a navigation procedure.
let patrolTurn=-1e9;
function patrolStep(){
  if(!bridge.autopilot||sim.time-patrolTurn<90)return;
  const a=sim.yaw,x=sim.x+700*Math.cos(a),y=sim.y+700*Math.sin(a);
  if(edgeDistance(sim,coast)<1500||!wet(coast,x,y)||!wet(coast,(sim.x+x)/2,(sim.y+y)/2)){patrolTurn=sim.time;setCourseTo(bridge,wrapPi(bridge.setCourse+150*Rad))}
}

// ---------- Saves ----------
function snapshotSave(){
  const arr=o=>{const r={};for(const k in o)r[k]=o[k] instanceof Float64Array?Array.from(o[k]):o[k];return r};
  return {v:1,saved:Date.now(),profile:players.current,launch:{...launch},runId,sim:{...sim},world:arr(world),play:arr(play),bridge:arr(bridge),route,mind:arr(mind),life:arr(life),deck:deck?arr(deck):null,
    title:missions[launch.campaign]?.title||'Rejs'};
}
function saveGame(slot){
  if(!active||attract||!launch.campaign)return false;
  return writeSafe('save.'+players.current+'.'+slot,snapshotSave());
}
function loadPanel(inGame){
  const slot=s=>{const d=readSafe('save.'+players.current+'.'+s);return d?`${pad2(d.launch.campaign)} ${d.title} · ${formatClock(d.sim.time)} · ${new Date(d.saved).toLocaleString('pl-PL')}`:'pusty'};
  const box=panel('loadPanel',`<div class="kicker">${inGame?'Zapis i wczytanie':'Wczytaj grę'}</div><h2>Zapisy profilu ${escapeHtml(profile().name)}</h2>
  <table>${['auto',1,2,3].map(s=>`<tr><td>${s==='auto'?'Automatyczny':'Slot '+s}</td><td>${slot(s)}</td><td>${inGame&&s!=='auto'?`<button data-save="${s}">Zapisz</button>`:''} <button data-load="${s}">Wczytaj</button></td></tr>`).join('')}</table>
  <p class="small" id="lMsg"></p><div class="row"><button id="lBack">Wróć</button></div>`);
  for(const b of box.querySelectorAll('[data-save]'))b.onclick=()=>{put('lMsg',saveGame(b.dataset.save)?'Zapisano.':'Nie udało się zapisać.');loadPanel(inGame)};
  for(const b of box.querySelectorAll('[data-load]'))b.onclick=()=>{const d=readSafe('save.'+players.current+'.'+b.dataset.load);if(!d){put('lMsg','Ten slot jest pusty lub uszkodzony.');return}launchCampaign(d.launch.campaign,d)};
  el('lBack').onclick=()=>{closePanel('loadPanel');if(inGame)pausePanel()};
}
function continueGame(){
  const d=readSafe('save.'+players.current+'.auto')||[1,2,3].map(i=>readSafe('save.'+players.current+'.'+i)).filter(Boolean).sort((a,b)=>b.saved-a.saved)[0];
  if(d)launchCampaign(d.launch.campaign,d);
}

// ---------- Pause menu ----------
function pausePanel(){
  if(!active||attract)return;
  if(!paused){paused=true;controlsOff();cancelAnimationFrame(frameId);hush();tickPlayTime()}
  el('overlay').hidden=true;
  panel('pausePanel',`<div class="kicker">Pauza · ${launch.campaign?'misja '+pad2(launch.campaign)+' '+missions[launch.campaign].title:'tryb klasyczny'}</div><h2>Pauza</h2>
  <div class="row" style="flex-direction:column;align-items:stretch">
  <button id="uResume">Wznów</button><button id="uSave" ${launch.campaign?'':'disabled'}>Zapisz grę</button><button id="uLoad">Wczytaj grę</button>
  <button id="uRestart">Restart misji</button><button id="uSettings">Ustawienia</button><button id="uControls">Sterowanie</button>
  <button id="uMenu">Powrót do menu głównego</button><button id="uQuit">Wyjście z gry</button></div>`);
  el('uResume').onclick=resumeGame;
  el('uSave').onclick=()=>loadPanel(true);el('uLoad').onclick=()=>loadPanel(true);
  el('uRestart').onclick=()=>{closeAllPanels();paused=false;if(launch.campaign)launchCampaign(launch.campaign);else restart()};
  el('uSettings').onclick=()=>settingsPanel(true);
  el('uControls').onclick=()=>{showKeys();keyTable();profileList()};
  el('uMenu').onclick=()=>{closeAllPanels();paused=false;camp.hidden=true;showTitle()};
  el('uQuit').onclick=quitGame;
}
function resumeGame(){
  closeAllPanels();
  if(!paused)return;
  paused=false;last=performance.now();sessionMark=performance.now();frameId=requestAnimationFrame(advance);
}
window.addEventListener('keydown',e=>{
  if(e.code!=='Escape'||testMode)return;
  if(!el('keysPanel').hidden||!el('padPanel').hidden)return;
  e.stopImmediatePropagation();e.preventDefault();
  if(attract||!active){const open=[...document.querySelectorAll('.tsw')].find(p=>!p.hidden);if(open){open.hidden=true;return}return}
  const open=[...document.querySelectorAll('.tsw')].find(p=>!p.hidden);
  if(open&&open.id!=='pausePanel'){open.hidden=true;if(paused)pausePanel();return}
  if(paused)resumeGame();else pausePanel();
},true);
// While the title is up the live scene ignores the keyboard.
window.addEventListener('keydown',e=>{if(attract&&!title.hidden&&e.code!=='Tab')e.stopImmediatePropagation()},true);
window.addEventListener('pointerdown',()=>{if(!testMode)startMusic()},{once:true});

// ---------- Campaign step, checkpoints, HUD ----------
let lastAuto=0,restoreMsg=-1e9;
function cloneRun(){const c=o=>{const r={};for(const k in o)r[k]=o[k] instanceof Float64Array?Float64Array.from(o[k]):o[k];return r};return {sim:{...sim},world:c(world),play:c(play)}}
function campaignStep(){
  if(attract){attractStep();playTick(play,sim,coast);return}
  if(launch.mode)patrolStep();
  playTick(play,sim,coast);
  if(sim.coastalMode===1){
    if(performance.now()-lastAuto>60000){lastAuto=performance.now();saveGame('auto')}
    return;
  }
  if(play.checkpointDue>0){
    play.checkpointDue=0;checkpoint=cloneRun();
    if(performance.now()-lastAuto>60000&&launch.campaign!==10||!lastAuto){lastAuto=performance.now();writeSafe('save.'+players.current+'.auto',snapshotSave())}
  }
  if(play.restore>0&&checkpoint){
    const restores=play.restores;
    Object.assign(sim,checkpoint.sim);
    for(const k in checkpoint.world)world[k]=checkpoint.world[k] instanceof Float64Array?Float64Array.from(checkpoint.world[k]):checkpoint.world[k];
    for(const k in checkpoint.play)play[k]=checkpoint.play[k] instanceof Float64Array?Float64Array.from(checkpoint.play[k]):checkpoint.play[k];
    play.restores=restores;play.restore=0;restoreMsg=performance.now();controlsOff();
    if(audio&&window.buses)tone(330,.4,.05,'triangle');
  }
  // Fictional failure rule: five restores end the attempt. The profile keeps everything else.
  if(play.restores>=5&&sim.phase===Sailing)sim.phase=Timeout;
}
function bar(v){return `<div class="bar"><i style="width:${Math.round(100*clampTo(v,0,1))}%"></i></div>`}
function campaignHud(){
  if(!launch.campaign||attract){camp.hidden=true;alertBox.hidden=true;return}
  if(sim.coastalMode){camp.hidden=alertBox.hidden=true;return}
  camp.hidden=false;
  const c=launch.campaign,m=missions[c],s=sim;
  let h=`<b style="color:#e3b04b">MISJA ${pad2(c)} · ${m.title.toUpperCase()}</b>`;
  if(s.gearType>0||s.targets>0){
    const names=['kontaktowy','akustyczny','elektromagnetyczny'];
    h+=`<span>Trał ${names[s.gearType]} · ${gearNames[s.gear]}${s.sweepRange?' · zasięg '+Math.round(s.sweepRange)+' m':''}</span>`;
    if(s.gearType===1)h+=`<span>Moc ${s.power}/3 <small>[ ]</small> · temperatura</span>${bar(s.heat)}`;
    if(s.gearType===2)h+=`<span>Ładunek impulsu <small>]</small>${s.charge>=1?' · GOTOWY':''}</span>${bar(s.charge)}`;
    if(s.targets)h+=`<span>Cele: wykryte ${foundCount(s)}, zaliczone ${clearedCount(s)} z ${s.targets}</span>`;
  }
  if(s.mission===7){
    const k=nearestDrop(play,s),d=k>=0?Math.round(Math.hypot(pointX(s,-19,0)-play.dropX[k],pointY(s,-19,0)-play.dropY[k])):0;
    h+=`<span>Obiekty: pozostało ${Drops-play.placed} z ${Drops}${play.dropAnim>0?' · opuszczanie…':''}</span><span>Najbliższy punkt ${d} m · ${Math.abs(s.u)<=3?'prędkość OK':'ZA SZYBKO (≤ 3 m/s)'} · <b>N</b> opuść</span>`;
  }
  if(s.mission===8){
    const st=['Ćwiczenie w toku. Wypatruj meldunku z pokładu.','ZDARZENIE: marynarz ranny na pokładzie rufowym. Wybierz komunikat:','Wezwanie nadane. Czekaj na potwierdzenie.','Śmigłowiec w drodze. Płyń do zielonej strefy, dziobem pod wiatr.','Podejmowanie. Utrzymaj stabilność ≥ 60.','Ewakuacja zakończona. Meldunek końcowy.'][play.stage];
    h+=`<span>${st}</span>`;
    if(play.stage===1)h+=`<div class="opts"><button data-call="1">1 · Wezwanie pomocy medycznej, jeden ranny, pozycja w meldunku</button><button data-call="2">2 · Meldunek rutynowy o postępie ćwiczenia</button><button data-call="3">3 · Prośba o holowanie do portu</button></div>${play.wrongCalls?'<span style="color:#ff8a7a">Ten komunikat nie wzywa pomocy medycznej.</span>':''}`;
    if(play.stage>=3&&play.stage<=4)h+=`<span>Strefa ${Math.round(Math.hypot(s.x-play.zoneX,s.y-play.zoneY))} m · śmigłowiec ${Math.round(Math.hypot(play.heliX-s.x,play.heliY-s.y))} m</span>`;
    if(play.stage===4)h+=`<span>Stabilność ${Math.round(play.stability)}</span>${bar(play.stability/100)}<span>Podejmowanie ${Math.round(100*play.hoist/HoistNeeded)} %</span>${bar(play.hoist/HoistNeeded)}`;
    if(play.stage===5)h+=`<span style="color:#8ef0c0">„Ranny na pokładzie śmigłowca. Dziękujemy za współpracę, bez odbioru.”</span>`;
  }
  if(s.mission===9||play.smokeOn)h+=`<span>Wytwornica dymu <b>4</b>: ${play.smokeOn?'WŁĄCZONA':'wyłączona'}${s.mission===9?' · pokrycie linii '+Math.round(100*play.coverage)+' % · utrzymane '+Math.round(play.held)+' / 20 s':''}</span>${s.mission===9?bar(play.coverage):''}`;
  if(s.mission===1||s.mission===2||s.mission===5)h+=`<span>Postęp ${Math.round(100*missionProgress(s))} %</span>${bar(missionProgress(s))}`;
  h+=`<span style="opacity:.7">Powroty do punktu kontrolnego ${play.restores}/5 · Esc pauza</span>`;
  camp.innerHTML=h;
  for(const b of camp.querySelectorAll('[data-call]'))b.onclick=()=>{radioCall(play,sim,+b.dataset.call);instruments()};
  let a='';
  if(play.zone>0)a=`OPUSZCZASZ REJON DZIAŁAŃ\nZAWRÓĆ<small>${Math.ceil(play.zoneLeft)} s</small>`;
  else if(play.shoal>0)a=`MIELIZNA\nWYCOFAJ OKRĘT<small>Maszyny wstecz · ${Math.ceil(play.shoalLeft)} s</small>`;
  else if(performance.now()-restoreMsg<3000)a='PRZYWRÓCONO PUNKT KONTROLNY';
  alertBox.hidden=!a;alertBox.className=play.zone>0||play.shoal>0?'red':'';alertBox.innerHTML=a;
}
const baseInstruments=instruments;
instruments=function(){baseInstruments();campaignHud()};

// ---------- Mission end: score, profile, achievements ----------
function tickPlayTime(){
  if(!sessionMark||attract)return;
  const p=profile();p.playSeconds+=Math.round((performance.now()-sessionMark)/1000);sessionMark=performance.now();saveProfile(p);
}
window.campaignFinish=function(){
  const c=launch.campaign,ok=sim.phase===Complete;
  if(attract){startAttract();return}
  missionScore(play,sim,world.contacts);
  tickPlayTime();
  const p=profile(),fresh=[];
  const award=k=>{if(!p.achievements.includes(k)){p.achievements.push(k);fresh.push(k)}};
  if(!p.awarded.includes(runId)){
    p.awarded.push(runId);p.awarded=p.awarded.slice(-300);
    const rec=p.missions[c]||{done:false,best:0,stars:0,bestTime:0,plays:0};
    rec.plays++;
    p.targets+=clearedCount(sim);
    if(ok){
      if(!rec.done||play.score>rec.best){rec.best=play.score;rec.stars=Math.max(rec.stars,play.stars)}
      rec.stars=Math.max(rec.stars,play.stars);
      if(!rec.bestTime||sim.time<rec.bestTime)rec.bestTime=sim.time;
      rec.done=true;
    }
    p.missions[c]=rec;
    p.score=Object.values(p.missions).reduce((a,r)=>a+(r.best||0),0);
    if(ok&&c===1)award('first-voyage');
    if(p.targets>0)award('first-target');
    if(ok&&c===7)award('rescuer');
    if(ok&&c===9)award('storm');
    if(ok&&c===8)award('smoke');
    if(ok&&play.stars>=3)award('three');
    if(ok&&c===6){let e=0;for(let i=0;i<Drops;i++)e+=play.objErr[i];if(e/Drops<25)award('helmsman')}
    if(ok&&c===1&&play.stars>=3)award('helmsman');
    if([1,2,3,4,5,6,7,8,9].every(k=>p.missions[k]?.done))award('all');
    saveProfile(p);
    if(ok)store.del('save.'+players.current+'.auto'),writeSafe('save.'+players.current+'.auto.done',{c,at:Date.now()});
  }
  const names=Object.fromEntries(achievementsList.map(([k,n])=>[k,n]));
  const extra=c===6?`\nŚrednia odległość od punktów  ${Math.round([...play.objErr].reduce((a,b)=>a+b,0)/Drops)} m`:c===7?`\nBłędne komunikaty  ${play.wrongCalls}`:c===8?`\nPokrycie linii  ${Math.round(100*play.coverage)} %`:'';
  const reason=ok?(c===NightReturn?portMessage(sim):'Ćwiczenie zakończone.'):sim.phase===Timeout?'Zbyt wiele powrotów do punktu kontrolnego.':'Ćwiczenie przerwane.';
  panel('resultPanel',`<div class="kicker">Raport · misja ${pad2(c)} ${missions[c].title}</div><h2>${ok?'Misja wykonana':'Misja nieudana'}</h2>
  ${ok?`<p class="stars" style="font-size:34px;margin:0">${stars(play.stars)}</p><p style="font-size:22px;margin:4px 0">${play.score} pkt</p>`:''}
  <p style="white-space:pre-line">${reason}\n\n${report(sim)}${extra}\nPowroty do punktu kontrolnego  ${play.restores}</p>
  ${fresh.length?`<p>Nowe osiągnięcia: <b>${fresh.map(k=>names[k]).join(', ')}</b></p>`:''}
  <div class="row">${ok&&c<10?`<button id="rNext">Następna misja →</button>`:''}<button id="rAgain">Powtórz</button><button id="rMenu">Menu główne</button></div>`);
  if(el('rNext'))el('rNext').onclick=()=>briefing(c+1);
  el('rAgain').onclick=()=>launchCampaign(c);
  el('rMenu').onclick=()=>{camp.hidden=true;showTitle()};
};

// ---------- Graphics presets: add ultra and custom, smoke counts ----------
Object.assign(presets.low,{smoke:24});Object.assign(presets.medium,{smoke:48});Object.assign(presets.high,{smoke:96});
presets.ultra={ratio:2,grid:96,half:220,far:6400,rain:260,spray:24,smoke:128};
if(settings.custom)presets.custom=Object.assign({},presets.high,settings.custom);

// ---------- First start ----------
if(!testMode){
  if(!players.list.length)createProfile('Kapitan');
  const p=profile();if(p.controls&&typeof applyProfile==='function')applyProfile(p.controls);
  el('keysClose').addEventListener('click',rememberControls);el('padClose').addEventListener('click',rememberControls);
  el('back').onclick=()=>launch.campaign?pausePanel():menu();el('hold').onclick=()=>launch.campaign?pausePanel():pause();
  showTitle();
  if(!settings.bench)setTimeout(()=>{if(attract){benchmark(false)}},2500);
  setInterval(()=>{if(active&&!paused&&!attract)tickPlayTime()},30000);
}
