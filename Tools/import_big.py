# Imports one of the large tree scans (run inside the Unreal editor). NAME is filled in by the caller.
SRC = __import__("os").path.expanduser("~/TSDRally/Import").replace("\\", "/")
dest = "/Game/Scan/Models/" + NAME
if not unreal.EditorAssetLibrary.does_directory_exist(dest):
    t = unreal.AssetImportTask()
    t.filename = f"{SRC}/Models/{NAME}/{NAME}.gltf"
    t.destination_path = dest
    t.automated = True
    t.save = True
    t.replace_existing = True
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
unreal.EditorAssetLibrary.list_assets(dest)
