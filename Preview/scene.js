// Sun direction in renderer axes (north, west, up) and light levels from the game clock.
function skyLight(s){
  const elev=sunElevation(s.clock,s.day),az=sunAzimuth(s.clock,s.day),c=Math.cos(elev);
  const ramp=(a,b,x)=>{const t=clampTo((x-a)/(b-a),0,1);return t*t*(3-2*t)};
  const deg=elev/Rad,day=ramp(-7,6,deg),dusk=Math.max(0,1-Math.abs(deg-1)/9),night=1-ramp(-12,-3,deg);
  return {dir:[Math.cos(az)*c,-Math.sin(az)*c,Math.sin(elev)],light:[day,dusk,night],deg};
}
// The same little-endian P207 stream is consumed by HarborGame.cpp.
// World for WebGL is right-handed, so y and heading are negated on display.
const sub=(a,b)=>a.map((v,i)=>v-b[i]);
const cross=(a,b)=>[a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]];
const unit=a=>a.map(v=>v/(Math.hypot(...a)||1));
function fit(canvas){
  const r=Math.min(devicePixelRatio||1,quality().ratio), w=Math.max(2,Math.round(canvas.clientWidth*r)), h=Math.max(2,Math.round(canvas.clientHeight*r));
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
    uniform vec3 eye,right,up,front,boat,motion;
    uniform vec2 projection,phase,dirA,dirB;
    uniform vec4 wave;
    uniform vec3 grid;
    uniform float kind,aim,cruise;
    varying vec3 tint,world,n;
    varying float dist;
    // Same two wave trains as waveAt() in HarborSim.h. World y is the model's -y.
    float eta(vec2 q,out vec2 g){
      vec2 m=vec2(q.x,-q.y);
      float a=phase.x-wave.w*dot(m,dirA), b=phase.y-1.8769*wave.w*dot(m,dirB)+1.3;
      vec2 ga=-wave.w*dirA*cos(a)*.69, gb=-1.8769*wave.w*dirB*cos(b)*.31;
      g=wave.x*(ga+gb);g.y=-g.y;
      return wave.x*(.69*sin(a)+.31*sin(b));
    }
    void main(){
      vec3 p=pos; n=nor; tint=col;
      if(kind==7.){
        p.xy+=grid.xy;
        vec2 g;
        float edge=1.-smoothstep(.68,.89,max(abs(pos.x),abs(pos.y))/grid.z);
        p.z=eta(p.xy,g)*edge+.01*(1.-edge);
        n=normalize(vec3(-g*edge,1.));
      }

      if(kind==4.){
        world=front+right*pos.x/projection.x+up*pos.y/projection.y;
        gl_Position=vec4(pos.xy,.999998,1.);
        dist=10000.;
        return;
      }
      if(kind==5.){
        float c=cos(aim),s=sin(aim);
        mat2 r=mat2(c,s,-s,c);
        p.xy=r*(p.xy-vec2(11.52,0.))+vec2(11.52,0.);
        n.xy=r*n.xy;
      }
      if(kind==1. || kind==5.){
        // Roll about the keel line, pitch about midships, then heave. Display only.
        float cr=cos(motion.z),sr=sin(motion.z);
        p=vec3(p.x,p.y*cr-p.z*sr,p.z*cr+p.y*sr);n=vec3(n.x,n.y*cr-n.z*sr,n.z*cr+n.y*sr);
        float cp=cos(motion.y),sp=sin(motion.y);
        p=vec3(p.x*cp-p.z*sp,p.y,p.z*cp+p.x*sp+motion.x);n=vec3(n.x*cp-n.z*sp,n.y,n.z*cp+n.x*sp);
        float c=cos(boat.z),s=sin(boat.z);
        mat2 r=mat2(c,s,-s,c);
        p.xy=r*p.xy+boat.xy;
        n.xy=r*n.xy;
      }
      world=p;
      vec3 d=p-eye;
      dist=dot(d,front);
      gl_Position=vec4(vec2(dot(d,right),dot(d,up))*projection,cruise==1.?dist*1.000063-.64:dist*1.00022-.24,dist);
    }`);
  shader(gl.FRAGMENT_SHADER,`
    precision highp float;
    varying vec3 world,n,tint;
    varying float dist;
    uniform vec3 eye,boat,grid;
    uniform float kind,clock,speed,cruise,cloud,fog,foam;
    // sunDir: world north, west, up. light: x daylight 0-1, y dusk glow 0-1, z night 0-1.
    uniform vec3 sunDir,light;
    uniform float season,exposure;
    float hash(vec2 p){return fract(sin(dot(mod(p,1000.),vec2(71.1,29.7)))*4375.541);}
    float noise(vec2 p){
      vec2 i=floor(p),f=fract(p); f=f*f*(3.-2.*f);
      return mix(mix(hash(i),hash(i+vec2(1.,0.)),f.x),
                 mix(hash(i+vec2(0.,1.)),hash(i+vec2(1.)),f.x),f.y);
    }
    void main(){
      float day=light.x,dusk=light.y,night=light.z;
      vec3 sun=normalize(vec3(sunDir.xy,max(sunDir.z,.1)));
      vec3 ambient=mix(vec3(.105,.15,.25),vec3(1.),day);
      vec3 warm=mix(vec3(1.),vec3(1.18,.82,.62),dusk*(1.-.6*cloud));
      warm*=season==3.?vec3(.86,.95,1.08):season==2.?vec3(1.09,.94,.8):season==0.?vec3(.97,1.04,.98):vec3(1.);
      vec3 haze=mix(vec3(.75,.84,.86),vec3(.55,.6,.63),cloud)*ambient*warm;
      if(kind==4.){
        vec3 ray=normalize(world);
        float h=max(.0,ray.z);
        vec3 sky=mix(haze,mix(vec3(.21,.5,.75),vec3(.36,.41,.46),cloud)*ambient,1.-exp(-h*4.8));
        // Sunrise and sunset band toward the sun, stars on clear nights.
        float toward=max(0.,dot(normalize(ray.xy+1e-4),normalize(sunDir.xy+1e-4)));
        sky+=dusk*(1.-.7*cloud)*vec3(.95,.42,.16)*pow(toward,3.)*exp(-h*7.);
        vec2 cell=floor(ray.xy/(h+.3)*420.);
        sky+=night*(1.-cloud)*step(.9975,hash(cell))*smoothstep(.04,.3,h)*vec3(.85,.9,1.);
        vec2 st=ray.xy/(h+.025)*vec2(.65,1.3)+clock*.001;
        float vapor=.57*noise(st)+.27*noise(st*1.98)+.16*noise(st*4.3);
        sky=mix(sky,mix(vec3(.98,.96,.91)*warm,vec3(.42,.46,.5),cloud)*ambient,(.72+.25*cloud)*smoothstep(.48-.45*cloud,.73-.3*cloud,vapor)*smoothstep(.0,.17,h));
        sky+=.28*(1.-cloud)*step(-.02,sunDir.z)*pow(max(0.,dot(ray,normalize(sunDir))),16.)*warm;
        // Sea fog and poor visibility wash the sky out toward the horizon.
        sky=mix(sky,haze,clamp((sqrt(fog)-1e-4)*600.,0.,1.)*(1.-.55*h));
        gl_FragColor=vec4(exposure*sky,1.);
        return;
      }
      vec3 e=normalize(eye-world);
      vec3 color;
      if(kind==2. && grid.z>0. && max(abs(world.x-grid.x),abs(world.y-grid.y))<grid.z*.91)discard;
      if(kind==2. || kind==7.){
        vec2 st=world.xy;
        float t=clock*.49;
        float farMix=smoothstep(45.,380.,dist);
        float fine=noise(st*vec2(.73,3.8)+t)+.51*noise(st.yx*vec2(6.6,1.85)-t)+.28*noise(st*vec2(3.1,20.)+t);
        float broad=noise(st*vec2(.036,.103)+t*.13);
        float wave=mix(fine,.78+.23*broad,farMix);
        vec3 normal=normalize(vec3(.04*sin(st.x*2.+t)*(1.-farMix)+.14*(wave-.84)*(1.+.5*foam),.31*(wave-.89)*(1.+.5*foam),1.));
        if(kind==7.)normal=normalize(normal+vec3(n.xy*2.2,0.));
        float fres=pow(clamp(1.-dot(e,normal),0.,1.),3.);
        // Water colour follows the weather: green-grey in a storm, blue on calm days.
        vec3 deep=mix(vec3(.036,.235,.31),vec3(.07,.19,.2),foam);
        vec3 sheen=mix(vec3(.39,.65,.71),vec3(.46,.55,.56),cloud);
        color=mix(deep,sheen,.19*wave+.73*fres)*ambient;
        // Sun glitter on the water, aligned with the real sun position and weakened by cloud.
        color+=vec3(.95,.9,.74)*warm*(1.-.85*cloud)*step(0.,sunDir.z)*pow(max(0.,dot(normal,normalize(e+normalize(sunDir)))),104.);
        color=mix(color,(vec3(.26,.51,.59)+.12*(broad-.5))*ambient*warm,farMix*.62);
        color=mix(color,color*vec3(.62,.7,.74),cloud);
        // Broken ribbons of warm light across the ripples near the town and the quays.
        if(night>.01 && cruise==1.){
          float along=world.y+normal.y*7.;
          float lane=pow(max(0.,cos(along*.13+.24*sin(along*.37))),10.);
          float strip=1.-smoothstep(80.,660.,abs(world.x+824.));
          float dock=1.-smoothstep(50.,510.,abs(world.x+2240.));
          float extent=smoothstep(-600.,70.,along)*(1.-smoothstep(1640.,2640.,along));
          color+=night*vec3(1.,.58,.22)*max(strip,dock)*lane*extent*smoothstep(.64,1.35,fine)*.6;
        }
        if(night>.01 && cruise==1.){
          // Angular streaks stretch down from the two main beacons towards the viewer.
          vec2 ray=normalize(world.xy-eye.xy);
          vec2 beacon=normalize(vec2(-1547.,-260.)-eye.xy);
          vec2 mill=normalize(vec2(-413.,176.)-eye.xy);
          float shimmer=pow(max(0.,dot(ray,beacon)),3500.)*step(mod(clock,5.),4.);
          shimmer+=pow(max(0.,dot(ray,mill)),2500.)*step(mod(clock,10.),8.5);
          color+=vec3(.97,.7,.36)*night*shimmer*smoothstep(.82,1.3,fine)*.6;
        }
        float cap=smoothstep(.9,1.15,.55*broad+.45*noise(st*.045-t*.08)+.22*foam)*smoothstep(.7,1.,fine*.6+.4)*foam;
        color=mix(color,vec3(.84,.88,.88)*ambient,.75*cap*(1.-farMix*.4));
        vec2 v=world.xy-boat.xy;
        float c=cos(boat.z),s=sin(boat.z);
        v=mat2(c,-s,s,c)*v;
        float shadow=1.-smoothstep(.72,1.18,length((v+vec2(1.7,1.62))/vec2(22.,6.)));
        color*=1.-.52*shadow;
        if(cruise==0.)color*=.68+.32*smoothstep(0.,3.4,world.y);
        float wake=1.-smoothstep(.36,1.,abs(abs(v.y)-2.4+.12*(v.x+19.)));
        wake*=smoothstep(-40.,-18.,v.x)*(1.-smoothstep(-19.,-15.,v.x));
        color+=vec3(.50,.6,.58)*ambient*wake*min(1.,abs(speed)*.6)*smoothstep(.6,1.42,wave);
        // Turbulent white water right behind the stern and along the bow wave.
        float churn=smoothstep(-34.,-19.,v.x)*(1.-smoothstep(-19.,-17.,v.x))*(1.-smoothstep(2.,5.5,abs(v.y)));
        float bowWave=(1.-smoothstep(.3,1.4,abs(abs(v.y)-3.1-.32*(16.-v.x))))*smoothstep(-6.,4.,v.x)*(1.-smoothstep(16.,19.,v.x));
        color=mix(color,vec3(.82,.87,.86)*ambient,clamp((churn*.8+bowWave*.55)*min(1.,abs(speed)/3.)*(.55+.45*fine),0.,.85));
      }else{
        vec3 normal=normalize(n);
        float d=max(0.,dot(normal,sun));
        color=tint*(vec3(.52,.64,.74)*ambient+.12*normal.z*day+vec3(.55,.45,.32)*warm*d*day);
        if(kind==1. || kind==5.)color+=night*tint*vec3(.05,.085,.14);
        color+=.085*day*pow(max(0.,dot(normal,normalize(e+sun))),21.);
        color*=.72+.28*smoothstep(0.,1.,world.z);
        color*=1.-.33*cloud;
        if(kind==3.){
          if(tint.g>tint.r+.045){
            if(season==0.)color*=vec3(1.08,1.32,.93);
            if(season==2.)color=mix(color,vec3(.77,.37,.09)*ambient,.70+.18*sin(world.x*.19));
            if(season==3.)color=mix(color,vec3(.78,.87,.94)*ambient,.28+.56*max(0.,normal.z));
            vec2 bark=world.xy+vec2(.55,-.7)*world.z;
            float leaf=noise(bark*1.23);
            float light=noise(bark*.4);
            color*=.49+.44*light+.44*leaf+.21*noise(bark*.093);
            color*=.65+.35*smoothstep(1.,13.,world.z);
            if(world.z>5.&&abs(normal.z)<.92&&leaf<.23&&light<.52)discard;
          }else if(season==3.&&normal.z>.6&&world.z>1.){
            color=mix(color,vec3(.85,.91,.98)*ambient,.85);
          }else if(tint.r>.72 && tint.b>.61 && abs(normal.z)<.1 && world.z>3.){
            vec2 grid=vec2(dot(world.xy,vec2(-normal.y,normal.x))*.29,world.z*.29);
            float windowMask=step(.24,fract(grid.x))*step(.4,fract(grid.y));
            float lamp=night*step(.55,hash(floor(grid)+7.));
            color=mix(color,mix((vec3(.18,.31,.38)+.17*hash(floor(grid)))*ambient,vec3(1.,.78,.44),lamp),windowMask*.78*(1.-smoothstep(600.,1800.,dist)+lamp));
          }
        }
        if(kind==6.)color=tint*(.25+.75*ambient);
      }
      float mist=1.-exp(-(cruise==1.?fog:.000017)*dist*dist);
      if(kind==9.){
        float r=length(n.xy);if(r>1.)discard;
        float a=clamp(tint.r*(1.-r*r)*.6,0.,1.);
        vec3 c=mix(vec3(.8,.81,.82),vec3(.55,.57,.6),n.y*.5+.5)*ambient*warm;
        gl_FragColor=vec4(mix(c,haze,mist*.7),a);return;
      }
      // Emissive lights (kind 8) keep their colour and pierce light fog.
      if(kind==8.){gl_FragColor=vec4(exposure*mix(tint,haze,mist*.45),1.);return;}
      gl_FragColor=vec4(exposure*mix(color,cruise==1.?haze:mix(vec3(.71,.81,.84),vec3(.55,.6,.63),cloud),mist),1.);
    }`);
  gl.linkProgram(program);
  if(!gl.getProgramParameter(program,gl.LINK_STATUS))throw Error(gl.getProgramInfoLog(program));
  gl.useProgram(program);
  const a=['pos','nor','col'].map(name=>gl.getAttribLocation(program,name));
  const uni=Object.fromEntries(['eye','right','up','front','boat','projection','kind','clock','speed','aim','cruise','motion','phase','dirA','dirB','wave','grid','cloud','fog','foam','sunDir','light','season','exposure'].map(name=>[name,gl.getUniformLocation(program,name)]));
  const tri=(arr,p,q,r,tint)=>{
    const normal=unit(cross(sub(q,p),sub(r,p)));
    for(const v of [p,q,r])arr.push(...v,...normal,...tint)
  };
  const rotating=[];
  function loadShip(){
    const buf=Uint8Array.from(atob(rawMesh),ch=>ch.charCodeAt(0));
    const data=new DataView(buf.buffer);
    let at=8,arr=[];
    if(data.getUint32(0,true)!==0x37303250)throw Error('P207');
    const point=()=>{let p=[0,2,4].map(o=>data.getInt16(at+o,true)*.001);at+=6;return p};
    for(let i=0;i<data.getUint32(4,true);i++){
      const rgb=[0,1,2].map(j=>buf[at+j]/255),n=data.getUint32(at+4,true);at+=8;
      for(let j=0;j<n;j++){
        const pts=[point(),point(),point()];
        const moving=pts.every(([x,y,z])=>x>10.3&&x<14.7&&Math.abs(y)<1.1&&z>=2.35);
        tri(moving?rotating:arr,...pts,rgb);
      }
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
  // Box turned by a game yaw (clockwise from north) in renderer axes (north, west, up).
  function obox(arr,x,y,z,l,w,h,yaw,col){
    const fx=Math.cos(yaw),fy=-Math.sin(yaw),sx=-Math.sin(yaw),sy=-Math.cos(yaw),p=[];
    for(let i=0;i<8;i++){const a=(i&1?1:-1)*l/2,b=(i&2?1:-1)*w/2;p.push([x+fx*a+sx*b,y+fy*a+sy*b,z+(i&4?1:-1)*h/2])}
    for(const [a,b,c,d] of [[0,2,3,1],[4,5,7,6],[1,3,7,5],[2,0,4,6],[3,2,6,7],[0,1,5,4]]){
      tri(arr,p[a],p[b],p[c],col);tri(arr,p[a],p[c],p[d],col)
    }
  }
  // Civilian craft: simple procedural silhouettes, no real ship plans.
  const civilLook=[
    {hull:[.93,.94,.95],band:[.16,.3,.55],top:[.97,.97,.96],w:24,h:9,deck:[.62,.66,18]},
    {hull:[.95,.95,.94],band:[.15,.27,.48],top:[.2,.5,.35],w:16,h:4,deck:[.45,.8,4]},
    {hull:[.96,.96,.97],band:[.2,.25,.32],top:[.94,.94,.94],w:3.6,h:1.4,deck:[.35,.45,1.6],mast:13},
    {hull:[.18,.32,.55],band:[.85,.2,.15],top:[.9,.9,.86],w:5.6,h:2.4,deck:[.3,.25,3]},
    {hull:[.95,.95,.96],band:[.75,.15,.15],top:[.96,.96,.96],w:8,h:2.6,deck:[.6,.7,3.4]},
    {hull:[.9,.9,.88],band:[.1,.35,.6],top:[.94,.94,.94],w:3.2,h:1.2,deck:[.35,.45,1.4],mast:11},
    {hull:[.11,.21,.34],band:[.95,.95,.95],top:[.75,.36,.22],w:22,h:8,deck:[.62,.86,7]},
    {hull:[.17,.35,.29],band:[.55,.2,.16],top:[.85,.83,.76],w:23,h:8.5,deck:[.5,.6,3]},
    {hull:[.95,.95,.94],band:[.15,.27,.48],top:[.2,.5,.35],w:16,h:4,deck:[.45,.8,4]},
    {hull:[.88,.42,.14],band:[.95,.95,.95],top:[.94,.5,.2],w:4.6,h:2,deck:[.35,.7,2.2]}];
  function civil(arr,glow,s,night){
    for(let k=0;k<MaxCivil;k++){
      const L=CivilLength[k],look=civilLook[k],yaw=world.cyaw[k],x=world.cx[k],y=-world.cy[k],z=waveAt(s,world.cx[k],world.cy[k]);
      if(Math.hypot(x-s.x,y+s.y)>9000)continue;
      const fx=Math.cos(yaw),fy=-Math.sin(yaw),sx=-Math.sin(yaw),sy=-Math.cos(yaw);
      obox(arr,x,y,z+look.h*.35,L,look.w,look.h,yaw,look.hull);
      obox(arr,x+fx*L*.47,y+fy*L*.47,z+look.h*.45,L*.08,look.w*.55,look.h*.9,yaw,look.hull);
      obox(arr,x,y,z+look.h*.62,L*1.002,look.w*1.004,look.h*.12,yaw,look.band);
      const [len,wid,ht]=look.deck,ax=x-fx*L*.08,ay=y-fy*L*.08;
      obox(arr,ax,ay,z+look.h*.85+ht/2,L*len,look.w*wid,ht,yaw,look.top);
      if(look.mast){
        obox(arr,x+fx*L*.08,y+fy*L*.08,z+look.h+look.mast/2,.18,.18,look.mast,yaw,[.8,.8,.82]);
        const sail=world.cu[k]>.5&&s.sea>.5;
        if(sail){const b=[x+fx*L*.08,y+fy*L*.08,z+look.h+.8],t=[b[0],b[1],b[2]+look.mast*.9],c=[x-fx*L*.38,y-fy*L*.38,z+look.h+.9];tri(arr,b,t,c,[.97,.97,.95]);tri(arr,b,c,t,[.97,.97,.95])}
      }
      if(night>.05){
        // Lights keep a minimum apparent size so they read at a distance, like a bloom.
        const top=z+look.h+(look.mast||look.deck[2]+2),g=Math.max(1,Math.hypot(x-s.x,y+s.y)/150),q=.5*g;
        box(glow,x+fx*L*.2,y+fy*L*.2,top,q,q,q,[1,.98,.9]);
        box(glow,x+sx*look.w*.52,y+sy*look.w*.52,z+look.h,q,q,q,[.15,1,.35]);
        box(glow,x-sx*look.w*.52,y-sy*look.w*.52,z+look.h,q,q,q,[1,.15,.1]);
        box(glow,x-fx*L*.5,y-fy*L*.5,z+look.h,q,q,q,[1,.98,.9]);
        if(k===0)for(let j=-3;j<=3;j++)box(glow,x+fx*j*L*.1+sx*look.w*.51,y+fy*j*L*.1+sy*look.w*.51,z+look.h+3,.6,.2,.6,[1,.85,.55]);
      }
    }
  }
  // Campaign objects: sweep fields, placement points and objects, MAYDAY helicopter, smoke line.
  function ring(arr,x,y,r,z,col,n=40,w=1.2){
    for(let i=0;i<n;i++){const a=i/n*2*Math.PI,b=(i+1)/n*2*Math.PI;
      cable(arr,[x+r*Math.cos(a),y+r*Math.sin(a),z],[x+r*Math.cos(b),y+r*Math.sin(b),z],w*.5,col)}
  }
  function campaignScene(lit,flat,glow,s,hull,night){
    const surf=(x,y)=>waveAt(s,x,y),t=s.time;
    if(s.gearType>0&&s.gear===GearStreamed){
      const fx=fieldX(s),fy=-fieldY(s);
      if(s.gearType===1)ring(flat,fx,fy,s.sweepRange,surf(fieldX(s),fieldY(s))+.3,[.35,.85,1],48,1.4+Math.sin(t*3));
      const age=t-s.pulseTime;
      if(s.gearType===2&&age<2.5)ring(flat,fx,fy,fieldRadius(s,Math.abs(s.u))*Math.min(1,age/1.2),surf(fieldX(s),fieldY(s))+.3,[.75,.55,1],48,3*(1-age/2.5)+.5);
    }
    if(s.mission===7){
      for(let i=0;i<Drops;i++){
        let used=false;for(let j=0;j<play.placed;j++)if(Math.hypot(play.objX[j]-play.dropX[i],play.objY[j]-play.dropY[i])<60)used=true;
        if(!used){ring(flat,play.dropX[i],-play.dropY[i],35,surf(play.dropX[i],play.dropY[i])+.3,[1,.6,.15],32,1.6);
          box(lit,play.dropX[i],-play.dropY[i],surf(play.dropX[i],play.dropY[i])+1.2,.5,.5,2.4,[1,.55,.1])}
      }
      for(let j=0;j<play.placed;j++){
        const z=surf(play.objX[j],play.objY[j]);
        box(lit,play.objX[j],-play.objY[j],z+.4,1.4,1.4,1.2,[.98,.85,.15]);box(lit,play.objX[j],-play.objY[j],z+1.3,.15,.15,1.2,[.2,.2,.22]);
        if((t+j*.7)%2<.4)box(glow,play.objX[j],-play.objY[j],z+2,.5,.5,.5,[1,.9,.4]);
      }
      if(play.dropAnim>0){
        const k=1-play.dropAnim/4,arm=hull(-19,0,5),hang=hull(-21,0,4.5-4*k);
        cable(lit,hull(-17,0,2.5),arm,.12,[.3,.34,.38]);cable(lit,arm,hull(-21,0,5),.1,[.3,.34,.38]);
        cable(flat,hull(-21,0,5),hang,.03,[.9,.9,.85]);box(lit,...hang,1.2,1.2,1.1,[.98,.85,.15]);
      }
    }
    if(s.mission===8&&play.stage>=3){
      if(play.stage<=4)ring(flat,play.zoneX,-play.zoneY,150,surf(play.zoneX,play.zoneY)+.3,[.2,1,.5],48,2);
      const hx=play.heliX,hy=-play.heliY,hz=play.heliZ,yaw=play.heliYaw;
      const fx=Math.cos(yaw),fy=-Math.sin(yaw),sx=-Math.sin(yaw),sy=-Math.cos(yaw);
      obox(lit,hx,hy,hz,11,3,3,yaw,[.95,.35,.1]);obox(lit,hx+fx*.5,hy+fy*.5,hz+1.6,6,2.4,1,yaw,[.92,.92,.9]);
      obox(lit,hx-fx*9,hy-fy*9,hz+.6,8,.6,.8,yaw,[.95,.35,.1]);obox(lit,hx-fx*13,hy-fy*13,hz+1.6,1,.3,2.6,yaw,[.92,.92,.9]);
      obox(lit,hx+fx*1.5,hy+fy*1.5,hz-1.9,5,.2,.2,yaw,[.15,.15,.16]);
      const spin=t*28;
      for(const a of [spin,spin+Math.PI/2])obox(lit,hx,hy,hz+2.3,16,.5,.12,yaw+a,[.12,.12,.13]);
      obox(lit,hx-fx*13+sx*.4,hy-fy*13+sy*.4,hz+1.6,.1,2.4,.2,yaw,[.15,.15,.16]);
      box(glow,hx+sx*1.6,hy+sy*1.6,hz,.5,.5,.5,[.15,1,.35]);box(glow,hx-sx*1.6,hy-sy*1.6,hz,.5,.5,.5,[1,.15,.1]);
      if(t%1.2<.15)box(glow,hx,hy,hz+3,.7,.7,.7,[1,1,1]);
      if(night>.05)box(glow,hx+fx*5,hy+fy*5,hz-1.6,.8,.8,.8,[1,.97,.85]);
      const below=surf(play.heliX,play.heliY);
      if(hz-below<45){const k=1-(hz-below)/45,n=Math.round(10+18*k);
        for(let i=0;i<n;i++){const a=i/n*2*Math.PI+t*.8,r=6+10*k+3*Math.sin(t*5+i);box(flat,hx+r*Math.cos(a),hy+r*Math.sin(a),below+.3,1.4,1.4,.25,[.9,.94,.95])}}
      if(play.stage===4||play.stage===5&&play.stageTime<6){
        const deck=hull(-14,0,2.6),k=Math.min(1,play.hoist/HoistNeeded),top=[hx,hy,hz-1.5];
        const pz=deck[2]+(top[2]-deck[2])*k,pp=[deck[0]+(hx-deck[0])*k,deck[1]+(hy-deck[1])*k,pz];
        cable(flat,top,pp,.04,[.9,.9,.85]);obox(lit,pp[0],pp[1],pp[2]-.4,2,.6,.3,yaw,[.95,.55,.1]);
      }
    }
    if(s.mission===9){
      for(const [x,y] of [[ScreenAX,ScreenAY],[ScreenBX,ScreenBY]]){const z=surf(x,y);box(lit,x,-y,z+1,1.2,1.2,2,[1,.8,.1]);box(lit,x,-y,z+2.6,.15,.15,1.4,[.2,.2,.2]);if(t%2<.4)box(glow,x,-y,z+3.4,.6,.6,.6,[1,.9,.4])}
      for(let k=0;k<ScreenSamples;k++){const q=(k+.5)/ScreenSamples,x=ScreenAX+(ScreenBX-ScreenAX)*q,y=ScreenAY+(ScreenBY-ScreenAY)*q;box(lit,x,-y,surf(x,y)+.3,.6,.6,.6,[1,.55,.1])}
    }
  }
  // Fictional next-generation bridge room in hull coordinates (x forward, y to port, z up).
  // Proportions follow the existing deckhouse; layout and equipment are an authored design.
  function bridgeRoom(arr,glow,s,hull){
    const night=bridge.night>0,dim=(typeof skyLight==='function'?skyLight(s).light[0]:1);
    const k=night?.35:.55+.45*dim;
    const C=c=>c.map(v=>v*k);
    const B=(x,y,z,l,w,h,col,yaw=0,pitch=0)=>{
      // Oriented box in hull space: yaw about z, pitch about y, then the hull motion.
      const cy=Math.cos(yaw),sy=Math.sin(yaw),cp=Math.cos(pitch),sp=Math.sin(pitch),pts=[];
      for(let i=0;i<8;i++){const a=(i&1?1:-1)*l/2,b=(i&2?1:-1)*w/2,c=(i&4?1:-1)*h/2;
        const ax=a*cp+c*sp,az=-a*sp+c*cp;pts.push(hull(x+ax*cy-b*sy,y+ax*sy+b*cy,z+az))}
      for(const [a,b,c,d] of [[0,2,3,1],[4,5,7,6],[1,3,7,5],[2,0,4,6],[3,2,6,7],[0,1,5,4]]){tri(arr,pts[a],pts[b],pts[c],C(col));tri(arr,pts[a],pts[c],pts[d],C(col))}
    };
    const frame=[.16,.18,.2],panel=[.12,.13,.15],floor=[.24,.25,.26],trim=[.55,.57,.6];
    B(6.2,0,4.0,4.3,4.7,.06,floor);
    B(6.2,0,6.62,4.3,4.9,.08,[.62,.63,.64]);
    // Back wall with the stairway opening from the corridor below (ShipWalk.h).
    for(const side of [1,-1])B(4.05,side*1.525,5.3,.08,1.85,2.6,[.4,.42,.45]);
    B(4.05,0,6.35,.08,1.2,.5,[.4,.42,.45]);
    B(4.05,1.2,5.0,.1,.9,2.0,[.25,.27,.3]);
    for(const side of [1,-1]){
      B(6.2,side*2.42,4.5,4.3,.08,1.0,[.4,.42,.45]);B(6.2,side*2.42,6.45,4.3,.08,.35,frame);
      for(const x of [4.3,5.5,6.7,7.9])B(x,side*2.42,5.65,.09,.1,1.3,frame);
      B(8.35,side*1.85,5.65,.1,.1,1.3,frame);
    }
    B(8.35,0,4.5,.1,4.8,1.0,[.4,.42,.45]);B(8.35,0,6.45,.1,4.8,.35,frame);
    for(const y of [-.95,0,.95])B(8.35,y,5.65,.08,.08,1.3,frame);
    // Console: base, sloped desk, top shelf with four displays facing aft.
    B(7.85,0,4.45,.55,4.2,.9,panel);B(7.55,0,4.95,.55,4.2,.08,frame,0,.35);
    B(8.05,0,5.05,.3,4.2,.3,panel);
    for(const y of [1.5,.5,-.5,-1.5])B(7.98,y,5.22,.05,.92,.52,[.03,.04,.05],0,-.28);
    // Wheel: rim and spokes turning with the wheel angle, on a column.
    B(7.2,0,4.55,.14,.14,1.0,frame,0,.2);
    const wa=bridge.wheel*Rad,wc=[7.05,0,5.02],r=.2;
    for(let i=0;i<20;i++){const a0=i/20*2*Math.PI+wa,a1=(i+1)/20*2*Math.PI+wa;
      cable(arr,hull(wc[0],wc[1]+r*Math.cos(a0),wc[2]+r*Math.sin(a0)),hull(wc[0],wc[1]+r*Math.cos(a1),wc[2]+r*Math.sin(a1)),.025,C([.08,.08,.09]))}
    for(const a of [wa+Math.PI/2,wa+Math.PI*7/6,wa-Math.PI/6])cable(arr,hull(...wc),hull(wc[0],wc[1]+r*Math.cos(a),wc[2]+r*Math.sin(a)),.012,C(trim));
    B(wc[0],wc[1]+r*Math.cos(wa+Math.PI/2),wc[2]+r*Math.sin(wa+Math.PI/2),.03,.05,.05,[.9,.7,.2]);
    // Two telegraph levers to starboard of the wheel. Angle follows the lever state, +-40 deg.
    for(const [y,v,col] of [[-.62,bridge.leverPort,[.85,.15,.12]],[-.82,bridge.leverStbd,[.12,.75,.25]]]){
      B(7.45,y,4.98,.42,.06,.04,[.07,.07,.08],0,.35);
      for(let n=-5;n<=5;n++){const a=n/5*40*Rad;B(7.42-.19*Math.sin(a),y+.045,4.98+.19*Math.cos(a)*.35,.012,.012,.02,n?[.6,.6,.6]:[.95,.95,.95])}
      const a=v*40*Rad,pivot=[7.42,y,4.98],tip=[7.42-.24*Math.sin(a),y,4.98+.24*Math.cos(a)];
      cable(arr,hull(...pivot),hull(...tip),.018,C([.55,.57,.6]));
      B(...tip,.07,.05,.05,col);
    }
    // Switch row: nav lights, searchlight, horn, wipers, night mode, autopilot. LED per state.
    const leds=[bridge.navLights>0,bridge.searchlight>0,bridge.horn>0,bridge.wipers>0,bridge.night>0,bridge.autopilot>0];
    leds.forEach((on,i)=>{const y=.15+.19*i;B(7.62,y,4.99,.05,.06,.03,[.2,.21,.22],0,.35);
      box(glow,...hull(7.68,y,5.05),.025,.025,.025,on?(i===4?[1,.25,.2]:[.3,1,.45]):[.12,.12,.12])});
    // Commander's chair and helmsman's seat.
    for(const [x,y] of [[5.55,1.25],[6.25,-.15]]){B(x,y,4.45,.5,.5,.08,[.18,.19,.22]);B(x-.27,y,4.75,.08,.5,.62,[.18,.19,.22]);B(x,y,4.22,.08,.08,.42,frame)}
    // Wipers on the three centre front windows.
    for(const y of [-1.4,-.47,.47]){const a=(bridge.wiperAngle-40)*Rad,base=[8.28,y,5.05],len=.62;
      cable(arr,hull(...base),hull(8.28,y+len*Math.sin(a),5.05+len*Math.cos(a)),.012,C([.05,.05,.05]))}
    // Overhead lights: warm day lamps or red night lighting.
    for(const x of [5.2,7.0])box(glow,...hull(x,0,6.55),.3,.06,.02,night?[.45,.06,.05]:[.85,.85,.78].map(v=>v*(1-.6*dim)));
  }
  // Smoke puffs: camera-facing quads with a soft round edge, alpha-blended after the scene.
  // Graphics quality decides how many are drawn; the simulation is the same at every setting.
  function smokeQuads(s){
    const arr=[],cam=window.lastCam;
    if(!cam)return arr;
    const right=unit(cross(cam.front,cam.up)),up=cam.up,limit=quality().smoke??Puffs;
    const order=[];for(let i=0;i<Puffs;i++)if(play.pa[i]>=0)order.push(i);
    order.sort((a,b)=>Math.hypot(play.px[b]-cam.eye[0],-play.py[b]-cam.eye[1])-Math.hypot(play.px[a]-cam.eye[0],-play.py[a]-cam.eye[1]));
    const step=Math.max(1,order.length/limit);
    for(let k=0;k<order.length;k+=step){
      const i=order[Math.floor(k)],r=play.pr[i],d=puffDensity(play,i),c=[play.px[i],-play.py[i],play.pz[i]+r*.4];
      const v=(a,b)=>[c[0]+right[0]*a*r+up[0]*b*r,c[1]+right[1]*a*r+up[1]*b*r,c[2]+right[2]*a*r+up[2]*b*r];
      for(const [a,b] of [[-1,-1],[1,-1],[1,1],[-1,-1],[1,1],[-1,1]])arr.push(...v(a,b),a,b,0,d*Math.min(1,step),0,0);
    }
    return arr;
  }
  // Seabirds: body and two flapping wings, about 1.3 m span. Folded when resting.
  function birds(arr,s,eye){
    const grey=[.66,.69,.72],white=[.95,.95,.94],tip=[.12,.13,.15];
    for(let i=0;i<visibleGulls(s,detailLevel());i++){
      const x=world.bx[i],y=-world.by[i],z=world.bz[i];
      if(Math.hypot(x-eye[0],y-eye[1])>1600)continue;
      const resting=world.bmode[i]>=1,yaw=resting?(i*1.7)%6.283:Math.atan2(world.bvy[i],world.bvx[i]);
      const fx=Math.cos(yaw),fy=-Math.sin(yaw),sx=-Math.sin(yaw),sy=-Math.cos(yaw);
      // Keep at least about two pixels of wing at a distance (cheap impostor scaling).
      const g=Math.max(1,Math.hypot(x-eye[0],y-eye[1],z-eye[2])/90);
      obox(arr,x,y,z+(resting?.12:0),.55*g,.16*g,.16*g,yaw,white);
      const span=(resting?.22:.68)*g,lift=resting?.05:Math.sin(world.bflap[i])*.42;
      for(const side of [1,-1]){
        const root1=[x+fx*.14,y+fy*.14,z],root2=[x-fx*.12,y-fy*.12,z];
        const elbow=[x+sx*side*span*.55+fx*.05,y+sy*side*span*.55+fy*.05,z+lift*.55];
        const end=[x+sx*side*span-fx*.12,y+sy*side*span-fy*.12,z+lift];
        tri(arr,root1,elbow,root2,grey);tri(arr,root1,root2,elbow,grey);
        tri(arr,elbow,end,root2,tip);tri(arr,elbow,root2,end,tip);
      }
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
  tri(water,[-38000,-38000,0],[38000,-38000,0],[38000,38000,0],[0,0,0]);
  tri(water,[-38000,-38000,0],[38000,38000,0],[-38000,38000,0],[0,0,0]);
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
  const boat=buffer(loadShip()),turret=buffer(rotating),land=buffer(pier),ocean=buffer(water),rope=buffer([]);
  const fxLit=buffer([]),fxFlat=buffer([]),fxGlow=buffer([]),fxSmoke=buffer([]),fxRoom=buffer([]),fxRoomGlow=buffer([]);
  // Local wave grid that follows the ship. Resolution depends on the quality preset.
  let sea=null,seaKey='';
  function seaGrid(){
    const q=quality(),key=q.grid+':'+q.half;
    if(key===seaKey)return sea;
    const n=q.grid,h=q.half,arr=[],step=2*h/n;
    for(let i=0;i<n;i++)for(let j=0;j<n;j++){
      const x=-h+i*step,y=-h+j*step,a=[x,y,0],b=[x+step,y,0],c=[x+step,y+step,0],d=[x,y+step,0];
      tri(arr,a,b,c,[0,0,0]);tri(arr,a,c,d,[0,0,0]);
    }
    if(sea)gl.deleteBuffer(sea.b);
    sea=buffer(arr);seaKey=key;
    return sea;
  }
  let shownClear=0,blast=null;
  const sky=[];
  tri(sky,[-1,-1,0],[3,-1,0],[-1,3,0],chalk);
  const clouds=buffer(sky), localTargets=[];
  let terrain=null;
  for(let i=0;i<3;i++){
    const dest=[],x=markerX(i),y=-markerY(i);
    box(dest,x,y,.61,4,8,1.5,rubber);
    box(dest,x,y,3.8,1,7,5,[.99,.28,.05]);
    box(dest,x,y,3.8,1.1,3.4,3.4,chalk);box(dest,x,y,3.8,1.2,1.7,1.7,[1,.27,.03]);
    localTargets.push(buffer(dest));
  }
  function draw(obj,kind){
    gl.bindBuffer(gl.ARRAY_BUFFER,obj.b);
    a.forEach((place,i)=>{gl.enableVertexAttribArray(place);gl.vertexAttribPointer(place,3,gl.FLOAT,false,36,i*12)});
    gl.uniform1f(uni.kind,kind);gl.drawArrays(gl.TRIANGLES,0,obj.n);
  }
  gl.enable(gl.DEPTH_TEST);
  function upload(obj,arr,kind){
    gl.bindBuffer(gl.ARRAY_BUFFER,obj.b);gl.bufferData(gl.ARRAY_BUFFER,new Float32Array(arr),gl.DYNAMIC_DRAW);
    obj.n=arr.length/9;if(obj.n)draw(obj,kind);
  }
  // Fictional sweep gear, training targets, spray and splashes. Rebuilt each frame, a few hundred triangles.
  function effects(s,local,hull){
    const lit=[],flat=[],orange=[1,.45,.08],white=[.95,.96,.94],fault=[.92,.14,.1],steel=[.2,.26,.3];
    const surf=(x,y)=>waveAt(s,x,y);
    if(s.gearOut>0||s.gear!==GearStowed){
      box(lit,...hull(-17.6,0,2.05),1.4,3.6,.9,steel);
      for(const side of [-1,1]){
        const along=-(30+190*s.gearOut),off=side*(10+45*s.gearOut);
        const fx=pointX(s,along,off),fy=pointY(s,along,off),fz=surf(fx,fy)+(s.gear===GearFault?-.2:.35);
        const a=hull(-19,-side*2.3,1.5),b=[fx,-fy,fz],mid=[(a[0]+b[0])/2,(a[1]+b[1])/2,Math.min(a[2],b[2])-(s.gear===GearFault?3:1.2)];
        if(s.gearOut>.01){cable(flat,a,mid,.07,[.85,.82,.7]);cable(flat,mid,b,.07,[.85,.82,.7])}
        if(s.gearOut>.05){
          box(lit,...b,2.6,1.2,1,s.gear===GearFault?fault:orange);
          box(lit,b[0],b[1],b[2]+1.4,.12,.12,2,steel);box(lit,b[0],b[1],b[2]+2.2,.08,.9,.55,s.gear===GearFault?fault:orange);
        }
      }
    }
    for(let i=0;i<s.targets;i++){
      if(!isFound(s,i)||isCleared(s,i))continue;
      const x=targetX(s,i),y=targetY(s,i),z=surf(x,y)+.3,bob=.25*Math.sin(s.time*1.7+i);
      box(lit,x,-y,z+.5+bob,1.5,1.5,1.3,orange);box(lit,x,-y,z+.55+bob,1.6,1.6,.35,white);
      box(lit,x,-y,z+1.7+bob,.1,.1,1.4,steel);box(lit,x,-y,z+2.2+bob,.06,.8,.45,white);
      const age=s.time-s.foundTime;
      if(age<3)for(let j=0;j<12;j++){const t=j*.524,r=2+age*5;box(flat,x+Math.cos(t)*r,-y+Math.sin(t)*r,z,.8,.8,.15,white)}
    }
    if(s.cleared!==shownClear){
      const fresh=s.cleared&~shownClear;shownClear=s.cleared;
      for(let i=0;i<MaxTargets;i++)if(fresh&(1<<i))blast={x:targetX(s,i),y:targetY(s,i),t:s.time};
    }
    if(blast&&s.time-blast.t<4){
      const age=s.time-blast.t,z=surf(blast.x,blast.y);
      for(let j=0;j<28;j++){
        const t=j*2.39,r=(j%6+1)*age*2.2,h=age*(j%9+8)*5-14*age*age;
        if(h>-1)box(flat,blast.x+Math.cos(t)*r,-blast.y+Math.sin(t)*r,z+h,1+age*.6,1+age*.6,1.6,age<.25?[1,.8,.4]:white);
      }
    }
    const spray=sprayOf(s)*Math.min(1,Math.abs(s.u)/2.5),count=Math.round(quality().spray*spray);
    for(let j=0;j<count;j++){
      const f=(s.time*.9+j*.37)%1,side=j%2?1:-1;
      box(flat,...hull(15-6*f,side*(2.6+6*f),2.5+5*f-7*f*f),.5,.5,.5,white);
    }
    // Civil navigation lights at night: Świnoujście lighthouse (4 s on, 1 s off) and Stawa Młyny
    // (occulting every 10 s), plus the ship's own running lights. Decorative, not a light list.
    const glow=[];
    const night=skyLight(s).light[2]+.6*s.fog;
    civil(lit,glow,s,night);
    if(Math.hypot(s.x+820,s.y+1600)<2400){
      const palette=[[1,.32,.18],[.16,.65,.76],[1,.77,.24],[.98,.93,.8]];
      const count=beachCount(s,detailLevel());
      for(let i=0;i<count;i++){
        const y=935+(i*79)%1080,x=-881+((i*37)%28);
        const col=palette[i%4],walk=7*Math.sin(s.time*.15+i);
        box(lit,x+1,y+walk,2.88,.5,.5,1.55,col);
        box(lit,x+1,y+walk,3.8,.34,.34,.4,[.85,.64,.49]);
        if(seasonOf(s)===1&&i%2===0){
          box(lit,x,y,3.1,.12,.12,2,white);
          box(lit,x,y,4.14,2.8,2.8,.25,palette[(i+1)%4]);
          box(lit,x-3,y,2.75,.15,4,1.3,col);
          box(lit,x+1,y+2,2.35,1.8,.8,.42,white);
        }
      }
      if(shoreIce(s))for(let i=0;i<34;i++)
        box(lit,-798+11*Math.sin(i),990+i*30,.12,5+i%6,8+i%9,.26,[.71,.85,.96]);
    }
    if(night>.05){
      for(let i=0;i<52;i++){
        const col=i%4?[1,.72,.36]:[.6,.89,1];
        box(glow,-981,900+i*23,8,2,2,2,col);
        box(glow,-2380-i*5,1060+i*10,8,2,2,2,col);
      }
      box(glow,-1060,246,24,2,2,2,[1,.72,.46]);
    }
    if(typeof launch!=='undefined'&&launch.campaign)campaignScene(lit,flat,glow,s,hull,night);
    birds(lit,s,window.lastCam?window.lastCam.eye:[s.x,-s.y,10]);
    if(night>.05){
      const t=s.time;
      const beaconSize=clampTo(Math.hypot(s.x+1547,s.y-260)*.005,3,14);
      if(t%5<4)box(glow,-1547,-260,66.5,beaconSize,beaconSize,beaconSize,[1,.95,.8]);
      if(t%10<8.5)box(glow,-413,176,11.5,beaconSize*.4,beaconSize*.4,beaconSize*.4,[1,.96,.86]);
      // Running lights from the bridge panel: 1 under way, 2 at anchor (all-round white), 0 off.
      const mode=typeof bridge!=='undefined'?bridge.navLights:1;
      const set=mode===1?[[6,0,11.6,[1,.98,.9]],[7.6,3.4,6.3,[1,.15,.1]],[7.6,-3.4,6.3,[.15,1,.35]],[-18.6,0,3.6,[1,.98,.9]]]:mode===2?[[6,0,11.6,[1,.98,.9]],[-18.6,0,4.2,[1,.98,.9]]]:[];
      if(typeof life!=='undefined'&&life.lampOut>0)set.shift();   // fictional fault: masthead lamp out
      for(const [x,y,z,col] of set)box(glow,...hull(x,y,z),.45,.45,.45,col);
    }
    // Searchlight on the bridge roof: a beam of glow cubes along the set bearing, fading out.
    if(typeof bridge!=='undefined'&&bridge.searchlight>0){
      const a=bridge.searchBearing*Rad,n=night>.05?26:10;
      for(let i=1;i<=n;i++){const d=i*9,k=1-i/(n+2);box(glow,...hull(8.2+d*Math.cos(a),d*Math.sin(a),6.9-d*.02),.35+d*.05,.35+d*.05,.35+d*.05,[.95*k+.05,.95*k+.05,.85*k+.05])}
    }
    upload(fxLit,lit,0);upload(fxFlat,flat,6);upload(fxGlow,glow,8);
  }
  return function render(s,cam){
    const [w,h]=fit(cv),ratio=w/h;
    const c=Math.cos(s.yaw),sn=Math.sin(s.yaw);
    const local=(x,y,z)=>[s.x+c*x+sn*y,-s.y-sn*x+c*y,z];
    let eye=cam===1?local(-46,14,23):cam===2?local(7.7,-3.14,5.82):[s.x+28,-s.y+42,19.5];
    let target=cam===1?local(0,-2.3,1.78):cam===2?local(24,-6.6,1.45):[s.x,-s.y,4];
    // Display motion of the hull: mesh coordinates x forward, y to port, z up.
    const cr=Math.cos(s.roll),sr=Math.sin(s.roll),cpch=Math.cos(s.pitch),spch=Math.sin(s.pitch);
    const hull=(x,y,z)=>{const y1=y*cr-z*sr,z1=z*cr+y*sr;return local(x*cpch-z1*spch,y1,z1*cpch+x*spch+s.heave)};
    let bank=0;
    if(s.voyage){
      const operator=cam===3&&!gun;
      const rel=gun?s.aim:operator?Math.PI+pan:pan,angle=s.yaw+rel;
      const onboard=gun||cam===2||cam===4||operator, k=onboard?1:steady();
      // Gun camera: barrel elevation and a short recoil kick after each shot.
      let pitch=gun?-.014+s.elev+.025*Math.exp(-Math.max(0,s.time-s.shotTime)*9):operator?-.2:cam===4?-.14/zoom:(cam===2?-.07:-.165)/zoom;
      pitch+=k*(s.pitch*Math.cos(rel)-s.roll*Math.sin(rel));
      // Hull vibration felt on the bridge, from the engine load.
      if(cam===4)pitch+=.0012*(Math.abs(s.port)+Math.abs(s.stbd))*Math.sin(s.time*41)+.0006*s.sea*Math.sin(s.time*7.3);
      bank=k*(s.roll*Math.cos(rel)+s.pitch*Math.sin(rel));
      // cam 4: helmsman's eye inside the fictional bridge room, behind the console.
      eye=gun?hull(11.52,0,5.3):cam===4?hull(6.45,0,5.6):cam===2?hull(8.55,0,5.63):operator?hull(-13,0,9.5):local(-57,9,16+k*s.heave);
      if(deck&&!gun){eye=hull(deck.x,deck.y,deck.z+EyeHeight);const a=s.yaw+deck.yaw;pitch=deck.pitch+s.pitch*Math.cos(deck.yaw)-s.roll*Math.sin(deck.yaw);bank=s.roll*Math.cos(deck.yaw)+s.pitch*Math.sin(deck.yaw);
        target=[eye[0]+Math.cos(a),eye[1]-Math.sin(a),eye[2]+pitch];}
      if(cam===1 && !gun && !deck && pan!==0)eye=[s.x-57*Math.cos(angle)+9*Math.sin(angle),-s.y+57*Math.sin(angle)+9*Math.cos(angle),16+k*s.heave];
      if(!deck||gun)target=[eye[0]+Math.cos(angle),eye[1]-Math.sin(angle),eye[2]+pitch];
    }
    if(photo){
      eye=photo.eye;bank=0;
      target=[eye[0]+Math.cos(photo.yaw),eye[1]-Math.sin(photo.yaw),eye[2]+Math.tan(photo.pitch)];
    }
    const front=unit(sub(target,eye));
    let right=unit(cross(front,[0,0,1])),up=cross(right,front);
    if(bank){
      const cb=Math.cos(bank),sb=Math.sin(bank);
      right=right.map((v,i)=>v*cb-up[i]*sb);up=cross(right,front);
    }
    const wide=s.voyage&&!gun&&(cam===4||deck),fovSet=typeof settings!=='undefined'&&settings.fov>0?settings.fov:0;
    const f=wide&&fovSet&&!photo?1/Math.tan(fovSet*Rad/2)*zoom:photo?1/Math.tan(photo.fov*Rad/2):s.voyage?(gun?Math.min(3.9,2.18*ratio):(cam===4||deck)?Math.min(1.45,1.2*ratio)*zoom:Math.min(cam===2?1.95:2.05,1.75*ratio)*zoom):cam===2?1.46:cam===1?Math.min(1.96,2.55*ratio):Math.min(2.42,2.18*ratio);
    window.lastCam={eye,front,up,right,f,ratio,w:cv.clientWidth,h:cv.clientHeight,cam,hull};
    gl.viewport(0,0,w,h);gl.clearColor(.71,.81,.84,1);gl.clear(gl.COLOR_BUFFER_BIT|gl.DEPTH_BUFFER_BIT);
    for(const [name,value] of Object.entries({eye,right,up,front,boat:[s.x,-s.y,-s.yaw]}))gl.uniform3fv(uni[name],value);
    gl.uniform2f(uni.projection,f/ratio,f);
    gl.uniform1f(uni.season,seasonOf(s));gl.uniform1f(uni.exposure,photo?2**photo.ev:1);
    gl.uniform1f(uni.clock,s.time);gl.uniform1f(uni.speed,s.u);
    gl.uniform1f(uni.cruise,s.voyage?1:0);gl.uniform1f(uni.aim,-s.aim);
    const om=waveOmega(s),d=s.windFrom+Math.PI,turn=2*Math.PI;
    gl.uniform3f(uni.motion,s.heave,s.pitch,s.roll);
    gl.uniform2f(uni.phase,(om*s.time)%turn,(1.37*om*s.time)%turn);
    gl.uniform2f(uni.dirA,Math.cos(d),Math.sin(d));gl.uniform2f(uni.dirB,Math.cos(d+.35),Math.sin(d+.35));
    gl.uniform4f(uni.wave,.5*waveHeight(s),0,0,waveNumber(s));
    const q=quality(),half=s.voyage?q.half:0;
    gl.uniform3f(uni.grid,Math.round(s.x/4)*4,Math.round(-s.y/4)*4,half);
    gl.uniform1f(uni.cloud,clampTo((cloudOf(s)-.15)/.85,0,1));
    gl.uniform1f(uni.fog,Math.max(1.05e-7,3/visibility(s)**2));
    gl.uniform1f(uni.foam,clampTo((s.sea-2.5)/6,0,1)*shelter(s));
    const sky=skyLight(s);
    gl.uniform3fv(uni.sunDir,sky.dir);gl.uniform3fv(uni.light,sky.light);
    if(s.voyage){
      if(!terrain)terrain=meshRegion(rawRegion,tri,buffer);
      draw(clouds,4);
      for(const cell of terrain){
        if(cell.x===undefined || Math.hypot(cell.x-s.x,cell.y+s.y)<q.far)draw(cell.b,3);
      }
      for(let i=0;i<3;i++)if(!s.coastalMode&&afloat(s,i))draw(localTargets[i],0);
    }else draw(land,0);
    // From inside the bridge the hull's own walls are culled; the room is drawn in its own pass.
    const indoors=s.voyage&&typeof insideShip==='function'&&insideShip();
    if((cam===4||indoors)&&s.voyage){gl.enable(gl.CULL_FACE);gl.cullFace(gl.BACK);draw(boat,1);gl.disable(gl.CULL_FACE)}else draw(boat,1);
    draw(turret,5);draw(ocean,2);
    if(half)draw(seaGrid(),7);
    if(s.voyage)effects(s,local,hull);
    if(((cam===4&&!deck)||indoors)&&s.voyage&&typeof bridge!=='undefined'){
      gl.clear(gl.DEPTH_BUFFER_BIT);
      const room=[],lights=[];bridgeRoom(room,lights,s,hull);
      if(indoors)interiorRoom(room,lights,s,hull,tri,box);
      upload(fxRoom,room,0);upload(fxRoomGlow,lights,8);
    }
    if(s.voyage&&typeof launch!=='undefined'&&launch.campaign){
      const q=smokeQuads(s);
      if(q.length){gl.enable(gl.BLEND);gl.blendFunc(gl.SRC_ALPHA,gl.ONE_MINUS_SRC_ALPHA);gl.depthMask(false);
        upload(fxSmoke,q,9);gl.depthMask(true);gl.disable(gl.BLEND)}
    }
    if(s.voyage && s.time-s.shotTime<.44){
      const age=s.time-s.shotTime,arr=[];
      const a=[s.flashX,-s.flashY,3.94],b=[s.splashX,-s.splashY,s.lastHit?3.8:0];
      if(age<.095){
        cable(arr,a,b,.09,[1,.82,.39]);
        box(arr,...a,.95,.75,.73,[1,.68,.22]);
      }
      for(let i=0;i<16;++i){
        const t=i*2.39,d=(i%5+1)*age*2;
        const pos=[b[0]+Math.sin(t)*d,b[1]+Math.cos(t)*d,b[2]+age*(i%7+5)*4-63*age*age];
        box(arr,...pos,.52,.52,.82,s.lastHit?sunny:chalk);
      }
      gl.bindBuffer(gl.ARRAY_BUFFER,rope.b);gl.bufferData(gl.ARRAY_BUFFER,new Float32Array(arr),gl.DYNAMIC_DRAW);
      rope.n=arr.length/9;draw(rope,6);
    }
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
