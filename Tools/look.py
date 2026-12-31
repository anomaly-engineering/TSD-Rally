# Colours of the plants: brightness (red, green, blue) for each material. Run after dress.py whenever a number here changes.
M = unreal.MaterialEditingLibrary
OUT = "/Game/Rally/Materials/Scenery/MI_"
TINT = {"fir_tree_01_twig": (1.22, 1.46, 1.25), "pine_tree_01_twig": (1.20, 1.42, 1.20), "fir_sapling_twigs": (1.0, 1.22, .98), "fir_sapling_medium_twigs": (1.05, 1.28, 1.02), "tree_small_02_leaves": (.88, 1.06, .80),
        "grass_medium_01": (1.02, 1.20, .80), "grass_medium_02": (.98, 1.16, .80), "fern_02": (.85, 1.0, .75), "shrub_02": (.88, 1.02, .78), "shrub_04": (.88, 1.02, .78)}
for k, c in TINT.items():
    mi = unreal.load_asset(OUT + k)
    M.set_material_instance_vector_parameter_value(mi, "Tint", unreal.LinearColor(c[0], c[1], c[2], 1))
    M.set_material_instance_scalar_parameter_value(mi, "Autumn", .05 if "fir" in k or "pine" in k else .22)
    M.update_material_instance(mi)
    unreal.EditorAssetLibrary.save_loaded_asset(mi)