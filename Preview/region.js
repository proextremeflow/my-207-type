// OpenFreeMap © OpenMapTiles Data from OpenStreetMap. ODbL 1.0, see Docs/Swina.md.
function stream(base64){
  const bytes=Uint8Array.from(atob(base64),c=>c.charCodeAt(0)), view=new DataView(bytes.buffer);
  let i=0;
  return {i16:()=>{i+=2;return view.getInt16(i-2,true)},u16:()=>{i+=2;return view.getUint16(i-2,true)},
          u32:()=>{i+=4;return view.getUint32(i-4,true)},byte:()=>bytes[i++]};
}
function loadCoast(data){
  const {u32,i16}=stream(data);
  if(u32()!==0x3256414e)throw Error('NAV2');
  const n=u32(),r=u32(),west=i16(),south=i16(),east=i16(),north=i16();
  const band=x=>Math.floor((x-south)/128),bands=[],edges=[],trail=[];
  for(let i=0;i<n;++i){
    const p={x:i16(),y:i16(),toX:i16(),toY:i16()};
    edges.push(p);
    for(let k=band(Math.min(p.x,p.toX));k<=band(Math.max(p.x,p.toX));k++)(bands[k]??=[]).push(p);
  }
  for(let i=0;i<r;++i)trail.push([i16(),i16()]);
  return {north,south,east,west,band,edges,trail,count:k=>bands[k]?.length||0,edge:(k,i)=>bands[k][i]};
}

function meshRegion(data,tri,buffer){
  const {u32,i16,u16,byte}=stream(data);
  if(u32()!==0x32415753)throw Error('SWA2');
  const count=u32(), base=[], cells=new Map();
  for(let i=0;i<count;++i){
    const col=[byte()/255,byte()/255,byte()/255], tier=byte(),np=u32(),ni=u32();
    const points=Array.from({length:np},()=>[i16(),i16(),i16()/10]);
    for(let j=0;j<ni;j+=3){
      const a=points[u16()],b=points[u16()],c=points[u16()];
      if(!tier){tri(base,a,b,c,col);continue}
      const x=Math.floor(a[0]/1600)*1600+800, y=Math.floor(a[1]/1600)*1600+800, key=x+65536*y;
      if(!cells.has(key))cells.set(key,{x,y,arr:[]});
      tri(cells.get(key).arr,a,b,c,col);
    }
  }
  return [{b:buffer(base)}, ...Array.from(cells.values(),v=>({x:v.x,y:v.y,b:buffer(v.arr)}))];
}
