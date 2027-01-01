# Materials and import for the spectators made by people/make.py (run inside the Unreal editor). Safe to run again.
# Vertex data: colour + openness (alpha); UV0 roughness and whose colour + .5 (0 as painted, 1 skin and hair, 2 jacket, 3 its second colour, 4 trousers, 5 hat);
# UV1 how much a point turns with the chest and with the head; UV2 with the left and the right arm.
# Data per person: 0-2 jacket, 3-5 second colour, 6-8 trousers, 9-11 hat, 12 own rhythm 0..1, 13 which way they face (radians), 14 size, below zero if mirrored.
import json
import os
import unreal

M, LIB, TOOLS, P = unreal.MaterialEditingLibrary, unreal.EditorAssetLibrary, unreal.AssetToolsHelpers.get_asset_tools(), unreal.MaterialProperty
OUT, TMP = "/Game/Rally/People", "/Game/Rally/PeopleImport"
SRC = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()) + "Import/People"
F1, F3 = unreal.CustomMaterialOutputType.CMOT_FLOAT1, unreal.CustomMaterialOutputType.CMOT_FLOAT3
ONLY = globals().get("ONLY", "")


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


def custom(m, x, y, code, inputs, outputs, kind=F3):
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
        if not M.connect_material_expressions(src, pin, c, n):
            raise RuntimeError("could not connect " + n)
    return c


# The movement: weight shifting from foot to foot, breathing, chest and head following the car, and arms that clap, wave, cheer or lift a cup. Turning is done about real joints, so nothing stretches.
# Nobody keeps time with anybody: everyone has a pace of their own (Rnd) and goes through small habits of their own, each now and then: leaning out to look down the road, bobbing at the knees, nodding in a talk.
# Car.w is 1 + the car's speed in m/s. While it stands, people look at it or elsewhere as they like; once it comes by, nearly all eyes are on it and hands go up.
# A size below zero: this one stands mirrored. Kind: 0 quiet, 1 claps, 2 waves, 3 gestures, 4 sits, 5 both arms up, 6 pumps a fist, 7 drinks.
MOVE = r"""
struct Fn { float3 turn(float3 p,float3 o,float3 a,float w){ p-=o; float s,c; sincos(w,s,c); return o+p*c+cross(a,p)*s+a*dot(a,p)*(1-c); } float wob(float t){ return sin(t)*.6+sin(t*1.73+1.3)*.4; } };
Fn F; float m=Size<0?-1:1, sz=abs(Size), cy,sy; sincos(Face,sy,cy); float3 p=LP, r=float3(LP.x*cy-m*LP.y*sy,LP.x*sy+m*LP.y*cy,LP.z)*sz; float3 at=WP-r;
float still=saturate((7600-length(Cam-at))/1600); if(still<=0) return 0;
float r2=frac(Rnd*7.31+.13), r3=frac(Rnd*13.7+.57), r4=frac(Rnd*29.3+.21), q=Rnd*6.2832, t=Time*(.74+.52*r2)+r3*90, big=.65+.7*r4;
float2 d=Car.xy-at.xy; float dist=length(d); float a=atan2(-d.x*sy+d.y*cy,d.x*cy+d.y*sy)*m; a*=saturate((3.05-abs(a))*3)/sqrt(1+a*a*.55); float near=saturate((9500-dist)/3500)*step(1,Car.w), fast=saturate((Car.w-2.5)/6), up=step(Kind,3.5)+step(4.5,Kind);
float care=max(smoothstep(-.15,.20,sin(t*.33+q)+r4-.5),fast*step(.07,r3)); float idle=(.42*F.wob(t*.23+q*3)+.10*F.wob(t*.9+q)); float look=lerp(idle,a,near*care);
float burst=smoothstep(.72,.86,sin(t*.31+q*3)), on=saturate(near*1.5)*max(fast*smoothstep(-.75,-.35,sin(t*.57+q*5)),burst*.85); float gl=UV2.x, gr=UV2.y;
if(Kind>.5&&Kind<1.5){ float k=.5-.5*cos(Time*(10.5+6*r3)+q); float open=lerp(.10+.03*F.wob(t),(.24+.22*r4)*k,on); p=F.turn(p,ElbL,float3(0,0,1),-open*gl); p=F.turn(p,ElbR,float3(0,0,1),open*gr); }
else if(Kind>1.5&&Kind<2.5){ float w=sin(Time*(3.6+3.2*r2)+q); p=F.turn(p,ElbR,float3(1,0,0),((.20+.16*r4)*w*on-.10*on+.05*F.wob(t+q)-.34*(1-on))*gr); p=F.turn(p,ElbR,float3(0,1,0),.16*(1-on)*gr); }
else if(Kind>4.5&&Kind<5.5){ float w=Time*(5+3*r2)+q; p=F.turn(p,ElbR,float3(0,1,0),(.20*sin(w)*on+.34*(1-on)+.04*F.wob(t))*gr); p=F.turn(p,ElbL,float3(0,1,0),(.20*sin(w+.5)*on+.30*(1-on)+.04*F.wob(t*1.1+2))*gl); }
else if(Kind>5.5&&Kind<6.5){ float w=sin(Time*(6+2.5*r2)+q); p=F.turn(p,ElbR,float3(0,1,0),(lerp(1.0,.16+.34*w,on)+.04*F.wob(t))*gr); }
else if(Kind>6.5){ float sip=smoothstep(.35,.72,sin(t*.43+q)); p=F.turn(p,ElbR,float3(0,1,0),(.62*(1-sip)+.02*F.wob(t))*gr); }
else if(Kind>2.5){ float talk=smoothstep(-.1,.4,sin(t*.41+q*2)); p=F.turn(p,ElbR,float3(0,1,0),(.035*F.wob(t*.8+q)+.13*talk*F.wob(t*2.9)*step(Kind,3.5)*step(.1,ChestBy)*step(.5,HeadBy))*gr); p=F.turn(p,ElbL,float3(0,1,0),.035*F.wob(t*.7+q*2)*gl); }
float breathe=sin(t*1.45+q)*.5+.5; p.x+=.45*breathe*UV1.x*saturate(1-abs(p.z-Neck.z+24)/22)*(1-UV1.y);
float slow=lerp(.35,1,up), nod=smoothstep(.25,.6,sin(t*.27+q*1.7+4)), lean=smoothstep(.45,.85,sin(t*.21+q*2.3))*up*big;
p=F.turn(p,Neck,float3(0,0,1),look*HeadBy*UV1.y); p=F.turn(p,Neck,float3(0,1,0),(.05*F.wob(t*.5+q*2)-.03+.055*nod*sin(t*3.3))*UV1.y); p=F.turn(p,Neck,float3(1,0,0),(.07*F.wob(t*.29+q*4)*step(.3,HeadBy))*UV1.y);
p=F.turn(p,float3(Hip.x,Hip.y,0),float3(0,0,1),look*ChestBy*UV1.x); p=F.turn(p,Hip,float3(0,1,0),.085*lean*UV1.x); p=F.turn(p,Hip,float3(1,0,0),(.050*lean*clamp(look*4,-1,1)+.028*F.wob(t*.39+q*2))*UV1.x*up);
// knees: cold feet, or a tune in the head; hops of those who cheer
float bob=smoothstep(.55,.8,sin(t*.19+q*4.1+2))*up*(.5-.5*cos(t*(4.5+2*r2)))*big; p.z-=1.5*bob*smoothstep(8,75,LP.z); p.x+=3.2*bob*exp(-pow((LP.z-50)/20,2));
if(Kind>4.5&&Kind<5.5){ float w=sin(Time*(5+3*r2)+q); p.z+=5*on*max(w,0)*step(.3,r4); }
float h=saturate(p.z/170); p.y+=(1.9*big)*slow*F.wob(t*.47+q)*h*h; p.x+=1.2*slow*F.wob(t*.36+q*1.7)*h*h;
float3 o=(p-LP)*sz*still; o.y*=m; return float3(o.x*cy-o.y*sy,o.x*sy+o.y*cy,o.z);
"""

LOOK = r"""
struct Fn { float3 h3(float3 p){ p=frac(p*float3(.1031,.1030,.0973)); p+=dot(p,p.yxz+33.33); return frac((p.xxy+p.yxx)*p.zyx); }
 float3 vn3(float3 p){ float3 i=floor(p), f=frac(p); f=f*f*(3-2*f); float3 r=0; [unroll] for(int k=0;k<8;k++){ float3 o=float3(k&1,(k>>1)&1,k>>2); float3 w=lerp(1-f,f,o); r+=h3(i+o)*w.x*w.y*w.z; } return r*2-1; } };
Fn F; int id=(int)floor(UV0.y); float3 c=VC.rgb, p=LP*.01; float gF=max(length(ddx(p)),length(ddy(p))); bool cloth=id>=2;
if(id==2) c*=ColA; else if(id==3) c*=ColB; else if(id==4) c*=ColC; else if(id==5) c*=ColD;
Rgh=UV0.x; Spc=id==1?.42:cloth?.28:.40; Occ=lerp(.40,1,VA); Bmp=0;
if(cloth){ float n=saturate(1.4-gF*900); if(n>0) { float3 g=F.vn3(p*float3(420,420,300)); Bmp=g*.11*n; c*=1+.10*g.x*n; } float3 m=F.vn3(p*9+Rnd*17); c*=1+.06*m.x; if(id==4){ float mud=saturate((.34-p.z)*2.2)*saturate(m.y*.6+.55)*Dirt; c=lerp(c,float3(.16,.125,.085),mud*.55); } }
if(id==1) c*=lerp(.68,.80,Rnd);
if(id==0&&p.z<.16){ float mud=saturate((.13-p.z)*7)*saturate(F.vn3(p*23+Rnd*9).x*.7+.6)*Dirt; c=lerp(c,lerp(float3(.15,.115,.08),float3(.75,.79,.85),Snow),mud); Rgh=lerp(Rgh,.92,mud); }
// rain: darker and glossier, most on what faces up
{ float up=saturate(NW.z*.7+.45)*Wet; c*=lerp(1,id==1?.92:.62,up); Rgh=lerp(Rgh,Rgh*(id==1?.65:.50),up); }
return max(c,.002);
"""


def scalar(m, y, n, v):
    return node(m, unreal.MaterialExpressionScalarParameter, -1300, y, parameter_name=n, default_value=v)


def vector(m, y, n, v=(0, 0, 0, 0)):
    return node(m, unreal.MaterialExpressionVectorParameter, -1500, y, parameter_name=n, default_value=unreal.LinearColor(*v))


def material():
    m = fresh("M_People")
    m.set_editor_property("tangent_space_normal", False)
    m.set_editor_property("two_sided", True)
    M.set_material_usage(m, unreal.MaterialUsage.MATUSAGE_NANITE)
    M.set_material_usage(m, unreal.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
    lp = node(m, unreal.MaterialExpressionLocalPosition, -1300, 0, included_offsets=unreal.PositionIncludedOffsets.EXCLUDE_OFFSETS)
    wp = node(m, unreal.MaterialExpressionWorldPosition, -1500, 80, world_position_shader_offset=unreal.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)
    wt = node(m, unreal.MaterialExpressionTruncateLWC, -1300, 80)
    cp = node(m, unreal.MaterialExpressionCameraPositionWS, -1500, 160)
    ct = node(m, unreal.MaterialExpressionTruncateLWC, -1300, 160)
    M.connect_material_expressions(wp, "", wt, ""), M.connect_material_expressions(cp, "", ct, "")
    vc = node(m, unreal.MaterialExpressionVertexColor, -1300, 240)
    uv = [node(m, unreal.MaterialExpressionTextureCoordinate, -1300, 400 + 70 * i, coordinate_index=i) for i in range(3)]
    cd = [node(m, unreal.MaterialExpressionPerInstanceCustomData, -1700, 70 * i, data_index=i, const_default_value=.3 if i < 12 else 0.) for i in range(15)]
    three = [custom(m, -1500, 700 + 150 * k, "return float3(R,G,B);", [(n, cd[3 * k + i], "") for i, n in enumerate("RGB")], []) for k in range(4)]
    nw = node(m, unreal.MaterialExpressionVertexNormalWS, -1300, 620)
    wet, snow, dirt = scalar(m, 1400, "Wet", 0), scalar(m, 1470, "Snow", 0), scalar(m, 1540, "Dirt", 1)
    c = custom(m, -600, 0, LOOK, [("LP", lp, ""), ("VC", vc, ""), ("VA", vc, "A"), ("UV0", uv[0], ""), ("NW", nw, ""), ("Rnd", cd[12], ""), ("Wet", wet, ""), ("Snow", snow, ""), ("Dirt", dirt, "")] + [(n, three[k], "") for k, n in enumerate(("ColA", "ColB", "ColC", "ColD"))],
               [("Rgh", F1), ("Spc", F1), ("Occ", F1), ("Bmp", F3)])
    M.connect_material_property(c, "", P.MP_BASE_COLOR)
    for pin, prop in (("Rgh", P.MP_ROUGHNESS), ("Spc", P.MP_SPECULAR), ("Occ", P.MP_AMBIENT_OCCLUSION)):
        if not M.connect_material_property(c, pin, prop):
            raise RuntimeError("no output " + pin)
    ts = node(m, unreal.MaterialExpressionTwoSidedSign, -600, 420)
    M.connect_material_property(custom(m, -300, 400, "return normalize(normalize(N)*S*(Size<0?-1:1)+B);", [("N", nw, ""), ("S", ts, ""), ("Size", cd[14], ""), ("B", c, "Bmp")], []), "", P.MP_NORMAL)
    car = vector(m, 2100, "Car")
    tm = node(m, unreal.MaterialExpressionTime, -1300, 1700)
    mv = custom(m, -600, 1700, MOVE, [("LP", lp, ""), ("WP", wt, ""), ("Cam", ct, ""), ("UV1", uv[1], ""), ("UV2", uv[2], ""), ("Rnd", cd[12], ""), ("Face", cd[13], ""), ("Time", tm, ""), ("Car", car, "RGBA"), ("Size", cd[14], ""), ("Kind", scalar(m, 1780, "Kind", 0), ""),
                                    ("HeadBy", scalar(m, 1850, "HeadBy", .62), ""), ("ChestBy", scalar(m, 1920, "ChestBy", .26), ""), ("ElbL", vector(m, 2300, "ElbowL"), ""), ("ElbR", vector(m, 2500, "ElbowR"), ""), ("Neck", vector(m, 2700, "Neck", (0, 0, 150, 0)), ""), ("Hip", vector(m, 2900, "Hip"), "")], [])
    M.connect_material_property(mv, "", P.MP_WORLD_POSITION_OFFSET)
    M.recompile_material(m)
    LIB.save_loaded_asset(m)
    return m


# Barrier tape: red and white, thin enough to let some light through.
def tape():
    m = fresh("M_Tape")
    m.set_editor_property("two_sided", True)
    uv, vc = node(m, unreal.MaterialExpressionTextureCoordinate, -900, 0, coordinate_index=0), node(m, unreal.MaterialExpressionVertexColor, -900, 150)
    c = custom(m, -500, 0, "if(VC.a<.5) return VC.rgb; float s=frac(UV.x*2.0+UV.y*.45), w=max(fwidth(UV.x*2.0),.001); float r=saturate((abs(s-.5)-.25)/w+.5); return lerp(float3(.52,.030,.022),float3(.62,.62,.60),lerp(r,.5,saturate(w*1.5-.5)));", [("UV", uv, ""), ("VC", vc, ""), ("VCa", vc, "A")], [])
    c.set_editor_property("code", c.get_editor_property("code").replace("VC.a", "VCa"))
    M.connect_material_property(c, "", P.MP_BASE_COLOR)
    M.connect_material_property(node(m, unreal.MaterialExpressionConstant, -500, 200, r=.42), "", P.MP_ROUGHNESS)
    M.recompile_material(m)
    LIB.save_loaded_asset(m)


def bring(name, parent):
    path = f"{OUT}/{name}"
    t = unreal.AssetImportTask()
    t.filename, t.destination_path, t.automated, t.replace_existing = f"{SRC}/{name}.glb", TMP, True, True
    if LIB.does_directory_exist(TMP):
        LIB.delete_directory(TMP)
    TOOLS.import_asset_tasks([t])
    for a in LIB.list_assets(TMP):
        o = unreal.load_asset(a)
        if isinstance(o, unreal.StaticMesh):
            if LIB.does_asset_exist(path):
                LIB.delete_asset(path)
            LIB.rename_asset(a.split(".")[0], path)
    LIB.delete_directory(TMP)
    fact = json.load(open(f"{SRC}/{name}.json"))
    mi = unreal.load_asset(f"{OUT}/MI_{name}") if LIB.does_asset_exist(f"{OUT}/MI_{name}") else TOOLS.create_asset("MI_" + name, OUT, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    M.set_material_instance_parent(mi, parent)
    for n, k in (("Kind", "kind"), ("HeadBy", "head"), ("ChestBy", "chest")):
        if k in fact:
            M.set_material_instance_scalar_parameter_value(mi, n, fact[k])
    for n, k in (("ElbowL", "elbowL"), ("ElbowR", "elbowR"), ("Neck", "neck"), ("Hip", "hip")):
        if k in fact:
            M.set_material_instance_vector_parameter_value(mi, n, unreal.LinearColor(*fact[k], 0))
    LIB.save_loaded_asset(mi)
    s = unreal.load_asset(path)
    n = s.get_editor_property("nanite_settings")
    n.enabled, n.position_precision = True, 5
    n.keep_percent_triangles = min(1.0, 60000 / max(1, s.get_num_triangles(0)))
    n.fallback_target, n.fallback_percent_triangles = unreal.NaniteFallbackTarget.PERCENT_TRIANGLES, .04       # what reflections see
    s.set_editor_property("nanite_settings", n)
    s.set_material(0, mi)
    LIB.save_loaded_asset(s)
    b = s.get_bounding_box()
    unreal.log(f"PERSON {name} {s.get_num_triangles(0)} x {b.min.x:.0f}..{b.max.x:.0f} y {b.min.y:.0f}..{b.max.y:.0f} z {b.min.z:.0f}..{b.max.z:.0f}")


if ONLY in ("", "material", "tape"):
    tape()
    main = material()
if ONLY not in ("material", "tape"):
    main = unreal.load_asset(OUT + "/M_People")
    for f in sorted(os.listdir(SRC)):
        if f.endswith(".glb") and (not ONLY or f[:-4] in ONLY.split(",")):
            bring(f[:-4], main)
