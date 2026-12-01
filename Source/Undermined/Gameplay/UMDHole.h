// Undermined - a hole in the courtyard: the sinkhole a cave-in leaves (wide, ragged, collapsing in) or the pit a missed
// dig leaves (narrow, with its spoil heap). Both block movement for the rest of the round.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "UMDHole.generated.h"

class UProceduralMeshComponent;
class UCapsuleComponent;
class UMaterialInstanceDynamic;

UCLASS()
class UNDERMINED_API AUMDHole : public AActor
{
	GENERATED_BODY()

public:
	AUMDHole();

	void Init(float InRadius, bool bInSinkhole, int32 Seed);
	virtual void Tick(float DeltaSeconds) override;

	float GetRadius() const { return Radius; }
	bool IsSinkhole() const { return bSinkhole; }

	/** Seconds the ground takes to fall in (sinkhole) / be dug out (pit). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float OpenSeconds = 0.7f;

private:
	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> Root;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UProceduralMeshComponent> Crater;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UProceduralMeshComponent> Rim;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UCapsuleComponent> Blocker;

	float Radius = 200.0f;
	float Age = 0.0f;
	bool bSinkhole = true;
	bool bBlocksPawns = false;
};
