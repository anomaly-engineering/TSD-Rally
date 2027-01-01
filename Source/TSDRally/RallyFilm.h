// Films the game for the intro: reads a shot list, lets the car drive itself, places a camera and writes every frame and the sound to files.
// Only runs when the game is started with -RallyFilm=<shot list>; see Tools/film/film.ps1 and Tools/film_intro/film.ps1.
#pragma once
#include "CoreMinimal.h"
#include "Containers/Queue.h"
#include <atomic>
#include <memory>

class ARallyGame;
class FJsonObject;
struct FRallyView;
namespace rally { class Audio; }

class FRallyFilm
{
public:
	/// Null unless this run is for filming.
	static TSharedPtr<FRallyFilm> Make(ARallyGame& Game);
	FRallyFilm(ARallyGame& Game);
	~FRallyFilm();
	/// The three steps of a frame: move the game on, take off what the simulation is ahead of the picture, and place the camera.
	void Step(float Dt);
	void Trim(FRallyView& V) const;
	void Aim(const FRallyView& V, float Dt);
	bool Hud() const { return bHud; }

private:
	enum class EPhase { Next, Settle, Lead, Roll, Finish };
	using FKeys = TArray<TArray<double>>;            // each: a time, then the values at it
	struct FTrack { int32 On = 0; FKeys K; };        // On: 0 metres of the road from the place, 1 the car, 2 metres of the road ahead of the car
	struct FShot
	{
		FString Id; int32 Map = 0, Seed = 1, Level = 0, Car = 2, Style = 0, Livery = 0, Cam = 2; FString At, From, Ref; double Len = 3, Pre = 2.5, Hold = 0, S = 0, FromS = 0, RefS = 0;
		float Dirt = 0; int32 Rain = 0; FKeys Pace, Mm, Roll, Zoom; bool bHud = false, bCalls = false, bOwn = false; FTrack Eye, Look; float Soft = 0, Lag = 0, Hand = 0, Fstop = 0;
		// Hour: 0 day, 1 dusk, 2 night. Damage as in the settings, and Smash: what the right front corner met before the shot, in m/s. Count: the start with its countdown.
		// Keys: what is pressed in the menus, or held down while driving instead of the auto-driver. Menu: a page of the menus to film, or "done", the card after a finish.
		int32 Hour = 0, Damage = 0, Drive = 0, Rims = 0, Lamps = 0, Credits = -1, Row = -1; float Smash = 0; bool bCount = false; FString Menu; TArray<TPair<double, FString>> Keys, Hands;
	};
	ARallyGame& G; FString Out; FIntPoint Size{ 1920, 1080 }; int32 Fps = 60, Every = 1; TArray<FShot> Shots; int32 Now = -1; EPhase Phase = EPhase::Next; bool bHud = false;
	double T = 0, Settled = 0, SettleFor = 0, Clock = 0; int32 Frame = 0, Lead = 0, Hidden = 0, Low = 0, Pressed = 0; bool bFresh = false; int32 Loaded = -1;
	std::shared_ptr<rally::Audio> Sound; TArray<float> Pcm; FString Diary; FDelegateHandle Grab;
	TQueue<TPair<FString, FVector>> Asked; std::shared_ptr<std::atomic<int32>> Busy;
	FVector Way = FVector::ZeroVector, Mid = FVector::ZeroVector, Seen = FVector::ZeroVector;

	void Read(const FJsonObject& O, FShot& S) const;
	static TArray<double> At(const FKeys& K, double Time, std::initializer_list<double> Else);
	double Place(const FString& What) const;
	/// A point S metres along the road, D to the right and H above the middle of the road there.
	FVector Road(double S, double D, double H) const;
	void Advance(double Seconds);
	void Begin();
	void Pace(double Time);
	void OpenPage();                                 // the page of the menus this shot wants
	void Press(double Time);                         // the keys of the shot that are due
	void Hear();
	void EndShot();
	void Took(int32 W, int32 H, const TArray<FColor>& Pixels);
	FVector Spot(const FTrack& K, double Time, const FRallyView& V, const FQuat& Turn, const FVector& Base) const;
};