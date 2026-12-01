// Undermined - a wall, tower or the keep. Code-built from bevelled stone blocks (P35 surfaces). When a tunnel reaches
// it: dust trickles (warning), then it shudders, sinks and tilts into the burnt-out tunnel and leaves a rubble mound.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/UMDInterfaces.h"
#include "UMDStructure.generated.h"

class UProceduralMeshComponent;
class UUMDBillboardEmitter;

UCLASS()
class UNDERMINED_API AUMDStructure : public AActor, public IUMDUndermineable
{
	GENERATED_BODY()

public:
	AUMDStructure();

	/** Wall: Size = (length, thickness, height), local +Y faces the courtyard. Tower: Size.X = radius, Size.Z = height.
	 *  Keep: Size = (half X, half Y, height). bGate puts the gate in a wall. */
	void Build(FName InId, EUMDStructureKind InKind, const FVector& InSize, bool bGate, int32 Seed);

	virtual void Tick(float DeltaSeconds) override;

	// IUMDUndermineable
	virtual FName UMD_GetStructureId() const override { return Id; }
	virtual EUMDStructureKind UMD_GetKind() const override { return Kind; }
	virtual bool UMD_IsStanding() const override { return !bCollapsing; }
	virtual FVector UMD_GetTagPoint() const override;
	virtual void UMD_GetFootprint(FVector& OutCentre, FVector& OutHalf) const override;
	virtual void UMD_OnUndermineWarning() override;
	virtual void UMD_Collapse() override;
	virtual bool UMD_IsWarned() const override { return bWarned; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float CollapseShudderSeconds = 0.55f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float CollapseSinkSeconds = 1.8f;
	/** Fraction of the height that sinks into the ground. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float SinkFraction = 0.52f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float CollapseTiltDeg = 7.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float WarningSwayDeg = 0.35f;
	/** Turns the kit wall modules round if their battlements face the courtyard. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") bool bFlipWalls = false;

private:
	void BuildWall(struct FUMDMeshSet& Set, bool bGate);
	void BuildTower(struct FUMDMeshSet& Set);
	void BuildKeep(struct FUMDMeshSet& Set);
	void BuildRubble(int32 Seed);
	FVector InwardDir() const;
	class UStaticMeshComponent* AddPiece(class UStaticMesh* Mesh, const FVector& Local, float LocalYaw, const FVector& Scale, bool bCollide);

	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> Root;
	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> Pivot;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UProceduralMeshComponent> Body;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UProceduralMeshComponent> Rubble;
	UPROPERTY(Transient) TObjectPtr<UUMDBillboardEmitter> Trickle;
	UPROPERTY(Transient) TArray<TObjectPtr<class UStaticMeshComponent>> Pieces;
	UPROPERTY(Transient) TObjectPtr<class UShapeComponent> Solid;

	FName Id;
	EUMDStructureKind Kind = EUMDStructureKind::Wall;
	FVector Size = FVector(1000, 300, 900);
	float Height = 900.0f;
	bool bWarned = false;
	bool bCollapsing = false;
	float CollapseAge = 0.0f;
	float WarnAge = 0.0f;
	bool bSecondPuff = false;
	int32 SeedValue = 0;
};
