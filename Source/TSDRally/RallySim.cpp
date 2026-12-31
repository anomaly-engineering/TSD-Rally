#include "RallySim.h"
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
const FRallySim::FLivery FRallySim::Liveries[6] = {
	{ TEXT("Works blue"), FLinearColor(.008f, .045f, .24f), FLinearColor(.70f, .71f, .72f), FLinearColor(.80f, .19f, .015f), 0, .35f },
	{ TEXT("Violet"), FLinearColor(.095f, .014f, .25f), FLinearColor(.42f, .24f, .80f), FLinearColor(.72f, .72f, .74f), 1, .35f },
	{ TEXT("White"), FLinearColor(.74f, .75f, .76f), FLinearColor(.020f, .021f, .024f), FLinearColor(.55f, .012f, .016f), 2, 0 },
	{ TEXT("Red"), FLinearColor(.42f, .010f, .012f), FLinearColor(.72f, .72f, .72f), FLinearColor(.020f, .021f, .024f), 3, .15f },
	{ TEXT("Black and gold"), FLinearColor(.010f, .010f, .011f), FLinearColor(.50f, .30f, .07f), FLinearColor(.50f, .30f, .07f), 4, .2f },
	{ TEXT("Forest"), FLinearColor(.012f, .085f, .035f), FLinearColor(.80f, .62f, .03f), FLinearColor(.72f, .72f, .72f), 5, .25f } };
FString FRallySim::Clock(double T) { return FString::Printf(TEXT("%d:%05.2f"), (int32)T / 60, FMath::Fmod(T, 60.0)); }

FRallySim::FRallySim() { FMemory::Memzero(&Held, sizeof(Held)); }
FRallySim::~FRallySim() { Stop(); }
void FRallySim::Say(const FString& What) { Toast = What; ToastAt = FPlatformTime::Seconds(); }

void FRallySim::Start(void* Window, int32 TestPort)
{
	Testing = TestPort > 0;
	const FString File = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("settings.json"));
	if (Cfg.Load(*File) == rally::LoadResult::Missing) UE_LOG(LogRallySim, Display, TEXT("No settings yet at %s"), *File);
	if (Testing) { Cfg.UseForTest(TestPort); Cfg.ReadOnly = true; }
	Cfg.Level = rally::Clampi(Cfg.Level, 0, rally::Tsd::Levels - 1); Cfg.Car = rally::Clampi(Cfg.Car, 0, (int)rally::CarSpec::All().size() - 1); Cfg.Drive = rally::Clampi(Cfg.Drive, 0, 2); Cfg.Style = rally::Clampi(Cfg.Style, 0, 2); Cfg.Livery = rally::Clampi(Cfg.Livery, 0, 5); Cfg.DamageLevel = rally::Clampi(Cfg.DamageLevel, 0, 2);

	rally::InputOptions O; const double T0 = FPlatformTime::Seconds(); O.AllowForce = !Testing;
	O.ForceSource = [this, T0] { return Mode == ERallyMode::Run ? rally::DrivingForce(FfbRaw, FfbImpact, FPlatformTime::Seconds() - T0) : 0.f; };
	O.FollowSource = [this]() -> std::optional<float> { if (AutoDrive && Mode == ERallyMode::Run) return SteerNow.load(); return std::nullopt; };
	Input = std::make_unique<rally::InputSystem>(Window, Cfg, O);
	Tele = std::make_unique<rally::Telemetry>(Cfg); Mate = std::make_unique<rally::CoDriver>(); Mate->Warm();
	timeBeginPeriod(1); Quit = false;
	Thread = std::thread([this] { SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_HIGHEST); Run(); });
}

void FRallySim::Stop()
{
	if (!Thread.joinable()) return;
	Quit = true; Thread.join(); timeEndPeriod(1);
	Input.reset(); rally::TelemetryFrame F; if (Car) { FillTelemetry(F, true); Tele->Finish(F); } Tele.reset(); Mate.reset();
	if (!Testing) Cfg.Save();
}

int32 FRallySim::NewSeed() { return Testing ? 100 + ++Seeds : FMath::RandRange(1, (1 << 28) - 1); }
void FRallySim::Ahead(int32 Id)
{
	if (Id >= RStage::Rally || Prep[Id].valid()) return; const int32 Seed = NewSeed(), Level = Cfg.Level;
	Prep[Id] = std::async(std::launch::async, [Id, Seed, Level] { return std::shared_ptr<RStage>(RStage::Make(Id, Seed, Level)); });
}
std::shared_ptr<RStage> FRallySim::Fetch(int32 Id)
{
	if (Id >= RStage::Rally) return RStage::Make(Id, 0); std::shared_ptr<RStage> St = Prep[Id].valid() ? Prep[Id].get() : std::shared_ptr<RStage>(RStage::Make(Id, NewSeed(), Cfg.Level));
	return St->Pace == Cfg.Level ? St : std::shared_ptr<RStage>(RStage::Make(Id, St->Seed, Cfg.Level));
}

void FRallySim::Load(int32 Id, int32 Seed)
{
	std::shared_ptr<RStage> St = Seed > 0 && Id < RStage::Rally ? std::shared_ptr<RStage>(RStage::Make(Id, Seed, Cfg.Level)) : Fetch(Id);
	{ FScopeLock L(&Gate); Score.reset(); Car = std::make_unique<rally::Car>(*St, Cfg.Car, (rally::Axles)(int)Cfg.Drive); Stage = St; Map = Id; Layout++; NewNotes = true; }
	Restart(); Ahead(Id);
}

void FRallySim::Restart()
{
	if (Sound) Sound->Say(nullptr); FScopeLock L(&Gate); if (!Car) return;
	Car->Reset(3); Car->SetAuto(Cfg.AutoGearbox || AutoDrive);
	// Let it sink onto its springs with the brakes on, so it stands on the road from the first picture.
	{ rally::Controls Hold; Hold.Brake = Hold.Handbrake = 1; for (int32 I = 0; I < 1200; I++) Car->Step(0.001f, Hold); Car->Hits.clear(); Car->Impact = 0; Car->Harm.Repair(); Car->Harm.Mode = Cfg.DamageLevel; }
	LapTime = RunTime = 0; Finished = false; AutoSteer = 0; Word.clear(); Score = Stage->Timed() ? std::make_unique<rally::Tsd>(*Stage) : nullptr;
}
void FRallySim::Jump(double S) { FScopeLock L(&Gate); if (!Car) return; Car->Reset(S); AutoSteer = 0; if (Score) Score->Jump(S, LapTime); }

void FRallySim::Smash(float Speed) { FScopeLock L(&Gate); if (Car) Car->Harm.Take({ { Car->Spec.WheelX * .8f, 0, Car->Spec.WheelF - .8f }, rally::Vec3(-.35f, 0, .94f), Speed }, Car->Spec); }

void FRallySim::Shift(int32 Dir)
{
	FScopeLock L(&Gate); if (!Car) return;
	if (Car->AutoBox) { if (Dir < 0 && Car->Gear <= 1 && FMath::Abs(Car->SpeedMs) < 4) Car->RequestGear(-1); else if (Dir > 0 && Car->Gear < 1) Car->RequestGear(1); }
	else if (Dir > 0) Car->ShiftUp(); else Car->ShiftDown();
}

void FRallySim::SetKeys(const rally::KeyboardDriver::Keys& K) { FScopeLock L(&Gate); Held = K; }
void FRallySim::SetFocused(bool On) { if (Input) Input->SetFocused(On); if (!On && Mode == ERallyMode::Run && !AutoDrive) { Row = 0; Mode = ERallyMode::Pause; } }

rally::Controls FRallySim::ReadControls(float Dt)
{
	rally::InputState I = Input->Get(); Keyboard.Apply(I, Held, Car->SpeedMs, Input->HasWheel(), Dt);
	rally::Controls C; C.Steer = I.Steer; C.Throttle = I.Throttle; C.Brake = I.Brake; C.Clutch = I.Clutch; C.Handbrake = I.Handbrake; return C;
}

void FRallySim::FillTelemetry(rally::TelemetryFrame& F, bool Paused) const
{
	const rally::Car& C = *Car; F.RunTime = (float)RunTime; F.LapTime = (float)LapTime; F.Paused = Paused; F.S = C.S; F.StartS = Stage->StartS; F.FinishS = Stage->FinishS;
	F.Px = C.Px; F.Py = C.Py; F.Pz = C.Pz; F.V = C.V; F.Right = C.Right; F.Fwd = C.Fwd; for (int32 I = 0; I < 4; I++) { F.Wheels[I].C = C.Wh[I].C; F.Wheels[I].Cv = C.Wh[I].Cv; F.Wheels[I].W = C.Wh[I].W; }
	F.StaticF = C.Spec.StaticF; F.StaticR = C.Spec.StaticR; F.Radius = C.Spec.Radius; F.Throttle = C.In.Throttle; F.SteerPos = C.SteerPos; F.Brake = C.In.Brake; F.Clutch = C.In.Clutch;
	F.Gear = C.Gear; F.GearCount = (int)C.Spec.Ratios.size(); F.GLat = C.GLat; F.GLon = C.GLon; F.EngW = C.EngW; F.MaxRpm = C.Spec.MaxRpm; F.IdleRpm = C.Spec.IdleRpm;
}

void FRallySim::MakeSound(int32 SampleRate) { Sound = std::make_shared<rally::Audio>(SampleRate, Cfg.Station, Testing ? 0 : FMath::RandRange(0, 14)); }

void FRallySim::FeedSound()
{
	const std::shared_ptr<rally::Audio> Out = Sound; if (!Out) return; rally::AudioFrame F; const rally::Car& C = *Car;
	for (int32 I = 0; I < 4; I++) { const rally::Wheel& W = C.Wh[I]; F.Wheels[I].Ground = W.Ground; F.Wheels[I].Slip = W.Rho; F.Wheels[I].Load = W.Fz; F.Wheels[I].SuspSpeed = W.Cv; F.Wheels[I].Surface = (rally::AudioSurface)W.Ct.Type; }
	F.Rpm = C.Rpm(); F.Throttle = C.In.Throttle; F.Speed = C.V.Length(); F.Boost = C.Boost; F.Impact = C.Impact; F.Engine = C.Spec.V6 ? rally::EngineNote::V6 : C.Spec.I4 ? rally::EngineNote::InlineFour : rally::EngineNote::FlatFour;
	Out->SetFrame(F); Out->SetMix(Cfg.Volume, Mode != ERallyMode::Run || Input->SetupIndex() >= 0, Cfg.Music, Cfg.MusicVolume);
}

void FRallySim::Run()
{
	const double T0 = FPlatformTime::Seconds(); double Done = 0; constexpr float Dt = 0.001f;
	while (!Quit)
	{
		FPlatformProcess::SleepNoStats(0.001f); const double Now = FPlatformTime::Seconds() - T0; if (Now - Done > 0.05) Done = Now - 0.05;
		if (NewNotes) { std::vector<rally::CallNote> N; double End = 0; { FScopeLock L(&Gate); NewNotes = false; for (const rally::Note& Q : Stage->Notes) N.push_back({ Q.S, Q.End, Q.Dir, Q.Text }); End = Stage->FinishS; } Mate->Use(N, End); }
		while (Done < Now)
		{
			Done += Dt; const bool bRun = Mode == ERallyMode::Run && Input->SetupIndex() < 0; FScopeLock L(&Gate); if (!Car) continue;
			if (bRun)
			{
				auto Paddle = [&](int32 D) { if (Car->AutoBox) { if (D < 0 && Car->Gear <= 1 && FMath::Abs(Car->SpeedMs) < 4) Car->RequestGear(-1); else if (D > 0 && Car->Gear < 1) Car->RequestGear(1); } else if (D > 0) Car->ShiftUp(); else Car->ShiftDown(); };
				for (int N = Input->TakeUp(); N > 0; N--) Paddle(1); for (int N = Input->TakeDown(); N > 0; N--) Paddle(-1);
				const int Lever = Input->Lever(); if (Lever != rally::InputSystem::NoLever) Car->Lever(Lever);
				const rally::Controls C = AutoDrive ? rally::AutoDriver::Drive(*Car, Map == RStage::Lab ? 0.45f : rally::Tsd::Skill(Cfg.Level), AutoSteer, Dt, Score ? Score->Cap(Car->S) : 1e9) : ReadControls(Dt);
				Car->Step(Dt, C); Car->Hits.clear(); RunTime += Dt;
				if (AutoDrive)
				{
					Stuck = Car->V.Length() < 1 || Car->Up.Y < 0.3f || FMath::Abs(Car->D) > Stage->HW[(int)Car->S] + 4 ? Stuck + Dt : 0;
					if (Stuck > 3) { Stuck = 0; AutoSteer = 0; if (Finished) { Car->Reset(3); Car->Harm.Repair(); Score = Stage->Timed() ? std::make_unique<rally::Tsd>(*Stage) : nullptr; LapTime = 0; Finished = false; } else Car->Reset(Car->S + 3); }
				}
				if (!Finished && Car->S > Stage->StartS) LapTime += Dt;
				rally::Tsd::Pass P; if (Score && !Finished) { Score->Auto |= AutoDrive; if (Score->Step(Car->S, LapTime, P)) { Word = rally::CoDriver::Verdict(P.Late); WordAt = Now; } }
				if (!Finished && Car->S >= Stage->FinishS) Finished = true;
			}
			FfbRaw = Car->FfbRaw; FfbImpact = Car->Impact; SteerNow = Car->SteerPos;
			if (Done >= Now && TelOn && Tele->Due(Now)) { rally::TelemetryFrame F; FillTelemetry(F, !bRun); Tele->Fill(F); Tele->Send(); }
		}
		FScopeLock L(&Gate); if (!Car) continue; const bool bRun = Mode == ERallyMode::Run && Input->SetupIndex() < 0;
		if (const std::shared_ptr<rally::Audio> Out = Sound)
		{
			if (!Word.empty() && !Out->Talking()) { if (Cfg.CoDriver && bRun && Now - WordAt < 5) if (rally::SpeechClip Clip = Mate->Clip(Word)) Out->Say(Clip); Word.clear(); }
			if (bRun && !Finished && !NewNotes) if (const rally::CoDriver::Call* Call = Mate->Step(Car->S, Car->SpeedMs, Out->Talking())) if (Cfg.CoDriver) Out->Say(Mate->Clip(Call->Text));
			FeedSound();
		}
	}
}

FRallyView FRallySim::View()
{
	FRallyView V; FScopeLock L(&Gate); if (!Car) return V; const rally::Car& C = *Car;
	V.Pos = ToUE(C.Px, C.Py, C.Pz); V.Fwd = ToUE(C.Fwd) / 100; V.Up = ToUE(C.Up) / 100; V.Vel = ToUE(C.V); V.Px = C.Px; V.Py = C.Py; V.Pz = C.Pz; V.S = C.S; V.D = C.D; V.Speed = C.SpeedMs; V.Rpm = C.Rpm(); V.MaxRpm = C.Spec.MaxRpm; V.Steer = C.SteerPos;
	V.Throttle = C.In.Throttle; V.Brake = C.In.Brake; V.Impact = C.Impact; V.GLat = C.GLat; V.GLon = C.GLon; V.Boost = C.Boost; V.Gear = C.Gear; V.Kind = Cfg.Car; V.Style = Cfg.Style; V.Livery = Cfg.Livery; V.HubY = C.Spec.HubY0; V.Radius = C.Spec.Radius;
	for (int32 I = 0; I < 4; I++) { const rally::Wheel& W = C.Wh[I]; FRallyView::FWheel& Q = V.Wheels[I]; Q.Spin = W.Spin; Q.Steer = W.Steer; Q.C = W.C; Q.X = W.X; Q.Z = W.Z; Q.W = W.W; Q.Rho = W.Rho; Q.Ground = W.Ground; Q.On = W.Ct.Type; }
	V.Harm = C.Harm; V.LapTime = (float)LapTime; V.Finished = Finished; if (Score) { V.Timed = true; V.Late = Score->Late; V.Points = Score->Points(); } return V;
}

// ---- menu

void FRallySim::Rebuild()
{
	{ FScopeLock L(&Gate); if (!Stage) return; Score.reset(); Car = std::make_unique<rally::Car>(*Stage, Cfg.Car, (rally::Axles)(int)Cfg.Drive); } Restart();
}

TArray<FRallySim::FRow> FRallySim::Rows() const
{
	auto Str = [](const std::string& S) { return FString(UTF8_TO_TCHAR(S.c_str())); };
	if (Mode == ERallyMode::Pause) return { { TEXT("Carry on"), TEXT("") }, { TEXT("Restart stage"), TEXT("") }, { TEXT("Main menu"), TEXT("") }, { TEXT("Quit game"), TEXT("") } };
	if (bGarage)
	{
		TArray<FRow> R; auto Add = [&R](const TCHAR* Name, int32 Now, TArray<FString> Options) { FRow Q; Q.Name = Name; Q.Value = Options[Now]; Q.Options = MoveTemp(Options); Q.Now = Now; R.Add(MoveTemp(Q)); };
		TArray<FString> L; int32 At = 0; for (int32 I = 0; I < 5; I++) { L.Add(Str(rally::CarSpec::All()[TypeOrder[I]].Name)); if (TypeOrder[I] == Cfg.Car) At = I; } Add(TEXT("Vehicle"), At, L);
		L.Reset(); for (const TCHAR* N : StyleNames[Cfg.Car]) L.Add(N); Add(TEXT("Body style"), Cfg.Style, L);
		L.Reset(); for (const FLivery& Q : Liveries) L.Add(Q.Name); Add(TEXT("Livery"), Cfg.Livery, L);
		Add(TEXT("Gearbox"), Cfg.AutoGearbox ? 0 : 1, { TEXT("Automatic"), TEXT("Manual") }); Add(TEXT("Drivetrain"), Cfg.Drive, { TEXT("All wheels"), TEXT("Front wheels"), TEXT("Rear wheels") });
		R.Add({ TEXT("Done"), TEXT("") }); return R;
	}
	return {
		{ TEXT("Start stage"), TEXT("") },
		{ TEXT("Garage"), Str(rally::CarSpec::All()[Cfg.Car].Name) + TEXT(", ") + StyleNames[Cfg.Car][Cfg.Style] },
		{ TEXT("Stage"), Str(RStage::MapName(LoadAt > 0 ? NextMap : Map)) },
		{ TEXT("Average speed"), Str(rally::Tsd::Paces[Cfg.Level].Name) },
		{ TEXT("Co-driver"), Cfg.CoDriver ? TEXT("On") : TEXT("Off") },
		{ TEXT("Radio"), Cfg.Music ? Str(rally::Radio::StationName(Cfg.Station)) : FString(TEXT("Off")) },
		{ TEXT("Damage"), Cfg.DamageLevel == 0 ? TEXT("Off") : Cfg.DamageLevel == 1 ? TEXT("Looks only") : TEXT("Realistic") },
		{ TEXT("Set up wheel and pedals"), TEXT("") },
		{ TEXT("Quit game"), TEXT("") } };
}

void FRallySim::Press()
{
	if (Mode == ERallyMode::Pause)
	{
		switch (Row) { case 0: Mode = ERallyMode::Run; break; case 1: Restart(); Mode = ERallyMode::Run; break; case 2: Mode = ERallyMode::Menu; Load(Map); break; case 3: bQuit = true; break; default: break; }
		Row = 0; return;
	}
	if (bGarage) { if (Row >= 5) { bGarage = false; Row = 1; } else Turn(1); return; }
	switch (Row) { case 0: if (LoadAt > 0) { LoadAt = 0; Load(NextMap); } Mode = ERallyMode::Run; Row = 0; break; case 1: bGarage = true; Row = 0; break; case 7: Input->StartSetup(); break; case 8: bQuit = true; break; default: Turn(1); }
}

void FRallySim::Pick(int32 InRow, int32 Option)
{
	if (Mode != ERallyMode::Menu || !bGarage) return; const TArray<FRow> R = Rows(); if (!R.IsValidIndex(InRow) || !R[InRow].Options.IsValidIndex(Option)) return; Row = InRow; if (R[InRow].Now == Option) return;
	switch (InRow)
	{
	case 0: Cfg.Car = TypeOrder[Option]; Rebuild(); break;
	case 1: Cfg.Style = Option; break;
	case 2: Cfg.Livery = Option; break;
	case 3: Cfg.AutoGearbox = Option == 0; { FScopeLock L(&Gate); if (Car) Car->SetAuto(Cfg.AutoGearbox || AutoDrive); } break;
	case 4: Cfg.Drive = Option; Rebuild(); break;
	default: return;
	}
	if (!Testing) Cfg.Save();
}

void FRallySim::Turn(int32 Dir)
{
	if (Mode != ERallyMode::Menu) return; auto Step = [Dir](int32 V, int32 N) { return ((V + Dir) % N + N) % N; }; const double Soon = FPlatformTime::Seconds() + .45;
	if (bGarage) { const TArray<FRow> R = Rows(); if (R.IsValidIndex(Row) && R[Row].Options.Num()) Pick(Row, Step(R[Row].Now, R[Row].Options.Num())); return; }
	switch (Row)
	{
	case 2: NextMap = Step(LoadAt > 0 ? NextMap : Map, 5); LoadAt = Soon; break;
	case 3: Cfg.Level = Step(Cfg.Level, rally::Tsd::Levels); if (LoadAt <= 0) NextMap = Map; LoadAt = Soon; break;
	case 4: Cfg.CoDriver = !Cfg.CoDriver; break;
	case 5: { const int32 N = Step(Cfg.Music ? Cfg.Station + 1 : 0, rally::Radio::StationCount + 1); Cfg.Music = N > 0; if (N > 0) { Cfg.Station = N - 1; if (Sound) Sound->Tuner().Tune(N - 1); } break; }
	case 6: Cfg.DamageLevel = Step(Cfg.DamageLevel, 3); { FScopeLock L(&Gate); if (Car) { Car->Harm.Repair(); Car->Harm.Mode = Cfg.DamageLevel; } } break;
	default: return;
	}
	if (!Testing) Cfg.Save();
}
void FRallySim::Poll()
{
	// What broke, one message at a time so that each can be read.
	if (FPlatformTime::Seconds() - ToastAt > 1.6) { std::string What; { FScopeLock L(&Gate); if (Car && !Car->Harm.News.empty()) { What = Car->Harm.News.front(); Car->Harm.News.erase(Car->Harm.News.begin()); } } if (!What.empty()) Say(UTF8_TO_TCHAR(What.c_str())); }
	if (LoadAt > 0 && FPlatformTime::Seconds() > LoadAt) { LoadAt = 0; Load(NextMap); } }

bool FRallySim::Key(const FKey& K)
{
	auto Keep = [this] { if (!Testing) Cfg.Save(); };
	if (Input && Input->SetupIndex() >= 0) { if (K == EKeys::BackSpace) Input->SkipStep(); if (K == EKeys::Escape) Input->CancelSetup(); return true; }
	if (Mode != ERallyMode::Run)
	{
		const int32 N = Rows().Num(); if (K == EKeys::Up || K == EKeys::Down) { Row = (Row + (K == EKeys::Up ? N - 1 : 1)) % N; return true; }
		if (K == EKeys::Left || K == EKeys::Right) { Turn(K == EKeys::Left ? -1 : 1); return true; } if (K == EKeys::Enter) { Press(); return true; }
	}
	if (bGarage && Mode == ERallyMode::Menu && K == EKeys::Escape) { bGarage = false; Row = 1; return true; }
	if (K == EKeys::Escape) { Row = 0; if (Mode == ERallyMode::Run) Mode = ERallyMode::Pause; else if (Mode == ERallyMode::Pause) Mode = ERallyMode::Run; }
	else if (K == EKeys::Enter) { if (Mode == ERallyMode::Run && Finished) { Mode = ERallyMode::Menu; Load(Map); } else Mode = ERallyMode::Run; }
	else if (K == EKeys::R) { Restart(); if (Mode == ERallyMode::Pause) Mode = ERallyMode::Run; }
	else if (K == EKeys::BackSpace) { double S; { FScopeLock L(&Gate); S = Car->S; Car->Reset(S); AutoSteer = 0; } Say(TEXT("Back on the road")); }
	else if (K == EKeys::C) Camera = (Camera + 1) % 3;
	else if (K == EKeys::X) Shift(1); else if (K == EKeys::Z) Shift(-1);
	else if (K == EKeys::F) { if (!Input->HasWheel()) Say(TEXT("Set up your controls first (B)")); else { Input->SetForceOn(!Input->ForceOn()); Say(Input->ForceOn() ? TEXT("Force feedback on") : TEXT("Force feedback off")); } }
	else if (K == EKeys::LeftBracket || K == EKeys::RightBracket) { Cfg.FfbGain = FMath::Clamp(Cfg.FfbGain + (K == EKeys::LeftBracket ? -.05f : .05f), .05f, 1.f); Keep(); Say(FString::Printf(TEXT("Force feedback %.0f%%"), Cfg.FfbGain * 100)); }
	else if (K == EKeys::Hyphen || K == EKeys::Equals) { Cfg.Volume = FMath::Clamp(Cfg.Volume + (K == EKeys::Hyphen ? -.1f : .1f), 0.f, 1.f); Keep(); Say(FString::Printf(TEXT("Volume %.0f%%"), Cfg.Volume * 100)); }
	else if (K == EKeys::Comma || K == EKeys::Period) { Cfg.FovDegrees = FMath::Clamp(Cfg.FovDegrees + (K == EKeys::Comma ? -2.f : 2.f), 20.f, 90.f); Keep(); Say(FString::Printf(TEXT("Field of view %.0f"), (float)Cfg.FovDegrees)); }
	else if (K == EKeys::G) { Cfg.AutoGearbox = !Cfg.AutoGearbox; { FScopeLock L(&Gate); Car->SetAuto(Cfg.AutoGearbox || AutoDrive); } Keep(); Say(Cfg.AutoGearbox ? TEXT("Automatic gearbox") : TEXT("Manual gearbox")); }
	else if (K == EKeys::K) { AutoDrive = !AutoDrive; { FScopeLock L(&Gate); Car->SetAuto(Cfg.AutoGearbox || AutoDrive); AutoSteer = Car->SteerPos; } Say(AutoDrive ? TEXT("Auto-drive on: the car drives itself") : TEXT("Auto-drive off")); }
	else if (K == EKeys::N) { Cfg.CoDriver = !Cfg.CoDriver; if (!Cfg.CoDriver && Sound) Sound->Say(nullptr); Keep(); Say(Cfg.CoDriver ? TEXT("Co-driver on") : TEXT("Co-driver off")); }
	else if (K == EKeys::J) { Cfg.Music = !Cfg.Music; Keep(); Say(Cfg.Music && Sound ? FString(TEXT("Radio  ")) + UTF8_TO_TCHAR(Sound->Tuner().Title().c_str()) : TEXT("Radio off")); }
	else if (K == EKeys::L && Sound) { Sound->Tuner().Tune(Sound->Tuner().Station() + 1); Cfg.Station = Sound->Tuner().Station(); Cfg.Music = true; Keep(); Say(FString(TEXT("Radio  ")) + UTF8_TO_TCHAR(Sound->Tuner().Title().c_str())); }
	else if (K == EKeys::I && Sound) { Sound->Tuner().NextTrack(); Cfg.Music = true; Say(FString(TEXT("Radio  ")) + UTF8_TO_TCHAR(Sound->Tuner().Title().c_str())); }
	else if (K == EKeys::Nine || K == EKeys::Zero) { Cfg.MusicVolume = FMath::Clamp(Cfg.MusicVolume + (K == EKeys::Nine ? -.1f : .1f), 0.f, 1.f); Keep(); Say(FString::Printf(TEXT("Radio volume %.0f%%"), Cfg.MusicVolume * 100)); }
	else if (K == EKeys::O) { Cfg.Computer = !Cfg.Computer; Keep(); Say(Cfg.Computer ? TEXT("Rally computer on") : TEXT("Rally computer off")); }
	else if (K == EKeys::T) { TelOn = !TelOn; Say(TelOn ? TEXT("Telemetry on") : TEXT("Telemetry off")); }
	else if (K == EKeys::B) { if (Mode != ERallyMode::Run) Input->StartSetup(); else Say(TEXT("Pause first (Esc), then B")); }
	else return false;
	return true;
}
