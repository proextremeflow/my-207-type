// The camera borrows the last rendered pose. Only render time advances while it is open.
let photo=null;
const lens=document.createElement('div');
lens.id='lens';lens.hidden=true;document.body.appendChild(lens);
lens.innerHTML='<div>WASD · Q/E wysokość · strzałki lub przeciągnięcie · Shift szybciej</div>'+
  '<label>Kąt <input id="fov" type="range" min="18" max="105"><output id="fovOut"></output></label>'+
  '<label>EV <input id="ev" type="range" min="-3" max="3" step=".1"><output id="evOut"></output></label>'+
  '<div><button data-lens="KeyW">↑</button> <button data-lens="KeyS">↓</button> <button data-lens="KeyE">+ wys.</button> <button data-lens="KeyQ">− wys.</button> '+
  '<button id="takePhoto">Zapisz PNG</button> <button id="closePhoto">Wróć</button></div>';
function enterPhoto(){
  if(!draw3d||!window.lastCam||!sim.coastalMode||paused||!active||photo||attract)return;
  const {eye,front}=window.lastCam;
  controlsOff();drag=null;
  photo={eye:[...eye],yaw:Math.atan2(-front[1],front[0]),pitch:Math.asin(front[2]),keys:new Set(),overview,clean};
  overview=false;clean=true;lens.hidden=false;el('sky').hidden=true;
  document.body.classList.add('clean','photograph');
  el('fov').value=54;el('ev').value=0;
  photoControls();draw();
}
function photoControls(){
  photo.fov=+el('fov').value;photo.ev=+el('ev').value;
  put('fovOut',photo.fov+'°');put('evOut',photo.ev.toFixed(1));
}
function leavePhoto(){
  if(!photo)return;
  ({overview,clean}=photo);
  photo=null;lens.hidden=true;
  document.body.classList.remove('photograph');document.body.classList.toggle('clean',clean);
  last=performance.now();controlsOff();updateDeck();draw();
}
function photoFrame(t){
  const k=photo.keys,dt=clampTo((t-last)/1000,0,.1);last=t;
  const axis=(a,b)=>Number(k.has(a))-Number(k.has(b));
  const dist=dt*(k.has('ShiftLeft')?64:12);
  const a=dist*axis('KeyW','KeyS'),b=dist*axis('KeyD','KeyA');
  photo.yaw+=dt*axis('ArrowRight','ArrowLeft');
  photo.pitch=clampTo(photo.pitch+dt*axis('ArrowUp','ArrowDown'),-1.54,1.54);
  const c=Math.cos(photo.yaw),s=Math.sin(photo.yaw),p=photo.eye;
  p[0]+=a*c-b*s;p[1]-=a*s+b*c;
  p[2]=clampTo(p[2]+dist*axis('KeyE','KeyQ'),1,220);
  const r=Math.hypot(p[0]-sim.x,p[1]+sim.y);
  if(r>600){p[0]=sim.x+(p[0]-sim.x)*600/r;p[1]=-sim.y+(p[1]+sim.y)*600/r}
  draw();
}
function capturePhoto(){
  if(!photo)return;
  draw(); // Copy WebGL before the browser discards its back buffer.
  const ocean=el('ocean'),out=document.createElement('canvas');
  out.width=ocean.width;out.height=ocean.height;
  const g=out.getContext('2d');g.drawImage(ocean,0,0);g.drawImage(el('glass'),0,0,out.width,out.height);
  g.fillStyle='#061522ba';g.fillRect(0,out.height-18,238,18);
  g.font='11px sans-serif';g.fillStyle='white';g.fillText('© OpenStreetMap contributors · ODbL 1.0',6,out.height-5);
  out.toBlob(blob=>{
    if(!blob){put('takePhoto','Błąd zapisu');return}
    const link=document.createElement('a');link.download='Swinoujscie-'+Date.now()+'.png';
    link.href=URL.createObjectURL(blob);link.click();setTimeout(()=>URL.revokeObjectURL(link.href),10000);
  },'image/png');
}
el('photoKey').onclick=enterPhoto;el('takePhoto').onclick=capturePhoto;el('closePhoto').onclick=leavePhoto;
el('fov').oninput=el('ev').oninput=photoControls;
for(const b of lens.querySelectorAll('[data-lens]')){
  b.onpointerdown=e=>{e.preventDefault();b.setPointerCapture(e.pointerId);photo.keys.add(b.dataset.lens)};
  b.onlostpointercapture=()=>photo?.keys.delete(b.dataset.lens);
}
window.addEventListener('keydown',e=>{
  if(!photo)return;
  e.stopImmediatePropagation();
  if(e.code==='Tab')return;
  e.preventDefault();
  if(e.code==='Escape'||e.code==='KeyJ'){if(!e.repeat)leavePhoto()}
  else if(e.code==='Enter'){if(!e.repeat)capturePhoto()}
  else photo.keys.add(e.code);
},true);
window.addEventListener('keyup',e=>{if(photo){photo.keys.delete(e.code);e.stopImmediatePropagation()}},true);
window.addEventListener('blur',()=>photo?.keys.clear());
el('scene').addEventListener('pointerdown',e=>{
  if(!photo)return;
  e.stopImmediatePropagation();e.target.setPointerCapture(e.pointerId);
  photo.drag=[e.clientX,e.clientY,photo.yaw,photo.pitch];
},true);
el('scene').addEventListener('pointermove',e=>{
  if(!photo?.drag||!e.target.hasPointerCapture(e.pointerId))return;
  const [x,y,a,b]=photo.drag;
  photo.yaw=a+(x-e.clientX)*.004;photo.pitch=clampTo(b+(e.clientY-y)*.004,-1.54,1.54);
},true);
