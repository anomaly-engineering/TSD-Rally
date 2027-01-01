# Materials for the night (run inside the Unreal editor, after rain.py). Safe to run again. The game side is Source/TSDRally/RallyNight.cpp.
import unreal

M = unreal.MaterialEditingLibrary
LIB = unreal.EditorAssetLibrary
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()
P = unreal.MaterialProperty
OUT = "/Game/Rally/Materials"
F1, F3 = unreal.CustomMaterialOutputType.CMOT_FLOAT1, unreal.CustomMaterialOutputType.CMOT_FLOAT3


def fresh(name):
    path = f"{OUT}/{name}"
    if LIB.does_asset_exist(path):
        a = unreal.load_asset(path)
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


def scalar(m, y, n, v):
    return node(m, unreal.MaterialExpressionScalarParameter, -1200, y, parameter_name=n, default_value=v)


def vector(m, y, n, *v):
    return node(m, unreal.MaterialExpressionVectorParameter, -1200, y, parameter_name=n, default_value=unreal.LinearColor(*v))


def plain(cls, m, y):
    """A world position in single precision."""
    e = node(m, cls, -1500, y)
    t = node(m, unreal.MaterialExpressionTruncateLWC, -1300, y)
    link(e, "", t, "")
    return t


def out(c, pin, prop):
    if not M.connect_material_property(c, pin, prop):
        raise RuntimeError("no output " + pin)


def done(m):
    M.recompile_material(m)
    LIB.save_loaded_asset(m)


# ---------------------------------------------------------------- a clear night: stars, a faint Milky Way, thin drifting cloud and the moon. Lum is the brightness overhead, everything else hangs on it.
# A star is never smaller than a pixel and a half and gives up brightness for it, so that none flickers while the camera moves.
SKY = r"""
struct Fn { float h(float2 p){ p=frac(p*float2(.1031,.1030)); p+=dot(p,p.yx+33.33); return frac((p.x+p.y)*p.x); }
 float3 h3(float2 p){ float3 q=frac(p.xyx*float3(.1031,.1030,.0973)); q+=dot(q,q.yxz+33.33); return frac((q.xxy+q.yzz)*q.zyx); }
 float n(float2 p){ float2 i=floor(p), f=frac(p); f=f*f*(3-2*f); return lerp(lerp(h(i),h(i+float2(1,0)),f.x),lerp(h(i+float2(0,1)),h(i+float2(1,1)),f.x),f.y); }
 float fbm(float2 p){ return n(p)*.5+n(p*2.03+7.1)*.26+n(p*4.1+3.7)*.15+n(p*8.3+1.9)*.09; }
 float3 stars(float3 d,float cells,float many,float g){ float3 a=abs(d); float2 u; float face; if(a.z>a.x&&a.z>a.y){ u=d.xy/a.z; face=d.z>0?1:2; } else if(a.x>a.y){ u=d.yz/a.x; face=d.x>0?3:4; } else { u=d.xz/a.y; face=d.y>0?5:6; }
  u*=cells; float2 i=floor(u), f=u-i; float3 r=h3(i+face*71.7); if(r.z>many) return 0; float b=pow(r.z/many,7)*.94+.06, w0=.00055, w=max(w0,g*1.1); float2 c=.25+.5*r.xy; float l=length(f-c)/cells/w; float t=h(i+face*13.1);
  return exp(-l*l*1.6)*b*min(1,w0*w0/(w*w)*3)*lerp(float3(1,.80,.62),float3(.72,.84,1),t); } };
Fn F; float3 d=normalize(WP-Cam), m=normalize(Moon); float e=saturate(d.z), g=max(length(ddx(d)),length(ddy(d)));
float2 q=d.xy/(e+.16)*.9+Time*float2(.0025,.0014); float cl=smoothstep(.50,.80,F.fbm(q*1.1+F.fbm(q*.7)*1.1)), up=smoothstep(.0,.30,e); cl*=smoothstep(.02,.22,e);
float ang=acos(clamp(dot(d,m),-1,1)), halo=exp(-ang*9)*.9+exp(-ang*2.2)*.55;
float3 c=Tint.rgb*Lum*lerp(1.75,.80,pow(e,.45)); // paler towards the horizon
float band=dot(d,normalize(float3(.55,-.62,.56))), mw=exp(-band*band*26)*(.35+.9*F.fbm(d.xy*5+d.z*3)); c+=float3(.80,.84,1)*Lum*.55*mw*up*(1-cl);
c+=(F.stars(d,46,.055,g)*190+F.stars(d.yzx,90,.11,g)*36)*Lum*up*(1-.94*cl);
c=lerp(c,Tint.rgb*Lum*(.9+5*halo),cl*.62); c+=float3(.80,.90,1)*Lum*halo*1.5;
float2 f=float2(dot(d-m,normalize(cross(m,float3(0,0,1)))),d.z-m.z)/.0062; float disc=1-smoothstep(1-g/.0062,1+g/.0062,ang/.0062);
c+=disc*Lum*float3(1,.97,.90)*240*(.72+.42*smoothstep(.35,.62,F.fbm(f*1.5+4)))*(1-.55*cl);
return c;
"""


def sky():
    m = fresh("M_NightSky")
    m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    m.set_editor_property("two_sided", True)
    m.set_editor_property("is_sky", True)
    c = custom(m, -400, 0, SKY, [("WP", plain(unreal.MaterialExpressionWorldPosition, m, 0), ""), ("Cam", plain(unreal.MaterialExpressionCameraPositionWS, m, 150), ""), ("Time", node(m, unreal.MaterialExpressionTime, -1200, 300), ""), ("Tint", vector(m, 400, "Tint", .62, .78, 1, 1), ""), ("Lum", scalar(m, 600, "Lum", .045), ""), ("Moon", vector(m, 700, "Moon", .5, .5, .7, 0), "")], [], F3)
    out(c, "", P.MP_EMISSIVE_COLOR)
    done(m)


# ---------------------------------------------------------------- what Kind (custom primitive data 0) says: 0 a marker post with a reflector, 1 a dark mast, 2 a work lamp, 3 the glowing middle of a headlight.
# A reflector throws the light back to where it came from, which no ordinary material does; so its glow is worked out from the place, aim and colour of the car's long beam.
POST = r"""
Rgh=.55; Emi=0; if(Kind>2.5){ Emi=LampC*40; return .5; } if(Kind>1.5){ bool face=LP.x>49; Emi=face?Panel*float3(1,.90,.74):0; return .05; } if(Kind>.5){ Rgh=.6; return .035; }
float h=LP.z+50; bool band=h>70&&h<93; bool red=band&&frac((h-70)/23*1.5+.01)<.667; float3 c=band?(red?float3(.55,.025,.015):float3(.72,.72,.70)):h>66?.02:float3(.50,.50,.48);
if(band){ float3 v=WP-LampP; float d=length(v)*.01, a=dot(v/max(d*100,1),LampF); float cone=smoothstep(.94,.995,a)+.10*smoothstep(.45,.95,a); Emi=(red?float3(1,.045,.02):float3(1,.95,.85))*LampC*3.4*cone/(1+d*d/3600); Rgh=.3; }
return c;
"""


def post():
    m = fresh("M_NightPost")
    for u in (unreal.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES, unreal.MaterialUsage.MATUSAGE_NANITE):
        M.set_material_usage(m, u)
    lp = node(m, unreal.MaterialExpressionLocalPosition, -1200, 0, included_offsets=unreal.PositionIncludedOffsets.EXCLUDE_OFFSETS)
    kind = node(m, unreal.MaterialExpressionScalarParameter, -1200, 100, parameter_name="Kind", default_value=0.0, use_custom_primitive_data=True, primitive_data_index=0)
    c = custom(m, -400, 0, POST, [("LP", lp, ""), ("Kind", kind, ""), ("WP", plain(unreal.MaterialExpressionWorldPosition, m, 200), ""), ("LampP", vector(m, 300, "LampP", 0, 0, 0, 0), ""), ("LampF", vector(m, 500, "LampF", 1, 0, 0, 0), ""), ("LampC", vector(m, 700, "LampC", 1, 1, 1, 1), ""), ("Panel", scalar(m, 900, "Panel", 60), "")], [("Rgh", F1), ("Emi", F3)], F3)
    out(c, "", P.MP_BASE_COLOR)
    out(c, "Rgh", P.MP_ROUGHNESS)
    out(c, "Emi", P.MP_EMISSIVE_COLOR)
    done(m)


sky()
post()
unreal.log("NIGHT materials done")
