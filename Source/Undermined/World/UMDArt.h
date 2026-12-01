// Undermined - project material / mesh paths (built by Tools/Editor/build_content.py). Soft paths, loaded at runtime.

#pragma once

#include "CoreMinimal.h"

class UMaterialInterface;
class UStaticMesh;

enum class EUMDMat : uint8
{
	Stone, StoneDark, Blocks, BlocksPale, Flagstone, Mud, Dirt, Wood, Planks, Iron, Clay, Cloth, ClothDark, Roof,
	Water, Ring, Danger, Smoke, Dust, DirtBurst, Fire, Spark, Glow, Hole, Pit, Barrel, BarrelPieces, Crate, Bucket, Wear,
	Count
};

enum class EUMDMesh : uint8
{
	Barrels, Barrel2, Crate, Bucket,
	Count
};

namespace UMDArt
{
	UNDERMINED_API UMaterialInterface* Mat(EUMDMat Which);
	UNDERMINED_API const TCHAR* MatPath(EUMDMat Which);
	UNDERMINED_API UStaticMesh* Mesh(EUMDMesh Which);
	/** /Engine/BasicShapes/Plane (100 x 100, facing +Z), used under our materials for billboards. */
	UNDERMINED_API UStaticMesh* PlaneMesh();
}
