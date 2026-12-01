// Undermined - interfaces. Systems talk through these (and the event hub), never through concrete game classes.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "Core/UMDTypes.h"
#include "UMDInterfaces.generated.h"

class UUMDEventHub;
class UUMDRoundConfig;

/** The game mode's match: rules, state, tunnels, holes and the shared tremor field. */
UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UUMDMatchInfo : public UInterface { GENERATED_BODY() };

class UNDERMINED_API IUMDMatchInfo
{
	GENERATED_BODY()
public:
	virtual UUMDEventHub* UMD_GetHub() const = 0;
	virtual const UUMDRoundConfig* UMD_GetConfig() const = 0;
	virtual EUMDState UMD_GetState() const = 0;
	virtual float UMD_GetStateTime() const = 0;
	virtual float UMD_GetCountdownRemaining() const = 0;
	virtual float UMD_GetTimeLeft() const = 0;
	virtual float UMD_GetActiveTime() const = 0;
	virtual int32 UMD_GetWallsLost() const = 0;
	virtual bool UMD_IsKeepStanding() const = 0;
	virtual int32 UMD_GetCaveIns() const = 0;
	virtual int32 UMD_GetMisses() const = 0;
	virtual EUMDDefeatReason UMD_GetDefeatReason() const = 0;
	virtual bool UMD_IsAutoplay() const = 0;
	virtual void UMD_RequestRestart() = 0;

	/** Strongest tunnel tremor at a point: strength, its tunnel id (INDEX_NONE if none), ground distance and depth. */
	virtual float UMD_SampleTunnels(const FVector& Location, int32& OutTunnel, float& OutGroundDistance, int32& OutDepth) const = 0;
	/** Catapult shake currently in the ground (0..). */
	virtual float UMD_GetGroundShake() const = 0;
	/** Dig result at a point: true = a tunnel caved in. Also opens the sinkhole / pit. */
	virtual bool UMD_ResolveDig(const FVector& Location) = 0;
	virtual void UMD_GetTunnels(TArray<FUMDTunnelInfo>& Out) const = 0;
	virtual void UMD_GetHoles(TArray<FUMDHoleInfo>& Out) const = 0;
	/** Placed bowls (actors implementing IUMDBowlSensor). */
	virtual void UMD_GetBowls(TArray<AActor*>& Out) const = 0;
	virtual void UMD_RegisterBowl(AActor* Bowl, bool bAdd) = 0;
	/** Structures still standing / fallen (actors implementing IUMDUndermineable). */
	virtual void UMD_GetStructures(TArray<AActor*>& Out) const = 0;
	/** Landing points of stones currently in the air (with seconds to impact). */
	virtual void UMD_GetIncomingStones(TArray<FVector4>& Out) const = 0;
	/** True when the point is inside the walkable courtyard, Margin uu in from the walls. */
	virtual bool UMD_IsInsideCourtyard(const FVector& Location, float Margin) const = 0;
};

/** A wall, tower or the keep: something a tunnel can bring down. */
UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UUMDUndermineable : public UInterface { GENERATED_BODY() };

class UNDERMINED_API IUMDUndermineable
{
	GENERATED_BODY()
public:
	virtual FName UMD_GetStructureId() const = 0;
	virtual EUMDStructureKind UMD_GetKind() const = 0;
	virtual bool UMD_IsStanding() const = 0;
	/** Point above the structure for world tags. */
	virtual FVector UMD_GetTagPoint() const = 0;
	/** Footprint centre and half extents (for bot steering). */
	virtual void UMD_GetFootprint(FVector& OutCentre, FVector& OutHalf) const = 0;
	virtual void UMD_OnUndermineWarning() = 0;
	virtual void UMD_Collapse() = 0;
	virtual bool UMD_IsWarned() const = 0;
};

/** A bowl of water set on the ground. */
UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UUMDBowlSensor : public UInterface { GENERATED_BODY() };

class UNDERMINED_API IUMDBowlSensor
{
	GENERATED_BODY()
public:
	virtual FUMDReading UMD_GetReading() const = 0;
	/** Lift tween; the bowl removes itself when done. */
	virtual void UMD_Lift() = 0;
	virtual bool UMD_IsLifting() const = 0;
};

/** Something the defender's controls act on (implemented by the character; used by the controller and the bot). */
UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UUMDDefenderControls : public UInterface { GENERATED_BODY() };

class UNDERMINED_API IUMDDefenderControls
{
	GENERATED_BODY()
public:
	/** E: set a bowl down, or lift the nearest one. Returns false if nothing happened (with a prompt broadcast). */
	virtual bool UMD_UseBowl() = 0;
	/** Space: start digging at the feet. */
	virtual bool UMD_StartDig() = 0;
	virtual bool UMD_IsBusy() const = 0;
	virtual bool UMD_IsDigging() const = 0;
	virtual float UMD_GetDigProgress() const = 0;
	virtual int32 UMD_GetBowlsInHand() const = 0;
	/** A placed bowl within reach to lift (nullptr if none). */
	virtual AActor* UMD_GetBowlInReach() const = 0;
	virtual void UMD_Knockdown(const FVector& From) = 0;
	virtual bool UMD_IsKnockedDown() const = 0;
	/** Planar speed (uu/s), used by the tremor field for footsteps. */
	virtual float UMD_GetMoveSpeed() const = 0;
	/** A placed bowl was swallowed by a new hole: it goes back to the defender's hands. */
	virtual void UMD_ReturnBowl() = 0;
};

/** Inputs the autoplay bot presses (implemented by the player controller: same effect as the keys, legend lights up). */
UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UUMDBotInput : public UInterface { GENERATED_BODY() };

class UNDERMINED_API IUMDBotInput
{
	GENERATED_BODY()
public:
	virtual void UMD_BotMove(const FVector& WorldDirection, float Scale) = 0;
	virtual bool UMD_BotBowl() = 0;
	virtual bool UMD_BotDig() = 0;
};
