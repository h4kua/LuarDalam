// Uji hitungan balai dan angkot: bisa ditamatkan berdua, dan tidak pernah bisa ditamatkan sendirian.
#include "Misc/AutomationTest.h"
#include "RdtAngkotRules.h"
#include "RdtBalaiRules.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtBalaiTest, "Rdt.Balai.Main", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FRdtBalaiTest::RunTest(const FString&)
{
	constexpr double Dt = 1.0 / 60.0;
	const auto Play = [&](bool bKirana, bool bDamar, double Long)
	{
		FBalaiSim Sim;
		Sim.Start(0);
		// Pindah tiang butuh waktu lari, sama seperti di permainannya.
		int32 Goal = -1;
		double Walk = 0.0;
		for (double Time = 0.0; Time < Long && !Sim.bDone; Time += Dt)
		{
			FBalaiInput Now = Sim.GetWish();
			Walk = FMath::Max(0.0, Walk - Dt);
			if (Walk <= 0.0 && Now.Pole != Goal && (Goal < 0 || Sim.Holding == Goal || Sim.bSpent))
			{
				Goal = Now.Pole;
				Walk = 1.3;
			}
			Now.Pole = Walk > 0.0 ? -1 : Goal;
			Now.Shadow = bKirana ? Now.Shadow : FVector2D::ZeroVector;
			Now.Pole = bDamar ? Now.Pole : -1;
			Sim.Advance(Dt, Now);
			EBalaiEvent Event;
			while (Sim.Take(Event)) {}
		}
		return Sim;
	};
	const FBalaiSim Both = Play(true, true, 400.0), Alone = Play(true, false, 200.0), Him = Play(false, true, 200.0);
	AddInfo(FString::Printf(TEXT("berdua %.0f detik, jongkok %d, lemas %d, takut %d"), Both.Time, Both.Ducks, Both.Drops, Both.Scares));
	TestTrue(TEXT("berdua selesai"), Both.bDone);
	TestTrue(TEXT("tidak terlalu singkat"), Both.Time > 60.0);
	TestTrue(TEXT("tidak terlalu lama"), Both.Time < 260.0);
	TestTrue(TEXT("kucingnya lewat"), Both.bCatCame);
	TestTrue(TEXT("Kirana sendirian tertahan"), !Alone.bDone && Alone.Round == 0);
	TestTrue(TEXT("Damar sendirian tertahan"), !Him.bDone && Him.Round == 0);
	FBalaiSim Big;
	Big.Start(1);
	FBalaiInput Close;
	Close.Shadow = FVector2D(0.0, 1.0);
	for (int32 Index = 0; Index < 240; ++Index)
	{
		Big.Advance(Dt, Close);
	}
	TestTrue(TEXT("kebesaran menakutkan"), Big.Scares > 0);
	const auto Count = [](FBalaiSim& Sim, EBalaiEvent Kind)
	{
		int32 Found = 0;
		EBalaiEvent Event;
		while (Sim.Take(Event)) { Found += Event == Kind; }
		return Found;
	};
	TestTrue(TEXT("menempel di lampu membuat Kirana pingsan"), Count(Big, EBalaiEvent::Burnt) > 0);
	FBalaiSim Loose;
	Loose.Start(1);
	FBalaiInput Wrong;
	Wrong.Pole = 1;
	Wrong.Steady = 1.0;
	for (int32 Index = 0; Index < 60 * 3; ++Index)
	{
		Loose.Advance(Dt, Wrong);
	}
	TestTrue(TEXT("tiang yang dimiringkan menimpa Damar"), Count(Loose, EBalaiEvent::Topple) > 0);
	FBalaiSim Learn;
	Learn.Start(0);
	Wrong.Shadow = FVector2D(0.0, 1.0);
	for (int32 Index = 0; Index < 60 * 12; ++Index)
	{
		Learn.Advance(Dt, Wrong);
	}
	int32 Hurts = 0;
	for (EBalaiEvent Event; Learn.Take(Event);)
	{
		Hurts += Event == EBalaiEvent::Topple || Event == EBalaiEvent::Burnt;
	}
	TestTrue(TEXT("rombongan pertama untuk belajar, tidak ada yang pingsan"), Hurts == 0 && Learn.Drops > 0);
	FBalaiSim Tired;
	Tired.Start(0);
	FBalaiInput Holds;
	Holds.Pole = 1;
	for (int32 Index = 0; Index < 60 * (FBalaiSim::ArmLong + 0.5); ++Index)
	{
		Tired.Advance(Dt, Holds);
	}
	TestTrue(TEXT("lengannya ada batasnya"), Tired.Drops > 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtAngkotTest, "Rdt.Angkot.Main", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FRdtAngkotTest::RunTest(const FString&)
{
	constexpr double Dt = 1.0 / 60.0;
	const auto Play = [&](EAngkotStage From, bool bKirana, bool bDamar, double Long)
	{
		FAngkotSim Sim;
		Sim.Start(From);
		for (double Time = 0.0; Time < Long && Sim.Stage != EAngkotStage::Done; Time += Dt)
		{
			FAngkotInput Now = Sim.GetWish();
			if (!bKirana)
			{
				Now.Rope = -1;
				Now.bPull = Now.bDuck = false;
				Now.Lean = 0.0;
				Now.Throw = 0;
			}
			if (!bDamar)
			{
				Now.Damar = Now.Aim = 0.0;
			}
			Sim.Advance(Dt, Now);
			EAngkotEvent Event;
			while (Sim.Take(Event)) {}
		}
		return Sim;
	};
	const FAngkotSim Both = Play(EAngkotStage::Ropes, true, true, 500.0);
	AddInfo(FString::Printf(TEXT("berdua %.0f detik, jatuh %d, meleset %d, lolos %d"), Both.Time, Both.Falls, Both.Misses, Both.Dodges));
	TestTrue(TEXT("berdua selesai"), Both.Stage == EAngkotStage::Done);
	TestEqual(TEXT("yang tepat tidak pernah jatuh"), Both.Falls, 0);
	TestEqual(TEXT("semua halangan lewat"), Both.Dodges, FAngkotSim::GetSnags().Num());
	TestTrue(TEXT("tidak terlalu singkat"), Both.Time > 90.0);
	TestTrue(TEXT("talinya butuh Kirana"), Play(EAngkotStage::Ropes, false, true, 150.0).Stage == EAngkotStage::Ropes);
	TestTrue(TEXT("kabutnya butuh Kirana"), Play(EAngkotStage::Fog, false, true, 150.0).Stage == EAngkotStage::Fog);
	TestTrue(TEXT("tanjakannya butuh Damar"), Play(EAngkotStage::Climb, true, false, 120.0).Stage == EAngkotStage::Climb);
	TestTrue(TEXT("tanjakannya butuh Kirana"), Play(EAngkotStage::Climb, false, true, 120.0).Stage == EAngkotStage::Climb);
	// Kirana pingsan di kabut sambil talinya kendor: rumahnya terguling juga, jadi dua-duanya kena.
	FAngkotSim Down;
	Down.Start(EAngkotStage::Fog);
	Down.Struck = 0.0;
	Down.bLoose[1] = true;
	Down.Slack[1] = 0.4;
	FAngkotInput Out;
	Out.bWaits = true;
	for (int32 Index = 0; Index < 60 * 7; ++Index)
	{
		Down.Advance(Dt, Out);
	}
	TestTrue(TEXT("tali yang ditinggal waktu Kirana pingsan ikut lepas"), Down.Falls > 0);
	// Merebah terus-terusan tidak bisa jadi jalan pintas.
	FAngkotSim Lying;
	Lying.Start(EAngkotStage::Fog);
	FAngkotInput Flat;
	Flat.bDuck = true;
	double Least = 1.0;
	for (int32 Index = 0; Index < 60 * 4; ++Index)
	{
		Lying.Advance(Dt, Flat);
		Least = Index > 60 ? FMath::Min(Least, Lying.Duck) : Least;
	}
	TestTrue(TEXT("merebah ada batasnya"), Least < 0.5);
	return true;
}

#endif
