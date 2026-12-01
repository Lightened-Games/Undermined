// Undermined - blue hour to sunrise.

#include "World/UMDDawnComponent.h"
#include "Undermined.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/SkyLight.h"
#include "Engine/World.h"
#include "EngineUtils.h"

UUMDDawnComponent::UUMDDawnComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bTickEvenWhenPaused = false;
}

void UUMDDawnComponent::BeginPlay()
{
	Super::BeginPlay();
	UWorld* World = GetWorld();
	for (TActorIterator<ADirectionalLight> It(World); It; ++It) { Sun = *It; break; }
	for (TActorIterator<ASkyLight> It(World); It; ++It) { Sky = *It; break; }
	for (TActorIterator<APostProcessVolume> It(World); It; ++It)
	{
		if (It->bUnbound) { Volume = *It; break; }
	}
	UE_LOG(LogUMD, Log, TEXT("[UMD] Dawn: sun=%d sky=%d ppv=%d"), Sun.IsValid(), Sky.IsValid(), Volume.IsValid());
	Apply(0.0f, 0.0f);
}

void UUMDDawnComponent::SetProgress(float InProgress, bool bInVictory)
{
	Target = FMath::Clamp(InProgress, 0.0f, 1.0f);
	bVictory = bInVictory;
}

void UUMDDawnComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	Current = FMath::FInterpTo(Current, Target, DeltaTime, FollowSpeed);
	VictoryTime = bVictory ? VictoryTime + DeltaTime : 0.0f;
	const float Sunrise = bVictory ? FMath::SmoothStep(0.0f, 1.0f, VictoryTime / FMath::Max(VictorySeconds, 0.1f)) : 0.0f;
	Apply(Current, Sunrise);
}

void UUMDDawnComponent::Apply(float P, float Sunrise)
{
	// Ease the clock: light changes slowly at first, faster as the sun nears the horizon.
	const float E = P * P * (3.0f - 2.0f * P);
	if (ADirectionalLight* S = Sun.Get())
	{
		const float Pitch = FMath::Lerp(FMath::Lerp(StartSunPitch, EndSunPitch, E), VictorySunPitch, Sunrise);
		// Move the sun in small steps: every move invalidates its whole virtual shadow map.
		if (FMath::Abs(Pitch - AppliedPitch) >= (bVictory ? VictoryStepDegrees : SunStepDegrees) || AppliedPitch > 900.0f)
		{
			AppliedPitch = Pitch;
			S->SetActorRotation(FRotator(Pitch, SunYaw, 0.0f));
		}
		if (UDirectionalLightComponent* L = Cast<UDirectionalLightComponent>(S->GetLightComponent()))
		{
			L->SetIntensity(FMath::Lerp(StartSunLux, EndSunLux, FMath::Max(E, Sunrise)));
			L->SetTemperature(FMath::Lerp(StartSunKelvin, EndSunKelvin, FMath::Max(E, Sunrise)));
		}
	}
	if (ASkyLight* K = Sky.Get())
	{
		if (USkyLightComponent* C = K->GetLightComponent())
		{
			C->SetIntensity(FMath::Lerp(StartSkyIntensity, EndSkyIntensity, E));
		}
	}
	if (APostProcessVolume* V = Volume.Get())
	{
		V->Settings.bOverride_AutoExposureBias = true;
		V->Settings.AutoExposureBias = FMath::Lerp(FMath::Lerp(StartExposureBias, EndExposureBias, E), EndExposureBias, Sunrise);
		V->Settings.bOverride_WhiteTemp = true;
		V->Settings.WhiteTemp = FMath::Lerp(FMath::Lerp(StartWhiteTemp, EndWhiteTemp, E), EndWhiteTemp, Sunrise);
	}
}
