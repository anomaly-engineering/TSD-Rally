// Draws a rally stage: the road, the land around it, the forest, and the grass close to the camera.
#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RallyMesh.h"
#include "Rally/Public/Stage.h"
#include "Rally/Public/Scatter.h"
#include <memory>
#include "RallyWorld.generated.h"

class UInstancedStaticMeshComponent;
class UStaticMeshComponent;

/// One kind of thing that is scattered about. Set in Config/DefaultGame.ini, so scenery can be swapped without a rebuild.
USTRUCT()
struct FRallyPlant
{
	GENERATED_BODY()
	UPROPERTY(config) FSoftObjectPath Mesh;
	UPROPERTY(config) float Size = 0;                // height in metres that a scale of 1 should have; 0 keeps the scan's own size
	UPROPERTY(config) float Weight = 1;              // how common it is within its group
	UPROPERTY(config) float Sink = 0;                // metres it stands in the ground
	UPROPERTY(config) int32 In = 5;                  // where it grows, added up: 1 forest, 2 desert, 4 mountain
	UPROPERTY(config) FLinearColor Tint = FLinearColor(0, 0, 0, 0);      // another colour than the scan has; alpha is how much of the scan's own colour stays
	UPROPERTY(config) FVector2D Foot = FVector2D::ZeroVector;            // where the trunk meets the ground, in the mesh's own units; zero: the middle of the mesh
	UPROPERTY(config) int32 Hit = 0;                 // what a car meets: 0 nothing, 1 trunk, 2 young tree, 3 bush, 4 cactus, 5 rock, 6 stump
	UPROPERTY(config) float Girth = 0;               // radius of the solid part in metres at a scale of 1
	UPROPERTY(config) float Tough = 0;               // for 2 to 4: work to bend it over, in joules; for 5: its weight in kg
	UPROPERTY(config) bool bSnow = false;            // still fits when the ground is white
};

UCLASS(config = Game)
class ARallyWorld : public AActor
{
	GENERATED_BODY()
public:
	ARallyWorld();
	/// Builds everything for a stage. The meshes are prepared on all cores.
	void Show(std::shared_ptr<const rally::Stage> Stage);
	virtual void Tick(float Dt) override;
	/// Height of the drawn ground in metres, simulation axes.
	double Ground(double X, double Z) const;
	bool Dry() const { return St && St->Country == rally::Land::Desert; }
	/// What a car can hit, made by Show from the very plants that are drawn, and which instance each of them is.
	struct FLink { UInstancedStaticMeshComponent* C; int32 I; UInstancedStaticMeshComponent* Cap = nullptr; int32 CapI = 0; };      // Cap: the snow on it
	std::shared_ptr<rally::Scatter> Props; TArray<FLink> Links;
	/// Places where no bushes, young trees or rocks grow. Set before Show; Bare is emptied by ARallyCrowd::Show, so add others after that.
	void KeepClear(double X, double Z, double Radius) { const FVector P(X, Z, Radius); const int32 G = FMath::CeilToInt(Radius / 8); for (int32 J = -G; J <= G; J++) for (int32 I = -G; I <= G; I++) Bare.FindOrAdd(FIntPoint(FMath::FloorToInt(X / 8) + I, FMath::FloorToInt(Z / 8) + J)).Add(P); }
	bool IsClear(double X, double Z) const { if (const TArray<FVector>* L = Bare.Find(FIntPoint(FMath::FloorToInt(X / 8), FMath::FloorToInt(Z / 8)))) for (const FVector& P : *L) if (FMath::Square(P.X - X) + FMath::Square(P.Y - Z) < P.Z * P.Z) return true; return false; }
	TMap<FIntPoint, TArray<FVector>> Bare;

	UPROPERTY(config) FSoftObjectPath RoadMaterial;
	UPROPERTY(config) FSoftObjectPath LandMaterial;
	UPROPERTY(config) TArray<FRallyPlant> Trees;
	UPROPERTY(config) TArray<FRallyPlant> Saplings;
	UPROPERTY(config) TArray<FRallyPlant> Rocks;
	UPROPERTY(config) TArray<FRallyPlant> Stones;
	UPROPERTY(config) TArray<FRallyPlant> Under;     // ferns and shrubs
	UPROPERTY(config) TArray<FRallyPlant> Grass;
	UPROPERTY(config) float GrassReach = 70;         // metres
	UPROPERTY(config) float GrassDensity = 5;        // tufts per square metre

private:
	struct FKind { UStaticMesh* Mesh = nullptr; float Scale = 1, Sink = 0, Weight = 1; int32 Hit = 0; float Girth = 0, Tough = 0, High = 0; UInstancedStaticMeshComponent* Drawn = nullptr; bool bSnow = false; FLinearColor Tint = FLinearColor(0, 0, 0, 0); FVector Mid = FVector::ZeroVector; TArray<FTransform> At; TArray<float> White; };
	using FGroup = TArray<FKind>;

	std::shared_ptr<const rally::Stage> St;
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> Parts;
	UPROPERTY() TArray<TObjectPtr<UStaticMesh>> Held;
	struct FBed { FIntPoint Cell; TArray<UInstancedStaticMeshComponent*> Comps; };
	TArray<FBed> Beds; TArray<TArray<UInstancedStaticMeshComponent*>> Spare; FGroup GrassKinds; bool bWinter = false;

	void Clear();
	void BuildRoad(UMaterialInterface* Mat);
	void BuildLand(UMaterialInterface* Mat);
	void BuildForest();
	FGroup Load(const TArray<FRallyPlant>& From);
	/// Picks a kind for a random number 0..1; null when none suits the ground.
	static FKind* Pick(FGroup& G, double R, bool White);
	/// Adds one, standing with the middle of its foot at a point.
	static void Stand(FKind& K, const FRotator& Turn, const FVector& Foot, const FVector& Size, float White);
	static void Fill(UInstancedStaticMeshComponent* C, const FKind& K);
	void Place(FGroup& G, float CullMetres, bool Shadows);
	void AddMesh(const TArray<FMeshData>& Lods, UMaterialInterface* Mat, const FVector& At, bool Shadows);
	void PlantBed(FBed& Bed);
	/// Gives a component the colours its kind has in this country.
	void Colour(UStaticMeshComponent* C, const FKind& K);
	double Sunk(double X, double Z) const;
};
