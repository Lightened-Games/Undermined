// Undermined - castle builder.

#include "World/UMDCastleBuilder.h"
#include "World/UMDArt.h"
#include "World/UMDMeshLib.h"
#include "World/UMDStructure.h"
#include "World/UMDKit.h"
#include "World/UMDSentry.h"
#include "Core/UMDInterfaces.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "FX/UMDBillboardEmitter.h"
#include "Core/UMDRoundConfig.h"
#include "Undermined.h"
#include "ProceduralMeshComponent.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"

namespace
{
	uint8 M(EUMDMat Mat) { return static_cast<uint8>(Mat); }
	FTransform At(const FVector& P, float Yaw = 0.0f) { return FTransform(FRotator(0, Yaw, 0), P); }

	/** Rough-hewn timber stack: logs side by side, layered. */
	void Woodpile(FUMDMeshSet& Set, const FVector& C, float Yaw)
	{
		const FRotator R(0, Yaw, 0);
		for (int32 Layer = 0; Layer < 4; ++Layer)
		{
			const int32 N = 6 - Layer;
			for (int32 i = 0; i < N; ++i)
			{
				const FVector Off = R.RotateVector(FVector(0, (i - (N - 1) * 0.5f) * 24.0f, 12.0f + Layer * 21.0f));
				UMDMesh::AddCylinder(Set.Get(M(EUMDMat::Wood)), FTransform(FRotator(90, Yaw, 0), C + Off), 11.0f, 95.0f, 10, true);
			}
		}
	}

	void Well(FUMDMeshSet& Set, const FVector& C)
	{
		TArray<FVector2D> Ring = { FVector2D(110.0f, 0.0f), FVector2D(112.0f, 70.0f), FVector2D(118.0f, 78.0f), FVector2D(118.0f, 90.0f),
			FVector2D(86.0f, 90.0f), FVector2D(84.0f, 78.0f), FVector2D(84.0f, 10.0f) };
		UMDMesh::AddLathe(Set.Get(M(EUMDMat::BlocksPale)), At(C), Ring, 24, 1.5f);
		UMDMesh::AddCylinder(Set.Get(M(EUMDMat::Iron)), At(C + FVector(0, 0, 20.0f)), 84.0f, 4.0f, 24, true);
		for (int32 s = -1; s <= 1; s += 2)
		{
			UMDMesh::AddBox(Set.Get(M(EUMDMat::Wood)), At(C + FVector(s * 100.0f, 0, 170.0f)), FVector(8.0f, 8.0f, 100.0f), 2.0f);
		}
		UMDMesh::AddCylinder(Set.Get(M(EUMDMat::Wood)), FTransform(FRotator(0, 0, 90), C + FVector(0, 0, 215.0f)), 7.0f, 100.0f, 10, true);
		UMDMesh::AddTapered(Set.Get(M(EUMDMat::Roof)), At(C + FVector(0, 0, 290.0f)), FVector(135.0f, 95.0f, 45.0f), FVector2D(1.0f, 0.05f));
	}

	void Brazier(FUMDMeshSet& Set, const FVector& C)
	{
		for (int32 i = 0; i < 3; ++i)
		{
			const float A = 120.0f * i;
			const FVector Dir = FRotator(0, A, 0).Vector();
			UMDMesh::AddBox(Set.Get(M(EUMDMat::Iron)), FTransform(FRotator(-12.0f, A, 0), C + Dir * 22.0f + FVector(0, 0, 50.0f)), FVector(3.0f, 3.0f, 52.0f), 0.5f);
		}
		TArray<FVector2D> Bowl = { FVector2D(14.0f, 0.0f), FVector2D(38.0f, 16.0f), FVector2D(44.0f, 26.0f), FVector2D(38.0f, 24.0f), FVector2D(0.5f, 8.0f) };
		UMDMesh::AddLathe(Set.Get(M(EUMDMat::Iron)), At(C + FVector(0, 0, 96.0f)), Bowl, 16);
		TArray<FVector2D> Coals = { FVector2D(36.0f, 0.0f), FVector2D(20.0f, 8.0f), FVector2D(0.5f, 10.0f) };
		UMDMesh::AddLathe(Set.Get(M(EUMDMat::Glow)), At(C + FVector(0, 0, 112.0f)), Coals, 12);
	}

	void Tent(FUMDMeshSet& Set, const FVector& C, float Yaw, bool bDark)
	{
		UMDMesh::AddTapered(Set.Get(M(bDark ? EUMDMat::ClothDark : EUMDMat::Cloth)), At(C + FVector(0, 0, 160.0f), Yaw), FVector(260.0f, 200.0f, 160.0f), FVector2D(1.0f, 0.02f));
		UMDMesh::AddBox(Set.Get(M(EUMDMat::Wood)), At(C + FVector(0, 0, 175.0f), Yaw), FVector(275.0f, 5.0f, 5.0f), 1.0f);
	}

	void Catapult(FUMDMeshSet& Frame, FUMDMeshSet& Arm)
	{
		// Base frame: two long rails, cross beams, A-frame uprights, an axle and wheels.
		for (int32 s = -1; s <= 1; s += 2)
		{
			UMDMesh::AddBox(Frame.Get(M(EUMDMat::Wood)), At(FVector(0, s * 120.0f, 60.0f)), FVector(380.0f, 18.0f, 18.0f), 3.0f);
			UMDMesh::AddBox(Frame.Get(M(EUMDMat::Wood)), FTransform(FRotator(-35, 0, 0), FVector(-60.0f, s * 120.0f, 220.0f)), FVector(14.0f, 14.0f, 190.0f), 3.0f);
			UMDMesh::AddBox(Frame.Get(M(EUMDMat::Wood)), FTransform(FRotator(35, 0, 0), FVector(60.0f, s * 120.0f, 220.0f)), FVector(14.0f, 14.0f, 190.0f), 3.0f);
			for (int32 w = -1; w <= 1; w += 2)
			{
				UMDMesh::AddCylinder(Frame.Get(M(EUMDMat::Wood)), FTransform(FRotator(0, 0, 90), FVector(w * 290.0f, s * 150.0f, 55.0f)), 55.0f, 10.0f, 16, true);
			}
		}
		for (float X : { -320.0f, 0.0f, 320.0f })
		{
			UMDMesh::AddBox(Frame.Get(M(EUMDMat::Wood)), At(FVector(X, 0, 60.0f)), FVector(16.0f, 135.0f, 14.0f), 3.0f);
		}
		UMDMesh::AddCylinder(Frame.Get(M(EUMDMat::Iron)), FTransform(FRotator(0, 0, 90), FVector(0, 0, 380.0f)), 10.0f, 150.0f, 12, true);
		// Throwing arm (pivots at the axle): beam, sling cup and counterweight box.
		UMDMesh::AddBox(Arm.Get(M(EUMDMat::Wood)), At(FVector(-150.0f, 0, 0)), FVector(330.0f, 14.0f, 14.0f), 3.0f);
		UMDMesh::AddBox(Arm.Get(M(EUMDMat::Planks)), At(FVector(150.0f, 0, -40.0f)), FVector(70.0f, 70.0f, 70.0f), 4.0f);
		TArray<FVector2D> Cup = { FVector2D(8.0f, 0.0f), FVector2D(40.0f, 14.0f), FVector2D(44.0f, 24.0f) };
		UMDMesh::AddLathe(Arm.Get(M(EUMDMat::Iron)), At(FVector(-470.0f, 0, 10.0f)), Cup, 12);
	}

	void Commit(UProceduralMeshComponent* Mesh, const FUMDMeshSet& Set, bool bCollision)
	{
		Set.CommitAll(Mesh, [](uint8 I) { return UMDArt::Mat(static_cast<EUMDMat>(I)); },
			[bCollision](uint8 I) { return bCollision && I != M(EUMDMat::Glow) && I != M(EUMDMat::Cloth); });
	}
}

AUMDCastleBuilder::AUMDCastleBuilder()
{
	PrimaryActorTick.bCanEverTick = true;
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Root->SetMobility(EComponentMobility::Static);
	RootComponent = Root;
}

UProceduralMeshComponent* AUMDCastleBuilder::NewMesh(const FName& Name, bool bCollision)
{
	UProceduralMeshComponent* Mesh = NewObject<UProceduralMeshComponent>(this, Name);
	Mesh->SetupAttachment(Root);
	Mesh->bUseComplexAsSimpleCollision = true;
	Mesh->SetCollisionProfileName(bCollision ? TEXT("BlockAll") : TEXT("NoCollision"));
	Mesh->SetCanEverAffectNavigation(bCollision);
	Mesh->RegisterComponent();
	return Mesh;
}

void AUMDCastleBuilder::Build(const UUMDRoundConfig& Config, int32 Seed)
{
	// Load every project material and the meshes used by mid-round events now, not on first use (glitch log hitches).
	for (int32 i = 0; i < static_cast<int32>(EUMDMat::Count); ++i)
	{
		UMDArt::Mat(static_cast<EUMDMat>(i));
	}
	UMDKit::Mesh(TEXT("wooden_lantern_01/wooden_lantern_01_1k/wooden_lantern_01"));
	UMDKit::Mesh(TEXT("wooden_axe/wooden_axe_1k/wooden_axe_1k"));
	BuildGround(Config);
	BuildStructures(Config, Seed);
	BuildDressing(Config, Seed);
	BuildWear(Config, Seed);
	BuildStories(Config);
	BuildLife(Config, Seed);
	BuildOutside(Config, Seed);
	BuildNature(Config, Seed);
	BuildBlockers(Config);
	UE_LOG(LogUMD, Log, TEXT("[UMD] Castle built: %d structures, %d obstacles, %d flames"), Structures.Num(), Obstacles.Num(), Flickers.Num());
}

void AUMDCastleBuilder::BuildGround(const UUMDRoundConfig& C)
{
	const float H = C.CourtyardHalf;
	FUMDMeshSet Set;
	// Courtyard paving (flat, walkable) and a darker kerb of setts along every wall foot.
	UMDMesh::AddBox(Set.Get(M(EUMDMat::Flagstone)), At(FVector(0, 0, -10.0f)), FVector(H + 120.0f, H + 120.0f, 10.0f), 0.0f, 0.9f);
	for (int32 s = -1; s <= 1; s += 2)
	{
		UMDMesh::AddBox(Set.Get(M(EUMDMat::StoneDark)), At(FVector(0, s * (H - 22.0f), 2.0f)), FVector(H, 24.0f, 3.0f), 1.0f);
		UMDMesh::AddBox(Set.Get(M(EUMDMat::StoneDark)), At(FVector(s * (H - 22.0f), 0, 2.0f)), FVector(24.0f, H, 3.0f), 1.0f);
	}
	UProceduralMeshComponent* Courtyard = NewMesh(TEXT("Courtyard"), true);
	Courtyard->SetCastShadow(false); // a ground slab shadows nothing; keeps virtual shadow maps cheap
	Commit(Courtyard, Set, true);

	// The fields outside: churned mud to the horizon.
	FUMDMeshSet Outer;
	UMDMesh::AddBox(Outer.Get(M(EUMDMat::Mud)), At(FVector(0, 0, -30.0f)), FVector(60000.0f, 60000.0f, 20.0f), 0.0f, 0.15f);
	UProceduralMeshComponent* Fields = NewMesh(TEXT("Fields"), true);
	Fields->SetCastShadow(false); // 1.2 km of ground: casting shadows overflowed the VSM marking queue
	Commit(Fields, Outer, true);
}

void AUMDCastleBuilder::BuildStructures(const UUMDRoundConfig& C, int32 Seed)
{
	const float H = C.CourtyardHalf;
	const float WallCentre = H + C.WallThickness * 0.5f;
	const float TowerCentre = H + C.WallThickness * 0.5f;
	// Three kit modules per side (no stretching); their ends disappear inside the corner towers.
	const float WallLen = 3.0f * 1456.0f;
	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	P.Owner = this;
	auto Spawn = [&](const TCHAR* Id, EUMDStructureKind Kind, const FVector& Loc, float Yaw, const FVector& Size, bool bGate)
	{
		AUMDStructure* S = GetWorld()->SpawnActor<AUMDStructure>(AUMDStructure::StaticClass(), FTransform(FRotator(0, Yaw, 0), Loc), P);
		if (S)
		{
			S->Build(FName(Id), Kind, Size, bGate, Seed + Structures.Num() * 17);
			Structures.Add(S);
		}
	};
	const FVector WallSize(WallLen, C.WallThickness, C.WallHeight);
	Spawn(TEXT("WallS"), EUMDStructureKind::Wall, FVector(0, -WallCentre, 0), 0.0f, WallSize, true);
	Spawn(TEXT("WallN"), EUMDStructureKind::Wall, FVector(0, WallCentre, 0), 180.0f, WallSize, false);
	Spawn(TEXT("WallE"), EUMDStructureKind::Wall, FVector(WallCentre, 0, 0), 90.0f, WallSize, false);
	Spawn(TEXT("WallW"), EUMDStructureKind::Wall, FVector(-WallCentre, 0, 0), -90.0f, WallSize, false);
	const FVector TowerSize(C.TowerRadius, C.TowerRadius, C.TowerHeight);
	Spawn(TEXT("TowerNE"), EUMDStructureKind::Tower, FVector(TowerCentre, TowerCentre, 0), 0.0f, TowerSize, false);
	Spawn(TEXT("TowerNW"), EUMDStructureKind::Tower, FVector(-TowerCentre, TowerCentre, 0), 0.0f, TowerSize, false);
	Spawn(TEXT("TowerSE"), EUMDStructureKind::Tower, FVector(TowerCentre, -TowerCentre, 0), 0.0f, TowerSize, false);
	Spawn(TEXT("TowerSW"), EUMDStructureKind::Tower, FVector(-TowerCentre, -TowerCentre, 0), 0.0f, TowerSize, false);
	Spawn(TEXT("Keep"), EUMDStructureKind::Keep, FVector(C.KeepCentre.X, C.KeepCentre.Y, 0), 0.0f, FVector(C.KeepHalf.X, C.KeepHalf.X, C.KeepHeight), false);
}

void AUMDCastleBuilder::AddFlame(const FVector& Where, float Scale, float Candela, bool bShadows, bool bSmoke)
{
	UUMDBillboardEmitter* Fire = NewObject<UUMDBillboardEmitter>(this);
	Fire->SetupAttachment(Root);
	Fire->RegisterComponent();
	FUMDEmitterParams P;
	P.Rate = 9.0f * Scale; P.MaxParticles = FMath::RoundToInt(14 * Scale) + 4; P.Lifetime = 0.75f; P.LifetimeJitter = 0.2f;
	P.SizeStart = 32.0f * Scale; P.SizeEnd = 14.0f * Scale; P.Velocity = FVector(0, 0, 70.0f * Scale); P.VelocityJitter = FVector(10, 10, 20) * Scale;
	P.OpacityPeak = 0.95f; P.SpawnRadius = 8.0f * Scale; P.Emissive = FMath::Min(FlameEmissive, 3.5f); P.FadeIn = 0.1f; P.Tint = FLinearColor(1.0f, 0.62f, 0.3f);
	Fire->Setup(UMDArt::Mat(EUMDMat::Fire), P, FMath::RoundToInt(Where.X + Where.Y * 3.0f));
	Fire->SetWorldLocation(Where);
	Fire->SetEmitting(true);
	if (bSmoke)
	{
		UUMDBillboardEmitter* Smoke = NewObject<UUMDBillboardEmitter>(this);
		Smoke->SetupAttachment(Root);
		Smoke->RegisterComponent();
		FUMDEmitterParams S;
		// Smoke leans away from the castle so it never drifts over the camera.
		const FVector Away = FVector(Where.X, Where.Y, 0.0f).GetSafeNormal2D() * 120.0f;
		S.Rate = 1.6f; S.MaxParticles = 24; S.Lifetime = 12.0f; S.SizeStart = 260.0f * FMath::Min(Scale, 2.6f); S.SizeEnd = 1400.0f * FMath::Min(Scale, 2.6f); S.Velocity = Away + FVector(0, 0, 230.0f);
		S.VelocityJitter = FVector(50, 50, 40); S.Drag = 0.05f; S.OpacityPeak = 0.5f; S.SpawnRadius = 60.0f * Scale; S.Tint = FLinearColor(0.16f, 0.15f, 0.15f);
		Smoke->Setup(UMDArt::Mat(EUMDMat::Smoke), S, FMath::RoundToInt(Where.Y));
		Smoke->SetWorldLocation(Where + FVector(0, 0, 120.0f * Scale));
		Smoke->SetEmitting(true);

	}
	// Embers: sparks lifting off the courtyard fires (ambient motion, Life plan). Only where the camera sees them:
	// each emitter rebuilds its quads on the CPU every frame.
	if (FVector::Dist2D(Where, FVector::ZeroVector) < EmberMaxDistance)
	{
		UUMDBillboardEmitter* Embers = NewObject<UUMDBillboardEmitter>(this);
		Embers->SetupAttachment(Root);
		Embers->RegisterComponent();
		FUMDEmitterParams E;
		E.Rate = 3.0f + 2.0f * Scale; E.MaxParticles = 30; E.Lifetime = 3.2f; E.LifetimeJitter = 0.5f;
		E.SizeStart = 5.0f; E.SizeEnd = 2.0f; E.Velocity = FVector(Where.X, Where.Y, 0.0f).GetSafeNormal2D() * 40.0f + FVector(0, 0, 150.0f); E.VelocityJitter = FVector(45, 45, 50);
		E.Drag = 0.25f; E.OpacityPeak = 0.9f; E.SpawnRadius = 30.0f * Scale; E.FadeIn = 0.05f;
		E.Tint = FLinearColor(1.0f, 0.5f, 0.18f); E.Emissive = FMath::Min(FlameEmissive, 3.5f);
		Embers->Setup(UMDArt::Mat(EUMDMat::Spark), E, FMath::RoundToInt(Where.X * 7.0f));
		Embers->SetWorldLocation(Where + FVector(0, 0, 40.0f * Scale));
		Embers->SetEmitting(true);
	}
	if (Candela > 0.0f)
	{
		UPointLightComponent* L = NewObject<UPointLightComponent>(this);
		L->SetupAttachment(Root);
		L->SetIntensityUnits(ELightUnits::Candelas);
		L->SetIntensity(Candela);
		L->SetUseTemperature(true);
		L->SetTemperature(2100.0f);
		L->SetLightColor(FLinearColor(1.0f, 0.78f, 0.55f));
		L->SetAttenuationRadius(FMath::Clamp(Candela * 22.0f, 900.0f, 4000.0f));
		L->SetSourceRadius(12.0f);
		L->SetCastShadows(bShadows);
		L->SetWorldLocation(Where + FVector(0, 0, 30.0f));
		L->RegisterComponent();
		Flickers.Add(L);
		FlickerBase.Add(Candela);
		Gutter.Add(0.0f);
	}
}

void AUMDCastleBuilder::AddProp(int32 MeshIndex, int32 MatIndex0, int32 MatIndex1, const FVector& Where, float Yaw, float Scale, bool bCollide)
{
	UStaticMesh* SM = UMDArt::Mesh(static_cast<EUMDMesh>(MeshIndex));
	if (!SM)
	{
		return;
	}
	UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
	C->SetupAttachment(Root);
	C->SetStaticMesh(SM);
	// Poly Haven parts keep their pivot from the source scene: centre the footprint on Where.
	const FVector Pivot = SM->GetBounds().Origin * Scale;
	C->SetWorldLocationAndRotation(Where - FRotator(0, Yaw, 0).RotateVector(FVector(Pivot.X, Pivot.Y, 0.0f)), FRotator(0, Yaw, 0));
	C->SetWorldScale3D(FVector(Scale));
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->SetCanEverAffectNavigation(false);
	C->ComponentTags.Add(UMDKit::NoCollideTag()); // blocking is done by the proxy box below
	if (MatIndex0 >= 0) { C->SetMaterial(0, UMDArt::Mat(static_cast<EUMDMat>(MatIndex0))); }
	if (MatIndex1 >= 0 && C->GetNumMaterials() > 1) { C->SetMaterial(1, UMDArt::Mat(static_cast<EUMDMat>(MatIndex1))); }
	for (int32 i = 2; i < C->GetNumMaterials(); ++i)
	{
		C->SetMaterial(i, UMDArt::Mat(static_cast<EUMDMat>(MatIndex1 >= 0 ? MatIndex1 : MatIndex0)));
	}
	C->RegisterComponent();
	if (bCollide)
	{
		const FBoxSphereBounds B = C->Bounds;
		UBoxComponent* Box = NewObject<UBoxComponent>(this);
		Box->SetupAttachment(Root);
		Box->SetBoxExtent(B.BoxExtent);
		Box->SetWorldLocation(B.Origin);
		Box->SetCollisionProfileName(TEXT("BlockAll"));
		Box->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
		Box->SetHiddenInGame(true);
		Box->SetCanEverAffectNavigation(true);
		Box->RegisterComponent();
		Obstacles.Add(FVector4(B.Origin.X, B.Origin.Y, 0.0f, FMath::Max(B.BoxExtent.X, B.BoxExtent.Y)));
	}
}

void AUMDCastleBuilder::AddKitGroup(const TArray<FString>& Parts, const FVector& Where, float Yaw, float Scale, bool bCollide)
{
	// Keep the parts' layout from the source file: place the group by its combined footprint.
	TArray<UStaticMesh*> Meshes;
	FBox All(ForceInit);
	for (const FString& P : Parts)
	{
		if (UStaticMesh* SM = UMDKit::Mesh(*P))
		{
			Meshes.Add(SM);
			All += SM->GetBoundingBox();
		}
	}
	if (Meshes.Num() == 0)
	{
		return;
	}
	const FVector GroupFoot(All.GetCenter().X, All.GetCenter().Y, All.Min.Z);
	const FRotator R(0, Yaw, 0);
	for (UStaticMesh* SM : Meshes)
	{
		const FBoxSphereBounds B = SM->GetBounds();
		const FVector PartFoot(B.Origin.X, B.Origin.Y, B.Origin.Z - B.BoxExtent.Z);
		UMDKit::Place(this, Root, SM, Where + R.RotateVector((PartFoot - GroupFoot) * Scale), Yaw, FVector(Scale), bCollide, false);
	}
	if (bCollide)
	{
		const FVector Ext = All.GetExtent() * Scale;
		Obstacles.Add(FVector4(Where.X, Where.Y, 0.0f, FMath::Max(Ext.X, Ext.Y) + 10.0f));
	}
}

void AUMDCastleBuilder::Scatter(const FString& Part, const FVector& Where, float Yaw, float Scale)
{
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent>* Found = Instancers.Find(Part);
	UHierarchicalInstancedStaticMeshComponent* H = Found ? Found->Get() : nullptr;
	if (!H)
	{
		// Soft foliage is walk-through; rocks, trees and stumps are solid.
		const bool bSoft = Part.Contains(TEXT("grass")) || Part.Contains(TEXT("weed")) || Part.Contains(TEXT("nettle")) || Part.Contains(TEXT("fern")) || Part.Contains(TEXT("moss_01"));
		H = UMDKit::Instancer(this, Root, UMDKit::Mesh(*Part), 0.0f, !bSoft);
		Instancers.Add(Part, H);
	}
	UMDKit::AddInstance(H, Where, Yaw, Scale);
}

void AUMDCastleBuilder::AddLantern(const FVector& Base, const FVector& In)
{
	// Iron bracket out of the wall, a Poly Haven wooden lantern (CC0) hanging from it, a warm flickering light.
	FUMDMeshSet Bracket;
	const float Yaw = In.Rotation().Yaw;
	UMDMesh::AddBox(Bracket.Get(M(EUMDMat::Iron)), FTransform(FRotator(0, Yaw, 0), Base + In * 30.0f + FVector(0, 0, 70.0f)), FVector(32.0f, 3.0f, 3.0f), 1.0f);
	UMDMesh::AddBox(Bracket.Get(M(EUMDMat::Iron)), FTransform(FRotator(0, Yaw, 0), Base + In * 4.0f + FVector(0, 0, 50.0f)), FVector(4.0f, 9.0f, 26.0f), 1.0f);
	UProceduralMeshComponent* BM = NewMesh(NAME_None, false);
	Commit(BM, Bracket, false);
	const FVector Hang = Base + In * 56.0f + FVector(0, 0, -30.0f);
	AddKitGroup({ TEXT("wooden_lantern_01/wooden_lantern_01_1k/wooden_lantern_01"), TEXT("wooden_lantern_01/wooden_lantern_01_1k/wooden_lantern_01_door"),
		TEXT("wooden_lantern_01/wooden_lantern_01_1k/wooden_lantern_01_handle") }, Hang, Yaw, 1.7f, false);
	UPointLightComponent* L = NewObject<UPointLightComponent>(this);
	L->SetupAttachment(Root);
	L->SetIntensityUnits(ELightUnits::Candelas);
	L->SetIntensity(TorchCandela);
	L->SetUseTemperature(true);
	L->SetTemperature(2000.0f);
	L->SetAttenuationRadius(1500.0f);
	L->SetSourceRadius(8.0f);
	L->SetCastShadows(false);
	L->SetWorldLocation(Hang + FVector(0, 0, 32.0f) + In * 10.0f);
	L->RegisterComponent();
	Flickers.Add(L);
	FlickerBase.Add(TorchCandela);
	Gutter.Add(0.0f);
}

void AUMDCastleBuilder::BuildDressing(const UUMDRoundConfig& C, int32 Seed)
{
	FRandomStream R(Seed + 77);
	const float H = C.CourtyardHalf;
	FUMDMeshSet Set;
	// Water store west of the gate road (Poly Haven barrels and buckets; replaced the code-built well, review 2026-11-09).
	const FVector WellAt(-1150.0f, -950.0f, 0.0f);
	Obstacles.Add(FVector4(WellAt.X, WellAt.Y, 0.0f, 135.0f));
	// Woodpile and chopping block by the north wall (west).
	Woodpile(Set, FVector(-1550.0f, H - 110.0f, 0.0f), 0.0f);
	Obstacles.Add(FVector4(-1550.0f, H - 110.0f, 0.0f, 240.0f));
	// Braziers either side of the keep door.
	const float DoorY = C.KeepCentre.Y - C.KeepHalf.Y - 170.0f;
	for (int32 s = -1; s <= 1; s += 2)
	{
		// Stone fire rings (Poly Haven) instead of the code-built braziers.
		const FVector B(s * 330.0f, DoorY, 0.0f);
		AddKitGroup({ TEXT("stone_fire_pit/stone_fire_pit_1k/stone_fire_pit_1k") }, B, s * 40.0f, 0.75f, true);
		Obstacles.Add(FVector4(B.X, B.Y, 0.0f, 55.0f));
		AddFlame(B + FVector(0, 0, 22.0f), 1.1f, BrazierCandela, true, false);
	}
	UProceduralMeshComponent* Dress = NewMesh(TEXT("Dressing"), true);
	Commit(Dress, Set, true);

	const TArray<FString> Wine = { TEXT("wine_barrel_01/wine_barrel_01_1k/wine_barrel_01"), TEXT("wine_barrel_01/wine_barrel_01_1k/wine_barrel_01_Lid"),
		TEXT("wine_barrel_01/wine_barrel_01_1k/wine_barrel_01_base"), TEXT("wine_barrel_01/wine_barrel_01_1k/wine_barrel_01_bung") };
	const TArray<FString> Barrel = { TEXT("Barrel_01/Barrel_01_1k/Barrel_01_1k") };
	const TArray<FString> Crate = { TEXT("wooden_crate_02/wooden_crate_02_1k/wooden_crate_02_crate"), TEXT("wooden_crate_02/wooden_crate_02_1k/wooden_crate_02_lid") };
	const TArray<FString> Bucket = { TEXT("wooden_bucket_02/wooden_bucket_02_1k/wooden_bucket_02"), TEXT("wooden_bucket_02/wooden_bucket_02_1k/wooden_bucket_02_handle_01"),
		TEXT("wooden_bucket_02/wooden_bucket_02_1k/wooden_bucket_02_handle_02") };
	const TArray<FString> Basket = { TEXT("wicker_basket_01/wicker_basket_01_1k/wicker_basket_01_1k") };
	// Stores stacked either side of the gate.
	AddKitGroup(Wine, FVector(-1520.0f, -H + 95.0f, 0.0f), 20.0f, 1.0f, true);
	AddKitGroup(Wine, FVector(-1610.0f, -H + 100.0f, 0.0f), 75.0f, 1.0f, true);
	AddKitGroup(Barrel, FVector(-1560.0f, -H + 185.0f, 0.0f), 10.0f, 1.0f, true);
	AddKitGroup(Crate, FVector(-1860.0f, -H + 100.0f, 0.0f), 90.0f, 1.0f, true);
	AddKitGroup(Crate, FVector(-1855.0f, -H + 100.0f, 47.0f), 84.0f, 1.0f, true);
	AddKitGroup(Wine, FVector(1460.0f, -H + 95.0f, 0.0f), -30.0f, 1.0f, true);
	AddKitGroup(Barrel, FVector(1370.0f, -H + 110.0f, 0.0f), 40.0f, 1.0f, true);
	AddKitGroup(Crate, FVector(1830.0f, -H + 100.0f, 0.0f), 90.0f, 1.0f, true);
	AddKitGroup(Crate, FVector(1830.0f, -H + 100.0f, 47.0f), 97.0f, 1.0f, true);
	AddKitGroup(Crate, FVector(1730.0f, -H + 190.0f, 0.0f), 10.0f, 1.0f, true);
	AddKitGroup(Basket, FVector(1610.0f, -H + 150.0f, 0.0f), 30.0f, 1.3f, true);
	// Water barrels where the well stood.
	AddKitGroup(Wine, WellAt + FVector(-30.0f, 0.0f, 0.0f), 15.0f, 1.0f, true);
	AddKitGroup(Wine, WellAt + FVector(60.0f, 75.0f, 0.0f), 80.0f, 1.0f, true);
	AddKitGroup(Barrel, WellAt + FVector(70.0f, -60.0f, 0.0f), 30.0f, 1.0f, true);
	// Buckets at the water store.
	AddKitGroup(Bucket, WellAt + FVector(185.0f, 40.0f, 0.0f), 0.0f, 0.9f, true);
	AddKitGroup(Bucket, WellAt + FVector(150.0f, -110.0f, 0.0f), 60.0f, 0.9f, true);
	// Cook fire in a stone ring, west of the gate.
	const FVector Pit(-1600.0f, -1600.0f, 0.0f);
	AddKitGroup({ TEXT("stone_fire_pit/stone_fire_pit_1k/stone_fire_pit_1k") }, Pit, 0.0f, 1.2f, true);
	AddFlame(Pit + FVector(0, 0, 25.0f), 1.6f, BrazierCandela * 1.2f, true, true);
	// Guard post by the east wall: a round table, stools, a jug and a basket.
	const FVector Post(1650.0f, -1250.0f, 0.0f);
	AddKitGroup({ TEXT("round_wooden_table_01/round_wooden_table_01_1k/round_wooden_table_01"), TEXT("round_wooden_table_01/round_wooden_table_01_1k/round_wooden_table_01_bolts") }, Post, 12.0f, 0.85f, true);
	AddKitGroup({ TEXT("folding_wooden_stool/folding_wooden_stool_1k/folding_wooden_stool_1k") }, Post + FVector(-95.0f, 30.0f, 0.0f), 70.0f, 1.0f, true);
	AddKitGroup({ TEXT("folding_wooden_stool/folding_wooden_stool_1k/folding_wooden_stool_1k") }, Post + FVector(70.0f, -80.0f, 0.0f), 200.0f, 1.0f, true);
	AddKitGroup({ TEXT("jug_01/jug_01_1k/jug_01_1k") }, Post + FVector(10.0f, 5.0f, 86.0f), 40.0f, 1.0f, true);
	// Chopping block with the axe bitten into it.
	const FVector Block(-1150.0f, H - 160.0f, 0.0f);
	AddKitGroup({ TEXT("tree_stump_01/tree_stump_01_1k/tree_stump_01_1k") }, Block, 30.0f, 0.55f, true);
	if (UStaticMesh* Axe = UMDKit::Mesh(TEXT("wooden_axe/wooden_axe_1k/wooden_axe_1k")))
	{
		if (UStaticMeshComponent* A = UMDKit::Place(this, Root, Axe, Block + FVector(0, 0, 26.0f), 30.0f, FVector(1.2f), true, false))
		{
			A->AddLocalRotation(FRotator(0, 0, -28.0f));
		}
	}
	// Heater shields on the gatehouse.
	for (int32 s = -1; s <= 1; s += 2)
	{
		AddKitGroup({ TEXT("kite_shield/kite_shield_1k/kite_shield_body"), TEXT("kite_shield/kite_shield_1k/kite_shield_metal_trim"), TEXT("kite_shield/kite_shield_1k/kite_shield_clamps_and_bolts") },
			FVector(s * 560.0f, -H + 8.0f, 330.0f), 180.0f, 1.3f, false);
	}

	// Lanterns on the courtyard faces.
	for (float X : { -1250.0f, 1250.0f })
	{
		AddLantern(FVector(X, -H, 360.0f), FVector(0, 1, 0));
		AddLantern(FVector(X, H, 360.0f), FVector(0, -1, 0));
		AddLantern(FVector(H, X, 360.0f), FVector(-1, 0, 0));
		AddLantern(FVector(-H, X, 360.0f), FVector(1, 0, 0));
	}

	// Weeds and grass where the paving meets the stone (wall feet, tower and keep bases), and a few in the cracks.
	const TArray<FString> Weeds = { TEXT("grass_medium_01/grass_medium_01_1k/grass_medium_01_large_a_LOD0"), TEXT("grass_medium_01/grass_medium_01_1k/grass_medium_01_large_b_LOD0"),
		TEXT("grass_medium_01/grass_medium_01_1k/grass_medium_01_mid_a_LOD0"), TEXT("grass_medium_01/grass_medium_01_1k/grass_medium_01_tall_a_LOD0"),
		TEXT("grass_medium_02/grass_medium_02_1k/grass_medium_02_c"), TEXT("grass_medium_02/grass_medium_02_1k/grass_medium_02_d"),
		TEXT("nettle_plant/nettle_plant_1k/nettle_plant_tall_a_LOD0"), TEXT("nettle_plant/nettle_plant_1k/nettle_plant_medium_a_LOD0"),
		TEXT("weed_plant_02/weed_plant_02_1k/weed_plant_02_a_LOD0"), TEXT("weed_plant_02/weed_plant_02_1k/weed_plant_02_b_LOD0"),
		TEXT("fern_02/fern_02_1k/fern_02_b") };
	auto Tuft = [&](const FVector& P)
	{
		const FString& Part = Weeds[R.RandRange(0, Weeds.Num() - 1)];
		Scatter(Part, P, R.FRandRange(0, 360), R.FRandRange(1.0f, 1.9f) * (Part.Contains(TEXT("fern")) ? 0.55f : 1.0f));
	};
	for (int32 Side = 0; Side < 4; ++Side)
	{
		for (int32 i = 0; i < 70; ++i)
		{
			const float T = R.FRandRange(-H + 150.0f, H - 150.0f);
			const float In = H - R.FRandRange(8.0f, 70.0f);
			if (Side == 0 && FMath::Abs(T) < 420.0f) { continue; } // gate threshold stays clear
			const FVector P = Side == 0 ? FVector(T, -In, 0) : Side == 1 ? FVector(T, In, 0) : Side == 2 ? FVector(In, T, 0) : FVector(-In, T, 0);
			Tuft(P);
		}
	}
	for (int32 i = 0; i < 70; ++i)
	{
		const FVector Dir = FRotator(0, R.FRandRange(0, 360), 0).Vector();
		Tuft(FVector(C.KeepCentre.X, C.KeepCentre.Y, 0.0f) + Dir * (C.KeepHalf.X + R.FRandRange(10.0f, 70.0f)));
	}
	for (int32 i = 0; i < 40; ++i)
	{
		Tuft(FVector(R.FRandRange(-H, H), R.FRandRange(-H, H), 0.0f) * 0.92f);
	}
}

void AUMDCastleBuilder::BuildWear(const UUMDRoundConfig& C, int32 Seed)
{
	// C4 dressing for the open paving: a cart track worn from the gate to the keep door, mud trodden in around the
	// well, the guard post and the fire pit, moss in the seams by the walls, and fallen chips at the wall feet.
	FRandomStream R(Seed * 13 + 5);
	const float H = C.CourtyardHalf;
	// Feathered blobs: a solid core fading to a fully transparent wobbly rim through vertex alpha (MI_UMD_Wear dithers
	// it), because hard-edged opaque mud read as black shadow blotches at night (user, 2026-11-11).
	TArray<FVector> WV, WN; TArray<int32> WT; TArray<FVector2D> WUV; TArray<FColor> WC; TArray<FProcMeshTangent> WTan;
	auto Vert = [&](const FVector& P, uint8 Alpha)
	{
		const int32 I = WV.Add(P);
		WN.Add(FVector::UpVector);
		WUV.Add(FVector2D(P.X, -P.Y) * 0.006f);
		WC.Add(FColor(255, 255, 255, Alpha));
		WTan.Add(FProcMeshTangent(FVector(1, 0, 0), false));
		return I;
	};
	auto Blob = [&](const FVector& At, float Radius)
	{
		const int32 N = 18;
		const float Phase = R.FRandRange(0.0f, UE_TWO_PI);
		const int32 Centre = Vert(At, uint8(255.0f * WearCoreAlpha));
		const int32 Base = WV.Num();
		for (int32 i = 0; i < N; ++i)
		{
			const float A = UE_TWO_PI * i / N;
			const float Wobble = 1.0f + 0.16f * FMath::Sin(A * 3.0f + Phase) + R.FRandRange(-0.12f, 0.12f);
			const FVector Dir(FMath::Cos(A), FMath::Sin(A), 0.0f);
			Vert(At + Dir * Radius * Wobble * WearCoreFraction, uint8(255.0f * WearCoreAlpha));
			Vert(At + Dir * Radius * Wobble, 0);
		}
		for (int32 i = 0; i < N; ++i)
		{
			const int32 In0 = Base + i * 2, Out0 = In0 + 1, In1 = Base + ((i + 1) % N) * 2, Out1 = In1 + 1;
			// Clockwise seen from above so the faces point up (UE front-face winding).
			WT.Append({ Centre, In1, In0 });
			WT.Append({ In0, In1, Out1 });
			WT.Append({ In0, Out1, Out0 });
		}
	};
	const float Z = WearHeight;
	const float DoorY = C.KeepCentre.Y - C.KeepHalf.X - 120.0f;
	// Two broken wheel ruts rather than one solid strip (a solid strip read as a sticker).
	for (int32 Rut = -1; Rut <= 1; Rut += 2)
	{
		for (float Y = -H + 60.0f; Y < DoorY; Y += WearTrackStep)
		{
			if (R.FRand() < WearRutGapChance)
			{
				continue;
			}
			const float X = Rut * WearRutHalfGauge + 14.0f * FMath::Sin(Y * 0.004f) + R.FRandRange(-6.0f, 6.0f);
			Blob(FVector(X, Y, Z), R.FRandRange(WearTrackRadius * 0.7f, WearTrackRadius * 1.2f));
		}
	}
	const FVector Spots[] = { FVector(-1150.0f, -950.0f, 0.0f), FVector(1650.0f, -1250.0f, 0.0f), FVector(-1600.0f, -1600.0f, 0.0f),
		FVector(-1650.0f, -H + 160.0f, 0.0f), FVector(1600.0f, -H + 160.0f, 0.0f) };
	for (const FVector& S : Spots)
	{
		for (int32 k = 0; k < 3; ++k)
		{
			Blob(S + FVector(R.FRandRange(-170.0f, 170.0f), R.FRandRange(-170.0f, 170.0f), Z + k * 0.05f), R.FRandRange(WearPatchRadius * 0.5f, WearPatchRadius));
		}
	}
	UProceduralMeshComponent* WearMesh = NewMesh(TEXT("Wear"), false);
	WearMesh->SetCastShadow(false);
	WearMesh->ComponentTags.Add(UMDKit::NoCollideTag());
	WearMesh->CreateMeshSection(0, WV, WT, WN, WUV, WC, WTan, false);
	WearMesh->SetMaterial(0, UMDArt::Mat(EUMDMat::Wear));
	if (FParse::Param(FCommandLine::Get(), TEXT("UMDNoWear"))) { WearMesh->SetVisibility(false); } // QA A/B

	// Moss in the seams along the wall feet and round the keep; stone chips fallen from the battlements.
	const TArray<FString> Moss = { TEXT("moss_01/moss_01_1k/moss_01_a_LOD0"), TEXT("moss_01/moss_01_1k/moss_01_c_LOD0"),
		TEXT("moss_01/moss_01_1k/moss_01_e_LOD0"), TEXT("moss_01/moss_01_1k/moss_01_g_LOD0") };
	const TArray<FString> Chips = { TEXT("rock_moss_set_01/rock_moss_set_01_1k/rock_moss_set_01_rock01"), TEXT("rock_moss_set_01/rock_moss_set_01_1k/rock_moss_set_01_rock03") };
	for (int32 i = 0; i < WearMossCount; ++i)
	{
		const int32 Side = R.RandRange(0, 3);
		const float T = R.FRandRange(-H + 300.0f, H - 300.0f);
		const float In = H - R.FRandRange(60.0f, 220.0f);
		const FVector P = Side == 0 ? FVector(T, -In, 0) : Side == 1 ? FVector(T, In, 0) : Side == 2 ? FVector(In, T, 0) : FVector(-In, T, 0);
		if (FMath::Abs(P.X) < 500.0f && P.Y < 0.0f)
		{
			continue; // keep the gate mouth clean
		}
		Scatter(Moss[R.RandRange(0, Moss.Num() - 1)], P, R.FRandRange(0, 360), R.FRandRange(0.8f, 1.6f));
		if (R.FRand() < 0.35f)
		{
			Scatter(Chips[R.RandRange(0, Chips.Num() - 1)], P + FVector(R.FRandRange(-50, 50), R.FRandRange(-50, 50), -2.0f), R.FRandRange(0, 360), R.FRandRange(0.12f, 0.22f));
		}
	}
}

void AUMDCastleBuilder::BuildStories(const UUMDRoundConfig& C)
{
	// Micro-stories (2.5.5): small things a player can read without a word of text.
	FUMDMeshSet Set;
	// 1. The guard post's interrupted game: two dice and a heel of bread beside the jug.
	const FVector Table(1650.0f, -1250.0f, 86.0f);
	UMDMesh::AddBox(Set.Get(M(EUMDMat::BlocksPale)), FTransform(FRotator(0, 17, 0), Table + FVector(-22, 14, 1.0f)), FVector(1.0f), 0.25f, 4.0f);
	UMDMesh::AddBox(Set.Get(M(EUMDMat::BlocksPale)), FTransform(FRotator(0, 52, 0), Table + FVector(-17, 20, 1.0f)), FVector(1.0f), 0.25f, 4.0f);
	TArray<FVector2D> Loaf = { FVector2D(0, 0), FVector2D(7.5f, 0.3f), FVector2D(8.0f, 2.5f), FVector2D(6.5f, 5.2f), FVector2D(3.5f, 6.6f), FVector2D(0, 7.0f) };
	UMDMesh::AddLathe(Set.Get(M(EUMDMat::Clay)), FTransform(FRotator(0, 30, 0), Table + FVector(18, -16, 0.0f), FVector(1.5f, 1.0f, 0.8f)), Loaf, 16, 0.2f);
	// 2. Days held: a chalk tally on the cobbles in front of the keep door, three gates of five and two more.
	const FVector Tally(240.0f, C.KeepCentre.Y - C.KeepHalf.X - 230.0f, 0.6f);
	for (int32 Group = 0; Group < 4; ++Group)
	{
		const int32 Strokes = Group < 3 ? 4 : 2;
		const FVector G0 = Tally + FVector(Group * 46.0f, 0, 0);
		for (int32 s = 0; s < Strokes; ++s)
		{
			UMDMesh::AddBox(Set.Get(M(EUMDMat::BlocksPale)), FTransform(FRotator(0, 2.0f * s - 3.0f, 0), G0 + FVector(s * 7.0f, 0, 0)), FVector(0.9f, 12.0f, 0.25f), 0.0f, 4.0f);
		}
		if (Group < 3)
		{
			UMDMesh::AddBox(Set.Get(M(EUMDMat::BlocksPale)), FTransform(FRotator(0, -62.0f, 0), G0 + FVector(10.5f, 0, 0.1f)), FVector(0.9f, 15.0f, 0.25f), 0.0f, 4.0f);
		}
	}
	UProceduralMeshComponent* Stories = NewMesh(TEXT("Stories"), false);
	Stories->ComponentTags.Add(UMDKit::NoCollideTag()); // flat chalk and table-top crumbs
	Commit(Stories, Set, false);
}

void AUMDCastleBuilder::BuildLife(const UUMDRoundConfig& C, int32 Seed)
{
	// Sentries on the north, east and west wall-walks (the south one is the gatehouse).
	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	P.Owner = this;
	int32 n = 0;
	for (AActor* S : Structures)
	{
		const IUMDUndermineable* U = S ? Cast<IUMDUndermineable>(S) : nullptr;
		if (!U || U->UMD_GetKind() != EUMDStructureKind::Wall || U->UMD_GetStructureId() == FName(TEXT("WallS")))
		{
			continue;
		}
		const FVector In = S->GetActorRightVector().GetSafeNormal2D(); // wall local +Y faces the courtyard
		const FVector Along = S->GetActorForwardVector().GetSafeNormal2D();
		const FVector Mid = FVector(S->GetActorLocation().X, S->GetActorLocation().Y, WalkwayHeight) - In * WalkwayOutboard;
		if (AUMDSentry* Guard = GetWorld()->SpawnActor<AUMDSentry>(AUMDSentry::StaticClass(), FTransform(Mid), P))
		{
			Guard->Setup(Mid - Along * SentryPatrolHalf, Mid + Along * SentryPatrolHalf, -In, S, Seed + 31 * ++n);
		}
	}
	UE_LOG(LogUMD, Log, TEXT("[UMD] Life: %d sentries on the wall-walks"), n);
}

void AUMDCastleBuilder::ReactToImpact(const FVector& At)
{
	for (int32 i = 0; i < Flickers.Num(); ++i)
	{
		if (Flickers[i] && Gutter.IsValidIndex(i) && FVector::Dist2D(Flickers[i]->GetComponentLocation(), At) <= GutterRadius)
		{
			Gutter[i] = 1.0f;
		}
	}
}

void AUMDCastleBuilder::DropSapperRelic(const FVector& At)
{
	if (bRelicDropped)
	{
		return;
	}
	bRelicDropped = true;
	// Toward the courtyard centre, on the sinkhole's slope.
	const FVector In = (FVector::ZeroVector - FVector(At.X, At.Y, 0.0f)).GetSafeNormal2D();
	const FVector Spot = FVector(At.X, At.Y, 0.0f) + In * 70.0f + FVector(0, 0, -6.0f);
	if (UStaticMesh* Lantern = UMDKit::Mesh(TEXT("wooden_lantern_01/wooden_lantern_01_1k/wooden_lantern_01")))
	{
		if (UStaticMeshComponent* L = UMDKit::Place(this, Root, Lantern, Spot, In.Rotation().Yaw + 70.0f, FVector(1.7f), false, true))
		{
			L->AddLocalRotation(FRotator(0, 0, 78.0f)); // on its side
		}
	}
	if (UStaticMesh* Axe = UMDKit::Mesh(TEXT("wooden_axe/wooden_axe_1k/wooden_axe_1k")))
	{
		if (UStaticMeshComponent* A = UMDKit::Place(this, Root, Axe, Spot + FVector(In.Y, -In.X, 0) * 55.0f, In.Rotation().Yaw - 20.0f, FVector(1.2f), false, true))
		{
			A->AddLocalRotation(FRotator(0, 0, 84.0f)); // lying flat
		}
	}
	UE_LOG(LogUMD, Log, TEXT("[UMD] Life: the sappers' lantern and axe lie in the first sinkhole"));
}

void AUMDCastleBuilder::BuildNature(const UUMDRoundConfig& C, int32 Seed)
{
	FRandomStream R(Seed + 991);
	const float Outer = C.CourtyardHalf + C.WallThickness;
	// Grass and nettles thick along the outside of the curtain (seen over the walls), rocks on the bank.
	const TArray<FString> Grass = { TEXT("grass_medium_01/grass_medium_01_1k/grass_medium_01_large_a_LOD0"), TEXT("grass_medium_01/grass_medium_01_1k/grass_medium_01_large_c_LOD0"),
		TEXT("grass_medium_01/grass_medium_01_1k/grass_medium_01_tall_b_LOD0"), TEXT("grass_medium_02/grass_medium_02_1k/grass_medium_02_e"),
		TEXT("nettle_plant/nettle_plant_1k/nettle_plant_tall_b_LOD0") };
	for (int32 i = 0; i < 900; ++i)
	{
		const int32 Side = R.RandRange(0, 3);
		const float T = R.FRandRange(-Outer - 3000.0f, Outer + 3000.0f);
		const float D = Outer + 120.0f + FMath::Square(R.FRand()) * 4000.0f;
		const FVector P = Side == 0 ? FVector(T, -D, 0) : Side == 1 ? FVector(T, D, 0) : Side == 2 ? FVector(D, T, 0) : FVector(-D, T, 0);
		Scatter(Grass[R.RandRange(0, Grass.Num() - 1)], FVector(P.X, P.Y, -10.0f), R.FRandRange(0, 360), R.FRandRange(1.4f, 2.6f));
	}
	const TArray<FString> Rocks = { TEXT("rock_moss_set_01/rock_moss_set_01_1k/rock_moss_set_01_rock01"), TEXT("rock_moss_set_01/rock_moss_set_01_1k/rock_moss_set_01_rock03"),
		TEXT("rock_moss_set_01/rock_moss_set_01_1k/rock_moss_set_01_rock05"), TEXT("boulder_01/boulder_01_1k/boulder_01_1k") };
	for (int32 i = 0; i < 46; ++i)
	{
		const FVector Dir = FRotator(0, R.FRandRange(0, 360), 0).Vector();
		const FVector P = Dir * R.FRandRange(Outer * 1.45f, 14000.0f);
		Scatter(Rocks[R.RandRange(0, Rocks.Num() - 1)], FVector(P.X, P.Y, -25.0f), R.FRandRange(0, 360), R.FRandRange(0.8f, 2.4f));
	}
	// Tree lines on the far side (north and west, away from the siege camp), dead trunks in the fields.
	const TArray<FString> Trees = { TEXT("fir_sapling/fir_sapling_1k/fir_sapling_a"), TEXT("fir_sapling/fir_sapling_1k/fir_sapling_b"), TEXT("fir_sapling/fir_sapling_1k/fir_sapling_c") };
	for (int32 i = 0; i < 260; ++i)
	{
		const float A = R.FRandRange(70.0f, 250.0f);
		const FVector P = FRotator(0, A, 0).Vector() * R.FRandRange(7000.0f, 16000.0f);
		Scatter(Trees[R.RandRange(0, Trees.Num() - 1)], FVector(P.X, P.Y, -20.0f), R.FRandRange(0, 360), R.FRandRange(6.0f, 11.0f));
	}
	for (int32 i = 0; i < 12; ++i)
	{
		const FVector P = FRotator(0, R.FRandRange(0, 360), 0).Vector() * R.FRandRange(4200.0f, 9000.0f);
		Scatter(TEXT("dead_tree_trunk/dead_tree_trunk_1k/dead_tree_trunk_1k"), FVector(P.X, P.Y, -15.0f), R.FRandRange(0, 360), R.FRandRange(1.5f, 2.5f));
		const FVector Q = FRotator(0, R.FRandRange(0, 360), 0).Vector() * R.FRandRange(4200.0f, 9000.0f);
		Scatter(TEXT("tree_stump_01/tree_stump_01_1k/tree_stump_01_1k"), FVector(Q.X, Q.Y, -15.0f), R.FRandRange(0, 360), R.FRandRange(0.8f, 1.4f));
	}
}

void AUMDCastleBuilder::BuildOutside(const UUMDRoundConfig& C, int32 Seed)
{
	FRandomStream R(Seed + 5);
	FUMDMeshSet Set;
	// Rolling hills on the horizon.
	for (int32 i = 0; i < 9; ++i)
	{
		const float A = 360.0f * i / 9.0f + R.FRandRange(-12.0f, 12.0f);
		const float D = R.FRandRange(16000.0f, 30000.0f);
		const FVector P = FRotator(0, A, 0).Vector() * D;
		const float Rad = R.FRandRange(5000.0f, 9000.0f), Ht = R.FRandRange(900.0f, 2400.0f);
		TArray<FVector2D> Hill;
		for (int32 k = 0; k <= 6; ++k)
		{
			const float T = static_cast<float>(k) / 6.0f;
			Hill.Add(FVector2D(Rad * (1.0f - T) + 1.0f, Ht * (0.5f - 0.5f * FMath::Cos(UE_PI * T))));
		}
		UMDMesh::AddLathe(Set.Get(M(EUMDMat::Mud)), At(FVector(P.X, P.Y, -40.0f)), Hill, 32, 0.1f);
	}
	// The catapult's hill.
	const FVector Hill = C.CatapultOrigin * FVector(1.05f, 1.05f, 0.0f);
	{
		TArray<FVector2D> Prof;
		for (int32 k = 0; k <= 6; ++k)
		{
			const float T = static_cast<float>(k) / 6.0f;
			Prof.Add(FVector2D(3800.0f * (1.0f - T) + 1.0f, (C.CatapultOrigin.Z - 300.0f) * (0.5f - 0.5f * FMath::Cos(UE_PI * T))));
		}
		UMDMesh::AddLathe(Set.Get(M(EUMDMat::Mud)), At(FVector(Hill.X, Hill.Y, -40.0f)), Prof, 32, 0.1f);
	}
	// Siege camp: rows of tents south and east, a palisade arc, cook fires with smoke.
	for (int32 i = 0; i < 26; ++i)
	{
		const float A = R.FRandRange(-100.0f, -10.0f);
		const float D = R.FRandRange(5200.0f, 9500.0f);
		const FVector P = FRotator(0, A, 0).Vector() * D;
		if (FVector::Dist2D(P, Hill) < 4200.0f) { continue; }
		Tent(Set, FVector(P.X, P.Y, 0.0f), R.FRandRange(0, 180), R.FRand() < 0.4f);
	}
	for (int32 i = 0; i < 70; ++i)
	{
		const float A = -120.0f + i * 1.7f;
		const FVector P = FRotator(0, A, 0).Vector() * 4600.0f;
		UMDMesh::AddCylinder(Set.Get(M(EUMDMat::Wood)), At(FVector(P.X, P.Y, 140.0f)), 16.0f, 160.0f, 6, true, 4.0f);
	}
	UProceduralMeshComponent* Outside = NewMesh(TEXT("Outside"), false);
	Commit(Outside, Set, false);
	for (int32 i = 0; i < 5; ++i)
	{
		const float A = -95.0f + i * 19.0f + R.FRandRange(-5.0f, 5.0f);
		const FVector P = FRotator(0, A, 0).Vector() * R.FRandRange(5600.0f, 8600.0f);
		AddFlame(FVector(P.X, P.Y, 30.0f), 2.6f, CampfireCandela, false, i % 2 == 0);
	}
	// Burning siege works far off: tall smoke columns for depth.
	AddFlame(FVector(-9000.0f, -14000.0f, 40.0f), 5.0f, 0.0f, false, true);
	AddFlame(FVector(14000.0f, 4000.0f, 40.0f), 5.0f, 0.0f, false, true);

	// The catapult on its hill, facing the castle.
	const FVector Base(C.CatapultOrigin.X, C.CatapultOrigin.Y, C.CatapultOrigin.Z - 400.0f);
	const float Yaw = (FVector::ZeroVector - Base).Rotation().Yaw;
	// The code-built catapult scored 27/45, so it is no longer drawn (review 2026-11-09): stones arc in from beyond the
	// hill. The pivot stays so the launch timing logic is unchanged.
	USceneComponent* Frame = NewObject<USceneComponent>(this, TEXT("CatapultFrame"));
	Frame->SetupAttachment(GetRootComponent());
	Frame->RegisterComponent();
	Frame->SetWorldLocationAndRotation(Base, FRotator(0, Yaw, 0));
	CatapultArm = NewObject<USceneComponent>(this, TEXT("CatapultPivot"));
	CatapultArm->SetupAttachment(Frame);
	CatapultArm->SetRelativeLocation(FVector(0, 0, 380.0f));
	CatapultArm->RegisterComponent();
	CatapultArm->SetRelativeRotation(FRotator(-30.0f, 0, 0));
}

void AUMDCastleBuilder::BuildBlockers(const UUMDRoundConfig& C)
{
	// Runtime perimeter blockers on the inner faces (the map also has BlockingVolumes), plus a lid.
	const float H = C.CourtyardHalf;
	auto Box = [this](const FVector& Loc, const FVector& Ext)
	{
		UBoxComponent* B = NewObject<UBoxComponent>(this);
		B->SetupAttachment(Root);
		B->SetBoxExtent(Ext);
		B->SetWorldLocation(Loc);
		B->SetCollisionProfileName(TEXT("BlockAll"));
		B->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
		B->SetHiddenInGame(true);
		B->RegisterComponent();
	};
	Box(FVector(0, -H - 60.0f, 600.0f), FVector(H + 200.0f, 60.0f, 700.0f));
	Box(FVector(0, H + 60.0f, 600.0f), FVector(H + 200.0f, 60.0f, 700.0f));
	Box(FVector(H + 60.0f, 0, 600.0f), FVector(60.0f, H + 200.0f, 700.0f));
	Box(FVector(-H - 60.0f, 0, 600.0f), FVector(60.0f, H + 200.0f, 700.0f));
}

void AUMDCastleBuilder::SwingCatapult()
{
	SwingAge = 0.0f;
}

void AUMDCastleBuilder::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Clock += DeltaSeconds;
	for (int32 i = 0; i < Flickers.Num(); ++i)
	{
		if (UPointLightComponent* L = Flickers[i])
		{
			const float F = 0.86f + 0.08f * FMath::Sin(Clock * 13.0f + i * 1.7f) + 0.06f * FMath::Sin(Clock * 29.0f + i * 0.9f);
			float G = 0.0f;
			if (Gutter.IsValidIndex(i))
			{
				Gutter[i] = FMath::Max(0.0f, Gutter[i] - DeltaSeconds / FMath::Max(GutterSeconds, 0.05f));
				G = Gutter[i] * (0.7f + 0.3f * FMath::Sin(Clock * 41.0f + i));
			}
			L->SetIntensity(FlickerBase[i] * F * (1.0f - GutterDepth * G));
		}
	}
	if (CatapultArm && SwingAge >= 0.0f)
	{
		SwingAge += DeltaSeconds;
		// Fast throw forward, slow winch back.
		const float Pitch = SwingAge < 0.35f ? FMath::Lerp(-30.0f, 55.0f, SwingAge / 0.35f) : FMath::Lerp(55.0f, -30.0f, FMath::Clamp((SwingAge - 1.5f) / 4.0f, 0.0f, 1.0f));
		CatapultArm->SetRelativeRotation(FRotator(Pitch, 0, 0));
		if (SwingAge > 5.6f) { SwingAge = -1.0f; }
	}
}

void AUMDCastleBuilder::ExportModels(const FString& Directory, const UUMDRoundConfig& Config)
{
	IFileManager::Get().MakeDirectory(*Directory, true);
	auto Flatten = [](const FUMDMeshSet& Set)
	{
		FUMDMeshData All;
		for (const FUMDMeshData& D : Set.Buckets) { All.Append(D); }
		return All;
	};
	FUMDMeshSet WellSet, BrazierSet, TentSet, WoodSet, FrameSet, ArmSet;
	Well(WellSet, FVector::ZeroVector);
	Brazier(BrazierSet, FVector::ZeroVector);
	Tent(TentSet, FVector::ZeroVector, 0.0f, false);
	Woodpile(WoodSet, FVector::ZeroVector, 0.0f);
	Catapult(FrameSet, ArmSet);
	const FUMDMeshData WellD = Flatten(WellSet), BrazierD = Flatten(BrazierSet), TentD = Flatten(TentSet), WoodD = Flatten(WoodSet), FrameD = Flatten(FrameSet), ArmD = Flatten(ArmSet);
	const TArray<TPair<FString, const FUMDMeshData*>> Items = {
		{ TEXT("UMD_Well"), &WellD }, { TEXT("UMD_Brazier"), &BrazierD }, { TEXT("UMD_Tent"), &TentD }, { TEXT("UMD_Woodpile"), &WoodD },
		{ TEXT("UMD_Catapult_Frame"), &FrameD }, { TEXT("UMD_Catapult_Arm"), &ArmD } };
	for (const TPair<FString, const FUMDMeshData*>& It : Items)
	{
		const FString File = Directory / (It.Key + TEXT(".gltf"));
		UE_LOG(LogUMD, Log, TEXT("[UMD] Model export %s %s"), *File, UMDMesh::ExportGLTF(File, { It }) ? TEXT("ok") : TEXT("FAILED"));
	}
}
