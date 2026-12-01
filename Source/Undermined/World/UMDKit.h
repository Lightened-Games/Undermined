// Undermined - placing Poly Haven (CC0) kit meshes from code. Imported parts keep their pivot from the source scene,
// so every placement is done by the part's footprint: the bounds' bottom-centre lands on the requested point.

#pragma once

#include "CoreMinimal.h"

class AActor;
class USceneComponent;
class UStaticMesh;
class UStaticMeshComponent;
class UHierarchicalInstancedStaticMeshComponent;

namespace UMDKit
{
	/** Path relative to /Game/Undermined/Kit/, e.g. TEXT("modular_fort_01/modular_fort_01_2k/modular_fort_01_tower_round"). */
	UNDERMINED_API UStaticMesh* Mesh(const TCHAR* RelPath);

	/** Spawns a static mesh component on Owner under Parent with the mesh's bottom-centre at Where (world space). */
	UNDERMINED_API UStaticMeshComponent* Place(AActor* Owner, USceneComponent* Parent, UStaticMesh* Mesh, const FVector& Where, float Yaw,
		const FVector& Scale = FVector::OneVector, bool bCollide = false, bool bMovable = false);

	/** Instanced variant for scattered dressing (grass, rocks, saplings): one component per mesh, no collision. */
	UNDERMINED_API UHierarchicalInstancedStaticMeshComponent* Instancer(AActor* Owner, USceneComponent* Parent, UStaticMesh* Mesh, float CullDistance = 0.0f, bool bCollide = false);
	/** Component tag for deliberate walk-through visuals (foliage, hung/high decor, pieces covered by a proxy volume). FactoryQA skips it. */
	inline FName NoCollideTag() { return FName(TEXT("NoCollide")); }
	UNDERMINED_API void AddInstance(UHierarchicalInstancedStaticMeshComponent* H, const FVector& Where, float Yaw, float Scale);
}
