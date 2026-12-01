// Undermined - a clay bowl of water set on the courtyard (the sensor). The water trembles with every tunnel head
// within range, the defender's own footsteps and catapult shocks. Once the water has been calm for a moment, a gold
// reading ring is drawn on the ground at the distance the bowl hears the strongest tunnel. Three rings cross where
// they dig.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/UMDInterfaces.h"
#include "UMDWaterBowl.generated.h"

class UProceduralMeshComponent;
class UMaterialInstanceDynamic;

UCLASS()
class UNDERMINED_API AUMDWaterBowl : public AActor, public IUMDBowlSensor
{
	GENERATED_BODY()

public:
	AUMDWaterBowl();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void Tick(float DeltaSeconds) override;

	// IUMDBowlSensor
	virtual FUMDReading UMD_GetReading() const override { return Reading; }
	virtual void UMD_Lift() override;
	virtual bool UMD_IsLifting() const override { return bLifting; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float BowlRadius = 24.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float BowlScale = 1.6f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float BowlHeight = 15.5f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float RimMarkerRadius = 48.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float RingWidth = 16.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float ReadingHz = 10.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float RingFadeIn = 0.45f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float RingFadeOut = 0.22f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float RingEmissive = 1.8f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float PlaceTweenSeconds = 0.25f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float LiftTweenSeconds = 0.3f;

private:
	void UpdateReading();
	void BuildMeshes();
	static void BuildAnnulus(UProceduralMeshComponent* Mesh, float Radius, float Width, int32 Segments, UMaterialInterface* Material);

	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> Root;
	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> BowlPivot;
	UPROPERTY(VisibleAnywhere) TObjectPtr<class UStaticMeshComponent> BowlStatic;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UProceduralMeshComponent> WaterMesh;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UProceduralMeshComponent> RimMarker;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UProceduralMeshComponent> RingMesh;
	UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> WaterMID;
	UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> RimMID;
	UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> RingMID;

	FUMDReading Reading;
	FRandomStream Rng;
	float ReadClock = 0.0f;
	float CalmTime = 0.0f;
	float ResampleClock = 0.0f;
	float TargetRadius = 0.0f;
	float ShownRadius = 0.0f;
	float JitterRadius = 0.0f;
	float BuiltRadius = -1.0f;
	float RingAlpha = 0.0f;
	float TargetAlpha = 0.0f;
	float WaterAmp = 0.0f;
	float TargetWaterAmp = 0.0f;
	float Age = 0.0f;
	float LiftAge = 0.0f;
	float LastDisturbBroadcast = -100.0f;
	int32 HeardTunnel = INDEX_NONE;
	bool bLifting = false;
	bool bRingShown = false;
};
