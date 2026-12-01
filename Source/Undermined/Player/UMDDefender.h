// Undermined - the castle defender. A hidden Quaternius UAL body drives the pose; the Ranger outfit parts and a base
// character head (all CC0, one rig) follow it. Carries five bowls of water and a spade: E sets a bowl down / lifts the
// nearest one, Space digs straight down for four seconds.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Core/UMDInterfaces.h"
#include "UMDDefender.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UProceduralMeshComponent;
class UUMDHumanAnimInstance;
class UAnimSequence;

UCLASS()
class UNDERMINED_API AUMDDefender : public ACharacter, public IUMDDefenderControls
{
	GENERATED_BODY()

public:
	AUMDDefender();

	virtual void PostInitializeComponents() override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	// IUMDDefenderControls
	virtual bool UMD_UseBowl() override;
	virtual bool UMD_StartDig() override;
	virtual bool UMD_IsBusy() const override;
	virtual bool UMD_IsDigging() const override { return bDigging; }
	virtual float UMD_GetDigProgress() const override;
	virtual int32 UMD_GetBowlsInHand() const override { return BowlsInHand; }
	virtual AActor* UMD_GetBowlInReach() const override;
	virtual void UMD_Knockdown(const FVector& From) override;
	virtual bool UMD_IsKnockedDown() const override { return KnockdownLeft > 0.0f; }
	virtual float UMD_GetMoveSpeed() const override { return GetVelocity().Size2D(); }
	virtual void UMD_ReturnBowl() override { ++BowlsInHand; }
	virtual void FellOutOfWorld(const class UDamageType& DmgType) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float WalkSpeed = 540.0f; // top speed: the jog at ~1.25x, ~2.7 steps/s (450 felt sluggish / "laggy"; user 2026-11-11)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float MoveAcceleration = 3200.0f; // snappy starts (engine default 2048)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float MoveBraking = 3200.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float TurnRate = 600.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float CameraArmLength = 430.0f;
	/** Over-the-shoulder offset (Y right, Z up) of the camera boom socket. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") FVector CameraSocketOffset = FVector(0.0f, 55.0f, 70.0f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float CameraLagSpeed = 12.0f; // tighter follow (7 trailed her; "laggy", user 2026-11-11)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float CameraFOV = 68.0f;
	/** Measured clip speeds (cm/s) so the feet don't slide (P38). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float WalkAnimSpeed = 100.0f; // ball-stance measured Walk_Loop 99 cm/s
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float RunAnimSpeed = 690.0f; // Sprint_Loop cadence reference (ball-stance ~900 cm/s); only used above SprintCrossfadeSpeed
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float JogAnimSpeed = 432.0f; // cadence reference: 540 cm/s plays the jog at 1.25x (ball-stance speed ~590 at 1x)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float JogCrossfadeSpeed = 150.0f;
	/** The all-out sprint pose is off by default (above top speed); lower this to use it. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float SprintCrossfadeSpeed = 10000.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float JogMinPlayRate = 0.9f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") FString JogClipName = TEXT("Jog_Fwd_Loop");
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") FString RunClipName = TEXT("Sprint_Loop");
	/** Hero-only lights (lighting channel 1) so she separates from the dark courtyard (reviewer, 2026-11-11). Key from the camera side, cool rim from behind. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float HeroKeyCandela = 6.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") FLinearColor HeroKeyColour = FLinearColor(1.0f, 0.86f, 0.7f);
	/** Key position relative to the character in camera space (X toward the camera, Y camera right, Z up). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") FVector HeroKeyOffset = FVector(170.0f, 90.0f, 150.0f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float HeroRimCandela = 14.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") FLinearColor HeroRimColour = FLinearColor(0.62f, 0.78f, 1.0f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") FVector HeroRimOffset = FVector(-140.0f, -60.0f, 170.0f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float HeroLightRadius = 420.0f;
	/** Dig strokes loop the UAL bend-down clip with the spade blade-down in the right hand (a stab into the ground). */
	/** Dig strokes: UAL2 TreeChopping_Loop (CC0), a two-handed overhead strike driving the spade into the ground; one clip cycle per stroke. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") FString DigClipName = TEXT("Fixing_Kneeling"); // kneels and works the ground: hands hidden by her body (user, 2026-11-11: chopping looked bad)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float DigClipRate = 1.0f;
	/** Fraction of each stroke when the blade bites the ground (dirt + thud fire here). Provisional. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float DigImpactFraction = 0.2f;
	/** Bowl set-down / lift: the UAL kneel (Fixing_Kneeling), sped up, full body (movement is locked meanwhile). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") FString BowlClipName = TEXT("Fixing_Kneeling");
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float BowlClipRate = 4.2f;
	/** How long a set-down or lift keeps her kneeling, s (provisional). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float BowlKneelSeconds = 1.2f;
	/** When the bowl touches the ground inside the kneel, s. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float BowlTouchSeconds = 0.25f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float StepDistance = 150.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float StepVolume = 0.35f;
	/** Cave-in: a grounded flinch-and-stagger back from the opening sinkhole (no launch; user, 2026-11-11: the push "looks weird"). cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float CaveInStepBack = 200.0f;
	/** How long the stagger lasts, s (eased out, roughly paced with the hole's 0.7 s opening). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float CaveInStepSeconds = 0.6f;
	/** Rate of the Hit_Chest flinch played during the stagger. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float CaveInFlinchRate = 1.3f;
	/** While digging she turns her back to the camera and the boom centres behind her, so her body hides the hands and
	 *  the stroke (user, 2026-11-11: "cover it with body so bad hand movement isn't visible"). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") FVector DigCameraSocketOffset = FVector(0.0f, 30.0f, 20.0f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float DigTurnSpeed = 14.0f;
	/** Extra turn while digging so the spade, which swings out on her left, stays behind her torso. deg (+30 showed more of it). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float DigYawOffset = -30.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float DigCameraBlendSpeed = 5.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") FName ShovelHandSocket = TEXT("hand_r");
	/** While digging the shaft is laid through both fists every frame (it hung loose off one hand; user, 2026-11-11). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") bool bShovelTwoHanded = true;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") FName ShovelSecondHandSocket = TEXT("hand_l");
	/** From the wrist bone to the middle of the fist, along the hand bone, cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float ShovelPalmReach = 8.0f;
	/** Flip which fist is nearer the blade if the stroke drives the handle into the ground. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") bool bShovelBladeBeyondMainHand = true;
	/** While digging, point the blade from the working fist into the hole (true) or lay the shaft through both fists (false). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") bool bShovelAimAtDig = true;
	/** Whether the spade is drawn during the dig stroke at all. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") bool bShowShovelWhileDigging = false;
	/** How far below the top of the handle the working fist closes (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float ShovelHandleInset = 7.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") FVector ShovelHandOffset = FVector(0.0f, 0.0f, 0.0f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") FRotator ShovelHandRotation = FRotator(0.0f, 0.0f, 90.0f);
	/** Where the fist holds the shaft, cm up from the blade tip (the mesh pivot). 0 held it by the blade (user, 2026-11-11). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float ShovelGripHeight = 70.0f;
	/** The spade is drawn smaller while slung on the back so it reads as a short tool, not a pole (user, 2026-11-11). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float ShovelBackScale = 0.7f;
	/** Off: the spade is hidden when not digging (user, 2026-11-11: "just remove this thing for normal visual"). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") bool bShowShovelOnBack = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") FName ShovelBackSocket = TEXT("spine_03");
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") FVector ShovelBackOffset = FVector(-8.0f, -25.0f, 0.0f);
	/** Diagonal carry, grip over the right shoulder; at 25 deg the handle went through the hood (user, 2026-11-11). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") FRotator ShovelBackRotation = FRotator(0.0f, 0.0f, 55.0f);

	/** Microsoft Rocketbox heroine (MIT) on Rocketbox mocap, like ScrewLoose / PocketSand (user 2026-11-11). Off = the UAL outfit. */
	// User 2026-11-11, after trying Rocketbox and the Dark Witch: "older looked better switch back" -> the original UAL outfit.
	UPROPERTY(EditAnywhere, Category = "Look") bool bRocketboxHero = false;
	/** The skinned heroine. Now the Stylized Dark Witch (Hawtor Studio, CC-BY; user's Fab pick 2026-11-11) on Rocketbox mocap
	 *  retargeted to her Rigify DEF bones (build_content.py stage_witch). Rocketbox Female_Adult_09: clear HeroClipPrefix and
	 *  use the Bip01-* bones below. */
	UPROPERTY(EditAnywhere, Category = "Look") TSoftObjectPtr<USkeletalMesh> RocketboxMesh = TSoftObjectPtr<USkeletalMesh>(FSoftObjectPath(TEXT("/Game/Undermined/Characters/Witch/SK_Witch.SK_Witch")));
	UPROPERTY(EditAnywhere, Category = "Look") FString RocketboxClipDir = TEXT("/Game/Undermined/Characters/Witch/Anims");
	UPROPERTY(EditAnywhere, Category = "Look") FString HeroClipPrefix = TEXT("W_");
	UPROPERTY(EditAnywhere, Category = "Rig") FName HeroPelvisBone = TEXT("DEF-spine");
	UPROPERTY(EditAnywhere, Category = "Rig") FName HeroUpperBodyRoot = TEXT("DEF-spine_001");
	/** stage_witch reparents the Rigify limbs onto the DEF spine and renames them *_W ('-' becomes '_'). */
	UPROPERTY(EditAnywhere, Category = "Rig") FName HeroRightHand = TEXT("DEF_hand_R_W");
	UPROPERTY(EditAnywhere, Category = "Rig") FName HeroLeftHand = TEXT("DEF_hand_L_W");
	UPROPERTY(EditAnywhere, Category = "Rig") FName HeroBackBone = TEXT("DEF-spine_003");
	/** The witch's cape has no cloth sim: its top bone hangs toward the bind pose by HeroCapeHang (0 = rigid with the back). */
	UPROPERTY(EditAnywhere, Category = "Rig") TArray<FName> HeroCapeBones = { TEXT("Cape1_W") };
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float HeroCapeHang = 0.8f;
	/** Rocketbox locomotion: speeds come from each clip's own root travel (no foot slide). Crossfades as PlazaDuty. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") FString RBIdleClip = TEXT("RBM_Idle");
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") FString RBWalkClip = TEXT("RBM_Walk");
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") FString RBJogClip = TEXT("RBM_Run_Slow");
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") FString RBRunClip = TEXT("RBM_Run");
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float RBJogCrossfadeSpeed = 215.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float RBSprintCrossfadeSpeed = 450.0f;
	UPROPERTY(EditAnywhere, Category = "Look") FString ClipPrefix = TEXT("/Game/Undermined/Characters/UAL/UAL1_Standard/SkeletalMeshes/UAL1_Standard");
	/** Second library (UAL2, same rig): searched when a clip is not in ClipPrefix. */
	UPROPERTY(EditAnywhere, Category = "Look") FString ClipPrefix2 = TEXT("/Game/Undermined/Characters/UAL2/UAL2_Standard/SkeletalMeshes/UAL2_Standard");
	UPROPERTY(EditAnywhere, Category = "Look") TSoftObjectPtr<USkeletalMesh> DriverMesh;
	UPROPERTY(EditAnywhere, Category = "Look") TArray<TSoftObjectPtr<USkeletalMesh>> OutfitParts;
	UPROPERTY(EditAnywhere, Category = "Look") TSoftObjectPtr<UMaterialInterface> ClothMaterial;
	UPROPERTY(EditAnywhere, Category = "Look") TSoftObjectPtr<UMaterialInterface> SkinMaterial;
	UPROPERTY(EditAnywhere, Category = "Look") TSoftObjectPtr<UMaterialInterface> LeatherMaterial;
	UPROPERTY(EditAnywhere, Category = "Look") TSoftObjectPtr<UMaterialInterface> HairMaterial;

private:
	UAnimSequence* Clip(const TCHAR* Name) const;
	UUMDHumanAnimInstance* Anim() const;
	void BuildShovel();
	void AttachShovel(bool bInHand);
	void UpdateShovelGrip();
	void FinishDig();
	const class UUMDRoundConfig* Cfg() const;

	UPROPERTY(VisibleAnywhere) TObjectPtr<USpringArmComponent> CameraBoom;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UCameraComponent> FollowCamera;
	UPROPERTY(VisibleAnywhere) TObjectPtr<class UStaticMeshComponent> Shovel;
	UPROPERTY(Transient) TArray<TObjectPtr<USkeletalMeshComponent>> Parts;
	UPROPERTY(VisibleAnywhere) TObjectPtr<class UPointLightComponent> HeroKey;
	UPROPERTY(VisibleAnywhere) TObjectPtr<class UPointLightComponent> HeroRim;
	void UpdateHeroLights();
	UPROPERTY(Transient) TObjectPtr<UAnimSequence> DigClip;
	UPROPERTY(Transient) TObjectPtr<UAnimSequence> BowlClip;
	UPROPERTY(Transient) TObjectPtr<UAnimSequence> HitClip;

	int32 BowlsInHand = 5;
	float BusyLeft = 0.0f;
	float KnockdownLeft = 0.0f;
	/** Cave-in stagger in progress. */
	float StaggerAge = -1.0f;
	FVector StaggerDir = FVector::ZeroVector;
	bool bDigging = false;
	float DigAge = 0.0f;
	int32 StrokesDone = 0;
	FVector DigSpot = FVector::ZeroVector;
	float DigYaw = 0.0f;
	/** Set-down waiting for the kneel to reach the ground. */
	bool bBowlPending = false;
	float BowlPendingLeft = 0.0f;
	FVector BowlPendingSpot = FVector::ZeroVector;
	void FinishBowlSetDown();
	float StepAccum = 0.0f;
	FVector LastPos = FVector::ZeroVector;
	TArray<float> StepSound;
};
