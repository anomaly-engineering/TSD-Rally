# Imports the bodies of vehicle type TYPE (0 to 4) after cars.py has made the materials. Different types can run at the same time.
import json
import unreal

TYPE = 0
LIB, M, TOOLS = unreal.EditorAssetLibrary, unreal.MaterialEditingLibrary, unreal.AssetToolsHelpers.get_asset_tools()
OUT, SRC, TMP = "/Game/Rally/Cars", __import__("os").path.expanduser("~/TSDRally/Import/Cars").replace("\\", "/"), f"/Game/Rally/CarImport{TYPE}"
facts = json.load(open(SRC + "/facts.json"))
car_mat, glass_mat = unreal.load_asset(OUT + "/M_Car"), unreal.load_asset(OUT + "/M_Glass")
for k in range(3):
    name = f"Car{TYPE}{k}"
    if name in ("Car00", "Car01", "Car02", "Car10", "Car11", "Car12", "Car20", "Car21", "Car22", "Car30", "Car31", "Car32", "Car40", "Car41", "Car42"):  # made by cars/auto and brought in by cars_auto.py
        continue
    fact, folder = facts[name], f"{OUT}/{name}"
    if LIB.does_directory_exist(folder):
        LIB.delete_directory(folder)
    t = unreal.AssetImportTask()
    t.filename, t.destination_path, t.automated, t.replace_existing = f"{SRC}/{name}.glb", TMP, True, True
    TOOLS.import_asset_tasks([t])
    for a in LIB.list_assets(TMP):
        o = unreal.load_asset(a)
        if isinstance(o, unreal.StaticMesh):
            LIB.rename_asset(a.split(".")[0], f"{folder}/{o.get_name()}")
    LIB.delete_directory(TMP)
    mi = TOOLS.create_asset("MI_" + name, folder, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    M.set_material_instance_parent(mi, car_mat)
    for n, v in (("Gaps", fact["gaps"]), ("Trims", fact["trims"])):
        M.set_material_instance_vector_parameter_value(mi, n, unreal.LinearColor(*v))
    LIB.save_loaded_asset(mi)
    line = []
    for part in fact["parts"]:
        s = unreal.load_asset(f"{folder}/{part}")
        n = s.get_editor_property("nanite_settings")
        n.enabled = False
        s.set_editor_property("nanite_settings", n)
        s.set_material(0, glass_mat if part == "Lens" else mi)
        LIB.save_loaded_asset(s)
        b = s.get_bounding_box()
        if part in ("Paint", "Trim", "FrontBumper", "RearBumper"):
            line.append(f"{part} {s.get_num_triangles(0)} x {b.min.x:.0f}..{b.max.x:.0f} y {b.min.y:.0f}..{b.max.y:.0f} z {b.min.z:.0f}..{b.max.z:.0f}")
    unreal.log(f"CARLINE {name} {len(fact['parts'])} parts: " + "; ".join(line))