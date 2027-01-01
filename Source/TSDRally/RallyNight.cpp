#include "RallyNight.h"
#include "RallyGame.h"
#include "RallyGate.h"
#include "RallyMesh.h"
#include "RallyWorld.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"

DEFINE_LOG_CATEGORY_STATIC(LogRallyNight, Log, All);

namespace
{
int32 HourNow = 0;
/// Light is in real units, but the night is brighter than a true one and the lamps are weaker than true rally lamps, so that one exposure shows both.
/// By day a white sheet has some 20000 candela per square metre, at dusk about 100, at night in the headlights 5.
constexpr float DimDusk = .012f, DimNight = .0006f;
/// Where the right lamps sit in the car's own mesh, in centimetres forward, right and up: middle of the headlight's glass and of the tail lamp. Measured from the models, by vehicle type and body.
struct FLampAt { FVector Head, Rear; };
const FLampAt LampAt[5][3] = {
	{ { { 197, 49, 12 }, { -209, 58, 40 } }, { { 194, 57, 13 }, { -205, 66, 38 } }, { { 197, 57, 14 }, { -206, 66, 35 } } },
	{ { { 192, 52, 13 }, { -193, 66, 45 } }, { { 193, 57, 14 }, { -197, 66, 45 } }, { { 191, 51, 17 }, { -201, 66, 36 } } },
	{ { { 188, 52, 13 }, { -180, 58, 45 } }, { { 188, 52, 13 }, { -184, 66, 45 } }, { { 186, 58, 14 }, { -185, 66, 45 } } },
	{ { { 173, 57, 14 }, { -215, 74, 24 } }, { { 174, 52, 15 }, { -215, 73, 24 } }, { { 173, 57, 14 }, { -215, 74, 24 } } },
	{ { { 142, 15, 38 }, { -156, 33, 29 } }, { { 172, 49, 19 }, { -164, 54, 30 } }, { { 179, 27, 9 }, { -160, 35, 31 } } } };

int32 Flush = 0;     // frames left in which all bounced light is worked out anew
void Set(const TCHAR* Name, int32 V) { if (IConsoleVariable* C = IConsoleManager::Get().FindConsoleVariable(Name)) C->Set(V, ECVF_SetByCode); }
void Forget(bool bOn) { Flush = bOn ? 40 : 0; Set(TEXT("r.Lumen.RadianceCache.ForceFullUpdate"), bOn); Set(TEXT("r.LumenScene.Lighting.ForceLightingUpdate"), bOn); }

/// The colour of bought headlights, strong enough to see and pale enough to drive by.
FLinearColor LampLight(int32 Lamps, float& Gain)
{
	if (Lamps <= 0) { Gain = 1; return FLinearColor(1, .90f, .76f); }
	FLinearColor C = FRallySim::Lamps[FMath::Clamp(Lamps, 0, FRallySim::LampCount - 1)].C; C /= FMath::Max3(C.R, C.G, C.B); C = FMath::Lerp(C, FLinearColor::White, .14f); C.A = 1;
	Gain = FMath::Clamp(.86f / C.GetLuminance(), 1.f, 2.1f); return C;      // the eye needs about the same brightness from each
}
}

float ARallyNight::Dim() { return HourNow == Night ? DimNight : HourNow == Dusk ? DimDusk : 1; }

ARallyNight::ARallyNight() { PrimaryActorTick.bCanEverTick = false; RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root")); RootComponent->SetMobility(EComponentMobility::Movable); }

bool ARallyNight::Sky(AActor* To, int32 Hour, bool bRain, bool bWinter, rally::Land Country)
{
	// The renderer keeps the light that bounced off the ground and the trees and forgets it slowly: sunlight would haunt the night for half a minute.
	if (Hour != HourNow) { Set(TEXT("r.LumenScene.SurfaceCache.Reset"), 1); Forget(true); }
	HourNow = Hour; if (!Hour) return false; const bool bDesert = Country == rally::Land::Desert, bHigh = Country == rally::Land::Alpine, bNight = Hour == Night;
	auto Add = [&]<class T>(T*) { T* C = NewObject<T>(To); if constexpr (std::is_base_of_v<USceneComponent, T>) { C->SetMobility(EComponentMobility::Movable); C->SetupAttachment(To->GetRootComponent()); } return C; };
	const FLinearColor Tint = bRain ? bNight ? FLinearColor(.80f, .90f, 1) : FLinearColor(.74f, .84f, 1) : FLinearColor(.62f, .78f, 1);
	// Brightness of the sky overhead. Under clouds there is no moon, so the sky has to do alone.
	const float Lum = bNight ? bRain ? bWinter ? .13f : .20f : bHigh ? .15f : .11f : bRain ? 46 : 0; const FRotator Moon(-34, bDesert ? -112 : -128, 0);
	if (bNight || bRain)
	{
		UStaticMeshComponent* D = Add((UStaticMeshComponent*)nullptr); D->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"))); D->SetCollisionEnabled(ECollisionEnabled::NoCollision); D->SetCastShadow(false); D->bAffectDistanceFieldLighting = false; D->bAffectDynamicIndirectLighting = false; D->SetVisibleInRayTracing(false); D->SetRelativeScale3D(FVector(36000));
		if (UMaterialInterface* M = LoadObject<UMaterialInterface>(nullptr, bRain ? TEXT("/Game/Rally/Materials/M_Overcast.M_Overcast") : TEXT("/Game/Rally/Materials/M_NightSky.M_NightSky")))
		{
			D->SetMaterial(0, M); UMaterialInstanceDynamic* I = D->CreateDynamicMaterialInstance(0); I->SetScalarParameterValue(TEXT("Lum"), Lum); I->SetVectorParameterValue(TEXT("Tint"), Tint); I->SetVectorParameterValue(TEXT("Moon"), FLinearColor(-Moon.Vector()));
		}
		else UE_LOG(LogRallyNight, Warning, TEXT("Missing: the night sky"));
		D->RegisterComponent();
	}
	UDirectionalLightComponent* L = Add((UDirectionalLightComponent*)nullptr); L->bEnableLightShaftBloom = false;
	if (bRain) { L->SetIntensity(Lum * .5f); L->SetLightColor(Tint); L->SetWorldRotation(FRotator(-58, -128, 0)); L->bAtmosphereSunLight = false; L->LightSourceAngle = 24; L->SpecularScale = 0; L->SetCastShadows(false); }
	else if (bNight) { L->SetIntensity(bWinter ? .80f : bHigh ? 1.5f : bDesert ? 1.2f : 2.0f); L->SetLightColor(FLinearColor(.74f, .86f, 1)); L->SetWorldRotation(Moon); L->bAtmosphereSunLight = false; L->LightSourceAngle = .6f; L->DynamicShadowDistanceMovableLight = 40000; }
	else { L->SetIntensity(5200); L->bUseTemperature = true; L->Temperature = 5600; L->SetWorldRotation(FRotator(bHigh ? -4.2f : -3.4f, bDesert ? -112 : -128, 0)); L->bAtmosphereSunLight = true; L->bCastCloudShadows = false; L->LightSourceAngle = .8f; L->DynamicShadowDistanceMovableLight = 60000; }
	L->RegisterComponent();
	if (!bNight && !bRain)
	{
		USkyAtmosphereComponent* A = Add((USkyAtmosphereComponent*)nullptr); if (bHigh) { A->TransformMode = ESkyAtmosphereTransformMode::PlanetTopAtComponentTransform; A->SetWorldLocation(FVector(0, 0, -90000)); } A->RegisterComponent();      // as by day, see ARallyGame::Sky
		if (UMaterialInterface* Cloud = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/EngineSky/VolumetricClouds/m_SimpleVolumetricCloud_Inst.m_SimpleVolumetricCloud_Inst"))) { UVolumetricCloudComponent* C = Add((UVolumetricCloudComponent*)nullptr); C->SetMaterial(Cloud); C->RegisterComponent(); }
	}
	USkyLightComponent* K = Add((USkyLightComponent*)nullptr); K->bRealTimeCapture = true; K->SetIntensity(bNight ? bWinter ? bRain ? 2.f : 1.f : 3.2f : 1.5f); K->RegisterComponent();
	UExponentialHeightFogComponent* F = Add((UExponentialHeightFogComponent*)nullptr); F->SetFogDensity(bRain ? .032f : bWinter ? .018f : bDesert ? .006f : bHigh ? .006f : .012f); F->SetFogHeightFalloff(bRain ? .10f : bHigh ? .022f : .12f); if (bHigh && !bRain) F->SetWorldLocation(FVector(0, 0, -30000));
	if (bNight || bRain) { F->SetFogInscatteringColor(Tint * Lum * .30f); F->SetFogMaxOpacity(1); } F->SetVolumetricFog(true); F->SetVolumetricFogScatteringDistribution(.35f); F->SetVolumetricFogExtinctionScale(1); F->SetVolumetricFogDistance(9000); if (bRain) { F->SetStartDistance(700); F->SetVolumetricFogStartDistance(300); } F->RegisterComponent();
	UPostProcessComponent* P = Add((UPostProcessComponent*)nullptr); P->bUnbound = true; FPostProcessSettings& Q = P->Settings;
	// The exposure stands still: an eye that gets used to the lamps and back would pump between forest and open land.
	const float Ev = bNight ? bWinter ? 2.6f : bHigh ? 1.9f : 1.6f : bWinter ? 7.2f : 6.4f; Q.bOverride_AutoExposureMinBrightness = Q.bOverride_AutoExposureMaxBrightness = true; Q.AutoExposureMinBrightness = Q.AutoExposureMaxBrightness = Ev; Q.bOverride_AutoExposureBias = true; Q.AutoExposureBias = 0;
	Q.bOverride_MotionBlurAmount = Q.bOverride_MotionBlurMax = true; Q.MotionBlurAmount = .35f; Q.MotionBlurMax = 3; Q.bOverride_BloomIntensity = true; Q.BloomIntensity = bNight ? .45f : .5f; Q.bOverride_VignetteIntensity = true; Q.VignetteIntensity = .3f;
	Q.bOverride_WhiteTemp = true; Q.WhiteTemp = bNight ? 6300 : bRain ? 6000 : 6100; Q.bOverride_ColorSaturation = true; Q.ColorSaturation = FVector4(.94, .94, .94, 1);
	// In the dark the eye sees little colour: that keeps the moonlight from looking like a blue filter.
	if (bNight) { Q.bOverride_ColorSaturationShadows = true; Q.ColorSaturationShadows = FVector4(.72, .72, .72, 1); }
	Q.bOverride_FilmSlope = Q.bOverride_FilmToe = true; Q.FilmSlope = .84f; Q.FilmToe = .50f; P->RegisterComponent(); return true;
}

void ARallyNight::Make()
{
	auto Set = [this](ULocalLightComponent* L, float Reach, bool bShadows) { L->SetMobility(EComponentMobility::Movable); L->SetupAttachment(RootComponent); L->SetIntensityUnits(ELightUnits::Candelas); L->SetIntensity(0); L->SetAttenuationRadius(Reach); L->SetCastShadows(bShadows); L->RegisterComponent(); };
	// Three cones, one inside the other, matched so that the road gets evenly darker with the distance: one cone alone leaves a bright pool with an edge.
	for (int32 I = 0; I < 2; I++) { USpotLightComponent* L = NewObject<USpotLightComponent>(this); Far.Add(L); L->SetInnerConeAngle(0); L->SetOuterConeAngle(I ? 30 : 10.5f); L->SetSourceRadius(4); Set(L, I ? 12000 : 26000, true); }
	for (int32 I = 0; I < 2; I++) { USpotLightComponent* L = NewObject<USpotLightComponent>(this); Near.Add(L); L->SetInnerConeAngle(0); L->SetOuterConeAngle(58); L->SetSourceRadius(6); Set(L, 7000, false); }
	for (int32 I = 0; I < 2; I++) { USpotLightComponent* L = NewObject<USpotLightComponent>(this); Tail.Add(L); L->SetInnerConeAngle(30); L->SetOuterConeAngle(76); L->SetLightColor(FLinearColor(1, .035f, .015f)); L->VolumetricScatteringIntensity = .5f; L->SetSpecularScale(0); Set(L, 900, false); }
	Cabin = NewObject<UPointLightComponent>(this); Cabin->SetLightColor(FLinearColor(1, .80f, .58f)); Cabin->VolumetricScatteringIntensity = 0; Cabin->SetSpecularScale(0); Set(Cabin, 130, false);
	Studio = NewObject<USpotLightComponent>(this); Studio->SetInnerConeAngle(10); Studio->SetOuterConeAngle(48); Studio->SetSourceRadius(60); Studio->VolumetricScatteringIntensity = 0; Set(Studio, 2500, false);
	// The first buggy's round lamps have bowls but nothing in them that glows.
	for (int32 I = 0; I < 2; I++) { UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this); Bulbs.Add(C); C->SetMobility(EComponentMobility::Movable); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCastShadow(false); C->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"))); C->SetCustomPrimitiveDataFloat(0, 3); C->SetupAttachment(RootComponent); C->SetVisibility(false); C->RegisterComponent(); }
	Posts = NewObject<UInstancedStaticMeshComponent>(this); Posts->SetMobility(EComponentMobility::Movable); Posts->SetCollisionEnabled(ECollisionEnabled::NoCollision); Posts->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"))); Posts->SetupAttachment(RootComponent); Posts->RegisterComponent();
	if (UMaterialInterface* M = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Rally/Materials/M_NightPost.M_NightPost"))) { Posts->SetMaterial(0, M); PostLook = Posts->CreateDynamicMaterialInstance(0); for (UStaticMeshComponent* C : Bulbs) C->SetMaterial(0, PostLook); }
}

/// Lamps at the start and finish, and posts at the bends, for a new stage or another hour.
void ARallyNight::Put(const rally::Stage& St, ARallyGate& Gate, const ARallyWorld& World)
{
	for (USceneComponent* C : Event) if (C) C->DestroyComponent(); Event.Reset(); Posts->ClearInstances(); Stand.Reset(); bWinter = St.Road == rally::Surf::Snow && !St.Mixed(); if (Now == Day || St.Name == rally::Stage::MapName(rally::Stage::Lab)) return;
	const bool bNight = Now == Night; const float Up = (bNight ? 1.f : 14.f) * (bWinter ? .55f : St.Country == rally::Land::Desert ? .7f : 1.f);      // at dusk a lamp has to be stronger to be seen at all
	auto Foot = [&](double S, double D) { double X, Z; St.At(FMath::Clamp(S, 1.0, St.N - 3.0), D, X, Z); return ToUE(X, World.Ground(X, Z), Z); }; auto Hw = [&](double S) { return (double)St.HW[rally::Clampi((int)S, 0, St.N - 1)]; };
	auto Lit = [&](ULocalLightComponent* L, const FVector& At, float Cd, float Reach, bool bShadows) { L->SetMobility(EComponentMobility::Movable); L->SetupAttachment(RootComponent); L->SetIntensityUnits(ELightUnits::Candelas); L->SetIntensity(Cd * Up); L->SetAttenuationRadius(Reach); L->SetCastShadows(bShadows); L->SetWorldLocation(At); L->SetMaxDrawDistance(30000); L->SetMaxDistanceFadeRange(6000); L->VolumetricScatteringIntensity = .5f; L->bUseTemperature = true; L->RegisterComponent(); Event.Add(L); };
	auto Solid = [&](const TCHAR* Shape, const FTransform& T, float Kind) { UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this); C->SetMobility(EComponentMobility::Movable); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, Shape)); C->SetMaterial(0, PostLook); C->SetCustomPrimitiveDataFloat(0, Kind); C->SetupAttachment(RootComponent); C->SetWorldTransform(T); C->SetCastShadow(false); C->RegisterComponent(); Event.Add(C); };
	// A work lamp on a thin mast behind the barriers. S and D: where it stands; To and Side: what it shines on.
	auto Mast = [&](double S, double D, double To, double Side, bool bShadows)
	{
		for (int32 K = 0; K < 8; K++) { double X, Z; const double Q = S + (K % 2 ? 1 : -1) * ((K + 1) / 2) * .8; St.At(Q, D, X, Z); bool Hit = false; St.TreesNear(X, Z, [&](const rally::Tree& T) { Hit |= FMath::Square(T.X - X) + FMath::Square(T.Z - Z) < 1.2; }); if (!Hit) { S = Q; break; } }
		const FVector F = Foot(S, D), Head = F + FVector(0, 0, 560), Aim = Foot(To, Side) + FVector(0, 0, 150); const FRotator R = (Aim - Head).Rotation();
		Solid(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"), FTransform(FQuat::Identity, F + FVector(0, 0, 270), FVector(.07f, .07f, 5.8f)), 1); Solid(TEXT("/Engine/BasicShapes/Cube.Cube"), FTransform(R, Head, FVector(.14f, .62f, .30f)), 2);
		USpotLightComponent* L = NewObject<USpotLightComponent>(this); L->SetInnerConeAngle(20); L->SetOuterConeAngle(66); L->SetSourceRadius(14); L->Temperature = 4300; L->SetWorldRotation(R); Lit(L, Head + R.Vector() * 24, 1100, 3800, bShadows);
	};
	const double S = St.StartS, F = St.FinishS; for (const int32 Q : { -1, 1 }) { Mast(S - 9.5, Q * (Hw(S) + 3.6), S + 3, -Q * 3.0, Q > 0); Mast(F - 11, Q * (Hw(F) + 3.6), F + 2, -Q * 3.0, Q > 0); } Mast(F + 122, -(Hw(F + 122) + 3.2), F + 131, -2, false);
	// Lamps under the roofs of the tents, wherever the gate has put them.
	TArray<UStaticMeshComponent*> All; Gate.GetComponents(All); for (UStaticMeshComponent* C : All) if (C->GetStaticMesh() && C->GetStaticMesh()->GetName() == TEXT("Tent")) { UPointLightComponent* L = NewObject<UPointLightComponent>(this); L->SetSourceRadius(8); L->Temperature = 3000; Lit(L, C->GetComponentLocation() + FVector(0, 0, 205), 34, 1400, false); }
	// Posts on the outside of tight bends. They bend over when hit, so they are no danger and no part of the simulation.
	TArray<FTransform> T;
	for (const rally::Note& N : St.Notes)
	{
		if (!N.Dir || N.Severity > 4 || N.End <= N.S) continue;
		for (double Q = N.S - 4; Q < N.End + 2; Q += N.Severity > 3 ? 11 : 7)
		{
			if (FMath::Abs(Q - S) < 40 || (Q > F - 50 && Q < F + 30) || Q < 5 || Q > St.N - 5) continue; const double D = -N.Dir * (Hw(Q) + 1.1); double X, Z; St.At(Q, D, X, Z); int M; double Along, Off, Over; St.Locate(X, Z, M, Along, Off, Over); if (FMath::Abs(Along - Q) > 12) continue;      // not on another piece of road
			bool Hit = false; St.TreesNear(X, Z, [&](const rally::Tree& W) { Hit |= FMath::Square(W.X - X) + FMath::Square(W.Z - Z) < .6; }); if (Hit) continue;
			FPost P; P.At = Foot(Q, D); P.Yaw = FMath::RadiansToDegrees((float)St.H[(int)Q]); Stand.Add(P); T.Add(FTransform(FRotator(0, P.Yaw, 0), P.At + FVector(0, 0, 42), FVector(.03f, .11f, 1.0f)));
		}
	}
	if (T.Num()) Posts->AddInstances(T, false, true); UE_LOG(LogRallyNight, Display, TEXT("Hour %d: %d posts at bends, %d things at the start and finish"), Now, Stand.Num(), Event.Num());
}

void ARallyNight::Shine(int32 Hour, const FRallySim& Sim, const FRallyView& V, const ARallyCar& Car, ARallyGate& Gate, const ARallyWorld& World, float Dt)
{
	if (Flush && !--Flush) Forget(false); if (!Hour && Far.IsEmpty()) return; HourNow = Hour; UMaterialInstanceDynamic *Look = Cast<UMaterialInstanceDynamic>(Car.Shell[0]->GetMaterial(0)), *Panes = Cast<UMaterialInstanceDynamic>(Car.Shell[5]->GetMaterial(0)), *Covers = Cast<UMaterialInstanceDynamic>(Car.Shell[8]->GetMaterial(0));
	const bool bNew = Hour != Now || Sim.Layout != Layout; if (!Hour && !bNew) return; if (Far.IsEmpty()) Make();
	if (bNew) { Now = Hour; Layout = Sim.Layout; if (Sim.Stage) Put(*Sim.Stage, Gate, World); for (ULocalLightComponent* L : TArray<ULocalLightComponent*>{ Far[0], Far[1], Near[0], Near[1], Tail[0], Tail[1], Cabin, Studio }) L->SetVisibility(Hour > 0); }
	// What glows by itself in the car's materials: lamps, instruments, and dust on the glass that is lit by the sky. The headlights glare much more than the rest, which shares the one number for the glow.
	const bool bNight = Hour == Night; if (Look) Look->SetScalarParameterValue(TEXT("Glow"), Hour ? bNight ? 26.f : 420.f : 6000.f); if (Look) Look->SetVectorParameterValue(TEXT("LampCol"), FRallySim::Lamps[FMath::Clamp(V.Lamps, 0, FRallySim::LampCount - 1)].C * (Hour ? 9 : 1)); for (UMaterialInstanceDynamic* M : { Panes, Covers }) if (M) M->SetScalarParameterValue(TEXT("Sky"), 1500 * Dim()); for (int32 I = 0; I < 2; I++) Bulbs[I]->SetVisibility(Hour && V.Kind == 4 && V.Style == 0 && !V.Harm.Lamp[I]); if (!Hour) return;
	const int32 Cam = Sim.Mode == ERallyMode::Menu ? 3 : Sim.Camera; if (Look && Cam == 1) Look->SetScalarParameterValue(TEXT("Inside"), bNight ? .07f : .2f); const FTransform& T = Car.Shell[2]->GetComponentTransform(); const FLampAt& Lamp = LampAt[FMath::Clamp(V.Kind, 0, 4)][FMath::Clamp(V.Style, 0, 2)]; const FVector Mid = Lamp.Head; const FQuat Turn = FRotationMatrix::MakeFromXZ(V.Fwd, V.Up).ToQuat();
	const bool* Out = V.Harm.Lamp; const int32 Good = !Out[0] + !Out[1]; float Gain; const FLinearColor C = LampLight(V.Lamps, Gain); const float Up = (bNight ? 1.f : 16.f) * Gain * (bWinter ? .9f : 1.f) * (Cam == 3 ? .15f : 1.f); auto Place = [&](double Fwd, double Right, double High) { return T.TransformPosition(FVector(Mid.X, Mid.Y * Right, Mid.Z)) + Turn.RotateVector(FVector(Fwd, 0, High)); };
	// Mist in the beams is for the view from behind. Seen from the car it would glow right in the middle of the picture, and from the front the long beam would start in mid-air.
	const APlayerController* Pc = GetWorld()->GetFirstPlayerController(); const bool bFront = Cam == 3 || Car.Pose > 0 || (Cam == 2 && Pc && Pc->PlayerCameraManager && FVector::DotProduct(Pc->PlayerCameraManager->GetCameraLocation() - V.Pos, V.Fwd) > 0); const float Mist[2] = { Cam < 2 || bFront ? 0.f : Sim.Cfg.Weather == 1 ? .12f : .25f, Cam < 2 && !bFront ? .02f : .3f }; for (int32 I = 0; I < 2; I++) { if (Far[I]->VolumetricScatteringIntensity != Mist[0]) Far[I]->SetVolumetricScatteringIntensity(Mist[0]); if (Near[I]->VolumetricScatteringIntensity != Mist[1]) Near[I]->SetVolumetricScatteringIntensity(Mist[1]); }
	for (int32 I = 0; I < 2; I++) Bulbs[I]->SetWorldTransform(FTransform(Turn, Place(-5.5, I ? 1 : -1, 0), FVector(.03f, .11f, .11f)));
	// The wide light comes from each lamp, just ahead of its glass so that nothing of the car stands in it. A broken lamp goes out.
	for (int32 I = 0; I < 2; I++) { Near[I]->SetWorldLocationAndRotation(Place(14, I ? 1 : -1, 0), Turn * FQuat(FRotator(-2, I ? 9 : -9, 0))); Near[I]->SetLightColor(C); Near[I]->SetIntensity(Out[I] ? 0 : (bWinter ? 2500 : 3800) * Up); }
	// The long beam starts higher than the lamps: as low as they are it would only graze the road. With both lamps gone a glimmer is left, so that nobody is ever blind.
	for (int32 I = 0; I < 2; I++) { Far[I]->SetWorldLocationAndRotation(Place(20, Good == 1 ? Out[0] ? 1 : -1 : 0, 55), Turn * FQuat(FRotator(1.6f, 0, 0))); Far[I]->SetLightColor(C); Far[I]->SetIntensity((I ? 19000 : 190000) * (Good == 2 ? 1.f : Good == 1 ? .55f : I ? .40f : .08f) * Up); }
	Braking = FMath::Lerp(Braking, V.Brake > .05f ? 1.f : 0.f, 1 - FMath::Exp(-Dt * 25)); for (int32 I = 0; I < 2; I++) { Tail[I]->SetWorldLocationAndRotation(T.TransformPosition(FVector(Lamp.Rear.X - 8, Lamp.Rear.Y * (I ? 1 : -1), Lamp.Rear.Z)), Turn * FQuat(FRotator(-14, 180, 0))); Tail[I]->SetIntensity(Out[2 + I] ? 0 : (.45f + 6 * Braking) * (bWinter ? .6f : 1.f) * (bNight ? 1.f : 14.f)); } if (Look) Look->SetScalarParameterValue(TEXT("Brake"), FMath::Lerp(.07f, 1.f, Braking));      // the tail lamps are on, also through some dirt
	Cabin->SetWorldLocation(V.Pos + Turn.RotateVector(FVector(20, -36, 42))); Cabin->SetIntensity(Cam == 1 ? bNight ? .04f : .5f : 0);
	const FVector Eye = Car.Eye->GetComponentLocation(); Studio->SetIntensity(Cam == 3 ? bNight ? 55 : 500 : 0); if (Cam == 3) { const FVector At = Eye + FVector(0, 0, 220); Studio->SetWorldLocationAndRotation(At, (V.Pos - At).Rotation()); }
	if (PostLook) { const FVector At = Far[0]->GetComponentLocation(); PostLook->SetVectorParameterValue(TEXT("LampP"), FLinearColor(At.X, At.Y, At.Z)); PostLook->SetVectorParameterValue(TEXT("LampF"), FLinearColor(V.Fwd)); PostLook->SetVectorParameterValue(TEXT("LampC"), C * (Good ? 1.f : .2f) * (bNight ? 1.f : 16.f)); PostLook->SetScalarParameterValue(TEXT("Panel"), bNight ? 60 : 900); }
	// Posts the car runs over lie down. They are put up again when the stage is driven again.
	const bool bBack = V.S < LastS - 60; LastS = V.S; bool bMoved = false; const double Lie = FMath::Abs(V.Speed) > .5f ? 150 : 0;
	for (int32 I = 0; I < Stand.Num(); I++)
	{
		FPost& P = Stand[I]; const bool bHit = !P.bDown && FVector::DistSquaredXY(P.At, V.Pos) < Lie * Lie; if (!bHit && !(bBack && P.bDown)) continue; P.bDown = bHit; bMoved = true;
		const FQuat Q = FQuat(FRotator(bHit ? -86 : 0, bHit ? V.Fwd.Rotation().Yaw : P.Yaw, 0)); Posts->UpdateInstanceTransform(I, FTransform(Q, P.At + Q.RotateVector(FVector(0, 0, 42)) + FVector(0, 0, bHit ? 4 : 0), FVector(.03f, .11f, 1.0f)), true, false, true);
	}
	if (bMoved) Posts->MarkRenderStateDirty();
}
