// Pemain otomatis untuk Tangga Air. bak_iseng memutar engkol dan berlarian sembarang dulu, bak_sendiri: Kirana diam saja.
#include "GameFramework/CharacterMovementComponent.h"
#include "HouseStateSubsystem.h"
#include "RdtAutopilot.h"
#include "RdtBak.h"
#include "RdtCharacters.h"
#include "RdtGameMode.h"
#include "RumahDiTangan.h"

bool FRdtAutopilot::WalkBak(double GoalX, double GoalY)
{
	const UHouseStateSubsystem* House = Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const ADamarCharacter& Brother = *House->Damar;
	const FVector Feet = Brother.GetActorLocation() - UHouseStateSubsystem::BakOrigin - FVector(0.0, 0.0, 96.0);
	const auto Head = [this](double X, double Y) { return WalkDamar(FVector2D(ARdtBak::At(X, Y, 0.0))); };
	const double Goal = ARdtBak::Bank(GoalX), Side = Feet.Y > 0.0 ? 1.0 : -1.0;
	const int32 Level = FMath::Clamp(FMath::RoundToInt32((Feet.Z - 30.0) / 150.0), 0, 3);
	const bool bOver = Side * GoalY < 0.0;
	bRounds = bOver && (bRounds || (Level > 0 && Feet.Z > Goal - 16.0 && House->Bak.Open[Level - 1] > 0.02));
	if (bRounds && FMath::Abs(Feet.Y) > 208.0)
	{
		// Pintu di dekatnya terbuka, jadi titiannya tidak ada: turun, lalu menyeberang di bawah.
		if (Level == 0)
		{
			Head(-70.0, FMath::Abs(Feet.X + 70.0) < 30.0 ? GoalY : 300.0 * Side);
			return false;
		}
		if (House->Bak.Open[Level - 1] > 0.02)
		{
			Head(FBakSim::GateX(Level - 1) - 170.0, 300.0 * Side);
			return false;
		}
	}
	if (Feet.Z < Goal - 16.0 && !bRounds)
	{
		// Naik satu undakan: ke depan batunya, melompat ke atasnya, lalu ke tepi.
		const int32 Gate = FMath::Clamp(FMath::RoundToInt32((Feet.Z - 30.0 - 38.0) / 150.0), 0, 2);
		const double Block = FBakSim::GateX(Gate) - 58.0, Low = 30.0 + 150.0 * Gate;
		const bool bUpon = Feet.Z > Low + 60.0;
		if (!bUpon && (FMath::Abs(Feet.Y - 372.0 * Side) > 26.0 || Feet.X > Block - 40.0))
		{
			if (Feet.X > Block - 62.0 && FMath::Abs(Feet.Y - 372.0 * Side) > 26.0)
			{
				Head(Block - 110.0, Feet.Y);
			}
			else
			{
				Head(Block - 96.0, 372.0 * Side);
			}
			if (Feet.X > Block - 62.0 && FMath::Abs(Feet.Y - 372.0 * Side) <= 26.0)
			{
				Head(Block, 372.0 * Side);
			}
			return false;
		}
		Head(bUpon ? Block + 130.0 : Block, 372.0 * Side);
		Damar.bJump = Brother.IsOnGround() && (bUpon ? Feet.X > Block + 6.0 : Feet.X > Block - 108.0) && FMath::Fmod(Total, 0.3) < 0.1;
		return false;
	}
	if ((Side * GoalY < 0.0 && FMath::Abs(Feet.Y - GoalY) > 60.0) || FMath::Abs(Feet.Y) < 208.0)
	{
		// Menyeberang lewat atas pintu yang sudah tertutup, setinggi tepi tempatnya berdiri.
		const int32 Gate = FMath::Clamp(FMath::RoundToInt32((Feet.Z - 30.0) / 150.0) - 1, 0, 2);
		const double Bridge = FBakSim::GateX(Gate);
		if (FMath::Abs(Feet.X - Bridge) > 14.0)
		{
			if (FMath::Abs(Feet.Y) > 160.0)
			{
				Head(Bridge, 252.0 * Side);
			}
			else
			{
				Head(Bridge, Feet.Y + (GoalY > 0.0 ? 20.0 : -20.0));
			}
			return false;
		}
		if (House->Bak.Open[Gate] <= 0.02)
		{
			Head(Bridge, GoalY > 0.0 ? 252.0 : -252.0);
		}
		return false;
	}
	return Head(GoalX, GoalY);
}

void FRdtAutopilot::SolveBak(const AKiranaCharacter& Person)
{
	const UHouseStateSubsystem* House = Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const ADamarCharacter& Brother = *House->Damar;
	const FBakSim& Sim = House->Bak;
	const FVector Feet = Brother.GetActorLocation() - UHouseStateSubsystem::BakOrigin - FVector(0.0, 0.0, 96.0), Local = House->GetKiranaFeet();
	const bool bTap = FMath::Fmod(Total, 0.5) < FApp::GetDeltaTime(), bAlone = Scenario == TEXT("bak_sendiri"), bPranks = Scenario == TEXT("bak_iseng") && FMath::Fmod(Total, 21.0) < 6.0;
	if (FMath::Fmod(Total, Total < 0.0 ? 0.1 : 1.0) < FApp::GetDeltaTime())
	{
		UE_LOG(LogRdt, Verbose, TEXT("RDT_LACAK|%.0f bak %d X %.0f V %.0f pintu %.2f %.2f %.2f %.2f isi %.2f %.2f %.2f air %.2f miring %.2f tali %d engkol %d tambat %d Damar %s Kirana %s"), Total, Sim.Chamber, Sim.X, Sim.V, Sim.Open[0], Sim.Open[1], Sim.Open[2], Sim.Open[3], Sim.Fill[0], Sim.Fill[1], Sim.Fill[2],
			Sim.Ship, Sim.Roll, House->BakNow.bTow, House->BakNow.Gate, Sim.bLine, *Feet.ToCompactString(), *Local.ToCompactString());
	}
	if (bAlone && Total > 110.0)
	{
		Finish(Sim.Chamber < FBakSim::Chambers, FString::Printf(TEXT("Kirana diam: bak %d, tenggelam %d"), Sim.Chamber, Sim.Sinks));
		return;
	}
	if (!Sim.bLoaded)
	{
		Shot(TEXT("k0_datang"));
		const bool bThere = WalkBak(330.0, 250.0);
		Damar.bInteract = (bThere || FVector2D::Distance(FVector2D(Feet), FVector2D(330.0, 215.0)) < 110.0) && bTap;
		return;
	}
	if (Sim.bDone)
	{
		Shot(TEXT("k9_sampai"));
		Damar.bInteract = (WalkBak(Sim.X, 300.0 * (Feet.Y > 0.0 ? 1.0 : -1.0)) || FMath::Abs(Feet.X - Sim.X) < 150.0) && bTap;
		return;
	}
	const FBakInput Wish = Sim.GetWish();

	// Kirana.
	const ARdtBak* Place = ARdtBak::Find(Game.GetWorld());
	if (bPranks)
	{
		Kirana.Move = FVector2D(FMath::Sin(Total * 1.3), FMath::Cos(Total * 0.7));
		Kirana.bJump = Kirana.bInteract = bTap;
	}
	else if (!bAlone)
	{
		const FVector2D Goal = Wish.bTug || Wish.bHatch ? FVector2D(ARdtBak::Flap) + FVector2D(0.0, 58.0) : FVector2D(300.0 * Wish.Weight, 0.0);
		WalkTo(Person, Local, Goal);
		const bool bQuick = FMath::Fmod(Total, 0.3) < FApp::GetDeltaTime();
		Kirana.bInteract = bQuick && (Wish.bScoop || Wish.bTug || Wish.bHatch) && Place->FindUse() != ARdtBak::EUse::None;
	}

	// Damar.
	if (bPranks)
	{
		Damar.Move = FVector2D(FMath::Sin(Total * 0.9), FMath::Cos(Total * 1.4));
		Damar.bJump = Damar.bInteract = bTap;
	}
	else if (Wish.Gate >= 0)
	{
		const FVector Stand = ARdtBak::GetStand(Wish.Gate);
		if (House->BakNow.Gate != Wish.Gate)
		{
			const bool bNear = FVector::Dist(Feet, Stand) < 66.0;
			if (!bNear)
			{
				WalkBak(Stand.X, Stand.Y);
			}
			Damar.bInteract = bNear && bTap;
		}
	}
	else if (Wish.bTow)
	{
		const double Side = Feet.Y > 0.0 ? 1.0 : -1.0;
		if (!House->BakNow.bTow)
		{
			// Dari tepi yang di atas kalau terjangkau, supaya tinggal jalan terus. Jauh dari engkolnya, supaya tidak memutar engkol.
			const double Upper = FBakSim::GateX(FMath::Min(Sim.Chamber + 1, 3)) + 190.0;
			const double From = Sim.Chamber == FBakSim::Chambers ? FMath::Max(Sim.X + 150.0, Upper) : Upper - Sim.X < 385.0 ? Upper : FMath::Max(Sim.X + 150.0, Sim.Chamber < 0 ? 0.0 : FBakSim::GateX(Sim.Chamber) + 190.0);
			Damar.bInteract = (WalkBak(From, 242.0 * Side) || (FMath::Abs(Feet.X - From) < 40.0 && Feet.Z > ARdtBak::Bank(From) - 20.0)) && bTap;
		}
		else
		{
			WalkBak(FMath::Min(Sim.X + 330.0, FBakSim::End + 250.0), 242.0 * Side);
		}
	}
	else if (Sim.CanTug() && House->BakNow.Gate >= 0)
	{
		// Melepas engkol yang ompong sekali, seperti orang yang belum tahu.
		Damar.Move = FVector2D(0.0, -1.0);
	}
	else if (Wish.Gate < 0 && Brother.IsPersisting())
	{
		Damar.Move = FVector2D(0.0, -1.0);
	}

	// Foto.
	const TCHAR* const Names[] = {TEXT("kolam"), TEXT("bak1"), TEXT("bak2"), TEXT("bak3"), TEXT("saluran")};
	const TCHAR* Here = Names[FMath::Clamp(Sim.Chamber + 1, 0, 4)];
	if (House->BakNow.bTow && FMath::Abs(Sim.V) > 30.0)
	{
		Shot(FString::Printf(TEXT("k1_tarik_%s"), Here));
	}
	if (House->BakNow.Gate >= 0 && Sim.Open[House->BakNow.Gate] > 0.4 && Sim.Open[House->BakNow.Gate] < 0.8)
	{
		Shot(FString::Printf(TEXT("k2_engkol%d_%s"), House->BakNow.Gate, Here));
	}
	if (Sim.GetPour() > 0.7 && Sim.Chamber >= 0 && Sim.Fill[Sim.Chamber] > 0.35)
	{
		Shot(FString::Printf(TEXT("k3_isi_%s"), Here));
	}
	if (Place->Swing > 0.12 && Place->Swing < 0.3)
	{
		Shot(FString::Printf(TEXT("k4_timba_%s"), Here));
	}
	if (Sim.CanTug() && Sim.SinceTug > 0.1 && Sim.SinceTug < 0.25)
	{
		Shot(TEXT("k5_tarik_tali"));
	}
	if (Sim.Chamber == 2 && FMath::Abs(Feet.Y) < 60.0)
	{
		Shot(TEXT("k6_seberang"));
	}
	if (Sim.bUnder && Sim.X > FBakSim::Bridge - 40.0)
	{
		Shot(TEXT("k7_kolong"));
	}
}
