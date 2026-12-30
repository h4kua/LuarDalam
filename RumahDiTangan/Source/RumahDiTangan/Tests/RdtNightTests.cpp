#include "Misc/AutomationTest.h"
#include "RdtNightRules.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtBridgeTest, "Rdt.Malam.Jembatan", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FRdtBridgeTest::RunTest(const FString&)
{
	// Lompatan Kirana sambil lari sekitar 236 cm. Celahnya harus di bawah 80 persennya, dan tidak pernah ada dua yang bersebelahan.
	for (int32 Plank = 0; Plank < FBridgeSim::Count; ++Plank)
	{
		const bool bHole = FBridgeSim::IsGone(Plank) || FBridgeSim::IsRotten(Plank), bNext = FBridgeSim::IsGone(Plank + 1) || FBridgeSim::IsRotten(Plank + 1);
		TestFalse(TEXT("celah tidak bersebelahan"), bHole && bNext);
		TestTrue(TEXT("landai"), FMath::Abs(FBridgeSim::GetSlope(Plank)) < 9.0);
		TestEqual(TEXT("ruas dari letaknya"), FBridgeSim::GetPlank(FBridgeSim::GetRest(Plank).X), Plank);
	}
	TestTrue(TEXT("celah bisa dilompati"), FBridgeSim::Long < 236.0 * 0.8);
	TestFalse(TEXT("kedua ujungnya utuh"), FBridgeSim::IsGone(0) || FBridgeSim::IsGone(FBridgeSim::Count - 1));

	FBridgeSim Sim;
	const FVector Rotten = FBridgeSim::GetRest(26), Sound = FBridgeSim::GetRest(27);
	Sim.Advance(0.1, Sound, 300.0, true);
	TestEqual(TEXT("ruas aman"), Sim.Safe, 27);
	Sim.Advance(0.3, Rotten, 300.0, true);
	TestTrue(TEXT("masih menahan sebentar"), Sim.IsSolid(26) && Sim.Cracks == 1);
	TestEqual(TEXT("papan lapuk bukan tempat aman"), Sim.Safe, 27);
	Sim.Advance(0.4, Rotten, 0.0, false);
	TestTrue(TEXT("tetap lepas walaupun sudah dilompati"), !Sim.IsSolid(26) && Sim.Drops == 1);

	FBridgeSim Slow;
	for (int32 Step = 0; Step < 50; ++Step)
	{
		Slow.Advance(0.1, FBridgeSim::GetRest(14), 0.0, true);
	}
	TestTrue(TEXT("berhenti lama tercatat"), Slow.Lingered());
	TestFalse(TEXT("yang jalan terus tidak"), Sim.Lingered());
	TestTrue(TEXT("ayunannya terbatas"), FMath::Abs(Slow.Swing) <= 9.0);
	Slow.bBroken = true;
	TestFalse(TEXT("sesudah putus tidak ada yang bisa diinjak"), Slow.IsSolid(3));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtRoofTest, "Rdt.Malam.Genteng", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FRdtRoofTest::RunTest(const FString&)
{
	TestTrue(TEXT("lerengnya masih bisa diinjak"), FRoofSim::GetPitch() < 44.0);
	FRoofSim Sim;
	TestFalse(TEXT("belum sampai"), Sim.Start(FVector::ZeroVector));
	for (int32 Index = 0; Index < FRoofSim::Count; ++Index)
	{
		const FVector Leak = FRoofSim::GetLeak(Index);
		TestTrue(TEXT("bocorannya di atas genteng"), FMath::Abs(Leak.X - FRoofSim::MidX) < FRoofSim::HalfX - 40.0 && FMath::Abs(Leak.Y) < FRoofSim::HalfY - 60.0);
		TestTrue(TEXT("mulai menambal"), Sim.Start(Leak));
		TestFalse(TEXT("tidak bisa dua kali"), Sim.Start(Leak));
		TestFalse(TEXT("belum selesai"), Sim.Advance(0.5));
		TestTrue(TEXT("selesai"), Sim.Advance(0.6));
	}
	TestTrue(TEXT("semuanya tertambal"), Sim.IsDone());
	return true;
}

#endif
