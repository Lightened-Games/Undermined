// Undermined - the sappers (new system 2). Each team digs a hidden tunnel from under the outer wall toward a structure
// on a schedule from the round data. A tunnel head is the only thing a bowl can hear. Digging down on any dug part of a
// tunnel inside the courtyard caves it in; every cave-in makes later teams dig deeper (fainter, slower).

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Core/UMDTypes.h"
#include "UMDTunnelDirector.generated.h"

class UUMDRoundConfig;
class UUMDEventHub;

UCLASS(ClassGroup = (UMD), meta = (BlueprintSpawnableComponent))
class UNDERMINED_API UUMDTunnelDirector : public UActorComponent
{
	GENERATED_BODY()

public:
	UUMDTunnelDirector();

	void Init(const UUMDRoundConfig* InConfig, UUMDEventHub* InHub);
	/** Advance by active-play time; spawns teams on schedule, moves heads, fires warnings and arrivals. */
	void Advance(float ActiveTime, float DeltaSeconds);

	/** Strongest head tremor at a point. */
	float Sample(const FVector& Location, int32& OutTunnel, float& OutGroundDistance, int32& OutDepth) const;
	/** Caves in every tunnel passing within the dig radius. Returns how many collapsed (location of the first). */
	int32 TryCollapse(const FVector& Location, FVector& OutCaveCentre);
	void GetInfos(TArray<FUMDTunnelInfo>& Out) const;

	int32 GetCaveIns() const { return CaveIns; }
	int32 GetDepthLevel() const { return FMath::Min(CaveIns, MaxDepthLevel()); }
	/** Seconds the last caved-in tunnel still had before arrival (closest call telemetry). */
	float GetLastCollapseMargin() const { return LastCollapseMargin; }

	/** Fired on arrival: (structure id). The game mode resolves the collapse. */
	TFunction<void(FName)> OnArrived;

private:
	struct FTunnel
	{
		int32 Id = 0;
		FName Target;
		TArray<FVector> Path;
		TArray<float> CumLen;
		float Length = 0.0f;
		float Dist = 0.0f;
		float Speed = 80.0f;
		int32 Depth = 0;
		bool bAlive = true;
		bool bWarned = false;
		FVector At(float S) const;
	};

	int32 MaxDepthLevel() const;

	UPROPERTY(Transient) TObjectPtr<UUMDRoundConfig> Config;
	UPROPERTY(Transient) TObjectPtr<UUMDEventHub> Hub;

	TArray<FTunnel> Tunnels;
	int32 NextRow = 0;
	int32 CaveIns = 0;
	float LastCollapseMargin = 0.0f;
};
