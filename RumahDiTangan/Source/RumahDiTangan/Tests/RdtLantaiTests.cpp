// Uji hitungan lantai atas: perabotnya bisa dikendalikan, dan tidak ada lubang yang bisa dilompati sendirian.
#include "Misc/AutomationTest.h"
#include "RdtLantaiRules.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtLantaiTest, "Rdt.Lantai.Main", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FRdtLantaiTest::RunTest(const FString&)
{
	using namespace RdtLantai;
	constexpr double Dt = 1.0 / 60.0;
	/** Lompatan biasa 0,67 detik dengan laju jalan 300, ditambah pegangan kaki di bibirnya. */
	constexpr double Reach = 235.0;
	const auto Bring = [&](FLantaiSim& Sim, int32 Index, double Goal, double Most, double Long)
	{
		FVector2D Tilt = FVector2D::ZeroVector;
		double Time = 0.0, Still = 0.0;
		for (; Time < Long && Still < 0.4; Time += Dt)
		{
			Tilt = RdtTilt::StepTilt(Tilt, FVector2D(Sim.Drive(Index, Goal, Most) * RdtTilt::MaxTiltDeg, 0.0), Dt);
			Sim.Advance(Dt, Tilt);
			Still = FMath::Abs(Sim.X[Index] - Goal) < 26.0 && FMath::Abs(Sim.V[Index]) < 12.0 ? Still + Dt : 0.0;
		}
		return Time;
	};
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const FThing& One = Things[Index];
		FLantaiSim Sim;
		const double There = Bring(Sim, Index, One.From, 150.0, 20.0), Back = Bring(Sim, Index, One.To, 150.0, 20.0), Middle = Bring(Sim, Index, 0.5 * (One.From + One.To), 150.0, 20.0);
		AddInfo(FString::Printf(TEXT("utuh perabot %d: ke kiri %.1f, ke kanan %.1f, ke tengah %.1f detik"), Index, There, Back, Middle));
		TestTrue(FString::Printf(TEXT("perabot %d bisa dibawa ke mana saja"), Index), There < 12.0 && Back < 12.0 && Middle < 12.0);
	}
	// Miring sekeras-kerasnya membuat yang beroda menabrak; miring pelan tidak.
	for (const double Deg : {9.0, 35.0})
	{
		FLantaiSim Sim;
		double Worst = 0.0;
		for (double Time = 0.0; Time < 9.0; Time += Dt)
		{
			Sim.Advance(Dt, FVector2D(-Deg, 0.0));
			Worst = FMath::Max(Worst, Sim.Hit[0]);
		}
		TestEqual(FString::Printf(TEXT("miring %.0f derajat menabrak keras: %.0f"), Deg, Worst), Worst > FLantaiSim::CrashSpeed, Deg > 20.0);
	}
	// Tidak ada yang bisa dilewati selama perabotnya diam di tempat semula, di ujung mana pun.
	const auto Gap = [&](double From, double To, int32 Index, double At)
	{
		const double L = At - Things[Index].HalfX, R = At + Things[Index].HalfX;
		return FMath::Max(FMath::Max(0.0, L - From), FMath::Max(0.0, To - R));
	};
	const TTuple<double, double, int32> Holes[] = {{-20.0, 430.0, 1}, {-510.0, -180.0, 2}, {-480.0, 430.0, 3}};
	for (const TTuple<double, double, int32>& Hole : Holes)
	{
		const FThing& One = Things[Hole.Get<2>()];
		double Best = 1.0e6;
		for (double At = One.From; At <= One.To; At += 5.0)
		{
			Best = FMath::Min(Best, Gap(Hole.Get<0>(), Hole.Get<1>(), Hole.Get<2>(), At));
		}
		TestTrue(FString::Printf(TEXT("lubang %.0f: yang diam di ujung tidak cukup"), Hole.Get<0>()), FMath::Min(Gap(Hole.Get<0>(), Hole.Get<1>(), Hole.Get<2>(), One.From), Gap(Hole.Get<0>(), Hole.Get<1>(), Hole.Get<2>(), One.To)) > Reach);
		TestTrue(FString::Printf(TEXT("lubang %.0f: lompatannya %.0f cm"), Hole.Get<0>(), Best), Hole.Get<2>() == 3 || Best < 0.8 * Reach);
	}
	TestTrue(TEXT("lompatan dari kasur melewati baloknya"), FLantaiSim::Spring * FLantaiSim::Spring / 1962.0 > BeamTop - Things[3].Top + 25.0);
	return true;
}

#endif
