// Uji hitungan Tangga Air: bisa ditamatkan berdua, tidak bisa sendirian, dan pintunya bekerja seperti pintu air sungguhan.
#include "Misc/AutomationTest.h"
#include "RdtBakRules.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtBakTest, "Rdt.Bak.Main", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FRdtBakTest::RunTest(const FString&)
{
	constexpr double Dt = 1.0 / 60.0;
	const auto Play = [&](bool bKirana, bool bDamar, double Long, int32 Pranks = 0)
	{
		FBakSim Sim;
		Sim.bLoaded = true;
		FRandomStream Dice(Pranks);
		FBakInput Wild;
		double Turned = 0.0, Side = 0.0;
		for (double Time = 0.0; Time < Long && !Sim.bDone; Time += Dt)
		{
			FBakInput Now = Sim.GetWish();
			// Orang butuh waktu untuk berjalan dari dinding ke dinding.
			Side = FMath::FInterpConstantTo(Side, Now.Weight, Dt, 1.1);
			Now.Weight = Side;
			if (!bKirana)
			{
				Now.Weight = 0.0;
				Now.bScoop = Now.bHatch = Now.bTug = false;
			}
			if (!bDamar)
			{
				Now.Gate = -1;
				Now.bTow = false;
			}
			if (Pranks)
			{
				Turned -= Dt;
				if (Turned < 0.0)
				{
					Turned = Dice.FRandRange(0.3, 2.5);
					Wild.Gate = Dice.RandRange(-1, 3);
					Wild.bTow = Dice.FRand() < 0.5;
					Wild.Hand = Sim.X + Dice.FRandRange(-300.0, 300.0);
					Wild.Weight = Dice.FRandRange(-1.0, 1.0);
					Wild.bScoop = Dice.FRand() < 0.4;
					Wild.bHatch = Dice.FRand() < 0.4;
					Wild.bTug = Dice.FRand() < 0.4;
				}
				if (FMath::Fmod(Time, 40.0) < 12.0)
				{
					Now = Wild;
				}
			}
			Sim.Advance(Dt, Now);
			EBakEvent Event;
			while (Sim.Take(Event)) {}
			if (!FMath::IsFinite(Sim.X) || Sim.Ship < 0.0 || Sim.Ship > 1.0 || FMath::Abs(Sim.Roll) > 1.01 || Sim.X > FBakSim::End + 1.0)
			{
				AddError(FString::Printf(TEXT("keadaan rusak di detik %.1f: X %.0f air %.2f oleng %.2f"), Time, Sim.X, Sim.Ship, Sim.Roll));
				break;
			}
		}
		return Sim;
	};
	const FBakSim Good = Play(true, true, 240.0);
	TestTrue(FString::Printf(TEXT("berdua sampai, X %.0f bak %d air %.2f"), Good.X, Good.Chamber, Good.Ship), Good.bDone);
	TestEqual(TEXT("berdua tidak tenggelam"), Good.Sinks, 0);
	AddInfo(FString::Printf(TEXT("lama %.0f detik, menimba %d"), Good.Time, Good.Scoops));
	const FBakSim Lone = Play(false, true, 240.0);
	TestTrue(FString::Printf(TEXT("Damar sendiri tidak sampai, bak %d tenggelam %d"), Lone.Chamber, Lone.Sinks), !Lone.bDone && Lone.Chamber <= 1);
	const FBakSim Idle = Play(true, false, 120.0);
	TestTrue(TEXT("Kirana sendiri tidak ke mana-mana"), Idle.Chamber == -1);
	for (int32 Seed = 1; Seed <= 30; ++Seed)
	{
		const FBakSim Wild = Play(true, true, 1500.0, Seed);
		TestTrue(FString::Printf(TEXT("benih %d tetap bisa selesai, X %.0f bak %d air %.2f"), Seed, Wild.X, Wild.Chamber, Wild.Ship), Wild.bDone);
	}

	// Pintu belakang terbuka: airnya cuma lewat.
	FBakSim Leaky;
	Leaky.StartAt(0);
	FBakInput Front;
	Front.Gate = 1;
	for (int32 Index = 0; Index < 90; ++Index)
	{
		Leaky.Advance(Dt, Front);
	}
	for (int32 Index = 0; Index < 1200; ++Index)
	{
		Leaky.Advance(Dt, FBakInput());
	}
	TestTrue(FString::Printf(TEXT("tanpa ditutup belakangnya tidak naik, %.2f"), Leaky.Fill[0]), Leaky.Fill[0] < 0.2 && !Leaky.CanPass(1));

	// Saluran atas: yang ringan mentok di jembatan, yang berat kandas di ambang.
	FBakSim High;
	High.StartAt(3);
	FBakInput Tow;
	Tow.bTow = true;
	for (int32 Index = 0; Index < 1800; ++Index)
	{
		Tow.Hand = High.X + FBakSim::Rope;
		High.Advance(Dt, Tow);
	}
	TestTrue(TEXT("rumah ringan mentok di jembatan"), !High.bUnder && High.X < FBakSim::Bridge);
	High.Ship = 0.6;
	for (int32 Index = 0, Left = 60; Index < 2400 && Left > 0; ++Index)
	{
		Tow.Hand = High.X + FBakSim::Rope;
		High.Advance(Dt, Tow);
		Left -= High.X > FBakSim::Sill - FBakSim::Raft - 2.0;
	}
	TestTrue(FString::Printf(TEXT("rumah berat kandas di ambang, X %.0f"), High.X), High.bUnder && High.X < FBakSim::Sill && !High.bDone);
	for (int32 Index = 0; Index < 2400 && High.Sinks == 0; ++Index)
	{
		Tow.Hand = High.X + FBakSim::Rope;
		High.Advance(Dt, Tow);
	}
	TestEqual(TEXT("yang terlalu berat dan dibiarkan akhirnya tenggelam"), High.Sinks, 1);

	for (int32 Which = 0; Which <= FBakSim::Chambers; ++Which)
	{
		FBakSim Late;
		Late.StartAt(Which);
		double Side = 0.0;
		for (double Time = 0.0; Time < 240.0 && !Late.bDone; Time += Dt)
		{
			FBakInput Now = Late.GetWish();
			Now.Weight = Side = FMath::FInterpConstantTo(Side, Now.Weight, Dt, 1.1);
			Late.Advance(Dt, Now);
		}
		TestTrue(FString::Printf(TEXT("dilanjutkan dari bak %d bisa selesai"), Which), Late.bDone);
	}
	return true;
}

#endif
