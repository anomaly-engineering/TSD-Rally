# Materials and import for the detailed cars made by cars/auto/make.py (run inside the Unreal editor, after cars.py). Safe to run again.
# Each has its own opaque material M_Auto and glass M_AutoGlass; parameter names are those of M_Car, so ARallyCar treats both alike.
# Vertex data: colour + openness (alpha), UV0 = roughness, metal, UV1 = material number + .5, piece number (10 and up: glass and lamps, see lib.py Mesh.tag).
import unreal

NAMES = ["Car00", "Car01", "Car02", "Car10", "Car11", "Car12", "Car20", "Car21", "Car22", "Car30", "Car31", "Car32", "Car40", "Car41", "Car42"]
MATERIALS, MODELS = True, True

M = unreal.MaterialEditingLibrary
LIB = unreal.EditorAssetLibrary
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()
P = unreal.MaterialProperty
OUT, SRC, TMP = "/Game/Rally/Cars", __import__("os").path.expanduser("~/TSDRally/Import/Cars/auto").replace("\\", "/"), "/Game/Rally/CarImportAuto"
F1, F3 = unreal.CustomMaterialOutputType.CMOT_FLOAT1, unreal.CustomMaterialOutputType.CMOT_FLOAT3

exec(open(__import__("os").path.expanduser("~/TSDRally/Tools/cars/dents.py").replace("\\", "/")).read())
exec(open(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()) + "Tools/cars/dirt.py").read())


def fresh(name):
    p = f"{OUT}/{name}"
    if LIB.does_asset_exist(p):
        a = unreal.load_asset(p)
        M.delete_all_material_expressions(a)
        return a
    return TOOLS.create_asset(name, OUT, unreal.Material, unreal.MaterialFactoryNew())


def node(m, cls, x, y, **props):
    e = M.create_material_expression(m, cls, x, y)
    for k, v in props.items():
        e.set_editor_property(k, v)
    return e


def link(a, pin, b, name):
    if not M.connect_material_expressions(a, pin, b, name):
        raise RuntimeError("could not connect " + name)


def custom(m, x, y, code, inputs, outputs, kind):
    c = node(m, unreal.MaterialExpressionCustom, x, y, code=code, output_type=kind)
    ins, outs = [], []
    for n, _, _ in inputs:
        i = unreal.CustomInput()
        i.set_editor_property("input_name", n)
        ins.append(i)
    c.set_editor_property("inputs", ins)
    for n, t in outputs:
        o = unreal.CustomOutput()
        o.set_editor_property("output_name", n)
        o.set_editor_property("output_type", t)
        outs.append(o)
    c.set_editor_property("additional_outputs", outs)
    for n, src, pin in inputs:
        link(src, pin, c, n)
    return c


HEAD = r"""
struct Fn {
  float h(float2 p){ p=frac(p*float2(.1031,.1030)); p+=dot(p,p.yx+33.33); return frac((p.x+p.y)*p.x); }
  float3 h3(float3 p){ p=frac(p*float3(.1031,.1030,.0973)); p+=dot(p,p.yxz+33.33); return frac((p.xxy+p.yxx)*p.zyx); }
  float vn(float2 p){ float2 i=floor(p), f=frac(p); f=f*f*(3-2*f); return lerp(lerp(h(i),h(i+float2(1,0)),f.x),lerp(h(i+float2(0,1)),h(i+float2(1,1)),f.x),f.y); }
  float3 vn3(float3 p){ float3 i=floor(p), f=frac(p); f=f*f*(3-2*f); float3 r=0; [unroll] for(int k=0;k<8;k++){ float3 o=float3(k&1,(k>>1)&1,k>>2); float3 w=lerp(1-f,f,o); r+=h3(i+o)*w.x*w.y*w.z; } return r*2-1; }
  float fbm(float2 p){ return vn(p)*.5+vn(p*2.03+7.1)*.25+vn(p*4.1+3.7)*.15+vn(p*8.3+1.9)*.1; }
  float ss(float a,float b,float x){ x=saturate((x-a)/(b-a)); return x*x*(3-2*x); }
};
Fn F; float3 p=float3(LP.y,LP.z,-LP.x)*.01, q=normalize(float3(LN.y,LN.z,-LN.x)); int id=(int)floor(U1.x); float ax=abs(p.x);
float gF=max(length(ddx(p)),length(ddy(p)));
"""

# The speedometer's label. "km/h" is part of the cabin's mesh; for miles (Unit.x: set of instruments + 1, Unit.y: stretch of the cabin) it sinks behind the face, and the face draws "mph" in its place.
UNITS = "static const float3 UN[6]={float3(.080,-.02116,.0072),float3(-.104,-.01997,.0072),float3(-.082,-.0375,.0082),float3(0,-.02328,.0072),float3(.052,-.0290,.0062),float3(0,-.031,.0072)}; // middle and size, as in interior.py; the last one is the second label of set 0\n"
SINK = UNITS + "if(Unit.x>.5&&(int)floor(V1.x)==11&&P.x>24&&P.x<31){ int st=(int)(Unit.x-.5); float2 u=float2(P.y*.01+.36,(P.z*.01-.440)/Unit.y); for(int k=0;k<(st==0?2:1);k++){ float3 a=UN[k==1?5:st]; if(abs(u.x-a.x)<a.z*1.10&&abs(u.y-a.y)<a.z*.46) return float3(2,0,0); } }\n"
MPH = r"""
struct Mp { float st(float2 q,float x,float a,float b){ return length(float2(q.x-x,q.y-clamp(q.y,a,b))); } float ar(float2 q,float x){ q-=float2(x+.31,.69); return q.y>0?abs(length(q)-.31):9; }
 float d(float2 q){ float o=min(min(st(q,0,0,1),st(q,.62,0,.69)),min(st(q,1.24,0,.69),min(ar(q,0),ar(q,.62)))); o=min(o,min(st(q,1.72,-.45,1),abs(length(q-float2(2.16,.50))-.44))); return min(o,min(st(q,3.02,0,1.45),min(st(q,3.64,0,.69),ar(q,3.02)))); } };
Mp MP;
"""

BODY = HEAD + DIRT_HEAD + MPH + UNITS + r"""
float3 al=VC.rgb; float ro=U0.x, me=U0.y, ao=lerp(.25,1,VA); float3 em=0, b=0; float coat=0, side=F.ss(.545,.56,abs(q.x)); bool body=id==1||id==8||id==10||id==14;
#define NEAR(size) saturate(1.6-gF*3.2/(size))
if(body){
 coat=1; ro=.36; me=Metal; al=id==14?ColB:ColA; float film=0;
 if(id==1||id==8){
  float A=.0012+gF*.6, B=0, C=0; int pat=(int)(Pat+.5); float y=p.y, z=p.z;
  #define E(d) F.ss(A,-A,d)
  if(pat==0){ float w=y-.10-.055*sin((z+.2)*1.25); B=E(abs(w)-.052); C=E(abs(w+.085)-.016); }
  else if(pat==1){ float s=z-y*.75; B=max(E(abs(s-1.36)-.13),E(abs(s+.80)-.07)); C=E(abs(s-1.56)-.030); }
  else if(pat==2){ float w=y+.045-.035*(z+.9)*step(-.9,z); B=E(abs(w+.02)-.020); C=E(abs(w+.062)-.009); }
  else if(pat==3){ float w=y-.03-.17*z; B=E(w); C=E(abs(w-.035)-.012); }
  else if(pat==4){ float w=y-.245; B=E(abs(w)-.006); C=E(abs(w+.026)-.003); }
  else { float s=z+y*.9; B=E(1.08-s); C=E(abs(s-1.01)-.028); }
  float on=step(.42,ax)*max(side,F.ss(.80,.84,ax)); al=lerp(al,ColB,B*on); al=lerp(al,ColC,C*on); film=max(B,C)*on;
  if(side>.02&&id==1){ float2 u=float2((p.z+2.1)/4.35,(p.y+.3)/.8); if(p.x>0) u.x=1-u.x; float4 t=Liv.SampleGrad(View.MaterialTextureBilinearWrapedSampler,float2(u.x,(1-u.y)*.5+(p.x>0?.5:0)),float2(gF/4.35,0),float2(0,gF/1.6)); float k=t.a*side*step(0,u.y)*step(u.y,1); al=lerp(al,t.rgb,k); film=max(film,k); }
  if(id==1&&q.y>.5&&p.z<-.6){ float w=pat==4?.02:.055, mm=pat==1?0:.30; float s1=E(abs(ax-mm)-w*(mm==0?3.4:1)), s2=E(abs(ax-(mm==0?.23:.385))-.012); al=lerp(al,ColB,s1); al=lerp(al,ColC,s2); film=max(film,max(s1,s2)); }
 }
 // vinyl: no flakes, a duller top; paint: flakes under the lacquer, a faint ripple in it
 me*=1-film; ro=lerp(ro,.42,film); float nf=NEAR(.0012); float3 fl=F.h3(floor(p*900)); float spark=step(.80,fl.x)*nf*me; al*=1+spark*(fl.y*1.3-.35); ro=lerp(ro,.22,spark);
 b+=F.vn3(p*210)*.0042*NEAR(.005)+(fl-.5)*.10*spark; b+=F.vn3(p*38)*.0016;
 coat=lerp(1,.72,film);
}
else if(id==11){ bool front=U0.x<.35&&p.z<.3&&!(U1.y>.5&&U1.y<1.5); me=0; ro=.2; em=VC.rgb*(front?LampCol:float3(1,1,1)); if(front) al*=saturate(LampCol); } // the style shop's headlights; the glow of the instruments stays
else if(id==12){ ro=.22; me=0; em=float3(1,.022,.010)*(.05+Brake*2.4); coat=.8; }
else if(id==13){ ro=.22; me=0; coat=.8; }
else if(id==4){ // instruments; the measures are those in cars/auto/interior.py (CX, CY, DIAL, DX), U0.x evens out the stretched cabin
 int st=clamp((int)(me+.5),0,4); al=.004; me=0; ro=.30; float2 u=float2(p.x+.36,(p.y-.440)/max(.5,U0.x)); float3 W=float3(.115,.120,.125); // st: which set of instruments (U0.y): 0 twin, 1 three pods, 2 glass, 3 square, 4 race
 static const float4 DL[10]={float4(-.080,0,1,0),float4(.080,0,1,1), float4(0,0,1.13,0),float4(-.104,-.006,.66,1), float4(0,0,0,0),float4(0,0,0,0), float4(0,0,1.10,1),float4(0,0,0,0), float4(0,0,0,0),float4(0,0,0,0)}; // middle, size, 0 revs or 1 speed
 #define LN(d,w) F.ss((w)+g1*.8,max(0,(w)-g1*.8),d)
 [unroll] for(int k=0;k<2;k++){ float4 dl=DL[st*2+k]; if(dl.z<.1) continue; float g1=gF/dl.z; bool k1=dl.w>.5; float2 d=(u-dl.xy)/dl.z; float r=length(d), a=atan2(d.x,d.y), t=(a+2.2)/4.4, n=k1?6:8, v=k1?saturate(Speed/240):saturate(Tach/8);
  float in1=step(-.004,t)*step(t,1.004)*step(r,.0445), mj=abs(frac(t*n+.5)-.5)/n*4.4*r, mn=abs(frac(t*n*4+.5)-.5)/(n*4)*4.4*r; bool hot=!k1&&t*8>RedAt;
  float tick=max(LN(mj,.00065)*step(.0375,r)*step(r,.0432),LN(mn,.00030)*step(.0405,r)*step(r,.0432)); float3 tc=hot?float3(.26,.018,.010):W;
  em+=tc*tick*in1; if(hot) em+=float3(.16,.012,.008)*in1*step(.0437,r)*step(r,.0445);
  em+=(hot?float3(.20,.015,.01):float3(.030,.050,.060))*in1*step(t,v)*step(.0350,r)*step(r,.0362); // a thin arc follows the needle
  float an=-2.2+4.4*v; float2 dir=float2(sin(an),cos(an)); float al1=dot(d,dir), of=abs(d.x*dir.y-d.y*dir.x); em=lerp(em,float3(.42,.050,.010),LN(of,.00115*(1.15-.6*saturate(al1/.042)))*step(-.004,al1)*step(al1,.0405));
  em+=float3(.0030,.0034,.0040)*step(r,.0450)*(1-r/.06); }
 if(Unit.x>.5) for(int un=0;un<(st==0?2:1);un++){ float3 a=UN[un==1?5:st]; float xh=a.z*.50; em+=float3(.10,.105,.11)*F.ss(.095+gF/xh*.8,max(0,.095-gF/xh*.8),MP.d((u-a.xy)/xh+float2(1.82,.62))); }
 // revs as a bar: lying in the glass and race sets, upright in the square one
 if(st>=2){ static const float4 BR[3]={float4(-.130,.130,.0225,.0330),float4(-.034,.036,-.1160,-.1000),float4(-.0720,.0720,.0165,.0265)}; float4 br=BR[st-2]; float2 q=st==3?u.yx:u; float t=(q.x-br.x)/(br.y-br.x), c=(q.y-br.z)/(br.w-br.z);
  if(t>0&&t<1&&c>0&&c<1){ bool hot=t*8>RedAt; float on=step(t,saturate(Tach/8)), seg=step(.14,frac(t*(st==3?24:40))); em+=(hot?float3(.34,.020,.012):st==4?float3(.03,.22,.05):st==3?float3(.30,.115,.012):float3(.05,.15,.24))*seg*(on*.97+.05); } }
 // gear and speed as figures
 #define BX(q,c,h) (step(abs((q).x-(c).x),(h).x)*step(abs((q).y-(c).y),(h).y))
 static const float3 GP[5]={float3(0,.0125,.0125),float3(.104,-.004,.0130),float3(.098,-.0095,.0170),float3(.108,.004,.0170),float3(0,-.0130,.0190)}, SP[5]={float3(0,-.0155,.0062),float3(0,-.0330,.0056),float3(-.082,-.0095,.0170),float3(0,-.0330,.0052),float3(.052,-.0090,.0092)}; // place, size
 static const int SEG[13]={63,6,91,79,102,109,125,7,127,111,84,80,0}; int sp=(int)(Speed+.5), g=(int)round(Gear);
 [unroll] for(int m=0;m<4;m++){ float3 pl=m==0?GP[st]:SP[st]; float hh=pl.z; float2 c=pl.xy+(m==0?float2(0,0):float2((m-2)*hh*1.69,0)), q=(u-c)/hh; q.x-=q.y*.10; int dg=m==0?(g<0?11:g==0?10:min(g,9)):m==1?(sp>=100?(sp/100)%10:12):m==2?(sp>=10?(sp/10)%10:12):sp%10; int b=SEG[dg]; float w=.10,o=0;
  if(b&1) o=max(o,BX(q,float2(0,.9),float2(.42,w))); if(b&2) o=max(o,BX(q,float2(.5,.45),float2(w,.36))); if(b&4) o=max(o,BX(q,float2(.5,-.45),float2(w,.36))); if(b&8) o=max(o,BX(q,float2(0,-.9),float2(.42,w)));
  if(b&16) o=max(o,BX(q,float2(-.5,-.45),float2(w,.36))); if(b&32) o=max(o,BX(q,float2(-.5,.45),float2(w,.36))); if(b&64) o=max(o,BX(q,float2(0,0),float2(.42,w))); em+=(m==0?float3(.30,.115,.012):W*1.3)*o; }
 // shift lights along the top
 float ix=(u.x+(st==4?.0600:.0275))/(st==4?.0120:.0055); if(st==0||st==4) em+=step(0,ix)*step(ix,10)*step(.18,frac(ix))*step(abs(u.y-.0335),.0017)*(floor(ix)/10<(Revs-.55)/.42?(ix>8?float3(.30,.015,.010):ix>5?float3(.26,.15,.01):float3(.03,.22,.05)):.004); }
else if(id==5||id==23){ // rubber
 b+=F.vn3(p*800)*.06*NEAR(.0016); }
else if(id==6||id==28){ float2 w=p.xy*(id==28?900:560)+p.z*float2(310,520); float th=sin(w.x)*sin(w.y); float n=NEAR(.007); al*=1+.18*th*n; al*=.85+.3*F.vn(p.xz*70+p.y*40); ro=.95; b+=F.vn3(p*420)*.04*n; }
else if(id==24){ float3 g=F.vn3(p*520)+.5*F.vn3(p*1100); float n=NEAR(.0022); b+=g*.09*n; ro=saturate(ro+.10*g.x*n); al*=1+.25*g.y*n; }
else if(id==21){ if(p.z<.3) al*=saturate(LampCol); } // the solid glass of the fog lamps
else if(id==25&&me>.99&&ro<.08&&U1.y>19.5&&p.z<.3){ al*=saturate(LampCol); float3 g=F.vn3(p*float3(30,160,160)); ro=saturate(ro+.05*g.x); al*=1+.06*g.y; } // the bright bowls behind the headlight glass
else if(id==25){ if(RimFin.x>.5&&abs(U0.x-.27)<.004&&U0.y>.99){ al=RimCol; me=RimFin.y; ro=RimFin.z; coat=1-RimFin.y; } // only the wheels have this roughness (wheels.py, rim_multi)
 float3 g=F.vn3(p*float3(30,160,160)); ro=saturate(ro+.05*g.x); al*=1+.06*g.y; }
else if(id==26){ float2 c=(abs(q.z)>.6?p.xy:abs(q.x)>.6?p.zy:p.xz)*250; float2 i=floor(c); float tw=step(.5,frac((i.x+i.y)*.25)); float n=NEAR(.004); al=lerp(.020,lerp(.010,.045,tw),n); ro=lerp(.35,lerp(.28,.42,tw),n); coat=1; }
else if(id==27){ float rr=length(p.yz); ro=saturate(ro+.10*F.vn(float2(rr*1700,1))*NEAR(.001)); al*=.85+.25*F.vn(float2(rr*420,3)); float rust=F.ss(.092,.080,rr); al=lerp(al,float3(.11,.055,.03),rust*.6); me*=1-rust*.6; ro=lerp(ro,.8,rust); }
""" + DIRT_BODY + r"""if(In>0&&(inside||id==6||id==4)) em+=min(al,.16)*In*(.35+.65*VA)*(.75+.25*q.y);
if(U1.y>19.5&&U1.y<23.5){ int k=(int)(U1.y-19.9); float o=k==0?LO.y:k==1?LO.x:k==2?LOA:LO.z; em*=1-o; al*=1-.7*o; ro=lerp(ro,.8,o); }
Rgh=clamp(ro,.05,1); Met=saturate(me); Occ=ao; Emi=em*Glow; Cot=saturate(coat); Bmp=float3(-b.z,b.x,b.y); Spc=lerp((id==5||id==23||id==24||id==6||id==28)?.18:.5,.18,dull); return max(al,.0015);
"""

# Clear glass, thin: what is seen in it grows towards the edges. 20 windows, 21 lamp glass, 22 red lamp glass.
GLASS = HEAD + CRACK + DIRT_HEAD + DIRT_GLASS + r"""
float fr=pow(1-saturate(abs(dot(normalize(Vw),normalize(NW)))),5); float dirt=saturate(.15*F.fbm(p.zy*4+p.x*3)*(.10+.35*F.ss(.62,.45,p.y)));
float gone=pc==10?GO.x:pc==11?GOA:(pc==12||pc==14)?GO.z:(pc==13||pc==15)?GO.y:pc==20?LO.y:pc==21?LO.x:pc==22?LOA:pc==23?LO.z:0;
if(gone>.5) soil=0; Rgh=lerp(.04,.95,soil); Spc=lerp(.6,.12,soil); Emi=sc*soil*Sky; // thin glass gets no light from the sky by itself, so dust in the shade would be black if(Side<0&&!(pc==10&&gone>.5)){ if(soil<.004) clip(-1); Opa=soil; Emi=sc*Sky; return sc; } // from the inside only dirt and cracks are seen
if(gone>.5){ float2 c=pc==10||pc==11||pc>=20?p.xy:p.zy; if(pc==10){ float web=max(K.star((c-float2(.33,.50))*float2(1,1.5),gF),.8*K.star((c-float2(-.12,.62))*float2(1,1.5),gF)); Opa=Side<0?.6*web:saturate(.18+.5*web+fr*.6); return lerp(float3(.01,.013,.013),float3(.55,.58,.60),web); } float2 ci=floor(c*14); if(F.h(ci+7)>.10) clip(-1); Opa=.35+fr*.5; return .02; }
#define OVER(c0) { float o=1-(1-Opa)*(1-soil); float3 r=lerp(c0,sc,soil/max(o,.001)); Opa=o; Emi=sc*Sky*soil/max(o,.001); return r; }
if(id==22){ float2 c=p.xy*180; float rib=.5+.5*sin(c.y); Opa=saturate(.50+.12*rib+fr*.5); OVER(lerp(float3(.30,.006,.004),float3(.2,.15,.1),dirt*.5)) }
if(id==21){ Opa=saturate(.045+fr*.7+dirt*.3); OVER(lerp(float3(.03,.03,.032),float3(.2,.15,.1),dirt)) }
float dark=p.z>.72?.45:.18; Opa=saturate(dark+fr*.8+dirt*.35); OVER(lerp(float3(.004,.007,.007),float3(.2,.15,.1),dirt*.6))
"""


def common(m):
    lp = node(m, unreal.MaterialExpressionLocalPosition, -1200, 0, included_offsets=unreal.PositionIncludedOffsets.EXCLUDE_OFFSETS)
    nw = node(m, unreal.MaterialExpressionVertexNormalWS, -1400, 120)
    ln = node(m, unreal.MaterialExpressionTransform, -1200, 120, transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_WORLD, transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_LOCAL)
    link(nw, "", ln, "")
    vc = node(m, unreal.MaterialExpressionVertexColor, -1200, 240)
    u0 = node(m, unreal.MaterialExpressionTextureCoordinate, -1200, 420, coordinate_index=0)
    u1 = node(m, unreal.MaterialExpressionTextureCoordinate, -1200, 500, coordinate_index=1)
    return [("LP", lp, ""), ("LN", ln, ""), ("VC", vc, ""), ("VA", vc, "A"), ("U0", u0, ""), ("U1", u1, "")], nw


def scalar(m, y, n, v):
    return node(m, unreal.MaterialExpressionScalarParameter, -1200, y, parameter_name=n, default_value=v)


def body():
    m = fresh("M_Auto")
    m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_OPAQUE)
    m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_CLEAR_COAT)
    m.set_editor_property("two_sided", True)
    m.set_editor_property("tangent_space_normal", False)
    M.set_material_usage(m, unreal.MaterialUsage.MATUSAGE_NANITE)
    ins, nw = common(m)
    liv = node(m, unreal.MaterialExpressionTextureObjectParameter, -1200, 660, parameter_name="Livery", texture=unreal.load_asset(OUT + "/Decal0"), sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
    ins.append(("Liv", liv, ""))
    for i, (pin, n, v) in enumerate((("Brake", "Brake", 0), ("Glow", "Glow", 6000), ("Revs", "Revs", 0), ("Pat", "Pattern", 0), ("Metal", "Metal", .35), ("In", "Inside", 0), ("Speed", "Speed", 0), ("Gear", "Gear", 0), ("Tach", "Tach", 0), ("RedAt", "RedAt", 7))):
        ins.append((pin, scalar(m, 760 + 60 * i, n, v), ""))
    for i, (n, v) in enumerate((("ColA", (.008, .045, .24, 1)), ("ColB", (.70, .71, .72, 1)), ("ColC", (.80, .19, .015, 1)), ("RimCol", (.5, .5, .5, 1)), ("RimFin", (0, 1, .27, 0)), ("LampCol", (1, 1, 1, 1)))):
        ins.append((n, node(m, unreal.MaterialExpressionVectorParameter, -1500 if i < 3 else -2100, 1300 + i * 200, parameter_name=n, default_value=unreal.LinearColor(*v)), ""))
    lo = node(m, unreal.MaterialExpressionVectorParameter, -1500, 1900, parameter_name="LampsOut", default_value=unreal.LinearColor(0, 0, 0, 0))
    ins += [("LO", lo, ""), ("LOA", lo, "A")] + dirt_pins(m)
    ins += [("Part", node(m, unreal.MaterialExpressionScalarParameter, -1800, 2600, parameter_name="DirtPart", default_value=0.0, use_custom_primitive_data=True, primitive_data_index=1), "")]
    for i, (n, v) in enumerate((("Axles", (-1.15, 1.40, 0, 0)), ("Tread", (.30, .24, .175, 0)))):
        q = node(m, unreal.MaterialExpressionVectorParameter, -1800, 2700 + i * 200, parameter_name=n, default_value=unreal.LinearColor(*v))
        ap = node(m, unreal.MaterialExpressionAppendVector, -1600, 2700 + i * 200)
        link(q, "", ap, "A"), link(q, "A", ap, "B")
        ins.append((n, ap, ""))
    unit = node(m, unreal.MaterialExpressionVectorParameter, -3300, 0, parameter_name="Unit", default_value=unreal.LinearColor(0, 1, 0, 0))
    ins += [("Unit", unit, "")]
    dent = dents(m, custom, more=(SINK, [("V1", node(m, unreal.MaterialExpressionTextureCoordinate, -3300, 200, coordinate_index=1), ""), ("Unit", unit, "")]))
    c = custom(m, -500, 0, BODY, ins, [("Rgh", F1), ("Met", F1), ("Occ", F1), ("Emi", F3), ("Cot", F1), ("Bmp", F3), ("Spc", F1)], F3)
    M.connect_material_property(c, "", P.MP_BASE_COLOR)
    for pin, prop in (("Rgh", P.MP_ROUGHNESS), ("Met", P.MP_METALLIC), ("Occ", P.MP_AMBIENT_OCCLUSION), ("Emi", P.MP_EMISSIVE_COLOR), ("Cot", P.MP_CUSTOM_DATA0), ("Spc", P.MP_SPECULAR)):
        if not M.connect_material_property(c, pin, prop):
            raise RuntimeError("no output " + pin)
    M.connect_material_property(node(m, unreal.MaterialExpressionConstant, -500, 500, r=.045), "", P.MP_CUSTOM_DATA1)
    # normal: the mesh's own, turned to the viewer, plus the fine grain
    up = node(m, unreal.MaterialExpressionTransform, -300, 700, transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_LOCAL, transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_WORLD)
    link(c, "Bmp", up, "")
    ts = node(m, unreal.MaterialExpressionTwoSidedSign, -500, 900)
    nm = custom(m, -100, 700, "return normalize(normalize(normalize(N)+D)*S+B);", [("N", nw, ""), ("S", ts, ""), ("B", up, ""), ("D", dent, "")], [], F3)
    M.connect_material_property(nm, "", P.MP_NORMAL)
    M.recompile_material(m)
    LIB.save_loaded_asset(m)


def glass():
    m = fresh("M_AutoGlass")
    m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    m.set_editor_property("translucency_lighting_mode", unreal.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING)
    m.set_editor_property("two_sided", True)  # the inner face only shows cracks
    m.set_editor_property("tangent_space_normal", False)
    ins, nw = common(m)
    cv = node(m, unreal.MaterialExpressionCameraVectorWS, -1200, 700)
    lo, go = (node(m, unreal.MaterialExpressionVectorParameter, -1500, y, parameter_name=n, default_value=unreal.LinearColor(0, 0, 0, 0)) for n, y in (("LampsOut", 900), ("GlassOut", 1100)))
    dents(m, custom, False)
    side = node(m, unreal.MaterialExpressionTwoSidedSign, -1200, 1300)
    c = custom(m, -500, 0, GLASS, ins + [("Side", side, ""), ("LO", lo, ""), ("LOA", lo, "A"), ("GO", go, ""), ("GOA", go, "A"), ("Vw", cv, ""), ("NW", nw, "")] + dirt_pins(m, ("Wipers", 1.0), ("Sky", 1500.0)), [("Opa", F1), ("Emi", F3), ("Rgh", F1), ("Spc", F1)], F3)
    M.connect_material_property(c, "", P.MP_BASE_COLOR)
    M.connect_material_property(c, "Opa", P.MP_OPACITY)
    M.connect_material_property(c, "Emi", P.MP_EMISSIVE_COLOR)
    M.connect_material_property(c, "Rgh", P.MP_ROUGHNESS)
    M.connect_material_property(c, "Spc", P.MP_SPECULAR)
    M.connect_material_property(nw, "", P.MP_NORMAL)
    M.recompile_material(m)
    LIB.save_loaded_asset(m)


def bring(name):
    folder = f"{OUT}/{name}"
    if LIB.does_directory_exist(folder):
        LIB.delete_directory(folder)
    t = unreal.AssetImportTask()
    t.filename, t.destination_path, t.automated, t.replace_existing = f"{SRC}/{name}.glb", TMP, True, True
    TOOLS.import_asset_tasks([t])
    parts = []
    for a in LIB.list_assets(TMP):
        o = unreal.load_asset(a)
        if isinstance(o, unreal.StaticMesh):
            parts.append(str(o.get_name()))
            LIB.rename_asset(a.split(".")[0], f"{folder}/{o.get_name()}")
    LIB.delete_directory(TMP)
    mi = TOOLS.create_asset("MI_" + name, folder, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    M.set_material_instance_parent(mi, unreal.load_asset(OUT + "/M_Auto"))
    LIB.save_loaded_asset(mi)
    for part in sorted(parts):
        s = unreal.load_asset(f"{folder}/{part}")
        see = part in ("Glass", "Lens")
        n = s.get_editor_property("nanite_settings")
        n.enabled, n.position_precision = False, 7  # with Nanite the edges of a moving car stay stair-stepped (TSR)
        n.fallback_target, n.fallback_percent_triangles = unreal.NaniteFallbackTarget.PERCENT_TRIANGLES, .12  # what reflections see
        s.set_editor_property("nanite_settings", n)
        s.set_material(0, unreal.load_asset(OUT + "/M_AutoGlass") if see else mi)
        LIB.save_loaded_asset(s)
        b = s.get_bounding_box()
        unreal.log(f"CARLINE {name} {part} {s.get_num_triangles(0)} x {b.min.x:.0f}..{b.max.x:.0f} y {b.min.y:.0f}..{b.max.y:.0f} z {b.min.z:.0f}..{b.max.z:.0f}")


if MATERIALS:
    dirt_map(), body(), glass()
if MODELS:
    for name in NAMES:
        bring(name)
