# Brings in the things beside the road (models.py, print.ps1, Import/Roadside/Textures) and makes their materials. Run inside the Unreal editor. Safe to run again.
import unreal

M = unreal.MaterialEditingLibrary
LIB = unreal.EditorAssetLibrary
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()
P = unreal.MaterialProperty
F1, F2, F3 = (getattr(unreal.CustomMaterialOutputType, "CMOT_FLOAT%d" % i) for i in (1, 2, 3))
ROOT = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()).rstrip("/")
OUT, SRC, TMP = "/Game/Rally/Roadside", ROOT + "/Import/Roadside", "/Game/Rally/RoadsideImport"
import builtins
ONLY = getattr(builtins, "ROADSIDE_ONLY", "")       # "materials" leaves the models as they are

# The scans: picture, size in metres across and up, mean brightness, how rough it may look at the least, how strongly the surface is carved.
SETS = dict(plaster=("painted_plaster_wall", 2, 2, .378), stone=("old_stone_wall", 2, 2, .203), drystone=("stacked_stone_wall", 2, 2, .076), plank=("weathered_planks", 2, 2, .064), greyplank=("wood_planks_grey", 1.5, 1.5, .062),
            siding=("weathered_plank_siding", 1.57, 1.57, .054), tile=("clay_roof_tiles", 4, 4, .058), slate=("roof_slates_03", 3, 2.8, .156), corrugated=("corrugated_iron", 1.12, 1.12, .434), rustsheet=("rusty_corrugated_iron", 2, 2, .046),
            concrete=("concrete_wall_007", 2.16, 2.16, .228), bark=("pine_bark", 2, 2, .100), timber=("rough_wood", .5, .5, .133), ends=("rough_wood", .9, .9, .133), rust=("rusty_metal_02", 1, 1, .309), hay=("reed_roof_03", 2.5, 2.5, .207), brick=("red_brick_03", 1, 1, .114))

NOISE = r"""
struct Fn { float h(float3 p){ p=frac(p*.1031); p+=dot(p,p.zyx+31.32); return frac((p.x+p.y)*p.z); }
 float n(float3 p){ float3 i=floor(p), f=frac(p); f=f*f*(3-2*f); float r=0; [unroll] for(int k=0;k<8;k++){ float3 o=float3(k&1,(k>>1)&1,k>>2); float3 w=lerp(1-f,f,o); r+=h(i+o)*w.x*w.y*w.z; } return r; } };
Fn F; float3 p=LP*.01; p+=Seed*17.3; float high=LP.z*.01;
"""
# What weather and years do to it: streaks below the eaves, splashes near the ground, dust in the desert, snow on what looks up, dark when wet.
AGE = r"""
float mid=F.n(p*5), fine=F.n(p*46), big=F.n(p*.55+3), streak=F.n(float3(p.xy*7,p.z*.45)); float up=NW.z, wall=saturate(1-abs(up)*1.6);
c*=lerp(.84,1.10,big)*lerp(1,lerp(.80,1.06,streak),wall*Old);
float3 dirt=lerp(float3(.085,.070,.050),float3(.34,.19,.11),Desert); float low=saturate(1-high/.95); float mud=saturate(low*low*.95+(mid-.55)*1.5*low+(fine-.6)*.5*low)*Old*step(-.2,high+.2); c=lerp(c,dirt*lerp(.8,1.2,fine),mud*.62); Rgh=lerp(Rgh,.92,mud*.8); Met*=1-mud;
float dust=Desert*Old*saturate(up*.7+.12)*lerp(.25,.75,mid); c=lerp(c,float3(.42,.26,.16),dust*.55); Rgh=lerp(Rgh,.9,dust*.7); Met*=1-dust*.8;
Occ=lerp(.4,1,VA); float cover=saturate(Snow*1.15)*smoothstep(.42,.80,up+(mid-.5)*.55)*smoothstep(.55,.8,VA); c=lerp(c,float3(.80,.83,.88),cover); Rgh=lerp(Rgh,.7,cover); Met*=1-cover;
float w=Wet*lerp(.45,1,saturate(up+.35))*lerp(.5,1,VA)*(1-cover); c*=lerp(1,lerp(.60,.95,Met),w); Rgh=lerp(Rgh,min(Rgh,lerp(.45,.16,saturate(up))),w*.85);
"""
SCAN = NOISE + r"""
float3 t=VC*2; if(U1.y>.5) t*=Paint; float l=dot(Pic,float3(.3,.59,.11))/Mean; l=lerp(1,l,.85); c=lerp(l*t,Pic*t,saturate(U1.x)); Rgh=Arm.y; Met=Arm.z*MetalShare*saturate(U1.x+.35); float Old=1; c*=1+1.1*exp(-dot(c,float3(.3,.59,.11))/.07);
""" + AGE + "Occ*=Arm.x; c=saturate(c); return c;"
SCAN = SCAN.replace("float3 t=VC*2;", "float3 c; float3 t=VC*2;")
PLAIN = NOISE + "float3 c=VC; if(U1.x>1.5){ c*=Paint; } Rgh=frac(min(U1.x,.999)); Met=U1.y; float Old=.75;" + AGE + "Rgh=saturate(Rgh+(mid-.5)*.10); return c;"
LEAF = NOISE + "float3 c=VC; Rgh=.55; Met=0; float Old=.2;" + AGE + "Sub=c*1.1; return c;"
SNOW = NOISE + "float a=F.n(p*2.1), b=F.n(p*34); Rgh=lerp(.55,.8,b); Occ=1; return lerp(float3(.74,.78,.85),float3(.86,.87,.89),a)*lerp(.97,1,b);"
# Printed panels; U1.y says how much of a light is behind them.
PRINT = NOISE + "float3 c=Pic*VC; Rgh=U1.x; Met=0; float Old=.55;" + AGE + "Emi=Pic*Pic*1.3*U1.y*5200*Power*Lamps; return c;"
GLOW = NOISE + "Rgh=.35; Met=0; Occ=1; float3 w=lerp(float3(1,.60,.26),float3(.92,.96,1),step(.9,U1.x)*.8+.1); Emi=w*9000*lerp(.35,1,U1.x)*Power*Lamps; return float3(.72,.71,.66)*lerp(1,.9,F.n(p*9));"
# A room behind each pane: curtains, a wall at the back, in some of them a lamp. V: from the surface to the eye.
GLASS = NOISE + r"""
float3 R=normalize(cross(float3(0,0,1),N)); float away=max(.18,dot(V,N)); float2 move=-float2(dot(V,R),V.z)/away; float id=U1.x*63.1+Seed*7.7; float a=F.h(float3(id,1.3,2.7)), b=F.h(float3(id,5.1,.7)), d=F.h(float3(id,9.2,4.4)); float W=max(.3,U1.y); bool shop=U1.x>.88;
float2 q=U0, far=q+move*(shop?2.6:1.9), near=q+move*.10; float edge=shop?0:W*lerp(.10,.34,a); float fold=.5+.5*sin(near.x*52+b*40+sin(near.y*3)*.7); float curtain=shop?0:max(step(near.x,edge+.02*sin(near.y*4)),step(W-edge+.02*sin(near.y*5),near.x))*step(.15,b);
float3 cloth=lerp(float3(.55,.50,.42),lerp(float3(.45,.16,.10),float3(.20,.28,.30),d),step(.6,a))*lerp(.55,1,fold);
float on=shop?step(.02,Share):step(1-Share,F.h(float3(id,3.3,8.8))); float3 warm=lerp(float3(1,.52,.20),float3(1,.74,.44),b); if(shop) warm=float3(.95,.93,.86);
float2 lamp=far-float2(W*.5+(a-.5)*1.2,1.0); float spot=exp(-dot(lamp,lamp)*1.6); float room=shop?.55+.25*F.n(float3(far*float2(2.2,3.1),id))+.35*step(.72,frac(far.y*1.6))*F.h(float3(floor(far.x*5),floor(far.y*1.6),id)):.14+.9*spot+.10*F.n(float3(far*2,id));
float3 back=lerp(float3(.020,.019,.018),float3(.05,.046,.04),F.n(float3(far*1.7,id))); float3 c=lerp(back,cloth*.55,curtain); Emi=warm*lerp(room,cloth*(.35+.5*spot),curtain)*(shop?620:1700)*on*Power*Lamps; 
float smear=F.n(float3(q*3,id)); Rgh=lerp(.04,.16,smear*smear); Met=0; Occ=1; float dustG=saturate(1-q.y/.25)*.25+Desert*.18; c=lerp(c,float3(.22,.17,.12),dustG*.5); Rgh=lerp(Rgh,.5,dustG); return c;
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


def bring(path, dest):
    t = unreal.AssetImportTask()
    t.filename, t.destination_path, t.automated, t.replace_existing = path, dest, True, True
    TOOLS.import_asset_tasks([t])


def collection():
    """Power: how bright lamps are against the day (RallyNight::Dim). Share: windows with light. Lamps: 1 when they are switched on."""
    p = OUT + "/MPC_Roadside"
    c = unreal.load_asset(p) if LIB.does_asset_exist(p) else TOOLS.create_asset("MPC_Roadside", OUT, unreal.MaterialParameterCollection, unreal.MaterialParameterCollectionFactoryNew())
    have = {str(q.get_editor_property("parameter_name")) for q in c.get_editor_property("scalar_parameters")}
    L = list(c.get_editor_property("scalar_parameters"))
    for n, v in (("Power", 1.0), ("Share", 0.0), ("Lamps", 0.0)):
        if n not in have:
            q = unreal.CollectionScalarParameter()
            q.set_editor_property("parameter_name", n)
            q.set_editor_property("default_value", v)
            L.append(q)
    c.set_editor_property("scalar_parameters", L)
    LIB.save_loaded_asset(c)
    return c


def material(name, code, kind, mpc, pic=None):
    m = fresh(name)
    m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE if kind == "leaf" else unreal.MaterialShadingModel.MSM_DEFAULT_LIT)
    for u in (unreal.MaterialUsage.MATUSAGE_NANITE, unreal.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES):
        M.set_material_usage(m, u)
    weather = unreal.load_asset("/Game/Rally/Materials/MPC_Weather")
    lp = node(m, unreal.MaterialExpressionLocalPosition, -1200, 0, included_offsets=unreal.PositionIncludedOffsets.EXCLUDE_OFFSETS, local_origin=unreal.LocalPositionOrigin.INSTANCE)
    vc = node(m, unreal.MaterialExpressionVertexColor, -1200, 240)
    u0, u1 = (node(m, unreal.MaterialExpressionTextureCoordinate, -1200, 400 + 80 * i, coordinate_index=i) for i in (0, 1))
    data = [node(m, unreal.MaterialExpressionPerInstanceCustomData, -1200, 900 + 80 * i, data_index=i, const_default_value=0.0 if i in (0, 4) else 1.0) for i in range(5)]
    col = custom(m, -900, 980, "return float3(R,G,B);", [("R", data[1], ""), ("G", data[2], ""), ("B", data[3], "")], [], F3)
    ins = [("LP", lp, ""), ("Seed", data[4], "")]
    outs = [("Rgh", F1), ("Met", F1), ("Occ", F1)]
    if kind != "glass" and kind not in ("glow", "snow"):
        ins += [("NW", node(m, unreal.MaterialExpressionPixelNormalWS, -1200, 120), ""), ("VC", vc, ""), ("VA", vc, "A"), ("Snow", data[0], ""), ("Wet", node(m, unreal.MaterialExpressionCollectionParameter, -1200, 1400, collection=weather, parameter_name="Wet"), "")]
    if kind != "glow" and kind != "snow":
        ins += [("Desert", node(m, unreal.MaterialExpressionCollectionParameter, -1200, 1480, collection=weather, parameter_name="Desert"), "")]
    if kind in ("scan", "plain"):
        ins += [("Paint", col, "")]
    if kind in ("scan", "plain", "print", "glow", "glass"):
        ins += [("U1", u1, "")]
    if kind in ("print", "glow", "glass"):
        ins += [(n, node(m, unreal.MaterialExpressionCollectionParameter, -1200, 1560 + 80 * i, collection=mpc, parameter_name=n), "") for i, n in enumerate(("Power", "Lamps", "Share")) if n != "Share" or kind == "glass"]
        outs += [("Emi", F3)]
    if kind == "leaf":
        outs += [("Sub", F3)]
    if kind == "glass":
        ins += [("U0", u0, ""), ("N", node(m, unreal.MaterialExpressionVertexNormalWS, -1200, 120), ""), ("V", node(m, unreal.MaterialExpressionCameraVectorWS, -1200, 180), "")]
    if kind == "print":
        tx = node(m, unreal.MaterialExpressionTextureSample, -1200, 600, texture=pic, sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
        link(u0, "", tx, "Coordinates")
        ins += [("Pic", tx, "RGB")]
    if kind == "scan":
        sx, sy, mean, share, bump = (node(m, unreal.MaterialExpressionScalarParameter, -1700, 500 + 80 * i, parameter_name=n, default_value=v) for i, (n, v) in enumerate((("SizeU", 2.0), ("SizeV", 2.0), ("Mean", .2), ("MetalShare", 0.0), ("Bump", 1.0))))
        uv = custom(m, -1450, 500, "return U/float2(X,Y);", [("U", u0, ""), ("X", sx, ""), ("Y", sy, "")], [], F2)
        T = []
        for i, (n, t, s) in enumerate((("Colour", "D", "COLOR"), ("Normal", "N", "NORMAL"), ("Arm", "M", "MASKS"))):
            tx = node(m, unreal.MaterialExpressionTextureSampleParameter2D, -1200, 600 + 200 * i, parameter_name=n, texture=unreal.load_asset(f"{OUT}/T_plaster_{t}"), sampler_type=getattr(unreal.MaterialSamplerType, "SAMPLERTYPE_" + s))
            link(uv, "", tx, "Coordinates")
            T.append(tx)
        ins += [("Pic", T[0], "RGB"), ("Arm", T[2], "RGB"), ("Mean", mean, ""), ("MetalShare", share, "")]
        # Snow fills the carving.
        nn = custom(m, -500, 700, "float3 n=N; n.xy*=Bump*(1-.7*saturate(Snow)*saturate(G.z*1.5-.4)); return normalize(n);", [("N", T[1], "RGB"), ("Bump", bump, ""), ("Snow", data[0], ""), ("G", node(m, unreal.MaterialExpressionVertexNormalWS, -1200, 1300), "")], [], F3)
        M.connect_material_property(nn, "", P.MP_NORMAL)
    c = custom(m, -500, 0, code, ins, outs, F3)
    M.connect_material_property(c, "", P.MP_BASE_COLOR)
    for pin, prop in (("Rgh", P.MP_ROUGHNESS), ("Met", P.MP_METALLIC), ("Occ", P.MP_AMBIENT_OCCLUSION), ("Emi", P.MP_EMISSIVE_COLOR), ("Sub", P.MP_SUBSURFACE_COLOR)):
        if pin in [o[0] for o in outs] and not M.connect_material_property(c, pin, prop):
            raise RuntimeError("no output " + pin)
    M.recompile_material(m)
    LIB.save_loaded_asset(m)
    return m


for short, (name, *_) in SETS.items():
    if short == "ends":
        continue
    for t, part in (("D", "Diffuse"), ("N", "nor_dx"), ("M", "arm")):
        a = f"{OUT}/T_{short}_{t}"
        if LIB.does_asset_exist(a):
            continue
        bring(f"{SRC}/Textures/{name}/{name}_{part}.jpg", TMP)
        LIB.rename_asset(f"{TMP}/{name}_{part}", a)
        x = unreal.load_asset(a)
        if t != "D":
            x.set_editor_property("srgb", False)
            x.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP if t == "N" else unreal.TextureCompressionSettings.TC_MASKS)
        LIB.save_loaded_asset(x)
bring(SRC + "/T_Print.png", OUT)
unreal.load_asset(OUT + "/T_Print").set_editor_property("never_stream", True)      # signs are read from afar
LIB.save_asset(OUT + "/T_Print")
mpc = collection()
scan = material("M_RoadsideScan", SCAN, "scan", mpc)
looks = dict(plain=material("M_RoadsidePlain", PLAIN, "plain", mpc), leaf=material("M_RoadsideLeaf", LEAF, "leaf", mpc), snow=material("M_RoadsideSnow", SNOW, "snow", mpc), glow=material("M_RoadsideGlow", GLOW, "glow", mpc), glass=material("M_RoadsideGlass", GLASS, "glass", mpc),
             print=material("M_RoadsidePrint", PRINT, "print", mpc, unreal.load_asset(OUT + "/T_Print")))
for short, (_, w, h, mean) in SETS.items():
    p = f"{OUT}/MI_{short}"
    mi = unreal.load_asset(p) if LIB.does_asset_exist(p) else TOOLS.create_asset("MI_" + short, OUT, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    M.set_material_instance_parent(mi, scan)
    for n, v in (("SizeU", w), ("SizeV", h), ("Mean", mean), ("MetalShare", float(short == "corrugated")), ("Bump", 1.0)):
        M.set_material_instance_scalar_parameter_value(mi, n, v)
    for n, t in (("Colour", "D"), ("Normal", "N"), ("Arm", "M")):
        M.set_material_instance_texture_parameter_value(mi, n, unreal.load_asset(f"{OUT}/T_{'timber' if short == 'ends' else short}_{t}"))
    M.update_material_instance(mi)
    LIB.save_loaded_asset(mi)
    looks[short] = mi
if ONLY != "materials":
    bring(SRC + "/Roadside.glb", TMP)
    for a in LIB.list_assets(TMP):
        o = unreal.load_asset(a)
        if not isinstance(o, unreal.StaticMesh):
            continue
        name = o.get_name()
        to = f"{OUT}/{name}"
        if LIB.does_asset_exist(to):
            LIB.delete_asset(to)
        LIB.rename_asset(a.split(".")[0], to)
        s = unreal.load_asset(to)
        n = s.get_editor_property("nanite_settings")
        n.enabled = True
        n.fallback_target, n.fallback_percent_triangles = unreal.NaniteFallbackTarget.PERCENT_TRIANGLES, .15
        s.set_editor_property("nanite_settings", n)
        for i, slot in enumerate(s.get_editor_property("static_materials")):
            k = str(slot.get_editor_property("material_slot_name")).split(".")[0]
            if k not in looks:
                unreal.log_error(f"ROADSIDE {name}: no material {k}")
            else:
                s.set_material(i, looks[k])
        LIB.save_loaded_asset(s)
        b = s.get_bounding_box()
        unreal.log_warning(f"ROADSIDE {name} x {b.min.x:.0f}..{b.max.x:.0f} y {b.min.y:.0f}..{b.max.y:.0f} z {b.min.z:.0f}..{b.max.z:.0f}")
if LIB.does_directory_exist(TMP):
    LIB.delete_directory(TMP)
unreal.log_warning("ROADSIDE done")
