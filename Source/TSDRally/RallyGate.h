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
	/// 0 dry to 1 soaked.
	void SetWet(float Wet);
	/// Ground at the start or finish that is trodden down: no bushes there and only short grass. S along the road, Off metres past its edge.
	static bool Trodden(const rally::Stage& St, double S, double Off);

private:
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> Parts;
};
