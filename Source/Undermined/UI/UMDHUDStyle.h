// Undermined - HUD style data asset (design guide 8.7.4): palette, type, sizes, margins and timings live here.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "UMDHUDStyle.generated.h"

class UFontFace;

UCLASS(BlueprintType)
class UNDERMINED_API UUMDHUDStyle : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UUMDHUDStyle();

	// Palette: off-white text, one accent (your information: gold), one danger (their threat: ember red).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Palette") FLinearColor Text;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Palette") FLinearColor TextDim;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Palette") FLinearColor Accent;
	/** Bottom offset of the BOWLS readout (clears the FactoryKit autoplay hint below it). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Layout") float BowlsBottomOffset = 84.0f;
	/** Themed glyphs (generated, Tools/generate_textures.py): battlements for walls, water bowls, the dawn sun. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Theme") TSoftObjectPtr<class UTexture2D> BattlementIcon;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Theme") TSoftObjectPtr<class UTexture2D> BowlIcon;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Theme") TSoftObjectPtr<class UTexture2D> SunIcon;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Theme") FVector2D BattlementSize = FVector2D(28.0f, 21.0f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Theme") FVector2D BowlIconSize = FVector2D(24.0f, 15.0f);
	/** Dawn clock: a horizon line the sun climbs along as relief nears. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Theme") float HorizonWidth = 136.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Theme") float SunSize = 20.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Theme") float SunRise = 12.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Theme") FLinearColor SunColour = FLinearColor(1.0f, 0.62f, 0.28f, 1.0f);
	/** End-screen dim (black, 0-1) behind the result text. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Layout") float VictoryDim = 0.28f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Layout") float DefeatDim = 0.55f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Palette") FLinearColor Danger;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Palette") FLinearColor Track;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Palette") FLinearColor Scrim;

	// Type: Cinzel (labels, titles) + Cormorant Garamond Medium (numerals, body). Both SIL OFL.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Type") TSoftObjectPtr<UFontFace> LabelFace;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Type") TSoftObjectPtr<UFontFace> BodyFace;
	/** Drop shadow under every HUD line so it holds over lit stone. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Type") FVector2D TextShadowOffset = FVector2D(1.0f, 2.0f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Type") float TextShadowOpacity = 0.9f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Type") int32 LabelSize = 17;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Type") int32 BodySize = 21;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Type") int32 HeadlineSize = 50;
	/** Below this size, "Label" text uses the body face (the gothic display face needs size to read). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Type") int32 DisplayMinSize = 28;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Type") int32 LabelTracking = 300;

	// Layout.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Layout") float Margin = 44.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Layout") float TopScrim = 240.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Layout") float BottomScrim = 240.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Layout") float SegmentWidth = 46.0f;

	// Motion (seconds).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Motion") float FadeSeconds = 0.2f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Motion") float ObjectiveBannerSeconds = 3.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Motion") float EventBannerSeconds = 1.6f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Motion") float PromptSeconds = 3.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Motion") float LegendDimAfter = 10.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Motion") float KeyHighlightSeconds = 0.3f;
};
