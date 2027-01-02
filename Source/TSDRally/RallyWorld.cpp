#include "RallyWorld.h"
#include "RallyGate.h"
#include "Async/ParallelFor.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

DEFINE_LOG_CATEGORY_STATIC(LogRally, Log, All);
using rally::SmoothStep;

namespace
{
constexpr double Verge = 7;                          // the road mesh reaches this far past the road's edge, metres
constexpr double RowStep = 0.25, ChunkLen = 96;
constexpr double BedSize = 14;
bool Bared() { static const bool B = FParse::Param(FCommandLine::Get(), TEXT("RallyBare")); return B; }      // without what ARallyRoadside draws, to compare
constexpr double RunOut = 10;                        // past both ends the road mesh goes on this far, sinking into the land

FColor Pack(double R, double G, double B, double A)
{
	auto C = [](double V) { return (uint8)FMath::Clamp(FMath::RoundToInt(V * 255), 0, 255); };
	return FColor(C(R), C(G), C(B), C(A));
}

/// Where a point at distance S along the road and D to its right lies.
void OnRoad(const rally::Stage& St, double S, double D, double& X, double& Z)
{
	const int I = rally::Clampi((int)S, 0, St.N - 2); const double T = S - I;
	const double H = St.H[I] + (St.H[I + 1] - St.H[I]) * T;
	X = St.X[I] + (St.X[I + 1] - St.X[I]) * T + FMath::Cos(H) * D;
	Z = St.Z[I] + (St.Z[I + 1] - St.Z[I]) * T + FMath::Sin(H) * D;
}

/// Turns a grid of W by H points, given with one extra row and column all round, into a mesh.
void GridMesh(FMeshData& M, int32 W, int32 H, const TArray<FVector3f>& P, TFunctionRef<void(int32, int32, FStaticMeshBuildVertex&)> Look)
{
	const int32 PW = W + 2;
	M.V.SetNum(W * H); M.I.Reserve((W - 1) * (H - 1) * 6);
	for (int32 J = 0; J < H; J++) for (int32 I = 0; I < W; I++)
	{
		const int32 Q = (J + 1) * PW + I + 1; FStaticMeshBuildVertex& V = M.V[J * W + I];
		V.Position = P[Q];
		const FVector3f A = P[Q + 1] - P[Q - 1], B = P[Q + PW] - P[Q - PW]; FVector3f N = FVector3f::CrossProduct(A, B).GetSafeNormal();
		if (N.Z < 0) N = -N;
		V.TangentZ = N; V.TangentX = (A - N * FVector3f::DotProduct(A, N)).GetSafeNormal(); V.TangentY = FVector3f::CrossProduct(N, V.TangentX);
		V.UVs[0] = V.UVs[1] = FVector2f::ZeroVector; V.Color = FColor::Black;
		Look(I, J, V);
	}
	// Unreal's front faces run clockwise seen from outside.
	// Judged by the whole grid: its first cell may stand upright.
	double Lie = 0; for (int32 J = 0; J < H - 1; J++) for (int32 I = 0; I < W - 1; I++) { const FVector3f& O = M.V[J * W + I].Position; Lie += FVector3f::CrossProduct(M.V[J * W + I + 1].Position - O, M.V[(J + 1) * W + I].Position - O).Z; }
	const bool Up = Lie < 0;
	for (int32 J = 0; J < H - 1; J++) for (int32 I = 0; I < W - 1; I++)
	{
		const uint32 A = J * W + I, B = A + 1, C = A + W, D = C + 1;
		if (Up) { M.I.Append({ A, B, C, B, D, C }); } else { M.I.Append({ A, C, B, B, C, D }); }
	}
}
}

ARallyWorld::ARallyWorld()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent->SetMobility(EComponentMobility::Movable);
}

double ARallyWorld::Ground(double X, double Z) const { rally::Contact C; return St ? St->Height(X, Z, C, false) : 0; }

/// The land's height, tucked under the road mesh where the two overlap.
double ARallyWorld::Sunk(double X, double Z) const
{
	int N; double S, D, Over; St->Locate(X, Z, N, S, D, Over);
	const double Hw = St->HW[N], Ad = FMath::Max(FMath::Abs(D), Over > 0 ? Over + Hw : 0);
	return St->HeightSD(S, D, X, Z, false, Over) - 0.9 * (1 - SmoothStep(Hw + 3.0, Hw + Verge - 0.6, Ad)) - (St->Props.empty() || Bared() ? 0 : .5 * (1 - SmoothStep(.2, 2.2, St->PaveDist(X, Z))));      // and under side roads and yards, which ARallyRoadside draws
}

void ARallyWorld::Clear()
{
	for (USceneComponent* C : Parts) if (C) C->DestroyComponent();
	Parts.Reset(); Held.Reset(); Beds.Reset(); Spare.Reset(); GrassKinds.Reset(); Links.Reset(); Props.reset();
}

void ARallyWorld::AddMesh(const TArray<FMeshData>& Lods, UMaterialInterface* Mat, const FVector& At, bool Shadows)
{
	UStaticMesh* M = MakeRallyMesh(this, Lods, Mat); Held.Add(M);
	UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
	C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(M); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCastShadow(Shadows); C->SetReceivesDecals(true);
	C->SetupAttachment(RootComponent); C->SetRelativeLocation(At); C->RegisterComponent(); Parts.Add(C);
}

void ARallyWorld::Show(std::shared_ptr<const rally::Stage> Stage)
{
	const double T0 = FPlatformTime::Seconds();
	Clear(); St = Stage; bWinter = St->Road == rally::Surf::Snow && !St->Mixed();
	UMaterialInterface* Road = Cast<UMaterialInterface>(RoadMaterial.TryLoad()); UMaterialInterface* Land = Cast<UMaterialInterface>(LandMaterial.TryLoad());
	if (!Road) UE_LOG(LogRally, Warning, TEXT("No road material at %s"), *RoadMaterial.ToString());
	BuildRoad(Road); const double T1 = FPlatformTime::Seconds();
	BuildLand(Land); const double T2 = FPlatformTime::Seconds();
	BuildForest(); const double T3 = FPlatformTime::Seconds();
	UE_LOG(LogRally, Display, TEXT("Stage drawn: %d m, road %.2f s, land %.2f s, forest %.2f s"), St->N, T1 - T0, T2 - T1, T3 - T2);
}

void ARallyWorld::BuildRoad(UMaterialInterface* Mat)
{
	const int32 Chunks = FMath::CeilToInt((St->N - 2) / ChunkLen);
	TArray<TArray<FMeshData>> Lods; Lods.SetNum(Chunks); TArray<FVector> At; At.SetNum(Chunks);
	const rally::Stage& S0 = *St;
	ParallelFor(Chunks, [&](int32 C)
	{
		const double Mark = C * ChunkLen, From = C == 0 ? -RunOut : Mark, To = C == Chunks - 1 ? St->N - 1 + RunOut : FMath::Min(Mark + ChunkLen, (double)St->N - 2); double X, Z;
		auto Past = [&S0](double S) { return S < 0 ? -S : FMath::Max(0.0, S - (S0.N - 1)); };
		OnRoad(S0, (From + To) / 2, 0, X, Z); const FVector Origin = ToUE(X, S0.Y[FMath::Clamp((int)((From + To) / 2), 0, S0.N - 1)], Z); At[C] = Origin;
		for (int32 L = 0; L < 3; L++)
		{
			// Across: as a share of the road's half width on the road, then metres beyond the edge.
			TArray<FVector2D> Cols; const int32 Half = L == 0 ? 16 : L == 1 ? 6 : 3;
			TArray<double> Out = L == 0 ? TArray<double>{ .2, .45, .75, 1.1, 1.6, 2.2, 3, 4, 5.4, 7 } : L == 1 ? TArray<double>{ .5, 1.2, 2.2, 4, 7 } : TArray<double>{ 1.6, 7 };
			Cols.Add(FVector2D(-1, -Out.Last() - .5)); for (int32 I = Out.Num() - 1; I >= 0; I--) Cols.Add(FVector2D(-1, -Out[I]));
			for (int32 I = -Half; I <= Half; I++) Cols.Add(FVector2D((double)I / Half, 0));
			for (double O : Out) Cols.Add(FVector2D(1, O)); Cols.Add(FVector2D(1, Out.Last() + .5));
			const double Step = RowStep * (L == 0 ? 1 : L == 1 ? 4 : 16); const int32 PW = Cols.Num(), W = PW - 2, H = FMath::Max(2, FMath::CeilToInt((To - From) / Step) + 1);
			TArray<FVector3f> P; P.SetNumUninitialized(PW * (H + 2)); TArray<FVector2D> Sd; Sd.SetNumUninitialized(P.Num());
			for (int32 J = -1; J <= H; J++)
			{
				const double S = From + (To - From) * J / (H - 1), Sc = FMath::Clamp(S, 0.0, St->N - 2.001); const double Hw = S0.HW[(int)Sc];
				for (int32 I = 0; I < PW; I++)
				{
					const double D = Cols[I].X * Hw + Cols[I].Y; OnRoad(S0, S, D, X, Z);
					const int32 Q = (J + 1) * PW + I; Sd[Q] = FVector2D(Sc, D);
					P[Q] = FVector3f(ToUE(X, S0.HeightSD(Sc, D, X, Z, false, Past(S)), Z) - Origin);
				}
			}
			FMeshData& M = Lods[C].AddDefaulted_GetRef(); M.Screen = L == 0 ? 1.f : L == 1 ? .30f : .08f;
			GridMesh(M, W, H, P, [&](int32 I, int32 J, FStaticMeshBuildVertex& V)
			{
				const FVector2D Q = Sd[(J + 1) * PW + I + 1]; const double S = Q.X, D = Q.Y, Hw = S0.HW[(int)S], Real = From + (To - From) * J / (H - 1), Over = Past(Real), Ad = FMath::Max(FMath::Abs(D), Over > 0 ? Over + Hw : 0);
				// Red: snow. Green: tarmac. Blue: how far off the road. Alpha: ice on snow, wheel tracks elsewhere.
				const double Snow = S0.Share(rally::Surf::Snow, S, D, 0.3), Tar = S0.Share(rally::Surf::Tarmac, S, D, 0.04);
				double Loose = 0; for (int F : S0.Near(S)) { const rally::Feat& T = S0.Feats[F]; if (T.Kind == rally::FK::LooseGravel) Loose = FMath::Max(Loose, SmoothStep(T.S0, T.S0 + 3, S) * (1 - SmoothStep(T.S1 - 3, T.S1, S))); }
				const double Track = (FMath::Abs(D - 0.35 * FMath::Sin(S / 37)) - 0.8) / 0.3, Off = SmoothStep(Hw - 0.35, Hw + 0.75, Ad + 0.35 * rally::Stage::Noise(S / 1.1, D / 0.9, 61)) * (Bared() ? 1 : S0.Wild(S, D));
				const double White = S0.Country == rally::Land::Desert ? FMath::Max(S0.SandAt(S, D), Off * .35 + Off * .5 * rally::Stage::Noise(S / 14, D / 6, 88)) : S0.Country == rally::Land::Alpine && Off > .3 ? [&] { double X, Z; OnRoad(S0, S, D, X, Z); return S0.SnowOn(X, Z, S0.Y[(int)S]) * SmoothStep(.3, 1, Off) * SmoothStep(1, 6, Ad - Hw); }() : Snow;
				V.Color = Pack(White, Tar * (1 - 0.75 * Loose), Off, FMath::Max(S0.IceAt(S, D) * Snow, (1 - Snow) * FMath::Exp(-Track * Track) * (1 - Off)));
				V.UVs[0] = FVector2f(D, Real); V.UVs[1] = FVector2f(Hw, 0);     // across and along the road, and its half width: for ruts and painted lines
			});
		}
	});
	for (int32 C = 0; C < Chunks; C++) AddMesh(Lods[C], Mat, At[C], true);
}

void ARallyWorld::BuildLand(UMaterialInterface* Mat)
{
	const rally::Stage& S = *St; const double Cell = rally::Stage::Cell; const int32 K = 48, CW = (S.GW - 1) / K, CH = (S.GH - 1) / K;
	struct FTile { TArray<FMeshData> L; FVector At; }; TArray<FTile> Tiles; Tiles.SetNum(CW * CH);
	auto Tint = [&S](double X, double Z, FStaticMeshBuildVertex& V)
	{
		int N; double Along, D, Over; S.Locate(X, Z, N, Along, D, Over);
		const double Snow = S.Mixed() ? S.Share(rally::Surf::Snow, Along, FMath::Clamp(D, -30.0, 30.0), 0.35) : S.Road == rally::Surf::Snow ? 1 : 0;
		const double Wood = 0.5 + 0.9 * rally::Stage::Noise(X / 45, Z / 45, 13);     // the same noise that spaces the trees
		// In the desert red is blown sand.
		const double White = S.Country == rally::Land::Desert ? .35 + .75 * rally::Stage::Noise(X / 38, Z / 38, 88) : S.Country == rally::Land::Alpine ? S.SnowOn(X, Z, S.BaseAt(X, Z)) : Snow;
		V.Color = Pack(White, 0, 1, Wood);
	};
	// Hangs a wall below a row of vertices, seen from both sides; higher than any cliff.
	auto Hem = [](FMeshData& M, int32 From, int32 By, int32 Many) { const uint32 B = M.V.Num(); for (int32 I = 0; I < Many; I++) { FStaticMeshBuildVertex V = M.V[From + I * By]; V.Position.Z -= 14000; M.V.Add(V); } for (int32 I = 0; I < Many - 1; I++) { const uint32 A = From + I * By, A1 = A + By, C = B + I, C1 = C + 1; for (uint32 Q : { A, A1, C, C, A1, C1, A, C, A1, C, C1, A1 }) M.I.Add(Q); } };
	ParallelFor(Tiles.Num(), [&](int32 T)
	{
		const int32 I0 = T % CW * K, J0 = T / CW * K; const double X0 = S.GX + I0 * Cell, Z0 = S.GZ + J0 * Cell;
		Tiles[T].At = ToUE(X0 + K * Cell / 2, 0, Z0 + K * Cell / 2);
		for (int32 L = 0; L < 3; L++)
		{
			const int32 Div = L == 0 ? K * 2 : L == 1 ? K : K / 4; const double Step = K * Cell / Div; TArray<FVector3f> P; P.SetNumUninitialized((Div + 3) * (Div + 3));
			for (int32 J = -1; J <= Div + 1; J++) for (int32 I = -1; I <= Div + 1; I++) { const double X = X0 + I * Step, Z = Z0 + J * Step; P[(J + 1) * (Div + 3) + I + 1] = FVector3f(ToUE(X, Sunk(X, Z) - L * 0.02, Z) - Tiles[T].At); }
			FMeshData& M = Tiles[T].L.AddDefaulted_GetRef(); M.Screen = L == 0 ? 1.f : L == 1 ? .55f : .12f;
			GridMesh(M, Div + 1, Div + 1, P, [&](int32 I, int32 J, FStaticMeshBuildVertex& V) { Tint(X0 + I * Step, Z0 + J * Step, V); });
			// A skirt down from the rim: beside a tile of another fineness a steep slope would otherwise show a gap.
			const int32 Wd = Div + 1; Hem(M, 0, 1, Wd); Hem(M, Div * Wd, 1, Wd); Hem(M, 0, Wd, Wd); Hem(M, Div, Wd, Wd);
		}
	});
	for (FTile& T : Tiles) AddMesh(T.L, Mat, T.At, true);

	// Beyond the drivable area: rolling country out to the horizon, joined to the edge of the grid.
	const double X1 = S.GX + CW * K * Cell, Z1 = S.GZ + CH * K * Cell, Reach = 9000; const bool bDesert = S.Country == rally::Land::Desert, bHigh = S.Country == rally::Land::Alpine; const int32 Rings = bDesert || bHigh ? 90 : 40; TArray<FVector3f> P; TArray<FVector2D> At;
	// Cliffs may cross the edge: there it follows every other cell of the grid, so that both show the same shape.
	const int32 Short = bDesert || bHigh ? CW * K / 2 : 72, Long = bDesert || bHigh ? CH * K / 2 : 72, Round = (Short + Long) * 2, W = Round + 1, H = Rings; P.SetNumUninitialized((W + 2) * (H + 2)); At.SetNumUninitialized(P.Num());
	auto Rim = [&](int32 I, double& X, double& Z)
	{
		int32 A = (I + Round) % Round, Of = 0; while (A >= (Of % 2 ? Long : Short)) A -= Of++ % 2 ? Long : Short; const double T = (double)A / (Of % 2 ? Long : Short);
		switch (Of) { case 0: X = FMath::Lerp(S.GX, X1, T); Z = S.GZ; break; case 1: X = X1; Z = FMath::Lerp(S.GZ, Z1, T); break; case 2: X = FMath::Lerp(X1, S.GX, T); Z = Z1; break; default: X = S.GX; Z = FMath::Lerp(Z1, S.GZ, T); }
	};
	// The land along the edge, without the desert's cliffs, which go on by themselves; and the same smoothed, which it turns into further out. Otherwise every bump would be drawn out into a long ridge.
	TArray<double> Sharp, Soft; Sharp.SetNum(Round); Soft.SetNum(Round); const int32 Blur = bDesert || bHigh ? 60 : 0;
	for (int32 I = 0; I < Round; I++) { double X, Z; Rim(I, X, Z); Sharp[I] = bDesert || bHigh ? S.BaseAt(X, Z) - (bDesert ? rally::Stage::Mesa(X, Z) : 0) : S.Base[(size_t)rally::Clampi((int)((Z - S.GZ) / Cell), 0, S.GH - 1) * S.GW + rally::Clampi((int)((X - S.GX) / Cell), 0, S.GW - 1)]; }
	double Sum = 0; for (int32 I = -Blur; I <= Blur; I++) Sum += Sharp[(I + Round) % Round];
	for (int32 I = 0; I < Round; I++) { Soft[I] = Sum / (2 * Blur + 1); Sum += Sharp[(I + Blur + 1) % Round] - Sharp[(I - Blur + Round) % Round]; }
	for (int32 J = -1; J <= H; J++) for (int32 I = -1; I <= W; I++)
	{
		double X, Z; Rim(I, X, Z);
		const double Far = Reach * FMath::Pow(FMath::Max(J - 1, 0) / (double)(H - 2), 2.2); const FVector2D Mid((S.GX + X1) / 2, (S.GZ + Z1) / 2), Half((X1 - S.GX) / 2, (Z1 - S.GZ) / 2), Dir = FVector2D((X - Mid.X) / Half.X, (Z - Mid.Y) / Half.Y).GetSafeNormal();
		const double Edge = FMath::Lerp(Sharp[(I + Round) % Round], Soft[(I + Round) % Round], SmoothStep(0, 260, Far));
		X += Dir.X * Far; Z += Dir.Y * Far;
		using rally::Stage; double Own = 0;
		if (bDesert) Own = Stage::Mesa(X, Z) * (1 + SmoothStep(500, 5000, Far) * 1.3) + 12 * Stage::Noise(X / 500, Z / 500, 92) * SmoothStep(0, 400, Far) + SmoothStep(4500, 8500, Far) * 190 * (1 + Stage::Noise(X / 1500, Z / 1500, 93));
		if (bHigh)
		{
			// Ridges: sharp where the noise changes sign, finer ones on the big ones.
			auto Ridge = [&](double L, int N) { const double Q = 1 - FMath::Abs(Stage::Noise(X / L, Z / L, N)); return Q * Q; }; const double Big = Ridge(2300, 93), Some = Ridge(820, 94), Fine = Ridge(290, 95);
			const double Up = S.Y[S.N - 1]; Own = SmoothStep(150, 2600, Far) * ((Up * .9 + 260) * Big + 420 * Big * Some + 260 * Some * Fine * Big + 90 * Ridge(110, 96) * Fine * Big - 190) + SmoothStep(4500, 8500, Far) * 300 - SmoothStep(150, 2600, Far) * (Edge - Up * .45) * .8;
		}
		const double Hills = bDesert || bHigh ? Own : SmoothStep(0, 1500, Far) * (90 + 150 * rally::Stage::Noise(X / 1700, Z / 1700, 91) + 60 * rally::Stage::Noise(X / 600, Z / 600, 92)) + SmoothStep(2500, 8000, Far) * 260 * (1 + rally::Stage::Noise(X / 2600, Z / 2600, 93));
		const int32 Q = (J + 1) * (W + 2) + I + 1; At[Q] = FVector2D(X, Z); P[Q] = FVector3f(ToUE(X - Mid.X, Edge + Hills - (J <= 0 ? 3 : 0.4), Z - Mid.Y));
	}
	TArray<FMeshData> Back; Back.AddDefaulted(); const double White = S.Road == rally::Surf::Snow ? 1 : 0;
	GridMesh(Back[0], W, H, P, [&](int32 I, int32 J, FStaticMeshBuildVertex& V) { const int32 Q = (J + 1) * (W + 2) + I + 1; V.Color = Pack(bDesert ? .3 : bHigh ? S.SnowOn(At[Q].X, At[Q].Y, P[Q].Z / 100) : White, 0, 1, 1); });
	Hem(Back[0], 0, 1, W);
	AddMesh(Back, Mat, ToUE((S.GX + X1) / 2, 0, (S.GZ + Z1) / 2), false);
}

ARallyWorld::FGroup ARallyWorld::Load(const TArray<FRallyPlant>& From)
{
	FGroup G;
	const int32 Here = St->Country == rally::Land::Desert ? 2 : St->Country == rally::Land::Alpine ? 4 : 1;
	for (const FRallyPlant& P : From)
	{
		if (!(P.In & Here)) continue;
		UStaticMesh* M = Cast<UStaticMesh>(P.Mesh.TryLoad()); if (!M) { UE_LOG(LogRally, Warning, TEXT("Missing scenery: %s"), *P.Mesh.ToString()); continue; }
		FKind& K = G.AddDefaulted_GetRef(); K.Mesh = M; K.Weight = P.Weight; K.Sink = P.Sink; K.bSnow = P.bSnow; K.Tint = P.Tint;
		const FBoxSphereBounds B = M->GetBounds(); K.Mid = FVector(B.Origin.X, B.Origin.Y, 0); const double Tall = B.Origin.Z + B.BoxExtent.Z; K.Scale = P.Size > 0 && Tall > 0 ? P.Size * 100 / Tall : 1;
		// A crown is seldom right above its trunk, and the trunk is what has to stand where the car meets it.
		if (!P.Foot.IsZero()) K.Mid = FVector(P.Foot.X, P.Foot.Y, 0); K.Hit = P.Hit; K.Girth = P.Girth; K.Tough = P.Tough; K.High = Tall * K.Scale / 100;
	}
	return G;
}

ARallyWorld::FKind* ARallyWorld::Pick(FGroup& G, double R, bool White)
{
	double Sum = 0; for (FKind& K : G) if (!White || K.bSnow) Sum += K.Weight;
	R *= Sum; for (FKind& K : G) if (!White || K.bSnow) { R -= K.Weight; if (R <= 0) return &K; }
	return nullptr;
}

void ARallyWorld::Stand(FKind& K, const FRotator& Turn, const FVector& Foot, const FVector& Size, float White)
{ K.At.Add(FTransform(Turn, Foot - Turn.RotateVector(K.Mid * Size), Size)); K.White.Add(White); }

void ARallyWorld::Colour(UStaticMeshComponent* C, const FKind& K)
{
	if (K.Tint.R <= 0) return;
	for (int32 I = 0; I < C->GetNumMaterials(); I++) if (UMaterialInstanceDynamic* M = C->CreateDynamicMaterialInstance(I)) { M->SetVectorParameterValue(TEXT("Tint"), FLinearColor(K.Tint.R, K.Tint.G, K.Tint.B, 1)); M->SetScalarParameterValue(TEXT("Saturation"), K.Tint.A); M->SetScalarParameterValue(TEXT("Autumn"), 0); }
}

void ARallyWorld::Fill(UInstancedStaticMeshComponent* C, const FKind& K)
{
	C->SetNumCustomDataFloats(1); C->AddInstances(K.At, false, false);
	for (int32 I = 0; I < K.White.Num(); I++) if (K.White[I] > 0) C->SetCustomDataValue(I, 0, K.White[I], false);
	C->MarkRenderStateDirty();
}

void ARallyWorld::Place(FGroup& G, float CullMetres, bool Shadows)
{
	for (FKind& K : G)
	{
		if (K.At.IsEmpty()) continue;
		// Scans with Nanite sort themselves out; others need the tree that picks a level of detail for each group.
		const bool bNanite = K.Mesh->HasValidNaniteData();
		UInstancedStaticMeshComponent* C = bNanite ? NewObject<UInstancedStaticMeshComponent>(this) : NewObject<UHierarchicalInstancedStaticMeshComponent>(this);
		C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(K.Mesh); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCastShadow(Shadows); C->bAffectDistanceFieldLighting = Shadows;
		if (CullMetres > 0) C->SetCullDistances((int32)(CullMetres * 80), (int32)(CullMetres * 100));
		C->SetWorldPositionOffsetDisableDistance(12000);     // far plants stand still: the sway is smaller than a pixel there
		// Trees are drawn as voxels a little way off, and the engine takes the whole lean of a voxel in the wind for movement within one frame: the crowns smear. So they stand still.
		if (K.Mesh->GetPathName().Contains(TEXT("tree_"))) C->SetEvaluateWorldPositionOffset(false);
		Colour(C, K); C->SetupAttachment(RootComponent); C->RegisterComponent(); Fill(C, K); Parts.Add(C); K.Drawn = C;
	}
}

void ARallyWorld::BuildForest()
{
	const rally::Stage& S = *St; FGroup Tall = Load(Trees), Small = Load(Saplings), Big = Load(Rocks), Little = Load(Stones), Low = Load(Under); GrassKinds = Load(Grass);
	Props = std::make_shared<rally::Scatter>(); TArray<TPair<FKind*, int32>> Of;
	auto Tie = [&] { for (const TPair<FKind*, int32>& Q : Of) Links.Add({ Q.Key->Drawn, Q.Value }); };
	FRandomStream R(S.Seed + 9); int32 Count = 0; const bool bDesert = S.Country == rally::Land::Desert, bHigh = S.Country == rally::Land::Alpine;
	auto White = [&](double X, double Z) { int N; double A, D, O; S.Locate(X, Z, N, A, D, O); return S.Trend(rally::Surf::Snow, A) > .15 + .7 * R.FRand(); };
	auto Put = [&](FGroup& G, double X, double Z, double Scale, bool Tilt)
	{
		if (bHigh && (&G == &Tall || &G == &Small || &G == &Low)) { const double Y = Ground(X, Z); if (R.FRand() > (&G == &Low ? .12 : 0) + S.Growth(X, Z, Y)) return; }
		const bool Snowy = White(X, Z); FKind* K = Pick(G, R.FRand(), Snowy); if (!K) return;
		const FRotator Turn(Tilt ? R.FRandRange(-14.f, 14.f) : R.FRandRange(-1.5f, 1.5f), R.FRandRange(0.f, 360.f), Tilt ? R.FRandRange(-14.f, 14.f) : R.FRandRange(-1.5f, 1.5f));
		const FVector Size(K->Scale * Scale * R.FRandRange(.94f, 1.06f), K->Scale * Scale * R.FRandRange(.94f, 1.06f), K->Scale * Scale); if (&G != &Tall && IsClear(X, Z)) return;      // people stand here
		Stand(*K, Turn, ToUE(X, Ground(X, Z) - K->Sink * Scale, Z), Size, Snowy); Count++;
		// The same thing for the physics, if it is big enough to matter.
		if (K->Hit <= 0) return; rally::Snag P; P.X = X; P.Z = Z; P.Y = Ground(X, Z); P.R = K->Girth * Scale; P.Top = (K->High - K->Sink) * Scale; P.White = Snowy; const float Cube = Scale * Scale * Scale;
		switch (K->Hit)
		{
		case 1: P.Kind = rally::PropKind::Trunk; P.Top = FMath::Min(P.Top, 7.f); break;
		case 2: P.Kind = rally::PropKind::Young; P.Tough = K->Tough * Cube; break;
		case 3: P.Kind = rally::PropKind::Bush; P.R = FMath::Min(P.R, .5f); P.Tough = FMath::Min(K->Tough * Scale * Scale, 3200.f); break;
		case 4: P.Kind = rally::PropKind::Pulp; P.Tough = K->Tough * Cube; break;
		case 5: P.Kind = rally::PropKind::Rock; if (P.Top < .13f) return; if (const float Kg = K->Tough * Cube; Kg < 600) P.Mass = Kg; break;      // heavier ones sit in the ground
		default: P.Kind = rally::PropKind::Rock; if (P.Top < .13f) return; break;
		}
		if (P.Tough > 0 && P.Tough < 40) return; Props->Add(P); Of.Emplace(K, K->At.Num() - 1);
	};
	auto Trod = [&](double X, double Z) { int N; double A, D, O; S.Locate(X, Z, N, A, D, O); return ARallyGate::Trodden(S, A, FMath::Max(FMath::Abs(D), O) - S.HW[N]); };
	auto Away = [&](double X, double Z) { int N; double A, D, O; S.Locate(X, Z, N, A, D, O); return FMath::Max(FMath::Abs(D), O) - S.HW[N]; };

	// Trunks stand exactly where the simulation has them.
	for (const rally::Tree& T : S.Trees) Put(Tall, T.X, T.Z, T.Scale, false);
	const bool bLab = S.Name == rally::Stage::MapName(rally::Stage::Lab); if (bLab) { Place(Tall, 0, true); Tie(); return; }

	// More forest further out, where no car can get to.
	const double X1 = S.GX + (S.GW - 1) * S.Cell, Z1 = S.GZ + (S.GH - 1) * S.Cell;
	for (double Z = S.GZ + 5; Z < Z1 - 8; Z += 7.5) for (double X = S.GX + 5; X < X1 - 8; X += 7.5)
	{
		const double Px = X + R.FRand() * 6.5, Pz = Z + R.FRand() * 6.5; if (R.FRand() > (bDesert ? .05 + .06 * rally::Stage::Noise(Px / 90, Pz / 90, 81) : .55 + .8 * rally::Stage::Noise(Px / 90, Pz / 90, 81))) continue;
		if (Away(Px, Pz) < 168) continue; Put(Tall, Px, Pz, .7 + .75 * R.FRand(), false);
	}
	// Along the road: young trees, undergrowth, rocks and loose stones.
	auto Beside = [&](double PerMetre, double Near, double Far, double Bias, TFunctionRef<void(double, double, double)> Do)
	{
		for (int32 I = 0; I < S.N * PerMetre; I++)
		{
			const double A = R.FRand() * (S.N - 2), D = (R.FRand() > .5f ? 1 : -1) * (S.HW[(int)A] + Near + FMath::Pow(R.FRand(), Bias) * Far); double X, Z; OnRoad(S, A, D, X, Z);
			const double Real = Away(X, Z); if (Real >= Near * .9 && !Trod(X, Z)) Do(X, Z, Real);
		}
	};
	Beside(bWinter ? .5 : bDesert ? .22 : 1.1, 3.2, bDesert ? 60 : 34, 1.3, [&](double X, double Z, double) { if (rally::Stage::Noise(X / 16, Z / 16, 82) > -.1) Put(Small, X, Z, .45 + .9 * R.FRand() * R.FRand(), false); });
	Beside(bWinter ? .6 : bDesert ? 2.6 : 5.0, bDesert ? 2.2 : 1.7, bDesert ? 90 : 40, 1.2, [&](double X, double Z, double) { if (rally::Stage::Noise(X / 7, Z / 7, 83) > -.15) Put(Low, X, Z, .6 + .7 * R.FRand(), false); });
	Beside(bHigh ? .55 : bDesert ? .30 : .12, 3.5, bHigh || bDesert ? 90 : 60, 1.2, [&](double X, double Z, double) { Put(Big, X, Z, .35 + (bHigh || bDesert ? 2.4 : 1.1) * R.FRand() * R.FRand(), true); });
	Beside(4.0, .15, 14, 2.4, [&](double X, double Z, double Real) { const double Q = R.FRand(); Put(Little, X, Z, Real < 2.5 ? .25 + .5 * Q * Q : .3 + 1.3 * Q * Q * Q, true); });

	// A thicket where the trees begin: it closes the view between the trunks, so the road runs through a forest and not a park.
	Beside(bWinter ? 2.0 : bDesert ? 0.0 : 9.0, 4.6, 26, 1.25, [&](double X, double Z, double) { if (rally::Stage::Noise(X / 13, Z / 13, 85) > -.28) Put(Small, X, Z, .35 + .75 * R.FRand(), false); });
	Beside(bWinter ? .5 : bDesert ? 1.6 : 11.0, 2.8, bDesert ? 45 : 22, 1.2, [&](double X, double Z, double Real) { if (rally::Stage::Noise(X / 9, Z / 9, 86) > -.25) Put(Low, X, Z, 1.0 + 1.1 * R.FRand() * SmoothStep(3.5, 8, Real), false); });
	// Loose stones on gravel roads, swept out of the wheel tracks to the middle and the edges.
	FGroup Loose = Load(Stones);
	for (int32 I = 0; I < S.N * (bDesert ? 4 : 9); I++)
	{
		const double A = R.FRand() * (S.N - 2), Hw = S.HW[(int)A], D = (R.FRand() * 2 - 1) * (Hw + .3), T = (FMath::Abs(D - 0.35 * FMath::Sin(A / 37)) - 0.8) / 0.34;
		if (R.FRand() < FMath::Exp(-T * T) * .93 || S.Share(rally::Surf::Gravel, A, D, .04) < .5 || S.SandAt(A, D) > .3) continue;
		double X, Z; OnRoad(S, A, D, X, Z); const double Q = R.FRand(); Put(Loose, X, Z, .09 + .20 * Q * Q * Q, true);
	}
	Place(Loose, 55, false);

	Place(Tall, 0, true); Place(Small, 260, true); Place(Big, 700, true); Place(Little, 90, false); Place(Low, 130, true); Tie();
	UE_LOG(LogRally, Display, TEXT("Scenery: %d pieces, %d to hit"), Count, Links.Num());
}

void ARallyWorld::PlantBed(FBed& Bed)
{
	const rally::Stage& S = *St; FRandomStream R(Bed.Cell.X * 7919 + Bed.Cell.Y * 104729); for (FKind& K : GrassKinds) { K.At.Reset(); K.White.Reset(); }
	const int32 N = (int32)(BedSize * BedSize * GrassDensity); const FVector Corner = ToUE((Bed.Cell.X + .5) * BedSize, 0, (Bed.Cell.Y + .5) * BedSize);
	for (int32 I = 0; I < N; I++)
	{
		const double X = (Bed.Cell.X + R.FRand()) * BedSize, Z = (Bed.Cell.Y + R.FRand()) * BedSize; const float Q = R.FRand(), Turn = R.FRandRange(0.f, 360.f), Big = R.FRand();
		int M; double A, D, O; S.Locate(X, Z, M, A, D, O); const double Off = FMath::Max(FMath::Abs(D), O) - S.HW[M];
		// Thin at the edge of the road, thick on the verge, patchy under the trees.
		if (!Bared() && S.PaveDist(X, Z) < .35 + .5 * Q) continue;      // side roads and yards
		if (Off < .25 || Big > SmoothStep(.0, 1.3, Off) * (1.05 + .55 * rally::Stage::Noise(X / 5.5, Z / 5.5, 84))) continue;
		if (S.Country == rally::Land::Desert && FMath::Frac(Q * 53.9f) > .035f + .11f * FMath::Max(0.0, rally::Stage::Noise(X / 9, Z / 9, 87))) continue;
		if (S.Country == rally::Land::Alpine && FMath::Frac(Q * 71.3f) < S.SnowOn(X, Z, S.BaseAt(X, Z)) * 1.6 + .35 * (1 - S.Growth(X, Z, S.BaseAt(X, Z)))) continue;
		const bool Trod = ARallyGate::Trodden(S, A, Off); if (Trod && FMath::Frac(Q * 37.3f) > .45f) continue;
		const float Snowy = S.Trend(rally::Surf::Snow, A); if (Snowy > .45 && FMath::Frac(Q * 61.7f) > .05f + .10f * FMath::Max(0.0, rally::Stage::Noise(X / 4, Z / 4, 87))) continue;     // only a few straws stick out of the snow
		FKind* K = Pick(GrassKinds, Q, Snowy > .45); if (!K) continue;
		const double Sc = K->Scale * (.7 + .6 * Big) * (.55 + .45 * SmoothStep(.2, 1.8, Off)) * (Trod || IsClear(X, Z) ? .45 : 1.0);
		Stand(*K, FRotator(0, Turn, 0), ToUE(X, Ground(X, Z) - K->Sink, Z) - Corner, FVector(Sc), Snowy);
	}
	for (int32 I = 0; I < GrassKinds.Num(); I++) { UInstancedStaticMeshComponent* C = Bed.Comps[I]; C->ClearInstances(); C->SetRelativeLocation(Corner); if (GrassKinds[I].At.Num()) Fill(C, GrassKinds[I]); }
}

void ARallyWorld::Tick(float Dt)
{
	Super::Tick(Dt); if (!St || GrassKinds.IsEmpty()) return;
	const APlayerController* Pc = GetWorld()->GetFirstPlayerController(); if (!Pc || !Pc->PlayerCameraManager) return;
	const FVector Eye = Pc->PlayerCameraManager->GetCameraLocation(); const double Ex = Eye.Y / 100, Ez = -Eye.X / 100; const int32 Rad = FMath::CeilToInt(GrassReach / BedSize), Cx = FMath::FloorToInt(Ex / BedSize), Cz = FMath::FloorToInt(Ez / BedSize);
	auto Dist = [&](const FIntPoint& C) { return FMath::Sqrt(FMath::Square((C.X + .5) * BedSize - Ex) + FMath::Square((C.Y + .5) * BedSize - Ez)); };
	for (int32 I = Beds.Num() - 1; I >= 0; I--) if (Dist(Beds[I].Cell) > GrassReach + BedSize * 1.5) { Spare.Add(Beds[I].Comps); Beds.RemoveAtSwap(I); }
	TArray<FIntPoint> Want;
	for (int32 J = -Rad; J <= Rad; J++) for (int32 I = -Rad; I <= Rad; I++) { const FIntPoint C(Cx + I, Cz + J); if (Dist(C) < GrassReach && !Beds.ContainsByPredicate([&](const FBed& B) { return B.Cell == C; })) Want.Add(C); }
	Want.Sort([&](const FIntPoint& A, const FIntPoint& B) { return Dist(A) < Dist(B); });
	const int32 Now = Beds.IsEmpty() ? Want.Num() : FMath::Min(Want.Num(), 4);     // a few a frame, so nothing stutters
	for (int32 I = 0; I < Now; I++)
	{
		FBed& B = Beds.AddDefaulted_GetRef(); B.Cell = Want[I];
		if (Spare.Num()) B.Comps = Spare.Pop();
		else for (FKind& K : GrassKinds)
		{
			UInstancedStaticMeshComponent* C = NewObject<UInstancedStaticMeshComponent>(this); C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(K.Mesh); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCastShadow(false); C->bAffectDistanceFieldLighting = false;
			C->SetCullDistances((int32)(GrassReach * 70), (int32)(GrassReach * 100)); Colour(C, K); C->SetupAttachment(RootComponent); C->RegisterComponent(); Parts.Add(C); B.Comps.Add(C);
		}
		PlantBed(B);
	}
}
