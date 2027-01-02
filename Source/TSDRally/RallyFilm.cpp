#include "RallyFilm.h"
#include "RallyDirt.h"
#include "RallyEvent.h"
#include "RallyGame.h"
#include "RallyMesh.h"
#include "RallyWorld.h"
#include "Async/Async.h"
#include "Camera/CameraComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "HAL/IConsoleManager.h"
#include "ImageUtils.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "UnrealClient.h"
#if WITH_EDITOR
#include "ShaderCompiler.h"
#endif

DEFINE_LOG_CATEGORY_STATIC(LogRallyFilm, Log, All);
static constexpr int32 Rate = 48000;

TSharedPtr<FRallyFilm> FRallyFilm::Make(ARallyGame& Game)
{
	FString File; int32 Port = 0; if (!FParse::Value(FCommandLine::Get(), TEXT("RallyFilm="), File) || !FParse::Value(FCommandLine::Get(), TEXT("RallyTest="), Port)) return nullptr;
	return MakeShared<FRallyFilm>(Game);
}

FRallyFilm::FRallyFilm(ARallyGame& Game) : G(Game), Busy(std::make_shared<std::atomic<int32>>(0))
{
	const TCHAR* Cmd = FCommandLine::Get(); FString File, Text, Only; FParse::Value(Cmd, TEXT("RallyFilm="), File); FParse::Value(Cmd, TEXT("RallyFilmTo="), Out); FParse::Value(Cmd, TEXT("RallyFilmEvery="), Every); FParse::Value(Cmd, TEXT("RallyFilmOnly="), Only, false); Every = FMath::Max(1, Every);
	TSharedPtr<FJsonObject> O; if (!FFileHelper::LoadFileToString(Text, *File) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), O) || !O) { UE_LOG(LogRallyFilm, Error, TEXT("Cannot read the shot list %s"), *File); FPlatformMisc::RequestExit(false); return; }
	O->TryGetNumberField(TEXT("fps"), Fps); const TArray<TSharedPtr<FJsonValue>>* L; if (O->TryGetArrayField(TEXT("size"), L) && L->Num() == 2) Size = FIntPoint((*L)[0]->AsNumber(), (*L)[1]->AsNumber());
	TArray<FString> Ids; Only.ParseIntoArray(Ids, TEXT(",")); for (const TSharedPtr<FJsonValue>& Q : O->GetArrayField(TEXT("shots"))) { FShot S; Read(*Q->AsObject(), S); if (Ids.IsEmpty() || Ids.Contains(S.Id)) Shots.Add(MoveTemp(S)); }
	// Building a road takes longest, so all shots on one road are taken together.
	Shots.StableSort([](const FShot& A, const FShot& B) { return A.Map != B.Map ? A.Map < B.Map : A.Seed != B.Seed ? A.Seed < B.Seed : A.Level != B.Level ? A.Level < B.Level : A.Rain != B.Rain ? A.Rain < B.Rain : A.Hour < B.Hour; });
	FApp::SetFixedDeltaTime(1.0 / Fps); FApp::SetUseFixedTimeStep(true); FRallySim& Sim = *G.Sim; T = Sim.FilmDone + .01; Sim.FilmTime = T;
	Sim.AutoDrive = true; Sim.Cfg.DamageLevel = 0; Sim.Cfg.Computer = true; Sim.Cfg.Miles = false; Sim.Cfg.Music = false; Sim.Cfg.AutoGearbox = true; Sim.Cfg.Drive = 0; Sim.Cfg.Volume = .8f; Sim.MakeSound(Rate); Sound = Sim.Sound;
	auto Set = [](const TCHAR* Name, float V) { if (IConsoleVariable* C = IConsoleManager::Get().FindConsoleVariable(Name)) C->Set(V, ECVF_SetByCode); };
	Set(TEXT("r.MotionBlurQuality"), 4); Set(TEXT("r.DepthOfFieldQuality"), 4); Set(TEXT("r.ViewDistanceScale"), 2);
	Grab = UGameViewportClient::OnScreenshotCaptured().AddRaw(this, &FRallyFilm::Took); UE_LOG(LogRallyFilm, Display, TEXT("Filming %d shots at %d frames a second into %s"), Shots.Num(), Fps, *Out);
}
FRallyFilm::~FRallyFilm() { UGameViewportClient::OnScreenshotCaptured().Remove(Grab); while (*Busy > 0) FPlatformProcess::Sleep(.01f); if (G.Sim) G.Sim->FilmTime = -1; }

// ---- the shot list

static void ReadKeys(const FJsonObject& O, const TCHAR* Name, TArray<TArray<double>>& K)
{
	const TArray<TSharedPtr<FJsonValue>>* L; double One; if (O.TryGetNumberField(Name, One)) { K = { { 0.0, One } }; return; } if (!O.TryGetArrayField(Name, L)) return;
	for (const TSharedPtr<FJsonValue>& Q : *L) { TArray<double> V; for (const TSharedPtr<FJsonValue>& P : Q->AsArray()) V.Add(P->AsNumber()); K.Add(MoveTemp(V)); }
}

void FRallyFilm::Read(const FJsonObject& O, FShot& S) const
{
	auto Int = [&](const TCHAR* N, int32& V) { O.TryGetNumberField(N, V); }; auto Num = [](const FJsonObject& Q, const TCHAR* N, float& V) { double D; if (Q.TryGetNumberField(N, D)) V = (float)D; }; auto Str = [&](const TCHAR* N, FString& V) { O.TryGetStringField(N, V); };
	Str(TEXT("id"), S.Id); Int(TEXT("rain"), S.Rain); Num(O, TEXT("dirt"), S.Dirt); Int(TEXT("map"), S.Map); Int(TEXT("seed"), S.Seed); Int(TEXT("level"), S.Level); Int(TEXT("car"), S.Car); Int(TEXT("style"), S.Style); Int(TEXT("livery"), S.Livery); Str(TEXT("at"), S.At); Str(TEXT("from"), S.From); Str(TEXT("ref"), S.Ref);
	O.TryGetNumberField(TEXT("len"), S.Len); O.TryGetNumberField(TEXT("pre"), S.Pre); O.TryGetNumberField(TEXT("hold"), S.Hold); ReadKeys(O, TEXT("pace"), S.Pace); ReadKeys(O, TEXT("zoom"), S.Zoom); O.TryGetBoolField(TEXT("hud"), S.bHud); O.TryGetBoolField(TEXT("calls"), S.bCalls);
	Int(TEXT("hour"), S.Hour); Int(TEXT("damage"), S.Damage); Int(TEXT("drive"), S.Drive); Int(TEXT("rims"), S.Rims); Int(TEXT("lamps"), S.Lamps); Int(TEXT("credits"), S.Credits); Int(TEXT("row"), S.Row); Num(O, TEXT("smash"), S.Smash); O.TryGetBoolField(TEXT("count"), S.bCount); Str(TEXT("menu"), S.Menu);
	auto Timed = [&](const TCHAR* N, TArray<TPair<double, FString>>& K) { const TArray<TSharedPtr<FJsonValue>>* L; if (O.TryGetArrayField(N, L)) for (const TSharedPtr<FJsonValue>& Q : *L) if (const TArray<TSharedPtr<FJsonValue>>& P = Q->AsArray(); P.Num() == 2) K.Add({ P[0]->AsNumber(), P[1]->AsString() }); }; Timed(TEXT("press"), S.Keys); Timed(TEXT("hands"), S.Hands);
	if (!S.Menu.IsEmpty()) { S.bHud = S.bOwn = true; S.Cam = 2; }
	FString Game; if (O.TryGetStringField(TEXT("cam"), Game)) { S.bOwn = true; S.Cam = Game == TEXT("bonnet") ? 0 : Game == TEXT("driver") ? 1 : 2; return; }
	const TSharedPtr<FJsonObject>* C; if (!O.TryGetObjectField(TEXT("cam"), C)) return; S.bOwn = false; const FJsonObject& Q = **C; auto On = [](const FJsonObject& J) { FString W; J.TryGetStringField(TEXT("on"), W); return W == TEXT("car") ? 1 : W == TEXT("along") ? 2 : 0; };
	Q.TryGetStringField(TEXT("ref"), S.Ref); S.Eye.On = On(Q); ReadKeys(Q, TEXT("keys"), S.Eye.K); ReadKeys(Q, TEXT("mm"), S.Mm); ReadKeys(Q, TEXT("roll"), S.Roll); Num(Q, TEXT("soft"), S.Soft); Num(Q, TEXT("lag"), S.Lag); Num(Q, TEXT("hand"), S.Hand); Num(Q, TEXT("fstop"), S.Fstop); bool bInside = false; Q.TryGetBoolField(TEXT("inside"), bInside); if (bInside) S.Cam = 1;
	S.Look.On = 1; if (Q.TryGetObjectField(TEXT("look"), C)) { S.Look.On = On(**C); ReadKeys(**C, TEXT("keys"), S.Look.K); }
}

/// Smooth values between keys. Before the first and after the last key they keep still, so a move that should not stop needs a key beyond the end.
TArray<double> FRallyFilm::At(const FKeys& K, double Time, std::initializer_list<double> Else)
{
	const TArray<double> Other(Else); if (K.IsEmpty()) return Other; const int32 N = Other.Num(); auto Val = [&](int32 I, int32 J) { return K[I].IsValidIndex(J + 1) ? K[I][J + 1] : Other[J]; }; TArray<double> R; int32 I = 0; while (I < K.Num() - 1 && Time >= K[I + 1][0]) I++;
	if (Time <= K[0][0] || I == K.Num() - 1) { const int32 E = Time <= K[0][0] ? 0 : K.Num() - 1; for (int32 J = 0; J < N; J++) R.Add(Val(E, J)); return R; }
	auto Slope = [&](int32 Q, int32 J) { const int32 A = FMath::Max(Q - 1, 0), B = FMath::Min(Q + 1, K.Num() - 1); return (Val(B, J) - Val(A, J)) / FMath::Max(1e-6, K[B][0] - K[A][0]); };
	const double H = K[I + 1][0] - K[I][0], U = (Time - K[I][0]) / H, U2 = U * U, U3 = U2 * U;
	for (int32 J = 0; J < N; J++) R.Add((2 * U3 - 3 * U2 + 1) * Val(I, J) + (U3 - 2 * U2 + U) * H * Slope(I, J) + (3 * U2 - 2 * U3) * Val(I + 1, J) + (U3 - U2) * H * Slope(I + 1, J)); return R;
}

/// "start", "finish-60", "jump:2+10", "control:1", "stop" (the red board), "speed:3" (where the average speed changes), "grid" or plain metres.
double FRallyFilm::Place(const FString& What) const
{
	const rally::Stage& St = *G.Sim->Stage; FString W = What.Replace(TEXT(" "), TEXT("")); double More = 0; int32 I; if (W.IsNumeric()) return FCString::Atod(*W);
	if (W.FindLastChar(TEXT('+'), I) || W.FindLastChar(TEXT('-'), I)) { More = FCString::Atod(*W.Mid(I)); W.LeftInline(I); }
	int32 N = 1; FString Name = W, Nth; if (W.Split(TEXT(":"), &Name, &Nth)) N = FCString::Atoi(*Nth); double At = St.StartS;
	if (Name == TEXT("grid")) At = rally::Stage::GridS; else if (Name == TEXT("finish")) At = St.FinishS; else if (Name == TEXT("stop")) At = St.StopS(); else if (Name == TEXT("control") && N >= 1 && N <= (int32)St.Controls.size()) At = St.Controls[N - 1]; else if (Name == TEXT("speed") && N >= 1 && N <= (int32)St.Casts.size()) At = St.Casts[N - 1].S;
	else if (Name == TEXT("jump")) { for (const rally::Feat& F : St.Feats) if (F.Kind == rally::FK::Jump && --N == 0) { At = F.S0; break; } if (N > 0) UE_LOG(LogRallyFilm, Warning, TEXT("No such jump: %s"), *What); }
	else if (Name != TEXT("start")) UE_LOG(LogRallyFilm, Warning, TEXT("Unknown place: %s"), *What);
	return At + More;
}

FVector FRallyFilm::Road(double S, double D, double H) const
{
	const rally::Stage& St = *G.Sim->Stage; S = FMath::Clamp(S, 1.0, St.N - 3.0); const int32 I = (int32)S; const double Q = S - I;
	// The road wanders by the centimetre from metre to metre; a camera that follows it must not.
	double X = 0, Z = 0, Y = 0, Hd = 0, W = 0; for (int32 K = -9; K <= 10; K++) { const int32 J = FMath::Clamp(I + K, 0, St.N - 1); const double P = 1 - FMath::Abs(K - Q) / 10; if (P <= 0) continue; X += St.X[J] * P; Z += St.Z[J] * P; Y += St.Y[J] * P; Hd += St.H[J] * P; W += P; }
	X /= W; Z /= W; Y /= W; Hd /= W; return ToUE(X + FMath::Cos(Hd) * D, Y + H, Z + FMath::Sin(Hd) * D);
}

// ---- one frame

void FRallyFilm::Advance(double Seconds) { FRallySim& Sim = *G.Sim; T += Seconds; Sim.FilmTime = T; while (Sim.FilmDone < T) FPlatformProcess::YieldThread(); Sim.ToastAt = -100; }
void FRallyFilm::Pace(double Time) { const FShot& S = Shots[Now]; G.Sim->FilmPace = S.Hold > 0 && Time < S.Hold ? 0.f : (float)At(S.Pace, Time, { 1 })[0]; }

void FRallyFilm::OpenPage()
{
	FRallySim& Sim = *G.Sim; const FShot& S = Shots[Now]; FString Page = S.Menu, Nth; S.Menu.Split(TEXT(":"), &Page, &Nth); Sim.Mode = ERallyMode::Menu; Sim.Row = 0;
	if (Page == TEXT("garage")) Sim.bGarage = true; else if (Page == TEXT("shop")) { Sim.bGarage = true; Sim.OpenShop(true); } else if (Page == TEXT("stages")) Sim.bStages = true;
	else if (Page == TEXT("controls")) { Sim.OpenControls(true); Sim.Tab = FMath::Clamp(FCString::Atoi(*Nth), 0, FRallySim::Tabs - 1); } else if (Page == TEXT("weekend")) { if (G.Event) G.Event->OpenWeekend(); } else if (Page == TEXT("results")) { if (G.Event) G.Event->OpenResults(); }
	else if (Page == TEXT("done")) { Sim.Mode = ERallyMode::Pause; Sim.bDone = true; } else if (Page != TEXT("main")) UE_LOG(LogRallyFilm, Warning, TEXT("No such page: %s"), *S.Menu);
	if (S.Row >= 0) Sim.Row = S.Row;
}

void FRallyFilm::Press(double Time)
{
	const FShot& S = Shots[Now]; FRallySim& Sim = *G.Sim; while (S.Keys.IsValidIndex(Pressed) && S.Keys[Pressed].Key <= Time) Sim.Key(FKey(*S.Keys[Pressed++].Value));
	if (S.Hands.IsEmpty()) return; const FString* Held = nullptr; for (const TPair<double, FString>& Q : S.Hands) if (Q.Key <= Time) Held = &Q.Value;
	// No letters before the first entry: the car drives itself until then. Left, Right, Throttle, Brake, Handbrake.
	Sim.AutoDrive = Held == nullptr; rally::KeyboardDriver::Keys K; if (Held) { K.Left = Held->Contains(TEXT("L")); K.Right = Held->Contains(TEXT("R")); K.Up = Held->Contains(TEXT("T")); K.Down = Held->Contains(TEXT("B")); K.Space = Held->Contains(TEXT("H")); } Sim.SetKeys(K);
}

void FRallyFilm::Begin()
{
	FShot& S = Shots[Now]; FRallySim& Sim = *G.Sim; 
	// Leaves whatever page the last shot was on.
	if (Sim.bControls) Sim.OpenControls(false); Sim.Mode = ERallyMode::Menu; for (int32 I = 0; I < 3 && G.Event && G.Event->Shows(); I++) G.Event->Key(EKeys::Escape); if (Sim.bShop) Sim.OpenShop(false); Sim.bGarage = Sim.bStages = Sim.bDone = false; Sim.Row = 0; Sim.AutoDrive = true; Sim.SetKeys({}); Sim.Cfg.Music = false; Pressed = 0;
	Sim.Mode = ERallyMode::Pause; const bool bCar = Sim.Cfg.Car != S.Car || Sim.Cfg.Drive != S.Drive, bLight = Sim.Cfg.Hour != S.Hour; Sim.Cfg.Drive = S.Drive; Sim.Cfg.Hour = S.Hour; Sim.Cfg.DamageLevel = S.Damage; Sim.Cfg.Wheels = S.Rims; Sim.Cfg.Lamps = S.Lamps; if (S.Credits >= 0) Sim.Cfg.Credits = S.Credits; Sim.bPayAll = S.Menu == TEXT("done"); Sim.Cfg.Car = S.Car; Sim.Cfg.Style = S.Style; Sim.Cfg.Livery = S.Livery; Sim.Cfg.CoDriver = S.bCalls; const int32 Want = S.Map * 1000000 + S.Seed * 10 + S.Level + S.Rain * 100000000; FRallyDirt::Fixed = S.Dirt; bFresh = Want != Loaded;
	if (bFresh) { Loaded = Want; Sim.Cfg.Level = S.Level; Sim.Cfg.Weather = S.Rain; Sim.Load(S.Map, S.Seed); } else if (bCar) Sim.Rebuild(); else Sim.Restart();
	S.S = Place(S.At); S.RefS = S.Ref.IsEmpty() ? S.S : Place(S.Ref); if (!S.From.IsEmpty()) Sim.Jump(Place(S.From));
	if (S.bCount)
	{
		// Only a game that is not being filmed counts down. The simulation's clock may have run on meanwhile, so the film's clock follows it.
		Sim.FilmTime = -1; Sim.Restart(); FPlatformProcess::Sleep(.02f); T = Sim.FilmDone + .2; Sim.FilmTime = T; while (Sim.FilmDone < T) FPlatformProcess::YieldThread(); T = Sim.FilmDone;
	}
	Advance(.02); const bool bDrives = S.Menu.IsEmpty() && !S.bCount;
	// Everything before the shot is driven at once, without pictures, up to the moment the lead-in starts.
	Sim.Mode = ERallyMode::Run; Pace(-1); if (S.Hold > 0) Sim.FilmPace = 0; const double Sooner = T; FRallyView V = Sim.View(); if (S.Menu == TEXT("done")) while (!V.Stopped && T - Sooner < 900) { Advance(.05); V = Sim.View(); } while (bDrives && V.S < S.S - FMath::Max(V.Speed, S.Hold > 0 ? 0.f : 3.f) * S.Pre - .5 && T - Sooner < 900) { Advance(.05); V = Sim.View(); }
	if (T - Sooner >= 900) UE_LOG(LogRallyFilm, Error, TEXT("%s: the car never got there"), *S.Id);
	Sound->Say(nullptr); Sim.Mode = ERallyMode::Pause; if (S.Smash > 0) Sim.Smash(S.Smash); Advance(.005); if (!S.Menu.IsEmpty()) OpenPage(); Sim.Camera = S.Cam; Clock = -S.Pre; Way = Mid = Seen = FVector::ZeroVector; Pcm.Reset(); Frame = Lead = Hidden = Low = 0; Settled = FPlatformTime::Seconds(); SettleFor = bFresh || bLight ? 14 : 5; Phase = EPhase::Settle;
	if (Every > 1) SettleFor *= .7;
	UE_LOG(LogRallyFilm, Display, TEXT("%s: %s at %.0f m of %.0f, %.0f km/h, %.1f s late"), *S.Id, UTF8_TO_TCHAR(Sim.Stage->Name.c_str()), V.S, Sim.Stage->FinishS, V.Speed * 3.6, V.Late);
}

void FRallyFilm::Hear() { const int32 N = Rate / Fps * 2, From = Pcm.Num(); Pcm.AddZeroed(N); Sound->Render(&Pcm[From], N / 2); if (Phase != EPhase::Roll) Pcm.Reset(); }

void FRallyFilm::Step(float)
{
	FRallySim& Sim = *G.Sim; bHud = false;
	if (Phase == EPhase::Next)
	{
		if (++Now >= Shots.Num()) { if (*Busy > 0) { Now--; return; } FFileHelper::SaveStringToFile(Diary, *(Out / TEXT("diary.txt")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM); UE_LOG(LogRallyFilm, Display, TEXT("All shots taken")); Phase = EPhase::Finish; FPlatformMisc::RequestExit(false); return; }
		Begin(); return;
	}
	if (Phase == EPhase::Finish) return;
	if (Phase == EPhase::Settle)
	{
		// The picture needs a moment to load its fine detail and gather its light.
		bool bWait = FPlatformTime::Seconds() - Settled < SettleFor;
#if WITH_EDITOR
		if (GShaderCompilingManager && GShaderCompilingManager->IsCompiling() && FPlatformTime::Seconds() - Settled < 240) bWait = true;
#endif
		if (!Shots[Now].Menu.IsEmpty()) bHud = true; if (bWait) return; if (Shots[Now].Menu.IsEmpty()) Sim.Mode = ERallyMode::Run; Phase = EPhase::Lead;
	}
	const FShot& S = Shots[Now]; Pace(Clock); Press(Clock); Advance(1.0 / Fps); const bool bTimed = S.Hold > 0 || S.bCount || !S.Menu.IsEmpty();
	if (Phase == EPhase::Lead)
	{
		Hear(); Lead++; const FRallyView V = Sim.View(); if (!S.Menu.IsEmpty()) bHud = true; if (bTimed ? Lead < S.Pre * Fps : V.S < S.S) { Clock = bTimed ? -S.Pre + (double)Lead / Fps : -(S.S - V.S) / FMath::Max(3.f, V.Speed); if (Lead < 30 * Fps) return; }
		Phase = EPhase::Roll; Clock = 0;
	}
	else Clock = (double)Frame / Fps;
	Hear(); bHud = S.bHud;
	while (*Busy > 24) FPlatformProcess::Sleep(.002f);
	if (Frame % Every == 0) { const TArray<double> Z = At(S.Zoom, Clock, { 1, .5, .5 }); Asked.Enqueue({ Out / S.Id / FString::Printf(TEXT("%05d.png"), Frame / Every), FVector(Z[0], Z[1], Z[2]) }); FScreenshotRequest::RequestScreenshot(TEXT("film"), false, false); }
	const FRallyView V = Sim.View(); if (Frame % Fps == 0) Diary += FString::Printf(TEXT("%s t %.0f s: %.0f m, %.0f km/h, average %d, %.2f late, %.1f points\n"), *S.Id, Clock, V.S, V.Speed * 3.6, Sim.Stage->CastAt(V.S), V.Late, V.Points);
}

void FRallyFilm::Trim(FRallyView& V) const
{
	// The simulation moves in whole milliseconds, a frame does not: without this the car would tremble by a few centimetres.
	const double Over = FMath::Clamp(G.Sim->FilmDone - T, 0.0, .002); V.Pos -= V.Vel * Over; for (FRallyView::FWheel& W : V.Wheels) W.Spin -= W.W * Over;
}

FVector FRallyFilm::Spot(const FTrack& K, double Time, const FRallyView& V, const FQuat& Turn, const FVector& Base) const
{
	const TArray<double> P = At(K.K, Time, { 0, 0, .3 }); if (K.On == 1) return Base + Turn.RotateVector(FVector(P[0], P[1], P[2]) * 100); return Road(P[0] + (K.On == 2 ? V.S : Shots[Now].RefS), P[1], P[2]);
}

void FRallyFilm::Aim(const FRallyView& V, float Dt)
{
	if (!Shots.IsValidIndex(Now) || Phase == EPhase::Next) return; const FShot& S = Shots[Now]; UCameraComponent& Eye = *G.Car->Eye; FPostProcessSettings& P = Eye.PostProcessSettings;
	P.bOverride_MotionBlurAmount = P.bOverride_MotionBlurTargetFPS = P.bOverride_MotionBlurMax = true; P.MotionBlurAmount = .5f; P.MotionBlurTargetFPS = Fps; P.MotionBlurMax = 5; P.bOverride_DepthOfFieldFocalDistance = P.bOverride_DepthOfFieldSensorWidth = false; P.DepthOfFieldFstop = 11;
	if (Phase == EPhase::Roll) Frame++;
	if (!S.bOwn)
	{
		const FQuat Body = FRotationMatrix::MakeFromXZ(V.Fwd, V.Up).ToQuat(); if (Way.IsNearlyZero()) { Way = V.Fwd; Mid = FVector::ZeroVector; } const float Q = S.Soft > 0 ? 1 - FMath::Exp(-Dt / S.Soft) : 1; Way = FMath::Lerp(Way, V.Fwd, Q).GetSafeNormal();
		// A camera that follows softly keeps level and swings round behind the car; a hard one is bolted to it.
		const FQuat Turn = S.Soft > 0 ? FRotationMatrix::MakeFromXZ(FVector(Way.X, Way.Y, Way.Z * .5), FVector::UpVector).ToQuat() : Body;
		FVector From = Spot(S.Eye, Clock, V, Turn, V.Pos); const FVector To = Spot(S.Look, Clock, V, S.Eye.On == 1 ? Turn : Body, V.Pos); if (Seen.IsNearlyZero()) Seen = To - V.Pos; Seen = S.Lag > 0 ? FMath::Lerp(Seen, To - V.Pos, 1 - FMath::Exp(-Dt / S.Lag)) : To - V.Pos;
		if (S.Cam != 1) { const double Floor = G.World->Ground(From.Y / 100, -From.X / 100) * 100 + 14; if (From.Z < Floor) { From.Z = Floor; if (Phase == EPhase::Roll) Low++; } }
		const FVector Goal = V.Pos + Seen; FRotator Aim = (Goal - From).Rotation(); if (S.Eye.On == 1 && S.Soft <= 0) Aim = FRotationMatrix::MakeFromXZ(Goal - From, V.Up).Rotator();
		if (S.Hand > 0) { const float C = (float)Clock + 40; auto N = [C](float Speed, float Seed) { return FMath::PerlinNoise1D(C * Speed + Seed) + .35f * FMath::PerlinNoise1D(C * Speed * 2.7f + Seed * 3); }; Aim.Pitch += S.Hand * N(.9f, 11.3f); Aim.Yaw += S.Hand * N(.7f, 47.9f); Aim.Roll += S.Hand * .4f * N(.5f, 83.1f); }
		Aim.Roll += At(S.Roll, Clock, { 0 })[0]; Eye.SetWorldLocationAndRotation(From, Aim); const double Mm = At(S.Mm, Clock, { 35 })[0]; Eye.SetFieldOfView((float)FMath::RadiansToDegrees(2 * FMath::Atan(18 / Mm)));
		if (S.Fstop > 0) { P.bOverride_DepthOfFieldFocalDistance = P.bOverride_DepthOfFieldSensorWidth = true; P.DepthOfFieldFstop = S.Fstop; P.DepthOfFieldSensorWidth = 36; P.DepthOfFieldFocalDistance = (float)FVector::Dist(From, Goal); }
		// Is a trunk between the camera and the car?
		if (Phase == EPhase::Roll) { const FVector2D A(From.Y / 100, -From.X / 100), B(V.Px, V.Pz); bool Hit = false; const int32 Steps = FMath::CeilToInt((B - A).Size() / 6); for (int32 I = 0; I <= Steps && !Hit; I++) { const FVector2D M = FMath::Lerp(A, B, (double)I / FMath::Max(1, Steps)); G.Sim->Stage->TreesNear(M.X, M.Y, [&](const rally::Tree& Q) { const FVector2D C(Q.X, Q.Z); const double Off = FVector2D::Distance(FMath::ClosestPointOnSegment2D(C, A, B), C), Up = FMath::Lerp(From.Z, V.Pos.Z, FVector2D::Distance(A, C) / FMath::Max(1.0, FVector2D::Distance(A, B))) / 100 - Q.Y; if (Off < .7 && Up < 16 * Q.Scale) Hit = true; }); } Hidden += Hit; }
	}
	if (Phase == EPhase::Roll && Frame >= FMath::RoundToInt(S.Len * Fps)) EndShot();
}

// ---- files

void FRallyFilm::Took(int32 W, int32 H, const TArray<FColor>& Pixels)
{
	TPair<FString, FVector> Q; if (!Asked.Dequeue(Q) || Pixels.Num() < W * H) return; ++*Busy;
	Async(EAsyncExecution::ThreadPool, [Q, W, H, Src = Pixels, Size = Size, Busy = Busy]
	{
		// Made smaller from a larger picture, which smooths the edges; a zoom takes a smaller part of it. Averaged in linear light.
		static const TArray<float> Lin = [] { TArray<float> L; for (int32 I = 0; I < 256; I++) L.Add(FMath::Pow(I / 255.f, 2.2f)); return L; }(); static const TArray<uint8> Back = [] { TArray<uint8> L; for (int32 I = 0; I <= 4096; I++) L.Add((uint8)FMath::RoundToInt(255 * FMath::Pow(I / 4096.f, 1 / 2.2f))); return L; }();
		const double Zoom = FMath::Max(1.0, Q.Value.X), Wd = W / Zoom, Ht = H / Zoom, X0 = FMath::Clamp(Q.Value.Y * W - Wd / 2, 0.0, W - Wd), Y0 = FMath::Clamp(Q.Value.Z * H - Ht / 2, 0.0, H - Ht), Px = Wd / Size.X, Py = Ht / Size.Y;
		struct FTap { int32 A; TArray<float, TInlineAllocator<8>> W; }; auto Taps = [](int32 N, double O, double P, int32 Most) { TArray<FTap> L; const double R = FMath::Max(P, 1.0); for (int32 I = 0; I < N; I++) { const double C = O + (I + .5) * P; FTap F; F.A = FMath::FloorToInt(C - R + .5); float Sum = 0; for (int32 J = F.A; J + .5 < C + R; J++) { const float V = (float)FMath::Max(0.0, 1 - FMath::Abs(J + .5 - C) / R); F.W.Add(V); Sum += V; } for (float& V : F.W) V /= Sum; L.Add(MoveTemp(F)); } return L; };
		const TArray<FTap> Tx = Taps(Size.X, X0, Px, W), Ty = Taps(Size.Y, Y0, Py, H); TArray<FVector3f> Row; TArray<FColor> Dst; Dst.SetNumUninitialized(Size.X * Size.Y); TMap<int32, TArray<FVector3f>> Rows;
		for (int32 Y = 0; Y < Size.Y; Y++)
		{
			const FTap& F = Ty[Y]; Row.Init(FVector3f::ZeroVector, Size.X);
			for (int32 K = 0; K < F.W.Num(); K++)
			{
				const int32 Sy = FMath::Clamp(F.A + K, 0, H - 1); TArray<FVector3f>* L = Rows.Find(Sy);
				if (!L) { L = &Rows.Add(Sy); L->SetNumUninitialized(Size.X); const FColor* P = &Src[Sy * W]; for (int32 X = 0; X < Size.X; X++) { FVector3f C(0); const FTap& E = Tx[X]; for (int32 J = 0; J < E.W.Num(); J++) { const FColor& V = P[FMath::Clamp(E.A + J, 0, W - 1)]; C += FVector3f(Lin[V.R], Lin[V.G], Lin[V.B]) * E.W[J]; } (*L)[X] = C; } }
				for (int32 X = 0; X < Size.X; X++) Row[X] += (*L)[X] * F.W[K];
			}
			for (auto It = Rows.CreateIterator(); It; ++It) if (It.Key() < F.A) It.RemoveCurrent();
			for (int32 X = 0; X < Size.X; X++) { auto B = [&](float V) { return Back[FMath::Clamp(FMath::RoundToInt(V * 4096), 0, 4096)]; }; Dst[Y * Size.X + X] = FColor(B(Row[X].X), B(Row[X].Y), B(Row[X].Z)); }
		}
		TArray64<uint8> Png; FImageUtils::PNGCompressImageArray(Size.X, Size.Y, Dst, Png); FFileHelper::SaveArrayToFile(Png, *Q.Key); --*Busy;
	});
}

void FRallyFilm::EndShot()
{
	const FShot& S = Shots[Now]; Phase = EPhase::Next; TArray<uint8> W; const uint32 Bytes = Pcm.Num() * 2; auto Four = [&](uint32 V) { W.Append((const uint8*)&V, 4); }; auto Two = [&](uint16 V) { W.Append((const uint8*)&V, 2); }; auto Tag = [&](const char* V) { W.Append((const uint8*)V, 4); };
	Tag("RIFF"); Four(36 + Bytes); Tag("WAVE"); Tag("fmt "); Four(16); Two(1); Two(2); Four(Rate); Four(Rate * 4); Two(4); Two(16); Tag("data"); Four(Bytes); for (const float V : Pcm) Two((uint16)(int16)FMath::RoundToInt(FMath::Clamp(V, -1.f, 1.f) * 32767));
	FFileHelper::SaveArrayToFile(W, *(Out / S.Id + TEXT(".wav"))); Diary += FString::Printf(TEXT("%s: %d frames, a trunk in the way in %d, held above the ground in %d\n"), *S.Id, Frame, Hidden, Low); UE_LOG(LogRallyFilm, Display, TEXT("%s done: %d frames, a trunk in the way in %d, held above the ground in %d"), *S.Id, Frame, Hidden, Low);
}