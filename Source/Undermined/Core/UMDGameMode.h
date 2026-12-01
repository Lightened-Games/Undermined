// Undermined - game mode: 4-state loop (Ready 3-2-1 / Active 90 s / Victory / Defeat), world build, sappers, catapult,
// dig resolution, structure collapses, -autoplay and QA flags (-autoplayexit, -UMDShots, -UMDRuns, -UMDSeed,
// -UMDDefeat, -UMDExportAudio, -UMDExportMeshes).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Core/UMDInterfaces.h"
#include "Core/UMDTypes.h"
#include "UMDGameMode.generated.h"

class UUMDEventHub;
class UUMDRoundConfig;
class UUMDTunnelDirector;
class UUMDCatapultDirector;
class AUMDCastleBuilder;

UCLASS()
class UNDERMINED_API AUMDGameMode : public AGameModeBase, public IUMDMatchInfo
{
	GENERATED_BODY()

public:
	AUMDGameMode();

	virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
	virtual void StartPlay() override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;

	// IUMDMatchInfo
	virtual UUMDEventHub* UMD_GetHub() const override { return Hub; }
	virtual const UUMDRoundConfig* UMD_GetConfig() const override { return Config; }
	virtual EUMDState UMD_GetState() const override { return State; }
	virtual float UMD_GetStateTime() const override { return StateTime; }
	virtual float UMD_GetCountdownRemaining() const override;
	virtual float UMD_GetTimeLeft() const override;
	virtual float UMD_GetActiveTime() const override { return ActiveTime; }
	virtual int32 UMD_GetWallsLost() const override { return WallsLost; }
	virtual bool UMD_IsKeepStanding() const override { return bKeepStanding; }
	virtual int32 UMD_GetCaveIns() const override;
	virtual int32 UMD_GetMisses() const override { return Misses; }
	virtual EUMDDefeatReason UMD_GetDefeatReason() const override { return DefeatReason; }
	virtual bool UMD_IsAutoplay() const override;
	virtual void UMD_RequestRestart() override;
	virtual float UMD_SampleTunnels(const FVector& Location, int32& OutTunnel, float& OutGroundDistance, int32& OutDepth) const override;
	virtual float UMD_GetGroundShake() const override;
	virtual bool UMD_ResolveDig(const FVector& Location) override;
	virtual void UMD_GetTunnels(TArray<FUMDTunnelInfo>& Out) const override;
	virtual void UMD_GetHoles(TArray<FUMDHoleInfo>& Out) const override;
	virtual void UMD_GetBowls(TArray<AActor*>& Out) const override;
	virtual void UMD_RegisterBowl(AActor* Bowl, bool bAdd) override;
	virtual void UMD_GetStructures(TArray<AActor*>& Out) const override;
	virtual void UMD_GetIncomingStones(TArray<FVector4>& Out) const override;
	virtual bool UMD_IsInsideCourtyard(const FVector& Location, float Margin) const override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") TSoftObjectPtr<UUMDRoundConfig> RoundConfigAsset;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float CountdownSeconds = 3.0f;
	/** Calm before 3-2-1 while the objective banner reads. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float IntroSeconds = 0.8f;
	/** -UMDShowcase (the recorded video): fixed seed whose round shows every mechanic early. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Autoplay") int32 ShowcaseSeed = 4242;
	/** -UMDShowcase round length: the video must end within 60 s from the start screen (user 2026-11-12: "end the auto play
	 *  in 1 min"). ~11 s menu + load + countdown, then this, then the victory card. 0 = the normal RoundSeconds. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Autoplay") float ShowcaseRoundSeconds = 42.0f;
	/** Defeat shot anchor: this far from the fallen structure toward the courtyard centre (outside its solid). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float DefeatFocusStandOff = 950.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float WorldKillZ = -2000.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float EndScreenAutoRestartSeconds = 7.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") int32 WorldSeed = 1066;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Autoplay") bool bAutoplayActive = false;

private:
	void LoadConfig();
	void CheckCommandLineAutoplay();
	void SetupAutoplayController();
	void SetState(EUMDState NewState);
	void TickReady();
	void TickActive(float DeltaSeconds);
	void TickEnd();
	void HandleArrival(FName StructureId);
	AActor* FindStructure(FName Id) const;
	void OpenHole(FVector Location, float Radius, bool bSinkhole);
	void Defeat(EUMDDefeatReason Reason);
	void Victory();
	void TickShots();
	void TickLifeShots();
	bool bLifeShots = false;
	bool bFrameLog = false;
	float FrameWindow = 0.0f;
	TArray<float> FrameTimes;
	UPROPERTY(Transient) TObjectPtr<class ACameraActor> LifeCam;
	void Shot(const FString& Tag);
	void LogResult() const;

	UFUNCTION() void HandleWarning(FName StructureId, FVector Location, bool bKeep);
	UFUNCTION() void HandleIncoming(FVector Target, float Seconds);
	UFUNCTION() void HandleRing(FVector BowlLocation, float Radius);
	UFUNCTION() void HandleCollapsed(int32 TunnelId, FVector Location, int32 CaveIns);
	UFUNCTION() void HandleDigStarted(FVector Location);
	UFUNCTION() void HandleBowlPlacedShot(FVector Location, int32 InHand);
	UFUNCTION() void HandleFlowStart();
	UFUNCTION() void HandleInputPulse(FName KeyId, bool bSimulated);
	void BeginFrontEnd();
	void RegisterKitFonts();
	UPROPERTY(Transient) TArray<TObjectPtr<UObject>> KitFontFaces;
	TWeakObjectPtr<AActor> LastLostStructure;
	bool bAwaitingFlow = true;
	bool bFlowBegun = false;

	UPROPERTY(Transient) TObjectPtr<UUMDEventHub> Hub;
	UPROPERTY(Transient) TObjectPtr<UUMDRoundConfig> Config;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UUMDTunnelDirector> Tunnels;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UUMDCatapultDirector> Catapult;
	UPROPERTY(VisibleAnywhere) TObjectPtr<class UUMDDawnComponent> Dawn;
	UPROPERTY(Transient) TObjectPtr<AUMDCastleBuilder> Builder;
	UPROPERTY(Transient) TArray<TObjectPtr<AActor>> Bowls;
	UPROPERTY(Transient) TArray<TObjectPtr<AActor>> HoleActors;

	TArray<FUMDHoleInfo> Holes;
	EUMDState State = EUMDState::Ready;
	EUMDDefeatReason DefeatReason = EUMDDefeatReason::None;
	float StateTime = 0.0f;
	float ActiveTime = 0.0f;
	int32 LastCountdown = -1;
	int32 WallsLost = 0;
	int32 Misses = 0;
	int32 StonesHitPlayer = 0;
	bool bKeepStanding = true;
	float ClosestCall = BIG_NUMBER;
	bool bAutoplayExit = false;
	bool bShots = false;
	int32 RunsWanted = 1;
	int32 Seed = 4242;
	TSet<FString> ShotsTaken;
	int32 ShotIndex = 0;
	float NextTimedShot = 2.0f;
	float PendingShotAt = -1.0f;
	FString PendingShotTag;
};
