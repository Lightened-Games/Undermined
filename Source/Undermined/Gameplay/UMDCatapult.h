// Undermined - the enemy catapult. A stone is lobbed from the siege hill every 11-15 s: a whistle and a red landing ring
// telegraph it, the impact rocks every bowl at once (false ripples) and knocks the defender down if it lands on them.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Components/ActorComponent.h"
#include "UMDCatapult.generated.h"

class UProceduralMeshComponent;
class UMaterialInstanceDynamic;
class UUMDRoundConfig;
class UUMDEventHub;

/** One stone in the air: flies Origin -> Target over FlightSeconds, then rests where it fell. */
UCLASS()
class UNDERMINED_API AUMDStone : public AActor
{
	GENERATED_BODY()

public:
	AUMDStone();

	void Launch(const FVector& InOrigin, const FVector& InTarget, float InFlightSeconds, float InRingRadius, int32 Seed);
	virtual void Tick(float DeltaSeconds) override;

	bool HasLanded() const { return bLanded; }
	float TimeToImpact() const { return FMath::Max(0.0f, FlightSeconds - Age); }
	FVector GetTarget() const { return Target; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float ArcHeight = 2600.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float StoneRadius = 55.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float MarkerEmissive = 2.0f;
	/** Kit mesh used for the stone (Poly Haven boulder_01, CC0); falls back to procedural blocks if missing. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") FString StoneKitMesh = TEXT("boulder_01/boulder_01_1k/boulder_01_1k");

private:
	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> Root;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UProceduralMeshComponent> Rock;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UProceduralMeshComponent> Marker;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UProceduralMeshComponent> MarkerInner;
	UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> MarkerMID;
	UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> InnerMID;

	FVector Origin = FVector::ZeroVector;
	FVector Target = FVector::ZeroVector;
	FRotator Spin = FRotator::ZeroRotator;
	float FlightSeconds = 1.8f;
	float RingRadius = 260.0f;
	float Age = 0.0f;
	bool bLanded = false;
};

/** Schedules the stones (on the game mode). The ground shake it reports is what every bowl feels. */
UCLASS(ClassGroup = (UMD), meta = (BlueprintSpawnableComponent))
class UNDERMINED_API UUMDCatapultDirector : public UActorComponent
{
	GENERATED_BODY()

public:
	UUMDCatapultDirector();

	void Init(const UUMDRoundConfig* InConfig, UUMDEventHub* InHub, int32 Seed);
	/** Returns true on the frame a stone lands (OutImpact = where). */
	bool Advance(float ActiveTime, float DeltaSeconds, const FVector& DefenderLocation, FVector& OutImpact);
	float GetShake() const { return Shake; }
	void GetIncoming(TArray<FVector4>& Out) const;

private:
	UPROPERTY(Transient) TObjectPtr<UUMDRoundConfig> Config;
	UPROPERTY(Transient) TObjectPtr<UUMDEventHub> Hub;
	UPROPERTY(Transient) TArray<TObjectPtr<AUMDStone>> InFlight;

	FRandomStream Rng;
	float NextLaunch = 0.0f;
	float Shake = 0.0f;
	int32 Launched = 0;
};
