// Undermined - camera shake presets (Perlin noise, EngineCameras).

#pragma once

#include "CoreMinimal.h"
#include "Camera/CameraShakeBase.h"
#include "UMDCameraShakes.generated.h"

/** Distant boom arriving / arrival at a post. */
UCLASS()
class UNDERMINED_API UUMDShakeMicro : public UCameraShakeBase
{
	GENERATED_BODY()
public:
	UUMDShakeMicro(const FObjectInitializer& ObjectInitializer);
};

/** Shell impact nearby. */
UCLASS()
class UNDERMINED_API UUMDShakeImpact : public UCameraShakeBase
{
	GENERATED_BODY()
public:
	UUMDShakeImpact(const FObjectInitializer& ObjectInitializer);
};

/** Counter-battery round landing on (or next to) the post. */
UCLASS()
class UNDERMINED_API UUMDShakeHeavy : public UCameraShakeBase
{
	GENERATED_BODY()
public:
	UUMDShakeHeavy(const FObjectInitializer& ObjectInitializer);
};
