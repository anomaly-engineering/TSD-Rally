#include "RallyRain.h"
#include "RallyGame.h"
#include "RallyMesh.h"
#include "RallyNight.h"
#include "RallyWorld.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/StaticMesh.h"
#include "Kismet/KismetMaterialLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialParameterCollection.h"

/// How bright the clouds are, in candela per square metre. A rainy day in a forest has about a tenth of the light of a dry one.
static float CloudLight(bool bWinter) { return (bWinter ? 4200 : 3500) * ARallyNight::Dim(); } // darker flakes and drops

ARallyRain::ARallyRain() { PrimaryActorTick.bCanEverTick = false; RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root")); RootComponent->SetMobility(EComponentMobility::Movable); }

void ARallyRain::Sky(AActor* To, bool bWinter, bool bDesert)
{
	auto Add = [&]<class T>(T*) { T* C = NewObject<T>(To); if constexpr (std::is_base_of_v<USceneComponent, T>) { C->SetMobility(EComponentMobility::Movable); C->SetupAttachment(To->GetRootComponent()); } return C; };
	const float Bright = CloudLight(bWinter); const FLinearColor Tint = bDesert ? FLinearColor(1, .955f, .90f) : FLinearColor(.92f, .965f, 1);
	// The clouds are one closed layer painted on a dome: cheaper than the drifting clouds of a dry day, and the sky light and every puddle take their light from it.
	UStaticMeshComponent* D = Add((UStaticMeshComponent*)nullptr); D->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"))); D->SetCollisionEnabled(ECollisionEnabled::NoCollision); D->SetCastShadow(false); D->bAffectDistanceFieldLighting = false; D->bAffectDynamicIndirectLighting = false; D->SetVisibleInRayTracing(false); D->SetRelativeScale3D(FVector(36000));
	if (UMaterialInterface* M = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Rally/Materials/M_Overcast.M_Overcast"))) { D->SetMaterial(0, M); if (UMaterialInstanceDynamic* I = D->CreateDynamicMaterialInstance(0)) { I->SetScalarParameterValue(TEXT("Lum"), Bright); I->SetVectorParameterValue(TEXT("Tint"), Tint); } } D->RegisterComponent();
	// What is left of the sun: a little more light from one side, from so wide a patch of cloud that no shadow has an edge.
	UDirectionalLightComponent* L = Add((UDirectionalLightComponent*)nullptr); L->SetIntensity(Bright * .42f); L->SetLightColor(Tint); L->SetWorldRotation(FRotator(-58, -128, 0)); L->bAtmosphereSunLight = false; L->LightSourceAngle = 24; L->SpecularScale = 0; L->DynamicShadowDistanceMovableLight = 60000; L->RegisterComponent();
	USkyLightComponent* K = Add((USkyLightComponent*)nullptr); K->bRealTimeCapture = true; K->SetIntensity(1.05f); K->RegisterComponent();
	UExponentialHeightFogComponent* F = Add((UExponentialHeightFogComponent*)nullptr); F->SetFogDensity(bWinter ? .036f : .038f); F->SetFogHeightFalloff(.10f); F->SetFogInscatteringColor(Tint * Bright * .27f); F->SetFogMaxOpacity(1); F->SetVolumetricFog(true); F->SetVolumetricFogScatteringDistribution(.2f); F->SetVolumetricFogExtinctionScale(1); F->SetVolumetricFogDistance(9000); F->SetStartDistance(700); F->SetVolumetricFogStartDistance(700); F->RegisterComponent();
	UPostProcessComponent* P = Add((UPostProcessComponent*)nullptr); P->bUnbound = true; FPostProcessSettings& Q = P->Settings;
	Q.bOverride_AutoExposureMinBrightness = Q.bOverride_AutoExposureMaxBrightness = true; Q.AutoExposureMinBrightness = bWinter ? 11.9f : 9.5f; Q.AutoExposureMaxBrightness = bWinter ? 12.5f : 9.8f; Q.bOverride_AutoExposureBias = true; Q.AutoExposureBias = bWinter ? 1.f : -.85f;
	Q.bOverride_MotionBlurAmount = Q.bOverride_MotionBlurMax = true; Q.MotionBlurAmount = .35f; Q.MotionBlurMax = 3; Q.bOverride_BloomIntensity = true; Q.BloomIntensity = .6f; Q.bOverride_VignetteIntensity = true; Q.VignetteIntensity = .3f;
	// Cool and drained, with less contrast than the dry day.
	Q.bOverride_WhiteTemp = true; Q.WhiteTemp = bWinter ? 5500 : 5900; Q.bOverride_ColorSaturation = true; Q.ColorSaturation = FVector4(.92, .92, .92, 1); Q.bOverride_FilmSlope = Q.bOverride_FilmToe = true; Q.FilmSlope = .82f; Q.FilmToe = .50f; P->RegisterComponent();
}

void ARallyRain::Make()
{
	// All cards of the rain in one mesh. Every point of a card has the same place; the material spreads them out.
	FMeshData D; D.V.Reserve(Drops * 4); D.I.Reserve(Drops * 6);
	for (int32 I = 0; I < Drops; I++)
	{
		const FVector3f At(Dice.FRandRange(-700.f, 700.f), Dice.FRandRange(-700.f, 700.f), Dice.FRandRange(-700.f, 700.f)); const FVector2f R(Dice.FRand(), Dice.FRand()); const uint32 N = D.V.Num();
		for (int32 K = 0; K < 4; K++) { FStaticMeshBuildVertex& V = D.V.AddDefaulted_GetRef(); V.Position = At; V.TangentX = FVector3f(1, 0, 0); V.TangentY = FVector3f(0, 1, 0); V.TangentZ = FVector3f(0, 0, 1); V.UVs[0] = FVector2f(K & 1, K >> 1); V.UVs[1] = R; V.Color = FColor::White; }
		D.I.Append({ N, N + 1, N + 2, N + 2, N + 1, N + 3 });
	}
	UMaterialInterface *Rain = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Rally/Materials/M_Rain.M_Rain")), *Splash = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Rally/Materials/M_Splash.M_Splash"));
	TArray<FMeshData> Lods; Lods.Add(MoveTemp(D)); Cards = MakeRallyMesh(this, Lods, Rain);
	auto Quiet = [this](UStaticMeshComponent* C) { C->SetMobility(EComponentMobility::Movable); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCastShadow(false); C->bAffectDistanceFieldLighting = false; C->bAffectDynamicIndirectLighting = false; C->SetVisibleInRayTracing(false); };
	for (int32 I = 0; I < 2; I++)
	{
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this); Quiet(C); C->SetStaticMesh(Cards); C->SetupAttachment(RootComponent); C->SetBoundsScale(I ? 3.2f : 1.2f); C->RegisterComponent(); Air.Add(C);
		UMaterialInstanceDynamic* M = C->CreateDynamicMaterialInstance(0, Rain); AirLook.Add(M); if (M) { M->SetScalarParameterValue(TEXT("Size"), I ? 2.9f : 1.f); M->SetScalarParameterValue(TEXT("Wide"), I ? 1.5f : 1.f); }
	}
	Hits = NewObject<UInstancedStaticMeshComponent>(this); Quiet(Hits); Hits->NumCustomDataFloats = 3; Hits->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"))); Hits->SetMaterial(0, Splash); Hits->SetupAttachment(RootComponent); Hits->SetUsingAbsoluteLocation(true); Hits->RegisterComponent();
	TArray<FTransform> None; None.Init(FTransform(FQuat::Identity, FVector::ZeroVector, FVector::ZeroVector), Most); Hits->AddInstances(None, false, true); Splashes.SetNum(Most); for (FSplash& S : Splashes) S.Age = Dice.FRand();
	for (const TCHAR* Name : { TEXT("/Game/Rally/Materials/M_RainGlass.M_RainGlass"), TEXT("/Game/Rally/Materials/M_RainGlassTop.M_RainGlassTop") })
		if (UMaterialInterface* Water = LoadObject<UMaterialInterface>(nullptr, Name)) { UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this); Quiet(C); C->SetTranslucentSortPriority(2); C->SetVisibility(false); C->RegisterComponent(); Panes.Add(C); PaneLook.Add(UMaterialInstanceDynamic::Create(Water, this)); }
}

void ARallyRain::Fall(bool bFalls, float Wet, const FRallySim& Sim, const FRallyView& V, const ARallyCar& Car, const ARallyWorld& World, float Dt)
{
	if (Wet != WetNow) { WetNow = Wet; if (UMaterialParameterCollection* C = LoadObject<UMaterialParameterCollection>(nullptr, TEXT("/Game/Rally/Materials/MPC_Weather.MPC_Weather"))) UKismetMaterialLibrary::SetScalarParameterValue(this, C, TEXT("Wet"), Wet); }
	if (IsHidden() == bFalls) SetActorHiddenInGame(!bFalls); if (!bFalls) return; if (!Cards) Make();
	const bool bRun = Sim.Mode == ERallyMode::Run, bFrozen = Sim.Mode == ERallyMode::Pause; const FVector Eye = Car.Eye->GetComponentLocation(); const float Step = bFrozen ? 0 : FMath::Min(Dt, .05f);
	// Where the road lies in snow it snows.
	const bool bFlakes = Sim.Stage && Sim.Stage->Trend(rally::Surf::Snow, V.S) > .5; const FVector Speed = bFlakes ? FVector(70, 45, -135) : FVector(75, 40, -830); Way += Speed * Step;
	const FVector Rel = (Speed - (bRun ? V.Vel : FVector::ZeroVector)) / 55;                 // a streak is as long as a drop moves in the picture while a shutter is open
	FVector2D View2(1600, 900); if (GEngine && GEngine->GameViewport) GEngine->GameViewport->GetViewportSize(View2); const float Px = .75f * FMath::Tan(FMath::DegreesToRadians(Car.Eye->FieldOfView / 2)) / FMath::Max(1.0, View2.X);
	const UStaticMeshComponent* Glass = Car.Shell[5]; const bool bGlass = Glass->GetStaticMesh() && Glass->GetStaticMesh() != Car.Shell[0]->GetStaticMesh(); const FTransform& Tr = Glass->GetComponentTransform();
	// The cabin is as big as the box round its windows.
	FVector Mid = V.Pos - FVector(0, 0, 100000), Half(1); if (bGlass) { const FBoxSphereBounds B = Glass->GetStaticMesh()->GetBounds(); Mid = Tr.TransformPosition(B.Origin - FVector(0, 0, 25)); Half = (B.BoxExtent + FVector(-6, 4, 28)) * Tr.GetScale3D(); }
	auto Four = [](const FVector& P, double W) { return FLinearColor(P.X, P.Y, P.Z, W); }; auto Part = [](double A) { return A - FMath::FloorToDouble(A); };
	for (int32 I = 0; I < Air.Num(); I++)
	{
		const double Box = 1400 * (I ? 2.9 : 1); const FVector O = (Way - Eye) / Box; Air[I]->SetWorldLocation(Eye); UMaterialInstanceDynamic* M = AirLook[I]; if (!M) continue;
		M->SetVectorParameterValue(TEXT("Off"), FLinearColor(Part(O.X), Part(O.Y), Part(O.Z), bFlakes)); M->SetVectorParameterValue(TEXT("Rel"), Four(Rel.GetClampedToMaxSize(95), 0)); M->SetScalarParameterValue(TEXT("Px"), Px); M->SetScalarParameterValue(TEXT("Glow"), bFlakes ? CloudLight(true) * .6f : 0); M->SetScalarParameterValue(TEXT("Strength"), bRun ? 1 + FMath::Min(FMath::Abs(V.Speed), 40.f) * (I ? .03f : -.012f) : 1.f);     // at speed the drops close by would be harsh lines across the picture
		M->SetVectorParameterValue(TEXT("CarP"), Four(Mid - Eye, Half.Y)); M->SetVectorParameterValue(TEXT("CarF"), Four(V.Fwd, Half.X)); M->SetVectorParameterValue(TEXT("CarU"), Four(V.Up, Half.Z));
	}

	// Splashes: each lives a fifth of a second, then the next one starts somewhere else on the road in view.
	const FVector Look = Car.Eye->GetForwardVector(), Right = FVector::CrossProduct(V.Up, V.Fwd); TArray<FTransform> T; T.SetNumUninitialized(Most);
	for (int32 I = 0; I < Most; I++)
	{
		FSplash& S = Splashes[I]; S.Age += Step / S.Life;
		if (S.Age >= 1)
		{
			const float A = FMath::Atan2(Look.Y, Look.X) + Dice.FRandRange(-1.05f, 1.05f), R = 170 + 1300 * FMath::Sqrt(Dice.FRand()); const FVector P = Eye + V.Vel * (bRun ? .1f : 0.f) + FVector(FMath::Cos(A), FMath::Sin(A), 0) * R, Q = P - V.Pos; const double X = P.Y / 100, Z = -P.X / 100;
			int N = 0; double Along = 0, D = 1e9, Over = 0; if (Sim.Stage) Sim.Stage->Locate(X, Z, N, Along, D, Over); const bool bOn = !bFlakes && Sim.Stage && FMath::Abs(D) < Sim.Stage->HW[N] + .3 && Over <= 0 && !(FMath::Abs(Q | V.Fwd) < 215 && FMath::Abs(Q | Right) < 95);
			S.At = bOn ? FVector(P.X, P.Y, World.Ground(X, Z) * 100) : FVector::ZeroVector; S.Age = 0; S.Life = Dice.FRandRange(.16f, .30f); S.Seed = Dice.FRand(); S.Big = bOn ? Dice.FRandRange(5.f, 10.f) : 0;
		}
		FVector To = (Eye - S.At).GetSafeNormal2D(); if (To.IsNearlyZero()) To = FVector::ForwardVector; T[I] = FTransform(FRotationMatrix::MakeFromZX(To, FVector::CrossProduct(To, FVector::UpVector)).ToQuat(), S.At + FVector(0, 0, S.Big * .95f), FVector(S.Big * 2 / 100));
		const float Data[3] = { S.Age, S.Seed, .9f }; Hits->SetCustomData(I, MakeArrayView(Data, 3), false);
	}
	Hits->BatchUpdateInstancesTransforms(0, T, true, true, true);

	// Water on the windows, from the driver's seat. Slow it runs down, fast the wind pushes it up the windscreen and back along the doors.
	const bool bSeat = Sim.Camera == 1 && Sim.Mode != ERallyMode::Menu && Car.Pose <= 0 && bGlass; for (UStaticMeshComponent* C : Panes) if (C->IsVisible() != bSeat) C->SetVisibility(bSeat); if (!bSeat) return;
	const float Pace = bRun ? FMath::Abs(V.Speed) : 0; Run += Step * FMath::Clamp((Pace - 11) * .022f, -.07f, .60f); RunSide += Step * (.05f + Pace * .022f); const bool* Out = V.Harm.Glass;
	for (int32 I = 0; I < Panes.Num(); I++)
	{
		UStaticMeshComponent* C = Panes[I]; UMaterialInstanceDynamic* M = PaneLook[I]; if (C->GetStaticMesh() != Glass->GetStaticMesh()) { C->SetStaticMesh(Glass->GetStaticMesh()); C->SetMaterial(0, M); } C->SetWorldTransform(Tr);
		M->SetScalarParameterValue(TEXT("Run"), Run); M->SetScalarParameterValue(TEXT("RunSide"), RunSide); M->SetScalarParameterValue(TEXT("Many"), bFlakes ? .45f : 1); M->SetScalarParameterValue(TEXT("Lum"), CloudLight(bFlakes) * .36f); M->SetVectorParameterValue(TEXT("GlassOut"), FLinearColor(Out[0], Out[1], Out[2], Out[3]));
	}
}
