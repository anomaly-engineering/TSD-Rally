#include "Modules/ModuleManager.h"
#include "HAL/FileManager.h"
#include "Misc/CommandLine.h"
#include "Misc/DelayedAutoRegister.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Features/IModularFeatures.h"
#include "IHeadMountedDisplayModule.h"

#if IS_MONOLITHIC
/// Looking for a headset starts its software, so the engine may only do it for players who switched VR on. It looks before the game's own code runs: hence here.
static FDelayedAutoRegisterHelper GRallyHeadset(EDelayedRegisterRunPhase::IniSystemReady, []
{
	const TCHAR* Cmd = FCommandLine::Get(); if (FParse::Param(Cmd, TEXT("vr")) || FParse::Param(Cmd, TEXT("nohmd"))) return;
	FString T; FFileHelper::LoadFileToString(T, *(FPaths::ProjectSavedDir() / TEXT("settings.json")), FFileHelper::EHashOptions::None, FILEREAD_Silent); T.RemoveSpacesInline(); FCommandLine::Append(T.Contains(TEXT("\"Vr\":true"), ESearchCase::CaseSensitive) ? TEXT(" -vr") : TEXT(" -nohmd"));
});
/// The engine's menus ask the headset's software a question even with -nohmd, which would start it. So nobody is there to ask.
static FDelayedAutoRegisterHelper GRallyNoHeadset(EDelayedRegisterRunPhase::PreRHIInit, []
{
	if (!FParse::Param(FCommandLine::Get(), TEXT("nohmd"))) return;
	IModularFeatures& All = IModularFeatures::Get(); const FName Type = IHeadMountedDisplayModule::GetModularFeatureName(); for (IHeadMountedDisplayModule* One : All.GetModularFeatureImplementations<IHeadMountedDisplayModule>(Type)) All.UnregisterModularFeature(Type, One);
});
#endif

IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl, TSDRally, "TSDRally");
