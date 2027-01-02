#include "RallySim.h"
#include "RallyEvent.h"
#include "Rally/Public/DashNotes.h"
#include "RallyMesh.h"
#include "HAL/PlatformProcess.h"
#include "HAL/PlatformTime.h"
#include "Misc/Paths.h"
#include "Windows/AllowWindowsPlatformTypes.h"
#include <windows.h>
#include <timeapi.h>
#include "Windows/HideWindowsPlatformTypes.h"

DEFINE_LOG_CATEGORY_STATIC(LogRallySim, Log, All);
using RStage = rally::Stage;

const TCHAR* FRallySim::DriveNames[3] = { TEXT("All-wheel drive"), TEXT("Front-wheel drive"), TEXT("Rear-wheel drive") };
const TCHAR* FRallySim::StyleNames[5][3] = { { TEXT("Notchback"), TEXT("Fastback"), TEXT("Classic") }, { TEXT("Sport"), TEXT("Off-roader"), TEXT("Crossover coupe") }, { TEXT("Three-door"), TEXT("Wide-body"), TEXT("Classic") }, { TEXT("Single cab"), TEXT("Crew cab"), TEXT("Desert racer") }, { TEXT("Sand rail"), TEXT("Side-by-side"), TEXT("Dune racer") } };
const int32 FRallySim::TypeOrder[5] = { 4, 2, 0, 1, 3 };
const int32 FRallySim::MapOrder[RStage::Maps] = { 0, 1, 2, RStage::Desert, RStage::Mountain, 3, RStage::Lab };
const TCHAR* const FRallySim::Hours[3] = { TEXT("Day"), TEXT("Dusk"), TEXT("Night") };
const FRallySim::FLivery FRallySim::Liveries[Paints] = {
	{ TEXT("Works blue"), FLinearColor(.008f, .045f, .24f), FLinearColor(.70f, .71f, .72f), FLinearColor(.80f, .19f, .015f), 0, .35f, 0, 0 },
	{ TEXT("Violet"), FLinearColor(.095f, .014f, .25f), FLinearColor(.42f, .24f, .80f), FLinearColor(.72f, .72f, .74f), 1, .35f, 1, 0 },
	{ TEXT("White"), FLinearColor(.74f, .75f, .76f), FLinearColor(.020f, .021f, .024f), FLinearColor(.55f, .012f, .016f), 2, 0, 2, 0 },
	{ TEXT("Red"), FLinearColor(.42f, .010f, .012f), FLinearColor(.72f, .72f, .72f), FLinearColor(.020f, .021f, .024f), 3, .15f, 3, 0 },
	{ TEXT("Black and gold"), FLinearColor(.010f, .010f, .011f), FLinearColor(.50f, .30f, .07f), FLinearColor(.50f, .30f, .07f), 4, .2f, 4, 0 },
	{ TEXT("Forest"), FLinearColor(.012f, .085f, .035f), FLinearColor(.80f, .62f, .03f), FLinearColor(.72f, .72f, .72f), 5, .25f, 5, 0 },
	{ TEXT("Sunset orange"), FLinearColor(.62f, .115f, .008f), FLinearColor(.020f, .021f, .024f), FLinearColor(.74f, .74f, .74f), 3, .2f, 0, 400 },
	{ TEXT("Raspberry"), FLinearColor(.40f, .012f, .11f), FLinearColor(.74f, .74f, .74f), FLinearColor(.020f, .021f, .024f), 5, .35f, 0, 500 },
	{ TEXT("Glacier"), FLinearColor(.24f, .46f, .60f), FLinearColor(.010f, .040f, .15f), FLinearColor(.74f, .74f, .74f), 1, .4f, 2, 500 },
	{ TEXT("Desert sand"), FLinearColor(.42f, .29f, .155f), FLinearColor(.070f, .036f, .018f), FLinearColor(.52f, .10f, .018f), 2, 0, 2, 600 },
	{ TEXT("Electric lime"), FLinearColor(.33f, .60f, .018f), FLinearColor(.012f, .013f, .014f), FLinearColor(.012f, .013f, .014f), 2, .1f, 2, 750 },
	{ TEXT("Midnight teal"), FLinearColor(.004f, .085f, .105f), FLinearColor(.50f, .30f, .07f), FLinearColor(.50f, .30f, .07f), 4, .6f, 4, 900 },
	{ TEXT("Copper"), FLinearColor(.55f, .20f, .080f), FLinearColor(.015f, .015f, .016f), FLinearColor(.015f, .015f, .016f), 0, .9f, 0, 1200 },
	{ TEXT("Liquid silver"), FLinearColor(.74f, .75f, .77f), FLinearColor(.012f, .013f, .014f), FLinearColor(.55f, .012f, .016f), 3, 1, 2, 1500 } };
const FRallySim::FExtra FRallySim::Rims[RimCount] = {
	{ TEXT("As it came"), FLinearColor(.45f, .46f, .48f), 1, .27f, 0 }, { TEXT("Gloss white"), FLinearColor(.74f, .75f, .76f), 0, .22f, 300 }, { TEXT("Satin black"), FLinearColor(.016f, .017f, .018f), 0, .42f, 300 }, { TEXT("Gold"), FLinearColor(.78f, .47f, .11f), 1, .27f, 450 },
	{ TEXT("Rally red"), FLinearColor(.50f, .012f, .012f), 0, .24f, 450 }, { TEXT("Bronze"), FLinearColor(.36f, .19f, .085f), 1, .33f, 600 }, { TEXT("Electric blue"), FLinearColor(.012f, .13f, .72f), .5f, .24f, 600 }, { TEXT("Mirror chrome"), FLinearColor(.88f, .89f, .90f), 1, .07f, 900 } };
const FRallySim::FExtra FRallySim::Lamps[LampCount] = {
	{ TEXT("As it came"), FLinearColor(1, 1, 1), 0, 0, 0 }, { TEXT("Rally yellow"), FLinearColor(1.15f, .74f, .06f), 0, 0, 250 }, { TEXT("Ice blue"), FLinearColor(.30f, .72f, 1.5f), 0, 0, 300 }, { TEXT("Green"), FLinearColor(.10f, 1.35f, .22f), 0, 0, 400 }, { TEXT("Violet"), FLinearColor(.72f, .20f, 1.6f), 0, 0, 500 } };
std::string FRallySim::NoteText(const std::string& T) const { return Cfg.Miles && T.rfind("AVERAGE ", 0) == 0 ? "AVERAGE " + std::to_string(Fast(std::atoi(T.c_str() + 8))) : T; }
FString FRallySim::Clock(double T) { return FString::Printf(TEXT("%d:%05.2f"), (int32)T / 60, FMath::Fmod(T, 60.0)); }

FRallySim::FRallySim() { FMemory::Memzero(&Held, sizeof(Held)); }
FRallySim::~FRallySim() { Stop(); }
void FRallySim::Say(const FString& What) { Toast = What; ToastAt = FPlatformTime::Seconds(); }

void FRallySim::Start(void* Window, int32 TestPort)
{
	Testing = TestPort > 0;
	const FString File = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("settings.json"));
	if (Cfg.Load(*File) == rally::LoadResult::Missing) UE_LOG(LogRallySim, Display, TEXT("No settings yet at %s"), *File);
	if (Testing) { Cfg.UseForTest(TestPort); Cfg.ReadOnly = true; } LoadKeys(); Cfg.Credits = FMath::Max(0, (int32)Cfg.Credits);
	Cfg.Level = rally::Clampi(Cfg.Level, 0, rally::Tsd::Levels - 1); Cfg.Car = rally::Clampi(Cfg.Car, 0, (int)rally::CarSpec::All().size() - 1); Cfg.Drive = rally::Clampi(Cfg.Drive, 0, 2); Cfg.Style = rally::Clampi(Cfg.Style, 0, 2); Cfg.Livery = rally::Clampi(Cfg.Livery, 0, Paints - 1); if (!Owns(0, Cfg.Livery)) Cfg.Livery = 0; Cfg.Wheels = rally::Clampi(Cfg.Wheels, 0, RimCount - 1); if (!Owns(1, Cfg.Wheels)) Cfg.Wheels = 0; Cfg.Lamps = rally::Clampi(Cfg.Lamps, 0, LampCount - 1); if (!Owns(2, Cfg.Lamps)) Cfg.Lamps = 0; Cfg.DamageLevel = rally::Clampi(Cfg.DamageLevel, 0, 2); Cfg.Weather = rally::Clampi(Cfg.Weather, 0, 1); Cfg.Hour = rally::Clampi(Cfg.Hour, 0, 2);

	rally::InputOptions O; const double T0 = FPlatformTime::Seconds(); const bool bFeeler = Testing && FParse::Param(FCommandLine::Get(), TEXT("RallyWheelProbe")); O.AllowForce = !Testing || bFeeler;      // the probe: the real wheel, with next to no force
	O.ForceSource = [this, T0, Feel = rally::ForceFeel()]() mutable { const float F = Feel.Run(FfbRaw, FfbImpact, SteerNow, FPlatformTime::Seconds() - T0); return Mode == ERallyMode::Run ? F : 0.f; };
	O.FollowSource = [this]() -> std::optional<float> { if (AutoDrive && Mode == ERallyMode::Run) return SteerNow.load(); return std::nullopt; };
	if (bFeeler) { Cfg.FfbGain = .05f; O.ForceSource = [] { static int32 K = 0; return ++K & 1 ? .002f : .004f; }; O.FollowSource = nullptr; }
	Input = std::make_unique<rally::InputSystem>(Window, Cfg, O); if (bFeeler) Input->SetForceOn(true, true);
	if (!Testing && Cfg.FfbOn && Cfg.FfbChecked) Input->SetForceOn(true, true);      // as the player left it
	Tele = std::make_unique<rally::Telemetry>(Cfg); Mate = std::make_unique<rally::CoDriver>(std::filesystem::path(*FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir() / TEXT("Rally/Voice/codriver.bin")))); Mate->Warm();
	bForceDue = !Testing && Cfg.FfbOn && !Cfg.FfbChecked; timeBeginPeriod(1); Quit = false;
	Thread = std::thread([this] { SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_HIGHEST); Run(); });
}

void FRallySim::Stop()
{
	if (!Thread.joinable()) return;
	Quit = true; Thread.join(); timeEndPeriod(1);
	Input.reset(); rally::TelemetryFrame F; if (Car) { FillTelemetry(F, true); Tele->Finish(F); } Tele.reset(); Mate.reset();
	Save();
}

int32 FRallySim::NewSeed() { return Testing ? 100 + ++Seeds : FMath::RandRange(1, (1 << 28) - 1); }
void FRallySim::Ahead(int32 Id)
{
	if (Id == RStage::Lab || Prep[Id].valid()) return; const int32 Seed = NewSeed(), Level = Cfg.Level; const bool bWet = Rainy(Id);
	Prep[Id] = std::async(std::launch::async, [Id, Seed, Level, bWet] { return std::shared_ptr<RStage>(RStage::Make(Id, Seed, Level, bWet)); });
}
std::shared_ptr<RStage> FRallySim::Fetch(int32 Id)
{
	if (Id == RStage::Lab) return RStage::Make(Id, 0, 0, Rainy(Id)); std::shared_ptr<RStage> St = Prep[Id].valid() ? Prep[Id].get() : std::shared_ptr<RStage>(RStage::Make(Id, NewSeed(), Cfg.Level, Rainy(Id)));
	return St->Pace == Cfg.Level && St->Wet == Rainy(Id) ? St : std::shared_ptr<RStage>(RStage::Make(Id, St->Seed, Cfg.Level, Rainy(Id)));
}

void FRallySim::Load(int32 Id, int32 Seed)
{
	if (Event) Event->Loading();      // gives back the player's own weather, speed and car
	std::shared_ptr<RStage> St = Seed > 0 && Id != RStage::Lab ? std::shared_ptr<RStage>(RStage::Make(Id, Seed, Cfg.Level, Rainy(Id))) : Fetch(Id); if (bFree) St->Untime();
	{ FScopeLock L(&Gate); Score.reset(); Car = std::make_unique<rally::Car>(*St, Cfg.Car, (rally::Axles)(int)Cfg.Drive, Setup()); Stage = St; Map = Id; Layout++; NewNotes = true; }
	Restart(true); Ahead(Id); UE_LOG(LogRallySim, Display, TEXT("Stage %d, road %d, %s, first average %d, finish at %.0f m"), Id, St->Seed, St->Wet ? TEXT("wet") : TEXT("dry"), St->CastAt(St->StartS + 1), St->FinishS);
}

/// Free driving: any of the landscapes but the last one, and a road nobody has seen yet.
void FRallySim::Roam()
{
	if (!bFree) { HomeMap = NextId(); LastFree = Map; } LoadAt = 0; bFree = true; int32 Id; do Id = MapOrder[NewSeed() % (RStage::Maps - 1)]; while (Id == LastFree); LastFree = Id; Load(Id);
}
void FRallySim::Home() { const int32 Id = bFree ? HomeMap : Map; bFree = false; Load(Id); }

/// Holds the car on the line until the clock starts.
void FRallySim::CountIn(float Seconds) { Leg = ERallyLeg::Count; Count = Seconds; Car->SetAuto(Cfg.AutoGearbox || AutoDrive); if (Car->Gear < 1) Car->RequestGear(1); AutoSteer = 0; }

/// One step of the time before the start. Runs on the simulation's thread, under Gate.
void FRallySim::Hold(rally::Controls C, double Now)
{
	constexpr float Dt = 0.001f; const float V = Car->SpeedMs;
	if (Leg == ERallyLeg::Roll)
	{
		if (Count == 0) { Word = "average " + std::to_string(Fast(Stage->CastAt(Stage->StartS + 1))); WordAt = Now; }
		// Creep up to the line: as fast as it can still stop gently, but no more than a brisk walk.
		const double Left = LineS() - Car->S; const float Want = (float)FMath::Min(3.2, FMath::Sqrt(2 * 1.3 * FMath::Max(0.0, Left - .05))); rally::Controls Q; Q.Steer = (float)FMath::Clamp(-Car->D * .3, -.2, .2); Q.Throttle = Left > .3 ? FMath::Clamp((Want - V) * .5f, 0.f, .28f) : 0; Q.Brake = Left < .1 ? .6f : FMath::Clamp((V - Want) * .6f, 0.f, .6f);
		Car->Step(Dt, Q); Count += Dt; if ((Left < .6 && FMath::Abs(V) < .3f) || Count > 9) CountIn(5);
	}
	else
	{
		C.Brake = C.Handbrake = 1; Car->Step(Dt, C); const int32 Was = FMath::CeilToInt(Count); Count -= Dt; const int32 Is = FMath::CeilToInt(Count);
		static const char* const Words[] = { "go", "one", "two", "three", "four", "five" }; if (Is != Was && Is >= 0 && Is < 5) { Word = Words[Is]; WordAt = Now; } else if (Count > 5 - Dt * 1.5f && Count <= 5) { Word = Words[5]; WordAt = Now; }
		if (Count <= 0) { Leg = ERallyLeg::Drive; Count = 0; Gone = 0; if (Score) Score->Standing(); }
	}
	Car->Hits.clear(); RunTime += Dt;
}

void FRallySim::Restart(bool bRoll)
{
	if (Sound) Sound->Say(nullptr); FScopeLock L(&Gate); if (!Car) return; if (Car->Around) Car->Around->Restore();
	Car->Reset(RStage::GridS); RoadS = RStage::GridS; LostFor = Elsewhere = 0; bLost = false; Car->SetAuto(Cfg.AutoGearbox || AutoDrive);
	// Let it sink onto its springs with the brakes on, so it stands on the road from the first picture.
	{ rally::Controls Hold; Hold.Brake = Hold.Handbrake = 1; for (int32 I = 0; I < 1200; I++) Car->Step(0.001f, Hold); Car->Hits.clear(); Car->Impact = 0; Car->Harm.Repair(); Car->Harm.Mode = Cfg.DamageLevel; }
	// Stages against the clock begin with a countdown. Films and the haptics strip do not.
	bDone = false; bShowDone = false; bStopped = bTold = false; Still = 0; Gone = 1e9f; Leg = ERallyLeg::Drive; if (Stage->Timed() && FilmTime < 0) { if (bRoll) { Leg = ERallyLeg::Roll; Count = 0; Car->SetAuto(true); } else { Car->Reset(LineS()); RoadS = LineS(); { rally::Controls Q; Q.Brake = Q.Handbrake = 1; for (int32 I = 0; I < 800; I++) Car->Step(0.001f, Q); Car->Hits.clear(); Car->Impact = 0; } CountIn(3.02f); } }
	if (Event) Event->Fit(Car->Harm);      // the damage the car brings along
	LapTime = RunTime = 0; Finished = false; Won = {}; AutoSteer = 0; Word.clear(); Score = Stage->Timed() ? std::make_unique<rally::Tsd>(*Stage) : nullptr;
}
void FRallySim::Plant(const std::shared_ptr<rally::Scatter>& What) { FScopeLock L(&Gate); if (Car) Car->Around = What; }
bool FRallySim::Felled(TArray<rally::Strike>& Hits, TArray<TPair<int32, rally::Snag>>& Moved, int32& Serial)
{
	FScopeLock L(&Gate); if (!Car || !Car->Around) return false; rally::Scatter& A = *Car->Around; for (const rally::Strike& S : A.Strikes) Hits.Add(S); A.Strikes.clear(); for (int I : A.Touched) Moved.Emplace(I, A.All[I]); Serial = A.Serial; return true;
}
void FRallySim::Aim(double Off, float Speed)
{
	FScopeLock L(&Gate); if (!Testing || !Car || !Car->Around) return; const rally::Scatter& A = *Car->Around; double Best = 1e18; int N = -1;
	// The nearest thing of the kind asked for that has room before it.
	for (int I = 0; I < (int)A.All.size(); I++) { const rally::Snag& P = A.All[I]; if (FMath::Square(P.X - Car->Px) + FMath::Square(P.Z - Car->Pz) > FMath::Min(Best, 4e4) || (int)P.Kind != (int)Off || (P.Kind == rally::PropKind::Young && P.Tough < 2000) || P.Top < .4f) continue; int M0; double S0, D0, O0; Stage->Locate(P.X, P.Z, M0, S0, D0, O0); double Cx, Cz; Stage->At(S0, 0, Cx, Cz); const double Far = FMath::Sqrt(FMath::Square(P.X - Cx) + FMath::Square(P.Z - Cz)); if (Far > (P.Hx > 0 ? 40 : 16)) continue;
		bool bFree2 = true; for (int J = 0; J < (int)A.All.size() && bFree2; J += 1) { const rally::Snag& Q = A.All[J]; if (J == I || FMath::Abs(Q.X - P.X) > 14 || FMath::Abs(Q.Z - P.Z) > 14) continue; const double Ux = (Cx - P.X) / Far, Uz = (Cz - P.Z) / Far, Al = (Q.X - P.X) * Ux + (Q.Z - P.Z) * Uz; if (Al > .5 && Al < 12 && FMath::Abs((Q.X - P.X) * Uz - (Q.Z - P.Z) * Ux) < 1.4 + Q.R) bFree2 = false; } if (!bFree2) continue; const double D = FMath::Square(P.X - Car->Px) + FMath::Square(P.Z - Car->Pz); if (D < Best) { Best = D; N = I; } }
	if (N < 0) return; const rally::Snag& P = A.All[N]; int M; double S, D, O; Stage->Locate(P.X, P.Z, M, S, D, O); double Rx, Rz; Stage->At(S, 0, Rx, Rz); rally::Vec3 To((float)(P.X - Rx), 0, (float)(P.Z - Rz)); To = rally::Normalize(To); rally::Contact C;
	Car->Reset(S); const double Away = 9 + std::max(P.Hx, P.Hz); Car->Px = P.X - To.X * Away; Car->Pz = P.Z - To.Z * Away; Car->Py = Stage->Height(Car->Px, Car->Pz, C) + Car->Spec.RideY + .05; Car->Q = rally::Quat::AxisAngle({ 0, 1, 0 }, (float)FMath::Atan2(-(double)To.X, -(double)To.Z)); Car->V = To * Speed; for (rally::Wheel& W : Car->Wh) W.W = Speed / Car->Spec.Radius; Leg = ERallyLeg::Drive; Gone = 1e9f;
	UE_LOG(LogRallySim, Display, TEXT("Aimed at %d: kind %d, top %.2f, radius %.2f, work %.0f, mass %.0f"), N, (int)P.Kind, P.Top, P.R, P.Tough, P.Mass);
}
void FRallySim::Stray() { FScopeLock L(&Gate); if (!Testing || !Car) return; const int32 N = (int32)Car->S; Car->Px += FMath::Cos((double)Stage->H[N]) * 14; Car->Pz += FMath::Sin((double)Stage->H[N]) * 14; Car->Py += 3; Car->Q = (Car->Q * rally::Quat::AxisAngle({ 0, 0, 1 }, 3.f)).Unit(); }
void FRallySim::Jump(double S) { FScopeLock L(&Gate); if (!Car) return; Car->Reset(S); RoadS = S; LostFor = Elsewhere = 0; bLost = false; AutoSteer = 0; Leg = ERallyLeg::Drive; Gone = 1e9f; if (Score) Score->Jump(S, LapTime); }

void FRallySim::Smash(float Speed) { FScopeLock L(&Gate); if (Car) Car->Harm.Take({ { Car->Spec.WheelX * .8f, 0, Car->Spec.WheelF - .8f }, rally::Vec3(-.35f, 0, .94f), Speed }, Car->Spec); }

void FRallySim::Shift(int32 Dir)
{
	FScopeLock L(&Gate); if (!Car) return;
	if (Car->AutoBox) { if (Dir < 0 && Car->Gear <= 1 && FMath::Abs(Car->SpeedMs) < 4) Car->RequestGear(-1); else if (Dir > 0 && Car->Gear < 1) Car->RequestGear(1); }
	else if (Dir > 0) Car->ShiftUp(); else Car->ShiftDown();
}

void FRallySim::SetKeys(const rally::KeyboardDriver::Keys& K) { FScopeLock L(&Gate); Held = K; }
void FRallySim::SetPad(const rally::PadSticks& P) { if (P.Steer != 0 || P.Throttle > .1f || P.Brake > .1f) bPad = true; FScopeLock L(&Gate); Sticks = P; }
void FRallySim::SetFocused(bool On) { if (Input) Input->SetFocused(On); if (!On && Mode == ERallyMode::Run && !AutoDrive) { Row = 0; Mode = ERallyMode::Pause; } }

rally::Controls FRallySim::ReadControls(float Dt)
{
	rally::InputState I = Input->Get(); Keyboard.Apply(I, Held, Car->SpeedMs, Input->HasWheel(), Dt); Pad.Apply(I, Sticks, Car->SpeedMs, Cfg.PadSteer, Dt); bPadDrives = Pad.Driving();
	rally::Controls C; C.Steer = I.Steer; C.Throttle = I.Throttle; C.Brake = I.Brake; C.Clutch = I.Clutch; C.Handbrake = I.Handbrake; return C;
}

void FRallySim::FillTelemetry(rally::TelemetryFrame& F, bool Paused) const
{
	const rally::Car& C = *Car; F.RunTime = (float)RunTime; F.LapTime = (float)LapTime; F.Paused = Paused; F.S = C.S; F.StartS = Stage->StartS; F.FinishS = Stage->FinishS;
	F.Px = C.Px; F.Py = C.Py; F.Pz = C.Pz; F.V = C.V; F.Right = C.Right; F.Fwd = C.Fwd; for (int32 I = 0; I < 4; I++) { F.Wheels[I].C = C.Wh[I].C; F.Wheels[I].Cv = C.Wh[I].Cv; F.Wheels[I].W = C.Wh[I].W; }
	F.StaticF = C.Spec.StaticF; F.StaticR = C.Spec.StaticR; F.Radius = C.Spec.Radius; F.Throttle = C.In.Throttle; F.SteerPos = C.SteerPos; F.Brake = C.In.Brake; F.Clutch = C.In.Clutch;
	F.Gear = C.Gear; F.GearCount = (int)C.Spec.Ratios.size(); F.GLat = C.GLat; F.GLon = C.GLon; F.EngW = C.EngW; F.MaxRpm = C.Spec.MaxRpm; F.IdleRpm = C.Spec.IdleRpm;
	rally::DashNotes::Next(Stage->Notes, Stage->FinishS, C.S, F.Note1, F.Note2); F.Tank = rally::DashNotes::Tank(Score != nullptr, Stage->CastAt(C.S), Score ? Score->Late : 0, Cfg.Miles);
}

void FRallySim::MakeSound(int32 SampleRate) { Sound = std::make_shared<rally::Audio>(SampleRate, Cfg.Station, Testing ? 0 : FMath::RandRange(0, 14)); }

void FRallySim::FeedSound()
{
	const std::shared_ptr<rally::Audio> Out = Sound; if (!Out) return; rally::AudioFrame F; const rally::Car& C = *Car;
	for (int32 I = 0; I < 4; I++) { const rally::Wheel& W = C.Wh[I]; F.Wheels[I].Ground = W.Ground; F.Wheels[I].Slip = W.Rho; F.Wheels[I].Load = W.Fz; F.Wheels[I].SuspSpeed = W.Cv; F.Wheels[I].Surface = (rally::AudioSurface)W.Ct.Type; }
	F.Rpm = C.Rpm(); F.Throttle = C.In.Throttle; F.Speed = C.V.Length(); F.Boost = C.Boost; F.Impact = C.Impact; F.Rustle = C.Rustle; F.Snap = C.Snap; F.Clank = C.Clank; Car->Snap = Car->Clank = 0; F.Engine = C.Spec.V6 ? rally::EngineNote::V6 : C.Spec.I4 ? rally::EngineNote::InlineFour : rally::EngineNote::FlatFour;
	Out->SetFrame(F); Out->SetMix(Cfg.Volume, Mode != ERallyMode::Run || Input->SetupIndex() >= 0, Cfg.Music, Cfg.MusicVolume);
}

void FRallySim::Run()
{
	const double T0 = FPlatformTime::Seconds(); double Done = 0; constexpr float Dt = 0.001f; double Hurry = 1; if (Testing) { FParse::Value(FCommandLine::Get(), TEXT("RallyHurry="), Hurry); Hurry = FMath::Clamp(Hurry, 1.0, 20.0); }      // tests only: a whole stage in less time
	while (!Quit)
	{
		FPlatformProcess::SleepNoStats(0.001f); const bool bFilm = FilmTime >= 0; const double Now = bFilm ? FilmTime.load() : (FPlatformTime::Seconds() - T0) * Hurry; if (!bFilm && Now - Done > 0.05 * Hurry) Done = Now - 0.05 * Hurry;
		if (NewNotes) { std::vector<rally::CallNote> N; double End = 0; std::string First; { FScopeLock L(&Gate); NewNotes = false; for (const rally::Note& Q : Stage->Notes) N.push_back({ Q.S, Q.End, Q.Dir, NoteText(Q.Text) }); End = Stage->FinishS; if (Stage->Timed()) First = "average " + std::to_string(Fast(Stage->CastAt(Stage->StartS + 1))); } Mate->Use(N, End); if (!First.empty()) Mate->Prepare({ { 0, First } }); bVoiceTold = false; }
    if (!bVoiceTold && !NewNotes && Mate->Ready()) { bVoiceTold = true; UE_LOG(LogTemp, Display, TEXT("Co-driver: %d calls ready, %d phrases by the Windows voice"), (int)Mate->Calls().size(), Mate->Spoken()); }
		while (Done < Now)
		{
			Done += Dt; const bool bRun = Mode == ERallyMode::Run && !bHold && Input->SetupIndex() < 0; FScopeLock L(&Gate); if (!Car) continue;
			const int Lever = Input->Lever(); const bool bMoved = Lever != LeverAt; LeverAt = Lever;
			if (bRun)
			{
				auto Paddle = [&](int32 D) { if (Car->AutoBox) { if (D < 0 && Car->Gear <= 1 && FMath::Abs(Car->SpeedMs) < 4) Car->RequestGear(-1); else if (D > 0 && Car->Gear < 1) Car->RequestGear(1); } else if (D > 0) Car->ShiftUp(); else Car->ShiftDown(); };
				for (int N = Input->TakeUp(); N > 0; N--) Paddle(1); for (int N = Input->TakeDown(); N > 0; N--) Paddle(-1);
				// The shifter stands in some gear while a controller drives: it only counts again once it is moved, or the pedals are used.
				const bool bParked = !bMoved && (bPadDrives || (bPad && Input->Get().Throttle < .1f));
				if (Lever != rally::InputSystem::NoLever && Leg != ERallyLeg::Roll && !bParked) Car->Lever(Lever);
				if (Leg != ERallyLeg::Drive) { Hold(ReadControls(Dt), Now); FfbRaw = Car->FfbRaw; FfbImpact = 0; SteerNow = Car->SteerPos; if (Done >= Now && TelOn && Tele->Due(Now)) { rally::TelemetryFrame F; FillTelemetry(F, false); Tele->Fill(F); Tele->Send(); } continue; }
				rally::Controls C = AutoDrive ? rally::AutoDriver::Drive(*Car, Map == RStage::Lab ? 0.45f : rally::Tsd::Skill(Cfg.Level), AutoSteer, Dt, Score ? Score->Cap(Car->S) * FilmPace : 1e9) : ReadControls(Dt);
				if (bStopped) { C.Throttle = 0; C.Brake = 1; }
				Car->Step(Dt, C); Car->Hits.clear(); RunTime += Dt; Gone += Dt;
				if (AutoDrive)
				{
					Stuck = FilmPace > 0 && !(Finished && (Score || bFree)) && (Car->V.Length() < 1 || Car->Up.Y < 0.3f || FMath::Abs(Car->D) > Stage->HW[(int)Car->S] + 4) ? Stuck + Dt : 0;      // a car told to wait is not stuck
					if (Stuck > 3) { Stuck = 0; AutoSteer = 0; if (Finished) { Car->Reset(RStage::GridS); Car->Harm.Repair(); Score = Stage->Timed() ? std::make_unique<rally::Tsd>(*Stage) : nullptr; LapTime = 0; Finished = false; } else Car->Reset(Car->S + 3); }
				}
				{
					// Where the car was last on the road, to put it back there. After a fall the nearest road may be another one, so that only counts after a while. And whether it needs help.
					const double Out = FMath::Abs(Car->D) - Stage->HW[FMath::Clamp((int32)Car->S, 0, Stage->N - 1)]; const bool bOver = Car->Up.Y < .45f; const float V = Car->V.Length();
					if (Out < .3 && !bOver) { if (FMath::Abs(Car->S - RoadS) < 12) { RoadS = Car->S; Elsewhere = 0; } else if ((Elsewhere += Dt) > 3) { RoadS = Car->S; Elsewhere = 0; } } else Elsewhere = 0;
					const bool bNeedy = bOver && V < 4 || Out > 1 && V < 2.5f || Out > 12 || V < .7f && C.Throttle > .3f && Car->Gear != 0; LostFor = bNeedy ? LostFor + Dt : 0; bLost = LostFor > 1.5f && !AutoDrive;
				}
				if (!Finished && (Gone < 1e8f || Car->S > Stage->StartS)) LapTime += Dt;
				rally::Tsd::Pass P; if (Score && !Finished) { Score->Auto |= AutoDrive; if (Score->Step(Car->S, LapTime, P)) { Word = rally::CoDriver::Verdict(P.Late); WordAt = Now; } }
				if (!Finished && Car->S >= Stage->FinishS) { Finished = true; if (Score) { Won = rally::Reward(*Score, Stage->Pace, Stage->Wet, bPayAll); bUnpaid = true; } }
				if (Finished && (Score || bFree) && !bStopped) { if (!bTold && Car->S > Stage->FinishS + 30) { bTold = true; Word = "stop at the red board"; WordAt = Now; } const bool bWas = Still > .1f; Still = Car->V.Length() < .4f ? Still + Dt : 0; if (Still > .1f && !bWas && Won.Medal > 0) { Word = "well done"; WordAt = Now; } if (Still > 1.3f) { bStopped = true; bShowDone = FilmTime < 0; } }
			}
			FfbRaw = Car->FfbRaw; FfbImpact = Car->Impact; SteerNow = Car->SteerPos;
			if (Done >= Now && TelOn && Tele->Due(Now)) { rally::TelemetryFrame F; FillTelemetry(F, !bRun); Tele->Fill(F); Tele->Send(); }
		}
		FScopeLock L(&Gate); if (!Car) continue; const bool bRun = Mode == ERallyMode::Run && !bHold && Input->SetupIndex() < 0;
		if (const std::shared_ptr<rally::Audio> Out = Sound)
		{
			if (!Word.empty() && !Out->Talking()) { if (Cfg.CoDriver && bRun && Now - WordAt < 5) if (rally::SpeechClip Clip = Mate->Clip(Word)) Out->Say(Clip); Word.clear(); }
			if (bRun && !Finished && !NewNotes && Leg == ERallyLeg::Drive) if (const rally::CoDriver::Call* Call = Mate->Step(Car->S, Car->SpeedMs, Out->Talking())) if (Cfg.CoDriver) Out->Say(Mate->Clip(Call->Text));
			FeedSound();
		}
		FilmDone = Done;
	}
}

FRallyView FRallySim::View()
{
	FRallyView V; FScopeLock L(&Gate); if (!Car) return V; const rally::Car& C = *Car;
	V.Pos = ToUE(C.Px, C.Py, C.Pz); V.Fwd = ToUE(C.Fwd) / 100; V.Up = ToUE(C.Up) / 100; V.Vel = ToUE(C.V); V.Px = C.Px; V.Py = C.Py; V.Pz = C.Pz; V.S = C.S; V.D = C.D; V.Speed = C.SpeedMs; V.Rpm = C.Rpm(); V.MaxRpm = C.Spec.MaxRpm; V.Steer = C.SteerPos;
	V.Throttle = C.In.Throttle; V.Brake = C.In.Brake; V.Impact = C.Impact; V.GLat = C.GLat; V.GLon = C.GLon; V.Boost = C.Boost; V.Gear = C.Gear; V.Kind = Cfg.Car; V.Style = Cfg.Style; V.Livery = Shown(0); V.Rims = Shown(1); V.Lamps = Shown(2); V.HubY = C.Spec.HubY0; V.Radius = C.Spec.Radius;
	for (int32 I = 0; I < 4; I++) { const rally::Wheel& W = C.Wh[I]; FRallyView::FWheel& Q = V.Wheels[I]; Q.Spin = W.Spin; Q.Steer = W.Steer; Q.C = W.C; Q.X = W.X; Q.Z = W.Z; Q.W = W.W; Q.Rho = W.Rho; Q.Ground = W.Ground; Q.On = W.Ct.Type; }
	if (TestSteer != 0) { V.Steer = TestSteer; V.Wheels[0].Steer = V.Wheels[1].Steer = TestSteer * .5f; }
	V.Harm = C.Harm; V.LapTime = (float)LapTime; V.Finished = Finished; if (Score) { V.Timed = true; V.Late = Score->Late; V.Points = Score->Points(); V.Won = Won; if (Finished) V.Passes = Score->Passed; } V.Leg = Leg; V.Count = Count; V.Gone = Gone; V.Stopped = bStopped; V.ToStop = Stage->StopS() - C.S; return V;
}

// ---- menu

void FRallySim::Rebuild()
{
	{ FScopeLock L(&Gate); if (!Stage) return; Score.reset(); const std::shared_ptr<rally::Scatter> Was = Car ? Car->Around : nullptr; Car = std::make_unique<rally::Car>(*Stage, Cfg.Car, (rally::Axles)(int)Cfg.Drive, Setup()); Car->Around = Was; } Restart(true);
}

TArray<FRallySim::FRow> FRallySim::Rows() const
{
	auto Str = [](const std::string& S) { return FString(UTF8_TO_TCHAR(S.c_str())); };
	if (bControls)
	{
		TArray<FRow> R; { FRow Q; Q.Name = TEXT("Section"); Q.Options = { TEXT("Driving"), TEXT("Shortcuts"), TEXT("Sound and view"), TEXT("Options"), TEXT("Controller"), TEXT("VR") }; Q.Now = Tab; Q.Value = Q.Options[Tab]; R.Add(MoveTemp(Q)); }
		if (Tab == 5)
		{
			auto Flip = [&R](const TCHAR* Name, bool bOn) { R.Add({ Name, bOn ? TEXT("On") : TEXT("Off") }); R.Last().Do = DoSwitch; R.Last().Now = bOn; }; Flip(TEXT("VR headset"), Cfg.Vr); Flip(TEXT("Steady horizon"), Cfg.VrLevel); static const TCHAR* const Looks[] = { TEXT("Fast"), TEXT("Balanced"), TEXT("Full") };
			const int32 Q = FMath::Clamp((int32)Cfg.VrQuality, 0, 2); R.Add({ TEXT("VR graphics"), Looks[Q] }); R.Last().Fill = Q / 2.f; R.Add({ TEXT("VR sharpness"), FString::Printf(TEXT("%.0f%%"), Cfg.VrSharp * 100) }); R.Last().Fill = FMath::Clamp((float)Cfg.VrSharp - .5f, 0.f, 1.f);
		}
		const TArray<FAction>& All = Actions();
		for (int32 I = 0; I < All.Num(); I++) if (All[I].Tab == Tab) { FRow Q; Q.Name = All[I].Name; Q.Act = I; Q.Value = All[I].Key.IsValid() ? KeyName(All[I].Id) : FString(); if (All[I].Wheel && Input) { Q.Wheel = Str(Input->Describe(All[I].Wheel)); if (Q.Wheel.IsEmpty()) Q.Wheel = TEXT("-"); else if (!FCStringAnsi::Strcmp(All[I].Wheel, "g1")) Q.Wheel = TEXT("Set"); } R.Add(MoveTemp(Q)); }
		if (Tab == 0) { R.Add({ TEXT("Set up wheel and pedals step by step"), TEXT("") }); R.Last().Do = DoSetup; }
		if (Tab == 3)
		{
			auto Pc = [](float V) { return FString::Printf(TEXT("%.0f%%"), V * 100); };
			auto Bar = [&R](const TCHAR* Name, const FString& Value, float Fill) { R.Add({ Name, Value }); R.Last().Fill = FMath::Clamp(Fill, 0.f, 1.f); };
			const bool bForce = Input && Input->ForceOn(); R.Add({ TEXT("Force feedback"), bForce ? TEXT("On") : TEXT("Off") }); R.Last().Do = DoSwitch; R.Last().Now = bForce;
			Bar(TEXT("Force feedback strength"), Pc(Cfg.FfbGain) + (bForce ? TEXT("") : TEXT(", off")), Cfg.FfbGain / 1.5f); Bar(TEXT("Wheel rotation"), FString::Printf(TEXT("%d\u00b0"), (int32)Cfg.WheelDegrees), (Cfg.WheelDegrees - 180) / 1260.f);
			Bar(TEXT("Field of view"), FString::Printf(TEXT("%.0f\u00b0"), (float)Cfg.FovDegrees), (Cfg.FovDegrees - 20) / 70); Bar(TEXT("Game volume"), Pc(Cfg.Volume), Cfg.Volume); Bar(TEXT("Music volume"), Pc(Cfg.MusicVolume), Cfg.MusicVolume);
			{ FRow Q; Q.Name = TEXT("Speed and distance"); Q.Options = { TEXT("Kilometres"), TEXT("Miles") }; Q.Now = Cfg.Miles ? 1 : 0; Q.Value = Q.Options[Q.Now]; R.Add(MoveTemp(Q)); }
		}
		if (Tab == 4)
		{
			auto Bar = [&R](const TCHAR* Name, float V, float Fill) { R.Add({ Name, V > .005f ? FString::Printf(TEXT("%.0f%%"), V * 100) : FString(TEXT("Off")) }); R.Last().Fill = FMath::Clamp(Fill, 0.f, 1.f); };
			Bar(TEXT("Steering at speed"), Cfg.PadSteer, Cfg.PadSteer - .5f); Bar(TEXT("Vibration"), Cfg.PadRumble, Cfg.PadRumble);
		}
		R.Add({ Tab >= 3 ? TEXT("Reset options to defaults") : TEXT("Reset controls to defaults"), TEXT("") }); R.Last().Do = DoReset;
		R.Add({ TEXT("Back"), TEXT("") }); return R;
	}
	if (bTune && bGarage && Mode == ERallyMode::Menu)
	{
		static const TCHAR* const Names[rally::Tune::Count] = { TEXT("Ride height"), TEXT("Front springs"), TEXT("Rear springs"), TEXT("Dampers"), TEXT("Front anti-roll bar"), TEXT("Rear anti-roll bar"), TEXT("Front camber"), TEXT("Rear camber"), TEXT("Front toe"), TEXT("Rear toe"), TEXT("Brake balance"), TEXT("Gearing"), TEXT("Tyres"), TEXT("Tyre pressure") };
		TArray<FRow> R; const rally::Tune T = Setup(); const rally::CarSpec& C = rally::CarSpec::All()[Cfg.Car];
		for (int32 I = 0; I < rally::Tune::Count; I++) { FRow Q; Q.Name = Names[I]; Q.Now = T.V[I] - rally::Tune::Least(I); for (int32 V = rally::Tune::Least(I); V <= rally::Tune::Most(I); V++) Q.Options.Add(TuneValue(C, I, V)); Q.Value = Q.Options[Q.Now]; R.Add(MoveTemp(Q)); }
		R.Add({ TEXT("Back to standard"), TEXT("") }); R.Last().Do = DoPlain; R.Add({ TEXT("Done"), TEXT("") }); R.Last().Do = DoBack; return R;
	}
	if (bShop && bGarage && Mode == ERallyMode::Menu)
	{
		TArray<FRow> R; static const TCHAR* const Names[] = { TEXT("Paint"), TEXT("Wheels"), TEXT("Headlights") };
		for (int32 I = 0; I < Shelves; I++) { FRow Q; Q.Name = Names[I]; Q.Now = Shown(I); for (int32 J = 0; J < ShelfSize(I); J++) Q.Options.Add(ItemName(I, J)); Q.Value = Q.Options[Q.Now]; R.Add(MoveTemp(Q)); }
		R.Add({ TEXT("Back to the garage"), TEXT("") }); return R;
	}
	if (bDone && Mode == ERallyMode::Pause)
	{
		TArray<FRow> R; auto Add = [&R](const TCHAR* Name, int32 Do) { R.Add({ Name, TEXT("") }); R.Last().Do = Do; }; if (bFree) { Add(TEXT("New road"), DoFree); Add(TEXT("Drive this one again"), DoAgain); Add(TEXT("Main menu"), DoMenu); return R; } if (Event && Event->Counts()) { Add(TEXT("On to the standings"), DoOnward); return R; } if (Event && Event->IsAgain()) { Add(TEXT("Back to the results"), DoOnward); Add(TEXT("Try again"), DoAgain); Add(TEXT("Main menu"), DoMenu); return R; }
		Add(TEXT("Next stage"), DoStart); Add(TEXT("Drive this one again"), DoAgain); Add(TEXT("Choose a stage"), DoStages); Add(TEXT("Main menu"), DoMenu); return R;
	}
	if (Mode == ERallyMode::Pause && bFree) { TArray<FRow> R; for (const TCHAR* N : { TEXT("Carry on"), TEXT("Put car back on the road"), TEXT("Restart this road"), TEXT("Controls and options"), TEXT("Main menu"), TEXT("Quit game"), TEXT("New road") }) R.Add({ N, TEXT("") }); return R; }
	if (Mode == ERallyMode::Pause) return { { TEXT("Carry on"), TEXT("") }, { TEXT("Put car back on the road"), TEXT("") }, { TEXT("Restart stage"), TEXT("") }, { TEXT("Controls and options"), TEXT("") }, { TEXT("Main menu"), TEXT("") }, { TEXT("Quit game"), TEXT("") } };
	if (bGarage)
	{
		TArray<FRow> R; auto Add = [&R](const TCHAR* Name, int32 Now, TArray<FString> Options) { FRow Q; Q.Name = Name; Q.Value = Options[Now]; Q.Options = MoveTemp(Options); Q.Now = Now; R.Add(MoveTemp(Q)); };
		TArray<FString> L; int32 At = 0; for (int32 I = 0; I < 5; I++) { L.Add(Str(rally::CarSpec::All()[TypeOrder[I]].Name)); if (TypeOrder[I] == Cfg.Car) At = I; } Add(TEXT("Vehicle"), At, L);
		L.Reset(); for (const TCHAR* N : StyleNames[Cfg.Car]) L.Add(N); Add(TEXT("Body style"), Cfg.Style, L);
		L.Reset(); const TArray<int32> Mine = OwnedPaints(); for (int32 P : Mine) L.Add(Liveries[P].Name); Add(TEXT("Livery"), FMath::Max(0, Mine.IndexOfByKey((int32)Cfg.Livery)), L);
		Add(TEXT("Gearbox"), Cfg.AutoGearbox ? 0 : 1, { TEXT("Automatic"), TEXT("Manual") }); Add(TEXT("Drivetrain"), Cfg.Drive, { TEXT("All wheels"), TEXT("Front wheels"), TEXT("Rear wheels") });
		R.Add({ TEXT("Style shop"), TEXT("") }); R.Last().Do = DoShop; R.Add({ TEXT("Tuning"), TEXT("") }); R.Last().Do = DoTune; R.Add({ TEXT("Done"), TEXT("") }); return R;
	}
	const TCHAR* const Sky = Cfg.Weather == 0 ? TEXT("Dry") : NextId() == 2 ? TEXT("Snowfall") : TEXT("Rain");
	if (bStages)
	{
		TArray<FRow> R; auto Add = [&R](const TCHAR* Name, int32 Now, TArray<FString> Options) { FRow Q; Q.Name = Name; Q.Value = Options[Now]; Q.Options = MoveTemp(Options); Q.Now = Now; R.Add(MoveTemp(Q)); };
		TArray<FString> L; int32 At = 0; for (int32 I = 0; I < RStage::Maps; I++) { L.Add(Str(RStage::MapName(MapOrder[I]))); if (MapOrder[I] == NextId()) At = I; } Add(TEXT("Stage"), At, L);
		Add(TEXT("Weather"), Cfg.Weather, { TEXT("Dry"), NextId() == 2 ? TEXT("Snowfall") : TEXT("Rain") }); Add(TEXT("Time of day"), Cfg.Hour, { Hours[0], Hours[1], Hours[2] });
		L.Reset(); for (const rally::Pace& P : rally::Tsd::Paces) L.Add(Str(P.Name)); Add(TEXT("Average speed"), Cfg.Level, L);
		auto Push = [&R](const TCHAR* Name, int32 Do) { R.Add({ Name, TEXT("") }); R.Last().Do = Do; }; Push(TEXT("Start stage"), DoStart); Push(TEXT("New road"), DoNewRoad); Push(TEXT("Back"), DoBack); return R;
	}
	TArray<FRow> R; auto Add = [&R](const TCHAR* Name, const FString& Value, int32 Do) { R.Add({ Name, Value }); R.Last().Do = Do; };
	Add(TEXT("Start stage"), TEXT(""), DoStart);
	Add(TEXT("Change stage"), FString(Sky) + TEXT(", ") + FString(Hours[Cfg.Hour]).ToLower(), DoStages); Add(Event && !Event->MenuValue().IsEmpty() ? TEXT("Carry on") : TEXT("Choose a weekend"), Event && !Event->MenuValue().IsEmpty() ? Event->MenuValue() : FString(TEXT("3 to 5 stages")), DoEvent);
	Add(TEXT("Free drive"), TEXT("Random road, no clock"), DoFree);
	Add(TEXT("Garage"), Str(rally::CarSpec::All()[Cfg.Car].Name) + TEXT(", ") + StyleNames[Cfg.Car][Cfg.Style], DoGarage);
	Add(TEXT("Results"), TEXT("Best and latest"), DoResults); Add(TEXT("Co-driver"), Cfg.CoDriver ? TEXT("On") : TEXT("Off"), DoCoDriver);
	Add(TEXT("Radio"), Cfg.Music ? Str(rally::Radio::StationName(Cfg.Station)) : FString(TEXT("Off")), DoRadio);
	Add(TEXT("Damage"), Cfg.DamageLevel == 0 ? TEXT("Off") : Cfg.DamageLevel == 1 ? TEXT("Looks only") : TEXT("Realistic"), DoDamage);
	Add(TEXT("How to play"), TEXT(""), DoHowTo); Add(TEXT("Watch intro"), TEXT(""), DoIntro); Add(TEXT("Controls and options"), TEXT(""), DoControls); Add(TEXT("Quit game"), TEXT(""), DoQuit); return R;
}
int32 FRallySim::RowOf(int32 Do) const { return FMath::Max(0, Rows().IndexOfByPredicate([Do](const FRow& Q) { return Q.Do == Do; })); }

FRallySim::FBrief FRallySim::Brief() const
{
	FBrief B; if (!Stage) return B; const RStage& St = *Stage; const bool bSnow = Map == 2; auto Plural = [](int32 N, const TCHAR* One, const TCHAR* Many) { return FString::Printf(TEXT("%d %s"), N, N == 1 ? One : Many); };
	static const TCHAR* const Ground[RStage::Maps] = { TEXT("Gravel"), TEXT("Tarmac"), TEXT("Snow"), TEXT("Mixed"), TEXT("Tarmac"), TEXT("Gravel, sand"), TEXT("Tarmac, gravel") };
	B.Facts.Add({ TEXT("Surface"), Ground[Map] }); B.Facts.Add({ TEXT("Length"), Long(St.FinishS - St.StartS) });
	if (!St.Timed()) { B.Lines.Add(TEXT("A straight practice strip without a clock. It has one kind of bump after the other, so you can set up your wheel and your shakers.")); return B; }
	const int32 Secs = FMath::RoundToInt(rally::Tsd(St).Ideal(St.FinishS)); B.Facts.Add({ TEXT("Time"), FString::Printf(TEXT("%d:%02d"), Secs / 60, Secs % 60) });
	int32 Lo = 999, Hi = 0, Slow = 0, Bends = 0, Least = 6, Jumps = 0; for (const rally::Cast& C : St.Casts) { Lo = FMath::Min(Lo, C.Kmh); Hi = FMath::Max(Hi, C.Kmh); } for (const rally::Note& N : St.Notes) if (N.Dir != 0) { Bends++; Slow += N.Severity <= 4; Least = FMath::Min(Least, N.Severity); }
	bool bHas[16] = {}; for (const rally::Feat& F : St.Feats) { bHas[(int32)F.Kind] = true; if (F.Kind == rally::FK::Jump) Jumps++; }
	B.Facts.Add({ TEXT("Average"), FString::Printf(TEXT("%d-%d %s"), Fast(Lo), Fast(Hi), FastUnit()) }); B.Facts.Add({ TEXT("Bends"), FString::FromInt(Bends) }); B.Facts.Add({ TEXT("Jumps"), FString::FromInt(Jumps) });
	static const TCHAR* const Feel[RStage::Maps] = { TEXT("Forest road on loose gravel. The car slides early, so slow down before the bend and not in it."), TEXT("Mountain road on tarmac. Plenty of grip, so you can brake late and carry speed."), TEXT("Forest road on packed snow. Brake early, steer gently and let the car slide."), TEXT("Gravel, tarmac and snow on one stage, with a long stretch where each blends into the next. The grip keeps changing."), TEXT(""), TEXT("Wide open desert on gravel, with long straights and sand blown across the road."), TEXT("A climb to the snow line. Tarmac first, then gravel higher up.") };
	B.Lines.Add(Feel[Map]); const TCHAR* const Scale = TEXT(" (1 is the slowest, 6 the fastest)");
	if (Bends) B.Lines.Add(Slow >= 12 ? FString::Printf(TEXT("Twisty: %d slow bends, the tightest a %d%s."), Slow, Least, Scale) : Slow >= 4 ? FString::Printf(TEXT("A flowing road with %s, the tightest a %d%s."), *Plural(Slow, TEXT("slow bend"), TEXT("slow bends")), Least, Scale) : FString::Printf(TEXT("Fast and open: %s, the tightest a %d%s."), *Plural(Bends, TEXT("bend"), TEXT("bends")), Least, Scale));
	TArray<FString> W; auto Has = [&](rally::FK K, const TCHAR* T) { if (bHas[(int32)K]) W.Add(T); }; Has(rally::FK::Jump, TEXT("jumps")); Has(rally::FK::Ice, TEXT("ice patches")); Has(rally::FK::Sand, TEXT("blown sand")); Has(rally::FK::LooseGravel, TEXT("loose gravel")); Has(rally::FK::Potholes, TEXT("potholes")); Has(rally::FK::Washboard, TEXT("washboard")); Has(rally::FK::Stones, TEXT("stones")); Has(rally::FK::Cobbles, TEXT("cobbles"));
	if (W.Num()) { FString T = W[0]; for (int32 I = 1; I < W.Num(); I++) T += (I == W.Num() - 1 ? TEXT(" and ") : TEXT(", ")) + W[I]; B.Lines.Add(TEXT("Watch for ") + T + TEXT(".")); }
	B.Lines.Add(Cfg.Weather == 0 ? (bSnow ? TEXT("Clear weather: you see the bends from far away.") : TEXT("Dry road: as much grip as this surface gives.")) : bSnow ? TEXT("Falling snow: you see less, the grip stays the same.") : Map == 3 ? TEXT("Rain: tarmac and gravel get slippery, and it snows on the snowy part. The average speeds are lower to match.") : TEXT("Rain: less grip and longer braking. The average speeds are lower to match."));
	B.Lines.Add(Cfg.Hour == 0 ? TEXT("Daylight.") : Cfg.Hour == 1 ? TEXT("Dusk: low light and long shadows, with the headlights on.") : TEXT("Night: you only see what your headlights reach, so listen to your co-driver.")); return B;
}

/// The start menu is not a plain list: the single stage and the rally weekend stand side by side, and so do the last four buttons. X, Y: one step that way.
bool FRallySim::Walk(int32 X, int32 Y)
{
	if (Mode != ERallyMode::Menu || bGarage || bControls || bStages) return false; const TArray<FRow> R = Rows(); if (!R.IsValidIndex(Row)) return false;
	struct FStep { int32 From, Up, Down, Side; };
	static const FStep Steps[] = { { DoStart, DoControls, DoStages, DoEvent }, { DoStages, DoStart, DoFree, DoEvent }, { DoEvent, DoQuit, DoFree, DoStart }, { DoFree, DoStages, DoGarage, DoNone }, { DoGarage, DoFree, DoResults, DoNone }, { DoResults, DoGarage, DoCoDriver, DoNone }, { DoCoDriver, DoResults, DoRadio, DoNone }, { DoRadio, DoCoDriver, DoDamage, DoNone }, { DoDamage, DoRadio, DoHowTo, DoNone },
		{ DoHowTo, DoDamage, DoControls, DoIntro }, { DoIntro, DoDamage, DoQuit, DoHowTo }, { DoControls, DoHowTo, DoStart, DoQuit }, { DoQuit, DoIntro, DoEvent, DoControls } };
	for (const FStep& S : Steps) if (S.From == R[Row].Do) { const int32 To = Y < 0 ? S.Up : Y > 0 ? S.Down : X ? S.Side : DoNone; if (To == DoNone) return false; Row = RowOf(To); return true; } return false;
}

void FRallySim::Press()
{
	if (bControls)
	{
		const TArray<FRow> R = Rows(); if (!R.IsValidIndex(Row)) return; if (Row == R.Num() - 1) { OpenControls(false); return; } if (R[Row].Act >= 0) { Begin(R[Row].Act); return; }
		if (R[Row].Do == DoSetup) { Note.Reset(); Input->StartSetup(); return; }
		if (R[Row].Do == DoReset) { if (SureReset++ == 0) { Note = Tab == 5 ? TEXT("Press Enter again to reset: VR off, fast graphics, 100% sharpness.") : Tab == 4 ? TEXT("Press Enter again to reset: steering 100%, vibration 60%.") : Tab == 3 ? TEXT("Press Enter again to reset: strength 30%, rotation 540, view 48, volumes 50%.") : TEXT("Press Enter again to reset. Your wheel, pedals and gears stay set up."); return; } ResetDefaults(); return; }
		Turn(1); return;
	}
	auto Go = [this] { if (LoadAt > 0) { LoadAt = 0; Load(NextMap, NextSeed); } bStages = false; Mode = ERallyMode::Run; Row = 0; if (Input->HasWheel() && !Input->ForceOn()) Say(FString::Printf(TEXT("Force feedback is off. %s turns it on"), *KeyName("ffb"))); };
	if (bDone && Mode == ERallyMode::Pause)
	{
		const TArray<FRow> R = Rows(); const int32 Do = R.IsValidIndex(Row) ? R[Row].Do : DoMenu; Row = 0;
		if (Do == DoFree) { Roam(); Go(); } else if (Do == DoOnward) Event->Onward(); else if (Do == DoAgain) { Restart(); Mode = ERallyMode::Run; } else if (Do == DoStart) { Load(Map); Go(); } else { Mode = ERallyMode::Menu; Home(); if (Do == DoStages) bStages = true; } return;
	}
	if (Mode == ERallyMode::Pause)
	{
		switch (Row) { case 0: Mode = ERallyMode::Run; break; case 1: Act("reset"); break; case 2: Restart(); Mode = ERallyMode::Run; break; case 3: OpenControls(true); return; case 4: Mode = ERallyMode::Menu; Home(); break; case 5: bQuit = true; break; case 6: Roam(); Go(); break; default: break; }
		Row = 0; return;
	}
	if (bTune) { if (Row == rally::Tune::Count) { SetTune({}); Note = TEXT("Everything is back to standard."); } else if (Row > rally::Tune::Count) OpenTune(false); return; }
	if (bShop) { if (Row >= Shelves) OpenShop(false); else Buy(Row); return; }
	if (bGarage) { if (Row == 5) OpenShop(true); else if (Row == 6) OpenTune(true); else if (Row > 6) { bGarage = false; Row = RowOf(DoGarage); } else Turn(1); return; }
	const TArray<FRow> R = Rows(); if (!R.IsValidIndex(Row)) return;
	switch (R[Row].Do)
	{
	case DoStart: Go(); break;
	case DoFree: Roam(); Go(); break;
	case DoGarage: bGarage = true; Row = 0; break;
	case DoStages: bStages = true; Row = 0; break;
	case DoEvent: if (Event) Event->OpenWeekend(); break;
	case DoResults: if (Event) Event->OpenResults(); break;
	case DoNewRoad: if (NextId() != RStage::Lab) { NextMap = NextId(); NextSeed = 0; LoadAt = FPlatformTime::Seconds(); } break;
	case DoBack: bStages = false; Row = RowOf(DoStages); break;
	case DoControls: OpenControls(true); break;
	case DoHowTo: bHowTo = true; break;
	case DoIntro: bIntro = true; break;
	case DoQuit: bQuit = true; break;
	default: Turn(1);
	}
}

void FRallySim::Pick(int32 InRow, int32 Option)
{
	if (bControls)
	{
		const TArray<FRow> R = Rows(); if (!R.IsValidIndex(InRow)) return; Row = InRow; SureReset = 0;
		if (InRow == 0) { if (R[0].Options.IsValidIndex(Option)) { Tab = Option; Note.Reset(); } } else if (R[InRow].Act >= 0) { Col = FMath::Clamp(Option, 0, 1); Begin(R[InRow].Act); } else Adjust(InRow, Option ? 1 : -1);
		return;
	}
	const double Soon = FPlatformTime::Seconds() + .45;
	if (Mode == ERallyMode::Menu && bStages)
	{
		const TArray<FRow> Q = Rows(); if (!Q.IsValidIndex(InRow) || !Q[InRow].Options.IsValidIndex(Option)) return; Row = InRow; if (Q[InRow].Now == Option) return;
		switch (InRow)
		{
		case 0: NextMap = MapOrder[Option]; NextSeed = 0; LoadAt = Soon; break;
		case 1: Cfg.Weather = Option; if (LoadAt <= 0) { NextMap = Map; NextSeed = Stage ? Stage->Seed : 0; } LoadAt = Soon; break;      // the same road, with the grip and the average speeds of the new weather
		case 2: Cfg.Hour = Option; break;
		case 3: Cfg.Level = Option; if (LoadAt <= 0) NextMap = Map; NextSeed = 0; LoadAt = Soon; break;
		default: return;
		}
		if (!Testing) Cfg.Save(); return;
	}
	if (Mode == ERallyMode::Menu && !bGarage) { const TArray<FRow> Q = Rows(); if (Q.IsValidIndex(InRow) && Q[InRow].Do >= DoCoDriver && Q[InRow].Do <= DoDamage) { Row = InRow; Turn(Option ? 1 : -1); } return; }
	if (Mode != ERallyMode::Menu || !bGarage) return; const TArray<FRow> R = Rows(); if (!R.IsValidIndex(InRow) || !R[InRow].Options.IsValidIndex(Option)) return; Row = InRow; if (bTune) { if (R[InRow].Now != Option) { rally::Tune T = Setup(); T.V[InRow] = Option + rally::Tune::Least(InRow); SetTune(T); } return; } if (bShop) { if (R[InRow].Now == Option) Buy(InRow); else Browse(InRow, Option); return; } if (R[InRow].Now == Option) return;
	switch (InRow)
	{
	case 0: Cfg.Car = TypeOrder[Option]; Rebuild(); break;
	case 1: Cfg.Style = Option; break;
	case 2: Cfg.Livery = OwnedPaints()[Option]; break;
	case 3: Cfg.AutoGearbox = Option == 0; { FScopeLock L(&Gate); if (Car) Car->SetAuto(Cfg.AutoGearbox || AutoDrive); } break;
	case 4: Cfg.Drive = Option; Rebuild(); break;
	default: return;
	}
	if (!Testing) Cfg.Save();
}

// ---- the style shop

int32 FRallySim::ShelfSize(int32 Shelf) { return Shelf == 0 ? Paints : Shelf == 1 ? RimCount : LampCount; }
const TCHAR* FRallySim::ItemName(int32 Shelf, int32 I) { return Shelf == 0 ? Liveries[I].Name : Shelf == 1 ? Rims[I].Name : Lamps[I].Name; }
int32 FRallySim::Price(int32 Shelf, int32 I) { return Shelf == 0 ? Liveries[I].Price : Shelf == 1 ? Rims[I].Price : Lamps[I].Price; }
bool FRallySim::Owns(int32 Shelf, int32 I) const { return Price(Shelf, I) == 0 || ((Shelf == 0 ? Cfg.OwnPaints : Shelf == 1 ? Cfg.OwnWheels : Cfg.OwnLamps) >> I & 1); }
int32 FRallySim::Worn(int32 Shelf) const { return Shelf == 0 ? Cfg.Livery : Shelf == 1 ? Cfg.Wheels : Cfg.Lamps; }
TArray<int32> FRallySim::OwnedPaints() const { TArray<int32> L; for (int32 I = 0; I < Paints; I++) if (Owns(0, I)) L.Add(I); return L; }
bool FRallySim::Cheapest(int32& Shelf, int32& I) const
{
	int32 Best = MAX_int32; for (int32 S = 0; S < Shelves; S++) for (int32 J = 0; J < ShelfSize(S); J++) if (!Owns(S, J) && Price(S, J) < Best) { Best = Price(S, J); Shelf = S; I = J; } return Best < MAX_int32;
}
void FRallySim::OpenTune(bool bOpen) { bTune = bOpen; Note.Reset(); Row = bOpen ? 0 : 6; }
void FRallySim::SetTune(const rally::Tune& T) { Note.Reset(); for (int32 I = 0; I < 2; I++) Cfg.Tuned[Cfg.Car][I] = T.Pack(I); Rebuild(); Save(); }
FString FRallySim::TuneValue(const rally::CarSpec& C, int32 I, int32 V)
{
	using T = rally::Tune; const TCHAR* const Std = TEXT("Standard");
	switch (I)
	{
	case T::Height: return V ? FString::Printf(TEXT("%+d cm"), V) : Std;
	case T::SpringF: case T::SpringR: case T::Damp: return V ? FString::Printf(TEXT("%d%% %s"), FMath::Abs(V) * 8, V > 0 ? TEXT("stiffer") : TEXT("softer")) : Std;
	case T::BarF: case T::BarR: return V ? FString::Printf(TEXT("%d%% %s"), FMath::Abs(V) * 15, V > 0 ? TEXT("stiffer") : TEXT("softer")) : Std;
	case T::CamberF: case T::CamberR: return FString::Printf(TEXT("%.1f\u00B0"), -1.5f + .3f * V);
	case T::ToeF: case T::ToeR: return V ? FString::Printf(TEXT("%.1f\u00B0 %s"), FMath::Abs(V) * .1f, V > 0 ? TEXT("in") : TEXT("out")) : TEXT("Straight");
	case T::Brakes: return FString::Printf(TEXT("%.1f%% front"), 100 * (C.BrakeF / (C.BrakeF + C.BrakeR) + .015f * V));
	case T::Final: return V ? FString::Printf(TEXT("%d%% %s"), FMath::Abs(V) * 3, V > 0 ? TEXT("shorter") : TEXT("longer")) : Std;
	case T::Tyres: { static const TCHAR* const Names[] = { TEXT("All-round"), TEXT("Gravel"), TEXT("Tarmac"), TEXT("Winter") }; return Names[V]; }
	default: return V ? FString::Printf(TEXT("%+.1f bar"), V * .1f) : Std;
	}
}
FString FRallySim::TuneHelp() const
{
	if (!Note.IsEmpty()) return Note;
	static const TCHAR* const Lines[] = { TEXT("Higher clears ruts and stones. Lower leans less and feels steadier."), TEXT("Softer gives the front more grip on bumps. Stiffer answers the wheel faster."), TEXT("Softer helps the rear put its power down. Stiffer makes the tail livelier."), TEXT("Stiffer settles the car sooner after a bump. Softer follows rough ground better."), TEXT("Stiffer leans less in bends. Softer lets the front wheels follow the ground one by one."), TEXT("Stiffer leans less in bends. Softer lets the rear wheels follow the ground one by one."), TEXT("More negative grips better in fast bends and brakes a little worse."), TEXT("More negative steadies the rear in bends and costs a little traction."), TEXT("In pulls the car harder into a bend. Out makes it calmer."), TEXT("In keeps the tail steady. Out lets it swing round."), TEXT("More to the front is safer. More to the rear helps the car turn while braking."), TEXT("Shorter pulls harder. Longer has a higher top speed."), TEXT("All-round suits everything. The others are better on their own ground and worse elsewhere."), TEXT("Lower grips better on loose ground but rolls slower and answers later.") };
	return Row < rally::Tune::Count ? Lines[Row] : Row == rally::Tune::Count ? TEXT("Puts this vehicle back to how it came.") : TEXT("Each vehicle type keeps its own setup.");
}
void FRallySim::OpenShop(bool bOpen) { bShop = bOpen; bSure = false; for (int32& T : Try) T = -1; Note.Reset(); Row = bOpen ? 0 : 5; }
void FRallySim::Browse(int32 Shelf, int32 I)
{
	bSure = false; Note.Reset(); if (!Owns(Shelf, I)) { Try[Shelf] = I; return; }
	Try[Shelf] = -1; (Shelf == 0 ? Cfg.Livery : Shelf == 1 ? Cfg.Wheels : Cfg.Lamps) = I; Save();
}
/// Asks once more before it takes any credits.
void FRallySim::Buy(int32 Shelf)
{
	const int32 I = Shown(Shelf), Cost = Price(Shelf, I); if (Owns(Shelf, I)) { bSure = false; Note = FString::Printf(TEXT("%s is yours and on the car."), ItemName(Shelf, I)); return; }
	if (Cfg.Credits < Cost) { bSure = false; Note = FString::Printf(TEXT("%s costs %s credits. You need %s more."), ItemName(Shelf, I), *FString::FormatAsNumber(Cost), *FString::FormatAsNumber(Cost - Cfg.Credits)); return; }
	if (!bSure) { bSure = true; Note = FString::Printf(TEXT("Buy %s for %s credits? Press Enter or click it again."), ItemName(Shelf, I), *FString::FormatAsNumber(Cost)); return; }
	Cfg.Credits = Cfg.Credits - Cost; auto& Own = Shelf == 0 ? Cfg.OwnPaints : Shelf == 1 ? Cfg.OwnWheels : Cfg.OwnLamps; Own = Own | 1 << I; Browse(Shelf, I); Note = FString::Printf(TEXT("%s is yours now."), ItemName(Shelf, I));
}
FString FRallySim::ShopHelp() const
{
	if (!Note.IsEmpty()) return Note; if (Row >= Shelves) return TEXT("Looks only: nothing here changes how a car drives."); const int32 I = Shown(Row); if (Owns(Row, I)) return TEXT("Yours. Left and Right show the others on the car.");
	const int32 Cost = Price(Row, I); return Cfg.Credits < Cost ? FString::Printf(TEXT("%s credits. You need %s more: finish stages to earn them."), *FString::FormatAsNumber(Cost), *FString::FormatAsNumber(Cost - Cfg.Credits)) : FString::Printf(TEXT("%s credits. Enter buys it."), *FString::FormatAsNumber(Cost));
}
void FRallySim::KeepIn(const FString& File)
{
	if (!Testing) return; const int32 Port = Cfg.TelemetryPort; const std::wstring P(*File); Cfg.ReadOnly = false; Cfg.Load(P); Cfg.UseForTest(Port); bKeepTest = true;
}

// ---- the controls page

const TArray<FRallySim::FAction>& FRallySim::Actions()
{
	static const TArray<FAction> All = {
		{ "steerleft", TEXT("Steer left"), "steer", EKeys::Left, 0, TEXT("") }, { "steerright", TEXT("Steer right"), "steer", EKeys::Right, 0, TEXT("") },
		{ "throttle", TEXT("Throttle"), "throttle", EKeys::Up, 0, TEXT("") }, { "brake", TEXT("Brake"), "brake", EKeys::Down, 0, TEXT("") }, { "clutch", TEXT("Clutch"), "clutch", FKey(), 0, TEXT("Only with a pedal.") },
		{ "handbrake", TEXT("Handbrake"), "handbrake", EKeys::SpaceBar, 0, TEXT("") }, { "up", TEXT("Shift up"), "up", EKeys::X, 0, TEXT("") }, { "down", TEXT("Shift down"), "down", EKeys::Z, 0, TEXT("") },
		{ "gears", TEXT("H-pattern shifter"), "g1", FKey(), 0, TEXT("Asks for each gear in turn, then reverse.") },
		{ "pause", TEXT("Pause"), "pause", FKey(), 1, TEXT("Esc always pauses. A wheel button can do it too.") },
		{ "camera", TEXT("Change view"), "camera", EKeys::C, 1, TEXT("Bonnet, driver's seat or behind the car.") }, { "reset", TEXT("Put car back on the road"), "reset", EKeys::BackSpace, 1, TEXT("") }, { "restart", TEXT("Restart stage"), "restart", EKeys::R, 1, TEXT("") },
		{ "gearbox", TEXT("Automatic or manual gearbox"), "gearbox", EKeys::G, 1, TEXT("") }, { "ffb", TEXT("Force feedback on or off"), "ffb", EKeys::F, 1, TEXT("") }, { "codriver", TEXT("Co-driver on or off"), "codriver", EKeys::N, 1, TEXT("") },
		{ "computer", TEXT("Rally computer on or off"), "computer", EKeys::O, 1, TEXT("Shows how early or late you are.") }, { "radio", TEXT("Radio on or off"), "radio", EKeys::J, 1, TEXT("") }, { "station", TEXT("Next radio station"), "station", EKeys::L, 1, TEXT("") }, { "track", TEXT("Next track"), "track", EKeys::I, 1, TEXT("") },
		{ "autodrive", TEXT("Auto-drive"), "autodrive", EKeys::K, 1, TEXT("The car drives itself.") }, { "telemetry", TEXT("Telemetry on or off"), "telemetry", EKeys::T, 1, TEXT("What SimHub receives.") }, { "setup", TEXT("Step-by-step wheel setup"), nullptr, EKeys::B, 1, TEXT("Works in the menus and when paused.") },
		{ "ffbdown", TEXT("Force feedback weaker"), "ffbdown", EKeys::LeftBracket, 2, TEXT("") }, { "ffbup", TEXT("Force feedback stronger"), "ffbup", EKeys::RightBracket, 2, TEXT("") }, { "voldown", TEXT("Game quieter"), "voldown", EKeys::Hyphen, 2, TEXT("") }, { "volup", TEXT("Game louder"), "volup", EKeys::Equals, 2, TEXT("") },
		{ "musicdown", TEXT("Music quieter"), "musicdown", EKeys::Nine, 2, TEXT("") }, { "musicup", TEXT("Music louder"), "musicup", EKeys::Zero, 2, TEXT("") }, { "fovdown", TEXT("Narrower view"), "fovdown", EKeys::Comma, 2, TEXT("") }, { "fovup", TEXT("Wider view"), "fovup", EKeys::Period, 2, TEXT("") },
		{ "recenter", TEXT("Centre the headset view"), "recenter", EKeys::V, 5, TEXT("Sit straight, look ahead and press it.") }, { "menuup", TEXT("Menu: up"), "menuup", FKey(), 5, TEXT("For a wheel button. The shift paddles move up and down too.") }, { "menudown", TEXT("Menu: down"), "menudown", FKey(), 5, TEXT("For a wheel button. The shift paddles move up and down too.") },
		{ "menuleft", TEXT("Menu: left"), "menuleft", FKey(), 5, TEXT("For a wheel button.") }, { "menuright", TEXT("Menu: right"), "menuright", FKey(), 5, TEXT("For a wheel button.") }, { "menuselect", TEXT("Menu: select"), "menuselect", FKey(), 5, TEXT("For a wheel button.") }, { "menuback", TEXT("Menu: back"), "menuback", FKey(), 5, TEXT("For a wheel button. Pauses on the road.") } };
	return All;
}

static int32 ActionAt(const char* Id) { const TArray<FRallySim::FAction>& All = FRallySim::Actions(); for (int32 I = 0; I < All.Num(); I++) if (!FCStringAnsi::Strcmp(All[I].Id, Id)) return I; return -1; }
FKey FRallySim::KeyOf(const char* Id) const { const int32 I = ActionAt(Id); return KeyNow.IsValidIndex(I) ? KeyNow[I] : FKey(); }
FString FRallySim::KeyName(const char* Id) const
{
	if (bPad && !bControls) for (const auto& Q : { TPair<const char*, const TCHAR*>{ "reset", TEXT("X") }, { "camera", TEXT("Y") }, { "station", TEXT("D-pad up") }, { "track", TEXT("D-pad right") } }) if (!FCStringAnsi::Strcmp(Q.Key, Id)) return Q.Value;
	const FKey K = KeyOf(Id); if (!K.IsValid()) return TEXT("-"); if (K == EKeys::Left) return TEXT("Left arrow"); if (K == EKeys::Right) return TEXT("Right arrow"); if (K == EKeys::Up) return TEXT("Up arrow"); if (K == EKeys::Down) return TEXT("Down arrow");
	return K.GetDisplayName(false).ToString();
}

void FRallySim::LoadKeys()
{
	KeyNow.Reset(); for (const FAction& A : Actions()) KeyNow.Add(A.Key);
	for (const auto& K : Cfg.Keys()) if (const int32 I = ActionAt(K.first.c_str()); I >= 0 && Actions()[I].Key.IsValid()) { const FKey To(UTF8_TO_TCHAR(K.second.c_str())); if (K.second.empty()) KeyNow[I] = FKey(); else if (To.IsValid()) KeyNow[I] = To; }
}
void FRallySim::KeepKeys()
{
	rally::Settings::KeyList L; for (int32 I = 0; I < KeyNow.Num(); I++) if (KeyNow[I] != Actions()[I].Key) L.emplace_back(Actions()[I].Id, KeyNow[I].IsValid() ? TCHAR_TO_UTF8(*KeyNow[I].GetFName().ToString()) : "");
	Cfg.SetKeys(std::move(L)); if (!Testing) Cfg.Save();
}
void FRallySim::SetKey(int32 A, const FKey& K)
{
	// A key does one thing: whatever had it before is left without one, and the page says so.
	Note = FString::Printf(TEXT("%s is now on %s."), Actions()[A].Name, *K.GetDisplayName(false).ToString());
	for (int32 I = 0; I < KeyNow.Num(); I++) if (I != A && KeyNow[I] == K) { KeyNow[I] = FKey(); Note += FString::Printf(TEXT(" \"%s\" had that key and now has none."), Actions()[I].Name); }
	KeyNow[A] = K; KeepKeys();
}
void FRallySim::Begin(int32 A)
{
	const FAction& Q = Actions()[A]; Note.Reset(); if (!Q.Key.IsValid()) Col = 1; if (!Q.Wheel) Col = 0; if (Col == 0) { Listen = A; return; }
	if (Input->Pads().empty()) { Note = TEXT("No wheel or controller found. Plug it in and start the game again."); return; }
	Input->StartOne(Q.Wheel, TCHAR_TO_UTF8(*FString::Printf(TEXT("Press the button for: %s"), Q.Name)));
}
void FRallySim::ResetDefaults()
{
	SureReset = 0;
	if (Tab == 5) { const rally::SettingsData D; Cfg.Vr = D.Vr; Cfg.VrLevel = D.VrLevel; Cfg.VrQuality = D.VrQuality; Cfg.VrSharp = D.VrSharp; if (!Testing) Cfg.Save(); Note = TEXT("The options are back to their defaults."); return; }
	if (Tab == 4) { const rally::SettingsData D; Cfg.PadSteer = D.PadSteer; Cfg.PadRumble = D.PadRumble; if (!Testing) Cfg.Save(); Note = TEXT("The options are back to their defaults."); return; }
	if (Tab == 3) { const rally::SettingsData D; Cfg.FfbGain = D.FfbGain; Cfg.WheelDegrees = D.WheelDegrees; Cfg.FovDegrees = D.FovDegrees; Cfg.Volume = D.Volume; Cfg.MusicVolume = D.MusicVolume; UseMiles(D.Miles); if (!Testing) Cfg.Save(); Note = TEXT("The options are back to their defaults."); return; }
	// Every key as it came, and no shortcuts on the wheel. What it takes to drive stays: there is no default for somebody's wheel and pedals.
	for (int32 I = 0; I < KeyNow.Num(); I++) KeyNow[I] = Actions()[I].Key; for (const FAction& Q : Actions()) if (Q.Wheel && Q.Tab != 0) Input->Clear(Q.Wheel); KeepKeys(); Note = TEXT("The controls are back to their defaults.");
}
void FRallySim::ClearCell()
{
	const TArray<FRow> R = Rows(); if (!R.IsValidIndex(Row) || R[Row].Act < 0) return; const FAction& Q = Actions()[R[Row].Act];
	if (Col == 0 && Q.Key.IsValid()) { KeyNow[R[Row].Act] = FKey(); KeepKeys(); Note = FString::Printf(TEXT("%s has no key now."), Q.Name); } else if (Q.Wheel) { Input->Clear(Q.Wheel); Note = FString::Printf(TEXT("%s is off the wheel now."), Q.Name); }
}
void FRallySim::OpenControls(bool bOpen) { bControls = bOpen; Listen = -1; SureReset = 0; Note.Reset(); Row = bOpen ? 0 : Mode == ERallyMode::Pause ? 3 : RowOf(DoControls); if (bOpen) Tab = Col = 0; }
/// The co-driver learns the average speeds again, in the other unit.
void FRallySim::UseMiles(bool bOn) { if (Cfg.Miles == bOn) return; FScopeLock L(&Gate); Cfg.Miles = bOn; if (Stage) NewNotes = true; }
void FRallySim::Adjust(int32 InRow, int32 Dir)
{
	if (Tab == 4) { if (InRow == 1) Cfg.PadSteer = FMath::Clamp(Cfg.PadSteer + Dir * .1f, .5f, 1.5f); if (InRow == 2) Cfg.PadRumble = FMath::Clamp(Cfg.PadRumble + Dir * .1f, 0.f, 1.f); if (!Testing) Cfg.Save(); return; }
	if (Tab == 5)
	{
		if (InRow == 1) { Cfg.Vr = !Cfg.Vr; Note = Cfg.Vr ? TEXT("Start your headset's software, then start the game again.") : TEXT("The game runs on the monitor the next time it starts."); } if (InRow == 2) Cfg.VrLevel = !Cfg.VrLevel;
		if (InRow == 3) Cfg.VrQuality = FMath::Clamp((int32)Cfg.VrQuality + Dir, 0, 2); if (InRow == 4) Cfg.VrSharp = FMath::Clamp(Cfg.VrSharp + Dir * .1f, .5f, 1.5f); if (!Testing) Cfg.Save(); return;
	}
	if (Tab != 3) return;
	switch (InRow)
	{
	case 1: if (!Input->HasWheel()) { Note = TEXT("Set up your wheel first, in the Driving section."); return; } Act("ffb"); break;
	case 2: Act(Dir > 0 ? "ffbup" : "ffbdown"); if (!Input->ForceOn()) Note = TEXT("Force feedback is off, so this does nothing yet. Turn it on above."); break;
	case 3: Cfg.WheelDegrees = FMath::Clamp((int32)Cfg.WheelDegrees + Dir * 90, 180, 1440); if (!Testing) Cfg.Save(); break;
	case 4: Act(Dir > 0 ? "fovup" : "fovdown"); break;
	case 5: Act(Dir > 0 ? "volup" : "voldown"); break;
	case 6: Act(Dir > 0 ? "musicup" : "musicdown"); break;
	case 7: UseMiles(Dir > 0); if (!Testing) Cfg.Save(); break;
	default: return;
	}
	ToastAt = -100;                                  // the row itself shows the new value
}
FString FRallySim::ControlHelp() const
{
	if (Listen >= 0) return TEXT("Press the new key. Esc cancels."); if (!Note.IsEmpty()) return Note; const TArray<FRow> R = Rows(); if (!R.IsValidIndex(Row)) return TEXT("");
	if (R[Row].Act >= 0)
	{
		const FAction& Q = Actions()[R[Row].Act]; FString T = Q.Hint; if (Q.Wheel && Input) { std::string Dev; if (!Input->Describe(Q.Wheel, &Dev).empty()) T += FString(T.IsEmpty() ? TEXT("") : TEXT(" ")) + TEXT("Wheel control: ") + UTF8_TO_TCHAR(Dev.c_str()) + TEXT("."); }
		return T + (T.IsEmpty() ? TEXT("") : TEXT("  ")) + TEXT("Enter changes it, Delete clears it.");
	}
	if (Row == 0) return TEXT("Left and Right change the section.");
	if (R[Row].Do == DoReset) return Tab == 5 ? TEXT("These options as they were at first. Buttons stay.") : Tab == 4 ? TEXT("Steering and vibration as they were at first.") : Tab == 3 ? TEXT("Strength, rotation, view, volumes and units as they were at first.") : TEXT("All keys as they were at first, and no shortcuts on the wheel."); if (R[Row].Do == DoSetup) return TEXT("Move each control when asked. Backspace skips one.");
	if (Tab == 5) return Row == 1 ? TEXT("Looks for a headset when the game starts. Wheel, pedals and controller work as always.") : Row == 2 ? TEXT("The view stays level while the car pitches and rolls. Easier on the stomach.") : Row == 3 ? TEXT("Turn this down first if the picture in the headset stutters.") : Row == 4 ? TEXT("Lower is faster, higher is clearer.") : TEXT("");
	if (Tab == 4) return Row == 1 ? TEXT("How far the stick turns the wheels when the car is fast. Lower is calmer.") : Row == 2 ? TEXT("Bumps, sliding tyres and crashes, felt in the controller.") : TEXT("");
	if (Tab == 3) switch (Row) { case 1: { const std::string T = Input ? Input->ForceStatus() : ""; return T == "off" ? FString(TEXT("The game remembers this. Hands off the wheel for a moment when you turn it on.")) : FString(TEXT("Now: ")) + UTF8_TO_TCHAR(T.c_str()) + TEXT("."); } case 2: return TEXT("Start low and turn it up. Strong forces can hurt your hands."); case 3: return TEXT("Set this to the same as in your wheel's own software."); case 4: return TEXT("How wide the picture from the car is."); case 7: return TEXT("For the screen, the car's dials, the co-driver and the cat dashboard."); default: break; }
	return TEXT("");
}

void FRallySim::Turn(int32 Dir)
{
	if (Walk(Dir, 0)) return;
	if (bControls)
	{
		const TArray<FRow> R = Rows(); if (!R.IsValidIndex(Row)) return; SureReset = 0; Note.Reset(); if (Row == 0) Tab = (Tab + Dir + Tabs) % Tabs;
		else if (R[Row].Act >= 0) { const FAction& Q = Actions()[R[Row].Act]; Col = !Q.Key.IsValid() ? 1 : !Q.Wheel ? 0 : Dir > 0 ? 1 : 0; } else Adjust(Row, Dir); return;
	}
	if (bDone && Mode == ERallyMode::Pause) { const int32 N = Rows().Num(); Row = (Row + Dir + N) % N; return; }
	if (Mode != ERallyMode::Menu) return; auto Step = [Dir](int32 V, int32 N) { return ((V + Dir) % N + N) % N; };
	if (bTune && bGarage) { constexpr int32 N = rally::Tune::Count; if (Row >= N) Row = Row == N ? N + 1 : N; else { const TArray<FRow> R = Rows(); Pick(Row, Row == rally::Tune::Tyres ? Step(R[Row].Now, R[Row].Options.Num()) : FMath::Clamp(R[Row].Now + Dir, 0, R[Row].Options.Num() - 1)); } return; }
	if (bGarage && !bShop && Row >= 5) { Row = 5 + Step(Row - 5, 3); return; }      // side by side
	if (bStages && !bControls && Row >= 4) { Row = 4 + Step(Row - 4, 3); return; }      // three buttons side by side
	if (bGarage || bStages) { const TArray<FRow> R = Rows(); if (R.IsValidIndex(Row) && R[Row].Options.Num()) Pick(Row, Step(R[Row].Now, R[Row].Options.Num())); return; }
	switch (Rows()[Row].Do)
	{
	case DoCoDriver: Cfg.CoDriver = !Cfg.CoDriver; break;
	case DoRadio: { const int32 N = Step(Cfg.Music ? Cfg.Station + 1 : 0, rally::Radio::StationCount + 1); Cfg.Music = N > 0; if (N > 0) { Cfg.Station = N - 1; if (Sound) Sound->Tuner().Tune(N - 1); } break; }
	case DoDamage: Cfg.DamageLevel = Step(Cfg.DamageLevel, 3); { FScopeLock L(&Gate); if (Car) { Car->Harm.Repair(); Car->Harm.Mode = Cfg.DamageLevel; } } break;
	default: return;
	}
	if (!Testing) Cfg.Save();
}
void FRallySim::Poll()
{
	// What broke, one message at a time so that each can be read.
	if (FPlatformTime::Seconds() - ToastAt > 1.6) { std::string What; { FScopeLock L(&Gate); if (Car && !Car->Harm.News.empty()) { What = Car->Harm.News.front(); Car->Harm.News.erase(Car->Harm.News.begin()); } } if (!What.empty()) Say(UTF8_TO_TCHAR(What.c_str())); }
	if (bLost && Mode == ERallyMode::Run && Input && FPlatformTime::Seconds() - ToastAt > 1.6) { const FString B = UTF8_TO_TCHAR(Input->Describe("reset").c_str()); Say(FString::Printf(TEXT("%s: back on the road"), *(B.IsEmpty() ? KeyName("reset") : KeyName("reset") + TEXT(" or ") + B))); }
	if (Input)
	{
		// On, but never measured on this wheel: do that in the menu, when the player can read what is going on.
		if (PolledAt == 0) PolledAt = FPlatformTime::Seconds();
		if (bForceDue && Mode == ERallyMode::Menu && !bControls && FPlatformTime::Seconds() - PolledAt > 5) { bForceDue = false; if (Input->HasWheel()) Input->SetForceOn(true); }
		const std::string Was = ForceSaid; if (ForceSaid.starts_with("checking") && FPlatformTime::Seconds() - ToastAt > 1) Say(TEXT("Hands off the wheel: it turns a little each way"));
		if (const std::string T = Input->ForceStatus(); T != ForceSaid) { ForceSaid = T; if (T.starts_with("checking")) Say(TEXT("Hands off the wheel: it turns a little each way")); else if (T == "on" && Was.starts_with("checking")) Say(TEXT("Wheel checked. Force feedback is on")); else if (T.starts_with("off, ")) Say(FString::Printf(TEXT("No force: the wheel did not turn freely. Let go and press %s"), *KeyName("ffb"))); UE_LOG(LogRallySim, Display, TEXT("Force feedback: %s, strength %.0f%%; %s"), UTF8_TO_TCHAR(T.c_str()), Cfg.FfbGain * 100, UTF8_TO_TCHAR(Input->MotorNote().c_str())); }
		if (const std::string F = Input->TakeForceReport(); !F.empty()) { UE_LOG(LogRallySim, Display, TEXT("Wheel: %s"), UTF8_TO_TCHAR(F.c_str())); if (Input->ForceRefused()) Say(TEXT("The wheel refuses force feedback. Is another program using it?")); }
		for (const std::string& P : Input->TakePresses())
		{
			// The menus by wheel button, so that nobody needs to find the keyboard with a headset on.
			static const TPair<const char*, FKey> Does[] = { { "menuup", EKeys::Up }, { "menudown", EKeys::Down }, { "menuleft", EKeys::Left }, { "menuright", EKeys::Right }, { "menuselect", EKeys::Enter }, { "menuback", EKeys::Escape }, { "up", EKeys::Up }, { "down", EKeys::Down } };
			const bool bMenus = Mode != ERallyMode::Run; const FKey* K = nullptr; for (const auto& Q : Does) if (P == Q.Key && (bMenus || P == "menuselect" || P == "menuback")) K = &Q.Value;
			if (K) Press(*K); else if (!bControls && !P.starts_with("menu")) Act(P); else if (P == "recenter") Act(P);
		}
		const bool bSetup = Input->SetupIndex() >= 0; if (bSetupWas && !bSetup && bControls)
		{
			Note.Reset(); for (const std::string& L : Input->TakeLost()) for (const FAction& Q : Actions()) if (Q.Wheel && L == Q.Wheel) { Note += FString::Printf(TEXT("\"%s\" had that control and now has none. "), Q.Name); break; }
			if (Note.IsEmpty()) Note = TEXT("Done.");
		}
		bSetupWas = bSetup;
	}
	if (bUnpaid.exchange(false))
	{
		rally::Prize P; { FScopeLock L(&Gate); P = Won; } if (P.Total > 0) { Cfg.Credits = (int32)FMath::Min((int64)Cfg.Credits + P.Total, (int64)9999999); Cfg.StagesDone = Cfg.StagesDone + 1; Save(); Say(FString::Printf(TEXT("Finish!  +%d credits"), P.Total)); }
		if (Event) Event->Finished(P);
		UE_LOG(LogRallySim, Display, TEXT("Finished: %.1f points at %d controls, medal %d, %d + %d + %d + %d = %d credits, reason %d; now %d"), P.Points, P.Controls, P.Medal, P.Finish, P.OnTime, P.Bonus, P.Extra, P.Total, (int32)P.Why, (int32)Cfg.Credits);
	}
	if (bShowDone.exchange(false) && Mode == ERallyMode::Run) { bDone = true; Row = 0; Mode = ERallyMode::Pause; }
	if (LoadAt > 0 && FPlatformTime::Seconds() > LoadAt) { LoadAt = 0; Load(NextMap, NextSeed); } }

void FRallySim::Act(const std::string& Id)
{
	if (Id == "recenter") { bRecenter = true; return; }
	if (!Car || !Input || Input->SetupIndex() >= 0) return; auto Keep = [this] { if (!Testing) Cfg.Save(); };
	if (Event && Event->Act(Id)) return;
	if (bDone && Mode == ERallyMode::Pause && (Id == "pause" || Id == "reset")) { if (Id == "pause") { Row = RowOf(DoMenu); Press(); } return; }
	if (Id == "pause") { Row = 0; if (Mode == ERallyMode::Run) Mode = ERallyMode::Pause; else if (Mode == ERallyMode::Pause) Mode = ERallyMode::Run; }
	else if (Id == "restart") { Restart(); if (Mode == ERallyMode::Pause) Mode = ERallyMode::Run; }
	else if (Id == "reset") { if (Mode == ERallyMode::Menu || Leg != ERallyLeg::Drive) return; { FScopeLock L(&Gate); Car->Reset(RoadS); AutoSteer = 0; LostFor = Elsewhere = 0; bLost = false; } if (Mode == ERallyMode::Pause) Mode = ERallyMode::Run; Say(TEXT("Back on the road")); }
	else if (Id == "camera") Camera = (Camera + 1) % 3;
	else if (Id == "up") Shift(1); else if (Id == "down") Shift(-1);
	else if (Id == "ffb") { if (!Input->HasWheel()) Say(TEXT("Set up your wheel first, under Controls and options")); else { Input->SetForceOn(!Input->ForceOn()); Cfg.FfbOn = Input->ForceOn(); Keep(); Say(Input->ForceOn() ? TEXT("Force feedback on") : TEXT("Force feedback off")); } }
	else if (Id == "ffbdown" || Id == "ffbup") { Cfg.FfbGain = FMath::Clamp(Cfg.FfbGain + (Id == "ffbdown" ? -.05f : .05f), .05f, 1.5f); Keep(); Say(FString::Printf(TEXT("Force feedback %.0f%%"), Cfg.FfbGain * 100) + (Input->ForceOn() ? FString() : FString::Printf(TEXT(", but it is off. %s turns it on"), *KeyName("ffb")))); }
	else if (Id == "voldown" || Id == "volup") { Cfg.Volume = FMath::Clamp(Cfg.Volume + (Id == "voldown" ? -.1f : .1f), 0.f, 1.f); Keep(); Say(FString::Printf(TEXT("Volume %.0f%%"), Cfg.Volume * 100)); }
	else if (Id == "fovdown" || Id == "fovup") { Cfg.FovDegrees = FMath::Clamp(Cfg.FovDegrees + (Id == "fovdown" ? -2.f : 2.f), 20.f, 90.f); Keep(); Say(FString::Printf(TEXT("Field of view %.0f"), (float)Cfg.FovDegrees)); }
	else if (Id == "gearbox") { Cfg.AutoGearbox = !Cfg.AutoGearbox; { FScopeLock L(&Gate); Car->SetAuto(Cfg.AutoGearbox || AutoDrive); } Keep(); Say(Cfg.AutoGearbox ? TEXT("Automatic gearbox") : TEXT("Manual gearbox")); }
	else if (Id == "autodrive") { AutoDrive = !AutoDrive; { FScopeLock L(&Gate); Car->SetAuto(Cfg.AutoGearbox || AutoDrive); AutoSteer = Car->SteerPos; } Say(AutoDrive ? TEXT("Auto-drive on: the car drives itself") : TEXT("Auto-drive off")); }
	else if (Id == "codriver") { Cfg.CoDriver = !Cfg.CoDriver; if (!Cfg.CoDriver && Sound) Sound->Say(nullptr); Keep(); Say(Cfg.CoDriver ? TEXT("Co-driver on") : TEXT("Co-driver off")); }
	else if (Id == "radio") { Cfg.Music = !Cfg.Music; Keep(); Say(Cfg.Music && Sound ? FString(TEXT("Radio  ")) + UTF8_TO_TCHAR(Sound->Tuner().Title().c_str()) : TEXT("Radio off")); }
	else if (Id == "station" && Sound) { Sound->Tuner().Tune(Sound->Tuner().Station() + 1); Cfg.Station = Sound->Tuner().Station(); Cfg.Music = true; Keep(); Say(FString(TEXT("Radio  ")) + UTF8_TO_TCHAR(Sound->Tuner().Title().c_str())); }
	else if (Id == "track" && Sound) { Sound->Tuner().NextTrack(); Cfg.Music = true; Say(FString(TEXT("Radio  ")) + UTF8_TO_TCHAR(Sound->Tuner().Title().c_str())); }
	else if (Id == "musicdown" || Id == "musicup") { Cfg.MusicVolume = FMath::Clamp(Cfg.MusicVolume + (Id == "musicdown" ? -.1f : .1f), 0.f, 1.f); Keep(); Say(FString::Printf(TEXT("Radio volume %.0f%%"), Cfg.MusicVolume * 100)); }
	else if (Id == "computer") { Cfg.Computer = !Cfg.Computer; Keep(); Say(Cfg.Computer ? TEXT("Rally computer on") : TEXT("Rally computer off")); }
	else if (Id == "telemetry") { TelOn = !TelOn; Say(TelOn ? TEXT("Telemetry on") : TEXT("Telemetry off")); }
	else if (Id == "setup") { if (Mode != ERallyMode::Run) Input->StartSetup(); else Say(TEXT("Pause first with Esc")); }
}

bool FRallySim::Key(const FKey& K) { if (K.IsGamepadKey()) return PadKey(K); bPad = false; return Press(K); }

/// A controller's buttons. In the menus they stand for the keys that do the same; on the road they have their own work.
bool FRallySim::PadKey(const FKey& K)
{
	if (Testing) { const TArray<FRow> R = Rows(); UE_LOG(LogRallySim, Display, TEXT("Controller %s: mode %d, row %d %s"), *K.ToString(), (int32)Mode.load(), Row, R.IsValidIndex(Row) ? *R[Row].Name : TEXT("")); }
	bPad = true; if (K == EKeys::Gamepad_RightThumbstick) { bRecenter = true; return true; } const bool bSetup = Input && Input->SetupIndex() >= 0;
	if (bSetup || Mode != ERallyMode::Run)
	{
		static const TPair<FKey, FKey> Same[] = { { EKeys::Gamepad_DPad_Up, EKeys::Up }, { EKeys::Gamepad_DPad_Down, EKeys::Down }, { EKeys::Gamepad_DPad_Left, EKeys::Left }, { EKeys::Gamepad_DPad_Right, EKeys::Right }, { EKeys::Gamepad_LeftStick_Up, EKeys::Up }, { EKeys::Gamepad_LeftStick_Down, EKeys::Down }, { EKeys::Gamepad_LeftStick_Left, EKeys::Left }, { EKeys::Gamepad_LeftStick_Right, EKeys::Right },
			{ EKeys::Gamepad_FaceButton_Bottom, EKeys::Enter }, { EKeys::Gamepad_FaceButton_Right, EKeys::Escape } };
		for (const auto& Q : Same) if (Q.Key == K) return Press(Q.Value);
		if (K == EKeys::Gamepad_FaceButton_Left) return Press(bSetup ? EKeys::BackSpace : EKeys::Delete);
		if (K == EKeys::Gamepad_Special_Right) return Press(Mode == ERallyMode::Pause ? EKeys::Escape : EKeys::Enter);
		if (const int32 Dir = K == EKeys::Gamepad_LeftShoulder ? -1 : K == EKeys::Gamepad_RightShoulder ? 1 : 0; Dir && !bSetup) { if (bControls) { Listen = -1; Row = 0; Turn(Dir); } else if (Event) Event->Key(Dir < 0 ? EKeys::PageUp : EKeys::PageDown); return true; }
		return true;
	}
	if (K == EKeys::Gamepad_Special_Right) { Act("pause"); return true; }
	if (K == EKeys::Gamepad_FaceButton_Bottom) { bool bEnter; { FScopeLock L(&Gate); bEnter = Leg == ERallyLeg::Roll || Finished; } return bEnter ? Press(EKeys::Enter) : false; }      // otherwise the handbrake, read once a frame
	static const TPair<FKey, const char*> Does[] = { { EKeys::Gamepad_RightShoulder, "up" }, { EKeys::Gamepad_LeftShoulder, "down" }, { EKeys::Gamepad_FaceButton_Top, "camera" }, { EKeys::Gamepad_FaceButton_Left, "reset" }, { EKeys::Gamepad_Special_Left, "computer" },
		{ EKeys::Gamepad_DPad_Up, "station" }, { EKeys::Gamepad_DPad_Right, "track" }, { EKeys::Gamepad_DPad_Left, "radio" }, { EKeys::Gamepad_DPad_Down, "codriver" } };
	for (const auto& Q : Does) if (Q.Key == K) { Act(Q.Value); return true; } return false;
}

bool FRallySim::Press(const FKey& K)
{
	if (Testing) UE_LOG(LogRallySim, Display, TEXT("Press %s at row %d"), *K.ToString(), Row);
	if (Input && Input->SetupIndex() >= 0) { if (K == EKeys::BackSpace) Input->SkipStep(); if (K == EKeys::Escape) Input->CancelSetup(); return true; }
	if (Event && Event->Key(K)) return true;
	if (bControls)
	{
		if (K.IsMouseButton() || K.IsAxis1D()) return false;
		if (Listen >= 0) { if (K == EKeys::Escape) Listen = -1; else if (K == EKeys::Enter) Note = TEXT(""); else if (!K.IsGamepadKey()) { const int32 A = Listen; Listen = -1; SetKey(A, K); } return true; }
		const int32 N = Rows().Num(); if (K == EKeys::Up || K == EKeys::Down) { Row = (Row + (K == EKeys::Up ? N - 1 : 1)) % N; Note.Reset(); SureReset = 0; }
		else if (K == EKeys::Left || K == EKeys::Right) Turn(K == EKeys::Left ? -1 : 1); else if (K == EKeys::Enter) Press(); else if (K == EKeys::Delete) ClearCell(); else if (K == EKeys::Escape) OpenControls(false);
		return true;
	}
	if (Mode != ERallyMode::Run)
	{
		const int32 N = Rows().Num(); if ((K == EKeys::Up || K == EKeys::Down) && Walk(0, K == EKeys::Up ? -1 : 1)) return true; if (K == EKeys::Up || K == EKeys::Down) { Row = (Row + (K == EKeys::Up ? N - 1 : 1)) % N; if (bShop || bTune) { bSure = false; Note.Reset(); } return true; }
		if (K == EKeys::Left || K == EKeys::Right) { Turn(K == EKeys::Left ? -1 : 1); return true; } if (K == EKeys::Enter) { Press(); return true; }
	}
	if (bTune && Mode == ERallyMode::Menu && K == EKeys::Escape) { OpenTune(false); return true; }
	if (bShop && Mode == ERallyMode::Menu && K == EKeys::Escape) { OpenShop(false); return true; }
	if (bGarage && Mode == ERallyMode::Menu && K == EKeys::Escape) { bGarage = false; Row = RowOf(DoGarage); return true; }
	if (bStages && Mode == ERallyMode::Menu && K == EKeys::Escape) { bStages = false; Row = RowOf(DoStages); return true; }
	if (K == EKeys::Escape) { Act("pause"); return true; }
	if (K == EKeys::Enter) { FScopeLock L(&Gate); if (Leg == ERallyLeg::Roll && Car) { Car->Reset(LineS()); CountIn(3.02f); } return true; }      // in a hurry: straight to the line
	for (int32 I = 0; I < KeyNow.Num(); I++) if (KeyNow[I].IsValid() && KeyNow[I] == K)
	{
		const std::string Id = Actions()[I].Id; if (Id == "steerleft" || Id == "steerright" || Id == "throttle" || Id == "brake" || Id == "handbrake") return false;      // held down, read once a frame
		Act(Id); return true;
	}
	return false;
}
