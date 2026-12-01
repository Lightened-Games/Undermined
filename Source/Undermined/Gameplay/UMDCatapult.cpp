// Undermined - catapult stones.

#include "Gameplay/UMDCatapult.h"
#include "Core/UMDRoundConfig.h"
#include "Core/UMDEventHub.h"
#include "World/UMDArt.h"
#include "World/UMDMeshLib.h"
#include "World/UMDKit.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "FX/UMDEffectActor.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/World.h"
#include "Undermined.h"

namespace
{
	void Annulus(UProceduralMeshComponent* Mesh, float Radius, float Width, UMaterialInterface* Mat)
	{
		FUMDMeshData D;
		const int32 Segs = 64;
		const float R0 = FMath::Max(1.0f, Radius - Width * 0.5f), R1 = Radius + Width * 0.5f;
		for (int32 i = 0; i <= Segs; ++i)
		{
			const float A = UE_TWO_PI * i / Segs;
			const FVector Dir(FMath::Cos(A), FMath::Sin(A), 0.0f);
			for (int32 j = 0; j < 2; ++j)
			{
				D.Verts.Add(Dir * (j == 0 ? R0 : R1));
				D.Normals.Add(FVector::UpVector);
				D.UVs.Add(FVector2D(static_cast<float>(i) / Segs, static_cast<float>(j)));
				D.Tangents.Add(FProcMeshTangent(FVector(-Dir.Y, Dir.X, 0.0f), false));
			}
		}
		for (int32 i = 0; i < Segs; ++i)
		{
			const int32 A0 = i * 2, A1 = A0 + 1, B0 = A0 + 2, B1 = A0 + 3;
			D.Tris.Append({ A0, B1, A1, A0, B0, B1 });
		}
		UMDMesh::Commit(Mesh, 0, D, Mat, false);
	}
}

AUMDStone::AUMDStone()
{
	PrimaryActorTick.bCanEverTick = true;
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;
	Rock = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Rock"));
	Rock->SetupAttachment(Root);
	Rock->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Marker = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Marker"));
	Marker->SetupAttachment(Root);
	Marker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Marker->SetCastShadow(false);
	Marker->SetUsingAbsoluteLocation(true);
	MarkerInner = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("MarkerInner"));
	MarkerInner->SetupAttachment(Root);
	MarkerInner->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	MarkerInner->SetCastShadow(false);
	MarkerInner->SetUsingAbsoluteLocation(true);
}

void AUMDStone::Launch(const FVector& InOrigin, const FVector& InTarget, float InFlightSeconds, float InRingRadius, int32 Seed)
{
	Origin = InOrigin;
	Target = InTarget;
	FlightSeconds = FMath::Max(0.3f, InFlightSeconds);
	RingRadius = InRingRadius;
	FRandomStream R(Seed);
	Spin = FRotator(R.FRandRange(-260, 260), R.FRandRange(-260, 260), R.FRandRange(-260, 260));

	// A real scanned boulder, sized to StoneRadius and centred on the spin pivot.
	if (UStaticMesh* BoulderMesh = UMDKit::Mesh(*StoneKitMesh))
	{
		UStaticMeshComponent* B = NewObject<UStaticMeshComponent>(this);
		B->SetStaticMesh(BoulderMesh);
		B->SetupAttachment(Rock);
		B->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		B->SetCanEverAffectNavigation(false);
		B->ComponentTags.Add(UMDKit::NoCollideTag()); // projectile visual
		const FBoxSphereBounds Bo = BoulderMesh->GetBounds();
		const float S = StoneRadius / FMath::Max(1.0f, Bo.BoxExtent.GetMax());
		B->SetRelativeScale3D(FVector(S));
		B->SetRelativeLocation(-Bo.Origin * S);
		B->SetRelativeRotation(FRotator(R.FRandRange(0, 360), R.FRandRange(0, 360), 0));
		B->RegisterComponent();
		Marker->SetWorldLocation(Target + FVector(0, 0, 3.0f));
		MarkerMID = UMaterialInstanceDynamic::Create(UMDArt::Mat(EUMDMat::Danger), this);
		InnerMID = UMaterialInstanceDynamic::Create(UMDArt::Mat(EUMDMat::Danger), this);
		Annulus(Marker, RingRadius, 14.0f, MarkerMID);
		Annulus(MarkerInner, RingRadius, 8.0f, InnerMID);
		MarkerInner->SetWorldLocation(Target + FVector(0, 0, 3.5f));
		SetActorLocation(Origin);
		return;
	}
	// Fallback: a rough boulder from a few overlapping bevelled blocks.
	FUMDMeshData D;
	for (int32 i = 0; i < 4; ++i)
	{
		const FVector Off(R.FRandRange(-0.3f, 0.3f), R.FRandRange(-0.3f, 0.3f), R.FRandRange(-0.25f, 0.25f));
		const FRotator Rot(R.FRandRange(0, 90), R.FRandRange(0, 90), R.FRandRange(0, 90));
		UMDMesh::AddBox(D, FTransform(Rot, Off * StoneRadius), FVector(StoneRadius * R.FRandRange(0.6f, 0.85f)), StoneRadius * 0.25f, 2.0f);
	}
	UMDMesh::Commit(Rock, 0, D, UMDArt::Mat(EUMDMat::StoneDark), false);

	MarkerMID = UMaterialInstanceDynamic::Create(UMDArt::Mat(EUMDMat::Danger), this);
	InnerMID = UMaterialInstanceDynamic::Create(UMDArt::Mat(EUMDMat::Danger), this);
	Annulus(Marker, RingRadius, 14.0f, MarkerMID);
	Annulus(MarkerInner, RingRadius, 8.0f, InnerMID);
	Marker->SetWorldLocation(Target + FVector(0, 0, 3.0f));
	MarkerInner->SetWorldLocation(Target + FVector(0, 0, 3.5f));
	SetActorLocation(Origin);
}

void AUMDStone::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Age += DeltaSeconds;
	if (!bLanded)
	{
		const float T = FMath::Clamp(Age / FlightSeconds, 0.0f, 1.0f);
		FVector P = FMath::Lerp(Origin, Target, T);
		P.Z += 4.0f * ArcHeight * T * (1.0f - T);
		SetActorLocation(P + FVector(0, 0, StoneRadius * 0.7f));
		Rock->AddLocalRotation(Spin * DeltaSeconds);
		// Landing ring: the inner ring closes onto the outer one as the stone comes down.
		const float Pulse = 0.65f + 0.35f * FMath::Sin(Age * 18.0f);
		MarkerMID->SetScalarParameterValue(TEXT("Opacity"), FMath::Min(1.0f, Age / 0.25f) * Pulse);
		MarkerMID->SetScalarParameterValue(TEXT("EmissiveStrength"), FMath::Min(MarkerEmissive, 3.5f));
		InnerMID->SetScalarParameterValue(TEXT("Opacity"), FMath::Min(1.0f, Age / 0.25f) * 0.8f);
		InnerMID->SetScalarParameterValue(TEXT("EmissiveStrength"), FMath::Min(MarkerEmissive, 3.5f));
		MarkerInner->SetWorldScale3D(FVector(FMath::Lerp(2.2f, 1.0f, T), FMath::Lerp(2.2f, 1.0f, T), 1.0f));
		if (T >= 1.0f)
		{
			bLanded = true;
			Marker->SetVisibility(false);
			MarkerInner->SetVisibility(false);
			SetActorLocation(Target + FVector(0, 0, StoneRadius * 0.45f));
			AUMDEffectActor::Spawn(GetWorld(), EUMDEffect::StoneImpact, Target + FVector(0, 0, 10), 1.0f, static_cast<int32>(Age * 1000.0f));
			SetActorTickEnabled(false);
		}
	}
}

UUMDCatapultDirector::UUMDCatapultDirector()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UUMDCatapultDirector::Init(const UUMDRoundConfig* InConfig, UUMDEventHub* InHub, int32 Seed)
{
	Config = const_cast<UUMDRoundConfig*>(InConfig);
	Hub = InHub;
	Rng.Initialize(Seed);
	NextLaunch = Config ? Config->CatapultFirstShot : 12.0f;
	Shake = 0.0f;
	Launched = 0;
}

bool UUMDCatapultDirector::Advance(float ActiveTime, float DeltaSeconds, const FVector& DefenderLocation, FVector& OutImpact)
{
	if (!Config)
	{
		return false;
	}
	Shake *= FMath::Pow(0.5f, DeltaSeconds / FMath::Max(Config->CatapultShakeHalfLife, 0.05f));
	if (Shake < 0.005f)
	{
		Shake = 0.0f;
	}

	if (ActiveTime >= NextLaunch)
	{
		NextLaunch = ActiveTime + Rng.FRandRange(Config->CatapultIntervalMin, Config->CatapultIntervalMax);
		const float Half = Config->CourtyardHalf - 250.0f;
		FVector Target;
		if (Rng.FRand() < Config->CatapultAimAtPlayerChance)
		{
			Target = DefenderLocation + FVector(Rng.FRandRange(-1.0f, 1.0f), Rng.FRandRange(-1.0f, 1.0f), 0.0f) * Config->CatapultAimScatter;
		}
		else
		{
			Target = FVector(Rng.FRandRange(-Half, Half), Rng.FRandRange(-Half, Half * 0.3f), 0.0f);
		}
		Target.X = FMath::Clamp(Target.X, -Half, Half);
		Target.Y = FMath::Clamp(Target.Y, -Half, Half);
		// Never onto the keep roof: push the point out of its footprint.
		const FVector KC(Config->KeepCentre.X, Config->KeepCentre.Y, 0.0f);
		const float KR = Config->KeepHalf.X + 200.0f;
		if (FVector::Dist2D(Target, KC) < KR)
		{
			const FVector Out = (FVector(Target.X, Target.Y, 0.0f) - KC).GetSafeNormal2D();
			Target = KC + (Out.IsNearlyZero() ? FVector(0, -1, 0) : Out) * KR;
		}
		Target.Z = 0.0f;
		FActorSpawnParameters P;
		P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		if (AUMDStone* Stone = GetWorld()->SpawnActor<AUMDStone>(AUMDStone::StaticClass(), FTransform(Config->CatapultOrigin), P))
		{
			Stone->Launch(Config->CatapultOrigin, Target, Config->CatapultTelegraph, Config->CatapultHitRadius, ++Launched * 97);
			InFlight.Add(Stone);
			UE_LOG(LogUMD, Log, TEXT("[UMD] Catapult stone %d -> %s"), Launched, *Target.ToCompactString());
			if (Hub)
			{
				Hub->OnStoneIncoming.Broadcast(Target, Config->CatapultTelegraph);
			}
		}
	}

	bool bLandedNow = false;
	for (int32 i = InFlight.Num() - 1; i >= 0; --i)
	{
		AUMDStone* S = InFlight[i];
		if (!S)
		{
			InFlight.RemoveAt(i);
			continue;
		}
		if (S->HasLanded())
		{
			OutImpact = S->GetTarget();
			bLandedNow = true;
			Shake += Config->CatapultShake;
			InFlight.RemoveAt(i);
		}
	}
	return bLandedNow;
}

void UUMDCatapultDirector::GetIncoming(TArray<FVector4>& Out) const
{
	Out.Reset();
	for (const AUMDStone* S : InFlight)
	{
		if (S && !S->HasLanded())
		{
			const FVector T = S->GetTarget();
			Out.Add(FVector4(T.X, T.Y, T.Z, S->TimeToImpact()));
		}
	}
}
