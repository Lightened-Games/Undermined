// Undermined - wall-walk sentry.

#include "World/UMDSentry.h"
#include "Undermined.h"
#include "Core/UMDWorld.h"
#include "Core/UMDEventHub.h"
#include "Core/UMDInterfaces.h"
#include "Player/UMDHumanAnimInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Animation/AnimSequence.h"
#include "Materials/MaterialInterface.h"

namespace
{
	// The old castle-guard look: red linen tunic (Quaternius Male Peasant), leather bracers/belt/pauldron/boots
	// (Male Ranger), Universal Base Characters head and hair. CC0, the UAL rig, so the native clips need no retarget.
	const TCHAR* GuardParts[][3] = {
		{ TEXT("/Game/Undermined/Characters/Peasant/Male_Peasant/SkeletalMeshes/"), TEXT("Male_Peasant_Body"), TEXT("Tunic") },
		{ TEXT("/Game/Undermined/Characters/Peasant/Male_Peasant/SkeletalMeshes/"), TEXT("Male_Peasant_Legs"), TEXT("Tunic") },
		{ TEXT("/Game/Undermined/Characters/Peasant/Male_Peasant/SkeletalMeshes/"), TEXT("Male_Peasant_Arms"), TEXT("Tunic") },
		{ TEXT("/Game/Undermined/Characters/Ranger/Male_Ranger/SkeletalMeshes/"), TEXT("Male_Ranger_Feet_Boots"), TEXT("Leather") },
		{ TEXT("/Game/Undermined/Characters/Ranger/Male_Ranger/SkeletalMeshes/"), TEXT("Male_Ranger_Arms_Bracer"), TEXT("Leather") },
		{ TEXT("/Game/Undermined/Characters/Ranger/Male_Ranger/SkeletalMeshes/"), TEXT("Male_Ranger_Body_Belt_1"), TEXT("Leather") },
		{ TEXT("/Game/Undermined/Characters/Ranger/Male_Ranger/SkeletalMeshes/"), TEXT("Male_Ranger_Acc_Pauldron"), TEXT("Leather") },
		{ TEXT("/Game/Undermined/Characters/Head/Superhero_Male_Head/SkeletalMeshes/"), TEXT("SuperHero_Male"), TEXT("Own") },
		{ TEXT("/Game/Undermined/Characters/Head/Superhero_Male_Head/SkeletalMeshes/"), TEXT("Eyes"), TEXT("Own") },
		{ TEXT("/Game/Undermined/Characters/Head/Superhero_Male_Head/SkeletalMeshes/"), TEXT("Eyebrows"), TEXT("Own") },
		{ TEXT("/Game/Undermined/Characters/Hair/Hair_SimpleParted/SkeletalMeshes/"), TEXT("Hair_SimpleParted"), TEXT("Hair") } };

	template <typename T>
	T* LoadPath(const FString& Dir, const FString& Name)
	{
		return LoadObject<T>(nullptr, *(Dir + Name + TEXT(".") + Name), nullptr, LOAD_NoWarn | LOAD_Quiet);
	}
}

AUMDSentry::AUMDSentry()
{
	PrimaryActorTick.bCanEverTick = true;
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;
	Driver = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Driver"));
	Driver->SetupAttachment(Root);
	Driver->SetRelativeRotation(FRotator(0.0f, -90.0f, 0.0f)); // UAL meshes face +Y; the actor faces +X
	Driver->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Driver->SetCanEverAffectNavigation(false);
	Tags.Add(TEXT("NoCollide")); // out of reach on the wall-walk; never blocks the defender
}

UAnimSequence* AUMDSentry::Clip(const TCHAR* Name) const
{
	const FString Asset = FString(TEXT("UAL1_Standard")) + Name;
	return LoadPath<UAnimSequence>(TEXT("/Game/Undermined/Characters/UAL/UAL1_Standard/SkeletalMeshes/"), Asset);
}

void AUMDSentry::BuildBody()
{
	Driver->SetSkeletalMesh(LoadPath<USkeletalMesh>(TEXT("/Game/Undermined/Characters/UAL/UAL1_Standard/SkeletalMeshes/"), TEXT("UAL1_Standard")));
	Driver->SetVisibility(false, false);
	Driver->SetCastShadow(false);
	Driver->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	Driver->SetAnimInstanceClass(UUMDHumanAnimInstance::StaticClass());
	UMaterialInterface* Tunic = LoadPath<UMaterialInterface>(TEXT("/Game/Undermined/Characters/Hero/"), TEXT("MI_UMD_PeasantCloth"));
	UMaterialInterface* Leather = LoadPath<UMaterialInterface>(TEXT("/Game/Undermined/Characters/Hero/"), TEXT("MI_UMD_RangerCloth"));
	UMaterialInterface* Skin = LoadPath<UMaterialInterface>(TEXT("/Game/Undermined/Characters/Hero/"), TEXT("MI_UMD_PeasantSkin"));
	UMaterialInterface* Hair = LoadPath<UMaterialInterface>(TEXT("/Game/Undermined/Characters/Hero/"), TEXT("MI_UMD_Hair"));
	for (const auto& Def : GuardParts)
	{
		USkeletalMesh* M = LoadPath<USkeletalMesh>(Def[0], Def[1]);
		if (!M)
		{
			UE_LOG(LogUMD, Warning, TEXT("[UMD] Sentry part missing: %s"), Def[1]);
			continue;
		}
		USkeletalMeshComponent* P = NewObject<USkeletalMeshComponent>(this, NAME_None, RF_Transient);
		P->SetupAttachment(Driver);
		P->SetSkeletalMeshAsset(M);
		P->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		const FString Look(Def[2]);
		if (Look == TEXT("Tunic")) { P->SetMaterial(0, Tunic); if (P->GetNumMaterials() > 1) { P->SetMaterial(1, Skin); } }
		else if (Look == TEXT("Leather")) { P->SetMaterial(0, Leather); if (P->GetNumMaterials() > 1) { P->SetMaterial(1, Skin); } }
		else if (Look == TEXT("Hair")) { P->SetMaterial(0, Hair); }
		P->RegisterComponent();
		P->SetLeaderPoseComponent(Driver);
		Parts.Add(P);
	}
	if (UUMDHumanAnimInstance* Anim = Cast<UUMDHumanAnimInstance>(Driver->GetAnimInstance()))
	{
		Anim->IdleAnim = Clip(TEXT("Idle_Loop"));
		Anim->WalkAnim = Clip(TEXT("Walk_Loop"));
		Anim->RunAnim = Clip(TEXT("Jog_Fwd_Loop"));
		Anim->WalkAnimSpeed = 96.0f;  // measured (Tools/Editor/probe_clips.py)
		Anim->RunAnimSpeed = 530.0f;
	}
	FlinchClip = Clip(TEXT("Hit_Chest"));
}

void AUMDSentry::Setup(const FVector& InA, const FVector& InB, const FVector& InOutDir, AActor* InWall, int32 Seed)
{
	A = InA;
	B = InB;
	OutDir = InOutDir.GetSafeNormal2D();
	Wall = InWall;
	Rng.Initialize(Seed);
	const FVector Start = FMath::Lerp(A, B, Rng.FRandRange(0.2f, 0.8f));
	Yaw = OutDir.Rotation().Yaw;
	SetActorLocationAndRotation(Start, FRotator(0, Yaw, 0));
	PauseLeft = Rng.FRandRange(PauseSeconds.X, PauseSeconds.Y);
	bToB = Rng.FRand() < 0.5f;
}

void AUMDSentry::BeginPlay()
{
	Super::BeginPlay();
	BuildBody();
	if (UUMDEventHub* Hub = UMD::Hub(this))
	{
		Hub->OnStoneImpact.AddDynamic(this, &AUMDSentry::HandleImpact);
		Hub->OnStructureLost.AddDynamic(this, &AUMDSentry::HandleLost);
	}
}

void AUMDSentry::EndPlay(const EEndPlayReason::Type Reason)
{
	if (UUMDEventHub* Hub = UMD::Hub(this))
	{
		Hub->OnStoneImpact.RemoveDynamic(this, &AUMDSentry::HandleImpact);
		Hub->OnStructureLost.RemoveDynamic(this, &AUMDSentry::HandleLost);
	}
	Super::EndPlay(Reason);
}

void AUMDSentry::HandleImpact(FVector Location, bool bHitPlayer)
{
	if (FVector::Dist2D(Location, GetActorLocation()) > FlinchRadius)
	{
		return;
	}
	FlinchLeft = FlinchSeconds;
	if (UUMDHumanAnimInstance* Anim = Cast<UUMDHumanAnimInstance>(Driver->GetAnimInstance()))
	{
		Anim->PlayAction(FlinchClip, false, 1.0f, -1.0f, true); // upper body only: the legs keep their stance
	}
}

void AUMDSentry::HandleLost(FName StructureId, FVector Location, bool bKeep)
{
	const IUMDUndermineable* U = Wall.IsValid() ? Cast<IUMDUndermineable>(Wall.Get()) : nullptr;
	if (U && U->UMD_GetStructureId() == StructureId)
	{
		Destroy(); // the wall-walk is gone
	}
}

void AUMDSentry::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UUMDHumanAnimInstance* Anim = Cast<UUMDHumanAnimInstance>(Driver->GetAnimInstance());
	float Speed = 0.0f;
	float WantYaw = Yaw;
	if (FlinchLeft > 0.0f)
	{
		FlinchLeft -= DeltaSeconds;
		if (FlinchLeft <= 0.0f && Anim) { Anim->StopAction(); }
	}
	if (PauseLeft > 0.0f || FlinchLeft > 0.0f)
	{
		PauseLeft -= DeltaSeconds;
		WantYaw = OutDir.Rotation().Yaw; // look out over the parapet
	}
	else
	{
		const FVector Target = bToB ? B : A;
		FVector To = Target - GetActorLocation();
		To.Z = 0.0f;
		WantYaw = To.Rotation().Yaw;
		// Turn first, then walk (no moonwalking).
		if (FMath::Abs(FMath::FindDeltaAngleDegrees(Yaw, WantYaw)) < 25.0f)
		{
			const float Step = WalkPace * DeltaSeconds;
			if (To.Size2D() <= Step)
			{
				SetActorLocation(FVector(Target.X, Target.Y, GetActorLocation().Z));
				bToB = !bToB;
				PauseLeft = Rng.FRandRange(PauseSeconds.X, PauseSeconds.Y);
			}
			else
			{
				SetActorLocation(GetActorLocation() + To.GetSafeNormal() * Step);
				Speed = WalkPace;
			}
		}
	}
	Yaw = FMath::FixedTurn(Yaw, WantYaw, TurnRate * DeltaSeconds);
	SetActorRotation(FRotator(0, Yaw, 0));
	if (Anim)
	{
		Anim->GroundSpeed = Speed;
	}
}
