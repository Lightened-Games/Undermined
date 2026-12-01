// Undermined - game feel and sound.

#include "Feedback/UMDFeedbackComponent.h"
#include "Feedback/UMDCameraShakes.h"
#include "Audio/UMDSynth.h"
#include "Core/UMDWorld.h"
#include "Components/AudioComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"

UUMDFeedbackComponent::UUMDFeedbackComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UUMDFeedbackComponent::BeginPlay()
{
	Super::BeginPlay();
	// Synthesise once per session.
	Bank.Add(TEXT("Tick"), UMDSynth::CountdownDrum(false));
	Bank.Add(TEXT("Go"), UMDSynth::CountdownDrum(true));
	for (int32 i = 0; i < 4; ++i) { Bank.Add(FName(*FString::Printf(TEXT("Step%d"), i)), UMDSynth::Footstep(40 + i)); }
	Bank.Add(TEXT("Set"), UMDSynth::BowlSet(2));
	Bank.Add(TEXT("Lift"), UMDSynth::BowlLift(3));
	Bank.Add(TEXT("Ping"), UMDSynth::RingPing(0));
	Bank.Add(TEXT("Dig0"), UMDSynth::DigStroke(5));
	Bank.Add(TEXT("Dig1"), UMDSynth::DigStroke(15));
	Bank.Add(TEXT("CaveIn"), UMDSynth::CaveIn(6));
	Bank.Add(TEXT("Miss"), UMDSynth::MissThump(7));
	Bank.Add(TEXT("Whistle"), UMDSynth::StoneWhistle(1.8f));
	Bank.Add(TEXT("Impact"), UMDSynth::StoneImpact(8));
	Bank.Add(TEXT("Creak"), UMDSynth::Creak(9));
	Bank.Add(TEXT("CollapseWall"), UMDSynth::Collapse(1.0f, 10));
	Bank.Add(TEXT("CollapseKeep"), UMDSynth::Collapse(2.0f, 11));
	Bank.Add(TEXT("Hit"), UMDSynth::Hit(12));
	Bank.Add(TEXT("Horns"), UMDSynth::Horns());
	Bank.Add(TEXT("Toll"), UMDSynth::Toll());

	if (UUMDEventHub* Hub = UMD::Hub(this))
	{
		Hub->OnStateChanged.AddDynamic(this, &UUMDFeedbackComponent::HandleState);
		Hub->OnCountdown.AddDynamic(this, &UUMDFeedbackComponent::HandleCountdown);
		Hub->OnBowlPlaced.AddDynamic(this, &UUMDFeedbackComponent::HandleBowlPlaced);
		Hub->OnBowlLifted.AddDynamic(this, &UUMDFeedbackComponent::HandleBowlLifted);
		Hub->OnRingAppeared.AddDynamic(this, &UUMDFeedbackComponent::HandleRing);
		Hub->OnStoneIncoming.AddDynamic(this, &UUMDFeedbackComponent::HandleIncoming);
		Hub->OnStoneImpact.AddDynamic(this, &UUMDFeedbackComponent::HandleImpact);
		Hub->OnDigStroke.AddDynamic(this, &UUMDFeedbackComponent::HandleDigStroke);
		Hub->OnDigFinished.AddDynamic(this, &UUMDFeedbackComponent::HandleDigFinished);
		Hub->OnStructureWarning.AddDynamic(this, &UUMDFeedbackComponent::HandleWarning);
		Hub->OnStructureLost.AddDynamic(this, &UUMDFeedbackComponent::HandleLost);
		Hub->OnFrontEnd.AddDynamic(this, &UUMDFeedbackComponent::HandleFrontEnd);
		bBound = true;
	}
	Ambience = UMDSynth::PlayLoop(this, UMDSynth::SiegeBed(14.0f, 13), AmbienceVolume);
	Shimmer = UMDSynth::PlayLoop(this, UMDSynth::WaterShimmer(6.0f, 4), 0.0f);
	MusicPad = UMDSynth::PlayLoop(this, UMDSynth::MusicPad(16.0f, 5), 0.001f);
	MusicPulse = UMDSynth::PlayLoop(this, UMDSynth::MusicPulse(16.0f, 9), 0.001f);
}

void UUMDFeedbackComponent::EndPlay(const EEndPlayReason::Type Reason)
{
	if (HitStopHandle.IsValid())
	{
		FTSTicker::GetCoreTicker().RemoveTicker(HitStopHandle);
		HitStopHandle.Reset();
	}
	if (bBound)
	{
		if (UUMDEventHub* Hub = UMD::Hub(this))
		{
			Hub->OnStateChanged.RemoveAll(this); Hub->OnCountdown.RemoveAll(this); Hub->OnBowlPlaced.RemoveAll(this); Hub->OnBowlLifted.RemoveAll(this);
			Hub->OnRingAppeared.RemoveAll(this); Hub->OnStoneIncoming.RemoveAll(this); Hub->OnStoneImpact.RemoveAll(this);
			Hub->OnDigStroke.RemoveAll(this); Hub->OnDigFinished.RemoveAll(this); Hub->OnStructureWarning.RemoveAll(this); Hub->OnStructureLost.RemoveAll(this);
		}
	}
	Super::EndPlay(Reason);
}

void UUMDFeedbackComponent::Play(const TArray<float>& Buffer, float Volume)
{
	UMDSynth::Play(this, Buffer, Volume);
}

float UUMDFeedbackComponent::DistanceToPawn(const FVector& Location) const
{
	const APlayerController* PC = Cast<APlayerController>(GetOwner());
	const APawn* P = PC ? PC->GetPawn() : nullptr;
	return P ? FVector::Dist2D(P->GetActorLocation(), Location) : 0.0f;
}

void UUMDFeedbackComponent::HitStop(float RealSeconds)
{
	UWorld* World = GetWorld();
	if (!World || HitStopHandle.IsValid())
	{
		return;
	}
	UGameplayStatics::SetGlobalTimeDilation(World, HitStopDilation);
	TWeakObjectPtr<UWorld> WeakWorld(World);
	HitStopHandle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([this, WeakWorld](float) -> bool
	{
		if (WeakWorld.IsValid())
		{
			UGameplayStatics::SetGlobalTimeDilation(WeakWorld.Get(), 1.0f);
		}
		HitStopHandle.Reset();
		return false;
	}), RealSeconds);
}

void UUMDFeedbackComponent::Shake(TSubclassOf<UCameraShakeBase> ShakeClass, float Scale)
{
	APlayerController* PC = Cast<APlayerController>(GetOwner());
	if (PC && PC->PlayerCameraManager && Scale > 0.01f)
	{
		PC->PlayerCameraManager->StartCameraShake(ShakeClass, Scale);
	}
}

void UUMDFeedbackComponent::PlayFootstep()
{
	const FName Key(*FString::Printf(TEXT("Step%d"), (StepSeed++) % 4));
	if (const TArray<float>* B = Bank.Find(Key))
	{
		Play(*B, FootstepVolume);
	}
}

void UUMDFeedbackComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	// Water shimmer follows the strongest tremble among the placed bowls (you hear the water you're watching).
	float Max = 0.0f;
	if (IUMDMatchInfo* M = UMD::Match(this))
	{
		TArray<AActor*> Bowls;
		M->UMD_GetBowls(Bowls);
		for (AActor* A : Bowls)
		{
			if (const IUMDBowlSensor* B = Cast<IUMDBowlSensor>(A))
			{
				const FUMDReading R = B->UMD_GetReading();
				const float Near = 1.0f - FMath::Clamp(DistanceToPawn(R.Centre) / 2200.0f, 0.0f, 0.7f);
				Max = FMath::Max(Max, FMath::Min(R.Tremble, 1.0f) * Near);
			}
		}
		if (M->UMD_GetState() != EUMDState::Active)
		{
			Max = 0.0f;
		}
	}
	ShimmerLevel = FMath::FInterpTo(ShimmerLevel, Max, DeltaTime, 3.0f);

	// Music: pad in the menu and play; pulse joins in play and swells after a structure warning; both fall away
	// under the horns (Victory) and the toll (Defeat).
	const IUMDMatchInfo* Mi = UMD::Match(this);
	const EUMDState St = Mi ? Mi->UMD_GetState() : EUMDState::Ready;
	const bool bEnded = !bFrontEnd && (St == EUMDState::Victory || St == EUMDState::Defeat);
	Tension = FMath::Max(0.0f, Tension - DeltaTime / FMath::Max(MusicTensionSeconds, 0.1f));
	const float PadWant = bEnded ? 0.0f : MusicPadVolume;
	const float PulseWant = (bFrontEnd || bEnded) ? 0.0f : FMath::Lerp(MusicPulseVolume, MusicTensionVolume, Tension);
	PadLevel = FMath::FInterpTo(PadLevel, PadWant, DeltaTime, MusicFadeSpeed);
	PulseLevel = FMath::FInterpTo(PulseLevel, PulseWant, DeltaTime, MusicFadeSpeed);
	if (MusicPad) { MusicPad->SetVolumeMultiplier(FMath::Max(0.001f, PadLevel)); }
	if (MusicPulse) { MusicPulse->SetVolumeMultiplier(FMath::Max(0.001f, PulseLevel)); }
	if (Shimmer)
	{
		Shimmer->SetVolumeMultiplier(FMath::Max(0.001f, ShimmerLevel * ShimmerMaxVolume));
	}
}

void UUMDFeedbackComponent::HandleState(EUMDState NewState, EUMDState OldState)
{
	if (NewState == EUMDState::Victory)
	{
		Play(Bank[TEXT("Horns")], 0.9f);
	}
	else if (NewState == EUMDState::Defeat)
	{
		Play(Bank[TEXT("Toll")], 0.9f);
	}
	if (Ambience)
	{
		Ambience->SetVolumeMultiplier(NewState == EUMDState::Active ? AmbienceVolume : AmbienceVolume * 0.6f);
	}
}

void UUMDFeedbackComponent::HandleCountdown(int32 SecondsLeft)
{
	Play(SecondsLeft > 0 ? Bank[TEXT("Tick")] : Bank[TEXT("Go")], 0.7f);
}

void UUMDFeedbackComponent::HandleBowlPlaced(FVector Location, int32 InHand)
{
	Play(Bank[TEXT("Set")], 0.75f);
}

void UUMDFeedbackComponent::HandleBowlLifted(FVector Location, int32 InHand)
{
	Play(Bank[TEXT("Lift")], 0.7f);
}

void UUMDFeedbackComponent::HandleRing(FVector BowlLocation, float Radius)
{
	const float Now = UMD::Now(this);
	if (Now - LastRingPing > 0.6f)
	{
		LastRingPing = Now;
		Play(Bank[TEXT("Ping")], 0.5f);
	}
}

void UUMDFeedbackComponent::HandleIncoming(FVector Target, float Seconds)
{
	Play(Bank[TEXT("Whistle")], 0.75f);
}

void UUMDFeedbackComponent::HandleImpact(FVector Location, bool bHitPlayer)
{
	Play(Bank[TEXT("Impact")], 0.95f);
	const float D = DistanceToPawn(Location);
	Shake(UUMDShakeImpact::StaticClass(), FMath::Clamp(1.2f - D / StoneShakeRadius, 0.25f, 1.2f));
	if (bHitPlayer)
	{
		Play(Bank[TEXT("Hit")], 0.8f);
		Shake(UUMDShakeHeavy::StaticClass(), 0.7f);
		HitStop(HitStopSeconds);
		if (UUMDEventHub* Hub = UMD::Hub(this))
		{
			Hub->OnVignette.Broadcast(1.0f);
		}
	}
}

void UUMDFeedbackComponent::HandleDigStroke(FVector Location)
{
	Play(Bank[(StepSeed++ % 2) ? TEXT("Dig0") : TEXT("Dig1")], 0.75f);
	Shake(UUMDShakeMicro::StaticClass(), 0.45f);
}

void UUMDFeedbackComponent::HandleDigFinished(FVector Location, bool bHit)
{
	if (bHit)
	{
		Play(Bank[TEXT("CaveIn")], 1.0f);
		Shake(UUMDShakeHeavy::StaticClass(), 0.55f);
		HitStop(HitStopSeconds);
	}
	else
	{
		Play(Bank[TEXT("Miss")], 0.7f);
		Shake(UUMDShakeMicro::StaticClass(), 0.6f);
	}
}

void UUMDFeedbackComponent::HandleFrontEnd(bool bInFrontEnd)
{
	bFrontEnd = bInFrontEnd;
}

void UUMDFeedbackComponent::HandleWarning(FName StructureId, FVector Location, bool bKeep)
{
	Tension = 1.0f;
	Play(Bank[TEXT("Creak")], 0.7f);
}

void UUMDFeedbackComponent::HandleLost(FName StructureId, FVector Location, bool bKeep)
{
	Play(Bank[bKeep ? TEXT("CollapseKeep") : TEXT("CollapseWall")], 1.0f);
	Shake(UUMDShakeHeavy::StaticClass(), bKeep ? 1.0f : 0.8f);
	HitStop(HitStopSeconds);
	if (UUMDEventHub* Hub = UMD::Hub(this))
	{
		Hub->OnVignette.Broadcast(0.8f);
	}
}
