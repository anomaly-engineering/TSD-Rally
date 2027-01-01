// Dusk and night: the sky, the car's lamps on the road, lamps at the start and finish, and reflecting posts at tight bends. Only looks; the grip is that of the day.
#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Rally/Public/Stage.h"
#include <memory>
#include "RallyNight.generated.h"

class ARallyCar;
class ARallyGate;
class ARallyWorld;
class FRallySim;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UPointLightComponent;
class UStaticMeshComponent;
class USpotLightComponent;
struct FRallyView;

UCLASS()
class ARallyNight : public AActor
{
	GENERATED_BODY()
public:
	ARallyNight();
	enum EHour { Day, Dusk, Night };
	/// Hangs light and sky of a dusk or a night on an actor that has a root, in place of what ARallyGame::Sky and ARallyRain::Sky make for a day.
	/// Does nothing by day and says so with false.
	static bool Sky(AActor* To, int32 Hour, bool bRain, bool bWinter, rally::Land Country);
	/// How bright things that glow by themselves are against the day, for materials whose numbers were set in daylight. 1 by day.
	static float Dim();
	/// Once a frame, after the car, its camera and the rain. By day everything here is switched off.
	void Shine(int32 Hour, const FRallySim& Sim, const FRallyView& V, const ARallyCar& Car, ARallyGate& Gate, const ARallyWorld& World, float Dt);

private:
	UPROPERTY() TArray<TObjectPtr<USpotLightComponent>> Far;      // down the road, with shadows: a narrow beam and a wider one round it
	UPROPERTY() TArray<TObjectPtr<USpotLightComponent>> Near;     // low and wide, one from each lamp
	UPROPERTY() TArray<TObjectPtr<USpotLightComponent>> Tail;
	UPROPERTY() TObjectPtr<UPointLightComponent> Cabin;
	UPROPERTY() TObjectPtr<USpotLightComponent> Studio;           // lets the car be seen in the menu and the garage
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Bulbs;
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> Event;        // what stands at the start and finish of this stage
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Posts;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> PostLook;
	struct FPost { FVector At; float Yaw; bool bDown = false; };
	TArray<FPost> Stand; int32 Layout = -1, Now = -1; double LastS = 0; float Braking = 0; bool bWinter = false;
	void Make();
	void Put(const rally::Stage& St, ARallyGate& Gate, const ARallyWorld& World);
};
