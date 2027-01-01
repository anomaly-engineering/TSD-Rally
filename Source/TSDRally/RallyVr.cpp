#include "RallyVr.h"
#include "RallyCinema.h"
#include "RallyCurtain.h"
#include "RallyGame.h"
#include "RallySim.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "Components/SceneComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "SceneView.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "IHeadMountedDisplay.h"
#include "IStereoLayers.h"
#include "IXRTrackingSystem.h"
#include "CanvasTypes.h"
#include "TextureResource.h"
#include "StereoRendering.h"

DEFINE_LOG_CATEGORY_STATIC(LogRallyVr, Log, All);
ESimpleElementBlendMode GRallyBlend = SE_BLEND_Translucent;

static IStereoLayers* Layers() { return GEngine && GEngine->StereoRenderingDevice.IsValid() ? GEngine->StereoRenderingDevice->GetStereoLayers() : nullptr; }
static void Put(const TCHAR* Name, float V) { if (IConsoleVariable* C = IConsoleManager::Get().FindConsoleVariable(Name)) C->Set(V, ECVF_SetByCode); }

void URallyVr::Open(ARallyGame& Game)
{
	FRallySim& Sim = *Game.Sim; IXRTrackingSystem* X = GEngine->XRSystem.Get(); IHeadMountedDisplay* H = X ? X->GetHMDDevice() : nullptr;
	// For checks without any headset (-emulatestereo): the engine draws two eyes side by side, with no head movement and no board.
	const bool bFake = !X && Sim.Input && FParse::Param(FCommandLine::Get(), TEXT("emulatestereo")) && GEngine->StereoRenderingDevice.IsValid();
	if (!bFake) if (!H || !H->IsHMDConnected() || !GEngine->StereoRenderingDevice.IsValid()) { if (Sim.Cfg.Vr) { UE_LOG(LogRallyVr, Display, TEXT("No headset")); Sim.Say(TEXT("No VR headset found. Start its software first, then the game.")); } return; }
	if (H) H->EnableHMD(true); if (!GEngine->StereoRenderingDevice->IsStereoEnabled()) GEngine->StereoRenderingDevice->EnableStereo(true); if (X) X->SetTrackingOrigin(EHMDTrackingOrigin::View);
	Board = NewObject<UTextureRenderTarget2D>(this); Board->ClearColor = FLinearColor(0, 0, 0, 0); Board->TargetGamma = 1; Board->InitCustomFormat(2400, 1350, PF_B8G8R8A8, false); Board->UpdateResourceImmediate(true);
	bOn = true; Sim.Camera = 1; for (const TCHAR* Off : { TEXT("r.MotionBlurQuality"), TEXT("r.DepthOfFieldQuality"), TEXT("r.VSync"), TEXT("t.MaxFPS") }) Put(Off, 0);
	UE_LOG(LogRallyVr, Display, TEXT("Headset %s, layers %d"), X ? *X->GetSystemName().ToString() : TEXT("emulated"), Layers() != nullptr);
}

void URallyVr::Close() { if (!bOn) return; bOn = false; if (IStereoLayers* L = Layers(); L && Layer) L->DestroyLayer(Layer); Layer = 0; }

void URallyVr::Step(ARallyGame& Game, float Dt)
{
	if (!bOn) { Game.Sim->bRecenter = false; return; } FRallySim& Sim = *Game.Sim; IXRTrackingSystem* X = GEngine->XRSystem.Get();
	// Two pictures a frame, and no frame may be late: the light is worked out more simply than on the monitor.
	if (const int32 Q = FMath::Clamp((int32)Sim.Cfg.VrQuality, 0, 2); Q != Looks)
	{
		// Name, then the value for Fast, Balanced and Full.
		static const struct { const TCHAR* Name; float V[3]; } Set[] = { { TEXT("r.DynamicGlobalIlluminationMethod"), { 0, 1, 1 } }, { TEXT("r.ReflectionMethod"), { 2, 1, 1 } }, { TEXT("r.Lumen.HardwareRayTracing"), { 0, 0, 1 } }, { TEXT("r.Lumen.ScreenProbeGather.DownsampleFactor"), { 32, 32, 16 } }, { TEXT("r.Lumen.Reflections.DownsampleFactor"), { 2, 2, 1 } },
			{ TEXT("r.Shadow.Virtual.ResolutionLodBiasDirectional"), { .5f, 0, -1.5f } }, { TEXT("r.Shadow.Virtual.SMRT.RayCountDirectional"), { 2, 4, 8 } }, { TEXT("r.VolumetricFog"), { 0, 1, 1 } }, { TEXT("r.VolumetricFog.GridPixelSize"), { 16, 16, 8 } }, { TEXT("r.VolumetricCloud"), { 0, 1, 1 } }, { TEXT("r.VolumetricCloud.ViewRaySampleMaxCount"), { 48, 48, 768 } }, { TEXT("r.TSR.History.ScreenPercentage"), { 100, 100, 200 } } };
		Looks = Q; for (const auto& K : Set) Put(K.Name, K.V[Q]);
	}
	if (const float S = FMath::Clamp((float)Sim.Cfg.VrSharp, .5f, 1.5f); S != Sharp) { Sharp = S; Put(TEXT("r.ScreenPercentage"), S * 100); }
	if (!X || !X->GetHMDDevice()) return;
	// Sitting straight is wherever the head is a moment after the headset goes on, and whenever the player says so.
	FQuat Q; FVector P; const bool bHas = X->GetCurrentPose(IXRTrackingSystem::HMDDeviceId, Q, P), bHead = X->GetHMDDevice()->GetHMDWornState() != EHMDWornState::NotWorn; if (bHead && !bWorn) { bPlaced = false; Tracked = 0; } bWorn = bHead; Tracked = bHas && bHead ? Tracked + Dt : 0;
	if (bHas && (Sim.bRecenter.exchange(false) || (!bPlaced && Tracked > 1))) { bPlaced = true; Zero = FTransform(FRotator(0, Q.Rotator().Yaw, 0), P); UE_LOG(LogRallyVr, Display, TEXT("Straight ahead is now %.0f degrees, %s"), Q.Rotator().Yaw, *P.ToCompactString()); }
	// Behind the film and the full loading picture there is nothing but black.
	const bool bFilm = Game.Cinema && Game.Cinema->Playing(), bDark = bFilm || (Game.Curtain && Game.Curtain->Full()); if (APlayerController* C = Game.GetWorld()->GetFirstPlayerController(); C && C->PlayerCameraManager) { if (bDark) C->PlayerCameraManager->SetManualCameraFade(1, FLinearColor::Black, false); else C->PlayerCameraManager->StopCameraFade(); }
	IStereoLayers* L = Layers(); if (!L) return; const bool bRun = Sim.Mode == ERallyMode::Run; IStereoLayers::FLayerDesc D; D.TextureObj = Board; D.PositionType = IStereoLayers::TrackerLocked; D.Flags = IStereoLayers::LAYER_FLAG_TEX_CONTINUOUS_UPDATE | (bFilm ? IStereoLayers::LAYER_FLAG_TEX_NO_ALPHA_CHANNEL : 0);
	const float Far = 220, Wide = bRun && !bDark ? 250 : 260; D.QuadSize = FVector2D(Wide, Wide * 9 / 16); D.Transform = FTransform(FRotator::ZeroRotator, FVector(Far, 0, bRun && !bDark ? 6 : 0)) * Zero;
	if (Layer) L->SetLayerDesc(Layer, D); else Layer = L->CreateLayer(D);
}

/// For checking: where each eye is in the car, where it looks and how its picture is laid out.
void URallyVr::Tell(const USceneComponent* Seat) const
{
	const ULocalPlayer* L = GEngine->GetFirstGamePlayer(GetWorld()); if (!bOn || !L || !L->ViewportClient || !Seat) return;
	for (int32 I = 0; I < 2; I++)
	{
		FSceneViewProjectionData D; if (!L->GetProjectionData(L->ViewportClient->Viewport, D, I)) continue;
		const FVector At = Seat->GetComponentTransform().InverseTransformPosition(D.ViewOrigin), To = Seat->GetComponentTransform().InverseTransformVectorNoScale(D.ViewRotationMatrix.GetTransposed().TransformVector(FVector(0, 0, 1)));
		UE_LOG(LogRallyVr, Display, TEXT("Eye %d: at %s cm from the seat, looking %s, wide %.3f, tall %.3f, off centre %.3f"), I, *At.ToString(), *To.ToString(), D.ProjectionMatrix.M[0][0], D.ProjectionMatrix.M[1][1], D.ProjectionMatrix.M[2][0]);
	}
}

void URallyVr::Draw(UWorld* World, TFunctionRef<void(UCanvas*)> Paint)
{
	// All shapes in one go: the engine's own helper for this draws each by itself, which takes longer than the whole rest of the picture.
	FTextureRenderTargetResource* To = Board->GameThread_GetRenderTargetResource(); if (!To) return; UCanvas* C = World->GetCanvasForRenderingToTarget(); FCanvas Sheet(To, nullptr, World, World->GetFeatureLevel(), FCanvas::CDM_DeferDrawing); Sheet.Clear(FLinearColor(0, 0, 0, 0)); C->Init(Board->SizeX, Board->SizeY, nullptr, &Sheet); C->Update();
	GRallyBlend = SE_BLEND_AlphaBlend; Paint(C); GRallyBlend = SE_BLEND_Translucent; Sheet.Flush_GameThread(); C->Canvas = nullptr;
	if (IStereoLayers* L = Layers(); L && Layer) L->MarkTextureForUpdate(Layer);
}
