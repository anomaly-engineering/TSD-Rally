// Spectators beside the stage: where they stand, what they wear, the tape in front of them, and how they get out of the way.
#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Rally/Public/Stage.h"
#include <memory>
#include "RallyCrowd.generated.h"

class ARallyWorld;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UStaticMesh;
struct FRallyView;

UCLASS()
class ARallyCrowd : public AActor
{
	GENERATED_BODY()
public:
	ARallyCrowd();
	/// Places everybody for a stage; the same stage always gets the same people. Call before ARallyWorld::Show: it tells the forest which places to keep free of bushes.
	void Show(std::shared_ptr<const rally::Stage> Stage, ARallyWorld& World);
	/// Once a frame.
	void Watch(const FRallyView& V, float Dt);
	/// Set this when it rains: umbrellas go up and clothes get wet.
	bool bRaining = false;

private:
	struct FOne { double X, Z, Y; float Yaw, Size, Rnd; int32 Type; bool bMirror = false; FLinearColor Wear[4]; float Back = 0; int32 Index = -1; };
	struct FBunch { double X, Z; float Reach; TArray<FOne> People; bool bMoved = false; };
	std::shared_ptr<const rally::Stage> St;
	TArray<FBunch> Bunches;
	UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> Kinds;      // one for each entry of the list of types, null if its mesh is missing
	UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> Looks;
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> Tapes;
	UPROPERTY() TArray<TObjectPtr<UStaticMesh>> Held;
	UPROPERTY() TObjectPtr<AActor> Lens;                                       // only for the picture tool
	bool bShownWet = false, bWinter = false; float LookFrom = 0, LookWide = 60, TryCar = 0; bool bMeasure = false; int32 Frames = 0; TArray<float> Took[2];

	double Away(double X, double Z, int& N, double& S, double& D) const;
	double Drawn(double X, double Z) const;
	bool Fits(double X, double Z, int32 Type, const FBunch& B) const;
	bool Outside(int N, double D) const;
	void Gather(double S, int32 Side, int32 Count, double Long, double Near, double Deep, FRandomStream& R);
	void Tape(const FBunch& B, int32 Side, double S0, double S1, ARallyWorld& World);
	FTransform Place(const FOne& P) const;
};
