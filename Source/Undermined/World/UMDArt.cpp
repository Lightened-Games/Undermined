// Undermined - project material lookup.

#include "World/UMDArt.h"
#include "Undermined.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "UObject/StrongObjectPtr.h"

const TCHAR* UMDArt::MatPath(EUMDMat Which)
{
	switch (Which)
	{
	case EUMDMat::Stone:        return TEXT("/Game/Undermined/Materials/MI_UMD_Stone.MI_UMD_Stone");
	case EUMDMat::StoneDark:    return TEXT("/Game/Undermined/Materials/MI_UMD_StoneDark.MI_UMD_StoneDark");
	case EUMDMat::Blocks:       return TEXT("/Game/Undermined/Materials/MI_UMD_Blocks.MI_UMD_Blocks");
	case EUMDMat::BlocksPale:   return TEXT("/Game/Undermined/Materials/MI_UMD_BlocksPale.MI_UMD_BlocksPale");
	case EUMDMat::Flagstone:    return TEXT("/Game/Undermined/Materials/MI_UMD_Flagstone.MI_UMD_Flagstone");
	case EUMDMat::Mud:          return TEXT("/Game/Undermined/Materials/MI_UMD_Mud.MI_UMD_Mud");
	case EUMDMat::Wear:         return TEXT("/Game/Undermined/Materials/MI_UMD_Wear.MI_UMD_Wear");
	case EUMDMat::Dirt:         return TEXT("/Game/Undermined/Materials/MI_UMD_Dirt.MI_UMD_Dirt");
	case EUMDMat::Wood:         return TEXT("/Game/Undermined/Materials/MI_UMD_Wood.MI_UMD_Wood");
	case EUMDMat::Planks:       return TEXT("/Game/Undermined/Materials/MI_UMD_Planks.MI_UMD_Planks");
	case EUMDMat::Iron:         return TEXT("/Game/Undermined/Materials/MI_UMD_Iron.MI_UMD_Iron");
	case EUMDMat::Clay:         return TEXT("/Game/Undermined/Materials/MI_UMD_Clay.MI_UMD_Clay");
	case EUMDMat::Cloth:        return TEXT("/Game/Undermined/Materials/MI_UMD_Cloth.MI_UMD_Cloth");
	case EUMDMat::ClothDark:    return TEXT("/Game/Undermined/Materials/MI_UMD_ClothDark.MI_UMD_ClothDark");
	case EUMDMat::Roof:         return TEXT("/Game/Undermined/Materials/MI_UMD_Roof.MI_UMD_Roof");
	case EUMDMat::Water:        return TEXT("/Game/Undermined/Materials/M_UMD_Water.M_UMD_Water");
	case EUMDMat::Ring:         return TEXT("/Game/Undermined/Materials/MI_UMD_Ring.MI_UMD_Ring");
	case EUMDMat::Danger:       return TEXT("/Game/Undermined/Materials/MI_UMD_Danger.MI_UMD_Danger");
	case EUMDMat::Smoke:        return TEXT("/Game/Undermined/Materials/MI_UMD_Smoke.MI_UMD_Smoke");
	case EUMDMat::Dust:         return TEXT("/Game/Undermined/Materials/MI_UMD_Dust.MI_UMD_Dust");
	case EUMDMat::DirtBurst:    return TEXT("/Game/Undermined/Materials/MI_UMD_DirtBurst.MI_UMD_DirtBurst");
	case EUMDMat::Fire:         return TEXT("/Game/Undermined/Materials/MI_UMD_Fire.MI_UMD_Fire");
	case EUMDMat::Spark:        return TEXT("/Game/Undermined/Materials/MI_UMD_Spark.MI_UMD_Spark");
	case EUMDMat::Glow:         return TEXT("/Game/Undermined/Materials/MI_UMD_Glow.MI_UMD_Glow");
	case EUMDMat::Hole:         return TEXT("/Game/Undermined/Materials/MI_UMD_Hole.MI_UMD_Hole");
	case EUMDMat::Pit:          return TEXT("/Game/Undermined/Materials/MI_UMD_Pit.MI_UMD_Pit");
	case EUMDMat::Barrel:       return TEXT("/Game/Undermined/Materials/MI_UMD_Barrel.MI_UMD_Barrel");
	case EUMDMat::BarrelPieces: return TEXT("/Game/Undermined/Materials/MI_UMD_BarrelPieces.MI_UMD_BarrelPieces");
	case EUMDMat::Crate:        return TEXT("/Game/Undermined/Materials/MI_UMD_Crate.MI_UMD_Crate");
	case EUMDMat::Bucket:       return TEXT("/Game/Undermined/Materials/MI_UMD_Bucket.MI_UMD_Bucket");
	default:                    return TEXT("");
	}
}

UMaterialInterface* UMDArt::Mat(EUMDMat Which)
{
	static TStrongObjectPtr<UMaterialInterface> Cache[static_cast<int32>(EUMDMat::Count)];
	const int32 Index = static_cast<int32>(Which);
	if (Index < 0 || Index >= static_cast<int32>(EUMDMat::Count))
	{
		return nullptr;
	}
	if (!Cache[Index].IsValid())
	{
		UMaterialInterface* Loaded = LoadObject<UMaterialInterface>(nullptr, MatPath(Which));
		if (!Loaded)
		{
			UE_LOG(LogUMD, Error, TEXT("[UMD] Missing project material %s - run Tools/build_content.ps1"), MatPath(Which));
			return nullptr;
		}
		Cache[Index].Reset(Loaded);
	}
	return Cache[Index].Get();
}

UStaticMesh* UMDArt::Mesh(EUMDMesh Which)
{
	static TStrongObjectPtr<UStaticMesh> Cache[static_cast<int32>(EUMDMesh::Count)];
	const int32 Index = static_cast<int32>(Which);
	if (Index < 0 || Index >= static_cast<int32>(EUMDMesh::Count))
	{
		return nullptr;
	}
	if (!Cache[Index].IsValid())
	{
		const TCHAR* Path = TEXT("");
		switch (Which)
		{
		case EUMDMesh::Barrels: Path = TEXT("/Game/Undermined/Meshes/SM_UMD_Barrels.SM_UMD_Barrels"); break;
		case EUMDMesh::Barrel2: Path = TEXT("/Game/Undermined/Meshes/SM_UMD_Barrel2.SM_UMD_Barrel2"); break;
		case EUMDMesh::Crate:   Path = TEXT("/Game/Undermined/Meshes/SM_UMD_Crate.SM_UMD_Crate"); break;
		case EUMDMesh::Bucket:  Path = TEXT("/Game/Undermined/Meshes/SM_UMD_Bucket.SM_UMD_Bucket"); break;
		default: break;
		}
		UStaticMesh* Loaded = LoadObject<UStaticMesh>(nullptr, Path);
		if (!Loaded)
		{
			UE_LOG(LogUMD, Warning, TEXT("[UMD] Missing prop mesh %s"), Path);
			return nullptr;
		}
		Cache[Index].Reset(Loaded);
	}
	return Cache[Index].Get();
}

UStaticMesh* UMDArt::PlaneMesh()
{
	static TStrongObjectPtr<UStaticMesh> Plane;
	if (!Plane.IsValid())
	{
		Plane.Reset(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane")));
	}
	return Plane.Get();
}
