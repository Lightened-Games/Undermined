// Undermined - sinkholes and pits.

#include "Gameplay/UMDHole.h"
#include "World/UMDArt.h"
#include "World/UMDMeshLib.h"
#include "ProceduralMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"

AUMDHole::AUMDHole()
{
	PrimaryActorTick.bCanEverTick = true;
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;
	Crater = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Crater"));
	Crater->SetupAttachment(Root);
	Crater->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Crater->SetCastShadow(false);
	Rim = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Rim"));
	Rim->SetupAttachment(Root);
	Rim->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Blocker = CreateDefaultSubobject<UCapsuleComponent>(TEXT("Blocker"));
	Blocker->SetupAttachment(Root);
	Blocker->SetCollisionProfileName(TEXT("BlockAll"));
	Blocker->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	Blocker->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	Blocker->SetHiddenInGame(true);
	Blocker->SetCanEverAffectNavigation(false);
}

void AUMDHole::Init(float InRadius, bool bInSinkhole, int32 Seed)
{
	Radius = InRadius;
	bSinkhole = bInSinkhole;
	FRandomStream R(Seed);

	// Crater floor: a disc at ground level carrying the painted hole (dark centre, lit broken lip) with a ragged edge.
	FUMDMeshData Disc;
	const int32 Segs = 40;
	// Sinkhole: the decal's painted lip sits under the flagstone ring (a wider disc showed a flat dark band; user, 2026-11-11).
	const float DR = Radius * (bSinkhole ? 1.0f : 1.18f);
	for (int32 i = 0; i < Segs; ++i)
	{
		const float A = UE_TWO_PI * i / Segs, B = UE_TWO_PI * (i + 1) / Segs;
		const FVector PA(FMath::Cos(A) * DR, FMath::Sin(A) * DR, 0), PB(FMath::Cos(B) * DR, FMath::Sin(B) * DR, 0), C(0, 0, 0);
		const int32 Base = Disc.Verts.Num();
		for (const FVector& P : { C, PB, PA })
		{
			Disc.Verts.Add(P);
			Disc.Normals.Add(FVector::UpVector);
			Disc.UVs.Add(FVector2D(0.5f + P.X / (2.0f * DR), 0.5f + P.Y / (2.0f * DR)));
			Disc.Tangents.Add(FProcMeshTangent(FVector(1, 0, 0), false));
		}
		Disc.Tris.Append({ Base, Base + 1, Base + 2 });
	}
	UMDMesh::Commit(Crater, 0, Disc, UMDArt::Mat(bSinkhole ? EUMDMat::Hole : EUMDMat::Pit), false);
	Crater->SetRelativeLocation(FVector(0, 0, 1.2f));
	Crater->SetRelativeRotation(FRotator(0, R.FRandRange(0, 360), 0));

	// Rim: broken flagstones tipped into the hole (sinkhole) or the spoil heap of a dig (pit).
	FUMDMeshSet Set;
	if (bSinkhole)
	{
		const int32 N = 14;
		for (int32 i = 0; i < N; ++i)
		{
			const float A = UE_TWO_PI * (i + R.FRandRange(-0.3f, 0.3f)) / N;
			const FVector Dir(FMath::Cos(A), FMath::Sin(A), 0.0f);
			const float D = Radius * R.FRandRange(0.78f, 0.94f);
			const float S = R.FRandRange(22.0f, 40.0f);
			const FRotator Rot(R.FRandRange(-30, -8), FMath::RadiansToDegrees(A) + R.FRandRange(-20, 20), R.FRandRange(-12, 12));
			UMDMesh::AddBox(Set.Get(static_cast<uint8>(EUMDMat::Flagstone)), FTransform(Rot, Dir * D + FVector(0, 0, 4.0f)), FVector(S, S * 0.8f, 5.0f), 1.5f);
		}
		// No raised dirt lip: in play it read as a dark shadow band around the sinkhole (user, 2026-11-11).
	}
	else
	{
		TArray<FVector2D> Heap = { FVector2D(70.0f, 0.0f), FVector2D(52.0f, 18.0f), FVector2D(26.0f, 30.0f), FVector2D(0.5f, 34.0f) };
		const FVector Side = FRotator(0, R.FRandRange(0, 360), 0).Vector() * (Radius + 55.0f);
		UMDMesh::AddLathe(Set.Get(static_cast<uint8>(EUMDMat::Dirt)), FTransform(FRotator::ZeroRotator, Side, FVector(1.2f, 0.9f, 1.0f)), Heap, 18);
		TArray<FVector2D> Lip = { FVector2D(Radius * 1.25f, 0.0f), FVector2D(Radius * 1.05f, 8.0f), FVector2D(Radius * 0.95f, 2.0f) };
		UMDMesh::AddLathe(Set.Get(static_cast<uint8>(EUMDMat::Dirt)), FTransform::Identity, Lip, 24);
	}
	Set.CommitAll(Rim, [](uint8 I) { return UMDArt::Mat(static_cast<EUMDMat>(I)); }, [](uint8) { return false; });

	Blocker->SetCapsuleSize(Radius * 0.82f, 220.0f);
	Blocker->SetRelativeLocation(FVector(0, 0, 200.0f));
	SetActorScale3D(FVector(0.2f, 0.2f, 1.0f));
}

void AUMDHole::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Age += DeltaSeconds;
	const float T = FMath::Clamp(Age / OpenSeconds, 0.0f, 1.0f);
	const float E = 1.0f - FMath::Pow(1.0f - T, 3.0f);
	SetActorScale3D(FVector(FMath::Lerp(0.2f, 1.0f, E), FMath::Lerp(0.2f, 1.0f, E), 1.0f));
	if (!bBlocksPawns)
	{
		// Only start blocking once the defender has stepped clear (they stand on the spot when it opens).
		bool bClear = true;
		if (const APlayerController* PC = GetWorld()->GetFirstPlayerController())
		{
			if (const APawn* P = PC->GetPawn())
			{
				bClear = FVector::Dist2D(P->GetActorLocation(), GetActorLocation()) > Radius * 0.82f + 60.0f;
			}
		}
		if (bClear && T >= 1.0f)
		{
			bBlocksPawns = true;
			Blocker->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
		}
	}
	if (bBlocksPawns && T >= 1.0f)
	{
		SetActorTickEnabled(false);
	}
}
