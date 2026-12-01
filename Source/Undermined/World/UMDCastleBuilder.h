// Undermined - builds the castle at runtime from the round data: flagstone courtyard, curtain walls, corner towers,
// the keep, dressing (well, barrels, crates, woodpile, braziers, wall torches), the siege camp outside with fires and
// smoke, the catapult on its hill, and invisible perimeter blockers. Re-runnable; layout lives in UUMDRoundConfig.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "UMDCastleBuilder.generated.h"

class UProceduralMeshComponent;
class UUMDRoundConfig;
class UPointLightComponent;
class UUMDBillboardEmitter;

UCLASS()
class UNDERMINED_API AUMDCastleBuilder : public AActor
{
	GENERATED_BODY()

public:
	AUMDCastleBuilder();

	void Build(const UUMDRoundConfig& Config, int32 Seed);
	virtual void Tick(float DeltaSeconds) override;

	/** The catapult arm swings when a stone is thrown. */
	void SwingCatapult();

	const TArray<TObjectPtr<AActor>>& GetStructures() const { return Structures; }
	/** Dressing footprints (x, y, radius) so bowls, holes and the bot keep clear of them. */
	const TArray<FVector4>& GetObstacles() const { return Obstacles; }

	/** Writes the generated models (bowl, shovel, wall, tower, keep) as glTF into Directory (asset-library). */
	static void ExportModels(const FString& Directory, const UUMDRoundConfig& Config);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float TorchCandela = 40.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float BrazierCandela = 55.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float CampfireCandela = 170.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float FlameEmissive = 1.7f;
	/** Courtyard wear (C4 dressing): cart track blobs, trodden mud patches, moss clumps along the wall feet. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float WearHeight = 0.8f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float WearTrackStep = 58.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float WearTrackRadius = 38.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float WearPatchRadius = 105.0f;
	/** Wear blobs feather out: fraction of the radius that stays at core alpha before fading to 0 at the rim. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float WearCoreFraction = 0.45f;
	/** Core opacity of the wear blobs (lighter than full so they read as damp ground, not shadow). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float WearCoreAlpha = 0.85f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") int32 WearMossCount = 70;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float WearRutHalfGauge = 75.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float WearRutGapChance = 0.22f;
	/** Life (2.5.5): sentries on the wall-walk (measured from the kit wall mesh: walkway 775 cm, 17 cm outboard). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float WalkwayHeight = 775.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float WalkwayOutboard = 17.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float SentryPatrolHalf = 1250.0f;
	/** Practicals within this radius gutter when a stone lands. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float GutterRadius = 2200.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float GutterSeconds = 0.6f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float GutterDepth = 0.65f;
	/** Flames farther than this from the courtyard centre get no embers (CPU cost; unseen). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float EmberMaxDistance = 3000.0f;

	/** A stone landed: nearby flames gutter. */
	void ReactToImpact(const FVector& At);
	/** First cave-in: the sappers' lantern and axe tumble into the sinkhole (a micro-story). */
	void DropSapperRelic(const FVector& At);

private:
	void BuildGround(const UUMDRoundConfig& C);
	void BuildStructures(const UUMDRoundConfig& C, int32 Seed);
	void BuildDressing(const UUMDRoundConfig& C, int32 Seed);
	void BuildOutside(const UUMDRoundConfig& C, int32 Seed);
	void BuildBlockers(const UUMDRoundConfig& C);
	void BuildNature(const UUMDRoundConfig& C, int32 Seed);
	void BuildWear(const UUMDRoundConfig& C, int32 Seed);
	void BuildLife(const UUMDRoundConfig& C, int32 Seed);
	void BuildStories(const UUMDRoundConfig& C);
	void AddKitGroup(const TArray<FString>& Parts, const FVector& Where, float Yaw, float Scale, bool bCollide);
	void Scatter(const FString& Part, const FVector& Where, float Yaw, float Scale);
	void AddLantern(const FVector& Base, const FVector& In);
	void AddFlame(const FVector& At, float Scale, float Candela, bool bShadows, bool bSmoke);
	void AddProp(int32 MeshIndex, int32 MatIndex0, int32 MatIndex1, const FVector& At, float Yaw, float Scale, bool bCollide);
	UProceduralMeshComponent* NewMesh(const FName& Name, bool bCollision);

	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> Root;
	UPROPERTY(Transient) TArray<TObjectPtr<AActor>> Structures;
	UPROPERTY(Transient) TArray<TObjectPtr<UPointLightComponent>> Flickers;
	UPROPERTY(Transient) TObjectPtr<USceneComponent> CatapultArm;
	UPROPERTY(Transient) TMap<FString, TObjectPtr<class UHierarchicalInstancedStaticMeshComponent>> Instancers;
	TArray<FVector4> Obstacles;
	TArray<float> FlickerBase;
	TArray<float> Gutter;
	bool bRelicDropped = false;
	float Clock = 0.0f;
	float SwingAge = -1.0f;
};
