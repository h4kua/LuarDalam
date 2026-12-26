#include "Misc/AutomationTest.h"
#include "../RdtPhotoRules.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	constexpr EAutomationTestFlags PhotoFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter;
	constexpr double Dt = 1.0 / 60.0;

	/** Kedua pemain memutar gayanya sampai pas. */
	void Obey(FPhotoSim& Sim, bool bDamar, bool bKirana)
	{
		for (int32 Who = 0; Who < 2; ++Who)
		{
			for (int32 Try = 0; Try < 6 && (Who ? bKirana : bDamar) && Sim.Poses[Who] != Sim.Wanted[Who]; ++Try)
			{
				Sim.Turn(Who, 1);
			}
		}
	}

	/** Satu ronde sampai gambarnya diambil. HopGap kurang dari nol: tidak ada yang melompat. */
	bool PlayRound(FPhotoSim& Sim, double HopGap)
	{
		for (int32 Frame = 0; Frame < 60 * 9; ++Frame)
		{
			if (HopGap >= 0.0 && Sim.GetLeft() < 1.4)
			{
				Sim.Hop(0);
				if (Sim.Hops[0] >= 0.0 && Sim.RoundTime - Sim.Hops[0] >= HopGap - 1.0e-6)
				{
					Sim.Hop(1);
				}
			}
			if (Sim.Advance(Dt))
			{
				return true;
			}
		}
		return false;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtPhotoCatchTest, "Rdt.Foto.JemputDiTelapak", PhotoFlags)
bool FRdtPhotoCatchTest::RunTest(const FString&)
{
	FPhotoSim Sim(3);
	Sim.Steer(0.0, 0.0, Dt);
	TestTrue(TEXT("Damar tidak bisa melompat di sini"), !Sim.Hop(0));
	TestTrue(TEXT("Kirana melompat"), Sim.Hop(1));
	TestTrue(TEXT("tidak bisa dobel"), !Sim.Hop(1));
	for (int32 Frame = 0; Frame < 60; ++Frame)
	{
		Sim.Steer(0.0, 0.0, Dt);
	}
	TestTrue(TEXT("tangannya di ujung lain: meleset"), Sim.bMissed && Sim.Misses == 1);
	for (int32 Frame = 0; Frame < 60; ++Frame)
	{
		Sim.Steer(0.0, 0.0, Dt);
	}
	TestTrue(TEXT("naik lagi dari ujung yang lain"), !Sim.bMissed && Sim.Drop < 0.0 && Sim.Ledge < 0.0);
	// Damar sendirian pun harus bisa menyusul ke mana saja, dan begitu juga Kirana.
	for (int32 Frame = 0; Frame < 60 * 4; ++Frame)
	{
		Sim.Steer(FMath::Clamp((Sim.Ledge - Sim.Hand) / 3.0, -1.0, 1.0), 0.0, Dt);
	}
	TestTrue(TEXT("telapaknya sampai di bawah Kirana"), FMath::Abs(Sim.Ledge - Sim.Hand) < 2.0);
	Sim.Hop(1);
	for (int32 Frame = 0; Frame < 120 && Sim.Phase == FPhotoSim::EPhase::Catch; ++Frame)
	{
		Sim.Steer(FMath::Clamp((Sim.DropX - Sim.Hand) / 3.0, -1.0, 1.0), 0.0, Dt);
	}
	TestTrue(TEXT("tertangkap, lalu ronde pertama"), Sim.bCaught && Sim.Phase == FPhotoSim::EPhase::Rounds && Sim.Round == 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtPhotoRoundsTest, "Rdt.Foto.EmpatRondeKompak", PhotoFlags)
bool FRdtPhotoRoundsTest::RunTest(const FString&)
{
	for (int32 Seed = 1; Seed < 200; ++Seed)
	{
		FPhotoSim Sim(Seed);
		double Before = Sim.GetSize();
		Sim.Begin(0);
		for (int32 Round = 0; Round < FPhotoSim::Rounds; ++Round)
		{
			const bool bJump = ERound(Round) == ERound::Jump;
			if (!bJump && (Sim.Wanted[0] == EPose::Lompat || Sim.Wanted[1] == EPose::Lompat))
			{
				AddError(TEXT("gaya lompat diminta di ronde biasa"));
			}
			if (ERound(Round) == ERound::Same && (Sim.Wanted[0] != Sim.Wanted[1] || Sim.IsReady(0) || Sim.IsReady(1)))
			{
				AddError(TEXT("ronde kembar sudah pas sebelum dimainkan"));
			}
			if (ERound(Round) == ERound::Own && (Sim.Wanted[0] == Sim.Wanted[1] || Sim.IsReady(0) || Sim.IsReady(1)))
			{
				AddError(TEXT("ronde bisikan sudah pas sebelum dimainkan"));
			}
			if (ERound(Round) == ERound::Swap && (Sim.Wanted[0] != Sim.Last[1] || Sim.Wanted[1] != Sim.Last[0]))
			{
				AddError(TEXT("ronde tukar tidak menukar"));
			}
			Obey(Sim, true, true);
			if (!PlayRound(Sim, bJump ? 0.2 : -1.0) || !Sim.bMatched[Round])
			{
				AddError(FString::Printf(TEXT("ronde %d tidak kompak padahal sudah pas"), Round));
			}
			if (Sim.GetSize() < Before)
			{
				AddError(TEXT("Kirana mengecil"));
			}
			Before = Sim.GetSize();
			Sim.Follow();
		}
		TestTrue(TEXT("selesai dan sama besar"), Sim.Phase == FPhotoSim::EPhase::Done && Sim.Score == 4 && Sim.GetSize() == 1.0);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtPhotoNeedsBothTest, "Rdt.Foto.ButuhBerdua", PhotoFlags)
bool FRdtPhotoNeedsBothTest::RunTest(const FString&)
{
	// Hanya satu orang yang bermain: tidak ada ronde yang kompak, siapa pun orangnya.
	for (const bool bDamar : {true, false})
	{
		FPhotoSim Sim(11);
		Sim.Begin(0);
		for (int32 Round = 0; Round < FPhotoSim::Rounds; ++Round)
		{
			if (ERound(Round) != ERound::Swap)
			{
				Obey(Sim, bDamar, !bDamar);
			}
			if (ERound(Round) == ERound::Jump)
			{
				Sim.RoundTime = FPhotoSim::RoundLong[Round] - 1.0;
				Sim.Hop(bDamar ? 0 : 1);
			}
			TestTrue(TEXT("fotonya tetap jadi"), PlayRound(Sim, -1.0));
			Sim.Follow();
		}
		TestTrue(TEXT("sendirian tidak bisa sama besar"), Sim.Score <= 1 && Sim.GetSize() < 0.6);
	}
	for (const double Gap : {0.0, 0.3, 0.5})
	{
		FPhotoSim Sim(5);
		Sim.Begin(int32(ERound::Jump));
		TestTrue(TEXT("terlalu awal tidak dihitung"), !Sim.Hop(0));
		PlayRound(Sim, Gap);
		TestEqual(TEXT("lompat bareng dalam sepertiga detik"), Sim.bMatched[Sim.Round], Gap < 0.34);
	}
	return true;
}

#endif
