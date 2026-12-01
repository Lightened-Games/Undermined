// Undermined - helpers to reach the match and event hub from any object (interface casts only).

#pragma once

#include "CoreMinimal.h"
#include "Core/UMDInterfaces.h"
#include "Core/UMDEventHub.h"
#include "Core/UMDRoundConfig.h"
#include "GameFramework/GameModeBase.h"
#include "Kismet/GameplayStatics.h"

namespace UMD
{
	inline IUMDMatchInfo* Match(const UObject* Ctx)
	{
		AGameModeBase* GM = Ctx ? UGameplayStatics::GetGameMode(Ctx) : nullptr;
		return GM ? Cast<IUMDMatchInfo>(GM) : nullptr;
	}

	inline UUMDEventHub* Hub(const UObject* Ctx)
	{
		IUMDMatchInfo* M = Match(Ctx);
		return M ? M->UMD_GetHub() : nullptr;
	}

	inline const UUMDRoundConfig* Config(const UObject* Ctx)
	{
		IUMDMatchInfo* M = Match(Ctx);
		return M ? M->UMD_GetConfig() : GetDefault<UUMDRoundConfig>();
	}

	inline bool IsPlaying(const UObject* Ctx)
	{
		IUMDMatchInfo* M = Match(Ctx);
		return M && M->UMD_GetState() == EUMDState::Active;
	}

	inline float Now(const UObject* Ctx)
	{
		const UWorld* W = Ctx ? Ctx->GetWorld() : nullptr;
		return W ? W->GetTimeSeconds() : 0.0f;
	}

	inline FVector Flat(const FVector& V) { return FVector(V.X, V.Y, 0.0f); }
}
