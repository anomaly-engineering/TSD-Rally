// The start and the finish of a stage: arches, barriers, control boards, flags, timing tent and start lights. Barriers and arches are solid (rally::Stage::Fences), the rest is only to look at.
#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Rally/Public/Stage.h"
#include <memory>
#include "RallyGate.generated.h"

class ARallyWorld;

UCLASS()
class ARallyGate : public AActor
{
	GENERATED_BODY()
public:
	ARallyGate();
	/// Sets everything out for a stage. World gives the height of the ground.
	void Show(std::shared_ptr<const rally::Stage> Stage, const ARallyWorld& World);
	/// The garage's camera walks round the car: signs, flags and tents that would come between the two are away as long as it is open.
	void Room(bool bGarage, const FVector& Car);
	/// 0 dry to 1 soaked.
	void SetWet(float Wet);
	/// Works the start lights: seconds to the start, and since. Power: 1 for a sunny day, less in the dark.
	void Count(float Left, float Gone, float Power = 1);
	/// Ground at the start or finish that is trodden down: no bushes there and only short grass. S along the road, Off metres past its edge.
	static bool Trodden(const rally::Stage& St, double S, double Off);

private:
	UPROPERTY() TObjectPtr<class UPrimitiveComponent> Lamps; int32 Shown = -1; bool bRoom = false;
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> Parts;
};
