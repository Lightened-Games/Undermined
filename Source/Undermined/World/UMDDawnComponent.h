// Undermined - "hold until dawn" (design guide 2.6, decision D3 2026-11-09): the round runs from blue hour to
// sunrise. Drives the level's own sun, sky light and exposure anchor; every value is tuning.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "UMDDawnComponent.generated.h"

class ADirectionalLight;
class ASkyLight;
class APostProcessVolume;

UCLASS(ClassGroup = (UMD), meta = (BlueprintSpawnableComponent))
class UNDERMINED_API UUMDDawnComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UUMDDawnComponent();

	/** 0 = blue hour (menu, intro, round start), 1 = sunrise (relief). bVictory pushes the sun over the wall. */
	void SetProgress(float InProgress, bool bInVictory);

	/** Sun pitch: positive = below the horizon. Yaw 180 = light travelling west, i.e. the sun rises in the east. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float SunYaw = 165.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float StartSunPitch = 5.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float EndSunPitch = -9.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float VictorySunPitch = -18.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float StartSunLux = 4.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float EndSunLux = 8.5f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float StartSunKelvin = 2600.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float EndSunKelvin = 4200.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float StartSkyIntensity = 2.2f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float EndSkyIntensity = 1.7f;
	/** Manual exposure compensation (the PPV stays manual, min = max EV100). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float StartExposureBias = 1.1f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float EndExposureBias = 0.6f;
	/** Blue-hour grade: the PPV white balance. Lower = cooler image (cool blue hour at the start, neutral at sunrise). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float StartWhiteTemp = 4700.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float EndWhiteTemp = 6000.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float VictorySeconds = 4.0f;
	/** How fast the applied state follows the target (the clock never snaps). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float FollowSpeed = 1.5f;
	/** Smallest sun move applied (deg); each move re-renders the sun's virtual shadow map. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float SunStepDegrees = 0.25f;
	/** During the Victory sunrise the sun climbs in a few larger steps (the camera is orbiting; per-frame steps hitched). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float VictoryStepDegrees = 2.0f;

protected:
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	void Apply(float P, float Sunrise);

	TWeakObjectPtr<ADirectionalLight> Sun;
	TWeakObjectPtr<ASkyLight> Sky;
	TWeakObjectPtr<APostProcessVolume> Volume;
	float Target = 0.0f;
	float Current = 0.0f;
	bool bVictory = false;
	float VictoryTime = 0.0f;
	float AppliedPitch = 999.0f;
};
