# Materials for wet weather (run inside the Unreal editor, after materials.py). Safe to run again. The game side is Source/TSDRally/RallyRain.cpp.
import os

M = unreal.MaterialEditingLibrary
LIB = unreal.EditorAssetLibrary
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()
P = unreal.MaterialProperty
OUT = "/Game/Rally/Materials"
F1, F2, F3 = (getattr(unreal.CustomMaterialOutputType, "CMOT_FLOAT" + n) for n in "123")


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


def plain(cls, m, y, pre=True):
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


# ---------------------------------------------------------------- a closed grey sky
OVERCAST = r"""
struct Fn { float h(float2 p){ p=frac(p*float2(.1031,.1030)); p+=dot(p,p.yx+33.33); return frac((p.x+p.y)*p.x); }
 float n(float2 p){ float2 i=floor(p), f=frac(p); f=f*f*(3-2*f); return lerp(lerp(h(i),h(i+float2(1,0)),f.x),lerp(h(i+float2(0,1)),h(i+float2(1,1)),f.x),f.y); }
 float fbm(float2 p){ return n(p)*.5+n(p*2.03+7.1)*.26+n(p*4.1+3.7)*.15+n(p*8.3+1.9)*.09; } };
Fn F; float3 d=normalize(WP-Cam); float e=saturate(d.z); float2 q=d.xy/(e+.16)*.9+Time*float2(.006,.003);
float k=F.fbm(q+F.fbm(q*.6)*1.3), soft=smoothstep(.02,.40,e); // ragged low cloud under an even grey; it melts into the mist at the horizon
return Tint.rgb*Lum*lerp(.80,1,smoothstep(0,.7,e))*(1+(k-.5)*.85*soft);
"""


def overcast():
    m = fresh("M_Overcast")
    m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    m.set_editor_property("two_sided", True)
    m.set_editor_property("is_sky", True)
    c = custom(m, -400, 0, OVERCAST, [("WP", plain(unreal.MaterialExpressionWorldPosition, m, 0), ""), ("Cam", plain(unreal.MaterialExpressionCameraPositionWS, m, 150), ""), ("Time", node(m, unreal.MaterialExpressionTime, -1200, 300), ""), ("Tint", vector(m, 400, "Tint", .93, .97, 1, 1), ""), ("Lum", scalar(m, 600, "Lum", 2500), "")], [], F3)
    out(c, "", P.MP_EMISSIVE_COLOR)
    done(m)


# ---------------------------------------------------------------- falling rain and snow: a box of thin cards that goes with the camera, moved entirely by the graphics card
FALL = r"""
// Off: how far the air has moved against the camera, in boxes. The points stay put in the world, and whatever leaves the box on one side comes in on the other.
float B=1400*Size; float3 r=(frac(LP/1400+.5+Off)-.5)*B; r+=sin(Time*(1+R.x)*float3(1.1,.9,.7)+R.y*float3(40,23,31))*float3(14,14,5)*Flake;
float3 s=Rel*(.75+.5*R.x); float L=length(s); float3 d=L>.01&&Flake<.5?s/L:float3(0,0,1); float dist=length(r);
float w=max(lerp(.12+.09*R.y,.40+.65*R.y,Flake)*Wide,dist*Px); if(Flake>=.5) L=2*w; // half the width; never thinner than a pixel, the opacity makes up for it
float3 side=cross(r,d); side/=max(length(side),1e-3);
[unroll] for(int k=-1;k<=1;k++){ float3 q=r+d*L*.5*k-CarP; if(abs(dot(q,CarF))<LenF&&abs(dot(q,CarU))<LenU&&abs(dot(q,cross(CarF,CarU)))<LenS) return -LP; } // none inside the car
return r+side*(C.x-.5)*2*w+d*(C.y-.5)*L-LP;
"""
STREAK = r"""
float3 v=WP-Cam; float dist=length(v), B=1400*Size, L=length(Rel); float w0=lerp(.16,.72,Flake)*Wide, thin=saturate(w0/max(w0,dist*Px)); float2 q=C*2-1;
float line1=(1-q.x*q.x)*pow(saturate(1-q.y*q.y),.6), dot1=1-smoothstep(.35,1,length(q));
float a=Flake>.5?dot1:line1*.50*rcp(1+L/330); return saturate(a*thin*Str*smoothstep(35,120,dist)*(1-smoothstep(.34,.49,dist/B)));
"""


def rain():
    m = fresh("M_Rain")
    m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    m.set_editor_property("translucency_lighting_mode", unreal.TranslucencyLightingMode.TLM_VOLUMETRIC_NON_DIRECTIONAL)
    m.set_editor_property("two_sided", True)
    m.set_editor_property("enable_responsive_aa", True)  # else the smoothing over time wipes out what is only there for one frame
    lp = node(m, unreal.MaterialExpressionLocalPosition, -1200, -200, included_offsets=unreal.PositionIncludedOffsets.EXCLUDE_OFFSETS)
    uv, rnd = (node(m, unreal.MaterialExpressionTextureCoordinate, -1200, -100 + 60 * i, coordinate_index=i) for i in (0, 1))
    off, rel, cp, cf, cu = (vector(m, 100 + 200 * i, n, 0, 0, 0, 0) for i, n in enumerate(("Off", "Rel", "CarP", "CarF", "CarU")))
    size, wide, strong, px = (scalar(m, 1200 + 80 * i, n, v) for i, (n, v) in enumerate((("Size", 1), ("Wide", 1), ("Strength", 1), ("Px", .0004))))
    both = [("C", uv, ""), ("Rel", rel, ""), ("Flake", off, "A"), ("Px", px, ""), ("Size", size, ""), ("Wide", wide, "")]
    w = custom(m, -400, 600, FALL, both + [("LP", lp, ""), ("R", rnd, ""), ("Off", off, ""), ("CarP", cp, ""), ("CarF", cf, ""), ("CarU", cu, ""), ("LenS", cp, "A"), ("LenF", cf, "A"), ("LenU", cu, "A"), ("Time", node(m, unreal.MaterialExpressionTime, -1200, 1600), "")], [], F3)
    out(w, "", P.MP_WORLD_POSITION_OFFSET)
    a = custom(m, -400, 0, STREAK, both + [("Str", strong, ""), ("WP", plain(unreal.MaterialExpressionWorldPosition, m, 0), ""), ("Cam", plain(unreal.MaterialExpressionCameraPositionWS, m, 150), "")], [], F1)
    out(a, "", P.MP_OPACITY)
    out(node(m, unreal.MaterialExpressionConstant3Vector, -400, 200, constant=unreal.LinearColor(.86, .90, .94, 1)), "", P.MP_BASE_COLOR)
    out(node(m, unreal.MaterialExpressionConstant, -400, 400, r=1.0), "", P.MP_ROUGHNESS)
    out(scalar(m, 1700, "Glow", 0), "", P.MP_EMISSIVE_COLOR)  # snowflakes catch the light of the whole sky
    done(m)


# ---------------------------------------------------------------- where a drop hits the road: a few droplets thrown up
SPLASH = r"""
float2 p=float2(UV.x*2-1,1-UV.y); float m=0; [unroll] for(int k=0;k<7;k++){ float3 h=frac(sin(float3(1.7,3.1,5.3)*(k+1)+Seed*float3(91.7,47.3,63.9))*float3(43758.5,22578.1,19642.3));
 float2 q=float2((h.x-.5)*1.7*Age,(.75+.85*h.y)*2.1*Age-(2.3+.6*h.z)*Age*Age+.03); float r=(.075+.085*h.z)*(1-.4*Age); m=max(m,1-smoothstep(r*.4,r,length(p-q))); }
float crown=(1-smoothstep(.04,.16,abs(length(float2(p.x,p.y*2.6))-.10-.9*Age)))*saturate(1-Age*3.2)*.6; return max(m*(1-Age*Age),crown)*Str;
"""


def splash():
    m = fresh("M_Splash")
    m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    m.set_editor_property("translucency_lighting_mode", unreal.TranslucencyLightingMode.TLM_VOLUMETRIC_NON_DIRECTIONAL)
    m.set_editor_property("two_sided", True)
    m.set_editor_property("used_with_instanced_static_meshes", True)
    m.set_editor_property("enable_responsive_aa", True)
    age, seed, strong = (node(m, unreal.MaterialExpressionPerInstanceCustomData, -900, 100 * i, data_index=i, const_default_value=0.0) for i in range(3))
    a = custom(m, -500, 0, SPLASH, [("UV", node(m, unreal.MaterialExpressionTextureCoordinate, -900, 400), ""), ("Age", age, ""), ("Seed", seed, ""), ("Str", strong, "")], [], F1)
    out(a, "", P.MP_OPACITY)
    out(node(m, unreal.MaterialExpressionConstant3Vector, -400, 200, constant=unreal.LinearColor(.84, .88, .92, 1)), "", P.MP_BASE_COLOR)
    out(node(m, unreal.MaterialExpressionConstant, -400, 400, r=1.0), "", P.MP_ROUGHNESS)
    done(m)


# ---------------------------------------------------------------- water on the windows, seen from inside: the panes drawn once more. Each drop is a small lens that shows the view upside down.
# In two layers: M_RainGlass bends the view; M_RainGlassTop shades the drops after the motion blur, which would otherwise wipe them away with the road behind them.
# Vertex data as in cars_auto.py: UV1.y says which pane, 10 the windscreen, 12 to 15 the side windows.
DROPS = r"""
struct Fn { float3 h(float2 p){ float3 q=frac(p.xyx*float3(.1031,.1030,.0973)); q+=dot(q,q.yxz+33.33); return frac((q.xxy+q.yzz)*q.zyx); }
 // drops that sit still, grow and are washed away
 float3 bead(float2 u,float cell,float t,float many){ u/=cell; float2 i=floor(u), f=u-i-.5; float3 a=h(i), b=h(i+57.3); float ph=frac(t*(.04+.10*b.x)+b.y); if(b.z>many) return 0; float r=(.10+.26*a.z*a.z)*smoothstep(0,.04,ph)*(1-smoothstep(.75,1,ph));
  float2 d=f-(a.xy-.5)*.55; d.x*=1+.35*(b.x-.5); d+=.035*sin(d.yx*8+b.xy*6); float l=length(d)/max(r,.001); float m=1-smoothstep(.72,1,l); return float3(d/max(r,.001)*m,m); }
 // drops that run, each in its own lane, and leave a wet line with small drops behind them
 float3 run(float2 u,float wide,float len,float go,float many){ float lane=floor(u.x/wide); float3 a=h(float2(lane,3.7)); float y=(u.y-go*(.45+1.1*a.x))/len+a.y*31; float j=floor(y); float3 b=h(float2(lane,j)); if(b.z>many) return 0; float f=y-j;
  float wob=(sin(u.y*31+b.x*50)+.6*sin(u.y*73+b.y*50))*.055, x=u.x/wide-lane-.5-(b.x-.5)*.45-wob, dn=(f-.88)*len/wide, r=.11+.09*b.y; float l=length(float2(x,dn*(dn<0?.6:1)))/r; float m=1-smoothstep(.75,1,l); float3 o=float3(x/r*m,dn/r*m,m);
  float gone=saturate(-dn*wide/len); float tw=r*.38*(1-gone), tr=(1-smoothstep(tw*.5,tw,abs(x)))*step(dn,0)*saturate(1-gone*1.25)*(.35+.65*step(.42,h(float2(lane,floor(u.y/.006))).x)); if(m<.01) o=float3(x/max(tw,.01)*tr,0,tr*.75); return o; } };
Fn F; Off2=0; Opa=0; int pc=(int)(U1.y+.1); bool front=pc==10; if(!front&&(pc<12||pc>15)) return 0; if(front?GO.x>.5:pc==12||pc==14?GO.z>.5:GO.y>.5) return 0;
float3 p=float3(LP.y,LP.z,-LP.x)*.01; float2 u=front?float2(p.x+sin(p.y*3)*p.x*.15,p.y*1.75):float2(p.y*.86+p.z*.5,p.z*.86-p.y*.5)*1.6; float t=Time, go=front?Down:Back; // u.y runs the way the water runs; the side windows' water runs back and down
float px=max(length(ddx(u)),length(ddy(u))); float3 d=0, k; float2 n=0; float m=0;
#define ADD(e,size) { k=e; k*=saturate(1.5-px*4/(size)); n=lerp(n,k.xy,step(m,k.z)); m=max(m,k.z); }
ADD(F.bead(u,.0065,t*.8,.75*Many),.002) ADD(F.bead(u+3.3,.013,t,.80*Many),.004) ADD(F.bead(u+7.7,.027,t*.7,.50*Many),.008) ADD(F.run(u,.034,.17,go,.62*Many),.006) ADD(F.run(u+1.9,.052,.31,go*1.35,.42*Many),.008)
float2 s=front?float2(n.x,n.y):float2(0,-n.x); Off2=float2(-s.x,s.y)*.030*saturate(m); float up=s.y; Opa=saturate(m*(.16+.46*smoothstep(.35,1,length(n))))*Near; // the rim of a drop is darkest, its foot is bright with sky
return Lum*lerp(.42,.03,smoothstep(-.75,.35,up));
"""


def drops():
    pane("M_RainGlass", False)
    pane("M_RainGlassTop", True)


def pane(name, top):
    m = fresh(name)
    m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    if top:
        m.set_editor_property("translucency_pass", unreal.MaterialTranslucencyPass.MTP_AFTER_MOTION_BLUR)
    else:
        m.set_editor_property("refraction_method", unreal.RefractionMode.RM_2D_OFFSET)
    m.set_editor_property("two_sided", True)
    lp = node(m, unreal.MaterialExpressionLocalPosition, -1200, 0, included_offsets=unreal.PositionIncludedOffsets.EXCLUDE_OFFSETS)
    go = vector(m, 400, "GlassOut", 0, 0, 0, 0)
    # The late pass does not hide what is behind something else, so the material does.
    near = custom(m, -800, 1100, "return saturate((S-D)*.5+1);", [("S", node(m, unreal.MaterialExpressionSceneDepth, -1200, 1100), ""), ("D", node(m, unreal.MaterialExpressionPixelDepth, -1200, 1200), "")], [], F1)
    c = custom(m, -400, 0, DROPS, [("Near", near, ""), ("LP", lp, ""), ("U1", node(m, unreal.MaterialExpressionTextureCoordinate, -1200, 100, coordinate_index=1), ""), ("Time", node(m, unreal.MaterialExpressionTime, -1200, 200), ""), ("GO", go, ""), ("Down", scalar(m, 700, "Run", 0), ""), ("Back", scalar(m, 780, "RunSide", 0), ""), ("Many", scalar(m, 860, "Many", 1), ""), ("Lum", scalar(m, 940, "Lum", 1000), "")], [("Off2", F2), ("Opa", F1)], F3)
    if top:
        out(c, "", P.MP_EMISSIVE_COLOR)
        out(c, "Opa", P.MP_OPACITY)
    else:
        out(c, "Off2", P.MP_REFRACTION)
        out(node(m, unreal.MaterialExpressionConstant, -400, 400, r=0.0), "", P.MP_OPACITY)
    done(m)


ONLY = globals().get("ONLY", "")
for f in (overcast, rain, splash, drops):
    if not ONLY or ONLY == f.__name__:
        f()
