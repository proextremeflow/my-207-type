let gun=false, overview=false, factor=1, zoom=1, pan=0, radio=0, until=-1, radius=750;
let audio, heard=0, coastPath, ambient=null, operator=false;
// Free camera walking on deck: position in ship axes (x forward, y to port), head yaw and pitch.
let deck=null;
// Audio buses from the shell (volume settings); the plain destination before they exist.
const out=k=>window.buses?.[k]||audio.destination;
const DeckEye=4.35;
const deckKeys=['KeyW','KeyS','KeyA','KeyD','KeyU','KeyO'];

let heardFound=-100, heardClear=-100, heardGear=0, heardFault=0;
const compass=['N','NE','E','SE','S','SW','W','NW'];
const fromName=a=>compass[Math.round(((a/Rad)%360+360)%360/45)%8];
const gearNames=['Na pokładzie','Wystawianie','Wystawiony','Podnoszenie','Awaria'];
const missionNames=['Rejs swobodny','Wybrzeże','Pogarszająca się pogoda','Trałowanie, spokojnie','Trałowanie, sztorm','Ćwiczenie łączone','Piaskownica'];
const stepNames={1:['Punkt A na zachód od Międzyzdrojów','Punkt B przed wejściem do Świny','Wejście między falochronami','Port miejski w Świnoujściu'],
  2:['Wejście między falochronami','Osłona za Stawą Młyny'],5:['Rejon ćwiczeń na Zatoce Pomorskiej','Wykryj i zalicz cele ćwiczebne','Podnieś trał i wróć do portu']};
function objective(s){
  if(!s.mission)return '';
  if(s.phase===Complete)return 'Misja wykonana';
  if(s.mission===1||s.mission===2)return 'Punkt '+(s.step+1)+'/'+checkpointCount(s)+': '+stepNames[s.mission][s.step]+'  •  '+num(checkpointRange(s,s.step)/1852,1)+' Mm';
  if(s.mission===5&&s.step!==1)return stepNames[5][s.step]+'  •  '+num((s.step===0?norm2d(s.x-s.areaX,s.y-s.areaY):checkpointRange(s,0))/1852,1)+' Mm'+(s.step===2&&s.gear!==GearStowed?'  •  trał za burtą':'');
  return s.targets?'Cele ćwiczebne: wykryte '+foundCount(s)+', zaliczone '+clearedCount(s)+' z '+s.targets:'Piaskownica bez celów';
}
function weatherLine(s){
  return 'POGODA '+num(s.sea,1)+(Math.abs(s.seaGoal-s.sea)>.05?' → '+num(s.seaGoal,0):'')+' B  •  wiatr '+fromName(s.windFrom)+' '+num(windSpeed(s),0)+' m/s  •  fala '+num(waveHeight(s),1)+' m  •  widzialność '+num(visibility(s)/1000,1)+' km'+(s.randomWeather?'  •  losowa':'');
}
function hush(){if(ambient)for(const g of [ambient.wind,ambient.rain])g.gain.value=0;if(space)for(const v of [...space.engines,...space.wash,space.winch,space.port])v.g.gain.value=0}
function ambience(s){
  if(!audio)return;
  if(!ambient){
    const len=audio.sampleRate*2,buf=audio.createBuffer(1,len,audio.sampleRate),d=buf.getChannelData(0);
    let seed=1;for(let i=0;i<len;i++){seed=lcg(seed);d[i]=seed/1073741823.5-1}
    const src=audio.createBufferSource();src.buffer=buf;src.loop=true;
    const low=audio.createBiquadFilter();low.type='lowpass';low.frequency.value=420;
    const band=audio.createBiquadFilter();band.type='bandpass';band.frequency.value=2600;band.Q.value=.6;
    ambient={wind:audio.createGain(),rain:audio.createGain(),low,buffer:buf};
    ambient.wind.gain.value=ambient.rain.gain.value=0;
    src.connect(low);low.connect(ambient.wind);ambient.wind.connect(out('sea'));
    src.connect(band);band.connect(ambient.rain);ambient.rain.connect(out('sea'));
    src.start();
  }
  const t=audio.currentTime,gust=gustFactor(s);
  ambient.wind.gain.setTargetAtTime(.0012+.05*(s.sea/10)**1.6*gust,t,.4);
  ambient.low.frequency.setTargetAtTime(260+90*s.sea*gust,t,.4);
  ambient.rain.gain.setTargetAtTime((snowing(s)?.004:.035)*rainOf(s),t,.6);
}
function cues(s){
  if(s.foundTime!==heardFound){heardFound=s.foundTime;if(s.foundTime>0){tone(1250,.5,.05);tone(940,.7,.03)}}
  if(s.clearTime!==heardClear){heardClear=s.clearTime;if(s.clearTime>0){tone(48,1.4,.2,'sawtooth');tone(95,.9,.12,'triangle')}}
  if(s.gear!==heardGear){
    if(s.gear===GearDeploying||s.gear===GearRecovering)tone(180,.9,.05,'square');
    if(s.gear===GearStreamed||s.gear===GearStowed)tone(660,.25,.05);
    heardGear=s.gear;
  }
  if(s.faults!==heardFault){heardFault=s.faults;for(let i=0;i<3;i++)setTimeout(()=>tone(880,.16,.07,'square'),i*260)}
}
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
const seasonNames=['Wiosna','Lato','Jesień','Zima'];
function detailLevel(){return settings.quality==='low'?0:settings.quality==='medium'?1:2}
function portMessage(s){
  const en=settings.portEnglish, cue=portCue(s,world);
  const line=en?['Welcome to the islands.','Visibility '+(visibility(s)/1000).toFixed(1)+' km. Wind '+Math.round(windSpeed(s))+' m/s.',
    'Civil traffic nearby.','The harbour lights are in sight.','City quays ahead.','Welcome home. Voyage complete.','Quiet watch over the bay.']:
    ['Witamy na wyspach.','Widzialność '+num(visibility(s)/1000,1)+' km. Wiatr '+num(windSpeed(s),0)+' m/s.',
    'Ruch cywilny w pobliżu.','Widać światła portu.','Przed nami nabrzeża miasta.','Witamy w domu. Rejs zakończony.','Spokojny nasłuch nad zatoką.'];
  return 'VTS SIM · '+line[cue];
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
function tone(hz,duration,volume=.05,wave='sine',bus='ui'){
  if(!audio)return;
  const a=audio.createOscillator(),v=audio.createGain(),t=audio.currentTime;
  a.frequency.value=hz;a.type=wave;
  v.gain.setValueAtTime(volume,t);v.gain.exponentialRampToValueAtTime(.0001,t+duration);
  a.connect(v);v.connect(out(bus));a.start(t);a.stop(t+duration);
}
function initVoyage(preset){
  gun=preset===4&&!sim.mission;overview=operator=false;deck=null;factor=zoom=1;radio=pan=heard=0;until=-1;radius=750;
  heardFound=heardClear=-100;heardGear=heardFault=0;
  if(preset){
    if(!sim.mission&&!sim.coastalMode)embark(sim,preset);
    try{if(!audio&&window.AudioContext)audio=new AudioContext();audio?.resume()}catch{}
  }
  el('glass').hidden=el('nav').hidden=el('ops').hidden=!preset;
  el('rope').hidden=!!preset;
  const titles=preset?['SOG','Kurs','Log','Sonda SIM','Obrót']:['Prędkość','Kąt','Do celu','Dziób','Rufa'];
  document.querySelectorAll('#readings b').forEach((b,i)=>b.textContent=titles[i]);
  updateDeck();
}
function updateDeck(){
  const show=!!sim.voyage;
  for(const id of ['deck','gearKey','opsCam','gear'])el(id).hidden=!!sim.coastalMode;
  el('photoKey').hidden=!sim.coastalMode||!draw3d;
  el('credit').hidden=!(show&&(overview||!draw3d));
  el('fire').hidden=!(show&&gun&&!overview);
  el('guide').classList.toggle('aiming',!el('fire').hidden);
  el('fast').disabled=gun;
  el('scope').disabled=gun||overview||!draw3d;
  for(const [id,on] of [['deck',gun],['mapKey',overview],['scope',zoom>1],['fast',factor>1],['gearKey',sim.gear!==GearStowed],['opsCam',operator],['skyKey',!el('sky').hidden]])el(id).classList.toggle('lit',on);
  put('gearKey',sim.gear===GearStowed?'Trał':'Podnieś trał');
  put('fast','×'+factor+'  ·  H');put('ukf','UKF '+(radio+1));put('scope',zoom===1?'Lornetka':'Zoom ×'+zoom);
  put('deck',gun?'Schowaj 23 mm':'Działko 23 mm');
  put('mapKey',overview?'Wróć':'Mapa');
  put('view',gun||overview?'Powrót ↻':camera===4?'Sterówka ↻':camera===2?'Skrzydło ↻':'Z rufy ↻');
}
function onboard(key){
  if(!active||!sim.voyage||paused||sim.phase!==Sailing)return false;
  if(sim.coastalMode&&['KeyN','KeyG','Digit8','Digit4','BracketLeft','BracketRight'].includes(key))return true;
  if(sim.coastalMode&&key==='KeyJ'){enterPhoto();return true}
  if(sim.coastalMode&&key==='KeyL'){settings.portEnglish=!settings.portEnglish;save();instruments();return true}
  switch(key){
  case 'KeyG':
    controlsOff();gun=!gun;overview=operator=false;deck=null;pan=0;zoom=factor=1;break;
  case 'KeyN':if(sim.mission===7){dropObject(play,sim);break}toggleGear(sim);break;
  case 'BracketLeft':setPower(sim,sim.power-1);break;
  case 'BracketRight':if(sim.gearType===2)pulse(sim);else setPower(sim,sim.power+1);break;
  case 'Digit4':play.smokeOn=play.smokeOn?0:1;break;
  case 'Digit1':case 'Digit2':case 'Digit3':if(sim.mission!==8||play.stage!==1)return false;radioCall(play,sim,+key.at(-1));break;
  case 'Digit8':if(!draw3d)return false;gun=overview=false;deck=null;operator=!operator;pan=0;zoom=1;setView(operator?3:1);break;
  case 'Tab':controlsOff();overview=!overview;break;
  case 'KeyH':if(!gun)factor=factor===1?5:factor===5?20:1;break;
  case 'KeyB':radius=radius===750?2000:radius===2000?300:750;break;
  case 'KeyF':if(!gun&&!overview)zoom=zoom===1?2:zoom===2?4:1;break;
  case 'KeyK':radio=(radio+1)%3;until=-1;tone(650,.13,.05,'sine','radio');break;
  case 'KeyI':until=sim.time+factor*8;tone(890,.25,.05,'sine','radio');tone(458,.28,.03,'sine','radio');break;
  case 'KeyY':pan=0;zoom=1;if(deck){deck.yaw=0;deck.pitch=-.05}break;
  case 'Digit7':if(!draw3d)return false;controlsOff();deck=deck?null:{x:-12,y:0,yaw:0,pitch:-.05};gun=overview=operator=false;pan=0;zoom=1;if(deck)setView(1);break;
  case 'KeyU':case 'KeyO':if(deck)return false;if(!gun)pan=clampTo(pan+(key==='KeyU'?-1:1)*30*Rad,-Math.PI,Math.PI);break;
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
  const msg=['Widoczność '+num(visibility(s)/1000,0)+' km. Próba łączności zakończona.',
    s.sea>.05?'Wiatr '+fromName(s.windFrom)+' '+num(windSpeed(s),0)+' m/s, stan '+num(s.sea,0)+'. Fala '+num(waveHeight(s),1)+' m.':(s.wind?'Wiatr 4 m/s z zachodu.':'Bez wiatru. Woda spokojna.'),
    s.gear===GearFault?'Trał w awarii. Podnieść na pokład.':'Załoga na stanowiskach.'];
  let step='UKF '+(radio+1)+' · '+channels[radio]+'   /   '+(s.time<until?msg[radio]:'Nasłuch');
  let hint=innerWidth>810?'W/S  maszyny   ·   A/D  ster   ·   V  widok   ·   Tab  mapa   ·   G  działko   ·   P  wszystkie klawisze':
    'Przesunięcie palcem obraca widok. Pauza pokazuje skróty.';
  if(s.mission&&!gun&&!overview){
    step=missionNames[s.mission]+'  •  '+Math.round(100*missionProgress(s))+'%';
    hint=objective(s);
  }
  if(s.coastalMode){
    if(s.time>=until)step=portMessage(s);
    hint='J zdjęcie · F lornetka · V kamera · L PL/EN · Pogoda zmienia porę roku';
    put('rate',seasonNames[seasonOf(s)]+' · '+clockText(s.clock)+' · '+num(airTemperature(s),0)+' °C');
  }
  if(overview){
    step='Mapa gry  /  północ u góry';
    hint=s.coastalMode===2?'Turkusowy punkt wyznacza kolejny cel nocnego rejsu.':'Żółta linia prowadzi na zalew. Przycisk Radar zmienia skalę lokalną.';
  }else if(gun && s.time>=until){
    step='2 × 23 mm   /   '+(s.targets?'cele '+clearedCount(s)+' z '+s.targets:hitCount(s)+' z 3');
    hint='J / L lub strzałki  obrót   ·   Spacja lub LPM  ogień   ·   G  wyjście';
    if(hitCount(s)===3){step='3 / 3  •  Wszystkie tarcze trafione';hint='R   Powtórz    ·    G   Wróć do rejsu'}
    else if(s.targets&&foundCount(s)>clearedCount(s))hint='Cel ćwiczebny na powierzchni. Przechył zmienia kierunek strzału, obserwuj celownik.';
    else if(s.targets)hint='Brak celów na powierzchni. Trał (N) wykrywa je za rufą.';
    else if(s.voyage!==4 && Math.hypot(s.x-4000,s.y+3400)>250)hint='Tarcze są na otwartym morzu. Menu → 4. Strzał przyciskiem Ogień.';
  }
  if(heard!==s.shots){
    heard=s.shots;tone(73,.24,.13,'sawtooth');tone(160,.11,.08,'triangle');
    if(s.lastHit)tone(990,.32,.045);
  }
  put('step',step);put('hint',hint);
  put('wx',weatherLine(s));
  put('goal',s.mission?objective(s):s.targets?'':'Rejs swobodny  •  '+num(s.dist/1852,1)+' Mm');
  el('bar').style.width=Math.round(100*missionProgress(s))+'%';
  el('bar').parentElement.hidden=!s.mission;
  if(s.coastalMode===2){
    put('goal',isNight(s)?'Powrót · '+(homeGate(s)+1)+'/4 · '+num(homeDistance(s),0)+' m · '+num(homeCourse(s),0)+'°':'Punkty są aktywne po zmroku');
    if(play.shoal||play.zone)put('goal','Zawróć · '+Math.ceil(play.shoal?play.shoalLeft:play.zoneLeft)+' s');
  }
  if(s.coastalMode===1)put('goal','Pocztówka ze Świnoujścia · '+regionName(s));
  put('gear','TRAŁ  '+gearNames[s.gear]+(s.gear!==GearStowed?'  •  długość '+Math.round(100*s.gearOut)+'%  •  napięcie '+Math.round(100*s.tension)+'%':'')+(s.gear===GearStreamed&&Math.abs(s.u)<1?'  •  za wolno':''));
  el('gear').className=s.gear===GearFault?'warn':s.tension>1?'gold':'';
  el('strain').style.width=Math.round(100*s.strain)+'%';
  el('strainTrack').hidden=s.gear===GearStowed;
  const giving=[...world.cgive].some(v=>v>0);
  put('left',(s.targets?'Pozostało '+(s.targets-clearedCount(s))+' z '+s.targets:'')+(giving?(s.targets?'  •  ':'')+'Jednostka cywilna ustępuje drogi':'')+(world.contacts?'  •  KONTAKT z jednostką cywilną: '+world.contacts:''));
  ambience(s);cues(s);spatial(s);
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
  if(!map&&camera){
    // Wipers in the bridge view clear most of the streaks.
    const rain=Math.round(quality().rain*rainOf(s)*(inBridge()&&bridge.wipers>0?.25:1)),slant=clampTo(Math.sin(s.windFrom-s.yaw-(gun?s.aim:pan))*.6,-.6,.6);
    const snow=snowing(s);
    g.strokeStyle='#c9dde6'+(rain>0?'55':'00');g.lineWidth=snow?2:1;g.beginPath();
    for(let i=0;i<rain;i++){
      const x=(i*97.31+s.time*41*(1+i%3))%(w+80)-40,y=(i*53.7+s.time*(snow?25+8*(i%5):620+97*(i%5)))%(h+40)-20;
      g.moveTo(x,y);g.lineTo(x+slant*(snow?3:18),y+(snow?2:18));
    }
    g.stroke();
    bridgeOverlay(g);
    if(seasonOf(s)===2&&s.x<-510&&s.x>-2500&&s.y<0&&s.y>-3200){
      for(let j=0;j<quality().spray;j++){
        g.fillStyle=j%2?'#be7d39bf':'#e5ac4ba3';
        g.fillRect((s.time*46+j*176)%w,(s.time*29+57*j+6*Math.sin(s.time+j))%h,4,2);
      }
    }
    if(clean)return;
  }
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
    for(let i=0;i<3;i++)if(!s.coastalMode&&afloat(s,i))circle(X(markerY(i)),Y(markerX(i)),3,gold,true);
    if(s.targets){
      const a=s.areaHalf*scale;
      g.setLineDash([4,4]);g.strokeStyle=gold;g.lineWidth=1;g.strokeRect(X(s.areaY)-a,Y(s.areaX)-a,2*a,2*a);g.setLineDash([]);
      for(let i=0;i<s.targets;i++){
        if(!isFound(s,i))continue;
        const tx=X(targetY(s,i)),ty=Y(targetX(s,i));
        if(isCleared(s,i)){line(tx-3,ty-3,tx+3,ty+3,'#8aa',1.4);line(tx-3,ty+3,tx+3,ty-3,'#8aa',1.4)}else circle(tx,ty,4,'#ff7b3a',true);
      }
    }
    if(s.coastalMode===2)circle(X(HomeY[homeGate(s)]),Y(HomeX[homeGate(s)]),7,mint);
    const cp=s.mission===1||s.mission===2?s.step:s.mission===5&&s.step===2?0:-1;
    if(cp>=0&&s.phase===Sailing){
      const cx2=X(checkpointY(s,cp)),cy2=Y(checkpointX(s,cp));
      g.beginPath();g.moveTo(cx2,cy2-7);g.lineTo(cx2+7,cy2);g.lineTo(cx2,cy2+7);g.lineTo(cx2-7,cy2);g.closePath();g.strokeStyle=mint;g.lineWidth=2;g.stroke();
    }
    if(round&&s.gear!==GearStowed){
      const pts=[[-40,-55],[-30-190*s.gearOut,-55],[-30-190*s.gearOut,55],[-40,55]].map(([a,b])=>[X(pointY(s,a,b)),Y(pointX(s,a,b))]);
      g.beginPath();pts.forEach(([x,y],i)=>i?g.lineTo(x,y):g.moveTo(x,y));g.closePath();
      g.fillStyle=s.gear===GearFault?'#ff4a3a30':'#ffbe6230';g.fill();
    }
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
      const tourism=s.coastalMode===1,night=s.coastalMode===2;
      text(tourism?'PORA ROKU':night?'PUNKTY TRASY':'TARCZE',x,base*.29+135,11,gold,'left');
      text(tourism?seasonNames[seasonOf(s)]:night?s.step+' / '+HomeGates:hitCount(s)+' / 3',x,base*.29+158,15,paper,'left');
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
    const f=Math.min(3.9,2.18*w/h),x=w/2+Math.tan(gunSway(s))*f/(w/h)*w/2,y=h*.5;
    for(const d of [-1,1]){
      line(x+d*7,y,x+d*31,y,'#07313b',3);line(x,y+d*7,x,y+d*23,'#07313b',3);
      line(x+d*7,y,x+d*31,y,gold,1.4);line(x,y+d*7,x,y+d*23,gold,1.4);
    }
    circle(x,y,2,gold,true);
    const hit=s.lastHit&&s.time-s.shotTime<.55;
    const label=hit?(s.lastHit===2?'CEL ZALICZONY':'TRAFIENIE'):signed(s.aim/Rad)+'°';
    rect(x-66,y+31,132,24,ink);text(label,x,y+47,12,hit?mint:gold);
    if(s.time-s.shotTime<.055)rect(0,0,w,h,'#ffb45029');
  }
  if(pan&&!map&&!gun&&!(typeof attract!=='undefined'&&attract)){
    rect(w/2-54,base-104,108,24,ink);text('WIDOK '+signed(pan/Rad,0)+'°',w/2,base-88,11,gold);
  }
  if(gun&&!map&&(phone||short))return;
  const r=Math.max(32,Math.min(map&&!phone?158:phone?53:97,(base-57)*.43,phone?w*.15:w*.15));
  const cx=map?(phone?w-r-9:w*.17):r+15,cy=map&&!phone?base*.54:base-r-5;
  plot(cx,cy,2*r,2*r,s.x,s.y,r/radius,true);
  text('N',cx,cy-r+13,11,mint);
  rect(cx-28,cy+r-18,56,17,ink);text(radius+' m',cx,cy+r-6,10,mint);
}

// Spatial sound, all generated in the browser from noise and oscillators: no recorded samples.
// Sources sit on the ship (engines, bow wash, stern winch, gun, hull creak) and on the shore
// (harbour rumble). Positions use renderer axes: north, west, up. The listener follows the camera.
let space=null,heardShot=-1,lastRoll=0,creakAt=0;
const Harbour=[-1650,180,4];
function spatial(s){
  if(!audio||!ambient||!s.voyage)return;
  if(!space){
    const noise=audio.createBufferSource();noise.buffer=ambient.buffer;noise.loop=true;noise.start();
    const panner=(ref,roll,bus='equip')=>{const p=audio.createPanner();p.panningModel='HRTF';p.distanceModel='inverse';p.refDistance=ref;p.rolloffFactor=roll;p.connect(out(bus));return p};
    const voice=(ref,roll,bus)=>{const g=audio.createGain();g.gain.value=0;const p=panner(ref,roll,bus);g.connect(p);return {g,p}};
    space={noise,panner,engines:[],wash:[]};
    for(const side of [1,-1]){
      const v=voice(6,1,'engines'),hum=audio.createOscillator(),buzz=audio.createOscillator(),low=audio.createBiquadFilter();
      hum.type='sawtooth';buzz.type='square';low.type='lowpass';low.frequency.value=320;
      const mix=audio.createGain();mix.gain.value=.3;buzz.connect(mix);mix.connect(low);hum.connect(low);low.connect(v.g);
      hum.start();buzz.start();space.engines.push({...v,hum,buzz,low,side});
    }
    for(const side of [1,-1]){
      const v=voice(8,1,'sea'),band=audio.createBiquadFilter();band.type='bandpass';band.frequency.value=700;band.Q.value=.7;
      noise.connect(band);band.connect(v.g);space.wash.push({...v,band,side});
    }
    const winch=voice(5,1.2),whine=audio.createOscillator();whine.type='square';whine.frequency.value=92;
    const soft=audio.createBiquadFilter();soft.type='lowpass';soft.frequency.value=900;whine.connect(soft);soft.connect(winch.g);whine.start();
    space.winch={...winch,whine};
    const port=voice(300,.6,'sea'),rumble=audio.createBiquadFilter();rumble.type='lowpass';rumble.frequency.value=140;
    noise.connect(rumble);rumble.connect(port.g);port.p.positionX.value=Harbour[0];port.p.positionY.value=Harbour[1];port.p.positionZ.value=Harbour[2];
    space.port=port;
  }
  const t=audio.currentTime,c=Math.cos(s.yaw),sn=Math.sin(s.yaw);
  const at=(p,x,y,z)=>{p.positionX.setTargetAtTime(s.x+c*x-sn*y,t,.05);p.positionY.setTargetAtTime(-s.y-sn*x-c*y,t,.05);p.positionZ.setTargetAtTime(z+s.heave,t,.05)};
  const cam=window.lastCam;
  if(cam){
    const L=audio.listener;
    if(L.positionX){
      L.positionX.setTargetAtTime(cam.eye[0],t,.03);L.positionY.setTargetAtTime(cam.eye[1],t,.03);L.positionZ.setTargetAtTime(cam.eye[2],t,.03);
      L.forwardX.setTargetAtTime(cam.front[0],t,.03);L.forwardY.setTargetAtTime(cam.front[1],t,.03);L.forwardZ.setTargetAtTime(cam.front[2],t,.03);
      L.upX.setTargetAtTime(cam.up[0],t,.03);L.upY.setTargetAtTime(cam.up[1],t,.03);L.upZ.setTargetAtTime(cam.up[2],t,.03);
    }
  }
  const muted=paused||!active?0:1;
  for(const e of space.engines){
    const n=Math.abs(e.side>0?s.port:s.stbd);
    at(e.p,-12,1.6*e.side,1);
    e.hum.frequency.setTargetAtTime(28+62*n,t,.3);e.buzz.frequency.setTargetAtTime(56+124*n,t,.3);
    e.low.frequency.setTargetAtTime(220+500*n,t,.3);
    e.g.gain.setTargetAtTime(muted*(.02+.06*n),t,.25);
  }
  const speed=Math.min(1,Math.abs(s.u)/6),sea=s.sea/10;
  for(const w of space.wash){
    at(w.p,13,3.4*w.side,0);
    w.band.frequency.setTargetAtTime(450+700*speed+300*sea,t,.4);
    w.g.gain.setTargetAtTime(muted*(.004+.05*speed+.07*sea*sea*shelter(s)),t,.35);
  }
  at(space.winch.p,-17,0,2.5);
  const winching=s.gear===GearDeploying||s.gear===GearRecovering;
  space.winch.g.gain.setTargetAtTime(muted*(winching?.03:0),t,.2);
  space.winch.whine.frequency.setTargetAtTime(winching?84+10*Math.sin(s.time*3):84,t,.2);
  const near=Math.hypot(s.x-Harbour[0],-s.y-Harbour[1]);
  space.port.g.gain.setTargetAtTime(muted*(seasonOf(s)===3?.18:.6)*(near<6000?1:0),t,1);
  if(s.shotTime!==heardShot){
    heardShot=s.shotTime;
    if(s.shotTime>0&&muted){
      const g=audio.createGain(),p=space.panner(8,1),f=audio.createBiquadFilter(),src=audio.createBufferSource();
      src.buffer=ambient.buffer;f.type='lowpass';f.frequency.value=1400;src.connect(f);f.connect(g);g.connect(p);
      at(p,11.5,0,4);g.gain.setValueAtTime(.5,t);g.gain.exponentialRampToValueAtTime(.001,t+.35);src.start(t,Math.random());src.stop(t+.4);
    }
  }
  // Gull calls from the nearest flying bird, and horn signals from the civilian vessel that sounded.
  const eye=window.lastCam?.eye;
  if(muted&&eye&&s.time>(space.callAt||0)){
    space.callAt=s.time+gullInterval(s)+5*((s.time*5.13)%1);
    let best=-1,bd=220;
    for(let i=0;i<visibleGulls(s,detailLevel());i++){if(world.bmode[i]>=1)continue;const d=Math.hypot(world.bx[i]-eye[0],-world.by[i]-eye[1],world.bz[i]-eye[2]);if(d<bd){bd=d;best=i}}
    if(best>=0){
      const o=audio.createOscillator(),g=audio.createGain(),f=audio.createBiquadFilter(),p=space.panner(10,1.2,'sea');
      const hz=1500+500*((best*0.37)%1),calls=1+(best%3);
      o.type='sawtooth';f.type='bandpass';f.frequency.value=hz;f.Q.value=3;
      p.positionX.value=world.bx[best];p.positionY.value=-world.by[best];p.positionZ.value=world.bz[best];
      o.connect(f);f.connect(g);g.connect(p);g.gain.setValueAtTime(0,t);
      for(let c=0;c<calls;c++){const t0=t+c*.32;o.frequency.setValueAtTime(hz*1.25,t0);o.frequency.exponentialRampToValueAtTime(hz*.62,t0+.26);g.gain.setValueAtTime(.05,t0+.01);g.gain.exponentialRampToValueAtTime(.001,t0+.28)}
      o.start(t);o.stop(t+calls*.32+.1);
    }
  }
  if(world.horns!==space.horns){
    const fresh=world.horns>(space.horns||0);space.horns=world.horns;
    let k=0;for(let j=1;j<MaxCivil;j++)if(world.chorn[j]>world.chorn[k])k=j;
    if(fresh&&muted){
      const fog=visibility(s)<1000,blasts=fog?1:5,len=fog?(k===0?5:2):.6;
      const p=space.panner(40,.8);p.positionX.value=world.cx[k];p.positionY.value=-world.cy[k];p.positionZ.value=12;
      for(const hz of k===0?[98,147]:[180,270]){
        const o=audio.createOscillator(),g=audio.createGain();o.type='sawtooth';o.frequency.value=hz;
        const f=audio.createBiquadFilter();f.type='lowpass';f.frequency.value=900;o.connect(f);f.connect(g);g.connect(p);g.gain.setValueAtTime(0,t);
        for(let b=0;b<blasts;b++){const t0=t+b*(len+.5);g.gain.linearRampToValueAtTime(.09,t0+.05);g.gain.setValueAtTime(.09,t0+len);g.gain.linearRampToValueAtTime(0,t0+len+.08)}
        o.start(t);o.stop(t+blasts*(len+.5)+.2);
      }
    }
  }
  // Structural creak when the hull rolls quickly, placed amidships.
  const rate=Math.abs(s.roll-lastRoll)/Math.max(1e-3,1/60);lastRoll=s.roll;
  if(muted&&rate>.06&&s.time>creakAt){
    creakAt=s.time+1.5+2*((s.time*7.31)%1);
    const o=audio.createOscillator(),g=audio.createGain(),p=space.panner(4,1.4);
    o.type='sawtooth';o.frequency.setValueAtTime(70+40*((s.time*3.7)%1),t);o.frequency.linearRampToValueAtTime(52,t+.6);
    const f=audio.createBiquadFilter();f.type='bandpass';f.frequency.value=380;f.Q.value=6;
    o.connect(f);f.connect(g);g.connect(p);at(p,-2,0,4);
    g.gain.setValueAtTime(0,t);g.gain.linearRampToValueAtTime(.05*Math.min(1,rate*4),t+.08);g.gain.exponentialRampToValueAtTime(.001,t+.7);
    o.start(t);o.stop(t+.75);
  }
}

// Walk the deck. The walkable area is a simplified outline of the main deck measured from the
// ship mesh: the deckhouse (x -7.5 to 8.8) is passed on the side walkways, the bow narrows.
function deckBounds(x){return x>14?Math.max(.6,3.1-(x-14)*.45):3.1}
const House=[-7.5,8.8],Walkway=2.5;
function deckStep(seconds){
  if(!deck)return;
  const walk=(held.has('KeyW')?1:0)-(held.has('KeyS')?1:0),turn=(held.has('KeyD')?1:0)-(held.has('KeyA')?1:0)+(held.has('KeyO')?1:0)-(held.has('KeyU')?1:0);
  deck.yaw=((deck.yaw+(turn*1.6+pad.look*1.8)*seconds+3*Math.PI)%(2*Math.PI))-Math.PI;
  const step=walk*1.4*seconds+pad.helm*0;
  deck.x=clampTo(deck.x+Math.cos(deck.yaw)*step,-19,17);
  const half=deckBounds(deck.x);
  const y=clampTo(deck.y-Math.sin(deck.yaw)*step,-half,half);
  const inHouse=x=>x>House[0]&&x<House[1];
  if(inHouse(deck.x)&&Math.abs(y)<Walkway){
    // Blocked by the deckhouse: keep to the walkway on the current side, or step back out of it.
    if(Math.abs(deck.y)>=Walkway)deck.y=Math.sign(deck.y)*Walkway;
    else deck.x=deck.x-Math.cos(deck.yaw)*step;
  }else deck.y=y;
}
