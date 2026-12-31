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

BODY = HEAD + r"""
float3 al=VC.rgb; float ro=U0.x, me=U0.y, ao=lerp(.25,1,VA); float3 em=0, b=0; float coat=0, side=F.ss(.545,.56,abs(q.x)); bool body=id==1||id==8||id==10||id==14; float dust=1;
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
else if(id==11){ me=0; ro=.2; em=VC.rgb*1.0; }
else if(id==12){ ro=.22; me=0; em=float3(1,.022,.010)*(.05+Brake*2.4); coat=.8; }
else if(id==13){ ro=.22; me=0; coat=.8; }
else if(id==4){ al=.004; me=0; ro=.15; float2 d=float2((p.x+.36)/.21+.5,(p.y-.459)/.074+.5); float bar=step(.08,d.x)*step(d.x,.08+.84*saturate(Revs))*step(.70,d.y)*step(d.y,.88)*step(.12,frac(d.x*24)); em=lerp(float3(.1,.6,.2),float3(1,.12,.05),step(.75,d.x))*bar*.12; dust=0; }
else if(id==5||id==23){ // rubber
 float a=atan2(p.y,p.z), rr=length(p.yz); bool ty=id==5||(rr<.34&&rr>.19); if(ty){ float dm=saturate(Dirt*(.45+.9*F.fbm(float2(a*5,p.x*22)))*lerp(.7,1,F.ss(.300,.316,rr))*F.ss(.312,.324,rr+.012*step(rr,.31))); al=lerp(al,lerp(float3(.15,.115,.078),float3(.60,.64,.70),Snow),F.ss(.15,.95,dm)*.6); float bl=F.ss(.10,.8,Dirt*F.fbm(float2(a*9,rr*30))); al=lerp(al,lerp(float3(.12,.095,.066),float3(.5,.54,.6),Snow),bl*.35); dust=0; }
 b+=F.vn3(p*800)*.06*NEAR(.0016); }
else if(id==6||id==28){ float2 w=p.xy*(id==28?900:560)+p.z*float2(310,520); float th=sin(w.x)*sin(w.y); float n=NEAR(.007); al*=1+.18*th*n; al*=.85+.3*F.vn(p.xz*70+p.y*40); ro=.95; b+=F.vn3(p*420)*.04*n; }
else if(id==24){ float3 g=F.vn3(p*520)+.5*F.vn3(p*1100); float n=NEAR(.0022); b+=g*.09*n; ro=saturate(ro+.10*g.x*n); al*=1+.25*g.y*n; }
else if(id==25){ float3 g=F.vn3(p*float3(30,160,160)); ro=saturate(ro+.05*g.x); al*=1+.06*g.y; }
else if(id==26){ float2 c=(abs(q.z)>.6?p.xy:abs(q.x)>.6?p.zy:p.xz)*250; float2 i=floor(c); float tw=step(.5,frac((i.x+i.y)*.25)); float n=NEAR(.004); al=lerp(.020,lerp(.010,.045,tw),n); ro=lerp(.35,lerp(.28,.42,tw),n); coat=1; }
else if(id==27){ float rr=length(p.yz); ro=saturate(ro+.10*F.vn(float2(rr*1700,1))*NEAR(.001)); al*=.85+.25*F.vn(float2(rr*420,3)); float rust=F.ss(.092,.080,rr); al=lerp(al,float3(.11,.055,.03),rust*.6); me*=1-rust*.6; ro=lerp(ro,.8,rust); }
// road dust and mud: thick low down and behind the wheels, thin film on everything that faces up; none inside the cabin
bool inside=U1.y>.5&&U1.y<1.5;
if(dust>0&&(body||(!inside&&id!=11&&id!=6))){
 bool part=ax<.30&&length(p.yz)<.34&&!body; // wheels and brakes have their own middle
 float n=F.fbm(p.zy*5+p.x), low=part?.45:F.ss(.14,-.28,p.y), arch=body||!part?max(F.ss(.62,.38,length(p.zy-float2(-1.15+.10,-.155))),F.ss(.62,.38,length(p.zy-float2(1.40+.10,-.155)))):0;
 float mud=low*(.45+.9*n)+.22*arch*n+.28*F.ss(1.4,2.1,p.z)*F.fbm(p.xy*6)*F.ss(.6,.1,p.y); float sp=F.ss(.66,.74,F.vn(p.zy*140+p.x*31))*F.ss(.30,-.2,p.y); mud=saturate((mud+.45*sp*F.ss(.3,-.1,p.y))*Dirt); mud=F.ss(.10,1,mud);
 float film=saturate(Dirt*(.16+.22*n)*(.35+.65*saturate(q.y)));
 float3 mc=lerp(float3(.20,.150,.098),float3(.72,.76,.82),Snow)*(.7+.6*F.vn(p.zy*60)); float k=saturate((mud*.92+film*.35)*(body?1:.35)); al=lerp(al,mc,k); ro=lerp(ro,.9,saturate(mud+film*.30)); me*=1-k; coat*=1-saturate(mud*1.1+film*.30); }
if(In>0&&(inside||id==6||id==4)) em+=min(al,.16)*In*(.35+.65*VA)*(.75+.25*q.y);
if(U1.y>19.5&&U1.y<23.5){ int k=(int)(U1.y-19.9); float o=k==0?LO.y:k==1?LO.x:k==2?LOA:LO.z; em*=1-o; al*=1-.7*o; ro=lerp(ro,.8,o); }
Rgh=clamp(ro,.05,1); Met=saturate(me); Occ=ao; Emi=em*Glow; Cot=saturate(coat); Bmp=float3(-b.z,b.x,b.y); Spc=(id==5||id==23||id==24||id==6||id==28)?.18:.5; return max(al,.0015);
"""

# Clear glass, thin: what is seen in it grows towards the edges. 20 windows, 21 lamp glass, 22 red lamp glass.
GLASS = HEAD + CRACK + r"""
float fr=pow(1-saturate(abs(dot(normalize(Vw),normalize(NW)))),5); float dirt=saturate(Dirt*F.fbm(p.zy*4+p.x*3)*(.10+.35*F.ss(.62,.45,p.y)));
int pc=(int)(U1.y+.1); float gone=pc==10?GO.x:pc==11?GOA:(pc==12||pc==14)?GO.z:(pc==13||pc==15)?GO.y:pc==20?LO.y:pc==21?LO.x:pc==22?LOA:pc==23?LO.z:0;
if(Side<0&&!(pc==10&&gone>.5)) clip(-1);
if(gone>.5){ float2 c=pc==10||pc==11||pc>=20?p.xy:p.zy; if(pc==10){ float web=max(K.star((c-float2(.33,.50))*float2(1,1.5),gF),.8*K.star((c-float2(-.12,.62))*float2(1,1.5),gF)); Opa=Side<0?.6*web:saturate(.18+.5*web+fr*.6); return lerp(float3(.01,.013,.013),float3(.55,.58,.60),web); } float2 ci=floor(c*14); if(F.h(ci+7)>.10) clip(-1); Opa=.35+fr*.5; return .02; }
if(id==22){ float2 c=p.xy*180; float rib=.5+.5*sin(c.y); Opa=saturate(.50+.12*rib+fr*.5); return lerp(float3(.30,.006,.004),float3(.2,.15,.1),dirt*.5); }
if(id==21){ Opa=saturate(.045+fr*.7+dirt*.3); return lerp(float3(.03,.03,.032),float3(.2,.15,.1),dirt); }
float dark=p.z>.72?.45:.18; Opa=saturate(dark+fr*.8+dirt*.35); return lerp(float3(.004,.007,.007),float3(.2,.15,.1),dirt*.6);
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
    for i, (pin, n, v) in enumerate((("Brake", "Brake", 0), ("Dirt", "Dirt", .35), ("Snow", "Snow", 0), ("Glow", "Glow", 6000), ("Revs", "Revs", 0), ("Pat", "Pattern", 0), ("Metal", "Metal", .35), ("In", "Inside", 0))):
        ins.append((pin, scalar(m, 760 + 60 * i, n, v), ""))
    for i, (n, v) in enumerate((("ColA", (.008, .045, .24, 1)), ("ColB", (.70, .71, .72, 1)), ("ColC", (.80, .19, .015, 1)))):
        ins.append((n, node(m, unreal.MaterialExpressionVectorParameter, -1500, 1300 + i * 200, parameter_name=n, default_value=unreal.LinearColor(*v)), ""))
    lo = node(m, unreal.MaterialExpressionVectorParameter, -1500, 1900, parameter_name="LampsOut", default_value=unreal.LinearColor(0, 0, 0, 0))
    ins += [("LO", lo, ""), ("LOA", lo, "A")]
    dent = dents(m, custom)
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
    c = custom(m, -500, 0, GLASS, ins + [("Side", side, ""), ("LO", lo, ""), ("LOA", lo, "A"), ("GO", go, ""), ("GOA", go, "A"), ("Dirt", scalar(m, 760, "Dirt", .15), ""), ("Vw", cv, ""), ("NW", nw, "")], [("Opa", F1)], F3)
    M.connect_material_property(c, "", P.MP_BASE_COLOR)
    M.connect_material_property(c, "Opa", P.MP_OPACITY)
    M.connect_material_property(node(m, unreal.MaterialExpressionConstant, -500, 400, r=.04), "", P.MP_ROUGHNESS)
    M.connect_material_property(node(m, unreal.MaterialExpressionConstant, -500, 460, r=.6), "", P.MP_SPECULAR)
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
        n.enabled, n.position_precision = not see, 7
        n.fallback_target, n.fallback_percent_triangles = unreal.NaniteFallbackTarget.PERCENT_TRIANGLES, .12  # what reflections see
        s.set_editor_property("nanite_settings", n)
        s.set_material(0, unreal.load_asset(OUT + "/M_AutoGlass") if see else mi)
        LIB.save_loaded_asset(s)
        b = s.get_bounding_box()
        unreal.log(f"CARLINE {name} {part} {s.get_num_triangles(0)} x {b.min.x:.0f}..{b.max.x:.0f} y {b.min.y:.0f}..{b.max.y:.0f} z {b.min.z:.0f}..{b.max.z:.0f}")


if MATERIALS:
    body(), glass()
if MODELS:
    for name in NAMES:
        bring(name)
