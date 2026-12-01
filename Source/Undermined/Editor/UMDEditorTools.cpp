// Undermined. All Rights Reserved.

#include "Editor/UMDEditorTools.h"
#include "Animation/Skeleton.h"
#include "Materials/MaterialInterface.h"
#include "Engine/BlockingVolume.h"
#include "Engine/Polys.h"
#include "Engine/Brush.h"
#include "Engine/Level.h"
#include "Model.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "ReferenceSkeleton.h"
#if WITH_EDITOR
#include "Builders/CubeBuilder.h"
#include "ActorFactories/ActorFactory.h"
#endif

AActor* UUMDEditorTools::SpawnBlockingVolume(UObject* WorldContextObject, FVector Location, FVector HalfExtent, FString Label)
{
#if WITH_EDITOR
	UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull) : nullptr;
	if (!World)
	{
		return nullptr;
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ABlockingVolume* Volume = World->SpawnActor<ABlockingVolume>(ABlockingVolume::StaticClass(), FTransform(Location), Params);
	if (!Volume)
	{
		return nullptr;
	}
	UCubeBuilder* Builder = NewObject<UCubeBuilder>();
	Builder->X = HalfExtent.X * 2.0f;
	Builder->Y = HalfExtent.Y * 2.0f;
	Builder->Z = HalfExtent.Z * 2.0f;
	UActorFactory::CreateBrushForVolumeActor(Volume, Builder);
	// Brush faces default to WorldGridMaterial; give them a project material so no placeholder is referenced.
	if (UMaterialInterface* Mat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Undermined/Materials/MI_UMD_StoneDark.MI_UMD_StoneDark")))
	{
		if (Volume->Brush && Volume->Brush->Polys)
		{
			for (FPoly& Poly : Volume->Brush->Polys->Element)
			{
				Poly.Material = Mat;
			}
		}
		if (Volume->Brush)
		{
			for (FBspSurf& Surf : Volume->Brush->Surfs)
			{
				Surf.Material = Mat;
			}
		}
	}
	Volume->SetActorLabel(Label);
	return Volume;
#else
	return nullptr;
#endif
}

int32 UUMDEditorTools::SetSkeletonTranslationRetargeting(USkeleton* Skeleton, FName RootBone, FName PelvisBone)
{
	if (!Skeleton)
	{
		return 0;
	}
	const FReferenceSkeleton& Ref = Skeleton->GetReferenceSkeleton();
	int32 Count = 0;
	for (int32 I = 0; I < Ref.GetNum(); ++I)
	{
		const FName Name = Ref.GetBoneName(I);
		const EBoneTranslationRetargetingMode::Type Mode = Name == RootBone ? EBoneTranslationRetargetingMode::Animation
			: Name == PelvisBone ? EBoneTranslationRetargetingMode::AnimationScaled : EBoneTranslationRetargetingMode::Skeleton;
		Skeleton->SetBoneTranslationRetargetingMode(I, Mode, false);
		++Count;
	}
	Skeleton->MarkPackageDirty();
	return Count;
}

TArray<FString> UUMDEditorTools::ListBones(USkeletalMesh* Mesh)
{
	TArray<FString> Out;
	if (Mesh)
	{
		const FReferenceSkeleton& Ref = Mesh->GetRefSkeleton();
		for (int32 I = 0; I < Ref.GetNum(); ++I)
		{
			Out.Add(Ref.GetBoneName(I).ToString());
		}
	}
	return Out;
}

FVector UUMDEditorTools::RefPoseBoneLocation(USkeletalMesh* Mesh, FName Bone)
{
	if (!Mesh)
	{
		return FVector::ZeroVector;
	}
	const FReferenceSkeleton& Ref = Mesh->GetRefSkeleton();
	int32 Index = Ref.FindBoneIndex(Bone);
	FTransform T = FTransform::Identity;
	while (Index != INDEX_NONE)
	{
		T = T * Ref.GetRefBonePose()[Index];
		Index = Ref.GetParentIndex(Index);
	}
	return T.GetLocation();
}

int32 UUMDEditorTools::ScrubBrushMaterials(UObject* WorldContextObject, UMaterialInterface* Material)
{
	int32 Changed = 0;
#if WITH_EDITOR
	UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull) : nullptr;
	if (!World || !Material)
	{
		return 0;
	}
	auto ScrubModel = [&Changed, Material](UModel* Model)
	{
		if (!Model)
		{
			return;
		}
		Model->Modify();
		if (Model->Polys)
		{
			for (FPoly& Poly : Model->Polys->Element)
			{
				Poly.Material = Material;
				++Changed;
			}
		}
		for (FBspSurf& Surf : Model->Surfs)
		{
			Surf.Material = Material;
			++Changed;
		}
	};
	for (ULevel* Level : World->GetLevels())
	{
		if (!Level)
		{
			continue;
		}
		ScrubModel(Level->Model);
		for (AActor* Actor : Level->Actors)
		{
			if (ABrush* Brush = Cast<ABrush>(Actor))
			{
				ScrubModel(Brush->Brush);
			}
		}
	}
#endif
	return Changed;
}
