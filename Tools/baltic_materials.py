"""Rebuild the Baltic materials in UE's PythonScript commandlet. Needs the textures from import_ship.py."""
import unreal as u

library = u.MaterialEditingLibrary
assets = u.EditorAssetLibrary
folder = '/Game/Baltic'
prop = u.MaterialProperty
noise = """
struct BalticNoise {
    float h(float2 p) {
        float3 v=frac(float3(p.xyx)*float3(.1031,.1030,.0973));
        v+=dot(v,v.yzx+33.33);
        return frac((v.x+v.y)*v.z);
    }
    float n(float2 p) {
        float2 i=floor(p),f=frac(p); f=f*f*(3-2*f);
        return lerp(lerp(h(i),h(i+float2(1,0)),f.x),lerp(h(i+float2(0,1)),h(i+1),f.x),f.y);
    }
    float f(float2 p) {
        float2x2 m=float2x2(1.63,1.21,-1.21,1.63);
        float a=.51*n(p); p=mul(m,p)+17;
        a+=.26*n(p); p=mul(m,p)+21;
        a+=.14*n(p); return a+.09*n(mul(m,p));
    }
} bn;
"""

SAMPLER = u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR

class Graph:
    def __init__(self,name,**kwargs):
        path=folder+'/'+name
        if assets.does_asset_exist(path):
            self.m=assets.load_asset(path)
            # One call can leave nodes behind, and a second water output breaks the material.
            for _ in range(20):
                if not library.get_num_material_expressions(self.m): break
                library.delete_all_material_expressions(self.m)
            assert not library.get_num_material_expressions(self.m),name
        else:
            self.m=u.AssetToolsHelpers.get_asset_tools().create_asset(name,folder,u.Material,u.MaterialFactoryNew())
        self.inputs={}
        self.heights={}
        for key,value in kwargs.items():
            self.m.set_editor_property(key,value)

    def add(self,key,cls,column=-2000,**props):
        y=self.heights.get(column,-600)
        exp=library.create_material_expression(self.m,cls,column,y)
        self.heights[column]=y+180
        for k,v in props.items():
            exp.set_editor_property(k,v)
        self.inputs[key]=exp
        return exp

    def vec(self,name,values):
        self.add(name,u.MaterialExpressionVectorParameter,parameter_name=name,default_value=u.LinearColor(*values,1))

    def env(self):
        self.add('Pos',u.MaterialExpressionWorldPosition)
        self.add('Eye',u.MaterialExpressionCameraPositionWS)
        self.add('Sec',u.MaterialExpressionTime)
        self.vec('SunDir',(.1,.8,.25))
        self.vec('Weather',(1,0,.2)) # daylight, twilight, cloud
        self.vec('SeaState',(.15,0,0)) # Beaufort / 10, speed, fog
        self.vec('ShipPos',(0,0,0))
        self.vec('BowDir',(1,0,0))

    def code(self,key,dim,args,body,column=-1100):
        inputs=args.split()
        expr=self.add(key,u.MaterialExpressionCustom,column,code=body,description=key,
                      output_type=getattr(u.CustomMaterialOutputType,'CMOT_FLOAT'+str(dim)))
        pins=[]
        for arg in inputs:
            pin=u.CustomInput()
            pin.set_editor_property('input_name',arg)
            pins.append(pin)
        expr.set_editor_property('inputs',pins)
        for arg in inputs:
            assert library.connect_material_expressions(self.inputs[arg],'',expr,arg),arg

    def tex(self,name,kind='DEFAULT'):
        """Texture object parameter for use inside custom code: Texture2DSample(Name,NameSampler,uv)."""
        self.add(name,u.MaterialExpressionTextureObjectParameter,parameter_name=name,
                 texture=assets.load_asset(folder+'/Tex/T_'+name),sampler_type=SAMPLER)

    def scalar(self,name,value):
        self.add(name,u.MaterialExpressionScalarParameter,parameter_name=name,default_value=value)

    def turn(self,key,source,frm,to):
        """Rotate a direction between the local frame of the mesh and the world."""
        self.add(key,u.MaterialExpressionTransform,-800,
                 transform_source_type=getattr(u.MaterialVectorCoordTransformSource,'TRANSFORMSOURCE_'+frm),
                 transform_type=getattr(u.MaterialVectorCoordTransform,'TRANSFORM_'+to))
        assert library.connect_material_expressions(self.inputs[source],'',self.inputs[key],''),key

    def save(self,**links):
        for slot,arg in links.items():
            assert library.connect_material_property(self.inputs[arg],'',getattr(prop,'MP_'+slot))
        library.recompile_material(self.m)
        assert assets.save_loaded_asset(self.m,False)
        u.log('Baltic ready '+self.m.get_name())

# One wave model for the vertices and the pixels. The two long trains are the same as
# Harbor::waveAt, so the hull rides the visible surface. Shorter waves only add shape.
waves = """
struct BalticWaves {
    float3 Off; float2 Grad; float Crest; float Part;
    void one(float2 p,float2 d,float k,float ph,float a,float q,float w) {
        float s,c; sincos(ph-k*dot(p,d),s,c); a*=w;
        Off+=float3(d*(-q*a*c),a*s);
        Grad+=d*(-k*a*c);
        Crest+=k*a*s;
    }
    void sum(float2 p,float dist,float4 A,float4 B,float4 Sea,float clock,float lo,float hi) {
        Off=0; Grad=0; Crest=0;
        float k=A.z, len=6.2832/max(k,1e-4), amp=Sea.x*Part;
        if (amp>1e-4) {
            one(p,A.xy,k,A.w,amp*.69,.62,1-smoothstep(lo*len,hi*len,dist));
            one(p,B.xy,B.z,B.w,amp*.31,.62,1-smoothstep(lo*len*.53,hi*len*.53,dist));
            const float ratio[9]={.71,.47,.36,.275,.205,.152,.112,.082,.057};
            const float spin[9]={.62,-.74,.21,-.38,.95,-1.02,.12,-.55,.44};
            [loop] for (int i=0;i<9;i++) {
                float kk=k/ratio[i], L=len*ratio[i], s,c; sincos(spin[i],s,c);
                float2 d=float2(A.x*c-A.y*s,A.x*s+A.y*c);
                float keep=Crest;
                one(p,d,kk,sqrt(9.81*kk)*clock+i*2.1,amp*(i<2?.22:.22+.24*saturate(Sea.x*.6-.2))*ratio[i]*(1+.35*sin(i*1.7)),.8,1-smoothstep(lo*L,hi*L,dist));
                if (i>2) Crest=lerp(keep,Crest,.25);     // short waves only roughen the breaking line
            }
        }
        // Harbour chop, present even when the simulated sea is calm.
        const float L2[3]={4.6,2.9,1.9};
        [loop] for (int j=0;j<3;j++) {
            float s,c; sincos(j*1.3-.9,s,c);
            float2 d=float2(A.x*c-A.y*s,A.x*s+A.y*c); float kk=6.2832/L2[j];
            float calm=Crest;
            one(p,d,kk,sqrt(9.81*kk)*clock+j,Sea.y*L2[j]*(.35+.65*saturate(Part*3)),.7,1-smoothstep(lo*L2[j],hi*L2[j],dist));
            Crest=calm;      // ripples never break
        }
    }
} bw;
"""

# The shore. Coast holds the signed distance to the shoreline and the shelter of Harbour::shelterAt, 12 m per texel.
# On the shoals the wave feels the bottom: it slows down, turns its crest along the beach, breaks where its height
# reaches seven tenths of the depth and runs up the sand as foam. Breakwaters stand in deep water and only cut it.
shore = """
struct BalticShore {
    float D,Lee,Hard,Break,H; float2 To;
    void find(Texture2D Map,SamplerState S,float4 At,float2 p,float4 Sea,float2 wind) {
        D=1000; Lee=1; To=0; Hard=0; Break=0; H=2*Sea.x;
        if (At.z<=0) return;
        float2 uv=float2((p.y-At.y)*At.w,(p.x-At.x)*At.z);
        if (any(saturate(uv)!=uv)) return;
        float2 c=Map.SampleLevel(S,uv,0).xy; D=c.x; Lee=c.y;
        float2 e=float2(14*At.w,14*At.z);
        To=float2(Map.SampleLevel(S,uv+float2(0,e.y),0).x-Map.SampleLevel(S,uv-float2(0,e.y),0).x,
                  Map.SampleLevel(S,uv+float2(e.x,0),0).x-Map.SampleLevel(S,uv-float2(e.x,0),0).x)/28;
        Hard=smoothstep(-1060,-940,p.x)*smoothstep(-620,-540,p.y)*(1-smoothstep(1300,1380,p.y));
        Hard=max(Hard,1-smoothstep(.3,.5,Lee));
        H*=Lee*lerp(.4,1,smoothstep(-.6,.4,dot(-To,wind)));
        Break=(1-Hard)*smoothstep(.32,.72,H/depth(D));
    }
    float depth(float d) { return .22+.017*max(d,0); }
    // How much of the open-sea wave train is left here.
    float part() {
        float wall=lerp(min(1,1.25/max(H*.62,.01)),1,smoothstep(4,70,D));
        return Lee*lerp((1-Break)*smoothstep(2,60,D),wall,Hard)*smoothstep(-7,1,D);
    }
    float phase(float2 p,float d,float w,float t) {
        float run=2/(.017*3.132)*(sqrt(depth(d))-.469);
        float ragged=.55*sin(p.x*.071+1.1*sin(p.y*.051))+.45*sin(p.y*.083-p.x*.038)+1.5*sin(p.x*.021+1.3*sin(p.y*.013))+1.2*sin(p.y*.029-.9*sin(p.x*.017));
        return w*(t+run)+ragged;
    }
    float crest(float2 p,float d,float w,float t) {
        float a=phase(p,d,w,t), top=min(H*1.15,.72*depth(d));
        float set=.60+.22*sin(a*.143+p.x*.006-p.y*.009)+.18*sin(p.x*.047+a*.31)*sin(p.y*.041-a*.23);
        a+=.85*sin(a);                                   // a steep face towards the beach, a long back
        float s=.5+.5*cos(a);
        return top*set*(s*s*(1.5-.5*s)-.34);
    }
    float lift(float2 p,float w,float t) { return Break>0 ? Break*crest(p,D,w,t)*smoothstep(-9,0,D) : 0; }
    // The water keeps below the ground behind the shoreline, whatever the sea does.
    float sink() { return 1.3*saturate(-D/9-.35); }
    float slope(float2 p,float w,float t) { return Break>0 ? Break*(crest(p,D+.6,w,t)-crest(p,D-.6,w,t))/1.2 : 0; }
    // Foam: a white roller on the face, its carpet behind, a lace edge on the sand.
    float foam(float2 p,float w,float t,float4 n) {
        // Against stone there is no beach to run up: the sea churns white along the foot of the wall.
        float churn=Hard*smoothstep(.45,1.9,H)*exp(-max(D-3.5,0)/(3+3.4*H))*(.6+.9*n.r)*(.72+.28*sin(w*t+p.x*.11-p.y*.07));
        if (Break<=0) return saturate(churn);
        float a=phase(p,D,w,t), since=frac(a/6.2832+.06);
        // A breaker tears into pieces along its crest. In a gale the water between them stays white.
        float storm=smoothstep(1,3.6,H), torn=smoothstep(.30-.22*storm,.66-.25*storm,n.g+.28*sin(a*.31+p.x*.023+p.y*.019));
        float roll=smoothstep(0,.05,since)*exp(-since*(5.2-2.2*storm))*torn;
        float carpet=(.24+.36*storm)*exp(-since*1.1)*(.35+.9*n.r);
        return churn+Break*saturate(1.15*roll+carpet+.30*exp(-max(D,0)/5))*smoothstep(.10,.5,H);
    }
} bs;
"""

# Bow wave and the trough along the sides, in ship coordinates (metres).
bow = """
struct BalticBow {
    float lift(float2 p,float3 ship,float2 dir,float speed) {
        float2 d=p-ship.xy; float x=dot(d,dir), y=abs(dot(d,float2(-dir.y,dir.x)));
        float s=saturate((abs(speed)-.5)*.16), arm=max(0,y-.35*max(0,16-x));
        float crest=exp(-pow(max(0,abs(y-(1.2+.34*max(0,18.6-x))))*.62,2))*smoothstep(-34,9,x)*(1-smoothstep(17,20,x));
        float trough=exp(-pow(y*.22,2))*exp(-pow((x+3)*.075,2));
        float stern=exp(-pow(y*.3,2))*exp(-pow((x+25)*.16,2));
        return s*(.62*crest-.3*trough+.34*stern);
    }
} bb;
"""

def sky():
    g=Graph('M_Sky',shading_model=u.MaterialShadingModel.MSM_UNLIT,two_sided=True,is_sky=True)
    g.env()
    g.add('Air',u.MaterialExpressionSkyAtmosphereViewLuminance)
    g.add('Disk',u.MaterialExpressionSkyAtmosphereLightDiskLuminance)
    g.code('SkyRGB',3,'Pos Eye Sec Weather Air Disk',noise+"""
float3 d=normalize(Pos-Eye);
float night=1-Weather.x;
// Stars on a direction grid: size and colour vary, thin air near the horizon hides them.
float3 stars=0;
[loop] for (int k=0;k<2;k++) {
    float scale=k?190:95;
    float3 a=abs(d); float2 uv=a.z>a.x&&a.z>a.y?d.xy/a.z:(a.x>a.y?d.yz/a.x:d.xz/a.y);
    uv=uv*scale+17*k+(a.z>a.x&&a.z>a.y?0:(a.x>a.y?41:83));
    float2 i=floor(uv), f=frac(uv)-.5;
    float r=bn.h(i+.5);
    float2 o=(float2(bn.h(i+3.1),bn.h(i+7.7))-.5)*.6;
    float glow=exp(-dot(f-o,f-o)*(k?260:150));
    float twinkle=.75+.25*sin(Sec*(2+r*5)+r*90);
    stars+=glow*step(.93,r)*pow(bn.h(i+9.3),3)*twinkle*lerp(float3(1,.82,.62),float3(.72,.84,1),bn.h(i+5.2));
}
stars*=night*night*smoothstep(.03,.32,d.z)*.55;
return Air+Disk+stars;
""")
    g.save(EMISSIVE_COLOR='SkyRGB')

def water():
    g=Graph('M_Sea',tangent_space_normal=False,two_sided=False,shading_model=u.MaterialShadingModel.MSM_SINGLE_LAYER_WATER)
    g.env()
    g.add('Flat',u.MaterialExpressionWorldPosition,world_position_shader_offset=u.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)
    for name in ('Ocean','Foam'): g.tex(name)
    g.add('Wake',u.MaterialExpressionTextureObjectParameter,parameter_name='Wake',texture=u.load_asset('/Engine/EngineResources/Black'),sampler_type=SAMPLER)
    g.add('WakeAt',u.MaterialExpressionVectorParameter,parameter_name='WakeAt',default_value=u.LinearColor(0,0,512,0))
    for name in ('WaveA','WaveB','SeaShape','Clock'):
        g.add(name,u.MaterialExpressionVectorParameter,parameter_name=name,default_value=u.LinearColor(1,0,0,0))
    # Four-component parameters reach custom code through an append of RGB and A.
    g.add('Coast',u.MaterialExpressionTextureObjectParameter,parameter_name='Coast',texture=u.load_asset('/Engine/EngineResources/Black'),sampler_type=SAMPLER)
    g.add('CoastAt',u.MaterialExpressionVectorParameter,parameter_name='CoastAt',default_value=u.LinearColor(0,0,0,0))
    for name in ('WaveA','WaveB','SeaShape','Clock','WakeAt','CoastAt'):
        j=g.add(name+'4',u.MaterialExpressionAppendVector,-1700)
        assert library.connect_material_expressions(g.inputs[name],'',j,'A') and library.connect_material_expressions(g.inputs[name],'A',j,'B'),name
    # Clock: simulated seconds, engine time when it was set, simulation rate. Keeps motion vectors right.
    g.code('Lift',3,'Flat Eye Sec WaveA4 WaveB4 SeaShape4 Clock4 ShipPos BowDir SeaState Coast CoastAt4',waves+shore+bow+"""
float2 p=Flat.xy*.01; float dist=length(Flat-Eye)*.01;
float dt=(Sec-Clock4.y)*Clock4.z; float4 A=WaveA4,B=WaveB4;
A.w+=sqrt(9.81*max(A.z,0))*dt; B.w+=1.37*sqrt(9.81*max(A.z,0))*dt;
bs.find(Coast,CoastSampler,CoastAt4,p,SeaShape4,A.xy); bw.Part=bs.part();
bw.sum(p,dist,A,B,SeaShape4,Clock4.x+dt,4,11);
float3 o=bw.Off; o.z+=bs.lift(p,sqrt(9.81*max(A.z,0)),Clock4.x+dt)*(1-smoothstep(700,1500,dist))-bs.sink(); o.z+=bb.lift(p,ShipPos,BowDir.xy,SeaState.y)*(1-smoothstep(120,220,dist));
return o*100;
""",-1500)
    g.code('Surface',4,'Flat Eye Sec WaveA4 WaveB4 SeaShape4 Clock4 ShipPos BowDir SeaState Ocean Foam Wake WakeAt4 Coast CoastAt4',waves+shore+bow+"""
float2 p=Flat.xy*.01; float3 ray=(Flat-Eye)*.01; float dist=length(ray);
float dt=(Sec-Clock4.y)*Clock4.z; float4 A=WaveA4,B=WaveB4;
A.w+=sqrt(9.81*max(A.z,0))*dt; B.w+=1.37*sqrt(9.81*max(A.z,0))*dt;
float t=Clock4.x+dt;
bs.find(Coast,CoastSampler,CoastAt4,p,SeaShape4,A.xy); bw.Part=bs.part();
bw.sum(p,dist,A,B,SeaShape4,t,40,170);
float ws=sqrt(9.81*max(A.z,0));
float2 grad=bw.Grad+bs.To*bs.slope(p,ws,t)*(1-smoothstep(250,900,dist));
float e=.6, near=1-smoothstep(120,220,dist);
if (near>0) grad+=near*float2(bb.lift(p+float2(e,0),ShipPos,BowDir.xy,SeaState.y)-bb.lift(p-float2(e,0),ShipPos,BowDir.xy,SeaState.y),
                              bb.lift(p+float2(0,e),ShipPos,BowDir.xy,SeaState.y)-bb.lift(p-float2(0,e),ShipPos,BowDir.xy,SeaState.y))/(2*e);
// Wind ripples: three scales of one computed spectrum, aligned with the wind.
float2 w=A.xy, q=float2(dot(p,w),dot(p,float2(-w.y,w.x)));
float gust=.62+.76*Texture2DSample(Foam,FoamSampler,q/float2(420,610)-float2(t*.006,0)).g;
float2 r=0;
r+=(Texture2DSample(Ocean,OceanSampler,q/24-float2(t*.052,0)).xy-.5)*.95;
r+=(Texture2DSample(Ocean,OceanSampler,float2(q.x*.94-q.y*.34,q.x*.34+q.y*.94)/8.3-float2(t*.094,t*.021)).xy-.5)*1.15;
r+=(Texture2DSample(Ocean,OceanSampler,float2(q.x*.81+q.y*.58,-q.x*.58+q.y*.81)/2.9-float2(t*.16,-t*.03)).xy-.5)*.85;
r+=(Texture2DSample(Ocean,OceanSampler,float2(q.x*.97+q.y*.26,-q.x*.26+q.y*.97)/83-float2(t*.021,-t*.004)).xy-.5)*.70;
r*=SeaShape4.z*gust;
// Persistent wake: red foam, green smoothed water behind the propellers.
float2 wuv=(p-WakeAt4.xy)/WakeAt4.z+.5; float4 trail=0;
float inside=all(saturate(wuv)==wuv)?1:0;
if (inside) trail=Texture2DSampleLevel(Wake,WakeSampler,wuv,0)*saturate((.5-max(abs(wuv.x-.5),abs(wuv.y-.5)))*12);
r*=1-.72*saturate(trail.g);
grad+=w*r.x+float2(-w.y,w.x)*r.y;
// Foam coverage. Crests break with the sea state, streaks follow the wind in a gale.
float2 d=p-ShipPos.xy; float x=dot(d,BowDir.xy), y=abs(dot(d,float2(-BowDir.y,BowDir.x)));
float speed=saturate((abs(SeaState.y)-.4)*.2);
float beam=3.5*(1-pow(saturate((x-2)/17.5),1.7));
float wash=exp(-pow(max(0,y-beam)*1.15,2))*smoothstep(-21,-12,x)*(1-smoothstep(17.5,19.3,x))*(.35+.65*smoothstep(4,15,x));
float arm=exp(-pow((y-(1.2+.34*max(0,18.6-x)))*(.72-.006*max(0,10-x)),2))*smoothstep(-46,12,x)*(1-smoothstep(16,19.5,x));
float4 f0=Texture2DSample(Foam,FoamSampler,p/19+bw.Off.xy*.03);
float4 f1=Texture2DSample(Foam,FoamSampler,p/5.3-float2(t*.006,t*.004));
float4 f2=Texture2DSample(Foam,FoamSampler,q/float2(88,15)-float2(t*.012,0));
// Breakers are long along the crest and torn along the wind.
float4 f3=Texture2DSample(Foam,FoamSampler,q/float2(31,83)-float2(t*.011,0));
// Share of white water after Monahan: 0.00000384 U^3.41, with U the wind in m/s.
float U=.836*pow(10*SeaState.x,1.5), share=saturate(3.84e-6*pow(U,3.41))*saturate(.15+bs.Lee);
float steep=bw.Crest/max(A.z*SeaShape4.x*bs.Lee,1e-3);
float top=lerp(1.75,.36,sqrt(saturate(share/.28)));
float breaking=smoothstep(top,top+.75,steep*(.55+.5*f2.g)+1.3*(f3.g-.5))*smoothstep(.0004,.004,share)*(.30+.75*f1.g)*(.52+.75*f0.r);
// Behind the crest old foam thins out, in a gale the wind draws it into streaks.
float old=smoothstep(top-1.0,top+.5,steep+1.3*(f2.r-.5))*saturate(share*5);
float gale=smoothstep(.02,.22,share)*smoothstep(.40,.80,f2.a)*.46+.34*old;
float cover=saturate(breaking+gale+speed*(1.05*wash+.75*arm)+trail.r);
cover=max(cover*lerp(1,.5,bs.Break),bs.foam(p,ws,t,Texture2DSample(Foam,FoamSampler,p/float2(118,97)+float2(t*.0015,0))));
float lace=saturate(.62*f1.r+.38*f0.r+.22*f1.b);
float4 f4=Texture2DSample(Foam,FoamSampler,p/1.9+float2(t*.011,-t*.007));
lace=saturate(lace*.82+(.34*f4.r+.12*f4.b)*(1-smoothstep(40,130,dist)));
float foam=smoothstep(.04,1.05,cover*1.30-(1-lace)*1.02);
foam=lerp(foam,cover*.42,smoothstep(90,900,dist));      // sub-pixel foam far away becomes a tint
return float4(grad,foam,trail.g);
""",-1200)
    # Facets that would mirror the world below the horizon show other water in reality. Bend them
    # until the mirrored ray skims the sea, so no black patches appear at low angles.
    g.code('Slope',3,'Surface Pos Eye',"""
float3 n=normalize(float3(-Surface.xy,1)), v=normalize(Eye-Pos);
float3 r=reflect(-v,n);
const float k=.10;
r.z=r.z<k ? k*exp(min(0,(r.z-k)/k))+.012 : r.z+.012;
return v.z>.01 ? normalize(v+normalize(r)) : n;
""",-800)
    g.code('White',1,'Surface','return saturate(Surface.z);',-800)
    g.code('Deep',3,'Surface','return lerp(float3(.30,.36,.37),float3(.83,.88,.89),pow(saturate(Surface.z*1.12),.8));',-800)
    # Slopes lost to distance return as roughness, so the far sea keeps its broad sun glitter.
    g.code('Finish',1,'Surface Flat Eye SeaShape4',"""
float dist=length(Flat-Eye)*.01, lost=smoothstep(8,900,dist);
float mss=.0009+.05*SeaShape4.z*SeaShape4.z*lost;
return clamp(lerp(pow(2*mss,.25)*.86,.62,saturate(Surface.z)),.045,.8);
""",-800)
    # Baltic water: green-brown coastal absorption. Units are 1/cm. Aerated wake scatters more.
    # Surf stirs up the sand, so the shoals turn from olive to a milky beige as the sea grows.
    g.code('Silt',1,'Flat Coast CoastAt4 SeaShape4 WaveA4',shore+"""
bs.find(Coast,CoastSampler,CoastAt4,Flat.xy*.01,SeaShape4,WaveA4.xy);
return (1-bs.Hard)*smoothstep(190,0,bs.D)*(.25+.75*smoothstep(.3,2.4,bs.H))*step(1e-9,CoastAt4.z);
""",-1000)
    g.code('Scatter',3,'Surface Silt','return lerp(float3(.00017,.00022,.00015),float3(.0021,.00185,.00135),Silt)*(1+2.6*saturate(Surface.w)+5*saturate(Surface.z));',-800)
    g.code('Absorb',3,'Surface Silt','return lerp(float3(.0082,.0056,.0098),float3(.0016,.0020,.0040),Silt);',-800)
    g.code('Phase',1,'Surface','return .25;',-800)
    g.code('Under',3,'Surface','return 1;',-800)
    out=g.add('Volume',u.MaterialExpressionSingleLayerWaterMaterialOutput,-400)
    for key,pin in (('Scatter','ScatteringCoefficients'),('Absorb','AbsorptionCoefficients'),('Phase','PhaseG'),('Under','ColorScaleBehindWater')):
        assert library.connect_material_expressions(g.inputs[key],'',out,pin),pin
    g.code('Spec',1,'Surface','return lerp(.255,.12,saturate(Surface.z));',-800)
    g.code('Bare',1,'Surface','return 0;',-800)
    g.save(NORMAL='Slope',BASE_COLOR='Deep',ROUGHNESS='Finish',SPECULAR='Spec',METALLIC='Bare',OPACITY='White',WORLD_POSITION_OFFSET='Lift')

def wake():
    """Foam that stays where it was made: the previous frame, faded, plus one capsule per vessel."""
    g=Graph('M_Wake',shading_model=u.MaterialShadingModel.MSM_UNLIT)
    g.add('TexCoord0',u.MaterialExpressionTextureCoordinate)
    g.add('Prev',u.MaterialExpressionTextureObjectParameter,parameter_name='Prev',texture=u.load_asset('/Engine/EngineResources/Black'),sampler_type=SAMPLER)
    g.add('Step',u.MaterialExpressionVectorParameter,parameter_name='Step',default_value=u.LinearColor(0,0,0,512))
    names=['Step']
    for i in range(7):
        for part in 'AB':
            g.add(part+str(i),u.MaterialExpressionVectorParameter,parameter_name=part+str(i),default_value=u.LinearColor(0,0,0,0))
            names.append(part+str(i))
    for name in names:
        j=g.add(name+'v',u.MaterialExpressionAppendVector,-1700)
        assert library.connect_material_expressions(g.inputs[name],'',j,'A') and library.connect_material_expressions(g.inputs[name],'A',j,'B'),name
    body="""
float2 uv=TexCoord0+Stepv.xy; float dt=Stepv.z, size=Stepv.w, px=1./1024;
float4 c=0;
if (all(saturate(uv)==uv)) {
    c=Texture2DSampleLevel(Prev,PrevSampler,uv,0);
    float4 n=.25*(Texture2DSampleLevel(Prev,PrevSampler,uv+float2(px,0),0)+Texture2DSampleLevel(Prev,PrevSampler,uv-float2(px,0),0)
                 +Texture2DSampleLevel(Prev,PrevSampler,uv+float2(0,px),0)+Texture2DSampleLevel(Prev,PrevSampler,uv-float2(0,px),0));
    c=lerp(c,n,saturate(dt*1.1));
}
c.r*=exp(-dt/16); c.g*=exp(-dt/55);
float2 p=(TexCoord0-.5)*size;
float4 a[7]={A0v,A1v,A2v,A3v,A4v,A5v,A6v}; float4 b[7]={B0v,B1v,B2v,B3v,B4v,B5v,B6v};
[loop] for (int i=0;i<7;i++) {
    if (b[i].x<=0) continue;
    float2 s=a[i].zw-a[i].xy; float h=saturate(dot(p-a[i].xy,s)/max(dot(s,s),1e-4));
    float d=length(p-a[i].xy-s*h)/b[i].y;
    c.r=max(c.r,b[i].x*(1-smoothstep(.35,1,d)));
    c.g=max(c.g,b[i].z*(1-smoothstep(.5,1.5,d)));
}
return float3(min(c.rg,1.2),0);
"""
    g.code('Trail',3,'TexCoord0 Prev '+' '.join(n+'v' for n in names),body)
    g.save(EMISSIVE_COLOR='Trail')

def ship():
    """Painted laminate hull and house, deck, glass and bare metal of the vessel, in mesh coordinates so it never swims."""
    g=Graph('M_Ship',used_with_instanced_static_meshes=True,used_with_nanite=True,tangent_space_normal=False)
    g.env()
    g.vec('Color',(.29,.34,.36))
    g.vec('Finish',(.5,.1,0))   # roughness, metalness, emission
    g.scalar('TypeID',1)
    g.scalar('Wet',0)
    g.scalar('Inside',0)        # window light at night, 0-1
    for name in ('Grime','Nonskid'): g.tex(name)
    g.add('Local',u.MaterialExpressionLocalPosition,included_offsets=u.PositionIncludedOffsets.EXCLUDE_OFFSETS)
    g.add('WN',u.MaterialExpressionVertexNormalWS)
    g.add('View',u.MaterialExpressionCameraVectorWS)
    g.turn('NL','WN','WORLD','LOCAL')
    g.turn('VL','View','WORLD','LOCAL')
    # x paint tone, y rust, z roughness change, w water film
    g.code('Wear',4,'Local NL WN TypeID Wet Grime',"""
float3 p=Local*.01, n=normalize(NL), a=abs(n);
float2 uv=a.z>.7?p.xy:(a.x>a.y?p.yz:p.xz);
float wall=1-smoothstep(.35,.75,a.z);
float4 g0=Texture2DSample(Grime,GrimeSampler,uv/5.7), g1=Texture2DSample(Grime,GrimeSampler,uv/1.31+.37);
float4 run=Texture2DSample(Grime,GrimeSampler,float2(uv.x/3.4,-p.z/11));
float big=TypeID==1?1:0;
float tone=.90+.16*g0.r+.05*(g1.b-.5);
float hull=big*(1-smoothstep(2.6,3.4,p.z))*wall;
tone*=1-.09*wall*big*smoothstep(.48,.9,run.g)*(.4+.9*g0.r);
tone*=lerp(1,.88+.12*smoothstep(.15,1.1,p.z+.35*(g0.r-.5)),hull);     // darker, slimy band above the waterline
float bleed=smoothstep(.70,.93,run.g)*smoothstep(.45,.75,g0.r);
float rust=big*.10*bleed*wall;   // laminate does not corrode: only faint runs from steel fittings
float salt=hull*smoothstep(.55,.85,g1.r)*(1-smoothstep(.5,1.7,p.z))*.16;
float film=saturate(Wet*(.55+.6*g0.r)+hull*(1-smoothstep(.15,.75,p.z+.3*(g0.r-.5))));
return float4(tone+salt,saturate(rust),(g0.r-.5)*.16+(g1.b-.5)*.07+g1.a*.05+rust*.35,film);
""",-1500)
    g.code('Relief',3,'Local NL TypeID Grime Nonskid Pos Eye Wet',"""
float3 p=Local*.01, n=normalize(NL), a=abs(n);
float near=1-smoothstep(45,160,length(Pos-Eye)*.01);
float2 s=0; int axis=a.z>.7?2:(a.x>a.y?0:1);
float2 uv=axis==2?p.xy:(axis==0?p.yz:p.xz);
if (TypeID==1) s=(Texture2DSample(Grime,GrimeSampler,uv/7.3).xy-.5)*.022;   // moulded laminate, no plate seams
if (TypeID==7) s=(Texture2DSample(Nonskid,NonskidSampler,uv/.9).xy*2-1)*.55*near*(1-.7*Wet);
if (TypeID==9) s=(Texture2DSample(Nonskid,NonskidSampler,uv/.22).xy*2-1)*.35*near;
s.y=-s.y;
float3 t=axis==2?float3(1,0,0):(axis==0?float3(0,1,0):float3(1,0,0)), b=axis==2?float3(0,1,0):float3(0,0,1);
return normalize(n+t*s.x+b*s.y);
""",-1500)
    g.turn('Nrm','Relief','LOCAL','WORLD')
    g.code('Albedo',3,'Color Wear TypeID',"""
if (TypeID==2) return float3(.006,.010,.012);
float3 c=Color*Wear.x;
c=lerp(c,float3(.17,.062,.022)*(.6+.8*Wear.x),Wear.y);
return c*lerp(1,TypeID==7||TypeID==9?.55:.86,Wear.w);
""",-700)
    g.code('Smooth',1,'Finish Wear TypeID',"""
if (TypeID==2) return .035;
float r=Finish.x+Wear.z;
return clamp(lerp(r,r*.34+.04,Wear.w),.06,.97);
""",-700)
    g.code('Metal',1,'Finish Wear TypeID','return TypeID==2?0:Finish.y*(1-Wear.y);',-700)
    g.code('Glow',3,'Color Finish TypeID Inside Local NL VL Weather',"""
float3 lit=Color*Finish.z;
if (TypeID==2) {
    // A shallow lit room behind each pane: ceiling lamps, back wall, darker floor.
    float3 p=Local*.01, n=normalize(NL), d=-normalize(VL);
    float run=1.9/max(.12,abs(dot(d,n))); float3 h=p+d*run;
    float deckhead=frac((h.z-1.7)/2.45);
    float lamp=smoothstep(.82,.9,deckhead)*step(.35,frac(h.x*.45+.2))*step(.25,frac(h.y*.6));
    float wall=.16+.34*deckhead+.22*step(.55,frac(h.x*.8+h.y*.7))*deckhead;
    lit=float3(1,.64,.33)*(wall+2.6*lamp)*Inside*.9+float3(.012,.017,.02)*Weather.x*wall;
}
return lit;
""",-700)
    g.save(BASE_COLOR='Albedo',ROUGHNESS='Smooth',METALLIC='Metal',EMISSIVE_COLOR='Glow',NORMAL='Nrm')

def room():
    """Surfaces of the bridge room from CC0 photographs; the mesh stores metres in its UV."""
    g=Graph('M_Room')
    g.add('TexCoord0',u.MaterialExpressionTextureCoordinate)
    g.add('Detail',u.MaterialExpressionTextureObjectParameter,parameter_name='Detail',texture=assets.load_asset(folder+'/Tex/T_RoomMetal'),sampler_type=SAMPLER)
    g.add('Chart',u.MaterialExpressionTextureObjectParameter,parameter_name='Chart',texture=assets.load_asset(folder+'/Tex/T_RoomChart'),sampler_type=SAMPLER)
    g.vec('Color',(.5,.5,.5))
    g.vec('Finish',(.5,0,0))        # roughness, metalness, emission
    g.vec('Print',(1,1,1))          # metres per repeat, strength of the tone, strength of the relief
    g.scalar('IsChart',0)
    g.code('Tex',4,'TexCoord0 Detail Print','return Texture2DSample(Detail,DetailSampler,TexCoord0/Print.x);')
    g.code('Skin',3,'Tex Color Print TexCoord0 Chart IsChart',"""
if (IsChart>.5) return pow(saturate(Texture2DSample(Chart,ChartSampler,float2((TexCoord0.x-4.065)/.55>2?0:(1-TexCoord0.y-.75)/.8,(TexCoord0.x-4.065)/.55)).rgb),2.2)*.92;
return saturate(Color*(1+(Tex.a*2-1)*Print.y));
""",-700)
    g.code('Nrm',3,'Tex Print','float2 n=(Tex.rg*2-1)*Print.z; return normalize(float3(n,1));',-700)
    g.code('Smooth',1,'Tex Finish','return clamp(Finish.x+(Tex.b-.5)*.35,.08,.97);',-700)
    g.code('Metal',1,'Finish','return Finish.y;',-700)
    g.code('Glow',3,'Finish Color','return Finish.z*Color;',-700)
    g.save(BASE_COLOR='Skin',NORMAL='Nrm',ROUGHNESS='Smooth',METALLIC='Metal',EMISSIVE_COLOR='Glow')

def ensign():
    g=Graph('M_Flag',two_sided=True,shading_model=u.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE)
    g.add('Sec',u.MaterialExpressionTime)
    g.add('TexCoord0',u.MaterialExpressionTextureCoordinate)
    g.scalar('Wind',.5)
    g.code('LocalMove',3,'TexCoord0 Sec Wind',"""
float x=TexCoord0.x, v=TexCoord0.y, t=Sec*(3.2+7*Wind), slack=1-saturate(Wind*1.6);
float a=sin(x*7.5-t)+.45*sin(x*13-t*1.7+v*2.2)+.2*sin(x*23-t*2.3-v*4);
return float3(16*x*x*slack*2.2,a*x*(7+9*Wind),-x*x*62*slack+2.5*x*sin(x*9-t));
""")
    g.turn('Move','LocalMove','LOCAL','WORLD')
    g.code('Cloth',3,'TexCoord0',"""
float weave=.94+.06*sin(TexCoord0.x*900)*sin(TexCoord0.y*560);
float hem=1-.12*step(.965,max(abs(TexCoord0.y*2-1),TexCoord0.x));
return (TexCoord0.y<.5?float3(.80,.80,.78):float3(.52,.012,.035))*weave*hem;
""")
    g.code('Thin',3,'Cloth','return Cloth*.45;',-700)
    g.code('Dull',1,'TexCoord0','return .82;')
    g.save(BASE_COLOR='Cloth',SUBSURFACE_COLOR='Thin',ROUGHNESS='Dull',WORLD_POSITION_OFFSET='Move')

def display():
    """Bridge displays: the live canvas behind a sheet of glass."""
    g=Graph('M_Screen',has_pixel_animation=True)
    g.add('TexCoord0',u.MaterialExpressionTextureCoordinate)
    g.add('Page',u.MaterialExpressionTextureObjectParameter,parameter_name='Page',texture=u.load_asset('/Engine/EngineResources/Black'),sampler_type=SAMPLER)
    g.scalar('Level',1)
    g.code('Picture',3,'TexCoord0 Page Level','return Texture2DSample(Page,PageSampler,TexCoord0).rgb*Level;')
    g.code('Black',3,'TexCoord0','return .004;')
    g.code('Glass',1,'TexCoord0','return .38;')
    g.code('Sheen',1,'TexCoord0','return .22;')
    g.save(EMISSIVE_COLOR='Picture',BASE_COLOR='Black',ROUGHNESS='Glass',SPECULAR='Sheen')

def foliage():
    g=Graph('M_Leaf',two_sided=True,shading_model=u.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE,
            blend_mode=u.BlendMode.BLEND_MASKED,used_with_instanced_static_meshes=True,used_with_nanite=True,opacity_mask_clip_value=.36)
    g.add('Pos',u.MaterialExpressionWorldPosition)
    g.add('Sec',u.MaterialExpressionTime)
    g.add('TexCoord0',u.MaterialExpressionTextureCoordinate)
    g.add('Own',u.MaterialExpressionPerInstanceRandom)
    g.tex('Leaves')
    g.vec('Color',(1,1,1))
    g.scalar('Wind',.3)
    g.scalar('Bare',0)          # share of leaves gone in late autumn and winter
    g.code('Sample',4,'TexCoord0 Leaves','return Texture2DSampleBias(Leaves,LeavesSampler,TexCoord0,-.7);')
    g.code('Tint',3,'Sample Color Own Pos',"""
float3 c=Sample.rgb*Color*(.72+.5*Own);
return lerp(c,c.grb*float3(1.1,.95,.8),.16*frac(Own*7.3));
""",-700)
    g.code('Through',3,'Tint','return Tint*float3(.75,.85,.35);',-500)
    g.code('Cut',1,'Sample TexCoord0 Bare Own',noise+'return Sample.a*step(Bare,bn.h(floor(TexCoord0*float2(34,17))+Own*31));',-700)
    g.code('Sway',3,'Pos Sec TexCoord0 Wind Own',"""
float3 p=Pos*.01; float s=Sec*(1+1.6*Wind);
float big=sin(s*1.1+Own*40+p.x*.05), small=sin(s*4.1+p.x*2.1+p.y*1.7+p.z*2.6);
return float3(big*(2+14*Wind)+small*3*Wind,big*(1+8*Wind)+small*3*Wind,small*2*Wind)*saturate(p.z*.2);
""")
    g.code('Dull',1,'TexCoord0','return .74;')
    g.save(BASE_COLOR='Tint',SUBSURFACE_COLOR='Through',OPACITY_MASK='Cut',ROUGHNESS='Dull',WORLD_POSITION_OFFSET='Sway')

def surface():
    g=Graph('M_Coast',used_with_instanced_static_meshes=True,used_with_nanite=True)
    g.env()
    g.vec('Color',(.29,.34,.36))
    g.vec('Finish',(.58,.14,0)) # roughness, metalness, light emission
    g.add('TypeID',u.MaterialExpressionScalarParameter,parameter_name='TypeID',default_value=0)
    g.add('Nrm',u.MaterialExpressionVertexNormalWS)
    g.code('Detail',3,'Pos Nrm ShipPos BowDir TypeID',noise+"""
float3 p=Pos*.01;
float3 n=Nrm;
if (TypeID==1 || TypeID==2) {
    p-=ShipPos;
    p.xy=float2(dot(p.xy,BowDir.xy),dot(p.xy,float2(-BowDir.y,BowDir.x)));
    n.xy=float2(dot(n.xy,BowDir.xy),dot(n.xy,float2(-BowDir.y,BowDir.x)));
}
float2 uv=abs(n.z)>.72 ? p.xy : float2(abs(n.x)>abs(n.y)?p.y:p.x,p.z);
if(TypeID==3) uv.x=dot(p.xy,normalize(float2(-n.y,n.x)+.0001));
float stains=bn.f(uv*float2(2.6,.24));
float grit=bn.n(uv*94);
float dye=.7+.42*bn.f(uv*.78)+.13*grit;
float pane=0,light=0;
if (TypeID==3 && abs(n.z)<.33) {
    float2 q=uv/float2(3.2,3.35);
    float2 edge=abs(frac(q)-.5);
    float shade=bn.h(floor(q));
    float2 f=frac(q)-.5; float far=saturate(length(fwidth(uv))*2.2);
    float open=(1-smoothstep(.225,.245,edge.x))*(1-smoothstep(.28,.297,edge.y));
    float bars=lerp(step(.014,edge.x)*step(.010,abs(f.y-.10)),.94,far);
    pane=open*bars;
    light=step(.66,shade)*pane*(.22+shade*.55)*(.65+.5*step(.12,f.y+.4*frac(shade*17)));
    dye*=1-.14*step(.47,edge.y);                                   // floor joints
    dye*=1-.45*open*(1-bars);                                      // shaded frame
    dye*=1+.28*(1-open)*(1-smoothstep(.27,.285,edge.x))*(1-smoothstep(.325,.34,edge.y));   // light surround
    dye*=1-.30*(1-open)*step(edge.x,.27)*smoothstep(-.40,-.335,f.y)*step(f.y,-.335);       // stain below the sill
    dye*=lerp(.72,1,smoothstep(1.4,3.4,p.z));                      // darker plinth
}
if(TypeID==1) {
    dye*=1-.23*smoothstep(.59,.84,stains);
    dye*=.62+.38*smoothstep(.1,.62,p.z+.22*stains);
}
if(TypeID==4) dye*=.85+.22*step(.18,frac(uv.x*4.1));
if(TypeID==5) dye*=.62*(.20+.50*stains+.30*bn.n(uv*5.2)+.26*bn.f(uv*.06));
return float3(dye,pane,light);
""",-1450)
    g.code('Albedo',3,'Color Detail TypeID Weather',"""
float3 paint=Color*Detail.x;
if(TypeID==5) paint=lerp(dot(paint,float3(.3,.6,.1)),paint,1.25)*float3(1.02,1,.82);
if(TypeID==3) paint=lerp(paint*.75,float3(.028,.062,.098)+Weather.x*.066,Detail.y);
if(TypeID==1) paint+=float3(.093,.037,.012)*saturate((.718-Detail.x)*4);
return paint;
""",-950)
    g.code('Light',3,'Albedo Weather Detail Finish TypeID',"""
float3 lit=Albedo*(Finish.z+.045+.045*Weather.x);
lit+=float3(2.7,1.28,.45)*Detail.z*pow(1-Weather.x,2);
if(TypeID==2) lit+=float3(.031,.085,.136)*(.12+Weather.x)+float3(.17,.067,.017)*(1-Weather.x);
return lit;
""",-450)
    g.code('Wetness',1,'Detail Finish Weather TypeID',"""
float wet=(TypeID==4?.31:.18)*smoothstep(.42,.91,Weather.z);
return clamp(Finish.x+.42*(Detail.x-.96)-wet-Detail.y*.36,.095,.99);
""",-800)
    g.code('Metal',1,'Finish','return Finish.y;')
    g.save(BASE_COLOR='Albedo',EMISSIVE_COLOR='Light',ROUGHNESS='Wetness',METALLIC='Metal')

def rain():
    g=Graph('M_Rain',shading_model=u.MaterialShadingModel.MSM_UNLIT,two_sided=True,
            blend_mode=u.BlendMode.BLEND_TRANSLUCENT,used_with_instanced_static_meshes=True)
    g.add('RandVal',u.MaterialExpressionPerInstanceRandom)
    g.add('Sec',u.MaterialExpressionTime)
    g.add('TexCoord0',u.MaterialExpressionTextureCoordinate)
    g.vec('Fall',(.1,.2,1))
    g.vec('Color',(.45,.58,.68))
    g.code('Drift',3,'RandVal Sec Fall',"""
float v=frac(RandVal*43+Sec*(.78+RandVal*.33)*Fall.z);
return float3(Fall.xy*500,-1350)*v;
""")
    g.add('Pos',u.MaterialExpressionWorldPosition)
    g.add('Eye',u.MaterialExpressionCameraPositionWS)
    g.code('Fade',1,'TexCoord0 Fall Pos Eye',"""
float2 k=saturate(1-abs(TexCoord0*2-1));
float d=length(Pos-Eye)*.01;
return k.x*k.x*k.y*(Fall.z<.4?.8:.5)*smoothstep(.9,2.6,d)*(1-smoothstep(9,13,d));
""")
    g.save(EMISSIVE_COLOR='Color',OPACITY='Fade',WORLD_POSITION_OFFSET='Drift')

def spray():
    """Clouds of drops thrown up by the bow and the breakwaters, see Spray.cpp."""
    g=Graph('M_Spray',shading_model=u.MaterialShadingModel.MSM_UNLIT,two_sided=True,
            blend_mode=u.BlendMode.BLEND_TRANSLUCENT,used_with_instanced_static_meshes=True)
    g.add('TexCoord0',u.MaterialExpressionTextureCoordinate)
    g.add('Alpha',u.MaterialExpressionPerInstanceCustomData,data_index=0,const_default_value=0)
    g.add('Seed',u.MaterialExpressionPerInstanceCustomData,data_index=1,const_default_value=0)
    g.add('Pos',u.MaterialExpressionWorldPosition)
    g.add('Eye',u.MaterialExpressionCameraPositionWS)
    g.add('Soft',u.MaterialExpressionDepthFade,fade_distance_default=45)
    g.vec('Color',(.6,.65,.68))
    g.tex('Foam')
    g.code('Cloud',1,'TexCoord0 Alpha Seed Foam Pos Eye Soft',"""
float2 q=TexCoord0, o=float2(frac(Seed*.731),frac(Seed*.417)); float d=length(q*2-1);
// Torn cloud drawn out along the throw, with a grain of drops.
float a=Texture2DSample(Foam,FoamSampler,q*float2(.23,.17)+o).g, b=Texture2DSample(Foam,FoamSampler,q*float2(.83,.5)+o.yx).g;
float s=Texture2DSample(Foam,FoamSampler,q*float2(.6,.22)+o).a, g=Texture2DSample(Foam,FoamSampler,q*float2(.9,.6)+o).b;
float k=smoothstep(0,.7,(1-d)*1.2+(.5*a+.3*b+.2*s-.56)*1.9-.12)*smoothstep(0,.35,1-d)*(.5+.6*s)*(.8+.9*(g-.35));
return saturate(Alpha*k)*Soft*smoothstep(1.2,5,length(Pos-Eye)*.01);
""")
    g.save(EMISSIVE_COLOR='Color',OPACITY='Cloud')

# Facades and pavings of the town. The pattern number comes with the mesh (Tools/city_mesh.py).
town = noise+"""
struct BalticTown {
    float3 C,E; float R; BalticNoise bn;
    float box(float2 f,float2 ext,float2 e) { float2 d=smoothstep(ext+e,ext-e,abs(f)); return d.x*d.y; }
    void run(float3 paint,float2 uv,int k,float seed,float4 A,float4 B,float3 p,float dist,float3 sky,float own) {
        C=paint; E=0; R=.78; float night=pow(1-saturate(sky.x),2);
        float far=smoothstep(150,900,dist);
        float stain=bn.f(float2(p.x+p.y,p.z*.35)*.21);
        if (k==1||k==2||k==3||k==17) {
            float2 bay=k==1||k==17?float2(2.9,3.):(k==2?float2(3.1,2.85):float2(3.6,3.15));
            float2 cell=floor(uv), f=frac(uv)-.5, e=(.006+dist*.00045)/bay;
            float r=bn.h(cell+seed*91), r2=bn.h(cell*1.7+seed*37+5);
            float2 size=k==2?float2(.315,.245):(k==3?float2(.42,.36):float2(.185,.255));
            float shop=(k==1||k==17)&&seed>.62&&cell.y==0?1:0; if (shop) size=float2(.38,.33);
            f.y-=.02;
            float open=box(f,size,e);
            float surround=box(f,size+float2(.04,.035),e)-open;
            float below=box(f-float2(0,-size.y-.03),float2(size.x+.05,.02),e);
            C*=lerp(.86+.28*(k==17?A.r:A.b),1,far)*(.84+.3*stain);
            if (k==17) C*=.8+.4*A.r;
            if (k!=3) C=lerp(C,k==17?float3(.62,.58,.50):saturate(C*1.28+.05),surround*.75);
            C*=1-.45*below;
            if (k==2) C*=1-.28*(1-box(f+float2(0,.02),float2(.492,.49),e*.6))*(1-far);   // joints between the slabs
            C*=lerp(1,.72+.28*smoothstep(0,.5,uv.y),step(uv.y,.5));
            // Frame bars, then curtain or dark room behind the pane.
            float2 g=f/size; float w=k==3?.02:.05;
            float bars=1-saturate(max(1-smoothstep(w,w+e.x*3,abs(abs(g.x)-(k==1||k==17?0:.33))),max(1-smoothstep(w,w+e.y*3,abs(g.y-.35)),smoothstep(.90-e.x*3,.90,max(abs(g.x),abs(g.y))))));
            bars=lerp(bars,.82,smoothstep(120,420,dist));
            float curtain=step(.35,r2)*(k==3?.35:1)*smoothstep(.30+.5*r,.34+.5*r,abs(g.x))+step(.86,r2)*step(0,g.y);
            float3 room=lerp(float3(.018,.023,.028),float3(.34,.33,.30),saturate(curtain)*.62);
            float3 pane=lerp(k==3?float3(.12,.13,.13):float3(.70,.69,.66),room,bars);
            C=lerp(C,pane,open); R=lerp(.86,.07,open*bars);
            float lit=step(k==3?.66:.60,r)*open*bars;
            float3 lamp=r2<.07?float3(.50,.66,1):lerp(float3(1,.42,.12),float3(1,.64,.30),r2);
            E=lamp*lit*(.35+.9*frac(r*7.7))*(.55+.45*saturate(g.y+1))*(1-.4*saturate(curtain))*night*(shop?2.4:1.15);
        } else if (k==18) {
            float2 cell=floor(uv), f=frac(uv)-.5; float2 e=(.006+dist*.00045)/float2(6,7);
            float rib=abs(frac(uv.x*24)-.5)*2; C*=lerp(.80+.34*smoothstep(.2,.8,rib),1,smoothstep(40,160,dist))*(.78+.4*stain);
            float r=bn.h(cell+seed*53), band=box(f-float2(0,.30),float2(.47,.075),e), gate=step(.72,r)*box(f-float2(0,-.22),float2(.34,.28),e);
            C=lerp(C,float3(.10,.13,.14),band); C=lerp(C,C*.45+.12,gate)*(1-.3*gate*step(.86,frac(uv.y*14)));
            R=lerp(.52,.12,band); E=float3(1,.80,.52)*band*step(.4,r)*night*1.2;
        } else if (k==4) { C*=lerp(.62+.76*A.r,1,far)*(.82+.32*stain); R=.88; }
        else if (k==5) { C*=lerp(.50+A.g,1,far)*(.74+.5*bn.f(uv*.35+seed*40)); R=.80; }
        else if (k==6) { C*=lerp(.78+.36*smoothstep(.1,.4,abs(frac(uv.x*2.2)-.5)),1,smoothstep(40,200,dist))*(.85+.28*stain); R=.45; }
        else if (k==7) { C*=(.70+.60*B.a)*(.78+.42*bn.f(p.xy*.11+p.z*.4)); R=.88; }
        else if (k==8) { C*=(.66+.68*B.r)*(.80+.36*bn.f(p.xy*.09)); R=.90-.35*smoothstep(.75,1,sky.z); }
        else if (k==9) { C*=(.60+.80*B.g)*(.84+.3*bn.f(p.xy*.13)); R=.88-.3*smoothstep(.75,1,sky.z); }
        else if (k==10) { R=.05; }
        else if (k==11) { R=.06; float r=frac(seed*13.7+.21); E=lerp(float3(1,.66,.34),float3(1,.86,.66),r)*step(.28,r)*night*2.1; }
        else if (k==12) { R=.4; E=paint*(.10+9*night); }
        else if (k==13) { C*=(.45+1.1*A.a)*(.7+.6*bn.f(p.xy*.5+p.z)); R=.92-.45*(1-smoothstep(.3,1.3,p.z)); C*=lerp(.42,1,smoothstep(.25,1.2,p.z)); }
        else if (k==14) { C*=.90+.16*bn.f(uv*.6); R=.30; }
        else if (k==15) { C*=(.55+.9*B.b)*(.62+.76*bn.f(p.xy*.045)); C=lerp(C,C*float3(1.25,1.08,.72),saturate(bn.f(p.xy*.021+9)*1.6-.5)); R=.95; }
        else if (k==16) { C*=(.86+.28*A.b)*(.86+.26*bn.f(p.xy*.10))*lerp(float3(.50,.53,.60),float3(1,1,1),smoothstep(.2,1.1,p.z)); R=lerp(.45,.96,smoothstep(.15,.8,p.z)); }
        else if (k==19) {
            const float3 q[10]={float3(.78,.79,.78),float3(.78,.79,.78),float3(.42,.44,.46),float3(.42,.44,.46),float3(.02,.02,.025),float3(.05,.055,.06),float3(.035,.075,.20),float3(.33,.02,.02),float3(.12,.15,.17),float3(.40,.36,.28)};
            C=paint*q[min(9,(int)(own*10))]; R=.24;
        } else C*=.86+.24*stain;
    }
} bt;
"""

def city():
    """Every house, street, quay, ship and car of the harbour, in one opaque material."""
    g=Graph('M_City',used_with_instanced_static_meshes=True,used_with_nanite=True)
    g.env()
    g.add('Paint',u.MaterialExpressionVertexColor)
    g.add('At',u.MaterialExpressionTextureCoordinate,coordinate_index=0)
    g.add('Kind',u.MaterialExpressionTextureCoordinate,coordinate_index=1)
    g.add('Own',u.MaterialExpressionPerInstanceRandom)
    g.vec('Turf',(1,1,1))                          # season: tint of the grass
    g.add('Snow',u.MaterialExpressionScalarParameter,parameter_name='Snow',default_value=0)
    g.add('Nrm',u.MaterialExpressionVertexNormalWS)
    for name in ('CityA','CityB'): g.tex(name)
    head=town+"""
int k=(int)round(Kind.x); float3 p=Pos*.01, n=Nrm; float dist=length(Pos-Eye)*.01;
bool wall=k==1||k==2||k==3||k==17;            // these count bays and storeys, so the photograph follows the world
float2 t=normalize(float2(-n.y,n.x)+1e-4), m=wall?float2(dot(p.xy,t),p.z):At;
float size=k==5||k==9?2:(k==8||k==7||k==13||k==15?4:3);
float4 A=Texture2DSample(CityA,CityASampler,m/size), B=Texture2DSample(CityB,CityBSampler,m/size);
bt.run(pow(abs(Paint),2.2),At,k,Kind.y,A,B,p,dist,Weather,Own);
if (k==15) bt.C*=Turf;
if (k==5||k==15||k==16) bt.C=lerp(bt.C,float3(.74,.78,.84)*(.8+.3*bt.bn.f(p.xy*.2)),Snow*(k==16?saturate(p.z-1):.85));
"""
    args='Paint At Kind Own Nrm Pos Eye Weather CityA CityB Turf Snow'
    g.code('Albedo',4,args,head+'return float4(bt.C,bt.R);')
    g.code('Glow',3,args,head+'return bt.E;')
    g.code('Skin',3,'Albedo','return saturate(Albedo.rgb);',-700)
    g.code('Rough',1,'Albedo','return clamp(Albedo.a,.05,1);',-700)
    g.save(BASE_COLOR='Skin',ROUGHNESS='Rough',EMISSIVE_COLOR='Glow')

def people():
    """Walkers. The mesh stores the first harmonic of its walk, so no skeleton has to be evaluated."""
    g=Graph('M_People',used_with_instanced_static_meshes=True,used_with_nanite=True)
    g.add('Paint',u.MaterialExpressionVertexColor)
    for i in range(4): g.add('U%d'%i,u.MaterialExpressionTextureCoordinate,coordinate_index=i)
    g.add('Own',u.MaterialExpressionPerInstanceRandom)
    g.add('Sec',u.MaterialExpressionTime)
    g.add('Pace',u.MaterialExpressionPerInstanceCustomData,data_index=0,const_default_value=0)     # 0 stands, 1 walks
    g.add('Team',u.MaterialExpressionPerInstanceCustomData,data_index=1,const_default_value=0)     # 0 ship, 1 shore
    # A pace below zero is a place in the cycle set by the game: -1 the start, -2 the end.
    g.code('Step',3,'U0 U1 U2 Own Sec Pace',"""
float s,c; sincos(6.2832*(Pace<0 ? -1-Pace : Sec*.92+Own*7),s,c); if (Pace<0) Pace=1;
float3 o=float3(U0.xy,U1.x)*c+float3(U1.y,U2.xy)*s; o.y=-o.y;
return o*100*Pace;
""")
    g.turn('Move','Step','INSTANCE','WORLD')
    g.code('Skin',3,'Paint U3 Own Team',"""
float3 c=pow(abs(Paint),2.2); int k=(int)round(U3.x);
const float3 q[8]={float3(.75,.74,.70),float3(.05,.09,.20),float3(.42,.05,.05),float3(.09,.10,.11),float3(.55,.40,.10),float3(.10,.26,.22),float3(.55,.22,.28),float3(.28,.42,.55)};
if (k>2) { if (Team>.5) c=k==3?float3(.62,.72,.02):k==4?float3(.80,.52,.03):float3(.045,.05,.055); }
else if (k>0) c=lerp(c,q[(int)(frac(Own*(k==1?13.7:29.3))*7.99)],.8);
return c;
""")
    g.code('Dull',1,'Own','return .82;')
    g.save(BASE_COLOR='Skin',ROUGHNESS='Dull',WORLD_POSITION_OFFSET='Move')

only=set(filter(None,__import__('os').environ.get('BALTIC_ONLY','').split(',')))
for make in (sky,water,wake,ship,room,ensign,display,foliage,surface,rain,spray,city,people):
    if not only or make.__name__ in only: make()
u.log('Baltic materials finished')
