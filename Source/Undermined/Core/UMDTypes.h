// Undermined - shared enums and structs.

#pragma once

#include "CoreMinimal.h"
#include "UMDTypes.generated.h"

UENUM(BlueprintType)
enum class EUMDState : uint8
{
	Ready,
	Active,
	Victory,
	Defeat
};

UENUM(BlueprintType)
enum class EUMDDefeatReason : uint8
{
	None,
	KeepFell,
	WallsBreached
};

UENUM(BlueprintType)
enum class EUMDStructureKind : uint8
{
	Wall,
	Tower,
	Keep
};

/** One sapper team: when it starts digging, where it enters (deep under the outer wall) and which structure it is after. */
USTRUCT(BlueprintType)
struct FUMDTunnelRow
{
	GENERATED_BODY()

	/** Seconds of active play before this team starts digging. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tunnel") float StartTime = 0.0f;
	/** Structure id (Keep, WallN, WallE, WallS, WallW, TowerNE, TowerNW, TowerSE, TowerSW). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tunnel") FName Target;
	/** Entry point in metres (courtyard centre = origin), just outside the wall line. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tunnel") FVector2D EntryM = FVector2D::ZeroVector;
	/** Where the tunnel ends under its target (metres, inside the courtyard so it can be reached by digging). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tunnel") FVector2D AnchorM = FVector2D::ZeroVector;
	/** Sideways bend of the path at its middle (metres, + = left of travel). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tunnel") float BendM = 0.0f;
	/** Multiplies the director's base speed for this team. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tunnel") float SpeedScale = 1.0f;
};

/** Public view of a tunnel (bot telemetry, QA logs, HUD warnings). */
USTRUCT(BlueprintType)
struct FUMDTunnelInfo
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Tunnel") int32 Id = INDEX_NONE;
	UPROPERTY(BlueprintReadOnly, Category = "Tunnel") FName Target;
	UPROPERTY(BlueprintReadOnly, Category = "Tunnel") FVector Head = FVector::ZeroVector;
	UPROPERTY(BlueprintReadOnly, Category = "Tunnel") FVector Anchor = FVector::ZeroVector;
	UPROPERTY(BlueprintReadOnly, Category = "Tunnel") int32 Depth = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Tunnel") float SecondsLeft = 0.0f;
	UPROPERTY(BlueprintReadOnly, Category = "Tunnel") bool bWarned = false;
};

/** What a bowl currently "hears". */
USTRUCT(BlueprintType)
struct FUMDReading
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Reading") FVector Centre = FVector::ZeroVector;
	/** Ground distance the ring is drawn at (uu). */
	UPROPERTY(BlueprintReadOnly, Category = "Reading") float Radius = 0.0f;
	/** 0..1: how clearly the ring is drawn (0 = no ring). */
	UPROPERTY(BlueprintReadOnly, Category = "Reading") float Confidence = 0.0f;
	/** Water movement 0..1+ (tunnels + footsteps + catapult). */
	UPROPERTY(BlueprintReadOnly, Category = "Reading") float Tremble = 0.0f;
	UPROPERTY(BlueprintReadOnly, Category = "Reading") bool bSettled = false;
	UPROPERTY(BlueprintReadOnly, Category = "Reading") bool bValid = false;
};

/** A hole in the courtyard (sinkhole after a cave-in, pit after a miss): blocks movement. */
USTRUCT(BlueprintType)
struct FUMDHoleInfo
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Hole") FVector Location = FVector::ZeroVector;
	UPROPERTY(BlueprintReadOnly, Category = "Hole") float Radius = 0.0f;
	UPROPERTY(BlueprintReadOnly, Category = "Hole") bool bSinkhole = false;
};

namespace UMD
{
	// Legend rows / input ids.
	inline const FName KeyMove(TEXT("Move"));
	inline const FName KeyBowl(TEXT("Bowl"));
	inline const FName KeyDig(TEXT("Dig"));
	inline const FName KeyRestart(TEXT("Restart"));
	inline const FName KeySurvey(TEXT("Survey"));

	// First-time prompts (each shown once) and short repeat prompts.
	inline const FName PromptSetBowl(TEXT("SetBowl"));
	inline const FName PromptStandStill(TEXT("StandStill"));
	inline const FName PromptRings(TEXT("Rings"));
	inline const FName PromptStone(TEXT("Stone"));
	inline const FName PromptNoBowls(TEXT("NoBowls"));
	inline const FName PromptTooClose(TEXT("TooClose"));
	inline const FName PromptMissed(TEXT("Missed"));
	inline const FName PromptDeeper(TEXT("Deeper"));
}
