// Undermined - the castle defender.

#include "Player/UMDDefender.h"
#include "Player/UMDHumanAnimInstance.h"
#include "Gameplay/UMDWaterBowl.h"
#include "Core/UMDWorld.h"
#include "World/UMDArt.h"
#include "World/UMDMeshLib.h"
#include "World/UMDKit.h"
#include "Components/StaticMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/StaticMesh.h"
#include "FX/UMDEffectActor.h"
#include "Audio/UMDSynth.h"
#include "Undermined.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/StaticMesh.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Animation/AnimSequence.h"
#include "ProceduralMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace
{
	// The water-listener (D4, 2026-11-09): undyed linen (Quaternius Female Peasant), a deep indigo hood, bracers, belt
	// and boots (Quaternius Female Ranger parts) and a Universal Base Characters female head. All CC0, one rig (UAL).
	enum class EPartLook : uint8 { Tunic, Leather, Hair, Own };
	struct FPartDef { const TCHAR* Dir; const TCHAR* Name; EPartLook Look; };
	const TCHAR* PeasantDir = TEXT("/Game/Undermined/Characters/PeasantF/Female_Peasant/SkeletalMeshes/");
	const TCHAR* RangerDir = TEXT("/Game/Undermined/Characters/RangerF/Female_Ranger/SkeletalMeshes/");
	const TCHAR* HeadDir = TEXT("/Game/Undermined/Characters/HeadF/Superhero_Female_Head/SkeletalMeshes/");
	const FPartDef PartDefs[] = {
		{ PeasantDir, TEXT("Female_Peasant_Body"), EPartLook::Tunic }, { PeasantDir, TEXT("Female_Peasant_Legs"), EPartLook::Tunic },
		{ PeasantDir, TEXT("Female_Peasant_Arms"), EPartLook::Tunic }, { RangerDir, TEXT("Female_Ranger_Feet"), EPartLook::Leather },
		{ RangerDir, TEXT("Female_Ranger_Arms_Bracer"), EPartLook::Leather }, { RangerDir, TEXT("Female_Ranger_Body_Belt_1"), EPartLook::Leather },
		{ RangerDir, TEXT("Female_Ranger_Head_Hood"), EPartLook::Leather },
		{ HeadDir, TEXT("Superhero_Female"), EPartLook::Own }, { HeadDir, TEXT("Eyes"), EPartLook::Own }, { HeadDir, TEXT("Eyebrows"), EPartLook::Own } };

	FSoftObjectPath Asset(const TCHAR* Dir, const TCHAR* Name)
	{
		return FSoftObjectPath(FString::Printf(TEXT("%s%s.%s"), Dir, Name, Name));
	}
}

AUMDDefender::AUMDDefender()
{
	PrimaryActorTick.bCanEverTick = true;
	GetCapsuleComponent()->InitCapsuleSize(36.0f, 92.0f);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;
	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->bOrientRotationToMovement = true;
	Move->RotationRate = FRotator(0.0f, TurnRate, 0.0f);
	Move->MaxWalkSpeed = WalkSpeed;
	Move->MinAnalogWalkSpeed = 20.0f;
	Move->BrakingDecelerationWalking = MoveBraking;
	Move->MaxAcceleration = MoveAcceleration;
	Move->GroundFriction = 10.0f;

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = CameraArmLength;
	CameraBoom->bUsePawnControlRotation = true;
	CameraBoom->bEnableCameraLag = true;
	CameraBoom->CameraLagSpeed = CameraLagSpeed;
	CameraBoom->bDoCollisionTest = true; // the close OTS camera must never sit inside a wall
	CameraBoom->ProbeSize = 14.0f;
	CameraBoom->ProbeChannel = ECC_Camera;
	CameraBoom->SocketOffset = CameraSocketOffset;
	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;
	FollowCamera->SetFieldOfView(CameraFOV);

	auto HeroLight = [this](const TCHAR* Name)
	{
		UPointLightComponent* L = CreateDefaultSubobject<UPointLightComponent>(Name);
		L->SetupAttachment(RootComponent);
		L->SetUsingAbsoluteLocation(true);
		L->SetCastShadows(false);
		L->SetIntensityUnits(ELightUnits::Candelas);
		L->LightingChannels.bChannel0 = false;
		L->LightingChannels.bChannel1 = true; // only the hero (her parts opt in to channel 1)
		return L;
	};
	HeroKey = HeroLight(TEXT("HeroKey"));
	HeroRim = HeroLight(TEXT("HeroRim"));

	Shovel = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Shovel"));
	Shovel->SetupAttachment(GetMesh());
	Shovel->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	GetMesh()->SetRelativeLocationAndRotation(FVector(0.0f, 0.0f, -92.0f), FRotator(0.0f, -90.0f, 0.0f));
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// The hidden pose driver has the listener's own proportions, so every part follows female bone lengths.
	DriverMesh = TSoftObjectPtr<USkeletalMesh>(Asset(PeasantDir, TEXT("Female_Peasant_Body")));
	for (const FPartDef& D : PartDefs) { OutfitParts.Add(TSoftObjectPtr<USkeletalMesh>(Asset(D.Dir, D.Name))); }
	ClothMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/Undermined/Characters/Hero/MI_UMD_ListenerLinen.MI_UMD_ListenerLinen")));
	SkinMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/Undermined/Characters/Hero/MI_UMD_ListenerSkin.MI_UMD_ListenerSkin")));
	LeatherMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/Undermined/Characters/Hero/MI_UMD_ListenerHood.MI_UMD_ListenerHood")));
	HairMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/Undermined/Characters/Hero/MI_UMD_Hair.MI_UMD_Hair")));
}

UAnimSequence* AUMDDefender::Clip(const TCHAR* Name) const
{
	FString Path;
	UAnimSequence* A = nullptr;
	if (bRocketboxHero)
	{
		// Rocketbox: mocap (RBM_*) by name, UAL actions retargeted as RB_<name>.
		for (const FString& N : { HeroClipPrefix + Name, HeroClipPrefix + TEXT("RB_") + Name })
		{
			Path = RocketboxClipDir / N + TEXT(".") + N;
			if ((A = LoadObject<UAnimSequence>(nullptr, *Path, nullptr, LOAD_NoWarn | LOAD_Quiet)) != nullptr) { return A; }
		}
		UE_LOG(LogUMD, Warning, TEXT("[UMD] Missing Rocketbox clip %s"), Name);
		return nullptr;
	}
	for (const FString* Prefix : { &ClipPrefix, &ClipPrefix2 })
	{
		const FString AssetName = FPaths::GetBaseFilename(*Prefix) + Name;
		Path = FPaths::GetPath(*Prefix) / AssetName + TEXT(".") + AssetName;
		A = LoadObject<UAnimSequence>(nullptr, *Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (A)
		{
			break;
		}
	}
	if (!A)
	{
		UE_LOG(LogUMD, Warning, TEXT("[UMD] Missing clip %s"), *Path);
	}
	return A;
}

UUMDHumanAnimInstance* AUMDDefender::Anim() const
{
	return Cast<UUMDHumanAnimInstance>(GetMesh()->GetAnimInstance());
}

const UUMDRoundConfig* AUMDDefender::Cfg() const
{
	return UMD::Config(this);
}

void AUMDDefender::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	USkeletalMeshComponent* Body = GetMesh();
	if (bRocketboxHero)
	{
		if (USkeletalMesh* M = RocketboxMesh.LoadSynchronous())
		{
			// One skinned avatar: it is both the pose and what the player sees.
			Body->SetSkeletalMesh(M);
			Body->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
			Body->SetVisibility(true, false);
			Body->SetCastShadow(true);
			Body->LightingChannels.bChannel1 = true; // hero key + rim
			Body->SetAnimInstanceClass(UUMDHumanAnimInstance::StaticClass());
			ShovelHandSocket = HeroRightHand;
			ShovelSecondHandSocket = HeroLeftHand;
			ShovelBackSocket = HeroBackBone;
			BuildShovel();
			return;
		}
		UE_LOG(LogUMD, Warning, TEXT("[UMD] Rocketbox heroine missing (%s): falling back to the UAL outfit"), *RocketboxMesh.ToString());
		bRocketboxHero = false;
	}
	if (USkeletalMesh* M = DriverMesh.LoadSynchronous())
	{
		Body->SetSkeletalMesh(M);
	}
	// The UAL body only drives the pose; the outfit is what the player sees. Hidden components still get our material.
	UMaterialInterface* Cloth = ClothMaterial.LoadSynchronous();
	UMaterialInterface* Skin = SkinMaterial.LoadSynchronous();
	for (int32 I = 0; I < Body->GetNumMaterials(); ++I)
	{
		Body->SetMaterial(I, Cloth);
	}
	Body->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	Body->SetVisibility(false, false);
	Body->SetCastShadow(false);
	Body->SetAnimInstanceClass(UUMDHumanAnimInstance::StaticClass());

	auto AddPart = [this, Body](USkeletalMesh* PartMesh, UMaterialInterface* Slot0, UMaterialInterface* Slot1)
	{
		USkeletalMeshComponent* Piece = NewObject<USkeletalMeshComponent>(this, NAME_None, RF_Transient);
		Piece->SetupAttachment(Body);
		Piece->SetSkeletalMeshAsset(PartMesh);
		Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Piece->LightingChannels.bChannel1 = true; // hero key + rim
		// The dig-site / sinkhole / ring decals must not paint the floor onto her boots (user 2026-11-12: "both her feet go
		// inside the floor when she digs" - the pose was above the floor, the dirt decal was drawn on the feet).
		Piece->SetReceivesDecals(false);
		if (Slot0) { Piece->SetMaterial(0, Slot0); }
		if (Slot1 && Piece->GetNumMaterials() > 1) { Piece->SetMaterial(1, Slot1); }
		Piece->RegisterComponent();
		Piece->SetLeaderPoseComponent(Body);
		Parts.Add(Piece);
	};
	UMaterialInterface* Leather = LeatherMaterial.LoadSynchronous();
	UMaterialInterface* Hair = HairMaterial.LoadSynchronous();
	for (int32 i = 0; i < OutfitParts.Num(); ++i)
	{
		USkeletalMesh* M = OutfitParts[i].LoadSynchronous();
		if (!M)
		{
			UE_LOG(LogUMD, Warning, TEXT("[UMD] Missing outfit part %s"), *OutfitParts[i].ToString());
			continue;
		}
		const EPartLook Look = i < UE_ARRAY_COUNT(PartDefs) ? PartDefs[i].Look : EPartLook::Tunic;
		switch (Look)
		{
		case EPartLook::Tunic:   AddPart(M, Cloth, Skin); break;
		case EPartLook::Leather: AddPart(M, Leather, Skin); break;
		case EPartLook::Hair:    AddPart(M, Hair, Hair); break;
		default:                 AddPart(M, nullptr, nullptr); break;
		}
	}
	BuildShovel();
}

void AUMDDefender::BeginPlay()
{
	Super::BeginPlay();
	GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
	GetCharacterMovement()->MaxAcceleration = MoveAcceleration;
	GetCharacterMovement()->BrakingDecelerationWalking = MoveBraking;
	GetCharacterMovement()->RotationRate = FRotator(0.0f, TurnRate, 0.0f);
	CameraBoom->TargetArmLength = CameraArmLength;
	CameraBoom->CameraLagSpeed = CameraLagSpeed;
	CameraBoom->SocketOffset = CameraSocketOffset;
	FollowCamera->SetFieldOfView(CameraFOV);
	{
	UUMDHumanAnimInstance* A = Anim();
	if (A && bRocketboxHero)
	{
		A->bGroundRoot = true;
		A->RootPelvisBone = HeroPelvisBone;
		A->UpperBodyRoot = HeroUpperBodyRoot;
		A->HangBoneNames = HeroCapeBones;
		A->HangWeight = HeroCapeHang;
		A->IdleAnim = Clip(*RBIdleClip);
		A->WalkAnim = Clip(*RBWalkClip);
		A->JogAnim = Clip(*RBJogClip);
		A->RunAnim = Clip(*RBRunClip);
		A->JogCrossfadeSpeed = RBJogCrossfadeSpeed;
		A->SprintCrossfadeSpeed = RBSprintCrossfadeSpeed;
		A->JogMinPlayRate = JogMinPlayRate;
		A->GaitSink = 0.0f;       // mocap is grounded: no hip correction
		A->GaitBounceKeep = 1.0f;
		A->MaxStandingToeOut = 0.0f;
	}
	else if (A)
	{
		A->IdleAnim = Clip(TEXT("Idle_Loop"));
		A->WalkAnim = Clip(TEXT("Walk_Loop"));
		A->RunAnim = Clip(*RunClipName);
		A->WalkAnimSpeed = WalkAnimSpeed;
		A->RunAnimSpeed = RunAnimSpeed;
		A->JogAnim = Clip(*JogClipName);
		A->JogAnimSpeed = JogAnimSpeed;
		A->JogCrossfadeSpeed = JogCrossfadeSpeed;
		A->SprintCrossfadeSpeed = SprintCrossfadeSpeed;
		A->JogMinPlayRate = JogMinPlayRate;
	}
	}
	// QA only: -UMDDigClip=<name> -UMDDigRate=<r> try another dig clip without a rebuild.
	FParse::Value(FCommandLine::Get(), TEXT("UMDDigClip="), DigClipName);
	FParse::Value(FCommandLine::Get(), TEXT("UMDDigRate="), DigClipRate);
	// QA only: -UMDBackOff=x,y,z -UMDBackRot=pitch,yaw,roll tune the carried-spade pose without a rebuild.
	auto Parse3 = [](const TCHAR* Key, double& A, double& B, double& C)
	{
		FString S;
		TArray<FString> V;
		if (FParse::Value(FCommandLine::Get(), Key, S, false) &&S.ParseIntoArray(V, TEXT(",")) == 3)
		{
			A = FCString::Atod(*V[0]); B = FCString::Atod(*V[1]); C = FCString::Atod(*V[2]);
		}
	};
	Parse3(TEXT("UMDBackOff="), ShovelBackOffset.X, ShovelBackOffset.Y, ShovelBackOffset.Z);
	Parse3(TEXT("UMDBackRot="), ShovelBackRotation.Pitch, ShovelBackRotation.Yaw, ShovelBackRotation.Roll);
	FParse::Value(FCommandLine::Get(), TEXT("UMDBackScale="), ShovelBackScale);
	FParse::Value(FCommandLine::Get(), TEXT("UMDGrip="), ShovelGripHeight);
	Parse3(TEXT("UMDHandOff="), ShovelHandOffset.X, ShovelHandOffset.Y, ShovelHandOffset.Z);
	Parse3(TEXT("UMDHandRot="), ShovelHandRotation.Pitch, ShovelHandRotation.Yaw, ShovelHandRotation.Roll);
	if (!bDigging) { AttachShovel(false); }
	FParse::Value(FCommandLine::Get(), TEXT("UMDPalm="), ShovelPalmReach);
	FParse::Value(FCommandLine::Get(), TEXT("UMDHeroKey="), HeroKeyCandela); // QA
	if (FParse::Value(FCommandLine::Get(), TEXT("UMDSpeed="), WalkSpeed)) { GetCharacterMovement()->MaxWalkSpeed = WalkSpeed; } // QA
	FParse::Value(FCommandLine::Get(), TEXT("UMDHeroRim="), HeroRimCandela); // QA
	if (FParse::Param(FCommandLine::Get(), TEXT("UMDNoSpade"))) { bShowShovelWhileDigging = false; } // QA
	if (FParse::Param(FCommandLine::Get(), TEXT("UMDShaftHands"))) { bShovelAimAtDig = false; }
	if (FParse::Param(FCommandLine::Get(), TEXT("UMDBladeFlip"))) { bShovelBladeBeyondMainHand = !bShovelBladeBeyondMainHand; } // QA
	// After the pose is final each frame, so the shaft sits in the fists without a frame of lag.
	GetMesh()->RegisterOnBoneTransformsFinalizedDelegate(FOnBoneTransformsFinalizedMultiCast::FDelegate::CreateUObject(this, &AUMDDefender::UpdateShovelGrip));
	DigClip = Clip(*DigClipName);
	BowlClip = Clip(*BowlClipName);
	HitClip = Clip(TEXT("Hit_Chest"));
	if (const UUMDRoundConfig* C = Cfg())
	{
		BowlsInHand = C->BowlCount;
	}
	StepSound = UMDSynth::Footstep(77);
	// QA only: -UMDShovelRot=P,Y,R / -UMDShovelOff=X,Y,Z fit the spade in the hand without a rebuild.
	FString Override;
	TArray<FString> V;
	if (FParse::Value(FCommandLine::Get(), TEXT("UMDShovelRot="), Override, false) && Override.ParseIntoArray(V, TEXT(",")) == 3)
	{
		ShovelHandRotation = FRotator(FCString::Atof(*V[0]), FCString::Atof(*V[1]), FCString::Atof(*V[2]));
	}
	if (FParse::Value(FCommandLine::Get(), TEXT("UMDShovelOff="), Override, false) && Override.ParseIntoArray(V, TEXT(",")) == 3)
	{
		ShovelHandOffset = FVector(FCString::Atof(*V[0]), FCString::Atof(*V[1]), FCString::Atof(*V[2]));
	}
	// QA only: -UMDDigPose holds the dig from the start so the portrait camera can frame it.
	if (FParse::Param(FCommandLine::Get(), TEXT("UMDDigPose")))
	{
		BusyLeft = 1000.0f;
		AttachShovel(true);
		// -UMDDigAt=<clip seconds> freezes the stroke at that frame.
		float DigAt = -1.0f;
		FParse::Value(FCommandLine::Get(), TEXT("UMDDigAt="), DigAt);
		if (UUMDHumanAnimInstance* A = Anim()) { if (DigClip) { A->PlayAction(DigClip, DigAt < 0.0f, DigAt < 0.0f ? DigClipRate : 4.0f, DigAt); } }
	}
	// QA only: -UMDBowlPose=<clip seconds> holds the set-down kneel at that point for a portrait shot.
	float BowlPoseAt = -1.0f;
	if (FParse::Value(FCommandLine::Get(), TEXT("UMDBowlPose="), BowlPoseAt) && BowlPoseAt >= 0.0f)
	{
		BusyLeft = 1000.0f;
		if (UUMDHumanAnimInstance* A = Anim()) { if (BowlClip) { A->PlayAction(BowlClip, false, BowlClipRate, BowlPoseAt, false); } }
	}
	LastPos = GetActorLocation();
}

void AUMDDefender::BuildShovel()
{
	// Poly Haven "Rusted Spade 01" (CC0).
	Shovel->SetStaticMesh(UMDKit::Mesh(TEXT("rusted_spade_01/rusted_spade_01_1k/rusted_spade_01_1k")));
	Shovel->SetCastShadow(true);
	AttachShovel(false);
}

void AUMDDefender::AttachShovel(bool bInHand)
{
	Shovel->AttachToComponent(GetMesh(), FAttachmentTransformRules::SnapToTargetNotIncludingScale, bInHand ? ShovelHandSocket : ShovelBackSocket);
	// The spade mesh's pivot is at the blade tip; in the hand, slide it so the fist holds the handle ShovelGripHeight up
	// the shaft and the blade leads the swing.
	const FVector HandLoc = ShovelHandOffset + ShovelHandRotation.RotateVector(FVector(0.0f, 0.0f, -ShovelGripHeight));
	Shovel->SetRelativeLocationAndRotation(bInHand ? HandLoc : ShovelBackOffset, bInHand ? ShovelHandRotation : ShovelBackRotation);
	Shovel->SetRelativeScale3D(FVector(bInHand ? 1.0f : ShovelBackScale));
	// The spade only appears while digging; slung on the back it looked wrong in every pose (user, 2026-11-11).
	Shovel->SetVisibility(bInHand ? bShowShovelWhileDigging : bShowShovelOnBack);
}

void AUMDDefender::UpdateHeroLights()
{
	// Lights ride with the camera's view of her: the key on the camera side, the rim behind her outline.
	FRotator View = Controller ? Controller->GetControlRotation() : GetActorRotation();
	View.Pitch = 0.0f;
	View.Roll = 0.0f;
	const FVector Back = -View.Vector(), Right = FRotationMatrix(View).GetUnitAxis(EAxis::Y);
	auto Place = [&](UPointLightComponent* L, const FVector& O, float Cd, const FLinearColor& Col)
	{
		if (!L) { return; }
		L->SetWorldLocation(GetActorLocation() + Back * O.X + Right * O.Y + FVector::UpVector * O.Z);
		L->SetIntensity(Cd);
		L->SetLightColor(Col);
		L->SetAttenuationRadius(HeroLightRadius);
	};
	Place(HeroKey, HeroKeyOffset, HeroKeyCandela, HeroKeyColour);
	Place(HeroRim, HeroRimOffset, HeroRimCandela, HeroRimColour);
}

void AUMDDefender::UpdateShovelGrip()
{
	if (!bDigging || !bShovelTwoHanded || !Shovel || !GetMesh())
	{
		return;
	}
	USkeletalMeshComponent* Body = GetMesh();
	// The middle of each fist: a little past the wrist bone along the hand's length (bone X on the UAL rig).
	auto Fist = [Body, this](FName Bone)
	{
		const FTransform T = Body->GetSocketTransform(Bone);
		return T.GetLocation() + T.GetUnitAxis(EAxis::X) * ShovelPalmReach;
	};
	const FVector Main = Fist(ShovelHandSocket);
	if (bShovelAimAtDig)
	{
		// The dig clip swings the fists apart, so a shaft laid between them sticks out sideways. Instead the blade always
		// points from the working fist into the hole: it reads as driving the spade into the earth, and her body hides it.
		const FVector Ground = DigSpot - FVector(0.0f, 0.0f, GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
		FVector Down = Ground - Main;
		if (Down.SizeSquared() > 25.0f)
		{
			Down.Normalize();
			// The fist closes on the top of the handle: tip = fist + shaft length (mesh bounds along +Z) less the inset.
			const UStaticMesh* SM = Shovel->GetStaticMesh();
			const float Len = SM ? SM->GetBoundingBox().Max.Z * Shovel->GetComponentScale().Z : ShovelGripHeight;
			const FVector Tip = Main + Down * FMath::Max(Len - ShovelHandleInset, 10.0f);
			Shovel->SetWorldLocationAndRotation(Tip, FRotationMatrix::MakeFromZX(-Down, GetActorRightVector()).Rotator());
		}
		return;
	}
	const FVector Other = Fist(ShovelSecondHandSocket);
	FVector Axis = bShovelBladeBeyondMainHand ? (Main - Other) : (Other - Main);
	if (Axis.SizeSquared() < 25.0f)
	{
		return; // fists together: keep the one-hand pose from AttachShovel
	}
	Axis.Normalize();
	const FVector Lead = bShovelBladeBeyondMainHand ? Main : Other;
	// Mesh pivot is the blade tip, shaft up local +Z: the tip sits ShovelGripHeight beyond the leading fist.
	const FVector Tip = Lead + Axis * ShovelGripHeight;
	const FRotator Rot = FRotationMatrix::MakeFromZX(-Axis, GetActorRightVector()).Rotator();
	Shovel->SetWorldLocationAndRotation(Tip, Rot);
}

bool AUMDDefender::UMD_IsBusy() const
{
	return BusyLeft > 0.0f || bDigging || KnockdownLeft > 0.0f;
}

AActor* AUMDDefender::UMD_GetBowlInReach() const
{
	IUMDMatchInfo* M = UMD::Match(this);
	const UUMDRoundConfig* C = Cfg();
	if (!M || !C)
	{
		return nullptr;
	}
	TArray<AActor*> Bowls;
	M->UMD_GetBowls(Bowls);
	AActor* Best = nullptr;
	float BestD = C->BowlPickupRadius;
	for (AActor* B : Bowls)
	{
		const IUMDBowlSensor* W = Cast<IUMDBowlSensor>(B);
		if (!W || W->UMD_IsLifting())
		{
			continue;
		}
		const float D = FVector::Dist2D(B->GetActorLocation(), GetActorLocation());
		if (D < BestD)
		{
			BestD = D;
			Best = B;
		}
	}
	return Best;
}

bool AUMDDefender::UMD_UseBowl()
{
	IUMDMatchInfo* M = UMD::Match(this);
	const UUMDRoundConfig* C = Cfg();
	UUMDEventHub* Hub = UMD::Hub(this);
	if (!M || !C || UMD_IsBusy() || M->UMD_GetState() != EUMDState::Active)
	{
		return false;
	}
	UUMDHumanAnimInstance* A = Anim();
	if (AActor* Near = UMD_GetBowlInReach())
	{
		if (IUMDBowlSensor* W = Cast<IUMDBowlSensor>(Near))
		{
			W->UMD_Lift();
			++BowlsInHand;
			BusyLeft = FMath::Max(C->BowlHandleSeconds, BowlKneelSeconds);
			GetCharacterMovement()->StopMovementImmediately();
			if (A && BowlClip) { A->PlayAction(BowlClip, false, BowlClipRate, -1.0f, false); }
			if (Hub) { Hub->OnBowlLifted.Broadcast(Near->GetActorLocation(), BowlsInHand); }
			return true;
		}
	}
	if (BowlsInHand <= 0)
	{
		if (Hub) { Hub->OnPrompt.Broadcast(UMD::PromptNoBowls); }
		return false;
	}
	FVector Spot = GetActorLocation() + GetActorForwardVector() * C->BowlPlaceForward;
	Spot.Z = 0.0f;
	TArray<AActor*> Bowls;
	M->UMD_GetBowls(Bowls);
	for (AActor* B : Bowls)
	{
		if (FVector::Dist2D(B->GetActorLocation(), Spot) < C->BowlMinSpacing)
		{
			if (Hub) { Hub->OnPrompt.Broadcast(UMD::PromptTooClose); }
			return false;
		}
	}
	TArray<FUMDHoleInfo> Holes;
	M->UMD_GetHoles(Holes);
	auto Clear = [&Holes](const FVector& P)
	{
		for (const FUMDHoleInfo& H : Holes) { if (FVector::Dist2D(H.Location, P) < H.Radius + 40.0f) { return false; } }
		return true;
	};
	if (!Clear(Spot))
	{
		// Try behind, to each side, then at her feet; every fallback is re-checked (a bowl once landed on a prop's
		// non-colliding rim: glitch log support-gap, 2026-11-11).
		const FVector Me(GetActorLocation().X, GetActorLocation().Y, 0.0f), F = GetActorForwardVector(), R = GetActorRightVector();
		const float D = C->BowlPlaceForward;
		for (const FVector& Cand : { Me - F * D, Me + R * D, Me - R * D, Me })
		{
			Spot = Cand;
			if (Clear(Cand)) { break; }
		}
	}
	if (!M->UMD_IsInsideCourtyard(Spot, 40.0f))
	{
		Spot = GetActorLocation();
		Spot.Z = 0.0f;
	}
	// Kneel first; the bowl appears when her hands reach the ground (FinishBowlSetDown).
	--BowlsInHand;
	BusyLeft = FMath::Max(C->BowlHandleSeconds, BowlKneelSeconds);
	bBowlPending = true;
	BowlPendingLeft = BowlTouchSeconds;
	BowlPendingSpot = Spot;
	GetCharacterMovement()->StopMovementImmediately();
	if (A && BowlClip) { A->PlayAction(BowlClip, false, BowlClipRate, -1.0f, false); }
	return true;
}

void AUMDDefender::FinishBowlSetDown()
{
	bBowlPending = false;
	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (GetWorld()->SpawnActor<AUMDWaterBowl>(AUMDWaterBowl::StaticClass(), FTransform(FRotator(0, GetActorRotation().Yaw, 0), BowlPendingSpot), P))
	{
		if (UUMDEventHub* Hub = UMD::Hub(this)) { Hub->OnBowlPlaced.Broadcast(BowlPendingSpot, BowlsInHand); }
	}
	else
	{
		++BowlsInHand;
	}
}

bool AUMDDefender::UMD_StartDig()
{
	IUMDMatchInfo* M = UMD::Match(this);
	const UUMDRoundConfig* C = Cfg();
	if (!M || !C || UMD_IsBusy() || M->UMD_GetState() != EUMDState::Active)
	{
		return false;
	}
	bDigging = true;
	DigAge = 0.0f;
	StrokesDone = 0;
	// Face away from the camera so her back covers the stroke; the hole goes where she will face.
	DigYaw = (Controller ? Controller->GetControlRotation().Yaw : GetActorRotation().Yaw) + DigYawOffset;
	DigSpot = GetActorLocation() + FRotator(0.0f, DigYaw, 0.0f).Vector() * 45.0f;
	DigSpot.Z = 0.0f;
	GetCharacterMovement()->StopMovementImmediately();
	AttachShovel(true);
	if (UUMDHumanAnimInstance* A = Anim())
	{
		if (DigClip) { A->PlayAction(DigClip, true, DigClipRate); }
	}
	if (UUMDEventHub* Hub = UMD::Hub(this))
	{
		Hub->OnDigStarted.Broadcast(DigSpot);
	}
	return true;
}

float AUMDDefender::UMD_GetDigProgress() const
{
	const UUMDRoundConfig* C = Cfg();
	return bDigging && C ? FMath::Clamp(DigAge / FMath::Max(C->DigSeconds, 0.1f), 0.0f, 1.0f) : 0.0f;
}

void AUMDDefender::FinishDig()
{
	bDigging = false;
	AttachShovel(false);
	if (UUMDHumanAnimInstance* A = Anim())
	{
		A->StopAction();
	}
	IUMDMatchInfo* M = UMD::Match(this);
	if (M && M->UMD_GetState() == EUMDState::Active)
	{
		const bool bHit = M->UMD_ResolveDig(DigSpot);
		if (bHit)
		{
			// The ground gives way under the spade: she flinches and staggers back on her feet as the rim spreads.
			FVector Away = GetActorLocation() - DigSpot;
			Away.Z = 0.0f;
			StaggerDir = Away.IsNearlyZero() ? -GetActorForwardVector() : Away.GetSafeNormal();
			StaggerAge = 0.0f;
			GetCharacterMovement()->StopMovementImmediately();
			BusyLeft = CaveInStepSeconds + 0.1f;
			if (UUMDHumanAnimInstance* A = Anim())
			{
				if (HitClip) { A->PlayAction(HitClip, false, CaveInFlinchRate); }
			}
		}
	}
}

void AUMDDefender::UMD_Knockdown(const FVector& From)
{
	if (bDigging)
	{
		bDigging = false;
		AttachShovel(false);
	}
	const UUMDRoundConfig* C = Cfg();
	KnockdownLeft = C ? C->KnockdownSeconds : 1.2f;
	FVector Away = GetActorLocation() - From;
	Away.Z = 0.0f;
	Away = Away.IsNearlyZero() ? -GetActorForwardVector() : Away.GetSafeNormal();
	LaunchCharacter(Away * 380.0f + FVector(0, 0, 180.0f), true, true);
	if (UUMDHumanAnimInstance* A = Anim())
	{
		if (HitClip) { A->PlayAction(HitClip, false, 1.0f); }
	}
}

void AUMDDefender::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UpdateHeroLights();
	const UUMDRoundConfig* C = Cfg();
	BusyLeft = FMath::Max(0.0f, BusyLeft - DeltaSeconds);
	if (bBowlPending)
	{
		BowlPendingLeft -= DeltaSeconds;
		if (!UMD::IsPlaying(this)) { bBowlPending = false; ++BowlsInHand; }
		else if (BowlPendingLeft <= 0.0f) { FinishBowlSetDown(); }
	}
	if (KnockdownLeft > 0.0f)
	{
		KnockdownLeft = FMath::Max(0.0f, KnockdownLeft - DeltaSeconds);
		if (KnockdownLeft <= 0.0f)
		{
			if (UUMDHumanAnimInstance* A = Anim()) { A->StopAction(); }
		}
	}
	UUMDHumanAnimInstance* A = Anim();
	if (StaggerAge >= 0.0f)
	{
		// Eased-out ground slide: fast first step, settling to a stop. Swept so walls and the keep still block.
		const float Dur = FMath::Max(CaveInStepSeconds, 0.05f);
		const float T0 = FMath::Clamp(StaggerAge / Dur, 0.0f, 1.0f);
		StaggerAge += DeltaSeconds;
		const float T1 = FMath::Clamp(StaggerAge / Dur, 0.0f, 1.0f);
		auto Ease = [](float T) { return 1.0f - FMath::Square(1.0f - T); };
		AddActorWorldOffset(StaggerDir * CaveInStepBack * (Ease(T1) - Ease(T0)), true);
		if (T1 >= 1.0f || !UMD::IsPlaying(this))
		{
			StaggerAge = -1.0f;
			if (A && KnockdownLeft <= 0.0f && A->IsPlayingAction(HitClip)) { A->StopAction(); }
		}
	}
	if (A && !bDigging && KnockdownLeft <= 0.0f && BusyLeft <= 0.0f && A->IsPlayingAction(BowlClip))
	{
		A->StopAction();
	}

	CameraBoom->SocketOffset = FMath::VInterpTo(CameraBoom->SocketOffset, bDigging ? DigCameraSocketOffset : CameraSocketOffset, DeltaSeconds, DigCameraBlendSpeed);
	if (bDigging && C)
	{
		SetActorRotation(FMath::RInterpTo(GetActorRotation(), FRotator(0.0f, DigYaw, 0.0f), DeltaSeconds, DigTurnSpeed));
		DigAge += DeltaSeconds;
		const int32 StrokesDue = FMath::Min(C->DigStrokes, FMath::FloorToInt(DigAge / (C->DigSeconds / FMath::Max(C->DigStrokes, 1)) + (1.0f - DigImpactFraction)));
		while (StrokesDone < StrokesDue)
		{
			++StrokesDone;
			AUMDEffectActor::Spawn(GetWorld(), EUMDEffect::DigDirt, DigSpot + FVector(0, 0, 8), 0.8f + 0.1f * StrokesDone, StrokesDone * 31);
			if (UUMDEventHub* Hub = UMD::Hub(this)) { Hub->OnDigStroke.Broadcast(DigSpot); }
		}
		if (DigAge >= C->DigSeconds)
		{
			FinishDig();
		}
	}
	if (!UMD::IsPlaying(this) && bDigging)
	{
		bDigging = false;
		AttachShovel(false);
		if (A) { A->StopAction(); }
	}

	if (A)
	{
		A->GroundSpeed = GetVelocity().Size2D();
	}

	// Footsteps: soft scuffs (the bowls hear them too).
	const FVector Pos = GetActorLocation();
	if (GetCharacterMovement()->IsMovingOnGround())
	{
		StepAccum += FVector::Dist2D(Pos, LastPos);
		if (StepAccum >= StepDistance)
		{
			StepAccum = 0.0f;
			UMDSynth::Play(this, StepSound, StepVolume);
			AUMDEffectActor::Spawn(GetWorld(), EUMDEffect::Footstep, FVector(Pos.X, Pos.Y, 2.0f), 1.0f, FMath::RoundToInt(Pos.X + Pos.Y));
		}
	}
	LastPos = Pos;
}

void AUMDDefender::FellOutOfWorld(const UDamageType& DmgType)
{
	// Never lost to the void: back to the courtyard start with no momentum (Pillar 1).
	const UUMDRoundConfig* C = Cfg();
	SetActorLocation(C ? C->PlayerStart : FVector(0, -1400, 100), false, nullptr, ETeleportType::ResetPhysics);
	GetCharacterMovement()->StopMovementImmediately();
	UE_LOG(LogUMD, Warning, TEXT("[UMD] Defender fell below KillZ - returned to the start."));
}
