// The rally weekend and the results: what the player sees of them, and how they steer the simulation. The rules themselves are in Rally/Public/Event.h.
#pragma once
#include "CoreMinimal.h"
#include "Async/Future.h"
#include "InputCoreTypes.h"
#include "Rally/Public/Event.h"
#include <atomic>

class FRallySim;

/// The drawing tools of ARallyHud::DrawHUD, handed over for one frame. Sizes are for a screen 1080 high and get multiplied by U; places are in pixels.
struct FRallyPen
{
	enum EFace { Plain, Strong, Title };
	enum EIcon { Play, Car, Pin, Speed, Talk, Radio, Crash, Wheel, Quit, Again, Home, Tick, Rain, Coin, Lock };      // as in DrawHUD
	float U = 1, W = 0, H = 0, Side = 0;             // Side: what is left and right of a 16:9 picture on a wider screen
	TFunction<float(const FString&, float, int32)> DoWide; TFunction<void(const FString&, float, float, float, FLinearColor, float, int32)> DoText;
	TFunction<void(float, float, float, float, float, FLinearColor)> Plate; TFunction<void(float, float, float, float, float, float, FLinearColor)> Rim; TFunction<void(FVector2D, FVector2D, float, FLinearColor)> Line; TFunction<void(FVector2D, FVector2D, FVector2D, FLinearColor)> Tri;
	TFunction<void(int32, float, float, float, FLinearColor)> Icon; TFunction<void(const TCHAR*, float, float)> Head; TFunction<void(float, float)> Shade; TFunction<void(FLinearColor)> Fill;      // Fill: the whole screen
	 TFunction<void(float, const TCHAR*, const TCHAR*)> Keys;
	TFunction<bool(float, float, float, float)> Over; TFunction<void(int32, float, float, float, float, int32)> Hit;
	float Wide(const FString& T, float Size, int32 Face = Strong) const { return DoWide(T, Size, Face); }
	void Text(const FString& T, float X, float Y, float Size, FLinearColor C, float Align = 0, int32 Face = Strong) const { DoText(T, X, Y, Size, C, Align, Face); }
	void TextM(const FString& T, float X, float Cy, float Size, FLinearColor C, float Align = 0, int32 Face = Strong) const { DoText(T, X, Cy - Size * .62f * U, Size, C, Align, Face); }
	/// The same, smaller if it does not fit.
	void Snug(const FString& T, float Room, float X, float Cy, float Size, FLinearColor C, float Align = 0, int32 Face = Strong) const { while (Size > 18 && Wide(T, Size, Face) > Room) Size -= 1; TextM(T, X, Cy, Size, C, Align, Face); }
};

class FRallyEvent
{
public:
	explicit FRallyEvent(FRallySim& Sim, bool bTesting);
	~FRallyEvent();

	// For the main menu: opens a page over it. The page closes by itself and leaves the menu as it was.
	void OpenWeekend();
	void OpenResults();
	FString MenuValue() const;                       // "Stage 2 of 4" while a weekend is in progress, else empty

	// For the finish card of a stage.
	bool Counts() const { return Drill == EDrill::Weekend; }      // a stage of a weekend is loaded
	bool IsAgain() const { return Drill == EDrill::Again; }       // an old stage is being driven again
	FString FinishNote() const;                      // one line on what the result means: "Stage 2 of 4, 3rd overall", "2.1 points better than before", or empty
	FString FinishKeys() const;                      // what Enter does now, empty if nothing special
	/// From the finish to the standings, or back to the results. What Enter does.
	void Onward();

	// Called by FRallySim, on the game thread.
	bool Key(const FKey& K);                         // true if it was for one of the pages
	bool Act(const std::string& Id);                 // true if it must not happen now
	void Loading();                                  // another road is about to be built
	void Fit(rally::Damage& Harm);                   // the car was just put at the start, whole: gives it the damage it has to start with
	void Finished(const rally::Prize& P);            // a timed stage was finished, and paid if it pays

	// Called by ARallyGame and its HUD.
	void Tick(float Dt);
	bool Shows() const;
	bool Draw(const FRallyPen& P);                   // true if a page is up and nothing else should be drawn
	bool Click(FName Box);

	rally::Book Book;
private:
	enum class EPage { None, Plan, Standings, Service, Results, Pause };
	enum class EDrill { None, Weekend, Again };
	enum EDo { DoStart, DoLength, DoSpeed, DoOther, DoGo, DoGiveUp, DoLeave, DoOnward, DoJob, DoServed, DoTab, DoEntry, DoCarryOn, DoReset, DoRestart, DoRetire, DoControls, DoQuit };
	struct FButton { EDo Do; FString Name, Value; bool bArrows = false; int32 Icon = 0; int32 I = 0; };

	EPage Here() const;
	TArray<FButton> Buttons() const;
	void Press(); void Turn(int32 Dir); void Back(); void Open(EPage P); void Leave(); FString Help() const;
	void NewDraft(int32 Seed); void Measure(rally::Weekend& E); void Measured(rally::Weekend& E);
	void Launch(); void DriveAgain(const rally::Result& R); void Booked(); void Retire();
	void Lend(); void GiveBack(); void SetHour(int32 To); void Preview(); void Save();
	rally::Weekend* Event() const { return Book.Event.get(); }
	const std::vector<rally::Result>& List() const { return bRecent ? Book.Recent : Book.Bests; }

	void Button(const FRallyPen& P, const TArray<FButton>& All, int32 I, float X, float Y, float Wd, float Ht);
	void DrawPlan(const FRallyPen& P, const TArray<FButton>& All); void DrawStandings(const FRallyPen& P, const TArray<FButton>& All); void DrawService(const FRallyPen& P, const TArray<FButton>& All); void DrawResults(const FRallyPen& P, const TArray<FButton>& All); void DrawPause(const FRallyPen& P, const TArray<FButton>& All); void DrawDriving(const FRallyPen& P);
	void Under(const FRallyPen& P, float X, float Y) const;

	FRallySim& Sim; const bool bTesting;
	EPage Page = EPage::None; EDrill Drill = EDrill::None; int32 Row = 0, Top = 0; bool bRecent = false, bLoading = false, bBooked = false, bWorn = false; int32 Sure = -1, OwnMap = -1; double SureAt = -100; FString Note, FileNote;
	rally::Weekend Draft; int32 Length = 3, Speed = 0; TSet<int32> Picked;       // Picked: jobs of the service, by their kind
	rally::Result Goal; bool bGoal = false; double Got = -1;                     // the stage that is driven again, and how it went
	struct FSurvey { std::atomic<int32> Metres[rally::Weekend::Longest] = {}; }; TSharedPtr<FSurvey, ESPMode::ThreadSafe> Survey;
	FCriticalSection SaveGate; std::string SaveNext; bool bSaving = false; TFuture<void> Saving;      // files are written by another thread
	TArray<FString> Script; float ScriptWait = -3; void Play(float Dt);          // for tests
};
