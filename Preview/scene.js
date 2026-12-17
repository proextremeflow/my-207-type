// The same little-endian P207 stream is consumed by HarborGame.cpp.
// World for WebGL is right-handed, so y and heading are negated on display.
const sub=(a,b)=>a.map((v,i)=>v-b[i]);
const cross=(a,b)=>[a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]];
const unit=a=>a.map(v=>v/(Math.hypot(...a)||1));
function fit(canvas){
  const r=Math.min(devicePixelRatio||1,1.65), w=Math.max(2,Math.round(canvas.clientWidth*r)), h=Math.max(2,Math.round(canvas.clientHeight*r));
  if(canvas.width!==w||canvas.height!==h){canvas.width=w;canvas.height=h}
  return [w,h];
}
function graphics(){
  const cv=el('ocean');
  const gl=cv.getContext('webgl',{antialias:true,alpha:false});
  if(!gl)return null;
  const program=gl.createProgram();
  function shader(kind,src){
    const sh=gl.createShader(kind);
    gl.shaderSource(sh,src);gl.compileShader(sh);
    if(!gl.getShaderParameter(sh,gl.COMPILE_STATUS))throw Error(gl.getShaderInfoLog(sh));
    gl.attachShader(program,sh);
  }
  shader(gl.VERTEX_SHADER,`
    attribute vec3 pos,nor,col;
    uniform vec3 eye,right,up,front,boat;
    uniform vec2 projection;
    uniform float kind;
    varying vec3 tint,world,n;
    varying float dist;
    void main(){
      vec3 p=pos; n=nor; tint=col;
      if(kind==1.){
        float c=cos(boat.z),s=sin(boat.z);
        mat2 r=mat2(c,s,-s,c);
        p.xy=r*p.xy+boat.xy;
        n.xy=r*n.xy;
      }
      world=p;
      vec3 d=p-eye;
      dist=dot(d,front);
      gl_Position=vec4(vec2(dot(d,right),dot(d,up))*projection,dist*1.00022-.24,dist);
    }`);
  shader(gl.FRAGMENT_SHADER,`
    precision highp float;
    varying vec3 world,n,tint;
    varying float dist;
    uniform vec3 eye,boat;
    uniform float kind,clock,speed;
    float hash(vec2 p){return fract(sin(dot(mod(p,1000.),vec2(71.1,29.7)))*4375.541);}
    float noise(vec2 p){
      vec2 i=floor(p),f=fract(p); f=f*f*(3.-2.*f);
      return mix(mix(hash(i),hash(i+vec2(1.,0.)),f.x),
                 mix(hash(i+vec2(0.,1.)),hash(i+vec2(1.)),f.x),f.y);
    }
    void main(){
      vec3 sun=normalize(vec3(.58,.52,.71));
      vec3 e=normalize(eye-world);
      vec3 color;
      if(kind==2.){
        vec2 st=world.xy;
        float t=clock*.49;
        float wave=noise(st*vec2(.73,3.8)+t)+.51*noise(st.yx*vec2(6.6,1.85)-t)+.28*noise(st*vec2(3.1,20.)+t);
        vec3 normal=normalize(vec3(.04*sin(st.x*2.+t)+.14*(wave-.84),.31*(wave-.89),1.));
        float fres=pow(max(0.,1.-dot(e,normal)),3.);
        color=mix(vec3(.036,.235,.31),vec3(.39,.65,.71),.19*wave+.73*fres);
        color+=vec3(.95,.9,.74)*pow(max(0.,dot(normal,normalize(e+sun))),104.);
        vec2 v=world.xy-boat.xy;
        float c=cos(boat.z),s=sin(boat.z);
        v=mat2(c,-s,s,c)*v;
        float shadow=1.-smoothstep(.72,1.18,length((v+vec2(1.7,1.62))/vec2(22.,6.)));
        color*=1.-.52*shadow;
        color*=.68+.32*smoothstep(0.,3.4,world.y);
        float wake=1.-smoothstep(.36,1.,abs(abs(v.y)-2.4+.12*(v.x+19.)));
        wake*=smoothstep(-40.,-18.,v.x)*(1.-smoothstep(-19.,-15.,v.x));
        color+=vec3(.50,.6,.58)*wake*min(1.,abs(speed)*.6)*smoothstep(.6,1.42,wave);
      }else{
        vec3 normal=normalize(n);
        float d=max(0.,dot(normal,sun));
        color=tint*(vec3(.52,.64,.74)+.12*normal.z+vec3(.55,.45,.32)*d);
        color+=.085*pow(max(0.,dot(normal,normalize(e+sun))),21.);
        color*=.72+.28*smoothstep(0.,1.,world.z);
      }
      float mist=1.-exp(-.000017*dist*dist);
      gl_FragColor=vec4(mix(color,vec3(.71,.81,.84),mist),1.);
    }`);
  gl.linkProgram(program);
  if(!gl.getProgramParameter(program,gl.LINK_STATUS))throw Error(gl.getProgramInfoLog(program));
  gl.useProgram(program);
  const a=['pos','nor','col'].map(name=>gl.getAttribLocation(program,name));
  const uni=Object.fromEntries(['eye','right','up','front','boat','projection','kind','clock','speed'].map(name=>[name,gl.getUniformLocation(program,name)]));
  const tri=(arr,p,q,r,tint)=>{
    const normal=unit(cross(sub(q,p),sub(r,p)));
    for(const v of [p,q,r])arr.push(...v,...normal,...tint)
  };
  function loadShip(){
    const buf=Uint8Array.from(atob(rawMesh),ch=>ch.charCodeAt(0));
    const data=new DataView(buf.buffer);
    let at=8,arr=[];
    if(data.getUint32(0,true)!==0x37303250)throw Error('P207');
    const point=()=>{let p=[0,2,4].map(o=>data.getInt16(at+o,true)*.001);at+=6;return p};
    for(let i=0;i<data.getUint32(4,true);i++){
      const rgb=[0,1,2].map(j=>buf[at+j]/255),n=data.getUint32(at+4,true);at+=8;
      for(let j=0;j<n;j++)tri(arr,point(),point(),point(),rgb);
    }
    return arr;
  }
  function box(arr,x,y,z,l,w,h,col){
    const p=[];
    for(let i=0;i<8;i++)p.push([x+(i&1?1:-1)*l/2,y+(i&2?1:-1)*w/2,z+(i&4?1:-1)*h/2]);
    for(const [a,b,c,d] of [[0,2,3,1],[4,5,7,6],[1,3,7,5],[2,0,4,6],[3,2,6,7],[0,1,5,4]]){
      tri(arr,p[a],p[b],p[c],col);tri(arr,p[a],p[c],p[d],col)
    }
  }
  function cable(arr,p,q,r,color){
    let axis=unit(sub(q,p)),u=unit(cross(axis,Math.abs(axis[2])<.9?[0,0,1]:[0,1,0])),v=cross(axis,u);
    function edge(start,k){return start.map((x,i)=>x+r*(Math.cos(k)*u[i]+Math.sin(k)*v[i]))}
    for(let i=0;i<6;i++){
      const a=i*Math.PI/3,b=(i+1)*Math.PI/3;
      tri(arr,edge(p,a),edge(p,b),edge(q,b),color);tri(arr,edge(q,b),edge(q,a),edge(p,a),color);
    }
  }
  const pier=[],water=[],sunny=[1,.72,.24],rubber=[.10,.15,.18],chalk=[.89,.91,.86],grey=[.43,.5,.53];
  box(water,0,0,-.8,1300,1300,1.6,[0,0,0]);
  const solid=(...args)=>box(pier,...args);
  solid(0,-16.3,.57,235,32,1.46,grey);
  solid(0,-.16,.52,235,.32,1.08,rubber);
  solid(0,-1.62,1.315,45,.11,.025,sunny);
  solid(0,-2.36,1.33,.23,4.2,.03,chalk);
  for(let j=-22;j<=22;j++){
    const x=5*j;
    solid(x,-.17,.92,.62,.34,1,rubber);
    solid(x,-.42,1.356,2.4,.28,.112,j%2?rubber:sunny);
    solid(x,-7.8,1.309,.025,14,.014,[.26,.31,.32]);
    if(j%2===0)solid(x,-6.8,1.325,4,.13,.02,chalk);
  }
  for(const sign of [-1,1]){
    let x=sign*Bollard;
    solid(x,-PierY,1.56,.45,.42,.55,rubber);solid(x,-PierY,1.87,.70,.55,.16,sunny);
    solid(sign*22.5,-2.4,1.32,.22,4,.028,sunny);
    for(const dx of [-.11,.11]){
      solid(x+.8+dx,-1.49,1.71,.155,.19,.82,rubber);
      solid(x+.8+dx*2,-1.40,2.35,.13,.18,.55,[.96,.28,.1]);
    }
    solid(x+.8,-1.49,2.37,.39,.29,.58,[1,.32,.12]);
    solid(x+.8,-1.49,2.38,.405,.30,.09,chalk);
    solid(x+.8,-1.49,2.79,.245,.24,.28,[.68,.46,.32]);
    solid(x+.8,-1.49,2.96,.30,.29,.12,sunny);
  }
  for(let j=-5;j<=5;j++){
    const x=j*22.7;
    solid(x,-18,4.26,20,10,5.92,j%2?[.43,.51,.56]:[.67,.61,.53]);
    solid(x,-18,7.36,20.56,10.48,.21,rubber);
    solid(x,-12.95,3.36,5,.25,4.18,rubber);
    for(let i=0;i<9;i++)solid(x-8+i*2,-12.9,6.3,1.66,.25,.71,[.14,.28,.33]);
    if(j%2===0){
      cable(pier,[x,-8,1.35],[x,-8,10.4],.09,rubber);
      solid(x,-8,10.5,2.18,.32,.24,rubber);
    }
  }
  for(let j=-13;j<14;j++){
    const dy=(j*19)%120;
    solid(185,j*18,3.5,22,17,7+dy*.05,[.47,.56,.58]);
    if(j%4===0){
      solid(167,j*18,13,2.2,2.2,26,[.68,.39,.25]);
      solid(167,j*18,26,2,35,1.2,[.68,.39,.25]);
      cable(pier,[167,j*18-14,26],[167,j*18,31],.32,rubber);
      cable(pier,[167,j*18+14,26],[167,j*18,31],.32,rubber);
    }
  }
  function buffer(data){
    const b=gl.createBuffer();gl.bindBuffer(gl.ARRAY_BUFFER,b);
    gl.bufferData(gl.ARRAY_BUFFER,new Float32Array(data),gl.STATIC_DRAW);
    return {b,n:data.length/9};
  }
  const boat=buffer(loadShip()),land=buffer(pier),ocean=buffer(water),rope=buffer([]);
  function draw(obj,kind){
    gl.bindBuffer(gl.ARRAY_BUFFER,obj.b);
    a.forEach((place,i)=>{gl.enableVertexAttribArray(place);gl.vertexAttribPointer(place,3,gl.FLOAT,false,36,i*12)});
    gl.uniform1f(uni.kind,kind);gl.drawArrays(gl.TRIANGLES,0,obj.n);
  }
  gl.enable(gl.DEPTH_TEST);
  return function render(s,cam){
    const [w,h]=fit(cv),ratio=w/h;
    const c=Math.cos(s.yaw),sn=Math.sin(s.yaw);
    const local=(x,y,z)=>[s.x+c*x+sn*y,-s.y-sn*x+c*y,z];
    const eye=cam===1?local(-46,14,23):cam===2?local(7.7,-3.14,5.82):[s.x+28,-s.y+42,19.5];
    const target=cam===1?local(0,-2.3,1.78):cam===2?local(24,-6.6,1.45):[s.x,-s.y,4];
    const front=unit(sub(target,eye)), right=unit(cross(front,[0,0,1])),up=cross(right,front);
    const f=cam===2?1.46:cam===1?Math.min(1.96,2.55*ratio):Math.min(2.42,2.18*ratio);
    gl.viewport(0,0,w,h);gl.clearColor(.71,.81,.84,1);gl.clear(gl.COLOR_BUFFER_BIT|gl.DEPTH_BUFFER_BIT);
    for(const [name,value] of Object.entries({eye,right,up,front,boat:[s.x,-s.y,-s.yaw]}))gl.uniform3fv(uni[name],value);
    gl.uniform2f(uni.projection,f/ratio,f);
    gl.uniform1f(uni.clock,s.time);gl.uniform1f(uni.speed,s.u);
    draw(ocean,2);draw(land,0);draw(boat,1);
    if(s.hauling>0 && s.phase!==Parted){
      const arr=[];
      cable(arr,local(BowX,-BowY,2.45),[Bollard,-PierY,1.81],.064,[1,.85,.58]);
      cable(arr,local(SternX,-SternY,1.82),[-Bollard,-PierY,1.81],.064,[1,.85,.58]);
      gl.bindBuffer(gl.ARRAY_BUFFER,rope.b);gl.bufferData(gl.ARRAY_BUFFER,new Float32Array(arr),gl.DYNAMIC_DRAW);
      rope.n=arr.length/9;draw(rope,0);
    }
  }
}

// A true-scale plan complements the oblique cameras and works without WebGL.
function chart(s){
  const cv=el('chart'),[w,h]=fit(cv),ctx=cv.getContext('2d');
  const scale=Math.min(h/63,w/35), focus=s.x+clampTo(-s.x,-4,4);
  const x0=w*.48-scale*s.y,y0=h*.52+scale*focus;
  ctx.setTransform(1,0,0,1,0,0);
  const g=ctx.createLinearGradient(0,0,w,h);
  g.addColorStop(0,'#1c5566');g.addColorStop(1,'#0a3344');ctx.fillStyle=g;ctx.fillRect(0,0,w,h);
  function rect(x,y,b,d,color){ctx.fillStyle=color;ctx.fillRect(x,y,b,d)}
  function line(a,b,c,d,col,thick){
    ctx.strokeStyle=col;ctx.lineWidth=thick;ctx.beginPath();ctx.moveTo(a,b);ctx.lineTo(c,d);ctx.stroke()
  }
  function dot(x,y,r,col){ctx.beginPath();ctx.fillStyle=col;ctx.arc(x,y,r,0,2*Math.PI);ctx.fill()}
  ctx.setTransform(scale,0,0,scale,x0,y0);
  for(let i=-100;i<100;i+=5){
    line(i,-150,i,150,'#d2f3ff12',.045);line(-150,i,150,i,'#d2f3ff12',.045)
  }
  for(let i=1;i<=1800;i++){
    const a=-(i*17.139%98),b=(i*34.7%230)-115+.17*Math.sin(i+s.time);
    line(a,b,a+(i%11)*.19,b-.085,'#84d8e025',.036);
  }
  rect(0,-120,140,240,'#5b6b72');rect(0,-120,.34,240,'#182a32');rect(.34,-120,4.2,240,'#718188');
  rect(9,-120,.09,240,'#d5e0dc');
  for(let i=-23;i<=23;i++){
    const y=i*5;
    rect(.5,y,65,.045,'#344b54');
    rect(.15,y-.94,.29,1.88,i%2?'#f7b755':'#1c313d');rect(0,y-.48,.41,.96,'#17282d');
    if(i%2===0)rect(6.6,y,.13,4,'#c7d5d5');
    if(i%4===0){
      rect(11,y-6,9,13,'#32464f');rect(11.5,y-6,9,12,'#8a9494');
      rect(11.5,y-1.42,.61,3.8,'#45585f');
      for(let j=0;j<5;j++)rect(12.1,y-5+j*2.28,7.8,1.9,'#667b80');
    }
  }
  rect(-7,-22.5,7,45,'#70edcc24');rect(.62,-22.5,.1,45,'#ffb858');
  for(let side of [-1,1]){
    rect(.38,side*22.5,4,.23,'#ffba63');
    dot(PierY,side*Bollard,.61,'#18303b');dot(PierY,side*Bollard,.43,'#ffcb71');
    dot(PierY+1,side*Bollard+.8,.37,'#e56c39');dot(PierY+1,side*Bollard+.79,.22,'#ffde84');
  }
  ctx.setLineDash([.68,.46]);line(-130,0,0,0,'#82f1d580',.075);ctx.setLineDash([]);
  rect(.32,-.13,4,.26,'#e4fffa');rect(.35,-4,3.42,8,'#8efad425');
  ctx.font='bold 1.45px monospace';ctx.fillStyle='#d5fff3';ctx.fillText('01',1.64,-.71);
  ctx.save();ctx.translate(s.y,-s.x);ctx.rotate(s.yaw);
  const hull=[[-19.235,2.65],[-17,3.02],[-13,3.36],[-7,3.61],[1,3.67],[7,3.5],[13,2.61],[17,1.28],[19.235,.04]];
  ctx.beginPath();for(const [x,y] of hull)ctx.lineTo(y,-x);for(const [x,y] of hull.reverse())ctx.lineTo(-y,-x);ctx.closePath();
  ctx.shadowColor='#021a28bb';ctx.shadowBlur=scale*.7;ctx.shadowOffsetX=scale*.62;ctx.shadowOffsetY=scale*.3;
  ctx.fillStyle='#758b93';ctx.fill();ctx.shadowBlur=0;ctx.shadowColor='transparent';
  ctx.strokeStyle='#e0edeb';ctx.lineWidth=.2;ctx.stroke();
  rect(-2.39,-8.6,4.78,14.4,'#344e5b');
  rect(-2.34,-8.7,4.68,13.8,'#b3c3c6');rect(-3.04,-7.7,6.08,4.6,'#a4b9bf');
  rect(-2.24,-8.16,4.48,7.11,'#194354');rect(-2.13,-7.8,4.26,6.9,'#d3dede');
  rect(-1.25,-.25,2.5,2.1,'#344651');
  for(let j of [-1,1]){
    for(let i of [2.77,4.87]){rect(j*1.72-.37,i-1,.74,1.86,'#e9ede9');rect(j*1.72-.37,i,.74,.13,'#627b83')}
    dot(j*.54,.76,.35,'#0f2631');
    rect(j*1.73,6,.13,12.76,'#b2c5cb');
    for(let i of [7.6,13.3])rect(j*2.1-.39,i-1.06,.78,2.15,'#bacacf')
  }
  for(let x of [7.38,10.52,14.21]){rect(-1.08,x-.9,2.16,1.84,'#425962');rect(-.74,x-.74,1.48,1.48,'#ac9882')}
  dot(0,-11.52,1.28,'#50656b');dot(0,-11.52,.98,'#afc1c5');
  for(let side of [-1,1])line(side*.19,-11.56,side*.19,-14.5,'#233c47',.15);
  rect(-.42,-3,.84,1.7,'#50656d');rect(-2.3,-2.61,4.6,.24,'#253d49');
  rect(-1.52,-3.18,3.04,.24,'#e9efee');rect(-.59,19.18,1.18,.38,'#f8f6e8');rect(-.59,19.56,1.18,.38,'#d64c4c');
  line(-4,0,4,0,'#8df7d8',.15);ctx.restore();
  for(let sign of [-1,1]){
    const a=sign>0?BowX:SternX,b=sign>0?BowY:SternY;
    const px=pointY(s,a,b),py=-pointX(s,a,b);
    if(s.hauling>0 && s.phase!==Parted)line(px,py,PierY,-sign*Bollard,'#ffdc90',.16);
    else{ctx.setLineDash([.28,.22]);line(px,py,0,py,'#dddfe0',.095);ctx.setLineDash([])}
    dot(px,py,.25,-px<=2.65?'#87ffcf':'#ffce87')
  }
  ctx.setTransform(1,0,0,1,0,0);
  const p=w/cv.clientWidth;
  rect(15*p,h-19*p,5*scale,2*p,'#bde3e8');
  ctx.font='bold '+11*p+'px monospace';ctx.fillStyle='#d4f1ef';ctx.fillText('5 m',15*p,h-26*p)
}
