// The loading screens: a picture of the kind of stage that is being built, instead of a frozen or empty screen.
#pragma once
#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "RallyCurtain.generated.h"

class ARallyGame;
class UCanvas;
class UTexture2D;

UCLASS()
class URallyCurtain : public UObject
{
	GENERATED_BODY()
public:
	/// off: for filming and test pictures, which look at the world itself.
	void Open(ARallyGame& Game, bool bInOff);
	/// Asked once a frame while a new stage waits to be built. True once the picture has been seen, so that the work can begin behind it.
	bool Ready(ARallyGame& Game);
	void Built();
	bool Full() const { return bFull && State != EState::Down; }
	/// For tests: takes a picture of the whole screen when -RallyCurtainShots=name is given.
	void Snap();
	void Step(ARallyGame& Game);
	/// Before the menus are drawn. True: the picture covers everything, draw nothing more.
	bool Under(UCanvas& C, const ARallyGame& Game);
	/// After everything else, while it fades.
	void Over(UCanvas& C, const ARallyGame& Game);

private:
	enum class EState : uint8 { Down, Up, Settling, Fading };
	void Paint(UCanvas& C, const ARallyGame& Game, float Alpha);
	float Alpha() const;
	UPROPERTY() TArray<TObjectPtr<UTexture2D>> Pictures;
	EState State = EState::Down; bool bOff = false, bFull = false, bBoot = true; int32 Picture = 0, Drawn = 0, Turn = 0; double Since = 0; FString Tip;
};
