// Undermined - event hub. Gameplay broadcasts here; HUD, audio, juice, markers and the bot listen.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Core/UMDTypes.h"
#include "UMDEventHub.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FUMDStateChanged, EUMDState, NewState, EUMDState, OldState);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FUMDCountdown, int32, SecondsLeft);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FUMDFrontEndSignal, bool, bFrontEnd);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FUMDInputSignal, FName, KeyId, bool, bSimulated);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FUMDPromptSignal, FName, PromptId);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FUMDFeelSignal, float, Strength);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FUMDBowlSignal, FVector, Location, int32, BowlsInHand);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FUMDRingSignal, FVector, BowlLocation, float, Radius);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FUMDIncomingSignal, FVector, Target, float, SecondsToImpact);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FUMDImpactSignal, FVector, Location, bool, bHitPlayer);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FUMDDigSignal, FVector, Location);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FUMDDigResult, FVector, Location, bool, bHit);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FUMDTunnelSignal, int32, TunnelId, FName, Target, int32, Depth);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FUMDCollapseSignal, int32, TunnelId, FVector, Location, int32, CaveIns);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FUMDStructureSignal, FName, StructureId, FVector, Location, bool, bKeep);

UCLASS()
class UNDERMINED_API UUMDEventHub : public UObject
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintAssignable) FUMDStateChanged OnStateChanged;
	UPROPERTY(BlueprintAssignable) FUMDCountdown OnCountdown;
	/** True while the start screen / intro fly-in own the screen (the game HUD hides). */
	UPROPERTY(BlueprintAssignable) FUMDFrontEndSignal OnFrontEnd;
	/** Every player (or bot) input, so the legend row lights up. */
	UPROPERTY(BlueprintAssignable) FUMDInputSignal OnInput;
	/** Gameplay asks for a contextual hint; the HUD owns the words and the once-only rule. */
	UPROPERTY(BlueprintAssignable) FUMDPromptSignal OnPrompt;
	/** Red edge vignette pulse (0..1). */
	UPROPERTY(BlueprintAssignable) FUMDFeelSignal OnVignette;
	UPROPERTY(BlueprintAssignable) FUMDBowlSignal OnBowlPlaced;
	UPROPERTY(BlueprintAssignable) FUMDBowlSignal OnBowlLifted;
	/** A bowl's reading ring appeared (fades in from nothing). */
	UPROPERTY(BlueprintAssignable) FUMDRingSignal OnRingAppeared;
	/** A footstep near a placed bowl shook the water. */
	UPROPERTY(BlueprintAssignable) FUMDBowlSignal OnBowlDisturbed;
	UPROPERTY(BlueprintAssignable) FUMDIncomingSignal OnStoneIncoming;
	UPROPERTY(BlueprintAssignable) FUMDImpactSignal OnStoneImpact;
	UPROPERTY(BlueprintAssignable) FUMDDigSignal OnDigStarted;
	UPROPERTY(BlueprintAssignable) FUMDDigSignal OnDigStroke;
	UPROPERTY(BlueprintAssignable) FUMDDigResult OnDigFinished;
	UPROPERTY(BlueprintAssignable) FUMDTunnelSignal OnTunnelStarted;
	UPROPERTY(BlueprintAssignable) FUMDCollapseSignal OnTunnelCollapsed;
	/** A few seconds before a tunnel arrives: dust trickles, the structure is tagged UNDERMINED. */
	UPROPERTY(BlueprintAssignable) FUMDStructureSignal OnStructureWarning;
	UPROPERTY(BlueprintAssignable) FUMDStructureSignal OnStructureLost;
};
