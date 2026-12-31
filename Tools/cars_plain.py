# Draws the detailed cars as ordinary full-detail models: with Nanite the smoothing over time (TSR) leaves stair-stepped edges on a car that moves with the camera.
import os
import unreal

LIB = unreal.EditorAssetLibrary
only = os.environ.get("CARS", "").split()
for t in range(5):
    for k in range(3):
        name = f"Car{t}{k}"
        if only and name not in only:
            continue
        total = 0
        for a in LIB.list_assets(f"/Game/Rally/Cars/{name}", recursive=False):
            s = unreal.load_asset(a)
            if not isinstance(s, unreal.StaticMesh):
                continue
            n = s.get_editor_property("nanite_settings")
            if n.enabled:
                n.enabled = False
                s.set_editor_property("nanite_settings", n)
                LIB.save_loaded_asset(s, only_if_is_dirty=False)
            total += s.get_num_triangles(0)
            unreal.log(f"PLAIN {name} {s.get_name()} {s.get_num_triangles(0)}")
        unreal.log(f"PLAIN {name} all {total}")
