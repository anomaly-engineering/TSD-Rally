# Gives every imported plant and rock the game's own materials (run inside the Unreal editor). Safe to run again.
M = unreal.MaterialEditingLibrary
LIB = unreal.EditorAssetLibrary
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()
OUT = "/Game/Rally/Materials/Scenery"
leaf, solid = unreal.load_asset("/Game/Rally/Materials/M_Leaf"), unreal.load_asset("/Game/Rally/Materials/M_Solid")
masks = {a.split(".")[-1] for a in LIB.list_assets("/Game/Scan/Masks")}
# colour strength, brightness, autumn colours, light through the leaves, sway in cm
LOOK = {"fir_tree_01_twig": (.92, 1.0, .10, .8, 14), "pine_tree_01_twig": (.92, 1.0, .10, .8, 14), "fir_sapling_twigs": (.92, 1.0, .1, .8, 5), "fir_sapling_medium_twigs": (.92, 1.0, .1, .8, 8), "tree_small_02_leaves": (.95, 1.0, .5, 1.0, 14),
        "fern_02": (.9, .95, .5, 1.0, 3), "grass_medium_01": (.85, .95, .6, 1.0, 4), "grass_medium_02": (.85, .95, .6, 1.0, 4), "grass_bermuda_01": (.85, .95, .6, 1.0, 3), "shrub_02": (.9, .95, .4, .9, 4), "shrub_04": (.9, .95, .4, .9, 4), "dandelion_01": (1, 1, .2, 1.0, 2)}
made = {}
changed = []
for path in LIB.list_assets("/Game/Scan/Models"):
    mesh = unreal.load_asset(path)
    if not isinstance(mesh, unreal.StaticMesh):
        continue
    folder = path.split("/")[4]
    slots = mesh.static_materials
    leafy = False
    for i, s in enumerate(slots):
        old = s.material_interface
        if not old:
            continue
        name = old.get_name()
        name = name[3:] if name.startswith("MI_") else name
        key = name.replace("_branches", "_branch") if False else name
        if key in masks:
            leafy = True
        if not old.get_path_name().startswith(OUT):
            if key not in made:
                p = f"{OUT}/MI_{key}"
                mi = unreal.load_asset(p) if LIB.does_asset_exist(p) else TOOLS.create_asset("MI_" + key, OUT, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
                M.set_material_instance_parent(mi, leaf if key in masks else solid)
                src = {str(t.parameter_info.name): t.parameter_value for t in old.texture_parameter_values}
                for a, b in (("BaseColorTexture", "Color"), ("NormalTexture", "Normal"), ("MetallicRoughnessTexture", "Arm")):
                    if src.get(a):
                        if b == "Arm" and src[a].get_editor_property("srgb"):
                            src[a].set_editor_property("srgb", False)
                            LIB.save_loaded_asset(src[a])
                        M.set_material_instance_texture_parameter_value(mi, b, src[a])
                if key in masks:
                    M.set_material_instance_texture_parameter_value(mi, "Mask", unreal.load_asset("/Game/Scan/Masks/" + key))
                sat, bright, autumn, trans, bend = LOOK.get(key, (1, 1, 0, 0, 0))
                M.set_material_instance_scalar_parameter_value(mi, "Saturation", sat)
                M.set_material_instance_vector_parameter_value(mi, "Tint", unreal.LinearColor(bright, bright, bright, 1))
                M.set_material_instance_scalar_parameter_value(mi, "Autumn", autumn)
                M.set_material_instance_scalar_parameter_value(mi, "Translucency", trans)
                # A trunk has to sway exactly like the twigs on it.
                if not bend and folder in ("fir_tree_01", "pine_tree_01", "tree_small_02"):
                    bend = 14
                if not bend and folder.startswith("fir_sapling"):
                    bend = 8 if folder.endswith("medium") else 5
                M.set_material_instance_scalar_parameter_value(mi, "Bend", bend)
                tall = max(40, mesh.get_bounding_box().max.z)
                M.set_material_instance_scalar_parameter_value(mi, "TallCm", tall)
                M.update_material_instance(mi)
                LIB.save_loaded_asset(mi)
                made[key] = mi
            mesh.set_material(i, made[key])
    n = mesh.get_editor_property("nanite_settings")
    want = unreal.NaniteShapePreservation.VOXELIZE if leafy and "tree" in folder else unreal.NaniteShapePreservation.PRESERVE_AREA if leafy else unreal.NaniteShapePreservation.NONE
    if n.shape_preservation != want or not n.enabled:
        n.enabled = True
        n.shape_preservation = want
        mesh.set_editor_property("nanite_settings", n)
    mesh.modify()
    LIB.save_loaded_asset(mesh)
    changed.append(mesh.get_name())
    await asyncio.sleep(0)
[len(changed), sorted(made)]
