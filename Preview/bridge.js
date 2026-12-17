// Integrated bridge of the fictional next-generation ship (browser presentation).
// BridgeSim.h holds the rules; this file draws the console displays onto the projected
// screen surfaces of the 3D room, handles mouse and keyboard, and plays the horn.
// Every value shown comes from sim and bridge; displays redraw at 10 Hz.

let bridge=newBridge(), route=[], radarRange=1500, chartScale=4000, bridgeHot=[], hornNode=null;
const radarRanges=[750,1500,3000,6000], chartScales=[2000,4000,8000,16000];
const displays={}, displayAt={t:-1};
let coastPoints=null;
function coastSegments(){if(!coastPoints)coastPoints=coast.edges.map(a=>[a.x,a.y,a.toX,a.toY]);return coastPoints}
const notchNames={5:'CAŁA NAPRZÓD',4:'3/4 NAPRZÓD',3:'PÓŁ NAPRZÓD',2:'WOLNO NAPRZÓD',1:'B. WOLNO NAPRZÓD',0:'STOP',
  '-1':'B. WOLNO WSTECZ','-2':'WOLNO WSTECZ','-3':'PÓŁ WSTECZ','-4':'3/4 WSTECZ','-5':'CAŁA WSTECZ'};
const deviceNames=['GNSS','ŻYRO','RADAR','MAPA','WIATR','ECHO'];
const alarmNames=[[AlarmFuel,'NISKI POZIOM PALIWA'],[AlarmHeat,'TEMPERATURA MASZYNY'],[AlarmShallow,'MAŁA GŁĘBOKOŚĆ'],
  [AlarmGnss,'BRAK POZYCJI GNSS'],[AlarmHeel,'DUŻY PRZECHYŁ'],[AlarmGear,'AWARIA TRAŁU'],[AlarmPower,'URZĄDZENIE WYŁĄCZONE']];
function resetBridge(){bridge=newBridge();initBridge(bridge,sim);route=[]}
function inBridge(){return sim.voyage&&camera===4&&!gun&&!overview&&!deck}

// ---------- Display canvases ----------
function display(name){
  if(!displays[name]){const c=document.createElement('canvas');c.width=400;c.height=240;displays[name]=c}
  return displays[name];
}
function palette(){
  const n=bridge.night>0,b=bridge.brightness;
  const mul=h=>{const v=parseInt(h.slice(1),16),r=(v>>16)&255,g=(v>>8)&255,bl=v&255;return `rgb(${Math.round(r*b)},${Math.round(g*b)},${Math.round(bl*b)})`};
  return n?{bg:'#050000',fg:mul('#ff6a4a'),dim:mul('#a3402c'),hi:mul('#ffb08a'),warn:mul('#ff2a1a'),ok:mul('#ff8a5a'),grid:mul('#4a1a10')}
          :{bg:'#06141c',fg:mul('#d8f3f6'),dim:mul('#6f98a6'),hi:mul('#76f0d2'),warn:mul('#ff6b5b'),ok:mul('#7dffb0'),grid:mul('#1c3a48')};
}
function fmtLat(v,pos,neg){const a=Math.abs(v),d=Math.floor(a),m=(a-d)*60;return `${d}°${m.toFixed(3).padStart(6,'0')}' ${v>=0?pos:neg}`}
const deg3=v=>String(Math.round(v)%360).padStart(3,'0');
function screenBase(c,title,p){
  const g=c.getContext('2d');g.setTransform(1,0,0,1,0,0);g.fillStyle=p.bg;g.fillRect(0,0,400,240);
  g.fillStyle=p.dim;g.font='bold 16px ui-monospace,Consolas,monospace';g.textAlign='left';g.fillText(title,10,17);
  g.strokeStyle=p.grid;g.lineWidth=1;g.strokeRect(1.5,1.5,397,237);return g;
}
function off(g,p,name){g.fillStyle=p.dim;g.font='bold 22px ui-monospace,Consolas';g.textAlign='center';g.fillText(name+' — '+(bridge.power[deviceNames.indexOf(name)]>0?'ROZGRZEWANIE':'WYŁĄCZONE'),200,125)}
function drawConning(p){
  const g=screenBase(display('conning'),'CONNING · dane z symulacji',p),s=sim,b=bridge;
  const row=(y,label,value,col=p.fg)=>{g.fillStyle=p.dim;g.font='14px ui-monospace,Consolas';g.textAlign='left';g.fillText(label,12,y);g.fillStyle=col;g.font='bold 19px ui-monospace,Consolas';g.textAlign='right';g.fillText(value,196,y)};
  const gyro=deviceOn(b,1),gnss=deviceOn(b,0);
  row(40,'KURS ŻYRO',gyro?deg3(headingDeg(s.yaw))+'°':'---');
  row(62,'KURS ZADANY',deg3(headingDeg(b.setCourse))+'°'+(b.autopilot?' AP':''),b.autopilot?p.hi:p.fg);
  row(84,'SOG / COG',gnss?`${(sog(s)*1.94384).toFixed(1)} w ${deg3(headingDeg(cog(s)))}`:'---');
  row(106,'STW',`${(s.u*1.94384).toFixed(1)} w`);
  row(128,'ROT',`${rateOfTurn(s).toFixed(0)} °/min`);
  row(150,'STER',`${rudderDeg(s).toFixed(1)}°`);
  row(172,'GŁĘBOKOŚĆ',deviceOn(b,5)?b.depth.toFixed(1)+' m':'---',b.depth<5?p.warn:p.fg);
  row(194,'CZAS',`${String(Math.floor(s.clock/60)).padStart(2,'0')}:${String(Math.floor(s.clock%60)).padStart(2,'0')}`);
  row(216,'PRZECHYŁ / PRZEGŁ.',`${(s.roll/Rad).toFixed(1)}° / ${(s.pitch/Rad).toFixed(1)}°`,Math.abs(s.roll)>15*Rad?p.warn:p.fg);
  // Engines: command, lever, shaft, temperature.
  for(const [i,cmd,shaftV,temp,name] of [[0,s.portCmd,s.port,b.tempPort,'LEWA'],[1,s.stbdCmd,s.stbd,b.tempStbd,'PRAWA']]){
    const x=214+i*92;
    g.fillStyle=p.dim;g.font='14px ui-monospace,Consolas';g.textAlign='center';g.fillText(name,x+38,36);
    g.strokeStyle=p.grid;g.strokeRect(x+28,44,20,120);
    const yz=104,hh=shaftV*58;g.fillStyle=p.hi;g.fillRect(x+30,Math.min(yz,yz-hh),16,Math.abs(hh));
    g.fillStyle=p.fg;g.fillRect(x+24,yz-cmd*58-1,28,3);
    g.font='bold 13px ui-monospace,Consolas';g.fillText(notchNames[notchOf(cmd)],x+38,180);
    g.fillText(`wał ${Math.round(shaftV*100)}%`,x+38,196);
    g.fillStyle=temp>96?p.warn:p.fg;g.fillText(`${Math.round(temp)}°C`,x+38,212);
  }
  g.fillStyle=b.fuel<.15?p.warn:p.fg;g.font='bold 14px ui-monospace,Consolas';g.textAlign='center';g.fillText(`PALIWO ${Math.round(b.fuel*100)}%  (fikcyjne)`,306,232);
}
function drawCompassWind(p){
  const g=screenBase(display('gyro'),'ŻYROKOMPAS · ANEMOMETR',p),s=sim,b=bridge;
  const rose=(cx,cy,r,rot)=>{g.strokeStyle=p.grid;g.beginPath();g.arc(cx,cy,r,0,2*Math.PI);g.stroke();
    for(let d=0;d<360;d+=10){const a=(d*Rad)-rot-Math.PI/2,l=d%30?6:12;g.strokeStyle=d%90?p.dim:p.fg;g.beginPath();g.moveTo(cx+Math.cos(a)*r,cy+Math.sin(a)*r);g.lineTo(cx+Math.cos(a)*(r-l),cy+Math.sin(a)*(r-l));g.stroke();
      if(d%90===0){g.fillStyle=p.fg;g.font='bold 14px ui-monospace,Consolas';g.textAlign='center';g.fillText('NESW'[d/90],cx+Math.cos(a)*(r-22),cy+Math.sin(a)*(r-22)+4)}}};
  if(deviceOn(b,1)){
    const hd=s.yaw;rose(100,128,86,hd);
    g.strokeStyle=p.hi;g.lineWidth=3;g.beginPath();g.moveTo(100,128);g.lineTo(100,46);g.stroke();g.lineWidth=1;
    const sc=b.setCourse-hd-Math.PI/2;g.fillStyle=p.ok;g.beginPath();g.arc(100+Math.cos(sc)*80,128+Math.sin(sc)*80,5,0,2*Math.PI);g.fill();
    g.fillStyle=p.fg;g.font='bold 26px ui-monospace,Consolas';g.textAlign='center';g.fillText(deg3(headingDeg(hd))+'°',100,136);
    g.font='13px ui-monospace,Consolas';g.fillStyle=p.dim;g.fillText('zadany '+deg3(headingDeg(b.setCourse))+'°',100,152);
  }else off(g,p,'ŻYRO');
  if(deviceOn(b,4)){
    const cx=300,cy=128;rose(cx,cy,78,0);
    const tw=trueWindFrom(s),aw=apparentAngle(s)+s.yaw;
    const arrow=(a,col,len)=>{const x=cx+Math.cos(a-Math.PI/2)*len,y=cy+Math.sin(a-Math.PI/2)*len;g.strokeStyle=col;g.lineWidth=3;g.beginPath();g.moveTo(x,y);g.lineTo(cx,cy);g.stroke();g.lineWidth=1};
    arrow(tw,p.fg,70);arrow(aw,p.hi,56);
    g.strokeStyle=p.dim;g.beginPath();g.moveTo(cx,cy);g.lineTo(cx+Math.cos(s.yaw-Math.PI/2)*40,cy+Math.sin(s.yaw-Math.PI/2)*40);g.stroke();
    g.font='bold 14px ui-monospace,Consolas';g.textAlign='left';g.fillStyle=p.fg;
    g.fillText(`RZECZ. ${deg3(headingDeg(tw))}° ${trueWindSpeed(s).toFixed(1)} m/s ${(trueWindSpeed(s)*1.94384).toFixed(0)} w`,212,222);
    g.fillStyle=p.hi;g.fillText(`POZ. ${(apparentAngle(s)/Rad).toFixed(0)}° burt ${apparentSpeed(s).toFixed(1)} m/s`,212,236);
  }else{g.save();g.translate(100,0);off(g,p,'WIATR');g.restore()}
}
function drawRadar(p){
  const g=screenBase(display('radar'),`RADAR · ${radarRange>=1000?radarRange/1000+' km':radarRange+' m'} · kliknij: skala`,p),s=sim;
  if(!deviceOn(bridge,2)){off(g,p,'RADAR');return}
  const cx=200,cy=128,R=104,k=R/radarRange;
  g.save();g.beginPath();g.arc(cx,cy,R,0,2*Math.PI);g.clip();
  g.fillStyle=p.bg;g.fillRect(0,0,400,240);
  // Head-up picture: coast returns from the shared shoreline, civilian vessels from the world.
  const c=Math.cos(s.yaw),sn=Math.sin(s.yaw),toScreen=(x,y)=>{const dx=x-s.x,dy=y-s.y,f=dx*c+dy*sn,r=-dx*sn+dy*c;return [cx+r*k,cy-f*k]};
  g.fillStyle=p.ok;
  for(const [x,y] of coastSegments()){if(Math.abs(x-s.x)<radarRange&&Math.abs(y-s.y)<radarRange){const [u,v]=toScreen(x,y);g.fillRect(u-1,v-1,2.5,2.5)}}
  g.fillStyle=p.hi;
  for(let i=0;i<MaxCivil;i++){if(Math.hypot(world.cx[i]-s.x,world.cy[i]-s.y)<radarRange){const [u,v]=toScreen(world.cx[i],world.cy[i]);g.beginPath();g.arc(u,v,3+CivilLength[i]/40,0,2*Math.PI);g.fill()}}
  // Fictional fault (ShipMind.h): clutter echoes that move each sweep and match no vessel.
  if(typeof life!=='undefined'&&life.clutter>.05){const n=Math.round(14*life.clutter),k=Math.floor(s.time/2.5);
    for(let i=0;i<n;i++){const a=((k*7919+i*104729)%3600)/3600*2*Math.PI,d=radarRange*(.15+.8*(((k*31+i*7)%97)/97));
      const [u,v]=toScreen(s.x+d*Math.cos(a),s.y+d*Math.sin(a));g.fillRect(u-2,v-2,4,4)}}
  const sweep=((s.time*2*Math.PI/2.5)%(2*Math.PI));
  for(let j=0;j<24;j++){g.strokeStyle=`rgba(118,240,210,${(1-j/24)*.35*bridge.brightness})`;if(bridge.night)g.strokeStyle=`rgba(255,106,74,${(1-j/24)*.35*bridge.brightness})`;
    const a=sweep-j*.03-Math.PI/2;g.beginPath();g.moveTo(cx,cy);g.lineTo(cx+Math.cos(a)*R,cy+Math.sin(a)*R);g.stroke()}
  g.restore();
  g.strokeStyle=p.grid;for(const r of [R/3,2*R/3,R]){g.beginPath();g.arc(cx,cy,r,0,2*Math.PI);g.stroke()}
  g.strokeStyle=p.fg;g.beginPath();g.moveTo(cx,cy);g.lineTo(cx,cy-R);g.stroke();
}
function drawChart(p){
  const g=screenBase(display('chart'),`MAPA ELEKTRONICZNA · 1:${chartScale/1000}k · NIE DO NAWIGACJI`,p),s=sim;
  if(!deviceOn(bridge,3)){off(g,p,'MAPA');return}
  const cx=200,cy=128,k=200/chartScale,toScreen=(x,y)=>[cx+(y-s.y)*k,cy-(x-s.x)*k];
  g.save();g.beginPath();g.rect(4,22,392,214);g.clip();
  g.strokeStyle=p.ok;g.lineWidth=1.2;g.beginPath();
  for(const [x,y,x2,y2] of coastSegments()){const [u,v]=toScreen(x,y);if(Math.abs(u-cx)>260||Math.abs(v-cy)>200)continue;const [u2,v2]=toScreen(x2,y2);g.moveTo(u,v);g.lineTo(u2,v2)}
  g.stroke();
  // Planned route and mission points.
  g.strokeStyle=p.hi;g.setLineDash([5,4]);g.beginPath();
  route.forEach(([x,y],i)=>{const [u,v]=toScreen(x,y);i?g.lineTo(u,v):g.moveTo(u,v)});g.stroke();g.setLineDash([]);
  route.forEach(([x,y],i)=>{const [u,v]=toScreen(x,y);g.fillStyle=p.hi;g.fillRect(u-3,v-3,6,6);g.font='12px ui-monospace';g.fillText('WP'+(i+1),u+5,v-4)});
  const hd=s.yaw;const [u,v]=toScreen(s.x,s.y);
  g.fillStyle=p.fg;g.beginPath();g.moveTo(u+Math.sin(hd)*9,v-Math.cos(hd)*9);g.lineTo(u+Math.sin(hd+2.5)*6,v-Math.cos(hd+2.5)*6);g.lineTo(u+Math.sin(hd-2.5)*6,v-Math.cos(hd-2.5)*6);g.fill();
  g.strokeStyle=p.fg;g.beginPath();g.moveTo(u,v);g.lineTo(u+Math.sin(cog(s))*sog(s)*360*k,v-Math.cos(cog(s))*sog(s)*360*k);g.stroke();
  g.restore();
  const gnss=deviceOn(bridge,0);
  g.fillStyle=p.fg;g.font='bold 13px ui-monospace,Consolas';g.textAlign='left';
  g.fillText(gnss?`${fmtLat(latitude(s),'N','S')}  ${fmtLat(longitude(s),'E','W')}  GNSS FIX`:'GNSS: BRAK POZYCJI',10,232);
  if(route.length){const [x,y]=route[0],d=Math.hypot(x-s.x,y-s.y),brg=Math.atan2(y-s.y,x-s.x);g.textAlign='right';g.fillText(`WP1 ${deg3(headingDeg(brg))}° ${(d/1852).toFixed(2)} Mm`,392,36)}
  g.textAlign='right';g.fillStyle=p.dim;g.fillText('kliknij: punkt trasy · prawy: skala',392,52);
}
function drawAlarms(p){
  const g=screenBase(display('alarms'),'ALARMY · ZASILANIE · ŚWIATŁA',p),b=bridge;
  let y=40;
  for(const [bit,name] of alarmNames)if(hasAlarm(b,bit)){g.fillStyle=b.acknowledged?p.dim:(sim.time%1<.5?p.warn:p.hi);g.font='bold 16px ui-monospace,Consolas';g.textAlign='left';g.fillText('▲ '+name,12,y);y+=18}
  if(y===40){g.fillStyle=p.ok;g.font='bold 16px ui-monospace,Consolas';g.fillText('BRAK ALARMÓW',12,40)}
  deviceNames.forEach((n,i)=>{const x=12+i*64,on=b.power[i]>0,ready=deviceOn(b,i);g.fillStyle=ready?p.ok:on?p.hi:p.dim;g.fillRect(x,176,56,22);g.fillStyle=p.bg;g.font='bold 13px ui-monospace,Consolas';g.textAlign='center';g.fillText(n,x+28,191)});
  g.fillStyle=p.dim;g.font='13px ui-monospace,Consolas';g.textAlign='left';
  g.fillText(`Światła: ${['wyłączone','drogowe','kotwiczne'][b.navLights]} · Reflektor: ${b.searchlight?'wł.':'wył.'} · Wycieraczki: ${['wył.','przerywane','ciągłe'][b.wipers]}`,12,216);
  g.fillText(`Ekrany ${Math.round(b.brightness*100)}% · ${b.night?'TRYB NOCNY':'tryb dzienny'} · kliknij urządzenie: zasilanie`,12,232);
}

// ---------- Projection of display surfaces and labels ----------
const screens=[['radar',1.5],['conning',.5],['chart',-.5],['gyro',-1.5]];
function project(p){
  const c=window.lastCam;if(!c)return null;
  const d=[p[0]-c.eye[0],p[1]-c.eye[1],p[2]-c.eye[2]],z=d[0]*c.front[0]+d[1]*c.front[1]+d[2]*c.front[2];
  if(z<.3)return null;
  const x=(d[0]*c.right[0]+d[1]*c.right[1]+d[2]*c.right[2])*c.f/c.ratio/z,y=(d[0]*c.up[0]+d[1]*c.up[1]+d[2]*c.up[2])*c.f/z;
  return [(x+1)/2*c.w,(1-y)/2*c.h];
}
function screenQuad(yc,w=.88,h=.48){
  const c=window.lastCam,tilt=-.28,cx=7.95,cz=5.22;
  const at=(dy,dz)=>c.hull(cx-dz*Math.sin(tilt),yc+dy,cz+dz*Math.cos(tilt));
  return [project(at(w/2,h/2)),project(at(-w/2,h/2)),project(at(w/2,-h/2))];
}
function bridgeOverlay(g){
  if(!inBridge()||!window.lastCam||window.lastCam.cam!==4)return;
  const p=palette();
  if(sim.time-displayAt.t>.1||sim.time<displayAt.t){displayAt.t=sim.time;drawConning(p);drawCompassWind(p);drawRadar(p);drawChart(p);drawAlarms(p)}
  bridgeHot=[];
  const put2=(name,q)=>{
    if(!q[0]||!q[1]||!q[2])return;
    const [p0,p1,p3]=q,c=display(name);
    g.save();g.setTransform(...g.getTransform().is2D?[1,0,0,1,0,0]:[1,0,0,1,0,0]);
    g.restore();
    g.save();
    const base=g.getTransform();
    g.transform((p1[0]-p0[0])/400,(p1[1]-p0[1])/400,(p3[0]-p0[0])/240,(p3[1]-p0[1])/240,p0[0],p0[1]);
    g.globalAlpha=.97;g.drawImage(c,0,0);g.restore();
    bridgeHot.push({name,q});
  };
  for(const [name,y] of screens)put2(name,screenQuad(y));
  // The fifth panel (alarms, power, lights) is the overhead display above the centre windows.
  const c=window.lastCam,ov=[project(c.hull(8.1,.55,6.42)),project(c.hull(8.1,-.55,6.42)),project(c.hull(8.1,.55,6.1))];
  put2('alarms',ov);
  // Labels on the physical controls.
  const label=(t,p3,col='#e6f4f3',size=11)=>{const q=project(c.hull(...p3));if(!q)return;g.font='bold '+size+'px ui-monospace,Consolas';g.textAlign='center';g.fillStyle='#000a';g.fillRect(q[0]-g.measureText(t).width/2-3,q[1]-11,g.measureText(t).width+6,14);g.fillStyle=col;g.fillText(t,q[0],q[1])};
  label('L '+notchNames[notchOf(sim.portCmd)],[7.62,-.55,4.93],'#ff9a8a',10);
  label('P '+notchNames[notchOf(sim.stbdCmd)],[7.62,-.95,4.86],'#8affa8',10);
  label(`STER ${rudderDeg(sim).toFixed(0)}°`,[7.05,0,5.28],'#e6f4f3',10);
  ['ŚWIATŁA','REFL.','SYRENA','WYCIER.','NOC','AP'].forEach((t,i)=>label(t,[7.66,.15+.19*i,4.93],'#cfe',9));
  bridgeHot.push({name:'leverPort',at:project(c.hull(7.3,-.62,5.15))},{name:'leverStbd',at:project(c.hull(7.3,-.82,5.15))},{name:'wheel',at:project(c.hull(7.05,0,5.2))});
  ['nav','search','horn','wipers','night','ap'].forEach((n,i)=>bridgeHot.push({name:n,at:project(c.hull(7.62,.15+.19*i,4.99))}));
}

// ---------- Interaction ----------
function inQuad(q,x,y){
  const [p0,p1,p3]=q,ax=p1[0]-p0[0],ay=p1[1]-p0[1],bx=p3[0]-p0[0],by=p3[1]-p0[1],det=ax*by-ay*bx;
  if(!det)return null;
  const dx=x-p0[0],dy=y-p0[1],u=(dx*by-dy*bx)/det,v=(ax*dy-ay*dx)/det;
  return u>=0&&u<=1&&v>=0&&v<=1?[u,v]:null;
}
let dragging=null;
function bridgePointer(e,kind){
  if(!inBridge())return false;
  const r=el('ocean').getBoundingClientRect(),x=e.clientX-r.left,y=e.clientY-r.top;
  if(kind==='down'){
    for(const h of bridgeHot){
      if(h.at&&Math.hypot(h.at[0]-x,h.at[1]-y)<24){
        if(h.name==='leverPort'||h.name==='leverStbd'||h.name==='wheel'){dragging={name:h.name,y,x,start:h.name==='wheel'?sim.helm:h.name==='leverPort'?sim.portCmd:sim.stbdCmd};return true}
        bridgeSwitch(h.name);return true;
      }
      if(h.q){const uv=inQuad(h.q,x,y);if(uv){screenClick(h.name,uv,e.button===2);return true}}
    }
    return false;
  }
  if(kind==='move'&&dragging){
    if(dragging.name==='wheel'){sim.helm=clampTo(dragging.start+(x-dragging.x)/120,-1,1);bridge.autopilot=0}
    else telegraph(sim,dragging.name==='leverPort'?0:1,clampTo(Math.round(dragging.start*5-(y-dragging.y)/18),-5,5));
    instruments();return true;
  }
  if(kind==='up'&&dragging){dragging=null;return true}
  return false;
}
function screenClick(name,[u,v],alt){
  if(name==='radar'){radarRange=radarRanges[(radarRanges.indexOf(radarRange)+1)%radarRanges.length]}
  if(name==='chart'){
    if(alt||u>.8&&v<.2){chartScale=chartScales[(chartScales.indexOf(chartScale)+1)%chartScales.length];return}
    const k=200/chartScale,px=u*400,py=v*240;
    if(route.length<8)route.push([sim.x-(py-128)/k,sim.y+(px-200)/k]);else route=[];
  }
  if(name==='alarms'){
    if(v>176/240&&v<198/240){const i=Math.floor((u*400-12)/64);if(i>=0&&i<Devices)switchDevice(bridge,i,bridge.power[i]===0)}
    else bridge.acknowledged=1;
  }
  if(name==='gyro'&&deviceOn(bridge,1)){setCourseTo(bridge,sim.yaw);bridge.autopilot=bridge.autopilot?0:1}
  displayAt.t=-1;
}
function bridgeSwitch(name){
  const b=bridge;
  if(name==='nav')b.navLights=(b.navLights+1)%3;
  if(name==='search')b.searchlight=b.searchlight?0:1;
  if(name==='horn'){b.horn=1;hornSound(1.6);setTimeout(()=>{b.horn=0},1600)}
  if(name==='wipers')b.wipers=(b.wipers+1)%3;
  if(name==='night')b.night=b.night?0:1;
  if(name==='ap'){if(!b.autopilot)setCourseTo(b,sim.yaw);b.autopilot=b.autopilot?0:1}
  if(audio&&window.buses)tone(1200,.04,.03,'square','ui');
  displayAt.t=-1;instruments();
}
function hornSound(len){
  if(!audio)return;
  const t=audio.currentTime,p=audio.createPanner();p.panningModel='HRTF';p.positionX.value=sim.x;p.positionY.value=-sim.y;p.positionZ.value=12;p.connect(out('equip'));
  for(const hz of [130,196]){const o=audio.createOscillator(),g=audio.createGain(),f=audio.createBiquadFilter();o.type='sawtooth';o.frequency.value=hz;f.type='lowpass';f.frequency.value=1100;
    o.connect(f);f.connect(g);g.connect(p);g.gain.setValueAtTime(0,t);g.gain.linearRampToValueAtTime(.08,t+.08);g.gain.setValueAtTime(.08,t+len);g.gain.linearRampToValueAtTime(0,t+len+.15);o.start(t);o.stop(t+len+.2)}
}
// Keys while in the bridge (remappable in the controls table).
function bridgeKey(code,down){
  if(!inBridge()||!down)return false;
  const b=bridge;
  switch(code){
    case 'Numpad5':if(!b.autopilot)setCourseTo(b,sim.yaw);b.autopilot=b.autopilot?0:1;break;
    case 'Numpad7':stepCourse(b,-1);break;
    case 'Numpad9':stepCourse(b,1);break;
    case 'Numpad1':stepCourse(b,-10);break;
    case 'Numpad3':stepCourse(b,10);break;
    case 'KeyL':b.night=b.night?0:1;break;
    case 'KeyJ':b.searchlight=b.searchlight?0:1;break;
    case 'Backquote':bridgeSwitch('horn');return true;
    case 'Semicolon':b.wipers=(b.wipers+1)%3;break;
    case 'Quote':b.navLights=(b.navLights+1)%3;break;
    case 'Backslash':b.brightness=b.brightness>=1?.2:Math.min(1,b.brightness+.2);break;
    case 'Slash':b.acknowledged=1;break;
    default:return false;
  }
  displayAt.t=-1;instruments();return true;
}
