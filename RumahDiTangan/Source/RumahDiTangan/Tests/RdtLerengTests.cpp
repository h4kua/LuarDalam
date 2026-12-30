// Uji hitungan lereng longsor: bisa ditamatkan berdua, tidak bisa tanpa Kirana, celahnya adil, dan yang jatuh selalu bisa diulang.
#include "Misc/AutomationTest.h"
#include "RdtLerengRules.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtLerengTest, "Rdt.Lereng.Main", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FRdtLerengTest::RunTest(const FString&)
{
	constexpr double Dt = 1.0 / 60.0;
	FString Trail;
	const auto Play = [&](bool bKirana, bool bEasy, double Long, int32 Pranks = 0)
	{
		FLerengSim Sim;
		Sim.bEasy = bEasy;
		Sim.StartAt(-1);
		FRandomStream Dice(Pranks);
		double X = -150.0, Z = 0.0, VX = 0.0, VZ = 0.0, Down = 0.0;
		bool bGround = true;
		for (double Time = 0.0; Time < Long && !Sim.bDone; Time += Dt)
		{
			const FLerengSim::FWish Wish = Sim.GetWish(X, bGround);
			FLerengInput Now;
			Now.X = X;
			Now.Z = Z;
			Now.bGround = bGround;
			Now.bDown = Down > 0.0;
			const bool bWild = Pranks && FMath::Fmod(Time, 20.0) < 5.0;
			Now.bThrow = bKirana && (bWild ? Dice.FRand() < 0.05 : Wish.bThrow);
			Now.bHold = bKirana && (bWild ? Dice.FRand() < 0.5 : Wish.bHold);
			Now.Aim = bWild ? Dice.RandRange(-1, 1) : Wish.Aim;
			Now.bClimb = Wish.bClimb && FMath::Fmod(Time, 0.2) < Dt;
			Down -= Dt;
			if (Sim.Hanging >= 0.0 || Down > 0.0)
			{
				VX = VZ = 0.0;
			}
			else
			{
				if (bGround)
				{
					VX = Wish.bGo ? 330.0 : 0.0;
					if (bWild ? Dice.FRand() < 0.03 : Wish.bJump)
					{
						VZ = Sim.CanPull(X) ? FLerengSim::PullHop : FLerengSim::Hop;
						VX = Sim.CanPull(X) ? FLerengSim::PullSpeed : FLerengSim::RunSpeed;
						bGround = false;
					}
				}
				X += VX * Dt;
				if (!bGround)
				{
					VZ -= 980.0 * Dt;
					Z += VZ * Dt;
				}
				// Pijakan di bawah kakinya.
				TOptional<double> Floor;
				if (X < 20.0 || X > FLerengSim::GetEnd() - 20.0)
				{
					Floor = 0.0;
				}
				for (int32 Index = 0; Index < Sim.GetSlabs().Num(); ++Index)
				{
					const FSlab& Slab = Sim.GetSlabs()[Index];
					if (X > Slab.From - 20.0 && X < Slab.To + 20.0 && Sim.GetTop(Index).IsSet())
					{
						Floor = Sim.GetTop(Index);
					}
				}
				const bool bLands = Floor && VZ <= 0.0 && Z <= *Floor + 4.0 && Z > *Floor - 40.0;
				bGround = bLands;
				if (bLands)
				{
					Z = *Floor;
					VZ = 0.0;
				}
			}
			Sim.Advance(Dt, Now);
			const auto Return = [&](int32 To)
			{
				X = To < 0 ? -80.0 : Sim.GetSlabs()[To].GetMid();
				Z = To < 0 ? 0.0 : Sim.GetTop(To).Get(0.0);
				bGround = true;
			};
			ELerengEvent Event;
			while (Sim.Take(Event))
			{
				if (Event == ELerengEvent::Swept || Event == ELerengEvent::Hang || Event == ELerengEvent::Hit)
				{
					Trail += FString::Printf(TEXT(" %d:%.0f/%.0f@%.0f"), int32(Event), X, Z, Time);
				}
				if (Event == ELerengEvent::Swept)
				{
					Down = 3.0;
					Return(Sim.Rest);
				}
				else if (Event == ELerengEvent::Hit)
				{
					Down = 3.0;
				}
				else if (Event == ELerengEvent::Climb)
				{
					Return(Sim.Ledge);
				}
			}
		}
		return Sim;
	};

	const FLerengSim Both = Play(true, false, 400.0);
	TestTrue(TEXT("berdua sampai seberang"), Both.bDone);
	TestTrue(FString::Printf(TEXT("pemain teliti tidak terus jatuh: %d jatuh, %d kena batu"), Both.Falls, Both.Hits), Both.Falls <= 1 && Both.Hits <= 1);
	AddInfo(FString::Printf(TEXT("lereng berdua %.0f detik, jatuh %d, gantung %d, lempar %d, meleset %d"), Both.Time, Both.Falls, Both.Hangs, Both.Throws, Both.Misses));
	AddInfo(TEXT("jejak lereng") + Trail.Left(300));
	const FLerengSim Alone = Play(false, false, 200.0);
	TestFalse(TEXT("tanpa Kirana tidak sampai"), Alone.bDone);
	TestTrue(TEXT("tanpa Kirana berhenti di celah lebar pertama"), Alone.Rest <= 3);
	TestTrue(TEXT("versi ringan juga bisa ditamatkan"), Play(true, true, 400.0).bDone);
	for (int32 Seed = 1; Seed < 6; ++Seed)
	{
		TestTrue(FString::Printf(TEXT("pemain iseng %d tetap bisa sampai"), Seed), Play(true, false, 1500.0, Seed).bDone);
	}

	// Celahnya adil, dan akarnya selalu terjangkau dari tepi sebelumnya.
	const TArray<FSlab>& Slabs = FLerengSim::GetSlabs();
	FLerengSim Fresh;
	for (int32 Index = 0; Index <= Slabs.Num(); ++Index)
	{
		const double From = Index ? Slabs[Index - 1].To : 0.0, Gap = (Slabs.IsValidIndex(Index) ? Slabs[Index].From : FLerengSim::GetEnd()) - From;
		const bool bWide = Gap > FLerengSim::Plain;
		TestTrue(FString::Printf(TEXT("celah %d adil: %.0f"), Index, Gap), bWide ? Gap <= FLerengSim::Pulled * 0.8 : Gap <= FLerengSim::Plain * 0.8);
		if (bWide)
		{
			const int32 High = Fresh.FindRoot(From - 20.0, -1), Low = Fresh.FindRoot(From - 20.0, 1);
			TestTrue(FString::Printf(TEXT("celah %d punya akar hidup"), Index), High >= 0 && Low >= 0 && (!Fresh.GetRoots()[High].bDry || !Fresh.GetRoots()[Low].bDry));
		}
	}
	TestTrue(TEXT("lereng terakhir mulai dari tempat diam"), Slabs[FLerengSim::GetLast()].Kind == ESlab::Firm);
	for (const int32 Stone : FLerengSim::GetStones())
	{
		TestTrue(TEXT("di bongkah berbatu masih ada tempat menghindar"), Slabs[Stone - 1].Kind == ESlab::Firm && Slabs[Stone].Kind != ESlab::Firm && (Slabs[Stone].To - Slabs[Stone].From) * 0.5 > FLerengSim::StoneHalf + 20.0);
	}
	return true;
}

#endif
