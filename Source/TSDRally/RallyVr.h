#pragma once
#include "CoreMinimal.h"
#include "SceneTypes.h"
#include "UObject/Object.h"
#include "RallyVr.generated.h"

class ARallyGame;
class UCanvas;
class UTextureRenderTarget2D;

/// How shapes of the overlays go onto what is below them. On the headset's board they must also write how solid they are.
extern ESimpleElementBlendMode GRallyBlend;

/// Plays the game in a VR headset: sits the player in the car and puts menus and overlays on a board that hangs in front of them.
/// The headset is looked for when the program starts, and only if the setting Vr is on (see TSDRally.cpp).
UCLASS()
class URallyVr : public UObject
{
	GENERATED_BODY()
public:
	void Open(ARallyGame& Game);
	void Close();
	bool On() const { return bOn; }
	/// Once a frame, before the car is drawn.
	void Step(ARallyGame& Game, float Dt);
	/// Where the camera's parent has to be for a player who looks straight ahead to see from At along Aim.
	FTransform Seat(const FVector& At, const FQuat& Aim) const { return Zero.Inverse() * FTransform(Aim, At); }
	/// Lets Paint draw on the board.
	void Draw(UWorld* World, TFunctionRef<void(UCanvas*)> Paint);

	/// For checking: writes down what each eye sees.
	void Tell(const USceneComponent* Seat) const;

private:
	UPROPERTY() TObjectPtr<UTextureRenderTarget2D> Board;
	FTransform Zero;                                 // the head's place and direction that counts as sitting straight
	uint32 Layer = 0; bool bOn = false, bSolid = false; int32 Looks = -1; float Sharp = 0, Tracked = 0; bool bPlaced = false, bWorn = true;
};
