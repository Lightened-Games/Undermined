// Undermined - tunnel director.

#include "Gameplay/UMDTunnelDirector.h"
#include "Core/UMDRoundConfig.h"
#include "Core/UMDEventHub.h"
#include "Undermined.h"

UUMDTunnelDirector::UUMDTunnelDirector()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UUMDTunnelDirector::Init(const UUMDRoundConfig* InConfig, UUMDEventHub* InHub)
{
	Config = const_cast<UUMDRoundConfig*>(InConfig);
	Hub = InHub;
	Tunnels.Reset();
	NextRow = 0;
	CaveIns = 0;
}

int32 UUMDTunnelDirector::MaxDepthLevel() const
{
	return Config ? Config->MaxDepth : 4;
}

FVector UUMDTunnelDirector::FTunnel::At(float S) const
{
	if (Path.Num() == 0)
	{
		return FVector::ZeroVector;
	}
	S = FMath::Clamp(S, 0.0f, Length);
	for (int32 i = 1; i < Path.Num(); ++i)
	{
		if (S <= CumLen[i])
		{
			const float Seg = FMath::Max(CumLen[i] - CumLen[i - 1], 1.0f);
			return FMath::Lerp(Path[i - 1], Path[i], (S - CumLen[i - 1]) / Seg);
		}
	}
	return Path.Last();
}

void UUMDTunnelDirector::Advance(float ActiveTime, float DeltaSeconds)
{
	if (!Config)
	{
		return;
	}
	// Spawn teams whose start time has come.
	while (Config->Tunnels.IsValidIndex(NextRow) && ActiveTime >= Config->Tunnels[NextRow].StartTime)
	{
		const FUMDTunnelRow& Row = Config->Tunnels[NextRow];
		FTunnel T;
		T.Id = NextRow;
		T.Target = Row.Target;
		T.Depth = GetDepthLevel();
		T.Speed = Config->TunnelBaseSpeed * Row.SpeedScale * FMath::Pow(Config->SpeedPerDepth, static_cast<float>(T.Depth));
		const FVector A(Row.EntryM.X * 100.0f, Row.EntryM.Y * 100.0f, 0.0f);
		const FVector B(Row.AnchorM.X * 100.0f, Row.AnchorM.Y * 100.0f, 0.0f);
		const FVector Mid = (A + B) * 0.5f;
		const FVector Side = FVector::CrossProduct(FVector::UpVector, (B - A).GetSafeNormal());
		const FVector Ctrl = Mid + Side * Row.BendM * 100.0f;
		const int32 N = 32;
		for (int32 i = 0; i <= N; ++i)
		{
			const float U = static_cast<float>(i) / N;
			T.Path.Add(FMath::Square(1.0f - U) * A + 2.0f * (1.0f - U) * U * Ctrl + U * U * B);
			T.CumLen.Add(i == 0 ? 0.0f : T.CumLen.Last() + FVector::Dist(T.Path[i], T.Path[i - 1]));
		}
		T.Length = T.CumLen.Last();
		UE_LOG(LogUMD, Log, TEXT("[UMD] Tunnel %d -> %s starts (depth %d, %.0f m, %.0f s to arrive)"), T.Id, *T.Target.ToString(), T.Depth, T.Length * 0.01f, T.Length / FMath::Max(T.Speed, 1.0f));
		Tunnels.Add(T);
		if (Hub)
		{
			Hub->OnTunnelStarted.Broadcast(T.Id, T.Target, T.Depth);
		}
		++NextRow;
	}

	for (FTunnel& T : Tunnels)
	{
		if (!T.bAlive)
		{
			continue;
		}
		T.Dist = FMath::Min(T.Length, T.Dist + T.Speed * DeltaSeconds);
		const float Left = (T.Length - T.Dist) / FMath::Max(T.Speed, 1.0f);
		if (!T.bWarned && Left <= Config->ArrivalWarningSeconds)
		{
			T.bWarned = true;
			if (Hub)
			{
				Hub->OnStructureWarning.Broadcast(T.Target, T.At(T.Length), T.Target == FName(TEXT("Keep")));
			}
		}
		if (T.Dist >= T.Length)
		{
			T.bAlive = false;
			UE_LOG(LogUMD, Log, TEXT("[UMD] Tunnel %d reached %s"), T.Id, *T.Target.ToString());
			if (OnArrived)
			{
				OnArrived(T.Target);
			}
		}
	}
}

float UUMDTunnelDirector::Sample(const FVector& Location, int32& OutTunnel, float& OutGroundDistance, int32& OutDepth) const
{
	OutTunnel = INDEX_NONE;
	OutGroundDistance = 0.0f;
	OutDepth = 0;
	if (!Config)
	{
		return 0.0f;
	}
	float Best = 0.0f;
	for (const FTunnel& T : Tunnels)
	{
		if (!T.bAlive)
		{
			continue;
		}
		const FVector Head = T.At(T.Dist);
		const float D = FVector::Dist2D(Head, Location);
		const float Range = Config->TremorRange * FMath::Pow(Config->DepthRangeFade, static_cast<float>(T.Depth));
		const float S = Config->TremorS0 * FMath::Pow(Config->DepthFade, static_cast<float>(T.Depth)) * FMath::Max(0.0f, 1.0f - D / FMath::Max(Range, 1.0f));
		if (S > Best)
		{
			Best = S;
			OutTunnel = T.Id;
			OutGroundDistance = D;
			OutDepth = T.Depth;
		}
	}
	return Best;
}

int32 UUMDTunnelDirector::TryCollapse(const FVector& Location, FVector& OutCaveCentre)
{
	if (!Config)
	{
		return 0;
	}
	int32 Hits = 0;
	const float Inner = Config->CourtyardHalf + 60.0f;
	for (FTunnel& T : Tunnels)
	{
		if (!T.bAlive)
		{
			continue;
		}
		// Any dug part of the tunnel under the courtyard counts; the head is where the bowls point.
		float BestD = BIG_NUMBER;
		FVector BestP = FVector::ZeroVector;
		const float Step = 40.0f;
		for (float S = 0.0f; S <= T.Dist + 1.0f; S += Step)
		{
			const FVector P = T.At(FMath::Min(S, T.Dist));
			if (FMath::Abs(P.X) > Inner || FMath::Abs(P.Y) > Inner)
			{
				continue;
			}
			const float D = FVector::Dist2D(P, Location);
			if (D < BestD)
			{
				BestD = D;
				BestP = P;
			}
		}
		if (BestD <= Config->DigHitRadius)
		{
			T.bAlive = false;
			if (Hits == 0)
			{
				OutCaveCentre = FMath::Lerp(Location, BestP, 0.5f);
			}
			++Hits;
			++CaveIns;
			LastCollapseMargin = (T.Length - T.Dist) / FMath::Max(T.Speed, 1.0f);
			UE_LOG(LogUMD, Log, TEXT("[UMD] Tunnel %d -> %s caved in %.0f cm from the dig (%.0f s from arrival)"), T.Id, *T.Target.ToString(), BestD,
				(T.Length - T.Dist) / FMath::Max(T.Speed, 1.0f));
			if (Hub)
			{
				Hub->OnTunnelCollapsed.Broadcast(T.Id, BestP, CaveIns);
			}
		}
	}
	return Hits;
}

void UUMDTunnelDirector::GetInfos(TArray<FUMDTunnelInfo>& Out) const
{
	Out.Reset();
	for (const FTunnel& T : Tunnels)
	{
		if (!T.bAlive)
		{
			continue;
		}
		FUMDTunnelInfo I;
		I.Id = T.Id;
		I.Target = T.Target;
		I.Head = T.At(T.Dist);
		I.Anchor = T.At(T.Length);
		I.Depth = T.Depth;
		I.SecondsLeft = (T.Length - T.Dist) / FMath::Max(T.Speed, 1.0f);
		I.bWarned = T.bWarned;
		Out.Add(I);
	}
}
