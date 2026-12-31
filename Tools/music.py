# Imports the start menu's music (run inside the Unreal editor): the player's own track "The Drive".
import unreal

LIB = unreal.EditorAssetLibrary
t = unreal.AssetImportTask()
t.filename, t.destination_path, t.destination_name, t.automated, t.replace_existing = __import__("os").path.expanduser("~/TSDRally/Import/Music/TheDrive.mp3").replace("\\", "/"), "/Game/Rally/Music", "TheDrive", True, True
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
s = unreal.load_asset("/Game/Rally/Music/TheDrive")
s.set_editor_property("looping", True)
s.set_editor_property("sound_asset_compression_type", unreal.SoundAssetCompressionType.BINK_AUDIO)
s.set_editor_property("compression_quality", 80)
s.set_editor_property("loading_behavior", unreal.SoundWaveLoadingBehavior.PRIME_ON_LOAD)
LIB.save_loaded_asset(s)
unreal.log(f"MUSIC {s.get_editor_property('duration')} s, {s.get_editor_property('num_channels')} channels")