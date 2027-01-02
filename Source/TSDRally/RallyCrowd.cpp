#include "RallyCrowd.h"
#include "RallyMesh.h"
#include "RallySim.h"
#include "RallyWorld.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

DEFINE_LOG_CATEGORY_STATIC(LogRallyCrowd, Log, All);

namespace
{
constexpr double Least = 8, LeastOut = 14, TapeAt = 7, Shy = 5;      // metres from the road's edge; Shy: how near the car may come to a person
constexpr int32 PerMan = 15;                                        // numbers given to the material for each person, see Tools/people_import.py

enum class ETrousers : uint8 { Jeans, Outdoor, Dark };
/// Everybody there is. Often: how common. Room: metres to the next person. Rain: 1 only when dry, 2 only in the rain (takes the place of the one before it). Pair: 1 talks to the next one in the list, 2 comes only with the one before.
struct FType { const TCHAR* Name; float Often, Room; ETrousers Legs; int32 Rain = 0, Pair = 0; bool bSits = false, bLight = false; };      // bLight: not dressed for snow
const FType Types[] = {
	{ TEXT("Tom"), 1.1f, .85f, ETrousers::Jeans },
	{ TEXT("Ann"), 1, .85f, ETrousers::Dark },
	{ TEXT("Gus"), .9f, .95f, ETrousers::Outdoor },
	{ TEXT("Eva"), .9f, .9f, ETrousers::Jeans },
	{ TEXT("Ben"), .8f, 1, ETrousers::Outdoor },
	{ TEXT("Sam"), .7f, 1.1f, ETrousers::Outdoor },
	{ TEXT("Mia"), .9f, .85f, ETrousers::Jeans, 0, 0, false, true },
	{ TEXT("Leo"), .7f, .95f, ETrousers::Jeans, 0, 0, false, true },
	{ TEXT("Nora"), .9f, .95f, ETrousers::Outdoor },
	{ TEXT("Ulf"), .45f, 1.5f, ETrousers::Outdoor, 0, 0, true },
	{ TEXT("Ida"), .45f, 1.2f, ETrousers::Jeans, 0, 0, true },
	{ TEXT("Kim"), .9f, .85f, ETrousers::Dark, 0, 1 },
	{ TEXT("Per"), 0, .85f, ETrousers::Outdoor, 0, 2 },
	{ TEXT("Rolf"), .6f, 1.1f, ETrousers::Outdoor, 1 },
	{ TEXT("RolfRain"), 0, 1.1f, ETrousers::Outdoor, 2 },
	{ TEXT("Lin"), .6f, 1.1f, ETrousers::Jeans, 1 },
	{ TEXT("LinRain"), 0, 1.1f, ETrousers::Jeans, 2 },
	{ TEXT("Bea"), .8f, 1.1f, ETrousers::Dark, 0, 0, false, true },
	{ TEXT("Jon"), .9f, .95f, ETrousers::Jeans },
	{ TEXT("Ivo"), .9f, .95f, ETrousers::Outdoor },
	{ TEXT("Fay"), .6f, 1.5f, ETrousers::Jeans },
	{ TEXT("Zoe"), .7f, 1.1f, ETrousers::Outdoor },
	{ TEXT("Max"), .6f, .95f, ETrousers::Outdoor },
};

FLinearColor Pick(TArrayView<const FLinearColor> From, FRandomStream& R) { FLinearColor C = From[R.RandHelper(From.Num())]; const float L = R.FRandRange(.82f, 1.15f); return FLinearColor(C.R * L, C.G * L, C.B * L); }
// Colours as one sees them at a real rally in the woods: mostly dark, green, blue and grey, now and then something bright. Linear values.
const FLinearColor Jackets[] = { { .012f, .013f, .016f }, { .013f, .013f, .014f }, { .018f, .028f, .055f }, { .022f, .040f, .085f }, { .030f, .042f, .026f }, { .055f, .062f, .034f }, { .050f, .052f, .055f }, { .105f, .105f, .105f }, { .150f, .022f, .018f }, { .080f, .016f, .022f }, { .240f, .085f, .016f }, { .025f, .095f, .110f }, { .150f, .120f, .075f }, { .075f, .045f, .025f }, { .040f, .085f, .160f }, { .270f, .200f, .045f }, { .030f, .075f, .045f } };
const FLinearColor Trims[] = { { .012f, .012f, .013f }, { .020f, .021f, .024f }, { .060f, .062f, .066f }, { .018f, .026f, .045f }, { .035f, .040f, .028f } };
const FLinearColor Jeans[] = { { .030f, .048f, .090f }, { .045f, .070f, .120f }, { .018f, .028f, .055f }, { .080f, .110f, .160f }, { .020f, .021f, .025f } };
const FLinearColor Outdoor[] = { { .075f, .066f, .046f }, { .045f, .046f, .034f }, { .110f, .092f, .062f }, { .030f, .031f, .033f }, { .060f, .062f, .062f }, { .016f, .016f, .018f } };
const FLinearColor Dark[] = { { .012f, .012f, .014f }, { .020f, .021f, .026f }, { .018f, .020f, .035f } };
const FLinearColor Hats[] = { { .014f, .014f, .016f }, { .055f, .056f, .058f }, { .020f, .030f, .060f }, { .130f, .024f, .020f }, { .045f, .055f, .032f }, { .160f, .135f, .095f }, { .200f, .110f, .025f }, { .230f, .225f, .215f } };
}

ARallyCrowd::ARallyCrowd()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root")); RootComponent->SetMobility(EComponentMobility::Movable);
}

/// Metres from the road's edge, from the nearest piece of road there is.
double ARallyCrowd::Away(double X, double Z, int& N, double& S, double& D) const { double Over; St->Locate(X, Z, N, S, D, Over); return FMath::Max(FMath::Abs(D), Over) - St->HW[N]; }

/// The height of the land as ARallyWorld draws it close by: flat pieces between points two metres apart. Feet have to stand on that, not on the finer ground the car feels.
double ARallyCrowd::Drawn(double X, double Z) const
{
	const double Step = rally::Stage::Cell / 2, U = (X - St->GX) / Step, V = (Z - St->GZ) / Step, I = FMath::FloorToDouble(U), J = FMath::FloorToDouble(V), A = U - I, B = V - J;
	auto H = [&](double P, double Q) { rally::Contact C; return St->Height(St->GX + (I + P) * Step, St->GZ + (J + Q) * Step, C, false); };
	const double H10 = H(1, 0), H01 = H(0, 1); if (A + B <= 1) { const double H00 = H(0, 0); return H00 + (H10 - H00) * A + (H01 - H00) * B; }
	const double H11 = H(1, 1); return H11 + (H01 - H11) * (1 - A) + (H10 - H11) * (1 - B);
}

/// On the side where a car ends up that comes out of a bend too fast?
bool ARallyCrowd::Outside(int N, double D) const
{
	for (int32 I = FMath::Max(0, N - 55); I <= FMath::Min(St->N - 1, N + 12); I++) if (FMath::Abs(St->K[I]) > .009f && St->K[I] * D < 0) return true;
	return false;
}

bool ARallyCrowd::Fits(double X, double Z, int32 Type, const FBunch& B) const
{
	int N; double S, D; const double A = Away(X, Z, N, S, D); if (A < (Outside(N, D) ? LeastOut : Least) + .1) return false;
	for (const double T : { St->StartS - 5, St->StartS - 14, St->FinishS - 5, St->StopS() - 2 }) if (FMath::Abs(S - T) < 3.4 && A < 9.5) return false;      // the tents of ARallyGate stand there
	for (const FOne& P : B.People) { const double Need = (Types[Type].Room + Types[P.Type].Room) / 2; const double Q = FMath::Square(P.X - X) + FMath::Square(P.Z - Z); if (Q < Need * Need || (P.Type == Type && Q < 81)) return false; }      // nor does anybody have a twin close by
	for (const FBunch& Q : Bunches) for (const FOne& P : Q.People) if (FMath::Square(P.X - X) + FMath::Square(P.Z - Z) < 4) return false;
	if (St->Built(X, Z, .8)) return false;      // side roads, yards and what stands there
	bool bTree = false; St->TreesNear(X, Z, [&](const rally::Tree& T) { if (FMath::Square(T.X - X) + FMath::Square(T.Z - Z) < FMath::Square(.55 + .55 * T.Scale)) bTree = true; }); if (bTree) return false;
	const double Y = Drawn(X, Z), E = .5; const double Gx = Drawn(X + E, Z) - Drawn(X - E, Z), Gz = Drawn(X, Z + E) - Drawn(X, Z - E);
	return Gx * Gx + Gz * Gz < (Types[Type].bSits ? .008 : .055) && FMath::Abs(Y - St->Y[N]) < 5;
}

/// A group beside the road around distance S. Long: metres along the road it takes up; Near: first row, metres from the edge; Deep: how far back it reaches.
void ARallyCrowd::Gather(double S, int32 Side, int32 Count, double Long, double Near, double Deep, FRandomStream& R)
{
	FBunch B; B.X = B.Z = 0; TArray<int32> Used; Used.SetNumZeroed(UE_ARRAY_COUNT(Types)); float All = 0; auto Often = [&](const FType& T) { return T.Rain == 2 ? 0 : T.Often * (bWinter && T.bLight ? .25f : 1); }; for (const FType& T : Types) All += Often(T);
	// Inside a group people stand in knots of two to five around a few points, with gaps between.
	TArray<FVector2D> Knots; const int32 Kn = FMath::Max(1, FMath::RoundToInt(Count / 3.6)); for (int32 I = 0; I < Kn; I++) Knots.Add(FVector2D((R.FRand() - .5) * Long, Near + Deep * .75 * FMath::Pow(R.FRand(), 1.5)));
	for (int32 I = 0, Try = 0; I < Count && Try < Count * 60; Try++)
	{
		int32 T = 0; { float Q = R.FRand() * All; for (int32 J = 0; J < (int32)UE_ARRAY_COUNT(Types); J++) if (Often(Types[J]) > 0) { T = J; Q -= Often(Types[J]); if (Q <= 0) break; } }
		if (Used[T] > B.People.Num() / 9 + (Try % 60 > 40 ? 1 : 0)) continue;     // nobody twice side by side
		const FVector2D& K = Knots[R.RandHelper(Kn)]; const double A = R.FRand() * UE_TWO_PI, Rr = FMath::Sqrt(R.FRand()) * 1.9; const double Along = S + K.X + FMath::Cos(A) * Rr * 1.25, Off = FMath::Max(Near, K.Y + FMath::Sin(A) * Rr);
		const int32 N = FMath::Clamp((int32)Along, 1, St->N - 2); const double D = Side * (St->HW[N] + Off), X = St->X[N] + FMath::Cos((double)St->H[N]) * D + FMath::Sin((double)St->H[N]) * (Along - N), Z = St->Z[N] + FMath::Sin((double)St->H[N]) * D - FMath::Cos((double)St->H[N]) * (Along - N);
		if (!Fits(X, Z, T, B)) continue;
		auto Dress = [&](FOne& P)
		{
			P.Size = Types[P.Type].bSits ? 1 : R.FRandRange(.965f, 1.035f); P.Rnd = R.FRand(); P.bMirror = R.FRand() > .5f; P.Y = Drawn(P.X, P.Z) - .012;
			P.Wear[0] = Pick(Jackets, R); P.Wear[1] = Pick(Trims, R); P.Wear[2] = Types[P.Type].Legs == ETrousers::Jeans ? Pick(Jeans, R) : Types[P.Type].Legs == ETrousers::Outdoor ? Pick(Outdoor, R) : Pick(Dark, R); P.Wear[3] = Pick(Hats, R);
			B.People.Add(P); Used[P.Type]++; I++;
		};
		FOne P; P.X = X; P.Z = Z; P.Type = T;
		// They face the road, most of them a little towards where the cars come from.
		const int32 M = FMath::Clamp(N - R.RandRange(0, 9), 0, St->N - 1); const FVector To = ToUE(St->X[M] - X, 0, St->Z[M] - Z); P.Yaw = FMath::Atan2(To.Y, To.X) + FMath::DegreesToRadians(R.FRandRange(-16.f, 16.f));
		if (Types[T].Pair == 1)      // two in a talk: side by side, turned half to each other
		{
			FOne Q = P; Q.Type = T + 1; const double Way = P.Yaw + (R.FRand() > .5f ? 1 : -1) * UE_HALF_PI * R.FRandRange(.8f, 1.05f), Gap = R.FRandRange(.95f, 1.15f); const FVector2D To2(FMath::Cos(Way), FMath::Sin(Way)); Q.X = X + To2.Y * Gap; Q.Z = Z - To2.X * Gap;
			if (!Fits(Q.X, Q.Z, T + 1, B)) continue;
			const float In = FMath::FindDeltaAngleRadians(P.Yaw, (float)Way) * .62f; Q.Yaw = P.Yaw - In; P.Yaw += In; Dress(Q);
		}
		Dress(P);
	}
	if (B.People.IsEmpty()) return;
	for (const FOne& P : B.People) { B.X += P.X / B.People.Num(); B.Z += P.Z / B.People.Num(); }
	B.Reach = 0; for (const FOne& P : B.People) B.Reach = FMath::Max(B.Reach, (float)FMath::Sqrt(FMath::Square(P.X - B.X) + FMath::Square(P.Z - B.Z)));
	Bunches.Add(MoveTemp(B));
}

FTransform ARallyCrowd::Place(const FOne& P) const
{
	const FVector At = ToUE(P.X, P.Y, P.Z) - FVector(FMath::Cos(P.Yaw), FMath::Sin(P.Yaw), 0) * P.Back * 100; const bool bGone = P.Back > 2.4f;
	return FTransform(FRotator(0, FMath::RadiansToDegrees(P.Yaw), 0), At, bGone ? FVector::ZeroVector : FVector(P.Size, P.bMirror ? -P.Size : P.Size, P.Size));
}

void ARallyCrowd::Tape(const FBunch& B, int32 Side, double S0, double S1, ARallyWorld& World)
{
	// Posts first, where the ground is free, then the tape from post to post.
	TArray<FVector> Post; const int32 Num = FMath::Max(2, FMath::RoundToInt((S1 - S0) / 3)); FRandomStream R(St->Seed * 31 + (int32)S0);
	FMeshData M; const FVector Mid = ToUE(B.X, St->Y[FMath::Clamp((int32)((S0 + S1) / 2), 0, St->N - 1)], B.Z);
	auto Add = [&](const FVector& P, const FVector& N, const FColor& C, float U, float V) { FStaticMeshBuildVertex& Q = M.V.AddDefaulted_GetRef(); Q.Position = FVector3f(P - Mid); Q.TangentZ = FVector3f(N); Q.TangentX = FVector3f(FMath::Abs(N.Z) > .9 ? FVector::ForwardVector : FVector::CrossProduct(FVector::UpVector, N).GetSafeNormal()); Q.TangentY = FVector3f::CrossProduct(Q.TangentZ, Q.TangentX); Q.UVs[0] = FVector2f(U, V); Q.UVs[1] = FVector2f::ZeroVector; Q.Color = C; return M.V.Num() - 1; };
	auto Flush = [&]
	{
		float U = R.FRand();
		for (int32 I = 0; I + 1 < Post.Num(); I++)
		{
			const FVector A = Post[I], C = Post[I + 1], Way = (C - A).GetSafeNormal2D(), Out(-Way.Y, Way.X, 0); const double Len = FVector::Dist(A, C) / 100, Sag = R.FRandRange(3.f, 8.f), Twist = R.FRandRange(-.5f, .5f); const int32 K = 12; int32 Was = 0;
			for (int32 J = 0; J <= K; J++)
			{
				const double T = (double)J / K, An = Twist * FMath::Sin(T * UE_PI) + .12 * FMath::Sin(T * 17 + I), Lift = -Sag * 4 * T * (1 - T); const FVector P = A + (C - A) * T + FVector(0, 0, Lift) + Out * 2.0, Up = FVector::UpVector * FMath::Cos(An) + Out * FMath::Sin(An), N = Out * FMath::Cos(An) - FVector::UpVector * FMath::Sin(An);
				const int32 Q = Add(P - Up * 3.6, N, FColor(255, 255, 255, 255), U + T * Len, 0); Add(P + Up * 3.6, N, FColor(255, 255, 255, 255), U + T * Len, 1); if (J) M.I.Append({ (uint32)Was, (uint32)Q, (uint32)Was + 1, (uint32)Q, (uint32)Q + 1, (uint32)Was + 1 }); Was = Q;
			}
			U += Len;
		}
		Post.Reset();
	};
	for (int32 I = 0; I <= Num; I++)
	{
		const double S = S0 + (S1 - S0) * I / Num; const int32 N = FMath::Clamp((int32)S, 0, St->N - 2); const double D = Side * (St->HW[N] + TapeAt), X = St->X[N] + FMath::Cos((double)St->H[N]) * D, Z = St->Z[N] + FMath::Sin((double)St->H[N]) * D;
		int Q; double Sq, Dq; bool bTree = Away(X, Z, Q, Sq, Dq) < TapeAt - .6; St->TreesNear(X, Z, [&](const rally::Tree& T) { if (FMath::Square(T.X - X) + FMath::Square(T.Z - Z) < .4) bTree = true; }); if (bTree) { Flush(); continue; }
		World.KeepClear(X, Z, 1.9); const FVector Foot = ToUE(X, Drawn(X, Z), Z); const FVector Top = Foot + FVector(R.FRandRange(-3.f, 3.f), R.FRandRange(-3.f, 3.f), 112), Ax = (Top - Foot).GetSafeNormal(), Bx = FVector::CrossProduct(Ax, FVector::ForwardVector).GetSafeNormal(), Cx = FVector::CrossProduct(Ax, Bx); const FColor Wood(92, 74, 52, 0); const int32 Base = M.V.Num(), Sg = 8;
		for (int32 J = 0; J <= Sg; J++) { const double A = UE_TWO_PI * J / Sg; const FVector O = Bx * FMath::Cos(A) + Cx * FMath::Sin(A); Add(Foot - Ax * 20 + O * 1.7, O, Wood, 0, 0); Add(Top + O * 1.6, O, Wood, 0, 0); }
		for (int32 J = 0; J < Sg; J++) { const uint32 A = Base + J * 2; M.I.Append({ A, A + 1, A + 2, A + 2, A + 1, A + 3 }); }
		const int32 Cap = Add(Top, Ax, Wood, 0, 0); for (int32 J = 0; J < Sg; J++) M.I.Append({ (uint32)Cap, (uint32)(Base + J * 2 + 1), (uint32)(Base + J * 2 + 3) });
		Post.Add(Foot + (Top - Foot) * .93);
	}
	Flush(); if (M.I.IsEmpty()) return;
	UMaterialInterface* Mat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Rally/People/M_Tape.M_Tape")); TArray<FMeshData> L; L.Add(MoveTemp(M)); UStaticMesh* Mesh = MakeRallyMesh(this, L, Mat); Held.Add(Mesh);
	UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this); C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(Mesh); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCullDistance(25000); C->SetupAttachment(RootComponent); C->SetWorldLocation(Mid); C->RegisterComponent(); Tapes.Add(C);
}

void ARallyCrowd::Show(std::shared_ptr<const rally::Stage> Stage, ARallyWorld& World)
{
	const double T0 = FPlatformTime::Seconds(); St = Stage; Bunches.Reset(); World.Bare.Reset(); bWinter = St->Road == rally::Surf::Snow && !St->Mixed();
	for (UInstancedStaticMeshComponent* C : Kinds) if (C) C->ClearInstances();
	for (USceneComponent* C : Tapes) if (C) C->DestroyComponent();
	Tapes.Reset(); Held.Reset();
	if (Kinds.IsEmpty()) for (const FType& T : Types)
	{
		const FString Name = T.Name; UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Rally/People/%s.%s"), *Name, *Name)); if (!Mesh) UE_LOG(LogRallyCrowd, Warning, TEXT("Missing person: %s"), *Name);
		UInstancedStaticMeshComponent* C = nullptr; UMaterialInstanceDynamic* Look = nullptr;
		if (Mesh)
		{
			C = NewObject<UInstancedStaticMeshComponent>(this); C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(Mesh); Look = UMaterialInstanceDynamic::Create(Mesh->GetMaterial(0), this); C->SetMaterial(0, Look); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->bAffectDistanceFieldLighting = false;
			C->SetNumCustomDataFloats(PerMan); C->SetCullDistances(45000, 50000); C->SetWorldPositionOffsetDisableDistance(8000); if (FParse::Param(FCommandLine::Get(), TEXT("RallyCrowdStill"))) C->SetEvaluateWorldPositionOffset(false); C->SetupAttachment(RootComponent); C->RegisterComponent();
		}
		Kinds.Add(C); Looks.Add(Look);
	}
	FParse::Value(FCommandLine::Get(), TEXT("RallyCrowdLook="), LookFrom); FParse::Value(FCommandLine::Get(), TEXT("RallyCrowdWide="), LookWide); FParse::Value(FCommandLine::Get(), TEXT("RallyCrowdCar="), TryCar); if (FParse::Param(FCommandLine::Get(), TEXT("RallyCrowdRain"))) bRaining = true; bMeasure = FParse::Param(FCommandLine::Get(), TEXT("RallyCrowdMeasure"));      // all for pictures and tests
	if (St->Name == rally::Stage::MapName(rally::Stage::Lab) || FParse::Param(FCommandLine::Get(), TEXT("RallyCrowdOff"))) return;

	FRandomStream R(St->Seed * 13 + St->N); const rally::Stage& S = *St; int32 Total = 0;
	struct FTape { int32 Bunch, Side; double S0, S1; }; TArray<FTape> Lines;
	auto Group = [&](double At, int32 Side, int32 Count, double Long, double Near, double Deep, bool bTape)
	{ const int32 Was = Bunches.Num(); Gather(At, Side, Count, Long, Near, Deep, R); if (Bunches.Num() == Was) return 0; const int32 Got = Bunches.Last().People.Num(); Total += Got; if (bTape && Got >= 7) Lines.Add({ Was, Side, At - Long / 2 - 3, At + Long / 2 + 3 }); return Got; };
	// Start and finish: many people on both sides.
	for (double Mark : { S.StartS, S.FinishS }) { const int32 Many = R.RandRange(28, 40), First = Many * 3 / 5; const int32 Side = R.FRand() > .5f ? 1 : -1; Group(Mark + R.FRandRange(-6.f, 6.f), Side, First, 34, Least + .3, 6.5, false); Group(Mark + R.FRandRange(-8.f, 8.f), -Side, Many - First, 26, Least + .3, 6.5, false); }

	// In between: tight bends, jumps, open places. The best of them are taken first, each keeps its distance from the others, and whole stretches stay empty.
	struct FIdea { double S; int32 Side; double Worth, Near; }; TArray<FIdea> Ideas;
	for (const rally::Note& N : S.Notes) if (N.Dir != 0 && N.Severity <= 4)
	{
		const double Mid = (N.S + N.End) / 2, Bite = 5 - N.Severity; Ideas.Add({ Mid, N.Dir, Bite + R.FRand() * 2.2, Least + .3 });       // inside: right in a right-hander
		if (N.Severity <= 3) Ideas.Add({ N.End + R.FRandRange(-6.f, 14.f), -N.Dir, Bite * .7 + R.FRand() * 2, LeastOut + .3 });
	}
	for (const rally::Feat& F : S.Feats) if (F.Kind == rally::FK::Jump) Ideas.Add({ F.S0 + R.FRandRange(24.f, 42.f), R.FRand() > .5f ? 1 : -1, 3.4 + R.FRand() * 2, Least + .3 });
	for (double A = 200; A < S.N - 250; A += 60) { int32 Trees = 0; const int32 I = (int32)A, Side = R.FRand() > .5f ? 1 : -1; const double D = Side * (S.HW[I] + 12); S.TreesNear(S.X[I] + FMath::Cos((double)S.H[I]) * D, S.Z[I] + FMath::Sin((double)S.H[I]) * D, [&](const rally::Tree&) { Trees++; }); if (Trees <= 1) Ideas.Add({ A, Side, .8 + R.FRand() * 1.8, Least + .3 }); }
	Ideas.Sort([](const FIdea& A, const FIdea& B) { return A.Worth > B.Worth; });
	const int32 Want = R.RandRange(230, 330); TArray<double> Taken;
	for (const FIdea& I : Ideas)
	{
		if (Total >= Want) break; if (I.S < S.StartS + 160 || I.S > S.FinishS - 160 || Taken.ContainsByPredicate([&](double T) { return FMath::Abs(T - I.S) < 190; })) continue;
		const float Q = R.FRand(); const int32 Count = 4 + FMath::RoundToInt(11 * FMath::Pow(Q, 1.4f) * (I.Worth > 3 ? 1.f : .65f)); if (Group(I.S, I.Side, Count, 4 + Count * 1.15, I.Near, 3.2 + Count * .22, true) >= 3) Taken.Add(I.S);
	}
	// Two marshals in orange: one waves the cars off at the line, the other waits at the red board.
	for (const auto& [Ms, Side, Out] : { TTuple<double, int32, double>(S.StartS + 1.2, 1, .9), TTuple<double, int32, double>(S.StopS() + 1.5, -1, 1.7) })
	{
		const int32 N = (int32)Ms; FBunch B; FOne P; const double D = Side * (S.HW[N] + Out); S.At(Ms, D, P.X, P.Z); P.Type = Side > 0 ? 7 : 12; P.Size = 1; P.Rnd = Side > 0 ? .31f : .67f; P.Y = Drawn(P.X, P.Z) - .012; double Tx, Tz; S.At(Ms - 9, 0, Tx, Tz); const FVector To = ToUE(Tx - P.X, 0, Tz - P.Z); P.Yaw = FMath::Atan2(To.Y, To.X);
		P.Wear[0] = FLinearColor(.95f, .16f, .006f); P.Wear[1] = FLinearColor(.62f, .64f, .60f); P.Wear[2] = FLinearColor(.95f, .16f, .006f) * .8f; P.Wear[3] = FLinearColor(.95f, .16f, .006f); B.X = P.X; B.Z = P.Z; B.Reach = 0; B.People.Add(P); Bunches.Add(MoveTemp(B));
	}
	for (const FTape& L : Lines) Tape(Bunches[L.Bunch], L.Side, L.S0, L.S1, World);

	if (FParse::Param(FCommandLine::Get(), TEXT("RallyCrowdParade"))) { int32 T = UE_ARRAY_COUNT(Types); const FOne First = Bunches[0].People[0]; TArray<FOne>& L = Bunches[0].People; const FVector2D Right(FMath::Cos(First.Yaw), FMath::Sin(First.Yaw)); for (int32 I = 0; I < L.Num(); I++) { L[I].Type = --T; const double Q = (I % 7 - 3) * 1.15, B = I / 7 * 1.3; L[I].Yaw = First.Yaw; if (FString F; FParse::Value(FCommandLine::Get(), TEXT("RallyCrowdMirror="), F)) L[I].bMirror = F == TEXT("1"); L[I].X = First.X + Right.X * Q - Right.Y * B; L[I].Z = First.Z + Right.Y * Q + Right.X * B; L[I].Y = Drawn(L[I].X, L[I].Z) - .012; if (!T) { L.SetNum(I + 1); break; } } }      // test: one of each kind in rows
	TArray<TArray<FTransform>> At; At.SetNum(Kinds.Num());
	for (FBunch& B : Bunches) for (FOne& P : B.People) { World.KeepClear(P.X, P.Z, 1.5); P.Index = At[P.Type].Num(); At[P.Type].Add(Place(P)); if (Kinds.IsValidIndex(P.Type + 1) && Types[P.Type + 1].Rain == 2) At[P.Type + 1].Add(Place(P)); }
	// The view to the road is free too, as people pick places from which they see something.
	for (const FBunch& B : Bunches) for (const FOne& P : B.People) { const FVector2D Way(FMath::Sin(P.Yaw), -FMath::Cos(P.Yaw)); for (double T = 2; T < 11; T += 2.5) World.KeepClear(P.X + Way.X * T, P.Z + Way.Y * T, 2.0); }
	// ... and the driver sees the group in time: no bushes on the lines from it to the road some way before.
	for (const FBunch& B : Bunches) { int N; double Sq, D; Away(B.X, B.Z, N, Sq, D); for (int32 Back : { 12, 28, 45 }) { const int32 M = FMath::Max(0, N - Back); const double Dx = S.X[M] - B.X, Dz = S.Z[M] - B.Z, L = FMath::Sqrt(Dx * Dx + Dz * Dz); for (double T = 3; T < L; T += 3) World.KeepClear(B.X + Dx / L * T, B.Z + Dz / L * T, 2.4); } }
	for (int32 K = 0; K < Kinds.Num(); K++) if (Kinds[K] && At[K].Num()) Kinds[K]->AddInstances(At[K], false, true);
	for (const FBunch& B : Bunches) for (const FOne& P : B.People) for (int32 K = P.Type; K <= P.Type + 1; K++)
	{
		if (!Kinds.IsValidIndex(K) || !Kinds[K] || (K > P.Type && Types[K].Rain != 2)) break;
		float F[PerMan]; for (int32 J = 0; J < 4; J++) { FLinearColor C = P.Wear[J]; F[J * 3] = C.R; F[J * 3 + 1] = C.G; F[J * 3 + 2] = C.B; } F[12] = P.Rnd; F[13] = P.Yaw; F[14] = P.bMirror ? -P.Size : P.Size; Kinds[K]->SetCustomData(P.Index, MakeArrayView(F, PerMan), false);
	}
	for (UInstancedStaticMeshComponent* C : Kinds) if (C) C->MarkRenderStateDirty();
	for (UMaterialInstanceDynamic* L : Looks) if (L) { L->SetScalarParameterValue(TEXT("Snow"), bWinter ? 1 : 0); L->SetScalarParameterValue(TEXT("Dirt"), S.Road == rally::Surf::Tarmac && !S.Mixed() ? .35f : 1); }
	bShownWet = !bRaining;
	FString Where; for (const FBunch& B : Bunches) { int N; double Sq, D; Away(B.X, B.Z, N, Sq, D); Where += FString::Printf(TEXT(" %.0f:%d"), Sq, B.People.Num()); }
	UE_LOG(LogRallyCrowd, Display, TEXT("Spectators: %d in %d groups, %.0f ms; at%s"), Total, Bunches.Num(), (FPlatformTime::Seconds() - T0) * 1000, *Where);
}

void ARallyCrowd::Watch(const FRallyView& V, float Dt)
{
	if (!St || Bunches.IsEmpty()) return;
	if (bMeasure)      // cost: everybody there and gone in turns of 50 frames, the first 20 of each not counted; the middle value, as other programs disturb single frames
	{
		const int32 F = Frames++ - 600, Off = F / 50 % 2; if (F >= 0) { if (F % 50 == 0) SetActorHiddenInGame(Off == 1); if (F % 50 >= 20) Took[Off].Add(Dt * 1000); }
		if (F >= 0 && F % 400 == 399) { FString Text; for (float Part : { .1f, .25f, .5f }) { float Q[2]; for (int32 I = 0; I < 2; I++) { TArray<float> L = Took[I]; L.Sort(); Q[I] = L[(int32)(L.Num() * Part)]; } Text += FString::Printf(TEXT("  %.0f%%: %.2f / %.2f"), Part * 100, Q[0], Q[1]); } UE_LOG(LogRallyCrowd, Display, TEXT("Cost, ms a frame with / without:%s, %d frames each"), *Text, Took[1].Num()); }
	}
	if (bRaining != bShownWet)
	{
		bShownWet = bRaining; for (UMaterialInstanceDynamic* L : Looks) if (L) L->SetScalarParameterValue(TEXT("Wet"), bRaining ? 1 : 0);
		for (int32 K = 0; K < Kinds.Num(); K++) if (Kinds[K] && Types[K].Rain) Kinds[K]->SetVisibility((Types[K].Rain == 2) == bRaining);
	}
	// A car that leaves the road and comes at them: they step back in time, and whoever would still be in the way is not there any more.
	double X = V.Pos.Y / 100, Z = -V.Pos.X / 100; if (TryCar > 0) { const FOne& P = Bunches[0].People[0]; X = P.X + FMath::Sin(P.Yaw) * TryCar; Z = P.Z - FMath::Cos(P.Yaw) * TryCar; }      // test: as if the car were so many metres in front of the first person
	FVector Seen = V.Pos; float Pace = FMath::Abs(V.Speed); if (TryCar > 0) { Seen = ToUE(X, 0, Z); Seen.Z = V.Pos.Z; FParse::Value(FCommandLine::Get(), TEXT("RallyCrowdFast="), Pace); }
	for (UMaterialInstanceDynamic* L : Looks) if (L) L->SetVectorParameterValue(TEXT("Car"), FLinearColor(Seen.X, Seen.Y, Seen.Z, 1 + Pace));
	const float Early = Shy + FMath::Clamp(FMath::Abs(V.Speed) * .35f, 0.f, 7.f);
	for (FBunch& B : Bunches)
	{
		const double Far = FMath::Sqrt(FMath::Square(B.X - X) + FMath::Square(B.Z - Z)) - B.Reach; if (Far > 40 && !B.bMoved) continue;
		int N; double S, D; const double Off = Away(X, Z, N, S, D); bool bAny = false;
		for (FOne& P : B.People)
		{
			const double Q = FMath::Sqrt(FMath::Square(P.X - X) + FMath::Square(P.Z - Z)); const bool bFlee = Off > 1.0 && Q < Early; const float Was = P.Back; P.Back = Q < Shy && Off > 1.0 ? 3.f : FMath::Clamp(P.Back + (bFlee ? 3.4f : Q > 25 ? -3.f : 0.f) * Dt, 0.f, 3.f); bAny |= P.Back > 0;
			if (P.Back != Was) for (int32 K = P.Type; K <= P.Type + 1; K++) if (Kinds.IsValidIndex(K) && Kinds[K] && (K == P.Type || Types[K].Rain == 2)) Kinds[K]->UpdateInstanceTransform(P.Index, Place(P), true, true, true);
		}
		B.bMoved = bAny;
	}
	if (LookFrom > 0)      // picture tool: the nearest person, from so many metres away
	{
		const FOne* Best = nullptr; double Bd = 1e18; for (const FBunch& B : Bunches) for (const FOne& P : B.People) if (const double Q = FMath::Square(P.X - X) + FMath::Square(P.Z - Z); Q < Bd) { Bd = Q; Best = &P; }
		if (static const bool bParade = FParse::Param(FCommandLine::Get(), TEXT("RallyCrowdParade")); bParade && Bunches[0].People.Num() > 3) Best = &Bunches[0].People[3];
		if (!Lens) { ACameraActor* C = GetWorld()->SpawnActor<ACameraActor>(); C->GetCameraComponent()->SetFieldOfView(LookWide); C->GetCameraComponent()->bConstrainAspectRatio = false; Lens = C; }
		if (Best) { const FVector Man = ToUE(Best->X, Best->Y, Best->Z), Way(FMath::Cos(Best->Yaw), FMath::Sin(Best->Yaw), 0); FVector At = Man + Way * LookFrom * 100; At.Z = FMath::Max(Man.Z + 130, Drawn(At.Y / 100, -At.X / 100) * 100 + 130); Lens->SetActorLocationAndRotation(At, (Man + FVector(0, 0, 95) - At).Rotation()); if (APlayerController* Pc = GetWorld()->GetFirstPlayerController(); Pc && Pc->GetViewTarget() != Lens) Pc->SetViewTarget(Lens); }
	}
}
