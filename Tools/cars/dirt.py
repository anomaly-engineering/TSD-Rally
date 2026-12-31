# Dirt on the cars, for the materials of cars_auto.py, which runs this file inside itself. The amounts come from FRallyDirt (RallyDirt.h):
# Dirt 0 to 1, Snow = how much of it is snow, Wet 0 (dry dust) to 1 (wet mud), Tread = what sticks to the tyres, Axles = where the wheels are.
# The picture CarDirt is drawn by dirt_map.py. Everything hangs on the undented local position, so it sticks to the body.
def dirt_map():
    """The picture as a texture asset; made anew only if its source is there."""
    src = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()) + "Import/Cars/CarDirt.png"
    if __import__("os").path.exists(src):
        t = unreal.AssetImportTask()
        t.filename, t.destination_path, t.automated, t.replace_existing = src, OUT, True, True
        TOOLS.import_asset_tasks([t])
        x = unreal.load_asset(OUT + "/CarDirt")
        x.set_editor_property("srgb", False)
        x.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_BC7)
        LIB.save_loaded_asset(x)
    return unreal.load_asset(OUT + "/CarDirt")


def dirt_pins(m, *more):
    """Inputs that both materials share."""
    t = node(m, unreal.MaterialExpressionTextureObjectParameter, -1800, 2200, parameter_name="CarDirt", texture=unreal.load_asset(OUT + "/CarDirt"), sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    return [("Drt", t, "")] + [(n, node(m, unreal.MaterialExpressionScalarParameter, -1800, 2300 + 70 * i, parameter_name=n, default_value=v), "") for i, (n, v) in enumerate((("Dirt", 0.0), ("Snow", 0.0), ("Wet", 0.0)) + more)]


DIRT_HEAD = r"""
#define DT(v,s) Drt.SampleGrad(View.MaterialTextureBilinearWrapedSampler,(v)*(s),float2(gF*(s),0),float2(0,gF*(s)))
"""

# After the paint and before the light: changes al, ro, me, coat, b, em.
DIRT_BODY = r"""
bool inside=U1.y>.5&&U1.y<1.5; int pt=(int)(Part+.5); float dull=0;
bool open=Axles.z>.5; // no roof, no doors, no wings: the dirt gets everywhere, also a little into the cockpit
if(Dirt>.001&&(open||(!inside&&id!=6))&&id!=11&&id!=4){
 float A=saturate(Dirt), W=saturate(Wet), fast=pow(A,.6), dep=0, film=0, fan=0, rise=0, few=0, drag=0; float tread=0;
 if(pt==0){
  float dF=p.z-Axles.x, dR=p.z-Axles.y, hy=p.y+.155, wob=F.fbm(float2(p.z*2.6+(p.x>0?5.1:0),p.y*3.1+p.x*1.7))-.5, up=saturate(q.y), sd=F.ss(.30,.65,abs(q.x));
  // what a wheel throws up lands in a wedge behind it that opens backwards; most of it close by
  #define FAN(d,l) (F.ss(.14,.34,d)*exp(-max(0,(d)-.36)/(l))*F.ss(.20+.26*(d),-.22+.08*(d),p.y+wob*.42))
  float f1=FAN(dF,.85), f2=FAN(dR,.80); fan=max(f1,f2)*F.ss(.28,.42,ax);
  float rF=length(float2(dF,hy)), rR=length(float2(dR,hy)), arch=max(F.ss(.47,.35,rF)*lerp(.30,1,F.ss(-.25,.25,dF)),F.ss(.47,.35,rR)*lerp(.30,1,F.ss(-.25,.25,dR)))*step(.42,ax);
  float sill=F.ss(.02,-.30,p.y+wob*.30), back=max(F.ss(.0,.75,q.z),.55*F.ss(Axles.y+.38,Axles.y+.66,p.z+wob*.25))*F.ss(Axles.y+.15,Axles.y+.45,p.z)*lerp(.42,.84,F.ss(.62,-.10,p.y+wob*.45)), nose=F.ss(.15,.6,-q.z)*F.ss(.26,-.26,p.y+wob*.3)*.55, under=saturate(-q.y)*F.ss(.25,-.05,p.y)*.8;
  dep=saturate(max(max(fan,sill*.72),max(arch*.95,max(back,max(nose,under))))+.30*(1-VA)*F.ss(.5,0,p.y));
  float band=F.ss(.80,.10,p.y); film=.05+.07*up*F.ss(.75,.55,p.y)+.10*band+.95*dep+.75*back; few=.28*band+.72*dep; drag=sd*(.16*band+.85*max(fan,sill*.5))+back*.35;
  rise=.22*(1-exp(-max(0,dF-.3)*1.4))*F.ss(Axles.y-.1,Axles.y-.5,p.z)+.20*(1-exp(-max(0,dR-.3)*1.6))*step(Axles.y,p.z);
 }
 if(open&&pt==0){ if(inside||id==6){ dep=0; rise=0; drag=0; few=.22; film=.10+.22*saturate(q.y); } else { float all=F.ss(.55,-.15,p.y+.25*(F.fbm(p.zy*4+p.x*3)-.5))*F.ss(Axles.x+.05,Axles.x+.5,p.z); dep=max(dep,.74*all); film=max(film,.10+.8*dep); few=max(few,.25+.6*dep); } }
 if(pt==1){
  float rr=length(p.yz), inw=saturate(-dot(normalize(p.yz+1e-5),q.yz)); bool ty=id==5||(id==23&&rr>.2);
  dep=ty?.50*F.ss(.27,.325,rr)+.18*F.ss(.235,.215,rr):id==27?0:.24+.65*inw*F.ss(.10,.17,rr); film=id==27?.10:ty?.62:.42+.3*inw; few=id==27?.1:.45;
  if(id==5){ float gr=saturate(1-(VC.r/.020-.35)/.65); tread=saturate(Tread.a*(.42+.55*gr)*(.75+.5*F.fbm(float2(atan2(p.y,p.z)*7,p.x*24)))); film*=.35; dep=.35*gr; few=.1; }
 }
 else if(pt==2){ dep=.55; film=.55; few=.5; }
 float cT=pow(dep,1.5)*pow(A,1.25)*(.90+.10*W), sT=saturate(fast*few*(1+.35*W)), gT=saturate(fast*drag), S=0, fi=0, rim=0, tone=0, grain=0, ws=0; float3 g=0;
 float3 wt=pow(abs(q),5); wt/=wt.x+wt.y+wt.z; float e=max(.0008,gF*.8), soft=.05+saturate(gF*45)*.30;
 [loop] for(int k=0;k<3;k++){ float wk=k==0?wt.x:k==1?wt.y:wt.z; if(wk<.07) continue; ws+=wk;
  // the picture lies along the wind on the sides; left and right take different parts of it
  float2 uv=k==0?float2(p.z,p.y-rise)+(p.x>0?float2(0,0):float2(.37,.61)):k==1?float2(p.z,p.x)+float2(.19,.23):float2(-p.y,p.x)+(p.z>0?float2(.11,.31):float2(.57,.83));
  float3 U=k==0?float3(0,0,1):k==1?float3(0,0,1):float3(0,-1,0), V=k==0?float3(0,1,0):float3(1,0,0); float h0=0;
  [loop] for(int j=0;j<3;j++){ float2 v=uv+(j==1?float2(e,0):j==2?float2(0,e):float2(0,0)); float4 a=DT(v,1.111), c=DT(float2(-v.y,v.x)+.4,1.53); float big=DT(v.yx+.7,.41).b;
   float fld=c.b*.64+big*.36+.22*max(c.r,a.r)*F.ss(0,.15,cT)-(1-cT), ck=F.ss(0,.07+soft,fld), sp=F.ss(0,.05+soft,max(c.r,a.r)-(1-sT)), st=F.ss(0,.05+soft,a.g-(1-gT));
   float h=ck*(.0007+.0014*saturate(fld*2.2)+.0005*c.b)*(1+.7*W)+sp*(.0006+.0008*max(c.r,a.r))+st*.0004+a.a*.00006;
   if(j==0){ h0=h; float s=max(max(ck,sp),st*.9); S+=wk*s; fi+=wk*a.a; tone+=wk*c.b; grain+=wk*big; rim+=wk*4*s*(1-s); } else g-=(h-h0)/e*(j==1?U:V)*wk; } }
 S=saturate(S/ws); g/=ws; g*=saturate(S*2+.08); fi/=ws; tone/=ws; rim/=ws; grain/=ws;
 float thin=1-exp(-2.1*pow(A,.8)*film*(.70+.60*fi)); float sn=saturate(Snow*1.6-.3+(fi-.5)*.5); thin*=lerp(1,.62,sn)*lerp(1,.75,W);
 float3 dry=lerp(float3(.215,.158,.102),float3(.105,.074,.047),W), lump=lerp(float3(.165,.117,.074),float3(.058,.039,.024),W); dry=lerp(dry,float3(.47,.50,.54),sn); lump=lerp(lump,float3(.70,.74,.80),sn); lump*=(.72+.50*tone)*(1-lerp(.30,.12,sn)*rim); dry*=.88+.24*grain;
 al=lerp(al,dry,thin); ro=lerp(ro,lerp(.93,.55,W),saturate(thin*1.7)); me*=1-thin; coat*=1-saturate(thin*1.9);
 al=lerp(al,lump,S); ro=lerp(ro,lerp(lerp(.96,.72,sn),.30,W),S); me*=1-S; coat*=1-S; b=b*(1-max(S,thin))+clamp(g,-1.1,1.1); em*=(1-.45*thin)*(1-.65*S); dull=max(S*(1-W),thin);
 if(tread>0){ al=lerp(al,Tread.rgb*(.75+.5*tone),tread); ro=lerp(ro,lerp(.95,.45,W),tread); }
}
"""

# In the glass: soil = how much it hides, sc = its colour.
DIRT_GLASS = r"""
int pc=(int)(U1.y+.1); float soil=0; float3 sc=0;
if(Dirt>.001){
 float A=saturate(Dirt), fast=pow(A,.6), W=saturate(Wet), film=.20, few=.25, wipe=0, ridge=0; bool face=pc==10||pc==11||pc>=20; float2 v=face?float2(p.x,p.y*(pc==10?1.83:1)):p.zy+(p.x>0?float2(0,0):float2(.37,.61));
 if(pc==10){ // the wipers clean two arcs and leave a line of dirt where they turn and end
  if(Wipers>.5) for(int k=0;k<2;k++){ float2 d=float2(p.x-(k?.03:-.50),(p.y-.435)*1.83); float r=length(d), a=atan2(d.y,d.x), in1=F.ss(.060,.075,r)*F.ss(.03,.07,a); wipe=max(wipe,in1*F.ss(.560,.552,r)*F.ss(1.82,1.80,a)); ridge=max(ridge,in1*max(F.ss(.007,0,abs(r-.558+.004*F.vn(float2(a*9,1))))*step(a,1.82),.6*F.ss(.007,0,abs(a-1.82)*r)*step(r,.562))); }
  film=.045+.07*F.ss(.62,.47,p.y); few=.42; }
 else if(pc==11){ film=.46; few=.55; }
 else if(pc>=20){ film=.42*F.ss(.5,.0,p.y)+.12; few=.50; }
 else { film=.07+.17*F.ss(.68,.47,p.y)+(pc>=14?.08:0); few=.36; }
 float sz=pc==10?1.9:1.111; float4 a=DT(v,sz), c=DT(float2(-v.y,v.x)+.4,sz*1.31); float soft=.05+saturate(gF*45)*.3;
 film*=1-.88*wipe; film+=ridge*.085*(.1+1.6*c.b); few*=1-.40*wipe; if(wipe>0&&pc==10){ float r=length(float2(p.x-(p.x>.03?.03:-.50),(p.y-.435)*1.83)); film+=.014*F.ss(.55,.85,F.vn(float2(r*170,2)))*wipe; }
 float thin=1-exp(-1.9*A*film*(.70+.60*a.a)), sp=F.ss(0,.05+soft,max(c.r,a.r)-(1-fast*few)); if(pc!=10) sp=max(sp,.8*F.ss(0,.05+soft,a.g-(1-fast*few*.8)));
 float sn=saturate(Snow*1.6-.3+(a.a-.5)*.5); soil=1-(1-thin*(1-.4*W)*(1-.5*sn))*(1-sp*(pc>=20?.65:.88));
 sc=lerp(lerp(float3(.215,.158,.102),float3(.105,.074,.047),W),float3(.44,.47,.51),sn); sc=lerp(sc,lerp(lerp(float3(.145,.102,.064),float3(.058,.039,.024),W),float3(.70,.74,.80),sn),sp); }
"""
