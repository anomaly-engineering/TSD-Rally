// Runs the simulation at 1 kHz on its own thread: controls, car, scoring, telemetry, co-driver and sound input.
#pragma once
#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "Rally/Public/Audio.h"
#include "Rally/Public/Car.h"
#include "Rally/Public/CoDriver.h"
#include "Rally/Public/Input.h"
#include "Rally/Public/Rewards.h"
#include "Rally/Public/Settings.h"
#include "Rally/Public/Telemetry.h"
#include <atomic>
#include <future>
#include <memory>
#include <optional>
#include <thread>

enum class ERallyMode : uint8 { Menu, Run, Pause };
/// Parts of a run. Roll: the car creeps up to the start line by itself. Count: it is held there while the lights count down.
enum class ERallyLeg : uint8 { Drive, Roll, Count };

/// Everything the picture needs of one moment. Copied under the lock, once a frame.
struct FRallyView
{
	FVector Pos = FVector::ZeroVector, Fwd = FVector::ForwardVector, Up = FVector::UpVector, Vel = FVector::ZeroVector;
	double Px = 0, Py = 0, Pz = 0, S = 0, D = 0; float Speed = 0, Rpm = 0, MaxRpm = 8000, Steer = 0, Throttle = 0, Brake = 0, Impact = 0, GLat = 0, GLon = 0, Boost = 0; int32 Gear = 1, Kind = 0, Style = 0, Livery = 0, Rims = 0, Lamps = 0;
	struct FWheel { float Spin = 0, Steer = 0, C = 0, X = 0, Z = 0, W = 0, Rho = 0; bool Ground = false; rally::Surf On = rally::Surf::Gravel; } Wheels[4];
	float HubY = 0, Radius = 0.3f, LapTime = 0; double Late = 0, Points = 0; bool Timed = false, Finished = false;
	rally::Prize Won;                                // once Finished, on a timed stage
	ERallyLeg Leg = ERallyLeg::Drive; float Count = 0, Gone = 1e9f; bool Stopped = false; double ToStop = 0;      // seconds to the start, and since; standing after the finish, and metres to the red board
	std::vector<rally::Tsd::Pass> Passes;            // once Finished: every control
	rally::Damage Harm;
};

class FRallySim
{
public:
	FRallySim();
	~FRallySim();

	/// window: native handle, needed for the wheel. TestPort above 0 keeps away from SimHub, the real wheel and the player's settings.
	void Start(void* Window, int32 TestPort);
	void Stop();

	void Load(int32 Map, int32 Seed = 0);
	void Restart(bool bRoll = false);                // bRoll: from a little way back, up to the line; otherwise straight on the line with a short countdown
	/// Hands over what was planted beside the road, so that the car can hit it. Felled: what was hit since the last time and how everything stands that was touched; Serial changes when it all stands again.
	void Plant(const std::shared_ptr<rally::Scatter>& What);
	bool Felled(TArray<rally::Strike>& Hits, TArray<TPair<int32, rally::Snag>>& Moved, int32& Serial);
	void Aim(double Kind, float Speed);              // for tests: a few metres before the nearest thing of a kind, at this speed in m/s
	void Stray();                                   // for tests: throws the car off the road, onto its roof
	double Where() { FScopeLock L(&Gate); return Car ? Car->S : 0; } double Aside() { FScopeLock L(&Gate); return Car ? Car->D : 0; }
	/// Passes a key press on. False when it means nothing to the game.
	bool Key(const FKey& K);
	void SetKeys(const rally::KeyboardDriver::Keys& K);
	void SetPad(const rally::PadSticks& P);           // the game controller's sticks, once a frame
	std::atomic<bool> bPad{ false }, bPadDrives{ false };      // the controller was used last, so texts name its buttons; it steers the car
	std::atomic<bool> bRecenter{ false };            // in a headset: what the player looks at now is straight ahead
	float LookSide = 0;                              // right stick: looking left or right, -1 to 1
	void SetFocused(bool On);
	FRallyView View();
	void Shift(int32 Dir);
	void Jump(double S);
	/// For checking pictures: as if the right front corner had met a tree at this speed in m/s.
	void Smash(float Speed);

	rally::Settings Cfg;
	std::atomic<ERallyMode> Mode{ ERallyMode::Menu };
	std::atomic<bool> AutoDrive{ false }, bHold{ false };      // bHold: a loading screen hides the road, so the car waits
	std::shared_ptr<const rally::Stage> Stage;       // replaced on the game thread only
	int32 Map = 0, Camera = 0; int32 Layout = 0;     // Layout counts up with every new road
	FString Toast; double ToastAt = -100;
	std::unique_ptr<rally::InputSystem> Input;
	std::shared_ptr<rally::Audio> Sound;             // made by the sound component, which knows the sample rate
	void MakeSound(int32 SampleRate);
	void Say(const FString& What);

	/// The menu and the pause screen: rows of choices, worked with the arrow keys, Enter or the mouse.
	/// Options: everything the row can be set to, shown side by side in the garage; Now is the one that is chosen.
	/// In the controls page a row can also be an action: Act counts in Actions(), Value is its key and Wheel its button.
	struct FRow { FString Name, Value; TArray<FString> Options; int32 Now = 0; FString Wheel; int32 Act = -1; float Fill = -1; int32 Do = 0; };      // Fill: how far a slider is, 0 to 1. Do: a button, see EDo
	enum EDo { DoNone, DoSetup, DoReset, DoSwitch, DoHowTo, DoShop, DoStart, DoGarage, DoStages, DoCoDriver, DoRadio, DoDamage, DoControls, DoQuit, DoNewRoad, DoBack, DoAgain, DoMenu, DoEvent, DoResults, DoOnward, DoIntro, DoFree, DoTune, DoPlain };
	TArray<FRow> Rows() const;
	int32 Row = 0; bool bQuit = false, bGarage = false, bShop = false, bHowTo = false, bIntro = false;     // the last two: the player asks for a film
	bool bStages = false, bDone = false;             // the page where the stage is chosen; the results after a stage, drawn while the car stands
	bool bFree = false;                              // free driving: a road made by chance, without controls or a clock
	int32 RowOf(int32 Do) const;                     // where the row with this button is, 0 if there is none
	int32 NextId() const { return LoadAt > 0 ? NextMap : Map; }
	/// What the chosen stage is like, for the stage page: a few numbers and a few sentences.
	struct FBrief { TArray<TPair<FString, FString>> Facts; TArray<FString> Lines; }; FBrief Brief() const;
	static const int32 MapOrder[rally::Stage::Maps]; static const TCHAR* const Hours[3];

	/// Everything that can be given a key or a button. Id is the name in the settings file; Wheel the name of the binding, null if it cannot be on a wheel.
	struct FAction { const char* Id; const TCHAR* Name; const char* Wheel; FKey Key; int32 Tab; const TCHAR* Hint; };
	static const TArray<FAction>& Actions();
	static constexpr int32 Tabs = 6;
	bool bControls = false; int32 Tab = 0, Col = 0;  // the controls page, its section, and the column: 0 keyboard, 1 wheel
	int32 Listen = -1;                               // the action that waits for a key
	FString Note;                                    // what the last change on the page did
	FKey KeyOf(const char* Id) const;
	FString KeyName(const char* Id) const;           // for texts: "Esc", "Space bar", or "no key"
	FString ControlHelp() const;
	void OpenControls(bool bOpen);
	void Act(const std::string& Id);                 // does what the key or button is for
	/// For filming (RallyFilm): from 0 on the simulation follows this clock instead of the real one; FilmDone says how far it has got. FilmPace: times the speed the auto-driver aims for.
	std::atomic<double> FilmTime{ -1 }, FilmDone{ 0 }; std::atomic<float> FilmPace{ 1 };
	bool Film() const { return FilmTime >= 0; }
	float TestSteer = 0;                             // for checking pictures: turns the wheels without driving

	void Rebuild();                                  // same road, other car or drivetrain
	void Pick(int32 InRow, int32 Option);            // garage: sets a row straight to one of its options
	bool Walk(int32 X, int32 Y);                     // a step in the start menu; false if nothing stands there
	void Press();                                    // does what the chosen row says
	void Turn(int32 Dir);                            // changes the chosen row's value
	/// Once a frame: a new road is only built when the choice has stood still for a moment.
	void Poll();
	bool Waiting() const { return LoadAt > 0; }

	static const TCHAR* DriveNames[3];
	static const TCHAR* StyleNames[5][3];
	struct FLivery { const TCHAR* Name; FLinearColor A, B, C; float Pattern, Metal; int32 Decal, Price; }; static constexpr int32 Paints = 14; static const FLivery Liveries[Paints];
	/// Wheel finishes and headlight colours; the first of each is the car's own. Finish: shine of the wheel as roughness, Metal 0 paint to 1 metal.
	struct FExtra { const TCHAR* Name; FLinearColor C; float Metal, Finish; int32 Price; }; static constexpr int32 RimCount = 8, LampCount = 5; static const FExtra Rims[RimCount], Lamps[LampCount];

	/// The style shop, a page of the garage. Shelf: 0 paint, 1 wheels, 2 headlights. What is looked at there is on the car at once, but only stays if it is owned.
	static constexpr int32 Shelves = 3; int32 Try[Shelves] = { -1, -1, -1 }; bool bSure = false;
	static int32 ShelfSize(int32 Shelf); static const TCHAR* ItemName(int32 Shelf, int32 I); static int32 Price(int32 Shelf, int32 I);
	bool Owns(int32 Shelf, int32 I) const; int32 Worn(int32 Shelf) const;      // Worn: what the player chose of the things that are theirs
	int32 Shown(int32 Shelf) const { return Try[Shelf] >= 0 ? Try[Shelf] : Worn(Shelf); }
	TArray<int32> OwnedPaints() const;
	bool Cheapest(int32& Shelf, int32& I) const;     // the cheapest thing that is not owned yet
	/// The tuning page of the garage. Each vehicle type keeps its own setup.
	bool bTune = false; void OpenTune(bool bOpen); void SetTune(const rally::Tune& T); rally::Tune Setup() const { rally::Tune T; T.Unpack(Cfg.Tuned[Cfg.Car][0], Cfg.Tuned[Cfg.Car][1]); return T; }
	static FString TuneValue(const rally::CarSpec& C, int32 I, int32 Step); FString TuneHelp() const;
	void OpenShop(bool bOpen); FString ShopHelp() const;
	class FRallyEvent* Event = nullptr;              // the rally weekend, if there is one; owned by ARallyGame
	void Play(int32 Id, int32 Seed) { LoadAt = 0; bGarage = bShop = bStages = bFree = false; Load(Id, Seed); Row = 0; Mode = ERallyMode::Run; }      // builds this very road and starts on it
	void Mend(const rally::Damage& D) { FScopeLock L(&Gate); if (!Car) return; const int32 Serial = Car->Harm.Serial; Car->Harm = D; Car->Harm.Serial = Serial + 1; }      // shows the car in this state
	bool bPayAll = false; void KeepIn(const FString& File);      // for tests: pay auto-driven runs too, and save to a file of their own
	static const int32 TypeOrder[5];                 // vehicle types in the order the garage shows them
	static FString Clock(double T);
	/// Speeds and distances as the player reads them, in kilometres or miles. Long: along the road, Near: a short way.
	int32 Fast(double Kmh) const { return FMath::RoundToInt32(Kmh * (Cfg.Miles ? .621371 : 1)); }
	const TCHAR* FastUnit() const { return Cfg.Miles ? TEXT("mph") : TEXT("km/h"); }
	double Far(double Metres) const { return Metres / (Cfg.Miles ? 1609.344 : 1000); }
	FString Long(double Metres) const { return FString::Printf(TEXT("%.1f %s"), Far(Metres), Cfg.Miles ? TEXT("mi") : TEXT("km")); }
	FString Near(double Metres) const { return Cfg.Miles ? FString::Printf(TEXT("%.0f yd"), Metres * 1.093613) : FString::Printf(TEXT("%.0f m"), Metres); }
	std::string NoteText(const std::string& Note) const;      // a pace note; those with a speed in them in the player's unit

private:
	TArray<FKey> KeyNow;                             // as Actions()
	std::string ForceSaid; double PolledAt = 0; bool bForceDue = false; void ResetDefaults(); int32 SureReset = 0; bool bSetupWas = false;
	void LoadKeys(); void KeepKeys(); void SetKey(int32 A, const FKey& K); void Begin(int32 A); void ClearCell(); void Adjust(int32 InRow, int32 Dir); void UseMiles(bool bOn);
	void Run();
	rally::Controls ReadControls(float Dt);
	void FeedSound();
	void FillTelemetry(rally::TelemetryFrame& F, bool Paused) const;
	std::shared_ptr<rally::Stage> Fetch(int32 Id);
	void Ahead(int32 Id);
	int32 NewSeed(); void Roam(); void Home(); int32 HomeMap = 0, LastFree = -1;      // Roam: a new free road; Home: back to the stage chosen in the menu
	int32 NextMap = 0, NextSeed = 0; double LoadAt = 0; bool Rainy(int32 Id) const { return Cfg.Weather == 1 && Id != 2; }

	FCriticalSection Gate;                           // guards Car, Score and the fields below it
	std::unique_ptr<rally::Car> Car; std::unique_ptr<rally::Tsd> Score; rally::Prize Won; std::atomic<bool> bUnpaid{ false };
	void Browse(int32 Shelf, int32 I); void Buy(int32 Shelf); void Save() { if (!Testing || bKeepTest) Cfg.Save(); } bool bKeepTest = false;
	double RunTime = 0, LapTime = 0; bool Finished = false; float AutoSteer = 0, Stuck = 0;
	ERallyLeg Leg = ERallyLeg::Drive; float Count = 0, Gone = 1e9f, Still = 0; bool bStopped = false, bTold = false; std::atomic<bool> bShowDone{ false };      // under Gate, but for the last
	double LineS() const { return Stage->StartS - FMath::Abs(Car->Spec.WheelF) - 1.05; }      // with the nose just behind the line
	void CountIn(float Seconds); void Hold(rally::Controls C, double Now);
	rally::KeyboardDriver Keyboard; rally::KeyboardDriver::Keys Held; rally::PadDriver Pad; rally::PadSticks Sticks; int LeverAt = -99; bool Press(const FKey& K); bool PadKey(const FKey& K);
	std::unique_ptr<rally::Telemetry> Tele; std::unique_ptr<rally::CoDriver> Mate; std::string Word; double WordAt = 0; bool NewNotes = false; bool bVoiceTold = false;
	std::future<std::shared_ptr<rally::Stage>> Prep[rally::Stage::Maps];
	double RoadS = 0; float LostFor = 0, Elsewhere = 0; std::atomic<bool> bLost{ false };      // the first three under Gate
	std::atomic<float> FfbRaw{ 0 }, FfbImpact{ 0 }, SteerNow{ 0 };
	std::thread Thread; std::atomic<bool> Quit{ false }, TelOn{ true }; bool Testing = false; int32 Seeds = 0;
};
