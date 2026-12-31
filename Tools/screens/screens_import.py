# Turns the pictures in Saved/Screens/ready into textures for the loading screens. Run in the editor: UnrealEditor-Cmd TSDRally.uproject -run=pythonscript -script=Tools/screens/screens_import.py
import os
import unreal
here = os.path.join(unreal.SystemLibrary.get_project_directory(), 'Saved', 'Screens', 'ready')
for n in ('Gravel', 'Tarmac', 'Snow', 'Mixed', 'Start', 'Rain', 'Desert', 'Mountain'):
    t = unreal.AssetImportTask(); t.filename = os.path.join(here, n + '.jpg'); t.destination_path = '/Game/Rally/Screens'; t.destination_name = n; t.automated = t.replace_existing = True; t.save = False
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t]); a = unreal.load_asset('/Game/Rally/Screens/' + n)
    a.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_BC7); a.set_editor_property('mip_gen_settings', unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    a.set_editor_property('lod_group', unreal.TextureGroup.TEXTUREGROUP_UI); a.set_editor_property('never_stream', True); a.set_editor_property('srgb', True)
    assert unreal.EditorAssetLibrary.save_loaded_asset(a, False)
    unreal.log('screen {} {}x{}'.format(n, a.blueprint_get_size_x(), a.blueprint_get_size_y()))
