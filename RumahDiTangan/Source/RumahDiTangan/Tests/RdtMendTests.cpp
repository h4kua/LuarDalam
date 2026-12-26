#include "Misc/AutomationTest.h"
#include "RdtMend.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	constexpr EAutomationTestFlags MendFlags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	void RunMend(FMendSim& Sim, double Seconds, double Fps = 60.0)
	{
		for (double Time = 0.0; Time < Seconds; Time += 1.0 / Fps)
		{
			Sim.Advance(1.0 / Fps);
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtCrowTest, "Rdt.Kincir.GagakTergodaCahaya", MendFlags)
bool FRdtCrowTest::RunTest(const FString&)
{
	FMendSim Sim;
	Sim.HitRope();
	TestTrue(TEXT("batu pertama ditangkap gagak"), Sim.RopeTime < 0.0 && Sim.Events.Contains(EMendEvent::CrowCatches));
	Sim.Light = RdtMend::Nest + FVector(0.0, 60.0, -300.0);
	RunMend(Sim, 1.0);
	Sim.Light = FVector(2480.0, -1380.0, RdtMend::Base);
	RunMend(Sim, 3.0);
	TestFalse(TEXT("gagak meninggalkan tali"), Sim.IsGuarding());
	Sim.HitRope();
	TestTrue(TEXT("tembakan pertama hanya merobek talinya"), Sim.RopeTime < 0.0 && Sim.Events.Contains(EMendEvent::RopeFrays));
	RunMend(Sim, 1.7);
	TestTrue(TEXT("gagak curiga dan pulang menjaga"), Sim.IsGuarding());
	Sim.Light = RdtMend::Nest + FVector(0.0, 60.0, -300.0);
	RunMend(Sim, 1.0);
	Sim.Light = FVector(2480.0, -1380.0, RdtMend::Base);
	RunMend(Sim, 3.0);
	Sim.HitRope();
	RunMend(Sim, 1.0);
	TestTrue(TEXT("bilah jatuh ke tanah"), Sim.HasBladeLanded() && Sim.Events.Contains(EMendEvent::BladeLands));

	FMendSim Dark;
	Dark.Light = Sim.Light;
	RunMend(Dark, 3.0);
	Dark.Light.Reset();
	RunMend(Dark, 6.0);
	TestTrue(TEXT("tanpa cahaya gagaknya pulang"), Dark.IsGuarding() && Dark.Crow == FMendSim::ECrow::Nest);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtBudTest, "Rdt.Kincir.TerataiMekarLaluMenutup", MendFlags)
bool FRdtBudTest::RunTest(const FString&)
{
	for (const double Fps : {30.0, 60.0, 144.0})
	{
		FMendSim Sim;
		Sim.Light = FVector(RdtMend::BudSpots[1], RdtMend::Water);
		RunMend(Sim, 1.0, Fps);
		TestTrue(TEXT("yang disinari mekar"), Sim.Buds[1].bOpen);
		TestFalse(TEXT("tetangganya tidak ikut mekar"), Sim.Buds[0].bOpen || Sim.Buds[2].bOpen);
		Sim.Light.Reset();
		RunMend(Sim, FMendSim::OpenTime - 1.0, Fps);
		TestTrue(TEXT("masih mekar sebelum waktunya"), Sim.Buds[1].bOpen);
		RunMend(Sim, 1.5, Fps);
		TestFalse(TEXT("menutup lagi"), Sim.Buds[1].bOpen);
		TestFalse(TEXT("kuncup di pulau tetap tertutup tanpa cahaya"), Sim.Cradle.bOpen);
		Sim.Light = RdtMend::Cradle;
		RunMend(Sim, 1.0, Fps);
		TestTrue(TEXT("disinari, kuncup di pulau mekar"), Sim.Cradle.bOpen);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtPetalLightTest, "Rdt.Kincir.CahayaKeKelopak", MendFlags)
bool FRdtPetalLightTest::RunTest(const FString&)
{
	for (int32 Index = 0; Index <= RdtMend::Buds; ++Index)
	{
		const FVector Foot = FMendSim::GetBudSpot(Index);
		auto Shine = [&](double Height, double Aside)
		{
			// Lewat di atas dasar kuncup lalu jatuh jauh di belakang, di permukaan air.
			const FVector Way = (Foot + FVector(Aside, 0.0, Height) - RdtMend::Eye).GetSafeNormal();
			return FMendSim::SettleLight(RdtMend::Eye + Way * ((RdtMend::Water - RdtMend::Eye.Z) / Way.Z));
		};
		for (double Height = 0.0; Height < 80.0; Height += 5.0)
		{
			const FVector Spot = Shine(Height, 0.0);
			const double Off = FVector::Dist2D(Spot, Foot);
			TestTrue(FString::Printf(TEXT("Kuncup %d kena cahaya di ketinggian %.0f cm"), Index, Height), Off < FMendSim::LightReach);
			for (int32 Other = 0; Other <= RdtMend::Buds; ++Other)
			{
				TestTrue(FString::Printf(TEXT("Cahaya untuk kuncup %d tidak direbut kuncup %d"), Index, Other), FVector::Dist2D(Spot, FMendSim::GetBudSpot(Other)) >= Off);
			}
		}
		TestTrue(FString::Printf(TEXT("Cahaya jauh di atas kuncup %d tidak dihitung"), Index), FVector::Dist2D(Shine(170.0, 0.0), Foot) >= FMendSim::LightReach);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtLogTest, "Rdt.Kincir.BatangBolakBalik", MendFlags)
bool FRdtLogTest::RunTest(const FString&)
{
	double Fastest = 0.0, Low = 1.0e6, High = -1.0e6;
	for (double Time = 0.0; Time < 40.0; Time += 1.0 / 60.0)
	{
		const double X = FMendSim::LogAt(Time);
		Fastest = FMath::Max(Fastest, FMath::Abs(FMendSim::LogAt(Time + 1.0 / 60.0) - X) * 60.0);
		Low = FMath::Min(Low, X);
		High = FMath::Max(High, X);
	}
	TestTrue(TEXT("sampai di kedua ujung"), FMath::IsNearlyEqual(Low, RdtMend::LogTo, 1.0) && FMath::IsNearlyEqual(High, RdtMend::LogFrom, 1.0));
	TestTrue(TEXT("tidak pernah meloncat dan masih terkejar"), Fastest < 200.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtLeapTest, "Rdt.Kincir.LompatanDibantu", MendFlags)
bool FRdtLeapTest::RunTest(const FString&)
{
	const FVector Pad(0.0, 260.0, 0.0);
	auto Land = [&Pad](double Speed, double Side)
	{
		FVector Feet(Side, 0.0, 20.0), Velocity(0.0, Speed, 465.0);
		while (Feet.Z > 0.0 || Velocity.Z > 0.0)
		{
			if (const TOptional<FVector2D> Steer = RdtMend::SteerJump(Feet, Velocity, 980.0, {RdtMend::FLanding{Pad}}))
			{
				Velocity += FVector(Steer->GetClampedToMaxSize(1300.0 / 60.0), 0.0);
			}
			Velocity.Z -= 980.0 / 60.0;
			Feet += Velocity / 60.0;
		}
		return FVector2D::Distance(FVector2D(Feet), FVector2D(Pad));
	};
	TestTrue(TEXT("lari penuh tidak kebablasan"), Land(440.0, 0.0) < 20.0);
	TestTrue(TEXT("sedikit miring tetap sampai"), Land(330.0, 60.0) < 20.0);
	TestTrue(TEXT("menjauh tidak ditarik balik"), Land(-300.0, 0.0) > 400.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtChestTest, "Rdt.Kincir.PetiTurunSekali", MendFlags)
bool FRdtChestTest::RunTest(const FString&)
{
	FMendSim Sim;
	RunMend(Sim, 5.0);
	TestFalse(TEXT("peti tidak turun sendiri"), Sim.HasChestLanded());
	Sim.HitVane();
	Sim.HitVane();
	RunMend(Sim, 2.0);
	int32 Landings = 0;
	for (const EMendEvent Event : Sim.Events)
	{
		Landings += Event == EMendEvent::ChestLands;
	}
	TestTrue(TEXT("mendarat tepat sekali di lantai"), Landings == 1 && Sim.GetChestHeight() == 0.0);
	return true;
}

#endif
