#include "RallyGate.h"
#include "RallyMesh.h"
#include "RallyWorld.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"

DEFINE_LOG_CATEGORY_STATIC(LogRallyGate, Log, All);

ARallyGate::ARallyGate() { PrimaryActorTick.bCanEverTick = false; RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root")); RootComponent->SetMobility(EComponentMobility::Movable); }

bool ARallyGate::Trodden(const rally::Stage& St, double S, double Off)
{
	if (St.Name == rally::Stage::MapName(rally::Stage::Lab)) return false;
	return Off < 8.5 && ((S > St.StartS - 34 && S < St.StartS + 34) || (S > St.FinishS - 44 && S < St.FinishS + 62) || (S > St.StopS() - 14 && S < St.StopS() + 10));
}

void ARallyGate::Room(bool bGarage, const FVector& Car)
{
	if (bGarage == bRoom) return; bRoom = bGarage;
	for (USceneComponent* P : Parts) if (UStaticMeshComponent* C = Cast<UStaticMeshComponent>(P); C && !C->IsA<UInstancedStaticMeshComponent>() && !(C->GetStaticMesh() && C->GetStaticMesh()->GetName() == TEXT("Arch"))) C->SetVisibility(!bGarage || FVector::Dist2D(C->GetComponentLocation(), Car) > 1000);
}

void ARallyGate::SetWet(float Wet) { for (USceneComponent* P : Parts) if (UPrimitiveComponent* C = Cast<UPrimitiveComponent>(P)) C->SetCustomPrimitiveDataFloat(1, Wet); }

void ARallyGate::Count(float Left, float Gone, float Power)
{
	// A red lamp goes out with every second, yellow is the last one, green is go. A bit for each lamp from the top.
	const int32 N = FMath::CeilToInt(Left), Lit = Left > 0 ? (N >= 5 ? 15 : N == 4 ? 14 : N == 3 ? 12 : 8) : Gone < 6 ? 16 : 7, Key = (Lit * 100 + N) * 1000 + FMath::RoundToInt(Power * 200); if (Key == Shown || !Lamps) return;
	Shown = Key; Lamps->SetCustomPrimitiveDataFloat(2, Lit); Lamps->SetCustomPrimitiveDataFloat(3, N); Lamps->SetCustomPrimitiveDataFloat(4, Power);
}

void ARallyGate::Show(std::shared_ptr<const rally::Stage> Stage, const ARallyWorld& World)
{
	for (USceneComponent* C : Parts) if (C) C->DestroyComponent(); Parts.Reset(); bRoom = false;
	const rally::Stage& St = *Stage; if (St.Name == rally::Stage::MapName(rally::Stage::Lab)) return;
	auto Load = [](const FString& N) { UStaticMesh* M = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Rally/Event/%s.%s"), *N, *N)); if (!M) UE_LOG(LogRallyGate, Warning, TEXT("Missing: %s"), *N); return M; };
	auto Hw = [&](double S) { return (double)St.HW[rally::Clampi((int)S, 0, St.N - 1)]; };
	// A place S metres along the road and D to the right of its middle.
	auto On = [&](double S, double D, double& X, double& Z, double& H) { S = FMath::Clamp(S, 1.0, St.N - 3.0); const int I = (int)S; const double T = S - I; H = St.H[I] + (St.H[I + 1] - St.H[I]) * T; X = St.X[I] + (St.X[I + 1] - St.X[I]) * T + FMath::Cos(H) * D; Z = St.Z[I] + (St.Z[I + 1] - St.Z[I]) * T + FMath::Sin(H) * D; };
	auto Foot = [&](double S, double D) { double X, Z, H; On(S, D, X, Z, H); return ToUE(X, World.Ground(X, Z), Z); };
	// Stands facing the cars that come; Turn in degrees to the right.
	auto At = [&](double S, double D, float Turn) { double X, Z, H; On(S, D, X, Z, H); return FTransform(FRotator(0, FMath::RadiansToDegrees(H) + Turn, 0), Foot(S, D)); };
	auto Dress = [&](UStaticMeshComponent* C) { C->SetMobility(EComponentMobility::Movable); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetupAttachment(RootComponent); C->SetWorldPositionOffsetDisableDistance(9000); C->RegisterComponent(); Parts.Add(C); };
	auto Snowy = [&](double S) { return (float)St.Trend(rally::Surf::Snow, S); };
	auto Put = [&](const TCHAR* N, const FTransform& T, double S, const TCHAR* Look = nullptr)
	{
		UStaticMesh* M = Load(N); if (!M) return; UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this); C->SetStaticMesh(M); Dress(C); C->SetWorldTransform(T); C->SetCustomPrimitiveDataFloat(0, Snowy(S));
		if (Look) if (UMaterialInterface* I = LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/Rally/Event/%s.%s"), Look, Look))) C->SetMaterial(0, I);
	};
	// Out of the way of the trees, which stay where the simulation has them.
	auto Free = [&](double& S, double D, double Room) { for (int32 K = 0; K < 12; K++) { double X, Z, H; const double Q = S + (K % 2 ? 1 : -1) * ((K + 1) / 2) * 1.2; On(Q, D, X, Z, H); bool Hit = false; St.TreesNear(X, Z, [&](const rally::Tree& T) { if (FMath::Square(T.X - X) + FMath::Square(T.Z - Z) < Room * Room) Hit = true; }); if (!Hit) { S = Q; return true; } } return false; };
	auto Arch = [&](double S, const TCHAR* Look)
	{
		// It stands on the road's own height, wide enough for the widest road; the legs reach into the ground.
		FTransform T = At(S, 0, 0); T.SetScale3D(FVector(1, rally::Stage::ArchWide(Hw(S)), 1)); Put(TEXT("Arch"), T, S, Look);
	};
	// Barriers stand where the simulation has them, so what is seen is what is hit. The banners come in a new order on every stage.
	constexpr int32 Designs = 14; TArray<FTransform> Ts[Designs]; TArray<int32> Deck; FRandomStream Dice(St.Seed * 31 + 7); int32 Last = -1;
	for (const rally::Fence& W : St.Fences)
	{
		if (W.Kind != rally::Fence::Barrier) continue;
		if (Deck.IsEmpty()) { for (int32 I = 0; I < Designs; I++) Deck.Add(I); for (int32 I = Designs - 1; I > 0; I--) Deck.Swap(I, Dice.RandRange(0, I)); if (Deck.Last() == Last) Deck.Swap(0, Designs - 1); }
		Last = Deck.Pop(); const FVector A = ToUE(W.Ax, World.Ground(W.Ax, W.Az), W.Az), B = ToUE(W.Bx, World.Ground(W.Bx, W.Bz), W.Bz);
		Ts[Last].Add(FTransform((W.Side < 0 ? A - B : W.Side > 0 ? B - A : A - B).Rotation(), (A + B) / 2 - FVector(0, 0, 2)));
	}
	for (int32 I = 0; I < Designs; I++) if (Ts[I].Num()) if (UStaticMesh* M = Load(FString::Printf(TEXT("Barrier%d"), I))) { UInstancedStaticMeshComponent* C = NewObject<UInstancedStaticMeshComponent>(this); C->SetStaticMesh(M); Dress(C); C->AddInstances(Ts[I], false, true); C->SetCustomPrimitiveDataFloat(0, Snowy(St.StartS)); }
	auto Board = [&](int32 K, double S) { for (const float Q : { -1.f, 1.f }) Put(*FString::Printf(TEXT("Board%d"), K), At(S, Q * (Hw(S) + 1.35), Q * 6), S); };
	auto Flags = [&](int32 K, std::initializer_list<double> Ss) { for (double S : Ss) for (const float Q : { -1.f, 1.f }) { FTransform T = At(S, Q * (Hw(S) + 2.0), Q > 0 ? 0 : 180); Put(*FString::Printf(TEXT("Flag%d"), K), T, S); } };
	auto Tent = [&](double S, float Side) { const double D = Side * (Hw(S) + 5.0); if (Free(S, D, 2.7)) Put(TEXT("Tent"), At(S, D, Side > 0 ? 90 : -90), S); };

	const double S = St.StartS, F = St.FinishS; UE_LOG(LogRallyGate, Display, TEXT("Start at %.0f m, half width %.2f; finish at %.0f m, half width %.2f"), S, Hw(S), F, Hw(F));
	Arch(S + 2, TEXT("MI_ArchStart")); Flags(0, { S - 17, S - 5, S + 9, S + 21 });
	Board(2, S - 34); Board(3, S - 13); Board(4, S - .5); Lamps = nullptr; Put(TEXT("Lights"), At(S + .4, -(Hw(S) + .95), -8), S); if (Parts.Num()) Lamps = Cast<UPrimitiveComponent>(Parts.Last()); Shown = -1; Count(0, 1e9f); Tent(S - 5, 1); Tent(S - 14, -1);
	Board(0, F - 100); Arch(F + 1, TEXT("MI_ArchFinish")); Flags(1, { F - 28, F - 14, F + 8, F + 20 });
	Board(1, F - .5); Tent(F - 5, 1); Board(5, St.StopS()); Flags(1, { St.StopS() - 9, St.StopS() + 5 }); Tent(St.StopS() - 2, -1); Board(6, F + 185);
}
