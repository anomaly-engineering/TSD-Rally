# Imports the downloaded scans (run inside the Unreal editor). Things already imported are left alone.
import os

SRC = __import__("os").path.expanduser("~/TSDRally/Import").replace("\\", "/")
BIG = {"fir_tree_01", "pine_tree_01", "tree_small_02", "fir_sapling_medium"}


def task(path, dest):
    t = unreal.AssetImportTask()
    t.filename = path
    t.destination_path = dest
    t.automated = True
    t.save = True
    t.replace_existing = True
    return t


tools = unreal.AssetToolsHelpers.get_asset_tools()
lib = unreal.EditorAssetLibrary
done = []
for name in sorted(os.listdir(SRC + "/Textures")):
    dest = "/Game/Scan/Surfaces/" + name
    if lib.does_directory_exist(dest) and len(lib.list_assets(dest)) >= 4:
        continue
    files = [f for f in os.listdir(f"{SRC}/Textures/{name}")]
    tools.import_asset_tasks([task(f"{SRC}/Textures/{name}/{f}", dest) for f in files])
    for a in lib.list_assets(dest):
        tex = unreal.load_asset(a)
        if not isinstance(tex, unreal.Texture2D):
            continue
        if "_nor_dx" in a:
            tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
            tex.set_editor_property("srgb", False)
        elif "_Diffuse" not in a:
            tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_MASKS)
            tex.set_editor_property("srgb", False)
        lib.save_loaded_asset(tex)
    done.append(name)
    await asyncio.sleep(0)
for name in sorted(os.listdir(SRC + "/Models")):
    dest = "/Game/Scan/Models/" + name
    if name in BIG or lib.does_directory_exist(dest):
        continue
    tools.import_asset_tasks([task(f"{SRC}/Models/{name}/{name}.gltf", dest)])
    done.append(name)
    await asyncio.sleep(0)
done
