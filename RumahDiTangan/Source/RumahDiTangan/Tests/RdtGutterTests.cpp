#include "Misc/AutomationTest.h"
#include "RdtGutterRules.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	constexpr EAutomationTestFlags GutterFlags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	/** Pemain tiruan. Kirana berlari 300 cm per detik, jadi ia tidak pindah tempat dalam sekejap. */
	struct FPair
	{
		bool bDamar = true, bKirana = true, bBrakes = false;
		/** Terlambat bereaksi sekian detik. */
		double Late = 0.0;
		/** Yang dipilih di persimpangan. */
		int32 Choice = 1;
		double Room = FGutterSim::Middle;
		TArray<double> Past;

		FGutterInput Play(const FGutterSim& Sim, double Dt)
		{
			double Wish = Sim.Leg == FGutterSim::LastRest ? Choice * 12.0 : Sim.GetWish();
			Past.Add(Wish - Sim.GetFling());
			const int32 Back = FMath::Max(0, Past.Num() - 1 - FMath::RoundToInt32(Late / Dt));
			const double Need = FMath::Clamp(Past[Back] / 24.0, -1.0, 1.0);
			FGutterInput Now;
			const bool bRest = Sim.Phase == FGutterSim::EPhase::Rest;
			Now.bPush = bDamar && bRest;
			Now.Lean = bDamar && !bRest ? Need : 0.0;
			Now.bBrake = bBrakes && Sim.NextGate() && Sim.NextGate()->Kind == EGutterGate::Post && Sim.GetEta() < 1.4;
			const double Goal = FGutterSim::Middle + FGutterSim::Reach * (bRest ? FGutterSim::HookSide(Sim.Rest) : Need);
			if (bKirana)
			{
				Room += FMath::Clamp(Goal - Room, -300.0 * Dt, 300.0 * Dt);
			}
			Now.Kirana = Room;
			return Now;
		}
	};

	/** Sampai mendarat, jatuh sekian kali, atau waktunya habis. */
	double RunGutter(FGutterSim& Sim, FPair& Pair, double Seconds, int32 MostFalls = 1, double Fps = 60.0)
	{
		double Time = 0.0;
		for (; Time < Seconds && Sim.Phase != FGutterSim::EPhase::Landed && Sim.Falls < MostFalls; Time += 1.0 / Fps)
		{
			Sim.Advance(1.0 / Fps, Pair.Play(Sim, 1.0 / Fps));
		}
		return Time;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtGutterTrackTest, "Rdt.Talang.Jalur", GutterFlags)
bool FRdtGutterTrackTest::RunTest(const FString&)
{
	for (int32 Index = 0; Index < FGutterSim::Legs; ++Index)
	{
		const FGutterLeg& Leg = FGutterSim::GetLeg(Index);
		double Last = 1.0e9;
		for (double S = 0.0; S <= Leg.Long; S += 25.0)
		{
			const double Height = FGutterSim::At(Index, S).Z;
			TestTrue(TEXT("talangnya selalu turun"), Height <= Last + 0.01);
			Last = Height;
		}
		for (int32 Gate = 1; Gate < Leg.GateCount; ++Gate)
		{
			TestTrue(TEXT("sempat bersiap di antara dua halangan"), (Leg.Gates[Gate].At - Leg.Gates[Gate - 1].At) / Leg.Speed > 0.95);
		}
		if (Leg.GateCount > 0 && Index < FGutterSim::Rests)
		{
			TestTrue(TEXT("sempat bersiap sesudah lepas dari dudukan"), Leg.Gates[0].At / Leg.Speed > 1.2);
		}
	}
	for (int32 Index = 0; Index < FGutterSim::LastRest; ++Index)
	{
		TestTrue(TEXT("ujungnya menyambung"), FGutterSim::At(Index, 1.0e6).Equals(FGutterSim::At(Index + 1, 0.0), 0.5));
	}
	TestTrue(TEXT("dua cabang berangkat dari titik yang sama"), FGutterSim::At(4, 0.0).Equals(FGutterSim::At(5, 0.0), 0.5));
	TestTrue(TEXT("dan berakhir sama rendah"), FMath::IsNearlyEqual(FGutterSim::At(4, 1.0e6).Z, FGutterSim::At(5, 1.0e6).Z, 1.0));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtGutterTogetherTest, "Rdt.Talang.Berdua", GutterFlags)
bool FRdtGutterTogetherTest::RunTest(const FString&)
{
	for (const int32 Choice : {1, -1})
	{
		for (const double Late : {0.0, 0.2})
		{
			FGutterSim Sim;
			FPair Pair;
			Pair.Choice = Choice;
			Pair.Late = Late;
			const double Time = RunGutter(Sim, Pair, 200.0);
			TestTrue(FString::Printf(TEXT("berdua sampai di bawah, cabang %d, terlambat %.1f: ruas %d, %.0f cm, %.1f derajat"), Choice, Late, Sim.Leg, Sim.S, Sim.Roll), Sim.Phase == FGutterSim::EPhase::Landed);
			TestEqual(TEXT("cabangnya sesuai condongnya"), Sim.Leg, Choice > 0 ? FGutterSim::SteepLeg : FGutterSim::GentleLeg);
			AddInfo(FString::Printf(TEXT("cabang %d terlambat %.1f: %.0f detik, tergesek %d dari %d"), Choice, Late, Time, Sim.Grazes, Sim.Grazes + Sim.Cleans));
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtGutterAloneTest, "Rdt.Talang.TidakBisaSendirian", GutterFlags)
bool FRdtGutterAloneTest::RunTest(const FString&)
{
	for (const bool bDamar : {true, false})
	{
		FGutterSim Still;
		FPair One;
		One.bDamar = bDamar;
		One.bKirana = !bDamar;
		RunGutter(Still, One, 20.0);
		TestTrue(TEXT("kaitnya tidak lepas oleh satu orang"), Still.Phase == FGutterSim::EPhase::Rest);
		// Dilepas berdua, lalu salah satunya berhenti membantu.
		for (int32 Try = 0; Try < 5; ++Try)
		{
			FGutterSim Sim;
			Sim.Tries = Try;
			FPair Pair;
			while (Sim.Phase == FGutterSim::EPhase::Rest)
			{
				Sim.Advance(1.0 / 60.0, Pair.Play(Sim, 1.0 / 60.0));
			}
			Pair.bDamar = bDamar;
			Pair.bKirana = !bDamar;
			Pair.Room = FGutterSim::Middle;
			RunGutter(Sim, Pair, 60.0);
			TestTrue(TEXT("jatuh di celah pertama, sebanyak apa pun percobaannya"), Sim.Falls == 1 && Sim.Fault == EGutterGate::Slit && Sim.Leg == 0);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtGutterBendTest, "Rdt.Talang.Tikungan", GutterFlags)
bool FRdtGutterBendTest::RunTest(const FString&)
{
	// Tikungan pertama ruas pertama: dibiarkan = kena tiang. Mengerem, atau salah satu melawan, cukup.
	auto Try = [](double Lean, double Kirana, bool bBrake)
	{
		FGutterSim Sim;
		Sim.Phase = FGutterSim::EPhase::Ride;
		Sim.S = 1300.0;
		Sim.V = 560.0;
		Sim.Gate = 1;
		FGutterInput Now;
		Now.Lean = Lean;
		Now.Kirana = Kirana;
		Now.bBrake = bBrake;
		while (Sim.Gate < 2 && Sim.Phase == FGutterSim::EPhase::Ride)
		{
			Sim.Advance(1.0 / 60.0, Now);
		}
		return Sim.Cleans == 1;
	};
	TestFalse(TEXT("dibiarkan: tidak bersih"), Try(0.0, FGutterSim::Middle, false));
	TestTrue(TEXT("Damar melawan"), Try(0.8, FGutterSim::Middle, false));
	TestTrue(TEXT("Kirana melawan"), Try(0.0, 280.0, false));
	TestTrue(TEXT("mengerem"), Try(0.0, FGutterSim::Middle, true));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtGutterFallTest, "Rdt.Talang.JatuhDanUlang", GutterFlags)
bool FRdtGutterFallTest::RunTest(const FString&)
{
	FGutterSim Sim;
	Sim.Start(2);
	Sim.Phase = FGutterSim::EPhase::Ride;
	FGutterInput Idle;
	Idle.Kirana = FGutterSim::Middle;
	for (int32 Tick = 0; Tick < 60 * 8 && Sim.Falls == 0; ++Tick)
	{
		Sim.Advance(1.0 / 60.0, Idle);
	}
	TestEqual(TEXT("jatuh sekali"), Sim.Falls, 1);
	Sim.Advance(0.2, Idle);
	for (int32 Tick = 0; Tick < 180; ++Tick)
	{
		Sim.Advance(1.0 / 60.0, Idle);
	}
	TestTrue(TEXT("kembali ke dudukan terakhir"), Sim.Phase == FGutterSim::EPhase::Rest && Sim.Leg == 2 && Sim.S == 0.0 && Sim.Gate == 0);

	// Rem yang ditahan terus akhirnya lepas, lalu dingin lagi.
	FGutterSim Hot;
	Hot.Phase = FGutterSim::EPhase::Ride;
	FGutterInput Hold;
	Hold.bBrake = true;
	Hold.Kirana = FGutterSim::Middle;
	bool bSlipped = false;
	for (int32 Tick = 0; Tick < 60 * 3; ++Tick)
	{
		Hot.Gate = 0;
		Hot.S = 100.0;
		Hot.Advance(1.0 / 60.0, Hold);
		bSlipped |= Hot.bHot;
	}
	TestTrue(TEXT("sandalnya kepanasan"), bSlipped);

	// Halangan yang terlewat dalam satu bingkai panjang tetap diperiksa.
	FGutterSim Slow;
	Slow.Phase = FGutterSim::EPhase::Ride;
	for (int32 Tick = 0; Tick < 40 && Slow.Falls == 0; ++Tick)
	{
		Slow.Advance(0.25, Idle);
	}
	TestEqual(TEXT("bingkai lambat tidak melompati celah"), Slow.Falls, 1);
	return true;
}

#endif
