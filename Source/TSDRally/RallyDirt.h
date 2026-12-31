// How dirty the car is: earth and snow gather with the way driven, and the materials (Tools/cars/dirt.py) show where they lie.
#pragma once
#include "CoreMinimal.h"

class ARallyCar;
class FRallySim;
class UMaterialInstanceDynamic;
struct FRallyView;

struct FRallyDirt
{
	/// Once a frame. Wet: 0 dry dust, 1 wet mud.
	void Gather(const FRallyView& V, const FRallySim& Sim, float Wet, float Dt);
	/// Hands the amounts to one of the car's materials. Long: how much the body is stretched lengthwise; bOpen: the buggy, without doors, wings and wipers.
	void Show(UMaterialInstanceDynamic* M, const FRallyView& V, float Long, float Wet, bool bOpen) const;
	/// Tells the material which parts turn (1) or only move (2) with a wheel: these have their own middle.
	static void Mark(ARallyCar& Car);

	/// 0 or more: always this dirty, for pictures and the film.
	inline static float Fixed = -1;

private:
	float Earth = 0, Slush = 0; FLinearColor Tread{ .30f, .24f, .175f, 0 };
};
