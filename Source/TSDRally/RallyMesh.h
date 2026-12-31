// Meshes made while the game runs, and the change of axes between the simulation and Unreal.
#pragma once
#include "CoreMinimal.h"
#include "StaticMeshResources.h"
#include "Rally/Public/Num.h"

class UStaticMesh;
class UMaterialInterface;

/// The simulation has X right, Y up, forward -Z, in metres. Unreal has X forward, Y right, Z up, in centimetres.
inline FVector ToUE(double X, double Y, double Z) { return FVector(-Z * 100, X * 100, Y * 100); }
inline FVector ToUE(const rally::Vec3& V) { return ToUE(V.X, V.Y, V.Z); }
inline FVector3f DirUE(const FVector3f& V) { return FVector3f(-V.Z, V.X, V.Y); }

struct FMeshData
{
	TArray<FStaticMeshBuildVertex> V;
	TArray<uint32> I;
	float Screen = 1;                                // this level is used up to this share of the screen
};

/// Lods from fine to coarse. Game thread only; the data itself can be made on any thread.
UStaticMesh* MakeRallyMesh(UObject* Outer, const TArray<FMeshData>& Lods, UMaterialInterface* Material);
