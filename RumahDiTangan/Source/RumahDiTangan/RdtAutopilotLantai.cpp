// Pemain otomatis untuk lantai atas: Damar meluncurkan perabotnya, Kirana menumpang dan melompat.
#include "HouseStateSubsystem.h"
#include "RdtAutopilot.h"
#include "RumahDiTangan.h"
#include "RdtCharacters.h"
#include "RdtGameMode.h"

bool FRdtAutopilot::SolveUpper(const AKiranaCharacter& Person)
{
	using namespace RdtLantai;
	const UHouseStateSubsystem* House = Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	if (!House->bUpper)
	{
		return false;
	}
	const FLantaiSim& Sim = House->Upper;
	const FVector Feet = House->GetKiranaFeet();
	const int32 Lane = LaneOf(Feet);
	const bool bGround = Person.IsOnGround();
	UpperTime += Game.GetWorld()->GetDeltaSeconds();
	Damar.bPeek = true;
	if (FMath::Fmod(Total, 1.0) < 0.017)
	{
		UE_LOG(LogRdt, Verbose, TEXT("RDT_LACAK|%.0f lantai kaki %s naik %d aman %d perabot %.0f %.0f %.0f %.0f laju %.0f miring %.1f tabrak %d kena %d"), Total, *Feet.ToCompactString(), Sim.Stand, Sim.Rest, Sim.X[0], Sim.X[1], Sim.X[2], Sim.X[3], Sim.V[FMath::Max(Sim.Stand, 0)], House->Tilt.X, Sim.Crashes, Sim.Knocks);
	}
	const bool bAlone = Scenario == TEXT("tangga_lantai_sendiri");
	if (bAlone && UpperTime > 45.0)
	{
		Finish(Sim.Rest == 0, FString::Printf(TEXT("sendirian berhenti di lantai %d"), Sim.Rest));
		return true;
	}
	int32 Thing = -1;
	double Goal = 0.0, Most = 135.0;
	const auto Calm = [&](int32 Index, double Where, double Off) { return FMath::Abs(Sim.X[Index] - Where) < Off && FMath::Abs(Sim.V[Index]) < 14.0; };
	const auto Run = [&](const FVector2D& To, bool bJumpNow)
	{
		WalkTo(Person, Feet, To);
		Kirana.bJump = bGround && bJumpNow;
	};
	if (Person.GetOut() != EOut::None)
	{
		Kirana.bJump = Person.IsDown() && FMath::Fmod(Total, 0.24) < 0.1;
		return true;
	}
	if (Lane == 0)
	{
		if (Feet.X > 270.0 && Sim.Stand != 0)
		{
			Run(FVector2D(525.0, Feet.X > 490.0 ? 0.0 : 160.0), Feet.X > 490.0 && Feet.Y < 128.0);
			Shot(TEXT("u3_belok"));
		}
		else if (Sim.Stand == 0)
		{
			Thing = 0;
			Goal = Things[0].To;
			if (Scenario == TEXT("tangga_lantai_pingsan") && Sim.Crashes < 3)
			{
				// Sengaja membanting petinya bolak-balik.
				Slam = Sim.X[0] > Things[0].To - 4.0 ? -1.0 : Sim.X[0] < Things[0].From + 4.0 ? 1.0 : Slam;
				Damar.Tilt = FVector2D(Slam, 0.0);
				Kirana.bGrip = true;
				if (Sim.Crashes > 0 && Person.GetOut() == EOut::None)
				{
					Shot(*FString::Printf(TEXT("u2b_genteng%d"), Sim.Crashes));
				}
				return true;
			}
			if (Sim.X[0] > -60.0)
			{
				Shot(TEXT("u2_naik"));
			}
			if (Calm(0, Goal, 24.0))
			{
				Run(FVector2D(420.0, 160.0), false);
			}
			else
			{
				WalkTo(Person, Feet, FVector2D(Sim.X[0], LaneY[0]));
			}
		}
		else
		{
			Thing = 0;
			Goal = Things[0].From;
			if (UpperTime > 2.2)
			{
				Shot(TEXT("u1_masuk"));
			}
			if (bAlone)
			{
				Run(FVector2D(400.0, LaneY[0]), Feet.X > -352.0);
			}
			else if (Calm(0, Goal, 24.0))
			{
				Run(FVector2D(Sim.X[0], LaneY[0]), Feet.X > Sim.X[0] - Things[0].HalfX - 62.0);
			}
			else
			{
				WalkTo(Person, Feet, FVector2D(-450.0, LaneY[0]));
			}
		}
	}
	else if (Lane == 1)
	{
		if (Feet.X > 425.0 || Sim.Stand == 1)
		{
			Thing = 1;
			Goal = 232.0;
			if (Sim.Stand == 1)
			{
				Thing = -1;
				Run(FVector2D(-100.0, 0.0), Feet.X < Sim.X[1] - Things[1].HalfX + 26.0);
				Shot(TEXT("u5_petiberat"));
			}
			else if (Calm(1, Goal, 24.0) && FMath::Abs(House->Tilt.X) < 5.0)
			{
				Run(FVector2D(Sim.X[1], 0.0), Feet.X < 440.0);
			}
			else
			{
				if (!WalkTo(Person, Feet, FVector2D(515.0, 0.0)) && FMath::Abs(House->Tilt.X) < 6.0)
				{
					Thing = -1;
				}
				Kirana.bGrip = Thing == 1 || FMath::Abs(House->Tilt.X) > 6.0;
				Shot(TEXT("u4_pegangan"));
			}
		}
		// Ujung gerobaknya menumpang di atas papan. Di situ ia sudah sampai, walau masih terhitung berdiri di gerobak.
		else if (Sim.Stand == 2 && Feet.X > -506.0)
		{
			Thing = 2;
			Goal = Things[2].From;
			if (Calm(2, Goal, 22.0))
			{
				Run(FVector2D(-560.0, 0.0), false);
			}
			else
			{
				WalkTo(Person, Feet, FVector2D(Sim.X[2], 0.0));
			}
			if (Sim.X[2] < -330.0)
			{
				Shot(TEXT("u6_gerobak"));
			}
		}
		else if (Feet.X < -500.0)
		{
			Run(FVector2D(-556.0, Feet.X < -530.0 ? LaneY[2] : 0.0), Feet.X < -530.0 && Feet.Y < -38.0);
		}
		else if (!bGround)
		{
			WalkTo(Person, Feet, FVector2D(Feet.X > Sim.X[1] - 30.0 ? Sim.X[1] : -100.0, 0.0));
		}
		else
		{
			Thing = 2;
			Goal = Things[2].To;
			if (Calm(2, Goal, 22.0))
			{
				Run(FVector2D(Sim.X[2], 0.0), Feet.X < Sim.X[2] + Things[2].HalfX + 48.0);
			}
			else
			{
				WalkTo(Person, Feet, FVector2D(-90.0, 0.0));
			}
		}
	}
	else if (Feet.X > 425.0 && bGround && Sim.Stand != 3)
	{
		// Berhenti sebentar di depan ambangnya, supaya isi ruangan sebelah ikut terfoto.
		const bool bNear = Feet.X > 500.0;
		DoorWait += bNear ? Person.GetWorld()->GetDeltaSeconds() : 0.0;
		if (!bNear || DoorWait > 2.2)
		{
			WalkTo(Person, Feet, bNear ? FVector2D(Door) : FVector2D(Door.X, LaneY[2]));
		}
		else if (DoorWait > 1.4)
		{
			Shot(TEXT("u8_pintu"));
		}
	}
	else if (Sim.Stand == 3 || (!bGround && Feet.X > -300.0))
	{
		Thing = 3;
		Goal = Things[3].To;
		Most = 170.0;
		double Near = 1.0e6;
		for (const double Beam : Beams)
		{
			Near = Beam > Feet.X - 10.0 ? FMath::Min(Near, Beam - Feet.X) : Near;
		}
		if (Calm(3, Goal, 26.0) && Near > 1.0e5)
		{
			Run(FVector2D(520.0, LaneY[2]), Feet.X > Sim.X[3] + Things[3].HalfX - 26.0);
		}
		else
		{
			// Melompat waktu baloknya tinggal sepertiga detik lagi, lalu maju di udara supaya mendarat di seberangnya.
			const double Speed = FMath::Max(Sim.V[3], 60.0);
			const bool bOver = Near < 58.0 + 0.24 * Speed;
			WalkTo(Person, Feet, FVector2D(bGround && !bOver ? Sim.X[3] - 20.0 : Sim.X[3] + 60.0, LaneY[2]));
			Kirana.bJump = bGround && bOver;
			if (!bGround)
			{
				Shot(TEXT("u7_balok"));
			}
		}
	}
	else
	{
		Thing = 3;
		Goal = Things[3].From;
		if (!bGround)
		{
			WalkTo(Person, Feet, FVector2D(Sim.X[3], LaneY[2]));
		}
		else if (Calm(3, Goal, 24.0))
		{
			Run(FVector2D(Sim.X[3], LaneY[2]), Feet.X > -492.0);
		}
		else
		{
			WalkTo(Person, Feet, FVector2D(-552.0, LaneY[2]));
		}
	}
	if (Thing >= 0 && !bAlone)
	{
		Damar.Tilt = FVector2D(Sim.Drive(Thing, Goal, Most), 0.0);
	}
	return true;
}
