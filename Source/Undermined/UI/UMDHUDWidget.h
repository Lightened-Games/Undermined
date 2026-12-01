// Undermined - HUD (P21, design guide 8.7.0 recipe): boxless, soft edge scrims, light numerals, tiny tracked caps,
// hairline wall segments, five bowl pips, a quiet vertical legend whose rows light on input, one banner at a time,
// contextual prompts and small world tags (UNDERMINED, CAVED IN, lift prompt, dig progress). Listens to the hub only.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Core/UMDTypes.h"
#include "UMDHUDWidget.generated.h"

class UCanvasPanel;
class UCanvasPanelSlot;
class UImage;
class UTextBlock;
class UVerticalBox;
class UHorizontalBox;
class UFontFace;
class UUMDHUDStyle;
struct FCompositeFont;

UENUM()
enum class EUMDHudFont : uint8 { Label, Body };

UCLASS()
class UNDERMINED_API UUMDHUDWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") TSoftObjectPtr<UUMDHUDStyle> StyleAsset = TSoftObjectPtr<UUMDHUDStyle>(FSoftObjectPath(TEXT("/Game/Undermined/UI/DA_UMD_HUDStyle.DA_UMD_HUDStyle")));

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UFUNCTION() void HandleState(EUMDState NewState, EUMDState OldState);
	UFUNCTION() void HandleInput(FName KeyId, bool bSimulated);
	UFUNCTION() void HandlePrompt(FName PromptId);
	UFUNCTION() void HandleVignette(float Strength);
	UFUNCTION() void HandleBowlPlaced(FVector Location, int32 InHand);
	UFUNCTION() void HandleBowlLifted(FVector Location, int32 InHand);
	UFUNCTION() void HandleDisturbed(FVector Location, int32 Unused);
	UFUNCTION() void HandleRing(FVector BowlLocation, float Radius);
	UFUNCTION() void HandleIncoming(FVector Target, float Seconds);
	UFUNCTION() void HandleImpact(FVector Location, bool bHitPlayer);
	UFUNCTION() void HandleDigFinished(FVector Location, bool bHit);
	UFUNCTION() void HandleCollapsed(int32 TunnelId, FVector Location, int32 CaveIns);
	UFUNCTION() void HandleWarning(FName StructureId, FVector Location, bool bKeep);
	UFUNCTION() void HandleLost(FName StructureId, FVector Location, bool bKeep);

private:
	struct FLegendRow { FName Id; TObjectPtr<UTextBlock> Key; TObjectPtr<UTextBlock> Label; float Lit = 0.0f; };
	struct FTag { TObjectPtr<UVerticalBox> Box; TObjectPtr<UTextBlock> Text; TObjectPtr<UImage> Rule; };
	struct FPopup { FVector Location; float Age = 0.0f; FTag Tag; bool bUsed = false; };

	void BuildTree();
	void BuildScrims();
	void BuildTopLeft();
	void BuildTopRight();
	void BuildBottomRight();
	void BuildLegend();
	void BuildGlyphWarmup();
	UPROPERTY(Transient) TObjectPtr<UVerticalBox> WarmBox;
	float WarmAge = 0.0f;
	/** Seconds the glyph warm-up text stays painted (nearly invisible) once the HUD shows. */
	UPROPERTY(EditAnywhere, Category = "Tuning") float GlyphWarmupSeconds = 4.0f;
	UImage* Icon(class UTexture2D* Texture, const FVector2D& Size, const FLinearColor& Colour);
	UFUNCTION() void HandleFrontEnd(bool bFrontEnd);
	/** The HUD's own key legend (off: the FactoryKit legend is used). */
	UPROPERTY(EditAnywhere, Category = "Tuning") bool bShowOwnLegend = false;
	void BuildCentre();
	void BuildBanner();
	void BuildEndScreen();
	FTag MakeTag(const FLinearColor& RuleColour, EUMDHudFont Font);

	UTextBlock* Txt(const FText& Text, int32 Size, const FLinearColor& Colour, EUMDHudFont Font, int32 Tracking = 0);
	UImage* Blk(const FLinearColor& Colour, const FVector2D& Size);
	UCanvasPanelSlot* Place(UWidget* W, const FAnchors& Anchors, const FVector2D& Alignment, const FVector2D& Position);
	void AddFade(int32 Edge, float Extent, const FLinearColor& Colour, int32 Slices, TArray<TObjectPtr<UImage>>* Out);
	void EnsureFonts(const FSlateFontInfo& Fallback);
	void ShowBanner(const FText& Title, const FText& Sub, const FLinearColor& Colour, float Seconds);
	void ShowPrompt(const FText& Text, float Seconds, FName OnceId);
	void Popup(const FVector& Location, const FText& Text, const FLinearColor& Colour);
	bool PinTag(const FTag& Tag, const FVector& World, float Opacity, float RaisePx = 0.0f);
	void UpdateReadouts(float Dt);
	void UpdateBanner(float Dt);
	void UpdateTags(float Dt);
	void UpdateFeedback(float Dt);
	class IUMDMatchInfo* Match() const;

	UPROPERTY(Transient) TObjectPtr<UUMDHUDStyle> Style;
	UPROPERTY(Transient) TObjectPtr<UCanvasPanel> Root;
	UPROPERTY(Transient) TArray<TObjectPtr<UFontFace>> Faces;
	TSharedPtr<FCompositeFont> LabelFont;
	TSharedPtr<FCompositeFont> BodyFont;
	bool bFontsBuilt = false;

	// Top-left: relief timer + objective line.
	UPROPERTY(Transient) TObjectPtr<UVerticalBox> TopLeftBox;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> TimerLabel;
	UPROPERTY(Transient) TObjectPtr<UImage> DawnSun;
	UPROPERTY(Transient) TObjectPtr<UImage> DawnLine;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> TimerText;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> ObjectiveLine;
	// Top-right: walls left + keep.
	UPROPERTY(Transient) TObjectPtr<UVerticalBox> TopRightBox;
	UPROPERTY(Transient) TArray<TObjectPtr<UImage>> WallSegments;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> KeepText;
	// Bottom-right: bowls in hand.
	UPROPERTY(Transient) TObjectPtr<UVerticalBox> BowlBox;
	UPROPERTY(Transient) TArray<TObjectPtr<UImage>> BowlPips;
	// Legend.
	UPROPERTY(Transient) TObjectPtr<UVerticalBox> LegendBox;
	// Centre.
	UPROPERTY(Transient) TObjectPtr<UTextBlock> PromptText;
	// Banner.
	UPROPERTY(Transient) TArray<TObjectPtr<UImage>> BannerBand;
	UPROPERTY(Transient) TObjectPtr<UVerticalBox> BannerBox;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> BannerTitle;
	UPROPERTY(Transient) TObjectPtr<UImage> BannerRule;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> BannerSub;
	// End screen.
	UPROPERTY(Transient) TObjectPtr<UImage> DimImage;
	UPROPERTY(Transient) TObjectPtr<UVerticalBox> EndBox;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> EndTitle;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> EndReason;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> EndStats;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> EndPrompt;
	// Feedback.
	UPROPERTY(Transient) TArray<TObjectPtr<UImage>> VignetteImages;
	UPROPERTY(Transient) TArray<TObjectPtr<UWidget>> TagWidgets;

	TArray<FLegendRow> Legend;
	TMap<FName, FTag> StructureTags;
	FTag LiftTag;
	FTag DigTag;
	TArray<FPopup> Popups;

	float BannerTime = 0.0f;
	float BannerDuration = 0.0f;
	float PromptTime = 0.0f;
	float PromptDuration = 0.0f;
	float StateAge = 0.0f;
	float SinceInput = 0.0f;
	float Vignette = 0.0f;
	float LastRepeatPrompt = -100.0f;
	float PendingSetBowlPrompt = -1.0f;
	/** Teaching prompts shown one after another (each waits for the previous to finish). */
	TArray<TPair<FText, float>> PromptQueue;
	TArray<FVector> RingBowlsSeen;
	void QueuePrompt(const FText& Text, float Seconds, FName OnceId);
	int32 ShownWallsLost = 0;
	float WallPop = 0.0f;
	bool bBound = false;
};
