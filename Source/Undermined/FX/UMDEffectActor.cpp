// Undermined - one-shot world effects.

#include "FX/UMDEffectActor.h"
#include "World/UMDArt.h"
#include "Components/PointLightComponent.h"
#include "Engine/World.h"

AUMDEffectActor::AUMDEffectActor()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent->SetMobility(EComponentMobility::Movable);
	SetCanBeDamaged(false);
}

AUMDEffectActor* AUMDEffectActor::Spawn(UWorld* World, EUMDEffect Kind, const FVector& Location, float Scale, int32 Seed)
{
	if (!World)
	{
		return nullptr;
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AUMDEffectActor* FX = World->SpawnActor<AUMDEffectActor>(AUMDEffectActor::StaticClass(), FTransform(Location), Params);
	if (FX)
	{
		FX->Configure(Kind, Scale, Seed);
	}
	return FX;
}

UUMDBillboardEmitter* AUMDEffectActor::AddEmitter(EUMDMat Mat, const FUMDEmitterParams& Params, int32 Seed, int32 Burst)
{
	UUMDBillboardEmitter* E = NewObject<UUMDBillboardEmitter>(this);
	E->SetupAttachment(RootComponent);
	E->RegisterComponent();
	E->Setup(UMDArt::Mat(Mat), Params, Seed);
	E->Burst(Burst);
	Emitters.Add(E);
	return E;
}

void AUMDEffectActor::Configure(EUMDEffect InKind, float S, int32 Seed)
{
	Kind = InKind;
	const FLinearColor Earth(0.36f, 0.29f, 0.22f);
	const FLinearColor StoneDust(0.55f, 0.51f, 0.46f);
	FUMDEmitterParams P;
	switch (Kind)
	{
	case EUMDEffect::Footstep:
		P.Lifetime = 0.9f; P.SizeStart = 25.0f; P.SizeEnd = 80.0f; P.Velocity = FVector(0, 0, 25); P.VelocityJitter = FVector(50, 50, 10);
		P.Drag = 2.0f; P.OpacityPeak = 0.28f; P.SpawnRadius = 20.0f; P.Tint = StoneDust;
		AddEmitter(EUMDMat::Dust, P, Seed, 2);
		MaxLife = 1.2f;
		break;
	case EUMDEffect::BowlDust:
		P.Lifetime = 1.1f; P.SizeStart = 30.0f; P.SizeEnd = 120.0f; P.Velocity = FVector(0, 0, 30); P.VelocityJitter = FVector(90, 90, 15);
		P.Drag = 2.0f; P.OpacityPeak = 0.4f; P.SpawnRadius = 25.0f; P.Tint = StoneDust;
		AddEmitter(EUMDMat::Dust, P, Seed, 5);
		MaxLife = 1.4f;
		break;
	case EUMDEffect::LiftSparks:
		P.Lifetime = 0.8f; P.SizeStart = 9.0f; P.SizeEnd = 3.0f; P.Velocity = FVector(0, 0, 260); P.VelocityJitter = FVector(140, 140, 120);
		P.Gravity = 300.0f; P.OpacityPeak = 1.0f; P.Emissive = 2.2f; P.FadeIn = 0.0f; P.SpawnRadius = 18.0f; P.Tint = FLinearColor(1.0f, 0.78f, 0.38f);
		AddEmitter(EUMDMat::Spark, P, Seed, 14);
		MaxLife = 1.0f;
		break;
	case EUMDEffect::DigDirt:
		P.Lifetime = 1.0f; P.SizeStart = 40.0f * S; P.SizeEnd = 110.0f * S; P.Velocity = FVector(0, 0, 420); P.VelocityJitter = FVector(160, 160, 140);
		P.Gravity = 1100.0f; P.Drag = 0.4f; P.OpacityPeak = 0.95f; P.SpawnRadius = 30.0f; P.Tint = Earth; P.FadeIn = 0.03f;
		AddEmitter(EUMDMat::DirtBurst, P, Seed, 6);
		P = FUMDEmitterParams();
		P.Lifetime = 1.4f; P.SizeStart = 60.0f; P.SizeEnd = 200.0f; P.Velocity = FVector(0, 0, 50); P.VelocityJitter = FVector(80, 80, 20);
		P.Drag = 1.5f; P.OpacityPeak = 0.35f; P.SpawnRadius = 40.0f; P.Tint = Earth;
		AddEmitter(EUMDMat::Dust, P, Seed + 1, 3);
		MaxLife = 1.8f;
		break;
	case EUMDEffect::MissThud:
		P.Lifetime = 1.6f; P.SizeStart = 70.0f; P.SizeEnd = 240.0f; P.Velocity = FVector(0, 0, 60); P.VelocityJitter = FVector(120, 120, 30);
		P.Drag = 1.4f; P.OpacityPeak = 0.45f; P.SpawnRadius = 60.0f; P.Tint = Earth;
		AddEmitter(EUMDMat::Dust, P, Seed, 5);
		MaxLife = 2.0f;
		break;
	case EUMDEffect::CaveIn:
		// The ground drops: a ring of dirt thrown up, then a slow dust column out of the sinkhole.
		P.Lifetime = 1.4f; P.SizeStart = 70.0f * S; P.SizeEnd = 200.0f * S; P.Velocity = FVector(0, 0, 650); P.VelocityJitter = FVector(320, 320, 250);
		P.Gravity = 1200.0f; P.Drag = 0.3f; P.OpacityPeak = 1.0f; P.SpawnRadius = 200.0f * S; P.Tint = Earth; P.FadeIn = 0.02f;
		AddEmitter(EUMDMat::DirtBurst, P, Seed, 16);
		P = FUMDEmitterParams();
		// The digger stands at the rim: a column sized for the over-the-shoulder camera (the old 7.6 m one blanked the view).
		P.Lifetime = 3.2f; P.SizeStart = 110.0f * S; P.SizeEnd = 300.0f * S; P.Velocity = FVector(30, 10, 220); P.VelocityJitter = FVector(100, 100, 60);
		P.Drag = 0.6f; P.OpacityPeak = 0.25f; P.SpawnRadius = 120.0f * S; P.Tint = Earth * 0.8f;
		AddEmitter(EUMDMat::Dust, P, Seed + 1, 5);
		MaxLife = 5.5f;
		break;
	case EUMDEffect::StoneImpact:
		P.Lifetime = 1.3f; P.SizeStart = 60.0f; P.SizeEnd = 160.0f; P.Velocity = FVector(0, 0, 700); P.VelocityJitter = FVector(420, 420, 300);
		P.Gravity = 1300.0f; P.Drag = 0.3f; P.OpacityPeak = 1.0f; P.SpawnRadius = 60.0f; P.Tint = StoneDust * 0.8f; P.FadeIn = 0.02f;
		AddEmitter(EUMDMat::DirtBurst, P, Seed, 12);
		P = FUMDEmitterParams();
		// Softer, thinner dust so the landing does not leave a dark smudge on the ground (user, 2026-11-11).
		P.Lifetime = 2.6f; P.SizeStart = 180.0f; P.SizeEnd = 480.0f; P.Velocity = FVector(20, 0, 140); P.VelocityJitter = FVector(140, 140, 60);
		P.Drag = 0.7f; P.OpacityPeak = 0.32f; P.SpawnRadius = 100.0f; P.Tint = StoneDust;
		AddEmitter(EUMDMat::Dust, P, Seed + 1, 7);
		P = FUMDEmitterParams();
		P.Lifetime = 0.6f; P.SizeStart = 8.0f; P.SizeEnd = 3.0f; P.Velocity = FVector(0, 0, 500); P.VelocityJitter = FVector(500, 500, 300);
		P.Gravity = 900.0f; P.OpacityPeak = 1.0f; P.Emissive = 2.4f; P.FadeIn = 0.0f; P.SpawnRadius = 20.0f; P.Tint = FLinearColor(1.0f, 0.7f, 0.4f);
		AddEmitter(EUMDMat::Spark, P, Seed + 2, 12);
		LightPeak = ImpactLightCandela;
		MaxLife = 3.5f;
		break;
	case EUMDEffect::Collapse:
		// Sized for the close over-the-shoulder camera: big translucent quads filled the screen and hitched (glitch log).
		P.Lifetime = 6.0f; P.SizeStart = 320.0f * S; P.SizeEnd = 950.0f * S; P.Velocity = FVector(40, 0, 220); P.VelocityJitter = FVector(260, 260, 120);
		P.Drag = 0.5f; P.OpacityPeak = 0.75f; P.SpawnRadius = 450.0f * S; P.Tint = StoneDust;
		AddEmitter(EUMDMat::Dust, P, Seed, 10);
		P = FUMDEmitterParams();
		P.Lifetime = 1.8f; P.SizeStart = 90.0f * S; P.SizeEnd = 260.0f * S; P.Velocity = FVector(0, 0, 500); P.VelocityJitter = FVector(450, 450, 300);
		P.Gravity = 1200.0f; P.Drag = 0.3f; P.OpacityPeak = 1.0f; P.SpawnRadius = 350.0f * S; P.Tint = StoneDust * 0.7f; P.FadeIn = 0.02f;
		AddEmitter(EUMDMat::DirtBurst, P, Seed + 1, 20);
		MaxLife = 8.0f;
		break;
	}

	if (LightPeak > 0.0f)
	{
		Light = NewObject<UPointLightComponent>(this);
		Light->SetupAttachment(RootComponent);
		Light->SetRelativeLocation(FVector(0, 0, 120));
		Light->SetIntensityUnits(ELightUnits::Candelas);
		Light->SetCastShadows(false);
		Light->SetLightColor(FLinearColor(1.0f, 0.62f, 0.32f));
		Light->SetAttenuationRadius(1400.0f);
		Light->SetIntensity(LightPeak);
		Light->RegisterComponent();
	}
	SetActorTickEnabled(true);
}

void AUMDEffectActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Age += DeltaSeconds;
	if (Light)
	{
		const float T = Age / FMath::Max(ImpactLightSeconds, 0.01f);
		Light->SetIntensity(T < 1.0f ? LightPeak * FMath::Square(1.0f - T) : 0.0f);
	}
	bool bLive = Age < ImpactLightSeconds;
	for (UUMDBillboardEmitter* E : Emitters)
	{
		bLive |= E && E->HasLiveParticles();
	}
	if (!bLive || Age > MaxLife)
	{
		Destroy();
	}
}
