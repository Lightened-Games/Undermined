// Undermined - procedural geometry (bevelled boxes, tapered blocks, cylinders, lathes, cards) for code-built art.
// Every piece gets planar UVs in metres so the textured surface master tiles at a constant texel density.

#pragma once

#include "CoreMinimal.h"
#include "ProceduralMeshComponent.h"

struct UNDERMINED_API FUMDMeshData
{
	TArray<FVector> Verts;
	TArray<int32> Tris;
	TArray<FVector> Normals;
	TArray<FVector2D> UVs;
	TArray<FProcMeshTangent> Tangents;

	int32 Num() const { return Verts.Num(); }
	bool IsEmpty() const { return Tris.Num() == 0; }
	void Append(const FUMDMeshData& Other);
};

/** One mesh bucket per project material, committed as one section each (fixed array: no reference invalidation). */
struct UNDERMINED_API FUMDMeshSet
{
	TArray<FUMDMeshData> Buckets;
	FUMDMeshSet() { Buckets.SetNum(64); }
	FUMDMeshData& Get(uint8 MaterialIndex) { return Buckets[MaterialIndex]; }
	/** Commits every non-empty bucket. MaterialFor maps a bucket index to its material; CollisionFor decides collision. */
	void CommitAll(UProceduralMeshComponent* Mesh, TFunctionRef<UMaterialInterface*(uint8)> MaterialFor, TFunctionRef<bool(uint8)> CollisionFor) const;
};

namespace UMDMesh
{
	/** UV scale: UV units per metre (1 = texture repeats every metre before the material's own tiling). */
	UNDERMINED_API void AddTri(FUMDMeshData& D, const FVector& A, const FVector& B, const FVector& C, const FVector& Normal, float UVPerM = 1.0f);
	UNDERMINED_API void AddQuad(FUMDMeshData& D, const FVector& A, const FVector& B, const FVector& C, const FVector& E, const FVector& Normal, float UVPerM = 1.0f);

	/** Chamfered box: Half extents in local space, Bevel in world units. */
	UNDERMINED_API void AddBox(FUMDMeshData& D, const FTransform& Xf, const FVector& Half, float Bevel = 0.0f, float UVPerM = 1.0f);

	/** Six-sided block from 8 corners: bottom (-x-y, +x-y, +x+y, -x+y) then top in the same order (local space). */
	UNDERMINED_API void AddBlock(FUMDMeshData& D, const FTransform& Xf, const FVector Corners[8], float UVPerM = 1.0f);

	/** Box whose top is scaled by TopScale (x, y) and shifted by TopOffset: turrets, roofs (TopScale.Y = 0 makes a gable prism). */
	UNDERMINED_API void AddTapered(FUMDMeshData& D, const FTransform& Xf, const FVector& Half, const FVector2D& TopScale, const FVector2D& TopOffset = FVector2D::ZeroVector, float UVPerM = 1.0f);

	/** Cylinder along local Z, centred. Smooth sides. */
	UNDERMINED_API void AddCylinder(FUMDMeshData& D, const FTransform& Xf, float Radius, float HalfHeight, int32 Segments, bool bCaps = true, float TopRadius = -1.0f, float UVPerM = 1.0f);

	/** Surface of revolution around local Z from (radius, z) profile points, bottom to top. */
	UNDERMINED_API void AddLathe(FUMDMeshData& D, const FTransform& Xf, const TArray<FVector2D>& Profile, int32 Segments, float UVPerM = 1.0f);

	/** Upright card (quad) with explicit UV rectangle, for foliage. Width/height in world units, base at Centre. */
	UNDERMINED_API void AddCard(FUMDMeshData& D, const FVector& Base, float Width, float Height, float YawDeg, const FVector2D& UVMin, const FVector2D& UVMax);

	/** Writes the data into a mesh section. */
	UNDERMINED_API void Commit(UProceduralMeshComponent* Mesh, int32 Section, const FUMDMeshData& D, UMaterialInterface* Material, bool bCollision);

	/** Minimal glTF 2.0 writer (embedded buffer) for asset-library exports. Meshes are named; positions go UE -> glTF axes. */
	UNDERMINED_API bool ExportGLTF(const FString& FilePath, const TArray<TPair<FString, const FUMDMeshData*>>& Meshes);
}
