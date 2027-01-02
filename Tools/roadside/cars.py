# Light copies of the cars for the ones parked beside the road: the full ones have two million triangles each.
# UnrealEditor-Cmd.exe TSDRally.uproject -run=pythonscript -script=<this file> -EnablePlugins=GeometryScripting
import unreal

OUT = "/Game/Rally/Roadside"
LOOKS = ("00", "02", "10", "11", "20", "22", "30", "31")      # kind and style, as Park and Junction in Sites.inl give them
BODY = dict(Paint=60000, Trim=26000, Lamps=3000, Cabin=14000, FrontBumper=6000, RearBumper=5000)
LIB, GS = unreal.EditorAssetLibrary, unreal
Lod = unreal.GeometryScriptMeshReadLOD(lod_type=unreal.GeometryScriptLODType.SOURCE_MODEL, lod_index=0)


def light(path, count):
    mesh = unreal.DynamicMesh()
    src = unreal.load_asset(path)
    if not src:
        return None, None
    unreal.GeometryScript_AssetUtils.copy_mesh_from_static_mesh(src, mesh, unreal.GeometryScriptCopyMeshFromAssetOptions(), Lod)
    if unreal.GeometryScript_MeshQueries.get_num_triangle_i_ds(mesh) > count:
        o = unreal.GeometryScriptSimplifyMeshOptions()
        o.set_editor_property("method", unreal.GeometryScriptRemoveMeshSimplificationType.ATTRIBUTE_AWARE)
        unreal.GeometryScript_MeshSimplification.apply_simplify_to_triangle_count(mesh, count, o)
    return mesh, src


def store(mesh, name, mat):
    path = f"{OUT}/{name}"
    if LIB.does_asset_exist(path):
        LIB.delete_asset(path)
    o = unreal.GeometryScriptCreateNewStaticMeshAssetOptions()
    o.set_editor_property("enable_nanite", True)
    o.set_editor_property("enable_recompute_normals", False)
    o.set_editor_property("enable_recompute_tangents", False)
    o.set_editor_property("enable_collision", False)
    sm, _ = unreal.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(mesh, path, o)
    sm.set_material(0, mat)
    LIB.save_asset(path)
    b = sm.get_bounding_box()
    unreal.log_warning(f"PARKED {name} {unreal.GeometryScript_MeshQueries.get_num_triangle_i_ds(mesh)} {b.min} {b.max}")


for look in LOOKS:
    src = f"/Game/Rally/Cars/Car{look}"
    body, mat = None, None
    for part, count in BODY.items():
        m, s = light(f"{src}/{part}", count)
        if not m:
            continue
        mat = mat or s.get_material(0)
        if body is None:
            body = m
        else:
            unreal.GeometryScript_MeshEdits.append_mesh(body, m, unreal.Transform())
    store(body, f"Parked{look}", mat)
    w, s = light(f"{src}/Wheel", 14000)
    store(w, f"Parked{look}Wheel", mat)
unreal.log_warning("PARKED done")
