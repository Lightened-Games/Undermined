// Undermined - HUD style defaults.

#include "UI/UMDHUDStyle.h"
#include "Engine/FontFace.h"
#include "Engine/Texture2D.h"

UUMDHUDStyle::UUMDHUDStyle()
{
	Text = FLinearColor(0.84f, 0.79f, 0.68f, 1.0f);       // #EDE6D6 (corners were hard to read; reviewer, 2026-11-11)
	TextDim = FLinearColor(0.84f, 0.79f, 0.68f, 0.85f);
	Accent = FLinearColor(0.62f, 0.79f, 0.89f, 1.0f);    // #CFE6F2 "water light" (D2, 2026-11-09)
	Danger = FLinearColor(0.69f, 0.06f, 0.04f, 1.0f);     // #D9473A
	Track = FLinearColor(0.84f, 0.79f, 0.68f, 0.22f);
	Scrim = FLinearColor(0.0f, 0.004f, 0.012f, 0.74f);
	LabelFace = TSoftObjectPtr<UFontFace>(FSoftObjectPath(TEXT("/Game/Undermined/UI/Fonts/FF_UMD_Grenze.FF_UMD_Grenze")));
	BodyFace = TSoftObjectPtr<UFontFace>(FSoftObjectPath(TEXT("/Game/Undermined/UI/Fonts/FF_UMD_Fell.FF_UMD_Fell")));
	BattlementIcon = TSoftObjectPtr<UTexture2D>(FSoftObjectPath(TEXT("/Game/Undermined/UI/T_UMD_IconBattlement.T_UMD_IconBattlement")));
	BowlIcon = TSoftObjectPtr<UTexture2D>(FSoftObjectPath(TEXT("/Game/Undermined/UI/T_UMD_IconBowl.T_UMD_IconBowl")));
	SunIcon = TSoftObjectPtr<UTexture2D>(FSoftObjectPath(TEXT("/Game/Undermined/UI/T_UMD_IconSun.T_UMD_IconSun")));
}
