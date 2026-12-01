// Undermined. All Rights Reserved.

#include "Player/UMDHumanAnimInstance.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimationPoseData.h"
#include "AnimationRuntime.h"
#include "BonePose.h"

void UUMDHumanAnimInstance::PlayAction(UAnimSequence* Clip, bool bLoop, float Rate, float HoldAt, bool bUpperOnly)
{
	if (Clip != ActionAnim || ActionTarget < 1.0f || !bLoop)
	{
		++ActionSerial;
	}
	ActionAnim = Clip;
	bActionLoops = bLoop;
	ActionRate = Rate;
	ActionHoldAt = HoldAt;
	bActionUpperOnly = bUpperOnly;
	ActionTarget = Clip ? 1.0f : 0.0f;
}

void UUMDHumanAnimInstance::StopAction()
{
	ActionTarget = 0.0f;
}

FAnimInstanceProxy* UUMDHumanAnimInstance::CreateAnimInstanceProxy()
{
	return new FUMDHumanAnimProxy(this);
}

void UUMDHumanAnimInstance::DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy)
{
	delete InProxy;
}

void FUMDHumanAnimProxy::PreUpdate(UAnimInstance* InAnimInstance, float DeltaSeconds)
{
	FAnimInstanceProxy::PreUpdate(InAnimInstance, DeltaSeconds);
	const UUMDHumanAnimInstance* I = CastChecked<UUMDHumanAnimInstance>(InAnimInstance);
	Idle = I->IdleAnim;
	Walk = I->WalkAnim;
	Run = I->RunAnim ? I->RunAnim.Get() : I->WalkAnim.Get();
	Jog = I->JogAnim;
	JogAnimSpeed = FMath::Max(I->JogAnimSpeed, 1.0f);
	WalkStartSpeed = I->WalkStartSpeed;
	JogCrossfadeSpeed = I->JogCrossfadeSpeed;
	SprintCrossfadeSpeed = I->SprintCrossfadeSpeed;
	CrossfadeHalfWidth = FMath::Max(I->CrossfadeHalfWidth, 1.0f);
	SpeedSmoothingTime = I->SpeedSmoothingTime;
	JogMinPlayRate = I->JogMinPlayRate;
	bGroundRoot = I->bGroundRoot;
	RootPelvisBone = I->RootPelvisBone;
	HangBoneNames = I->HangBoneNames;
	FloorKneeClear = I->FloorKneeClear;
	FloorMaxLift = I->FloorMaxLift;
	HangWeight = FMath::Clamp(I->HangWeight, 0.0f, 1.0f);
	if (bGroundRoot)
	{
		const UAnimSequence* Clips[] = { Idle.Get(), Walk.Get(), Jog.Get(), Run.Get(), I->CarryAnim.Get(), I->ActionAnim.Get() };
		for (const UAnimSequence* S : Clips) { CacheRoot(S); }
	}
	GaitSink = I->GaitSink;
	GaitBounceKeep = I->GaitBounceKeep;
	GaitPelvisMeanZ = I->GaitPelvisMeanZ;
	Carry = I->CarryAnim;
	Action = I->ActionAnim;
	WalkAnimSpeed = FMath::Max(I->WalkAnimSpeed, 1.0f);
	RunAnimSpeed = FMath::Max(I->RunAnimSpeed, WalkAnimSpeed + 1.0f);
	MinPlayRate = I->MinPlayRate;
	MaxPlayRate = FMath::Max(I->MaxPlayRate, MinPlayRate);
	GroundSpeed = I->GroundSpeed;
	CarryTarget = I->bCarrying ? 1.0f : 0.0f;
	CarryTime = I->CarryPoseTime;
	ActionTarget = I->ActionTarget;
	ActionBlendSpeed = I->ActionBlendSpeed;
	ActionRate = I->ActionRate;
	ActionHoldAt = I->ActionHoldAt;
	bActionLoops = I->bActionLoops;
	bActionUpperOnly = I->bActionUpperOnly;
	ActionSerial = I->ActionSerial;
	UpperRoot = I->UpperBodyRoot;
	MaxStandingToeOut = I->MaxStandingToeOut;
}

void FUMDHumanAnimProxy::Update(float DeltaSeconds)
{
	FAnimInstanceProxy::Update(DeltaSeconds);
	if (Idle)
	{
		IdleTime = FMath::Fmod(IdleTime + DeltaSeconds, (double)FMath::Max(Idle->GetPlayLength(), KINDA_SMALL_NUMBER));
	}
	if (Jog && Walk && Run)
	{
		// PlazaDuty gait (C3): one clip at a time with a short crossfade, each at its own measured speed, so the legs never
		// scissor between two strides and the feet never skate (the old 2x skate read as slow motion; reviewer 2026-11-11).
		const float A = SpeedSmoothingTime > 0.0f ? FMath::Clamp(DeltaSeconds / SpeedSmoothingTime, 0.0f, 1.0f) : 1.0f;
		SmoothedSpeed = FMath::Lerp(SmoothedSpeed, GroundSpeed, A);
		const float S = SmoothedSpeed;
		WIdle = WWalk = WJog = WRun = 0.0f;
		if (S <= 5.0f) { WIdle = 1.0f; }
		else if (S < WalkStartSpeed) { const float T = FMath::SmoothStep(5.0f, WalkStartSpeed, S); WIdle = 1.0f - T; WWalk = T; }
		else
		{
			const float T = FMath::SmoothStep(JogCrossfadeSpeed - CrossfadeHalfWidth, JogCrossfadeSpeed + CrossfadeHalfWidth, S);
			const float T2 = FMath::SmoothStep(SprintCrossfadeSpeed - CrossfadeHalfWidth, SprintCrossfadeSpeed + CrossfadeHalfWidth, S);
			WWalk = 1.0f - T;
			WJog = T * (1.0f - T2);
			WRun = T * T2;
		}
		float Len = 0.0f, Rate = 0.0f, W = 0.0f;
		auto Add = [&](const UAnimSequence* C, float Wt, float Ref, float MinR)
		{
			if (C && Wt > 0.0f) { Len += C->GetPlayLength() * Wt; Rate += FMath::Clamp(S / Ref, MinR, MaxPlayRate) * Wt; W += Wt; }
		};
		Add(Walk, WWalk, ClipSpeed(Walk, WalkAnimSpeed), MinPlayRate);
		Add(Jog, WJog, ClipSpeed(Jog, JogAnimSpeed), JogMinPlayRate);
		Add(Run, WRun, ClipSpeed(Run, RunAnimSpeed), JogMinPlayRate);
		if (W > 0.0f)
		{
			Len /= W;
			Rate /= W;
			MovePhase = FMath::Fmod(MovePhase + DeltaSeconds * Rate / FMath::Max(Len, KINDA_SMALL_NUMBER), 1.0);
		}
	}
	else if (Walk && Run && GroundSpeed > 1.0f)
	{
		// One phase shared by walk and jog; play rate = ground speed / measured clip speed (P38).
		const float RunAlpha = FMath::Clamp((GroundSpeed - WalkAnimSpeed) / (RunAnimSpeed - WalkAnimSpeed), 0.0f, 1.0f);
		const float ClipSpeed = FMath::Lerp(WalkAnimSpeed, RunAnimSpeed, RunAlpha);
		const float PlayRate = FMath::Clamp(GroundSpeed / ClipSpeed, MinPlayRate, MaxPlayRate);
		const float Cycle = FMath::Lerp(Walk->GetPlayLength(), Run->GetPlayLength(), RunAlpha);
		MovePhase = FMath::Fmod(MovePhase + DeltaSeconds * PlayRate / FMath::Max(Cycle, KINDA_SMALL_NUMBER), 1.0);
	}
	if (SeenSerial != ActionSerial)
	{
		SeenSerial = ActionSerial;
		ActionTime = 0.0;
	}
	if (Action)
	{
		const double Len = FMath::Max(Action->GetPlayLength(), KINDA_SMALL_NUMBER);
		ActionTime += DeltaSeconds * ActionRate;
		if (bActionLoops)
		{
			ActionTime = FMath::Fmod(ActionTime, Len);
		}
		else
		{
			const double Cap = ActionHoldAt >= 0.0f ? FMath::Min((double)ActionHoldAt, Len - 0.001) : Len - 0.001;
			ActionTime = FMath::Min(ActionTime, Cap);
		}
	}
	ActionWeight = FMath::FInterpConstantTo(ActionWeight, Action ? ActionTarget : 0.0f, DeltaSeconds, ActionBlendSpeed);
	CarryWeight = FMath::FInterpConstantTo(CarryWeight, Carry ? CarryTarget : 0.0f, DeltaSeconds, 6.0f);
}

void FUMDHumanAnimProxy::CacheRoot(const UAnimSequence* Sequence)
{
	if (!Sequence || Roots.Contains(Sequence))
	{
		return;
	}
	FRootInfo Info;
	Info.Length = FMath::Max(Sequence->GetPlayLength(), KINDA_SMALL_NUMBER);
	if (const USkeleton* Skel = Sequence->GetSkeleton())
	{
		FTransform A, B, Pelvis;
		Sequence->GetBoneTransform(A, FSkeletonPoseBoneIndex(0), FAnimExtractContext(0.0), false);
		Sequence->GetBoneTransform(B, FSkeletonPoseBoneIndex(0), FAnimExtractContext(static_cast<double>(Info.Length)), false);
		Info.Start = A.GetTranslation();
		Info.End = B.GetTranslation();
		const int32 PelvisIndex = Skel->GetReferenceSkeleton().FindBoneIndex(RootPelvisBone);
		if (PelvisIndex != INDEX_NONE)
		{
			Sequence->GetBoneTransform(Pelvis, FSkeletonPoseBoneIndex(PelvisIndex), FAnimExtractContext(0.0), false);
			Info.bZeroRoot = Pelvis.GetTranslation().Size() > 40.0f; // retargeted: the pelvis carries the hip height
		}
	}
	Roots.Add(Sequence, Info);
}

float FUMDHumanAnimProxy::ClipSpeed(const UAnimSequence* Sequence, float Fallback) const
{
	const FRootInfo* Info = bGroundRoot && Sequence ? Roots.Find(Sequence) : nullptr;
	if (!Info || Info->bZeroRoot)
	{
		return Fallback;
	}
	const float Travel = FVector::Dist2D(Info->Start, Info->End) / Info->Length;
	return Travel > 10.0f ? Travel : Fallback;
}

void FUMDHumanAnimProxy::SampleInto(const UAnimSequence* Sequence, double Time, bool bLoop, FPoseContext& Pose) const
{
	FAnimationPoseData PoseData(Pose);
	Sequence->GetAnimationPose(PoseData, FAnimExtractContext(Time, false, FDeltaTimeRecord(), bLoop));
	if (!bGroundRoot || Pose.Pose.GetNumBones() == 0)
	{
		return;
	}
	const FRootInfo* Info = Roots.Find(Sequence);
	FTransform& Root = Pose.Pose[FCompactPoseBoneIndex(0)];
	if (!Info || Info->bZeroRoot)
	{
		Root.SetTranslation(FVector::ZeroVector);
		return;
	}
	// Mocap: keep the hip height, bob and sway; remove only the steady forward travel (the capsule does the moving).
	const float U = FMath::Clamp(static_cast<float>(Time) / Info->Length, 0.0f, 1.0f);
	const FVector Drift = Info->Start + (Info->End - Info->Start) * U;
	FVector T = Root.GetTranslation();
	T.X -= Drift.X;
	T.Y -= Drift.Y;
	Root.SetTranslation(T);
}

namespace
{
	/** Per compact bone: 1 for the upper-body chain (Root and its descendants). */
	void UpperMask(const FBoneContainer& Bones, FName Root, TArray<float>& Out)
	{
		const int32 Num = Bones.GetCompactPoseNumBones();
		Out.SetNumZeroed(Num);
		const FReferenceSkeleton& Ref = Bones.GetReferenceSkeleton();
		for (int32 I = 0; I < Num; ++I)
		{
			const FCompactPoseBoneIndex C(I);
			const int32 MeshIndex = Bones.MakeMeshPoseIndex(C).GetInt();
			if (Ref.GetBoneName(MeshIndex) == Root)
			{
				Out[I] = 1.0f;
				continue;
			}
			const FCompactPoseBoneIndex Parent = Bones.GetParentBoneIndex(C);
			if (Parent.GetInt() != INDEX_NONE && Out[Parent.GetInt()] > 0.0f)
			{
				Out[I] = 1.0f;
			}
		}
	}

	void BlendMasked(FPoseContext& Base, const FPoseContext& Over, const TArray<float>& Mask, float Weight)
	{
		for (FCompactPoseBoneIndex I : Base.Pose.ForEachBoneIndex())
		{
			const float W = Mask.IsValidIndex(I.GetInt()) ? Mask[I.GetInt()] * Weight : 0.0f;
			if (W <= 0.0f)
			{
				continue;
			}
			FTransform Out;
			Out.Blend(Base.Pose[I], Over.Pose[I], W);
			Base.Pose[I] = Out;
		}
	}
}

namespace
{
	/** Standing toe-out cap (C3 gait, D5-B): rotate a foot about the vertical axis until its foot->ball line turns out
	 *  at most MaxDeg from the body's forward (hip line). Children (ball) follow. Weight fades it in only when still. */
	/** Settle the run: sink the hips and soften their bounce (a smooth linear map of the clip's own pelvis curve). */
	void GroundGait(FPoseContext& Pose, float Sink, float Keep, float MeanZ, float Weight)
	{
		const FBoneContainer& B = Pose.Pose.GetBoneContainer();
		const int32 Mesh = B.GetPoseBoneIndexForBoneName(FName(TEXT("pelvis")));
		if (Mesh == INDEX_NONE) { return; }
		const FCompactPoseBoneIndex Pelvis = B.MakeCompactPoseIndex(FMeshPoseBoneIndex(Mesh));
		FCSPose<FCompactPose> CS;
		CS.InitPose(Pose.Pose);
		FTransform P = CS.GetComponentSpaceTransform(Pelvis);
		const float Z = P.GetLocation().Z;
		const float Drop = Weight * (Sink + (1.0f - Keep) * (Z - MeanZ));
		P.AddToTranslation(FVector(0.0f, 0.0f, -Drop));
		TArray<FBoneTransform> T;
		T.Add(FBoneTransform(Pelvis, P));
		CS.SafeSetCSBoneTransforms(T);
		FCSPose<FCompactPose>::ConvertComponentPosesToLocalPoses(MoveTemp(CS), Pose.Pose);
	}

	/** Keep a full-body action above the floor (user 2026-11-12: "both her feet go inside the floor when she digs"): lift the
	 *  pelvis by how far any foot / ball dips below its bind-pose height, or a knee below KneeClear, capped at MaxLift. */
	void FloorClamp(FPoseContext& Pose, float KneeClear, float MaxLift, float Weight)
	{
		const FBoneContainer& B = Pose.Pose.GetBoneContainer();
		const FReferenceSkeleton& Ref = B.GetReferenceSkeleton();
		const int32 PelvisMesh = B.GetPoseBoneIndexForBoneName(FName(TEXT("pelvis")));
		if (PelvisMesh == INDEX_NONE)
		{
			return;
		}
		FCSPose<FCompactPose> CS;
		CS.InitPose(Pose.Pose);
		float Lift = 0.0f;
		auto Check = [&](const TCHAR* Name, bool bKnee)
		{
			const int32 RefIndex = Ref.FindBoneIndex(FName(Name));
			const int32 Mesh = B.GetPoseBoneIndexForBoneName(FName(Name));
			if (RefIndex == INDEX_NONE || Mesh == INDEX_NONE)
			{
				return;
			}
			const float Floor = bKnee ? KneeClear : FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref, RefIndex).GetLocation().Z;
			const float Z = CS.GetComponentSpaceTransform(B.MakeCompactPoseIndex(FMeshPoseBoneIndex(Mesh))).GetLocation().Z;
			Lift = FMath::Max(Lift, Floor - Z);
		};
		for (const TCHAR* N : { TEXT("foot_l"), TEXT("foot_r"), TEXT("ball_l"), TEXT("ball_r") }) { Check(N, false); }
		for (const TCHAR* N : { TEXT("calf_l"), TEXT("calf_r") }) { Check(N, true); }
		Lift = FMath::Min(Lift, MaxLift) * Weight;
		if (Lift <= 0.1f)
		{
			return;
		}
		const FCompactPoseBoneIndex Pelvis = B.MakeCompactPoseIndex(FMeshPoseBoneIndex(PelvisMesh));
		FTransform P = CS.GetComponentSpaceTransform(Pelvis);
		P.AddToTranslation(FVector(0.0f, 0.0f, Lift));
		TArray<FBoneTransform> T;
		T.Add(FBoneTransform(Pelvis, P));
		CS.SafeSetCSBoneTransforms(T);
		FCSPose<FCompactPose>::ConvertComponentPosesToLocalPoses(MoveTemp(CS), Pose.Pose);
	}

	void CapToeOut(FPoseContext& Pose, float MaxDeg, float Weight)
	{
		const FBoneContainer& B = Pose.Pose.GetBoneContainer();
		auto Find = [&B](const TCHAR* Name) -> FCompactPoseBoneIndex
		{
			const int32 Mesh = B.GetPoseBoneIndexForBoneName(FName(Name));
			return Mesh == INDEX_NONE ? FCompactPoseBoneIndex(INDEX_NONE) : B.MakeCompactPoseIndex(FMeshPoseBoneIndex(Mesh));
		};
		const FCompactPoseBoneIndex ThL = Find(TEXT("thigh_l")), ThR = Find(TEXT("thigh_r"));
		const FCompactPoseBoneIndex Feet[2] = { Find(TEXT("foot_l")), Find(TEXT("foot_r")) };
		const FCompactPoseBoneIndex Balls[2] = { Find(TEXT("ball_l")), Find(TEXT("ball_r")) };
		if (ThL.GetInt() == INDEX_NONE || ThR.GetInt() == INDEX_NONE)
		{
			return;
		}
		FCSPose<FCompactPose> CS;
		CS.InitPose(Pose.Pose);
		FVector Right = CS.GetComponentSpaceTransform(ThR).GetLocation() - CS.GetComponentSpaceTransform(ThL).GetLocation();
		Right.Z = 0.0f;
		if (!Right.Normalize())
		{
			return;
		}
		const FVector Up = FVector::UpVector;
		const FVector Fwd = FVector::CrossProduct(Right, Up);
		bool bChanged = false;
		for (int32 Side = 0; Side < 2; ++Side)
		{
			if (Feet[Side].GetInt() == INDEX_NONE || Balls[Side].GetInt() == INDEX_NONE)
			{
				continue;
			}
			FTransform Foot = CS.GetComponentSpaceTransform(Feet[Side]);
			FVector Dir = CS.GetComponentSpaceTransform(Balls[Side]).GetLocation() - Foot.GetLocation();
			Dir.Z = 0.0f;
			if (!Dir.Normalize())
			{
				continue;
			}
			const float S = Side == 1 ? 1.0f : -1.0f; // toe-out turns the right foot to +Right, the left to -Right
			const float Theta = FMath::RadiansToDegrees(FMath::Atan2(FVector::DotProduct(Dir, Right), FVector::DotProduct(Dir, Fwd)));
			const float Excess = S * Theta - MaxDeg;
			if (Excess <= 0.0f)
			{
				continue;
			}
			Foot.SetRotation(FQuat(Up, FMath::DegreesToRadians(-S * Excess * Weight)) * Foot.GetRotation());
			TArray<FBoneTransform> T;
			T.Add(FBoneTransform(Feet[Side], Foot));
			CS.SafeSetCSBoneTransforms(T);
			bChanged = true;
		}
		if (bChanged)
		{
			FCSPose<FCompactPose>::ConvertComponentPosesToLocalPoses(MoveTemp(CS), Pose.Pose);
		}
	}
}

bool FUMDHumanAnimProxy::Evaluate(FPoseContext& Output)
{
	if (!Idle || !Walk || !Run)
	{
		return false;
	}
	FPoseContext Ground(Output);
	if (Jog)
	{
		// Normalised running blend of the (at most two) live gait poses.
		float Acc = 0.0f;
		auto Mix = [&](const UAnimSequence* C, float Wt, double Time)
		{
			if (!C || Wt <= KINDA_SMALL_NUMBER) { return; }
			if (Acc <= 0.0f) { SampleInto(C, Time, true, Ground); Acc = Wt; return; }
			FPoseContext P(Output), Tmp(Output);
			SampleInto(C, Time, true, P);
			FAnimationPoseData Out(Tmp);
			FAnimationRuntime::BlendTwoPosesTogether(FAnimationPoseData(Ground), FAnimationPoseData(P), Acc / (Acc + Wt), Out);
			Ground = Tmp;
			Acc += Wt;
		};
		Mix(Idle, WIdle, IdleTime);
		Mix(Walk, WWalk, MovePhase * Walk->GetPlayLength());
		Mix(Jog, WJog, MovePhase * Jog->GetPlayLength());
		Mix(Run, WRun, MovePhase * Run->GetPlayLength());
		if (Acc <= 0.0f) { SampleInto(Idle, IdleTime, true, Ground); }
		const float GaitW = WJog + WRun;
		if (GaitW > KINDA_SMALL_NUMBER)
		{
			GroundGait(Ground, GaitSink, GaitBounceKeep, GaitPelvisMeanZ, GaitW * GaitW); // squared: little effect mid walk-jog crossfade
		}
	}
	else
	{
		FPoseContext A(Output), B(Output);
		float W;
		if (GroundSpeed <= WalkAnimSpeed)
		{
			W = FMath::Clamp(GroundSpeed / WalkAnimSpeed, 0.0f, 1.0f);
			SampleInto(Idle, IdleTime, true, A);
			SampleInto(Walk, MovePhase * Walk->GetPlayLength(), true, B);
		}
		else
		{
			W = FMath::Clamp((GroundSpeed - WalkAnimSpeed) / (RunAnimSpeed - WalkAnimSpeed), 0.0f, 1.0f);
			SampleInto(Walk, MovePhase * Walk->GetPlayLength(), true, A);
			SampleInto(Run, MovePhase * Run->GetPlayLength(), true, B);
		}
		FAnimationPoseData Out(Ground);
		FAnimationRuntime::BlendTwoPosesTogether(FAnimationPoseData(A), FAnimationPoseData(B), 1.0f - W, Out);
	}

	TArray<float> Mask;
	const bool bNeedMask = (Carry && CarryWeight > KINDA_SMALL_NUMBER) || (Action && ActionWeight > KINDA_SMALL_NUMBER && bActionUpperOnly);
	if (bNeedMask)
	{
		UpperMask(Ground.Pose.GetBoneContainer(), UpperRoot, Mask);
	}
	if (Carry && CarryWeight > KINDA_SMALL_NUMBER)
	{
		FPoseContext CarryPose(Output);
		SampleInto(Carry, FMath::Min((double)CarryTime, (double)Carry->GetPlayLength() - 0.001), false, CarryPose);
		BlendMasked(Ground, CarryPose, Mask, CarryWeight);
	}
	if (Action && ActionWeight > KINDA_SMALL_NUMBER)
	{
		FPoseContext ActionPose(Output);
		SampleInto(Action, ActionTime, bActionLoops, ActionPose);
		if (bActionUpperOnly)
		{
			BlendMasked(Ground, ActionPose, Mask, ActionWeight);
			Output = Ground;
		}
		else
		{
			FAnimationPoseData Out(Output);
			FAnimationRuntime::BlendTwoPosesTogether(FAnimationPoseData(Ground), FAnimationPoseData(ActionPose), 1.0f - ActionWeight, Out);
		}
	}
	else
	{
		Output = Ground;
	}
	const float Still = 1.0f - FMath::Clamp(GroundSpeed / FMath::Max(WalkAnimSpeed * 0.5f, 1.0f), 0.0f, 1.0f);
	if (MaxStandingToeOut > 0.0f && Still > KINDA_SMALL_NUMBER)
	{
		CapToeOut(Output, MaxStandingToeOut, Still);
	}
	if (FloorMaxLift > 0.0f && Action && ActionWeight > KINDA_SMALL_NUMBER && !bActionUpperOnly)
	{
		FloorClamp(Output, FloorKneeClear, FloorMaxLift, ActionWeight);
	}
	HangBones(Output);
	return true;
}

void FUMDHumanAnimProxy::HangBones(FPoseContext& Output) const
{
	// A skinned cape with no simulation: keep each hang bone's mesh-space rotation near its bind pose (hanging), so it does
	// not jut out like a board when the spine bends (witch cape, user 2026-11-11). Weight 0 = rigid.
	if (HangWeight <= 0.0f || HangBoneNames.IsEmpty())
	{
		return;
	}
	const FBoneContainer& Bones = Output.Pose.GetBoneContainer();
	FCSPose<FCompactPose> CS;
	CS.InitPose(Output.Pose);
	const FReferenceSkeleton& Ref = Bones.GetReferenceSkeleton();
	for (const FName& Name : HangBoneNames)
	{
		const int32 RefIndex = Ref.FindBoneIndex(Name);
		if (RefIndex == INDEX_NONE)
		{
			continue;
		}
		const FCompactPoseBoneIndex Bone = Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(RefIndex));
		if (!Bone.IsValid() || Bone.GetInt() == 0)
		{
			continue;
		}
		const FCompactPoseBoneIndex Parent = Output.Pose.GetParentBoneIndex(Bone);
		const FQuat BindCS = FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref, RefIndex).GetRotation();
		const FQuat ParentCS = CS.GetComponentSpaceTransform(Parent).GetRotation();
		const FQuat HangLocal = ParentCS.Inverse() * BindCS;
		FTransform& Local = Output.Pose[Bone];
		Local.SetRotation(FQuat::Slerp(Local.GetRotation(), HangLocal, HangWeight).GetNormalized());
	}
}
