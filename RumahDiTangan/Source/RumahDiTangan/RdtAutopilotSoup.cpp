// Pemain otomatis untuk bagian Sup dan Balon.
#include "GameFramework/CharacterMovementComponent.h"
#include "HouseCarried.h"
#include "HouseStateSubsystem.h"
#include "RdtAutopilot.h"
#include "RdtCellar.h"
#include "RdtCharacters.h"
#include "RdtGameMode.h"
#include "RdtMend.h"
#include "RumahDiTangan.h"

void FRdtAutopilot::TurnDamar(double Yaw)
{
	const ADamarCharacter* Brother = Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Damar.Get();
	const double Off = FMath::FindDeltaAngleDegrees(Brother->GetControlRotation().Yaw, Yaw);
	Damar.Look.X = FMath::Clamp(Off, -4.0, 4.0);
}

void FRdtAutopilot::GlideTo(const AKiranaCharacter& Person, const FVector& Feet, const FVector2D& Goal)
{
	WalkTo(Person, Feet, Goal);
	Kirana.bHold = !Person.IsOnGround();
}

void FRdtAutopilot::SliceGrass(const AKiranaCharacter& Person, const FVector& Feet, ESoupAct Hers)
{
	if (WalkTo(Person, Feet, FVector2D(RdtCellar::BoardStand)) || Hers == ESoupAct::Chop)
	{
		Kirana.bInteract = Hers == ESoupAct::Chop && FMath::Fmod(Total, 0.3) < 0.1;
		if (Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Soup.Slices > 8)
		{
			Shot(TEXT("s7b_iris"));
		}
	}
}

void FRdtAutopilot::SolveSoup(const AKiranaCharacter& Person)
{
	const UHouseStateSubsystem* House = Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FSoupSim& Soup = House->Soup;
	const FVector Feet = House->GetKiranaFeet();
	const ADamarCharacter* Brother = House->Damar.Get();
	const FVector Here = Brother->GetActorLocation();
	const bool bTap = FMath::Fmod(Total, 0.5) < 0.1;
	const ESoupAct His = Game.FindSoupAct(true), Hers = Game.FindSoupAct(false);
	const bool bGround = Person.IsOnGround();
	if (FMath::Fmod(Total, 2.0) < 0.017)
	{
		UE_LOG(LogRdt, Verbose, TEXT("RDT_LACAK|%.0f sup %d kaki %s Damar %s hadap %.0f cahaya %.0f jamur %d%d%d lagu %d nada %d/%d daun %d panas %.2f aduk %.2f masak %.2f gudang %d"), Total, int32(Soup.GetStage()),
			*Feet.ToCompactString(), *Here.ToCompactString(), Brother->GetActorRotation().Yaw, Soup.Light.Get(9999.0), Soup.Caps[0].bOpen, Soup.Caps[1].bOpen, Soup.Caps[2].bOpen, Soup.Round, Soup.Heard.Num(), Soup.Notes.Num(),
			Soup.Leaves, Soup.Heat, Soup.Stir, Soup.Cook, House->bCellar);
	}
	if (Soup.GetStage() != FSoupSim::EStage(SoupStage))
	{
		SoupStage = int32(Soup.GetStage());
		Leg = 0;
		UE_LOG(LogRdt, Display, TEXT("RDT_LANGKAH|%s|sup tahap %d di detik %.1f"), *Scenario, SoupStage, Game.GetElapsed());
	}
	if (Game.GetStory()->GetBeatTime() > 4.0)
	{
		Shot(TEXT("s1_kabut"));
	}

	if (Scenario == TEXT("sup_kabut") && Soup.GetStage() == FSoupSim::EStage::Salt && !House->bCellar)
	{
		// Damar nekat menembus kabut. Ia harus kembali ke halaman, bukan tersesat di luar peta.
		bWasInMist |= Here.X > 2600.0;
		if (!bWasInMist || Here.X > 2300.0)
		{
			WalkDamar(FVector2D(2900.0, 0.0));
			return;
		}
		Shot(TEXT("s0_balik"));
	}
	switch (Soup.GetStage())
	{
	case FSoupSim::EStage::Salt:
	{
		if (!Soup.bHatch)
		{
			// Damar menembus kabut dulu, baru Kirana mencari resepnya.
			if (!Game.GetStory()->Knows(TEXT("masuk kabut")))
			{
				WalkDamar(FVector2D(2900.0, 0.0));
			}
			Seek();
			return;
		}
		if (!House->bCellar)
		{
			Kirana.bInteract = bTap && Hers == ESoupAct::GoDown;
			WalkTo(Person, Feet, FVector2D(RdtCellar::Hatch) + FVector2D(-55.0, 20.0));
			return;
		}
		Shot(TEXT("s2_gudang"));
		if (Feet.Z < 200.0)
		{
			// Jatuh ke lantai: naik lagi lewat tangga batu.
			// Tergelincir dari tangganya sendiri: mulai lagi dari anak tangga pertama.
			Leg = Leg < 10 || (Feet.Z < 60.0 && bGround && (Leg >= 12 || (Leg == 11 && Feet.Y > -260.0))) ? 10 : Leg;
			const FVector2D Stairs[] = {FVector2D(-380.0, -390.0), FVector2D(-880.0, -390.0), FVector2D(-1000.0, -200.0)};
			if (Leg < 13 && WalkTo(Person, Feet, Stairs[Leg - 10]))
			{
				++Leg;
			}
			return;
		}
		if (!Soup.bUmbrella)
		{
			Kirana.bInteract = bTap && Hers == ESoupAct::TakeUmbrella;
			WalkTo(Person, Feet, FVector2D(RdtCellar::Stand) + FVector2D(30.0, 45.0));
			return;
		}
		// Jamur berikutnya di depan Kirana.
		int32 Next = 0;
		while (Next < RdtCellar::Caps && Feet.X > RdtCellar::CapSpots[Next].X - (bGround ? 125.0 : 90.0))
		{
			++Next;
		}
		Leg = 0;
		if (Next < RdtCellar::Caps)
		{
			const double Off = FMath::RadiansToDegrees(FMath::Atan2(RdtCellar::CapSpots[Next].X, 480.0));
			TurnDamar(RdtCellar::SunYaw + Off);
		}
		const FVector Goal = Next < RdtCellar::Caps ? RdtCellar::CapSpots[Next] : RdtCellar::Salt;
		if (!bGround)
		{
			GlideTo(Person, Feet, FVector2D(Goal));
			if (Kirana.bHold && Person.GetVelocity().Z < -30.0)
			{
				Shot(FString::Printf(TEXT("s3_melayang%d"), Next));
			}
			return;
		}
		const double Edge = Next == 0 ? -935.0 : RdtCellar::CapSpots[Next - 1].X + 42.0;
		if (Feet.X > 780.0)
		{
			Kirana.bInteract = bTap && Hers == ESoupAct::TakeSalt;
			WalkTo(Person, Feet, FVector2D(RdtCellar::Salt) + FVector2D(-50.0, 20.0));
			return;
		}
		if (Feet.X < Edge)
		{
			WalkTo(Person, Feet, FVector2D(Edge + 26.0, Next == 0 ? 0.0 : RdtCellar::CapSpots[Next - 1].Y));
		}
		else if (Next == RdtCellar::Caps || (Soup.Caps[Next].bOpen && Soup.Caps[Next].Left > 3.6))
		{
			WalkTo(Person, Feet, FVector2D(Goal));
			Kirana.bJump = Person.GetVelocity().Size2D() > 60.0;
		}
		return;
	}

	case FSoupSim::EStage::Grass:
	{
		if (!House->Mend.bParked)
		{
			if (His == ESoupAct::Park)
			{
				Damar.bInteract = bTap;
			}
			else
			{
				WalkDamar(FVector2D(1060.0, -560.0));
			}
		}
		else if (Soup.Round < RdtCellar::Rounds)
		{
			const bool bListen = Soup.IsSinging() || Soup.SingWait > 0.0;
			// Selagi Kirana menepuk, Damar sudah berjalan ke kentongan sesudahnya.
			int32 Tone = 1;
			for (int32 Index = Soup.Heard.Num(); Index < Soup.Notes.Num(); ++Index)
			{
				if (Soup.Notes[Index] != FSoupSim::Clap)
				{
					Tone = Soup.Notes[Index];
					break;
				}
			}
			if (WalkDamar(FVector2D(RdtCellar::Bells[Tone].X, -535.0)) && !bListen && House->bCellar && Soup.GetNext() == Tone)
			{
				// Sekali sengaja salah, seperti pemain sungguhan.
				Damar.bInteract = FMath::Fmod(Total, 0.7) < 0.1;
				Shot(TEXT("s5_kentongan"));
			}
		}
		if (Soup.IsSinging() && Soup.SingTime > 0.8)
		{
			Shot(TEXT("s4_nyanyi"));
		}
		const FVector Goal = Soup.Round == 0 ? FVector(985.0, -250.0, 270.0) : Soup.Round >= RdtCellar::Rounds && Leg >= 3 ? RdtCellar::Grass + FVector(20.0, 10.0, 0.0) : RdtCellar::Steps[FMath::Clamp(Leg, 0, FMath::Min(Soup.Round, RdtCellar::Rounds) - 1)];
		if (!House->bCellar)
		{
			return;
		}
		Kirana.bInteract = bTap && (Hers == ESoupAct::TakeGrass || (Hers == ESoupAct::Clap && Soup.GetNext() == FSoupSim::Clap));
		if (!Soup.Heard.IsEmpty() && Soup.Heard.Last() == FSoupSim::Clap)
		{
			Shot(TEXT("s5b_tepuk"));
		}
		const bool bThere = WalkTo(Person, Feet, FVector2D(Goal));
		if (Soup.Round == 0)
		{
			Leg = 0;
			return;
		}
		if (bGround && Leg > 0 && Feet.Z < RdtCellar::Steps[Leg - 1].Z - 40.0)
		{
			Leg = 0;
		}
		if (bGround && Goal.Z > Feet.Z + 15.0)
		{
			if (Leg == 0 && Feet.Y < -330.0 && Feet.Z < 300.0)
			{
				WalkTo(Person, Feet, FVector2D(Goal.X, -255.0));
			}
			else
			{
				Kirana.bJump = FVector::Dist2D(Goal, Feet) < 150.0 && (!PressesKeys() || FMath::Fmod(Total, 0.24) < 0.1);
			}
		}
		Kirana.bHold = !bGround;
		if (bThere && bGround && Feet.Z > Goal.Z - 14.0 && Leg < FMath::Min(Soup.Round, RdtCellar::Rounds) - (Soup.Round >= RdtCellar::Rounds ? 0 : 1))
		{
			++Leg;
			Shot(TEXT("s6_tangga_jamur"));
		}
		return;
	}

	case FSoupSim::EStage::Leaves:
		if (House->Mend.bParked)
		{
			Damar.bInteract = bTap && His == ESoupAct::PickUp;
			WalkDamar(FVector2D(1060.0, -560.0));
		}
		else if (Soup.Leaf == FSoupSim::ELeaf::Outside)
		{
			// Mulut cerobongnya, bukan badan Damar, yang harus tepat di bawah daun.
			const FVector2D Gap = Soup.Drop - FVector2D(ARdtCellar::GetChimney(*House));
			if (Gap.Size() > 16.0)
			{
				const FVector Stick = FRotator(0.0, Brother->GetControlRotation().Yaw, 0.0).UnrotateVector(FVector(Gap, 0.0).GetSafeNormal());
				Damar.Move = FVector2D(Stick.Y, Stick.X) * (PressesKeys() ? 1.0 : FMath::Clamp(Gap.Size() / 90.0, 0.35, 1.0));
			}
			if (Soup.LeafTime > 2.4)
			{
				Shot(TEXT("s7_daun_luar"));
			}
		}
		else if (Soup.Leaf == FSoupSim::ELeaf::None && !House->bCellar)
		{
			if (His == ESoupAct::Shake)
			{
				Damar.bInteract = bTap;
			}
			else if (const TOptional<FVector> Wrong = Soup.Shakes == 0 && !PressesKeys() ? Game.GetStory()->GetNookSpot(true) : TOptional<FVector>(); Wrong && Wrong->X > 1500.0)
			{
				// Salah pohon dulu, seperti pemain yang belum tahu.
				Damar.bInteract = bTap && !Game.GetStory()->GetNookPrompt(true).Key.IsEmpty();
				WalkDamar(FVector2D(*Wrong) + FVector2D(-60.0, 110.0));
			}
			else
			{
				WalkDamar(FVector2D(1866.0, 312.0));
			}
		}
		if (House->bCellar)
		{
			Kirana.bInteract = bTap && Hers == ESoupAct::GoUp;
			WalkTo(Person, Feet, FVector2D(575.0, -395.0));
		}
		else if (Soup.Leaf == FSoupSim::ELeaf::Inside)
		{
			WalkTo(Person, Feet, Soup.Land);
			if (Soup.LeafTime > 1.6)
			{
				Shot(TEXT("s8_daun_dalam"));
			}
		}
		else if (!Soup.IsSliced() && !(Soup.Leaf == FSoupSim::ELeaf::Outside && Soup.LeafTime > 2.6))
		{
			SliceGrass(Person, Feet, Hers);
		}
		else
		{
			WalkTo(Person, Feet, FVector2D(390.0, 30.0));
		}
		return;

	case FSoupSim::EStage::Pot:
	{
		if (!Soup.IsSliced())
		{
			SliceGrass(Person, Feet, Hers);
			return;
		}
		if (Hers != ESoupAct::Add && Hers != ESoupAct::Fan)
		{
			WalkTo(Person, Feet, FVector2D(360.0, -115.0));
			return;
		}
		Kirana.bInteract = Soup.IsCooking() ? Soup.Heat < 0.62 && FMath::Fmod(Total, 0.4) < 0.1 : bTap;
		if (Soup.IsCooking())
		{
			const double Angle = Total * 3.0 * Soup.GetStirWay();
			Damar.Tilt = FVector2D(FMath::Cos(Angle), FMath::Sin(Angle));
			if (Soup.Cook > 0.3)
			{
				Shot(TEXT("s9_masak"));
			}
		}
		return;
	}
	default:
		return;
	}
}

void FRdtAutopilot::SolveBalloon(const AKiranaCharacter& Person)
{
	const UHouseStateSubsystem* House = Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FBalloonSim& Sky = House->Balloon;
	const FVector Feet = House->GetKiranaFeet();
	const bool bTap = FMath::Fmod(Total, 0.4) < 0.1;
	// Jalur di kebun sesudah mendarat dihitung dari awal lagi.
	Leg = BrotherLeg = 0;
	if (FMath::Fmod(Total, 2.0) < 0.017)
	{
		UE_LOG(LogRdt, Verbose, TEXT("RDT_LACAK|%.0f balon %.0f/%.0f di %s samping %.0f naik %.0f panas %.2f cincin %d gagak %d usir %d jendela %d%d kaki %s"), Total, Sky.Along, Sky.GetLength(), *Sky.GetSpot().ToCompactString(),
			Sky.Side, Sky.Up, Sky.Heat, Sky.Taken, int32(Sky.Crow), Sky.Kicks, Sky.bOpen[0], Sky.bOpen[1], *Feet.ToCompactString());
	}
	if (Game.GetStory()->GetBeatTime() > 3.0)
	{
		Shot(TEXT("t1_mengembang"));
	}
	if (!Sky.bFlying)
	{
		if (Sky.bLanded)
		{
			Shot(TEXT("t6_mendarat"));
		}
		return;
	}
	for (int32 Index = 1; Index < 6; ++Index)
	{
		if (Sky.Along > Sky.GetLength() * Index * 0.17)
		{
			Shot(FString::Printf(TEXT("t2_terbang%d"), Index));
		}
	}
	for (const FBalloonSim::FRing& Ring : Sky.Rings)
	{
		if (!Ring.bPassed)
		{
			const double Off = Ring.Side - Sky.Side - Sky.SideSpeed * 0.5;
			Damar.Move.X = FMath::Abs(Off) < 14.0 ? 0.0 : PressesKeys() ? FMath::Sign(Off) : FMath::Clamp(Off / 60.0, -1.0, 1.0);
			break;
		}
	}
	if (Sky.Crow == FBalloonSim::ECrow::Pecking)
	{
		Shot(TEXT("t3_gagak"));
		Damar.bInteract = bTap && Sky.CrowTime > 1.2;
	}
	else if (Sky.Crow == FBalloonSim::ECrow::Kicked && Sky.CrowTime > 0.2)
	{
		Shot(TEXT("t4_jeruk"));
	}
	const ESoupAct Act = Game.FindSoupAct(false);
	if (Sky.bOpen[0] || Sky.bOpen[1])
	{
		Shot(TEXT("t5_jendela"));
		WalkTo(Person, Feet, Sky.bOpen[0] ? FVector2D(430.0, -165.0) : FVector2D(510.0, 0.0));
		Kirana.bInteract = bTap && Act == ESoupAct::Shut;
		return;
	}
	if (Act != ESoupAct::Fan)
	{
		WalkTo(Person, Feet, FVector2D(360.0, -115.0));
	}
	Kirana.bInteract = Act == ESoupAct::Fan && bTap && Sky.Heat < 0.68;
}
