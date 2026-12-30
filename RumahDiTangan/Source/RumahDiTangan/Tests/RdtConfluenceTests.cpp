#include "Misc/AutomationTest.h"
#include "RdtConfluenceRules.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	constexpr double Tick = 1.0 / 60.0;

	/** Dorongan ke pegangan kering berikutnya. */
	FVector2D Push(const FHoldWall& Wall, bool bDown)
	{
		const FIntPoint Way = Wall.Best();
		return FVector2D(Way.X, bDown ? -Way.Y : Way.Y);
	}

	bool Saw(FConfluenceSim& Sim, EConfluenceEvent Wanted)
	{
		EConfluenceEvent Event;
		bool bSaw = false;
		while (Sim.Take(Event))
		{
			bSaw |= Event == Wanted;
		}
		return bSaw;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtTempuranHoldTest, "Rdt.Tempuran.Pegangan", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FRdtTempuranHoldTest::RunTest(const FString&)
{
	for (const FHoldWall& Wall : {FHoldWall::Roots(), FHoldWall::Cliff()})
	{
		for (int32 Row = 0; Row < Wall.Rows; ++Row)
		{
			int32 Wet = 0;
			for (int32 Lane = 0; Lane < FHoldWall::Lanes; ++Lane)
			{
				Wet += Wall.At(Row, Lane) == TCHAR('x');
				if (Wall.At(Row, Lane) == TCHAR('o'))
				{
					FHoldWall Here = Wall;
					Here.Row = Row;
					Here.Lane = Lane;
					TestFalse(FString::Printf(TEXT("dari baris %d jalur %d ada jalan kering"), Row, Lane), Here.Best() == FIntPoint::ZeroValue);
				}
			}
			TestFalse(TEXT("tempat bertumpu tidak licin"), Wall.Rests.Contains(Row) && Wet > 0);
		}
	}
	FConfluenceSim Sim;
	Sim.bBusy = true;
	FConfluenceInput Input;
	Input.Eye = FVector(0.0, 300.0, 1300.0);
	// Lampunya menyorot ke lembah: Damar tidak mau melangkah.
	Sim.View = FVector2D(0.0, 30.0);
	for (int32 Index = 0; Index < 300; ++Index)
	{
		Input.Move = Push(Sim.Roots, true);
		Sim.Advance(Tick, Input);
	}
	TestTrue(TEXT("gelap berarti menunggu"), Sim.Roots.Row == 0 && Saw(Sim, EConfluenceEvent::Dark));
	double Long = 0.0;
	for (; Long < 60.0 && !Sim.Roots.IsEnd(); Long += Tick)
	{
		Input.Eye = Sim.GetClimber() + FVector(0.0, 300.0, 100.0);
		Sim.Eye = Input.Eye;
		// Sorotnya cuma cukup untuk satu jalur, jadi harus pegangan yang benar-benar dituju.
		const FIntPoint Next = Sim.Roots.IsStill() ? Sim.Roots.Best() : FIntPoint::ZeroValue;
		Sim.AimAt(Sim.GetHold(Sim.Roots, (Sim.Roots.Lane + Next.X - 1) * FHoldWall::LaneWide, Sim.Roots.Row + Next.Y));
		Input.Move = Push(Sim.Roots, true);
		Sim.Advance(Tick, Input);
	}
	TestTrue(TEXT("sampai bawah tanpa terpeleset"), Sim.Roots.IsEnd() && Sim.Falls == 0 && Long < 20.0);
	// Pegangan licin melepasnya, lalu ia kembali ke tempat bertumpu.
	Sim.Roots = FHoldWall::Roots();
	Sim.Roots.Row = Sim.Roots.FromRow = 1;
	for (int32 Index = 0; Index < 40; ++Index)
	{
		Sim.Eye = Input.Eye = Sim.GetClimber() + FVector(0.0, 300.0, 100.0);
		Sim.AimAt(Sim.GetHold(Sim.Roots, -150.0, 2));
		Input.Move = FVector2D(-1.0, -1.0);
		Sim.Advance(Tick, Input);
	}
	TestTrue(TEXT("yang licin melepas"), Sim.Falls == 1 && Sim.Roots.Slip >= 0.0);
	Input.Move = FVector2D::ZeroVector;
	for (int32 Index = 0; Index < 120; ++Index)
	{
		Sim.Advance(Tick, Input);
	}
	TestTrue(TEXT("kembali ke tempat bertumpu"), Sim.Roots.IsStill() && Sim.Roots.Row == 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtTempuranSearchTest, "Rdt.Tempuran.Sorot", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FRdtTempuranSearchTest::RunTest(const FString&)
{
	FConfluenceSim Sim;
	Sim.Enter(EConfluence::Lighthouse);
	FConfluenceInput Input;
	Input.Eye = Sim.Eye = RdtConfluence::Cradle + FVector(0.0, 50.0, 30.0);
	for (int32 Index = 0; Index < FConfluenceSim::Blades + FConfluenceSim::Decoys; ++Index)
	{
		const FVector Spot = Index < FConfluenceSim::Blades ? FConfluenceSim::GetBlade(Index) : FConfluenceSim::GetDecoy(Index - FConfluenceSim::Blades);
		Sim.AimAt(Spot);
		TestTrue(TEXT("sorotnya sampai"), Sim.IsLit(Spot));
		Sim.bLens = false;
		for (int32 Step = 0; Step < 90; ++Step)
		{
			Sim.Advance(Tick, Input);
		}
		TestEqual(TEXT("tanpa yang melihat tidak ketemu"), int32(Sim.Found) + Sim.Fooled, FMath::Min((1 << Index) - 1, 7) + FMath::Max(0, (1 << FMath::Max(0, Index - 3)) - 1));
		Sim.bLens = true;
		for (int32 Step = 0; Step < 60; ++Step)
		{
			Sim.Advance(Tick, Input);
		}
	}
	TestTrue(TEXT("semua ketemu"), Sim.Found == 7 && Sim.Fooled == 3);
	TestFalse(TEXT("gancunya tetap harus diambil"), Sim.KnowsAll());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtTempuranLogTest, "Rdt.Tempuran.Batang", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FRdtTempuranLogTest::RunTest(const FString&)
{
	for (const bool bWater : {false, true})
	{
		FConfluenceSim Sim;
		Sim.Enter(EConfluence::Log);
		FConfluenceInput Input;
		Input.Eye = Sim.Eye = RdtConfluence::Cradle + FVector(0.0, 50.0, 30.0);
		double Long = 0.0;
		for (; Long < 60.0 && !(Sim.Blade & 1); Long += Tick)
		{
			Sim.bBusy = true;
			Sim.bValve = bWater;
			Sim.Want = bWater ? 1.0 : 0.0;
			// Kirana cuma sempat membidik sesekali.
			if (FMath::Fmod(Long, 6.0) < Tick)
			{
				Sim.AimAt(Sim.GetWhirl() - FVector(0.0, 150.0, 0.0));
			}
			Input.Move = FVector2D(FMath::Clamp(-(Sim.Lean * 2.2 + Sim.LeanSpeed * 1.1), -1.0, 1.0), 0.0);
			Input.bPress = Sim.CanHook();
			Sim.Advance(Tick, Input);
		}
		TestEqual(TEXT("bilah pertama cuma terjangkau dengan air"), bool(Sim.Blade & 1), bWater);
		TestTrue(TEXT("batangnya bisa diimbangi"), Sim.Falls == 0);
	}
	FConfluenceSim Idle;
	Idle.Enter(EConfluence::Log);
	Idle.bBusy = Idle.bValve = true;
	Idle.Want = 1.0;
	for (int32 Index = 0; Index < 1800 && Idle.bBusy; ++Index)
	{
		Idle.Advance(Tick, FConfluenceInput());
	}
	TestTrue(TEXT("yang diam tercebur"), Idle.Falls == 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtTempuranCrowTest, "Rdt.Tempuran.Gagak", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FRdtTempuranCrowTest::RunTest(const FString&)
{
	for (const bool bHelps : {false, true})
	{
		FConfluenceSim Sim;
		Sim.Enter(EConfluence::Crow);
		Sim.bBusy = true;
		FConfluenceInput Input;
		Input.Eye = Sim.Eye = RdtConfluence::Cradle + FVector(0.0, 50.0, 30.0);
		double Long = 0.0;
		for (; Long < 90.0 && !Sim.Cliff.IsEnd(); Long += Tick)
		{
			Sim.AimAt(bHelps && Sim.IsCalling() ? Sim.GetCrow() : Sim.GetHold(Sim.Cliff, 0.0, Sim.Cliff.Row + 1));
			// Berhenti di tempat bertumpu sampai gagaknya jelas, seperti pemain yang hati-hati.
			Input.Move = Long < 0.5 || FMath::Fmod(Long, 1.2) < 0.2 ? Push(Sim.Cliff, false) : FVector2D::ZeroVector;
			Sim.Advance(Tick, Input);
		}
		if (bHelps)
		{
			TestTrue(TEXT("sampai atas tanpa disambar"), Sim.Cliff.IsEnd() && Sim.Falls == 0);
		}
		else
		{
			TestTrue(TEXT("tanpa diusir pasti disambar"), Sim.Falls > 0);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtTempuranLilyTest, "Rdt.Tempuran.Teratai", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FRdtTempuranLilyTest::RunTest(const FString&)
{
	FConfluenceSim Sim;
	Sim.Enter(EConfluence::Lily);
	FConfluenceInput Input;
	Input.Eye = Sim.Eye = RdtConfluence::Cradle + FVector(0.0, 50.0, 30.0);
	for (int32 Index = 0; Index + 1 < FConfluenceSim::Buds; ++Index)
	{
		TestTrue(TEXT("lompatannya wajar"), FVector::Dist2D(FConfluenceSim::GetBud(Index), FConfluenceSim::GetBud(Index == 1 ? 3 : Index + 1)) < 330.0);
	}
	// Satu sinar bergantian cukup untuk menjaga tiga bunga.
	const int32 Way[] = {0, 1, 3};
	for (int32 Step = 0; Step < 60 * 20; ++Step)
	{
		Sim.AimAt(FConfluenceSim::GetBud(Way[(Step / 60) % 3]) + FVector(0.0, 0.0, 30.0));
		Sim.Advance(Tick, Input);
		if (Step > 200)
		{
			TestTrue(TEXT("tiga bunga tetap terbuka"), Sim.Bud[0].bOpen && Sim.Bud[1].bOpen && Sim.Bud[3].bOpen);
		}
	}
	Input.Feet = FConfluenceSim::GetBud(3);
	Input.bHold = true;
	for (int32 Step = 0; Step < 200; ++Step)
	{
		Sim.Advance(Tick, Input);
	}
	TestTrue(TEXT("gerobaknya terungkit"), (Sim.Blade & 4) != 0 && Saw(Sim, EConfluenceEvent::CartUp));
	Sim.View = FVector2D(0.0, 30.0);
	for (int32 Step = 0; Step < 600; ++Step)
	{
		Sim.Advance(Tick, Input);
	}
	TestFalse(TEXT("tanpa sinar menutup"), Sim.Bud[0].bOpen || Sim.Bud[3].bOpen);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtTempuranWheelTest, "Rdt.Tempuran.Roda", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FRdtTempuranWheelTest::RunTest(const FString&)
{
	// 0 = airnya tidak pernah dibuka, 1 = dibuka penuh terus, 2 = diatur, 3 = diatur tetapi puncak rodanya gelap.
	for (int32 Way = 0; Way < 4; ++Way)
	{
		FConfluenceSim Sim;
		Sim.Enter(EConfluence::Wheel);
		FConfluenceInput Input;
		Input.Eye = Sim.Eye = RdtConfluence::WheelCradle + FVector(0.0, 50.0, 30.0);
		Sim.AimAt(Way == 3 ? RdtConfluence::WheelFoot : FConfluenceSim::GetRim(0.0));
		for (double Long = 0.0; Long < 120.0 && Sim.GetNailed() < 3; Long += Tick)
		{
			Sim.bBusy |= Sim.Thrown < 0.0;
			const int32 Near = Sim.GetNear();
			Sim.bValve = Way > 0;
			Sim.Want = Way == 1 ? 1.0 : Near >= 0 && FMath::Abs(Sim.Stand) < 40.0 ? 0.0 : 0.55;
			Input.bHold = Near >= 0;
			Input.Move = FVector2D(FMath::Clamp(Sim.Stand / 12.0, -1.0, 1.0), 0.0);
			Sim.Advance(Tick, Input);
		}
		TestEqual(TEXT("cuma yang diatur yang selesai"), Sim.GetNailed() == 3, Way == 2);
		TestEqual(TEXT("yang penuh terus melempar"), Sim.Falls > 0, Way == 1);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtTempuranScaleTest, "Rdt.Tempuran.Timbang", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FRdtTempuranScaleTest::RunTest(const FString&)
{
	for (int32 Way = 0; Way < 3; ++Way)
	{
		FConfluenceSim Sim;
		Sim.Enter(EConfluence::Scale);
		FConfluenceInput Input;
		Input.Eye = Sim.Eye = RdtConfluence::WheelCradle + FVector(0.0, 50.0, 30.0);
		Input.Move = FVector2D(0.0, 1.0);
		bool bCrossed = false;
		double Long = 0.0;
		for (; Long < 60.0 && !bCrossed; Long += Tick)
		{
			Sim.bBusy |= Sim.Sink < 0.0;
			Sim.bValve = Way > 0;
			Sim.Want = Way == 1 ? 1.0 : Sim.Level < FConfluenceSim::GetNeed(Sim.Across) + 0.05 ? 1.0 : 0.0;
			Sim.Advance(Tick, Input);
			bCrossed = Saw(Sim, EConfluenceEvent::Crossed);
		}
		TestEqual(TEXT("cuma air yang ditakar yang menyeberangkannya"), bCrossed, Way == 2);
		if (Way == 0)
		{
			TestTrue(TEXT("jembatannya menukik"), Sim.Falls > 0);
		}
	}
	return true;
}

#endif
