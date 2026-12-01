// Undermined - automation test: a tunnel head is heard by three bowls, and the three true distances cross at the head.

#include "Misc/AutomationTest.h"
#include "Core/UMDRoundConfig.h"
#include "Gameplay/UMDTunnelDirector.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FUMDTremorTriangulationTest, "Undermined.Tremor.Triangulation", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FUMDTremorTriangulationTest::RunTest(const FString& Parameters)
{
	UUMDRoundConfig* Config = NewObject<UUMDRoundConfig>();
	Config->Tunnels.Reset();
	FUMDTunnelRow Row;
	Row.StartTime = 0.0f;
	Row.Target = TEXT("Keep");
	Row.EntryM = FVector2D(0.0f, -25.0f);
	Row.AnchorM = FVector2D(0.0f, 0.0f);
	Config->Tunnels.Add(Row);
	UUMDTunnelDirector* Director = NewObject<UUMDTunnelDirector>();
	Director->Init(Config, nullptr);
	Director->Advance(0.0f, 0.0f);
	Director->Advance(10.0f, 10.0f);

	TArray<FUMDTunnelInfo> Infos;
	Director->GetInfos(Infos);
	TestEqual(TEXT("one tunnel alive"), Infos.Num(), 1);
	if (Infos.Num() != 1)
	{
		return false;
	}
	const FVector Head = Infos[0].Head;
	const FVector Bowls[3] = { FVector(-600, -1500, 0), FVector(700, -1300, 0), FVector(0, -400, 0) };
	float Dist[3];
	for (int32 i = 0; i < 3; ++i)
	{
		int32 Id, Depth;
		const float S = Director->Sample(Bowls[i], Id, Dist[i], Depth);
		TestTrue(TEXT("bowl hears the head"), S > Config->HearThreshold);
		TestEqual(TEXT("depth 0 before any cave-in"), Depth, 0);
	}
	// Brute-force crossing of the three rings.
	float Best = BIG_NUMBER;
	FVector BestP = FVector::ZeroVector;
	for (float X = -2000.0f; X <= 2000.0f; X += 10.0f)
	{
		for (float Y = -2200.0f; Y <= 0.0f; Y += 10.0f)
		{
			float C = 0.0f;
			for (int32 i = 0; i < 3; ++i) { C += FMath::Square(FVector::Dist2D(FVector(X, Y, 0), Bowls[i]) - Dist[i]); }
			if (C < Best) { Best = C; BestP = FVector(X, Y, 0); }
		}
	}
	TestTrue(FString::Printf(TEXT("rings cross at the head (error %.0f)"), FVector::Dist2D(BestP, Head)), FVector::Dist2D(BestP, Head) < 20.0f);

	// A dig on the head caves the tunnel in and deepens the next team.
	FVector Cave;
	TestEqual(TEXT("dig on the head collapses it"), Director->TryCollapse(Head, Cave), 1);
	TestEqual(TEXT("depth level rises"), Director->GetDepthLevel(), 1);
	return true;
}

#endif
