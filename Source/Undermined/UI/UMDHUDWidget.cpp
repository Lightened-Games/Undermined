// Undermined - HUD built in C++.

#include "UI/UMDHUDWidget.h"
#include "UI/UMDHUDStyle.h"
#include "Core/UMDWorld.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Engine/Texture2D.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/Font.h"
#include "Engine/FontFace.h"
#include "Fonts/CompositeFont.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

#define LOCTEXT_NAMESPACE "Undermined"

namespace
{
	TSet<FName> GPromptsShown;

	FLinearColor A(const FLinearColor& C, float Alpha) { return FLinearColor(C.R, C.G, C.B, C.A * Alpha); }

	void SetSize(UImage* Img, const FVector2D& Size)
	{
		if (!Img) { return; }
		FSlateBrush B = Img->GetBrush();
		B.ImageSize = Size;
		Img->SetBrush(B);
	}

	template <typename SlotT>
	SlotT* Pad(SlotT* Slot, const FMargin& M) { if (Slot) { Slot->SetPadding(M); } return Slot; }

	FText Clock(float Seconds)
	{
		const int32 S = FMath::Max(0, FMath::CeilToInt(Seconds));
		return FText::FromString(FString::Printf(TEXT("%02d:%02d"), S / 60, S % 60));
	}

	FText StructureName(FName Id)
	{
		const FString S = Id.ToString();
		if (S.StartsWith(TEXT("Tower"))) { return LOCTEXT("TowerName", "Tower"); }
		if (S == TEXT("Keep")) { return LOCTEXT("KeepName", "Keep"); }
		return LOCTEXT("WallName", "Wall");
	}
}

IUMDMatchInfo* UUMDHUDWidget::Match() const { return UMD::Match(this); }

// ---------------------------------------------------------------------------------------------
// Factories
// ---------------------------------------------------------------------------------------------

void UUMDHUDWidget::EnsureFonts(const FSlateFontInfo& Fallback)
{
	if (bFontsBuilt) { return; }
	bFontsBuilt = true;
	const UFont* Roboto = Cast<UFont>(Fallback.FontObject);
	const FCompositeFont* RobotoComposite = Roboto ? Roboto->GetCompositeFont() : nullptr;
	auto Build = [this, RobotoComposite](const TSoftObjectPtr<UFontFace>& Ref) -> TSharedPtr<FCompositeFont>
	{
		UFontFace* Face = Ref.LoadSynchronous();
		if (!Face) { return nullptr; }
		Faces.Add(Face);
		TSharedPtr<FCompositeFont> C = MakeShared<FCompositeFont>();
		FTypefaceEntry& E = C->DefaultTypeface.Fonts.Add_GetRef(FTypefaceEntry(TEXT("Regular")));
		E.Font = FFontData(Face);
		if (RobotoComposite) { C->FallbackTypeface.Typeface = RobotoComposite->DefaultTypeface; }
		return C;
	};
	LabelFont = Build(Style->LabelFace);
	BodyFont = Build(Style->BodyFace);
}

UTextBlock* UUMDHUDWidget::Txt(const FText& Text, int32 Size, const FLinearColor& Colour, EUMDHudFont Font, int32 Tracking)
{
	UTextBlock* T = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	T->SetText(Text);
	FSlateFontInfo F = T->GetFont();
	EnsureFonts(F);
	// The gothic display face only at headline sizes: small blackletter capitals are unreadable, so small labels
	// (DAWN IN, WALLS, stats, world tags) set in the body face (user 2026-11-09 font change, C5 review).
	const bool bDisplay = Font == EUMDHudFont::Label && Size >= Style->DisplayMinSize;
	const TSharedPtr<FCompositeFont>& C = bDisplay ? LabelFont : BodyFont;
	if (C.IsValid()) { F = FSlateFontInfo(C, Size, TEXT("Regular")); }
	F.Size = Size;
	F.LetterSpacing = Tracking;
	F.OutlineSettings.OutlineSize = 0;
	T->SetFont(F);
	T->SetColorAndOpacity(FSlateColor(Colour));
	T->SetShadowOffset(Style ? Style->TextShadowOffset : FVector2D(1.0f, 2.0f));
	T->SetShadowColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, Style ? Style->TextShadowOpacity : 0.9f));
	return T;
}

UImage* UUMDHUDWidget::Blk(const FLinearColor& Colour, const FVector2D& Size)
{
	UImage* I = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
	FSlateBrush B;
	B.DrawAs = ESlateBrushDrawType::Box;
	B.ImageSize = Size;
	I->SetBrush(B);
	I->SetColorAndOpacity(Colour);
	I->SetVisibility(ESlateVisibility::HitTestInvisible);
	return I;
}

UImage* UUMDHUDWidget::Icon(UTexture2D* Texture, const FVector2D& Size, const FLinearColor& Colour)
{
	if (!Texture)
	{
		return Blk(Colour, FVector2D(Size.X, 3.0f)); // fallback: the old plain mark
	}
	UImage* I = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
	FSlateBrush B;
	B.DrawAs = ESlateBrushDrawType::Image;
	B.ImageSize = Size;
	B.SetResourceObject(Texture);
	I->SetBrush(B);
	I->SetColorAndOpacity(Colour);
	I->SetVisibility(ESlateVisibility::HitTestInvisible);
	return I;
}

UCanvasPanelSlot* UUMDHUDWidget::Place(UWidget* W, const FAnchors& Anchors, const FVector2D& Alignment, const FVector2D& Position)
{
	UCanvasPanelSlot* S = Root->AddChildToCanvas(W);
	if (S)
	{
		S->SetAnchors(Anchors);
		S->SetAlignment(Alignment);
		S->SetPosition(Position);
		S->SetAutoSize(true);
	}
	return S;
}

void UUMDHUDWidget::AddFade(int32 Edge, float Extent, const FLinearColor& Colour, int32 Slices, TArray<TObjectPtr<UImage>>* Out)
{
	// Nested slices (each from the edge to depth (i+1)/N): smooth falloff, no seams (Shift Supervisor AddFade).
	const int32 N = FMath::Max(1, Slices);
	const float SliceAlpha = 1.0f - FMath::Pow(1.0f - FMath::Clamp(Colour.A, 0.0f, 0.99f), 1.0f / N);
	for (int32 i = 0; i < N; ++i)
	{
		UImage* Slice = Blk(FLinearColor(Colour.R, Colour.G, Colour.B, SliceAlpha), FVector2D(4.0f));
		UCanvasPanelSlot* S = Root->AddChildToCanvas(Slice);
		const float D = Extent * (i + 1) / N;
		switch (Edge)
		{
		case 0: S->SetAnchors(FAnchors(0, 0, 1, 0)); S->SetOffsets(FMargin(0, 0, 0, D)); break;
		case 1: S->SetAnchors(FAnchors(0, 1, 1, 1)); S->SetOffsets(FMargin(0, -D, 0, D)); break;
		case 2: S->SetAnchors(FAnchors(0, 0, 0, 1)); S->SetOffsets(FMargin(0, 0, D, 0)); break;
		case 3: S->SetAnchors(FAnchors(1, 0, 1, 1)); S->SetOffsets(FMargin(-D, 0, D, 0)); break;
		default: S->SetAnchors(FAnchors(0, 0.3f, 1, 0.3f)); S->SetOffsets(FMargin(0, -D * 0.5f, 0, D)); break;
		}
		if (Out) { Out->Add(Slice); }
	}
}

UUMDHUDWidget::FTag UUMDHUDWidget::MakeTag(const FLinearColor& RuleColour, EUMDHudFont Font)
{
	FTag T;
	T.Box = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	T.Text = Txt(FText::GetEmpty(), Font == EUMDHudFont::Label ? Style->LabelSize : Style->BodySize, Style->Text, Font, Font == EUMDHudFont::Label ? 240 : 20);
	if (UVerticalBoxSlot* S = T.Box->AddChildToVerticalBox(T.Text)) { S->SetHorizontalAlignment(HAlign_Center); }
	T.Rule = Blk(RuleColour, FVector2D(26.0f, 2.0f));
	if (UVerticalBoxSlot* S = Pad(T.Box->AddChildToVerticalBox(T.Rule), FMargin(0, 3, 0, 0))) { S->SetHorizontalAlignment(HAlign_Center); }
	T.Box->SetVisibility(ESlateVisibility::HitTestInvisible);
	T.Box->SetRenderOpacity(0.0f);
	if (UCanvasPanelSlot* S = Root->AddChildToCanvas(T.Box))
	{
		S->SetAlignment(FVector2D(0.5f, 1.0f));
		S->SetAutoSize(true);
	}
	TagWidgets.Add(T.Box);
	return T;
}

// ---------------------------------------------------------------------------------------------
// Layout
// ---------------------------------------------------------------------------------------------

TSharedRef<SWidget> UUMDHUDWidget::RebuildWidget()
{
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		BuildTree();
	}
	return Super::RebuildWidget();
}

void UUMDHUDWidget::BuildTree()
{
	Style = StyleAsset.LoadSynchronous();
	if (!Style)
	{
		Style = NewObject<UUMDHUDStyle>(this);
	}
	Root = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("Root"));
	WidgetTree->RootWidget = Root;

	BuildScrims();
	for (const TCHAR* Id : { TEXT("Keep"), TEXT("WallN"), TEXT("WallE"), TEXT("WallS"), TEXT("WallW"), TEXT("TowerNE"), TEXT("TowerNW"), TEXT("TowerSE"), TEXT("TowerSW") })
	{
		StructureTags.Add(FName(Id), MakeTag(Style->Danger, EUMDHudFont::Label));
	}
	LiftTag = MakeTag(Style->Accent, EUMDHudFont::Label);
	DigTag = MakeTag(Style->Accent, EUMDHudFont::Label);
	BuildCentre();
	BuildTopLeft();
	BuildTopRight();
	BuildBottomRight();
	BuildLegend();
	BuildBanner();
	BuildEndScreen();
	BuildGlyphWarmup();
}

void UUMDHUDWidget::BuildScrims()
{
	AddFade(0, Style->TopScrim, Style->Scrim, 28, nullptr);
	AddFade(1, Style->BottomScrim, Style->Scrim, 28, nullptr);

	const FLinearColor V(0.75f, 0.05f, 0.03f, 0.72f);
	AddFade(2, 280.0f, V, 18, &VignetteImages);
	AddFade(3, 280.0f, V, 18, &VignetteImages);
	AddFade(0, 200.0f, V, 14, &VignetteImages);
	AddFade(1, 200.0f, V, 14, &VignetteImages);
	for (UImage* I : VignetteImages) { I->SetRenderOpacity(0.0f); }

	DimImage = Blk(FLinearColor(0.0f, 0.0f, 0.0f, 1.0f), FVector2D(8.0f));
	DimImage->SetRenderOpacity(0.0f);
	if (UCanvasPanelSlot* S = Root->AddChildToCanvas(DimImage)) { S->SetAnchors(FAnchors(0, 0, 1, 1)); S->SetOffsets(FMargin(0)); }
}

void UUMDHUDWidget::BuildCentre()
{
	PromptText = Txt(FText::GetEmpty(), Style->BodySize, Style->Text, EUMDHudFont::Body, 30);
	PromptText->SetJustification(ETextJustify::Center);
	PromptText->SetRenderOpacity(0.0f);
	Place(PromptText, FAnchors(0.5f, 1.0f), FVector2D(0.5f, 1.0f), FVector2D(0.0f, -150.0f));
}

void UUMDHUDWidget::BuildTopLeft()
{
	TopLeftBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	TimerLabel = Txt(LOCTEXT("ReliefLabel", "DAWN IN"), Style->LabelSize, Style->TextDim, EUMDHudFont::Label, Style->LabelTracking);
	TopLeftBox->AddChildToVerticalBox(TimerLabel);
	TimerText = Txt(FText::FromString(TEXT("01:30")), Style->HeadlineSize, Style->Text, EUMDHudFont::Label); // lining digits (the body face has old-style ones)
	Pad(TopLeftBox->AddChildToVerticalBox(TimerText), FMargin(0, -6, 0, 0));
	// The dawn clock: a thin horizon the sun climbs along as relief nears (the round runs from blue hour to sunrise).
	UOverlay* Dawn = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
	DawnLine = Blk(Style->TextDim, FVector2D(Style->HorizonWidth, 2.0f));
	if (UOverlaySlot* S = Dawn->AddChildToOverlay(DawnLine)) { S->SetVerticalAlignment(VAlign_Bottom); S->SetHorizontalAlignment(HAlign_Left); }
	DawnSun = Icon(Style->SunIcon.LoadSynchronous(), FVector2D(Style->SunSize), Style->SunColour);
	if (UOverlaySlot* S = Dawn->AddChildToOverlay(DawnSun)) { S->SetVerticalAlignment(VAlign_Bottom); S->SetHorizontalAlignment(HAlign_Left); }
	Pad(TopLeftBox->AddChildToVerticalBox(Dawn), FMargin(2, 8, 0, 10));
	ObjectiveLine = Txt(LOCTEXT("ObjectiveLine", "Hold the keep. Find the tunnels."), Style->BodySize, Style->TextDim, EUMDHudFont::Body, 10);
	ObjectiveLine->SetRenderOpacity(0.0f);
	Pad(TopLeftBox->AddChildToVerticalBox(ObjectiveLine), FMargin(0, -2, 0, 0));
	Place(TopLeftBox, FAnchors(0, 0), FVector2D(0, 0), FVector2D(Style->Margin, 34.0f));
}

void UUMDHUDWidget::BuildTopRight()
{
	TopRightBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	UTextBlock* Label = Txt(LOCTEXT("WallsLabel", "WALLS"), Style->LabelSize, Style->TextDim, EUMDHudFont::Label, Style->LabelTracking);
	if (UVerticalBoxSlot* S = TopRightBox->AddChildToVerticalBox(Label)) { S->SetHorizontalAlignment(HAlign_Right); }
	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	const IUMDMatchInfo* M = Match();
	const int32 Lives = (M && M->UMD_GetConfig() ? M->UMD_GetConfig()->MaxWallsLost : 2) + 1;
	for (int32 i = 0; i < Lives; ++i)
	{
		UImage* Seg = Icon(Style->BattlementIcon.LoadSynchronous(), Style->BattlementSize, Style->Text);
		if (UHorizontalBoxSlot* S = Pad(Row->AddChildToHorizontalBox(Seg), FMargin(i == 0 ? 0 : 8, 0, 0, 0))) { S->SetVerticalAlignment(VAlign_Center); }
		WallSegments.Add(Seg);
	}
	if (UVerticalBoxSlot* S = Pad(TopRightBox->AddChildToVerticalBox(Row), FMargin(0, 12, 0, 14))) { S->SetHorizontalAlignment(HAlign_Right); }
	KeepText = Txt(LOCTEXT("KeepStanding", "KEEP STANDS"), Style->LabelSize, Style->Text, EUMDHudFont::Label, Style->LabelTracking);
	if (UVerticalBoxSlot* S = TopRightBox->AddChildToVerticalBox(KeepText)) { S->SetHorizontalAlignment(HAlign_Right); }
	Place(TopRightBox, FAnchors(1, 0), FVector2D(1, 0), FVector2D(-Style->Margin, 34.0f));
}

void UUMDHUDWidget::BuildBottomRight()
{
	BowlBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	UTextBlock* Label = Txt(LOCTEXT("BowlsLabel", "BOWLS"), Style->LabelSize, Style->TextDim, EUMDHudFont::Label, Style->LabelTracking);
	if (UVerticalBoxSlot* S = BowlBox->AddChildToVerticalBox(Label)) { S->SetHorizontalAlignment(HAlign_Right); }
	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	const IUMDMatchInfo* M = Match();
	const int32 Count = M && M->UMD_GetConfig() ? M->UMD_GetConfig()->BowlCount : 5;
	for (int32 i = 0; i < Count; ++i)
	{
		UImage* Pip = Icon(Style->BowlIcon.LoadSynchronous(), Style->BowlIconSize, Style->Accent);
		if (UHorizontalBoxSlot* S = Pad(Row->AddChildToHorizontalBox(Pip), FMargin(i == 0 ? 0 : 10, 0, 0, 0))) { S->SetVerticalAlignment(VAlign_Center); }
		BowlPips.Add(Pip);
	}
	if (UVerticalBoxSlot* S = Pad(BowlBox->AddChildToVerticalBox(Row), FMargin(0, 12, 0, 0))) { S->SetHorizontalAlignment(HAlign_Right); }
	// Sits above the FactoryKit autoplay hint (bottom-right corner line).
	Place(BowlBox, FAnchors(1, 1), FVector2D(1, 1), FVector2D(-Style->Margin, -Style->BowlsBottomOffset));
}

void UUMDHUDWidget::HandleFrontEnd(bool bFrontEnd)
{
	SetVisibility(bFrontEnd ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible);
}

void UUMDHUDWidget::BuildLegend()
{
	if (!bShowOwnLegend)
	{
		return; // FactoryKit's shadowed legend is the visible input
	}
	struct FRowDef { FName Id; FText Key; FText Label; };
	const TArray<FRowDef> Rows = {
		{ UMD::KeyMove, LOCTEXT("KeyWASD", "WASD"), LOCTEXT("LegMove", "Move") },
		{ UMD::KeyBowl, LOCTEXT("KeyE", "E"), LOCTEXT("LegBowl", "Set or lift a bowl") },
		{ UMD::KeyDig, LOCTEXT("KeySpace", "SPACE"), LOCTEXT("LegDig", "Dig down") },
		{ UMD::KeyRestart, LOCTEXT("KeyR", "R"), LOCTEXT("LegRestart", "Restart") },
	};
	LegendBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	for (const FRowDef& R : Rows)
	{
		UHorizontalBox* Line = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		USizeBox* KeyCol = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		KeyCol->SetWidthOverride(104.0f);
		UTextBlock* Key = Txt(R.Key, Style->LabelSize, Style->Text, EUMDHudFont::Label, 160);
		KeyCol->SetContent(Key);
		if (UHorizontalBoxSlot* S = Line->AddChildToHorizontalBox(KeyCol)) { S->SetVerticalAlignment(VAlign_Center); }
		UTextBlock* Label = Txt(R.Label, Style->BodySize, Style->TextDim, EUMDHudFont::Body, 10);
		if (UHorizontalBoxSlot* S = Line->AddChildToHorizontalBox(Label)) { S->SetVerticalAlignment(VAlign_Center); }
		Pad(LegendBox->AddChildToVerticalBox(Line), FMargin(0, 1));
		Legend.Add({ R.Id, Key, Label, 0.0f });
	}
	Place(LegendBox, FAnchors(0, 1), FVector2D(0, 1), FVector2D(Style->Margin, -40.0f));
}

void UUMDHUDWidget::BuildBanner()
{
	AddFade(4, 220.0f, FLinearColor(0.0f, 0.004f, 0.01f, 0.5f), 26, &BannerBand);
	BannerBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	BannerTitle = Txt(FText::GetEmpty(), Style->HeadlineSize, Style->Text, EUMDHudFont::Label, 60); // blackletter: mixed case, close tracking
	BannerTitle->SetJustification(ETextJustify::Center);
	BannerRule = Blk(Style->Accent, FVector2D(56.0f, 2.0f));
	BannerSub = Txt(FText::GetEmpty(), Style->BodySize, Style->Text, EUMDHudFont::Body, 20);
	BannerSub->SetJustification(ETextJustify::Center);
	if (UVerticalBoxSlot* S = BannerBox->AddChildToVerticalBox(BannerTitle)) { S->SetHorizontalAlignment(HAlign_Center); }
	if (UVerticalBoxSlot* S = Pad(BannerBox->AddChildToVerticalBox(BannerRule), FMargin(0, 6, 0, 10))) { S->SetHorizontalAlignment(HAlign_Center); }
	if (UVerticalBoxSlot* S = BannerBox->AddChildToVerticalBox(BannerSub)) { S->SetHorizontalAlignment(HAlign_Center); }
	BannerBox->SetVisibility(ESlateVisibility::HitTestInvisible);
	Place(BannerBox, FAnchors(0.5f, 0.3f), FVector2D(0.5f, 0.5f), FVector2D::ZeroVector);
}

void UUMDHUDWidget::BuildGlyphWarmup()
{
	// First-use glyph rasterisation of the period fonts hitched the first "Caved In" banner (glitch log, 39 s). Paint
	// every glyph once, nearly invisible, in each font/size the HUD uses while the countdown runs, then collapse.
	const FText Charset = FText::FromString(TEXT("ABCDEFGHIJKLMNOPQRSTUVWXYZ abcdefghijklmnopqrstuvwxyz 0123456789 :.,'+-!?·"));
	WarmBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	WarmBox->AddChildToVerticalBox(Txt(Charset, Style->HeadlineSize, Style->Text, EUMDHudFont::Label, 60));
	WarmBox->AddChildToVerticalBox(Txt(Charset, Style->BodySize, Style->Text, EUMDHudFont::Body, 20));
	WarmBox->AddChildToVerticalBox(Txt(Charset, Style->LabelSize, Style->Text, EUMDHudFont::Label, 240));
	WarmBox->SetRenderOpacity(0.004f); // painted (so the glyphs cache) but invisible; 0.02 showed as a faint strip on dark frames
	Place(WarmBox, FAnchors(0, 1), FVector2D(0, 1), FVector2D(8.0f, -8.0f));
}

void UUMDHUDWidget::BuildEndScreen()
{
	EndBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	EndTitle = Txt(FText::GetEmpty(), Style->HeadlineSize, Style->Text, EUMDHudFont::Label, 80);
	EndReason = Txt(FText::GetEmpty(), Style->BodySize, Style->Text, EUMDHudFont::Body, 20);
	EndStats = Txt(FText::GetEmpty(), Style->LabelSize, Style->TextDim, EUMDHudFont::Label, Style->LabelTracking);
	EndPrompt = Txt(LOCTEXT("EndPrompt", "R    Restart        ESC    Menu"), Style->BodySize, Style->Text, EUMDHudFont::Body, 120);
	const TPair<UWidget*, FMargin> Parts[] = {
		{ EndTitle.Get(), FMargin(0) }, { EndReason.Get(), FMargin(0, 10, 0, 26) }, { EndStats.Get(), FMargin(0, 0, 0, 34) }, { EndPrompt.Get(), FMargin(0) } };
	for (const TPair<UWidget*, FMargin>& P : Parts)
	{
		if (UVerticalBoxSlot* S = EndBox->AddChildToVerticalBox(P.Key)) { S->SetHorizontalAlignment(HAlign_Center); S->SetPadding(P.Value); }
	}
	EndBox->SetVisibility(ESlateVisibility::HitTestInvisible);
	EndBox->SetRenderOpacity(0.0f);
	Place(EndBox, FAnchors(0.5f, 0.45f), FVector2D(0.5f, 0.5f), FVector2D::ZeroVector);
}

// ---------------------------------------------------------------------------------------------
// Events
// ---------------------------------------------------------------------------------------------

void UUMDHUDWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (bBound) { return; }
	UUMDEventHub* Hub = UMD::Hub(this);
	if (!Hub) { return; }
	Hub->OnStateChanged.AddDynamic(this, &UUMDHUDWidget::HandleState);
	Hub->OnFrontEnd.AddDynamic(this, &UUMDHUDWidget::HandleFrontEnd);
	SetVisibility(ESlateVisibility::Collapsed); // shown when the start screen and intro hand over
	Hub->OnInput.AddDynamic(this, &UUMDHUDWidget::HandleInput);
	Hub->OnPrompt.AddDynamic(this, &UUMDHUDWidget::HandlePrompt);
	Hub->OnVignette.AddDynamic(this, &UUMDHUDWidget::HandleVignette);
	Hub->OnBowlPlaced.AddDynamic(this, &UUMDHUDWidget::HandleBowlPlaced);
	Hub->OnBowlLifted.AddDynamic(this, &UUMDHUDWidget::HandleBowlLifted);
	Hub->OnBowlDisturbed.AddDynamic(this, &UUMDHUDWidget::HandleDisturbed);
	Hub->OnRingAppeared.AddDynamic(this, &UUMDHUDWidget::HandleRing);
	Hub->OnStoneIncoming.AddDynamic(this, &UUMDHUDWidget::HandleIncoming);
	Hub->OnStoneImpact.AddDynamic(this, &UUMDHUDWidget::HandleImpact);
	Hub->OnDigFinished.AddDynamic(this, &UUMDHUDWidget::HandleDigFinished);
	Hub->OnTunnelCollapsed.AddDynamic(this, &UUMDHUDWidget::HandleCollapsed);
	Hub->OnStructureWarning.AddDynamic(this, &UUMDHUDWidget::HandleWarning);
	Hub->OnStructureLost.AddDynamic(this, &UUMDHUDWidget::HandleLost);
	bBound = true;
}

void UUMDHUDWidget::NativeDestruct()
{
	if (UUMDEventHub* Hub = UMD::Hub(this))
	{
		Hub->OnStateChanged.RemoveAll(this); Hub->OnInput.RemoveAll(this); Hub->OnPrompt.RemoveAll(this); Hub->OnVignette.RemoveAll(this);
		Hub->OnBowlPlaced.RemoveAll(this); Hub->OnBowlLifted.RemoveAll(this); Hub->OnBowlDisturbed.RemoveAll(this); Hub->OnRingAppeared.RemoveAll(this);
		Hub->OnStoneIncoming.RemoveAll(this); Hub->OnStoneImpact.RemoveAll(this); Hub->OnDigFinished.RemoveAll(this);
		Hub->OnTunnelCollapsed.RemoveAll(this); Hub->OnStructureWarning.RemoveAll(this); Hub->OnStructureLost.RemoveAll(this);
	}
	bBound = false;
	Super::NativeDestruct();
}

void UUMDHUDWidget::ShowBanner(const FText& Title, const FText& Sub, const FLinearColor& Colour, float Seconds)
{
	BannerTitle->SetText(Title);
	BannerTitle->SetColorAndOpacity(FSlateColor(Style->Text));
	BannerRule->SetColorAndOpacity(Colour);
	BannerSub->SetText(Sub);
	BannerTime = 0.0f;
	BannerDuration = Seconds;
}

void UUMDHUDWidget::ShowPrompt(const FText& Text, float Seconds, FName OnceId)
{
	if (!OnceId.IsNone())
	{
		if (GPromptsShown.Contains(OnceId)) { return; }
		GPromptsShown.Add(OnceId);
	}
	PromptText->SetText(Text);
	PromptTime = 0.0f;
	PromptDuration = Seconds;
}

void UUMDHUDWidget::Popup(const FVector& Location, const FText& Text, const FLinearColor& Colour)
{
	FPopup* Free = nullptr;
	for (FPopup& P : Popups) { if (!P.bUsed) { Free = &P; break; } }
	if (!Free)
	{
		Free = &Popups.AddDefaulted_GetRef();
		Free->Tag = MakeTag(Colour, EUMDHudFont::Label);
	}
	Free->Location = Location;
	Free->Age = 0.0f;
	Free->bUsed = true;
	Free->Tag.Text->SetText(Text);
	Free->Tag.Rule->SetColorAndOpacity(Colour);
}

void UUMDHUDWidget::HandleState(EUMDState NewState, EUMDState OldState)
{
	StateAge = 0.0f;
	if (NewState == EUMDState::Active)
	{
		ShowBanner(LOCTEXT("Go", "Hold"), FText::GetEmpty(), Style->Accent, 0.9f);
		PendingSetBowlPrompt = 1.2f;
		PromptQueue.Reset();
		RingBowlsSeen.Reset();
	}
	if (NewState == EUMDState::Victory || NewState == EUMDState::Defeat)
	{
		BannerDuration = 0.0f;
		PromptDuration = 0.0f;
		const IUMDMatchInfo* M = Match();
		const bool bWin = NewState == EUMDState::Victory;
		const bool bKeep = M && M->UMD_GetDefeatReason() == EUMDDefeatReason::KeepFell;
		EndTitle->SetText(bWin ? LOCTEXT("WinTitle", "Relief Has Come") : (bKeep ? LOCTEXT("KeepTitle", "The Keep Has Fallen") : LOCTEXT("WallsTitle", "The Walls Are Breached")));
		EndTitle->SetColorAndOpacity(FSlateColor(bWin ? Style->Text : Style->Danger));
		EndReason->SetText(bWin ? LOCTEXT("WinReason", "The horns sound on the hill. The castle held.")
			: (bKeep ? LOCTEXT("KeepReason", "A tunnel reached the keep. Keep bowls near it and dig early.")
				: LOCTEXT("WallsReason", "A third wall came down. Spread the bowls wider.")));
		if (M)
		{
			EndStats->SetText(FText::Format(LOCTEXT("EndStats", "{0} CAVED IN     {1} MISSED     {2} WALLS LOST     {3}"),
				FText::AsNumber(M->UMD_GetCaveIns()), FText::AsNumber(M->UMD_GetMisses()), FText::AsNumber(M->UMD_GetWallsLost()),
				M->UMD_IsKeepStanding() ? LOCTEXT("KeepUp", "KEEP STANDS") : LOCTEXT("KeepDown", "KEEP FALLEN")));
		}
	}
}

void UUMDHUDWidget::HandleInput(FName KeyId, bool bSimulated)
{
	SinceInput = 0.0f;
	for (FLegendRow& R : Legend)
	{
		if (R.Id == KeyId) { R.Lit = 1.0f; }
	}
}

void UUMDHUDWidget::HandlePrompt(FName PromptId)
{
	const float Now = UMD::Now(this);
	if (Now - LastRepeatPrompt < 1.2f) { return; }
	LastRepeatPrompt = Now;
	if (PromptId == UMD::PromptNoBowls) { ShowPrompt(LOCTEXT("PromptNoBowls", "No bowls in hand  ·  E beside a bowl lifts it"), 1.8f, NAME_None); }
	else if (PromptId == UMD::PromptTooClose) { ShowPrompt(LOCTEXT("PromptTooClose", "Too close to another bowl"), 1.4f, NAME_None); }
}

void UUMDHUDWidget::HandleVignette(float Strength)
{
	Vignette = FMath::Max(Vignette, Strength);
}

void UUMDHUDWidget::HandleBowlPlaced(FVector Location, int32 InHand)
{
	if (InHand == 0)
	{
		ShowPrompt(LOCTEXT("PromptStill", "Stand still and watch the water"), Style->PromptSeconds, TEXT("AllPlaced"));
	}
}

void UUMDHUDWidget::HandleBowlLifted(FVector Location, int32 InHand)
{
	Popup(Location + FVector(0, 0, 90), FText::FromString(TEXT("+1")), Style->Accent);
}

void UUMDHUDWidget::HandleDisturbed(FVector Location, int32 Unused)
{
	ShowPrompt(LOCTEXT("PromptSteps", "Your footsteps ripple the water  ·  stand still to read it"), Style->PromptSeconds, UMD::PromptStandStill);
}

void UUMDHUDWidget::QueuePrompt(const FText& Text, float Seconds, FName OnceId)
{
	if (!OnceId.IsNone())
	{
		if (GPromptsShown.Contains(OnceId)) { return; }
		GPromptsShown.Add(OnceId);
	}
	PromptQueue.Emplace(Text, Seconds);
}

void UUMDHUDWidget::HandleRing(FVector BowlLocation, float Radius)
{
	// Teach the read one ring at a time: what one ring means, why two are not enough, why three pin it down.
	for (const FVector& V : RingBowlsSeen) { if (FVector::DistSquared2D(V, BowlLocation) < 100.0f) { return; } }
	RingBowlsSeen.Add(BowlLocation);
	const float T = Style->PromptSeconds + 1.5f;
	switch (RingBowlsSeen.Num())
	{
	case 1: QueuePrompt(LOCTEXT("PromptRing1", "This bowl hears digging below  ·  its ring shows how far away, not which way"), T, TEXT("Ring1")); break;
	case 2: QueuePrompt(LOCTEXT("PromptRing2", "The sappers are somewhere on both rings  ·  two rings still cross in two places"), T, TEXT("Ring2")); break;
	case 3: QueuePrompt(LOCTEXT("PromptRing3", "Only one spot lies on all three rings  ·  that is where they dig  ·  Space to dig there"), T, TEXT("Ring3")); break;
	default: break;
	}
}

void UUMDHUDWidget::HandleIncoming(FVector Target, float Seconds)
{
}

void UUMDHUDWidget::HandleImpact(FVector Location, bool bHitPlayer)
{
	ShowPrompt(LOCTEXT("PromptStone", "The stone shook every bowl  ·  wait for the water to settle"), Style->PromptSeconds, UMD::PromptStone);
}

void UUMDHUDWidget::HandleDigFinished(FVector Location, bool bHit)
{
	if (!bHit)
	{
		Popup(Location + FVector(0, 0, 120), LOCTEXT("Miss", "NOTHING"), Style->TextDim);
		const IUMDMatchInfo* M = Match();
		if (M && M->UMD_GetMisses() == 1)
		{
			ShowPrompt(LOCTEXT("PromptMiss", "Nothing here  ·  dig where the rings cross"), Style->PromptSeconds, UMD::PromptMissed);
		}
	}
}

void UUMDHUDWidget::HandleCollapsed(int32 TunnelId, FVector Location, int32 CaveIns)
{
	Popup(Location + FVector(0, 0, 160), LOCTEXT("CavedIn", "CAVED IN"), Style->Accent);
	if (CaveIns == 1)
	{
		QueuePrompt(LOCTEXT("PromptCave1", "A tunnel ran right under the crossing  ·  the rings were the sappers' digging"), Style->PromptSeconds + 1.0f, TEXT("Cave1"));
		ShowBanner(LOCTEXT("CaveTitle", "Caved In"), LOCTEXT("CaveSub", "The next teams will dig deeper and fainter"), Style->Accent, 2.4f);
	}
}

void UUMDHUDWidget::HandleWarning(FName StructureId, FVector Location, bool bKeep)
{
}

void UUMDHUDWidget::HandleLost(FName StructureId, FVector Location, bool bKeep)
{
	WallPop = 1.0f;
	if (bKeep) { return; }
	const IUMDMatchInfo* M = Match();
	const int32 Max = M && M->UMD_GetConfig() ? M->UMD_GetConfig()->MaxWallsLost : 2;
	const int32 Left = M ? Max - M->UMD_GetWallsLost() : 0;
	if (Left >= 0)
	{
		ShowBanner(FText::Format(LOCTEXT("LostTitle", "{0} Down"), StructureName(StructureId)),
			Left == 0 ? LOCTEXT("LastOne", "One more and the castle falls") : FText::Format(LOCTEXT("LeftN", "{0} more can fall"), FText::AsNumber(Left)),
			Style->Danger, 2.2f);
	}
}

// ---------------------------------------------------------------------------------------------
// Per frame
// ---------------------------------------------------------------------------------------------

void UUMDHUDWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (!bBound) { NativeConstruct(); }
	StateAge += InDeltaTime;
	SinceInput += InDeltaTime;
	if (PendingSetBowlPrompt > 0.0f)
	{
		PendingSetBowlPrompt -= InDeltaTime;
		if (PendingSetBowlPrompt <= 0.0f)
		{
			ShowPrompt(LOCTEXT("PromptSet", "E  sets a bowl of water down"), Style->PromptSeconds, UMD::PromptSetBowl);
		}
	}
	if (PromptQueue.Num() > 0 && PromptTime >= PromptDuration)
	{
		const TPair<FText, float> Next = PromptQueue[0];
		PromptQueue.RemoveAt(0);
		ShowPrompt(Next.Key, Next.Value, NAME_None);
	}
		if (WarmBox && GetVisibility() != ESlateVisibility::Collapsed)
	{
		WarmAge += InDeltaTime;
		if (WarmAge > GlyphWarmupSeconds)
		{
			WarmBox->SetVisibility(ESlateVisibility::Collapsed);
			WarmBox = nullptr;
		}
	}
	UpdateReadouts(InDeltaTime);
	UpdateBanner(InDeltaTime);
	UpdateTags(InDeltaTime);
	UpdateFeedback(InDeltaTime);
}

void UUMDHUDWidget::UpdateReadouts(float Dt)
{
	const IUMDMatchInfo* M = Match();
	if (!M) { return; }
	const EUMDState State = M->UMD_GetState();
	const bool bEnd = State == EUMDState::Victory || State == EUMDState::Defeat;
	const float Corner = bEnd ? FMath::Max(0.0f, 1.0f - StateAge / Style->FadeSeconds) : 1.0f;

	// Relief timer: calm, accent in the last 10 s (relief is close).
	const float Left = M->UMD_GetTimeLeft();
	TimerText->SetText(Clock(Left));
	if (DawnSun && M->UMD_GetConfig())
	{
		const float P = FMath::Clamp(1.0f - Left / FMath::Max(M->UMD_GetConfig()->RoundSeconds, 1.0f), 0.0f, 1.0f);
		DawnSun->SetRenderTranslation(FVector2D(P * (Style->HorizonWidth - Style->SunSize), Style->SunSize * 0.45f - Style->SunRise * P)); // half-set at first, clear of the horizon at relief
		DawnSun->SetRenderOpacity(0.55f + 0.45f * P);
	}
	TimerText->SetColorAndOpacity(FSlateColor(State == EUMDState::Active && Left <= 10.0f ? Style->Accent : Style->Text));
	TopLeftBox->SetRenderOpacity(Corner);
	const bool bObjective = State == EUMDState::Active && StateAge > Style->ObjectiveBannerSeconds - 2.0f;
	ObjectiveLine->SetRenderOpacity(FMath::FInterpTo(ObjectiveLine->GetRenderOpacity(), bObjective ? 1.0f : 0.0f, Dt, 6.0f));

	// Walls: one segment per wall that may still fall; lost ones turn red and shrink.
	const int32 Lost = M->UMD_GetWallsLost();
	for (int32 i = 0; i < WallSegments.Num(); ++i)
	{
		const bool bGone = i >= WallSegments.Num() - Lost;
		// A fallen wall turns red and slumps (its battlement drops and leans).
		WallSegments[i]->SetColorAndOpacity(bGone ? A(Style->Danger, 0.85f) : Style->Text);
		WallSegments[i]->SetRenderTranslation(FVector2D(0.0f, bGone ? 5.0f : 0.0f));
		WallSegments[i]->SetRenderTransformAngle(bGone ? -12.0f : 0.0f);
	}
	const bool bKeep = M->UMD_IsKeepStanding();
	KeepText->SetText(bKeep ? LOCTEXT("KeepStanding", "KEEP STANDS") : LOCTEXT("KeepFallen", "KEEP FALLEN"));
	KeepText->SetColorAndOpacity(FSlateColor(bKeep ? Style->TextDim : Style->Danger));
	TopRightBox->SetRenderOpacity(Corner);
	TopRightBox->SetRenderScale(FVector2D(1.0f + 0.08f * WallPop));
	WallPop = FMath::Max(0.0f, WallPop - Dt * 2.5f);

	// Bowls in hand.
	const APawn* Pawn = GetOwningPlayer() ? GetOwningPlayer()->GetPawn() : nullptr;
	const IUMDDefenderControls* Def = Pawn ? Cast<IUMDDefenderControls>(Pawn) : nullptr;
	const int32 InHand = Def ? Def->UMD_GetBowlsInHand() : 0;
	for (int32 i = 0; i < BowlPips.Num(); ++i)
	{
		const bool bHeld = i < InHand;
		// In hand: a full water bowl in the water colour; set down: a faint outline of one.
		BowlPips[i]->SetColorAndOpacity(bHeld ? Style->Accent : Style->Track);
	}
	BowlBox->SetRenderOpacity(Corner);

	// Legend: quiet, dims after a while, rows light on input.
	if (!LegendBox)
	{
		return; // FactoryKit legend in use
	}
	const float LegendAlpha = SinceInput > Style->LegendDimAfter ? 0.5f : 1.0f;
	LegendBox->SetRenderOpacity(FMath::FInterpTo(LegendBox->GetRenderOpacity(), LegendAlpha * (bEnd ? 0.0f : 1.0f), Dt, 4.0f));
	for (FLegendRow& R : Legend)
	{
		R.Lit = FMath::Max(0.0f, R.Lit - Dt / FMath::Max(Style->KeyHighlightSeconds, 0.05f));
		R.Key->SetColorAndOpacity(FSlateColor(FMath::Lerp(Style->Text, Style->Accent, R.Lit)));
		R.Label->SetColorAndOpacity(FSlateColor(FMath::Lerp(Style->TextDim, Style->Text, R.Lit)));
	}
}

void UUMDHUDWidget::UpdateBanner(float Dt)
{
	const IUMDMatchInfo* M = Match();
	if (!M) { return; }
	float Opacity = 0.0f;
	float Slide = 0.0f;
	float Scale = 1.0f;
	switch (M->UMD_GetState())
	{
	case EUMDState::Ready:
	{
		const float Remaining = M->UMD_GetCountdownRemaining();
		BannerRule->SetColorAndOpacity(Style->Accent);
		if (Remaining > 3.0f)
		{
			BannerTitle->SetText(LOCTEXT("ObjectiveTitle", "Hold the Castle"));
			BannerSub->SetText(LOCTEXT("ObjectiveSub", "Sappers are tunnelling under the walls. Find them with bowls of water until relief comes."));
			BannerTitle->SetColorAndOpacity(FSlateColor(Style->Text));
			Slide = 16.0f * FMath::Square(FMath::Max(0.0f, 1.0f - StateAge / Style->FadeSeconds));
		}
		else
		{
			const float FracPart = Remaining - FMath::FloorToFloat(Remaining);
			BannerTitle->SetText(FText::AsNumber(FMath::Max(1, FMath::CeilToInt(Remaining))));
			BannerTitle->SetColorAndOpacity(FSlateColor(Style->Accent));
			Scale = 1.3f + 0.35f * FracPart * FracPart * FracPart;
		}
		Opacity = FMath::Clamp(StateAge / Style->FadeSeconds, 0.0f, 1.0f);
		break;
	}
	case EUMDState::Active:
		if (BannerTime < BannerDuration)
		{
			BannerTime += Dt;
			Opacity = FMath::Clamp(BannerTime / 0.15f, 0.0f, 1.0f) * FMath::Clamp((BannerDuration - BannerTime) / 0.25f, 0.0f, 1.0f);
			Slide = 14.0f * FMath::Square(FMath::Max(0.0f, 1.0f - BannerTime / Style->FadeSeconds));
		}
		break;
	default:
		break;
	}
	BannerTitle->SetRenderScale(FVector2D(Scale));
	BannerBox->SetRenderOpacity(Opacity);
	BannerBox->SetRenderTranslation(FVector2D(0.0f, Slide));
	for (UImage* S : BannerBand) { S->SetRenderOpacity(Opacity); }

	// Prompt: waits while a banner is up, then fades in and out.
	float PromptAlpha = 0.0f;
	if (PromptTime < PromptDuration)
	{
		if (Opacity < 0.05f) { PromptTime += Dt; }
		PromptAlpha = FMath::Clamp(PromptTime / Style->FadeSeconds, 0.0f, 1.0f) * FMath::Clamp((PromptDuration - PromptTime) / 0.3f, 0.0f, 1.0f);
	}
	if (Opacity > 0.05f) { PromptAlpha = 0.0f; }
	PromptText->SetRenderOpacity(PromptAlpha);

	// End screen.
	const bool bEnd = M->UMD_GetState() == EUMDState::Victory || M->UMD_GetState() == EUMDState::Defeat;
	const float EndAlpha = bEnd ? FMath::Clamp((StateAge - 0.6f) / 0.35f, 0.0f, 1.0f) : 0.0f;
	EndBox->SetRenderOpacity(EndAlpha);
	EndBox->SetRenderTranslation(FVector2D(0.0f, 18.0f * (1.0f - EndAlpha) * (1.0f - EndAlpha)));
	EndPrompt->SetRenderOpacity(0.65f + 0.35f * FMath::Abs(FMath::Sin(StateAge * 2.0f)));
	// Victory keeps the sunrise visible behind the text; defeat dims harder (the ending camera tells the story).
	const float DimPeak = (M && M->UMD_GetState() == EUMDState::Victory) ? Style->VictoryDim : Style->DefeatDim;
	DimImage->SetRenderOpacity(bEnd ? DimPeak * FMath::Clamp((StateAge - 0.3f) / 0.5f, 0.0f, 1.0f) : 0.0f);
}

bool UUMDHUDWidget::PinTag(const FTag& Tag, const FVector& World, float Opacity, float RaisePx)
{
	APlayerController* PC = GetOwningPlayer();
	FVector2D Screen;
	if (!PC || Opacity <= 0.01f || !UGameplayStatics::ProjectWorldToScreen(PC, World, Screen, false))
	{
		Tag.Box->SetRenderOpacity(0.0f);
		return false;
	}
	const float Scale = FMath::Max(UWidgetLayoutLibrary::GetViewportScale(this), KINDA_SMALL_NUMBER);
	if (UCanvasPanelSlot* S = Cast<UCanvasPanelSlot>(Tag.Box->Slot))
	{
		S->SetPosition(Screen / Scale - FVector2D(0.0f, 10.0f + RaisePx));
	}
	Tag.Box->SetRenderOpacity(Opacity);
	return true;
}

void UUMDHUDWidget::UpdateTags(float Dt)
{
	IUMDMatchInfo* M = Match();
	if (!M) { return; }
	const bool bPlay = M->UMD_GetState() == EUMDState::Active;

	// UNDERMINED over a structure whose supports are burning (the threat, in danger red).
	TArray<AActor*> Structures;
	M->UMD_GetStructures(Structures);
	TSet<FName> Seen;
	for (AActor* S : Structures)
	{
		const IUMDUndermineable* U = Cast<IUMDUndermineable>(S);
		if (!U) { continue; }
		FTag* Tag = StructureTags.Find(U->UMD_GetStructureId());
		if (!Tag) { continue; }
		Seen.Add(U->UMD_GetStructureId());
		const bool bShow = bPlay && U->UMD_IsWarned() && U->UMD_IsStanding();
		Tag->Text->SetText(LOCTEXT("Undermined", "UNDERMINED"));
		Tag->Text->SetColorAndOpacity(FSlateColor(Style->Text));
		const float Pulse = 0.75f + 0.25f * FMath::Sin(StateAge * 6.0f);
		PinTag(*Tag, U->UMD_GetTagPoint(), bShow ? Pulse : 0.0f);
	}

	// Contextual: lift prompt over the bowl in reach; dig progress over the defender.
	const APawn* Pawn = GetOwningPlayer() ? GetOwningPlayer()->GetPawn() : nullptr;
	const IUMDDefenderControls* Def = Pawn ? Cast<IUMDDefenderControls>(Pawn) : nullptr;
	AActor* Reach = (Def && bPlay && !Def->UMD_IsBusy()) ? Def->UMD_GetBowlInReach() : nullptr;
	LiftTag.Text->SetText(LOCTEXT("LiftTag", "E   LIFT"));
	PinTag(LiftTag, Reach ? Reach->GetActorLocation() + FVector(0, 0, 70) : FVector::ZeroVector, Reach ? 0.9f : 0.0f);
	if (Def && Def->UMD_IsDigging())
	{
		const float P = Def->UMD_GetDigProgress();
		DigTag.Text->SetText(LOCTEXT("DigTag", "DIGGING"));
		SetSize(DigTag.Rule, FVector2D(FMath::Max(2.0f, 70.0f * P), 2.0f));
		PinTag(DigTag, Pawn->GetActorLocation() + FVector(0, 0, 150), 0.95f);
	}
	else
	{
		DigTag.Box->SetRenderOpacity(0.0f);
	}

	// Popups float up and fade.
	for (FPopup& P : Popups)
	{
		if (!P.bUsed) { continue; }
		P.Age += Dt;
		if (P.Age > 1.6f) { P.bUsed = false; P.Tag.Box->SetRenderOpacity(0.0f); continue; }
		const float E = 1.0f - FMath::Square(1.0f - FMath::Clamp(P.Age / 1.6f, 0.0f, 1.0f));
		PinTag(P.Tag, P.Location, 1.0f - FMath::Clamp((P.Age - 1.0f) / 0.6f, 0.0f, 1.0f), 46.0f * E);
		P.Tag.Box->SetRenderScale(FVector2D(1.0f + 0.35f * (1.0f - E)));
	}
}

void UUMDHUDWidget::UpdateFeedback(float Dt)
{
	const IUMDMatchInfo* M = Match();
	Vignette = FMath::Max(0.0f, Vignette - Dt * 1.6f);
	float V = Vignette;
	if (M && M->UMD_GetState() == EUMDState::Defeat)
	{
		V = FMath::Max(V, 0.3f + 0.15f * FMath::Abs(FMath::Sin(StateAge * 2.5f)));
	}
	for (UImage* I : VignetteImages) { I->SetRenderOpacity(V); }
}

#undef LOCTEXT_NAMESPACE
