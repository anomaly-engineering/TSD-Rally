// Plays the two films in the game: the intro by itself on the first start, and both from the start menu. Any key, mouse button or wheel button ends it.
#pragma once
#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "RallyCinema.generated.h"

class ARallyGame;
class UCanvas;
class UMediaPlayer;
class UMediaSoundComponent;
class UMediaTexture;
struct FInputKeyEventArgs;

UCLASS()
class URallyCinema : public UObject
{
	GENERATED_BODY()
public:
	/// Beside the game's other loose files, so that it can also be watched and copied without the game.
	static FString File(bool bIntro);
	/// Plays the intro if it never was. Never in test runs, unless they ask with -RallyIntro.
	void FirstStart(ARallyGame& Game, bool bTest);
	bool Play(ARallyGame& Game, bool bIntro);
	void Stop();
	bool Playing() const { return bOn; }
	/// True when the film takes this key for itself.
	bool Key(const FInputKeyEventArgs& Args);
	void Step(ARallyGame& Game, float Dt);
	/// False when there is nothing to draw.
	bool Draw(UCanvas& C);

private:
	UPROPERTY() TObjectPtr<UMediaPlayer> Player;
	UPROPERTY() TObjectPtr<UMediaTexture> Picture;
	UPROPERTY() TObjectPtr<UMediaSoundComponent> Sound;
	UFUNCTION() void Failed(FString Url);
	UFUNCTION() void Ended();
	bool bOn = false, bShown = false, bDone = false; double Since = 0; float Told = 0; TArray<TArray<uint8>> Held;
	int32 Ticks = 0, Late = 0; float Took = 0, Slow = 0, Loud = 0;        // how evenly it ran, for the log
};