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
		UE_LOG(LogRdt, Verbose, TEXT("RDT_LACAK|%.0f sup %d kaki %s Damar %s miring %.0f celah %.0f %.0f %.0f %.0f laci %d%d%d naik %d daun %d panas %.2f aduk %.2f masak %.2f gudang %d gerak %d bubungan %d"), Total, int32(Soup.GetStage()), *Feet.ToCompactString(),
			*Here.ToCompactString(), House->Tilt.X, Soup.GetGap(0), Soup.GetGap(1), Soup.GetGap(2), Soup.GetGap(3), Soup.bOut[0], Soup.bOut[1], Soup.bOut[2], Soup.Round, Soup.Leaves, Soup.Heat, Soup.Stir, Soup.Cook, House->bCellar, int32(Person.GetCharacterMovement()->MovementMode), Person.IsOnRidge());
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
		if (Feet.Z < 200.0 || (bGround && Feet.Z < 294.0 && Feet.X < -880.0) || (Leg >= 10 && Leg < 13))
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
		Leg = 0;
		if (Feet.X > 780.0)
		{
			Kirana.bInteract = bTap && Hers == ESoupAct::TakeSalt;
			WalkTo(Person, Feet, FVector2D(RdtCellar::Salt) + FVector2D(-50.0, 20.0));
			return;
		}
		// Pijakan ke-n: 0 ambang, 1 tampah, 2 peti, 3 tampah. Sesudahnya rak garam.
		const double Ends[] = {RdtCellar::LedgeEnd, Soup.GetDish(0) + RdtCellar::Dish, RdtCellar::Stack + RdtCellar::Crate, Soup.GetDish(1) + RdtCellar::Dish}, Middles[] = {-960.0, Soup.GetDish(0), RdtCellar::Stack, Soup.GetDish(1), 850.0};
		int32 On = 0;
		while (On < 3 && Feet.X > Ends[On] + 12.0)
		{
			++On;
		}
		if (bGround)
		{
			SoupFrom = On;
		}
		// Kirana bilang "ke sini", Damar memiringkannya ke arah itu.
		if (Scenario != TEXT("sup_sendiri"))
		{
			Damar.Tilt.X = SoupFrom % 2 == 0 ? -1.0 : 1.0;
		}
		Shot(FString::Printf(TEXT("s3_pijak%d"), SoupFrom));
		if (!bGround)
		{
			GlideTo(Person, Feet, FVector2D(Middles[SoupFrom + 1], RdtCellar::Lane));
			if (Person.GetVelocity().Z < 60.0)
			{
				Shot(FString::Printf(TEXT("s3_lompat%d"), SoupFrom));
			}
			return;
		}
		const double Edge = Ends[On] - 16.0;
		if (Scenario == TEXT("sup_nekat") || (Soup.GetGap(On) < 185.0 && FMath::Abs(Feet.Y - RdtCellar::Lane) < 20.0))
		{
			// Ambil ancang-ancang, lalu melompat di tepinya.
			WalkTo(Person, Feet, FVector2D(Middles[On + 1], RdtCellar::Lane));
			Kirana.bJump = Feet.X > Edge - 8.0;
		}
		else
		{
			WalkTo(Person, Feet, FVector2D(On == 0 ? -970.0 : Middles[On] - 30.0, RdtCellar::Lane));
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
			// Kirana minta laci berikutnya sesudah berdiri di yang sebelumnya. Sekali sengaja salah sisi, seperti pemain sungguhan.
			const int32 Want = Scenario == TEXT("sup_ketuk") ? int32(Total / 1.3) % 3 : Soup.Round;
			const bool bCalls = House->bCellar && (Scenario == TEXT("sup_ketuk") || (!Soup.bOut[Want] && bGround && (Want == 0 ? Feet.Z > 260.0 : Feet.Z > RdtCellar::Steps[Want - 1].Z - 12.0)));
			if (WalkDamar(FVector2D(RdtMend::Stump.X + (Want - 1) * 52.0, RdtMend::Stump.Y + 78.0)))
			{
				Damar.bInteract = bCalls && FMath::Fmod(Total, 0.9) < 0.1;
				if (House->bCellar)
				{
					Shot(TEXT("s5_ketuk"));
				}
			}
		}
		Leg = FMath::Min(Leg, RdtCellar::Rounds);
		const FVector Goal = Leg >= RdtCellar::Rounds ? RdtCellar::Grass + FVector(20.0, 10.0, 0.0) : Soup.bOut[Leg] ? RdtCellar::Steps[Leg] : Leg == 0 ? FVector(1080.0, -300.0, 270.0) : RdtCellar::Steps[Leg - 1];
		if (!House->bCellar)
		{
			return;
		}
		if (Feet.Z < 200.0)
		{
			// Jatuh dari raknya: panjat tangga tali di tepinya.
			bWasInMist = true;
			Leg = 0;
			if (Hers == ESoupAct::Scale)
			{
				Shot(TEXT("s6c_tangga_tali"));
			}
			Kirana.bInteract = WalkTo(Person, Feet, FVector2D(RdtCellar::Ledge.X - 60.0, RdtCellar::Ledge.Y)) && bTap && Hers == ESoupAct::Scale;
			return;
		}
		if (Scenario == TEXT("sup_turun") && !bWasInMist)
		{
			// Sengaja melangkah turun dari rak batunya, lalu harus bisa naik lagi tanpa memutar lewat dapur.
			WalkTo(Person, Feet, FVector2D(600.0, 60.0));
			return;
		}
		Kirana.bInteract = bTap && Hers == ESoupAct::TakeGrass;
		if (Scenario == TEXT("sup_ketuk"))
		{
			return;
		}
		if (bGround && Leg > 0 && Feet.Z < RdtCellar::Steps[Leg - 1].Z - 14.0)
		{
			// Lacinya keburu masuk. Mulai lagi dari yang masih bisa dipijak.
			Leg = 0;
		}
		WalkTo(Person, Feet, FVector2D(Goal));
		if (bGround && Goal.Z > Feet.Z + 15.0)
		{
			if (Leg == 0 && Feet.Y < -340.0)
			{
				WalkTo(Person, Feet, FVector2D(Goal.X, -270.0));
			}
			else
			{
				Kirana.bJump = FVector::Dist2D(Goal, Feet) < 128.0 && (!PressesKeys() || FMath::Fmod(Total, 0.24) < 0.1);
			}
		}
		Kirana.bHold = !bGround;
		if (Leg < RdtCellar::Rounds && Soup.bOut[Leg] && bGround && FMath::Abs(Feet.Z - RdtCellar::Steps[Leg].Z) < 12.0)
		{
			Shot(FString::Printf(TEXT("s6_laci%d"), Leg));
			++Leg;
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
			const bool bFell = Feet.Z < 200.0;
			Kirana.bInteract = bTap && Hers == (bFell ? ESoupAct::Scale : ESoupAct::GoUp);
			WalkTo(Person, Feet, bFell ? FVector2D(RdtCellar::Ledge.X - 60.0, RdtCellar::Ledge.Y) : Feet.Z > 420.0 ? FVector2D(575.0, -395.0) : FVector2D(RdtCellar::Rope));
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
			const double Angle = Total * 3.0 * (Soup.StirWay < 0 ? -1.0 : 1.0);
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
	for (int32 Index = 1; Index < 14; ++Index)
	{
		if (Sky.Along > Sky.GetLength() * Index * 0.07)
		{
			Shot(FString::Printf(TEXT("t2_terbang%d"), Index));
		}
	}
	for (const FBalloonSim::FRing& Ring : Sky.Rings)
	{
		if (!Ring.bPassed && Ring.Along < Sky.Along + 420.0)
		{
			Shot(FString::Printf(TEXT("t8_naik%d_%d"), int32(Ring.Kind), Sky.Leg));
		}
	}
	for (const FBalloonSim::FFlock& Flock : Sky.Flocks)
	{
		if (!Flock.bPassed && Flock.Along < Sky.Along + 380.0)
		{
			Shot(FString::Printf(TEXT("t7_bangau%d"), int32(&Flock - Sky.Flocks.GetData())));
		}
	}
	for (const FBalloonSim::FCloud& Cloud : Sky.Clouds)
	{
		if (Cloud.Along > Sky.Along && Cloud.Along < Sky.Along + 480.0)
		{
			Shot(FString::Printf(TEXT("t9_awan%d"), int32(&Cloud - Sky.Clouds.GetData())));
		}
	}
	for (const FBalloonSim::FRing& Ring : Sky.Rings)
	{
		if (!Ring.bPassed)
		{
			// Awan di depan dihindari dulu, kecuali angin naiknya sudah dekat.
			double Goal = Ring.Side;
			for (const FBalloonSim::FCloud& Cloud : Sky.Clouds)
			{
				if (Cloud.Along > Sky.Along - 150.0 && Cloud.Along < Sky.Along + 700.0 && Cloud.Along < Ring.Along - 250.0 && FMath::Abs(Goal - Cloud.Side) < 150.0)
				{
					Goal = Cloud.Side + (Cloud.Side > 0.0 ? -170.0 : 170.0);
				}
			}
			const double Off = Goal - Sky.Side - Sky.SideSpeed * 0.5;
			Damar.Move.X = FMath::Abs(Off) < 14.0 ? 0.0 : PressesKeys() ? FMath::Sign(Off) : FMath::Clamp(Off / 60.0, -1.0, 1.0);
			break;
		}
	}
	if (!Sky.IsClimbing())
	{
		for (int32 Index = 0; Index + 1 < Sky.Kites.Num(); Index += 2)
		{
			if (!Sky.Kites[Index + 1].bPassed)
			{
				if (Sky.Kites[Index].Along < Sky.Along + 330.0)
				{
					Shot(FString::Printf(TEXT("t9b_layangan%d"), Index / 2));
				}
				const double Off = 0.5 * (Sky.Kites[Index].Side + Sky.Kites[Index + 1].Side) - Sky.Side - Sky.SideSpeed * 0.4;
				Damar.Move.X = FMath::Abs(Off) < 14.0 ? 0.0 : PressesKeys() ? FMath::Sign(Off) : FMath::Clamp(Off / 60.0, -1.0, 1.0);
				break;
			}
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
		if (Act == ESoupAct::Shut)
		{
			Shot(Sky.bOpen[0] ? TEXT("t5b_terbuka0") : TEXT("t5b_terbuka1"));
		}
		Kirana.bInteract = bTap && Act == ESoupAct::Shut;
		return;
	}
	double Warm = 0.6;
	for (const FBalloonSim::FRing& Ring : Sky.Rings)
	{
		if (!Ring.bPassed)
		{
			Warm = Ring.Kind == ELift::Smoke ? 0.55 : 0.5 + 0.5 * Ring.Up / FBalloonSim::UpReach;
			break;
		}
	}
	for (const FBalloonSim::FFlock& Flock : Sky.Flocks)
	{
		if (Flock.bTold && !Flock.bPassed)
		{
			Warm = Flock.Up > 0.0 ? 0.26 : 0.86;
		}
	}
	if (Act != ESoupAct::Fan)
	{
		WalkTo(Person, Feet, FVector2D(360.0, -115.0));
	}
	Kirana.bInteract = Act == ESoupAct::Fan && bTap && Sky.Heat < Warm;
}
