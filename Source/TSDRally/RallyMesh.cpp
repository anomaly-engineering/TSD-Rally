#include "RallyMesh.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "PhysicsEngine/BodySetup.h"

UStaticMesh* MakeRallyMesh(UObject* Outer, const TArray<FMeshData>& Lods, UMaterialInterface* Material)
{
	UStaticMesh* M = NewObject<UStaticMesh>(Outer, NAME_None, RF_Transient);
	M->NeverStream = true; M->bSupportRayTracing = true; M->bAllowCPUAccess = false;
	FStaticMaterial Main(Material, TEXT("Main")); Main.UVChannelData = FMeshUVChannelInfo(1.f); M->GetStaticMaterials().Add(Main);
	M->SetRenderData(MakeUnique<FStaticMeshRenderData>());
	FStaticMeshRenderData* R = M->GetRenderData();
	R->AllocateLODResources(Lods.Num());

	FBox Box(ForceInit);
	for (int32 L = 0; L < Lods.Num(); L++)
	{
		const FMeshData& D = Lods[L];
		FStaticMeshLODResources& Res = R->LODResources[L];
		Res.VertexBuffers.StaticMeshVertexBuffer.SetUseFullPrecisionUVs(true);
		Res.VertexBuffers.PositionVertexBuffer.Init(D.V, false);
		FStaticMeshVertexBufferFlags Flags; Flags.bNeedsCPUAccess = false; Flags.bUseBackwardsCompatibleF16TruncUVs = false;
		Res.VertexBuffers.StaticMeshVertexBuffer.Init(D.V, 2, Flags);
		Res.VertexBuffers.ColorVertexBuffer.Init(D.V, false);
		Res.bHasColorVertexData = true;

		FStaticMeshSection& S = Res.Sections.AddDefaulted_GetRef();
		S.FirstIndex = 0; S.NumTriangles = D.I.Num() / 3; S.MinVertexIndex = 0; S.MaxVertexIndex = D.V.Num() - 1; S.MaterialIndex = 0; S.bEnableCollision = false; S.bCastShadow = true;
		const EIndexBufferStride::Type Stride = D.V.Num() > 65535 ? EIndexBufferStride::Force32Bit : EIndexBufferStride::Force16Bit;
		Res.IndexBuffer.SetIndices(D.I, Stride);
		Res.DepthOnlyIndexBuffer.SetIndices(D.I, Stride);
		Res.bHasDepthOnlyIndices = true;
		Res.DepthOnlyNumTriangles = S.NumTriangles;
		R->ScreenSize[L].Default = D.Screen;
		if (L == 0) for (const FStaticMeshBuildVertex& V : D.V) Box += FVector(V.Position);
	}
	R->Bounds = FBoxSphereBounds(Box);
	if (IsRayTracingAllowed()) R->InitializeRayTracingRepresentationFromRenderingLODs();
	M->InitResources();
	M->CalculateExtendedBounds();
	return M;
}
