// Undermined - round data asset defaults (the shipped DA_UMD_Round is created from these and can be edited).

#include "Core/UMDRoundConfig.h"

UUMDRoundConfig::UUMDRoundConfig()
{
	auto Row = [this](float T, const TCHAR* Target, FVector2D Entry, FVector2D Anchor, float Bend, float Speed = 1.0f)
	{
		FUMDTunnelRow R;
		R.StartTime = T;
		R.Target = FName(Target);
		R.EntryM = Entry;
		R.AnchorM = Anchor;
		R.BendM = Bend;
		R.SpeedScale = Speed;
		Tunnels.Add(R);
	};
	// The first team is clean and strong (teaches the rings). The keep is hit three times. Two teams converge on the
	// north-east tower around 45 s. Late teams are deeper (after cave-ins) and faint.
	Row(0.0f,  TEXT("WallE"),   FVector2D(6.0f, -25.5f),  FVector2D(20.4f, 3.0f),   3.0f);
	Row(12.0f, TEXT("Keep"),    FVector2D(-25.5f, -12.0f), FVector2D(-8.6f, 9.5f),  -2.5f);
	Row(20.0f, TEXT("TowerSW"), FVector2D(14.0f, -25.5f), FVector2D(-18.6f, -18.6f), 4.0f);
	Row(28.0f, TEXT("Keep"),    FVector2D(25.5f, -14.0f), FVector2D(8.6f, 10.0f),   3.0f);
	Row(36.0f, TEXT("TowerNE"), FVector2D(25.5f, -6.0f),  FVector2D(18.6f, 18.6f),  -3.0f);
	Row(39.0f, TEXT("TowerNE"), FVector2D(-8.0f, 25.5f),  FVector2D(18.6f, 18.6f),   2.0f);
	Row(46.0f, TEXT("WallW"),   FVector2D(-12.0f, -25.5f), FVector2D(-20.4f, 6.0f), -2.0f, 1.15f);
	Row(52.0f, TEXT("Keep"),    FVector2D(9.0f, -25.5f),  FVector2D(0.0f, 2.2f),     2.5f, 1.25f);

	BotBowlSpotsM = { FVector2D(-6.0f, -10.0f), FVector2D(6.0f, -10.0f), FVector2D(11.0f, 0.0f), FVector2D(0.0f, -3.0f), FVector2D(-11.0f, 0.0f) };
}
