#include "Misc/AutomationTest.h"
#include "RdtSoup.h"

#if WITH_DEV_AUTOMATION_TESTS

#define RDT_TEST(Class, Name) IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, "Rdt.Sup." Name, EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

RDT_TEST(FRdtSoupLight, "CahayaGudang")
bool FRdtSoupLight::RunTest(const FString&)
{
	TestTrue(TEXT("menghadap matahari berarti cahaya di tengah"), FMath::Abs(FSoupSim::LightAt(RdtCellar::SunYaw).Get(999.0)) < 1.0);
	TestTrue(TEXT("belok kanan, cahaya ke kanan"), FSoupSim::LightAt(RdtCellar::SunYaw + 40.0).Get(0.0) > 300.0);
	TestFalse(TEXT("membelakangi matahari"), FSoupSim::LightAt(RdtCellar::SunYaw + 180.0).IsSet());
	for (const FVector& Cap : RdtCellar::CapSpots)
	{
		bool bReached = false;
		for (double Yaw = -180.0; Yaw < 180.0; Yaw += 1.0)
		{
			const TOptional<double> At = FSoupSim::LightAt(Yaw);
			bReached |= At && FMath::Abs(*At - Cap.X) < FSoupSim::LightReach * 0.5;
		}
		TestTrue(TEXT("tiap jamur bisa disinari"), bReached);
	}
	return true;
}

RDT_TEST(FRdtSoupCaps, "JamurMembuka")
bool FRdtSoupCaps::RunTest(const FString&)
{
	FSoupSim Soup;
	for (int32 Frame = 0; Frame < 60; ++Frame)
	{
		Soup.Shine(RdtCellar::CapSpots[1].X, -1, 1.0 / 60.0);
	}
	TestTrue(TEXT("yang disinari membuka"), Soup.Caps[1].bOpen);
	TestFalse(TEXT("yang lain tetap tutup"), Soup.Caps[0].bOpen || Soup.Caps[2].bOpen);
	for (int32 Frame = 0; Frame < 1200; ++Frame)
	{
		Soup.Shine({}, 1, 1.0 / 60.0);
	}
	TestTrue(TEXT("tidak menutup selagi diinjak"), Soup.Caps[1].bOpen);
	for (int32 Frame = 0; Frame < 1200; ++Frame)
	{
		Soup.Shine({}, -1, 1.0 / 60.0);
	}
	TestFalse(TEXT("menutup setelah gelap"), Soup.Caps[1].bOpen);
	return true;
}

RDT_TEST(FRdtSoupSong, "LaguKentongan")
bool FRdtSoupSong::RunTest(const FString&)
{
	FSoupSim Soup;
	FRandomStream Dice(7);
	Soup.Compose(Dice);
	auto Listen = [&Soup]
	{
		TArray<int32> Sung;
		for (int32 Frame = 0; Frame < 600; ++Frame)
		{
			Soup.AdvanceSong(1.0 / 60.0, true);
			for (const ESoupEvent Event : Soup.Events)
			{
				if (Event == ESoupEvent::Sings)
				{
					Sung.Add(Soup.Notes[Soup.LastNote]);
				}
			}
			Soup.Events.Reset();
		}
		return Sung;
	};
	for (int32 Round = 0; Round < RdtCellar::Rounds; ++Round)
	{
		TestEqual(TEXT("panjang lagu"), Soup.Notes.Num(), FSoupSim::GetLength(Round));
		TestTrue(TEXT("yang terdengar sama dengan lagunya"), Listen() == Soup.Notes);
		Soup.HitBell((Soup.Notes[0] + 1) % 4);
		TestEqual(TEXT("salah tidak menaikkan tingkat"), Soup.Round, Round);
		TestTrue(TEXT("lagunya diulang sesudah salah"), Listen() == Soup.Notes);
		for (const int32 Tone : TArray<int32>(Soup.Notes))
		{
			Soup.HitBell(Tone);
		}
		TestEqual(TEXT("benar menaikkan tingkat"), Soup.Round, Round + 1);
		if (Soup.Round < RdtCellar::Rounds)
		{
			Soup.Compose(Dice);
		}
	}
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
	auto Run = [](bool bFan, bool bStir)
	{
		FSoupSim Soup;
		Soup.Added = 3;
		double Time = 0.0;
		while (!Soup.bCooked && Time < 200.0)
		{
			Time += 1.0 / 60.0;
			if (bFan && Soup.Heat < 0.6)
			{
				Soup.Fan();
			}
			Soup.AdvanceCook(1.0 / 60.0, bStir ? FVector2D(FMath::Cos(Time * 3.0 * Soup.GetStirWay()), FMath::Sin(Time * 3.0 * Soup.GetStirWay())) * 6.0 : FVector2D::ZeroVector);
		}
		return Time;
	};
	const double Both = Run(true, true);
	TestTrue(TEXT("berdua cukup sebentar"), Both > 20.0 && Both < 36.0);
	TestTrue(TEXT("sendirian jauh lebih lama"), Run(true, false) > Both * 2.5 && Run(false, true) > Both * 2.5);
	return true;
}

RDT_TEST(FRdtBalloonFlight, "BalonPerca")
bool FRdtBalloonFlight::RunTest(const FString&)
{
	for (const double Step : {1.0 / 30.0, 1.0 / 120.0})
	for (const bool bChase : {true, false})
	{
		FBalloonSim Sky;
		const FVector From(1800.0, 100.0, 98.0);
		Sky.Begin(From);
		FVector Last = From;
		double Jump = 0.0, Low = 1.0e6, Time = 0.0;
		while (Sky.bFlying && Time < 300.0)
		{
			Time += Step;
			// Yang satu mengejar cincin, yang lain hanya menjaga api tanpa berayun.
			const FBalloonSim::FRing* Next = Sky.Rings.FindByPredicate([](const FBalloonSim::FRing& Ring) { return !Ring.bPassed; });
			if (Sky.Heat < (bChase && Next ? 0.5 + 0.5 * Next->Up / FBalloonSim::UpReach : 0.5))
			{
				Sky.Fan();
			}
			for (int32 Index = 0; Index < 2; ++Index)
			{
				Sky.Shut(Index);
			}
			Sky.Advance(Step, bChase && Next ? FMath::Clamp((Next->Side - Sky.Side - Sky.SideSpeed * 0.4) / 50.0, -1.0, 1.0) : 0.0);
			Jump = FMath::Max(Jump, FVector::Dist(Last, Sky.Spot) / Step);
			Last = Sky.Spot;
			if (Sky.Along > 900.0 && Sky.Along < Sky.GetLength() - 1200.0)
			{
				Low = FMath::Min(Low, Sky.Spot.Z);
			}
		}
		TestTrue(TEXT("mendarat"), Sky.bLanded);
		TestTrue(TEXT("mendarat di halaman"), FVector::Dist(Sky.Spot, FVector(1250.0, 130.0, 98.0)) < 30.0);
		AddInfo(FString::Printf(TEXT("balon %s: %.0f detik, cincin %d, putaran %d, sentakan %.0f"), bChase ? TEXT("mengejar") : TEXT("diam"), Time, Sky.Taken, Sky.Lap, Jump));
		TestTrue(TEXT("lamanya wajar"), Time > 40.0 && Time < (bChase ? 80.0 : 230.0));
		TestTrue(TEXT("yang mengejar cukup sekali jalan"), !bChase || Sky.Lap == 0);
		TestTrue(TEXT("paling banyak dua putaran tambahan"), Sky.Lap <= FBalloonSim::LastLap);
		TestTrue(TEXT("tidak menyentak"), Jump < 700.0);
		TestTrue(TEXT("tidak menyentuh tanah di tengah jalan"), Low > 220.0);
		TestEqual(TEXT("semua gagak datang"), Sky.CrowsDone, FBalloonSim::Crows);
	}
	return true;
}

#endif
