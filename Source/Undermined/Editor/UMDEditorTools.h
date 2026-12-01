// Undermined. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "UMDEditorTools.generated.h"

class UMaterialInterface;

/** Editor-only helpers for the content scripts (P24): Python can't reach Niagara renderers or build brushes. */
UCLASS()
class UNDERMINED_API UUMDEditorTools : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Spawn a BlockingVolume with a real cube brush. Editor only. */
	UFUNCTION(BlueprintCallable, Category = "UMD|Editor", meta = (WorldContext = "WorldContextObject"))
	static AActor* SpawnBlockingVolume(UObject* WorldContextObject, FVector Location, FVector HalfExtent, FString Label);

	/** Point every brush polygon / BSP surface in the world (volumes, builder brush, level model) at a project material. Returns surfaces changed. */
	UFUNCTION(BlueprintCallable, Category = "UMD|Editor", meta = (WorldContext = "WorldContextObject"))
	static int32 ScrubBrushMaterials(UObject* WorldContextObject, UMaterialInterface* Material);

	/** Bone names of a skeletal mesh (to pick attachment sockets). */
	UFUNCTION(BlueprintCallable, Category = "UMD|Editor")
	static TArray<FString> ListBones(class USkeletalMesh* Mesh);

	/** Component-space location of a bone in the reference pose (to place props on the rig). */
	UFUNCTION(BlueprintCallable, Category = "UMD|Editor")
	static FVector RefPoseBoneLocation(class USkeletalMesh* Mesh, FName Bone);

	/** Bone translation retargeting: "Skeleton" for every bone except the listed ones (root and pelvis keep the clip's
	 *  translation, pelvis scaled), so one clip set drives meshes of different proportions. Saves nothing; returns bones set. */
	UFUNCTION(BlueprintCallable, Category = "UMD|Editor")
	static int32 SetSkeletonTranslationRetargeting(class USkeleton* Skeleton, FName RootBone, FName PelvisBone);
};
