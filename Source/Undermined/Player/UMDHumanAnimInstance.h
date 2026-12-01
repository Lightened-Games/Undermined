// Undermined. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimInstanceProxy.h"
#include "UMDHumanAnimInstance.generated.h"

class UAnimSequence;

/** Worker-thread side: idle / walk / jog on a shared phase, an upper-body carry overlay, a full-body action clip. */
struct FUMDHumanAnimProxy : public FAnimInstanceProxy
{
	FUMDHumanAnimProxy() = default;
	explicit FUMDHumanAnimProxy(UAnimInstance* InInstance) : FAnimInstanceProxy(InInstance) {}

	virtual void PreUpdate(UAnimInstance* InAnimInstance, float DeltaSeconds) override;
	virtual void Update(float DeltaSeconds) override;
	virtual bool Evaluate(FPoseContext& Output) override;

private:
	void SampleInto(const UAnimSequence* Sequence, double Time, bool bLoop, FPoseContext& Pose) const;
	void CacheRoot(const UAnimSequence* Sequence);
	/** Ground speed of a clip: its root travel per second for in-place-able mocap, else Fallback. */
	float ClipSpeed(const UAnimSequence* Sequence, float Fallback) const;

	void HangBones(FPoseContext& Output) const;
	TArray<FName> HangBoneNames;
	float FloorKneeClear = 4.0f;
	float FloorMaxLift = 40.0f;
	float HangWeight = 0.0f;

	struct FRootInfo { FVector Start = FVector::ZeroVector; FVector End = FVector::ZeroVector; float Length = 1.0f; bool bZeroRoot = false; };
	TMap<const UAnimSequence*, FRootInfo> Roots;
	bool bGroundRoot = false;
	FName RootPelvisBone;

	TObjectPtr<const UAnimSequence> Idle = nullptr;
	TObjectPtr<const UAnimSequence> Walk = nullptr;
	TObjectPtr<const UAnimSequence> Run = nullptr;
	TObjectPtr<const UAnimSequence> Jog = nullptr;
	TObjectPtr<const UAnimSequence> Carry = nullptr;
	TObjectPtr<const UAnimSequence> Action = nullptr;
	float WalkAnimSpeed = 160.0f;
	float RunAnimSpeed = 420.0f;
	float JogAnimSpeed = 265.0f;
	float WalkStartSpeed = 40.0f;
	float JogCrossfadeSpeed = 170.0f;
	float SprintCrossfadeSpeed = 320.0f;
	float CrossfadeHalfWidth = 35.0f;
	float SpeedSmoothingTime = 0.1f;
	float JogMinPlayRate = 0.9f;
	float GaitSink = 10.0f;
	float GaitBounceKeep = 0.5f;
	float GaitPelvisMeanZ = 85.7f;
	float SmoothedSpeed = 0.0f;
	float WIdle = 1.0f, WWalk = 0.0f, WJog = 0.0f, WRun = 0.0f;
	float MinPlayRate = 0.5f;
	float MaxPlayRate = 1.6f;
	float GroundSpeed = 0.0f;
	float CarryTarget = 0.0f;
	float CarryTime = 0.0f;
	float ActionTarget = 0.0f;
	float ActionBlendSpeed = 8.0f;
	float MaxStandingToeOut = 0.0f;
	float ActionRate = 1.0f;
	float ActionHoldAt = -1.0f;
	bool bActionLoops = true;
	bool bActionUpperOnly = false;
	uint32 ActionSerial = 0;
	FName UpperRoot;

	double IdleTime = 0.0;
	double MovePhase = 0.0;
	double ActionTime = 0.0;
	float ActionWeight = 0.0f;
	float CarryWeight = 0.0f;
	uint32 SeenSerial = 0;
};

/**
 * Speed-driven locomotion with no AnimBlueprint (P38). The owner sets GroundSpeed and bCarrying each frame;
 * PlayAction layers a clip (wrench work, hit, victory, defeat) over the whole body or only the upper body.
 * Clips are the Quaternius UAL set (CC0) on the Universal Base Character rig.
 */
UCLASS(Transient)
class UNDERMINED_API UUMDHumanAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

	friend struct FUMDHumanAnimProxy;

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Animation") TObjectPtr<UAnimSequence> IdleAnim;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Animation") TObjectPtr<UAnimSequence> WalkAnim;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Animation") TObjectPtr<UAnimSequence> RunAnim;
	/** Rocketbox (PocketSand recipe): native mocap carries forward travel on the root (removed, and used as the clip's
	 *  measured speed); retargeted UAL clips carry a ~90 cm root bind height (zeroed). Off for the UAL rig. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rig") bool bGroundRoot = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rig") FName RootPelvisBone = TEXT("Bip01-Pelvis");
	/** Unsimulated cloth bones (cape) kept hanging near their bind-pose mesh-space rotation by HangWeight (0 = rigid). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rig") TArray<FName> HangBoneNames;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rig") float HangWeight = 0.0f;
	/** Full-body actions (the dig kneel) never put a foot below its standing height or a knee below FloorKneeClear cm: the
	 *  hips lift by the deepest dip, at most FloorMaxLift cm (0 = off). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float FloorKneeClear = 4.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float FloorMaxLift = 40.0f;
	/** Optional middle gait. When set, locomotion runs idle / walk / jog / run(sprint) one clip at a time with short
	 *  crossfades at the speeds below (PlazaDuty gait, C3); without it the old walk-run blend is used (sentries). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Animation") TObjectPtr<UAnimSequence> JogAnim;
	/** Upper-body pose held while carrying a part (sampled at CarryPoseTime). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Animation") TObjectPtr<UAnimSequence> CarryAnim;

	/** Measured ground speeds of the walk / run clips (cm/s) so feet don't slide. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float WalkAnimSpeed = 160.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float RunAnimSpeed = 420.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float JogAnimSpeed = 265.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float WalkStartSpeed = 40.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float JogCrossfadeSpeed = 170.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float SprintCrossfadeSpeed = 320.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float CrossfadeHalfWidth = 35.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float SpeedSmoothingTime = 0.04f; // just de-jitters; 0.1 lagged the legs
	/** Jog / run never play slower than this: a slow jog cadence reads as slow motion. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float JogMinPlayRate = 0.9f;
	/** Jog / run grounding: the UAL jog floats (lowest foot ~17 cm up on average, hips bounce 71-96 cm). A smooth fix:
	 *  sink the hips GaitSink cm and keep only GaitBounceKeep of their bounce about GaitPelvisMeanZ (probe_clips.py).
	 *  (A per-frame pull to the lower foot jolted each time the lower foot swapped: "not smooth", user 2026-11-11.) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float GaitSink = 10.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float GaitBounceKeep = 0.5f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float GaitPelvisMeanZ = 85.7f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float MinPlayRate = 0.5f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float MaxPlayRate = 1.6f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float ActionBlendSpeed = 8.0f;
	/** Standing toe-out cap in degrees (0 = off). Provisional: PlazaDuty guard stands at 11/21 deg (C3, D5-B). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float MaxStandingToeOut = 14.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float CarryPoseTime = 0.3f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rig") FName UpperBodyRoot = TEXT("spine_02");

	UPROPERTY(Transient, BlueprintReadWrite, Category = "State") float GroundSpeed = 0.0f;
	UPROPERTY(Transient, BlueprintReadWrite, Category = "State") bool bCarrying = false;

	/** HoldAt >= 0 freezes a non-looping clip at that time. bUpperOnly layers it from UpperBodyRoot up. */
	void PlayAction(UAnimSequence* Clip, bool bLoop, float Rate = 1.0f, float HoldAt = -1.0f, bool bUpperOnly = false);
	void StopAction();
	bool IsPlayingAction(const UAnimSequence* Clip) const { return ActionAnim == Clip && ActionTarget > 0.0f; }

protected:
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
	virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy) override;

private:
	UPROPERTY(Transient) TObjectPtr<UAnimSequence> ActionAnim;
	float ActionTarget = 0.0f;
	float ActionRate = 1.0f;
	float ActionHoldAt = -1.0f;
	bool bActionLoops = true;
	bool bActionUpperOnly = false;
	uint32 ActionSerial = 0;
};
