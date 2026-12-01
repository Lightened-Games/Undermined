// Undermined - game mode.

#include "Core/UMDGameMode.h"
#include "Undermined.h"
#include "Core/UMDEventHub.h"
#include "Core/UMDRoundConfig.h"
#include "Gameplay/UMDTunnelDirector.h"
#include "Gameplay/UMDCatapult.h"
#include "Gameplay/UMDHole.h"
#include "World/UMDCastleBuilder.h"
#include "FX/UMDEffectActor.h"
#include "Player/UMDDefender.h"
#include "Player/UMDPlayerController.h"
#include "Player/UMDAutoplayComponent.h"
#include "Audio/UMDSynth.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/WorldSettings.h"
#include "HAL/PlatformMisc.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "Misc/App.h"
#include "FactoryKit/FactoryFlowSubsystem.h"
#include "FactoryKit/FactoryKitStyle.h"
#include "UI/UMDHUDStyle.h"
#include "Engine/FontFace.h"
#include "Fonts/CompositeFont.h"
#include "Engine/Font.h"
#include "Styling/CoreStyle.h"
#include "Engine/TargetPoint.h"
#include "Camera/CameraActor.h"
#include "World/UMDDawnComponent.h"
#include "UObject/Package.h"
#include "UObject/UObjectIterator.h"
#include "UnrealClient.h"

namespace
{
	// Rounds chained with -UMDRuns survive OpenLevel through process statics.
	int32 GRunsDone = 0;
	int32 GWins = 0;
}

AUMDGameMode::AUMDGameMode()
{
	PrimaryActorTick.bCanEverTick = true;
	DefaultPawnClass = AUMDDefender::StaticClass();
	PlayerControllerClass = AUMDPlayerController::StaticClass();
	RoundConfigAsset = TSoftObjectPtr<UUMDRoundConfig>(FSoftObjectPath(TEXT("/Game/Undermined/Data/DA_UMD_Round.DA_UMD_Round")));
	Tunnels = CreateDefaultSubobject<UUMDTunnelDirector>(TEXT("Tunnels"));
	Catapult = CreateDefaultSubobject<UUMDCatapultDirector>(TEXT("Catapult"));
	Dawn = CreateDefaultSubobject<UUMDDawnComponent>(TEXT("Dawn"));
}

void AUMDGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	Super::InitGame(MapName, Options, ErrorMessage);
	Hub = NewObject<UUMDEventHub>(this, TEXT("UMDEventHub"));
	LoadConfig();
}

void AUMDGameMode::LoadConfig()
{
	Config = RoundConfigAsset.LoadSynchronous();
	if (!Config)
	{
		UE_LOG(LogUMD, Warning, TEXT("[UMD] Round data asset missing (%s) - using code defaults"), *RoundConfigAsset.ToString());
		Config = NewObject<UUMDRoundConfig>(this);
	}
}

void AUMDGameMode::StartPlay()
{
	UWorld* World = GetWorld();
	if (AWorldSettings* WS = World->GetWorldSettings())
	{
		WS->KillZ = WorldKillZ;
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("UMDShowcase")))
	{
		Seed = ShowcaseSeed;
		if (ShowcaseRoundSeconds > 0.0f && Config)
		{
			Config = DuplicateObject<UUMDRoundConfig>(Config, this); // never touch the shared data asset
			Config->RoundSeconds = ShowcaseRoundSeconds;
		}
	}
	FParse::Value(FCommandLine::Get(), TEXT("UMDSeed="), Seed);
	Seed += GRunsDone * 101;
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Params.Owner = this;
	Builder = World->SpawnActor<AUMDCastleBuilder>(AUMDCastleBuilder::StaticClass(), FTransform::Identity, Params);
	if (Builder)
	{
		Builder->Build(*Config, WorldSeed);
	}
	Tunnels->Init(Config, Hub);
	Tunnels->OnArrived = [this](FName Id) { HandleArrival(Id); };
	Catapult->Init(Config, Hub, Seed);
	Super::StartPlay();
}

AActor* AUMDGameMode::ChoosePlayerStart_Implementation(AController* Player)
{
	for (TActorIterator<APlayerStart> It(GetWorld()); It; ++It)
	{
		return *It;
	}
	return Super::ChoosePlayerStart_Implementation(Player);
}

void AUMDGameMode::BeginPlay()
{
	Super::BeginPlay();
	FParse::Value(FCommandLine::Get(), TEXT("UMDRuns="), RunsWanted);
	bShots = FParse::Param(FCommandLine::Get(), TEXT("UMDShots"));
	bLifeShots = FParse::Param(FCommandLine::Get(), TEXT("UMDLifeShots"));
	bFrameLog = FParse::Param(FCommandLine::Get(), TEXT("UMDFrameLog"));

	Hub->OnStructureWarning.AddDynamic(this, &AUMDGameMode::HandleWarning);
	Hub->OnStoneIncoming.AddDynamic(this, &AUMDGameMode::HandleIncoming);
	Hub->OnRingAppeared.AddDynamic(this, &AUMDGameMode::HandleRing);
	Hub->OnTunnelCollapsed.AddDynamic(this, &AUMDGameMode::HandleCollapsed);
	Hub->OnDigStarted.AddDynamic(this, &AUMDGameMode::HandleDigStarted);
	Hub->OnBowlPlaced.AddDynamic(this, &AUMDGameMode::HandleBowlPlacedShot);
	Hub->OnInput.AddDynamic(this, &AUMDGameMode::HandleInputPulse);
	RegisterKitFonts();

	const FString Lib = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("asset-library"));
	if (FParse::Param(FCommandLine::Get(), TEXT("UMDExportAudio")))
	{
		UMDSynth::ExportAll(Lib / TEXT("Audio/Generated/Undermined"));
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("UMDExportMeshes")))
	{
		AUMDCastleBuilder::ExportModels(Lib / TEXT("Models/Generated/Undermined"), *Config);
	}

	// No engine debug text over the game (shader / VSM notices would end up in the recording).
	if (GEngine)
	{
		GEngine->bEnableOnScreenDebugMessages = false;
		GEngine->Exec(GetWorld(), TEXT("DisableAllScreenMessages"));
	}
	CheckCommandLineAutoplay();
	// The round waits for the FactoryKit flow: start screen -> PLAY -> intro fly-in -> HandleFlowStart (countdown).
	bAwaitingFlow = true;
}

void AUMDGameMode::RegisterKitFonts()
{
	// The start screen, menu and legend use the game's own OFL faces (Cinzel titles, Cormorant body).
	const UUMDHUDStyle* Style = LoadObject<UUMDHUDStyle>(nullptr, TEXT("/Game/Undermined/UI/DA_UMD_HUDStyle.DA_UMD_HUDStyle"));
	if (!Style)
	{
		return;
	}
	auto Make = [this](const TSoftObjectPtr<UFontFace>& Ref) -> TSharedPtr<const FCompositeFont>
	{
		UFontFace* Face = Ref.LoadSynchronous();
		if (!Face)
		{
			return nullptr;
		}
		KitFontFaces.AddUnique(Face);
		TSharedPtr<FCompositeFont> C = MakeShared<FCompositeFont>();
		FTypefaceEntry& E = C->DefaultTypeface.Fonts.AddDefaulted_GetRef();
		E.Name = TEXT("Regular");
		E.Font = FFontData(Face);
		// Glyphs the period faces lack (arrows in the menu hint) come from the engine's default face.
		if (const UFont* Fallback = Cast<UFont>(FCoreStyle::GetDefaultFontStyle("Regular", 10).FontObject))
		{
			if (const FCompositeFont* FC = Fallback->GetCompositeFont())
			{
				C->FallbackTypeface.Typeface = FC->DefaultTypeface;
			}
		}
		return C;
	};
	if (TSharedPtr<const FCompositeFont> Title = Make(Style->LabelFace)) { FactoryKitStyle::FontOverrides().Add(TEXT("Bold"), Title); }
	if (TSharedPtr<const FCompositeFont> Body = Make(Style->BodyFace)) { FactoryKitStyle::FontOverrides().Add(TEXT("Regular"), Body); }
}

void AUMDGameMode::BeginFrontEnd()
{
	bFlowBegun = true;
	Hub->OnFrontEnd.Broadcast(true);
	if (UFactoryFlowSubsystem* Flow = UFactoryFlowSubsystem::Get(this))
	{
		Flow->OnStartGame.AddDynamic(this, &AUMDGameMode::HandleFlowStart);
		Flow->Begin(bAutoplayActive);
	}
	else
	{
		HandleFlowStart();
	}
}

void AUMDGameMode::HandleFlowStart()
{
	if (!bAwaitingFlow)
	{
		return;
	}
	bAwaitingFlow = false;
	Hub->OnFrontEnd.Broadcast(false);
	SetState(EUMDState::Ready);
}

void AUMDGameMode::HandleInputPulse(FName KeyId, bool bSimulated)
{
	if (UFactoryFlowSubsystem* Flow = UFactoryFlowSubsystem::Get(this))
	{
		Flow->PulseLegend(KeyId);
	}
}

bool AUMDGameMode::UMD_IsAutoplay() const
{
	const UFactoryFlowSubsystem* Flow = UFactoryFlowSubsystem::Get(this);
	return bAutoplayActive && (!Flow || Flow->IsBotDriving());
}

void AUMDGameMode::CheckCommandLineAutoplay()
{
	bAutoplayExit = FParse::Param(FCommandLine::Get(), TEXT("autoplayexit")) || FParse::Param(FCommandLine::Get(), TEXT("UMDExit"));
	if (FParse::Param(FCommandLine::Get(), TEXT("autoplay")) || bAutoplayExit || FParse::Param(FCommandLine::Get(), TEXT("UMDShowcase")))
	{
		UE_LOG(LogUMD, Warning, TEXT("Autoplay mode requested via command line."));
		bAutoplayActive = true;
		SetupAutoplayController();
	}
}

void AUMDGameMode::SetupAutoplayController()
{
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		if (APlayerController* PC = It->Get())
		{
			if (UUMDAutoplayComponent* Bot = PC->FindComponentByClass<UUMDAutoplayComponent>())
			{
				Bot->SetBotEnabled(true);
			}
		}
	}
}

void AUMDGameMode::SetState(EUMDState NewState)
{
	const EUMDState Old = State;
	State = NewState;
	StateTime = 0.0f;
	if (NewState == EUMDState::Ready)
	{
		LastCountdown = -1;
	}
	UE_LOG(LogUMD, Log, TEXT("[UMD] State -> %s"), *UEnum::GetValueAsString(NewState));
	Hub->OnStateChanged.Broadcast(NewState, Old);
	if (NewState == EUMDState::Victory || NewState == EUMDState::Defeat)
	{
		LogResult();
	}
}

float AUMDGameMode::UMD_GetCountdownRemaining() const
{
	return State == EUMDState::Ready ? FMath::Max(0.0f, IntroSeconds + CountdownSeconds - StateTime) : 0.0f;
}

float AUMDGameMode::UMD_GetTimeLeft() const
{
	return FMath::Max(0.0f, Config->RoundSeconds - ActiveTime);
}

int32 AUMDGameMode::UMD_GetCaveIns() const
{
	return Tunnels ? Tunnels->GetCaveIns() : 0;
}

void AUMDGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (bFrameLog)
	{
		// QA (-UMDFrameLog): real frame times per 5 s window, to see where hitches cluster.
		const float Ms = FApp::GetDeltaTime() * 1000.0f;
		FrameTimes.Add(Ms);
		FrameWindow += FApp::GetDeltaTime();
		if (FrameWindow >= 5.0f)
		{
			FrameTimes.Sort();
			float Sum = 0.0f; int32 Over = 0;
			for (float F : FrameTimes) { Sum += F; Over += F > 50.0f ? 1 : 0; }
			UE_LOG(LogUMD, Log, TEXT("[UMD] Frames %s: avg %.1f ms p95 %.1f max %.1f over50=%d n=%d"), bAwaitingFlow ? TEXT("frontend") : *UEnum::GetValueAsString(State),
				Sum / FrameTimes.Num(), FrameTimes[FMath::Min(FrameTimes.Num() - 1, FrameTimes.Num() * 95 / 100)], FrameTimes.Last(), Over, FrameTimes.Num());
			FrameTimes.Reset();
			FrameWindow = 0.0f;
		}
	}
	if (bAwaitingFlow)
	{
		const APlayerController* PC = GetWorld()->GetFirstPlayerController();
		if (!bFlowBegun && PC && PC->GetPawn())
		{
			BeginFrontEnd();
		}
		return;
	}
	StateTime += DeltaSeconds;
	if (Dawn && Config)
	{
		// Blue hour until the round starts; the sky lightens with the relief clock; Victory brings the sunrise.
		const bool bWon = State == EUMDState::Victory;
		Dawn->SetProgress(bWon ? 1.0f : ActiveTime / FMath::Max(Config->RoundSeconds, 1.0f), bWon);
	}
	switch (State)
	{
	case EUMDState::Ready:  TickReady(); break;
	case EUMDState::Active: TickActive(DeltaSeconds); break;
	default:                TickEnd(); break;
	}
	TickShots();
}

void AUMDGameMode::TickReady()
{
	const float Remaining = UMD_GetCountdownRemaining();
	if (Remaining <= CountdownSeconds)
	{
		const int32 Whole = FMath::CeilToInt(Remaining);
		if (Whole != LastCountdown)
		{
			LastCountdown = Whole;
			Hub->OnCountdown.Broadcast(Whole);
		}
	}
	if (Remaining <= 0.0f)
	{
		SetState(EUMDState::Active);
	}
}

void AUMDGameMode::TickActive(float DeltaSeconds)
{
	ActiveTime += DeltaSeconds;
	Tunnels->Advance(ActiveTime, DeltaSeconds);
	if (State != EUMDState::Active)
	{
		return; // an arrival ended the round
	}

	APawn* Pawn = GetWorld()->GetFirstPlayerController() ? GetWorld()->GetFirstPlayerController()->GetPawn() : nullptr;
	FVector Impact;
	if (Catapult->Advance(ActiveTime, DeltaSeconds, Pawn ? Pawn->GetActorLocation() : FVector::ZeroVector, Impact))
	{
		bool bHit = false;
		if (Pawn && FVector::Dist2D(Pawn->GetActorLocation(), Impact) <= Config->CatapultHitRadius)
		{
			if (IUMDDefenderControls* D = Cast<IUMDDefenderControls>(Pawn))
			{
				D->UMD_Knockdown(Impact);
				bHit = true;
				++StonesHitPlayer;
			}
		}
		UE_LOG(LogUMD, Log, TEXT("[UMD] Stone landed %s hitPlayer=%d"), *Impact.ToCompactString(), bHit);
		if (Builder)
		{
			Builder->ReactToImpact(Impact);
		}
		Hub->OnStoneImpact.Broadcast(Impact, bHit);
		if (bShots && !ShotsTaken.Contains(TEXT("stone"))) { PendingShotTag = TEXT("stone"); PendingShotAt = StateTime + 0.25f; }
	}

	if (ActiveTime >= Config->RoundSeconds)
	{
		Victory();
	}
}

void AUMDGameMode::TickEnd()
{
	if (!bAutoplayActive || StateTime < EndScreenAutoRestartSeconds)
	{
		return;
	}
	++GRunsDone;
	GWins += State == EUMDState::Victory ? 1 : 0;
	if (bAutoplayExit && GRunsDone >= RunsWanted)
	{
		UE_LOG(LogUMD, Warning, TEXT("Autoplay finished: %d/%d wins - exiting."), GWins, GRunsDone);
		bAutoplayActive = false;
		if (FParse::Param(FCommandLine::Get(), TEXT("UMDDumpPackages")))
		{
			// QA: every /Game package the session actually loaded (feeds the audit's dependency roots).
			TArray<FString> Loaded;
			for (TObjectIterator<UPackage> It; It; ++It)
			{
				const FString Name = It->GetName();
				if (Name.StartsWith(TEXT("/Game/")))
				{
					Loaded.Add(Name);
				}
			}
			Loaded.Sort();
			FFileHelper::SaveStringArrayToFile(Loaded, *(FPaths::ProjectSavedDir() / TEXT("runtime_packages.txt")));
			UE_LOG(LogUMD, Warning, TEXT("[UMD] Dumped %d runtime packages."), Loaded.Num());
		}
		FPlatformMisc::RequestExit(false, TEXT("UnderminedAutoplay"));
		return;
	}
	bAutoplayActive = false;
	UMD_RequestRestart();
}

void AUMDGameMode::UMD_RequestRestart()
{
	UGameplayStatics::SetGlobalTimeDilation(this, 1.0f);
	if (UFactoryFlowSubsystem* Flow = UFactoryFlowSubsystem::Get(this))
	{
		Flow->MarkRestart(); // R restarts to the countdown; no menu or intro replay
	}
	UGameplayStatics::OpenLevel(this, FName(*UGameplayStatics::GetCurrentLevelName(this, true)));
}

float AUMDGameMode::UMD_SampleTunnels(const FVector& Location, int32& OutTunnel, float& OutGroundDistance, int32& OutDepth) const
{
	return Tunnels->Sample(Location, OutTunnel, OutGroundDistance, OutDepth);
}

float AUMDGameMode::UMD_GetGroundShake() const
{
	return Catapult->GetShake();
}

void AUMDGameMode::UMD_GetTunnels(TArray<FUMDTunnelInfo>& Out) const
{
	Tunnels->GetInfos(Out);
}

void AUMDGameMode::UMD_GetHoles(TArray<FUMDHoleInfo>& Out) const
{
	// Holes plus the courtyard dressing: everything a bowl, a dig or the bot must keep clear of.
	Out = Holes;
	if (Builder)
	{
		for (const FVector4& O : Builder->GetObstacles())
		{
			FUMDHoleInfo H;
			H.Location = FVector(O.X, O.Y, 0.0f);
			H.Radius = O.W;
			Out.Add(H);
		}
	}
}

void AUMDGameMode::UMD_GetBowls(TArray<AActor*>& Out) const
{
	Out.Reset();
	for (AActor* B : Bowls)
	{
		if (IsValid(B)) { Out.Add(B); }
	}
}

void AUMDGameMode::UMD_RegisterBowl(AActor* Bowl, bool bAdd)
{
	if (bAdd) { Bowls.AddUnique(Bowl); }
	else { Bowls.Remove(Bowl); }
}

void AUMDGameMode::UMD_GetStructures(TArray<AActor*>& Out) const
{
	Out.Reset();
	if (Builder)
	{
		for (AActor* A : Builder->GetStructures()) { Out.Add(A); }
	}
}

void AUMDGameMode::UMD_GetIncomingStones(TArray<FVector4>& Out) const
{
	Catapult->GetIncoming(Out);
}

bool AUMDGameMode::UMD_IsInsideCourtyard(const FVector& Location, float Margin) const
{
	const float H = Config->CourtyardHalf - Margin;
	return FMath::Abs(Location.X) <= H && FMath::Abs(Location.Y) <= H;
}

AActor* AUMDGameMode::FindStructure(FName Id) const
{
	if (!Builder) { return nullptr; }
	for (AActor* A : Builder->GetStructures())
	{
		const IUMDUndermineable* U = Cast<IUMDUndermineable>(A);
		if (U && U->UMD_GetStructureId() == Id) { return A; }
	}
	return nullptr;
}

void AUMDGameMode::OpenHole(FVector Location, float Radius, bool bSinkhole)
{
	// Keep a walkable lip along the walls and the keep so the courtyard never closes off.
	const float Lip = Config->HoleWallLip;
	const float Body = Radius * 0.82f;
	const float H = Config->CourtyardHalf - Body - Lip;
	Location.X = FMath::Clamp(Location.X, -H, H);
	Location.Y = FMath::Clamp(Location.Y, -H, H);
	const FVector K(Config->KeepCentre.X, Config->KeepCentre.Y, 0.0f);
	const float KeepClear = Config->KeepHalf.X + Body + Lip + 30.0f;
	FVector FromKeep = FVector(Location.X, Location.Y, 0.0f) - K;
	if (FromKeep.Size2D() < KeepClear)
	{
		FromKeep = FromKeep.IsNearlyZero() ? FVector(0, -1, 0) : FromKeep.GetSafeNormal2D();
		Location = K + FromKeep * KeepClear;
	}
	Location.Z = 0.0f;
	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (AUMDHole* Hole = GetWorld()->SpawnActor<AUMDHole>(AUMDHole::StaticClass(), FTransform(Location), P))
	{
		Hole->Init(Radius, bSinkhole, Holes.Num() * 37 + 11);
		HoleActors.Add(Hole);
		FUMDHoleInfo Info;
		Info.Location = Location;
		Info.Radius = Radius;
		Info.bSinkhole = bSinkhole;
		Holes.Add(Info);
	}
	// Bowls the ground swallowed go back to the defender's hands.
	APawn* Pawn = GetWorld()->GetFirstPlayerController() ? GetWorld()->GetFirstPlayerController()->GetPawn() : nullptr;
	IUMDDefenderControls* Def = Pawn ? Cast<IUMDDefenderControls>(Pawn) : nullptr;
	for (AActor* B : TArray<TObjectPtr<AActor>>(Bowls))
	{
		IUMDBowlSensor* W = Cast<IUMDBowlSensor>(B);
		if (W && !W->UMD_IsLifting() && FVector::Dist2D(B->GetActorLocation(), Location) < Radius)
		{
			W->UMD_Lift();
			if (Def) { Def->UMD_ReturnBowl(); }
		}
	}
}

bool AUMDGameMode::UMD_ResolveDig(const FVector& Location)
{
	if (State != EUMDState::Active)
	{
		return false;
	}
	FVector CaveCentre = Location;
	const int32 Hits = Tunnels->TryCollapse(Location, CaveCentre);
	const bool bHit = Hits > 0;
	if (bHit)
	{
		AUMDEffectActor::Spawn(GetWorld(), EUMDEffect::CaveIn, CaveCentre + FVector(0, 0, 20), 1.0f + 0.2f * (Hits - 1), UMD_GetCaveIns() * 7);
		OpenHole(CaveCentre, Config->SinkholeRadius * (Hits > 1 ? 1.2f : 1.0f), true);
		ClosestCall = FMath::Min(ClosestCall, Tunnels->GetLastCollapseMargin());
	}
	else
	{
		++Misses;
		AUMDEffectActor::Spawn(GetWorld(), EUMDEffect::MissThud, Location + FVector(0, 0, 10), 1.0f, Misses * 5);
		OpenHole(Location, Config->PitRadius, false);
	}
	UE_LOG(LogUMD, Log, TEXT("[UMD] Dig at %s -> %s (cave-ins %d, misses %d)"), *Location.ToCompactString(), bHit ? TEXT("CAVE-IN") : TEXT("miss"), UMD_GetCaveIns(), Misses);
	Hub->OnDigFinished.Broadcast(Location, bHit);
	return bHit;
}

void AUMDGameMode::HandleArrival(FName StructureId)
{
	if (State != EUMDState::Active)
	{
		return;
	}
	AActor* A = FindStructure(StructureId);
	IUMDUndermineable* U = A ? Cast<IUMDUndermineable>(A) : nullptr;
	if (!U || !U->UMD_IsStanding())
	{
		UE_LOG(LogUMD, Log, TEXT("[UMD] %s already fallen - the tunnel finds rubble"), *StructureId.ToString());
		return;
	}
	U->UMD_Collapse();
	LastLostStructure = A;
	const bool bKeep = U->UMD_GetKind() == EUMDStructureKind::Keep;
	if (bKeep)
	{
		bKeepStanding = false;
	}
	else
	{
		++WallsLost;
	}
	UE_LOG(LogUMD, Log, TEXT("[UMD] %s COLLAPSED (walls lost %d, keep %s)"), *StructureId.ToString(), WallsLost, bKeepStanding ? TEXT("standing") : TEXT("FALLEN"));
	Hub->OnStructureLost.Broadcast(StructureId, A->GetActorLocation(), bKeep);
	if (bShots && !ShotsTaken.Contains(TEXT("collapse"))) { PendingShotTag = TEXT("collapse"); PendingShotAt = StateTime + 1.4f; }
	if (bKeep)
	{
		Defeat(EUMDDefeatReason::KeepFell);
	}
	else if (WallsLost > Config->MaxWallsLost)
	{
		Defeat(EUMDDefeatReason::WallsBreached);
	}
}

void AUMDGameMode::HandleWarning(FName StructureId, FVector Location, bool bKeep)
{
	AActor* A = FindStructure(StructureId);
	if (IUMDUndermineable* U = A ? Cast<IUMDUndermineable>(A) : nullptr)
	{
		if (U->UMD_IsStanding())
		{
			U->UMD_OnUndermineWarning();
			if (bShots && !ShotsTaken.Contains(TEXT("warning"))) { PendingShotTag = TEXT("warning"); PendingShotAt = StateTime + 1.0f; }
		}
	}
}

void AUMDGameMode::HandleIncoming(FVector Target, float Seconds)
{
	if (Builder)
	{
		Builder->SwingCatapult();
	}
	if (bShots && !ShotsTaken.Contains(TEXT("incoming"))) { PendingShotTag = TEXT("incoming"); PendingShotAt = StateTime + Seconds * 0.6f; }
}

void AUMDGameMode::HandleRing(FVector BowlLocation, float Radius)
{
	if (bShots && !ShotsTaken.Contains(TEXT("rings"))) { PendingShotTag = TEXT("rings"); PendingShotAt = StateTime + 1.2f; }
}

void AUMDGameMode::HandleCollapsed(int32 TunnelId, FVector Location, int32 CaveIns)
{
	if (Builder)
	{
		Builder->DropSapperRelic(Location);
	}
	if (bShots && !ShotsTaken.Contains(TEXT("cavein"))) { PendingShotTag = TEXT("cavein"); PendingShotAt = StateTime + 0.5f; }
}

void AUMDGameMode::HandleDigStarted(FVector Location)
{
	// QA only: -UMDDigShotAt=<s> moves the dig frame to another phase of the stroke.
	static float DigShotAt = 1.22f;
	static const bool bDigShotAt = FParse::Value(FCommandLine::Get(), TEXT("UMDDigShotAt="), DigShotAt);
	(void)bDigShotAt;
	if (bShots && !ShotsTaken.Contains(TEXT("dig"))) { PendingShotTag = TEXT("dig"); PendingShotAt = StateTime + DigShotAt; }
}

void AUMDGameMode::HandleBowlPlacedShot(FVector Location, int32 InHand)
{
	// QA: the kneel, just after the bowl touches the ground.
	if (bShots && !ShotsTaken.Contains(TEXT("kneel"))) { PendingShotTag = TEXT("kneel"); PendingShotAt = StateTime + 0.15f; }
}

void AUMDGameMode::Defeat(EUMDDefeatReason Reason)
{
	if (State != EUMDState::Active) { return; }
	DefeatReason = Reason;
	SetState(EUMDState::Defeat);
	if (UFactoryFlowSubsystem* Flow = UFactoryFlowSubsystem::Get(this))
	{
		// Push in on the cause: the structure that just fell.
		AActor* Pawn = GetWorld()->GetFirstPlayerController() ? GetWorld()->GetFirstPlayerController()->GetPawn() : nullptr;
		AActor* Focus = Pawn;
		if (LastLostStructure.IsValid())
		{
			// A marker on the fallen structure facing out from the courtyard centre, so the shot's
			// "behind the anchor" offsets always place the camera inside the courtyard looking at the rubble.
			const FVector At = LastLostStructure->GetActorLocation();
			const FVector Out = (At - FVector(0.0f, 0.0f, At.Z)).GetSafeNormal2D();
			FActorSpawnParameters P;
			P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			// Stand the marker in the courtyard, clear of the structure's blocking volume: the shot camera sweeps out
			// from its anchor, and an anchor inside the keep's capsule left the camera inside the keep (black frame).
			const FVector Stand = FVector(At.X, At.Y, 0.0f) - Out * DefeatFocusStandOff;
			Focus = GetWorld()->SpawnActor<ATargetPoint>(ATargetPoint::StaticClass(), FTransform(Out.IsNearlyZero() ? FRotator::ZeroRotator : Out.Rotation(), Stand), P);
		}
		Flow->PlayEnding(false, Focus ? Focus : Pawn);
	}
}

void AUMDGameMode::Victory()
{
	if (State != EUMDState::Active) { return; }
	SetState(EUMDState::Victory);
	if (UFactoryFlowSubsystem* Flow = UFactoryFlowSubsystem::Get(this))
	{
		Flow->PlayEnding(true, GetWorld()->GetFirstPlayerController() ? GetWorld()->GetFirstPlayerController()->GetPawn() : nullptr);
	}
}

void AUMDGameMode::LogResult() const
{
	UE_LOG(LogUMD, Warning, TEXT("[UMD] RESULT run=%d result=%s reason=%d time=%.1f caveins=%d misses=%d wallsLost=%d keep=%d stonesHit=%d closestCall=%.1fs seed=%d"),
		GRunsDone + 1, State == EUMDState::Victory ? TEXT("VICTORY") : TEXT("DEFEAT"), static_cast<int32>(DefeatReason), ActiveTime,
		UMD_GetCaveIns(), Misses, WallsLost, bKeepStanding ? 1 : 0, StonesHitPlayer, ClosestCall == BIG_NUMBER ? -1.0f : ClosestCall, Seed);
}

void AUMDGameMode::Shot(const FString& Tag)
{
	if (ShotsTaken.Contains(Tag))
	{
		return;
	}
	ShotsTaken.Add(Tag);
	const FString Name = FString::Printf(TEXT("UMD_%02d_%s.png"), ShotIndex++, *Tag);
	FScreenshotRequest::RequestScreenshot(Name, true, false);
	UE_LOG(LogUMD, Log, TEXT("[UMD] Screenshot %s"), *Name);
}

void AUMDGameMode::TickLifeShots()
{
	// QA (-UMDLifeShots): close-ups of the Life-plan details for the C5 review, then the view returns to the pawn.
	struct FView { const TCHAR* Tag; FVector Eye; FVector At; };
	static const FView Views[] = {
		{ TEXT("life_sentry"), FVector(-300.0f, 600.0f, 260.0f), FVector(0.0f, 2400.0f, 820.0f) },
		{ TEXT("life_guardpost"), FVector(1560.0f, -1380.0f, 170.0f), FVector(1650.0f, -1250.0f, 86.0f) },
		{ TEXT("life_tally"), FVector(260.0f, 0.0f, 150.0f), FVector(300.0f, Config ? Config->KeepCentre.Y - Config->KeepHalf.X - 230.0f : 78.0f, 0.0f) },
		{ TEXT("life_firepit"), FVector(-1250.0f, -1300.0f, 220.0f), FVector(-1600.0f, -1600.0f, 80.0f) } };
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (!PC || State != EUMDState::Active)
	{
		return;
	}
	const int32 Slot = FMath::FloorToInt((ActiveTime - 3.0f) / 1.5f);
	if (Slot < 0)
	{
		return;
	}
	if (Slot >= UE_ARRAY_COUNT(Views))
	{
		if (LifeCam) { PC->SetViewTarget(PC->GetPawn()); LifeCam->Destroy(); LifeCam = nullptr; bLifeShots = false; }
		return;
	}
	if (!LifeCam)
	{
		LifeCam = GetWorld()->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), FTransform::Identity);
	}
	const FView& V = Views[Slot];
	LifeCam->SetActorLocationAndRotation(V.Eye, (V.At - V.Eye).Rotation());
	PC->SetViewTarget(LifeCam);
	if (FMath::Fmod(ActiveTime - 3.0f, 1.5f) > 1.0f)
	{
		Shot(V.Tag);
	}
}

void AUMDGameMode::TickShots()
{
	if (bLifeShots)
	{
		TickLifeShots();
	}
	if (!bShots)
	{
		return;
	}
	if (State == EUMDState::Ready && StateTime > 0.8f) { Shot(TEXT("banner")); }
	if (State == EUMDState::Ready && UMD_GetCountdownRemaining() < 2.5f && UMD_GetCountdownRemaining() > 1.5f) { Shot(TEXT("countdown")); }
	if (State == EUMDState::Active)
	{
		if (ActiveTime >= NextTimedShot)
		{
			Shot(FString::Printf(TEXT("play%03d"), FMath::RoundToInt(ActiveTime)));
			NextTimedShot += 15.0f;
		}
		if (PendingShotAt >= 0.0f && StateTime >= PendingShotAt)
		{
			PendingShotAt = -1.0f;
			Shot(PendingShotTag);
		}
	}
	if (State == EUMDState::Victory && StateTime > 1.6f) { Shot(TEXT("victory")); }
	if (State == EUMDState::Defeat && StateTime > 1.6f) { Shot(TEXT("defeat")); }
}
