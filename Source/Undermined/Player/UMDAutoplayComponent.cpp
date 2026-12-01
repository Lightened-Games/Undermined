// Undermined - autoplay bot.

#include "Player/UMDAutoplayComponent.h"
#include "Core/UMDWorld.h"
#include "Undermined.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

UUMDAutoplayComponent::UUMDAutoplayComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UUMDAutoplayComponent::BeginPlay()
{
	Super::BeginPlay();
	FParse::Value(FCommandLine::Get(), TEXT("UMDSkill="), Skill);
	Skill = FMath::Clamp(Skill, 0.0f, 1.0f);
	bDefeat = FParse::Param(FCommandLine::Get(), TEXT("UMDDefeat"));
	int32 Seed = 7;
	FParse::Value(FCommandLine::Get(), TEXT("UMDSeed="), Seed);
	Rng.Initialize(Seed * 13 + 5);
}

IUMDBotInput* UUMDAutoplayComponent::Input() const
{
	return Cast<IUMDBotInput>(GetOwner());
}

IUMDDefenderControls* UUMDAutoplayComponent::Defender() const
{
	const AController* C = Cast<AController>(GetOwner());
	return (C && C->GetPawn()) ? Cast<IUMDDefenderControls>(C->GetPawn()) : nullptr;
}

FVector UUMDAutoplayComponent::PawnLocation() const
{
	const AController* C = Cast<AController>(GetOwner());
	return (C && C->GetPawn()) ? C->GetPawn()->GetActorLocation() : FVector::ZeroVector;
}

bool UUMDAutoplayComponent::Arrived(const FVector& Target) const
{
	return FVector::Dist2D(PawnLocation(), Target) <= ArriveRadius;
}

bool UUMDAutoplayComponent::Walkable(const FVector& P, float Margin) const
{
	const IUMDMatchInfo* M = UMD::Match(this);
	const UUMDRoundConfig* C = UMD::Config(this);
	if (!M || !C || !M->UMD_IsInsideCourtyard(P, Margin))
	{
		return false;
	}
	if (FVector::Dist2D(P, FVector(C->KeepCentre.X, C->KeepCentre.Y, 0.0f)) < C->KeepHalf.X + 50.0f + Margin)
	{
		return false;
	}
	TArray<FUMDHoleInfo> Holes;
	M->UMD_GetHoles(Holes);
	for (const FUMDHoleInfo& H : Holes)
	{
		if (FVector::Dist2D(P, H.Location) < H.Radius * 0.85f + Margin + 40.0f)
		{
			return false;
		}
	}
	return true;
}

void UUMDAutoplayComponent::MoveToward(const FVector& Target, float DeltaTime)
{
	IUMDBotInput* In = Input();
	const IUMDMatchInfo* M = UMD::Match(this);
	const UUMDRoundConfig* C = UMD::Config(this);
	if (!In || !M || !C)
	{
		return;
	}
	const FVector Pos = PawnLocation();
	FVector Aim = Target;

	// Around the round keep: tangent waypoint past it when the straight line would cross it.
	{
		const FVector A(Pos.X, Pos.Y, 0.0f), B(Target.X, Target.Y, 0.0f), Ctr(C->KeepCentre.X, C->KeepCentre.Y, 0.0f);
		const float KR = C->KeepHalf.X + 140.0f;
		const FVector Closest = FMath::ClosestPointOnSegment(Ctr, A, B);
		if (FVector::Dist2D(Closest, Ctr) < KR && FVector::Dist2D(A, Ctr) > KR * 0.95f && FVector::Dist2D(B, Ctr) > C->KeepHalf.X)
		{
			const FVector Dir = (B - A).GetSafeNormal2D();
			FVector Side(-Dir.Y, Dir.X, 0.0f);
			if (FVector::DotProduct(Closest - Ctr, Side) < 0.0f)
			{
				Side = -Side;
			}
			Aim = Ctr + Side * (KR + 80.0f);
		}
	}
	// Around holes: tangent waypoint past the first hole on the line.
	TArray<FUMDHoleInfo> Holes;
	M->UMD_GetHoles(Holes);
	for (const FUMDHoleInfo& Hole : Holes)
	{
		const FVector A(Pos.X, Pos.Y, 0.0f), B(Aim.X, Aim.Y, 0.0f), Ctr(Hole.Location.X, Hole.Location.Y, 0.0f);
		const float R = Hole.Radius * 0.85f + 70.0f;
		const FVector Closest = FMath::ClosestPointOnSegment(Ctr, A, B);
		if (FVector::Dist2D(Closest, Ctr) < R && FVector::Dist2D(A, Ctr) > R * 0.9f)
		{
			const FVector Dir = (B - A).GetSafeNormal2D();
			FVector Side(-Dir.Y, Dir.X, 0.0f);
			if (FVector::DotProduct(Closest - Ctr, Side) < 0.0f)
			{
				Side = -Side;
			}
			Aim = Ctr + Side * (R + 60.0f);
			break;
		}
	}

	FVector Dir = (Aim - Pos);
	Dir.Z = 0.0f;
	if (Dir.SizeSquared() < 1.0f)
	{
		return;
	}
	Dir.Normalize();

	// Stuck recovery (P46): little progress while trying to move -> sidestep, alternating sides.
	StuckClock += DeltaTime;
	if (SidestepLeft > 0.0f)
	{
		SidestepLeft -= DeltaTime;
		Dir = SidestepDir;
	}
	else if (StuckClock > 0.6f)
	{
		if (FVector::Dist2D(Pos, StuckFrom) < 30.0f)
		{
			SidestepSign = -SidestepSign;
			SidestepDir = Dir.RotateAngleAxis(110.0f * SidestepSign, FVector::UpVector);
			SidestepLeft = 0.45f;
		}
		StuckClock = 0.0f;
		StuckFrom = Pos;
	}
	const float Dist = FVector::Dist2D(Pos, Target);
	// Settle into a careful walk for the last stretch (the measured walk clip plays near 1x, PlazaDuty recipe).
	In->UMD_BotMove(Dir, Dist < ApproachRadius ? FMath::Max(ApproachMinScale, Dist / ApproachRadius) : 1.0f);
}

void UUMDAutoplayComponent::CollectRings(TArray<FRing>& Out) const
{
	Out.Reset();
	const IUMDMatchInfo* M = UMD::Match(this);
	if (!M)
	{
		return;
	}
	TArray<AActor*> Bowls;
	M->UMD_GetBowls(Bowls);
	for (AActor* A : Bowls)
	{
		const IUMDBowlSensor* B = Cast<IUMDBowlSensor>(A);
		if (!B || B->UMD_IsLifting())
		{
			continue;
		}
		const FUMDReading R = B->UMD_GetReading();
		if (R.bValid && R.Confidence > 0.3f)
		{
			Out.Add({ R.Centre, R.Radius, R.Confidence, A });
		}
	}
}

float UUMDAutoplayComponent::Cost(const TArray<FRing>& Rings, const FVector& P) const
{
	float Sum = 0.0f;
	for (const FRing& R : Rings)
	{
		Sum += R.W * FMath::Square(FVector::Dist2D(P, R.C) - R.R);
	}
	return Sum;
}

bool UUMDAutoplayComponent::Solve(const TArray<FRing>& Rings, FVector& OutPoint, float& OutResidual) const
{
	const UUMDRoundConfig* C = UMD::Config(this);
	if (!C || Rings.Num() < 2)
	{
		return false;
	}
	const float Half = C->CourtyardHalf - 90.0f;
	float Best = BIG_NUMBER;
	FVector BestP = FVector::ZeroVector;
	for (float X = -Half; X <= Half; X += GridStep)
	{
		for (float Y = -Half; Y <= Half; Y += GridStep)
		{
			const FVector P(X, Y, 0.0f);
			const float Cc = Cost(Rings, P);
			if (Cc < Best && Walkable(P, 30.0f))
			{
				Best = Cc;
				BestP = P;
			}
		}
	}
	if (Best == BIG_NUMBER)
	{
		return false;
	}
	// Refine.
	const FVector Coarse = BestP;
	for (float X = -GridStep; X <= GridStep; X += 8.0f)
	{
		for (float Y = -GridStep; Y <= GridStep; Y += 8.0f)
		{
			const FVector P = Coarse + FVector(X, Y, 0.0f);
			const float Cc = Cost(Rings, P);
			if (Cc < Best && Walkable(P, 30.0f))
			{
				Best = Cc;
				BestP = P;
			}
		}
	}
	float SumW = 0.0f;
	for (const FRing& R : Rings) { SumW += R.W; }
	OutPoint = BestP;
	OutResidual = FMath::Sqrt(Best / FMath::Max(SumW, 0.01f));
	return true;
}

bool UUMDAutoplayComponent::Consistent(const FVector& P, const TArray<FRing>& Rings) const
{
	// A tunnel at P would be heard by every bowl in range, and a bowl's ring shows its NEAREST tunnel:
	// so a bowl whose ring is clearly larger than its distance to P, or a quiet bowl close to P, rules P out.
	const IUMDMatchInfo* M = UMD::Match(this);
	const UUMDRoundConfig* C = UMD::Config(this);
	if (!M || !C)
	{
		return true;
	}
	TArray<AActor*> Bowls;
	M->UMD_GetBowls(Bowls);
	for (AActor* B : Bowls)
	{
		const IUMDBowlSensor* S = Cast<IUMDBowlSensor>(B);
		if (!S || S->UMD_IsLifting())
		{
			continue;
		}
		const FUMDReading R = S->UMD_GetReading();
		if (!R.bSettled)
		{
			continue;
		}
		const float D = FVector::Dist2D(P, R.Centre);
		if (R.bValid && R.Radius > D + ConsistencySlack)
		{
			return false;
		}
		if (!R.bValid && D < C->TremorRange * QuietRangeFraction)
		{
			return false;
		}
	}
	return true;
}

bool UUMDAutoplayComponent::PlanRelocation(const TArray<FRing>& Rings)
{
	const IUMDMatchInfo* M = UMD::Match(this);
	if (!M || Rings.Num() == 0)
	{
		return false;
	}
	const FRing& Anchor = Rings[0];
	TArray<AActor*> Bowls;
	M->UMD_GetBowls(Bowls);
	// New spot: off to the side of the ringed bowl, so the two rings cross at a clear angle.
	const FVector ToCentre = (FVector::ZeroVector - Anchor.C).GetSafeNormal2D();
	const float Reach = FMath::Clamp(Anchor.R * 0.8f, 450.0f, 900.0f);
	FVector Best = FVector::ZeroVector;
	float BestScore = -BIG_NUMBER;
	for (float Ang : { 70.0f, -70.0f, 120.0f, -120.0f, 30.0f, -30.0f })
	{
		const FVector P = Anchor.C + ToCentre.RotateAngleAxis(Ang, FVector::UpVector) * Reach;
		if (!Walkable(P, 120.0f))
		{
			continue;
		}
		float MinD = BIG_NUMBER;
		for (AActor* B : Bowls) { MinD = FMath::Min(MinD, FVector::Dist2D(B->GetActorLocation(), P)); }
		if (MinD > BestScore)
		{
			BestScore = MinD;
			Best = P;
		}
	}
	if (BestScore < 300.0f)
	{
		return false;
	}
	// Move the quiet bowl that is quickest to fetch and carry there.
	const FVector Me = PawnLocation();
	AActor* Move = nullptr;
	float Cost = BIG_NUMBER;
	for (AActor* B : Bowls)
	{
		bool bRinged = false;
		for (const FRing& R : Rings) { bRinged |= R.Bowl == B; }
		const float C = FVector::Dist2D(Me, B->GetActorLocation()) + FVector::Dist2D(B->GetActorLocation(), Best);
		if (!bRinged && C < Cost)
		{
			Cost = C;
			Move = B;
		}
	}
	if (!Move)
	{
		return false;
	}
	RelocateBowl = Move;
	RelocateTarget = Best;
	bRelocateCarrying = false;
	Phase = EUMDBotPhase::Relocate;
	PhaseTime = 0.0f;
	UE_LOG(LogUMD, Log, TEXT("[UMD] Bot relocates a bowl to %s (one ring at %s r=%.0f)"), *Best.ToCompactString(), *Anchor.C.ToCompactString(), Anchor.R);
	return true;
}

bool UUMDAutoplayComponent::PlanTiebreak(const TArray<FRing>& Rings, const FVector& C1, const FVector& C2)
{
	const IUMDMatchInfo* M = UMD::Match(this);
	if (!M)
	{
		return false;
	}
	TArray<AActor*> Bowls;
	M->UMD_GetBowls(Bowls);
	// The quiet bowl closest to the two crossings moves to a spot near both, a little off the line between them.
	const FVector Mid = (C1 + C2) * 0.5f;
	const FVector Me = PawnLocation();
	AActor* Move = nullptr;
	float Best = BIG_NUMBER;
	for (AActor* B : Bowls)
	{
		bool bRinged = false;
		for (const FRing& R : Rings) { bRinged |= R.Bowl == B; }
		const float D = FVector::Dist2D(Me, B->GetActorLocation()) + FVector::Dist2D(B->GetActorLocation(), Mid);
		if (!bRinged && D < Best)
		{
			Best = D;
			Move = B;
		}
	}
	if (!Move)
	{
		return false;
	}
	const FVector Across = (C2 - C1).GetSafeNormal2D();
	const FVector Side(-Across.Y, Across.X, 0.0f);
	FVector Target = FVector::ZeroVector;
	bool bFound = false;
	for (float Off : { 350.0f, -350.0f, 600.0f, -600.0f, 0.0f, 850.0f, -850.0f })
	{
		const FVector P = Mid + Side * Off + Across * FVector::Dist2D(C1, C2) * 0.15f;
		bool bSpaced = true;
		for (AActor* B : Bowls) { bSpaced &= B == Move || FVector::Dist2D(B->GetActorLocation(), P) > 340.0f; }
		if (Walkable(P, 120.0f) && bSpaced)
		{
			Target = P;
			bFound = true;
			break;
		}
	}
	if (!bFound)
	{
		return false;
	}
	RelocateBowl = Move;
	RelocateTarget = Target;
	bRelocateCarrying = false;
	Phase = EUMDBotPhase::Relocate;
	PhaseTime = 0.0f;
	UE_LOG(LogUMD, Log, TEXT("[UMD] Bot moves a bowl to %s to tell two crossings apart (%s / %s)"), *Target.ToCompactString(), *C1.ToCompactString(), *C2.ToCompactString());
	return true;
}

bool UUMDAutoplayComponent::DodgeNeeded(FVector& OutSafe) const
{
	const IUMDMatchInfo* M = UMD::Match(this);
	const UUMDRoundConfig* C = UMD::Config(this);
	if (!M || !C)
	{
		return false;
	}
	TArray<FVector4> Stones;
	M->UMD_GetIncomingStones(Stones);
	const FVector Pos = PawnLocation();
	for (const FVector4& S : Stones)
	{
		const FVector T(S.X, S.Y, 0.0f);
		if (FVector::Dist2D(T, Pos) < C->CatapultHitRadius + 110.0f && S.W < 1.7f)
		{
			FVector Away = (Pos - T).GetSafeNormal2D();
			if (Away.IsNearlyZero()) { Away = FVector(1, 0, 0); }
			for (float Ang : { 0.0f, 50.0f, -50.0f, 100.0f, -100.0f, 180.0f })
			{
				const FVector P = T + Away.RotateAngleAxis(Ang, FVector::UpVector) * (C->CatapultHitRadius + 240.0f);
				if (Walkable(P, 60.0f))
				{
					OutSafe = P;
					return true;
				}
			}
		}
	}
	return false;
}

void UUMDAutoplayComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	const IUMDMatchInfo* Match = UMD::Match(this);
	if (!bEnabled || !UMD::IsPlaying(this) || !Match || !Match->UMD_IsAutoplay())
	{
		return; // the player has taken over (FactoryKit take-over) or the round isn't live
	}
	TickBrain(DeltaTime);
}

void UUMDAutoplayComponent::TickBrain(float DeltaTime)
{
	IUMDBotInput* In = Input();
	IUMDDefenderControls* Def = Defender();
	const UUMDRoundConfig* C = UMD::Config(this);
	const IUMDMatchInfo* M = UMD::Match(this);
	if (!In || !Def || !C || !M)
	{
		return;
	}
	PhaseTime += DeltaTime;
	const float Now = UMD::Now(this);
	Misses.RemoveAll([Now, this](const FVector4& Mi) { return Now - Mi.W > MissMemorySeconds; });

	// Dodge a stone about to land on us (not possible mid-dig).
	FVector Safe;
	if (Phase != EUMDBotPhase::Dodge && !Def->UMD_IsBusy() && DodgeNeeded(Safe))
	{
		ResumePhase = Phase;
		ResumeGoal = Goal;
		Goal = Safe;
		Phase = EUMDBotPhase::Dodge;
		PhaseTime = 0.0f;
	}

	switch (Phase)
	{
	case EUMDBotPhase::Opening:
	{
		if (!C->BotBowlSpotsM.IsValidIndex(OpeningIndex) || Def->UMD_GetBowlsInHand() <= 0)
		{
			Phase = bDefeat ? EUMDBotPhase::Idle : EUMDBotPhase::Read;
			PhaseTime = 0.0f;
			StillTime = 0.0f;
			break;
		}
		// Three bowls down and rings already showing: go and read them before finishing the pattern.
		if (OpeningIndex >= 3 && !Def->UMD_IsBusy())
		{
			TArray<FRing> Early;
			CollectRings(Early);
			if (Early.Num() >= 2)
			{
				Phase = EUMDBotPhase::Read;
				PhaseTime = 0.0f;
				StillTime = 0.0f;
				break;
			}
		}
		const FVector2D S = C->BotBowlSpotsM[OpeningIndex];
		Goal = FVector(S.X * 100.0f, S.Y * 100.0f, 0.0f);
		if (FVector::Dist2D(PawnLocation(), Goal) < 110.0f || PhaseTime > 9.0f)
		{
			if (!Def->UMD_IsBusy())
			{
				In->UMD_BotBowl();
				++OpeningIndex;
				PhaseTime = 0.0f;
			}
		}
		else
		{
			MoveToward(Goal, DeltaTime);
		}
		break;
	}
	case EUMDBotPhase::Read:
	{
		if (Def->UMD_IsBusy())
		{
			StillTime = 0.0f;
			break;
		}
		StillTime += DeltaTime;
		const float Wait = C->SettleSeconds + ReadPatience + (1.0f - Skill) * 2.5f;
		if (StillTime < Wait)
		{
			break;
		}
		TArray<FRing> Rings;
		CollectRings(Rings);
		Rings.Sort([](const FRing& A, const FRing& B) { return A.W > B.W; });
		FVector Point = FVector::ZeroVector;
		float Residual = BIG_NUMBER;
		bool bGo = false;
		// Priority: tunnels heading for the keep first (it can't be lost), then anything else.
		const FVector KC(C->KeepCentre.X, C->KeepCentre.Y, 0.0f);
		const float KR = C->KeepHalf.X;
		auto KeepDistance = [&KC, KR](const FVector& P)
		{
			return FMath::Max(0.0f, FVector::Dist2D(P, KC) - KR);
		};
		// A tiny ring means the digging is right under that bowl: dig beside it (the bowl goes back to your hands).
		for (const FRing& R : Rings)
		{
			if (!bGo && R.R < TinyRing && Walkable(R.C, 20.0f))
			{
				Point = R.C;
				Residual = R.R;
				bGo = true;
			}
		}
		if (!bGo && Rings.Num() >= 3)
		{
			// Every subset of 3+ rings that crosses cleanly is a tunnel (two tunnels can be heard at once).
			const int32 N = Rings.Num();
			float BestScore = BIG_NUMBER;
			for (int32 Mask = 0; Mask < (1 << N); ++Mask)
			{
				int32 Bits = 0;
				for (int32 b = 0; b < N; ++b) { Bits += (Mask >> b) & 1; }
				if (Bits < 3) { continue; }
				TArray<FRing> Sub;
				for (int32 i = 0; i < N; ++i) { if (Mask & (1 << i)) { Sub.Add(Rings[i]); } }
				FVector P;
				float Res;
				if (Solve(Sub, P, Res) && Res < (Bits == 3 ? TrustResidual * 0.6f : TrustResidual * 0.7f) && Consistent(P, Rings))
				{
					const float Score = Res * 4.0f + KeepDistance(P) * 0.3f - 100.0f * (Bits - 3);
					if (Score < BestScore)
					{
						BestScore = Score;
						Residual = Res;
						Point = P;
						bGo = true;
					}
				}
			}
		}
		if (!bGo && Rings.Num() >= 2)
		{
			// Two rings cross twice. Move a quiet bowl between the two crossings: its ring settles which one is real.
			const FRing& A = Rings[0];
			const FRing& B = Rings[1];
			const float D = FVector::Dist2D(A.C, B.C);
			if (D > 1.0f && D < A.R + B.R + 150.0f && D > FMath::Abs(A.R - B.R) - 150.0f)
			{
				const float a = (A.R * A.R - B.R * B.R + D * D) / (2.0f * D);
				const float h = FMath::Sqrt(FMath::Max(0.0f, A.R * A.R - a * a));
				const FVector Dir = (B.C - A.C).GetSafeNormal2D();
				const FVector Mid = A.C + Dir * a;
				const FVector Perp(-Dir.Y, Dir.X, 0.0f);
				const FVector C1 = Mid + Perp * h, C2 = Mid - Perp * h;
				const bool b1 = Walkable(C1, 20.0f) && Consistent(C1, Rings), b2 = Walkable(C2, 20.0f) && Consistent(C2, Rings);
				if (!b1 && !b2)
				{
					// Neither crossing is in the courtyard: the two rings hear different tunnels.
				}
				else if (h < CloseCrossing && Walkable(Mid, 20.0f) && Consistent(Mid, Rings))
				{
					// The two crossings almost touch: the midpoint is within reach of both.
					Point = Mid;
					bGo = true;
				}
				else if (b1 != b2 && StillTime > Wait + 0.4f)
				{
					// Only one crossing survives the other bowls: deduced.
					Point = b1 ? C1 : C2;
					bGo = true;
				}
				else if (StillTime > Wait + 0.4f && PlanTiebreak(Rings, C1, C2))
				{
					OneRingTime = 0.0f;
					break;
				}
				else if (b1 && b2 && StillTime > Wait + 4.0f)
				{
					// Nothing to move: take the crossing nearer the keep.
					Point = KeepDistance(C1) <= KeepDistance(C2) ? C1 : C2;
					bGo = true;
				}

			}
		}
		if (bGo)
		{
			for (const FVector4& Mi : Misses)
			{
				if (FVector::Dist2D(FVector(Mi.X, Mi.Y, 0.0f), Point) < MissAvoidRadius * 0.6f)
				{
					bGo = false;
				}
			}
		}
		if (bGo)
		{
			const float Err = (1.0f - Skill) * 350.0f;
			Goal = Point + FVector(Rng.FRandRange(-Err, Err), Rng.FRandRange(-Err, Err), 0.0f);
			FString Truth, RingStr;
			TArray<FUMDTunnelInfo> Infos;
			M->UMD_GetTunnels(Infos);
			for (const FUMDTunnelInfo& I : Infos) { Truth += FString::Printf(TEXT(" #%d(%.0f,%.0f)"), I.Id, I.Head.X, I.Head.Y); }
			for (const FRing& R : Rings) { RingStr += FString::Printf(TEXT(" [%.0f,%.0f r%.0f]"), R.C.X, R.C.Y, R.R); }
			UE_LOG(LogUMD, Log, TEXT("[UMD] Bot reads %d rings -> dig at %s (residual %.0f) | heads%s | rings%s"), Rings.Num(), *Goal.ToCompactString(), Residual == BIG_NUMBER ? -1.0f : Residual, *Truth, *RingStr);
			Phase = EUMDBotPhase::GoDig;
			PhaseTime = 0.0f;
			OneRingTime = 0.0f;
			break;
		}
		if (Rings.Num() >= 1)
		{
			OneRingTime += DeltaTime;
			if (OneRingTime > 1.6f && PlanRelocation(Rings))
			{
				OneRingTime = 0.0f;
			}
		}
		else
		{
			OneRingTime = 0.0f;
		}
		break;
	}
	case EUMDBotPhase::GoDig:
	{
		if (Def->UMD_IsDigging() || (Def->UMD_IsBusy() && PhaseTime > 0.3f && !Def->UMD_IsKnockedDown()))
		{
			break;
		}
		if (PhaseTime > 0.3f && !Def->UMD_IsBusy() && Def->UMD_GetDigProgress() <= 0.0f && Goal.Z < -0.5f)
		{
			// Dig done (Goal.Z flags "dug"): read again.
			Phase = EUMDBotPhase::Read;
			StillTime = 0.0f;
			PhaseTime = 0.0f;
			break;
		}
		if (Goal.Z > -0.5f && (Arrived(Goal) || PhaseTime > 10.0f))
		{
			if (In->UMD_BotDig())
			{
				const int32 CaveInsBefore = M->UMD_GetCaveIns();
				Misses.Add(FVector4(Goal.X, Goal.Y, static_cast<float>(CaveInsBefore), Now));
				Goal.Z = -1.0f;
				PhaseTime = 0.0f;
			}
		}
		else if (Goal.Z > -0.5f)
		{
			MoveToward(Goal, DeltaTime);
		}
		break;
	}
	case EUMDBotPhase::Relocate:
	{
		AActor* Bowl = RelocateBowl.Get();
		if (PhaseTime > 14.0f)
		{
			Phase = EUMDBotPhase::Read;
			StillTime = 0.0f;
			break;
		}
		if (!bRelocateCarrying)
		{
			if (!Bowl)
			{
				Phase = EUMDBotPhase::Read;
				StillTime = 0.0f;
				break;
			}
			if (FVector::Dist2D(PawnLocation(), Bowl->GetActorLocation()) < C->BowlPickupRadius * 0.6f)
			{
				if (!Def->UMD_IsBusy() && In->UMD_BotBowl())
				{
					bRelocateCarrying = true;
				}
			}
			else
			{
				MoveToward(Bowl->GetActorLocation(), DeltaTime);
			}
		}
		else if (Arrived(RelocateTarget) || PhaseTime > 9.0f)
		{
			if (!Def->UMD_IsBusy())
			{
				if (In->UMD_BotBowl())
				{
					Phase = EUMDBotPhase::Read;
					StillTime = 0.0f;
					PhaseTime = 0.0f;
				}
				else
				{
					// Blocked (too close to another bowl): step a little further out and try again.
					RelocateTarget += (RelocateTarget - FVector(0, 0, 0)).GetSafeNormal2D().RotateAngleAxis(Rng.FRandRange(-60.0f, 60.0f), FVector::UpVector) * -200.0f;
					PhaseTime = FMath::Min(PhaseTime, 8.0f);
				}
			}
		}
		else if (!Def->UMD_IsBusy())
		{
			MoveToward(RelocateTarget, DeltaTime);
		}
		break;
	}
	case EUMDBotPhase::Dodge:
		if (Arrived(Goal) || PhaseTime > 2.5f)
		{
			Phase = ResumePhase == EUMDBotPhase::Dodge ? EUMDBotPhase::Read : ResumePhase;
			Goal = ResumeGoal;
			StillTime = 0.0f;
			PhaseTime = 0.0f;
		}
		else
		{
			MoveToward(Goal, DeltaTime);
		}
		break;
	case EUMDBotPhase::Idle:
	default:
		break;
	}
}
