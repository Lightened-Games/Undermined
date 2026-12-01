// Undermined - walls, towers, keep.

#include "World/UMDStructure.h"
#include "World/UMDArt.h"
#include "World/UMDMeshLib.h"
#include "World/UMDKit.h"
#include "Components/StaticMeshComponent.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "FX/UMDBillboardEmitter.h"
#include "FX/UMDEffectActor.h"
#include "ProceduralMeshComponent.h"
#include "Engine/World.h"

namespace
{
	uint8 M(EUMDMat Mat) { return static_cast<uint8>(Mat); }
	FTransform At(const FVector& P, float Yaw = 0.0f) { return FTransform(FRotator(0, Yaw, 0), P); }
	float Ease(float T) { T = FMath::Clamp(T, 0.0f, 1.0f); return T * T * (3.0f - 2.0f * T); }
}

AUMDStructure::AUMDStructure()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;
	Pivot = CreateDefaultSubobject<USceneComponent>(TEXT("Pivot"));
	Pivot->SetupAttachment(Root);
	Body = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Body"));
	Body->SetupAttachment(Pivot);
	Body->bUseComplexAsSimpleCollision = true;
	Body->SetCollisionProfileName(TEXT("BlockAll"));
	Rubble = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Rubble"));
	Rubble->SetupAttachment(Root);
	Rubble->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Rubble->SetVisibility(false);
}

void AUMDStructure::Build(FName InId, EUMDStructureKind InKind, const FVector& InSize, bool bGate, int32 Seed)
{
	Id = InId;
	Kind = InKind;
	Size = InSize;
	SeedValue = Seed;
	Height = InSize.Z;
	FUMDMeshSet Set;
	switch (Kind)
	{
	case EUMDStructureKind::Wall:  BuildWall(Set, bGate); break;
	case EUMDStructureKind::Tower: BuildTower(Set); break;
	case EUMDStructureKind::Keep:  BuildKeep(Set); break;
	}
	Set.CommitAll(Body, [](uint8 I) { return UMDArt::Mat(static_cast<EUMDMat>(I)); }, [](uint8) { return false; });
	// Solid volume (kit render meshes carry no collision): blocks the defender and the camera's wall check.
	for (UStaticMeshComponent* P : Pieces)
	{
		if (P)
		{
			P->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			P->SetCanEverAffectNavigation(false);
			P->ComponentTags.AddUnique(UMDKit::NoCollideTag()); // covered by the Solid proxy
		}
	}
	if (Kind == EUMDStructureKind::Wall)
	{
		UBoxComponent* B = NewObject<UBoxComponent>(this);
		B->SetupAttachment(Pivot);
		B->SetBoxExtent(FVector(Size.X * 0.5f, Size.Y * 0.5f, Height * 0.5f));
		B->SetRelativeLocation(FVector(0, 0, Height * 0.5f));
		Solid = B;
	}
	else
	{
		UCapsuleComponent* Cap = NewObject<UCapsuleComponent>(this);
		Cap->SetupAttachment(Pivot);
		Cap->SetCapsuleSize(Size.X * 0.97f, FMath::Max(Size.X, Height * 0.5f + Size.X * 0.4f));
		Cap->SetRelativeLocation(FVector(0, 0, Height * 0.5f));
		Solid = Cap;
	}
	Solid->SetCollisionProfileName(TEXT("BlockAll"));
	Solid->SetHiddenInGame(true);
	Solid->SetCanEverAffectNavigation(true);
	Solid->RegisterComponent();
	BuildRubble(Seed);
}

namespace
{
	FString Fort(const TCHAR* Part)
	{
		return FString::Printf(TEXT("modular_fort_01/modular_fort_01_2k/modular_fort_01_%s"), Part);
	}

	const TCHAR* DoorParts[] = { TEXT("large_castle_door/large_castle_door_1k/large_castle_door_frame"),
		TEXT("large_castle_door/large_castle_door_1k/large_castle_door_left"), TEXT("large_castle_door/large_castle_door_1k/large_castle_door_right") };
	const TCHAR* ShieldParts[] = { TEXT("kite_shield/kite_shield_1k/kite_shield_body"), TEXT("kite_shield/kite_shield_1k/kite_shield_metal_trim"),
		TEXT("kite_shield/kite_shield_1k/kite_shield_clamps_and_bolts") };
}

UStaticMeshComponent* AUMDStructure::AddPiece(UStaticMesh* Mesh, const FVector& Local, float LocalYaw, const FVector& Scale, bool bCollide)
{
	const FVector World = GetActorTransform().TransformPosition(Local);
	UStaticMeshComponent* C = UMDKit::Place(this, Pivot, Mesh, World, GetActorRotation().Yaw + LocalYaw, Scale, bCollide, true);
	if (C) { Pieces.Add(C); }
	return C;
}

void AUMDStructure::BuildWall(FUMDMeshSet& Set, bool bGate)
{
	const float L = Size.X, T = Size.Y;
	// Kit walls: thickness along the mesh X, length along Y. Yaw 90 lays the length along our X; bFlipWalls picks the outer face.
	const float Yaw = 90.0f + (bFlipWalls ? 180.0f : 0.0f);
	if (!bGate)
	{
		UStaticMesh* WallMesh = UMDKit::Mesh(*Fort(TEXT("wall_thick_straight_01")));
		const int32 N = FMath::Max(1, FMath::RoundToInt(L / 1456.0f));
		for (int32 i = 0; i < N; ++i)
		{
			AddPiece(WallMesh, FVector((i - (N - 1) * 0.5f) * 1456.0f, 0.0f, 0.0f), Yaw, FVector(1.0f, 1.003f, 1.0f), true);
		}
		return;
	}
	// Gatehouse: the arched gate module in the middle, thin curtain either side, flush with the courtyard face.
	UStaticMesh* Gate = UMDKit::Mesh(*Fort(TEXT("wall_thin_gate_01")));
	UStaticMesh* Long = UMDKit::Mesh(*Fort(TEXT("wall_thin_straight_01")));
	UStaticMesh* Short = UMDKit::Mesh(*Fort(TEXT("wall_thin_straight_04")));
	const float GateLen = 742.0f;
	const float Y = T * 0.5f - 130.0f;
	AddPiece(Gate, FVector(0.0f, Y, 0.0f), Yaw, FVector::OneVector, true);
	for (int32 i = 0; i < 2; ++i)
	{
		const float Sgn = i == 0 ? -1.0f : 1.0f;
		AddPiece(Long, FVector(Sgn * (GateLen * 0.5f + 741.0f), Y, 0.0f), Yaw, FVector(1.0f, 1.003f, 1.0f), true);
		AddPiece(Short, FVector(Sgn * (GateLen * 0.5f + 1482.0f + 370.5f), Y, 0.0f), Yaw, FVector(1.0f, 1.006f, 1.0f), true);
	}
	// The barred castle door inside the arch, facing the courtyard.
	for (const TCHAR* Part : DoorParts)
	{
		if (UStaticMesh* D = UMDKit::Mesh(Part))
		{
			const FBoxSphereBounds B = D->GetBounds();
			AddPiece(D, FVector(B.Origin.X * 1.25f, Y + 20.0f, (B.Origin.Z - B.BoxExtent.Z) * 1.25f), 0.0f, FVector(1.25f), false);
		}
	}
	UMDMesh::AddBox(Set.Get(M(EUMDMat::Wood)), At(FVector(0, Y + 42.0f, 150.0f)), FVector(150.0f, 8.0f, 9.0f), 2.0f);
}

void AUMDStructure::BuildTower(FUMDMeshSet& Set)
{
	const float R = Size.X, H = Size.Z;
	const float S = R / 792.0f;
	AddPiece(UMDKit::Mesh(*Fort(TEXT("tower_round"))), FVector::ZeroVector, 0.0f, FVector(S, S, H / 1350.0f), true);
	// A pennant on the tower top.
	UMDMesh::AddCylinder(Set.Get(M(EUMDMat::Wood)), At(FVector(0, 0, H + 260.0f)), 6.0f, 280.0f, 8, true);
	UMDMesh::AddBox(Set.Get(M(EUMDMat::Cloth)), At(FVector(70.0f, 0, H + 470.0f)), FVector(70.0f, 2.0f, 34.0f), 1.0f);
}

void AUMDStructure::BuildKeep(FUMDMeshSet& Set)
{
	const float R = Size.X, H = Size.Z;
	const float S = R / 792.0f;
	AddPiece(UMDKit::Mesh(*Fort(TEXT("tower_round"))), FVector::ZeroVector, 0.0f, FVector(S, S, H / 1350.0f), true);
	// Slate cone roof inside the battlements, with a flag.
	UMDMesh::AddCylinder(Set.Get(M(EUMDMat::Roof)), At(FVector(0, 0, H - 40.0f + 420.0f)), R * 0.84f, 420.0f, 40, true, 0.0f, 0.6f);
	UMDMesh::AddCylinder(Set.Get(M(EUMDMat::Wood)), At(FVector(0, 0, H + 380.0f + 300.0f)), 9.0f, 300.0f, 8, true);
	UMDMesh::AddBox(Set.Get(M(EUMDMat::Cloth)), At(FVector(130.0f, 0, H + 380.0f + 500.0f)), FVector(130.0f, 3.0f, 75.0f), 1.0f);
	// Door on the south face (towards the gate), with a stone step.
	const float FaceY = -R + 18.0f;
	for (const TCHAR* Part : DoorParts)
	{
		if (UStaticMesh* D = UMDKit::Mesh(Part))
		{
			const FBoxSphereBounds B = D->GetBounds();
			AddPiece(D, FVector(B.Origin.X * 1.15f, FaceY - 12.0f, (B.Origin.Z - B.BoxExtent.Z) * 1.15f), 0.0f, FVector(1.15f), false);
		}
	}
	UMDMesh::AddBox(Set.Get(M(EUMDMat::StoneDark)), At(FVector(0, FaceY - 70.0f, 10.0f)), FVector(170.0f, 60.0f, 10.0f), 3.0f);
	// Heater shields either side of the door and long banners from the battlements.
	for (int32 s = -1; s <= 1; s += 2)
	{
		const float A = s * 22.0f;
		const FVector P = FRotator(0, -90.0f + A, 0).Vector() * (R + 6.0f);
		for (const TCHAR* Part : ShieldParts)
		{
			if (UStaticMesh* Sh = UMDKit::Mesh(Part))
			{
				AddPiece(Sh, FVector(P.X, P.Y, 380.0f), A, FVector(1.3f), false);
			}
		}
		const FVector BP = FRotator(0, -90.0f + s * 48.0f, 0).Vector() * (R + 4.0f);
		UMDMesh::AddBox(Set.Get(M(EUMDMat::Cloth)), FTransform(FRotator(0, s * 48.0f, 0), FVector(BP.X, BP.Y, H * 0.62f)), FVector(85.0f, 3.0f, H * 0.28f), 1.0f);
	}
}

void AUMDStructure::BuildRubble(int32 Seed)
{
	FRandomStream R(Seed * 17 + 3);
	FUMDMeshSet Set;
	FVector C, Half;
	UMD_GetFootprint(C, Half);
	C = GetActorTransform().InverseTransformPosition(C);
	const FVector InLocal = GetActorTransform().InverseTransformVector(InwardDir());
	const int32 N = Kind == EUMDStructureKind::Keep ? 70 : 40;
	for (int32 i = 0; i < N; ++i)
	{
		FVector P = C + FVector(R.FRandRange(-Half.X, Half.X), R.FRandRange(-Half.Y, Half.Y), 0.0f) * 1.05f;
		// Spill toward the courtyard.
		P += InLocal * R.FRandRange(0.0f, 260.0f);
		const float S = R.FRandRange(30.0f, 85.0f);
		const FRotator Rot(R.FRandRange(-25, 25), R.FRandRange(0, 360), R.FRandRange(-25, 25));
		FUMDMeshData& D = Set.Get(M(i % 3 == 0 ? EUMDMat::StoneDark : EUMDMat::Blocks));
		UMDMesh::AddBox(D, FTransform(Rot, P + FVector(0, 0, S * 0.5f)), FVector(S, S * R.FRandRange(0.6f, 1.0f), S * R.FRandRange(0.5f, 0.9f)), S * 0.15f);
	}
	// A dirt mound under the blocks.
	TArray<FVector2D> Profile;
	const float MR = FMath::Max(Half.X, Half.Y) * (Kind == EUMDStructureKind::Wall ? 0.5f : 0.9f);
	for (float t : { 1.0f, 0.75f, 0.45f, 0.0f })
	{
		Profile.Add(FVector2D(MR * t + 1.0f, 140.0f * (1.0f - t * t)));
	}
	UMDMesh::AddLathe(Set.Get(M(EUMDMat::Dirt)), FTransform(FRotator::ZeroRotator, C + InLocal * 120.0f, FVector(Kind == EUMDStructureKind::Wall ? 2.4f : 1.0f, 1.0f, 1.0f)), Profile, 24);
	Set.CommitAll(Rubble, [](uint8 I) { return UMDArt::Mat(static_cast<EUMDMat>(I)); }, [](uint8) { return false; });
}

FVector AUMDStructure::InwardDir() const
{
	if (Kind == EUMDStructureKind::Wall)
	{
		return GetActorRotation().RotateVector(FVector(0, 1, 0));
	}
	const FVector To = -FVector(GetActorLocation().X, GetActorLocation().Y, 0.0f);
	return To.IsNearlyZero() ? FVector(0, -1, 0) : To.GetSafeNormal();
}

FVector AUMDStructure::UMD_GetTagPoint() const
{
	const float Top = Kind == EUMDStructureKind::Wall ? Height + 150.0f : (Kind == EUMDStructureKind::Keep ? Height + 900.0f : Height + 250.0f);
	return GetActorLocation() + FVector(0, 0, bCollapsing ? Top * (1.0f - SinkFraction) : Top) + (Kind == EUMDStructureKind::Wall ? InwardDir() * 200.0f : FVector::ZeroVector);
}

void AUMDStructure::UMD_GetFootprint(FVector& OutCentre, FVector& OutHalf) const
{
	OutCentre = GetActorLocation();
	switch (Kind)
	{
	case EUMDStructureKind::Wall:
	{
		const FVector Along = GetActorRotation().RotateVector(FVector(1, 0, 0));
		const bool bAlongX = FMath::Abs(Along.X) > 0.5f;
		OutHalf = bAlongX ? FVector(Size.X * 0.5f, Size.Y * 0.5f, Height) : FVector(Size.Y * 0.5f, Size.X * 0.5f, Height);
		break;
	}
	case EUMDStructureKind::Tower:
		OutHalf = FVector(Size.X, Size.X, Height);
		break;
	case EUMDStructureKind::Keep:
		OutHalf = FVector(Size.X + 30.0f, Size.X + 30.0f, Height);
		break;
	}
}

void AUMDStructure::UMD_OnUndermineWarning()
{
	if (bWarned || bCollapsing)
	{
		return;
	}
	bWarned = true;
	WarnAge = 0.0f;
	FVector C, Half;
	UMD_GetFootprint(C, Half);
	Trickle = NewObject<UUMDBillboardEmitter>(this);
	Trickle->SetupAttachment(Root);
	Trickle->RegisterComponent();
	FUMDEmitterParams P;
	P.Rate = 9.0f; P.MaxParticles = 30; P.Lifetime = 2.2f; P.SizeStart = 50.0f; P.SizeEnd = 220.0f; P.Velocity = FVector(0, 0, -60);
	P.VelocityJitter = FVector(60, 60, 40); P.Drag = 0.8f; P.OpacityPeak = 0.55f; P.SpawnRadius = FMath::Min(FMath::Max(Half.X, Half.Y), 600.0f);
	P.Tint = FLinearColor(0.55f, 0.5f, 0.44f);
	Trickle->Setup(UMDArt::Mat(EUMDMat::Dust), P, SeedValue);
	const FVector Face = InwardDir() * (Kind == EUMDStructureKind::Wall ? Size.Y * 0.5f + 40.0f : FMath::Min(Half.X, Half.Y) * 0.6f);
	Trickle->SetWorldLocation(GetActorLocation() + Face + FVector(0, 0, FMath::Min(Height * 0.45f, 420.0f)));
	Trickle->SetEmitting(true);
	SetActorTickEnabled(true);
}

void AUMDStructure::UMD_Collapse()
{
	if (bCollapsing)
	{
		return;
	}
	bCollapsing = true;
	CollapseAge = 0.0f;
	if (Trickle)
	{
		Trickle->SetEmitting(false);
	}
	FVector C, Half;
	UMD_GetFootprint(C, Half);
	const float Scale = Kind == EUMDStructureKind::Keep ? 1.6f : (Kind == EUMDStructureKind::Tower ? 1.0f : 1.2f);
	AUMDEffectActor::Spawn(GetWorld(), EUMDEffect::Collapse, C + InwardDir() * 150.0f + FVector(0, 0, 100), Scale, SeedValue);
	SetActorTickEnabled(true);
}

void AUMDStructure::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const FVector In = InwardDir();
	const FVector Axis = FVector::CrossProduct(FVector::UpVector, In).GetSafeNormal();
	if (!bCollapsing)
	{
		if (bWarned)
		{
			WarnAge += DeltaSeconds;
			// A slow creaking sway, growing as the supports burn.
			const float Sway = WarningSwayDeg * FMath::Min(1.0f, WarnAge / 3.0f) * FMath::Sin(WarnAge * 5.3f);
			Pivot->SetWorldRotation(FQuat(Axis, FMath::DegreesToRadians(Sway)) * GetActorQuat());
		}
		return;
	}
	CollapseAge += DeltaSeconds;
	const float SinkT = Ease((CollapseAge - CollapseShudderSeconds) / CollapseSinkSeconds);
	FVector Offset = FVector(0, 0, -Height * SinkFraction * SinkT);
	if (CollapseAge < CollapseShudderSeconds + 0.3f)
	{
		const float J = 7.0f * (1.0f - SinkT);
		Offset += FVector(FMath::Sin(CollapseAge * 61.0f) * J, FMath::Cos(CollapseAge * 47.0f) * J, FMath::Sin(CollapseAge * 53.0f) * J * 0.4f);
	}
	// Falls away from the courtyard (into the burnt-out tunnel under the outer face), the keep tilts toward its tunnel.
	const float Tilt = -CollapseTiltDeg * SinkT;
	Pivot->SetWorldLocationAndRotation(GetActorLocation() + Offset, FQuat(Axis, FMath::DegreesToRadians(Tilt)) * GetActorQuat());
	if (CollapseAge > CollapseShudderSeconds + 0.2f)
	{
		Rubble->SetVisibility(true);
		const float G = Ease((CollapseAge - CollapseShudderSeconds - 0.2f) / 1.2f);
		Rubble->SetRelativeScale3D(FVector(FMath::Max(G, 0.01f), FMath::Max(G, 0.01f), FMath::Max(G * G, 0.01f)));
	}
	if (!bSecondPuff && CollapseAge > CollapseShudderSeconds + 0.6f)
	{
		bSecondPuff = true;
		FVector C, Half;
		UMD_GetFootprint(C, Half);
		AUMDEffectActor::Spawn(GetWorld(), EUMDEffect::Collapse, C + In * 300.0f, Kind == EUMDStructureKind::Keep ? 1.4f : 0.9f, SeedValue + 9);
	}
	if (CollapseAge > CollapseShudderSeconds + CollapseSinkSeconds + 1.5f)
	{
		SetActorTickEnabled(false);
	}
}
