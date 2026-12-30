#include "Misc/AutomationTest.h"
#include "RdtSoup.h"
#include "RdtTilt.h"

#if WITH_DEV_AUTOMATION_TESTS

#define RDT_TEST(Class, Name) IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, "Rdt.Sup." Name, EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

RDT_TEST(FRdtSoupTray, "TampahGantung")
bool FRdtSoupTray::RunTest(const FString&)
{
	// Lompatan terjauh Kirana dari tempat ke tempat yang sama tinggi.
	const double Leap = 350.0 * 2.0 * 330.0 / 980.0;
	auto Hold = [](FSoupSim& Soup, double Tilt, double Seconds, double (&Least)[4])
	{
		for (int32 Frame = 0; Frame < int32(Seconds * 60.0); ++Frame)
		{
			Soup.Rock(Tilt, 1.0 / 60.0);
			for (int32 From = 0; From < 4; ++From)
			{
				Least[From] = FMath::Min(Least[From], Soup.GetGap(From));
			}
		}
	};
	FSoupSim Still;
	double Rest[4] = {1e9, 1e9, 1e9, 1e9};
	Hold(Still, 0.0, 5.0, Rest);
	for (int32 From = 0; From < 4; ++From)
	{
		TestTrue(TEXT("tanpa Damar semua celah terlalu lebar"), Rest[From] > Leap * 1.2);
	}
	// Ditahan ke satu sisi saja: hanya separuh celahnya yang mendekat, jadi Damar harus mengikuti Kirana.
	for (const double Side : {-1.0, 1.0})
	{
		FSoupSim Soup;
		double Swing[4] = {1e9, 1e9, 1e9, 1e9}, Calm[4] = {1e9, 1e9, 1e9, 1e9};
		Hold(Soup, Side * RdtTilt::MaxTiltDeg, 8.0, Swing);
		Hold(Soup, Side * RdtTilt::MaxTiltDeg, 1.0, Calm);
		for (int32 From = 0; From < 4; ++From)
		{
			const bool bComes = (From % 2 == 0) == (Side < 0.0);
			TestTrue(TEXT("yang didekatkan bisa dilompati"), !bComes || (Calm[From] > Leap * 0.5 && Calm[From] < Leap * 0.8));
			TestTrue(TEXT("yang menjauh tidak bisa"), bComes || Calm[From] > Leap * 1.6);
		}
		AddInfo(FString::Printf(TEXT("miring %+.0f: celah %.0f %.0f %.0f %.0f, lompatan %.0f"), Side * RdtTilt::MaxTiltDeg, Calm[0], Calm[1], Calm[2], Calm[3], Leap));
	}
	return true;
}

RDT_TEST(FRdtSoupDrawer, "LaciDiketuk")
bool FRdtSoupDrawer::RunTest(const FString&)
{
	auto Wait = [](FSoupSim& Soup, int32 Standing, double Seconds)
	{
		for (int32 Frame = 0; Frame < int32(Seconds * 60.0); ++Frame)
		{
			Soup.AdvanceDrawers(Standing, 1.0 / 60.0);
		}
	};
	FSoupSim Soup;
	Soup.Knock(0, -1);
	TestTrue(TEXT("laci pertama keluar"), Soup.bOut[0]);
	Wait(Soup, -1, FSoupSim::StayTime + 0.5);
	TestFalse(TEXT("masuk lagi kalau dibiarkan"), Soup.bOut[0]);
	// Damar mengetuk sembarangan tanpa menunggu Kirana: hanya satu laci yang pernah terbuka.
	for (int32 Index = 0; Index < 12; ++Index)
	{
		Soup.Knock(Index % 3, -1);
		TestTrue(TEXT("tidak pernah dua sekaligus"), int32(Soup.bOut[0]) + Soup.bOut[1] + Soup.bOut[2] <= 1);
	}
	FSoupSim Pair;
	Pair.Knock(0, -1);
	Wait(Pair, 0, 1.0);
	TestEqual(TEXT("pijakan pertama tercatat"), Pair.Round, 1);
	Pair.Knock(1, 0);
	TestTrue(TEXT("yang diinjak tetap terbuka"), Pair.bOut[0] && Pair.bOut[1]);
	Wait(Pair, 1, 1.0);
	Pair.Knock(2, 1);
	TestFalse(TEXT("yang terakhir seret"), Pair.bOut[2]);
	Pair.Knock(2, 1);
	Wait(Pair, 2, 0.5);
	TestTrue(TEXT("sampai atas"), Pair.bOut[2] && Pair.Round == RdtCellar::Rounds);
	return true;
}

RDT_TEST(FRdtSoupLeaf, "DaunLewatCerobong")
bool FRdtSoupLeaf::RunTest(const FString&)
{
	FSoupSim Soup;
	auto Fall = [&Soup](const FVector2D& Off, bool bCatch)
	{
		Soup.Shake();
		for (int32 Frame = 0; Frame < 900 && Soup.Leaf != FSoupSim::ELeaf::None; ++Frame)
		{
			const FVector Feet = bCatch ? FVector(FVector2D(Soup.GetLeafInside()), 0.0) : FVector(-400.0, 0.0, 0.0);
			Soup.AdvanceLeaf(1.0 / 60.0, Soup.Drop + Off, Feet, true);
		}
	};
	Fall(FVector2D(120.0, 0.0), true);
	TestEqual(TEXT("cerobong terlalu jauh"), Soup.Leaves, 0);
	Fall(FVector2D(20.0, -10.0), false);
	TestEqual(TEXT("tidak ada yang menangkap"), Soup.Leaves, 0);
	for (int32 Index = 0; Index < FSoupSim::LeavesNeeded; ++Index)
	{
		Fall(FVector2D(20.0, 15.0), true);
	}
	TestEqual(TEXT("semua tertangkap"), Soup.Leaves, FSoupSim::LeavesNeeded);
	TestFalse(TEXT("cukup"), Soup.Shake());
	return true;
}

RDT_TEST(FRdtSoupCook, "MemasakBerdua")
bool FRdtSoupCook::RunTest(const FString&)
{
	// First = arah putaran pertama. Kalau bObey salah, Damar tidak pernah berbalik arah.
	auto Run = [](bool bFan, bool bStir, double First = 1.0, bool bObey = true)
	{
		FSoupSim Soup;
		Soup.Added = 3;
		double Time = 0.0, Angle = 0.0, Side = First;
		while (!Soup.bCooked && Time < 200.0)
		{
			Time += 1.0 / 60.0;
			if (bFan && Soup.Heat < 0.6)
			{
				Soup.Fan();
			}
			Angle += Side * 3.0 / 60.0;
			Soup.Stick = bStir ? FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) : FVector2D::ZeroVector;
			Soup.AdvanceCook(1.0 / 60.0);
			// "Balik arah!" berarti kebalikan dari yang sedang dilakukan, siapa pun yang mulai ke mana.
			if (Soup.Events.Contains(ESoupEvent::StirFlips) && bObey)
			{
				Side = -Side;
			}
			Soup.Events.Reset();
		}
		return Time;
	};
	const double Both = Run(true, true);
	TestTrue(TEXT("berdua cukup sebentar"), Both > 20.0 && Both < 36.0);
	TestTrue(TEXT("sendirian jauh lebih lama"), Run(true, false) > Both * 2.5 && Run(false, true) > Both * 2.5);
	TestTrue(TEXT("mulai dari arah mana pun sama cepatnya"), FMath::Abs(Run(true, true, -1.0) - Both) < 0.5);
	TestTrue(TEXT("yang tidak mau berbalik jauh lebih lama"), Run(true, true, -1.0, false) > Both * 1.4);
	// Papan ketik: arahnya melompat 45 derajat tiap seperempat detik.
	FSoupSim Keys;
	Keys.Added = 3;
	for (int32 Frame = 0; Frame < 180; ++Frame)
	{
		const double Angle = -(Frame / 15) * UE_DOUBLE_PI / 4.0;
		Keys.Stick = FVector2D(FMath::Cos(Angle), FMath::Sin(Angle));
		Keys.AdvanceCook(1.0 / 60.0);
	}
	TestTrue(TEXT("papan ketik terbaca sebagai adukan"), Keys.StirWay == -1 && Keys.Stir > 0.6 && !Keys.IsStirredWrong());
	return true;
}

RDT_TEST(FRdtBalloonBoils, "BalonMeluap")
bool FRdtBalloonBoils::RunTest(const FString&)
{
	FBalloonSim Sky;
	Sky.Begin(FVector(1800.0, 100.0, 98.0));
	int32 Boils = 0;
	for (int32 Index = 0; Index < 60 * 8; ++Index)
	{
		Sky.Fan();
		Sky.Advance(1.0 / 60.0, 0.0);
		Boils += Sky.Events.Contains(FBalloonSim::EEvent::Boils);
		Sky.Events.Reset();
	}
	TestTrue(TEXT("mengipas terus membuat pancinya meluap"), Boils > 0);
	return true;
}

RDT_TEST(FRdtBalloonFlight, "BalonPerca")
bool FRdtBalloonFlight::RunTest(const FString&)
{
	enum { Pair, OnlyDamar, OnlyKirana, Kinds };
	for (const double Step : {1.0 / 30.0, 1.0 / 120.0})
	for (int32 Kind = 0; Kind < Kinds; ++Kind)
	{
		const TCHAR* const Names[] = {TEXT("berdua"), TEXT("Damar saja"), TEXT("Kirana saja")};
		FBalloonSim Sky;
		const FVector From(1800.0, 100.0, 98.0);
		Sky.Begin(From);
		for (const FBalloonSim::FRing& Ring : Sky.Rings)
		{
			TestTrue(FString::Printf(TEXT("angin naik di %.0f terjangkau dari jalurnya (%.0f)"), Ring.Along, Ring.Side), FMath::Abs(Ring.Side) < 235.0);
		}
		FVector Last = From;
		double Jump = 0.0, Low = 1.0e6, Time = 0.0;
		int32 Turns = 0, Bumps = 0, Chills = 0;
		while (Sky.bFlying && Time < 300.0)
		{
			Time += Step;
			const FBalloonSim::FRing* Next = Sky.Rings.FindByPredicate([](const FBalloonSim::FRing& Ring) { return !Ring.bPassed; });
			const FBalloonSim::FFlock* Flock = Sky.Flocks.FindByPredicate([](const FBalloonSim::FFlock& One) { return One.bTold && !One.bPassed; });
			const double Warm = Flock ? (Flock->Up > 0.0 ? 0.26 : 0.86) : Next && Next->Kind != ELift::Smoke ? 0.5 + 0.5 * Next->Up / FBalloonSim::UpReach : 0.5;
			if (Kind != OnlyDamar && Sky.Heat < Warm)
			{
				Sky.Fan();
			}
			for (int32 Index = 0; Index < 2 && Kind != OnlyDamar; ++Index)
			{
				Sky.Shut(Index);
			}
			// Sesudah angin naik yang terakhir, sasarannya celah di antara dua tali layangan.
			const int32 Kite = Sky.IsClimbing() ? INDEX_NONE : Sky.Kites.IndexOfByPredicate([](const FBalloonSim::FKite& One) { return !One.bPassed; });
			const double Goal = Kite != INDEX_NONE ? 0.5 * (Sky.Kites[Kite / 2 * 2].Side + Sky.Kites[Kite / 2 * 2 + 1].Side) : Next ? Next->Side : 0.0;
			Sky.Advance(Step, Kind != OnlyKirana ? FMath::Clamp((Goal - Sky.Side - Sky.SideSpeed * 0.4) / 50.0, -1.0, 1.0) : 0.0);
			for (const FBalloonSim::EEvent Event : Sky.Events)
			{
				Turns += Event == FBalloonSim::EEvent::Again;
				Bumps += Event == FBalloonSim::EEvent::FlockHits;
				Chills += Event == FBalloonSim::EEvent::Chills;
			}
			Sky.Events.Reset();
			Jump = FMath::Max(Jump, FVector::Dist(Last, Sky.Spot) / Step);
			Last = Sky.Spot;
			if (Sky.Along > 1200.0 && Sky.Along < Sky.GetLength() - 1800.0)
			{
				Low = FMath::Min(Low, Sky.Spot.Z);
			}
		}
		if (Kind == Pair)
		{
			for (const FBalloonSim::FRing& Ring : Sky.Rings)
			{
				AddInfo(FString::Printf(TEXT("angin naik jenis %d di %.0f samping %.0f naik %.0f kena %d"), int32(Ring.Kind), Ring.Along, Ring.Side, Ring.Up, Ring.bTaken));
			}
		}
		AddInfo(FString::Printf(TEXT("balon %s: %.0f detik, panjang %.0f, angin naik %d, putaran %d, tertabrak bangau %d, kena tali %d, masuk awan %d, padam %d, sentakan %.0f, terendah %.0f"), Names[Kind], Time, Sky.GetLength(), Sky.Taken, Turns, Bumps, Sky.Snags, Chills, Sky.Scrapes, Jump, Low));
		if (Kind != OnlyDamar)
		{
			TestTrue(TEXT("mendarat"), Sky.bLanded);
			TestTrue(TEXT("mendarat di halaman"), FVector::Dist(Sky.Spot, FVector(1250.0, 130.0, 98.0)) < 30.0);
			TestEqual(TEXT("semua gagak datang"), Sky.CrowsDone, Sky.CrowAt.Num());
		}
		if (Kind == Pair)
		{
			TestTrue(TEXT("lamanya wajar"), Time > 85.0 && Time < 140.0);
			TestEqual(TEXT("yang bekerja berdua cukup sekali jalan"), Turns, 0);
			TestEqual(TEXT("bangaunya bisa dihindari"), Bumps, 0);
			TestEqual(TEXT("tali layangannya bisa diselipi"), Sky.Snags, 0);
		}
		else
		{
			TestTrue(TEXT("yang sendirian harus berputar lagi"), Turns > 1);
			TestTrue(TEXT("tanpa api tidak akan sampai"), Kind != OnlyDamar || Sky.bFlying);
		}
		TestTrue(TEXT("tidak menyentak"), Jump < 900.0);
		TestTrue(TEXT("tidak menyentuh tanah di tengah jalan"), Low > 220.0);
	}
	return true;
}

#endif
