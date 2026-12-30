#include "Misc/AutomationTest.h"
#include "RdtSpringRules.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	constexpr EAutomationTestFlags SpringFlags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	constexpr double Left = FSpringSim::Middle - 140.0, Right = FSpringSim::Middle + 140.0;

	FSpringSim Entered(bool bDocked = true)
	{
		FSpringSim Sim;
		Sim.bOpen = Sim.bInside = true;
		Sim.bDocked = bDocked;
		return Sim;
	}

	FSpringInput Stand(double Kirana, double DamarX = 0.0)
	{
		FSpringInput Now;
		Now.Kirana = Kirana;
		Now.Damar = FVector(DamarX, 70.0, 60.0);
		Now.bGround = true;
		return Now;
	}

	void RunSpring(FSpringSim& Sim, const FSpringInput& Now, double Seconds, double Fps = 60.0)
	{
		for (double Time = 0.0; Time < Seconds; Time += 1.0 / Fps)
		{
			Sim.Advance(1.0 / Fps, Now);
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtSpringTrolleyTest, "Rdt.Sumber.Lori", SpringFlags)
bool FRdtSpringTrolleyTest::RunTest(const FString&)
{
	FSpringSim Sim = Entered();
	Sim.bDocked = true;
	Sim.X = 1120.0;
	RunSpring(Sim, Stand(FSpringSim::Middle), 3.0);
	TestTrue(TEXT("di tengah dapur rumahnya diam"), FMath::Abs(Sim.X - 1120.0) < 1.0);
	// Yang di dalam tidak boleh sampai meluncur karena beratnya sendiri.
	FSpringSim Wild = Entered();
	Wild.bDocked = true;
	Wild.X = 1120.0;
	for (int32 Index = 0; Index < 40; ++Index)
	{
		RunSpring(Wild, Stand(Index % 2 ? Left : Right), 0.7);
		TestTrue(TEXT("miringnya selalu di bawah batas geser"), FMath::Abs(Wild.GetTilt()) < 8.0);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtSpringBatTest, "Rdt.Sumber.Kelelawar", SpringFlags)
bool FRdtSpringBatTest::RunTest(const FString&)
{
	auto Cross = [](bool bCord, bool bDodge, double Slow, double& Took, int32& Swarms, int32& Bonks)
	{
		FSpringSim Sim = Entered(false);
		double Spot = FSpringSim::Middle, Side = 0.0;
		for (Took = 0.0; Took < 90.0 && !Sim.bDocked; Took += 1.0 / 60.0)
		{
			// Kirana berjalan sungguhan, jadi menarik tali dan menyetir tidak bisa bersamaan.
			const bool bPull = bCord && Sim.WantsCord();
			const double Weight = bCord ? Sim.GetRideWeight() : 1.0, Want = bPull ? FSpringSim::Middle + 60.0 : FSpringSim::Middle + 138.0 * Weight;
			Spot += FMath::Clamp(Want - Spot, -Slow / 60.0, Slow / 60.0);
			Side += FMath::Clamp((bDodge ? 42.0 * Sim.GetSafeSide() : 0.0) - Side, -200.0 / 60.0, 200.0 / 60.0);
			FSpringInput Now = Stand(Spot);
			Now.Damar = FVector(Sim.X, RdtSpring::PlankY + Side, RdtSpring::PlankTop);
			Now.bOnPlank = true;
			Now.bFlash = bPull && FMath::Abs(Spot - FSpringSim::Middle) < 90.0;
			Sim.Advance(1.0 / 60.0, Now);
		}
		Swarms = Sim.Events.FilterByPredicate([](ESpringEvent One) { return One == ESpringEvent::Swarm; }).Num();
		Bonks = Sim.Events.FilterByPredicate([](ESpringEvent One) { return One == ESpringEvent::Bonk; }).Num();
		return Sim.bDocked;
	};
	double Took;
	int32 Swarms, Bonks;
	TestTrue(TEXT("berdua: sampai di seberang"), Cross(true, true, 320.0, Took, Swarms, Bonks));
	AddInfo(FString::Printf(TEXT("menyeberang %.1f detik, diserbu %d, terbentur %d"), Took, Swarms, Bonks));
	TestTrue(TEXT("dan tidak pernah diserbu"), Swarms == 0 && Bonks == 0);
	TestTrue(TEXT("yang lambat pun sampai"), Cross(true, true, 200.0, Took, Swarms, Bonks));
	TestFalse(TEXT("lampunya tidak pernah dimatikan: tidak akan sampai"), Cross(false, true, 320.0, Took, Swarms, Bonks));
	TestTrue(TEXT("karena diserbu terus"), Swarms > 5);
	TestFalse(TEXT("Damar diam di tengah papan: tidak akan sampai"), Cross(true, false, 320.0, Took, Swarms, Bonks));
	FSpringSim Alone = Entered(false);
	RunSpring(Alone, Stand(Right), 5.0);
	TestTrue(TEXT("tanpa Damar di papan lorinya tidak jalan"), Alone.X == RdtSpring::RideFrom);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtSpringLiftTest, "Rdt.Sumber.PapanAngkat", SpringFlags)
bool FRdtSpringLiftTest::RunTest(const FString&)
{
	FSpringSim Sim = Entered();
	Sim.bDocked = true;
	Sim.X = 1200.0;
	RunSpring(Sim, Stand(Right, 1495.0), 9.0);
	TestTrue(TEXT("berat Kirana mengangkat papannya sampai atas"), Sim.GetLifted() > 0.95 && Sim.X <= RdtSpring::HookTo);
	FSpringSim Down = Sim;
	RunSpring(Down, Stand(FSpringSim::Middle, 1495.0), 6.0);
	TestTrue(TEXT("dilepas sebelum dikunci: papannya turun lagi"), Down.GetLifted() < 0.2);
	FSpringInput Pull = Stand(Right, 1690.0);
	Pull.bPin = true;
	Sim.Advance(1.0 / 60.0, Pull);
	RunSpring(Sim, Stand(Left, 1690.0), 6.0);
	TestTrue(TEXT("sesudah dikunci tidak turun lagi"), Sim.bPinned && Sim.GetLifted() == 1.0 && Sim.X >= RdtSpring::HookTo);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtSpringRootTest, "Rdt.Sumber.Akar", SpringFlags)
bool FRdtSpringRootTest::RunTest(const FString&)
{
	auto Ram = [](FSpringSim& Sim, bool bPulls)
	{
		Sim.X = 1900.0;
		Sim.V = 0.0;
		Sim.Tension = 0.0;
		const int32 Was = Sim.Tears;
		for (int32 Frame = 0; Frame < 60 * 6 && Sim.Tears == Was && Sim.RamAge > 0.5; ++Frame)
		{
			FSpringInput Now = Stand(Right, 2330.0);
			Now.bPull = bPulls && Frame % 13 == 0;
			Sim.Advance(1.0 / 60.0, Now);
		}
		Sim.RamAge = 100.0;
		return Sim.Tears > Was;
	};
	FSpringSim Sim = Entered();
	Sim.bPinned = true;
	TestFalse(TEXT("Kirana sendirian: mantul"), Ram(Sim, false));
	for (int32 Hit = 0; Hit < FSpringSim::RootHits; ++Hit)
	{
		TestTrue(TEXT("berdua: putus selembar"), Ram(Sim, true));
	}
	TestTrue(TEXT("tiga kali: jalannya terbuka"), Sim.GetLimit() > RdtSpring::RootX && Sim.Events.Contains(ESpringEvent::RootGone));
	// Damar sendirian menarik terus tidak pernah memutuskan apa-apa.
	FSpringSim Alone = Entered();
	Alone.bPinned = true;
	Alone.X = 1900.0;
	FSpringInput Now = Stand(FSpringSim::Middle, 2330.0);
	for (int32 Frame = 0; Frame < 1200; ++Frame)
	{
		Now.bPull = Frame % 10 == 0;
		Alone.Advance(1.0 / 60.0, Now);
	}
	TestEqual(TEXT("Damar sendirian tidak bisa"), Alone.Tears, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtSpringGateTest, "Rdt.Sumber.PintuAir", SpringFlags)
bool FRdtSpringGateTest::RunTest(const FString&)
{
	auto Chained = []
	{
		FSpringSim Sim = Entered();
		Sim.bPinned = true;
		Sim.Tears = FSpringSim::RootHits;
		Sim.X = 2500.0;
		RunSpring(Sim, Stand(Right, 2985.0), 4.0);
		return Sim;
	};
	auto Turn = [](FSpringSim& Sim, double Kirana)
	{
		for (int32 Frame = 0; Frame < 60 * 25 && !Sim.bGateOpen; ++Frame)
		{
			FSpringInput Now = Stand(Kirana, 2985.0);
			Now.bTurn = Frame % 13 == 0;
			Sim.Advance(1.0 / 60.0, Now);
		}
		return Sim.bGateOpen;
	};
	FSpringSim Slack = Chained();
	TestTrue(TEXT("rantainya menyambar lori di ujung rel"), Slack.IsChained() && !Slack.IsChainTaut());
	TestFalse(TEXT("rantai kendur: rodanya tidak mau"), Turn(Slack, FSpringSim::Middle));
	FSpringSim Sim = Chained();
	TestTrue(TEXT("ditahan berdua: terbuka"), Turn(Sim, Left));
	TestTrue(TEXT("pintunya batuk dua kali dulu"), Sim.Events.FilterByPredicate([](ESpringEvent One) { return One == ESpringEvent::GateSpits; }).Num() == 2);
	RunSpring(Sim, Stand(FSpringSim::Middle, 2985.0), 12.0);
	TestTrue(TEXT("airnya menunggu Damar naik rakit"), Sim.Level <= 70.0 && !Sim.bAfloat);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtSpringRaftTest, "Rdt.Sumber.Rakit", SpringFlags)
bool FRdtSpringRaftTest::RunTest(const FString&)
{
	// Bagian: 2 = keduanya mengarahkan, 1 = hanya Kirana, 0 = tidak ada.
	auto Ride = [](int32 Part, double Fps, FSpringSim& Sim)
	{
		Sim = Entered();
		Sim.bPinned = Sim.bChained = Sim.bGateOpen = true;
		Sim.Tears = FSpringSim::RootHits;
		Sim.GateTurn = 1.0;
		Sim.X = 2600.0;
		double Time = 0.0;
		for (; Time < 150.0 && !Sim.bDone; Time += 1.0 / Fps)
		{
			const double Want = Sim.GetWay();
			FSpringInput Now = Stand(FSpringSim::Middle + (Part > 0 ? FMath::Sign(Want) * (26.0 + 104.0 * FMath::Abs(Want)) : 0.0));
			Now.Damar.X = RdtSpring::ShaftX + Sim.RaftX + (Part > 1 ? 62.0 * Want : 0.0);
			Now.bOnRaft = true;
			Sim.Advance(1.0 / Fps, Now);
		}
		return Time;
	};
	FSpringSim Sim;
	const double Both = Ride(2, 60.0, Sim);
	TestTrue(TEXT("berdua sampai atas"), Sim.bDone);
	AddInfo(FString::Printf(TEXT("berdua %.1f detik"), Both));
	Ride(2, 30.0, Sim);
	TestTrue(TEXT("di 30 bingkai juga"), Sim.bDone);
	Ride(0, 60.0, Sim);
	TestFalse(TEXT("diam saja tidak pernah sampai"), Sim.bDone);
	TestTrue(TEXT("airnya menunggu di balok pertama"), Sim.Stuck == 0);
	Ride(1, 60.0, Sim);
	TestFalse(TEXT("Kirana sendirian tidak pernah sampai"), Sim.bDone);
	TestTrue(TEXT("dan rakitnya tidak bergeser melewati balok pertama"), Sim.Stuck == 0);
	return true;
}

#endif
