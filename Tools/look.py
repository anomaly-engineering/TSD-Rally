# Colours of the plants: brightness (red, green, blue) for each material. Run after dress.py whenever a number here changes.
M = unreal.MaterialEditingLibrary
OUT = "/Game/Rally/Materials/Scenery/MI_"
TINT = {"fir_tree_01_twig": (1.9, 2.0, 1.7), "pine_tree_01_twig": (1.8, 1.95, 1.6), "fir_sapling_twigs": (1.5, 1.6, 1.3), "fir_sapling_medium_twigs": (1.6, 1.7, 1.4), "tree_small_02_leaves": (1.35, 1.35, 1.1),
        "grass_medium_01": (1.55, 1.5, 1.1), "grass_medium_02": (1.45, 1.45, 1.1), "fern_02": (1.2, 1.2, 1.0), "shrub_02": (1.3, 1.3, 1.1), "shrub_04": (1.3, 1.3, 1.1)}
for k, c in TINT.items():
    mi = unreal.load_asset(OUT + k)
    M.set_material_instance_vector_parameter_value(mi, "Tint", unreal.LinearColor(c[0], c[1], c[2], 1))
    M.update_material_instance(mi)
    unreal.EditorAssetLibrary.save_loaded_asset(mi)