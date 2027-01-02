#include "RallyGame.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWave.h"
#include "AudioDevice.h"
#include "RallyCinema.h"
#include "RallyCurtain.h"
#include "EngineGlobals.h"
#include "RallyCrowd.h"
#include "RallyDust.h"
#include "RallyBreak.h"
#include "Rendering/MotionVectorSimulation.h"
#include "RallyEvent.h"
#include "RallyFilm.h"
#include "RallyGate.h"
#include "RallyRoadside.h"
#include "RallyNight.h"
#include "RallyRain.h"
#include "RallyVr.h"
#include "RenderTimer.h"
#include "DynamicRHI.h"
#include "RHI.h"
#include "RallyWorld.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerInput.h"
#include "GenericPlatform/IInputInterface.h"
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
#include "Kismet/KismetMaterialLibrary.h"
#include "Materials/MaterialParameterCollection.h"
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
	for (int32 I = 0; I < Shell.Num(); I++) Shell[I]->SetDefaultCustomPrimitiveDataFloat(0, I == 4 ? 0.f : I == 3 ? .35f : 1.f); for (UStaticMeshComponent* C : Shed) C->SetDefaultCustomPrimitiveDataFloat(0, .45f); FRallyDirt::Mark(*this);
	Eye = CreateDefaultSubobject<UCameraComponent>(TEXT("Eye")); Eye->SetupAttachment(RootComponent); Eye->SetUsingAbsoluteLocation(true); Eye->SetUsingAbsoluteRotation(true); Eye->bLockToHmd = false; Seat = CreateDefaultSubobject<USceneComponent>(TEXT("Seat")); Seat->SetupAttachment(RootComponent); Seat->SetUsingAbsoluteLocation(true); Seat->SetUsingAbsoluteRotation(true); Eye->bConstrainAspectRatio = false;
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

void ARallyCar::Wear(int32 L, int32 Rims, int32 Lamps)
{
	Livery = L; RimsOn = Rims; LampsOn = Lamps; if (!Look) return; const FRallySim::FLivery& Q = FRallySim::Liveries[FMath::Clamp(L, 0, FRallySim::Paints - 1)];
	const FRallySim::FExtra& R = FRallySim::Rims[FMath::Clamp(Rims, 0, FRallySim::RimCount - 1)]; Look->SetVectorParameterValue(TEXT("RimCol"), R.C); Look->SetVectorParameterValue(TEXT("RimFin"), FLinearColor(Rims > 0, R.Metal, R.Finish)); Look->SetVectorParameterValue(TEXT("LampCol"), FRallySim::Lamps[FMath::Clamp(Lamps, 0, FRallySim::LampCount - 1)].C);
	 Look->SetVectorParameterValue(TEXT("ColA"), Q.A); Look->SetVectorParameterValue(TEXT("ColB"), Q.B); Look->SetVectorParameterValue(TEXT("ColC"), Q.C);
	Look->SetScalarParameterValue(TEXT("Pattern"), Q.Pattern); Look->SetScalarParameterValue(TEXT("Metal"), Q.Metal); if (UTexture* T = LoadObject<UTexture>(nullptr, *FString::Printf(TEXT("/Game/Rally/Cars/Decal%d.Decal%d"), Q.Decal, Q.Decal))) Look->SetTextureParameterValue(TEXT("Livery"), T);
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
	if (V.Kind != Kind || V.Style != Style) Dress(V.Kind, V.Style); if (V.Livery != Livery || V.Rims != RimsOn || V.Lamps != LampsOn) Wear(V.Livery, V.Rims, V.Lamps); const FFit& F = Fits(Kind);	const FRotator Turn = FRotationMatrix::MakeFromXZ(V.Fwd, V.Up).Rotator(); Body->SetWorldLocationAndRotation(V.Pos, Turn);
	const FVector Fit(F.Sc.Z, F.Sc.X, F.Sc.Y); for (UStaticMeshComponent* C : Shell) { C->SetRelativeLocation(FVector(0, 0, F.Y * 100)); C->SetRelativeScale3D(Fit); }
	Wreck(V, World, Sim.Mode == ERallyMode::Pause ? 0 : Dt);
	Shell[4]->SetRelativeScale3D(FVector(F.Sc.Z, F.Sc.X, F.Sc.X)); Shell[4]->SetRelativeLocation(FVector(0, 0, (F.Y + .665f * (F.Sc.Y - F.Sc.X)) * 100));
	const FVector Hand = ToUE(-.36 * F.Sc.X, .272 * F.Sc.Y + F.Y, -.02 * F.Sc.Z); const FQuat Rake(FVector::RightVector, .36f), Spin(FVector::ForwardVector, -V.Steer * FMath::DegreesToRadians((float)Sim.Cfg.CarDegrees / 2));      // seen from the seat: right is clockwise, by as much as the real wheel
	SteeringWheel->SetRelativeLocationAndRotation(Hand, Rake * Spin); SteeringWheel->SetRelativeScale3D(FVector(F.Sc.X));
	for (int32 I = 0; I < 4; I++)
	{
		const FRallyView::FWheel& W = V.Wheels[I]; const bool bLeft = I % 2 == 0; const FVector At = ToUE(bLeft ? -F.Wx : F.Wx, V.HubY + W.C, W.Z); const FQuat Aim(FVector::UpVector, W.Steer);
		const FQuat Roll(FVector::RightVector, W.Spin); const FVector Size(F.Wheel, bLeft ? -F.Wheel : F.Wheel, F.Wheel);
		// A wheel turns so far from one picture to the next that the blur, which only knows straight lines, would smear it out over the road. So it is told of a small part of the turn.
		const FTransform Hub = FTransform(Aim, At) * Body->GetComponentTransform(); static const float MostTurn = [] { float Q = .2f; FParse::Value(FCommandLine::Get(), TEXT("RallyWheelBlur="), Q); return Q; }();
		if (HubAt + 1 == GFrameCounter && MostTurn < 9) { const float Turned = FMath::Abs(W.Spin - SpinWas[I]) < 1e-5f ? 0 : FMath::Clamp(W.W * Dt, -MostTurn, MostTurn); FMotionVectorSimulation::Get().SetPreviousTransform(Wheels[I], FTransform(FQuat(FVector::RightVector, W.Spin - Turned), FVector::ZeroVector, Size) * HubWas[I]); }
		HubWas[I] = Hub; SpinWas[I] = W.Spin; if (I == 3) HubAt = GFrameCounter;
		Wheels[I]->SetRelativeLocationAndRotation(At, Aim * Roll); Wheels[I]->SetRelativeScale3D(Size); Calipers[I]->SetRelativeLocationAndRotation(At, Aim); Calipers[I]->SetRelativeScale3D(Size);
		if (Kind == 4) { const float Mx = .34f, My = -.10f, Dx = F.Wx - .06f - Mx, Dy = V.HubY + W.C - My, An = FMath::Atan2(Dy, Dx), Ln = FMath::Sqrt(Dx * Dx + Dy * Dy); Arms[I]->SetRelativeLocationAndRotation(ToUE(bLeft ? -Mx : Mx, My, W.Z), FQuat(FVector::ForwardVector, bLeft ? -An : An)); Arms[I]->SetRelativeScale3D(FVector(1, bLeft ? -Ln : Ln, 1));
			// The shock hangs between its tower on the frame and a point on the arm, and gets shorter as the wheel comes up.
			const float Tx = .40f, Ty = .34f, Ex = Mx + Dx * .74f - Tx, Ey = My + Dy * .74f + .03f - Ty, Sa = FMath::Atan2(Ey, Ex), Sl = FMath::Sqrt(Ex * Ex + Ey * Ey);
			Shocks[I]->SetRelativeLocationAndRotation(ToUE(bLeft ? -Tx : Tx, Ty, W.Z), FQuat(FVector::ForwardVector, bLeft ? -Sa : Sa)); Shocks[I]->SetRelativeScale3D(FVector(1, bLeft ? -Sl : Sl, 1)); }
	}

	Soil.Gather(V, Sim, Wet, Dt); for (UMaterialInstanceDynamic* M : { Look.Get(), Panes.Get(), Covers.Get() }) Soil.Show(M, V, F.Sc.Z, Wet, Kind == 4);
	if (Look)
	{
		Look->SetScalarParameterValue(TEXT("Brake"), V.Brake > .05f ? 1 : 0); Look->SetScalarParameterValue(TEXT("Revs"), V.Rpm / V.MaxRpm); Look->SetScalarParameterValue(TEXT("Tach"), V.Rpm / 1000); Look->SetScalarParameterValue(TEXT("RedAt"), V.MaxRpm / 1000 - .5f); Look->SetScalarParameterValue(TEXT("Speed"), FMath::Abs(V.Speed) * (Sim.Cfg.Miles ? 2.236936f : 3.6f));
		// The label on the speedometer: which set of instruments this car has (see cars_auto.py), and how much its cabin is stretched.
		static const int32 Sets[5][3] = { { 1, 2, 0 }, { 2, 2, 1 }, { 0, 4, 3 }, { 3, 3, 4 }, { 4, 1, 4 } }; const int32 Kd = FMath::Clamp((int32)V.Kind, 0, 4); Look->SetVectorParameterValue(TEXT("Unit"), FLinearColor(Sim.Cfg.Miles ? Sets[Kd][FMath::Clamp((int32)V.Style, 0, 2)] + 1 : 0, Kd == 1 ? .892f : Kd == 3 ? .896f : 1, 0, 0));
		Shell[3]->SetEvaluateWorldPositionOffset(Sim.Cfg.Miles || Shell[0]->bEvaluateWorldPositionOffset);      // the cabin: "km/h" moves out of the way, see cars_auto.py
	 Look->SetScalarParameterValue(TEXT("Gear"), V.Gear);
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
		const FVector P = Cam == 0 ? ToUE(0, F.Sc.Y * .66 + F.Y, -.35 * F.Sc.Z) : ToUE(-.36 * F.Sc.X, .635 * F.Sc.Y + F.Y, .56 * F.Sc.Z);
		At = V.Pos + Turn.RotateVector(P + FVector(0, 0, Shake * 1.2f * FMath::Sin(FPlatformTime::Seconds() * 90))); Aim = (Turn.Quaternion() * FQuat(FVector::RightVector, Cam == 0 ? .03f : .085f)).Rotator();
	}
	if (Cam < 2 && Pose <= 0 && !Sim.Film()) Aim = (Turn.Quaternion() * FQuat(FVector::UpVector, Sim.LookSide * 1.35f) * FQuat(FVector::RightVector, Cam == 0 ? .03f : .085f)).Rotator();      // right stick: a look to the side
	WasCamera = Cam;
	if (Vr)
	{
		// The head does the looking. The seat holds still in the menus, rides level behind the car, and in the car moves with it or, if wanted, only turns with it.
		FQuat Q = Turn.Quaternion(); if (Cam == 3) { const float A = 2.45f; const FVector Dir = Turn.RotateVector(ToUE(FMath::Sin(A), 0, FMath::Cos(A)) / 100); At = Above(V.Pos + Dir * (Sim.bGarage ? 520 : 560)); At.Z = World.Ground(At.Y / 100, -At.X / 100) * 100 + 150; Q = FRotator(0, (V.Pos - At).Rotation().Yaw - 26, 0).Quaternion(); }
		else if (Cam == 2) Q = FRotator(0, Aim.Yaw, 0).Quaternion(); else { const FVector P = Cam == 0 ? ToUE(0, F.Sc.Y * .66 + F.Y, -.35 * F.Sc.Z) : ToUE(-.36 * F.Sc.X, .635 * F.Sc.Y + F.Y, .56 * F.Sc.Z); At = V.Pos + Turn.RotateVector(P); if (Sim.Cfg.VrLevel) Q = FRotator(0, Turn.Yaw, 0).Quaternion(); }
		Seat->SetWorldTransform(Vr->Seat(At, Q)); Eye->PostProcessSettings.bOverride_MotionBlurAmount = true; Eye->PostProcessSettings.MotionBlurAmount = 0; Eye->PostProcessSettings.bOverride_VignetteIntensity = true; Eye->PostProcessSettings.VignetteIntensity = 0; return;
	}
	Eye->SetWorldLocationAndRotation(At, Aim);
	// The setting is the vertical field of view; Unreal wants the horizontal one.
	FVector2D Size(16, 9); if (GEngine && GEngine->GameViewport) GEngine->GameViewport->GetViewportSize(Size); const double Tall = FMath::Tan(FMath::DegreesToRadians((bMenu ? 34.f : (float)Sim.Cfg.FovDegrees) / 2.0)); Eye->SetFieldOfView((float)FMath::RadiansToDegrees(2 * FMath::Atan(Tall * Size.X / FMath::Max(1.0, Size.Y))));
	Eye->PostProcessSettings.bOverride_DepthOfFieldFstop = true; Eye->PostProcessSettings.DepthOfFieldFstop = 11;
}

// ---- player

bool ARallyPlayer::InputKey(const FInputKeyEventArgs& Args)
{
	const ARallyGame* G = GetWorld()->GetAuthGameMode<ARallyGame>(); if (G && G->Cinema && G->Cinema->Key(Args)) return true;
	const bool bAgain = Args.Event == IE_Repeat && Args.Key.IsGamepadKey() && G && G->Sim && G->Sim->Mode != ERallyMode::Run && Args.Key != EKeys::Gamepad_FaceButton_Bottom && Args.Key != EKeys::Gamepad_FaceButton_Right && Args.Key != EKeys::Gamepad_FaceButton_Left && Args.Key != EKeys::Gamepad_Special_Right;      // held down it goes on through the rows
	static const bool bAlone = FCString::Stristr(FCommandLine::Get(), TEXT("RallyKeys=")) != nullptr; if (bAlone && !Args.Key.IsGamepadKey()) { if (Args.Event == IE_Pressed) UE_LOG(LogRallyGame, Display, TEXT("Left alone: %s"), *Args.Key.ToString()); return true; }      // a test that presses keys itself must not notice anybody's hands
	if (G && G->Sim && (Args.Event == IE_Pressed || bAgain) && G->Sim->Key(Args.Key)) return true;
	return Super::InputKey(Args);
}

void ARallyPlayer::PlayerTick(float Dt)
{
	Super::PlayerTick(Dt); const ARallyGame* G = GetWorld()->GetAuthGameMode<ARallyGame>(); if (!G || !G->Sim) return;
	rally::KeyboardDriver::Keys K; auto Down = [&](const char* Id) { const FKey Q = G->Sim->KeyOf(Id); return Q.IsValid() && IsInputKeyDown(Q); }; K.Left = Down("steerleft"); K.Right = Down("steerright"); K.Up = Down("throttle"); K.Down = Down("brake"); K.Space = Down("handbrake"); G->Sim->SetKeys(K);
	rally::PadSticks P; auto Axis = [&](const FKey& Q) { return PlayerInput ? PlayerInput->GetRawKeyValue(Q) : 0.f; }; P.Steer = rally::StickValue(Axis(EKeys::Gamepad_LeftX)); P.Throttle = FMath::Max(0.f, (Axis(EKeys::Gamepad_RightTriggerAxis) - .04f) / .96f); P.Brake = FMath::Max(0.f, (Axis(EKeys::Gamepad_LeftTriggerAxis) - .04f) / .96f);
	P.Handbrake = IsInputKeyDown(EKeys::Gamepad_FaceButton_Bottom) || IsInputKeyDown(EKeys::Gamepad_FaceButton_Right); if (G->Sim->Mode != ERallyMode::Run) P = {}; G->Sim->SetPad(P); G->Sim->LookSide = FMath::FInterpTo(G->Sim->LookSide, rally::StickValue(Axis(EKeys::Gamepad_RightX)), Dt, 9);
}

/// The big motor is for the road and for crashes, the small one for tyres that slide.
void ARallyPlayer::UpdateForceFeedback(IInputInterface* To, const int32 Id)
{
	const ARallyGame* G = GetWorld() ? GetWorld()->GetAuthGameMode<ARallyGame>() : nullptr; if (!To || !G || !G->Sim) return; const FRallyView& V = G->View; const FRallySim& S = *G->Sim;
	const double Now = FPlatformTime::Seconds(); const float Dt = FMath::Clamp((float)(Now - ShookAt), .001f, .1f); ShookAt = Now; float Rough = 0, Slip = 0; int32 Down = 0;
	for (int32 I = 0; I < 4; I++) { const FRallyView::FWheel& W = V.Wheels[I]; Rough += FMath::Min(3.f, FMath::Abs(W.C - Squat[I]) / Dt) / 4; Squat[I] = W.C; if (W.Ground) { Down++; Slip = FMath::Max(Slip, FMath::Abs(FMath::Abs(W.W) * W.Rho - FMath::Abs(V.Speed)) / FMath::Max(6.f, FMath::Abs(V.Speed))); } }
	const float Side = Down ? FMath::Abs((float)FVector::DotProduct(V.Vel, FVector::CrossProduct(V.Up, V.Fwd))) / 100 : 0; const bool bOn = S.Mode == ERallyMode::Run && S.bPadDrives && !S.AutoDrive && !S.bHold && !V.Stopped; const float Much = bOn ? FMath::Clamp((float)S.Cfg.PadRumble, 0.f, 1.f) : 0;
	const float B = FMath::Clamp((Rough - .10f) * .9f, 0.f, .7f) + FMath::Clamp(V.Impact, 0.f, 1.f), F = FMath::Clamp((Slip - .10f) * 1.2f, 0.f, .6f) + FMath::Clamp((Side - 1.5f) * .07f, 0.f, .4f);
	Big = FMath::Max(B, Big * FMath::Exp(-Dt * 14)); Fine = FMath::FInterpTo(Fine, F, Dt, 18); FForceFeedbackValues Q; Q.LeftLarge = Q.RightLarge = FMath::Clamp(Big, 0.f, 1.f) * Much; Q.LeftSmall = Q.RightSmall = FMath::Clamp(Fine, 0.f, 1.f) * Much; To->SetForceFeedbackChannelValues(Id, Q);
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
	if (S.bGarage) { if (Row == 0) { T = UTF8_TO_TCHAR(Car.Blurb.c_str()); return *T; } return Row == 3 ? TEXT("Automatic changes gear for you. Manual uses the shifter or paddles.") : Row == 4 ? TEXT("Which wheels the engine drives.") : Row == 5 ? TEXT("Paints, wheels and headlight colours, bought with credits from finished stages.") : Row == 6 ? S.Setup().Plain() ? TEXT("Ride height, suspension, alignment, brakes, gearing and tyres.") : TEXT("Your own setup is on this vehicle.") : TEXT(""); }
	if (S.bDone) return TEXT("");
	const TArray<FRallySim::FRow> R = S.Rows(); if (!R.IsValidIndex(Row)) return TEXT("");
	switch (R[Row].Do)
	{
	case FRallySim::DoStart: return TEXT("Reach each hidden control at exactly the right time.");
	case FRallySim::DoGarage: return TEXT("Choose the vehicle, its body, livery, gearbox and drivetrain.");
	case FRallySim::DoStages: return TEXT("Surface, weather, time of day and speed, and what to expect on the road.");
	case FRallySim::DoEvent: return TEXT("Three to five stages with one car, repairs in between, and rivals to beat.");
	case FRallySim::DoFree: return TEXT("A new road every time, somewhere by chance. Nothing is timed or scored.");
	case FRallySim::DoResults: return TEXT("Your best and latest stages. Any of them can be driven again.");
	case FRallySim::DoCoDriver: return TEXT("Counts you down and reads the bends out loud before you get there.");
	case FRallySim::DoRadio: T = FString::Printf(TEXT("Change station while driving with: %s"), *S.KeyName("station")); return *T;
	case FRallySim::DoDamage: return S.Cfg.DamageLevel == 0 ? TEXT("Crashes leave no mark.") : S.Cfg.DamageLevel == 1 ? TEXT("Crashes show on the car but it drives as before.") : TEXT("Bent steering, punctures and leaks change how it drives. Restarting repairs it.");
	case FRallySim::DoControls: return TEXT("See every key and wheel button, and change them.");
	case FRallySim::DoHowTo: return TEXT("A short film: what a time-speed-distance rally is and how it is scored.");
	case FRallySim::DoIntro: return TEXT("The intro film: the places, the cars and everything else there is to do.");
	default: return TEXT("");
	}
}
}
void ARallyHud::NotifyHitBoxClick(FName Box)
{
	Super::NotifyHitBoxClick(Box); const ARallyGame* G = GetWorld()->GetAuthGameMode<ARallyGame>(); if (!G || !G->Sim || (G->Vr && G->Vr->On()) || false) return;
	if (Box.GetPlainNameString() == TEXT("Key")) { static const FKey Does[] = { EKeys::Up, EKeys::Down, EKeys::Left, EKeys::Right, EKeys::Enter, EKeys::Escape, EKeys::BackSpace, EKeys::R }; if (const int32 K = (Box.GetNumber() - 1) % 10; K == 7) G->Sim->Act("restart"); else if (K >= 0 && K < 7) G->Sim->Key(Does[K]); return; }      // the keys named on the screen
	if (G->Sim->Mode == ERallyMode::Run || (G->Sim->Input && G->Sim->Input->SetupIndex() >= 0)) return; G->Sim->Listen = -1;
	if (G->Event && G->Event->Click(Box)) return;
	const int32 N = Box.GetNumber() - 1; if (Box.GetPlainNameString() == TEXT("Opt")) { G->Sim->Pick(N / 16, N % 16); return; }
	if (N >= 0 && N < G->Sim->Rows().Num()) { G->Sim->Row = N; if (!G->Sim->Rows()[N].Options.Num()) G->Sim->Press(); }
}

void ARallyHud::DrawRect(FLinearColor C, float X, float Y, float W, float H) { FCanvasTileItem I(FVector2D(X, Y), GWhiteTexture, FVector2D(W, H), C); I.BlendMode = GRallyBlend; Canvas->DrawItem(I); }

void ARallyHud::DrawHUD()
{
	static const bool bBare = FParse::Param(FCommandLine::Get(), TEXT("RallyNoHud")); if (bBare) return;      // for pictures
	Super::DrawHUD(); const ARallyGame* G = GetWorld()->GetAuthGameMode<ARallyGame>(); if (!G || !G->Vr || !G->Vr->On()) { Paint(); return; }
	G->Vr->Draw(GetWorld(), [this](UCanvas* C) { UCanvas* const Was = Canvas; Canvas = C; bBoard = true; Paint(); bBoard = false; Canvas = Was; });
}

void ARallyHud::Paint()
{
	const ARallyGame* G = GetWorld()->GetAuthGameMode<ARallyGame>(); if (!G || !G->Sim || !G->Sim->Stage || !Canvas || (G->Car && G->Car->Pose > 0) || (G->Film && !G->Film->Hud())) return;
	if (G->Cinema && G->Cinema->Draw(*Canvas)) return;
	if (G->Curtain && G->Curtain->Under(*Canvas, *G)) return;
	const FRallySim& S = *G->Sim; const FRallyView& V = G->View; const float U = Canvas->ClipY / 1080.f, W = Canvas->ClipX, H = Canvas->ClipY, Lean = .22f, Side = FMath::Max(0.f, (W - H * 16 / 9) / 2);     // Side: on very wide screens the driving overlays stay in the middle, as on 16:9
	if (bBoard && S.Mode != ERallyMode::Run) { const float K = S.Mode == ERallyMode::Pause ? .80f : .88f; DrawRect(FLinearColor(.006f, .009f, .014f, K), 0, 0, S.bGarage ? W * .48f : W, H); /* garage: the car stands beside the controls */ }      // in the headset a menu is a board of its own, easy to read wherever one looks
	const FLinearColor Dark(.006f, .009f, .014f, bBoard ? .92f : .72f), White(1, 1, 1, .95f), Dim(.68f, .72f, .78f, .9f), Amber(1, .47f, .05f), Green(.16f, .80f, .36f), Red(1, .14f, .09f), Blue(.32f, .62f, 1), Ink(.012f, .014f, .018f);
	const TSharedRef<FSlateFontMeasure> Ruler = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
	// With a controller in hand the texts name its buttons. Names of keys by themselves, as on the controls page, have no space and stay.
	auto Named = [&](const FString& T) { if (!S.bPad || !T.Contains(TEXT(" "))) return T; FString Q = TEXT(" ") + T; for (const auto& N : { TPair<const TCHAR*, const TCHAR*>{ TEXT(" Enter"), TEXT(" A") }, { TEXT(" Esc"), TEXT(" B") }, { TEXT(" Delete"), TEXT(" X") }, { TEXT(" Backspace"), TEXT(" X") } }) Q.ReplaceInline(N.Key, N.Value, ESearchCase::CaseSensitive); Q.RightChopInline(1); return Q; };
	auto Wide = [&](const FString& T, float Size, EFace F) { return (float)Ruler->Measure(Named(T), Face(F, Size * U)).X; };
	auto Text = [&](const FString& T, float X, float Y, float Size, FLinearColor C, float Align = 0, EFace F = Strong) { FCanvasTextItem I(FVector2D(FMath::RoundToFloat(X - Wide(T, Size, F) * Align), FMath::RoundToFloat(Y)), FText::FromString(Named(T)), Face(F, Size * U), C); I.Font = Carrier(); I.BlendMode = SE_BLEND_Translucent; Canvas->DrawItem(I); };
	// Four corners in order, with a colour each; the edges are softened by drawing thin fading strips around them.
	auto Tri = [&](FVector2D A, FVector2D B, FVector2D C, FLinearColor Ca, FLinearColor Cb, FLinearColor Cc) { FCanvasTriangleItem I(A, B, C, GWhiteTexture); I.TriangleList[0].V0_Color = Ca; I.TriangleList[0].V1_Color = Cb; I.TriangleList[0].V2_Color = Cc; I.BlendMode = GRallyBlend; Canvas->DrawItem(I); };
	auto Quad = [&](const FVector2D (&P)[4], const FLinearColor (&C)[4])
	{
		Tri(P[0], P[1], P[2], C[0], C[1], C[2]); Tri(P[0], P[2], P[3], C[0], C[2], C[3]); const FVector2D Mid = (P[0] + P[1] + P[2] + P[3]) / 4;
		for (int32 I = 0; I < 4; I++) { const int32 J = (I + 1) % 4; const FVector2D E = P[J] - P[I]; if (FMath::Abs(E.X) < .01 || FMath::Abs(E.Y) < .01) continue; FVector2D N = FVector2D(-E.Y, E.X).GetSafeNormal() * 1.2; if (FVector2D::DotProduct(N, P[I] - Mid) < 0) N = -N; const FLinearColor Ci(C[I].R, C[I].G, C[I].B, 0), Cj(C[J].R, C[J].G, C[J].B, 0); Tri(P[I], P[J], P[J] + N, C[I], C[J], Cj); Tri(P[I], P[J] + N, P[I] + N, C[I], Cj, Ci); }
	};
	// A leaning plate: the shape everything in the game is drawn on. Right: colour at its right end, for plates that fade away.
	auto Slab = [&](float X, float Y, float Wd, float Ht, FLinearColor C, const FLinearColor* Right = nullptr) { const float K = Ht * Lean; const FLinearColor R = Right ? *Right : C; Quad({ { X + K, Y }, { X + Wd + K, Y }, { X + Wd, Y + Ht }, { X, Y + Ht } }, { C, R, R, C }); };
	auto Shade = [&](float Width, float Deep) { const int32 N = 96; for (int32 I = 0; I < N; I++) { const float A = FMath::FloorToFloat(Width * I / N), B = FMath::FloorToFloat(Width * (I + 1) / N), Q = 1 - (I + .5f) / N; DrawRect(FLinearColor(.004f, .006f, .010f, Deep * Q * Q * (3 - 2 * Q)), A, 0, B - A, H); } };
	float Mx = -1, My = -1; static FVector2D Last; bool bMoved = false; if (GetOwningPlayerController() && GetOwningPlayerController()->GetMousePosition(Mx, My) && FVector2D(Mx, My) != Last) { Last = FVector2D(Mx, My); static const bool bAlone = FCString::Stristr(FCommandLine::Get(), TEXT("Keys=")) != nullptr; bMoved = !bAlone && !bBoard; }      // tests that press keys must not notice the pointer
	// Menus: soft round cards. Loops of points run round a card, a given distance inside its edge.
	using FTris = TArray<FCanvasUVTri>;
	auto Add3 = [](FTris& L, FVector2D A, FVector2D B, FVector2D C, FLinearColor Ca, FLinearColor Cb, FLinearColor Cc) { FCanvasUVTri T; T.V0_Pos = A; T.V1_Pos = B; T.V2_Pos = C; T.V0_UV = T.V1_UV = T.V2_UV = FVector2D::ZeroVector; T.V0_Color = Ca; T.V1_Color = Cb; T.V2_Color = Cc; L.Add(T); };
	auto Put = [&](const FTris& L) { FCanvasTriangleItem I(L, GWhiteTexture); I.BlendMode = GRallyBlend; Canvas->DrawItem(I); };
	auto Loop = [](float X, float Y, float Wd, float Ht, float R, float In) { TArray<FVector2D> P; const int32 K = 7; for (int32 C = 0; C < 4; C++) { const FVector2D M(C == 0 || C == 3 ? X + R : X + Wd - R, C < 2 ? Y + R : Y + Ht - R); for (int32 I = 0; I <= K; I++) { const float A = UE_PI * (1 + .5f * C + .5f * I / K); P.Add(M + FVector2D(FMath::Cos(A), FMath::Sin(A)) * (R - In)); } } return P; };
	auto Strip = [&](FTris& L, const TArray<FVector2D>& A, FLinearColor Ca, const TArray<FVector2D>& B, FLinearColor Cb) { for (int32 I = 0; I < A.Num(); I++) { const int32 J = (I + 1) % A.Num(); Add3(L, A[I], A[J], B[J], Ca, Ca, Cb); Add3(L, A[I], B[J], B[I], Ca, Cb, Cb); } };
	auto Clear = [](FLinearColor C) { C.A = 0; return C; };
	auto Plate = [&](float X, float Y, float Wd, float Ht, float R, FLinearColor C) { R = FMath::Min3(R, Wd / 2, Ht / 2); const TArray<FVector2D> In = Loop(X, Y, Wd, Ht, R, .6f), Out = Loop(X, Y, Wd, Ht, R, -.6f); const FVector2D M(X + Wd / 2, Y + Ht / 2); FTris L; for (int32 I = 0; I < In.Num(); I++) Add3(L, M, In[I], In[(I + 1) % In.Num()], C, C, C); Strip(L, In, C, Out, Clear(C)); Put(L); };
	auto Rim = [&](float X, float Y, float Wd, float Ht, float R, float Th, FLinearColor C) { R = FMath::Min3(R, Wd / 2, Ht / 2); const TArray<FVector2D> A = Loop(X, Y, Wd, Ht, R, .6f), B = Loop(X, Y, Wd, Ht, R, FMath::Max(Th - .6f, .7f)); FTris L; Strip(L, Loop(X, Y, Wd, Ht, R, -.6f), Clear(C), A, C); Strip(L, A, C, B, C); Strip(L, B, C, Loop(X, Y, Wd, Ht, R, Th + .6f), Clear(C)); Put(L); };
	auto Line = [&](FVector2D P, FVector2D Q, float Th, FLinearColor C) { const FVector2D N = FVector2D(-(Q - P).Y, (Q - P).X).GetSafeNormal(), A = N * (Th / 2 - .5f), B = N * (Th / 2 + .7f); const FLinearColor O = Clear(C); FTris L; auto Q4 = [&](FVector2D a, FVector2D b, FVector2D c, FVector2D d, FLinearColor x, FLinearColor y) { Add3(L, a, b, c, x, x, y); Add3(L, a, c, d, x, y, y); }; Q4(P + A, Q + A, Q - A, P - A, C, C); Q4(P + A, Q + A, Q + B, P + B, C, O); Q4(P - A, Q - A, Q - B, P - B, C, O); Put(L); };
	auto Arrow = [&](FVector2D C, FVector2D D, float Sz, FLinearColor Col) { const FVector2D N(-D.Y, D.X); Line(C - D * Sz * .3f + N * Sz * .55f, C + D * Sz * .32f, 3.4f * U, Col); Line(C - D * Sz * .3f - N * Sz * .55f, C + D * Sz * .32f, 3.4f * U, Col); };
	auto TextM = [&](const FString& T, float X, float Cy, float Size, FLinearColor C, float Align = 0, EFace F = Strong) { Text(T, X, Cy - Size * .62f * U, Size, C, Align, F); };
	auto Snug = [&](const FString& T, float Room, float Size, EFace F) { while (Size > 15 && Wide(T, Size, F) > Room) Size -= 1; return Size; };
	enum EIcon { IcPlay, IcCar, IcPin, IcSpeed, IcTalk, IcRadio, IcCrash, IcWheel, IcQuit, IcAgain, IcHome, IcTick, IcRain, IcCoin, IcLock };
	auto Icon = [&](int32 K, float X, float Y, float Z, FLinearColor C)
	{
		const float Q = Z / 24, Th = FMath::Max(2.f * Q, 1.6f); auto P = [&](float A, float B) { return FVector2D(X + A * Q, Y + B * Q); };
		auto Dot = [&](float A, float B, float R) { Plate(X + (A - R) * Q, Y + (B - R) * Q, 2 * R * Q, 2 * R * Q, R * Q, C); }; auto Ring = [&](float A, float B, float R) { Rim(X + (A - R) * Q, Y + (B - R) * Q, 2 * R * Q, 2 * R * Q, R * Q, Th, C); }; auto L = [&](float A, float B, float D, float E) { Line(P(A, B), P(D, E), Th, C); };
		switch (K)
		{
		case IcPlay: Tri(P(7, 4), P(20, 12), P(7, 20), C, C, C); break;
		case IcCar: L(5, 11, 8, 5.5f); L(7.6f, 6, 16.4f, 6); L(16, 5.5f, 19, 11); Plate(X + 2.5f * Q, Y + 10.5f * Q, 19 * Q, 6.5f * Q, 2.4f * Q, C); Dot(7, 17.5f, 2.6f); Dot(17, 17.5f, 2.6f); break;
		case IcPin: Ring(12, 9, 6); Dot(12, 9, 2); L(7.2f, 12.6f, 12, 21); L(16.8f, 12.6f, 12, 21); break;
		case IcSpeed: Ring(12, 12.5f, 9.5f); L(12, 13, 16.6f, 7.6f); Dot(12, 13, 1.9f); break;
		case IcTalk: Rim(X + 3 * Q, Y + 4 * Q, 18 * Q, 12.5f * Q, 4 * Q, Th, C); Tri(P(7, 15.6f), P(13, 15.6f), P(7, 21), C, C, C); L(7.5f, 8.6f, 16.5f, 8.6f); L(7.5f, 12, 13.5f, 12); break;
		case IcRadio: Rim(X + 2.5f * Q, Y + 8 * Q, 19 * Q, 12 * Q, 2.6f * Q, Th, C); L(6, 8.6f, 17, 3.4f); Ring(8.4f, 14, 3.2f); L(14, 12, 18.4f, 12); L(14, 16, 18.4f, 16); break;
		case IcCrash: Tri(P(13.5f, 2.5f), P(5, 13.6f), P(12.5f, 13.6f), C, C, C); Tri(P(11.5f, 10.4f), P(19, 10.4f), P(10.5f, 21.5f), C, C, C); break;
		case IcWheel: Ring(12, 12, 9.8f); Dot(12, 12, 2.6f); L(3, 11, 10, 12); L(21, 11, 14, 12); L(12, 14, 12, 21); break;
		case IcQuit: L(6, 6, 18, 18); L(18, 6, 6, 18); break;
		case IcAgain: Ring(12, 12.6f, 8.4f); Tri(P(11, .4f), P(18.4f, 4.4f), P(11, 8.4f), C, C, C); break;
		case IcRain: Dot(8, 9, 4.2f); Dot(13.5f, 7.6f, 5); Dot(17.6f, 10, 3.4f); Plate(X + 6 * Q, Y + 9 * Q, 13 * Q, 4.4f * Q, 1.6f * Q, C); L(8, 16, 6.6f, 20.5f); L(12.6f, 16, 11.2f, 20.5f); L(17.2f, 16, 15.8f, 20.5f); break;
		case IcCoin: Ring(12, 12, 9.8f); Rim(X + 6.4f * Q, Y + 6.4f * Q, 11.2f * Q, 11.2f * Q, 5.6f * Q, Th * .7f, C); L(12, 9.4f, 12, 14.6f); break;
		case IcLock: Rim(X + 6.6f * Q, Y + 2.6f * Q, 10.8f * Q, 14 * Q, 5.4f * Q, Th * 1.25f, C); Plate(X + 4 * Q, Y + 10.4f * Q, 16 * Q, 11 * Q, 2.2f * Q, C); break;
		case IcHome: L(2.6f, 12, 12, 3.6f); L(21.4f, 12, 12, 3.6f); Plate(X + 5.6f * Q, Y + 11 * Q, 12.8f * Q, 9.6f * Q, 1.2f * Q, C); break;
		default: L(4.6f, 12.6f, 9.8f, 17.8f); L(9.4f, 17.8f, 19.6f, 6.6f); break;
		}
	};
	const FLinearColor Card(.014f, .019f, .028f, .84f), Tile(.060f, .074f, .096f, .95f), Soft(.80f, .83f, .87f, 1), InkSoft(.10f, .06f, .015f, .9f); const float Rad = 14 * U;
	auto Over = [&](float X, float Y, float Wd, float Ht) { return bMoved && Mx >= X && Mx < X + Wd && My >= Y && My < Y + Ht; };
	auto Hit = [&](const TCHAR* Kind, int32 N, float X, float Y, float Wd, float Ht, int32 Rank = 0) { AddHitBox(FVector2D(X, Y), FVector2D(Wd, Ht), FName(Kind, N + 1), true, Rank); };
	auto Head = [&](const TCHAR* T, float X, float Y) { Text(T, X - 4 * U, Y, 92, White, 0, Title); Plate(X, Y + 106 * U, 84 * U, 7 * U, 4 * U, Amber); };
	/// A card with a picture, a name and, if there is one, its value. bArrows: the value can be changed with them.
	auto Item = [&](int32 I, int32 Ic, const FString& Name, const FString& Value, float X, float Y, float Wd, float Ht, bool bArrows)
	{
		const bool On = I == S.Row; Plate(X, Y, Wd, Ht, Rad, On ? Amber : Card); const float In = 9 * U, Z = Ht - 2 * In, Cy = Y + Ht / 2; Plate(X + In, Y + In, Z, Z, 10 * U, On ? FLinearColor(1, .72f, .30f, .75f) : Tile); Icon(Ic, X + In + Z * .2f, Y + In + Z * .2f, Z * .6f, On ? Ink : Amber);
		TextM(Name, X + Ht + 12 * U, Cy, 31, On ? Ink : White); const float Right = X + Wd - 20 * U;
		if (bArrows) { const float Aw = 40 * U; Arrow({ Right - 6 * U, Cy }, { 1, 0 }, 16 * U, On ? Ink : Dim); const float Tw = FMath::Max(Wide(Value, 30, Strong), 150 * U), Lx = Right - Aw - Tw; Arrow({ Lx - 22 * U, Cy }, { -1, 0 }, 16 * U, On ? Ink : Dim); TextM(Value, Lx + Tw / 2, Cy, 30, On ? Ink : Soft, .5f); Hit(TEXT("Opt"), I * 16, Lx - 44 * U, Y, 48 * U, Ht, 1); }
		else if (!Value.IsEmpty()) { Arrow({ Right - 6 * U, Cy }, { 1, 0 }, 16 * U, On ? Ink : Dim); TextM(Value, Right - 40 * U, Cy, 30, On ? Ink : Soft, 1); }
		Hit(TEXT("Row"), I, X, Y, Wd, Ht); if (Over(X, Y, Wd, Ht)) G->Sim->Row = I;
	};
	/// The credits the player has, as a pill that ends at Right.
	auto Purse = [&](float Right, float Y) { const FString T = FString::FormatAsNumber(S.Cfg.Credits); const float Ht = 46 * U, Wd = Wide(T, 32, Strong) + 74 * U; Plate(Right - Wd, Y, Wd, Ht, Ht / 2, Card); Icon(IcCoin, Right - Wd + 12 * U, Y + 8 * U, 30 * U, Amber); TextM(T, Right - 20 * U, Y + Ht / 2, 32, White, 1); };
	/// What a key does, to read and to click: the key's name and what it does in one button. Returns its width. N: as in NotifyHitBoxClick; ten more for one in a window above the page, as the engine keeps only the first box of a name.
	auto Touch = [&](float X, float Y, float Wd, float Ht) { return !bBoard && Mx >= X && Mx < X + Wd && My >= Y && My < Y + Ht; };
	auto Cap = [&](float X, float Y, float Wd, float Z, bool On) { Plate(X, Y, Wd, Z, 9 * U, On ? Amber : FLinearColor(.07f, .085f, .11f, .92f)); Rim(X, Y, Wd, Z, 9 * U, 1.6f * U, On ? Amber : FLinearColor(1, 1, 1, .20f)); };
	auto KeyTag = [&](const TCHAR* Key, const FString& What, int32 N, float X, float Y, bool bCentre = false)
	{
		const FString K = !S.bPad ? FString(Key) : N % 10 == 4 ? TEXT("A") : N % 10 == 5 ? TEXT("B") : TEXT("X"); const float Z = 40 * U, Kw = Wide(K, 22, Strong), Wd = Kw + Wide(What, 25, Strong) + 46 * U; if (bCentre) X -= Wd / 2; const bool On = Touch(X, Y, Wd, Z);
		Cap(X, Y, Wd, Z, On); Plate(X + 5 * U, Y + 5 * U, Kw + 18 * U, Z - 10 * U, 6 * U, On ? FLinearColor(1, .72f, .30f, .75f) : FLinearColor(.16f, .19f, .24f, 1)); TextM(K, X + 14 * U, Y + Z / 2, 22, On ? Ink : White); TextM(What, X + Kw + 33 * U, Y + Z / 2, 25, On ? Ink : White); Hit(TEXT("Key"), N, X, Y, Wd, Z, 5); return Wd;
	};
	/// What the keys do, along the bottom.
	auto Keys = [&](float X, const TCHAR* Select, const TCHAR* Back)
	{
		const float Y = H - 66 * U, Z = 40 * U, Cy = Y + Z / 2;
		for (int32 K = 0; K < 2; K++) { for (int32 E = -1; E < 2; E += 2) { const int32 N = K * 2 + (E > 0); const bool On = Touch(X, Y, Z, Z); Cap(X, Y, Z, Z, On); Arrow({ X + Z / 2, Cy }, K ? FVector2D(E, 0) : FVector2D(0, E), 12 * U, On ? Ink : White); Hit(TEXT("Key"), N, X, Y, Z, Z, 5); X += Z + 5 * U; } X += 6 * U; const TCHAR* T = K ? TEXT("Change") : TEXT("Choose"); TextM(T, X, Cy, 24, Dim, 0, Plain); X += Wide(T, 24, Plain) + 26 * U; }
		if (*Select) X += KeyTag(TEXT("Enter"), Select, 4, X, Y) + 12 * U; if (*Back) KeyTag(TEXT("Esc"), Back, 5, X, Y);
	};
	bool bEvent = false;      // the pages of the rally weekend and the results, drawn with the tools above
	if (G->Event && G->Event->Shows())
	{
		FRallyPen Pen; Pen.U = U; Pen.W = W; Pen.H = H; Pen.Side = Side; Pen.DoWide = [&](const FString& T, float Size, int32 F) { return Wide(T, Size, (EFace)F); }; Pen.DoText = [&](const FString& T, float X, float Y, float Size, FLinearColor C, float Align, int32 F) { Text(T, X, Y, Size, C, Align, (EFace)F); };
		Pen.Plate = Plate; Pen.Rim = Rim; Pen.Line = Line; Pen.Tri = [&](FVector2D A, FVector2D B, FVector2D C, FLinearColor Col) { Tri(A, B, C, Col, Col, Col); }; Pen.Icon = Icon; Pen.Head = Head; Pen.Shade = Shade; Pen.Fill = [&](FLinearColor C) { DrawRect(C, 0, 0, W, H); }; Pen.Keys = Keys; Pen.Over = Over; Pen.Hit = [&](int32 N, float X, float Y, float Wd, float Ht, int32 Rank) { Hit(TEXT("Ev"), N, X, Y, Wd, Ht, Rank); };
		bEvent = G->Event->Draw(Pen);
	}
	if (bEvent) {} else
	if (S.bControls && S.Mode != ERallyMode::Run)
	{
		const float X = 90 * U, Wd = 1120 * U, Kx = X + 520 * U, Kw = 250 * U, Bx = Kx + Kw + 10 * U, Bw = X + Wd - Bx - 10 * U; const TArray<FRallySim::FRow> R = S.Rows(); const bool bStill = S.Listen >= 0 || (S.Input && S.Input->SetupIndex() >= 0);
		if (S.Mode == ERallyMode::Pause) DrawRect(FLinearColor(0, 0, 0, .55f), 0, 0, W, H); Shade(FMath::Min(W, 1750 * U), .90f); Head(TEXT("CONTROLS"), X, 40 * U); float Y = 176 * U;
		{
			const int32 N = R[0].Options.Num(); const float Ch = 56 * U, Cw = (Wd - 12 * U) / N; Plate(X, Y, Wd, Ch, Rad, Card); if (S.Row == 0) Rim(X, Y, Wd, Ch, Rad, 3 * U, Amber);
			for (int32 J = 0; J < N; J++) { const bool Now = J == R[0].Now; const float Cx = X + 6 * U + J * Cw; if (Now) Plate(Cx, Y + 6 * U, Cw, Ch - 12 * U, 10 * U, S.Row == 0 ? Amber : Soft); TextM(R[0].Options[J], Cx + Cw / 2, Y + Ch / 2, 28, Now ? Ink : White, .5f); Hit(TEXT("Opt"), J, Cx, Y, Cw, Ch); }
			if (!bStill && Over(X, Y, Wd, Ch)) G->Sim->Row = 0; Y += Ch + 10 * U;
		}
		if (S.Tab < 3) { Text(TEXT("Keyboard"), Kx + Kw / 2, Y, 23, Dim, .5f, Plain); Text(TEXT("Wheel or controller"), Bx + Bw / 2, Y, 23, Dim, .5f, Plain); Y += 34 * U; } else Y += 8 * U;
		const float Rh = FMath::Min(S.Tab >= 3 ? 62 * U : 52 * U, (H - Y - 128 * U) / (R.Num() - 1)), Ch = Rh - 5 * U; const float Sz = FMath::Min(28.f, Ch / U * .72f);
		for (int32 I = 1; I < R.Num(); I++, Y += Rh)
		{
			const bool On = I == S.Row; const FRallySim::FRow& Q = R[I]; const float Cy = Y + Ch / 2, In = 5 * U; const bool bButton = Q.Act < 0 && Q.Value.IsEmpty(); const float Rw = bButton ? 500 * U : Wd;
			if (!bStill && Over(X, Y, Rw, Ch)) { if (G->Sim->Row != I) G->Sim->Note.Reset(); G->Sim->Row = I; if (Q.Act >= 0 && Mx > Kx) G->Sim->Col = Mx > Bx ? 1 : 0; }
			if (bButton) { Plate(X, Y, Rw, Ch, 11 * U, On ? Amber : Card); Icon(Q.Do == FRallySim::DoSetup ? IcWheel : Q.Do == FRallySim::DoReset ? IcAgain : IcTick, X + 18 * U, Cy - Ch * .29f, Ch * .58f, On ? Ink : Amber); TextM(Q.Name, X + 32 * U + Ch * .58f, Cy, Sz, On ? Ink : White); Hit(TEXT("Row"), I, X, Y, Rw, Ch); continue; }
			Plate(X, Y, Wd, Ch, 11 * U, Card); if (On) Rim(X, Y, Wd, Ch, 11 * U, 2.6f * U, Amber); TextM(Q.Name, X + 24 * U, Cy, Sz, On ? White : Soft);
			if (Q.Act >= 0)
			{
				auto Cell = [&](const FString& T, float Cx, float Cw, int32 C, bool Ask) { const bool Now = On && S.Col == C; const bool None = T == TEXT("-"); Plate(Cx, Y + In, Cw, Ch - 2 * In, 8 * U, Now ? Amber : Tile); const FString Show = Ask ? FString(TEXT("Press a key...")) : None ? FString(TEXT("Not set")) : T; TextM(Show, Cx + Cw / 2, Cy, Snug(Show, Cw - 20 * U, FMath::Min(25.f, Sz), Strong), Now ? Ink : None ? FLinearColor(.45f, .49f, .55f, .9f) : White, .5f); Hit(TEXT("Opt"), I * 16 + C, Cx, Y, Cw, Ch); };
				if (FRallySim::Actions()[Q.Act].Key.IsValid()) Cell(Q.Value, Kx, Kw, 0, S.Listen == Q.Act); if (!Q.Wheel.IsEmpty()) Cell(Q.Wheel, Bx, Bw, 1, false);
			}
			else if (Q.Options.Num())
			{
				const float Cw = 190 * U; Plate(Kx, Y + In, Cw * Q.Options.Num(), Ch - 2 * In, 9 * U, Tile);
				for (int32 J = 0; J < Q.Options.Num(); J++) { const bool Now = J == Q.Now; if (Now) Plate(Kx + J * Cw, Y + In, Cw, Ch - 2 * In, 9 * U, On ? Amber : Soft); TextM(Q.Options[J], Kx + (J + .5f) * Cw, Cy, Sz, Now ? Ink : White, .5f); Hit(TEXT("Opt"), I * 16 + J, Kx + J * Cw, Y, Cw, Ch); }
			}
			else if (Q.Do == FRallySim::DoSwitch)
			{
				const float Sw = 76 * U, Sh = 36 * U; Plate(Kx, Cy - Sh / 2, Sw, Sh, Sh / 2, Q.Now ? Green : Tile); Plate(Kx + (Q.Now ? Sw - Sh + 4 * U : 4 * U), Cy - Sh / 2 + 4 * U, Sh - 8 * U, Sh - 8 * U, Sh / 2, White); TextM(Q.Value, Kx + Sw + 18 * U, Cy, Sz, White); Hit(TEXT("Opt"), I * 16 + 1, Kx, Y, Sw + 90 * U, Ch);
			}
			else
			{
				const float Bz = Ch - 2 * In, Tx = Kx + Bz + 18 * U, Tw = 300 * U, Ex = Tx + Tw + 18 * U; for (int32 E = 0; E < 2; E++) { const float Qx = E ? Ex : Kx; Plate(Qx, Y + In, Bz, Bz, 9 * U, On ? Amber : Tile); const FVector2D M(Qx + Bz / 2, Cy); Line(M - FVector2D(8 * U, 0), M + FVector2D(8 * U, 0), 3.4f * U, On ? Ink : White); if (E) Line(M - FVector2D(0, 8 * U), M + FVector2D(0, 8 * U), 3.4f * U, On ? Ink : White); Hit(TEXT("Opt"), I * 16 + E, Qx, Y, Bz, Ch); }
				Plate(Tx, Cy - 5 * U, Tw, 10 * U, 5 * U, Tile); if (Q.Fill > .02f) Plate(Tx, Cy - 5 * U, Tw * Q.Fill, 10 * U, 5 * U, Amber); Plate(Tx + Tw * Q.Fill - 11 * U, Cy - 11 * U, 22 * U, 22 * U, 11 * U, White); TextM(Q.Value, Ex + Bz + 22 * U, Cy, Sz, White);
			}
		}
		if (S.Tab == 4)
		{
			static const TCHAR* const Does[][2] = { { TEXT("Left stick"), TEXT("Steer") }, { TEXT("Right trigger"), TEXT("Throttle") }, { TEXT("Left trigger"), TEXT("Brake") }, { TEXT("A or B"), TEXT("Handbrake") }, { TEXT("RB"), TEXT("Shift up") }, { TEXT("LB"), TEXT("Shift down") }, { TEXT("Right stick"), TEXT("Look; press it to centre VR") },
				{ TEXT("X"), TEXT("Put car back on the road") }, { TEXT("Y"), TEXT("Change view") }, { TEXT("Menu"), TEXT("Pause") }, { TEXT("View"), TEXT("Rally computer on or off") }, { TEXT("D-pad up"), TEXT("Next radio station") }, { TEXT("D-pad right"), TEXT("Next track") }, { TEXT("D-pad left / down"), TEXT("Radio / co-driver on or off") } };
			const float Ly = Y + 56 * U, Lh = 52 * U, Lw = (Wd - 20 * U) / 2; for (int32 I = 0; I < 14; I++) { const float Lx = X + (I / 7) * (Lw + 20 * U), Lt = Ly + (I % 7) * Lh; Plate(Lx, Lt, Lw, Lh - 6 * U, 10 * U, Card); Plate(Lx + 5 * U, Lt + 5 * U, 190 * U, Lh - 16 * U, 8 * U, Tile); TextM(Does[I][0], Lx + 100 * U, Lt + Lh / 2 - 3 * U, 24, White, .5f); TextM(Does[I][1], Lx + 214 * U, Lt + Lh / 2 - 3 * U, 26, Soft, 0, Plain); }
		}
		Text(S.ControlHelp(), X + 4 * U, Y + 6 * U, 26, S.Note.IsEmpty() ? Dim : Amber, 0, Plain); Keys(X, TEXT("Select"), TEXT("Back"));
	}
	else if (S.Mode == ERallyMode::Menu && S.bGarage && S.bTune)
	{
		const float X = 90 * U, Wd = 800 * U; Shade(FMath::Min(W, 1300 * U), .86f); Head(TEXT("TUNING"), X, 40 * U); const TArray<FRallySim::FRow> R = S.Rows(); Text(UTF8_TO_TCHAR(rally::CarSpec::All()[S.Cfg.Car].Name.c_str()), X + Wd, 112 * U, 30, Amber, 1); float Y = 172 * U; const float Ht = 45 * U, Gap = 4 * U;
		for (int32 I = 0; I < rally::Tune::Count; I++)
		{
			const bool On = I == S.Row; const int32 N = R[I].Options.Num(); const float Bx = X + 270 * U, Bw = 320 * U, Cw = Bw / N; Plate(X, Y, Wd, Ht, 10 * U, Card); if (On) Rim(X, Y, Wd, Ht, 10 * U, 3 * U, Amber);
			TextM(R[I].Name, X + 18 * U, Y + Ht / 2, 26, On ? Amber : White); TextM(R[I].Value, X + Wd - 18 * U, Y + Ht / 2, 26, R[I].Now == -rally::Tune::Least(I) ? Dim : White, 1);
			for (int32 J = 0; J < N; J++) { const bool Now = J == R[I].Now, Mid = J == -rally::Tune::Least(I); const float Th = (Now ? 27 : Mid ? 17 : 9) * U; Plate(Bx + J * Cw + 2 * U, Y + (Ht - Th) / 2, Cw - 4 * U, Th, 4 * U, Now ? (On ? Amber : Soft) : Tile); Hit(TEXT("Opt"), I * 16 + J, Bx + J * Cw, Y, Cw, Ht); }
			if (Over(X, Y, Wd, Ht) && G->Sim->Row != I) { G->Sim->Row = I; G->Sim->Note.Reset(); } Y += Ht + Gap;
		}
		Y += 4 * U; Item(rally::Tune::Count, IcAgain, R[rally::Tune::Count].Name, TEXT(""), X, Y, 396 * U, 54 * U, false); Item(rally::Tune::Count + 1, IcTick, R[rally::Tune::Count + 1].Name, TEXT(""), X + 404 * U, Y, 396 * U, 54 * U, false); Y += 58 * U;
		Text(S.TuneHelp(), X + 4 * U, Y, 25, S.Note.IsEmpty() ? Dim : Amber, 0, Plain); Keys(X, TEXT("Select"), TEXT("Back"));
	}
	else if (S.Mode == ERallyMode::Menu && S.bGarage && S.bShop)
	{
		const float X = 90 * U, Wd = 800 * U; Shade(FMath::Min(W, 1300 * U), .86f); Head(TEXT("STYLE SHOP"), X, 40 * U); Purse(X + Wd, 100 * U); const TArray<FRallySim::FRow> R = S.Rows(); float Y = 178 * U; auto Vivid = [](FLinearColor C) { C.A = 1; return C; };
		for (int32 I = 0; I < R.Num(); I++)
		{
			const bool On = I == S.Row; if (!R[I].Options.Num()) { Item(I, IcTick, R[I].Name, TEXT(""), X, Y, 400 * U, 62 * U, false); Y += 62 * U; continue; }
			const int32 N = R[I].Options.Num(), Cols = I == 0 ? 7 : N; const float Ch = 74 * U, Gap = 8 * U, Ht = 50 * U + ((N - 1) / Cols + 1) * (Ch + Gap) + 4 * U, Top = Y, Px = X + 14 * U, Cw = (Wd - 28 * U - Gap * (Cols - 1)) / Cols;
			Plate(X, Y, Wd, Ht, Rad, Card); if (On) Rim(X, Y, Wd, Ht, Rad, 3 * U, Amber); Text(R[I].Name, X + 20 * U, Y + 7 * U, 25, On ? Amber : Dim); Text(R[I].Value, X + Wd - 20 * U, Y + 7 * U, 25, White, 1);
			for (int32 J = 0; J < N; J++)
			{
				const float Cx = Px + (J % Cols) * (Cw + Gap), Cy = Y + 44 * U + (J / Cols) * (Ch + Gap); const bool Now = J == R[I].Now, Mine = S.Owns(I, J);
				if (I == 0) { const FRallySim::FLivery& L = FRallySim::Liveries[J]; Plate(Cx, Cy, Cw, Ch, 10 * U, Vivid(L.A)); DrawRect(Vivid(L.B), Cx + Cw * .58f, Cy + 1 * U, Cw * .19f, Ch - 2 * U); DrawRect(Vivid(L.C), Cx + Cw * .81f, Cy + 1 * U, Cw * .07f, Ch - 2 * U); }
				else
				{
					Plate(Cx, Cy, Cw, Ch, 10 * U, Tile); const FVector2D M(Cx + Cw / 2, Cy + (Mine ? Ch / 2 : Ch * .36f)); const float Rr = (Mine ? 24 : 19) * U; const FRallySim::FExtra& E = (I == 1 ? FRallySim::Rims : FRallySim::Lamps)[J]; FLinearColor C = Vivid(E.C); if (I == 2) { C *= 1 / FMath::Max(1.f, C.GetMax()); C.A = 1; }
					if (J == 0) Rim(M.X - Rr, M.Y - Rr, 2 * Rr, 2 * Rr, Rr, 3 * U, Soft); else Plate(M.X - Rr, M.Y - Rr, 2 * Rr, 2 * Rr, Rr, C); if (I == 1) { if (J) Rim(M.X - Rr, M.Y - Rr, 2 * Rr, 2 * Rr, Rr, 2 * U, FLinearColor(1, 1, 1, .35f)); for (int32 K = 0; K < 5; K++) { const float A = K * UE_TWO_PI / 5 - UE_HALF_PI; const FVector2D D(FMath::Cos(A), FMath::Sin(A)); if (J) Plate(M.X + D.X * Rr * .62f - Rr * .17f, M.Y + D.Y * Rr * .62f - Rr * .17f, Rr * .34f, Rr * .34f, Rr * .17f, Tile); else Line(M, M + D * Rr * .9f, 3 * U, Soft); } }
				}
				if (!Mine) { const FString P = FString::FormatAsNumber(FRallySim::Price(I, J)); const bool bCan = S.Cfg.Credits >= FRallySim::Price(I, J); const float Bh = 25 * U; Plate(Cx + 3 * U, Cy + Ch - Bh - 3 * U, Cw - 6 * U, Bh, 8 * U, FLinearColor(.008f, .010f, .014f, .88f)); const float Tw = Wide(P, 22, Strong), Lx = Cx + (Cw - Tw - 21 * U) / 2; Icon(IcLock, Lx, Cy + Ch - Bh + .5f * U, 17 * U, bCan ? Amber : Dim); TextM(P, Lx + 21 * U, Cy + Ch - Bh / 2 - 3 * U, 22, bCan ? White : Dim); }
				if (Now) Rim(Cx, Cy, Cw, Ch, 10 * U, 4 * U, On ? Amber : White); if (Now && Mine) { const float Tx = I ? Cx + Cw - 30 * U : Cx + 8 * U, Ty = I ? Cy + 6 * U : Cy + Ch / 2 - 13 * U; Plate(Tx, Ty, 26 * U, 26 * U, 13 * U, On ? Amber : White); Icon(IcTick, Tx + 5 * U, Ty + 5 * U, 16 * U, Ink); }
				Hit(TEXT("Opt"), I * 16 + J, Cx, Cy, Cw, Ch);
			}
			Y += Ht + 10 * U; if (Over(X, Top, Wd, Ht)) { if (G->Sim->Row != I) { G->Sim->bSure = false; G->Sim->Note.Reset(); } G->Sim->Row = I; }
		}
		Text(S.ShopHelp(), X + 4 * U, Y + 12 * U, 28, S.Note.IsEmpty() ? Dim : Amber, 0, Plain); if (S.Row != R.Num() - 1) Text(TEXT("Looks only: nothing here changes how a car drives."), X + 4 * U, Y + 50 * U, 24, FLinearColor(.5f, .54f, .6f, .85f), 0, Plain); Keys(X, TEXT("Buy"), TEXT("Back"));
	}
	else if (S.Mode == ERallyMode::Menu && S.bGarage)
	{
		const float X = 90 * U, Wd = 800 * U; Shade(FMath::Min(W, 1300 * U), .86f); Head(TEXT("GARAGE"), X, 40 * U);
		const TArray<FRallySim::FRow> R = S.Rows(); float Y = 178 * U;
		for (int32 I = 0; I < R.Num(); I++)
		{
			const bool On = I == S.Row; if (!R[I].Options.Num()) { if (R[I].Do == FRallySim::DoShop) Item(I, IcCoin, R[I].Name, FString::FormatAsNumber(S.Cfg.Credits), X, Y, 320 * U, 62 * U, false); else if (R[I].Do == FRallySim::DoTune) Item(I, IcWheel, R[I].Name, R[I].Value, X + 328 * U, Y, 290 * U, 62 * U, false); else { Item(I, IcTick, R[I].Name, TEXT(""), X + 626 * U, Y, 174 * U, 62 * U, false); Y += 62 * U; } continue; }
			const float Ht = 116 * U, Top = Y; Plate(X, Y, Wd, Ht, Rad, Card); if (On) Rim(X, Y, Wd, Ht, Rad, 3 * U, Amber); Text(R[I].Name, X + 20 * U, Y + 7 * U, 25, On ? Amber : Dim); if (I == 2) Text(R[I].Value, X + Wd - 20 * U, Y + 7 * U, 25, White, 1);
			const int32 N = R[I].Options.Num(); const float Px = X + 14 * U, Py = Y + 44 * U, Ch = 58 * U, Gap = 8 * U, Cw = (Wd - 28 * U - Gap * (N - 1)) / N;
			for (int32 J = 0; J < N; J++)
			{
				const float Cx = Px + J * (Cw + Gap); const bool Now = J == R[I].Now;
				if (I == 2) { const FRallySim::FLivery& L = FRallySim::Liveries[S.OwnedPaints()[J]]; auto Vivid = [](FLinearColor C) { C.A = 1; return C; }; Plate(Cx, Py, Cw, Ch, 10 * U, Vivid(L.A)); DrawRect(Vivid(L.B), Cx + Cw * .56f, Py + 1 * U, Cw * .20f, Ch - 2 * U); DrawRect(Vivid(L.C), Cx + Cw * .80f, Py + 1 * U, Cw * .07f, Ch - 2 * U); Rim(Cx, Py, Cw, Ch, 10 * U, Now ? 4 * U : 1.6f * U, Now ? (On ? Amber : White) : FLinearColor(1, 1, 1, .18f)); if (Now) { Plate(Cx + 9 * U, Py + Ch / 2 - 15 * U, 30 * U, 30 * U, 15 * U, On ? Amber : White); Icon(IcTick, Cx + 15 * U, Py + Ch / 2 - 9 * U, 18 * U, Ink); } }
				else { Plate(Cx, Py, Cw, Ch, 10 * U, Now ? (On ? Amber : Soft) : Tile); TextM(R[I].Options[J], Cx + Cw / 2, Py + Ch / 2, Snug(R[I].Options[J], Cw - 20 * U, 29, Strong), Now ? Ink : White, .5f); }
				Hit(TEXT("Opt"), I * 16 + J, Cx, Py, Cw, Ch);
			}
			Y += Ht + 10 * U; if (Over(X, Top, Wd, Ht)) G->Sim->Row = I;
		}
		Text(Help(S.Row, S), X + 4 * U, Y + 8 * U, 26, Dim, 0, Plain); Keys(X, TEXT("Select"), TEXT("Back"));
		// What the numbers behind it say.
		const rally::CarSpec& C = rally::CarSpec::All()[S.Cfg.Car]; float Hp = 0; for (const rally::TorquePoint& Q : C.Torque) if (Q.Rpm <= C.MaxRpm) Hp = FMath::Max(Hp, Q.Nm * Q.Rpm / 7127.f);
		const FString Facts[][2] = { { FString::Printf(TEXT("%d hp"), FMath::RoundToInt(Hp / 5) * 5), TEXT("Power") }, { FString::Printf(TEXT("%.0f kg"), C.Mt()), TEXT("Weight") }, { FString::FromInt((int32)C.Ratios.size()), TEXT("Gears") } }; float Fx = W - 60 * U; const float Fy = H - 130 * U;
		for (int32 I = 2; I >= 0; I--) { const float Fw = FMath::Max(Wide(Facts[I][0], 44, Title), 80 * U) + 44 * U; Fx -= Fw; Plate(Fx, Fy, Fw, 92 * U, Rad, Card); Text(Facts[I][1], Fx + Fw / 2, Fy + 7 * U, 23, Dim, .5f, Plain); Text(Facts[I][0], Fx + Fw / 2 - 2 * U, Fy + 31 * U, 44, White, .5f, Title); Fx -= 10 * U; }
	}
	else if (S.Mode == ERallyMode::Menu && S.bStages)
	{
		// The choices on the left, and beside them what they add up to. On narrow pictures the choices make room for the description.
		const float X = 90 * U, Wd = FMath::Min(1080 * U, W - (90 + 22 + 50 + 500) * U), Nx = X + Wd + 22 * U, Nw = FMath::Min(W - Nx - 50 * U, 620 * U); Shade(FMath::Min(W, 2300 * U), .90f); Head(TEXT("STAGE"), X, 40 * U); const TArray<FRallySim::FRow> R = S.Rows(); float Y = 178 * U; static const float Deep[] = { 210, 118, 118, 118 };
		static const TCHAR* const Under[] = { TEXT("Gravel"), TEXT("Tarmac"), TEXT("Snow"), TEXT("Sand, gravel"), TEXT("Mountain"), TEXT("Mixed"), TEXT("Practice") };
		for (int32 I = 0; I < R.Num() && R[I].Options.Num(); I++)
		{
			const bool On = I == S.Row; const float Ht = Deep[FMath::Min(I, 3)] * U, Top = Y; Plate(X, Y, Wd, Ht, Rad, Card); if (On) Rim(X, Y, Wd, Ht, Rad, 3 * U, Amber); Text(R[I].Name, X + 20 * U, Y + 7 * U, 25, On ? Amber : Dim);
			const int32 N = R[I].Options.Num(), Cols = I == 0 ? 4 : N; const float Gap = 8 * U, Ch = I ? 60 * U : 72 * U, Cw = (Wd - 28 * U - Gap * (Cols - 1)) / Cols;
			for (int32 J = 0; J < N; J++)
			{
				const float Cx = X + 14 * U + (J % Cols) * (Cw + Gap), Cy = Y + 44 * U + (J / Cols) * (Ch + Gap); const bool Now = J == R[I].Now; const FLinearColor C = Now ? Ink : White; Plate(Cx, Cy, Cw, Ch, 10 * U, Now ? (On ? Amber : Soft) : Tile);
				if (I == 0) { Text(R[I].Options[J], Cx + Cw / 2, Cy + 6 * U, 29, C, .5f); Text(Under[J], Cx + Cw / 2, Cy + 40 * U, 22, Now ? Ink : Dim, .5f, Plain); } else TextM(R[I].Options[J], Cx + Cw / 2, Cy + Ch / 2, 29, C, .5f);
				Hit(TEXT("Opt"), I * 16 + J, Cx, Cy, Cw, Ch);
			}
			Y += Ht + 10 * U; if (Over(X, Top, Wd, Ht)) G->Sim->Row = I;
		}
		{ const float Ht = 72 * U, W1 = Wd * .4f, W2 = (Wd - W1 - 20 * U) / 2; Item(4, IcPlay, R[4].Name, TEXT(""), X, Y, W1, Ht, false); Item(5, IcAgain, R[5].Name, TEXT(""), X + W1 + 10 * U, Y, W2, Ht, false); Item(6, IcTick, R[6].Name, TEXT(""), X + W1 + W2 + 20 * U, Y, W2, Ht, false); Y += Ht + 12 * U; }
		if (S.Row >= 4) Text(S.Row == 4 ? TEXT("Every road is made for you: nobody has driven it before.") : S.Row == 5 ? TEXT("The same conditions on another road.") : TEXT("Back to the main menu."), X + 4 * U, Y, 26, Dim, 0, Plain);
		Keys(X, TEXT("Select"), TEXT("Back"));
		// What it will be like.
		{
			const float Nt = 178 * U, Nh = 770 * U, In = 26 * U; Plate(Nx, Nt, Nw, Nh, 20 * U, Card); float Ly = Nt + 18 * U; Text(R[0].Value, Nx + In, Ly, 52, White, 0, Title); Ly += 66 * U;
			FString Sky = R[1].Value + TEXT(", ") + R[2].Value.ToLower() + TEXT(", ") + R[3].Value.ToLower() + TEXT(" speed"); Text(Sky, Nx + In, Ly, 26, Amber); Ly += 48 * U;
			if (S.Waiting()) Text(TEXT("Building the stage..."), Nx + In, Ly + 10 * U, 30, Dim);
			else
			{
				const FRallySim::FBrief B = S.Brief(); const int32 Cols = 3; const float Gap = 8 * U, Fw = (Nw - 2 * In - Gap * (Cols - 1)) / Cols, Fh = 82 * U;
				for (int32 I = 0; I < B.Facts.Num(); I++) { const float Fx = Nx + In + (I % Cols) * (Fw + Gap), Fy = Ly + (I / Cols) * (Fh + Gap); Plate(Fx, Fy, Fw, Fh, 10 * U, Tile); Text(B.Facts[I].Key, Fx + Fw / 2, Fy + 7 * U, 22, Dim, .5f, Plain); Text(B.Facts[I].Value, Fx + Fw / 2, Fy + 35 * U, Snug(B.Facts[I].Value, Fw - 16 * U, 31, Strong), White, .5f); }
				Ly += ((B.Facts.Num() + Cols - 1) / Cols) * (Fh + Gap) + 14 * U;
				for (const FString& Q : B.Lines)
				{
					TArray<FString> Words; Q.ParseIntoArray(Words, TEXT(" ")); FString L; auto Out = [&] { Text(L, Nx + In, Ly, 26, Soft, 0, Plain); Ly += 34 * U; L.Reset(); };
					for (const FString& Wo : Words) { const FString Try = L.IsEmpty() ? Wo : L + TEXT(" ") + Wo; if (Wide(Try, 26, Plain) > Nw - 2 * In) { Out(); L = Wo; } else L = Try; } if (!L.IsEmpty()) Out(); Ly += 10 * U;
				}
			}
		}
	}
	else if (S.Mode == ERallyMode::Menu)
	{
		const float X = 90 * U, Wd = 760 * U; Shade(FMath::Min(W, 1250 * U), .80f); const TArray<FRallySim::FRow> R = S.Rows();
		Text(TEXT("TSD RALLY"), X - 6 * U, 34 * U, 122, White, 0, Title); Plate(X, 172 * U, 84 * U, 7 * U, 4 * U, Amber); Text(TEXT("TIME  SPEED  DISTANCE"), X + 100 * U, 159 * U, 27, Dim); Purse(X + Wd, 152 * U);
		const FString Name = UTF8_TO_TCHAR(S.Stage->Name.c_str()), Long = S.Long(S.Stage->FinishS - S.Stage->StartS); float Y = 216 * U; const int32 Go = S.RowOf(FRallySim::DoStart), Change = S.RowOf(FRallySim::DoStages), Week = S.RowOf(FRallySim::DoEvent);
		// The two ways to drive, side by side, each a card of its own with what it is and how to begin.
		const float Apart = 12 * U, Cw = (Wd - Apart) / 2, Ch = 240 * U, In = 14 * U;
		auto Way = [&](float Cx, int32 Ic, const TCHAR* What, const TCHAR* About, int32 I, const FString& Sub, bool bChosen)
		{
			Plate(Cx, Y, Cw, Ch, 20 * U, Card); if (bChosen) Rim(Cx, Y, Cw, Ch, 20 * U, 2.4f * U, FLinearColor(1, .47f, .05f, .8f)); Icon(Ic, Cx + In + 4 * U, Y + 15 * U, 32 * U, Amber); TextM(What, Cx + In + 48 * U, Y + 31 * U, 40, White, 0, Title); TextM(About, Cx + In + 4 * U, Y + 67 * U, Snug(About, Cw - 2 * In - 8 * U, 25, Plain), Dim, 0, Plain);
			const bool On = S.Row == I; const float Bx = Cx + In, By = Y + 90 * U, Bw = Cw - 2 * In, Bh = 76 * U, Z = 50 * U; Plate(Bx, By, Bw, Bh, 14 * U, On ? Amber : Tile); if (!On) Rim(Bx, By, Bw, Bh, 14 * U, 2 * U, FLinearColor(1, .47f, .05f, .6f)); Plate(Bx + 13 * U, By + 13 * U, Z, Z, Z / 2, On ? Ink : Amber); Icon(IcPlay, Bx + 13 * U + Z * .24f, By + 13 * U + Z * .22f, Z * .56f, On ? Amber : Ink);
			TextM(R[I].Name, Bx + 78 * U, By + 25 * U, 35, On ? Ink : White); TextM(Sub, Bx + 78 * U, By + 55 * U, Snug(Sub, Bw - 90 * U, 24, Strong), On ? InkSoft : Dim); Hit(TEXT("Row"), I, Bx, By, Bw, Bh); if (Over(Bx, By, Bw, Bh)) G->Sim->Row = I;
		};
		Way(X, IcPin, TEXT("SINGLE STAGE"), TEXT("One road on its own, any time you like."), Go, S.Waiting() ? FString(TEXT("Building the stage...")) : Name + TEXT(",  ") + Long + TEXT(",  ") + R[Change].Value.ToLower(), S.Row == Go || S.Row == Change); Item(Change, IcAgain, R[Change].Name, TEXT(""), X + In, Y + 172 * U, Cw - 2 * In, 54 * U, false);
		const float Ex = X + Cw + Apart; Way(Ex, IcSpeed, TEXT("RALLY WEEKEND"), TEXT("Several stages in a row against rivals."), Week, R[Week].Value, S.Row == Week); TextM(TEXT("One car for all of them, with repairs"), Ex + In + 4 * U, Y + 187 * U, 23, Dim, 0, Plain); TextM(TEXT("in between. Fewest points wins."), Ex + In + 4 * U, Y + 213 * U, 23, Dim, 0, Plain);
		Y += Ch + 12 * U; const float Ht = 51 * U, Gap = 7 * U, Half = (Wd - Gap) / 2; auto IconOf = [](int32 Do) { return Do == FRallySim::DoGarage ? IcCar : Do == FRallySim::DoResults ? IcTick : Do == FRallySim::DoCoDriver ? IcTalk : Do == FRallySim::DoRadio ? IcRadio : Do == FRallySim::DoDamage ? IcCrash : Do == FRallySim::DoControls ? IcWheel : Do == FRallySim::DoQuit ? IcQuit : IcPlay; };
		{ const int32 I = S.RowOf(FRallySim::DoFree); const float Fh = 62 * U; Item(I, IcAgain, R[I].Name, R[I].Value, X, Y, Wd, Fh, false); if (S.Row != I) Rim(X, Y, Wd, Fh, 14 * U, 2 * U, FLinearColor(1, .47f, .05f, .6f)); Y += Fh + 12 * U; }
		for (const int32 Do : { (int32)FRallySim::DoGarage, (int32)FRallySim::DoResults, (int32)FRallySim::DoCoDriver, (int32)FRallySim::DoRadio, (int32)FRallySim::DoDamage }) { const int32 I = S.RowOf(Do); Item(I, IconOf(Do), R[I].Name, R[I].Value, X, Y, Wd, Ht, Do != FRallySim::DoGarage && Do != FRallySim::DoResults); Y += Ht + Gap; }
		for (const int32 Do : { (int32)FRallySim::DoHowTo, (int32)FRallySim::DoControls }) { for (int32 K = 0; K < 2; K++) { const int32 I = S.RowOf(Do) + K; Item(I, IconOf(R[I].Do), R[I].Name, TEXT(""), X + K * (Half + Gap), Y, Half, Ht, false); } Y += Ht + Gap; } Y -= Gap;
		Text(Help(S.Row, S), X + 4 * U, Y + 10 * U, 26, Dim, 0, Plain); Keys(X, TEXT("Select"), TEXT(""));
	}	else
	{
		// Bottom right: gear, speed, and the revs as leaning bars that light up one by one.
		{
			const float Pw = 400 * U, Ph = 124 * U, Px = W - Side - Pw - 62 * U, Py = H - Ph - 74 * U; const bool Hot = V.Rpm > V.MaxRpm * .92f; Slab(Px, Py, Pw, Ph, Dark); Slab(Px, Py, 104 * U, Ph, Hot ? Red : Amber);
			Text(V.Gear < 0 ? TEXT("R") : V.Gear == 0 ? TEXT("N") : *FString::FromInt(V.Gear), Px + 64 * U, Py - 6 * U, 108, Hot ? White : Ink, .5f, Title); Text(FString::FromInt(S.Fast(FMath::Abs(V.Speed) * 3.6f)), Px + Pw - 78 * U, Py + 4 * U, 92, White, 1, Title); Text(S.FastUnit(), Px + Pw - 66 * U, Py + 62 * U, 26, Dim);
			const int32 N = 26; const float Bw = (Pw + 6 * U) / N, Rp = FMath::Clamp(V.Rpm / V.MaxRpm, 0.f, 1.f); for (int32 I = 0; I < N; I++) { const float Q = (I + .5f) / N; const bool Lit = Q < Rp; FLinearColor C = Q > .90f ? Red : Q > .74f ? Amber : White; if (!Lit) C = FLinearColor(C.R * .4f, C.G * .4f, C.B * .4f, .32f); Slab(Px - 8 * U + I * Bw, Py + Ph + 8 * U, Bw - 5 * U, 22 * U, C); }
		}
		// Left of the speed: the car from above, once something is broken. White is whole, red is wrecked.
		if (const rally::Damage& Hm = V.Harm; Hm.Mode != rally::Damage::Off && Hm.Total() > .015f)
		{
			using Dm = rally::Damage; const float Pw = 150 * U, Ph = 124 * U, Px = W - Side - 400 * U - 62 * U - Pw - 16 * U, Py = H - Ph - 74 * U; Slab(Px, Py, Pw, Ph, Dark);
			auto Worse = [&](float Q) { Q = FMath::Clamp(Q, 0.f, 1.f); FLinearColor C = Q < .5f ? FMath::Lerp(FLinearColor(.62f, .66f, .72f), Amber, Q * 2) : FMath::Lerp(Amber, Red, Q * 2 - 1); C.A = .55f + .4f * Q; return C; };
			const float Cx = Px + Pw / 2 + 14 * U, Cy = Py + Ph / 2, Hw = 21 * U, Hl = 47 * U, B = 8 * U, G2 = 2 * U; auto Box = [&](float X, float Y, float Wd, float Ht, FLinearColor C) { DrawRect(C, FMath::RoundToFloat(X), FMath::RoundToFloat(Y), FMath::RoundToFloat(Wd), FMath::RoundToFloat(Ht)); }; const float Third = Hw * 2 / 3;
			for (int32 E = 0; E < 2; E++) for (int32 I = 0; I < 3; I++) Box(Cx - Hw + I * Third, E ? Cy + Hl - B : Cy - Hl, Third - G2, B, Worse(Hm.Crush[(E ? Dm::RearLeft : Dm::FrontLeft) + I] / .35f));
			Box(Cx - Hw, Cy - Hl + B + G2, B * .7f, (Hl - B - G2) * 2, Worse(Hm.Crush[Dm::Left] / .35f)); Box(Cx + Hw - B * .7f - G2, Cy - Hl + B + G2, B * .7f, (Hl - B - G2) * 2, Worse(Hm.Crush[Dm::Right] / .35f));
			const float In = Hw - B * .7f - 3 * U; Box(Cx - In - G2 / 2, Cy - Hl + B + 5 * U, In * 2, 20 * U, Worse(FMath::Max3(Hm.Engine * 1.6f, (Hm.Heat - .6f) * 2.5f, Hm.Leak > 0 ? .35f : 0.f))); Box(Cx - In - G2 / 2, Cy - 6 * U, In * 2, 28 * U, Worse(Hm.Crush[Dm::Roof] / .3f));
			for (int32 I = 0; I < 4; I++) { const rally::Damage::Corner& Q = Hm.Corners[I]; Box(I & 1 ? Cx + Hw + 3 * U : Cx - Hw - 14 * U, I < 2 ? Cy - 37 * U : Cy + 15 * U, 10 * U, 22 * U, Worse(FMath::Max3(FMath::Abs(Q.Toe) * 11, Q.Tired, Q.Hole > 0 ? .6f + Q.Flat * .4f : 0.f))); }
		}
		// Top left: the rally clock, how far along, and how early or late.
		{
			const float X = Side + 40 * U, Y = 36 * U, Pw = 390 * U; const FString Name = (S.bFree ? FString(TEXT("Free drive,  ")) : FString()) + UTF8_TO_TCHAR(S.Stage->Name.c_str()); const float Tw = Wide(Name, 24, Strong) + 40 * U; Slab(X + 21 * U, Y, Tw, 34 * U, Amber); Text(Name, X + 44 * U, Y + 2 * U, 24, Ink);
			Slab(X, Y + 38 * U, Pw, 86 * U, Dark); if (S.bFree) { const double Far = FMath::Clamp(V.S - S.Stage->StartS, 0.0, S.Stage->FinishS - S.Stage->StartS); Text(S.Long(Far), X + 34 * U, Y + 36 * U, 68, White, 0, Title); Text(FString::Printf(TEXT("of %.1f"), S.Far(S.Stage->FinishS - S.Stage->StartS)), X + Pw - 18 * U, Y + 74 * U, 28, Dim, 1, Plain); } else Text(FRallySim::Clock(V.LapTime), X + 34 * U, Y + 36 * U, 68, V.Finished ? Green : White, 0, Title); if (V.Timed) { Text(FString::FromInt(S.Fast(S.Stage->CastAt(V.S))), X + Pw - 14 * U, Y + 38 * U, 44, White, 1, Title); Text(FString(TEXT("target ")) + S.FastUnit(), X + Pw - 18 * U, Y + 86 * U, 22, Dim, 1, Plain); }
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
				const FString T = UTF8_TO_TCHAR(S.NoteText(A->Text).c_str()); const bool bBend = A->Dir != 0; const float Tw = Wide(T, 48, Strong), Iw = 92 * U, Pw = Iw + Tw + 62 * U, Ph = 78 * U, X = W / 2 - Pw / 2, Y = 36 * U; const FLinearColor C = Tint(*A); Slab(X, Y, Pw, Ph, Dark); Slab(X, Y, Iw, Ph, C); Text(T, X + Iw + 32 * U, Y + 9 * U, 48, White);
				const FVector2D Mid(X + Iw / 2 + Ph * Lean / 2, Y + Ph / 2); const float Th = 9 * U; auto Bar = [&](FVector2D P, FVector2D Q) { const FVector2D N = FVector2D(-(Q - P).Y, (Q - P).X).GetSafeNormal() * Th / 2; Quad({ P + N, Q + N, Q - N, P - N }, { Ink, Ink, Ink, Ink }); };
				if (bBend) { static const float Turns[] = { 0, 168, 118, 88, 64, 42, 24, 14 }; const float An = FMath::DegreesToRadians(Turns[FMath::Clamp(A->Severity, 1, 7)]) * FMath::Sign((float)A->Dir), R = 15 * U; FVector2D P = Mid + FVector2D(-FMath::Sign((float)A->Dir) * 12 * U * FMath::Min(1.f, FMath::Abs(An)), 28 * U), D(0, -1); Bar(P, P + D * 24 * U); P += D * 24 * U; const int32 N = 8; for (int32 I = 0; I < N; I++) { D = D.GetRotated(FMath::RadiansToDegrees(An / N)); const FVector2D Q = P + D * (R * FMath::Max(.6f, FMath::Abs(An)) / N); Bar(P - D * U, Q + D * U); P = Q; } Bar(P, P + D * 9 * U); P += D * 8 * U; const FVector2D Sd(-D.Y, D.X); Tri(P + Sd * 13 * U, P - Sd * 13 * U, P + D * 18 * U, Ink, Ink, Ink); }
				else Text(TEXT("!"), Mid.X, Y - 1 * U, 66, Ink, .5f, Title);
				if (B) { const FString Tb = UTF8_TO_TCHAR(S.NoteText(B->Text).c_str()); const float Bw = Wide(Tb, 28, Strong) + 46 * U, Bx = W / 2 - Bw / 2 - 10 * U; Slab(Bx, Y + Ph + 6 * U, Bw, 40 * U, Dark); Slab(Bx, Y + Ph + 6 * U, 8 * U, 40 * U, Tint(*B)); Text(Tb, Bx + 28 * U, Y + Ph + 8 * U, 28, Dim); }
			}
		}
		// Before the start: where this is and how fast, then the seconds.
		if (S.Mode == ERallyMode::Run && S.FilmTime < 0 && !S.bHold)
		{
			const float My2 = H * .30f;
			if (V.Leg == ERallyLeg::Roll) { const FString A = UTF8_TO_TCHAR(S.Stage->Name.c_str()), B = FString::Printf(TEXT("%s     first average %d %s"), *S.Long(S.Stage->FinishS - S.Stage->StartS), S.Fast(S.Stage->CastAt(S.Stage->StartS + 1)), S.FastUnit()); const float Pw = FMath::Max(Wide(A, 64, Title), Wide(B, 30, Strong)) + 120 * U; Slab(W / 2 - Pw / 2, My2 - 76 * U, Pw, 150 * U, Dark); Slab(W / 2 - Pw / 2, My2 - 76 * U, 10 * U, 150 * U, Amber); Text(A, W / 2 + 8 * U, My2 - 72 * U, 64, White, .5f, Title); Text(B, W / 2, My2 + 18 * U, 30, Dim, .5f); KeyTag(TEXT("Enter"), TEXT("Skip to the line"), 4, W / 2, My2 + 88 * U, true); }
			else if (V.Leg == ERallyLeg::Count)
			{
				const int32 N = FMath::CeilToInt(V.Count); const float In = N - V.Count, Sz = 190 - 30 * FMath::Min(1.f, In * 5); Plate(W / 2 - 110 * U, My2 - 110 * U, 220 * U, 220 * U, 110 * U, Dark); Rim(W / 2 - 110 * U, My2 - 110 * U, 220 * U, 220 * U, 110 * U, 8 * U, N > 1 ? Red : Amber); Text(FString::FromInt(N), W / 2 - 4 * U, My2 - Sz * .62f * U, Sz, White, .5f, Title);
				if (!S.AutoDrive && V.Gear == 0) Text(TEXT("Put it in first gear"), W / 2, My2 + 126 * U, 32, White, .5f);
			}
			else if (V.Gone < 1.3f) { const float A = 1 - FMath::Clamp((V.Gone - .8f) * 2, 0.f, 1.f); Plate(W / 2 - 150 * U, My2 - 90 * U, 300 * U, 180 * U, 40 * U, FLinearColor(Green.R * .8f, Green.G * .8f, Green.B * .8f, .9f * A)); Text(TEXT("GO"), W / 2 - 4 * U, My2 - 100 * U, 160, FLinearColor(1, 1, 1, A), .5f, Title); }
			if (V.Finished && (V.Timed || S.bFree) && !V.Stopped) { const bool bPast = V.ToStop < -6; const FString A = bPast ? FString(TEXT("Stop here")) : TEXT("Stop at the red board   ") + S.Near(FMath::Max(0.0, V.ToStop)); const float Pw = Wide(A, 44, Strong) + 150 * U, X = W / 2 - Pw / 2; Slab(X, My2 - 44 * U, Pw, 84 * U, Dark); Plate(X + 26 * U, My2 - 34 * U, 64 * U, 64 * U, 32 * U, Red); TextM(TEXT("STOP"), X + 58 * U, My2 - 2 * U, 23, White, .5f); Text(A, X + 112 * U, My2 - 28 * U, 44, White); }
		}
		// Past the finish: how it went and what it paid. Not on the haptics strip, which is not timed.
		// It waits until the car is slow, so that it never hides the road.
		if (S.bDone && S.Mode == ERallyMode::Pause && V.Finished)
		{
			DrawRect(FLinearColor(0, 0, 0, .30f), 0, 0, W, H);
			const rally::Prize& P = V.Won; const bool bPaid = !S.bFree && P.Why == rally::Prize::Paid; const float Pw = 860 * U, X = W / 2 - Pw / 2, In = 34 * U, Gh = V.Passes.size() ? 176 * U : 0; TArray<TPair<FString, FString>> L; auto Plus = [](int32 Q) { return TEXT("+") + FString::FormatAsNumber(Q); };
			if (bPaid) { L.Add({ TEXT("Stage finished"), Plus(P.Finish) }); L.Add({ FString::Printf(TEXT("Timing, %d of %d controls spot on"), P.Spot, P.Controls), Plus(P.OnTime) }); if (P.Bonus) L.Add({ TEXT("Medal"), Plus(P.Bonus) }); if (P.Extra) L.Add({ FString(UTF8_TO_TCHAR(rally::Tsd::Paces[S.Stage->Pace].Name)) + TEXT(" speed") + (S.Stage->Wet ? TEXT(" in the rain") : TEXT("")), Plus(P.Extra) }); }
			const float Rh = 42 * U, Ph = S.bFree ? 150 * U : 156 * U + Gh + (bPaid ? L.Num() * Rh + 158 * U : 66 * U), Y = FMath::Max(30 * U, (H - Ph - 100 * U) / 2); static const TCHAR* const Names[] = { TEXT("NO MEDAL"), TEXT("BRONZE"), TEXT("SILVER"), TEXT("GOLD") }; static const FLinearColor Metals[] = { FLinearColor(.30f, .33f, .38f), FLinearColor(.50f, .21f, .07f), FLinearColor(.62f, .66f, .70f), FLinearColor(1, .56f, .06f) };
			Plate(X, Y, Pw, Ph, 22 * U, FLinearColor(.014f, .019f, .028f, .90f)); Text(S.bFree ? TEXT("END OF THE ROAD") : TEXT("FINISH"), X + In - 3 * U, Y + 12 * U, 70, White, 0, Title); { FString T = S.bFree ? FString(UTF8_TO_TCHAR(S.Stage->Name.c_str())) + TEXT(",  ") + S.Long(S.Stage->FinishS - S.Stage->StartS) : FRallySim::Clock(V.LapTime) + FString::Printf(TEXT("    %.1f points"), P.Points); if (G->Event) if (const FString N = G->Event->FinishNote(); !N.IsEmpty()) T += TEXT("    ") + N; Text(T, X + In, Y + 92 * U, Snug(T, Pw - 2 * In, 30, Strong), Dim); }
			const FString Md = Names[FMath::Clamp(P.Medal, 0, 3)]; if (bPaid) { const float Mw = Wide(Md, 38, Title) + 56 * U; Plate(X + Pw - In - Mw, Y + 30 * U, Mw, 60 * U, 30 * U, Metals[FMath::Clamp(P.Medal, 0, 3)]); TextM(Md, X + Pw - In - Mw / 2 - 2 * U, Y + 60 * U, 38, P.Medal ? Ink : White, .5f, Title); }
			float Ly = Y + 146 * U;
			if (Gh > 0)      // every control as a bar: up is early, down is late
			{
				const int32 N = (int32)V.Passes.size(); const float Cw = (Pw - 2 * In) / N, Mid = Ly + 78 * U, Full = 38 * U; Text(TEXT("Each control in seconds: early is up, late is down"), X + In, Ly - 4 * U, 23, Dim, 0, Plain);
				for (int32 I = 0; I < N; I++) { const float Lt = (float)V.Passes[I].Late, Off = FMath::Abs(Lt), Cx = X + In + Cw * (I + .5f), Bw = FMath::Min(52 * U, Cw * .6f), Bh = FMath::Max(4 * U, FMath::Min(1.f, FMath::Sqrt(Off / 6)) * Full); const bool bSpot = V.Passes[I].Points <= 0; const FLinearColor C = bSpot || Off < 1 ? Green : Off < 3 ? Amber : Red; if (bSpot) Plate(Cx - 9 * U, Mid - 9 * U, 18 * U, 18 * U, 9 * U, Green); else Plate(Cx - Bw / 2, Lt > 0 ? Mid : Mid - Bh, Bw, Bh, 5 * U, C); Text(bSpot ? FString(TEXT("spot on")) : FString::Printf(TEXT("%.1f"), Off), Cx, Mid + 42 * U, Snug(TEXT("spot on"), Cw - 6 * U, 24, Strong), C, .5f); }
				Plate(X + In, Mid - 1 * U, Pw - 2 * In, 2 * U, 1 * U, FLinearColor(1, 1, 1, .22f)); Ly += Gh;
			}
			if (S.bFree) {} else if (!bPaid) Text(TEXT("No credits: the car drove itself for part of this stage."), X + In, Ly, 29, Soft, 0, Plain);
			else
			{
				for (const auto& Q : L) { Text(Q.Key, X + In, Ly, 29, Soft, 0, Plain); Text(Q.Value, X + Pw - In, Ly, 30, White, 1); Ly += Rh; }
				Plate(X + In, Ly + 4 * U, Pw - 2 * In, 3 * U, 1.5f * U, FLinearColor(1, 1, 1, .18f)); Icon(IcCoin, X + In, Ly + 20 * U, 44 * U, Amber); Text(FString::Printf(TEXT("%s credits"), *Plus(P.Total)), X + In + 58 * U, Ly + 14 * U, 46, Amber); Text(FString::FormatAsNumber(S.Cfg.Credits) + TEXT(" in all"), X + Pw - In, Ly + 26 * U, 30, White, 1);
				int32 Sh = 0, It = 0; FString Next = TEXT("Everything in the style shop is yours."); if (S.Cheapest(Sh, It)) { static const TCHAR* const Kinds[] = { TEXT("paint"), TEXT("wheels"), TEXT("headlights") }; const int32 Short = FRallySim::Price(Sh, It) - S.Cfg.Credits; const FString Nm = FString(FRallySim::ItemName(Sh, It)) + TEXT(" ") + Kinds[Sh]; Next = Short > 0 ? FString::Printf(TEXT("%s more for %s."), *FString::FormatAsNumber(Short), *Nm) : FString::Printf(TEXT("Enough for %s, in the garage's style shop."), *Nm); }
				Text(Next, X + In, Ly + 82 * U, 27, Dim, 0, Plain);
			}
			{ const TArray<FRallySim::FRow> R = S.Rows(); static const int32 Ics[] = { IcPlay, IcAgain, IcPin, IcHome }; const float Bw = 340 * U, Bg = 10 * U, Bx = W / 2 - (R.Num() * Bw + (R.Num() - 1) * Bg) / 2; for (int32 I = 0; I < R.Num(); I++) Item(I, R[I].Do == FRallySim::DoMenu ? IcHome : Ics[FMath::Min(I, 3)], R[I].Name, TEXT(""), Bx + I * (Bw + Bg), Y + Ph + 18 * U, Bw, 66 * U, false); }
		}
		if (S.Mode == ERallyMode::Pause && !S.bDone && (!G->Posing() || FParse::Param(FCommandLine::Get(), TEXT("RallyShowPause")))) { DrawRect(FLinearColor(0, 0, 0, .35f), 0, 0, W, H); Shade(FMath::Min(W, 1100 * U), .85f); Head(TEXT("PAUSED"), 90 * U, 230 * U); const TArray<FRallySim::FRow> R = S.Rows(); static const int32 Ics[] = { IcPlay, IcPin, IcAgain, IcWheel, IcHome, IcQuit, IcPlay }; for (int32 I = 0; I < R.Num(); I++) Item(I, Ics[FMath::Min(I, 6)], R[I].Name, TEXT(""), 90 * U, (372 + I * 78) * U, 520 * U, 68 * U, false); Keys(90 * U, TEXT("Select"), TEXT("Carry on")); }
	}
	if (S.Input && S.Input->SetupIndex() >= 0)
	{
		DrawRect(FLinearColor(0, 0, 0, .72f), 0, 0, W, H); const FString Ask = UTF8_TO_TCHAR(S.Input->SetupText().c_str()); const float Pw = FMath::Min(W - 120 * U, FMath::Max(Wide(Ask, 44, Strong) + 140 * U, 900 * U)), Ph = 330 * U, Px = W / 2 - Pw / 2, Py = H / 2 - Ph / 2; Plate(Px, Py, Pw, Ph, 24 * U, FLinearColor(.014f, .019f, .028f, .97f)); Rim(Px, Py, Pw, Ph, 24 * U, 2.4f * U, FLinearColor(1, .47f, .05f, .8f));
		Icon(IcWheel, W / 2 - 34 * U, Py + 28 * U, 68 * U, Amber); TextM(Ask, W / 2, Py + 148 * U, Snug(Ask, Pw - 80 * U, 44, Strong), White, .5f); Plate(W / 2 - 260 * U, Py + 206 * U, 520 * U, 16 * U, 8 * U, Tile); if (const float Lv = S.Input->SetupLevel(); Lv > .03f) Plate(W / 2 - 260 * U, Py + 206 * U, 520 * U * Lv, 16 * U, 8 * U, Amber); if (S.Input->SetupIsOne()) KeyTag(TEXT("Esc"), TEXT("Cancel"), 15, W / 2, Py + 254 * U, true); else { const float A = KeyTag(TEXT("Backspace"), TEXT("Skip"), 16, W / 2 - 160 * U, Py + 254 * U); KeyTag(TEXT("Esc"), TEXT("Cancel"), 15, W / 2 - 148 * U + A, Py + 254 * U); }
	}
	if (FPlatformTime::Seconds() - S.ToastAt < 3) { const float Tw = Wide(S.Toast, 32, Strong) + 60 * U; Slab(W / 2 - Tw / 2 - 6 * U, H - 246 * U, Tw, 52 * U, Dark); Slab(W / 2 - Tw / 2 - 6 * U, H - 246 * U, 7 * U, 52 * U, Amber); Text(S.Toast, W / 2, H - 240 * U, 32, White, .5f); }
	if (G->Curtain) G->Curtain->Over(*Canvas, *G);
}
// ---- game

ARallyGame::ARallyGame() { PrimaryActorTick.bCanEverTick = true; DefaultPawnClass = nullptr; PlayerControllerClass = ARallyPlayer::StaticClass(); HUDClass = ARallyHud::StaticClass(); }

void ARallyGame::Sky()
{
	UWorld* W = GetWorld(); Sun = W->SpawnActor<AActor>(); USceneComponent* Root = NewObject<USceneComponent>(Sun); Sun->SetRootComponent(Root); Root->RegisterComponent(); const bool bDesert = Country == rally::Land::Desert, bHigh = Country == rally::Land::Alpine;
	if (UMaterialParameterCollection* M = LoadObject<UMaterialParameterCollection>(nullptr, TEXT("/Game/Rally/Materials/MPC_Weather.MPC_Weather")))
	{
		auto Tell = [&](const TCHAR* N, float V) { UKismetMaterialLibrary::SetScalarParameterValue(this, M, N, V); };
		Tell(TEXT("Desert"), bDesert); Tell(TEXT("Alpine"), bHigh); Tell(TEXT("TreeLine"), bHigh ? (float)Sim->Stage->TreeLine * 100 : 1e7f);
	}
	if (ARallyNight::Sky(Sun, Hour, bRain, bWinter, Country)) return; // another sky, false by day
	if (bRain) { ARallyRain::Sky(Sun, bWinter, bDesert); return; }
	auto Add = [&]<class T>(T*) { T* C = NewObject<T>(Sun); if constexpr (std::is_base_of_v<USceneComponent, T>) { C->SetMobility(EComponentMobility::Movable); C->SetupAttachment(Root); } return C; };
	UDirectionalLightComponent* L = Add((UDirectionalLightComponent*)nullptr); L->SetIntensity(bWinter ? 52000 : bDesert ? 88000 : bHigh ? 80000 : 66000); L->bUseTemperature = true; L->Temperature = bWinter ? 6300 : bDesert ? 5500 : 6000; L->SetWorldRotation(FRotator(bWinter ? -26 : bDesert ? -31 : bHigh ? -38 : -34, bDesert ? -112 : -128, 0)); L->bAtmosphereSunLight = true; L->bCastCloudShadows = true; L->CloudShadowStrength = .55f; L->LightSourceAngle = .55f;
	L->DynamicShadowDistanceMovableLight = 60000; L->bEnableLightShaftBloom = false; L->RegisterComponent();
	USkyAtmosphereComponent* A = Add((USkyAtmosphereComponent*)nullptr); if (bHigh) { A->TransformMode = ESkyAtmosphereTransformMode::PlanetTopAtComponentTransform; A->SetWorldLocation(FVector(0, 0, -90000)); } A->RegisterComponent();      // the valley lies far below the start: without this it would be under the horizon of the sky
	USkyLightComponent* K = Add((USkyLightComponent*)nullptr); K->bRealTimeCapture = true; K->SetIntensity(bWinter ? 1.3f : 1.35f); K->RegisterComponent();
	UExponentialHeightFogComponent* F = Add((UExponentialHeightFogComponent*)nullptr); F->SetFogDensity(bWinter ? .022f : bDesert ? .0075f : bHigh ? .007f : .016f); if (bHigh) { F->SetFogHeightFalloff(.022f); F->SetWorldLocation(FVector(0, 0, -30000)); } if (!bHigh) F->SetFogHeightFalloff(.12f); F->SetVolumetricFog(true); F->SetVolumetricFogScatteringDistribution(.55f); F->SetVolumetricFogExtinctionScale(1); F->SetVolumetricFogDistance(9000); F->RegisterComponent();
	if (UMaterialInterface* Cloud = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/EngineSky/VolumetricClouds/m_SimpleVolumetricCloud_Inst.m_SimpleVolumetricCloud_Inst"))) { UVolumetricCloudComponent* C = Add((UVolumetricCloudComponent*)nullptr); C->SetMaterial(Cloud); C->RegisterComponent(); }
	UPostProcessComponent* P = Add((UPostProcessComponent*)nullptr); P->bUnbound = true; FPostProcessSettings& Q = P->Settings;
	Q.bOverride_AutoExposureMinBrightness = Q.bOverride_AutoExposureMaxBrightness = true; Q.AutoExposureMinBrightness = bWinter ? 11.2f : 10.8f; Q.AutoExposureMaxBrightness = 15.5f; Q.bOverride_AutoExposureBias = true; Q.AutoExposureBias = bWinter ? .75f : bDesert ? .40f : bHigh ? -.55f : -.45f;
	Q.bOverride_MotionBlurAmount = Q.bOverride_MotionBlurMax = true; Q.MotionBlurAmount = .35f; Q.MotionBlurMax = 3; Q.bOverride_BloomIntensity = true; Q.BloomIntensity = .5f; Q.bOverride_VignetteIntensity = true; Q.VignetteIntensity = .3f;
	// Graded like an overcast northern day on film: cool, a little drained, with open shadows.
	Q.bOverride_WhiteTemp = true; Q.WhiteTemp = bWinter ? 5350 : bDesert ? 6250 : bHigh ? 6000 : 5750; Q.bOverride_ColorSaturation = true; const double Full = bDesert ? 1.0 : bHigh ? .98 : .93; Q.ColorSaturation = FVector4(Full, Full, Full, 1); Q.bOverride_FilmSlope = Q.bOverride_FilmToe = true; Q.FilmSlope = .87f; Q.FilmToe = .53f; P->RegisterComponent();
}

void ARallyGame::BeginPlay()
{
	Super::BeginPlay(); int32 TestPort = 0, Map = 0, Seed = 0, Cam = 0; const TCHAR* Cmd = FCommandLine::Get();
	if (!FParse::Value(Cmd, TEXT("RallyTest="), TestPort) && GIsEditor) TestPort = 49556;     // never disturb SimHub or the wheel from inside the editor
	FParse::Value(Cmd, TEXT("RallyMap="), Map); FParse::Value(Cmd, TEXT("RallySeed="), Seed); FParse::Value(Cmd, TEXT("RallyCam="), Cam);
	void* Window = nullptr; if (GEngine->GameViewport && GEngine->GameViewport->GetWindow() && GEngine->GameViewport->GetWindow()->GetNativeWindow()) Window = GEngine->GameViewport->GetWindow()->GetNativeWindow()->GetOSWindowHandle();
	Sim = MakeShared<FRallySim>(); Sim->Start(Window, TestPort); int32 Kind; if (TestPort > 0 && FParse::Value(Cmd, TEXT("RallyCar="), Kind)) Sim->Cfg.Car = FMath::Clamp(Kind, 0, 4);
	if (TestPort > 0) { int32 Q; FParse::Value(Cmd, TEXT("RallyRow="), Sim->Row); if (FParse::Value(Cmd, TEXT("RallyStyle="), Q)) Sim->Cfg.Style = FMath::Clamp(Q, 0, 2); if (FParse::Value(Cmd, TEXT("RallyLivery="), Q)) Sim->Cfg.Livery = FMath::Clamp(Q, 0, FRallySim::Paints - 1); if (FParse::Value(Cmd, TEXT("RallyRims="), Q)) Sim->Cfg.Wheels = FMath::Clamp(Q, 0, FRallySim::RimCount - 1); if (FParse::Value(Cmd, TEXT("RallyLamps="), Q)) Sim->Cfg.Lamps = FMath::Clamp(Q, 0, FRallySim::LampCount - 1); if (FString F; FParse::Value(Cmd, TEXT("RallyKeep="), F)) Sim->KeepIn(F); if (FParse::Value(Cmd, TEXT("RallyCredits="), Q)) Sim->Cfg.Credits = Q; Sim->bPayAll = FParse::Param(Cmd, TEXT("RallyPay")); if (FParse::Value(Cmd, TEXT("RallyMiles="), Q)) Sim->Cfg.Miles = Q > 0;
		Sim->bGarage = FParse::Param(Cmd, TEXT("RallyGarage")) || FParse::Param(Cmd, TEXT("RallyShop")); if (FParse::Param(Cmd, TEXT("RallyShop"))) Sim->OpenShop(true); if (FParse::Param(Cmd, TEXT("RallyTune"))) { Sim->bGarage = true; Sim->OpenTune(true); } if (FParse::Value(Cmd, TEXT("RallyTab="), Q)) { Sim->OpenControls(true); Sim->Tab = FMath::Clamp(Q, 0, FRallySim::Tabs - 1); Sim->Row = 2; } FParse::Value(Cmd, TEXT("RallySteer="), Sim->TestSteer); if (FParse::Value(Cmd, TEXT("RallyRain="), Q)) Sim->Cfg.Weather = FMath::Clamp(Q, 0, 1); }
	Event = MakeShared<FRallyEvent>(*Sim, TestPort > 0); Sim->Event = Event.Get();
	if (int32 Q; TestPort > 0 && FParse::Value(Cmd, TEXT("RallyHour="), Q)) Sim->Cfg.Hour = FMath::Clamp(Q, 0, 2); Hour = FMath::Clamp((int32)Sim->Cfg.Hour, 0, 2); // test flag, and the hour for the first sky
	Sim->Camera = Cam; Sim->Load(FMath::Clamp(Map, 0, rally::Stage::Maps - 1), Seed); if (float Hard; TestPort > 0 && FParse::Value(Cmd, TEXT("RallyCrash="), Hard)) Sim->Smash(Hard);
	World = GetWorld()->SpawnActor<ARallyWorld>(); Car = GetWorld()->SpawnActor<ARallyCar>(); Dust = GetWorld()->SpawnActor<ARallyDust>(); Break = GetWorld()->SpawnActor<ARallyBreak>(); Gate = GetWorld()->SpawnActor<ARallyGate>(); Rain = GetWorld()->SpawnActor<ARallyRain>(); Crowd = GetWorld()->SpawnActor<ARallyCrowd>(); Roadside = GetWorld()->SpawnActor<ARallyRoadside>(); Car->Sound->Sim = Sim; Car->Sound->Start(); if (TestPort > 0) FParse::Value(Cmd, TEXT("RallyDirtWet="), Car->Wet);
	Night = GetWorld()->SpawnActor<ARallyNight>();
	if (APlayerController* P = GetWorld()->GetFirstPlayerController()) { P->Possess(Car); P->SetViewTarget(Car); P->bEnableClickEvents = true; }
	FString At; if (FParse::Value(Cmd, TEXT("RallyShots="), At, false)) { TArray<FString> L; At.ParseIntoArray(L, TEXT(",")); for (const FString& Q : L) ShotAt.Add(FCString::Atod(*Q)); ShotNo = 0; FParse::Value(Cmd, TEXT("RallyShotName="), ShotName); if (FParse::Value(Cmd, TEXT("RallyShotCars="), At, false)) At.ParseIntoArray(ShotCar, TEXT(",")); }
	Vr = NewObject<URallyVr>(this); Vr->Open(*this); if (Vr->On()) { Car->Vr = Vr; Car->Eye->AttachToComponent(Car->Seat, FAttachmentTransformRules::SnapToTargetNotIncludingScale); Car->Eye->SetUsingAbsoluteLocation(false); Car->Eye->SetUsingAbsoluteRotation(false); Car->Eye->bLockToHmd = true; }
	if (int32 Q; TestPort > 0 && FParse::Value(Cmd, TEXT("RallyVrLook="), Q)) Sim->Cfg.VrQuality = Q;
	Film = FRallyFilm::Make(*this); Cinema = NewObject<URallyCinema>(this); Cinema->FirstStart(*this, TestPort > 0);
	GAreScreenMessagesEnabled = false;      // the engine's own notes to developers, in red over the road
	Curtain = NewObject<URallyCurtain>(this); Curtain->Open(*this, Film || ShotNo >= 0);
	if (FParse::Param(Cmd, TEXT("RallyAuto"))) { Sim->Key(EKeys::K); Sim->Mode = ERallyMode::Run; }
}

void ARallyGame::EndPlay(const EEndPlayReason::Type Reason) { if (Cinema) Cinema->Stop(); if (Vr) Vr->Close(); Film.Reset(); if (Car && Car->Sound) Car->Sound->Stop(); Event.Reset(); /* event: before the settings are saved */ if (Sim) Sim->Stop(); Super::EndPlay(Reason); }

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
	const float Want = Sim->Mode == ERallyMode::Menu && Sim->Cfg.Music && !Cinema->Playing() ? FMath::Clamp((bQuiet ? .8f : (float)Sim->Cfg.Volume) * (float)Sim->Cfg.MusicVolume * 2, 0.f, 1.f) : 0;    // twice, as the radio does
	ThemeLevel = FMath::FInterpConstantTo(ThemeLevel, Want, FMath::Min(Dt, .1f), Want > ThemeLevel ? .5f : .7f);
	if (ThemeLevel > .001f) { if (!Theme->IsPlaying()) { Theme->Play(); UE_LOG(LogRallyGame, Display, TEXT("Theme starts")); } Theme->SetVolumeMultiplier(ThemeLevel); }
	else if (Theme->IsPlaying()) { Theme->Stop(); UE_LOG(LogRallyGame, Display, TEXT("Theme stops")); }
}

void ARallyGame::Tick(float Dt)
{
	Super::Tick(Dt); if (!Sim || !Car) return;
	if (const bool R = Sim->Cfg.Weather == 1; R != bRain) { bRain = R; if (Sun) { Sun->Destroy(); Sky(); } }
	if (const int32 H = FMath::Clamp((int32)Sim->Cfg.Hour, 0, 2); H != Hour) { Hour = H; if (Sun) { Sun->Destroy(); Sky(); } } // the same for the time of day
	// A new stage takes about a second to build, and nothing can be drawn meanwhile: so the loading screen goes up first.
	if (Sim->Layout != Layout && !Curtain->Ready(*this)) { Curtain->Step(*this); Cinema->Step(*this, Dt); return; } const bool bNew = Sim->Layout != Layout;
	if (Sim->Layout != Layout) { Layout = Sim->Layout; const bool W = Sim->Stage->Road == rally::Surf::Snow && !Sim->Stage->Mixed(); const rally::Land At = Sim->Stage->Country; if (!Sun || W != bWinter || At != Country || At == rally::Land::Alpine) { if (Sun) Sun->Destroy(); bWinter = W; Country = At; Sky(); } Dust->bDesert = At == rally::Land::Desert; Crowd->bRaining = bRain && !bWinter; Crowd->Show(Sim->Stage, *World); Roadside->Clear(*Sim->Stage, *World); World->Show(Sim->Stage); Gate->Show(Sim->Stage, *World); Roadside->Show(Sim->Stage, *World); Roadside->Stand(*World); Sim->Plant(World->Props); Break->Fresh(); Gate->SetWet(bRain && !bWinter); }
	if (GEngine->GameViewport && GEngine->GameViewport->Viewport) { static bool Was = true; const bool Now = GEngine->GameViewport->Viewport->HasFocus(); if (Now != Was) { Was = Now; Sim->SetFocused(Now); } }
	if (bNew) Curtain->Built(); Curtain->Step(*this);
	Cinema->Step(*this, Dt); if (!Cinema->Playing()) Sim->Poll(); if (Sim->bQuit) { Sim->bQuit = false; FPlatformMisc::RequestExit(false); }
	if (Event && !Cinema->Playing()) Event->Tick(Dt);
	if (APlayerController* P = GetWorld()->GetFirstPlayerController()) { const bool bMouse = (Sim->Mode != ERallyMode::Run || (View.Leg == ERallyLeg::Roll && !Sim->bHold)) && !Posing();      // also where the road asks for a key that can be clicked
	 if (P->bShowMouseCursor != bMouse) { P->bShowMouseCursor = bMouse; if (bMouse) P->SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false)); else P->SetInputMode(FInputModeGameOnly()); } }
	// For checking the menus from the command line: presses these keys one after the other and writes down what they did. Up+Up+Enter are pressed at once, Shot takes a picture (named by -RallyCurtainShots=).
	static TArray<FString> Keys; static float KeyWait = -4; static bool bRead = false; if (!bRead) { bRead = true; FString K; int32 P; if (FParse::Value(FCommandLine::Get(), TEXT("RallyTest="), P) && FParse::Value(FCommandLine::Get(), TEXT("RallyKeys="), K, false)) K.ParseIntoArray(Keys, TEXT(",")); }
	static float Pace = 0, Card = 0; Pace += (Dt - Pace) * .02f; Card += (FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles(0)) - Card) * .02f;
	if (Keys.Num() && (KeyWait += Dt) > .7f)
	{
		KeyWait = 0; const FString K = Keys[0]; Keys.RemoveAt(0); if (K == TEXT("Quit")) { FPlatformMisc::RequestExit(false); return; } if (K == TEXT("Shot")) { Curtain->Snap(); Vr->Tell(Car->Seat); UE_LOG(LogRallyGame, Display, TEXT("At %.1f m, %.1f m aside, mode %d, says <%s>, %.1f ms a frame: game %.1f, drawing %.1f, commands %.1f, graphics card %.1f"), Sim->Where(), Sim->Aside(), (int32)Sim->Mode.load(), *Sim->Toast, Pace * 1000, FPlatformTime::ToMilliseconds(GGameThreadTime), FPlatformTime::ToMilliseconds(GRenderThreadTime), FPlatformTime::ToMilliseconds(GRHIThreadTime), Card); return; } if (K == TEXT("Wait")) return; if (FString A, B; K.Split(TEXT("="), &A, &B)) { if (IConsoleVariable* C = IConsoleManager::Get().FindConsoleVariable(*A)) C->Set(*B, ECVF_SetByConsole); UE_LOG(LogRallyGame, Display, TEXT("Key %s"), *K); return; } if (K == TEXT("End")) { Sim->Jump(Sim->Stage->FinishS - 90); return; } if (FString A, B, C; K.Split(TEXT("~"), &A, &B) && A == TEXT("Ram") && B.Split(TEXT("x"), &A, &C)) { Sim->Aim(FCString::Atof(*A), FCString::Atof(*C)); return; } if (FString A, B; K.Split(TEXT("~"), &A, &B) && A == TEXT("Go")) { Sim->Jump(FCString::Atof(*B)); return; } if (K == TEXT("Stray")) { Sim->Stray(); return; }
		if (FString A, B; K.Split(TEXT("@"), &A, &B)) { FString Px, Py; B.Split(TEXT("x"), &Px, &Py); if (APlayerController* P = GetWorld()->GetFirstPlayerController(); P && P->MyHUD) { const bool bOn = P->MyHUD->UpdateAndDispatchHitBoxClickEvents(FVector2D(FCString::Atof(*Px), FCString::Atof(*Py)), IE_Pressed); const TArray<FRallySim::FRow> List = Sim->Rows(); UE_LOG(LogRallyGame, Display, TEXT("Click %s: %s; row %d %s, garage %d, stages %d, controls %d, mode %d"), *B, bOn ? TEXT("hit") : TEXT("nothing there"), Sim->Row, List.IsValidIndex(Sim->Row) ? *List[Sim->Row].Name : TEXT(""), Sim->bGarage, Sim->bStages, Sim->bControls, (int32)Sim->Mode.load()); } return; }
		// (Tap@800x1000 is a click there)
		 TArray<FString> Both; K.ParseIntoArray(Both, TEXT("+")); for (const FString& One : Both) Sim->Key(FKey(*One)); const TArray<FRallySim::FRow> R = Sim->Rows();
		UE_LOG(LogRallyGame, Display, TEXT("Key %s: mode %d, garage %d, controls %d.%d.%d, row %s = %s, note <%s>, car %d%d%d drive %d auto %d, meshes %d"), *K, (int32)Sim->Mode.load(), Sim->bGarage, Sim->bControls, Sim->Tab, Sim->Listen, R.IsValidIndex(Sim->Row) ? *R[Sim->Row].Name : TEXT("?"), R.IsValidIndex(Sim->Row) ? *R[Sim->Row].Value : TEXT("?"), *Sim->Note, (int32)Sim->Cfg.Car, (int32)Sim->Cfg.Style, (int32)Sim->Cfg.Livery, (int32)Sim->Cfg.Drive, (int32)Sim->Cfg.AutoGearbox, Car->Shell[0]->GetStaticMesh() != nullptr);
	}
	// The engine keeps tree shadows it drew while the fine detail was still loading, as big squares. So draw them all afresh for a while after a stage appears
	// or the car is moved, and after that in one frame of twelve: every frame would cost 1 ms.
	{
		static IConsoleVariable* Fresh = IConsoleManager::Get().FindConsoleVariable(TEXT("r.Shadow.Virtual.Cache.ForceInvalidateDirectional")); static FVector Last = FVector::ZeroVector; static float Settle = 0;
		const FVector Now = Car->Eye->GetComponentLocation(); if (FVector::Dist(Now, Last) > 2000) Settle = 6; Last = Now; Settle -= FMath::Min(Dt, .1f);
		if (const int32 On = Settle > 0 || GFrameCounter % 12 == 0 ? 1 : 0; Fresh && Fresh->GetInt() != On) Fresh->Set(On, ECVF_SetByCode);
	}
	PlayTheme(Dt); Shots(Dt); if (Film) Film->Step(Dt); View = Sim->View(); if (Film) Film->Trim(View); Vr->Step(*this, Dt); Car->Follow(View, *Sim, *World, Dt); if (Film) Film->Aim(View, Dt); Dust->Blow(View, Car->WheelX(), Car->Eye->GetComponentLocation(), Dt, Sim->Mode == ERallyMode::Pause, Wet); Break->Step(*Sim, View, *World, *Dust, Dt); if (const float W = bRain && !bWinter ? 1 : 0; W != Wet) { Wet = Car->Wet = W; Gate->SetWet(W); } Rain->Fall(bRain, Wet, *Sim, View, *Car, *World, Dt);
	Night->Shine(Hour, *Sim, View, *Car, *Gate, *World, Dt); Roadside->Shine(Hour, View.Pos); // after car, camera and rain
	Crowd->Watch(View, Dt); Gate->Room(Sim->bGarage, View.Pos); Gate->Count(View.Leg == ERallyLeg::Count ? View.Count : 0, Sim->bFree ? 0 : View.Gone, Sim->Cfg.Hour == 0 ? (Sim->Cfg.Weather ? .25f : 1.f) : Sim->Cfg.Hour == 1 ? .25f : .14f);
}
