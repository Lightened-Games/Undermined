// Undermined - round data asset: every balance number and the sapper schedule live here (DA_UMD_Round).
// Changing difficulty means editing this asset, never code.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Core/UMDTypes.h"
#include "UMDRoundConfig.generated.h"

UCLASS(BlueprintType)
class UNDERMINED_API UUMDRoundConfig : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UUMDRoundConfig();

	// ---- Match
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Match") float RoundSeconds = 90.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Match") int32 MaxWallsLost = 2;

	// ---- Courtyard (uu, origin = courtyard centre)
	/** Half size of the walkable courtyard (inner wall faces). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Courtyard") float CourtyardHalf = 2200.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Courtyard") float WallThickness = 417.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Courtyard") float WallHeight = 853.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Courtyard") float TowerRadius = 570.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Courtyard") float TowerHeight = 1280.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Courtyard") FVector2D KeepCentre = FVector2D(0.0f, 1100.0f);
	/** The keep is round: X is its radius (Y kept equal). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Courtyard") FVector2D KeepHalf = FVector2D(792.0f, 792.0f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Courtyard") float KeepHeight = 1690.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Courtyard") FVector PlayerStart = FVector(0.0f, -900.0f, 100.0f);

	// ---- Bowls
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bowls") int32 BowlCount = 5;
	/** Seconds the set-down / lift takes (hands busy). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bowls") float BowlHandleSeconds = 0.45f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bowls") float BowlPickupRadius = 190.0f;
	/** Bowls can't be set closer than this to each other. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bowls") float BowlMinSpacing = 260.0f;
	/** Bowl placed this far in front of the defender's feet. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bowls") float BowlPlaceForward = 70.0f;

	// ---- Tremor field
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tremor") float TremorS0 = 1.0f;
	/** Ground distance at which a level-0 tunnel stops being felt. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tremor") float TremorRange = 1750.0f;
	/** Each cave-in: later tunnels are this much fainter (multiplier per depth level). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tremor") float DepthFade = 0.72f;
	/** Range also shrinks per depth level (multiplier). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tremor") float DepthRangeFade = 0.9f;
	/** Strength a bowl needs to draw a ring. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tremor") float HearThreshold = 0.1f;
	/** Disturbance (steps + stones) under which the water counts as calm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tremor") float CalmThreshold = 0.07f;
	/** Seconds of calm before a bowl can be read. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tremor") float SettleSeconds = 0.6f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tremor") float FootstepRadius = 900.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tremor") float FootstepStrength = 0.9f;
	/** Ring error (uu, 1 sigma) at depth 0, added per depth level, and per unit of leftover disturbance. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tremor") float RingNoiseBase = 35.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tremor") float RingNoisePerDepth = 55.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tremor") float RingNoisePerShake = 900.0f;
	/** Seconds between ring re-estimates (the ring breathes, it doesn't jitter). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tremor") float RingResampleSeconds = 1.4f;

	// ---- Catapult
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Catapult") float CatapultFirstShot = 13.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Catapult") float CatapultIntervalMin = 11.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Catapult") float CatapultIntervalMax = 15.0f;
	/** Seconds of whistle + landing shadow before impact. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Catapult") float CatapultTelegraph = 1.8f;
	/** Chance a stone is aimed near the defender (else anywhere in the courtyard). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Catapult") float CatapultAimAtPlayerChance = 0.45f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Catapult") float CatapultAimScatter = 550.0f;
	/** Shake added to every bowl on impact; decays with the half-life below. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Catapult") float CatapultShake = 1.2f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Catapult") float CatapultShakeHalfLife = 0.75f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Catapult") float CatapultHitRadius = 260.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Catapult") float KnockdownSeconds = 1.2f;
	/** Where the stones come from (the siege engine on the hill). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Catapult") FVector CatapultOrigin = FVector(9000.0f, -11000.0f, 1400.0f);

	// ---- Digging
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dig") float DigSeconds = 4.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dig") int32 DigStrokes = 4;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dig") float DigHitRadius = 230.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dig") float SinkholeRadius = 250.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dig") float PitRadius = 110.0f;
	/** Holes keep this clear lip along the walls and the keep so the courtyard never closes off. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dig") float HoleWallLip = 90.0f;

	// ---- Tunnels
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tunnels") float TunnelBaseSpeed = 62.0f;
	/** Each cave-in: later teams dig this much slower (multiplier per depth level). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tunnels") float SpeedPerDepth = 0.88f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tunnels") float ArrivalWarningSeconds = 5.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tunnels") int32 MaxDepth = 4;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tunnels") TArray<FUMDTunnelRow> Tunnels;

	// ---- Autoplay bot
	/** Opening bowl spots (metres). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bot") TArray<FVector2D> BotBowlSpotsM;
};
