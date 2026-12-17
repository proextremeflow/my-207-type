// Walking through the ship (ShipWalk.h) and the HAURATRONS SINGULARITY ENGINE (ShipMind.h).
// Rules, collisions, faults and diagnosis come from the shared C++ headers; this file only
// draws the fictional interior, handles E / mouse look and shows the Resonance messages.
let mind=newSingularity(),life=newLife(),mindOn=false,mindLog=[],mindSeen=0,mindPanel=false,walkNote={text:'',until:-1};
const roomNames=['Pokład rufowy','Przejście boczne','Pokład dziobowy','Korytarz','Mesa załogi','Pomieszczenie techniczne','Sterówka','Schody','Siłownia','Drzwi'];
const intentNames=['chaos','porządek','przetrwanie','odkrycie','izolacja','niepewność','stabilizacja'];
// Fictional faults: name, what the crew notices, where it is fixed.
const faults=[
  ['zapychający się filtr paliwa, lewa maszyna','rośnie temperatura lewej maszyny','siłownia'],
  ['słabnąca pompa chłodzenia, prawa maszyna','rośnie temperatura prawej maszyny','siłownia'],
  ['przerwy w odbiorze GNSS','pozycja GNSS znika i wraca','pomieszczenie techniczne'],
  ['fałszywe echa radaru','na radarze pojawiają się nieistniejące echa','pomieszczenie techniczne'],
  ['woda w zęzie','rośnie poziom wody w zęzie','siłownia'],
  ['przepalona lampa nawigacyjna','jedna ze świateł nawigacyjnych nie świeci','pomieszczenie techniczne'],
  ['szum w radiu','w głośniku UKF słychać szum','pomieszczenie techniczne'],
  ['ławica mgły','widzialność spada, mgła nadchodzi od morza','nie da się jej naprawić: zwolnij i patrz na radar']];
const channelNames=['temp. L','temp. P','prędkość','wiatr','widzialność','zęza','GNSS','echa radaru'];

function resetMind(on,seed){
  mind=newSingularity();life=newLife();initMind(mind,life,seed>>>0||1);
  mindOn=!!on;mindLog=[];mindSeen=0;
}
function walkSay(text,seconds=5){walkNote={text,until:performance.now()+seconds*1000}}
function logMind(text){mindLog.unshift({text,at:performance.now()});mindLog.length=Math.min(mindLog.length,6)}
// Called once per simulation step from the game loop.
function mindTick(h){
  if(!mindOn||!sim.voyage)return;
  lifeTick(mind,life,sim,bridge,h);
  // A repair needs the player at the panel; walking away cancels it.
  if(life.repairKind>=0&&(!deck||panelNear(deck)!==faultRoom(life.repairKind)))cancelRepair(life);
  while(mindSeen<mind.busCount){
    const j=(mindSeen)%BusSize,what=mind.busWhat[j],k=mind.busKind[j];mindSeen++;
    if(what===BusSymptom)logMind('Resonance: '+faults[k][1]+'. Możliwa przyczyna: '+faults[k][0]+' ('+Math.round(100*Math.max(mind.suspect[k],.5))+'%).');
    else if(what===BusResolved)logMind('Usunięto: '+faults[k][0]+'.');
    else if(what===BusFaded)logMind('Ustąpiło samo: '+faults[k][0]+'.');
    else if(what===BusForecast)logMind('Prognoza Resonance: '+channelNames[k-100]+' przekroczy próg w ciągu minuty.');
  }
}
function insideShip(){return !!deck&&roomOf(deck)>=RoomCorridor}
function startWalk(x=-12,y=0,z=DeckFloor,yaw=0){const w=newWalk();initWalk(w,x,y,z,yaw);return w}

function walkInteract(){
  if(!deck)return;
  const p=panelNear(deck);
  if(p===PanelHelm){deck=null;setView(4);walkSay('Przejmujesz ster. Okręt płynął z ostatnimi nastawami.');updateDeck();return}
  if(p===PanelEngine||p===PanelTech){
    const where=p===PanelEngine?'siłowni':'pomieszczeniu technicznym';
    if(!mindOn){walkSay('Systemy w normie. Usterki pojawiają się w trybie emergentnym.');return}
    if(life.repairKind>=0){walkSay('Naprawa w toku, zostań przy panelu.');return}
    const k=faultIn(mind,p);
    if(k<0){walkSay('Panel w '+where+': brak usterek do usunięcia.');return}
    if(!mind.investigated[k]){inspectRoom(mind,p);walkSay('Diagnoza: '+faults[k][0]+'. Naciśnij E ponownie, aby naprawić ('+RepairTime+' s).',7);return}
    if(startRepair(mind,life,p))walkSay('Naprawiasz: '+faults[k][0]+'…',RepairTime);
    return;
  }
  const d=doorNear(deck);
  if(d>=0){if(!toggleDoor(deck,d))walkSay('Drzwi się nie zamkną, gdy w nich stoisz.');return}
}

// Mouse look while walking: drag with the left button.
(()=>{
  let drag=null;
  addEventListener('pointerdown',e=>{if(deck&&sim.voyage&&active&&!paused&&e.target.tagName==='CANVAS'&&e.button===0)drag=[e.clientX,e.clientY]});
  addEventListener('pointermove',e=>{
    if(!drag||!deck)return;
    const k=.004*(settings.mouse??1);
    deck.yaw+=(e.clientX-drag[0])*k;deck.pitch=clampTo(deck.pitch-(e.clientY-drag[1])*k,-1.2,1.2);
    while(deck.yaw>Math.PI)deck.yaw-=2*Math.PI;while(deck.yaw<-Math.PI)deck.yaw+=2*Math.PI;
    drag=[e.clientX,e.clientY];
  });
  addEventListener('pointerup',()=>{drag=null});
})();

// Static interior geometry in ship axes: floors, ceilings and walls with openings where a
// neighbouring box continues. Built once; transformed by the hull motion each frame.
const interiorBoxes=[7,8,9,10,12,13,14,15,16];
const ceilingOf=i=>BoxRoom[i]===RoomEngines?2.6:BoxRoom[i]===RoomDoorway?BoxZ0[i]+2.1:Math.max(BoxZ0[i],BoxZ1[i])+2.3;
const roomColour={3:[[.6,.62,.6],[.2,.22,.23]],4:[[.58,.48,.38],[.32,.24,.18]],5:[[.46,.52,.57],[.2,.23,.26]],7:[[.55,.57,.56],[.25,.26,.27]],8:[[.42,.44,.4],[.28,.29,.28]],9:[[.5,.52,.52],[.22,.22,.23]]};
let interiorQuads=null;
function buildInterior(){
  const quads=[];
  for(const i of interiorBoxes){
    const [wall,floor]=roomColour[BoxRoom[i]],top=ceilingOf(i),x0=BoxX0[i],x1=BoxX1[i],y0=BoxY0[i],y1=BoxY1[i];
    const f=x=>boxFloor(i,x);
    quads.push({p:[[x0,y0,f(x0)],[x1,y0,f(x1)],[x1,y1,f(x1)],[x0,y1,f(x0)]],c:floor});
    quads.push({p:[[x0,y0,top],[x0,y1,top],[x1,y1,top],[x1,y0,top]],c:wall.map(v=>v*.85)});
    // Four sides: [fixed axis, edge, along-range, outward sign].
    for(const [axis,e,a0,a1,out] of [['x',x0,y0,y1,-1],['x',x1,y0,y1,1],['y',y0,x0,x1,-1],['y',y1,x0,x1,1]]){
      const open=[];
      for(let j=0;j<Boxes;j++){
        if(j===i)continue;
        const j0=axis==='x'?BoxX0[j]:BoxY0[j],j1=axis==='x'?BoxX1[j]:BoxY1[j];
        const crosses=out<0?(j0<e-1e-9&&j1>=e-1e-9):(j1>e+1e-9&&j0<=e+1e-9);
        if(!crosses)continue;
        const b0=Math.max(a0,axis==='x'?BoxY0[j]:BoxX0[j]),b1=Math.min(a1,axis==='x'?BoxY1[j]:BoxX1[j]);
        if(b1-b0<.05)continue;
        const ex=axis==='x'?e:(b0+b1)/2;
        if(Math.abs(f(ex)-boxFloor(j,ex))>.6)continue;
        open.push([b0,b1,interiorBoxes.includes(j)||j===11?Math.min(top,ceilingOf(j===11?11:j)):top]);
      }
      open.sort((p,q)=>p[0]-q[0]);
      const pt=(s,z)=>axis==='x'?[e,s,z]:[s,e,z];
      const zf=s=>axis==='x'?f(e):f(s);
      const strip=(s0,s1,lo,hi)=>{if(s1-s0<.01)return;quads.push({p:[pt(s0,lo(s0)),pt(s1,lo(s1)),pt(s1,hi),pt(s0,hi)],c:wall})};
      let at=a0;
      for(const [b0,b1,h] of open){
        if(b0>at)strip(at,b0,zf,top);
        if(h<top)strip(Math.max(b0,at),b1,()=>h,top);
        at=Math.max(at,b1);
      }
      if(at<a1)strip(at,a1,zf,top);
    }
  }
  return quads;
}

function interiorRoom(arr,glow,s,hull,tri,box){
  interiorQuads??=buildInterior();
  const night=bridge.night>0||isNight(s),k=night?.55:.8;
  const C=c=>c.map(v=>v*k);
  const Q=(ps,c)=>{const h=ps.map(p=>hull(...p));tri(arr,h[0],h[1],h[2],C(c));tri(arr,h[0],h[2],h[3],C(c))};
  for(const q of interiorQuads)Q(q.p,q.c);
  const B=(x,y,z,l,w,h,c)=>{const p=[];for(let n=0;n<8;n++)p.push([x+(n&1?1:-1)*l/2,y+(n&2?1:-1)*w/2,z+(n&4?1:-1)*h/2]);
    for(const [a,b,cc,d] of [[0,2,3,1],[4,5,7,6],[1,3,7,5],[2,0,4,6],[3,2,6,7],[0,1,5,4]])Q([p[a],p[b],p[cc],p[d]],c)};
  const L=(x,y,z,l,w,h,c)=>box(glow,...hull(x,y,z),l,w,h,c);
  // Sliding door leaves, moved sideways by the door state.
  for(let d=0;d<Doors;d++){
    const i=Boxes-Doors+d,cx=doorX(d),cy=doorY(d),o=deck?deck.open[d]:0,steel=[.38,.42,.46];
    if(d===0)B(cx,cy+.95*o,BoxZ0[i]+1.0,.06,1.0,2.0,steel);
    else B(cx+.85*o,cy,BoxZ0[i]+1.0,.8,.06,2.0,steel);
  }
  // Engine room: two fictional engines, the board, bilge water rising with the bilge fault.
  const heatL=clampTo((bridge.tempPort-60)/40,0,1),heatR=clampTo((bridge.tempStbd-60)/40,0,1);
  B(-8.6,1.35,1.15,4.6,.85,1.1,[.36+.3*heatL,.38,.36]);B(-8.6,-1.35,1.15,4.6,.85,1.1,[.36+.3*heatR,.38,.36]);
  B(-10.2,0,1.35,.25,.9,1.5,[.15,.17,.18]);
  if(life.bilge>.06)B(-8,0,.6+life.bilge*.35,8,4.3,.02,[.12,.28,.33]);
  // Technical room rack with status LEDs; crew room table and benches.
  B(2.4,-2.12,1.0+2.75-.05,1.2,.12,1.9,[.12,.13,.15]);
  B(-4.2,1.6,2.75+.72,1.6,.8,.06,[.5,.36,.24]);B(-4.2,2.1,2.75+.42,1.6,.3,.06,[.45,.32,.22]);B(-4.2,1.1,2.75+.42,1.6,.3,.06,[.45,.32,.22]);
  const time=performance.now()/1000;
  for(let n=0;n<8;n++){const bad=mindOn&&mind.severity[n]>0&&mind.seen[n]>0,on=bad?(time*2%1<.5):true;
    L(1.85+.15*n,-2.04,3.55,.05,.03,.05,!on?[.1,.1,.1]:bad?[1,.25,.15]:[.25,1,.45])}
  for(let n=0;n<4;n++){const k2=[0,1,4,-1][n],bad=k2>=0&&mindOn&&mind.severity[k2]>0&&mind.seen[k2]>0;
    L(-10.05,-.3+.2*n,1.8,.03,.08,.08,bad?(time*2%1<.5?[1,.25,.15]:[.2,.05,.05]):[.25,1,.45])}
  // Green escape-route signs over the exits (visual research: lit escape routes in corridors).
  for(const [x,y,z] of [[-7.15,0,4.95],[-0.95,-1.55,4.95],[-4.05,-1.55,2.45]])L(x,y,z,.04,.32,.12,[.15,.95,.35]);
  // Ceiling lamps per room; red at night.
  const lamp=night?[.5,.08,.06]:[.9,.9,.82];
  for(const [x,y,z] of [[-5.5,0,5.03],[-1.5,0,5.03],[-4.2,1.6,5.03],[1.0,-1.6,5.03],[-9.5,0,2.58],[-6,0,2.58],[2.8,0,6.28]])L(x,y,z,.5,.12,.02,lamp);
}

// HUD while walking: room, hints, repair progress, Resonance log; F8 opens the diagnostics.
function interiorOverlay(g,w,h){
  const paper='#e6f4f3',mint='#74efd3',gold='#ffbe62';
  const text=(t,x,y,size,color=paper,align='left')=>{g.font='bold '+size+'px ui-monospace,monospace';g.textAlign=align;g.fillStyle='#000a';
    const tw=g.measureText(t).width,x0=align==='center'?x-tw/2:align==='right'?x-tw:x;g.fillRect(x0-4,y-size,tw+8,size+6);g.fillStyle=color;g.fillText(t,x,y)};
  if(deck){
    text(roomNames[roomOf(deck)]+(insideShip()?'':' (na zewnątrz)'),w/2,60,14,mint,'center');
    const p=panelNear(deck),d=doorNear(deck);
    const hint=p===PanelHelm?'E — przejmij ster':p===PanelEngine?'E — panel siłowni':p===PanelTech?'E — szafa techniczna':d>=0?(deck.goal[d]>0?'E — zamknij drzwi':'E — otwórz drzwi'):'W/S krok · A/D obrót · mysz: rozglądanie · 7 wyjście';
    text(hint,w/2,h-90,13,gold,'center');
    if(!bridge.autopilot)text('Autopilot wyłączony: okręt płynie z ostatnimi nastawami maszyn i steru na zero.',w/2,h-110,11,paper,'center');
    if(life.repairKind>=0){const f=1-life.repairLeft/RepairTime;g.fillStyle='#000a';g.fillRect(w/2-120,h-140,240,14);g.fillStyle=mint;g.fillRect(w/2-118,h-138,236*f,10)}
  }
  if(performance.now()<walkNote.until)text(walkNote.text,w/2,h-160,13,paper,'center');
  const now=performance.now();
  mindLog.filter(m=>now-m.at<20000).slice(0,4).forEach((m,i)=>text(m.text,w/2,86+i*20,12,i?paper:gold,'center'));
  if(mindPanel)diagnostics(g,w,h,text);
}
function diagnostics(g,w,h,text){
  const x=w-330,y=60;g.fillStyle='#061820e6';g.fillRect(x-10,y-20,330,300);
  text('HAURATRONS SINGULARITY · '+(mindOn?'aktywny':'wyłączony'),x,y,12,'#74efd3');
  intentNames.forEach((n,i)=>{g.fillStyle='#ffffff22';g.fillRect(x+110,y+10+i*16,180,10);g.fillStyle='#ffbe62';g.fillRect(x+110,y+10+i*16,180*mind.intent[i],10);text(n,x,y+20+i*16,11)});
  const y2=y+140;
  text('Decyzje '+mind.decisions+' · zdarzenia '+mind.starts+' · naprawy '+mind.resolvedCount+' · ustąpiły '+mind.fadedCount,x,y2,11);
  text('Ostatni wybór: '+(mind.lastChoice>=0?faults[mind.lastChoice][0]:'brak (spokój)')+' · bezczynność '+mind.idleUtility.toFixed(2),x,y2+16,10);
  let row=0;
  for(let k=0;k<ShipKinds;k++)if(mind.severity[k]>0||mind.suspect[k]>.3){
    text((mind.severity[k]>0?'● ':'○ ')+faults[k][0].slice(0,28)+' '+Math.round(100*mind.severity[k])+'% / podejrzenie '+Math.round(100*mind.suspect[k])+'%',x,y2+36+row*15,10,mind.severity[k]>0?'#ff9a8a':'#e6f4f3');row++}
  text('Seed '+mind.seed+' · zależność temp.L–prędkość '+dependency(mind,ChTempPort,ChSpeed).toFixed(2),x,y2+140,10);
}
