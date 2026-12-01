// Undermined - game feel and sound (P20). Lives on the player controller and only listens to the event hub:
// synth audio for every action and event, camera shakes, 50 ms hit-stop, red vignette requests, ambience beds.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Containers/Ticker.h"
#include "Core/UMDTypes.h"
#include "UMDFeedbackComponent.generated.h"

class UAudioComponent;
class UCameraShakeBase;

UCLASS(ClassGroup = (UMD), meta = (BlueprintSpawnableComponent))
class UNDERMINED_API UUMDFeedbackComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UUMDFeedbackComponent();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	void HitStop(float RealSeconds);
	void Shake(TSubclassOf<UCameraShakeBase> ShakeClass, float Scale);
	void PlayFootstep();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float HitStopSeconds = 0.05f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float HitStopDilation = 0.05f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float AmbienceVolume = 0.5f;
	/** Music per state (2.5.5): pad under the menu and play, drum pulse in play, rising when a tunnel nears a wall. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float MusicPadVolume = 0.32f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float MusicPulseVolume = 0.18f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float MusicTensionVolume = 0.45f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float MusicTensionSeconds = 9.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float MusicFadeSpeed = 1.2f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float ShimmerMaxVolume = 0.35f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float FootstepVolume = 0.5f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float StoneShakeRadius = 1800.0f;

private:
	UFUNCTION() void HandleState(EUMDState NewState, EUMDState OldState);
	UFUNCTION() void HandleCountdown(int32 SecondsLeft);
	UFUNCTION() void HandleBowlPlaced(FVector Location, int32 InHand);
	UFUNCTION() void HandleBowlLifted(FVector Location, int32 InHand);
	UFUNCTION() void HandleRing(FVector BowlLocation, float Radius);
	UFUNCTION() void HandleIncoming(FVector Target, float Seconds);
	UFUNCTION() void HandleImpact(FVector Location, bool bHitPlayer);
	UFUNCTION() void HandleDigStroke(FVector Location);
	UFUNCTION() void HandleDigFinished(FVector Location, bool bHit);
	UFUNCTION() void HandleWarning(FName StructureId, FVector Location, bool bKeep);
	UFUNCTION() void HandleLost(FName StructureId, FVector Location, bool bKeep);
	UFUNCTION() void HandleFrontEnd(bool bFrontEnd);

	void Play(const TArray<float>& Buffer, float Volume);
	float DistanceToPawn(const FVector& Location) const;

	TMap<FName, TArray<float>> Bank;
	UPROPERTY(Transient) TObjectPtr<UAudioComponent> Ambience;
	UPROPERTY(Transient) TObjectPtr<UAudioComponent> Shimmer;
	UPROPERTY(Transient) TObjectPtr<UAudioComponent> MusicPad;
	UPROPERTY(Transient) TObjectPtr<UAudioComponent> MusicPulse;
	float PadLevel = 0.0f, PulseLevel = 0.0f, Tension = 0.0f;
	bool bFrontEnd = true;
	FTSTicker::FDelegateHandle HitStopHandle;
	float ShimmerLevel = 0.0f;
	float LastRingPing = -10.0f;
	int32 StepSeed = 0;
	bool bBound = false;
};
