# Builds the game's materials from the imported scans (run inside the Unreal editor). Safe to run again.
import os

M = unreal.MaterialEditingLibrary
LIB = unreal.EditorAssetLibrary
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()
P = unreal.MaterialProperty
OUT = "/Game/Rally/Materials"


def fresh(name, cls=unreal.Material, factory=unreal.MaterialFactoryNew, folder=OUT):
    path = f"{folder}/{name}"
    if LIB.does_asset_exist(path):
        a = unreal.load_asset(path)
        if cls is unreal.Material:
            M.delete_all_material_expressions(a)
        return a
    return TOOLS.create_asset(name, folder, cls, factory())


def node(m, cls, x, y, **props):
    e = M.create_material_expression(m, cls, x, y)
    for k, v in props.items():
        e.set_editor_property(k, v)
    return e


def custom(m, x, y, code, inputs, outputs, kind=unreal.CustomMaterialOutputType.CMOT_FLOAT3):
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
            raise RuntimeError(f"could not connect {n}")
    return c


# ---------------------------------------------------------------- ground: road and land share one material
GROUND = r"""
struct Fn {
  float H(float2 p){ p=frac(p*float2(.1031,.1030)); p+=dot(p,p.yx+33.33); return frac((p.x+p.y)*p.x); }
  float N(float2 p){ float2 i=floor(p), f=frac(p); f=f*f*(3-2*f); return lerp(lerp(H(i),H(i+float2(1,0)),f.x),lerp(H(i+float2(0,1)),H(i+float2(1,1)),f.x),f.y); }
  float2 R(float2 p,float a){ float s,c; sincos(a,s,c); return float2(p.x*c-p.y*s,p.x*s+p.y*c); }
};
struct Layer { float3 C; float3 T; float3 A; };
struct Lk {
  SamplerState S; float2 W, Dx, Dy; Fn F;
  // One scan, laid twice at different turns and sizes and mixed in patches, so that no repeat shows.
  Layer Get(Texture2D c, Texture2D n, Texture2D a, float size, float mixes) {
    Layer o; float2 u=W/size; float2 dx=Dx/size, dy=Dy/size; o.C=c.SampleGrad(S,u,dx,dy).rgb; float2 t=n.SampleGrad(S,u,dx,dy).rg*2-1; o.A=a.SampleGrad(S,u,dx,dy).rgb;
    if (mixes>0) { float w=smoothstep(.35,.65,F.N(W/size*.37+7.3)*.75+F.N(W/size*1.9)*.25)*mixes; float ang=2.1; float2 v=F.R(W,ang)/(size*1.37)+.37, vx=F.R(Dx,ang)/(size*1.37), vy=F.R(Dy,ang)/(size*1.37);
      o.C=lerp(o.C,c.SampleGrad(S,v,vx,vy).rgb,w); t=lerp(t,F.R(n.SampleGrad(S,v,vx,vy).rg*2-1,-ang),w); o.A=lerp(o.A,a.SampleGrad(S,v,vx,vy).rgb,w); }
    o.T=float3(t,sqrt(saturate(1-dot(t,t)))); return o; }
  Layer Mix(Layer a, Layer b, float w){ Layer o; o.C=lerp(a.C,b.C,w); o.T=lerp(a.T,b.T,w); o.A=lerp(a.A,b.A,w); return o; }
};
Lk L; L.S=View.MaterialTextureBilinearWrapedSampler; L.W=WP.xy*.01; L.Dx=ddx(L.W); L.Dy=ddy(L.W);
float2 W=L.W; float Snow=saturate(VC.r), Tar=saturate(VC.g), Off=saturate(VC.b), Tr=saturate(VCa); float Dist=length(WP-Cam)*.01;
float big=L.F.N(W/37)*.6+L.F.N(W/11)*.4, mid=L.F.N(W/3.1), fine=L.F.N(W/.55);
Layer g; g.C=0; g.T=float3(0,0,1); g.A=float3(1,.9,0);
[branch] if (Off<.999) {
  Layer r=L.Get(GrC,GrN,GrA,2.3,1), k=L.Get(GfC,GfN,GfA,1.9,1);
  // The scans are dry southern ground; these grade them to a northern forest.
  float rl=dot(r.C,float3(.3,.59,.11)); r.C=lerp(r.C,rl*float3(1.14,.98,.82),.72)*1.02; k.C*=float3(.40,.37,.335);
  float loose=saturate((1-Tr)*1.25-.30+(mid-.5)*.8); g=L.Mix(r,k,loose*.8);
  g.C*=lerp(1,.72,Tr*.9)*lerp(.86,1.12,big); g.A.g=saturate(g.A.g*lerp(1,.86,Tr)); g.T.xy*=lerp(1.25,.7,Tr);
  [branch] if (Tar>.001) { Layer t=L.Get(AsC,AsN,AsA,3.1,1); float dirt=saturate(.55*smoothstep(.55,.9,mid*.6+big*.5)+.55*smoothstep(.0,.35,Off)); t.C=lerp(t.C*lerp(.80,1.05,big)*lerp(1,.80,Tr*.6),g.C,dirt*.45); t.A.g=lerp(t.A.g*lerp(1,.86,Tr),g.A.g,dirt*.6); g=L.Mix(g,t,Tar); }
}
[branch] if (Off>.001) {
  float far=smoothstep(60,240,Dist); Layer f=L.Get(FoC,FoN,FoA,3.2,1), v=L.Get(LgC,LgN,LgA,2.6,1);
  f.C*=float3(.30,.265,.25); { float vl=dot(v.C,float3(.3,.59,.11)); v.C=lerp(v.C*float3(.22,.27,.20),vl*float3(.215,.255,.095),.40)*lerp(.62,1.38,L.F.N(W/.16)*.45+fine*.55); }
  float wood=smoothstep(.36,.66,Wood*.7+(big-.5)*.7+(mid-.5)*.35+.12); Layer o=L.Mix(v,f,wood);
  float3 far3=lerp(float3(.052,.064,.024),float3(.040,.045,.022),wood)*lerp(.8,1.2,big); o.C=lerp(o.C*lerp(.78,1.18,big),far3,far*.75);
  float steep=smoothstep(.80,.62,NW.z+(mid-.5)*.18); [branch] if (steep>.001) { Layer q=L.Get(RoC,RoN,RoA,4.7,1); q.C*=float3(.55,.52,.50); o=L.Mix(o,q,steep); }
  o.A.g=max(o.A.g,.82);
  g=L.Mix(g,o,saturate(Off*1.5-.5+(fine-.5)*.9*step(.001,Off)*step(Off,.999)+.0));
}
[branch] if (Snow>.001) {
  Layer s=L.Get(SnC,SnN,SnA,2.7,1); float ice=Off<.5?Tr:0, packed=saturate(1-Off*2.2);
  s.C=lerp(s.C,s.C*float3(.80,.86,.95),packed*.5); s.C=lerp(float3(.80,.83,.87)*lerp(.92,1.06,big),s.C,.45);
  s.C*=lerp(1,.86+.14*fine,packed); s.A.g=lerp(.62,.50,packed)+.12*(mid-.5); s.T.xy*=lerp(.75,1.3,packed);
  s.C=lerp(s.C,float3(.34,.45,.54)*lerp(.7,1.1,mid),ice); s.A.g=lerp(s.A.g,.10+.10*fine,ice); s.T.xy*=lerp(1,.18,ice); s.A.r=1; s.A.b=0;
  float cover=saturate(Snow*1.7-.35+(g.A.r-.75)*-.6*(1-Snow)); cover*=lerp(1,smoothstep(.52,.70,NW.z+(mid-.5)*.12),Off); g=L.Mix(g,s,cover);
}
g.T.xy*=lerp(1,.35,smoothstep(40,300,Dist)); float3 nn=normalize(NW*g.T.z+float3(g.T.xy,0)); nn=normalize(nn);
Nrm=nn; Rgh=clamp(g.A.g,.05,1); Occ=lerp(1,g.A.r,.85); Spc=lerp(.36,.16,Off*(1-Snow)); { float dull=(1-smoothstep(.3,.6,Snow))*(1-smoothstep(.3,.6,Tar*(1-Off))); Rgh=lerp(Rgh,max(Rgh,.88),dull); Spc=lerp(Spc,.20,dull); } return g.C;
"""


def ground():
    m = fresh("M_Ground")
    m.set_editor_property("tangent_space_normal", False)
    m.set_editor_property("two_sided", False)
    sets = [("Gr", "gravel_road"), ("Gf", "gravel_floor_02"), ("As", "asphalt_02"), ("Fo", "forrest_ground_01"), ("Lg", "leafy_grass"), ("Ro", "rocky_trail"), ("Sn", "snow_02")]
    ins = []
    y = -900
    for short, name in sets:
        for part, suffix, st in (("C", "Diffuse", unreal.MaterialSamplerType.SAMPLERTYPE_COLOR), ("N", "nor_dx", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL), ("A", "arm", unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)):
            t = node(m, unreal.MaterialExpressionTextureObject, -900, y, texture=unreal.load_asset(f"/Game/Scan/Surfaces/{name}/{name}_{suffix}"), sampler_type=st)
            ins.append((short + part, t, ""))
            y += 90
    wp = node(m, unreal.MaterialExpressionWorldPosition, -1300, 0)
    wt = node(m, unreal.MaterialExpressionTruncateLWC, -1100, 0)
    M.connect_material_expressions(wp, "", wt, "")
    cp = node(m, unreal.MaterialExpressionCameraPositionWS, -1300, 120)
    ct = node(m, unreal.MaterialExpressionTruncateLWC, -1100, 120)
    M.connect_material_expressions(cp, "", ct, "")
    vc = node(m, unreal.MaterialExpressionVertexColor, -1300, 240)
    nw = node(m, unreal.MaterialExpressionVertexNormalWS, -1300, 420)
    ins += [("WP", wt, ""), ("Cam", ct, ""), ("VC", vc, ""), ("VCa", vc, "A"), ("Wood", vc, "A"), ("NW", nw, "")]
    f1, f3 = unreal.CustomMaterialOutputType.CMOT_FLOAT1, unreal.CustomMaterialOutputType.CMOT_FLOAT3
    c = custom(m, -300, 0, GROUND, ins, [("Nrm", f3), ("Rgh", f1), ("Occ", f1), ("Spc", f1)])
    M.connect_material_property(c, "", P.MP_BASE_COLOR)
    for pin, prop in (("Nrm", P.MP_NORMAL), ("Rgh", P.MP_ROUGHNESS), ("Occ", P.MP_AMBIENT_OCCLUSION), ("Spc", P.MP_SPECULAR)):
        if not M.connect_material_property(c, pin, prop):
            raise RuntimeError("no output " + pin)
    M.recompile_material(m)
    LIB.save_loaded_asset(m)
    return m


# ---------------------------------------------------------------- plants, wood and stone
PLANT = r"""
float3 c=Col; float g=dot(c,float3(.3,.59,.11)); float v=Rnd; c=lerp(g.xxx,c,Sat); c*=Tint*lerp(.80,1.18,v); c=lerp(c,c*float3(1.16,1.02,.70),saturate(frac(v*7.13)*1.6-.75)*Vary);
float up=saturate(NW.z*1.3-.10); float cover=saturate(Snow*smoothstep(.05,.55,up)*SnowAmt); c=lerp(c,float3(.80,.83,.88),cover); Sub=c*Trans*(1-cover*.6); Rgh=lerp(saturate(Arm.g*1.0),.65,cover); Occ=lerp(Arm.r,1,.25); return c;
"""
WIND = r"""
// The whole plant leans as one piece (its own random number sets its rhythm); waves running through a crown look like liquid.
float t=Time, q=Rnd*6.2832, h=saturate(Height); float gust=.6+.4*sin(t*.31+q*1.7); float a=sin(t*(.75+.25*Rnd)+q), b=sin(t*(.52+.2*Rnd)+q*2.3);
float f=sin(t*2.1+q+dot(WP,float3(.0021,.0017,.0013)))*.08;
return float3(.8*a+f,.45*b-f,0)*gust*h*h*Bend*.4;
"""


def plant(name, masked):
    m = fresh(name)
    if masked:
        m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
        m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE)
        m.set_editor_property("two_sided", True)
        m.set_editor_property("opacity_mask_clip_value", 0.4)
    m.set_editor_property("used_with_nanite", True)
    m.set_editor_property("used_with_voxels", True)
    m.set_editor_property("used_with_instanced_static_meshes", True)
    tex = lambda n, y, asset, st: node(m, unreal.MaterialExpressionTextureSampleParameter2D, -1100, y, parameter_name=n, texture=asset, sampler_type=st, sampler_source=unreal.SamplerSourceMode.SSM_WRAP_WORLD_GROUP_SETTINGS)
    fern = "/Game/Scan/Models/fern_02/fern_02/Textures/"
    col = tex("Color", -500, unreal.load_asset(fern + "fern_02_diff-fern_02_alpha"), unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
    nor = tex("Normal", -250, unreal.load_asset(fern + "fern_02_nor_gl"), unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    arm = tex("Arm", 0, unreal.load_asset(fern + "fern_02_rough"), unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    sc = lambda n, y, v: node(m, unreal.MaterialExpressionScalarParameter, -1100, y, parameter_name=n, default_value=v)
    tint = node(m, unreal.MaterialExpressionVectorParameter, -1100, 250, parameter_name="Tint", default_value=unreal.LinearColor(1, 1, 1, 1))
    rnd = node(m, unreal.MaterialExpressionPerInstanceRandom, -1100, 450)
    cd = node(m, unreal.MaterialExpressionPerInstanceCustomData, -1100, 520, data_index=0, const_default_value=0.0)
    nw = node(m, unreal.MaterialExpressionPixelNormalWS, -1100, 600)
    ins = [("Col", col, "RGB"), ("Arm", arm, "RGB"), ("Tint", tint, ""), ("Rnd", rnd, ""), ("Snow", cd, ""), ("NW", nw, ""), ("Sat", sc("Saturation", 660, 1.0), ""), ("Vary", sc("Autumn", 720, 0.0), ""), ("SnowAmt", sc("SnowAmount", 780, 1.0), ""), ("Trans", sc("Translucency", 840, 0.9), "")]
    f1, f3 = unreal.CustomMaterialOutputType.CMOT_FLOAT1, unreal.CustomMaterialOutputType.CMOT_FLOAT3
    c = custom(m, -450, 0, PLANT, ins, [("Sub", f3), ("Rgh", f1), ("Occ", f1)])
    M.connect_material_property(c, "", P.MP_BASE_COLOR)
    M.connect_material_property(c, "Rgh", P.MP_ROUGHNESS)
    M.connect_material_property(c, "Occ", P.MP_AMBIENT_OCCLUSION)
    M.connect_material_property(nor, "RGB", P.MP_NORMAL)
    if masked:
        M.connect_material_property(c, "Sub", P.MP_SUBSURFACE_COLOR)
        mk = tex("Mask", 1000, unreal.load_asset("/Game/Scan/Masks/fern_02"), unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
        M.connect_material_property(mk, "R", P.MP_OPACITY_MASK)
    # Wind: more the higher up a point is.
    wp = node(m, unreal.MaterialExpressionWorldPosition, -1100, 1300)
    wt = node(m, unreal.MaterialExpressionTruncateLWC, -900, 1300)
    M.connect_material_expressions(wp, "", wt, "")
    lp = node(m, unreal.MaterialExpressionLocalPosition, -1100, 1400)
    lz = node(m, unreal.MaterialExpressionComponentMask, -900, 1400, r=False, g=False, b=True, a=False)
    M.connect_material_expressions(lp, "", lz, "")
    dv = node(m, unreal.MaterialExpressionDivide, -750, 1400)
    M.connect_material_expressions(lz, "", dv, "A")
    M.connect_material_expressions(sc("TallCm", 1500, 100.0), "", dv, "B")
    tm = node(m, unreal.MaterialExpressionTime, -1100, 1600)
    w = custom(m, -450, 1300, WIND, [("WP", wt, ""), ("Rnd", rnd, ""), ("Height", dv, ""), ("Time", tm, ""), ("Bend", sc("Bend", 1700, 0.0), "")], [])
    M.connect_material_property(w, "", P.MP_WORLD_POSITION_OFFSET)
    M.recompile_material(m)
    LIB.save_loaded_asset(m)
    return m


DUST = r"""
struct Fn { float h(float2 p){ p=frac(p*float2(.1031,.1030)); p+=dot(p,p.yx+33.33); return frac((p.x+p.y)*p.x); }
 float n(float2 p){ float2 i=floor(p), f=frac(p); f=f*f*(3-2*f); return lerp(lerp(h(i),h(i+float2(1,0)),f.x),lerp(h(i+float2(0,1)),h(i+float2(1,1)),f.x),f.y); } };
Fn F; float2 p=UV*2-1; float r=length(p); float2 q=UV*3+Seed*57; float k=F.n(q)*.5+F.n(q*2.1+3)*.28+F.n(q*4.3+9)*.15+F.n(q*8.7)*.07; float a=saturate(1-r); a=a*a*(3-2*a); return saturate(a*(k*2.1-.35))*Deep;
"""


def dust():
    m = fresh("M_Dust")
    m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    m.set_editor_property("translucency_lighting_mode", unreal.TranslucencyLightingMode.TLM_VOLUMETRIC_NON_DIRECTIONAL)
    m.set_editor_property("two_sided", True)
    m.set_editor_property("used_with_instanced_static_meshes", True)
    cd = [node(m, unreal.MaterialExpressionPerInstanceCustomData, -900, 100 * i, data_index=i, const_default_value=0.0) for i in range(5)]
    uv = node(m, unreal.MaterialExpressionTextureCoordinate, -900, 600)
    f1, f3 = unreal.CustomMaterialOutputType.CMOT_FLOAT1, unreal.CustomMaterialOutputType.CMOT_FLOAT3
    a = custom(m, -500, 0, DUST, [("UV", uv, ""), ("Deep", cd[0], ""), ("Seed", cd[1], "")], [], f1)
    c = custom(m, -500, 300, "return float3(R,G,B);", [("R", cd[2], ""), ("G", cd[3], ""), ("B", cd[4], "")], [], f3)
    fade = node(m, unreal.MaterialExpressionDepthFade, -200, 0, fade_distance_default=70.0)
    M.connect_material_expressions(a, "", fade, "Opacity")
    M.connect_material_property(c, "", P.MP_BASE_COLOR)
    M.connect_material_property(fade, "", P.MP_OPACITY)
    M.connect_material_property(node(m, unreal.MaterialExpressionConstant, -200, 200, r=1.0), "", P.MP_ROUGHNESS)
    M.recompile_material(m)
    LIB.save_loaded_asset(m)


def masks():
    src = __import__("os").path.expanduser("~/TSDRally/Import/Masks").replace("\\", "/")
    todo = []
    for f in os.listdir(src):
        n = f.rsplit(".", 1)[0]
        if not LIB.does_asset_exist("/Game/Scan/Masks/" + n):
            t = unreal.AssetImportTask()
            t.filename = f"{src}/{f}"
            t.destination_path = "/Game/Scan/Masks"
            t.automated = True
            todo.append(t)
    if todo:
        TOOLS.import_asset_tasks(todo)
    for a in LIB.list_assets("/Game/Scan/Masks"):
        t = unreal.load_asset(a)
        t.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_MASKS)
        t.set_editor_property("srgb", False)
        # Keeps leaves and needles as full in the distance as they are close by.
        t.set_editor_property("do_scale_mips_for_alpha_coverage", True)
        t.set_editor_property("alpha_coverage_thresholds", unreal.Vector4(0.4, 0.4, 0.4, 0.4))
        LIB.save_loaded_asset(t)
    return len(todo)


ONLY = globals().get("ONLY", "")
if ONLY == "dust":
    dust()
    raise SystemExit
r = [masks()]
dust()
g = ground()
await asyncio.sleep(0)
for n, k in (("M_Leaf", True), ("M_Solid", False)):
    plant(n, k)
    await asyncio.sleep(0)
r
