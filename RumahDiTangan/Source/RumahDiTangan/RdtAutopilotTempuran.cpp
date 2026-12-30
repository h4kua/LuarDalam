// Pemain otomatis untuk Tempuran. tempuran_iseng menekan yang salah lebih dulu, tempuran_diam: Kirana tidak membantu.
#include "HouseStateSubsystem.h"
#include "RdtAutopilot.h"
#include "RdtCharacters.h"
#include "RdtConfluence.h"
#include "RdtGameMode.h"
#include "RumahDiTangan.h"

using namespace RdtConfluence;

namespace
{
	int32 Slips = 0;
	bool bPushed = false;
}

bool FRdtAutopilot::AimBeam(const FVector& Spot)
{
	const FConfluenceSim& Sim = Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Confluence;
	const FRotator Off = (Spot - Sim.Eye).Rotation();
	const double Side = FRotator::NormalizeAxis(Off.Yaw - Sim.Facing()) - Sim.View.X, Up = FRotator::NormalizeAxis(Off.Pitch) - Sim.View.Y;
	Kirana.Move = FVector2D(FMath::Clamp(Side / 3.0, -1.0, 1.0), FMath::Clamp(Up / 3.0, -1.0, 1.0));
	return FMath::Abs(Side) < 1.5 && FMath::Abs(Up) < 1.5;
}

void FRdtAutopilot::SolveConfluence(const AKiranaCharacter& Person)
{
	const UHouseStateSubsystem* House = Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FConfluenceSim& Sim = House->Confluence;
	const ADamarCharacter& Brother = *House->Damar;
	const FVector& Zero = UHouseStateSubsystem::ConfluenceOrigin;
	const FVector Here = Brother.GetActorLocation() - Zero - FVector(0.0, 0.0, 98.0), Local = Person.GetActorLocation() - UHouseStateSubsystem::AtticOrigin;
	if (House->Beat == EStoryBeat::Titipan)
	{
		StepTime += FApp::GetDeltaTime();
		if (StepTime > 1.5)
		{
			Shot(TEXT("e9_kampung"));
		}
		if (StepTime > 2.2)
		{
			Finish(true, FString::Printf(TEXT("menyeberangi Tempuran dalam %.0f detik, celaka %d, tercebur %d"), Total, Sim.Falls, Game.GetRiverCount()));
		}
		return;
	}
	StepTime = 0.0;
	const bool bTap = FMath::Fmod(Total, 0.5) < FApp::GetDeltaTime();
	const bool bLazy = Scenario == TEXT("tempuran_diam"), bPranks = Scenario == TEXT("tempuran_iseng");
	if (FMath::Fmod(Total, 1.0) < FApp::GetDeltaTime())
	{
		UE_LOG(LogRdt, Verbose, TEXT("RDT_LACAK|%.0f tahap %d sibuk %d Damar %s kaca %d keran %d air %.2f arah %.0f %.0f baris %d/%d batang %.2f oleng %.2f pusar %.1f tuas %.2f roda %.0f laju %.0f diri %.0f paku %d ember %.2f miring %.1f jalan %.2f celaka %d Kirana %s"), Total, int32(Sim.Stage), Sim.bBusy, *Here.ToCompactString(), Sim.bLens, Sim.bValve,
			Sim.Flow, Sim.View.X, Sim.View.Y, Sim.Roots.Row, Sim.Cliff.Row, Sim.Drift, Sim.Lean, Sim.Swirl, Sim.Lever, Sim.Turn, Sim.Spin, Sim.Stand, Sim.GetNailed(), Sim.Level, Sim.Tilt, Sim.Across, Sim.Falls, *Local.ToCompactString());
	}

	// Kirana: ke kaca atau ke keran.
	bool bWater = false;
	TOptional<FVector> Spot;
	const FHoldWall& Wall = Sim.Stage == EConfluence::Crow ? Sim.Cliff : Sim.Roots;
	const FIntPoint Push = Wall.Best();
	switch (Sim.Stage)
	{
	case EConfluence::Roots:
	{
		const FIntPoint Next(FMath::Min(Wall.Row + Push.Y, Wall.Rows), FMath::Clamp(Wall.Lane + Push.X, 0, 2));
		Spot = Sim.GetHold(Wall, (Next.Y - 1) * FHoldWall::LaneWide, Next.X);
		break;
	}
	case EConfluence::Lighthouse:
	{
		int32 Blade = 0;
		while (Blade < 3 && Sim.Found >> Blade & 1)
		{
			++Blade;
		}
		Spot = !Sim.bHook && Here.X > -1500.0 && FMath::Fmod(Total, 24.0) > 12.0 ? Here + FVector(0.0, 0.0, 40.0) : Sim.Fooled == 0 ? FConfluenceSim::GetDecoy(0) : Blade < 3 ? FConfluenceSim::GetBlade(Blade) : Here;
		break;
	}
	case EConfluence::Log:
		// Didorong sampai ke pusaran, lalu lari ke lampu. Balik ke keran baru kalau batangnya sudah hanyut pulang.
		bPushed = Sim.Drift > 0.96 || (bPushed && Sim.Drift > 0.82);
		bWater = Sim.bBusy && !(Sim.Blade & 1) && !bPushed;
		Spot = Sim.bBusy ? Sim.GetFloater() : Here;
		break;
	case EConfluence::Crow:
		Spot = !Sim.bBusy ? Here : Sim.IsCalling() ? Sim.GetCrow() : Sim.GetHold(Wall, (FMath::Clamp(Wall.Lane + Push.X, 0, 2) - 1) * FHoldWall::LaneWide, FMath::Min(Wall.Row + Push.Y, Wall.Rows));
		break;
	case EConfluence::Lily:
	{
		const int32 Ahead = Sim.Blade & 4 ? (Here.X < -2500.0 ? 1 : 0) : Here.X > -2050.0 ? 0 : Here.X > -2300.0 ? 1 : 3;
		Spot = Here.X > -1700.0 ? Here : FConfluenceSim::GetBud(Ahead) + FVector(0.0, 0.0, 30.0);
		break;
	}
	case EConfluence::Wheel:
	{
		// Putar sampai ada celah kosong di dekat puncak, lalu tutup dan terangi.
		double Least = 360.0;
		for (int32 Index = 0; Index < FConfluenceSim::Blades; ++Index)
		{
			Least = Sim.Nail[Index] < 1.0 ? FMath::Min(Least, FMath::Abs(Sim.GetGapAngle(Index) + 8.0)) : Least;
		}
		bWater = Sim.bRides && Least > 22.0;
		Spot = Sim.bParked ? FConfluenceSim::GetRim(Sim.Stand) : Here;
		break;
	}
	case EConfluence::Scale:
		bWater = true;
		break;
	default:
		break;
	}
	if (!bLazy)
	{
		const bool bHands = bWater ? Sim.bValve : Sim.bLens;
		if (!bHands && (Sim.bLens || Sim.bValve))
		{
			Kirana.bInteract = bTap;
		}
		else if (!bHands)
		{
			if (!House->bCarried || Sim.Stage == EConfluence::Roots)
			{
				const FVector2D Goal = bWater ? FVector2D(ARdtConfluence::ValveStand) : FVector2D(900.0, 0.0);
				Kirana.bInteract = WalkTo(Person, Local, Goal) && bTap;
			}
		}
		else if (bWater)
		{
			const double Want = Sim.Stage == EConfluence::Wheel ? 0.55 : Sim.Stage == EConfluence::Scale ? FMath::Clamp((FConfluenceSim::GetNeed(FMath::Min(1.0, Sim.Across + 0.03)) - Sim.Level) * 6.0 + 0.27, 0.0, 1.0) : 1.0;
			Kirana.Move = FVector2D(0.0, FMath::Clamp((Want - Sim.Want) * 8.0, -1.0, 1.0));
		}
		else if (Spot)
		{
			AimBeam(*Spot);
		}
	}
	else if (Total > 70.0)
	{
		// Tanpa lampunya Damar tidak bisa turun, dan gimnya tetap berjalan.
		Finish(Sim.Stage == EConfluence::Roots && !Sim.Roots.IsEnd(), FString::Printf(TEXT("Kirana diam: tahap %d, baris %d"), int32(Sim.Stage), Sim.Roots.Row));
		return;
	}

	// Damar.
	const auto Head = [this](const FVector& Goal) { return WalkDamar(FVector2D(ARdtConfluence::At(Goal))); };
	if (Brother.GetOut() != EOut::None || Brother.IsToiling() != Sim.bBusy)
	{
		return;
	}
	switch (Sim.Stage)
	{
	case EConfluence::Roots:
		if (!Sim.bBusy)
		{
			Shot(TEXT("e0_beringin"));
			Damar.bInteract = Head(FVector(0.0, -110.0, 0.0)) && bTap;
			break;
		}
		if (Sim.Roots.IsStill())
		{
			if (bPranks && Slips < 3 && Sim.Roots.Row == 1)
			{
				// Sengaja ke yang licin.
				Damar.Move = FVector2D(1.0, -1.0);
				Slips += Sim.Falls > Slips ? 1 : 0;
				break;
			}
			Damar.Move = FVector2D(Push.X, -Push.Y);
		}
		Shot(FString::Printf(TEXT("e1_akar%02d"), Sim.Roots.Row));
		break;
	case EConfluence::Lighthouse:
		if (House->bCarried)
		{
			Shot(TEXT("e2_dasar"));
			Damar.bInteract = Head(FVector(Cradle.X, Cradle.Y - 150.0, 0.0)) && bTap;
			break;
		}
		Shot(TEXT("e2b_ditaruh"));
		if (!Sim.bHook)
		{
			Shot(Here.X < -700.0 ? TEXT("e2d_jalan") : TEXT("e2c_jalan"));
			Damar.bInteract = Head(Here.Y > 960.0 && Here.X > -960.0 ? FVector(-900.0, 900.0, 0.0) : Hook + FVector(90.0, 60.0, 0.0)) && bTap;
		}
		if (Sim.Staring >= 0 && Sim.Stare > 0.5)
		{
			Shot(FString::Printf(TEXT("e2e_kilau%d"), Sim.Staring));
		}
		break;
	case EConfluence::Log:
		if (!Sim.bBusy)
		{
			Damar.bInteract = !(Sim.Blade & 1) && Head(LogStand) && bTap;
			break;
		}
		// Melawan olengnya, dan mengait begitu bilahnya lewat di depan.
		Damar.Move = FVector2D(FMath::Clamp(-3.2 * Sim.Lean - 1.6 * Sim.LeanSpeed, -1.0, 1.0), 0.0);
		Damar.bInteract = Sim.CanHook() && bTap;
		Shot(Sim.Drift > 0.85 ? TEXT("e3b_pusaran") : Sim.Drift > 0.4 ? TEXT("e3a_hanyut") : TEXT("e3_batang"));
		if (Sim.Jab < 0.3)
		{
			Shot(TEXT("e3c_kait"));
		}
		break;
	case EConfluence::Crow:
		if (!Sim.bBusy)
		{
			Shot(Here.X > 2000.0 ? TEXT("e4b_jalan") : TEXT("e4_jalan"));
			Damar.bInteract = Head(CrowFoot - FVector(60.0, 0.0, 0.0)) && bTap;
			break;
		}
		if (Sim.Cliff.IsStill())
		{
			Damar.Move = FVector2D(Push.X, Push.Y);
		}
		Shot(FString::Printf(TEXT("e4c_tebing%02d"), Sim.Cliff.Row));
		if (Sim.IsCalling())
		{
			Shot(TEXT("e4d_gagak"));
		}
		break;
	case EConfluence::Lily:
	{
		if (Here.X > -1900.0 && !(Sim.Blade & 4))
		{
			Shot(TEXT("e5_kolam"));
			Head(PondStand - FVector(20.0, 0.0, 0.0));
			if (Here.X > -1890.0)
			{
				break;
			}
		}
		const bool bHome = (Sim.Blade & 4) != 0;
		const int32 On = Here.X > -2050.0 ? -1 : Here.X > -2290.0 ? 0 : Here.X > -2500.0 ? 1 : 3;
		if (On == 3 && !bHome)
		{
			Shot(TEXT("e5c_gerobak"));
			Damar.bInteract = Head(FConfluenceSim::GetBud(3)) && bTap && !Brother.IsPersisting();
			break;
		}
		const int32 Next = bHome ? (On == 3 ? 1 : On == 1 ? 0 : -1) : On == -1 ? 0 : On == 0 ? 1 : 3;
		if (Brother.IsOnGround() && Next >= 0 && !(Sim.Bud[Next].bOpen && Sim.Bud[Next].Left > 2.0))
		{
			if (On >= 0)
			{
				Head(FConfluenceSim::GetBud(On));
			}
			break;
		}
		const FVector Goal = Next < 0 ? PondStand + FVector(70.0, 0.0, 0.0) : FConfluenceSim::GetBud(Next), From = On < 0 ? PondStand : FConfluenceSim::GetBud(On);
		Head(Goal);
		Damar.bJump = Brother.IsOnGround() && FVector::Dist2D(Here, From) > (On < 0 ? 0.0 : 24.0) && (On >= 0 || Here.X < -1935.0);
		Shot(FString::Printf(TEXT("e5b_teratai%d%d"), On + 1, Next + 1));
		break;
	}
	case EConfluence::Wheel:
		if (!Sim.bParked)
		{
			Shot(House->bCarried ? TEXT("e6b_bawa") : TEXT("e6_ambil"));
			const FVector& Seat = House->bCarried ? WheelCradle : Cradle;
			Damar.bInteract = Head(FVector(Seat.X - 150.0, Seat.Y, 0.0)) && bTap;
			break;
		}
		if (!Sim.bBusy)
		{
			Damar.bInteract = Head(WheelFoot) && bTap;
			break;
		}
		if (Sim.bRides && Sim.Thrown < 0.0)
		{
			if (Sim.GetNear() >= 0 && Sim.Spin < FConfluenceSim::Calm)
			{
				Damar.bInteract = bTap && !Brother.IsPersisting();
				Shot(FString::Printf(TEXT("e6e_paku%d"), Sim.GetNailed()));
				break;
			}
			// Ke celah terdekat kalau dekat puncak, selain itu bertahan di puncak.
			double Goal = 0.0;
			for (int32 Index = 0; Index < FConfluenceSim::Blades; ++Index)
			{
				Goal = Sim.Nail[Index] < 1.0 && FMath::Abs(Sim.GetGapAngle(Index)) < 32.0 ? Sim.GetGapAngle(Index) : Goal;
			}
			Damar.Move = FVector2D(FMath::Clamp((Sim.Stand - Goal) / 6.0 + Sim.Spin / FConfluenceSim::Walk, -1.0, 1.0), 0.0);
			Shot(TEXT("e6d_atas"));
		}
		else
		{
			Shot(Sim.Climb > 0.4 ? TEXT("e6c_naik") : TEXT("e6c_kaki"));
		}
		break;
	case EConfluence::Scale:
		if (!Sim.bBusy)
		{
			Damar.bInteract = Head(ScaleNear) && bTap;
			break;
		}
		// Maju hanya kalau jembatannya tidak menurun.
		Damar.Move = FVector2D(0.0, Sim.Tilt < -5.0 ? (Sim.Tilt < -9.0 ? -1.0 : 0.0) : Sim.Tilt > 9.0 ? 0.0 : 1.0);
		Shot(Sim.Across > 0.75 ? TEXT("e7c_ujung") : Sim.Across > 0.4 ? TEXT("e7b_tengah") : TEXT("e7_timbang"));
		break;
	default:
		break;
	}
}

void FRdtAutopilot::SolveTrail()
{
	const UHouseStateSubsystem* House = Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const ETrail Way = Game.GetStory()->GetTrail();
	const double X = House->Damar->GetActorLocation().X - ARdtTrail::At(Way, FVector::ZeroVector).X;
	const FVector Goal = ARdtTrail::At(Way, ARdtTrail::Path(X + 170.0));
	WalkDamar(FVector2D(Goal));
	const auto Edge = [X](double Spot) { return X > Spot - 26.0 && X < Spot; };
	Damar.bJump = Edge(ARdtTrail::Creek - 116.0) || Edge(ARdtTrail::Creek + 34.0) || Edge(ARdtTrail::Trunk - 42.0);
	for (const double Mark : {400.0, 1350.0, 2350.0, 3150.0})
	{
		if (X > Mark && X < Mark + 60.0)
		{
			Shot(FString::Printf(TEXT("setapak%d_%.0f"), int32(Way), Mark));
		}
	}
}
