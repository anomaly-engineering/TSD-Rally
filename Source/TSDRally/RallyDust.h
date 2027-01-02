// Dust, snow spray and tyre smoke thrown up by the wheels.
#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RallyDust.generated.h"

class UInstancedStaticMeshComponent;
struct FRallyView;

UCLASS()
class ARallyDust : public AActor
{
	GENERATED_BODY()
public:
	ARallyDust();
	/// Once a frame. WheelX: half the track in metres. bFrozen holds everything still, for the pause screen.
	bool bDesert = false;                            // sand instead of forest soil: paler, and more of it
	void Blow(const FRallyView& V, float WheelX, const FVector& Eye, float Dt, bool bFrozen, float Wet = 0);
	/// A few puffs at once, for snow falling out of a tree or the dust of a stone. Size in centimetres.
	void Burst(const FVector& At, const FVector& Vel, const FLinearColor& Tint, int32 N, float Size, float Deep);

private:
	struct FPuff { FVector At, Vel; FLinearColor Tint; float Age, Life, From, To, Deep, Seed, Turn; };
	static constexpr int32 Most = 520;
	TArray<FPuff> Puffs; float Owed[4] = {}; FVector Last = FVector::ZeroVector; FRandomStream Dice{ 5 };
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Cards;
};
