using System.IO;
using UnrealBuildTool;

public class TSDRally : ModuleRules
{
	public TSDRally(ReadOnlyTargetRules Target) : base(Target)
	{
		// The Rally folder is plain C++ that knows nothing of Unreal (and is tested on its own), so no headers may be forced into it.
		PCHUsage = PCHUsageMode.NoPCHs;
		bUseUnity = false;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "UMG", "Slate", "SlateCore", "AudioMixer", "RHI", "RenderCore", "Json", "ImageWrapper", "MediaAssets", "Media", "HeadMountedDisplay" });
		PublicSystemLibraries.AddRange(new string[] { "dinput8.lib", "dxguid.lib", "ws2_32.lib", "ole32.lib", "winmm.lib" });
	}
}