// Wet weather: the closed sky, falling rain or snow, splashes on the road and water on the windows. Only looks; the grip is that of a dry day.
#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RallyRain.generated.h"

class ARallyCar;
class ARallyWorld;
class FRallySim;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UStaticMesh;
class UStaticMeshComponent;
struct FRallyView;

UCLASS()
class ARallyRain : public AActor
{
	GENERATED_BODY()
public:
	ARallyRain();
	/// Hangs the light and sky of a rainy day on an actor that has a root, in place of what ARallyGame::Sky makes for a dry one.
	static void Sky(AActor* To, bool bWinter, bool bDesert = false);
	/// Once a frame, after the car and its camera have moved. bFalls: it rains (or snows). Wet: how wet the ground is, 0 to 1; also handed to all materials as Wet in MPC_Weather.
	void Fall(bool bFalls, float Wet, const FRallySim& Sim, const FRallyView& V, const ARallyCar& Car, const ARallyWorld& World, float Dt);

private:
	struct FSplash { FVector At = FVector::ZeroVector; float Age = 1, Life = .2f, Seed = 0, Big = 0; };
	static constexpr int32 Drops = 7000, Most = 280;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Air;     // the rain near by and further off
	UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> AirLook;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Hits;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Panes;   // the car's windows drawn twice more, with water on them: once to bend the view, once to shade the drops
	UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> PaneLook;
	UPROPERTY() TObjectPtr<UStaticMesh> Cards;
	TArray<FSplash> Splashes; FVector Way = FVector::ZeroVector; float WetNow = -1, Run = 0, RunSide = 0; FRandomStream Dice{ 11 };
	void Make();
};
