// Uji hitungan gorong-gorong: bisa ditamatkan berdua, tidak bisa sendirian, dan Kirana tidak pernah keluar dari lorongnya.
#include "Misc/AutomationTest.h"
#include "RdtPipeRules.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtPipeTest, "Rdt.Gorong.Main", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FRdtPipeTest::RunTest(const FString&)
{
	constexpr double Dt = 1.0 / 60.0;
	double Worst = 0.0;
	const auto Play = [&](bool bKirana, bool bDamar, double Long, int32 Pranks = 0)
	{
		FPipeSim Sim;
		FRandomStream Dice(Pranks);
		FPipeInput Wild;
		double Turned = 0.0;
		for (double Time = 0.0; Time < Long && Sim.Stage != EPipeStage::Done; Time += Dt)
		{
			FPipeInput Now = Sim.GetWish();
			if (!bKirana)
			{
				Now.Walk = FVector2D::ZeroVector;
				Now.bJump = Now.bUse = false;
			}
			if (!bDamar)
			{
				Now.Push = Now.Roll = 0.0;
			}
			else if (!bKirana)
			{
				// Damar mencoba semuanya sendirian.
				Now.Push = FMath::Fmod(Time, 6.0) < 3.0 ? 1.0 : 0.0;
				Now.Roll = FMath::Fmod(Time, 6.0) < 3.0 ? 0.0 : FMath::Fmod(Time, 12.0) < 6.0 ? 1.0 : -1.0;
			}
			if (Pranks)
			{
				Turned -= Dt;
				if (Turned < 0.0)
				{
					Turned = Dice.FRandRange(0.1, 0.8);
					Wild.Walk = FVector2D(Dice.FRandRange(-1.0, 1.0), Dice.FRandRange(-1.0, 1.0)) * 1.4;
					Wild.Roll = Dice.RandRange(-1, 1);
					Wild.Push = Dice.RandRange(0, 1);
				}
				Now = Wild;
				Now.bJump = Dice.FRand() < 0.04;
				Now.bUse = Dice.FRand() < 0.05;
			}
			Sim.Advance(Dt, Now);
			const double Angle = FMath::DegreesToRadians(Sim.GetAngle());
			for (const double Up : {0.0, 124.0})
			{
				const double Y = Sim.Self.Y * FMath::Cos(Angle) - (Sim.Self.Z + Up) * FMath::Sin(Angle), Z = Sim.Self.Y * FMath::Sin(Angle) + (Sim.Self.Z + Up) * FMath::Cos(Angle);
				Worst = FMath::Max(Worst, FMath::Max(FMath::Abs(Y), FMath::Abs(Z)) - (FPipeSim::Half - FPipeSim::Body));
			}
			EPipeEvent Event;
			while (Sim.Take(Event)) {}
		}
		return Sim;
	};
	const FPipeSim Both = Play(true, true, 500.0), Alone = Play(false, true, 400.0), Her = Play(true, false, 200.0);
	AddInfo(FString::Printf(TEXT("berdua %.0f detik, guling %d, penuh %d, meleset %d, menembus %.1f cm"), Both.Time, Both.Rolls, Both.Floods, Both.Gushes, Worst));
	TestTrue(TEXT("berdua selesai"), Both.Stage == EPipeStage::Done);
	TestTrue(TEXT("tidak terlalu singkat"), Both.Time > 70.0);
	TestEqual(TEXT("yang rapi tidak pernah kebanjiran"), Both.Floods, 0);
	TestEqual(TEXT("Damar sendirian tidak lewat celah pertama"), Alone.Gate, 0);
	TestEqual(TEXT("Kirana sendirian tidak ke mana-mana"), Her.Gate, 0);
	for (int32 Seed = 1; Seed <= 12; ++Seed)
	{
		Play(true, true, 120.0, Seed);
	}
	TestTrue(FString::Printf(TEXT("Kirana tidak menembus dinding: %.1f cm"), Worst), Worst < 6.0);
	for (int32 Rest = 0; Rest <= FPipeSim::GetGates().Num() + 1; ++Rest)
	{
		FPipeSim Sim;
		Sim.StartAt(Rest);
		for (double Time = 0.0; Time < 400.0 && Sim.Stage != EPipeStage::Done; Time += Dt)
		{
			Sim.Advance(Dt, Sim.GetWish());
		}
		TestTrue(FString::Printf(TEXT("bisa dilanjutkan dari titik %d"), Rest), Sim.Stage == EPipeStage::Done);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtPipeChaseTest, "Rdt.Gorong.Kejar", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FRdtPipeChaseTest::RunTest(const FString&)
{
	constexpr double Dt = 1.0 / 60.0;
	double Least = 1.0e6;
	// Cara: 0 berdua, 1 Kirana diam, 2 Damar tidak membelok, 3 Damar diam, 4 jendelanya dibiarkan terbuka terus.
	const auto Flee = [&](int32 Way, double Late = 0.0)
	{
		FPipeSim Sim;
		Sim.StartAt(FPipeSim::GetGates().Num() + 1);
		TArray<FPipeInput> Past;
		for (double Time = 0.0; Time < 400.0 && Sim.Stage != EPipeStage::Done && Sim.Catches < 6; Time += Dt)
		{
			FPipeInput Now = Sim.GetWish();
			// Pemain sungguhan bereaksi terlambat.
			Past.Add(Now);
			if (Late > 0.0)
			{
				const FPipeInput Old = Past[FMath::Max(0, Past.Num() - 1 - FMath::RoundToInt32(Late / Dt))];
				Now.Roll = Old.Roll;
				Now.bUse = Old.bUse && Now.Walk.IsNearlyZero();
			}
			if (Way == 1 || Way == 4)
			{
				Now.Walk = FVector2D(0.0, Way == 4 && Sim.Self.X > FPipeSim::Panes[0] + 20.0 ? -1.0 : 0.0);
				Now.bJump = Way == 4;
				Now.bUse = Way == 4 && Sim.Bar >= 0;
			}
			Now.Roll = Way == 2 ? 0.0 : Now.Roll;
			Now.Push = Way == 3 ? 0.0 : Now.Push;
			Sim.Advance(Dt, Now);
			Least = Way == 0 && Late == 0.0 ? FMath::Min(Least, Sim.Wave) : Least;
			if (Sim.bCaught)
			{
				Sim.Retry();
			}
			EPipeEvent Event;
			while (Sim.Take(Event)) {}
		}
		return Sim;
	};
	const FPipeSim Both = Flee(0), Slow = Flee(0, 0.35), Idle = Flee(1), Straight = Flee(2), Still = Flee(3), Open = Flee(4);
	AddInfo(FString::Printf(TEXT("berdua %.0f detik, tersusul %d, menabrak %d, paling dekat %.0f cm; lambat %.0f detik, tersusul %d, menabrak %d"), Both.Time, Both.Catches, Both.Bumps, Least, Slow.Time, Slow.Catches, Slow.Bumps));
	TestTrue(TEXT("berdua lolos"), Both.Stage == EPipeStage::Done && Both.Catches == 0);
	TestTrue(FString::Printf(TEXT("ombaknya mengancam: %.0f cm"), Least), Least < 440.0 && Least > 40.0);
	TestTrue(TEXT("yang lambat bereaksi tetap bisa"), Slow.Stage == EPipeStage::Done);
	TestTrue(TEXT("Kirana diam: tersusul"), Idle.Stage != EPipeStage::Done && Idle.Snag == 0);
	TestTrue(TEXT("Damar tidak membelok: tersusul"), Straight.Stage != EPipeStage::Done);
	TestTrue(TEXT("Damar diam: tersusul"), Still.Stage != EPipeStage::Done && Still.Snag == 0);
	TestTrue(TEXT("jendela dibiarkan terbuka: Kirana kelelep"), Open.Stage != EPipeStage::Done && Open.Floods > 0);
	return true;
}

#endif
