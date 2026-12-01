// Undermined - water bowl sensor.

#include "Gameplay/UMDWaterBowl.h"
#include "Core/UMDWorld.h"
#include "World/UMDArt.h"
#include "World/UMDMeshLib.h"
#include "World/UMDKit.h"
#include "Components/StaticMeshComponent.h"
#include "FX/UMDEffectActor.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"

AUMDWaterBowl::AUMDWaterBowl()
{
	PrimaryActorTick.bCanEverTick = true;
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;
	BowlPivot = CreateDefaultSubobject<USceneComponent>(TEXT("BowlPivot"));
	BowlPivot->SetupAttachment(Root);
	auto MakeMesh = [this](const TCHAR* Name, USceneComponent* Parent)
	{
		UProceduralMeshComponent* M = CreateDefaultSubobject<UProceduralMeshComponent>(Name);
		M->SetupAttachment(Parent);
		M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		M->SetCanEverAffectNavigation(false);
		return M;
	};
	BowlStatic = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Bowl"));
	BowlStatic->SetupAttachment(BowlPivot);
	BowlStatic->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BowlStatic->SetCanEverAffectNavigation(false);
	WaterMesh = MakeMesh(TEXT("Water"), BowlPivot);
	RimMarker = MakeMesh(TEXT("RimMarker"), Root);
	RingMesh = MakeMesh(TEXT("Ring"), Root);
	RimMarker->SetCastShadow(false);
	RingMesh->SetCastShadow(false);
	WaterMesh->SetCastShadow(false);
}

void AUMDWaterBowl::BeginPlay()
{
	Super::BeginPlay();
	Rng.Initialize(static_cast<int32>(GetActorLocation().X * 7.0f + GetActorLocation().Y * 13.0f));
	BuildMeshes();
	BowlPivot->SetRelativeLocation(FVector(0, 0, 30.0f));
	BowlPivot->SetRelativeScale3D(FVector(0.6f));
	if (IUMDMatchInfo* M = UMD::Match(this))
	{
		M->UMD_RegisterBowl(this, true);
	}
	AUMDEffectActor::Spawn(GetWorld(), EUMDEffect::BowlDust, GetActorLocation() + FVector(0, 0, 4), 1.0f, Rng.RandRange(0, 9999));
}

void AUMDWaterBowl::EndPlay(const EEndPlayReason::Type Reason)
{
	if (IUMDMatchInfo* M = UMD::Match(this))
	{
		M->UMD_RegisterBowl(this, false);
	}
	Super::EndPlay(Reason);
}

void AUMDWaterBowl::BuildMeshes()
{
	// Poly Haven "Wooden Bowl 01" (CC0), scaled up a little so it reads from the high camera.
	BowlStatic->SetStaticMesh(UMDKit::Mesh(TEXT("wooden_bowl_01/wooden_bowl_01_1k/wooden_bowl_01_1k")));
	if (UStaticMesh* SM = BowlStatic->GetStaticMesh())
	{
		const FBoxSphereBounds B = SM->GetBounds();
		const float S = BowlScale;
		BowlStatic->SetRelativeScale3D(FVector(S));
		BowlStatic->SetRelativeLocation(-FVector(B.Origin.X, B.Origin.Y, B.Origin.Z - B.BoxExtent.Z) * S);
	}
	const float R = BowlRadius, H = BowlHeight;
	FUMDMeshData Water;
	const int32 Segs = 36;
	const float WR = R * 0.86f, WZ = H * 0.72f;
	for (int32 i = 0; i < Segs; ++i)
	{
		const float A = UE_TWO_PI * i / Segs, B = UE_TWO_PI * (i + 1) / Segs;
		const FVector PA(FMath::Cos(A) * WR, FMath::Sin(A) * WR, WZ), PB(FMath::Cos(B) * WR, FMath::Sin(B) * WR, WZ), C(0, 0, WZ);
		const int32 Base = Water.Verts.Num();
		for (const FVector& P : { C, PB, PA })
		{
			Water.Verts.Add(P);
			Water.Normals.Add(FVector::UpVector);
			Water.UVs.Add(FVector2D(0.5f + P.X / (2.0f * WR), 0.5f + P.Y / (2.0f * WR)));
			Water.Tangents.Add(FProcMeshTangent(FVector(1, 0, 0), false));
		}
		Water.Tris.Append({ Base, Base + 1, Base + 2 });
	}
	WaterMID = UMaterialInstanceDynamic::Create(UMDArt::Mat(EUMDMat::Water), this);
	UMDMesh::Commit(WaterMesh, 0, Water, WaterMID, false);

	RimMID = UMaterialInstanceDynamic::Create(UMDArt::Mat(EUMDMat::Ring), this);
	BuildAnnulus(RimMarker, RimMarkerRadius, 7.0f, 40, RimMID);
	RimMarker->SetRelativeLocation(FVector(0, 0, 1.5f));
	RimMID->SetScalarParameterValue(TEXT("Opacity"), 0.55f);
	RimMID->SetScalarParameterValue(TEXT("EmissiveStrength"), 1.2f);

	RingMID = UMaterialInstanceDynamic::Create(UMDArt::Mat(EUMDMat::Ring), this);
	RingMesh->SetRelativeLocation(FVector(0, 0, 3.0f));
	RingMesh->SetVisibility(false);
}

void AUMDWaterBowl::BuildAnnulus(UProceduralMeshComponent* Mesh, float Radius, float Width, int32 Segments, UMaterialInterface* Material)
{
	FUMDMeshData D;
	const float R0 = FMath::Max(1.0f, Radius - Width * 0.5f), R1 = Radius + Width * 0.5f;
	for (int32 i = 0; i <= Segments; ++i)
	{
		const float A = UE_TWO_PI * i / Segments;
		const FVector Dir(FMath::Cos(A), FMath::Sin(A), 0.0f);
		for (int32 j = 0; j < 2; ++j)
		{
			D.Verts.Add(Dir * (j == 0 ? R0 : R1));
			D.Normals.Add(FVector::UpVector);
			D.UVs.Add(FVector2D(static_cast<float>(i) / Segments, static_cast<float>(j)));
			D.Tangents.Add(FProcMeshTangent(FVector(-Dir.Y, Dir.X, 0.0f), false));
		}
	}
	for (int32 i = 0; i < Segments; ++i)
	{
		const int32 A0 = i * 2, A1 = A0 + 1, B0 = A0 + 2, B1 = A0 + 3;
		// Front faces wind so that Cross(B - A, C - A) points away from the normal (ProceduralMesh convention).
		D.Tris.Append({ A0, B1, A1, A0, B0, B1 });
	}
	UMDMesh::Commit(Mesh, 0, D, Material, false);
}

void AUMDWaterBowl::UMD_Lift()
{
	if (bLifting)
	{
		return;
	}
	bLifting = true;
	LiftAge = 0.0f;
	RingMesh->SetVisibility(false);
	Reading = FUMDReading();
	AUMDEffectActor::Spawn(GetWorld(), EUMDEffect::LiftSparks, GetActorLocation() + FVector(0, 0, 25), 1.0f, Rng.RandRange(0, 9999));
}

void AUMDWaterBowl::UpdateReading()
{
	IUMDMatchInfo* Match = UMD::Match(this);
	const UUMDRoundConfig* C = UMD::Config(this);
	if (!Match || !C)
	{
		return;
	}
	const FVector Here = GetActorLocation();
	const float Dt = 1.0f / FMath::Max(ReadingHz, 1.0f);

	// Own footsteps: the defender walking within range rocks the water.
	float Steps = 0.0f;
	if (const APlayerController* PC = GetWorld()->GetFirstPlayerController())
	{
		if (const APawn* P = PC->GetPawn())
		{
			const IUMDDefenderControls* Def = Cast<IUMDDefenderControls>(P);
			const float Speed = Def ? Def->UMD_GetMoveSpeed() : P->GetVelocity().Size2D();
			const float D = FVector::Dist2D(P->GetActorLocation(), Here);
			if (Speed > 40.0f && D < C->FootstepRadius)
			{
				Steps = C->FootstepStrength * (1.0f - D / C->FootstepRadius) * FMath::Clamp(Speed / 380.0f, 0.3f, 1.0f);
			}
		}
	}
	const float Shake = Match->UMD_GetGroundShake();
	const float Disturb = Steps + Shake;

	int32 Tunnel = INDEX_NONE;
	float GroundDist = 0.0f;
	int32 Depth = 0;
	const float S = Match->UMD_SampleTunnels(Here, Tunnel, GroundDist, Depth);

	Reading.Centre = Here;
	Reading.Tremble = S + Disturb;
	CalmTime = Disturb < C->CalmThreshold ? CalmTime + Dt : 0.0f;
	const bool bWasSettled = Reading.bSettled;
	Reading.bSettled = CalmTime >= C->SettleSeconds;
	const bool bJustSettled = Reading.bSettled && !bWasSettled;
	const bool bHears = S >= C->HearThreshold && Tunnel != INDEX_NONE;

	if (bHears && Reading.bSettled && UMD::IsPlaying(this))
	{
		ResampleClock -= Dt;
		if (Tunnel != HeardTunnel || ResampleClock <= 0.0f || TargetRadius <= 0.0f || bJustSettled)
		{
			// Each re-estimate lands somewhere near the true distance; deeper teams are fuzzier.
			const float Sigma = C->RingNoiseBase + C->RingNoisePerDepth * Depth;
			const float Gauss = (Rng.FRand() + Rng.FRand() + Rng.FRand() - 1.5f) * 2.0f;
			TargetRadius = FMath::Max(60.0f, GroundDist + Gauss * Sigma);
			if (Tunnel != HeardTunnel || ShownRadius <= 0.0f || bJustSettled)
			{
				ShownRadius = TargetRadius;
			}
			HeardTunnel = Tunnel;
			ResampleClock = C->RingResampleSeconds;
		}
		const float Confidence = FMath::Clamp((S - C->HearThreshold) / 0.3f, 0.0f, 1.0f);
		TargetAlpha = FMath::Lerp(0.45f, 1.0f, Confidence);
		Reading.Confidence = TargetAlpha;
		Reading.bValid = true;
	}
	else
	{
		// Unsettled water: the ring breaks up and fades; it comes back once the water is calm.
		TargetAlpha = 0.0f;
		Reading.bValid = false;
		Reading.Confidence = 0.0f;
		if (!bHears)
		{
			HeardTunnel = INDEX_NONE;
			TargetRadius = 0.0f;
		}
		if (bHears && Disturb > C->CalmThreshold && ShownRadius > 0.0f)
		{
			// The ring shivers as it fades (shown only, never read).
			JitterRadius = Rng.FRandRange(-1.0f, 1.0f) * FMath::Min(Disturb, 1.0f) * C->RingNoisePerShake * 0.12f;
		}
	}
	Reading.Radius = ShownRadius;

	// Teach "stand still" the first time the defender walks near a bowl that hears something.
	if (bHears && Steps > C->CalmThreshold && UMD::Now(this) - LastDisturbBroadcast > 4.0f)
	{
		LastDisturbBroadcast = UMD::Now(this);
		if (UUMDEventHub* Hub = UMD::Hub(this))
		{
			Hub->OnBowlDisturbed.Broadcast(Here, 0);
		}
	}
	TargetWaterAmp = FMath::Clamp(Reading.Tremble, 0.0f, 1.6f);
}

void AUMDWaterBowl::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Age += DeltaSeconds;

	if (bLifting)
	{
		LiftAge += DeltaSeconds;
		const float T = FMath::Clamp(LiftAge / LiftTweenSeconds, 0.0f, 1.0f);
		const float E = 1.0f - FMath::Square(1.0f - T);
		BowlPivot->SetRelativeLocation(FVector(0, 0, 45.0f * E));
		BowlPivot->SetRelativeScale3D(FVector(FMath::Max(0.01f, 1.0f - E)));
		RimMID->SetScalarParameterValue(TEXT("Opacity"), 0.55f * (1.0f - E));
		if (T >= 1.0f)
		{
			Destroy();
		}
		return;
	}

	// Set-down tween: a short drop with a settle.
	const float PT = FMath::Clamp(Age / PlaceTweenSeconds, 0.0f, 1.0f);
	const float PE = 1.0f - FMath::Square(1.0f - PT);
	BowlPivot->SetRelativeLocation(FVector(0, 0, 30.0f * (1.0f - PE)));
	BowlPivot->SetRelativeScale3D(FVector(FMath::Lerp(0.6f, 1.0f, PE)));

	ReadClock -= DeltaSeconds;
	if (ReadClock <= 0.0f)
	{
		ReadClock = 1.0f / FMath::Max(ReadingHz, 1.0f);
		UpdateReading();
	}

	// Water surface.
	WaterAmp = FMath::FInterpTo(WaterAmp, TargetWaterAmp, DeltaSeconds, 6.0f);
	if (WaterMID)
	{
		WaterMID->SetScalarParameterValue(TEXT("RippleAmp"), WaterAmp);
		WaterMID->SetScalarParameterValue(TEXT("RippleSpeed"), 6.0f + 10.0f * FMath::Min(WaterAmp, 1.0f));
	}

	// Reading ring.
	const float Rate = TargetAlpha > RingAlpha ? 1.0f / RingFadeIn : 1.0f / RingFadeOut;
	RingAlpha = FMath::FInterpConstantTo(RingAlpha, TargetAlpha, DeltaSeconds, Rate);
	if (TargetRadius > 0.0f && Reading.bValid)
	{
		ShownRadius = FMath::FInterpTo(ShownRadius, TargetRadius, DeltaSeconds, 2.5f);
	}
	JitterRadius = FMath::FInterpTo(JitterRadius, 0.0f, DeltaSeconds, 3.0f);
	const float DrawRadius = FMath::Max(40.0f, ShownRadius + (Reading.bValid ? 0.0f : JitterRadius));
	const bool bVisible = RingAlpha > 0.01f && ShownRadius > 1.0f;
	RingMesh->SetVisibility(bVisible);
	if (bVisible)
	{
		if (FMath::Abs(DrawRadius - BuiltRadius) > 2.0f)
		{
			BuiltRadius = DrawRadius;
			BuildAnnulus(RingMesh, DrawRadius, RingWidth, FMath::Clamp(FMath::RoundToInt(DrawRadius / 12.0f), 48, 160), RingMID);
		}
		RingMID->SetScalarParameterValue(TEXT("Opacity"), RingAlpha);
		RingMID->SetScalarParameterValue(TEXT("EmissiveStrength"), FMath::Min(RingEmissive, 3.5f));
	}
	if (bVisible && !bRingShown && RingAlpha > 0.3f)
	{
		bRingShown = true;
		if (UUMDEventHub* Hub = UMD::Hub(this))
		{
			Hub->OnRingAppeared.Broadcast(GetActorLocation(), ShownRadius);
		}
	}
	if (!bVisible)
	{
		bRingShown = false;
	}
	RimMID->SetScalarParameterValue(TEXT("Opacity"), FMath::Lerp(0.5f, 0.95f, RingAlpha));
}
