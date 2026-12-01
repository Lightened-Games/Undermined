// Undermined - one-shot world effects built from our flipbook billboards (no VFX pack): dig dirt, cave-in, stone
// impact, structure collapse, bowl set-down dust, lift sparks.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FX/UMDBillboardEmitter.h"
#include "UMDEffectActor.generated.h"

class UPointLightComponent;
enum class EUMDMat : uint8;

UENUM(BlueprintType)
enum class EUMDEffect : uint8
{
	DigDirt,
	CaveIn,
	MissThud,
	StoneImpact,
	Collapse,
	BowlDust,
	LiftSparks,
	Footstep
};

UCLASS()
class UNDERMINED_API AUMDEffectActor : public AActor
{
	GENERATED_BODY()

public:
	AUMDEffectActor();

	/** Scale multiplies sizes and spread (a keep collapse is bigger than a wall). */
	static AUMDEffectActor* Spawn(UWorld* World, EUMDEffect Kind, const FVector& Location, float Scale = 1.0f, int32 Seed = 0);

	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float ImpactLightCandela = 260.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float ImpactLightSeconds = 0.25f;

private:
	void Configure(EUMDEffect InKind, float InScale, int32 Seed);
	UUMDBillboardEmitter* AddEmitter(EUMDMat Mat, const FUMDEmitterParams& Params, int32 Seed, int32 Burst);

	UPROPERTY(Transient) TArray<TObjectPtr<UUMDBillboardEmitter>> Emitters;
	UPROPERTY(Transient) TObjectPtr<UPointLightComponent> Light;

	EUMDEffect Kind = EUMDEffect::DigDirt;
	float Age = 0.0f;
	float LightPeak = 0.0f;
	float MaxLife = 4.0f;
};
