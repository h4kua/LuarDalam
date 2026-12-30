// Bagian pemain otomatis untuk Tangga Ambruk: Kirana memanjat ruang tangga, Damar melemparnya dan memanjat barang Nenek.
#include "HouseCarried.h"
#include "HouseStateSubsystem.h"
#include "RdtAutopilot.h"
#include "RdtCharacters.h"
#include "RdtGameMode.h"
#include "RdtStairs.h"
#include "RumahDiTangan.h"

namespace
{
	constexpr double Lane = RdtStairs::Lane;
}

void FRdtAutopilot::Leap(const AKiranaCharacter& Person, const FVector& Feet, const FVector2D& From, const FVector2D& To, double Need)
{
	const FStairSim& Sim = Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Stairs;
	if (!Person.IsOnGround())
	{
		WalkTo(Person, Feet, To);
		return;
	}
	// Harus lebih longgar dari batas sampai di WalkTo (25). Kalau tidak, ada celah tempat ia berhenti berjalan tetapi tidak pernah siap.
	const bool bThere = FVector2D::Distance(FVector2D(Feet), From) < 26.0;
	bWantsLift = bThere && Need > FStairSim::Plain;
	if (bThere && Sim.GetLift() >= Need)
	{
		WalkTo(Person, Feet, To);
		Kirana.bJump = true;
		return;
	}
	WalkTo(Person, Feet, From);
	if (bThere)
	{
		Kirana.Move = FVector2D::ZeroVector;
	}
}

void FRdtAutopilot::SolveStairsKirana(const AKiranaCharacter& Person)
{
	const UHouseStateSubsystem* House = Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FStairSim& Sim = House->Stairs;
	const FVector Feet = House->GetKiranaFeet();
	const bool bTap = FMath::Fmod(Total, 0.5) < 0.1;
	const EStairAct Act = Game.FindStairAct(false);
	bWantsLift = false;
	if (!House->bStairs)
	{
		Kirana.bInteract = Act == EStairAct::GoUp && bTap;
		WalkTo(Person, Feet, FVector2D(RdtMend::Ladder));
		Leg = 0;
		return;
	}
	const bool bGround = Person.IsOnGround();
	// Berlari ke tepi pijakan, lalu melompat biasa ke pijakan berikutnya.
	auto Stride = [&](double Edge, const FVector2D& To)
	{
		WalkTo(Person, Feet, To);
		Kirana.bJump = bGround && Feet.X > Edge - 26.0;
	};
	if (Sim.bTop)
	{
		if (Feet.Z < 700.0 && bGround)
		{
			Kirana.bInteract = Act == EStairAct::RopeHigh && bTap;
			WalkTo(Person, Feet, FVector2D(RdtStairs::Landings[2].RopeX, RdtStairs::Edge + 40.0));
			return;
		}
		Shot(TEXT("s8_bordes_atas"));
		if (!Sim.IsStumpFree())
		{
			// Mendorong jagung satu demi satu selama Damar sudah di dekat Mbok Jum dan jejaknya belum menumpuk.
			const double Gap = FVector2D::Distance(FVector2D(House->Damar->GetActorLocation()), Sim.Hen.Spot);
			if (WalkTo(Person, Feet, FVector2D(RdtStairs::PushFrom)) && Gap < 210.0 && Sim.Hen.CountNear(170.0) < 2)
			{
				Kirana.bInteract = Act == EStairAct::Push && FMath::Fmod(Total, 0.6) < 0.1;
				Shot(Sim.Hen.Eaten > 0 ? TEXT("s8c_dorong") : TEXT("s8b_dorong"));
			}
			return;
		}
		if (WalkTo(Person, Feet, FVector2D(RdtStairs::DoorStep)) && House->Mend.bParked)
		{
			Shot(TEXT("s9_pintu"));
			Kirana.bInteract = Act == EStairAct::Leave && bTap;
		}
		return;
	}
	if (!Sim.bBell[0])
	{
		if (Feet.Z > 270.0)
		{
			Shot(TEXT("s3_lonceng"));
			WalkTo(Person, Feet, FVector2D(RdtStairs::Landings[0].Bell.X - 20.0, RdtStairs::Landings[0].Bell.Y + 70.0));
			Kirana.bInteract = Act == EStairAct::RingLow && bTap;
			return;
		}
		if (Feet.Z < 20.0 && bGround)
		{
			// Dari lantai: memutar ke kaki tangga di dinding kiri.
			Shot(TEXT("s0_ruang"));
			if (Feet.Y < -20.0 && Feet.X > -540.0)
			{
				// Jatuh dari sisa tangga: barang di sepanjang dinding menghalangi, jadi ke tengah ruangan dulu.
				WalkTo(Person, Feet, FVector2D(Feet.X, 40.0));
				return;
			}
			if (Feet.Y > -20.0 && Feet.X > -560.0)
			{
				WalkTo(Person, Feet, FVector2D(-585.0, 40.0));
				return;
			}
			WalkTo(Person, Feet, FVector2D(-565.0, Feet.Y > -150.0 && Feet.X > -550.0 ? -40.0 : Lane));
			Kirana.bJump = false;
			return;
		}
		if (Feet.X < -290.0)
		{
			Stride(-360.0, FVector2D(-245.0, Lane));
		}
		else if (Feet.X < -90.0)
		{
			Stride(-165.0, FVector2D(-15.0, Lane));
			Shot(TEXT("s1_sisa_tangga"));
		}
		else if (Feet.X < 130.0)
		{
			Stride(65.0, FVector2D(225.0, Lane));
		}
		else
		{
			Leap(Person, Feet, FVector2D(278.0, Lane), FVector2D(480.0, Lane), FStairSim::Shared);
			Shot(bGround ? TEXT("s2_siap_lempar") : TEXT("s2b_terbang"));
		}
		return;
	}
	const bool bOnBasket = ARdtStairs::Find(Game.GetWorld())->GetStand() == ARdtStairs::EStand::Basket;
	if (!Sim.bBell[1])
	{
		if (Feet.Z > 520.0 && Feet.X < -480.0)
		{
			Shot(TEXT("s6_bordes_kiri"));
			WalkTo(Person, Feet, FVector2D(RdtStairs::Landings[1].Bell.X, RdtStairs::Landings[1].Bell.Y + 70.0));
			Kirana.bInteract = Act == EStairAct::RingHigh && bTap;
		}
		else if (Feet.Z > 415.0 || (!bGround && Feet.X < -270.0))
		{
			Leap(Person, Feet, FVector2D(-352.0, -318.0), FVector2D(-560.0, -300.0), FStairSim::Shared);
			Shot(TEXT("s5_rak"));
		}
		else if (bOnBasket || (!bGround && Feet.X < 60.0))
		{
			Shot(Sim.Basket > 200.0 ? TEXT("s4_keranjang") : TEXT("s4b_keranjang"));
			if (Sim.Basket < RdtStairs::BasketTo + 12.0 || !bGround)
			{
				Leap(Person, Feet, FVector2D(Sim.Basket - 26.0, -315.0), FVector2D(-335.0, -320.0), FStairSim::Shared);
			}
			else
			{
				Kirana.bInteract = Act == EStairAct::Pull && FMath::Fmod(Total, 0.42) < 0.1;
			}
		}
		else if (Feet.Z > 270.0)
		{
			if (Sim.Basket > RdtStairs::BasketFrom - 12.0)
			{
				WalkTo(Person, Feet, FVector2D(Sim.Basket, RdtStairs::BasketLane));
			}
		}
		else if (bGround)
		{
			Kirana.bInteract = Act == EStairAct::RopeLow && bTap;
			WalkTo(Person, Feet, FVector2D(RdtStairs::Landings[0].RopeX, RdtStairs::Edge + 40.0));
		}
		return;
	}
	if (Feet.Z > 680.0 - (bGround ? 0.0 : 160.0) && Feet.X > -470.0)
	{
		const bool bLamp = ARdtStairs::Find(Game.GetWorld())->GetStand() == ARdtStairs::EStand::Lamp;
		if (bLamp || Feet.X < -160.0)
		{
			Shot(TEXT("s7_lampu"));
			if (bGround && Sim.Sway > 0.25)
			{
				// Menunggu ayunannya reda.
				WalkTo(Person, Feet, FVector2D(Sim.GetLamp()));
				return;
			}
			const double Edge = Sim.GetLamp().X + RdtStairs::LampWide;
			WalkTo(Person, Feet, FVector2D(-95.0, -165.0));
			Kirana.bJump = bGround && Feet.X > Edge - 24.0;
		}
		else if (Feet.X < 70.0)
		{
			Stride(-15.0, FVector2D(140.0, Lane));
		}
		else
		{
			Leap(Person, Feet, FVector2D(190.0, Lane), FVector2D(420.0, Lane), FStairSim::Shared);
			Shot(TEXT("s7b_sisa_atas"));
		}
		return;
	}
	if (Feet.Z > 520.0 || !bGround)
	{
		Leap(Person, Feet, FVector2D(-532.0, -160.0), FVector2D(RdtStairs::Lamp), FStairSim::Mega);
		return;
	}
	Kirana.bInteract = Act == EStairAct::RopeMiddle && bTap;
	WalkTo(Person, Feet, FVector2D(RdtStairs::Landings[1].RopeX, RdtStairs::Edge + 40.0));
}

void FRdtAutopilot::SolveStairsDamar(const AKiranaCharacter& Person)
{
	const UHouseStateSubsystem* House = Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FStairSim& Sim = House->Stairs;
	const ADamarCharacter* Brother = House->Damar.Get();
	const ARdtStairs* Stairs = ARdtStairs::Find(Game.GetWorld());
	const FVector Here = Brother->GetActorLocation(), Feet = House->GetKiranaFeet();
	const double High = Here.Z - 96.0;
	const bool bGround = Brother->IsOnGround(), bTap = FMath::Fmod(Total, 0.5) < 0.1;
	auto Center = [](const FBox& Box) { return FVector2D(Box.GetCenter()); };
	auto Up = [&](const FVector2D& Goal, double Edge) { HopDamar(Goal, Edge); };

	if (House->Mend.bParked)
	{
		return;
	}
	const bool bOnLamp = Stairs->GetStand() == ARdtStairs::EStand::Lamp || (Sim.Megas > 0 && Feet.Z > 600.0 && Feet.X < -250.0);
	if (Sim.bTop)
	{
		// Turun dari kasur ke utara, lalu lewat jalur timur ke batang pohon.
		if (High > 20.0 && Here.X > 940.0 && Here.Y > -240.0)
		{
			WalkDamar(FVector2D(Here.X, 20.0));
			return;
		}
		if (!Sim.IsStumpFree())
		{
			if (Sim.Hen.GetAway() < 40.0 && Sim.Hen.Eaten == 0 && Sim.Hen.CountNear() == 0 && !WalkDamarPath({FVector2D(1230.0, -40.0), FVector2D(1230.0, -560.0), FVector2D(1110.0, -610.0)}))
			{
				return;
			}
			// Berjalan pelan di depan Mbok Jum ke arah barat, selalu sejangkauan paruhnya.
			Shot(Sim.Hen.GetAway() > 170.0 ? TEXT("t5b_giring") : TEXT("t5_giring"));
			// Begitu jejaknya putus, ia mendekat dulu sampai bijinya jatuh di depan paruhnya.
			const bool bCalls = Sim.Hen.CountNear() == 0;
			const FVector2D Lead = Sim.Hen.Spot + (bCalls ? FVector2D(-58.0, 60.0) : FVector2D(-105.0, 62.0));
			WalkDamar(FVector2D(FMath::Max(620.0, Lead.X), Lead.Y));
			return;
		}
		if (WalkDamar(FVector2D(1060.0, -585.0)) || Game.FindStairAct(true) == EStairAct::Park)
		{
			Damar.Move = FVector2D::ZeroVector;
			Damar.bInteract = bTap && Game.FindStairAct(true) == EStairAct::Park;
			Shot(TEXT("t6_taruh"));
		}
		return;
	}
	BrotherLeg = 0;
	if (bOnLamp && !Sim.bTop && !bWantsLift)
	{
		// Turun dari kasur, lalu diam seperti patung sampai Kirana menyeberang.
		if (High > 60.0 && Here.X > 940.0 && Here.Y > -240.0)
		{
			WalkDamar(FVector2D(1035.0, 0.0));
		}
		return;
	}
	if (Sim.bBell[0] && !Sim.bBell[1] && Stairs->GetStand() == ARdtStairs::EStand::Basket && Sim.Basket > RdtStairs::BasketTo + 6.0)
	{
		if (StairsBoard += Game.GetWorld()->GetDeltaSeconds(); StairsBoard > 0.8)
		{
			Damar.Tilt = FVector2D(-1.0, 0.0);
			Shot(TEXT("t1_miring"));
		}
		return;
	}
	if (Sim.bBell[0] && !Sim.bBell[1] && Feet.Z < 400.0 && Sim.Basket < RdtStairs::BasketFrom - 6.0 && Stairs->GetStand() != ARdtStairs::EStand::Basket && Person.IsOnGround())
	{
		// Kirana jatuh: keranjangnya dikembalikan.
		Damar.Tilt = FVector2D(1.0, 0.0);
		StairsBoard = 0.0;
		return;
	}
	const bool bNeedsBed = Sim.bBell[1] && Feet.Z < 660.0;
	if (!bNeedsBed)
	{
		// Melompat di tempat begitu Kirana siap.
		Damar.bJump = bWantsLift && bGround && House->Tilt.Size() < 2.0 && FMath::Fmod(Total, 1.1) < 0.1;
		return;
	}
	Shot(High > 80.0 ? TEXT("t3_papan") : TEXT("t2_barang"));
	if (FVector::Dist2D(Here, FVector(Center(RdtStairs::Bed), 0.0)) < 190.0 && High > 60.0)
	{
		Shot(TEXT("t3b_kasur"));
	}
	const bool bOnBedSide = Here.X > 940.0 && Here.Y > -215.0 && High > 60.0;
	if (bOnBedSide)
	{
		Shot(TEXT("t4_kasur"));
		// Menolak lagi tepat sebelum mendarat. Tanpa itu pantulannya mengecil dan berhenti.
		Damar.bJump = WalkDamar(Center(RdtStairs::Bed)) && (bGround ? bTap : House->Damar->GetVelocity().Z < -330.0);
	}
	else if (High < 34.0 && bGround)
	{
		const FVector2D Before(700.0, -40.0);
		if (Here.Y < RdtStairs::Plank.Y && Here.X > 620.0 && Here.X < 1110.0)
		{
			// Jatuh ke belakang papan. Celah antara meja dan papan lebih sempit dari badannya, jadi ia memutari meja lewat barat.
			bWasBehindPlank = true;
			WalkDamar(FVector2D(Here.Y > -440.0 ? Here.X : 598.0, -462.0));
		}
		else if (Here.Y < -90.0 && Here.X > 640.0 && Here.X < 945.0)
		{
			// Di antara peti dan lemari: keluar lurus lewat tengah celahnya, supaya tombol empat arah pun tidak menekan lemari terus.
			const double Gap = 0.5 * (RdtStairs::Crate.Max.X + RdtStairs::Wardrobe.Min.X);
			WalkDamar(FVector2D(Gap, FMath::Abs(Here.X - Gap) > 16.0 && Here.Y < -200.0 ? Here.Y : -30.0));
		}
		else if (Here.Y < -90.0)
		{
			WalkDamar(FVector2D(Here.X < 640.0 ? 600.0 : 1230.0, -30.0));
		}
		else if (BedLeg == 0 && !WalkDamar(Before))
		{
			return;
		}
		else
		{
			BedLeg = 1;
			Up(Center(RdtStairs::Crate), 95.0);
		}
	}
	else if (High < 78.0 && Here.Y > -260.0)
	{
		BedLeg = 0;
		Up(Center(RdtStairs::Table), 158.0);
	}
	else if (Scenario == TEXT("tangga_belakang") && !bWasBehindPlank && Here.X > 800.0 && Here.X < 960.0)
	{
		// Sengaja melangkah turun ke belakang papan.
		WalkDamar(FVector2D(Here.X, -450.0));
	}
	else if (Here.X < 960.0)
	{
		BedLeg = 0;
		WalkDamar(FVector2D(1020.0, RdtStairs::Plank.Y));
	}
	else
	{
		Up(Center(RdtStairs::Bed), 165.0);
	}
}

void FRdtAutopilot::SolveStairs(const AKiranaCharacter& Person)
{
	const UHouseStateSubsystem* House = Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	if (SolveUpper(Person))
	{
		return;
	}
	if (Scenario.StartsWith(TEXT("tangga_lantai")) && House->bStairs)
	{
		Shot(TEXT("u9_ruang_tangga"));
		Finish(true, FString::Printf(TEXT("menyeberang lantai atas dalam %.0f detik, jatuh %d, membentur %d, kena genteng %d"), UpperTime, Game.GetFallCount(), House->Upper.Crashes, House->Upper.Knocks));
		return;
	}
	SolveStairsKirana(Person);
	SolveStairsDamar(Person);
	if (FMath::Fmod(Total, 1.0) < 0.017)
	{
		const FStairSim& Sim = House->Stairs;
		UE_LOG(LogRdt, Verbose, TEXT("RDT_LACAK|%.0f tangga kaki %s Damar %s lonceng %d%d ayam %d jagung %d atas %d keranjang %.0f ayun %.2f lempar %d/%d siap %d taruh %d"), Total, *House->GetKiranaFeet().ToCompactString(), *House->Damar->GetActorLocation().ToCompactString(),
			Sim.bBell[0], Sim.bBell[1], int32(Sim.Hen.Mood), Sim.Hen.Crumbs.Num(), Sim.bTop, Sim.Basket, Sim.Sway, Sim.Lifts, Sim.Megas, bWantsLift, House->Mend.bParked);
	}
}
