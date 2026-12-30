#include "Misc/AutomationTest.h"
#include "RdtTitipRules.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	constexpr EAutomationTestFlags TitipFlags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	FTitipSim Loaded(int32 Thing)
	{
		FTitipSim Sim;
		Sim.Now = Thing;
		Sim.PushPlank();
		Sim.Take();
		Sim.Put();
		return Sim;
	}

	void RunTitip(FTitipSim& Sim, const FTitipInput& Now, double Seconds, double Fps = 60.0)
	{
		for (double Time = 0.0; Time < Seconds; Time += 1.0 / Fps)
		{
			Sim.Advance(1.0 / Fps, Now);
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtTitipSlideTest, "Rdt.Titip.Papan", TitipFlags)
bool FRdtTitipSlideTest::RunTest(const FString&)
{
	FTitipSim Early;
	TestFalse(TEXT("tidak bisa menaruh barang sebelum mengambilnya"), Early.Put());
	Early.Take();
	TestFalse(TEXT("tidak bisa menaruh barang sebelum papannya keluar"), Early.Put());

	FTitipSim Sim = Loaded(FTitipSim::Rantang);
	FTitipInput Now;
	RunTitip(Sim, Now, 2.0);
	TestTrue(TEXT("rumahnya rata, rantangnya diam"), Sim.X == RdtTitip::From && Sim.Where == ETitip::Plank);
	Now.Tilt = 21.0;
	Now.bHold = true;
	RunTitip(Sim, Now, 2.0);
	TestTrue(TEXT("ditahan Kirana, rantangnya tidak meluncur"), Sim.X == RdtTitip::From);
	Now.bHold = false;
	Now.bAim = true;
	RunTitip(Sim, Now, 0.2);
	const double Guess = Sim.GetExit(Now.Tilt);
	RunTitip(Sim, Now, 3.0);
	TestEqual(TEXT("dilepas, rantangnya sampai"), Sim.Where, ETitip::Home);
	TestTrue(TEXT("ramalan laju lepasnya cocok dengan yang terjadi"), FMath::Abs(Sim.ExitSpeed - Guess) < 12.0);
	TestTrue(TEXT("sudah besar di rumah pemiliknya"), Sim.GetGrow() > 0.97 && Sim.GetGrow() < 1.03);

	FTitipSim Steep = Loaded(FTitipSim::Rantang);
	Now.Tilt = 35.0;
	bool bToppled = false;
	for (int32 Index = 0; Index < 240 && !bToppled; ++Index)
	{
		Steep.Advance(1.0 / 60.0, Now);
		bToppled = Steep.Events.Contains(ETitipEvent::Topples);
	}
	TestTrue(TEXT("terlalu miring, rantangnya hampir tumpah"), bToppled && Steep.Where == ETitip::Plank && Steep.X == RdtTitip::From);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtTitipThrowTest, "Rdt.Titip.Lemparan", TitipFlags)
bool FRdtTitipThrowTest::RunTest(const FString&)
{
	// Damar berdiri di jalan, sasarannya 150 sampai 240 cm di samping kanannya. Ujung papannya 40 cm dari badannya.
	FTitipSim Far = Loaded(FTitipSim::Kentongan);
	const double Most = 40.0 + FTitipSim::GetReach(Far.GetExit(35.0), 34.0);
	TestTrue(TEXT("lemparan penuh sampai ke tikar pos ronda"), Most > 200.0 && Most < 280.0);
	const double Soft = 40.0 + FTitipSim::GetReach(Far.GetExit(10.0), 34.0);
	TestTrue(TEXT("miring sedikit, jatuhnya jauh lebih dekat"), Soft < Most - 90.0);
	FTitipSim Food = Loaded(FTitipSim::Rantang);
	const double Bench = 40.0 + FTitipSim::GetReach(Food.GetExit(21.0), 64.0);
	TestTrue(TEXT("rantangnya sampai ke bangku dari jalan depan warung"), Bench > 90.0 && Bench < 175.0);

	// Meleset selalu kembali ke papan, berapa kali pun.
	FTitipInput Now;
	Now.Tilt = 25.0;
	for (int32 Index = 0; Index < 3; ++Index)
	{
		RunTitip(Far, Now, 1.6);
	}
	RunTitip(Far, FTitipInput(), 3.0);
	TestTrue(TEXT("yang meleset kembali ke papan"), Far.Where == ETitip::Plank && Far.Misses >= 1);
	for (const double Fps : {30.0, 144.0})
	{
		FTitipSim One = Loaded(FTitipSim::Kentongan);
		Now.Tilt = 30.0;
		while (One.Where == ETitip::Plank)
		{
			One.Advance(1.0 / Fps, Now);
		}
		TestTrue(TEXT("laju lepasnya sama di 30 dan 144 fps"), FMath::Abs(One.ExitSpeed - 375.0) < 26.0);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtTitipKiteTest, "Rdt.Titip.Layangan", TitipFlags)
bool FRdtTitipKiteTest::RunTest(const FString&)
{
	auto Pilot = [](FTitipSim& Sim, FTitipInput& Now, double Seconds, bool bSteers)
	{
		for (double Time = 0.0; Time < Seconds; Time += 1.0 / 60.0)
		{
			Now.Steer = bSteers ? FMath::Clamp(-(Sim.S + 0.7 * Sim.SV) / 12.0, -1.0, 1.0) : 0.0;
			Sim.Advance(1.0 / 60.0, Now);
			Now.bTug = Now.bJumped = false;
		}
	};
	FTitipSim Sim = Loaded(FTitipSim::Layangan);
	TestEqual(TEXT("layangan langsung terbang dari ujung papan"), Sim.Where, ETitip::Sky);
	FTitipInput Now;
	Pilot(Sim, Now, 20.0, true);
	TestTrue(TEXT("dikemudikan, layangannya tetap di angin yang bagus"), FMath::Abs(Sim.S) < FTitipSim::Good && Sim.Power > 0.95 && !Sim.Events.Contains(ETitipEvent::Stalls));

	// Sentak lalu lompat, dan lompat lalu sentak: dua-duanya jadi.
	for (const bool bTugFirst : {true, false})
	{
		Sim.Events.Reset();
		Now.bAir = !bTugFirst;
		(bTugFirst ? Now.bTug : Now.bJumped) = true;
		Pilot(Sim, Now, 0.2, true);
		Now.bAir = true;
		(bTugFirst ? Now.bJumped : Now.bTug) = true;
		Pilot(Sim, Now, 0.1, true);
		TestTrue(TEXT("sentakan dan lompatan barengan mengangkat Damar"), Sim.Events.Contains(ETitipEvent::Boosts));
		Now.bAir = false;
		Pilot(Sim, Now, 3.0, true);
	}
	Sim.Events.Reset();
	Now.bJumped = Now.bAir = true;
	Pilot(Sim, Now, 0.7, true);
	Now.bTug = true;
	Pilot(Sim, Now, 0.1, true);
	TestFalse(TEXT("terlambat menyentak tidak mengangkat siapa-siapa"), Sim.Events.Contains(ETitipEvent::Boosts));

	FTitipSim Alone = Loaded(FTitipSim::Layangan);
	Now = FTitipInput();
	Pilot(Alone, Now, 30.0, false);
	TestTrue(TEXT("dibiarkan, layangannya akhirnya menukik"), Alone.Events.Contains(ETitipEvent::Stalls));
	Now.Along = 1.0;
	Pilot(Alone, Now, 0.1, false);
	Now.Along = 0.2;
	Pilot(Alone, Now, 0.1, false);
	TestTrue(TEXT("layangannya hanya bisa membesar"), Alone.Grow == 1.0);
	Alone.GiveKite();
	Alone.Next();
	TestTrue(TEXT("sesudah layangan, semuanya pulang"), Alone.bDone);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtTitipPlaceTest, "Rdt.Titip.Tempat", TitipFlags)
bool FRdtTitipPlaceTest::RunTest(const FString&)
{
	using namespace RdtTitip;
	FVector2D Near;
	for (const FHome& One : Homes)
	{
		TestTrue(TEXT("tempat melemparnya ada di jalan"), OnLane(One.Stand, Near));
	}
	TestFalse(TEXT("halaman rumah warga bukan jalan"), OnLane(FVector2D(-1950.0, -420.0), Near));
	TestTrue(TEXT("didorong balik ke jalan terdekat"), OnLane(Near + (Near - FVector2D(-1950.0, -420.0)).GetSafeNormal() * 0.1, Near));

	// Lompatan sambil menjunjung rumah: 330 cm/dtk ke atas, 350 cm/dtk ke depan. Kapsulnya masih bertumpu 20 cm di tiap tepi.
	auto Range = [](double Fall) { return 350.0 * (330.0 + FMath::Sqrt(330.0 * 330.0 + 2.0 * 980.0 * Fall)) / 980.0 + 40.0; };
	auto Lifted = [](double Fall, double Wait)
	{
		const double High = 330.0 * Wait - 490.0 * Wait * Wait, G = 980.0 * FTitipSim::BoostWeight;
		return 350.0 * (Wait + (FTitipSim::BoostUp + FMath::Sqrt(FMath::Square(FTitipSim::BoostUp) + 2.0 * G * (Fall + High))) / G);
	};
	for (int32 Index = 0; Index + 1 < Banks; ++Index)
	{
		const double Gap = BankSpots[Index + 1].X0 - BankSpots[Index].X1, Fall = BankSpots[Index].Top - BankSpots[Index + 1].Top;
		if (Index < 2)
		{
			TestTrue(TEXT("celah pertama cukup dengan lompatan biasa"), Range(Fall) - 40.0 > Gap + 20.0);
			TestTrue(TEXT("dan bisa dilompati balik"), Range(-Fall) - 40.0 > Gap);
		}
		else
		{
			TestTrue(TEXT("celah besar mustahil tanpa bantuan Kirana"), Range(Fall) < Gap - 15.0);
			TestTrue(TEXT("dan pasti sampai kalau ditarik layangan"), Lifted(Fall, 0.0) > Gap + 15.0);
			// Tarikan yang telat dipelankan sampai 180 cm/dtk, lihat ARdtTitip::Boost.
			TestTrue(TEXT("tarikan yang terlambat tidak melewati pijakannya"), 350.0 * FTitipSim::Late + 180.0 * (Lifted(Fall, FTitipSim::Late) / 350.0 - FTitipSim::Late) < Gap + BankSpots[Index + 1].X1 - BankSpots[Index + 1].X0 + 25.0);
		}
		const TOptional<double> Wet = MudAt(FVector(BankSpots[Index].X1 + 90.0, BankY, 0.0));
		TestTrue(TEXT("di bawah celahnya selalu ada lumpur"), Wet.IsSet() && *Wet < BankSpots[Index + 1].Top - 30.0);
	}
	return true;
}

#endif
