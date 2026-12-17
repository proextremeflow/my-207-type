let gun=false, overview=false, factor=1, zoom=1, pan=0, radio=0, until=-1, radius=750;
let audio, heard=0, coastPath;
function pathOfCoast(){
  if(!coastPath){
    coastPath=new Path2D();
    let x,y;
    for(const a of coast.edges){
      if(a.x!==x||a.y!==y)coastPath.moveTo(a.y,-a.x);
      coastPath.lineTo(a.toY,-a.toX);x=a.toX;y=a.toY;
    }
  }
  return coastPath;
}
const channels=['Port','Pogoda','Załoga'];
const labels=['Basen','Stawa Młyny','Port miejski','Kanał Piastowski','Tarcze','Plaża','Międzyzdroje','Zatoka Pomorska'];
function regionName(s){
  if(s.x<-13660||s.x<-9820&&(s.y<-2050||s.y>4250))return 'Zalew Szczeciński';
  if(s.x<-8000)return s.y>3600&&s.x>-12400?'Karsibór':'Kanał Piastowski';
  if(s.x<-4150)return s.y<-160?'Kanał Mieliński':'Karsibór';
  if(s.y>9200)return 'Międzyzdroje';
  if(s.x>950)return 'Zatoka Pomorska';
  if(s.y<-605 && s.x>-1200)return 'Plaża • Uznam';
  return s.x>-1100?'Ujście Świny':'Świnoujście';
}
function tone(hz,duration,volume=.05,wave='sine'){
  if(!audio)return;
  const a=audio.createOscillator(),v=audio.createGain(),t=audio.currentTime;
  a.frequency.value=hz;a.type=wave;
  v.gain.setValueAtTime(volume,t);v.gain.exponentialRampToValueAtTime(.0001,t+duration);
  a.connect(v);v.connect(audio.destination);a.start(t);a.stop(t+duration);
}
function initVoyage(preset){
  gun=preset===4;overview=false;factor=zoom=1;radio=pan=heard=0;until=-1;radius=750;
  if(preset){
    embark(sim,preset);
    try{if(!audio&&window.AudioContext)audio=new AudioContext();audio?.resume()}catch{}
  }
  el('glass').hidden=el('nav').hidden=!preset;
  el('rope').hidden=!!preset;
  const titles=preset?['SOG','Kurs','Log','Sonda SIM','Obrót']:['Prędkość','Kąt','Do celu','Dziób','Rufa'];
  document.querySelectorAll('#readings b').forEach((b,i)=>b.textContent=titles[i]);
  updateDeck();
}
function updateDeck(){
  const show=!!sim.voyage;
  el('credit').hidden=!(show&&(overview||!draw3d));
  el('fire').hidden=!(show&&gun&&!overview);
  el('guide').classList.toggle('aiming',!el('fire').hidden);
  el('fast').disabled=gun;
  el('scope').disabled=gun||overview||!draw3d;
  for(const [id,on] of [['deck',gun],['mapKey',overview],['scope',zoom>1],['fast',factor>1]])el(id).classList.toggle('lit',on);
  put('fast','×'+factor+'  ·  H');put('ukf','UKF '+(radio+1));put('scope',zoom===1?'Lornetka':'Zoom ×'+zoom);
  put('deck',gun?'Schowaj 23 mm':'Działko 23 mm');
  put('mapKey',overview?'Wróć':'Mapa');
  put('view',gun||overview?'Powrót ↻':camera===2?'Sterówka ↻':'Z rufy ↻');
}
function onboard(key){
  if(!active||!sim.voyage||paused||sim.phase!==Sailing)return false;
  switch(key){
  case 'KeyG':
    controlsOff();gun=!gun;overview=false;pan=0;zoom=factor=1;break;
  case 'Tab':controlsOff();overview=!overview;break;
  case 'KeyH':if(!gun)factor=factor===1?5:factor===5?20:1;break;
  case 'KeyB':radius=radius===750?2000:radius===2000?300:750;break;
  case 'KeyF':if(!gun&&!overview)zoom=zoom===1?2:zoom===2?4:1;break;
  case 'KeyK':radio=(radio+1)%3;until=-1;tone(650,.13);break;
  case 'KeyI':until=sim.time+factor*8;tone(890,.25);tone(458,.28,.03);break;
  case 'KeyY':pan=0;zoom=1;break;
  case 'KeyU':case 'KeyO':if(!gun)pan=clampTo(pan+(key==='KeyU'?-1:1)*30*Rad,-Math.PI,Math.PI);break;
  default:return false;
  }
  updateDeck();instruments();draw();return true;
}
function voyagePanel(s){
  const values=[num(sog(s)/Knot,1)+' w.',num(heading(s))+'°',signed(s.u/Knot)+' w.',num(echo(s,coast))+' m',signed(s.r/Rad,1)+'°/s'];
  ['sog','yaw','target','bow','aft'].forEach((id,i)=>{put(id,values[i]);el(id).className=i===1?'mint':''});
  put('mode',regionName(s));put('clock',formatClock(s.time)+'  ×'+factor);
  put('rate',num(53.93+s.x/111300,4)+' N   '+num(14.28+s.y/65500,4)+' E');
  put('lc',signed(s.portCmd*100,0)+'%');put('rc',signed(s.stbdCmd*100,0)+'%');
  put('rud',signed(s.rudder/Rad,0)+'°');
  const msg=['Widoczność dobra. Próba łączności zakończona.',s.wind?'Wiatr 4 m/s z zachodu.':'Bez wiatru. Woda spokojna.','Załoga na stanowiskach.'];
  let step='UKF '+(radio+1)+' · '+channels[radio]+'   /   '+(s.time<until?msg[radio]:'Nasłuch');
  let hint=innerWidth>810?'W/S  maszyny   ·   A/D  ster   ·   V  widok   ·   Tab  mapa   ·   G  działko   ·   P  wszystkie klawisze':
    'Przesunięcie palcem obraca widok. Pauza pokazuje skróty.';
  if(overview){
    step='Mapa gry  /  północ u góry';
    hint='Żółta linia prowadzi na zalew. Przycisk Radar zmienia skalę lokalną.';
  }else if(gun && s.time>=until){
    step='2 × 23 mm   /   '+hitCount(s)+' z 3';
    hint='J / L lub strzałki  obrót   ·   Spacja lub LPM  ogień   ·   G  wyjście';
    if(hitCount(s)===3){step='3 / 3  •  Wszystkie tarcze trafione';hint='R   Powtórz    ·    G   Wróć do rejsu'}
    else if(s.voyage!==4 && Math.hypot(s.x-4000,s.y+3400)>250)hint='Tarcze są na otwartym morzu. Menu → 4. Strzał przyciskiem Ogień.';
  }
  if(heard!==s.shots){
    heard=s.shots;tone(73,.24,.13,'sawtooth');tone(160,.11,.08,'triangle');
    if(s.lastHit)tone(990,.32,.045);
  }
  put('step',step);put('hint',hint);
}
function glass(s){
  const canvas=el('glass'),[pw,ph]=fit(canvas),g=canvas.getContext('2d');
  const w=canvas.clientWidth,h=canvas.clientHeight,short=h<290,phone=w<=610;
  const base=h-(phone?81:short?40:54);
  g.setTransform(pw/w,0,0,ph/h,0,0);g.clearRect(0,0,w,h);
  const gold='#ffbe62',mint='#74efd3',paper='#e6f4f3',ink='#071b25ef';
  function rect(x,y,a,b,c){g.fillStyle=c;g.fillRect(x,y,a,b)}
  function line(x,y,a,b,c,d=1){
    g.beginPath();g.moveTo(x,y);g.lineTo(a,b);g.lineWidth=d;g.strokeStyle=c;g.stroke();
  }
  function text(t,x,y,size,color=paper,align='center'){
    g.font='bold '+size+'px ui-monospace,monospace';g.textAlign=align;g.fillStyle=color;g.fillText(t,x,y);
  }
  function circle(x,y,r,c,fill=false){
    g.beginPath();g.arc(x,y,r,0,Math.PI*2);g.strokeStyle=g.fillStyle=c;g.lineWidth=1;
    if(fill)g.fill();else g.stroke();
  }
  const map=overview||!camera;
  function plot(cx,cy,width,height,x0,y0,scale,round){
    g.save();
    g.beginPath();if(round)g.arc(cx,cy,width/2,0,Math.PI*2);else g.rect(cx-width/2,cy-height/2,width,height);
    g.clip();
    rect(cx-width/2,cy-height/2,width,height,round?'#031d21e8':'#0e3545');
    const X=y=>cx+(y-y0)*scale,Y=x=>cy-(x-x0)*scale;
    for(let i=-4;i<=4;++i){
      line(cx-width/2,cy+i*height/8,cx+width/2,cy+i*height/8,'#75dece22');
      line(cx+i*width/8,cy-height/2,cx+i*width/8,cy+height/2,'#75dece22');
    }
    if(round){
      for(let f of [.33,.66,.99])circle(cx,cy,width*f/2,'#76f0d26b');
      const phase=s.time*1.1;
      for(let j=0;j<20;j++){
        line(cx,cy,cx+width*.5*Math.cos(phase-j*.026),cy+width*.5*Math.sin(phase-j*.026),'rgba(95,236,163,'+(.34-.016*j)+')',2);
      }
    }
    // Rings are consecutive, including the final closing edge. One compound path.
    const outline=pathOfCoast();
    g.save();g.translate(X(0),Y(0));g.scale(scale,scale);
    g.fillStyle=round?'#346253':'#387363';g.fill(outline,'evenodd');
    g.strokeStyle=round?'#96f0b5':'#84d5a9';g.lineWidth=(round?1.05:1.45)/scale;g.stroke(outline);
    g.restore();
    g.beginPath();for(const [x,y] of coast.trail)g.lineTo(X(y),Y(x));
    g.strokeStyle=gold;g.setLineDash([5,4]);g.lineWidth=1.6;g.stroke();g.setLineDash([]);
    for(let i=0;i<3;i++)if(afloat(s,i))circle(X(markerY(i)),Y(markerX(i)),3,gold,true);
    if(!round){
      for(const [x,y,t] of [[11500,3300,'ZATOKA POMORSKA'],[7000,-3300,'Tarcze'],[2100,11000,'Międzyzdroje'],[-3500,-3500,'Świnoujście'],[-8700,6500,'Karsibór'],[-13600,1750,'ZALEW SZCZECIŃSKI']]){
        text(t,clampTo(X(y),cx-width/2+57,cx+width/2-57),Y(x),phone?9:12,paper);
      }
    }
    g.save();g.translate(X(s.y),Y(s.x));g.rotate(s.yaw);
    line(0,0,0,-(round?height*.23:16),paper,1.3);
    g.beginPath();g.moveTo(0,-9);g.lineTo(5,6);g.lineTo(0,4);g.lineTo(-5,6);g.closePath();g.fillStyle='white';g.fill();
    g.restore();g.restore();
  }
  if(map){
    rect(0,0,w,h,'#081e2b');
    const avail=Math.max(65,base-(short?22:55));
    const areaH=avail-15,areaW=Math.min(phone?w*.64:w*.54,areaH*24300/35700);
    if(!phone && !short && w>850){
      const x=w*.79;
      text('START',x,base*.29,11,gold,'left');
      text(labels[s.voyage],x,base*.29+23,15,paper,'left');
      text('SZYBKOŚĆ / KURS',x,base*.29+68,11,gold,'left');
      text(num(sog(s)/Knot,1)+' w.  /  '+num(heading(s))+'°',x,base*.29+91,15,paper,'left');
      text('TARCZE',x,base*.29+135,11,gold,'left');
      text(hitCount(s)+' / 3',x,base*.29+158,15,paper,'left');
    }
    const cx=phone?w*.34:w*.60,cy=(base-(phone?12:5))*.5+(short?4:22);
    const scale=Math.min(areaW/24300,areaH/35700);
    plot(cx,cy,24300*scale,35700*scale,3450,3300,scale,false);
    g.strokeStyle='#649297';g.lineWidth=1;
    g.strokeRect(cx-12150*scale,cy-17850*scale,24300*scale,35700*scale);
    if(!phone&&!short)text('ŚWINA   /   MAPA GRY',cx,30,14,mint);
  }
  if(camera===2&&!map&&!gun){
    for(let f of [0,.24,.76,1]){
      const x=w*f,xx=w*(f-.5)*1.13+w*.5;
      line(x,0,xx,h,ink,phone?10:21);line(x+4,0,xx+4,h,'#445760',phone?1:3)
    }
    rect(0,0,w,short?14:32,ink);
    const y=base-(short?12:phone?49:66);
    const grad=g.createLinearGradient(0,y,0,h);grad.addColorStop(0,'#50656a');grad.addColorStop(.12,'#233a42');grad.addColorStop(1,'#061923');
    rect(0,y,w,h-y,grad);
    if(!short){
      const size=phone?9:13;
      for(const [i,t] of [s.port,s.stbd].entries()){
        const x=w*(phone?.51:.41)+i*(phone?66:170);
        rect(x-29,y+7,phone?61:154,phone?40:51,'#071923');
        text((i?'P ':'L ')+signed(t*100,0)+'%',x+(phone?0:42),y+23,size,mint);
        const mid=x+(phone?0:46), k=phone?25:62;
        rect(mid-k,y+32,k*2,4,'#38505a');rect(mid,y+32,k*t,4,t<0?gold:mint);
        line(mid,y+30,mid,y+38,paper);
      }
      if(w>820)text('WAŁY   /   %',w*.32,y+35,12,paper);
    }
    if(!phone && w>780){
      rect(w/2-195,0,390,34,ink);
      for(let i=-4;i<=4;i++)text(String((Math.round(heading(s))+5*i+360)%360).padStart(3,'0'),w/2+i*43,20,13,i?paper:gold);
      line(w/2,24,w/2,34,gold,2);
    }
  }
  if(gun&&!map){
    const x=w/2,y=h*.5;
    for(const d of [-1,1]){
      line(x+d*7,y,x+d*31,y,'#07313b',3);line(x,y+d*7,x,y+d*23,'#07313b',3);
      line(x+d*7,y,x+d*31,y,gold,1.4);line(x,y+d*7,x,y+d*23,gold,1.4);
    }
    circle(x,y,2,gold,true);
    const hit=s.lastHit&&s.time-s.shotTime<.55;
    rect(x-51,y+31,102,24,ink);text(hit?'TRAFIENIE':signed(s.aim/Rad)+'°',x,y+47,12,hit?mint:gold);
    if(s.time-s.shotTime<.055)rect(0,0,w,h,'#ffb45029');
  }
  if(pan&&!map&&!gun){
    rect(w/2-54,base-104,108,24,ink);text('WIDOK '+signed(pan/Rad,0)+'°',w/2,base-88,11,gold);
  }
  if(gun&&!map&&(phone||short))return;
  const r=Math.max(32,Math.min(map&&!phone?158:phone?53:97,(base-57)*.43,phone?w*.15:w*.15));
  const cx=map?(phone?w-r-9:w*.17):r+15,cy=map&&!phone?base*.54:base-r-5;
  plot(cx,cy,2*r,2*r,s.x,s.y,r/radius,true);
  text('N',cx,cy-r+13,11,mint);
  rect(cx-28,cy+r-18,56,17,ink);text(radius+' m',cx,cy+r-6,10,mint);
}
