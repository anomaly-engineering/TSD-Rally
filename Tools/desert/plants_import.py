# Brings the desert plants of plants.py into the game, with a material that takes its colour from the vertices. Run in the editor; PLANTS is the folder of the .glb files.
import os
import unreal

LIB, M, TOOLS = unreal.EditorAssetLibrary, unreal.MaterialEditingLibrary, unreal.AssetToolsHelpers.get_asset_tools()
SRC, OUT, TMP = os.environ["PLANTS"], "/Game/Rally/Desert", "/Game/Rally/DesertImport"
m = unreal.load_asset(OUT + "/M_Cactus") if LIB.does_asset_exist(OUT + "/M_Cactus") else TOOLS.create_asset("M_Cactus", OUT, unreal.Material, unreal.MaterialFactoryNew())
M.delete_all_material_expressions(m)
for p in ("used_with_nanite", "used_with_instanced_static_meshes", "two_sided"):
    m.set_editor_property(p, True)
col = M.create_material_expression(m, unreal.MaterialExpressionVertexColor, -600, 0)
rnd = M.create_material_expression(m, unreal.MaterialExpressionPerInstanceRandom, -600, 200)
c = M.create_material_expression(m, unreal.MaterialExpressionCustom, -300, 0)
c.set_editor_property("code", "return C*lerp(.80,1.22,R)*lerp(float3(1,1,1),float3(1.18,1.0,.78),frac(R*7.7));")
c.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
ins = []
for n in ("C", "R"):
    i = unreal.CustomInput(); i.set_editor_property("input_name", n); ins.append(i)
c.set_editor_property("inputs", ins)
M.connect_material_expressions(col, "", c, "C")
M.connect_material_expressions(rnd, "", c, "R")
M.connect_material_property(c, "", unreal.MaterialProperty.MP_BASE_COLOR)
for v, p, y in ((.72, unreal.MaterialProperty.MP_ROUGHNESS, 300), (.35, unreal.MaterialProperty.MP_SPECULAR, 400)):
    k = M.create_material_expression(m, unreal.MaterialExpressionConstant, -300, y); k.set_editor_property("r", v); M.connect_material_property(k, "", p)
M.recompile_material(m)
assert LIB.save_loaded_asset(m, False)
for f in sorted(os.listdir(SRC)):
    n = f.rsplit(".", 1)[0]
    if LIB.does_asset_exist(f"{OUT}/{n}"):
        LIB.delete_asset(f"{OUT}/{n}")
    t = unreal.AssetImportTask(); t.filename, t.destination_path, t.automated, t.replace_existing = f"{SRC}/{f}", TMP, True, True
    TOOLS.import_asset_tasks([t])
    for a in LIB.list_assets(TMP):
        if isinstance(unreal.load_asset(a), unreal.StaticMesh):
            LIB.rename_asset(a.split(".")[0], f"{OUT}/{n}")
    LIB.delete_directory(TMP)
    s = unreal.load_asset(f"{OUT}/{n}"); q = s.get_editor_property("nanite_settings"); q.enabled = True; q.fallback_target, q.fallback_percent_triangles = unreal.NaniteFallbackTarget.PERCENT_TRIANGLES, .1; s.set_editor_property("nanite_settings", q)
    s.set_material(0, m)
    assert LIB.save_loaded_asset(s, False)
    b = s.get_bounding_box(); unreal.log(f"PLANT {n} {b.max.z - b.min.z:.0f} cm tall, {b.max.x - b.min.x:.0f} wide")
