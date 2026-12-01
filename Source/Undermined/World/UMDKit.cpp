// Undermined - kit placement.

#include "World/UMDKit.h"
#include "Undermined.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "UObject/StrongObjectPtr.h"

UStaticMesh* UMDKit::Mesh(const TCHAR* RelPath)
{
	static TMap<FString, TStrongObjectPtr<UStaticMesh>> Cache;
	const FString Key(RelPath);
	if (TStrongObjectPtr<UStaticMesh>* Hit = Cache.Find(Key))
	{
		return Hit->Get();
	}
	FString Dir, Name;
	if (!Key.Split(TEXT("/"), &Dir, &Name, ESearchCase::IgnoreCase, ESearchDir::FromEnd))
	{
		Name = Key;
	}
	const FString Path = FString::Printf(TEXT("/Game/Undermined/Kit/%s/StaticMeshes/%s.%s"), *Dir, *Name, *Name);
	UStaticMesh* M = LoadObject<UStaticMesh>(nullptr, *Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
	if (!M)
	{
		UE_LOG(LogUMD, Warning, TEXT("[UMD] Missing kit mesh %s"), *Path);
	}
	Cache.Add(Key, TStrongObjectPtr<UStaticMesh>(M));
	return M;
}

namespace
{
	FVector FootOffset(const UStaticMesh* Mesh, const FVector& Scale, float Yaw)
	{
		const FBoxSphereBounds B = Mesh->GetBounds();
		const FVector Foot(B.Origin.X, B.Origin.Y, B.Origin.Z - B.BoxExtent.Z);
		return FRotator(0, Yaw, 0).RotateVector(Foot * Scale);
	}
}

UStaticMeshComponent* UMDKit::Place(AActor* Owner, USceneComponent* Parent, UStaticMesh* Mesh, const FVector& Where, float Yaw,
	const FVector& Scale, bool bCollide, bool bMovable)
{
	if (!Owner || !Mesh)
	{
		return nullptr;
	}
	UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(Owner);
	C->SetMobility(bMovable ? EComponentMobility::Movable : EComponentMobility::Static);
	C->SetStaticMesh(Mesh);
	C->SetupAttachment(Parent ? Parent : Owner->GetRootComponent());
	C->SetWorldScale3D(Scale);
	C->SetWorldLocationAndRotation(Where - FootOffset(Mesh, Scale, Yaw), FRotator(0, Yaw, 0));
	C->SetCollisionProfileName(bCollide ? TEXT("BlockAll") : TEXT("NoCollision"));
	if (bCollide)
	{
		C->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	}
	else
	{
		C->ComponentTags.Add(NoCollideTag());
	}
	C->SetCanEverAffectNavigation(bCollide);
	C->RegisterComponent();
	return C;
}

UHierarchicalInstancedStaticMeshComponent* UMDKit::Instancer(AActor* Owner, USceneComponent* Parent, UStaticMesh* Mesh, float CullDistance, bool bCollide)
{
	if (!Owner || !Mesh)
	{
		return nullptr;
	}
	UHierarchicalInstancedStaticMeshComponent* H = NewObject<UHierarchicalInstancedStaticMeshComponent>(Owner);
	H->SetStaticMesh(Mesh);
	H->SetupAttachment(Parent ? Parent : Owner->GetRootComponent());
	if (bCollide)
	{
		H->SetCollisionProfileName(TEXT("BlockAll"));
		H->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	}
	else
	{
		H->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		H->ComponentTags.Add(NoCollideTag());
	}
	H->SetCanEverAffectNavigation(bCollide);
	H->SetCastShadow(true);
	if (CullDistance > 0.0f)
	{
		H->SetCullDistances(static_cast<int32>(CullDistance * 0.8f), static_cast<int32>(CullDistance));
	}
	H->RegisterComponent();
	return H;
}

void UMDKit::AddInstance(UHierarchicalInstancedStaticMeshComponent* H, const FVector& Where, float Yaw, float Scale)
{
	if (!H || !H->GetStaticMesh())
	{
		return;
	}
	const FVector S(Scale);
	const FTransform T(FRotator(0, Yaw, 0), Where - FootOffset(H->GetStaticMesh(), S, Yaw), S);
	H->AddInstance(T, true);
}
