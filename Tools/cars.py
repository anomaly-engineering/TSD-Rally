# Imports the car models and builds their materials (run inside the Unreal editor, after materials.py). Safe to run again.
import os

M = unreal.MaterialEditingLibrary
LIB = unreal.EditorAssetLibrary
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()
P = unreal.MaterialProperty
OUT = "/Game/Rally/Cars"
SRC = __import__("os").path.expanduser("~/TSDRally/Import/Cars").replace("\\", "/")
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


def custom(m, x, y, code, inputs, outputs, kind):
    c = node(m, unreal.MaterialExpressionCustom, x, y, code=code, output_type=kind)
    ins = []
    for n, _, _ in inputs:
        i = unreal.CustomInput()
        i.set_editor_property("input_name", n)
        ins.append(i)
    c.set_editor_property("inputs", ins)
    outs = []
    for n, t in outputs:
        o = unreal.CustomOutput()
        o.set_editor_property("output_name", n)
        o.set_editor_property("output_type", t)
        outs.append(o)
    c.set_editor_property("additional_outputs", outs)
    for n, src, pin in inputs:
        if not M.connect_material_expressions(src, pin, c, n):
            raise RuntimeError("could not connect " + n)
    return c


HEAD = r"""
struct Fn {
  float h(float2 p){ p=frac(p*float2(.1031,.1030)); p+=dot(p,p.yx+33.33); return frac((p.x+p.y)*p.x); }
  float vn(float2 p){ float2 i=floor(p), f=frac(p); f=f*f*(3-2*f); return lerp(lerp(h(i),h(i+float2(1,0)),f.x),lerp(h(i+float2(0,1)),h(i+float2(1,1)),f.x),f.y); }
  float fbm(float2 p){ return vn(p)*.5+vn(p*2.03+7.1)*.25+vn(p*4.1+3.7)*.15+vn(p*8.3+1.9)*.1; }
  float ss(float a,float b,float x){ x=saturate((x-a)/(b-a)); return x*x*(3-2*x); }
  float box(float2 p,float2 c,float2 b,float r){ float2 d=abs(p-c)-b+r; return length(max(d,0))+min(max(d.x,d.y),0)-r; }
  float lin(float d,float w,float f){ return ss(w+f,w-f*.3,abs(d)); }
};
Fn F; float3 p=float3(LP.y,LP.z,-LP.x)*.01, q=normalize(float3(LN.y,LN.z,-LN.x)); int id=(int)floor(U1.x); float e=U1.y, ax=abs(p.x);
float gF=max(length(ddx(p)),length(ddy(p))); bool inner=Side<0; float3 al=VC.rgb; float ro=U0.x, me=U0.y, ao=1; float3 em=0; float coat=0, keep=1;
"""

# U1.y is the distance to the nearest opening, worked out by cars/garage.js: below zero is a hole.
# Gaps: front of the door, back of the door, front of the bonnet, back of the rear door. Trims: height of the bare plastic on the front and rear bumper, plastic cladding, buggy.
BODY = HEAD + r"""
bool shell=id==1||id==2||id==8, clad=Trims.z>.5, bug=Trims.w>.5; float side=F.ss(.45,.6,abs(q.x));
if(shell||id==10||id==14){
 coat=1; ro=id==1||id==2||id==8?.38:ro; me=Metal; al=id==14?ColB:ColA;
 if(id==1||(id==10&&ax>.72)){
  float A=0, B=0, C=0; int pat=(int)(Pat+.5); float y=p.y, z=p.z;
  if(pat==0){ float w=y-.10-.055*sin((z+.2)*1.25); B=F.ss(.004,-.004,abs(w)-.052); C=F.ss(.004,-.004,abs(w+.085)-.016); }
  else if(pat==1){ float s=z-y*.75; B=max(F.ss(.004,-.004,abs(s-1.36)-.13),F.ss(.004,-.004,abs(s+.80)-.07)); C=F.ss(.004,-.004,abs(s-1.56)-.030); }
  else if(pat==2){ float w=y+.045-.035*(z+.9)*step(-.9,z); B=F.ss(.004,-.004,abs(w+.02)-.020); C=F.ss(.004,-.004,abs(w+.062)-.009); }
  else if(pat==3){ float w=y-.03-.17*z; B=F.ss(.004,-.004,w); C=F.ss(.004,-.004,abs(w-.035)-.012); }
  else if(pat==4){ float w=y-.245; B=F.ss(.003,-.003,abs(w)-.006); C=F.ss(.003,-.003,abs(w+.026)-.003); }
  else { float s=z+y*.9; B=F.ss(.004,-.004,1.08-s); C=F.ss(.004,-.004,abs(s-1.01)-.028); }
  float on=step(.42,ax)*max(side,F.ss(.80,.84,ax)); al=lerp(al,ColB,B*on); al=lerp(al,ColC,C*on); if(B*on+C*on>.5) me*=.3;
  if(side>.02){ float2 u=float2((p.z-(bug?.255:0)+2.1)/4.35,(p.y+.3)/.8); if(p.x>0) u.x=1-u.x; float4 t=Liv.SampleGrad(View.MaterialTextureBilinearWrapedSampler,float2(u.x,(1-u.y)*.5+(p.x>0?.5:0)),float2(gF/4.35,0),float2(0,gF/1.6)); float k=t.a*side*step(0,u.y)*step(u.y,1)*(bug?step(p.z,.26):1); al=lerp(al,t.rgb,k); if(k>.5) me=0; }
 }
 if(id==1&&!bug){
  if(q.y>.5&&p.z<-.6){ float w=Pat>3.5&&Pat<4.5?.02:.055, m=Pat>.5&&Pat<1.5?0:.30; al=lerp(al,ColB,F.ss(.004,-.004,abs(ax-m)-w*(m==0?3.4:1))); al=lerp(al,ColC,F.ss(.003,-.003,abs(ax-(m==0?.23:.385))-.012)); }
  if(clad){ float cl=F.ss(.004,-.004,p.y+.15); [unroll] for(int k=0;k<2;k++) cl=max(cl,F.ss(.004,-.004,length(float2(p.z,p.y)-float2(k==0?-1.15:1.40,-.155))-.425)*step(.45,ax)*step(p.y,.30)); al=lerp(al,.020,cl); me*=1-cl; ro=lerp(ro,.72,cl); coat*=1-cl; }
  float g=0; bool four=Gaps.w<5; if(side>.5){ g=max(g,F.lin(p.z-Gaps.x,.0035,gF)*step(-.2,p.y)); g=max(g,F.lin(p.z-Gaps.y,.0035,gF)*step(-.2,p.y)); float last=Gaps.y; if(four){ last=Gaps.w-.20; g=max(g,F.lin(p.z-last-.06*F.ss(.1,.4,p.y),.0035,gF)*step(.03,p.y)); } g=max(g,F.lin(p.y+.20,.003,gF)*step(Gaps.x,p.z)*step(p.z,last));
   [unroll] for(int k=0;k<2;k++){ float hz=k==0?Gaps.y-.13:last-.10; float hb=F.box(float2(p.z,p.y),float2(hz,.275),float2(.075,.018),.015); if(k==0||four) g=max(g,F.ss(.004,.001,abs(hb))*.7); } }
  if(q.y>.35&&ax<.74&&p.z<-.5){ g=max(g,F.lin(ax-.665,.0035,gF)*step(Gaps.z,p.z)*step(p.z,-.58)); g=max(g,F.lin(p.z-Gaps.z-.06*ax*ax,.0035,gF)*step(ax,.71)); }
  al*=1-.9*g; coat*=1-g; ao*=1-.5*g;
 }
 if(id==8){ float low=F.ss(.003,-.003,p.y-(p.z>0?Trims.y:Trims.x)); if(!clad){ float s=F.ss(.003,-.003,abs(p.y+.020)-.010); al=lerp(al,ColC,s); if(s>.5) me=0; } al=lerp(al,.018,low); ro=lerp(ro,.62,low); me*=1-low; coat*=1-low; }
 if(id==2&&e<(abs(q.x)>.5?.041:.022)){ al=.012; ro=.55; me=0; coat=0; }
 if(shell&&e<0) keep=0; if(shell&&inner){ al=.020; ro=.92; me=0; coat=0; ao=.45; }
 if(!inner){ float mud=F.ss(.12,-.30,p.y)*(.55+.9*F.fbm(p.zy*5+p.x))+.30*F.ss(1.2,2.2,p.z)*F.fbm(p.xy*6), sp=F.ss(.62,.72,F.vn(p.zy*95+p.x*31))*F.ss(.35,-.2,p.y); mud=saturate((mud+.5*sp*F.ss(.4,-.1,p.y))*Dirt); mud=F.ss(.12,1,mud)*(.75+.25*F.vn(p.zy*90+p.x*40)); float3 mc=lerp(float3(.20,.150,.098),float3(.72,.76,.82),Snow)*(.7+.6*F.vn(p.zy*60)); al=lerp(al,mc,mud*.92); ro=lerp(ro,.92,mud); me*=1-mud; coat*=1-mud; }
}
else if(id==11){ al=.8; me=0; ro=.2; em=VC.rgb*2.6; }
else if(id==12){ ro=.25; me=0; em=float3(1,.03,.015)*(.10+Brake*2.6); }
else if(id==13){ ro=.25; me=0; coat=1; }
else if(id==4){ al=.004; me=0; ro=.15; float2 d=float2((p.x+.36)/.21+.5,(p.y-.459)/.074+.5); float bar=step(.08,d.x)*step(d.x,.08+.84*saturate(Revs))*step(.70,d.y)*step(d.y,.88); em=lerp(float3(.1,.6,.2),float3(1,.12,.05),step(.75,d.x))*bar*.12; }
else if(id==5){ float a=atan2(p.y,p.z), rr=length(p.yz), tr=F.ss(.306,.314,rr), gx=abs(frac(p.x*24+step(.5,frac(a*7))*.5)-.5), ga=abs(frac(a*24/6.2832*2+p.x*4)-.5), gr=F.ss(.36,.43,max(gx,ga))*tr; al=lerp(.022,.006,gr); float dm=saturate(Dirt*(.35+.9*F.fbm(float2(a*5,p.x*22)))*lerp(.75,1,tr)); al=lerp(al,lerp(float3(.17,.13,.088),float3(.60,.64,.70),Snow),F.ss(.25,.9,dm)*(1-.4*gr)); ro=.92; me=0; ao=1-.6*gr; al+=F.ss(.02,.012,abs(rr-.272))*step(.5,frac(a*3.8))*(1-tr)*.10; }
else if(id==6){ al*=.75+.5*F.vn(p.xz*420+p.y*300); }
if(id==11||id==12||id==13){ float o=p.z<0?(p.x<0?LO.x:LO.y):(p.x<0?LO.z:LOA); em*=1-o; al*=1-.8*o; ro=lerp(ro,.8,o); }
Rgh=clamp(ro,.05,1); Met=me; Occ=ao; Emi=em*Glow; Cot=coat; Kep=keep; return al;
"""

GLASS = HEAD + CRACK + r"""
float fr=pow(1-saturate(abs(dot(normalize(Vw),normalize(NW)))),5); if(Side<0&&id==9) clip(-1); if(id==9){ bool red=VC.r>VC.g*3; Opa=saturate((red?.42:.05)+fr*.6); return red?VC.rgb:float3(.02,.02,.022); } if(id!=2||e>0) clip(-1); bool sd=abs(q.x)>.5; float gone=sd?(p.x<0?GO.y:GO.z):p.z<.3?GO.x:GOA; if(Side<0&&!(gone>.5&&!sd&&p.z<.3)) clip(-1); if(gone>.5){ float2 c=sd?p.zy:p.xy; if(!sd&&p.z<.3){ float web=max(K.star((c-float2(.33,.50))*float2(1,1.5),gF),.8*K.star((c-float2(-.12,.62))*float2(1,1.5),gF)); Opa=Side<0?.6*web:saturate(.18+.5*web+fr*.6); return lerp(float3(.01,.013,.013),float3(.55,.58,.60),web); } if(F.h(floor(c*14)+7)>.10) clip(-1); Opa=.35+fr*.5; return .02; } Opa=saturate(.10+fr*.6); return float3(.004,.007,.007);
"""

def common(m):
    lp = node(m, unreal.MaterialExpressionLocalPosition, -1200, 0, included_offsets=unreal.PositionIncludedOffsets.EXCLUDE_OFFSETS)
    nw = node(m, unreal.MaterialExpressionVertexNormalWS, -1400, 120)
    ln = node(m, unreal.MaterialExpressionTransform, -1200, 120, transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_WORLD, transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_LOCAL)
    M.connect_material_expressions(nw, "", ln, "")
    vc = node(m, unreal.MaterialExpressionVertexColor, -1200, 240)
    u0 = node(m, unreal.MaterialExpressionTextureCoordinate, -1200, 420, coordinate_index=0)
    u1 = node(m, unreal.MaterialExpressionTextureCoordinate, -1200, 500, coordinate_index=1)
    ts = node(m, unreal.MaterialExpressionTwoSidedSign, -1200, 580)
    return [("LP", lp, ""), ("LN", ln, ""), ("VC", vc, ""), ("U0", u0, ""), ("U1", u1, ""), ("Side", ts, "")], nw, ts


def scalar(m, y, n, v):
    return node(m, unreal.MaterialExpressionScalarParameter, -1200, y, parameter_name=n, default_value=v)


def body():
    m = fresh("M_Car")
    m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
    m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_CLEAR_COAT)
    m.set_editor_property("two_sided", True)
    m.set_editor_property("tangent_space_normal", False)
    ins, nw, ts = common(m)
    liv = node(m, unreal.MaterialExpressionTextureObjectParameter, -1200, 660, parameter_name="Livery", texture=unreal.load_asset(OUT + "/Decal0"), sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
    ins += [("Liv", liv, ""), ("Brake", scalar(m, 760, "Brake", 0), ""), ("Dirt", scalar(m, 820, "Dirt", .35), ""), ("Snow", scalar(m, 880, "Snow", 0), ""), ("Glow", scalar(m, 940, "Glow", 6000), ""), ("Revs", scalar(m, 1000, "Revs", 0), "")]
    for i, (n, v) in enumerate((("ColA", (.008, .045, .24, 1)), ("ColB", (.70, .71, .72, 1)), ("ColC", (.80, .19, .015, 1)), ("Gaps", (9, 9, 9, 9)), ("Trims", (-.19, -.125, 0, 0)))):
        e = node(m, unreal.MaterialExpressionVectorParameter, -1500, 1200 + i * 200, parameter_name=n, default_value=unreal.LinearColor(*v))
        if i < 3:
            ins.append((n, e, ""))
        else:  # all four numbers
            j = node(m, unreal.MaterialExpressionAppendVector, -1250, 1200 + i * 200)
            M.connect_material_expressions(e, "", j, "A")
            M.connect_material_expressions(e, "A", j, "B")
            ins.append((n, j, ""))
    ins += [("Pat", scalar(m, 1060, "Pattern", 0), ""), ("Metal", scalar(m, 1100, "Metal", .35), "")]
    lo = node(m, unreal.MaterialExpressionVectorParameter, -1500, 2300, parameter_name="LampsOut", default_value=unreal.LinearColor(0, 0, 0, 0))
    ins += [("LO", lo, ""), ("LOA", lo, "A")]
    dent = dents(m, custom)
    c = custom(m, -500, 0, BODY, ins, [("Rgh", F1), ("Met", F1), ("Occ", F1), ("Emi", F3), ("Cot", F1), ("Kep", F1)], F3)
    M.connect_material_property(c, "", P.MP_BASE_COLOR)
    for pin, prop in (("Rgh", P.MP_ROUGHNESS), ("Met", P.MP_METALLIC), ("Occ", P.MP_AMBIENT_OCCLUSION), ("Emi", P.MP_EMISSIVE_COLOR), ("Cot", P.MP_CUSTOM_DATA0), ("Kep", P.MP_OPACITY_MASK)):
        if not M.connect_material_property(c, pin, prop):
            raise RuntimeError("no output " + pin)
    M.connect_material_property(node(m, unreal.MaterialExpressionConstant, -500, 500, r=.06), "", P.MP_CUSTOM_DATA1)
    nm = custom(m, -800, 1100, "return normalize(normalize(N)+D)*S;", [("N", nw, ""), ("S", ts, ""), ("D", dent, "")], [], F3)
    M.connect_material_property(nm, "", P.MP_NORMAL)
    M.recompile_material(m)
    LIB.save_loaded_asset(m)
    return m


def glass():
    m = fresh("M_Glass")
    m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    m.set_editor_property("translucency_lighting_mode", unreal.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING)
    m.set_editor_property("two_sided", True)  # the inner face only shows cracks
    m.set_editor_property("tangent_space_normal", False)
    ins, nw, ts = common(m)
    cv = node(m, unreal.MaterialExpressionCameraVectorWS, -1200, 700)
    go = node(m, unreal.MaterialExpressionVectorParameter, -1500, 1100, parameter_name="GlassOut", default_value=unreal.LinearColor(0, 0, 0, 0))
    dents(m, custom, False)
    c = custom(m, -500, 0, GLASS, ins + [("GO", go, ""), ("GOA", go, "A"), ("Vw", cv, ""), ("NW", nw, "")], [("Opa", F1)], F3)
    M.connect_material_property(c, "", P.MP_BASE_COLOR)
    M.connect_material_property(c, "Opa", P.MP_OPACITY)
    M.connect_material_property(node(m, unreal.MaterialExpressionConstant, -500, 400, r=.05), "", P.MP_ROUGHNESS)
    M.connect_material_property(node(m, unreal.MaterialExpressionConstant, -500, 460, r=.6), "", P.MP_SPECULAR)
    M.connect_material_property(nw, "", P.MP_NORMAL)
    M.recompile_material(m)
    LIB.save_loaded_asset(m)
    return m


def bring(path, dest):
    t = unreal.AssetImportTask()
    t.filename = path
    t.destination_path = dest
    t.automated = True
    t.replace_existing = True
    TOOLS.import_asset_tasks([t])


for old in ("Car0", "Car1", "Car2"):  # the first three models, replaced by the garage
    if LIB.does_directory_exist(f"{OUT}/{old}"):
        LIB.delete_directory(f"{OUT}/{old}")
for k in range(3):
    if LIB.does_asset_exist(f"{OUT}/Livery{k}"):
        LIB.delete_asset(f"{OUT}/Livery{k}")
for k in range(6):
    bring(f"{SRC}/Decal{k}.png", OUT)
    LIB.save_asset(f"{OUT}/Decal{k}")
body(), glass()