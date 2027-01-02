// The Unreal side of the game: mode, player, car with its cameras, sound, and what is drawn over the picture.
#pragma once
#include "CoreMinimal.h"
#include "Components/SynthComponent.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "RallyDirt.h"
#include "RallySim.h"
#include "RallyGame.generated.h"

class ARallyCrowd;
class ARallyDust;
class ARallyBreak;
class FRallyFilm;
class URallyCinema;
class ARallyGate;
class ARallyNight;
class ARallyRain;
class ARallyWorld;
class UCameraComponent;
class UDirectionalLightComponent;
class UMaterialInstanceDynamic;
class UStaticMeshComponent;

UCLASS()
class URallySound : public USynthComponent
{
	GENERATED_BODY()
public:
	TSharedPtr<FRallySim> Sim;
protected:
	virtual bool Init(int32& SampleRate) override;
	virtual int32 OnGenerateAudio(float* Out, int32 Samples) override;
private:
	std::shared_ptr<rally::Audio> Voice;
};

UCLASS()
class ARallyCar : public APawn
{
	GENERATED_BODY()
public:
	ARallyCar();
	void Follow(const FRallyView& V, const FRallySim& Sim, const ARallyWorld& World, float Dt);
	/// Loads the meshes of one of the cars.
	void Dress(int32 Kind, int32 Style);
	void Wear(int32 Livery, int32 Rims, int32 Lamps);

	UPROPERTY() TObjectPtr<USceneComponent> Body;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Shell;      // everything fixed to the body
	UPROPERTY() TObjectPtr<UStaticMeshComponent> SteeringWheel;
	FTransform HubWas[4]; float SpinWas[4] = {}; uint64 HubAt = 0;      // where the wheels were a frame ago, for the blur
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Wheels;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Calipers;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Shocks;     // between frame and arms, only on the buggy
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Arms;       // suspension arms, only seen on the buggy
	UPROPERTY() TObjectPtr<UCameraComponent> Eye;
	UPROPERTY() TObjectPtr<USceneComponent> Seat;    // carries the camera when a headset moves it
	class URallyVr* Vr = nullptr;                    // the headset, if one is in use
	UPROPERTY() TObjectPtr<URallySound> Sound;
	int32 Kind = -1, Style = -1, Livery = -1, RimsOn = -1, LampsOn = -1;
	float WheelX() const;
	float Wet = 0;                                   // what the dirt on the car is like: 0 dry dust, 1 wet mud
	float Pose = 0;                                  // close-up angle in degrees for the picture tool, 0 for none
private:
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Outside;    // hidden from the driver's seat
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Look;           // paint, lamps and dirt of the whole car
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Panes;          // the same for windows
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Covers;         // and lamp glass
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Shed;       // bumpers lying about after they fell off
	struct FFall { FVector Vel = FVector::ZeroVector, Spin = FVector::ZeroVector; bool bOff = false, bLies = false; };
	FFall Falls[2];
	int32 HarmSeen = -1;
	void Wreck(const FRallyView& V, const ARallyWorld& World, float Dt);
	FRallyDirt Soil; FVector Chase = FVector::ZeroVector; float Shake = 0, Orbit = 0; int32 WasCamera = -1;
};

UCLASS()
class ARallyPlayer : public APlayerController
{
	GENERATED_BODY()
public:
	virtual bool InputKey(const FInputKeyEventArgs& Args) override;
	virtual void PlayerTick(float Dt) override;
	virtual void UpdateForceFeedback(class IInputInterface* To, const int32 Id) override;      // shakes the game controller
private:
	float Squat[4] = {}, Big = 0, Fine = 0; double ShookAt = 0;
};

UCLASS()
class ARallyHud : public AHUD
{
	GENERATED_BODY()
public:
	virtual void DrawHUD() override;
	void DrawRect(FLinearColor C, float X, float Y, float W, float H);      // as AHUD's, but also right on the headset's board
private:
	void Paint(); bool bBoard = false;
public:
	virtual void NotifyHitBoxClick(FName Box) override;
};

UCLASS()
class ARallyGame : public AGameModeBase
{
	GENERATED_BODY()
public:
	ARallyGame();
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void Tick(float Dt) override;

	TSharedPtr<FRallySim> Sim; FRallyView View;
	TSharedPtr<class FRallyEvent> Event;                            // the rally weekend and the results
	UPROPERTY() TObjectPtr<class UAudioComponent> Theme;             // the start menu's music
	float ThemeLevel = 0;
	void PlayTheme(float Dt);
	UPROPERTY() TObjectPtr<ARallyWorld> World;
	UPROPERTY() TObjectPtr<ARallyCar> Car;
	UPROPERTY() TObjectPtr<ARallyDust> Dust;
	UPROPERTY() TObjectPtr<ARallyBreak> Break;
	UPROPERTY() TObjectPtr<ARallyGate> Gate;
	UPROPERTY() TObjectPtr<class ARallyRoadside> Roadside;
	UPROPERTY() TObjectPtr<ARallyNight> Night; int32 Hour = 0; // lamps and posts; Hour: 0 day, 1 dusk, 2 night
	UPROPERTY() TObjectPtr<ARallyRain> Rain;
	float Wet = 0;                                   // how wet the ground is: 0 dry, 1 in the rain. Materials get it as Wet in MPC_Weather
	UPROPERTY() TObjectPtr<ARallyCrowd> Crowd;
	UPROPERTY() TObjectPtr<URallyCinema> Cinema;                    // plays the intro film
	UPROPERTY() TObjectPtr<class URallyVr> Vr;                      // the VR headset
	UPROPERTY() TObjectPtr<class URallyCurtain> Curtain;            // the loading screens
	TSharedPtr<FRallyFilm> Film;                                    // makes it; empty in a normal game
private:
	void Sky();
public:
	bool Posing() const { return ShotNo >= 0; }
private:
	void Shots(float Dt);
	int32 Layout = -1; TArray<double> ShotAt; TArray<FString> ShotCar; int32 ShotNo = -1; float ShotWait = 0; FString ShotName; bool bWinter = false, bRain = false; rally::Land Country = rally::Land::Forest;
	UPROPERTY() TObjectPtr<AActor> Sun;
	UPROPERTY() TObjectPtr<AActor> Air;
};
