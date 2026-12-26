#include "Misc/AutomationTest.h"
#include "RdtMend.h"
#include "RdtRiver.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	constexpr EAutomationTestFlags RiverFlags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtDriftTest, "Rdt.Sungai.HanyutTidakBeku", RiverFlags)
bool FRdtDriftTest::RunTest(const FString&)
{
	const double Water = RdtMend::Water;
	double Ends[3];
	int32 Which = 0;
	for (const double Fps : {24.0, 60.0, 144.0})
	{
		FRiverDrift Drift;
		Drift.Enter(FVector(1500.0, -2000.0, Water + 80.0), FVector(0.0, 300.0, -900.0));
		int32 Pops = 0;
		double Lowest = 1e9, Slowest = 1e9, LogX = 1350.0;
		for (double Time = 0.0; Time < 4.0; Time += 1.0 / Fps)
		{
			const FVector Was = Drift.Pos;
			LogX -= 20.0 / Fps;
			Pops += Drift.Step(1.0 / Fps, Water, 78.0, LogX);
			Lowest = FMath::Min(Lowest, Drift.Pos.Z);
			Slowest = Time > 0.1 ? FMath::Min(Slowest, FVector::Dist(Was, Drift.Pos) * Fps) : Slowest;
			TestTrue(TEXT("tidak melompat antarbingkai"), FVector::Dist(Was, Drift.Pos) * Fps < 800.0);
			TestTrue(TEXT("tetap di dalam tepi sungai"), FMath::Abs(Drift.Pos.Y + 2000.0) < 186.0);
			TestTrue(TEXT("tidak menembus batang hanyut"), Time < 1.5 || FMath::Abs(Drift.Pos.X - LogX) > 130.0 || FMath::Abs(Drift.Pos.Y + 2000.0) > 60.0);
		}
		TestTrue(TEXT("sempat menyelam"), Lowest < Water - 70.0);
		TestTrue(TEXT("muncul lagi sekali"), Pops >= 1 && Pops <= 2);
		TestTrue(TEXT("tidak pernah berhenti bergerak"), Slowest > 5.0);
		TestTrue(TEXT("akhirnya mengapung"), FMath::Abs(Drift.Pos.Z - Water + FRiverDrift::Float) < 12.0);
		TestTrue(TEXT("terbawa arus"), Drift.Pos.X < 1380.0);
		Ends[Which++] = Drift.Pos.X;
	}
	TestTrue(TEXT("sama di komputer cepat maupun lambat"), FMath::Abs(Ends[0] - Ends[2]) < 25.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtThrowBackTest, "Rdt.Sungai.LemparanSampaiTujuan", RiverFlags)
bool FRdtThrowBackTest::RunTest(const FString&)
{
	const FVector From(1200.0, -2050.0, RdtMend::Water - 12.0);
	for (const FVector& To : {FVector(1340.0, -1500.0, RdtMend::Base + 96.0), FVector(1150.0, -2900.0, 260.0)})
	{
		TestTrue(TEXT("berangkat dari tempatnya"), RdtRiver::GetLeap(From, To, 0.0, 0.0, 140.0).Equals(From, 0.1));
		TestTrue(TEXT("mendarat di pijakannya"), RdtRiver::GetLeap(From, To, 1.0, 0.0, 140.0).Equals(To, 0.1));
		double Peak = -1e9;
		for (double Share = 0.0; Share < 1.0; Share += 0.02)
		{
			const FVector Spot = RdtRiver::GetLeap(From, To, Share, 0.0, 140.0);
			Peak = FMath::Max(Peak, Spot.Z);
			// Sesudah melewati muka tebing, kakinya harus sudah di atas bibirnya.
			TestTrue(TEXT("tidak menembus tebing"), To.Y > -2800.0 || Spot.Y > -2770.0 || Spot.Z - 96.0 > 158.0);
		}
		TestTrue(TEXT("melambung di atas tujuannya"), Peak > To.Z + 60.0);
	}
	const FVector Hole(40.0, 0.0, -160.0), Floor(290.0, 60.0, 100.0);
	for (double Share = 0.0; Share < 1.0; Share += 0.02)
	{
		const FVector Spot = RdtRiver::GetLeap(Hole, Floor, Share, 0.42, 90.0);
		TestTrue(TEXT("tidak menembus lantai di bibir lubang"), Spot.X < 178.0 || Spot.Z > 90.0);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtFishTest, "Rdt.Sungai.IkanMenjemput", RiverFlags)
bool FRdtFishTest::RunTest(const FString&)
{
	FFishSim Fish;
	const double Water = RdtMend::Water;
	Fish.Pos = FVector(1335.0, -1872.0, Water - 15.0);
	double Time = 0.0;
	for (; Time < 30.0; Time += 1.0 / 60.0)
	{
		Fish.Step(1.0 / 60.0, Time, Water, {});
		TestTrue(TEXT("tetap di dalam air dan sungainya"), Fish.Pos.Z < Water && FMath::Abs(Fish.Pos.Y + 2000.0) < 200.0 && Fish.Pos.X > 900.0 && Fish.Pos.X < 1760.0);
	}
	const FVector Prey(1000.0, -1900.0, Water - 12.0);
	for (int32 Tick = 0; Tick < 132; ++Tick, Time += 1.0 / 60.0)
	{
		Fish.Step(1.0 / 60.0, Time, Water, Prey);
	}
	TestTrue(TEXT("sampai di bawah Damar sebelum layarnya tertutup"), FVector::Dist2D(Fish.Pos, Prey) < 110.0);
	Fish.Toss(Prey, Water);
	double Peak = -1e9;
	for (int32 Tick = 0; Tick < 80; ++Tick, Time += 1.0 / 60.0)
	{
		Fish.Step(1.0 / 60.0, Time, Water, {});
		Peak = FMath::Max(Peak, Fish.Pos.Z);
	}
	TestTrue(TEXT("melompat keluar air lalu masuk lagi"), Peak > Water + 90.0 && Fish.Pos.Z < Water && !Fish.IsJumping());
	return true;
}

#endif
