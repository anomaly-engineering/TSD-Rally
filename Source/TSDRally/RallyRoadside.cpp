#include "RallyRoadside.h"
#include "RallyMesh.h"
#include "RallyNight.h"
#include "RallyWorld.h"
#include "Async/ParallelFor.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "TextureResource.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/KismetMaterialLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialParameterCollection.h"
#include "Misc/PackageName.h"
#include "Rally/Public/Car.h"

DEFINE_LOG_CATEGORY_STATIC(LogRoadside, Log, All);
using rally::SmoothStep;

namespace
{
constexpr double Tile = 24, Fine = .5;               // metres: pieces of the paved ground, and the distance of its points
constexpr double Apron = 3.0;                        // it goes on this far past the paving, drawn as the land is
bool Bare() { static const bool b = FParse::Param(FCommandLine::Get(), TEXT("RallyBare")); return b; }

using FPaint = FLinearColor;
/// Colours that houses of a kind are painted in; linear.
const TArray<FPaint>& Palette(const FString& Kind)
{
	static const TMap<FString, TArray<FPaint>> All = {
		{ TEXT("FarmHouse"), { { .62f, .60f, .55f }, { .60f, .50f, .30f }, { .25f, .33f, .26f }, { .28f, .36f, .42f }, { .62f, .60f, .55f }, { .34f, .07f, .045f } } },
		{ TEXT("Barn"), { { .27f, .035f, .022f }, { .24f, .030f, .020f }, { .27f, .25f, .22f }, { .30f, .045f, .025f }, { .055f, .11f, .065f } } },
		{ TEXT("RedHouse"), { { .26f, .030f, .018f }, { .24f, .027f, .017f }, { .28f, .036f, .020f }, { .58f, .37f, .11f }, { .26f, .030f, .018f }, { .58f, .57f, .52f } } },
		{ TEXT("RedBarn"), { { .25f, .030f, .018f }, { .22f, .026f, .017f } } },
		{ TEXT("BoatShed"), { { .26f, .030f, .018f }, { .55f, .34f, .10f }, { .17f, .25f, .30f }, { .26f, .030f, .018f } } },
		{ TEXT("StoneHouse"), { { .10f, .20f, .30f }, { .09f, .17f, .10f }, { .32f, .33f, .32f }, { .22f, .035f, .035f }, { .30f, .36f, .42f } } },
		{ TEXT("Cafe"), { { .07f, .13f, .18f }, { .09f, .17f, .10f } } },
		{ TEXT("DesertShop"), { { .55f, .47f, .35f }, { .58f, .55f, .48f }, { .50f, .33f, .21f } } },
		{ TEXT("Adobe"), { { .50f, .30f, .17f }, { .46f, .25f, .14f }, { .55f, .38f, .23f } } },
		{ TEXT("Trailer"), { { .58f, .57f, .53f }, { .52f, .50f, .38f }, { .33f, .45f, .42f } } },
		{ TEXT("Shop"), { { .58f, .57f, .54f }, { .55f, .52f, .45f } } } };
	static const TArray<FPaint> White = { FPaint(1, 1, 1) }; const TArray<FPaint>* P = All.Find(Kind); return P ? *P : White;
}
/// Lamps that shine on the ground: where they hang in the thing's own axes (x right, y up, z to the front), candela, reach, colour, a cone or all round.
struct FShine { const TCHAR* Kind; FVector At; float Cd, Reach, Kelvin; bool bDown; };
const FShine Shines[] = {
	{ TEXT("Canopy"), { -2.6, 4.2, 0 }, 420, 16, 4600, true }, { TEXT("Canopy"), { 2.6, 4.2, 0 }, 420, 16, 4600, true }, { TEXT("Shop"), { 0, 2.6, 4.6 }, 36, 9, 4200, true },
	{ TEXT("LogCabin"), { .75, 2.0, 3.5 }, 12, 8, 2700, false }, { TEXT("FarmHouse"), { .78, 2.0, 4.5 }, 12, 9, 2700, false }, { TEXT("RedHouse"), { .75, 2.05, 4.1 }, 12, 9, 2600, false }, { TEXT("StoneHouse"), { .85, 2.3, 4.3 }, 14, 9, 2700, false }, { TEXT("Cafe"), { 0, 2.0, 5.0 }, 24, 10, 2900, false },
	{ TEXT("DesertShop"), { 0, 2.4, 4.0 }, 16, 10, 2800, false }, { TEXT("OldCanopy"), { 0, 3.3, .2 }, 40, 11, 3000, true }, { TEXT("Motel"), { -6, 2.7, 2.6 }, 18, 11, 2800, false }, { TEXT("Motel"), { 6, 2.7, 2.6 }, 18, 11, 2800, false }, { TEXT("Trailer"), { -1.2, 2.6, 2.1 }, 10, 8, 2700, false },
	{ TEXT("Adobe"), { .45, 2.2, 4.5 }, 12, 9, 2600, false }, { TEXT("AlpHut"), { -.35, 2.1, 4.8 }, 14, 9, 2700, false }, { TEXT("Refuge"), { -.35, 2.1, 3.0 }, 10, 8, 4000, false }, { TEXT("LiftStation"), { 2.75, 2.4, 3.2 }, 12, 8, 4000, false } };

UStaticMesh* Model(const FString& N) { const FString P = TEXT("/Game/Rally/Roadside/") + N; return FPackageName::DoesPackageExist(P) ? LoadObject<UStaticMesh>(nullptr, *(P + TEXT(".") + N)) : nullptr; }
/// A model by its name, or one of its designs by name and number.
UStaticMesh* Model(const FString& Kind, int32 Look, FString& Name)
{
	static TMap<FString, int32> Designs; int32* N = Designs.Find(Kind);
	if (!N) { int32 K = 0; if (!FPackageName::DoesPackageExist(TEXT("/Game/Rally/Roadside/") + Kind)) while (FPackageName::DoesPackageExist(FString::Printf(TEXT("/Game/Rally/Roadside/%s%d"), *Kind, K))) K++; else K = -1; N = &Designs.Add(Kind, K); if (!K) UE_LOG(LogRoadside, Warning, TEXT("Missing: %s"), *Kind); }
	if (*N == 0) return nullptr; Name = *N < 0 ? Kind : Kind + FString::FromInt(Look % *N); return Model(Name);
}
FQuat Turned(const rally::Prop& P) { return FQuat(FVector::UpVector, P.Angle) * FQuat(FVector::ForwardVector, P.Pitch); }
}

ARallyRoadside::ARallyRoadside() { PrimaryActorTick.bCanEverTick = false; RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root")); RootComponent->SetMobility(EComponentMobility::Movable); }

void ARallyRoadside::Clear(const rally::Stage& S, ARallyWorld& World)
{
	if (Bare()) return;
	const double Rocky = S.Country == rally::Land::Alpine ? 2.6 : S.Country == rally::Land::Desert ? 1.8 : 0;      // boulders of some metres, whose middle has to be that much further away
	for (const rally::Block& B : S.Blocks) { const double L = FMath::Max(B.Hx, B.Hz), W = FMath::Min(B.Hx, B.Hz); const int32 N = FMath::Max(1, FMath::CeilToInt(L / FMath::Max(W, 1.5))); for (int32 I = 0; I < N; I++) { const double T = N == 1 ? 0 : ((I + .5) / N * 2 - 1) * L, A = B.Hx >= B.Hz ? B.Angle : B.Angle + UE_HALF_PI; World.KeepClear(B.X + FMath::Cos(A) * T, B.Z + FMath::Sin(A) * T, W + .9 + Rocky); } }
	// Somebody cuts the bushes between a house and the road.
	for (const rally::Site& Q : S.Sites) if (Q.Kind) for (double A = -Q.R * .8; A <= Q.R * .8; A += 3) { const int32 N = rally::Clampi((int)(Q.S + A), 0, S.N - 1); for (double D = S.HW[N] + 3; D < S.HW[N] + 14; D += 3) { double X, Z; S.At(N, Q.Side * D, X, Z); if (rally::Stage::Noise(X / 7, Z / 7, 64) > -.25) World.KeepClear(X, Z, 2.3); } }
	for (const rally::Lane& L : S.Lanes) for (size_t I = 0; I < L.X.size(); I++) World.KeepClear(L.X[I], L.Z[I], L.HW + .8 + Rocky + 2.6 * FMath::Exp(-(double)I * 2 / 3.2));
	for (const rally::Yard& Y : S.Yards) { const double E = Y.Road == rally::Surf::Grass ? 0 : .7; for (double B = -Y.Hz; B <= Y.Hz + .1; B += 2) for (double A = -Y.Hx; A <= Y.Hx + .1; A += 2) World.KeepClear(Y.X + A * FMath::Cos(Y.Angle) - B * FMath::Sin(Y.Angle), Y.Z + A * FMath::Sin(Y.Angle) + B * FMath::Cos(Y.Angle), 1.5 + E + Rocky); }
}

void ARallyRoadside::Lamp(const FTransform& At, const FVector& Out, float Cd, float Reach, float Kelvin, bool bDown)
{
	ULocalLightComponent* L; if (bDown) { USpotLightComponent* S = NewObject<USpotLightComponent>(this); S->SetInnerConeAngle(40); S->SetOuterConeAngle(80); S->SetSourceRadius(30); S->SetWorldRotation(FRotator(-90, 0, 0)); L = S; } else { UPointLightComponent* P = NewObject<UPointLightComponent>(this); P->SetSourceRadius(6); L = P; }
	L->SetMobility(EComponentMobility::Movable); L->SetupAttachment(RootComponent); L->SetIntensityUnits(ELightUnits::Candelas); L->SetAttenuationRadius(Reach * 100); L->SetCastShadows(false); L->SetWorldLocation(At.TransformPosition(ToUE(Out.X, Out.Y, Out.Z))); L->SetMaxDrawDistance(26000); L->SetMaxDistanceFadeRange(6000); L->VolumetricScatteringIntensity = .4f;
	L->bUseTemperature = true; L->Temperature = Kelvin; L->SetVisibility(false); L->RegisterComponent(); Parts.Add(L); Lamps.Add({ L, Cd });
}

void ARallyRoadside::ParkCar(const rally::Prop& P)
{
	// The cars of the game in one plain colour, without people, as light copies made by Tools/roadside/cars.py; they stand on their wheels as the simulation would have them.
	const bool bMarshal = P.Look >= 10000; const int32 Body = P.Look % 100, K = FMath::Clamp(Body / 10, 0, 4), Sy = Body % 10, Coat = P.Look % 10000 / 100; const auto& Specs = rally::CarSpec::All(); if (K >= (int32)Specs.size()) return; const rally::CarSpec& Q = Specs[K];
	struct FFit { FVector Sc; float Y, Wx, Wheel; }; static const FFit Fit[] = { { { 1, 1, 1 }, 0, .785f, 1 }, { { 1.07, 1.20, 1.10 }, -.014f, .845f, 1.123f }, { { .98, 1, .98 }, 0, .765f, .97f }, { { 1.12, 1.25, 1.235 }, -.042f, .890f, 1.185f }, { { 1, 1, 1 }, 0, .800f, 1.108f } }; const FFit& F = Fit[K];      // as Fits in RallyGame.cpp
	auto Get = [&](const TCHAR* N) { return LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Rally/Cars/Car%d%d/%s.%s"), K, Sy, N, N), nullptr, LOAD_NoWarn | LOAD_Quiet); };
	UStaticMesh* Shell = Get(TEXT("Paint")); if (!Shell) return;
	TObjectPtr<UMaterialInstanceDynamic>& Look = Paints.FindOrAdd(P.Look);
	if (!Look)
	{
		static const FLinearColor Coats[] = { { .55f, .55f, .54f }, { .16f, .17f, .18f }, { .24f, .020f, .018f }, { .020f, .055f, .15f }, { .35f, .37f, .38f }, { .030f, .085f, .050f }, { .33f, .25f, .15f } }; const FLinearColor C = bMarshal ? FLinearColor(.60f, .60f, .58f) : Coats[Coat % 7], B = bMarshal ? FLinearColor(.62f, .115f, .008f) : C;
		Look = UMaterialInstanceDynamic::Create(Shell->GetMaterial(0), this); Look->SetVectorParameterValue(TEXT("ColA"), C); Look->SetVectorParameterValue(TEXT("ColB"), B); Look->SetVectorParameterValue(TEXT("ColC"), B); Look->SetScalarParameterValue(TEXT("Pattern"), 3); Look->SetScalarParameterValue(TEXT("Metal"), bMarshal ? 0 : .3f); Look->SetScalarParameterValue(TEXT("Glow"), 0);
		if (!bMarshal) { if (!Blank) { Blank = UTexture2D::CreateTransient(4, 4, PF_B8G8R8A8); FTexture2DMipMap& Mip = Blank->GetPlatformData()->Mips[0]; FMemory::Memzero(Mip.BulkData.Lock(LOCK_READ_WRITE), 64); Mip.BulkData.Unlock(); Blank->SRGB = true; Blank->UpdateResource(); } Look->SetTextureParameterValue(TEXT("Livery"), Blank); }      // no start number
	}
	// The ground below the four wheels gives its height and how it leans. A parked car looks the way of its own -z, the thing's front is +z.
	const double C = FMath::Cos(P.Angle), S = FMath::Sin(P.Angle); auto G = [&](double X, double Z) { return Land->Ground(P.X + X * C - Z * S, P.Z + X * S + Z * C); }; const double W = F.Wx, Zf = -Q.WheelF, Zr = -Q.WheelR;
	const double A = G(-W, Zf), B = G(W, Zf), D = G(-W, Zr), E = G(W, Zr), Mid = (A + B) / 2 + ((D + E) / 2 - (A + B) / 2) * (Zf / (Zf - Zr));
	const FVector Fwd = FVector(-(-S), C, 0), X3 = ToUE(-S * (Zf - Zr), (A + B - D - E) / 2, C * (Zf - Zr)).GetSafeNormal(), R3 = ToUE(-C * 2 * W, (A + D - B - E) / 2, -S * 2 * W).GetSafeNormal(); const FVector Up = FVector::CrossProduct(X3, R3).GetSafeNormal(); (void)Fwd;
	USceneComponent* Root = NewObject<USceneComponent>(this); Root->SetMobility(EComponentMobility::Movable); Root->SetupAttachment(RootComponent); Root->SetWorldLocationAndRotation(ToUE(P.X, Mid + Q.Radius - .012 - Q.HubY0 - .055, P.Z), FRotationMatrix::MakeFromXZ(X3, Up.Z < 0 ? -Up : Up).ToQuat()); Root->RegisterComponent(); Parts.Add(Root);
	auto Put = [&](UStaticMesh* M, const FTransform& T, bool bOwn, bool bShade) { if (!M) return; UStaticMeshComponent* Co = NewObject<UStaticMeshComponent>(this); Co->SetMobility(EComponentMobility::Movable); Co->SetCollisionEnabled(ECollisionEnabled::NoCollision); Co->SetStaticMesh(M); if (!bOwn) Co->SetMaterial(0, Look); Co->SetCastShadow(bShade); Co->SetCullDistance(22000); Co->SetupAttachment(Root); Co->SetRelativeTransform(T); Co->RegisterComponent(); Parts.Add(Co); };
	const FTransform In(FQuat::Identity, FVector(0, 0, F.Y * 100), FVector(F.Sc.Z, F.Sc.X, F.Sc.Y)); UStaticMesh* Light = Model(FString::Printf(TEXT("Parked%d%d"), K, Sy)); if (Light) Put(Light, In, false, true); else for (const TCHAR* N : { TEXT("Paint"), TEXT("Trim"), TEXT("Lamps"), TEXT("Cabin"), TEXT("FrontBumper"), TEXT("RearBumper") }) Put(Get(N), In, false, true); Put(Get(TEXT("Lens")), In, true, false);
	UStaticMesh* Own = Get(TEXT("Glass")); if (Own) Put(Own, In, true, false);
	UStaticMesh* Wh = Model(FString::Printf(TEXT("Parked%d%dWheel"), K, Sy)); if (!Wh) Wh = Get(TEXT("Wheel")); for (int32 I = 0; I < 4; I++) { const bool bL = I % 2 == 0; Put(Wh, FTransform(FQuat(FVector::UpVector, I < 2 ? .12f : 0.f) * FQuat(FVector::RightVector, I * 1.3f), ToUE(bL ? -F.Wx : F.Wx, Q.HubY0 + .055, I < 2 ? Q.WheelF : Q.WheelR), FVector(F.Wheel, bL ? -F.Wheel : F.Wheel, F.Wheel)), false, true); }
}

void ARallyRoadside::Show(std::shared_ptr<const rally::Stage> Stage, const ARallyWorld& World)
{
	const double T0 = FPlatformTime::Seconds(); for (USceneComponent* C : Parts) if (C) C->DestroyComponent(); Parts.Reset(); Held.Reset(); Lamps.Reset(); Paints.Reset(); Shown.Reset(); Now = -1; St = Stage; Land = &World; if (Bare() || St->Props.empty()) return;
	const rally::Stage& S = *St; bWhite = S.Road == rally::Surf::Snow && !S.Mixed(); Pave(); const double T1 = FPlatformTime::Seconds();
	struct FGroup { UStaticMesh* Mesh = nullptr; TArray<FTransform> At; TArray<float> Data; TArray<int32> Of; bool bCap = false, bSmall = false, bEvent = false; }; TMap<FString, FGroup> All;
	Shown.SetNum(S.Props.size()); int32 No = -1;
	for (const rally::Prop& P : S.Props)
	{
		No++; 		const FString Kind = UTF8_TO_TCHAR(rally::Stage::Thing(P.Kind)); if (Kind == TEXT("Car")) { ParkCar(P); continue; }
		const bool bEvent = Kind == TEXT("CrowdBarrier"); const int32 Look = FMath::Max(0, P.Look); FString Name; UStaticMesh* M = nullptr;
		if (bEvent) { Name = FString::Printf(TEXT("Barrier%d"), Look % 14); M = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Rally/Event/%s.%s"), *Name, *Name)); } else M = Model(Kind, Look, Name);
		if (!M) continue; const FTransform T(Turned(P), ToUE(P.X, P.Y - (bEvent ? .02 : 0), P.Z), FVector(1, P.Long, 1));
		const TArray<FPaint>& Coats = Palette(Kind); const FPaint C = Coats[Look / 7 % Coats.Num()]; const float Rnd = FMath::Frac(FMath::Abs(P.X * .137 + P.Z * .311));
		auto Add = [&](const FString& N, UStaticMesh* Mesh) { FGroup& G = All.FindOrAdd(N); G.Mesh = Mesh; G.bEvent = bEvent; G.At.Add(T); G.Of.Add(No); G.bCap = N.EndsWith(TEXT("Snow")); G.Data.Append({ P.Snow, C.R, C.G, C.B, Rnd }); };
		Add(Name, M); if (P.Snow > .55f) if (UStaticMesh* Cap = Model(Name + TEXT("Snow"))) Add(Name + TEXT("Snow"), Cap);
		for (const FShine& L : Shines) if (Kind == L.Kind) Lamp(T, L.At, L.Cd, L.Reach, L.Kelvin, L.bDown);
	}
	for (auto& [Name, G] : All)
	{
		UInstancedStaticMeshComponent* C = NewObject<UInstancedStaticMeshComponent>(this); C->SetMobility(EComponentMobility::Movable); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetStaticMesh(G.Mesh); C->SetupAttachment(RootComponent); C->NumCustomDataFloats = G.bEvent ? 0 : 5;
		const double Size = G.Mesh->GetBounds().SphereRadius; C->SetCastShadow(Name != TEXT("Wire") && Name != TEXT("LiftCable")); if (Size < 120) C->SetCullDistances(22000, 26000); C->SetWorldPositionOffsetDisableDistance(9000); C->RegisterComponent(); C->AddInstances(G.At, false, true);
		for (int32 I = 0; I < G.Of.Num(); I++) { FShown& Q = Shown[G.Of[I]]; if (G.bCap) { Q.Cap = C; Q.CapI = I; } else { Q.C = C; Q.I = I; } }
		if (G.bEvent) C->SetCustomPrimitiveDataFloat(0, bWhite); else { for (int32 I = 0; I < G.At.Num(); I++) for (int32 K = 0; K < 5; K++) C->SetCustomDataValue(I, K, G.Data[I * 5 + K], false); C->MarkRenderStateDirty(); } Parts.Add(C);
	}
	UE_LOG(LogRoadside, Display, TEXT("Beside the road: %d places, %d side roads and drives, %d things of %d models, %d lamps; ground %.2f s, things %.2f s"), (int32)S.Sites.size(), (int32)S.Lanes.size(), (int32)S.Props.size(), All.Num(), Lamps.Num(), T1 - T0, FPlatformTime::Seconds() - T1);
	for (const rally::Site& Q : S.Sites) UE_LOG(LogRoadside, Display, TEXT("  %s at %.0f m, %s"), UTF8_TO_TCHAR(rally::Stage::PlaceName(Q.Kind)), Q.S, Q.Side > 0 ? TEXT("right") : TEXT("left"));
}

void ARallyRoadside::Stand(ARallyWorld& World) const
{
	if (!St || Shown.IsEmpty() || !World.Props) return; std::vector<int> Of; St->Stand(*World.Props, Of);
	for (const int I : Of) { const FShown& Q = Shown[I]; World.Links.Add({ Q.C, Q.I, Q.Cap, Q.CapI }); }
	UE_LOG(LogRoadside, Display, TEXT("Beside the road: %d to hit"), (int32)Of.size());
}

/// The ground of side roads, drives and yards: a fine mesh a finger above the land, with the same material, so that paving runs out into grass where it ends.
void ARallyRoadside::Pave()
{
	const rally::Stage& S = *St; UMaterialInterface* Mat = Cast<UMaterialInterface>(Land->LandMaterial.TryLoad()); TSet<FIntPoint> Want;
	auto Touch = [&](double X, double Z, double R) { for (int32 J = FMath::FloorToInt((Z - R) / Tile); J <= FMath::FloorToInt((Z + R) / Tile); J++) for (int32 I = FMath::FloorToInt((X - R) / Tile); I <= FMath::FloorToInt((X + R) / Tile); I++) Want.Add({ I, J }); };
	for (const rally::Lane& L : S.Lanes) for (size_t I = 0; I < L.X.size(); I++) Touch(L.X[I], L.Z[I], L.HW + Apron + 3.5); for (const rally::Yard& Y : S.Yards) if (Y.Road != rally::Surf::Grass) for (double B = -Y.Hz; B <= Y.Hz; B += 4) for (double A = -Y.Hx; A <= Y.Hx; A += 4) Touch(Y.X + A * FMath::Cos(Y.Angle) - B * FMath::Sin(Y.Angle), Y.Z + A * FMath::Sin(Y.Angle) + B * FMath::Cos(Y.Angle), Apron + 4);
	const TArray<FIntPoint> Tiles = Want.Array(); TArray<TArray<FMeshData>> Lods; Lods.SetNum(Tiles.Num());
	ParallelFor(Tiles.Num(), [&](int32 T)
	{
		const double X0 = Tiles[T].X * Tile, Z0 = Tiles[T].Y * Tile; const FVector Mid = ToUE(X0 + Tile / 2, 0, Z0 + Tile / 2);
		for (int32 L = 0; L < 3; L++)
		{
			const double Step = Fine * (1 << L); const int32 N = FMath::RoundToInt(Tile / Step) + 1, W = N + 2; TArray<FVector3f> P; P.SetNumUninitialized(W * W); TArray<uint8> In; In.SetNumZeroed(W * W); TArray<FStaticMeshBuildVertex> Q; Q.SetNum(W * W); bool bAny = false;
			for (int32 J = 0; J < W; J++) for (int32 I = 0; I < W; I++)
			{
				const double X = X0 + (I - 1) * Step, Z = Z0 + (J - 1) * Step; rally::Stage::Paving Lay; const double D = S.PaveDist(X, Z, &Lay); int M; double Along, Across, Over; S.Locate(X, Z, M, Along, Across, Over); const double Ad = FMath::Max(FMath::Abs(Across), Over > 0 ? Over + S.HW[M] : 0) - S.HW[M]; const int32 K = J * W + I;
				In[K] = D < Apron && Ad > 6.1; bAny |= In[K] && I && J && I <= N && J <= N;
				// It dips below the land along its rim, so the two meet without a step.
				const double Rim = FMath::Min(SmoothStep(Apron, Apron - 1, D), SmoothStep(6.1, 6.9, Ad)); P[K] = FVector3f(ToUE(X, S.HeightSD(Along, Across, X, Z, false, Over) + .022 * Rim - .006 * (1 - Rim), Z) - Mid);
				const double Off = SmoothStep(-.35, .55, D + .35 * rally::Stage::Noise(X / 1.1, Z / 1.1, 62)), Wood = .5 + .9 * rally::Stage::Noise(X / 45, Z / 45, 13); const double Snow = S.Mixed() ? S.Share(rally::Surf::Snow, Along, FMath::Clamp(Across, -30.0, 30.0), .35) : S.Road == rally::Surf::Snow ? 1 : 0;
				const double White = S.Country == rally::Land::Desert ? FMath::Lerp(.25 + .4 * rally::Stage::Noise(X / 9, Z / 9, 88), .35 + .75 * rally::Stage::Noise(X / 38, Z / 38, 88), Off) : S.Country == rally::Land::Alpine ? S.SnowOn(X, Z, S.BaseAt(X, Z)) * (.35 + .65 * Off) : Snow;
				const double Track = (FMath::Abs(Lay.Across) - .8) / .3, Worn = Lay.Across < 30 ? FMath::Exp(-Track * Track) : .35 + .5 * rally::Stage::Noise(X / 2.5, Z / 2.5, 71);
				auto C = [](double V) { return (uint8)FMath::Clamp(FMath::RoundToInt(V * 255), 0, 255); };
				Q[K].Color = FColor(C(White), C(Lay.Road == rally::Surf::Tarmac ? 1 : 0), C(Off), C(FMath::Lerp(Snow > .5 ? .25 * Worn : Worn, Wood * SmoothStep(.6, 1, Off), Off))); Q[K].UVs[0] = FVector2f(50 + FMath::Fmod(Lay.Across, 50.0), Lay.Along); Q[K].UVs[1] = FVector2f(1000, 0);
			}
			if (!bAny) { Lods[T].Reset(); return; }
			FMeshData& M = Lods[T].AddDefaulted_GetRef(); M.Screen = L == 0 ? 1.f : L == 1 ? .5f : .2f; TArray<int32> At; At.Init(-1, W * W);
			auto Vert = [&](int32 K) { if (At[K] < 0) { FStaticMeshBuildVertex& V = Q[K]; V.Position = P[K]; const FVector3f A = P[K + 1] - P[K - 1], B = P[K + W] - P[K - W]; FVector3f Nn = FVector3f::CrossProduct(A, B).GetSafeNormal(); if (Nn.Z < 0) Nn = -Nn; V.TangentZ = Nn; V.TangentX = (A - Nn * FVector3f::DotProduct(A, Nn)).GetSafeNormal(); V.TangentY = FVector3f::CrossProduct(Nn, V.TangentX); At[K] = M.V.Add(V); } return (uint32)At[K]; };
			for (int32 J = 1; J < N; J++) for (int32 I = 1; I < N; I++) { const int32 K = J * W + I; if (!In[K] || !In[K + 1] || !In[K + W] || !In[K + W + 1]) continue; const uint32 A = Vert(K), B = Vert(K + 1), C = Vert(K + W), D = Vert(K + W + 1);
				// Clockwise seen from above.
				if (FVector3f::CrossProduct(P[K + 1] - P[K], P[K + W] - P[K]).Z < 0) M.I.Append({ A, B, C, B, D, C }); else M.I.Append({ A, C, B, B, C, D }); }
			if (M.I.IsEmpty()) { if (L == 0) Lods[T].Reset(); else Lods[T].Pop(); return; }
		}
	});
	int32 Made = 0; for (int32 T = 0; T < Tiles.Num(); T++) if (Lods[T].Num())
	{
		UStaticMesh* M = MakeRallyMesh(this, Lods[T], Mat); Held.Add(M); UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this); C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(M); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCastShadow(false); C->SetReceivesDecals(true);
		C->SetupAttachment(RootComponent); C->SetRelativeLocation(ToUE((Tiles[T].X + .5) * Tile, 0, (Tiles[T].Y + .5) * Tile)); C->RegisterComponent(); Parts.Add(C); Made++;
	}
	UE_LOG(LogRoadside, Display, TEXT("Paving: %d pieces"), Made);
}

void ARallyRoadside::Shine(int32 Hour, const FVector& Car)
{
	if (Hour != Now)
	{
		Now = Hour; const float Up = (Hour == ARallyNight::Night ? 1.f : 14.f) * (bWhite ? .55f : 1.f); for (const FLamp& L : Lamps) { L.L->SetIntensity(L.Cd * Up); L.L->SetVisibility(Hour != ARallyNight::Day); }
		if (UMaterialParameterCollection* M = LoadObject<UMaterialParameterCollection>(nullptr, TEXT("/Game/Rally/Roadside/MPC_Roadside.MPC_Roadside"))) { UKismetMaterialLibrary::SetScalarParameterValue(this, M, TEXT("Power"), ARallyNight::Dim()); UKismetMaterialLibrary::SetScalarParameterValue(this, M, TEXT("Share"), Hour == ARallyNight::Day ? 0.f : Hour == ARallyNight::Dusk ? .5f : .38f); UKismetMaterialLibrary::SetScalarParameterValue(this, M, TEXT("Lamps"), Hour == ARallyNight::Day ? .12f : 1.f); }
	}
	// Picture tool: -RallyPlaceLook=Back,Up,Over stands so many metres before the place nearest to the car, Up metres over the road and Over metres to the place's side of its middle, and looks at it. Use with -RallyShots=.
	static FString Look; static bool bRead = false; if (!bRead) { bRead = true; FParse::Value(FCommandLine::Get(), TEXT("RallyPlaceLook="), Look, false); } if (Look.IsEmpty() || !St || St->Sites.empty()) return;
	TArray<FString> L; Look.ParseIntoArray(L, TEXT(",")); const double Back = FCString::Atod(*L[0]), High = L.Num() > 1 ? FCString::Atod(*L[1]) : 1.3, Out = L.Num() > 2 ? FCString::Atod(*L[2]) : 0; int N; double S, D, O; St->Locate(Car.Y / 100, -Car.X / 100, N, S, D, O);
	const rally::Site* Best = nullptr; for (const rally::Site& Q : St->Sites) if (!Best || FMath::Abs(Q.S - S) < FMath::Abs(Best->S - S)) Best = &Q;
	if (static const bool bCost = FParse::Param(FCommandLine::Get(), TEXT("RallyPlaceCost")); bCost)      // what it costs at this place: there and gone in turns of 40 frames, as ARallyCrowd does
	{
		const int32 Place = (int32)(Best - St->Sites.data()); if (Place != Costed) { Costed = Place; Frames = -60; Took[0].Reset(); Took[1].Reset(); } const int32 F = Frames++, Off = F / 40 % 2; if (F >= 0) { if (F % 40 == 0) SetActorHiddenInGame(Off == 1); if (F % 40 >= 15) Took[Off].Add(GetWorld()->GetDeltaSeconds() * 1000); }
		if (F > 0 && F % 320 == 319) { float Q[2]; for (int32 I = 0; I < 2; I++) { Took[I].Sort(); Q[I] = Took[I][Took[I].Num() / 4]; } UE_LOG(LogRoadside, Display, TEXT("Cost of %s at %.0f m: %.2f ms a frame with it, %.2f without, %+.2f"), UTF8_TO_TCHAR(rally::Stage::PlaceName(Best->Kind)), Best->S, Q[0], Q[1], Q[0] - Q[1]); }
	}
	double X, Z; St->At(FMath::Clamp(Best->S - Back, 1.0, St->N - 3.0), Best->Side * Out, X, Z);
	if (!Lens) { Lens = GetWorld()->SpawnActor<ACameraActor>(); Lens->GetCameraComponent()->SetFieldOfView(75); Lens->GetCameraComponent()->bConstrainAspectRatio = false; } const FVector At = ToUE(X, Land->Ground(X, Z) + High, Z), To = ToUE(Best->X, Land->Ground(Best->X, Best->Z) + 1.8, Best->Z); Lens->SetActorLocationAndRotation(At, (To - At).Rotation());
	if (APlayerController* Pc = GetWorld()->GetFirstPlayerController(); Pc && Pc->GetViewTarget() != Lens) Pc->SetViewTarget(Lens);
}
