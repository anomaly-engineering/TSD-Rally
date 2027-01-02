#include "RallyDust.h"
#include "RallySim.h"
#include "RallyMesh.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"

ARallyDust::ARallyDust()
{
	PrimaryActorTick.bCanEverTick = false;
	Cards = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Cards")); RootComponent = Cards;
	Cards->SetMobility(EComponentMobility::Movable); Cards->SetCollisionEnabled(ECollisionEnabled::NoCollision); Cards->SetCastShadow(false); Cards->bAffectDistanceFieldLighting = false; Cards->SetVisibleInRayTracing(false);
	Cards->NumCustomDataFloats = 5;
}

void ARallyDust::Burst(const FVector& At, const FVector& Vel, const FLinearColor& Tint, int32 N, float Size, float Deep)
{
	for (; N > 0; N--)
	{
		if (Puffs.Num() >= Most) Puffs.RemoveAtSwap(0, EAllowShrinking::No); FPuff& P = Puffs.AddDefaulted_GetRef(); P.At = At + Dice.VRand() * Size * .35f; P.Vel = Vel * Dice.FRandRange(.5f, 1.3f) + Dice.VRand() * 110; P.Tint = Tint; P.Age = 0; P.Life = Dice.FRandRange(.9f, 2.2f); P.From = Size * .2f; P.To = Size * Dice.FRandRange(.6f, 1.2f); P.Deep = Deep; P.Seed = Dice.FRand(); P.Turn = Dice.FRandRange(0.f, 360.f);
	}
}

void ARallyDust::Blow(const FRallyView& V, float WheelX, const FVector& Eye, float Dt, bool bFrozen, float Wet)
{
	if (!Cards->GetStaticMesh())
	{
		UMaterialInterface* M = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Rally/Materials/M_Dust.M_Dust")); if (!M) return;
		Cards->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"))); Cards->SetMaterial(0, M);
		TArray<FTransform> None; None.Init(FTransform(FQuat::Identity, FVector::ZeroVector, FVector::ZeroVector), Most); Cards->AddInstances(None, false, true);
	}
	if (FVector::Dist(V.Pos, Last) > 3000) Puffs.Reset(); Last = V.Pos; Dt = FMath::Min(Dt, .05f);
	if (!bFrozen)
	{
		const FQuat Turn = FRotationMatrix::MakeFromXZ(V.Fwd, V.Up).ToQuat(); const float Pace = FMath::Abs(V.Speed);
		for (int32 I = 0; I < 4; I++)
		{
			const FRallyView::FWheel& W = V.Wheels[I]; if (!W.Ground) continue;
			const bool Ice = W.On == rally::Surf::Ice, Snow = Ice || W.On == rally::Surf::Snow, Tar = W.On == rally::Surf::Tarmac, Loose = !Snow && !Tar; const float Slide = FMath::Clamp(W.Rho - (Tar ? 1.3f : .8f), 0.f, 3.f);
			const float Rate = Tar ? Slide * FMath::Min(Pace * 2 + 6, 26.f) : FMath::Clamp((Pace - 3) * 1.6f, 0.f, 38.f) * (I < 2 ? .3f : 1.f) * (Ice ? .2f : 1.f) + Slide * FMath::Min(Pace * 1.5f + 4, 18.f) * (Ice ? .5f : 1.f);
			const bool Soaked = Wet > .5f && !Snow;      // no dust in the rain: the tyres throw up a fine spray, brown from gravel
			Owed[I] += (Soaked ? FMath::Clamp((Pace - 5) * 2.2f, 0.f, Tar ? 48.f : 34.f) * (I < 2 ? .45f : 1.f) + Slide * FMath::Min(Pace, 10.f) : Rate) * Dt;
			for (; Owed[I] >= 1; Owed[I] -= 1)
			{
				if (Puffs.Num() >= Most) Puffs.RemoveAtSwap(0, EAllowShrinking::No);
				FPuff& P = Puffs.AddDefaulted_GetRef(); const FVector Foot = V.Pos + Turn.RotateVector(ToUE(I % 2 ? WheelX : -WheelX, V.HubY + W.C - V.Radius + .08, W.Z));
				P.At = Foot - V.Vel * Dt * Dice.FRand() + Dice.VRand() * 12; P.Vel = V.Vel * Dice.FRandRange(.30f, .82f) + Dice.VRand() * (50 + Pace * 3) + FVector(0, 0, Snow ? 90 : Tar ? 55 : 70); P.Age = 0; P.Seed = Dice.FRand(); P.Turn = Dice.FRandRange(0.f, 360.f);
				const float Strong = FMath::Clamp(Pace / 28 + Slide * .3f, .25f, 1.f);
				P.Life = (Snow ? 1.3f : Tar ? 1.6f : 2.6f) * Dice.FRandRange(.7f, 1.3f); P.From = Tar ? 25 : 42; P.To = (Snow ? 240 : Tar ? 230 : 400) * Dice.FRandRange(.7f, 1.25f); P.Deep = (Snow ? .55f : Tar ? .28f : .50f) * Strong; if (bDesert) { P.Life *= 1.35f; P.To *= 1.25f; P.Deep *= 1.15f; }
				P.Tint = Snow ? FLinearColor(.80f, .84f, .90f) : Loose ? bDesert ? FLinearColor(.50f, .365f, .235f) : FLinearColor(.36f, .30f, .235f) : FLinearColor(.55f, .55f, .56f);
				if (Soaked) { P.Life = (Tar ? 1.15f : .8f) * Dice.FRandRange(.6f, 1.3f); P.From = 16; P.To = (Tar ? 210 : 150) * Dice.FRandRange(.6f, 1.3f); P.Deep = (Tar ? .52f : .46f) * FMath::Clamp(Pace / 30, .2f, 1.f); P.Vel = V.Vel * Dice.FRandRange(.45f, .92f) + Dice.VRand() * (40 + Pace * 3) + FVector(0, 0, 50 + Pace * 4); P.Tint = Tar ? FLinearColor(.66f, .69f, .72f) : FLinearColor(.34f, .305f, .26f); }
			}
		}
		for (int32 I = Puffs.Num() - 1; I >= 0; I--)
		{
			FPuff& P = Puffs[I]; P.Age += Dt; if (P.Age > P.Life) { Puffs.RemoveAtSwap(I, EAllowShrinking::No); continue; }
			P.Vel = (P.Vel - FVector(45, 25, 8)) * FMath::Exp(-Dt * 1.25f) + FVector(45, 25, 8); P.At += P.Vel * Dt; P.Turn += Dt * 14 * (P.Seed - .5f);
		}
	}
	TArray<FTransform> T; T.SetNumUninitialized(Most);
	for (int32 I = 0; I < Most; I++)
	{
		if (I >= Puffs.Num()) { T[I] = FTransform(FQuat::Identity, Eye - FVector(0, 0, 5000), FVector::ZeroVector); continue; }
		const FPuff& P = Puffs[I]; const float Q = P.Age / P.Life, Size = FMath::Lerp(P.From, P.To, 1 - FMath::Pow(1 - Q, 3)); const FVector To = (Eye - P.At).GetSafeNormal(); FVector A, B; To.FindBestAxisVectors(A, B); const float S = FMath::DegreesToRadians(P.Turn);
		T[I] = FTransform(FRotationMatrix::MakeFromZX(To, A * FMath::Cos(S) + B * FMath::Sin(S)).ToQuat(), P.At, FVector(Size * 2 / 100));
		// Puffs right in front of the eye would fill the whole picture.
		const float Near = FMath::Clamp((FVector::Dist(Eye, P.At) - 90) / 260, 0.f, 1.f), Data[5] = { P.Deep * FMath::Min(1.f, Q * 22) * FMath::Square(1 - Q) * Near, P.Seed, P.Tint.R, P.Tint.G, P.Tint.B };
		Cards->SetCustomData(I, MakeArrayView(Data, 5), false);
	}
	Cards->BatchUpdateInstancesTransforms(0, T, true, true, true);
}
