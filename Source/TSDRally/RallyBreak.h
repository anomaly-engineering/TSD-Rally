// What happens to trees, bushes and rocks when a car meets them: they sway, go down or fly away, and bits come off.
#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Rally/Public/Scatter.h"
#include "RallyBreak.generated.h"

class UInstancedStaticMeshComponent;
class FRallySim;
class ARallyWorld;
class ARallyDust;
struct FRallyView;

UCLASS()
class ARallyBreak : public AActor
{
	GENERATED_BODY()
public:
	ARallyBreak();
	/// A new road: nothing is broken there yet.
	void Fresh() { Bodies.Reset(); Bits.Reset(); Serial = -1; }
	/// Once a frame, after the car has been placed.
	void Step(FRallySim& Sim, const FRallyView& V, const ARallyWorld& World, ARallyDust& Dust, float Dt);

private:
	struct FBody { FTransform Home; float Tilt = 0, Fall = 0, Age = 0; FVector Pos, Vel, Spin; FQuat Turn; bool bLies = false, bFlies = false; };
	struct FBit { FVector At, Vel, Spin, Size; FQuat Turn; FLinearColor Tint; float Age, Life, Drag; bool bLies; };
	static constexpr int32 Most = 360;
	TMap<int32, FBody> Bodies; TArray<FBit> Bits; int32 Serial = -1, Drawn = 0; FRandomStream Dice{ 11 };
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Chips;
	void Burst(const rally::Strike& S, const rally::Snag& P, const FRallyView& V, const ARallyWorld& World, ARallyDust& Dust);
	void Throw(const FVector& At, const FVector& Vel, const FVector& Size, const FLinearColor& Tint, float Drag);
};
