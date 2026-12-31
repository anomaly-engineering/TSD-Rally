#include "RallyGame.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWave.h"
#include "AudioDevice.h"
#include "RallyDust.h"
#include "RallyWorld.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/GameViewportClient.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerStart.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Fonts/CompositeFont.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UObject/StrongObjectPtr.h"
#include "UnrealClient.h"
#include "Widgets/SWindow.h"

DEFINE_LOG_CATEGORY_STATIC(LogRallyGame, Log, All);

// ---- sound

bool URallySound::Init(int32& SampleRate) { NumChannels = 2; if (Sim) { Sim->MakeSound(SampleRate); Voice = Sim->Sound; } return true; }
int32 URallySound::OnGenerateAudio(float* Out, int32 Samples) { if (Voice) Voice->Render(Out, Samples / 2); else FMemory::Memzero(Out, Samples * sizeof(float)); return Samples; }

// ---- car

ARallyCar::ARallyCar()
{
	PrimaryActorTick.bCanEverTick = false; AutoPossessPlayer = EAutoReceiveInput::Disabled;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root")); Body = CreateDefaultSubobject<USceneComponent>(TEXT("Body")); Body->SetupAttachment(RootComponent);
	auto Part = [this](const TCHAR* Name) { UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(Name); C->SetupAttachment(Body); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); return C; };
	for (const TCHAR* N : { TEXT("Paint"), TEXT("Trim"), TEXT("Lamps"), TEXT("Cabin"), TEXT("Crew"), TEXT("Glass"), TEXT("FrontBumper"), TEXT("RearBumper"), TEXT("Lens") }) Shell.Add(Part(N)); Shell[5]->SetCastShadow(false); Shell[8]->SetCastShadow(false);
	Outside = { Shell[2], Shell[4] }; SteeringWheel = Part(TEXT("Steer"));
	for (int32 I = 0; I < 4; I++) { Wheels.Add(Part(*FString::Printf(TEXT("Wheel%d"), I))); Calipers.Add(Part(*FString::Printf(TEXT("Caliper%d"), I))); Arms.Add(Part(*FString::Printf(TEXT("Arm%d"), I))); Shocks.Add(Part(*FString::Printf(TEXT("Shock%d"), I))); }
	for (const TCHAR* N : { TEXT("ShedFront"), TEXT("ShedRear") }) { UStaticMeshComponent* C = Part(N); C->SetUsingAbsoluteLocation(true); C->SetUsingAbsoluteRotation(true); C->SetUsingAbsoluteScale(true); C->SetVisibility(false); Shed.Add(C); }
	// How much each part gives in a crash; wheels and crew keep their shape.
	for (int32 I = 0; I < Shell.Num(); I++) Shell[I]->SetDefaultCustomPrimitiveDataFloat(0, I == 4 ? 0.f : I == 3 ? .35f : 1.f); for (UStaticMeshComponent* C : Shed) C->SetDefaultCustomPrimitiveDataFloat(0, .45f);
	Eye = CreateDefaultSubobject<UCameraComponent>(TEXT("Eye")); Eye->SetupAttachment(RootComponent); Eye->SetUsingAbsoluteLocation(true); Eye->SetUsingAbsoluteRotation(true); Eye->bConstrainAspectRatio = false;
	Sound = CreateDefaultSubobject<URallySound>(TEXT("Sound")); Sound->SetupAttachment(RootComponent); Sound->bAllowSpatialization = false; Sound->bAutoActivate = false; Sound->bIsUISound = true;
}

/// How the drawn bodies map to real sizes, by vehicle type. Wx: middle of the wheels, Wheel: their size against the drawn ones.
struct FFit { FVector Sc; float Y, Wx, Wheel; };
static const FFit& Fits(int32 Kind) { static const FFit F[] = { { { 1, 1, 1 }, 0, .785f, 1 }, { { 1.07, 1.20, 1.10 }, -.014f, .845f, 1.123f }, { { .98, 1, .98 }, 0, .765f, .97f }, { { 1.12, 1.25, 1.235 }, -.042f, .890f, 1.185f }, { { 1, 1, 1 }, 0, .800f, 1.108f } }; return F[FMath::Clamp(Kind, 0, 4)]; }

void ARallyCar::Dress(int32 K, int32 St)
{
	Kind = K; Style = St; Livery = -1; HarmSeen = -1; auto Get = [K, St](const TCHAR* Part) { return LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Rally/Cars/Car%d%d/%s.%s"), K, St, Part, Part), nullptr, LOAD_NoWarn | LOAD_Quiet); };
	const TCHAR* Names[] = { TEXT("Paint"), TEXT("Trim"), TEXT("Lamps"), TEXT("Cabin"), TEXT("Crew"), nullptr, TEXT("FrontBumper"), TEXT("RearBumper"), TEXT("Lens") };
	for (int32 I = 0; I < 9; I++) if (Names[I]) Shell[I]->SetStaticMesh(Get(Names[I]));
	if (!Shell[0]->GetStaticMesh()) UE_LOG(LogRallyGame, Warning, TEXT("No model for car %d%d"), K, St);
	SteeringWheel->SetStaticMesh(Get(TEXT("Steer"))); UStaticMesh *W = Get(TEXT("Wheel")), *C = Get(TEXT("Caliper")), *A = K == 4 ? Get(TEXT("Arm")) : nullptr, *Sk = K == 4 ? Get(TEXT("Shock")) : nullptr; for (int32 I = 0; I < 4; I++) { Wheels[I]->SetStaticMesh(W); Calipers[I]->SetStaticMesh(C); Arms[I]->SetStaticMesh(A); Shocks[I]->SetStaticMesh(Sk); }
	// The windows are the same shell drawn again with only the glass showing.
	// A detailed car (cars_auto.py) brings its panes as a part of its own, with its own glass.
	UStaticMesh* Own = Get(TEXT("Glass")); Shell[5]->SetStaticMesh(Own ? Own : K == 4 ? nullptr : Shell[0]->GetStaticMesh().Get()); if (UMaterialInterface* G = Own ? Own->GetMaterial(0) : LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Rally/Cars/M_Glass.M_Glass"))) Shell[5]->SetMaterial(0, G);
	Panes = Shell[5]->GetMaterial(0) ? Shell[5]->CreateDynamicMaterialInstance(0) : nullptr; Covers = Shell[8]->GetStaticMesh() && Shell[8]->GetMaterial(0) ? Shell[8]->CreateDynamicMaterialInstance(0, Shell[8]->GetStaticMesh()->GetMaterial(0)) : nullptr;
	Look = nullptr; if (Shell[0]->GetStaticMesh()) Look = UMaterialInstanceDynamic::Create(Shell[0]->GetStaticMesh()->GetMaterial(0), this);
	if (Look) { TArray<UStaticMeshComponent*> All{ SteeringWheel }; for (int32 I : { 0, 1, 2, 3, 4, 6, 7 }) All.Add(Shell[I]); All.Append(Wheels); All.Append(Calipers); All.Append(Arms); All.Append(Shocks); for (UStaticMeshComponent* P : All) P->SetMaterial(0, Look); }
}

void ARallyCar::Wear(int32 L)
{
	Livery = L; if (!Look) return; const FRallySim::FLivery& Q = FRallySim::Liveries[FMath::Clamp(L, 0, 5)]; Look->SetVectorParameterValue(TEXT("ColA"), Q.A); Look->SetVectorParameterValue(TEXT("ColB"), Q.B); Look->SetVectorParameterValue(TEXT("ColC"), Q.C);
	Look->SetScalarParameterValue(TEXT("Pattern"), Q.Pattern); Look->SetScalarParameterValue(TEXT("Metal"), Q.Metal); if (UTexture* T = LoadObject<UTexture>(nullptr, *FString::Printf(TEXT("/Game/Rally/Cars/Decal%d.Decal%d"), L, L))) Look->SetTextureParameterValue(TEXT("Livery"), T);
}

/// Light scattered inside the cabin of a detailed car, seen from the driver's seat only; other cars' material has no such parameter.
static const float InsideGlow = .30f;
/// What crashes leave to see: dents, dead lamps, broken glass, bumpers that hang and then stay behind on the road.
void ARallyCar::Wreck(const FRallyView& V, const ARallyWorld& World, float Dt)
{
	const rally::Damage& H = V.Harm; const FFit& F = Fits(Kind); UMaterialInstanceDynamic* const Mats[] = { Look, Panes, Covers };
	if (H.Serial != HarmSeen)
	{
		HarmSeen = H.Serial; TArray<rally::Dent> L; for (const rally::Dent& D : H.Dents) L.Add(D); L.Sort([](const rally::Dent& A, const rally::Dent& B) { return A.Depth > B.Depth; }); auto Four = [](const bool (&B)[4]) { return FLinearColor(B[0], B[1], B[2], B[3]); };
		for (UMaterialInstanceDynamic* M : Mats)
		{
			if (!M) continue; M->SetVectorParameterValue(TEXT("LampsOut"), Four(H.Lamp)); M->SetVectorParameterValue(TEXT("GlassOut"), Four(H.Glass));
			for (int32 I = 0; I < 8; I++)
			{
				FLinearColor A(0, 0, 0, 0), B(0, 0, 0, 1);
				// The blow was measured on a round body; the panel is a little further out. A tree leaves an upright trough, the ground a round dent.
				if (L.IsValidIndex(I)) { const rally::Dent& D = L[I]; const rally::Vec3 P = D.P - D.Dir * .10f; const FVector At = ToUE(P.X / F.Sc.X, (P.Y - F.Y) / F.Sc.Y, P.Z / F.Sc.Z), To = ToUE(D.Dir) * FMath::Min(D.Depth, .38f); A = FLinearColor(At.X, At.Y, At.Z, D.Width * 115); B = FLinearColor(To.X, To.Y, To.Z, FMath::Abs(D.Dir.Y) > .5f ? 1.f : .45f); }
				M->SetVectorParameterValue(FName(*FString::Printf(TEXT("DentA%d"), I)), A); M->SetVectorParameterValue(FName(*FString::Printf(TEXT("DentB%d"), I)), B);
			}
		}
		for (UStaticMeshComponent* C : Shell) { C->SetEvaluateWorldPositionOffset(L.Num() > 0); C->SetBoundsScale(L.Num() ? 1.4f : 1.f); }
	}
	for (int32 I = 0; I < 2; I++)
	{
		using Dm = rally::Damage; UStaticMeshComponent *C = Shell[6 + I], *S = Shed[I]; const Dm::Part State = I ? H.BumperR : H.BumperF; FFall& Q = Falls[I]; const float R = H.Crush[I ? Dm::RearRight : Dm::FrontRight], Lf = H.Crush[I ? Dm::RearLeft : Dm::FrontLeft], Side = R >= Lf ? 1.f : -1.f;
		if (State == Dm::Part::Loose)
		{
			// Hangs from the mounting on its whole side and rattles with the speed.
			const float Rattle = FMath::Sin((float)FPlatformTime::Seconds() * 31 + I) * FMath::Min(FMath::Abs(V.Speed) * .0006f, .012f); const FQuat Hang = FQuat(FVector::ForwardVector, -Side * (.13f + Rattle)) * FQuat(FVector::UpVector, Side * (I ? -.05f : .05f)); const FVector Pin(I ? -190 : 190, -Side * 55, 5);
			C->SetRelativeLocationAndRotation(C->GetRelativeLocation() + Pin - Hang.RotateVector(Pin), Hang);
		}
		else C->SetRelativeRotation(FQuat::Identity);
		C->SetVisibility(State != Dm::Part::Gone); if (State != Dm::Part::Gone) { if (Q.bOff) { Q.bOff = false; S->SetVisibility(false); } continue; }
		if (!C->GetStaticMesh()) continue;
		if (!Q.bOff)
		{
			Q.bOff = true; Q.bLies = false; S->SetStaticMesh(C->GetStaticMesh()); S->SetMaterial(0, Look); S->SetEvaluateWorldPositionOffset(true); S->SetBoundsScale(1.6f); S->SetWorldTransform(C->GetComponentTransform()); S->SetVisibility(true);
			Q.Vel = V.Vel * .55f + FVector(0, 0, 230) + FVector::CrossProduct(V.Up, V.Fwd) * Side * 140; Q.Spin = FVector(1.6f * Side, 2.4f, .9f);
		}
		if (Q.bLies || Dt <= 0) continue;
		// The mesh has its origin in the middle of the car, so it is turned about its own middle.
		const FVector Mid = C->GetStaticMesh()->GetBounds().Origin * S->GetComponentScale(); FQuat T = S->GetComponentQuat(); FVector P = S->GetComponentLocation() + T.RotateVector(Mid); const float Step = FMath::Min(Dt, .05f); Q.Vel.Z -= 981 * Step; P += Q.Vel * Step;
		const float Floor = World.Ground(P.Y / 100, -P.X / 100) * 100 + 14; const bool bDown = P.Z < Floor; if (bDown) { P.Z = Floor; if (Q.Vel.Z < 0) Q.Vel.Z *= -.3f; Q.Vel.X *= .72f; Q.Vel.Y *= .72f; Q.Spin *= .7f; if (Q.Vel.Size() < 60) Q.bLies = true; }
		if (!Q.Spin.IsNearlyZero()) T = FQuat(Q.Spin.GetSafeNormal(), Q.Spin.Size() * Step) * T;
		// On the ground it tips over onto its flat side; it only lies still once it is flat.
		if (bDown) { const FVector Up = T.GetUpVector(), Want = Up.Z < 0 ? FVector::DownVector : FVector::UpVector; const FQuat Flat = FQuat::FindBetweenNormals(Up, Want) * T; T = FQuat::Slerp(T, Flat, FMath::Min(1.f, Step * 9)); if (FMath::Abs(Up.Z) < .985f) Q.bLies = false; }
		S->SetWorldLocationAndRotation(P - T.RotateVector(Mid), T);
	}
}

float ARallyCar::WheelX() const { return Fits(Kind).Wx; }

void ARallyCar::Follow(const FRallyView& V, const FRallySim& Sim, const ARallyWorld& World, float Dt)
{
	if (V.Kind != Kind || V.Style != Style) Dress(V.Kind, V.Style); if (V.Livery != Livery) Wear(V.Livery); const FFit& F = Fits(Kind);	const FRotator Turn = FRotationMatrix::MakeFromXZ(V.Fwd, V.Up).Rotator(); Body->SetWorldLocationAndRotation(V.Pos, Turn);
	const FVector Fit(F.Sc.Z, F.Sc.X, F.Sc.Y); for (UStaticMeshComponent* C : Shell) { C->SetRelativeLocation(FVector(0, 0, F.Y * 100)); C->SetRelativeScale3D(Fit); }
	Wreck(V, World, Sim.Mode == ERallyMode::Pause ? 0 : Dt);
	Shell[4]->SetRelativeScale3D(FVector(F.Sc.Z, F.Sc.X, F.Sc.X)); Shell[4]->SetRelativeLocation(FVector(0, 0, (F.Y + .665f * (F.Sc.Y - F.Sc.X)) * 100));
	const FVector Hand = ToUE(-.36 * F.Sc.X, .272 * F.Sc.Y + F.Y, -.02 * F.Sc.Z); const FQuat Rake(FVector::RightVector, -.36f), Spin(FVector::ForwardVector, V.Steer * UE_PI * 1.5f);
	SteeringWheel->SetRelativeLocationAndRotation(Hand, Rake * Spin); SteeringWheel->SetRelativeScale3D(FVector(F.Sc.X));
	for (int32 I = 0; I < 4; I++)
	{
		const FRallyView::FWheel& W = V.Wheels[I]; const bool bLeft = I % 2 == 0; const FVector At = ToUE(bLeft ? -F.Wx : F.Wx, V.HubY + W.C, W.Z); const FQuat Aim(FVector::UpVector, W.Steer);
		const FQuat Roll(FVector::RightVector, W.Spin); const FVector Size(F.Wheel, bLeft ? -F.Wheel : F.Wheel, F.Wheel);
		Wheels[I]->SetRelativeLocationAndRotation(At, Aim * Roll); Wheels[I]->SetRelativeScale3D(Size); Calipers[I]->SetRelativeLocationAndRotation(At, Aim); Calipers[I]->SetRelativeScale3D(Size);
		if (Kind == 4) { const float Mx = .34f, My = -.10f, Dx = F.Wx - .06f - Mx, Dy = V.HubY + W.C - My, An = FMath::Atan2(Dy, Dx), Ln = FMath::Sqrt(Dx * Dx + Dy * Dy); Arms[I]->SetRelativeLocationAndRotation(ToUE(bLeft ? -Mx : Mx, My, W.Z), FQuat(FVector::ForwardVector, bLeft ? -An : An)); Arms[I]->SetRelativeScale3D(FVector(1, bLeft ? -Ln : Ln, 1));
			// The shock hangs between its tower on the frame and a point on the arm, and gets shorter as the wheel comes up.
			const float Tx = .40f, Ty = .34f, Ex = Mx + Dx * .74f - Tx, Ey = My + Dy * .74f + .03f - Ty, Sa = FMath::Atan2(Ey, Ex), Sl = FMath::Sqrt(Ex * Ex + Ey * Ey);
			Shocks[I]->SetRelativeLocationAndRotation(ToUE(bLeft ? -Tx : Tx, Ty, W.Z), FQuat(FVector::ForwardVector, bLeft ? -Sa : Sa)); Shocks[I]->SetRelativeScale3D(FVector(1, bLeft ? -Sl : Sl, 1)); }
	}

	if (Look)
	{
		// It gets dirtier the further it is driven on loose ground, and starts nearly clean.
		const float Snowy = Sim.Stage ? (float)Sim.Stage->Trend(rally::Surf::Snow, V.S) : 0; const bool bLoose = V.Wheels[2].On != rally::Surf::Tarmac; if (V.S < 20) Dirt = .12f; else if (bLoose) Dirt = FMath::Min(.8f, Dirt + V.Speed * Dt * .00016f);
		Look->SetScalarParameterValue(TEXT("Brake"), V.Brake > .05f ? 1 : 0); Look->SetScalarParameterValue(TEXT("Dirt"), Dirt); Look->SetScalarParameterValue(TEXT("Snow"), Snowy); Look->SetScalarParameterValue(TEXT("Revs"), V.Rpm / V.MaxRpm);
	}
	const bool bMenu = Sim.Mode == ERallyMode::Menu; const int32 Cam = bMenu ? 3 : Sim.Camera; Shake = FMath::Max(Shake * FMath::Exp(-Dt * 8), FMath::Min(V.Impact, 1.f)); Orbit += Dt * .05f;
	for (UStaticMeshComponent* C : Outside) C->SetVisibility(Cam >= 2 || C == Shell[2]); SteeringWheel->SetVisibility(true); Shell[0]->SetVisibility(true); if (Look) Look->SetScalarParameterValue(TEXT("Inside"), Cam == 1 ? InsideGlow : 0);
	FVector At; FRotator Aim; auto Above = [&](FVector P) { P.Z = FMath::Max(P.Z, World.Ground(P.Y / 100, -P.X / 100) * 100 + 45); return P; };
	if (Pose > 0) { const float A = FMath::DegreesToRadians(Pose); const FVector Dir = Turn.RotateVector(ToUE(FMath::Sin(A), 0, FMath::Cos(A)) / 100); At = Above(V.Pos + Dir * 400 + FVector(0, 0, 70)); Aim = (V.Pos + FVector(0, 0, 12) - At).Rotation(); }
	else if (Cam == 3) { const float A = Sim.bGarage ? 2.45f + Orbit * 3 : 2.45f + .5f * FMath::Sin(Orbit); const FVector Dir = Turn.RotateVector(ToUE(FMath::Sin(A), 0, FMath::Cos(A)) / 100); At = Above(V.Pos + Dir * (Sim.bGarage ? 680 : 580) + FVector(0, 0, 85)); Aim = (V.Pos + FVector(0, 0, 25) - At).Rotation(); Aim.Yaw -= Sim.bGarage ? 14 : 10; }
	else if (Cam == 2)
	{
		const FVector Way = (FVector(V.Fwd.X, V.Fwd.Y, 0) + FVector(V.Vel.X, V.Vel.Y, 0) * .00035).GetSafeNormal(); if (Chase.IsNearlyZero() || WasCamera != Cam) Chase = Way; Chase = FMath::Lerp(Chase, Way, 1 - FMath::Exp(-Dt * 5.5f)).GetSafeNormal();
		At = Above(V.Pos - Chase * (550 + FMath::Clamp(V.Speed, 0.f, 50.f) * 1.8f) + FVector(0, 0, 185)); Aim = (V.Pos + FVector(0, 0, 60) + Chase * 100 - At).Rotation();
	}
	else
	{
		const FVector P = Cam == 0 ? ToUE(0, F.Sc.Y * .66 + F.Y, -.35 * F.Sc.Z) : ToUE(-.36 * F.Sc.X, .625 * F.Sc.Y + F.Y, .46 * F.Sc.Z);
		At = V.Pos + Turn.RotateVector(P + FVector(0, 0, Shake * 1.2f * FMath::Sin(FPlatformTime::Seconds() * 90))); Aim = (Turn.Quaternion() * FQuat(FVector::RightVector, Cam == 0 ? .03f : .045f)).Rotator();
	}
	WasCamera = Cam; Eye->SetWorldLocationAndRotation(At, Aim);
	// The setting is the vertical field of view; Unreal wants the horizontal one.
	FVector2D Size(16, 9); if (GEngine && GEngine->GameViewport) GEngine->GameViewport->GetViewportSize(Size); const double Tall = FMath::Tan(FMath::DegreesToRadians((bMenu ? 34.f : (float)Sim.Cfg.FovDegrees) / 2.0)); Eye->SetFieldOfView((float)FMath::RadiansToDegrees(2 * FMath::Atan(Tall * Size.X / FMath::Max(1.0, Size.Y))));
	Eye->PostProcessSettings.bOverride_DepthOfFieldFstop = true; Eye->PostProcessSettings.DepthOfFieldFstop = 11;
}

// ---- player

bool ARallyPlayer::InputKey(const FInputKeyEventArgs& Args)
{
	const ARallyGame* G = GetWorld()->GetAuthGameMode<ARallyGame>();
	if (G && G->Sim && Args.Event == IE_Pressed && G->Sim->Key(Args.Key)) return true;
	return Super::InputKey(Args);
}

void ARallyPlayer::PlayerTick(float Dt)
{
	Super::PlayerTick(Dt); const ARallyGame* G = GetWorld()->GetAuthGameMode<ARallyGame>(); if (!G || !G->Sim) return;
	rally::KeyboardDriver::Keys K; K.Left = IsInputKeyDown(EKeys::Left); K.Right = IsInputKeyDown(EKeys::Right); K.Up = IsInputKeyDown(EKeys::Up); K.Down = IsInputKeyDown(EKeys::Down); K.Space = IsInputKeyDown(EKeys::SpaceBar); G->Sim->SetKeys(K);
}

// ---- drawn over the picture

namespace
{
enum EFace { Plain, Strong, Title };
FSlateFontInfo Face(EFace F, float Pixels)
{
	static TSharedPtr<const FCompositeFont> Fonts[3]; const TCHAR* Files[] = { TEXT("BarlowCondensed-Medium.ttf"), TEXT("BarlowCondensed-SemiBold.ttf"), TEXT("BarlowCondensed-BoldItalic.ttf") };
	if (!Fonts[F]) Fonts[F] = MakeShared<FStandaloneCompositeFont>(NAME_None, FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir() / TEXT("Rally/Fonts") / Files[F]), EFontHinting::Default, EFontLoadingPolicy::LazyLoad);
	return FSlateFontInfo(Fonts[F], FMath::Max(6.f, FMath::RoundToFloat(Pixels * .75f)));
}
/// The canvas only draws text that has a font object, even though the letters come from the files above.
const UFont* Carrier() { static TStrongObjectPtr<UFont> F; if (!F) { F.Reset(NewObject<UFont>()); F->FontCacheType = EFontCacheType::Runtime; } return F.Get(); }
const TCHAR* Help(int32 Row, const FRallySim& S)
{
	static FString T; const auto& Car = rally::CarSpec::All()[S.Cfg.Car];
	if (S.bGarage) { if (Row == 0) { T = UTF8_TO_TCHAR(Car.Blurb.c_str()); return *T; } return Row == 3 ? TEXT("Automatic changes gear for you. Manual uses the shifter or paddles.") : Row == 4 ? TEXT("Which wheels the engine drives.") : TEXT(""); }
	switch (Row)
	{
	case 0: return TEXT("Every stage is new. Reach each hidden control at exactly the right time.");
	case 1: return TEXT("Choose the vehicle, its body, livery, gearbox and drivetrain.");
	case 2: T = UTF8_TO_TCHAR(rally::Stage::MapBlurb(S.Map)); return *T;
	case 3: return TEXT("How fast the stage has to be driven to arrive on time.");
	case 4: return TEXT("Reads the bends out loud before you get there.");
	case 5: return TEXT("Press L to change station while driving.");
	case 6: return S.Cfg.DamageLevel == 0 ? TEXT("Crashes leave no mark.") : S.Cfg.DamageLevel == 1 ? TEXT("Crashes show on the car but it drives as before.") : TEXT("Bent steering, punctures and leaks change how it drives. Restarting repairs it.");
	case 7: return TEXT("Move each control when asked. Backspace skips one.");
	default: return TEXT("");
	}
}
}
void ARallyHud::NotifyHitBoxClick(FName Box)
{
	Super::NotifyHitBoxClick(Box); const ARallyGame* G = GetWorld()->GetAuthGameMode<ARallyGame>(); if (!G || !G->Sim || G->Sim->Mode == ERallyMode::Run) return;
	const int32 N = Box.GetNumber() - 1; if (Box.GetPlainNameString() == TEXT("Opt")) { G->Sim->Pick(N / 16, N % 16); return; }
	if (N >= 0 && N < G->Sim->Rows().Num()) { G->Sim->Row = N; if (!G->Sim->Rows()[N].Options.Num()) G->Sim->Press(); }
}

void ARallyHud::DrawHUD()
{
	Super::DrawHUD(); const ARallyGame* G = GetWorld()->GetAuthGameMode<ARallyGame>(); if (!G || !G->Sim || !G->Sim->Stage || !Canvas || (G->Car && G->Car->Pose > 0)) return;
	const FRallySim& S = *G->Sim; const FRallyView& V = G->View; const float U = Canvas->ClipY / 1080.f, W = Canvas->ClipX, H = Canvas->ClipY, Lean = .22f;
	const FLinearColor Dark(.006f, .009f, .014f, .72f), White(1, 1, 1, .95f), Dim(.68f, .72f, .78f, .9f), Amber(1, .47f, .05f), Green(.16f, .80f, .36f), Red(1, .14f, .09f), Blue(.32f, .62f, 1), Ink(.012f, .014f, .018f);
	const TSharedRef<FSlateFontMeasure> Ruler = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
	auto Wide = [&](const FString& T, float Size, EFace F) { return (float)Ruler->Measure(T, Face(F, Size * U)).X; };
	auto Text = [&](const FString& T, float X, float Y, float Size, FLinearColor C, float Align = 0, EFace F = Strong) { FCanvasTextItem I(FVector2D(FMath::RoundToFloat(X - Wide(T, Size, F) * Align), FMath::RoundToFloat(Y)), FText::FromString(T), Face(F, Size * U), C); I.Font = Carrier(); I.BlendMode = SE_BLEND_Translucent; Canvas->DrawItem(I); };
	// Four corners in order, with a colour each; the edges are softened by drawing thin fading strips around them.
	auto Tri = [&](FVector2D A, FVector2D B, FVector2D C, FLinearColor Ca, FLinearColor Cb, FLinearColor Cc) { FCanvasTriangleItem I(A, B, C, GWhiteTexture); I.TriangleList[0].V0_Color = Ca; I.TriangleList[0].V1_Color = Cb; I.TriangleList[0].V2_Color = Cc; I.BlendMode = SE_BLEND_Translucent; Canvas->DrawItem(I); };
	auto Quad = [&](const FVector2D (&P)[4], const FLinearColor (&C)[4])
	{
		Tri(P[0], P[1], P[2], C[0], C[1], C[2]); Tri(P[0], P[2], P[3], C[0], C[2], C[3]); const FVector2D Mid = (P[0] + P[1] + P[2] + P[3]) / 4;
		for (int32 I = 0; I < 4; I++) { const int32 J = (I + 1) % 4; const FVector2D E = P[J] - P[I]; if (FMath::Abs(E.X) < .01 || FMath::Abs(E.Y) < .01) continue; FVector2D N = FVector2D(-E.Y, E.X).GetSafeNormal() * 1.2; if (FVector2D::DotProduct(N, P[I] - Mid) < 0) N = -N; const FLinearColor Ci(C[I].R, C[I].G, C[I].B, 0), Cj(C[J].R, C[J].G, C[J].B, 0); Tri(P[I], P[J], P[J] + N, C[I], C[J], Cj); Tri(P[I], P[J] + N, P[I] + N, C[I], Cj, Ci); }
	};
	// A leaning plate: the shape everything in the game is drawn on. Right: colour at its right end, for plates that fade away.
	auto Slab = [&](float X, float Y, float Wd, float Ht, FLinearColor C, const FLinearColor* Right = nullptr) { const float K = Ht * Lean; const FLinearColor R = Right ? *Right : C; Quad({ { X + K, Y }, { X + Wd + K, Y }, { X + Wd, Y + Ht }, { X, Y + Ht } }, { C, R, R, C }); };
	auto Shade = [&](float Width, float Deep) { const int32 N = 96; for (int32 I = 0; I < N; I++) { const float A = FMath::FloorToFloat(Width * I / N), B = FMath::FloorToFloat(Width * (I + 1) / N), Q = 1 - (I + .5f) / N; DrawRect(FLinearColor(.004f, .006f, .010f, Deep * Q * Q * (3 - 2 * Q)), A, 0, B - A, H); } };
	float Mx = -1, My = -1; static FVector2D Last; bool bMoved = false; if (GetOwningPlayerController() && GetOwningPlayerController()->GetMousePosition(Mx, My) && FVector2D(Mx, My) != Last) { Last = FVector2D(Mx, My); bMoved = true; }
	auto Glow = [&](float X, float Y, float Wd, float Ht) { const FLinearColor Gone(1, .47f, .05f, .02f), From(1, .47f, .05f, .34f); Slab(X, Y, Wd, Ht, From, &Gone); Slab(X, Y, 7 * U, Ht, Amber); };
	auto List = [&](float X, float Y, float Wd)
	{
		const TArray<FRallySim::FRow> R = S.Rows(); const float Rh = 60 * U; if (bMoved) { const int32 I = FMath::FloorToInt((My - Y) / Rh); if (Mx > X && Mx < X + Wd && I >= 0 && I < R.Num()) G->Sim->Row = I; }
		for (int32 I = 0; I < R.Num(); I++)
		{
			const bool On = I == S.Row; const float Ry = Y + I * Rh; if (On) Glow(X, Ry, Wd, Rh - 8 * U);
			Text(R[I].Name, X + 34 * U, Ry + 7 * U, 32, On ? White : Dim); if (!R[I].Value.IsEmpty()) Text(R[I].Value, X + Wd - 14 * U, Ry + 7 * U, 32, On ? Amber : White, 1);
			AddHitBox(FVector2D(X, Ry), FVector2D(Wd, Rh - 8 * U), FName(TEXT("Row"), I + 1), true);
		}
		return Y + R.Num() * Rh;
	};
	if (S.Mode == ERallyMode::Menu && S.bGarage)
	{
		const float X = 90 * U, Wd = 760 * U; Shade(FMath::Min(W, 1250 * U), .94f); Text(TEXT("GARAGE"), X, 66 * U, 96, White, 0, Title); Slab(X, 176 * U, 96 * U, 6 * U, Amber);
		const TArray<FRallySim::FRow> R = S.Rows(); float Y = 214 * U;
		for (int32 I = 0; I < R.Num(); I++)
		{
			const bool On = I == S.Row; const float Top = Y; if (!R[I].Options.Num()) { Y += 8 * U; if (On) Glow(X, Y, 250 * U, 52 * U); Text(R[I].Name, X + 34 * U, Y + 7 * U, 32, On ? White : Dim); AddHitBox(FVector2D(X, Y), FVector2D(250 * U, 52 * U), FName(TEXT("Row"), I + 1), true); if (bMoved && Mx > X && Mx < X + 250 * U && My > Y && My < Y + 52 * U) G->Sim->Row = I; Y += 60 * U; continue; }
			Text(R[I].Name, X + 4 * U, Y, 25, On ? Amber : Dim, 0, Plain); Y += 34 * U; const int32 N = R[I].Options.Num(); const bool bPaint = I == 2; const float Gap = 10 * U, Cw = bPaint ? 96 * U : (Wd - Gap * (N - 1)) / N, Ch = bPaint ? 46 * U : 50 * U;
			for (int32 J = 0; J < N; J++)
			{
				const float Cx = X + J * (Cw + Gap); const bool Now = J == R[I].Now;
				if (bPaint) { const FRallySim::FLivery& L = FRallySim::Liveries[J]; auto Vivid = [](FLinearColor C) { C.A = 1; return C; }; if (Now) Slab(Cx - 5 * U, Y - 4 * U, Cw + 8 * U, Ch + 8 * U, On ? Amber : White); Slab(Cx, Y, Cw, Ch, Vivid(L.A)); Slab(Cx + Cw * .56f, Y, Cw * .20f, Ch, Vivid(L.B)); Slab(Cx + Cw * .80f, Y, Cw * .08f, Ch, Vivid(L.C)); }
				else { Slab(Cx, Y, Cw - 8 * U, Ch, Now ? (On ? Amber : FLinearColor(.86f, .88f, .90f, .95f)) : FLinearColor(.10f, .12f, .15f, .72f)); float Sz = 28; while (Sz > 18 && Wide(R[I].Options[J], Sz, Strong) > Cw - 26 * U) Sz -= 1; Text(R[I].Options[J], Cx + Cw / 2 + 1 * U, Y + Ch / 2 - Sz * .62f * U, Sz, Now ? Ink : White, .5f); }
				AddHitBox(FVector2D(Cx, Y), FVector2D(Cw, Ch), FName(TEXT("Opt"), I * 16 + J + 1), true);
			}
			if (bPaint) Text(R[I].Value, X + N * (Cw + Gap) + 14 * U, Y + 6 * U, 28, White); Y += Ch + 22 * U; if (bMoved && Mx > X && Mx < X + Wd && My > Top && My < Y - 10 * U) G->Sim->Row = I;
		}
		Text(Help(S.Row, S), X + 4 * U, Y + 6 * U, 25, Dim, 0, Plain);
		// What the numbers behind it say.
		const rally::CarSpec& C = rally::CarSpec::All()[S.Cfg.Car]; float Hp = 0; for (const rally::TorquePoint& Q : C.Torque) if (Q.Rpm <= C.MaxRpm) Hp = FMath::Max(Hp, Q.Nm * Q.Rpm / 7127.f);
		const FString Facts[][2] = { { FString::Printf(TEXT("%d hp"), FMath::RoundToInt(Hp / 5) * 5), TEXT("Power") }, { FString::Printf(TEXT("%.0f kg"), C.Mt()), TEXT("Weight") }, { FString::FromInt((int32)C.Ratios.size()), TEXT("Gears") } }; float Fx = W - 60 * U; const float Fy = H - 128 * U; for (int32 I = 2; I >= 0; I--) { const float Fw = FMath::Max(Wide(Facts[I][0], 44, Title), 80 * U) + 44 * U; Fx -= Fw; Slab(Fx, Fy, Fw, 84 * U, Dark); Text(Facts[I][1], Fx + 30 * U, Fy + 6 * U, 22, Dim, 0, Plain); Text(Facts[I][0], Fx + 24 * U, Fy + 28 * U, 44, White, 0, Title); Fx -= 10 * U; }
	}
	else if (S.Mode == ERallyMode::Menu)
	{
		const float X = 90 * U, Wd = 640 * U; Shade(FMath::Min(W, 1150 * U), .92f);
		Text(TEXT("TSD RALLY"), X, 74 * U, 118, White, 0, Title); Slab(X, 204 * U, 88 * U, 6 * U, Amber); Text(TEXT("TIME  SPEED  DISTANCE"), X + 108 * U, 191 * U, 27, Dim);
		const float End = List(X, 268 * U, Wd); Text(Help(S.Row, S), X + 34 * U, End + 14 * U, 25, Dim, 0, Plain);
		const FString Road = S.Waiting() ? FString(TEXT("Building the stage...")) : FString::Printf(TEXT("%.1f km"), (S.Stage->FinishS - S.Stage->StartS) / 1000.0); Text(Road, W - 60 * U, H - 98 * U, 48, White, 1, Title); Text(UTF8_TO_TCHAR(S.Stage->Name.c_str()), W - 60 * U, H - 128 * U, 27, Dim, 1);
	}
	else
	{
		// Bottom right: gear, speed, and the revs as leaning bars that light up one by one.
		{
			const float Pw = 400 * U, Ph = 124 * U, Px = W - Pw - 62 * U, Py = H - Ph - 74 * U; const bool Hot = V.Rpm > V.MaxRpm * .92f; Slab(Px, Py, Pw, Ph, Dark); Slab(Px, Py, 104 * U, Ph, Hot ? Red : Amber);
			Text(V.Gear < 0 ? TEXT("R") : V.Gear == 0 ? TEXT("N") : *FString::FromInt(V.Gear), Px + 64 * U, Py - 6 * U, 108, Hot ? White : Ink, .5f, Title); Text(FString::Printf(TEXT("%.0f"), FMath::Abs(V.Speed) * 3.6f), Px + Pw - 78 * U, Py + 4 * U, 92, White, 1, Title); Text(TEXT("km/h"), Px + Pw - 66 * U, Py + 62 * U, 26, Dim);
			const int32 N = 26; const float Bw = (Pw + 6 * U) / N, Rp = FMath::Clamp(V.Rpm / V.MaxRpm, 0.f, 1.f); for (int32 I = 0; I < N; I++) { const float Q = (I + .5f) / N; const bool Lit = Q < Rp; FLinearColor C = Q > .90f ? Red : Q > .74f ? Amber : White; if (!Lit) C = FLinearColor(C.R * .4f, C.G * .4f, C.B * .4f, .32f); Slab(Px - 8 * U + I * Bw, Py + Ph + 8 * U, Bw - 5 * U, 22 * U, C); }
		}
		// Left of the speed: the car from above, once something is broken. White is whole, red is wrecked.
		if (const rally::Damage& Hm = V.Harm; Hm.Mode != rally::Damage::Off && Hm.Total() > .015f)
		{
			using Dm = rally::Damage; const float Pw = 150 * U, Ph = 124 * U, Px = W - 400 * U - 62 * U - Pw - 16 * U, Py = H - Ph - 74 * U; Slab(Px, Py, Pw, Ph, Dark);
			auto Worse = [&](float Q) { Q = FMath::Clamp(Q, 0.f, 1.f); FLinearColor C = Q < .5f ? FMath::Lerp(FLinearColor(.62f, .66f, .72f), Amber, Q * 2) : FMath::Lerp(Amber, Red, Q * 2 - 1); C.A = .55f + .4f * Q; return C; };
			const float Cx = Px + Pw / 2 + 14 * U, Cy = Py + Ph / 2, Hw = 21 * U, Hl = 47 * U, B = 8 * U, G2 = 2 * U; auto Box = [&](float X, float Y, float Wd, float Ht, FLinearColor C) { DrawRect(C, FMath::RoundToFloat(X), FMath::RoundToFloat(Y), FMath::RoundToFloat(Wd), FMath::RoundToFloat(Ht)); }; const float Third = Hw * 2 / 3;
			for (int32 E = 0; E < 2; E++) for (int32 I = 0; I < 3; I++) Box(Cx - Hw + I * Third, E ? Cy + Hl - B : Cy - Hl, Third - G2, B, Worse(Hm.Crush[(E ? Dm::RearLeft : Dm::FrontLeft) + I] / .35f));
			Box(Cx - Hw, Cy - Hl + B + G2, B * .7f, (Hl - B - G2) * 2, Worse(Hm.Crush[Dm::Left] / .35f)); Box(Cx + Hw - B * .7f - G2, Cy - Hl + B + G2, B * .7f, (Hl - B - G2) * 2, Worse(Hm.Crush[Dm::Right] / .35f));
			const float In = Hw - B * .7f - 3 * U; Box(Cx - In - G2 / 2, Cy - Hl + B + 5 * U, In * 2, 20 * U, Worse(FMath::Max3(Hm.Engine * 1.6f, (Hm.Heat - .6f) * 2.5f, Hm.Leak > 0 ? .35f : 0.f))); Box(Cx - In - G2 / 2, Cy - 6 * U, In * 2, 28 * U, Worse(Hm.Crush[Dm::Roof] / .3f));
			for (int32 I = 0; I < 4; I++) { const rally::Damage::Corner& Q = Hm.Corners[I]; Box(I & 1 ? Cx + Hw + 3 * U : Cx - Hw - 14 * U, I < 2 ? Cy - 37 * U : Cy + 15 * U, 10 * U, 22 * U, Worse(FMath::Max3(FMath::Abs(Q.Toe) * 11, Q.Tired, Q.Hole > 0 ? .6f + Q.Flat * .4f : 0.f))); }
		}
		// Top left: the rally clock, how far along, and how early or late.
		{
			const float X = 40 * U, Y = 36 * U, Pw = 390 * U; const FString Name = UTF8_TO_TCHAR(S.Stage->Name.c_str()); const float Tw = Wide(Name, 24, Strong) + 40 * U; Slab(X + 21 * U, Y, Tw, 34 * U, Amber); Text(Name, X + 44 * U, Y + 2 * U, 24, Ink);
			Slab(X, Y + 38 * U, Pw, 86 * U, Dark); Text(FRallySim::Clock(V.LapTime), X + 34 * U, Y + 36 * U, 68, V.Finished ? Green : White, 0, Title); if (V.Timed) { Text(FString::Printf(TEXT("%d"), S.Stage->CastAt(V.S)), X + Pw - 14 * U, Y + 38 * U, 44, White, 1, Title); Text(TEXT("target km/h"), X + Pw - 18 * U, Y + 86 * U, 22, Dim, 1, Plain); }
			const double Total = S.Stage->FinishS - S.Stage->StartS; if (Total > 1) { const float Done = (float)FMath::Clamp((V.S - S.Stage->StartS) / Total, 0.0, 1.0); Slab(X - 3 * U, Y + 128 * U, Pw, 7 * U, FLinearColor(.5f, .54f, .6f, .35f)); if (Done > .002f) Slab(X - 3 * U, Y + 128 * U, Pw * Done, 7 * U, White); }
			if (V.Timed && S.Cfg.Computer)
			{
				const float Gy = Y + 146 * U, Gw = Pw - 6 * U, Late = FMath::Clamp((float)V.Late, -5.f, 5.f), Off = FMath::Abs((float)V.Late); const FLinearColor C = Off < 1 ? Green : Off < 3 ? Amber : Red; Slab(X - 14 * U, Gy, Gw, 40 * U, Dark); const float Mid = X - 14 * U + Gw / 2, Len = Late / 5 * (Gw / 2 - 12 * U); if (FMath::Abs(Len) > 1) Slab(Len > 0 ? Mid : Mid + Len, Gy + 7 * U, FMath::Abs(Len), 26 * U, FLinearColor(C.R, C.G, C.B, .55f)); Slab(Mid - 2 * U, Gy, 4 * U, 40 * U, White);
				Text(FString::Printf(TEXT("%.1f s %s"), Off, V.Late > 0 ? TEXT("late") : TEXT("early")), X + 14 * U, Gy + 5 * U, 25, White); Text(FString::Printf(TEXT("%.1f points"), V.Points), X - 24 * U + Gw, Gy + 5 * U, 25, White, 1);
			}
			else if (V.Timed) Text(FString::Printf(TEXT("%.1f points"), V.Points), X + 14 * U, Y + 144 * U, 25, White);
		}
		// Top middle: the next pace note with its bend drawn as an arrow, and the one after it.
		{
			const rally::Note *A = nullptr, *B = nullptr; const float Ahead = FMath::Max(45.f, V.Speed * 3.6f); for (const rally::Note& N : S.Stage->Notes) { if (N.S <= V.S - 3) continue; if (!A) { if (N.S > V.S + Ahead) break; A = &N; } else { if (N.S < V.S + Ahead * 1.8f) B = &N; break; } }
			auto Tint = [&](const rally::Note& N) { return N.Severity == 0 ? Blue : N.Severity <= 2 ? Red : N.Severity <= 4 ? Amber : Green; };
			if (A)
			{
				const FString T = UTF8_TO_TCHAR(A->Text.c_str()); const bool bBend = A->Dir != 0; const float Tw = Wide(T, 48, Strong), Iw = 92 * U, Pw = Iw + Tw + 62 * U, Ph = 78 * U, X = W / 2 - Pw / 2, Y = 36 * U; const FLinearColor C = Tint(*A); Slab(X, Y, Pw, Ph, Dark); Slab(X, Y, Iw, Ph, C); Text(T, X + Iw + 32 * U, Y + 9 * U, 48, White);
				const FVector2D Mid(X + Iw / 2 + Ph * Lean / 2, Y + Ph / 2); const float Th = 9 * U; auto Bar = [&](FVector2D P, FVector2D Q) { const FVector2D N = FVector2D(-(Q - P).Y, (Q - P).X).GetSafeNormal() * Th / 2; Quad({ P + N, Q + N, Q - N, P - N }, { Ink, Ink, Ink, Ink }); };
				if (bBend) { static const float Turns[] = { 0, 168, 118, 88, 64, 42, 24, 14 }; const float An = FMath::DegreesToRadians(Turns[FMath::Clamp(A->Severity, 1, 7)]) * FMath::Sign((float)A->Dir), R = 15 * U; FVector2D P = Mid + FVector2D(-FMath::Sign((float)A->Dir) * 12 * U * FMath::Min(1.f, FMath::Abs(An)), 28 * U), D(0, -1); Bar(P, P + D * 24 * U); P += D * 24 * U; const int32 N = 8; for (int32 I = 0; I < N; I++) { D = D.GetRotated(FMath::RadiansToDegrees(An / N)); const FVector2D Q = P + D * (R * FMath::Max(.6f, FMath::Abs(An)) / N); Bar(P - D * U, Q + D * U); P = Q; } Bar(P, P + D * 9 * U); P += D * 8 * U; const FVector2D Sd(-D.Y, D.X); Tri(P + Sd * 13 * U, P - Sd * 13 * U, P + D * 18 * U, Ink, Ink, Ink); }
				else Text(TEXT("!"), Mid.X, Y - 1 * U, 66, Ink, .5f, Title);
				if (B) { const FString Tb = UTF8_TO_TCHAR(B->Text.c_str()); const float Bw = Wide(Tb, 28, Strong) + 46 * U, Bx = W / 2 - Bw / 2 - 10 * U; Slab(Bx, Y + Ph + 6 * U, Bw, 40 * U, Dark); Slab(Bx, Y + Ph + 6 * U, 8 * U, 40 * U, Tint(*B)); Text(Tb, Bx + 28 * U, Y + Ph + 8 * U, 28, Dim); }
			}
		}
		if (S.Mode == ERallyMode::Pause && !G->Posing()) { DrawRect(FLinearColor(0, 0, 0, .35f), 0, 0, W, H); Shade(FMath::Min(W, 1000 * U), .85f); Text(TEXT("PAUSED"), 90 * U, 270 * U, 90, White, 0, Title); Slab(90 * U, 376 * U, 88 * U, 6 * U, Amber); List(90 * U, 410 * U, 460 * U); }
	}
	if (S.Input && S.Input->SetupIndex() >= 0) { DrawRect(FLinearColor(0, 0, 0, .8f), 0, 0, W, H); Text(UTF8_TO_TCHAR(rally::InputSystem::Steps[S.Input->SetupIndex()].Text), W / 2, H * .42f, 46, White, .5f); Slab(W / 2 - 250 * U, H * .52f, 500 * U, 14 * U, FLinearColor(1, 1, 1, .15f)); Slab(W / 2 - 250 * U, H * .52f, 500 * U * S.Input->SetupLevel(), 14 * U, Amber); Text(TEXT("Backspace skips, Esc cancels"), W / 2, H * .58f, 28, Dim, .5f); }
	if (FPlatformTime::Seconds() - S.ToastAt < 3) { const float Tw = Wide(S.Toast, 32, Strong) + 60 * U; Slab(W / 2 - Tw / 2 - 6 * U, H - 246 * U, Tw, 52 * U, Dark); Slab(W / 2 - Tw / 2 - 6 * U, H - 246 * U, 7 * U, 52 * U, Amber); Text(S.Toast, W / 2, H - 240 * U, 32, White, .5f); }
}
// ---- game

ARallyGame::ARallyGame() { PrimaryActorTick.bCanEverTick = true; DefaultPawnClass = nullptr; PlayerControllerClass = ARallyPlayer::StaticClass(); HUDClass = ARallyHud::StaticClass(); }

void ARallyGame::Sky()
{
	UWorld* W = GetWorld(); Sun = W->SpawnActor<AActor>(); USceneComponent* Root = NewObject<USceneComponent>(Sun); Sun->SetRootComponent(Root); Root->RegisterComponent();
	auto Add = [&]<class T>(T*) { T* C = NewObject<T>(Sun); if constexpr (std::is_base_of_v<USceneComponent, T>) { C->SetMobility(EComponentMobility::Movable); C->SetupAttachment(Root); } return C; };
	UDirectionalLightComponent* L = Add((UDirectionalLightComponent*)nullptr); L->SetIntensity(bWinter ? 45000 : 75000); L->bUseTemperature = true; L->Temperature = bWinter ? 5200 : 5600; L->SetWorldRotation(FRotator(bWinter ? -21 : -34, -128, 0)); L->bAtmosphereSunLight = true; L->bCastCloudShadows = true; L->CloudShadowStrength = .55f; L->LightSourceAngle = .55f;
	L->DynamicShadowDistanceMovableLight = 60000; L->bEnableLightShaftBloom = false; L->RegisterComponent();
	USkyAtmosphereComponent* A = Add((USkyAtmosphereComponent*)nullptr); A->RegisterComponent();
	USkyLightComponent* K = Add((USkyLightComponent*)nullptr); K->bRealTimeCapture = true; K->SetIntensity(1); K->RegisterComponent();
	UExponentialHeightFogComponent* F = Add((UExponentialHeightFogComponent*)nullptr); F->SetFogDensity(bWinter ? .022f : .016f); F->SetFogHeightFalloff(.12f); F->SetVolumetricFog(true); F->SetVolumetricFogScatteringDistribution(.55f); F->SetVolumetricFogExtinctionScale(1); F->SetVolumetricFogDistance(9000); F->RegisterComponent();
	if (UMaterialInterface* Cloud = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/EngineSky/VolumetricClouds/m_SimpleVolumetricCloud_Inst.m_SimpleVolumetricCloud_Inst"))) { UVolumetricCloudComponent* C = Add((UVolumetricCloudComponent*)nullptr); C->SetMaterial(Cloud); C->RegisterComponent(); }
	UPostProcessComponent* P = Add((UPostProcessComponent*)nullptr); P->bUnbound = true; FPostProcessSettings& Q = P->Settings;
	Q.bOverride_AutoExposureMinBrightness = Q.bOverride_AutoExposureMaxBrightness = true; Q.AutoExposureMinBrightness = bWinter ? 12.2f : 10.8f; Q.AutoExposureMaxBrightness = 15.5f; Q.bOverride_AutoExposureBias = true; Q.AutoExposureBias = bWinter ? .1f : -.45f;
	Q.bOverride_MotionBlurAmount = Q.bOverride_MotionBlurMax = true; Q.MotionBlurAmount = .35f; Q.MotionBlurMax = 3; Q.bOverride_BloomIntensity = true; Q.BloomIntensity = .5f; Q.bOverride_VignetteIntensity = true; Q.VignetteIntensity = .3f; P->RegisterComponent();
}

void ARallyGame::BeginPlay()
{
	Super::BeginPlay(); int32 TestPort = 0, Map = 0, Seed = 0, Cam = 0; const TCHAR* Cmd = FCommandLine::Get();
	if (!FParse::Value(Cmd, TEXT("RallyTest="), TestPort) && GIsEditor) TestPort = 49556;     // never disturb SimHub or the wheel from inside the editor
	FParse::Value(Cmd, TEXT("RallyMap="), Map); FParse::Value(Cmd, TEXT("RallySeed="), Seed); FParse::Value(Cmd, TEXT("RallyCam="), Cam);
	void* Window = nullptr; if (GEngine->GameViewport && GEngine->GameViewport->GetWindow() && GEngine->GameViewport->GetWindow()->GetNativeWindow()) Window = GEngine->GameViewport->GetWindow()->GetNativeWindow()->GetOSWindowHandle();
	Sim = MakeShared<FRallySim>(); Sim->Start(Window, TestPort); int32 Kind; if (TestPort > 0 && FParse::Value(Cmd, TEXT("RallyCar="), Kind)) Sim->Cfg.Car = FMath::Clamp(Kind, 0, 4);
	if (TestPort > 0) { int32 Q; if (FParse::Value(Cmd, TEXT("RallyStyle="), Q)) Sim->Cfg.Style = FMath::Clamp(Q, 0, 2); if (FParse::Value(Cmd, TEXT("RallyLivery="), Q)) Sim->Cfg.Livery = FMath::Clamp(Q, 0, 5); Sim->bGarage = FParse::Param(Cmd, TEXT("RallyGarage")); }
	Sim->Camera = Cam; Sim->Load(FMath::Clamp(Map, 0, 4), Seed); if (float Hard; TestPort > 0 && FParse::Value(Cmd, TEXT("RallyCrash="), Hard)) Sim->Smash(Hard);
	World = GetWorld()->SpawnActor<ARallyWorld>(); Car = GetWorld()->SpawnActor<ARallyCar>(); Dust = GetWorld()->SpawnActor<ARallyDust>(); Car->Sound->Sim = Sim; Car->Sound->Start();
	if (APlayerController* P = GetWorld()->GetFirstPlayerController()) { P->Possess(Car); P->SetViewTarget(Car); P->bEnableClickEvents = true; }
	FString At; if (FParse::Value(Cmd, TEXT("RallyShots="), At, false)) { TArray<FString> L; At.ParseIntoArray(L, TEXT(",")); for (const FString& Q : L) ShotAt.Add(FCString::Atod(*Q)); ShotNo = 0; FParse::Value(Cmd, TEXT("RallyShotName="), ShotName); if (FParse::Value(Cmd, TEXT("RallyShotCars="), At, false)) At.ParseIntoArray(ShotCar, TEXT(",")); }
	if (FParse::Param(Cmd, TEXT("RallyAuto"))) { Sim->Key(EKeys::K); Sim->Mode = ERallyMode::Run; }
}

void ARallyGame::EndPlay(const EEndPlayReason::Type Reason) { if (Car && Car->Sound) Car->Sound->Stop(); if (Sim) Sim->Stop(); Super::EndPlay(Reason); }

/// For checking the look from the command line: a picture at each distance given, then quit. 100000 and up: keep driving for that many seconds.
void ARallyGame::Shots(float Dt)
{
	if (ShotNo < 0) return;
	if (ShotNo >= ShotAt.Num()) { if ((ShotWait += Dt) > 2) { ShotNo = -1; FPlatformMisc::RequestExit(false); } return; }
	if (ShotWait == 0 && ShotCar.IsValidIndex(ShotNo) && ShotCar[ShotNo].Len() == 3) { Sim->Cfg.Car = ShotCar[ShotNo][0] - TEXT('0'); Sim->Cfg.Style = FMath::Clamp(ShotCar[ShotNo][1] - TEXT('0'), 0, 2); Sim->Cfg.Livery = ShotCar[ShotNo][2] - TEXT('0'); Sim->Rebuild(); }
	if (ShotWait == 0) { Car->Pose = ShotAt[ShotNo] < -1 ? (float)-ShotAt[ShotNo] : 0; if (ShotAt[ShotNo] >= 100000) Sim->Mode = ERallyMode::Run; else if (ShotAt[ShotNo] >= 0) { Sim->Jump(ShotAt[ShotNo]); Sim->Mode = ERallyMode::Pause; } else Sim->Mode = ERallyMode::Menu; }
	static float Gap = -1; if (Gap < 0) { Gap = 4; FParse::Value(FCommandLine::Get(), TEXT("RallyShotGap="), Gap); }
	ShotWait += Dt; const float Need = ShotAt[ShotNo] >= 100000 ? (float)(ShotAt[ShotNo] - 100000) : ShotNo == 0 ? 14 : Gap; if (ShotWait < Need) return;
	FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Shots") / FString::Printf(TEXT("%s%d.png"), *ShotName, ShotNo), false, false); UE_LOG(LogRallyGame, Display, TEXT("Picture %d at %.0f m, %.1f ms a frame"), ShotNo, ShotAt[ShotNo], Dt * 1000); ShotNo++; ShotWait = 0;
}

/// "The Drive" plays in the start menu and the garage, starts over each time and fades out when a stage begins. Volume and on/off are the radio's.
void ARallyGame::PlayTheme(float Dt)
{
	static const bool bQuiet = FParse::Param(FCommandLine::Get(), TEXT("RallyQuiet"));
	if (!Theme)
	{
		USoundWave* W = LoadObject<USoundWave>(nullptr, TEXT("/Game/Rally/Music/TheDrive.TheDrive")); if (!W) return;
		Theme = NewObject<UAudioComponent>(this); Theme->bAutoActivate = false; Theme->bAllowSpatialization = false; Theme->bIsUISound = true; Theme->bAutoDestroy = false; Theme->SetSound(W); Theme->RegisterComponent();
		if (bQuiet)        // a silent check: says how loud the track runs before the volume control
		{
			if (FAudioDevice* D = GetWorld()->GetAudioDeviceRaw()) D->SetTransientPrimaryVolume(.002f);
			Theme->OnAudioSingleEnvelopeValueNative.AddLambda([](const UAudioComponent*, const USoundWave*, const float V) { static double Next = 0; if (const double T = FPlatformTime::Seconds(); T > Next) { Next = T + 1; UE_LOG(LogRallyGame, Display, TEXT("Theme level %.7f"), V); } });
		}
	}
	const float Want = Sim->Mode == ERallyMode::Menu && Sim->Cfg.Music ? FMath::Clamp((bQuiet ? .8f : (float)Sim->Cfg.Volume) * (float)Sim->Cfg.MusicVolume * 2, 0.f, 1.f) : 0;    // twice, as the radio does
	ThemeLevel = FMath::FInterpConstantTo(ThemeLevel, Want, FMath::Min(Dt, .1f), Want > ThemeLevel ? .5f : .7f);
	if (ThemeLevel > .001f) { if (!Theme->IsPlaying()) { Theme->Play(); UE_LOG(LogRallyGame, Display, TEXT("Theme starts")); } Theme->SetVolumeMultiplier(ThemeLevel); }
	else if (Theme->IsPlaying()) { Theme->Stop(); UE_LOG(LogRallyGame, Display, TEXT("Theme stops")); }
}

void ARallyGame::Tick(float Dt)
{
	Super::Tick(Dt); if (!Sim || !Car) return;
	if (Sim->Layout != Layout) { Layout = Sim->Layout; const bool W = Sim->Stage->Road == rally::Surf::Snow && !Sim->Stage->Mixed(); if (!Sun || W != bWinter) { if (Sun) Sun->Destroy(); bWinter = W; Sky(); } World->Show(Sim->Stage); }
	if (GEngine->GameViewport && GEngine->GameViewport->Viewport) { static bool Was = true; const bool Now = GEngine->GameViewport->Viewport->HasFocus(); if (Now != Was) { Was = Now; Sim->SetFocused(Now); } }
	Sim->Poll(); if (Sim->bQuit) { Sim->bQuit = false; FPlatformMisc::RequestExit(false); }
	if (APlayerController* P = GetWorld()->GetFirstPlayerController()) { const bool bMouse = Sim->Mode != ERallyMode::Run && !Posing(); if (P->bShowMouseCursor != bMouse) { P->bShowMouseCursor = bMouse; if (bMouse) P->SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false)); else P->SetInputMode(FInputModeGameOnly()); } }
	// For checking the menus from the command line: presses these keys one after the other and writes down what they did.
	static TArray<FString> Keys; static float KeyWait = -4; static bool bRead = false; if (!bRead) { bRead = true; FString K; int32 P; if (FParse::Value(FCommandLine::Get(), TEXT("RallyTest="), P) && FParse::Value(FCommandLine::Get(), TEXT("RallyKeys="), K, false)) K.ParseIntoArray(Keys, TEXT(",")); }
	if (Keys.Num() && (KeyWait += Dt) > .7f)
	{
		KeyWait = 0; const FString K = Keys[0]; Keys.RemoveAt(0); if (K == TEXT("Quit")) { FPlatformMisc::RequestExit(false); return; } Sim->Key(FKey(*K)); const TArray<FRallySim::FRow> R = Sim->Rows();
		UE_LOG(LogRallyGame, Display, TEXT("Key %s: mode %d, garage %d, row %s = %s, car %d%d%d drive %d auto %d, meshes %d"), *K, (int32)Sim->Mode.load(), Sim->bGarage, R.IsValidIndex(Sim->Row) ? *R[Sim->Row].Name : TEXT("?"), R.IsValidIndex(Sim->Row) ? *R[Sim->Row].Value : TEXT("?"), (int32)Sim->Cfg.Car, (int32)Sim->Cfg.Style, (int32)Sim->Cfg.Livery, (int32)Sim->Cfg.Drive, (int32)Sim->Cfg.AutoGearbox, Car->Shell[0]->GetStaticMesh() != nullptr);
	}
	// The engine keeps tree shadows it drew while the fine detail was still loading, as big squares. So draw them all afresh for a while after a stage appears
	// or the car is moved, and after that in one frame of twelve: every frame would cost 1 ms.
	{
		static IConsoleVariable* Fresh = IConsoleManager::Get().FindConsoleVariable(TEXT("r.Shadow.Virtual.Cache.ForceInvalidateDirectional")); static FVector Last = FVector::ZeroVector; static float Settle = 0;
		const FVector Now = Car->Eye->GetComponentLocation(); if (FVector::Dist(Now, Last) > 2000) Settle = 6; Last = Now; Settle -= FMath::Min(Dt, .1f);
		if (Fresh) Fresh->SetWithCurrentPriority(Settle > 0 || GFrameCounter % 12 == 0 ? 1 : 0);
	}
	PlayTheme(Dt); Shots(Dt); View = Sim->View(); Car->Follow(View, *Sim, *World, Dt); Dust->Blow(View, Car->WheelX(), Car->Eye->GetComponentLocation(), Dt, Sim->Mode == ERallyMode::Pause);
}
