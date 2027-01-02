// What stands beside the road: closed side roads, farms, filling stations, houses, power lines, fences. rally::Stage decides what stands where and what is solid; this only draws it.
#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Rally/Public/Stage.h"
#include <memory>
#include "RallyRoadside.generated.h"

class ARallyWorld;
class UInstancedStaticMeshComponent;
class ULocalLightComponent;

UCLASS()
class ARallyRoadside : public AActor
{
	GENERATED_BODY()
public:
	ARallyRoadside();
	/// Tells the forest where no bushes may grow. After ARallyCrowd::Show, which empties that list, and before ARallyWorld::Show.
	void Clear(const rally::Stage& St, ARallyWorld& World);
	/// Builds everything for a stage. After ARallyWorld::Show, which knows the ground. -RallyBare leaves it all out, to compare.
	void Show(std::shared_ptr<const rally::Stage> Stage, const ARallyWorld& World);
	/// Adds it all to what a car can hit. After Show.
	void Stand(ARallyWorld& World) const;
	/// Once a frame: lamps and windows of the hour. Car: for the picture tool -RallyPlaceLook=.
	void Shine(int32 Hour, const FVector& Car);

private:
	struct FShown { class UInstancedStaticMeshComponent* C = nullptr; int32 I = 0; UInstancedStaticMeshComponent* Cap = nullptr; int32 CapI = 0; }; TArray<FShown> Shown;      // one for each of the stage's Props
	std::shared_ptr<const rally::Stage> St; const ARallyWorld* Land = nullptr;
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> Parts;
	UPROPERTY() TArray<TObjectPtr<UStaticMesh>> Held;
	struct FLamp { ULocalLightComponent* L; float Cd; }; TArray<FLamp> Lamps; int32 Now = -1, Costed = -1, Frames = 0; TArray<float> Took[2]; bool bWhite = false;
	UPROPERTY() TMap<int32, TObjectPtr<class UMaterialInstanceDynamic>> Paints;
	UPROPERTY() TObjectPtr<class ACameraActor> Lens; UPROPERTY() TObjectPtr<class UTexture2D> Blank;
	void Pave();
	void ParkCar(const rally::Prop& P);
	void Lamp(const FTransform& At, const FVector& Out, float Cd, float Reach, float Kelvin, bool bDown);
};
