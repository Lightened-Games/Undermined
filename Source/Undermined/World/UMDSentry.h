// Undermined - a sentry on the wall-walk (Life plan, design guide 2.5.5): patrols, looks out over the siege,
// flinches at impacts nearby, and is gone when its wall falls. Same CC0 rig and native clips as the hero.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "UMDSentry.generated.h"

class USkeletalMeshComponent;
class UUMDHumanAnimInstance;
class UAnimSequence;

UCLASS()
class UNDERMINED_API AUMDSentry : public AActor
{
	GENERATED_BODY()

public:
	AUMDSentry();

	/** Walk between A and B (world points on the wall-walk), facing OutDir when pausing. Wall = the structure it stands on. */
	void Setup(const FVector& InA, const FVector& InB, const FVector& InOutDir, AActor* InWall, int32 Seed);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float WalkPace = 110.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float TurnRate = 220.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") FVector2D PauseSeconds = FVector2D(2.5f, 6.0f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float FlinchRadius = 2600.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float FlinchSeconds = 0.9f;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void Tick(float DeltaSeconds) override;

private:
	UFUNCTION() void HandleImpact(FVector Location, bool bHitPlayer);
	UFUNCTION() void HandleLost(FName StructureId, FVector Location, bool bKeep);
	UAnimSequence* Clip(const TCHAR* Name) const;
	void BuildBody();

	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> Root;
	UPROPERTY(VisibleAnywhere) TObjectPtr<USkeletalMeshComponent> Driver;
	UPROPERTY(Transient) TArray<TObjectPtr<USkeletalMeshComponent>> Parts;
	UPROPERTY(Transient) TObjectPtr<UAnimSequence> FlinchClip;

	TWeakObjectPtr<AActor> Wall;
	FVector A = FVector::ZeroVector, B = FVector::ZeroVector, OutDir = FVector::ForwardVector;
	bool bToB = true;
	float PauseLeft = 0.0f;
	float FlinchLeft = 0.0f;
	float Yaw = 0.0f;
	FRandomStream Rng;
};
