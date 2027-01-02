#include "RallyBreak.h"
#include "RallySim.h"
#include "RallyMesh.h"
#include "RallyWorld.h"
#include "RallyDust.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

DEFINE_LOG_CATEGORY_STATIC(LogRallyBreak, Log, All);

using rally::PropKind;

ARallyBreak::ARallyBreak()
{
	PrimaryActorTick.bCanEverTick = false;
	Chips = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Chips")); RootComponent = Chips;
	Chips->SetMobility(EComponentMobility::Movable); Chips->SetCollisionEnabled(ECollisionEnabled::NoCollision); Chips->SetCastShadow(false); Chips->bAffectDistanceFieldLighting = false; Chips->SetVisibleInRayTracing(false); Chips->NumCustomDataFloats = 3;
}

void ARallyBreak::Throw(const FVector& At, const FVector& Vel, const FVector& Size, const FLinearColor& Tint, float Drag)
{
	if (Bits.Num() >= Most) Bits.RemoveAt(0, 1, EAllowShrinking::No);
	FBit& B = Bits.AddDefaulted_GetRef(); B.At = At; B.Vel = Vel; B.Size = Size; B.Spin = Dice.VRand() * Dice.FRandRange(3.f, 16.f); B.Turn = FQuat(Dice.VRand(), Dice.FRandRange(0.f, 6.f)); B.Tint = Tint * Dice.FRandRange(.6f, 1.35f); B.Age = 0; B.Life = Dice.FRandRange(2.5f, 5.f); B.Drag = Drag; B.bLies = false;
}

void ARallyBreak::Burst(const rally::Strike& S, const rally::Snag& P, const FRallyView& V, const ARallyWorld& World, ARallyDust& Dust)
{
	const FVector At = ToUE(S.X, S.Y, S.Z), Off = ToUE(rally::Vec3(S.Dx, 0, S.Dz)) / 100; const float Hard = FMath::Clamp(S.V / 14, .15f, 1.5f); const bool bDesert = World.Dry(), bRock = P.Kind == PropKind::Rock;
	auto Some = [&](float N, const FVector& Size, const FLinearColor& Tint, float Drag, float Up, float High)
	{
		for (int32 I = FMath::RoundToInt(N * FMath::Min(Hard, 1.2f)); I > 0; I--) Throw(At + Dice.VRand() * 22 + FVector(0, 0, Dice.FRand() * High), V.Vel * Dice.FRandRange(.15f, .75f) + Off * Dice.FRandRange(0.f, 160.f) + Dice.VRand() * (90 + 170 * Hard) + FVector(0, 0, Up * Dice.FRandRange(.4f, 1.3f)), Size * Dice.FRandRange(.5f, 1.5f), Tint, Drag);
	};
	const FLinearColor Leaf = bDesert ? FLinearColor(.17f, .15f, .07f) : P.White ? FLinearColor(.045f, .06f, .035f) : FLinearColor(.055f, .095f, .025f), Wood(.34f, .23f, .13f), Bark(.085f, .06f, .042f);
	if (P.Kind == PropKind::Wall || P.Kind == PropKind::Post || P.Kind == PropKind::Crate)
	{
		const bool bWall = P.Kind == PropKind::Wall; using rally::Stuff;
		if (P.Of == Stuff::Straw) Some(60, FVector(7, .5, .3), FLinearColor(.42f, .31f, .12f), 2.4f, 260, 100);
		else if (P.Of == Stuff::Leaves) { Some(34, FVector(4, 3, .25), FLinearColor(.07f, .13f, .025f), 2.6f, 190, 90); Some(8, FVector(9, .8, .8), Bark, .9f, 200, 40); }
		else if (P.Of == Stuff::Wood) Some(bWall ? 22 : S.Broke ? 18 : 6, FVector(9, 1.4, .8), Wood, .6f, 230, 50);
		else if (P.Of == Stuff::Stone) { Some(26, FVector(3, 2.2, 1.6), FLinearColor(.27f, .25f, .22f), .3f, 240, 40); Dust.Burst(At, V.Vel * .2f, FLinearColor(.50f, .46f, .40f), 6, 170, .5f * FMath::Min(Hard, 1.f)); }
		else if (bWall) Some(10, FVector(3, 2, .4), FLinearColor(.12f, .12f, .12f), .5f, 200, 20);
		return;
	}
	if (P.Kind == PropKind::Trunk && bDesert || P.Kind == PropKind::Pulp) { Some(30, FVector(2.6, 1.8, .8), FLinearColor(.10f, .135f, .05f), .5f, 260, 60); Some(10, FVector(1.8, 1.3, .8), FLinearColor(.24f, .27f, .13f), .5f, 220, 40); }
	else if (P.Kind == PropKind::Trunk) { Some(26, FVector(6, 2.2, .8), Bark, .7f, 220, 60); Some(12, FVector(7, 1.2, .8), Wood, .7f, 260, 50); for (int32 I = FMath::RoundToInt(34 * FMath::Min(Hard, 1.2f)); I > 0; I--) Throw(At + FVector(Dice.FRandRange(-210.f, 210.f), Dice.FRandRange(-210.f, 210.f), Dice.FRandRange(250.f, 600.f)), Dice.VRand() * 50, FVector(5, .8, .3) * Dice.FRandRange(.6f, 1.4f), Leaf, 3.2f); }
	else if (P.Kind == PropKind::Young) { Some(30, FVector(5.5, 1.6, .35), Leaf, 2.2f, 200, 130); if (S.Broke) Some(9, FVector(8, 1.3, .9), Wood, .7f, 230, 40); }
	else if (P.Kind == PropKind::Bush) { Some(20, FVector(3.8, 2.4, .25), Leaf, 2.6f, 170, 80); if (S.Broke) Some(6, FVector(9, .6, .6), Bark, 1.2f, 180, 40); }
	else Some(22, FVector(2.4, 1.7, .9), bDesert ? FLinearColor(.24f, .12f, .07f) : FLinearColor(.075f, .072f, .066f), .3f, 260, 20);
	if (P.White && !bRock) { Dust.Burst(At + FVector(0, 0, P.Kind == PropKind::Trunk ? 260 : 60), V.Vel * .25f, FLinearColor(.82f, .86f, .92f), P.Kind == PropKind::Trunk ? 16 : 7, P.Kind == PropKind::Trunk ? 260 : 130, .6f * FMath::Min(Hard, 1.f)); }
	else if (bRock || bDesert) Dust.Burst(At, V.Vel * .3f, bDesert ? FLinearColor(.50f, .365f, .235f) : FLinearColor(.40f, .37f, .33f), 5, 140, .45f * FMath::Min(Hard, 1.f));
}

void ARallyBreak::Step(FRallySim& Sim, const FRallyView& V, const ARallyWorld& World, ARallyDust& Dust, float Dt)
{
	if (!Chips->GetStaticMesh())
	{
		UMaterialInterface* M = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Rally/Materials/M_Chip.M_Chip")); if (!M) return;
		Chips->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"))); Chips->SetMaterial(0, M);
		TArray<FTransform> None; None.Init(FTransform(FQuat::Identity, FVector::ZeroVector, FVector::ZeroVector), Most); Chips->AddInstances(None, false, true);
	}
	TArray<rally::Strike> Hits; TArray<TPair<int32, rally::Snag>> Moved; int32 Now = 0; const bool bOn = Sim.Felled(Hits, Moved, Now) && World.Links.Num() > 0;
	if (bOn && Now != Serial)
	{
		// Driven again from the start: everything stands as before.
		for (const TPair<int32, FBody>& B : Bodies) if (World.Links.IsValidIndex(B.Key)) { const ARallyWorld::FLink& L = World.Links[B.Key]; L.C->UpdateInstanceTransform(L.I, B.Value.Home, true, true, true); if (L.Cap) L.Cap->UpdateInstanceTransform(L.CapI, B.Value.Home, true, true, true); }
		Bodies.Reset(); Serial = Now;
	}
	Dt = FMath::Min(Dt, .05f); if (Sim.Mode == ERallyMode::Pause) return;
	if (bOn) for (const rally::Strike& S : Hits) if (World.Props && S.Prop < (int)World.Props->All.size()) {
		static const bool bTell = FCString::Stristr(FCommandLine::Get(), TEXT("RallyTest=")) != nullptr; const rally::Snag& P = World.Props->All[S.Prop]; Burst(S, P, V, World, Dust);
		if (bTell) UE_LOG(LogRallyBreak, Display, TEXT("Hit kind %d at %.0f m, %.1f m aside, %.0f km/h%s"), (int)P.Kind, V.S, V.D, S.V * 3.6f, S.Broke ? TEXT(", down") : TEXT(""));
	}
	if (bOn) for (const TPair<int32, rally::Snag>& Q : Moved)
	{
		if (!World.Links.IsValidIndex(Q.Key)) continue; const ARallyWorld::FLink& L = World.Links[Q.Key]; if (!L.C) continue; auto Place = [&](const FTransform& T) { L.C->UpdateInstanceTransform(L.I, T, true, true, false); if (L.Cap) L.Cap->UpdateInstanceTransform(L.CapI, T, true, true, false); }; const rally::Snag& P = Q.Value; FBody* B = Bodies.Find(Q.Key);
		if (!B) { B = &Bodies.Add(Q.Key); L.C->GetInstanceTransform(L.I, B->Home, true); B->Turn = B->Home.GetRotation(); B->Pos = B->Home.GetLocation(); }
		const FVector Foot = ToUE(P.X, P.Y, P.Z), Dir = ToUE(rally::Vec3(P.Dx, 0, P.Dz)).GetSafeNormal();
		if (P.Kind == PropKind::Trunk)
		{
			// A grown tree only shudders. Hit again, it starts anew.
			if (P.V != B->Fall) { B->Fall = P.V; B->Age = 0; B->bLies = false; } if (B->bLies) continue; B->Age += Dt; B->bLies = B->Age > 2.5f; B->Tilt = B->bLies ? 0 : B->Fall * .014f * FMath::Exp(-1.9f * B->Age) * FMath::Sin(10 * B->Age);
		}
		else if (P.Kind == PropKind::Crate)
		{
			// Things with flat sides tumble about their middle and come to lie on one of them.
			if (B->bLies) continue; const FVector Half(P.Hz * 100, P.Hx * 100, P.Top * 50);
			if (!B->bFlies) { B->bFlies = true; B->Pos += FVector(0, 0, Half.Z); const float Light = P.Mass < 100 ? 1 : .5f; B->Vel = Dir * P.V * 100 * Dice.FRandRange(.75f, 1.05f) + FVector(0, 0, FMath::Min(P.V * 26, 420.f) * Light); B->Spin = (FVector::CrossProduct(FVector::UpVector, Dir) * FMath::Min(P.V * .8f, 11.f) + Dice.VRand() * 2) * Light; }
			B->Vel.Z -= 981 * Dt; B->Pos += B->Vel * Dt; const FVector Ax = B->Turn.GetAxisX(), Ay = B->Turn.GetAxisY(), Az = B->Turn.GetAxisZ(); const float Low = World.Ground(B->Pos.Y / 100, -B->Pos.X / 100) * 100 + FMath::Abs(Ax.Z) * Half.X + FMath::Abs(Ay.Z) * Half.Y + FMath::Abs(Az.Z) * Half.Z;
			if (B->Pos.Z < Low)
			{
				B->Pos.Z = Low; if (B->Vel.Z < 0) B->Vel.Z *= -.25f; const float K = FMath::Exp(-Dt * 3.5f); B->Vel.X *= K; B->Vel.Y *= K; B->Spin *= FMath::Exp(-Dt * 5);
				if (B->Vel.Size2D() < 250) { B->Spin *= FMath::Exp(-Dt * 12); const FVector A = FMath::Abs(Ax.Z) > FMath::Max(FMath::Abs(Ay.Z), FMath::Abs(Az.Z)) ? Ax : FMath::Abs(Ay.Z) > FMath::Abs(Az.Z) ? Ay : Az; const FQuat Flat = FQuat::FindBetweenNormals(A, FVector(0, 0, A.Z < 0 ? -1 : 1)) * B->Turn; B->Turn = FQuat::Slerp(B->Turn, Flat, FMath::Min(1.f, Dt * 9)); if (B->Vel.Size2D() < 25 && FMath::Abs(A.Z) > .999f) B->bLies = true; }
			}
			if (!B->Spin.IsNearlyZero()) B->Turn = FQuat(B->Spin.GetSafeNormal(), B->Spin.Size() * Dt) * B->Turn;
			Place(FTransform(B->Turn, B->Pos - B->Turn.RotateVector(FVector(0, 0, Half.Z)), B->Home.GetScale3D())); continue;
		}
		else if (P.Kind == PropKind::Rock)
		{
			if (B->bLies) continue; if (!B->bFlies) { B->bFlies = true; B->Vel = Dir * P.V * 100 * Dice.FRandRange(.8f, 1.1f) + FVector(0, 0, FMath::Min(P.V * 22, 330.f)); B->Spin = FVector::CrossProduct(FVector::UpVector, Dir) * FMath::Min(P.V, 14.f) + Dice.VRand() * 2; }
			const float R = P.Top * 45; B->Vel.Z -= 981 * Dt; B->Pos += B->Vel * Dt; const float Floor = World.Ground(B->Pos.Y / 100, -B->Pos.X / 100) * 100 + R * .35f;
			if (B->Pos.Z < Floor) { B->Pos.Z = Floor; if (B->Vel.Z < 0) B->Vel.Z *= -.28f; const float K = FMath::Exp(-Dt * 3.2f); B->Vel.X *= K; B->Vel.Y *= K; B->Spin *= K; if (B->Vel.Size() < 45) B->bLies = true; }
			if (!B->Spin.IsNearlyZero()) B->Turn = FQuat(B->Spin.GetSafeNormal(), B->Spin.Size() * Dt) * B->Turn;
			Place(FTransform(B->Turn, B->Pos, B->Home.GetScale3D())); continue;
		}
		else
		{
			if (B->bLies) continue; const bool bBush = P.Kind != PropKind::Young && P.Kind != PropKind::Post; const float Flat = bBush ? 1.15f : 1.47f;
			// It leans as far as the car has pushed it; once it is down it falls with the car's speed and stays under it.
			if (!P.Down) B->Tilt = FMath::Max(B->Tilt, FMath::Min(P.Bend, 1.f) * .75f); else { B->Fall = FMath::Min(FMath::Max(B->Fall, P.V * .55f) + Dt * 7, 14.f); B->Tilt += B->Fall * Dt; if (B->Tilt >= Flat) { B->Tilt = Flat; B->bLies = true; } }
		}
		const FQuat Lean(FVector::CrossProduct(FVector::UpVector, Dir).GetSafeNormal(), B->Tilt); FVector Size = B->Home.GetScale3D(); if (P.Kind == PropKind::Bush) Size.Z *= 1 - .3f * B->Tilt;
		Place(FTransform(Lean * B->Home.GetRotation(), Foot + Lean.RotateVector(B->Home.GetLocation() - Foot), Size));
	}

	for (int32 I = Bits.Num() - 1; I >= 0; I--)
	{
		FBit& B = Bits[I]; B.Age += Dt; if (B.Age > B.Life) { Bits.RemoveAtSwap(I, EAllowShrinking::No); continue; } if (B.bLies) continue;
		B.Vel.Z -= 981 * Dt; B.Vel *= FMath::Exp(-B.Drag * Dt); B.At += B.Vel * Dt; B.Turn = FQuat(B.Spin.GetSafeNormal(), B.Spin.Size() * Dt) * B.Turn;
		const float Floor = World.Ground(B.At.Y / 100, -B.At.X / 100) * 100 + 1; if (B.At.Z < Floor) { B.At.Z = Floor; B.Vel.Z *= -.25f; B.Vel.X *= .6f; B.Vel.Y *= .6f; B.Spin *= .5f; if (B.Vel.Size() < 40) B.bLies = true; }
	}
	if (Bits.Num() == 0 && Drawn == 0) return; Drawn = Bits.Num();
	TArray<FTransform> T; T.SetNumUninitialized(Most);
	for (int32 I = 0; I < Most; I++)
	{
		if (I >= Bits.Num()) { T[I] = FTransform(FQuat::Identity, V.Pos - FVector(0, 0, 5000), FVector::ZeroVector); continue; }
		const FBit& B = Bits[I]; T[I] = FTransform(B.Turn, B.At, B.Size / 100 * FMath::Min(1.f, (B.Life - B.Age) * 2)); const float Data[3] = { B.Tint.R, B.Tint.G, B.Tint.B }; Chips->SetCustomData(I, MakeArrayView(Data, 3), false);
	}
	Chips->BatchUpdateInstancesTransforms(0, T, true, true, true);
}
