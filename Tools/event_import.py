# Brings in the start and finish (Tools/event) and makes their material. Run inside the Unreal editor. Safe to run again.
import unreal

M = unreal.MaterialEditingLibrary
LIB = unreal.EditorAssetLibrary
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()
P = unreal.MaterialProperty
OUT, SRC, TMP = "/Game/Rally/Event", __import__("os").path.expanduser("~/TSDRally/Import/Event").replace("\\", "/"), "/Game/Rally/EventImport"
F1, F3 = unreal.CustomMaterialOutputType.CMOT_FLOAT1, unreal.CustomMaterialOutputType.CMOT_FLOAT3

# Custom primitive data of the start lights: Lit, which of the five lamps shine, a bit for each from the top; Left, the number on the display above them, 0 for none; Power, how bright they are, 1 for a sunny day.
LOOK = r"""
struct Fn { float h(float3 p){ p=frac(p*.1031); p+=dot(p,p.zyx+31.32); return frac((p.x+p.y)*p.z); }
 float seg(float2 q,float2 a,float2 b){ float2 d=b-a; return 1-smoothstep(.060,.085,length(q-a-d*saturate(dot(q-a,d)/dot(d,d)))); }
 float digit(float2 q,int k){ const int M[10]={63,6,91,79,102,109,125,7,127,111}; int m=M[k]; float r=0,x=.24,y=.40; if(m&1) r=max(r,seg(q,float2(-x,-y),float2(x,-y))); if(m&2) r=max(r,seg(q,float2(x,-y),float2(x,0))); if(m&4) r=max(r,seg(q,float2(x,0),float2(x,y))); if(m&8) r=max(r,seg(q,float2(-x,y),float2(x,y))); if(m&16) r=max(r,seg(q,float2(-x,0),float2(-x,y))); if(m&32) r=max(r,seg(q,float2(-x,-y),float2(-x,0))); if(m&64) r=max(r,seg(q,float2(-x,0),float2(x,0))); return r; }
 float n(float3 p){ float3 i=floor(p), f=frac(p); f=f*f*(3-2*f); float r=0; [unroll] for(int k=0;k<8;k++){ float3 o=float3(k&1,(k>>1)&1,k>>2); float3 w=lerp(1-f,f,o); r+=h(i+o)*w.x*w.y*w.z; } return r; } };
Fn F; int id=(int)floor(U1.x); bool print=id>=50&&id!=52; float3 p=LP*.01; float gF=max(length(ddx(p)),length(ddy(p)));
float3 c=VC.rgb; Rgh=U0.x; Met=U0.y; Emi=0; Sub=0; Occ=lerp(.35,1,VA);
if(print){ c=Pic*VC.rgb; Met=0; Rgh=id==50||id==54?.62:.34; }
float big=F.n(p*1.3+7), mid=F.n(p*9), fine=F.n(p*70);
// Used gear: faded a little in patches, splashed and dusty near the ground.
if(id!=52&&id!=53){ c*=lerp(.86,1.04,big); float low=saturate(1-p.z/.75); float mud=saturate(low*low*1.5+(mid-.62)*1.3*low+(fine-.7)*low); c=lerp(c,float3(.105,.085,.062)*lerp(.8,1.2,fine),mud*.72); Rgh=lerp(Rgh,.88,mud); Met*=1-mud; Rgh=saturate(Rgh+(mid-.5)*.12); }
if(id==52){ int lamp=clamp((int)round((2.40-p.z)/.245),0,4); bool on=((int)round(Lit)>>lamp)&1; Emi=on?VC.rgb*9000*Power:0; if(!on) c*=.10; }
if(id==53){ float2 q=float2((U0.x*4096-3616)/448-.5,(U0.y*4096-1698)/200-.5); q.x*=448./200; int left=(int)round(Left); float s=left<=0?0:left<10?F.digit(q,left):max(F.digit(q+float2(.38,0),left/10),F.digit(q-float2(.38,0),left%10)); Emi=float3(1,.24,.01)*s*5000*Power; c=.01; Rgh=.2; }
if(id==50||id==54){ Sub=c*.55; float w=saturate(1.4-gF*900); Occ*=lerp(1,.93+.07*sin(p.x*2600)*sin(p.y*2600)*sin(p.z*2600),w); }
float cover=saturate(Snow*smoothstep(.35,.75,NW.z+(mid-.5)*.5)); c=lerp(c,float3(.80,.83,.88),cover); Rgh=lerp(Rgh,.65,cover); Met*=1-cover; Sub*=1-cover;
c*=lerp(1,.62,Wet*(Met>.5?0:1)); Rgh=lerp(Rgh,min(Rgh,.28),Wet*.8); return c;
"""
WIND = r"""
// Cloth moves as far as its number says; the waves run away from what holds it.
float a=U1.y*100; if(a<=0) return 0; float t=Time, g=.65+.35*sin(t*.37+WP.x*.0007); float s=sin(t*3.1-WP.z*.021+WP.x*.004)*.6+sin(t*5.3-WP.z*.043+WP.y*.006)*.4;
return N*a*g*s;
"""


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


def material(pic):
    m = fresh("M_Event")
    m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE)
    m.set_editor_property("two_sided", True)
    for u in (unreal.MaterialUsage.MATUSAGE_NANITE, unreal.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES):
        M.set_material_usage(m, u)
    lp = node(m, unreal.MaterialExpressionLocalPosition, -1200, 0, included_offsets=unreal.PositionIncludedOffsets.EXCLUDE_OFFSETS)
    nw = node(m, unreal.MaterialExpressionPixelNormalWS, -1200, 120)
    vc = node(m, unreal.MaterialExpressionVertexColor, -1200, 240)
    u0, u1 = (node(m, unreal.MaterialExpressionTextureCoordinate, -1200, 400 + 80 * i, coordinate_index=i) for i in (0, 1))
    tx = node(m, unreal.MaterialExpressionTextureSampleParameter2D, -1200, 600, parameter_name="Print", texture=pic, sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
    side = node(m, unreal.MaterialExpressionTwoSidedSign, -1600, 700)
    turn = custom(m, -1400, 600, "float2 u=U0; if((int)floor(U1.x)==54&&Side<0) u.x=2*(floor(u.x*8)*512+256)/4096-u.x; return u;", [("U0", u0, ""), ("U1", u1, ""), ("Side", side, "")], [], unreal.CustomMaterialOutputType.CMOT_FLOAT2)
    link(turn, "", tx, "Coordinates")
    # How fine the picture is drawn comes from the plain coordinates: after the custom step the engine could only compare neighbouring pixels, and beside somebody standing in front that gives a grey rim.
    tx.set_editor_property("mip_value_mode", unreal.TextureMipValueMode.TMVM_DERIVATIVE)
    for cls, pin, y in ((unreal.MaterialExpressionDDX, "DDX(UVs)", 760), (unreal.MaterialExpressionDDY, "DDY(UVs)", 820)):
        d = node(m, cls, -1400, y)
        link(u0, "", d, ""), link(d, "", tx, pin)
    snow, wet = (node(m, unreal.MaterialExpressionScalarParameter, -1200, 900 + 80 * i, parameter_name=n, default_value=0.0, use_custom_primitive_data=True, primitive_data_index=i) for i, n in enumerate(("Snow", "Wet")))
    lit, left, power = (node(m, unreal.MaterialExpressionScalarParameter, -1200, 1400 + 80 * i, parameter_name=n, default_value=float(i == 2), use_custom_primitive_data=True, primitive_data_index=2 + i) for i, n in enumerate(("Lit", "Left", "Power")))
    c = custom(m, -500, 0, LOOK, [("LP", lp, ""), ("NW", nw, ""), ("VC", vc, ""), ("VA", vc, "A"), ("U0", u0, ""), ("U1", u1, ""), ("Pic", tx, "RGB"), ("Snow", snow, ""), ("Wet", wet, ""), ("Lit", lit, ""), ("Left", left, ""), ("Power", power, "")], [("Rgh", F1), ("Met", F1), ("Occ", F1), ("Emi", F3), ("Sub", F3)], F3)
    M.connect_material_property(c, "", P.MP_BASE_COLOR)
    for pin, prop in (("Rgh", P.MP_ROUGHNESS), ("Met", P.MP_METALLIC), ("Occ", P.MP_AMBIENT_OCCLUSION), ("Emi", P.MP_EMISSIVE_COLOR), ("Sub", P.MP_SUBSURFACE_COLOR)):
        if not M.connect_material_property(c, pin, prop):
            raise RuntimeError("no output " + pin)
    wp = node(m, unreal.MaterialExpressionWorldPosition, -1200, 1100)
    wt = node(m, unreal.MaterialExpressionTruncateLWC, -1000, 1100)
    link(wp, "", wt, "")
    vn = node(m, unreal.MaterialExpressionVertexNormalWS, -1200, 1200)
    tm = node(m, unreal.MaterialExpressionTime, -1200, 1300)
    w = custom(m, -500, 1100, WIND, [("WP", wt, ""), ("N", vn, ""), ("Time", tm, ""), ("U1", u1, "")], [], F3)
    M.connect_material_property(w, "", P.MP_WORLD_POSITION_OFFSET)
    M.recompile_material(m)
    LIB.save_loaded_asset(m)
    return m


def bring(path, dest):
    t = unreal.AssetImportTask()
    t.filename, t.destination_path, t.automated, t.replace_existing = path, dest, True, True
    TOOLS.import_asset_tasks([t])


for n in ("T_ArchStart", "T_ArchFinish", "T_Event", "T_Jokes"):
    bring(f"{SRC}/{n}.png", OUT)
    LIB.save_asset(f"{OUT}/{n}")
mat = material(unreal.load_asset(OUT + "/T_Event"))
looks = {}
for n, pic in (("MI_ArchStart", "T_ArchStart"), ("MI_ArchFinish", "T_ArchFinish"), ("MI_Jokes", "T_Jokes")):
    p = f"{OUT}/{n}"
    mi = unreal.load_asset(p) if LIB.does_asset_exist(p) else TOOLS.create_asset(n, OUT, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    M.set_material_instance_parent(mi, mat)
    M.set_material_instance_texture_parameter_value(mi, "Print", unreal.load_asset(f"{OUT}/{pic}"))
    LIB.save_loaded_asset(mi)
    looks[n] = mi
bring(SRC + "/Event.glb", TMP)
for a in LIB.list_assets(TMP):
    o = unreal.load_asset(a)
    if not isinstance(o, unreal.StaticMesh):
        continue
    name = o.get_name()
    if LIB.does_asset_exist(f"{OUT}/{name}"):
        LIB.delete_asset(f"{OUT}/{name}")
    LIB.rename_asset(a.split(".")[0], f"{OUT}/{name}")
    s = unreal.load_asset(f"{OUT}/{name}")
    n = s.get_editor_property("nanite_settings")
    n.enabled = True
    n.fallback_target, n.fallback_percent_triangles = unreal.NaniteFallbackTarget.PERCENT_TRIANGLES, .10
    s.set_editor_property("nanite_settings", n)
    s.set_material(0, looks["MI_ArchStart"] if name == "Arch" else looks["MI_Jokes"] if name.startswith("Barrier") and int(name[7:]) > 3 else mat)
    LIB.save_loaded_asset(s)
    b = s.get_bounding_box()
    unreal.log_warning(f"EVENT {name} x {b.min.x:.0f}..{b.max.x:.0f} y {b.min.y:.0f}..{b.max.y:.0f} z {b.min.z:.0f}..{b.max.z:.0f}")
LIB.delete_directory(TMP)
