// Undermined - autoplay bot (P22). Plays through the same inputs as a human and reads only what a player sees: the
// bowls' rings. Opening: set five bowls on a spread pattern. Loop: stand still, collect the rings, solve where they
// cross (least squares), walk there around holes and the keep, dig. With one ring it moves a bowl to triangulate.
// Dodges catapult landing rings. -UMDSkill=0..1 adds hesitation and aim error; -UMDDefeat stops after the opening.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "UMDAutoplayComponent.generated.h"

UENUM()
enum class EUMDBotPhase : uint8
{
	Opening,
	Read,
	GoDig,
	Relocate,
	Dodge,
	Idle
};

UCLASS(ClassGroup = (UMD), meta = (BlueprintSpawnableComponent))
class UNDERMINED_API UUMDAutoplayComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UUMDAutoplayComponent();

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	void SetBotEnabled(bool bOn) { bEnabled = bOn; }
	/** True while the bot stands reading rings: the camera rises to the survey view, as a player would. */
	bool WantsSurvey() const { return bEnabled && Phase == EUMDBotPhase::Read && PhaseTime > SurveyDelay; }
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float SurveyDelay = 0.6f;
	/** Approach: inside this radius the bot slows to a walk (scale of max speed). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float ApproachRadius = 220.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float ApproachMinScale = 0.26f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float Skill = 1.0f;
	/** Extra seconds of calm the bot waits for after the bowls settle (reading time). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float ReadPatience = 0.5f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float ArriveRadius = 45.0f;
	/** RMS ring error (uu) under which a 3+ ring solution is trusted. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float TrustResidual = 120.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float GridStep = 40.0f;
	/** A bowl's ring may exceed its distance to a candidate by this much (noise) before it rules the candidate out. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float ConsistencySlack = 160.0f;
	/** A quiet bowl closer than this fraction of the tremor range rules a candidate out. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float QuietRangeFraction = 0.55f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float MissMemorySeconds = 12.0f;
	/** A ring this small means the tunnel is right under the bowl. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float TinyRing = 210.0f;
	/** Two-ring crossings closer than twice this (half-gap) are dug at their midpoint. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float CloseCrossing = 170.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float MissAvoidRadius = 260.0f;

private:
	struct FRing { FVector C; float R = 0.0f; float W = 1.0f; AActor* Bowl = nullptr; };

	FVector PawnLocation() const;
	void MoveToward(const FVector& Target, float DeltaTime);
	bool Arrived(const FVector& Target) const;
	void CollectRings(TArray<FRing>& Out) const;
	bool Solve(const TArray<FRing>& Rings, FVector& OutPoint, float& OutResidual) const;
	float Cost(const TArray<FRing>& Rings, const FVector& P) const;
	bool Walkable(const FVector& P, float Margin) const;
	bool PlanRelocation(const TArray<FRing>& Rings);
	bool Consistent(const FVector& P, const TArray<FRing>& Rings) const;
	bool PlanTiebreak(const TArray<FRing>& Rings, const FVector& C1, const FVector& C2);
	bool DodgeNeeded(FVector& OutSafe) const;
	void TickBrain(float DeltaTime);

	class IUMDBotInput* Input() const;
	class IUMDDefenderControls* Defender() const;

	EUMDBotPhase Phase = EUMDBotPhase::Opening;
	int32 OpeningIndex = 0;
	FVector Goal = FVector::ZeroVector;
	FVector ResumeGoal = FVector::ZeroVector;
	EUMDBotPhase ResumePhase = EUMDBotPhase::Read;
	TWeakObjectPtr<AActor> RelocateBowl;
	FVector RelocateTarget = FVector::ZeroVector;
	bool bRelocateCarrying = false;
	TArray<FVector4> Misses;
	FRandomStream Rng;
	float PhaseTime = 0.0f;
	float StillTime = 0.0f;
	float StuckClock = 0.0f;
	float SidestepLeft = 0.0f;
	float SidestepSign = 1.0f;
	FVector StuckFrom = FVector::ZeroVector;
	FVector SidestepDir = FVector::ZeroVector;
	float OneRingTime = 0.0f;
	bool bEnabled = false;
	bool bDefeat = false;
};
