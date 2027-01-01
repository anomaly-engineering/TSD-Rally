#include "RallyEvent.h"
#include "RallySim.h"
#include "Async/Async.h"
#include "HAL/PlatformTime.h"
#include "Misc/CommandLine.h"
#include "Misc/DateTime.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

DEFINE_LOG_CATEGORY_STATIC(LogRallyEvent, Log, All);
using RStage = rally::Stage;
using EStep = rally::Weekend::Step;

namespace
{
const FLinearColor White(1, 1, 1, .95f), Dim(.68f, .72f, .78f, .9f), Soft(.80f, .83f, .87f, 1), Faint(.5f, .54f, .6f, .85f), Amber(1, .47f, .05f), Green(.16f, .80f, .36f), Red(1, .14f, .09f), Blue(.32f, .62f, 1), Ink(.012f, .014f, .018f), InkSoft(.035f, .022f, .008f, 1), Card(.014f, .019f, .028f, .84f), Tile(.060f, .074f, .096f, .95f);
const FLinearColor Metals[] = { FLinearColor(.30f, .33f, .38f), FLinearColor(.50f, .21f, .07f), FLinearColor(.62f, .66f, .70f), FLinearColor(1, .56f, .06f) };
FString Str(const char* S) { return UTF8_TO_TCHAR(S); }
FString Str(const std::string& S) { return UTF8_TO_TCHAR(S.c_str()); }
FString Points(double P) { return FString::Printf(TEXT("%.1f"), P); }
FString Nth(int32 N) { return FString::FromInt(N) + (N == 1 ? TEXT("st") : N == 2 ? TEXT("nd") : N == 3 ? TEXT("rd") : TEXT("th")); }
FString Km(double M) { return M > 0 ? FString::Printf(TEXT("%.1f km"), M / 1000) : FString(TEXT("...")); }
FString Under2(const rally::Outing& O) { return Str(O.Ground()) + TEXT(", ") + Str(O.Sky()).ToLower() + TEXT(", ") + Str(O.Light()).ToLower(); }
FString Day(int64 Unix)
{
	if (Unix <= 0) return TEXT("-"); static const TCHAR* const Names[] = { TEXT("Jan"), TEXT("Feb"), TEXT("Mar"), TEXT("Apr"), TEXT("May"), TEXT("Jun"), TEXT("Jul"), TEXT("Aug"), TEXT("Sep"), TEXT("Oct"), TEXT("Nov"), TEXT("Dec") };
	const FDateTime T = FDateTime::FromUnixTimestamp(Unix) + (FDateTime::Now() - FDateTime::UtcNow()); return FString::Printf(TEXT("%d %s %d"), T.GetDay(), Names[T.GetMonth() - 1], T.GetYear());
}
/// Small pictures of the weather and the light: sun, low sun or moon, and drops or flakes.
void LightIcon(const FRallyPen& P, int32 Hour, float X, float Y, float Z, FLinearColor C, FLinearColor Behind)
{
	const float Q = Z / 24; const FVector2D M(X + Z / 2, Y + Z / 2); auto Disc = [&](FVector2D At, float R, FLinearColor Col) { P.Plate(At.X - R * Q, At.Y - R * Q, 2 * R * Q, 2 * R * Q, R * Q, Col); };
	if (Hour == 2) { Disc(M, 9, C); Disc(M + FVector2D(4.6f, -3.4f) * Q, 7.6f, Behind); return; }
	const FVector2D At = Hour == 1 ? M + FVector2D(0, 3 * Q) : M; Disc(At, 5, C); for (int32 I = 0; I < 8; I++) { const float A = I * UE_PI / 4; const FVector2D D(FMath::Cos(A), FMath::Sin(A)); if (Hour == 1 && D.Y > .1f) continue; P.Line(At + D * 7.6f * Q, At + D * 10.8f * Q, FMath::Max(2 * Q, 1.5f), C); }
	if (Hour == 1) { P.Plate(X, At.Y + 1.5f * Q, Z, 8 * Q, 0, Behind); P.Line({ X + 1 * Q, At.Y + 3 * Q }, { X + 23 * Q, At.Y + 3 * Q }, FMath::Max(2 * Q, 1.5f), C); }
}
void SkyIcon(const FRallyPen& P, const rally::Outing& O, float X, float Y, float Z, FLinearColor C)
{
	if (O.Weather == 0) return; if (O.Map != 2) { P.Icon(FRallyPen::Rain, X, Y, Z, C); return; }
	const FVector2D M(X + Z / 2, Y + Z / 2); const float Q = Z / 24; for (int32 I = 0; I < 3; I++) { const float A = I * UE_PI / 3 + UE_PI / 6; const FVector2D D(FMath::Cos(A), FMath::Sin(A)); P.Line(M - D * 10 * Q, M + D * 10 * Q, FMath::Max(2 * Q, 1.5f), C); }
}
}

// ---- keeping it

FRallyEvent::FRallyEvent(FRallySim& InSim, bool bInTesting) : Sim(InSim), bTesting(bInTesting)
{
	// A test never sees the player's results: it has a file of its own, or none.
	FString File; if (!bTesting) File = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("results.json")); else FParse::Value(FCommandLine::Get(), TEXT("RallyEventFile="), File);
	if (!File.IsEmpty())
	{
		const rally::Book::Loaded L = Book.Load(*File); UE_LOG(LogRallyEvent, Display, TEXT("Results at %s: state %d, %d runs, weekend %d"), *File, (int32)L, (int32)Book.Recent.size(), Event() != nullptr);
		if (L == rally::Book::Loaded::Damaged) FileNote = TEXT("The results file was damaged. It was set aside, and a new one is being kept."); else if (L == rally::Book::Loaded::Unreadable) FileNote = TEXT("The results file cannot be read right now, so new results are not kept.");
	}
	else Book.ReadOnly = true;
	// The game ended in the middle of a stage without tidying up: the player's own choices come back.
	if (Book.Own.Lent) { GiveBack(); Sim.Cfg.Save(); }
	if (bTesting) { FString K; if (FParse::Value(FCommandLine::Get(), TEXT("RallyEventKeys="), K, false)) K.ParseIntoArray(Script, TEXT(",")); if (FParse::Value(FCommandLine::Get(), TEXT("RallyEventPage="), K)) { if (K == TEXT("results")) OpenResults(); else OpenWeekend(); } }
}
FRallyEvent::~FRallyEvent() { if (Sim.Event == this) Sim.Event = nullptr; GiveBack(); if (Saving.IsValid()) Saving.Wait(); }

void FRallyEvent::Save()
{
	if (Book.ReadOnly) return; FScopeLock L(&SaveGate); SaveNext = Book.ToJson(); if (bSaving) return; bSaving = true;
	Saving = Async(EAsyncExecution::ThreadPool, [this] { for (;;) { std::string Text; { FScopeLock G(&SaveGate); if (SaveNext.empty()) { bSaving = false; return; } Text.swap(SaveNext); } if (!Book.Write(Text)) UE_LOG(LogRallyEvent, Warning, TEXT("Results were not saved")); } });
}

/// A weekend stage or an old road has its own weather, speed and vehicle. The player's choices are kept aside meanwhile, in the file too.
void FRallyEvent::Lend()
{
	const auto& C = Sim.Cfg; if (!Book.Own.Lent) Book.Own = { true, C.Weather, C.Level, C.DamageLevel, C.Car, C.Drive, C.Hour }; if (OwnMap < 0) OwnMap = Sim.Map;
}
void FRallyEvent::GiveBack()
{
	if (!Book.Own.Lent) return; auto& C = Sim.Cfg; const rally::Book::Choices O = Book.Own; C.Weather = O.Weather; C.Level = O.Level; C.DamageLevel = O.Damage; C.Car = O.Car; C.Drive = O.Drive; SetHour(O.Hour); Book.Own = {}; Save();
}
/// The one place where the time of day is passed on: every stage that has one of its own goes through here, and so does giving the player's own choice back.
void FRallyEvent::SetHour(int32 To) { Sim.Cfg.Hour = To; }

// ---- what the simulation tells

void FRallyEvent::Loading() { if (bLoading) return; GiveBack(); Drill = EDrill::None; bBooked = bGoal = bWorn = false; }

void FRallyEvent::Fit(rally::Damage& Harm)
{
	rally::Weekend* E = Event(); if (Drill == EDrill::Again) Got = -1; if (Drill != EDrill::Weekend || !E) return;
	if (!bBooked && E->Begun) { E->Restart(); Save(); UE_LOG(LogRallyEvent, Display, TEXT("Stage %d starts again, %d restarts so far"), E->At() + 1, E->Restarts); }
	const int32 Serial = Harm.Serial; Harm = E->Harm; Harm.Serial = Serial + 1;      // a new serial tells the picture to look again
}

void FRallyEvent::Finished(const rally::Prize& P)
{
	const FRallyView V = Sim.View(); const bool bPaid = P.Why == rally::Prize::Paid && P.Controls > 0; if (bBooked || !Sim.Stage) return;
	rally::Result R; const auto& C = Sim.Cfg; R.Map = Sim.Map; R.Seed = Sim.Stage->Seed; R.Level = Sim.Stage->Pace; R.Weather = C.Weather; R.Hour = C.Hour; R.Car = C.Car; R.Style = C.Style; R.Drive = C.Drive; R.Points = P.Points; R.Time = V.LapTime; R.Controls = P.Controls; R.Spot = P.Spot; R.Medal = P.Medal;
	R.Date = FDateTime::UtcNow().ToUnixTimestamp(); R.Road = rally::RoadMark(*Sim.Stage); R.InWeekend = Drill == EDrill::Weekend;
	if (bPaid) { const bool bBest = Book.Add(R); UE_LOG(LogRallyEvent, Display, TEXT("Result: map %d road %d, %.1f points at %d controls, best %d"), R.Map, R.Seed, R.Points, R.Controls, bBest); if (Drill == EDrill::Again) Got = R.Points; }
	if (Drill == EDrill::Weekend && Event()) { if (bPaid) Event()->Finish(P, V.LapTime, V.Harm); else Event()->Retire((int32)Sim.Stage->Controls.size(), V.LapTime, V.Harm); Booked(); } else if (bPaid) Save();
}

/// A stage of the weekend is in the book; after the last one the prize is paid.
void FRallyEvent::Booked()
{
	rally::Weekend& E = *Event(); bBooked = true; const auto& R = E.Done.back(); UE_LOG(LogRallyEvent, Display, TEXT("Weekend stage %d: %.1f points (%.1f on the road, %d restarts, retired %d), place %d, total %.1f, damage %.2f"), E.At(), R.Points, R.Clean, R.Restarts, R.Retired, E.Place(), E.Total(), E.Harm.Total());
	if (E.Now == EStep::Over && !E.Paid)
	{
		E.Paid = true; const int32 Purse = E.Purse(); if (Purse > 0) { Sim.Cfg.Credits = (int32)FMath::Min((int64)Sim.Cfg.Credits + Purse, (int64)9999999); Book.Weekends++; if (Book.BestPlace == 0 || E.Place() < Book.BestPlace) Book.BestPlace = E.Place(); }
		UE_LOG(LogRallyEvent, Display, TEXT("Weekend over: place %d, prize %d, now %d credits"), E.Place(), Purse, (int32)Sim.Cfg.Credits); Sim.Cfg.Save();
	}
	Save();
}

void FRallyEvent::Retire()
{
	rally::Weekend* E = Event(); if (!E || Drill != EDrill::Weekend || bBooked) return; const FRallyView V = Sim.View(); E->Retire((int32)Sim.Stage->Controls.size(), V.LapTime, V.Harm); Booked(); Onward();
}

void FRallyEvent::Onward()
{
	Sim.bDone = false;
	if (Drill == EDrill::Weekend && bBooked) { Sim.Mode = ERallyMode::Menu; Open(EPage::Standings); }
	else if (Drill == EDrill::Again) { Sim.Mode = ERallyMode::Menu; Sim.Load(Sim.Map); Open(EPage::Results); }
}

FString FRallyEvent::FinishNote() const
{
	if (const rally::Weekend* E = Event(); E && Drill == EDrill::Weekend && bBooked && !E->Done.empty())
	{
		const auto& R = E->Done.back(); FString T = FString::Printf(TEXT("Stage %d of %d"), E->At(), (int32)E->Stages.size()); if (R.Restarts && !R.Retired) T += FString::Printf(TEXT(", %s points with %d restart%s"), *Points(R.Points), R.Restarts, R.Restarts > 1 ? TEXT("s") : TEXT("")); return T + FString::Printf(TEXT(", %s overall"), *Nth(E->Place()));
	}
	if (Drill == EDrill::Again && bGoal && Got >= 0) { const double D = Goal.Points - Got; return FMath::Abs(D) < .05 ? FString(TEXT("The same points as your best here")) : FString::Printf(TEXT("%s points %s than your best here"), *Points(FMath::Abs(D)), D > 0 ? TEXT("better") : TEXT("more")); }
	return FString();
}
FString FRallyEvent::FinishKeys() const { return Drill == EDrill::Weekend ? FString(TEXT("Enter: on to the standings")) : Drill == EDrill::Again ? FString::Printf(TEXT("Enter: back to the results      %s: try again"), *Sim.KeyName("restart")) : FString(); }
FString FRallyEvent::MenuValue() const { const rally::Weekend* E = Event(); return !E ? FString() : E->Last() ? FString(TEXT("Finished")) : FString::Printf(TEXT("Stage %d of %d"), E->At() + 1, (int32)E->Stages.size()); }

// ---- the pages

FRallyEvent::EPage FRallyEvent::Here() const
{
	if (Sim.bControls) return EPage::None; if (Sim.Mode == ERallyMode::Menu) return Page; return Sim.Mode == ERallyMode::Pause && !Sim.bDone && Drill == EDrill::Weekend ? EPage::Pause : EPage::None;
}
bool FRallyEvent::Shows() const { return Here() != EPage::None || (Drill != EDrill::None && Sim.Mode == ERallyMode::Run); }

void FRallyEvent::Open(EPage P) { Page = P; Row = Top = 0; Sure = -1; Note.Reset(); if (P == EPage::Service) { Picked.Reset(); Preview(); } }
void FRallyEvent::NewDraft(int32 Seed) { Draft = rally::Weekend::Plan(Seed, Length, Speed); Measure(Draft); }
void FRallyEvent::OpenWeekend()
{
	Open(EPage::Plan); if (Event()) { Measure(*Event()); return; } int32 Seed = 0; if (bTesting) FParse::Value(FCommandLine::Get(), TEXT("RallySeed="), Seed); Speed = Sim.Cfg.Level; NewDraft(Seed > 0 ? Seed : FMath::RandRange(1, 1 << 28));
}
void FRallyEvent::OpenResults() { Open(EPage::Results); bRecent = false; Row = Book.Bests.empty() ? 0 : 1; Note = FileNote; }
void FRallyEvent::Leave() { Page = EPage::None; Sim.Row = 0; if (Drill != EDrill::None || bWorn) Sim.Load(OwnMap >= 0 ? OwnMap : Sim.Map); OwnMap = -1; }

/// Roads are built on other threads, only to see how long they are.
void FRallyEvent::Measure(rally::Weekend& E)
{
	Survey = MakeShared<FSurvey, ESPMode::ThreadSafe>(); for (size_t I = 0; I < E.Stages.size(); I++) if (const rally::Outing O = E.Stages[I]; O.Length <= 0)
		Async(EAsyncExecution::ThreadPool, [S = Survey, O, I, Level = E.Level] { const auto St = RStage::Make(O.Map, O.Seed, Level, O.Wet()); S->Metres[I] = (int32)(St->FinishS - St->StartS); });
}
void FRallyEvent::Measured(rally::Weekend& E) { if (Survey) for (size_t I = 0; I < E.Stages.size(); I++) if (E.Stages[I].Length <= 0 && Survey->Metres[I] > 0) E.Stages[I].Length = Survey->Metres[I]; }

void FRallyEvent::Launch()
{
	rally::Weekend& E = *Event(); if (E.Now != EStep::Drive || E.Last()) return; const rally::Outing O = E.Stages[E.At()]; auto& C = Sim.Cfg;
	Lend(); C.Weather = O.Weather; C.Level = E.Level; C.DamageLevel = E.Harm.Mode; C.Car = E.Kind; C.Drive = E.Drive; SetHour(O.Hour); if (!Sim.bPayAll) Sim.AutoDrive = false;
	Page = EPage::None; Drill = EDrill::Weekend; bBooked = bGoal = bWorn = false; bLoading = true; Sim.Play(O.Map, O.Seed); bLoading = false; E.Stages[E.At()].Length = Sim.Stage->FinishS - Sim.Stage->StartS; Save();
}

void FRallyEvent::DriveAgain(const rally::Result& Of)
{
	const rally::Result R = Of; const auto St = RStage::Make(R.Map, R.Seed, R.Level, R.Wet());
	if (Book.Check(R.Map, R.Seed, R.Level, R.Wet(), rally::RoadMark(*St))) Save();
	if (rally::RoadMark(*St) != R.Road) { Note = TEXT("A newer version of the game builds this road differently, so it cannot be driven again."); return; }
	const rally::Result* Top2 = Book.ToBeat(R); Lend(); auto& C = Sim.Cfg; C.Weather = R.Weather; C.Level = R.Level; SetHour(R.Hour); Goal = Top2 ? *Top2 : R; bGoal = true; Got = -1;
	Page = EPage::None; Drill = EDrill::Again; bBooked = bWorn = false; bLoading = true; Sim.Play(R.Map, R.Seed); bLoading = false; Save(); Sim.Say(FString::Printf(TEXT("%s points to beat"), *Points(Goal.Points)));
}

/// The car in the picture as it would leave the service.
void FRallyEvent::Preview()
{
	const rally::Weekend* E = Event(); if (!E || Sim.Cfg.Car != E->Kind) return; rally::Damage D = E->Harm; for (const int32 J : Picked) rally::Weekend::Mend(D, (rally::Job::What)J); Sim.Mend(D); bWorn = true;
}

TArray<FRallyEvent::FButton> FRallyEvent::Buttons() const
{
	TArray<FButton> L; auto Add = [&L](EDo Do, const FString& Name, int32 Icon, const FString& Value = FString(), bool bArrows = false, int32 I = 0) { L.Add({ Do, Name, Value, bArrows, Icon, I }); }; const rally::Weekend* E = Event(); using P = FRallyPen;
	switch (Here())
	{
	case EPage::Plan:
		if (!E)
		{
			Add(DoStart, TEXT("Start the weekend"), P::Play); Add(DoLength, TEXT("Length"), P::Pin, FString::Printf(TEXT("%d stages"), Length), true);
			Add(DoOther, TEXT("Another weekend"), P::Again); Add(DoSpeed, TEXT("Average speed"), P::Speed, Str(rally::Tsd::Paces[Speed].Name), true);
 Add(DoLeave, TEXT("Main menu"), P::Home); break;
		}
		Add(DoGo, E->Now == EStep::Over ? FString(TEXT("See the result")) : E->Now == EStep::Service ? FString(TEXT("On to the service")) : E->Now == EStep::Standings ? FString(TEXT("On to the standings")) : FString::Printf(TEXT("Drive stage %d"), E->At() + 1), P::Play);
		if (E->Now != EStep::Over) Add(DoGiveUp, TEXT("Give up this weekend"), P::Quit); Add(DoLeave, TEXT("Main menu"), P::Home); break;
	case EPage::Standings: if (!E) break; if (E->Now == EStep::Over) Add(DoOnward, TEXT("Finish the weekend"), P::Tick); else { const bool bJobs = !E->Jobs().empty(); Add(DoOnward, bJobs ? FString(TEXT("On to the service")) : FString::Printf(TEXT("Drive stage %d"), E->At() + 1), bJobs ? P::Wheel : P::Play); Add(DoLeave, TEXT("Main menu"), P::Home); } break;
	case EPage::Service: if (!E) break; for (const rally::Job& J : E->Jobs()) Add(DoJob, Str(J.Name), P::Wheel, Str(J.State), false, J.Do * 100 + J.Minutes); Add(DoServed, FString::Printf(TEXT("Done, drive stage %d"), E->At() + 1), P::Play); Add(DoLeave, TEXT("Main menu"), P::Home); break;
	case EPage::Results: Add(DoTab, TEXT("Show"), P::Pin); for (size_t I = 0; I < List().size(); I++) Add(DoEntry, FString(), P::Pin, FString(), false, (int32)I); Add(DoLeave, TEXT("Main menu"), P::Home); break;
	case EPage::Pause:
		if (bBooked) { Add(DoOnward, TEXT("On to the standings"), P::Play); Add(DoControls, TEXT("Controls and options"), P::Wheel); break; }
		if (!E) break; Add(DoCarryOn, TEXT("Carry on"), P::Play); Add(DoReset, TEXT("Put car back on the road"), P::Pin); Add(DoRestart, TEXT("Restart stage"), P::Again, E->Begun ? FString::Printf(TEXT("+%.0f points"), rally::Weekend::Again) : FString(TEXT("free")));
		Add(DoRetire, TEXT("Retire from this stage"), P::Quit, FString::Printf(TEXT("%.0f points"), rally::Weekend::Retired((int32)Sim.Stage->Controls.size()))); Add(DoControls, TEXT("Controls and options"), P::Wheel); Add(DoLeave, TEXT("Main menu"), P::Home, E->Begun ? TEXT("counts as a restart") : TEXT("")); Add(DoQuit, TEXT("Quit game"), P::Quit, E->Begun ? TEXT("counts as a restart") : TEXT("")); break;
	default: break;
	}
	return L;
}

void FRallyEvent::Press()
{
	const TArray<FButton> All = Buttons(); if (!All.IsValidIndex(Row)) return; const FButton B = All[Row]; rally::Weekend* E = Event(); const bool bSure = Sure == Row; Sure = -1; const FString Had = Note; Note.Reset();
	switch (B.Do)
	{
	case DoStart: Measured(Draft); Book.Event = std::make_unique<rally::Weekend>(Draft); Event()->Kind = Sim.Cfg.Car; Event()->Drive = Sim.Cfg.Drive; Event()->Harm.Mode = Sim.Cfg.DamageLevel; UE_LOG(LogRallyEvent, Display, TEXT("Weekend %d: %d stages, speed %d"), Draft.Seed, (int32)Draft.Stages.size(), Draft.Level); Launch(); break;
	case DoLength: case DoSpeed: case DoTab: Turn(1); break;
	case DoOther: NewDraft(Draft.Seed % (1 << 28) + 1 + (bTesting ? 0 : FMath::RandRange(0, 1 << 20))); break;
	case DoGo: if (!E) break; if (E->Now == EStep::Drive) Launch(); else Open(E->Now == EStep::Service ? EPage::Service : EPage::Standings); break;
	case DoGiveUp: if (!bSure) { Sure = Row; Note = TEXT("The weekend is lost then, and there is no prize. Press Enter or click again to give up."); break; } Book.Event.reset(); Save(); OpenWeekend(); break;
	case DoLeave: Sim.Mode = ERallyMode::Menu; Leave(); break;
	case DoOnward:
		if (Here() == EPage::Pause) { Onward(); break; } if (!E) break; if (E->Now == EStep::Over) { Book.Event.reset(); Save(); Leave(); break; }
		E->Onward(); Save(); if (E->Now == EStep::Service) Open(EPage::Service); else Launch(); break;
	case DoJob:
	{
		const int32 What = B.I / 100, Needs = B.I % 100; int32 Left = rally::Weekend::ServiceTime; for (const FButton& Q : All) if (Q.Do == DoJob && Picked.Contains(Q.I / 100)) Left -= Q.I % 100;
		if (Picked.Contains(What)) Picked.Remove(What); else if (Needs <= Left) Picked.Add(What); else { Note = FString::Printf(TEXT("Not enough time: this takes %d minutes and %d are left."), Needs, Left); break; } Preview(); break;
	}
	case DoServed: { if (!E) break; std::vector<rally::Job::What> Do; for (const int32 J : Picked) Do.push_back((rally::Job::What)J); E->Serve(Do); Save(); Launch(); break; }
	case DoEntry: if (B.I < (int32)List().size()) DriveAgain(List()[B.I]); break;
	case DoCarryOn: Sim.Mode = ERallyMode::Run; break;
	case DoReset: Sim.Act("reset"); break;
	case DoRestart: Sim.Restart(); Sim.Mode = ERallyMode::Run; break;
	case DoRetire: if (!bSure) { Sure = Row; Note = TEXT("You cannot drive this stage again then. Press Enter or click again to retire."); break; } Retire(); break;
	case DoControls: Sim.OpenControls(true); break;
	case DoQuit: Sim.bQuit = true; break;
	}
}

void FRallyEvent::Turn(int32 Dir)
{
	const TArray<FButton> All = Buttons(); if (!All.IsValidIndex(Row)) return; Sure = -1; Note.Reset();
	switch (All[Row].Do)
	{
	case DoLength: { const int32 N = rally::Weekend::Longest - rally::Weekend::Shortest + 1; Length = rally::Weekend::Shortest + ((Length - rally::Weekend::Shortest + Dir) % N + N) % N; NewDraft(Draft.Seed); break; }
	case DoSpeed: Speed = ((Speed + Dir) % rally::Tsd::Levels + rally::Tsd::Levels) % rally::Tsd::Levels; NewDraft(Draft.Seed); break;
	case DoTab: bRecent = !bRecent; Top = 0; break;
	case DoJob: Press(); break;
	default: break;
	}
}
void FRallyEvent::Back() { if (Here() == EPage::Pause) { if (bBooked) Onward(); else Sim.Mode = ERallyMode::Run; return; } Leave(); }

bool FRallyEvent::Key(const FKey& K)
{
	if (Here() == EPage::None) { if (Sim.bControls || K != EKeys::Enter || Sim.Mode != ERallyMode::Run || Drill == EDrill::None || !(bBooked || Sim.View().Finished)) return false; Onward(); return true; }
	const int32 N = Buttons().Num(); if (!N) { Leave(); return true; }
	if (K == EKeys::Up || K == EKeys::Down) { Row = (FMath::Min(Row, N - 1) + (K == EKeys::Up ? N - 1 : 1)) % N; Sure = -1; Note.Reset(); return true; }
	if (Here() == EPage::Results && (K == EKeys::PageUp || K == EKeys::PageDown)) { Row = FMath::Clamp(Row + (K == EKeys::PageUp ? -9 : 9), 0, N - 1); Note.Reset(); return true; }
	if (K == EKeys::Left || K == EKeys::Right) { Turn(K == EKeys::Left ? -1 : 1); return true; } if (K == EKeys::Enter) { Press(); return true; } if (K == EKeys::Escape) { Back(); return true; } return false;
}

bool FRallyEvent::Act(const std::string& Id)
{
	const EPage Now = Here(); if (Now != EPage::None && Now != EPage::Pause) { for (const char* Ok : { "radio", "station", "track", "musicdown", "musicup", "voldown", "volup", "ffb", "ffbdown", "ffbup", "telemetry", "setup" }) if (Id == Ok) return false; return true; }
	if (Drill != EDrill::Weekend || !Event()) return false;
	if (Id == "autodrive" && !Sim.bPayAll) { Sim.Say(TEXT("No auto-drive in a rally weekend")); return true; }
	if (bBooked && (Id == "restart" || Id == "pause")) { Onward(); return true; }
	// Easily hit by accident, and here it costs something.
	if (Id == "restart" && Event()->Begun) { const double T = FPlatformTime::Seconds(); if (T - SureAt < 4) { SureAt = -100; return false; } SureAt = T; Sim.Say(FString::Printf(TEXT("A restart costs %.0f points. Press again to do it"), rally::Weekend::Again)); return true; }
	return false;
}

bool FRallyEvent::Click(FName Box)
{
	if (Here() == EPage::None) return false; if (Box.GetPlainNameString() != TEXT("Ev")) return true; const int32 N = Box.GetNumber() - 1; const TArray<FButton> All = Buttons(); if (!All.IsValidIndex(N / 4)) return true;
	if (Row != N / 4) { Sure = -1; Note.Reset(); } Row = N / 4; if (N % 4) Turn(N % 4 == 1 ? -1 : 1); else if (!All[Row].bArrows) Press(); return true;
}

void FRallyEvent::Tick(float Dt)
{
	if (rally::Weekend* E = Event()) { Measured(*E); if (Drill == EDrill::Weekend && !bBooked && !E->Begun && Sim.Mode == ERallyMode::Run && !Sim.bHold && Sim.Where() > Sim.Stage->StartS) { E->Begun = true; Save(); } } else if (Page == EPage::Plan) Measured(Draft);
	static EPage Was = EPage::None; if (const EPage Now = Here(); Now != Was) { Was = Now; if (Now == EPage::Pause) { Row = 0; Sure = -1; Note.Reset(); } }
	if (Script.Num()) Play(Dt);
}

/// For checking from the command line (-RallyEventKeys=): keys one after the other, and Wait:seconds, Shot:name, Finish (waits until the stage is over), Smash:speed, Jump:metres, Row:number, Click:box (four for each button: itself, left, right), Quit.
void FRallyEvent::Play(float Dt)
{
	if (Sim.bHold || (ScriptWait += Dt) < .7f) return; FString K = Script[0], Arg; K.Split(TEXT(":"), &K, &Arg); const double V = FCString::Atod(*Arg);
	if (K == TEXT("Finish")) { const FRallyView S = Sim.View(); if (!S.Finished || FMath::Abs(S.Speed) > 4) { if (ScriptWait > 1500) { UE_LOG(LogRallyEvent, Error, TEXT("Script: the stage did not finish")); FPlatformMisc::RequestExit(false); } return; } }
	if (K == TEXT("Wait") && ScriptWait < V) return; ScriptWait = 0; Script.RemoveAt(0);
	if (K == TEXT("Quit")) { FPlatformMisc::RequestExit(false); return; } if (K == TEXT("Smash")) Sim.Smash((float)V); else if (K == TEXT("Jump")) Sim.Jump(Sim.Stage->FinishS + V); else if (K == TEXT("Row")) Row = (int32)V; else if (K == TEXT("Click")) Click(FName(TEXT("Ev"), (int32)V + 1));
	else if (K == TEXT("Shot")) FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Shots") / Arg + TEXT(".png"), true, false); else if (K != TEXT("Wait") && K != TEXT("Finish")) Sim.Key(FKey(*K));
	const TArray<FButton> All = Buttons(); const FRallyView S = Sim.View(); UE_LOG(LogRallyEvent, Display, TEXT("Script %s %s: page %d, mode %d, row %d <%s> <%s>, drill %d, note <%s>, says <%s>, at %.2f m, damage %.3f, leg %d %.2f, %.2f km/h"), *K, *Arg, (int32)Here(), (int32)Sim.Mode.load(), Row, All.IsValidIndex(Row) ? *All[Row].Name : TEXT(""), All.IsValidIndex(Row) ? *All[Row].Value : TEXT(""), (int32)Drill, *Note, *Sim.Toast, S.S, S.Harm.Total(), (int32)S.Leg, S.Count, S.Speed);
}

// ---- drawn

FString FRallyEvent::Help() const
{
	if (!Note.IsEmpty()) return Note; const TArray<FButton> All = Buttons(); if (!All.IsValidIndex(Row)) return FString(); const rally::Weekend* E = Event();
	switch (All[Row].Do)
	{
	case DoStart: return FString::Printf(TEXT("You drive your %s all weekend. Its damage stays on the car from stage to stage."), *Str(rally::CarSpec::All()[Sim.Cfg.Car].Name));
	case DoLength: return TEXT("A stage takes about 4 to 8 minutes. You can stop after any of them and go on another day.");
	case DoSpeed: return TEXT("Faster averages are harder for you and for the rivals, and the prize is bigger.");
	case DoOther: return TEXT("Plans a different weekend with new roads.");
	case DoGo: return E && E->Begun ? FString::Printf(TEXT("You left this stage half-way. Starting it again costs %.0f points."), rally::Weekend::Again) : FString(TEXT("Everything is saved: you go on where you stopped."));
	case DoGiveUp: return TEXT("Ends this weekend without a prize, so that you can plan another.");
	case DoJob: return Picked.Contains(All[Row].I / 100) ? TEXT("Enter takes this job off the list again.") : TEXT("Enter puts this job on the list. Time that is left over does nothing.");
	case DoServed: return TEXT("What is not on the list stays broken.");
	case DoTab: return bRecent ? TEXT("Left and Right: your best results.") : TEXT("Left and Right: your last 200 results.");
	case DoEntry:
	{
		if (All[Row].I >= (int32)List().size()) return FString(); const rally::Result& R = List()[All[Row].I]; if (R.Gone) return TEXT("A newer version of the game builds this road differently, so it cannot be driven again."); const rally::Result* B = Book.ToBeat(R);
		return FString::Printf(TEXT("Driven with the %s%s. Enter: drive this exact stage again and beat %s points."), *Str(rally::CarSpec::All()[R.Car].Name), R.InWeekend ? TEXT(" in a rally weekend") : TEXT(""), *Points(B ? B->Points : R.Points));
	}
	case DoRestart: return TEXT("The car goes back to the start, with the damage it had there.");
	case DoRetire: return TEXT("The stage is over for you, with this many points. The weekend goes on.");
	case DoLeave: return Here() == EPage::Pause || !E ? FString() : FString(TEXT("The weekend is saved. You can go on with it later."));
	default: return FString();
	}
}

void FRallyEvent::Under(const FRallyPen& P, float X, float Y) const { P.Text(Help(), X + 4 * P.U, Y, 27, Note.IsEmpty() ? Dim : Amber, 0, FRallyPen::Plain); }

void FRallyEvent::Button(const FRallyPen& P, const TArray<FButton>& All, int32 I, float X, float Y, float Wd, float Ht)
{
	if (!All.IsValidIndex(I)) return; const FButton& B = All[I]; const float U = P.U, In = 8 * U, Z = Ht - 2 * In, Cy = Y + Ht / 2, Right = X + Wd - 20 * U; if (P.Over(X, Y, Wd, Ht) && Row != I) { Row = I; Sure = -1; Note.Reset(); }
	const bool On = I == Row; P.Plate(X, Y, Wd, Ht, 14 * U, On ? Amber : Card); P.Plate(X + In, Y + In, Z, Z, 10 * U, On ? FLinearColor(1, .72f, .30f, .75f) : Tile); P.Icon(B.Icon, X + In + Z * .2f, Y + In + Z * .2f, Z * .6f, On ? Ink : Amber); P.TextM(B.Name, X + Ht + 12 * U, Cy, 30, On ? Ink : White);
	if (B.bArrows)
	{
		auto Arrow = [&](float Cx, float D) { P.Line({ Cx - D * 4 * U, Cy - 8 * U }, { Cx + D * 4 * U, Cy }, 3.4f * U, On ? Ink : Dim); P.Line({ Cx - D * 4 * U, Cy + 8 * U }, { Cx + D * 4 * U, Cy }, 3.4f * U, On ? Ink : Dim); };
		const float Tw = 190 * U, Lx = Right - 34 * U - Tw; Arrow(Right - 6 * U, 1); Arrow(Lx - 20 * U, -1); P.TextM(B.Value, Lx + Tw / 2, Cy, 30, On ? Ink : Soft, .5f); P.Hit(I * 4 + 1, Lx - 44 * U, Y, 48 * U, Ht, 1); P.Hit(I * 4 + 2, Lx + 4 * U, Y, X + Wd - Lx - 4 * U, Ht, 1);
	}
	else if (!B.Value.IsEmpty()) P.TextM(B.Value, Right, Cy, 27, On ? Ink : Soft, 1); P.Hit(I * 4, X, Y, Wd, Ht, 0);
}

void FRallyEvent::DrawPlan(const FRallyPen& P, const TArray<FButton>& All)
{
	const float U = P.U, X = 90 * U, Wd = 1060 * U; const rally::Weekend& E = Event() ? *Event() : Draft; P.Shade(2400 * U, .92f); P.Head(TEXT("RALLY WEEKEND"), X, 34 * U); P.Text(Str(E.Name), X, 156 * U, 42, White); P.Text(Str(E.Blurb), X, 206 * U, 27, Dim, 0, FRallyPen::Plain);
	if (Event()) { if (E.At() > 0) P.Text(Nth(E.Place()) + TEXT(" with ") + Points(E.Total()) + TEXT(" points"), X + Wd, 162 * U, 34, Amber, 1); } else P.Text(FString::Printf(TEXT("%s credits for winning"), *FString::FormatAsNumber(rally::Weekend::Pays(1, E.Level, (int32)E.Stages.size(), (int32)E.Stages.size()))), X + Wd, 162 * U, 32, Amber, 1);
	float Y = 252 * U; const float Rh = 64 * U;
	for (int32 I = 0; I < (int32)E.Stages.size(); I++, Y += Rh + 7 * U)
	{
		const rally::Outing& O = E.Stages[I]; const bool bDone = I < E.At(), bNext = I == E.At() && Event(); const float Cy = Y + Rh / 2; P.Plate(X, Y, Wd, Rh, 14 * U, Card); if (bNext) P.Rim(X, Y, Wd, Rh, 14 * U, 3 * U, Amber);
		P.Plate(X + 9 * U, Y + 9 * U, Rh - 18 * U, Rh - 18 * U, 10 * U, bNext ? Amber : Tile); P.TextM(FString::FromInt(I + 1), X + Rh / 2, Cy, 30, bNext ? Ink : bDone ? Dim : White, .5f); P.TextM(Str(RStage::MapName(O.Map)), X + 82 * U, Cy, 31, bDone ? Dim : White); P.TextM(Str(O.Ground()), X + 290 * U, Cy, 27, Soft, 0, FRallyPen::Plain);
		SkyIcon(P, O, X + 502 * U, Cy - 15 * U, 30 * U, Blue); P.TextM(Str(O.Sky()), X + 542 * U, Cy, 27, Soft, 0, FRallyPen::Plain); LightIcon(P, O.Hour, X + 668 * U, Cy - 15 * U, 30 * U, O.Hour == 2 ? Soft : Amber, FLinearColor(.020f, .026f, .037f)); P.TextM(Str(O.Light()), X + 710 * U, Cy, 27, Soft, 0, FRallyPen::Plain);
		P.TextM(Km(O.Length), X + 880 * U, Cy, 28, Soft, 1); if (bDone) { const auto& R = E.Done[I]; P.TextM(R.Retired ? FString(TEXT("Retired")) : Points(R.Points) + TEXT(" pts"), X + Wd - 20 * U, Cy, 30, R.Retired ? Dim : White, 1); } else if (bNext) P.TextM(TEXT("Next"), X + Wd - 20 * U, Cy, 28, Amber, 1);
	}
	Y += 10 * U; const float Ht = 58 * U, Gap = 8 * U, Half = (Wd - Gap) / 2;
	if (Event()) { for (int32 I = 0; I < All.Num(); I++, Y += Ht + Gap) Button(P, All, I, X, Y, Half, Ht); }
	else { for (int32 I = 0; I < All.Num(); I++) Button(P, All, I, X + (I & 1) * (Half + Gap), Y + I / 2 * (Ht + Gap), Half, Ht); Y += (All.Num() + 1) / 2 * (Ht + Gap); }
	Under(P, X, Y + 6 * U); P.Text(FString::Printf(TEXT("Fewest points win. A restart costs %.0f points and takes back the damage of that try."), rally::Weekend::Again), X + 4 * U, Y + 46 * U, 24, Faint, 0, FRallyPen::Plain);
	P.Text(FString::Printf(TEXT("Retiring from a stage costs %.0f points for each of its controls. No stage ever costs more than that."), rally::Weekend::Missed), X + 4 * U, Y + 78 * U, 24, Faint, 0, FRallyPen::Plain); P.Keys(X, TEXT("Select"), TEXT("Main menu"));
}

void FRallyEvent::DrawStandings(const FRallyPen& P, const TArray<FButton>& All)
{
	const rally::Weekend* E = Event(); if (!E || E->Done.empty()) return; const float U = P.U, X = 90 * U, Wd = FMath::Min(1480 * U, P.W - 2 * X); const bool bOver = E->Now == EStep::Over; const int32 N = (int32)E->Stages.size(), Did = E->At(); P.Shade(FMath::Max(P.W, 2600 * U), .92f);
	P.Head(bOver ? TEXT("FINAL RESULT") : TEXT("STANDINGS"), X, 34 * U); P.Text(Str(E->Name) + (bOver ? FString() : FString::Printf(TEXT(", after stage %d of %d"), Did, N)), X, 158 * U, 32, Soft);
	float Y = 212 * U; const float Rh = 56 * U, Cw = 92 * U, Tx = X + Wd - 24 * U, S0 = Tx - 120 * U - (N - 1) * Cw, Nx = X + 150 * U, Bx = X + 420 * U; for (int32 I = 0; I < N; I++) P.Text(FString::Printf(TEXT("Stage %d"), I + 1), S0 + I * Cw, Y, 23, I == Did - 1 ? Soft : Faint, 1, FRallyPen::Plain); P.Text(TEXT("Total"), Tx, Y, 23, Soft, 1, FRallyPen::Plain); Y += 34 * U;
	for (const auto& R : E->Table())
	{
		const bool bMe = R.Crew < 0; const float Cy = Y + Rh / 2; P.Plate(X, Y, Wd, Rh, 12 * U, bMe ? Amber : Card); const FLinearColor C = bMe ? Ink : White, C2 = bMe ? InkSoft : Dim; P.TextM(FString::FromInt(R.Place), X + 38 * U, Cy, 36, C, .5f, FRallyPen::Title);
		if (R.Was && R.Was != R.Place) { const float D = R.Was > R.Place ? -1 : 1, Ax = X + 82 * U; P.Tri({ Ax - 9 * U, Cy - D * 7 * U }, { Ax + 9 * U, Cy - D * 7 * U }, { Ax, Cy + D * 8 * U }, bMe ? Ink : D < 0 ? Green : Red); P.TextM(FString::FromInt(FMath::Abs(R.Was - R.Place)), Ax + 17 * U, Cy, 25, C2); }
		P.TextM(bMe ? FString(TEXT("You")) : Str(rally::Crew::All[R.Crew].Name), Nx, Cy, 30, C); const float Room = S0 - Cw + 6 * U - Bx; if (!bMe && Room > 120 * U) P.Snug(Str(rally::Crew::All[R.Crew].Nature), Room, Bx, Cy, 24, C2, 0, FRallyPen::Plain);
		for (int32 I = 0; I < N; I++) { const double V = I >= Did ? -1 : bMe ? E->Done[I].Points : E->Done[I].Rivals[R.Crew]; P.TextM(V < 0 ? FString(TEXT("-")) : Points(V), S0 + I * Cw, Cy, 27, I == Did - 1 && !bOver ? C : C2, 1); } P.TextM(Points(R.Total), Tx, Cy, 33, C, 1); Y += Rh + 6 * U;
	}
	Y += 8 * U; const auto& Mine = E->Done.back(); const float Bh = 96 * U; P.Plate(X, Y, Wd, Bh, 14 * U, Card);
	if (bOver)
	{
		const int32 Pays = E->Purse(); P.Text(FString::Printf(TEXT("You finished %s"), *Nth(E->Place())), X + 28 * U, Y + 10 * U, 56, White, 0, FRallyPen::Title); const FString T = Pays > 0 ? FString::Printf(TEXT("+%s credits"), *FString::FormatAsNumber(Pays)) : FString(TEXT("No prize without a finished stage")); const float Tw = P.Wide(T, 44); P.Text(T, X + Wd - 28 * U, Y + 20 * U, 44, Amber, 1); P.Icon(FRallyPen::Coin, X + Wd - Tw - 88 * U, Y + 26 * U, 44 * U, Amber);
	}
	else
	{
		P.Text(Mine.Retired ? FString::Printf(TEXT("You retired from this stage: %s points for %d controls."), *Points(Mine.Points), Mine.Controls) : FString::Printf(TEXT("Your stage: %s points, %d of %d controls spot on."), *Points(Mine.Points), Mine.Spot, Mine.Controls) + (Mine.Restarts ? FString::Printf(TEXT(" %d restart%s included, %s on the road."), Mine.Restarts, Mine.Restarts > 1 ? TEXT("s") : TEXT(""), *Points(Mine.Clean)) : FString()), X + 24 * U, Y + 12 * U, 29, White);
		const rally::Outing& O = E->Stages[Did]; P.Text(FString::Printf(TEXT("Next: %s, %s."), *Str(RStage::MapName(O.Map)), *Under2(O).ToLower()), X + 24 * U, Y + 52 * U, 27, Dim, 0, FRallyPen::Plain);
	}
	Y += Bh + 12 * U; for (int32 I = 0; I < All.Num(); I++) Button(P, All, I, X + I * 468 * U, Y, 460 * U, 60 * U); Under(P, X, Y + 68 * U); P.Keys(X, TEXT("Select"), TEXT("Main menu"));
}

void FRallyEvent::DrawService(const FRallyPen& P, const TArray<FButton>& All)
{
	const rally::Weekend* E = Event(); if (!E || E->Last()) return; const float U = P.U, X = 90 * U, Wd = 880 * U; P.Shade(2100 * U, .92f); P.Head(TEXT("SERVICE"), X, 34 * U); const rally::Outing& O = E->Stages[E->At()];
	P.Text(FString::Printf(TEXT("Next: stage %d, %s, %s"), E->At() + 1, *Str(RStage::MapName(O.Map)), *Under2(O).ToLower()), X, 158 * U, 29, Soft); int32 Used = 0; for (const FButton& B : All) if (B.Do == DoJob && Picked.Contains(B.I / 100)) Used += B.I % 100;
	const int32 Time = rally::Weekend::ServiceTime, Left = Time - Used; P.Text(FString::Printf(TEXT("%d of %d minutes left"), Left, Time), X + Wd, 62 * U, 40, Left ? White : Amber, 1); const float By = 208 * U, Gap = 4 * U, Cw = (Wd - Gap * (Time - 1)) / Time; for (int32 I = 0; I < Time; I++) P.Plate(X + I * (Cw + Gap), By, Cw, 20 * U, 5 * U, I < Used ? Amber : Tile);
	float Y = 250 * U; const float Rh = 62 * U; int32 I = 0;
	for (; I < All.Num() && All[I].Do == DoJob; I++, Y += Rh + 7 * U)
	{
		if (P.Over(X, Y, Wd, Rh) && Row != I) { Row = I; Note.Reset(); } const FButton& B = All[I]; const bool On = I == Row, bPick = Picked.Contains(B.I / 100), bCan = bPick || B.I % 100 <= Left; const float Cy = Y + Rh / 2, Z = 34 * U; P.Plate(X, Y, Wd, Rh, 14 * U, Card); if (On) P.Rim(X, Y, Wd, Rh, 14 * U, 3 * U, Amber);
		P.Plate(X + 16 * U, Cy - Z / 2, Z, Z, 8 * U, bPick ? Green : Tile); if (bPick) P.Icon(FRallyPen::Tick, X + 21 * U, Cy - 12 * U, 24 * U, Ink); else P.Rim(X + 16 * U, Cy - Z / 2, Z, Z, 8 * U, 2 * U, FLinearColor(1, 1, 1, .25f));
		P.TextM(B.Name, X + 70 * U, Cy, 30, bCan ? White : Dim); P.TextM(bPick ? FString(TEXT("will be mended")) : B.Value, X + Wd - 150 * U, Cy, 26, bPick ? Green : Dim, 1, FRallyPen::Plain); P.TextM(FString::Printf(TEXT("%d min"), B.I % 100), X + Wd - 22 * U, Cy, 30, bCan ? Soft : Red, 1); P.Hit(I * 4, X, Y, Wd, Rh, 0);
	}
	Y += 8 * U; for (int32 J = 0; I < All.Num(); I++, J++) Button(P, All, I, X + J * 444 * U, Y, 436 * U, 60 * U); Y += 72 * U; Under(P, X, Y); P.Text(E->Harm.Mode == rally::Damage::Real ? TEXT("Always free: water, a radiator patch, old tyres for flat ones, and the worst bends straightened.") : TEXT("Your damage setting is for looks only, so the car drives as new either way."), X + 4 * U, Y + 42 * U, 24, Faint, 0, FRallyPen::Plain); P.Keys(X, TEXT("Select"), TEXT("Main menu"));
}

void FRallyEvent::DrawResults(const FRallyPen& P, const TArray<FButton>& All)
{
	const float U = P.U, X = 90 * U, Wd = FMath::Min(1480 * U, P.W - 2 * X); P.Shade(FMath::Max(P.W, 2600 * U), .92f); P.Head(TEXT("RESULTS"), X, 34 * U); if (Book.Weekends) P.Text(FString::Printf(TEXT("Rally weekends finished: %d. Best place: %s"), Book.Weekends, *Nth(Book.BestPlace)), X + Wd, 106 * U, 29, Soft, 1);
	float Y = 166 * U; { const float Ch = 54 * U, Cw = 330 * U; P.Plate(X, Y, 2 * Cw + 12 * U, Ch, 14 * U, Card); if (Row == 0) P.Rim(X, Y, 2 * Cw + 12 * U, Ch, 14 * U, 3 * U, Amber); for (int32 J = 0; J < 2; J++) { const bool Now = (J == 1) == bRecent; const float Cx = X + 6 * U + J * Cw; if (Now) P.Plate(Cx, Y + 6 * U, Cw, Ch - 12 * U, 10 * U, Row == 0 ? Amber : Soft); P.TextM(J ? TEXT("Recent stages") : TEXT("Best results"), Cx + Cw / 2, Y + Ch / 2, 28, Now ? Ink : White, .5f); if (!Now) P.Hit(J + 1, Cx, Y, Cw, Ch, 1); } Y += Ch + 10 * U; }
	const auto& L = List(); const int32 N = (int32)L.size(), Fit = 10; const float Rh = 56 * U, K = Wd / 1480; auto At = [&](float V) { return X + V * K; }; struct { const TCHAR* Name; float At, Align; } Cols[] = { { TEXT("Stage"), 70, 0 }, { TEXT("Average speed"), 270, 0 }, { TEXT("Conditions"), 460, 0 }, { TEXT("Points"), 800, 1 }, { TEXT("Per control"), 950, 1 }, { TEXT("Spot on"), 1070, 1 }, { TEXT("Time"), 1210, 1 }, { TEXT("Date"), 1455, 1 } };
	if (!N) { P.Text(TEXT("Nothing here yet. Finish a timed stage yourself and it will be listed."), X + 4 * U, Y + 30 * U, 30, Soft, 0, FRallyPen::Plain); }
	else for (const auto& C : Cols) P.Text(C.Name, At(C.At), Y, 23, Dim, C.Align, FRallyPen::Plain); Y += 34 * U;
	const int32 Sel = Row - 1; if (Sel >= 0 && Sel < N) { if (Sel < Top) Top = Sel; if (Sel >= Top + Fit) Top = Sel - Fit + 1; } else if (Row > N) Top = FMath::Max(0, N - Fit); Top = FMath::Clamp(Top, 0, FMath::Max(0, N - Fit)); const float Y0 = Y;
	for (int32 I = Top; I < FMath::Min(N, Top + Fit); I++, Y += Rh + 5 * U)
	{
		const rally::Result& R = L[I]; if (P.Over(X, Y, Wd, Rh) && Row != I + 1) { Row = I + 1; Note.Reset(); } const bool On = Row == I + 1; const float Cy = Y + Rh / 2; P.Plate(X, Y, Wd, Rh, 12 * U, On ? Amber : Card); const FLinearColor C = On ? Ink : R.Gone ? Faint : White, C2 = On ? InkSoft : R.Gone ? Faint : Soft;
		P.Plate(At(20), Cy - 15 * U, 30 * U, 30 * U, 15 * U, On ? Ink : Tile); if (R.Medal) P.Plate(At(20) + 4 * U, Cy - 11 * U, 22 * U, 22 * U, 11 * U, Metals[FMath::Clamp(R.Medal, 0, 3)]);
		rally::Outing O; O.Map = R.Map; O.Weather = R.Weather; O.Hour = R.Hour; P.TextM(Str(RStage::MapName(R.Map)), At(70), Cy, 29, C); P.TextM(Str(rally::Tsd::Paces[R.Level].Name), At(270), Cy, 27, C2, 0, FRallyPen::Plain); P.TextM(Str(O.Sky()) + TEXT(", ") + Str(O.Light()).ToLower(), At(460), Cy, 27, C2, 0, FRallyPen::Plain);
		P.TextM(Points(R.Points), At(800), Cy, 31, C, 1); P.TextM(FString::Printf(TEXT("%.2f"), R.Mean()), At(950), Cy, 27, C2, 1); P.TextM(FString::Printf(TEXT("%d of %d"), R.Spot, R.Controls), At(1070), Cy, 27, C2, 1); P.TextM(FString::Printf(TEXT("%d:%02d"), (int32)R.Time / 60, (int32)R.Time % 60), At(1210), Cy, 27, C2, 1); P.TextM(Day(R.Date), At(1455), Cy, 27, C2, 1); P.Hit((I + 1) * 4, X, Y, Wd, Rh, 0);
	}
	if (N > Fit) { const float Bar = Fit * (Rh + 5 * U) - 5 * U, Len = FMath::Max(40 * U, Bar * Fit / N); P.Plate(X + Wd + 14 * U, Y0, 8 * U, Bar, 4 * U, Tile); P.Plate(X + Wd + 14 * U, Y0 + (Bar - Len) * Top / (N - Fit), 8 * U, Len, 4 * U, Soft); }
	Y = Y0 + Fit * (Rh + 5 * U) + 6 * U; Button(P, All, N + 1, X, Y, 330 * U, 56 * U); P.Snug(Help(), Wd - 360 * U, X + 356 * U, Y + 28 * U, 27, Note.IsEmpty() ? Dim : Amber, 0, FRallyPen::Plain); P.Keys(X, TEXT("Select"), TEXT("Main menu"));
}

void FRallyEvent::DrawPause(const FRallyPen& P, const TArray<FButton>& All)
{
	const float U = P.U, X = 90 * U; P.Fill(FLinearColor(0, 0, 0, .35f)); P.Shade(FMath::Min(P.W, 1200 * U), .85f); P.Head(TEXT("PAUSED"), X, 180 * U); if (const rally::Weekend* E = Event()) P.Text(FString::Printf(TEXT("%s, stage %d of %d"), *Str(E->Name), E->At() + !bBooked, (int32)E->Stages.size()), X, 306 * U, 29, Soft);
	float Y = 360 * U; for (int32 I = 0; I < All.Num(); I++, Y += 76 * U) Button(P, All, I, X, Y, 640 * U, 68 * U); Under(P, X, Y + 6 * U); P.Keys(X, TEXT("Select"), TEXT("Carry on"));
}

/// While driving: which stage of the weekend this is, or what there is to beat. Under the rally clock.
void FRallyEvent::DrawDriving(const FRallyPen& P)
{
	if (Sim.FilmTime >= 0) return; const float U = P.U, X = P.Side + 26 * U, Y = 236 * U, Ht = 38 * U; FString T; FLinearColor C = White; const rally::Weekend* E = Event();
	if (Drill == EDrill::Weekend && E) { T = FString::Printf(TEXT("Stage %d of %d"), E->At() + !bBooked, (int32)E->Stages.size()); if (!bBooked && E->Restarts) T += FString::Printf(TEXT("    +%.0f for restarts"), E->Restarts * rally::Weekend::Again); }
	else if (Drill == EDrill::Again && bGoal) { T = Got >= 0 ? FinishNote() : FString::Printf(TEXT("%s points to beat"), *Points(Goal.Points)); if (Got >= 0) C = Got < Goal.Points ? Green : Amber; }
	if (T.IsEmpty()) return; P.Plate(X, Y, P.Wide(T, 25) + 34 * U, Ht, 10 * U, FLinearColor(.006f, .009f, .014f, .72f)); P.TextM(T, X + 17 * U, Y + Ht / 2, 25, C);
}

bool FRallyEvent::Draw(const FRallyPen& P)
{
	const EPage Now = Here(); if (Now == EPage::None) { if (Drill != EDrill::None && Sim.Mode == ERallyMode::Run) DrawDriving(P); return false; } const TArray<FButton> All = Buttons(); Row = FMath::Clamp(Row, 0, FMath::Max(0, All.Num() - 1));
	switch (Now) { case EPage::Plan: DrawPlan(P, All); break; case EPage::Standings: DrawStandings(P, All); break; case EPage::Service: DrawService(P, All); break; case EPage::Results: DrawResults(P, All); break; default: DrawPause(P, All); break; } return true;
}
