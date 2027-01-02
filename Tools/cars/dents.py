# Dents, shared by the materials of all cars: cars.py and cars_auto.py run this file inside themselves.
# ARallyCar sets up to 8 dents: DentA = place (rgb, cm in the mesh) and width (a), DentB = push (rgb, cm) and how round it is upwards (a).
# Custom primitive data 0 says how much a part gives: 1 for panels, 0 for wheels and crew.
DENT = r"""
struct Dn {
  float3 one(float3 p,float3 a,float w,float3 b,float s){ if(w<=1) return 0; float3 d=p-a; d.z*=s; float r=length(d)/w; if(r>=1) return 0; float k=1-r*r; k*=k;
    float3 q=p+6*sin(p.yzx*.071+float3(1,4,2)); float n=sin(q.x*.13+q.z*.05)*sin(q.y*.12-q.z*.09)+.35*(1-2*abs(sin(q.x*.17-q.y*.21+q.z*.19))); float l=min(length(b),18); return b*k*(1+.10*n)+float3(.3,.3,1)*l*.07*k*n; }
  float3 push(float3 p){ return SUM; }
};
"""
DENT = DENT.replace("SUM", "+".join(f"one(p,A{i},W{i},B{i},S{i})" for i in range(8)))


def dents(m, custom, shade=True, more=None):
    """more: code and inputs that move points as well (cm in the mesh). Moves the points of the mesh; returns the change of the normal in world space for the caller to add, or None."""
    f3 = unreal.CustomMaterialOutputType.CMOT_FLOAT3
    make = lambda cls, x, y, **props: _node(m, cls, x, y, props)
    lp = make(unreal.MaterialExpressionLocalPosition, -2600, 0, included_offsets=unreal.PositionIncludedOffsets.EXCLUDE_OFFSETS)
    give = make(unreal.MaterialExpressionScalarParameter, -2600, 120, parameter_name="Dentable", default_value=0.0, use_custom_primitive_data=True, primitive_data_index=0)
    ins = [("P", lp, ""), ("Give", give, "")]
    for i in range(8):
        a = make(unreal.MaterialExpressionVectorParameter, -3000, 300 + i * 260, parameter_name=f"DentA{i}", default_value=unreal.LinearColor(0, 0, 0, 0))
        b = make(unreal.MaterialExpressionVectorParameter, -2700, 300 + i * 260, parameter_name=f"DentB{i}", default_value=unreal.LinearColor(0, 0, 0, 1))
        ins += [(f"A{i}", a, ""), (f"W{i}", a, "A"), (f"B{i}", b, ""), (f"S{i}", b, "A")]
    args = ",".join(f"{t} {n}{i}" for i in range(8) for t, n in (("float3", "A"), ("float", "W"), ("float3", "B"), ("float", "S")))
    # A struct cannot see the inputs of the node, so they are handed over by name.
    fields = " ".join(f"{t} {n}{i};" for i in range(8) for t, n in (("float3", "A"), ("float", "W"), ("float3", "B"), ("float", "S")))
    fill = " ".join(f"D.{n}{i}={n}{i};" for i in range(8) for n in "AWBS")
    head = DENT.replace("struct Dn {", "struct Dn { " + fields) + "Dn D; " + fill + "\n"
    move = custom(m, -2200, 0, head + (more[0] if more else "") + "return Give>0?D.push(P)*Give:0;", ins + (more[1] if more else []), [], f3)
    turn = make(unreal.MaterialExpressionTransform, -1900, 0, transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_LOCAL, transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_WORLD)
    unreal.MaterialEditingLibrary.connect_material_expressions(move, "", turn, "")
    unreal.MaterialEditingLibrary.connect_material_property(turn, "", unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET)
    if not shade:
        return None
    nw = make(unreal.MaterialExpressionVertexNormalWS, -2800, 200)
    ln = make(unreal.MaterialExpressionTransform, -2600, 200, transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_WORLD, transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_LOCAL)
    unreal.MaterialEditingLibrary.connect_material_expressions(nw, "", ln, "")
    tilt = custom(m, -2200, 400, head + "if(Give<=0||W0<=1) return 0; float3 n=normalize(N), o=D.push(P); float3 g=float3(dot(n,D.push(P+float3(.6,0,0))-o),dot(n,D.push(P+float3(0,.6,0))-o),dot(n,D.push(P+float3(0,0,.6))-o))/.6*Give; return clamp(-g,-1.6,1.6);", ins + [("N", ln, "")], [], f3)
    out = make(unreal.MaterialExpressionTransform, -1900, 400, transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_LOCAL, transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_WORLD)
    unreal.MaterialEditingLibrary.connect_material_expressions(tilt, "", out, "")
    return out


def _node(m, cls, x, y, props):
    e = unreal.MaterialEditingLibrary.create_material_expression(m, cls, x, y)
    for k, v in props.items():
        e.set_editor_property(k, v)
    return e


# Broken glass: a web of cracks over a windscreen, a few shards left of a side window. Goes into the glass code after HEAD.
CRACK = r"""
struct Ck { float2 h2(float2 p){ float3 q=frac(p.xyx*float3(.1031,.1030,.0973)); q+=dot(q,q.yzx+33.33); return frac((q.xx+q.yz)*q.zy); }
 float web(float2 p,float g){ float2 i=floor(p), f=frac(p); float a=9, b=9; for(int y=-1;y<=1;y++) for(int x=-1;x<=1;x++){ float2 o=float2(x,y); float d=length(o+h2(i+o)-f); if(d<a){ b=a; a=d; } else b=min(b,d); } return 1-smoothstep(.02,.02+g*1.6+.02,b-a); }
 // the star around the place that was hit: long cracks outwards, short ones across between them
 float star(float2 d,float g){ float r=length(d), a=atan2(d.y,d.x)+.10*sin(r*11+d.x*7), u=a/6.28319*22, i=floor(u); if(i>10) i-=22; float2 h=h2(float2(i,3)); float w=.0011+g*.7;
  float ra=(1-smoothstep(w*.5,w*1.5,abs(frac(u)-.5-(h.x-.5)*.6)*6.28319/22*r))*(1-smoothstep(.6,1,r/(.22+.95*h.y)));
  float v=r*17*(1+.25*h.x)+h.y+(frac(u)-.5)*(h.x-.5)*.9, j=floor(v); float ri=(1-smoothstep(w*.5,w*1.5,abs(frac(v)-.5)/17))*step(h2(float2(i,j+9)).x,.85-r*1.5);
  return max(max(ra,ri),.55*(1-smoothstep(.02,.055,r))); } };
Ck K;
"""