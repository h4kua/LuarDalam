// Bagian pemain otomatis untuk kebun, ruang raksasa, bos Oyen, dan foto berdua.
#include "GameFramework/CharacterMovementComponent.h"
#include "HouseCarried.h"
#include "HouseStateSubsystem.h"
#include "Misc/App.h"
#include "Misc/Paths.h"
#include "RdtAutopilot.h"
#include "RdtCharacters.h"
#include "RdtGameMode.h"
#include "RdtPhoto.h"
#include "RdtPlaces.h"
#include "RumahDiTangan.h"

namespace
{
	/** Urutan kenangan yang dicari pemain otomatis. Pemain sungguhan bebas memilih. */
	const EMemory HuntOrder[] = {EMemory::Hens, EMemory::Bike, EMemory::Swing, EMemory::Well};
}

void FRdtAutopilot::Hop(const AKiranaCharacter& Person)
{
	Kirana.bJump = (Person.IsOnGround() || Person.IsAfloat()) && (!PressesKeys() || FMath::Fmod(Total, 0.24) < 0.1);
}

bool FRdtAutopilot::WalkTiny(const AKiranaCharacter& Person, const FVector& Feet, const FVector& Goal, double Near)
{
	const FVector Delta = (Goal - Feet) * FVector(1.0, 1.0, 0.0);
	const bool bBelow = Goal.Z > Feet.Z + 3.0;
	if (Delta.Size() < Near)
	{
		if (bBelow)
		{
			Hop(Person);
		}
		return !bBelow && Person.IsOnGround();
	}
	const FVector Stick = FRotator(0.0, Person.GetControlRotation().Yaw, 0.0).UnrotateVector(Delta.GetSafeNormal());
	Kirana.Move = FVector2D(Stick.Y, Stick.X);
	// Kecepatan tetap terbaca penuh saat mendorong dinding, jadi yang diukur jarak tempuhnya.
	if (bBelow || Delta.Size() < 20.0 || !Person.IsOnGround() || FVector::Dist2D(Feet, StuckAt) > 5.0)
	{
		StuckSince = Total;
		StuckAt = Feet;
	}
	else if (Total - StuckSince > 0.7 && Total > DodgeUntil)
	{
		DodgeUntil = Total + 0.45;
		DodgeSide = -DodgeSide;
		// Yang menghalangi mungkin cuma setinggi lutut, misalnya bilah gambang.
		Hop(Person);
	}
	if (Total < DodgeUntil)
	{
		Kirana.Move = FVector2D(Stick.X, -Stick.Y) * DodgeSide;
	}
	// Di udara hampir tidak ada kendali, jadi arahnya diluruskan dulu sebelum melompat.
	const FVector Sideways = FVector::VectorPlaneProject(Person.GetVelocity() * FVector(1.0, 1.0, 0.0), Delta.GetSafeNormal());
	if (bBelow && Sideways.Size() < 40.0)
	{
		Hop(Person);
	}
	return false;
}

bool FRdtAutopilot::WalkTinyPath(const AKiranaCharacter& Person, const FVector& Feet, std::initializer_list<FVector> Path)
{
	// Terlempar turun oleh ulahnya sendiri: ulangi dari titik pertama. Jalur yang memang menurun tidak terhitung.
	if (PlaysPranks() && Leg > 0 && Person.IsOnGround())
	{
		const int32 Last = int32(Path.size()) - 1;
		if (Feet.Z < FMath::Min(Path.begin()[FMath::Min(Leg - 1, Last)].Z, Path.begin()[FMath::Min(Leg, Last)].Z) - 5.0)
		{
			Leg = 0;
		}
	}
	if (Leg < int32(Path.size()) && WalkTiny(Person, Feet, Path.begin()[Leg], 3.5))
	{
		++Leg;
	}
	return Leg >= int32(Path.size());
}

bool FRdtAutopilot::WalkDamarPath(std::initializer_list<FVector2D> Path)
{
	if (BrotherLeg < int32(Path.size()) && WalkDamar(Path.begin()[BrotherLeg]))
	{
		++BrotherLeg;
	}
	return BrotherLeg >= int32(Path.size());
}

void FRdtAutopilot::UseToy(EToy Wanted)
{
	const FRdtMemories& M = Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Memories;
	if (Wanted != EToy::None && M.Toy == EToy::None && ARdtGarden::FindToy(Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Damar->GetActorLocation()) != Wanted)
	{
		// Sudah terseret jauh oleh ulahnya sendiri: tempuh lagi jalannya.
		BrotherLeg = 0;
		return;
	}
	if (M.Toy != Wanted && Total > ToyWait)
	{
		Damar.bInteract = true;
		ToyWait = Total + 0.6;
	}
}

void FRdtAutopilot::Flee(const FVector2D& Center, double Ring)
{
	// Berlari mengelilingi satu titik, dan berbelok tajam sesudah sasaran cakarnya terkunci. Reaksinya selambat manusia.
	const FOyenSim& Oyen = Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Memories.Oyen;
	const FVector2D Brother(Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Damar->GetActorLocation());
	const FVector2D Out = (Brother - Center).GetSafeNormal();
	FVector2D Way = Out.GetRotated(90.0 * FleeSide) + Out * FMath::Clamp((Ring - FVector2D::Distance(Brother, Center)) / 180.0, -1.0, 1.0);
	if (Oyen.Mood == EOyen::Swiping && Oyen.Time > FOyenSim::SwipeLock + 0.25)
	{
		Shot(Oyen.bYard ? TEXT("k1b_sabet") : TEXT("b0a_sabet"));
		Way = Way.GetRotated(80.0 * ((FleeTurns & 1) ? 1.0 : -1.0));
		bFleeTurned = true;
	}
	else if (bFleeTurned)
	{
		bFleeTurned = false;
		++FleeTurns;
	}
	// Terhalang benda: balik arah.
	if (FVector2D::Distance(Brother, StuckBrother) > 40.0)
	{
		StuckBrother = Brother;
		StuckBrotherAt = Total;
	}
	else if (Total - StuckBrotherAt > 0.35)
	{
		FleeSide = -FleeSide;
		StuckBrotherAt = Total;
	}
	WalkDamar(Brother + Way.GetSafeNormal() * 200.0);
}

void FRdtAutopilot::Escape(const AKiranaCharacter& Person)
{
	const UHouseStateSubsystem* House = Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FRdtMemories& M = House->Memories;
	const FVector2D Brother(House->Damar->GetActorLocation());
	const FVector Feet = House->GetKiranaFeet();
	const ARdtGarden* Garden = ARdtGarden::Find(Game.GetWorld());
	if (!M.Oyen.bRoused || !Garden)
	{
		return;
	}
	if (FMath::Fmod(Total, 2.0) < 0.017)
	{
		UE_LOG(LogRdt, Verbose, TEXT("RDT_LACAK|%.0f dikejar: suasana %d jarak %.0f kunci %d kena %d gembok %.1f panci %d kaki %s Damar %s"), Total, int32(M.Oyen.Mood), FVector2D::Distance(M.Oyen.Pos, Brother), int32(M.Escape.Key),
			M.Oyen.Hurt[0], M.Escape.Work, M.Escape.Pots, *Feet.ToCompactString(), *Brother.ToString());
	}
	if (Garden->bGateOpen)
	{
		Shot(TEXT("k1d_masuk"));
		WalkDamar(FVector2D(RdtGarden::Gate.X, 1050.0));
	}
	else if (M.Escape.Key == FEscapeSim::EKey::Ground)
	{
		Shot(TEXT("k1c_kunci"));
		WalkDamar(FVector2D(M.Escape.KeySpot));
	}
	else if (M.Escape.Key == FEscapeSim::EKey::Held && (M.Oyen.Daze > 0.4 || M.Escape.bTurning))
	{
		const bool bNear = !Game.GetPrompt(true).Key.IsEmpty();
		Damar.bInteract = bNear && FMath::Fmod(Total, 0.3) < 0.1;
		if (!bNear && !M.Escape.bTurning)
		{
			WalkDamar(FVector2D(RdtGarden::Gate.X, 650.0));
		}
		Shot(TEXT("k1c_gembok"));
	}
	else
	{
		if (M.Oyen.Time > 1.0)
		{
			Shot(TEXT("k1_lari"));
		}
		// Sesudah memegang kunci, larinya berputar di dekat pintu, supaya pancinya berguna.
		Flee(M.Escape.Key == FEscapeSim::EKey::Held ? FVector2D(1355.0, 330.0) : FVector2D(1250.0, 60.0), M.Escape.Key == FEscapeSim::EKey::Held ? 230.0 : 330.0);
	}
	if (Seek())
	{
		return;
	}
	if (M.Escape.bOn && !M.Escape.IsAtWindow(Feet))
	{
		WalkTo(Person, Feet, FVector2D(FEscapeSim::WindowX + 25.0, FEscapeSim::WindowY + 8.0));
	}
	else if (M.Escape.bOn)
	{
		const bool bUseful = M.Escape.Key != FEscapeSim::EKey::Held || FVector2D::Distance(Brother, FVector2D(RdtGarden::Gate)) < 420.0;
		Kirana.bInteract = bUseful && FMath::Fmod(Total, 0.4) < 0.1;
	}
}

void FRdtAutopilot::SolveTiny(const AKiranaCharacter& Person)
{
	const UHouseStateSubsystem* House = Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FRdtMemories& M = House->Memories;
	const FVector Feet = House->GetKiranaFeet();
	if (!House->bTiny)
	{
		Escape(Person);
		return;
	}
	if (FMath::Fmod(Total, 2.0) < 0.017)
	{
		UE_LOG(LogRdt, Verbose, TEXT("RDT_LACAK|%.0f kancing %d jalur %d/%d kaki %s Damar %s ayun %.1f tahan %d air %.0f layar %.2f rel %.0f naik %d"), Total, Hunt, Leg, BrotherLeg, *Feet.ToCompactString(),
			*House->Damar->GetActorLocation().ToCompactString(), M.Swing.Angle, M.Swing.bHeld, M.Well.Level, M.Well.Sail, M.Rail.Along, bAboard);
	}
	if (M.Toy != EToy::None)
	{
		// Foto tiap mainan: sedang menaruh, baru siap, lalu dua saat ketika sudah bergerak.
		constexpr double Moments[] = {0.62, 1.15, 2.6, 4.3, 6.1};
		const double Age = House->Damar->GetToyAge();
		for (int32 Index = 0; Index < UE_ARRAY_COUNT(Moments); ++Index)
		{
			if (Age > Moments[Index] && Age < Moments[Index] + 0.2)
			{
				Shot(FString::Printf(TEXT("m%d_%d"), int32(M.Toy), Index));
			}
		}
	}
	int32 Now = 0;
	while (Now < UE_ARRAY_COUNT(HuntOrder) && M.Has(HuntOrder[Now]))
	{
		++Now;
	}
	if (Now != Hunt)
	{
		UE_LOG(LogRdt, Display, TEXT("RDT_LANGKAH|%s|%d kancing di detik %.1f"), *Scenario, Now, Game.GetElapsed());
		Hunt = Now;
		Leg = BrotherLeg = 0;
		StepTime = 0.0;
		bAboard = false;
	}
	if (StepTime > 1.0 && Now == 0)
	{
		Shot(TEXT("k2_kecil"));
	}
	if (Now >= UE_ARRAY_COUNT(HuntOrder))
	{
		// Semua kancing sudah dapat: berhenti di tempat, jangan sampai tergelincir.
		Kirana.bGrip = true;
		UseToy(EToy::None);
		return;
	}
	switch (HuntOrder[Now])
	{
	case EMemory::Hens:
		HuntHens(Person, Feet);
		break;
	case EMemory::Bike:
		HuntBike(Person, Feet);
		break;
	case EMemory::Swing:
		HuntSwing(Person, Feet);
		break;
	default:
		HuntWell(Person, Feet);
		break;
	}
}

void FRdtAutopilot::PlaySong(const AKiranaCharacter& Person, const FVector& Feet)
{
	const FMusicSim& Music = Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Memories.Music;
	const FVector Bar(RdtGiant::BarX + (Music.Next + 0.5) * RdtGiant::BarWide, 165.0, RdtGiant::BarTop);
	// Melompat dari bilah ke bilah, supaya tidak menginjak yang di antaranya.
	// Kalau tergelincir ke lantai di sampingnya, ia harus melompat naik lagi.
	if (!WalkTiny(Person, Feet, Bar, 2.0) && (FMath::Abs(Bar.X - Feet.X) > RdtGiant::BarWide * 1.2 || Feet.Z < RdtGiant::BarTop - 3.0))
	{
		Hop(Person);
	}
}

void FRdtAutopilot::HuntHens(const AKiranaCharacter& Person, const FVector& Feet)
{
	const FRdtMemories& M = Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Memories;
	if (M.Herd.CountInside() == FHerdSim::Count)
	{
		if (M.Toss < 0.0 && WalkDamar(FVector2D(1890.0, 1700.0)) && Total > ToyWait)
		{
			Shot(TEXT("k3b_kalung"));
			Damar.bInteract = true;
			ToyWait = Total + 0.6;
		}
		WalkTiny(Person, Feet, RdtGiant::Hearts[int32(EMemory::Hens)] + FVector(0.0, M.HasLanded() ? 0.0 : 26.0, 0.0), 4.0);
		return;
	}
	PlaySong(Person, Feet);
	const FVector2D Brother(Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Damar->GetActorLocation());
	const FHerdSim::FHen* Lost = nullptr;
	for (const FHerdSim::FHen& Hen : M.Herd.Hens)
	{
		// Mendekati ayam yang tertinggal hanya selagi ada lagu, karena tanpa lagu ia lari.
		if (Hen.Climb < 0.0 && FVector2D::Distance(Hen.Pos, Brother) > (bAboard ? 200.0 : 430.0) && (!Lost || FVector2D::Distance(Hen.Pos, Brother) < FVector2D::Distance(Lost->Pos, Brother)))
		{
			Lost = &Hen;
		}
	}
	bAboard = Lost != nullptr;
	if (!M.Music.IsPlaying())
	{
		return;
	}
	Shot(TEXT("k3_gambang"));
	WalkDamar(Lost ? Lost->Pos + (Brother - Lost->Pos).GetSafeNormal() * 120.0 : FVector2D(1890.0, 1650.0));
}

void FRdtAutopilot::HuntBike(const AKiranaCharacter& Person, const FVector& Feet)
{
	const FRdtMemories& M = Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Memories;
	const FVector Car = FRailSim::At(M.Rail.Along).GetLocation();
	const bool bOnCar = Person.IsOnGround() && Feet.Z > Car.Z + 12.0 && FVector::Dist2D(Feet, Car) < 20.0;
	if (M.Toy != EToy::Bike)
	{
		if (WalkDamarPath({FVector2D(1800.0, 1480.0), FVector2D(2140.0, 1370.0)}))
		{
			UseToy(EToy::Bike);
		}
	}
	else if (bOnCar || bAboard)
	{
		Damar.Move.Y = 1.0;
		Damar.bHold = M.Rail.Along > FRailSim::GateAt - 14.0 && M.Rail.Along < FRailSim::GateAt + 18.0;
	}
	if (M.Rail.Along > 200.0)
	{
		Shot(TEXT("k4_rel"));
	}
	bAboard |= bOnCar && M.Rail.Along > 20.0;
	if (bAboard && !bOnCar && Person.IsOnGround() && Feet.Z < 30.0 && Car.Z > 60.0)
	{
		// Kirana jatuh dari mobilnya: Damar berhenti mengayuh, dan mobilnya mundur sendiri ke stasiun.
		bAboard = false;
		Leg = 0;
	}
	if (M.Rail.Along >= FRailSim::GetLength() - 1.0 && bAboard)
	{
		WalkTiny(Person, Feet, FVector(-572.0, -168.0, 158.0), 3.0);
		if (Feet.Z > 165.0)
		{
			Hop(Person);
		}
	}
	else if (!bOnCar)
	{
		if (WalkTinyPath(Person, Feet, {FVector(-185.0, 105.0, 0.0), FVector(-182.0, 56.0, RdtGiant::Station.Top)}) && M.Rail.Along < 1.0)
		{
			WalkTiny(Person, Feet, FVector(-181.0, 30.0, 18.0), 2.0);
		}
	}
	else
	{
		Kirana.bGrip = true;
	}
}

void FRdtAutopilot::HuntSwing(const AKiranaCharacter& Person, const FVector& Feet)
{
	const FRdtMemories& M = Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Memories;
	const FVector Plate = FSwingSim::PlateAt(M.Swing.Angle);
	const bool bOnPlate = Person.IsOnGround() && FVector::Dist2D(Feet, Plate) < 15.0 && FMath::Abs(Feet.Z - Plate.Z) < 4.0;
	bAboard |= bOnPlate;
	constexpr double Reach = FSwingSim::ReachAngle - 0.4;
	if (M.Toy != EToy::Swing)
	{
		if (M.Toy != EToy::None)
		{
			UseToy(EToy::None);
		}
		else if (WalkDamarPath({FVector2D(1750.0, 1480.0), FVector2D(1355.0, 1700.0), FVector2D(1355.0, 2110.0)}))
		{
			UseToy(EToy::Swing);
		}
	}
	else
	{
		// Mendorong searah gerak, lalu menahan talinya begitu piringnya sampai di sisi yang dituju.
		const double Side = bAboard ? -1.0 : 1.0;
		if (M.Swing.Angle * Side > Reach)
		{
			Damar.bHold = true;
		}
		else
		{
			Damar.Move.X = -(FMath::Abs(M.Swing.Speed) < 0.8 ? -FMath::Sign(M.Swing.Angle + 0.01) : FMath::Sign(M.Swing.Speed));
		}
	}

	if (!bAboard)
	{
		// Tergelincir ke samping tangga: ulangi dari depan.
		if (Leg == 4 && Person.IsOnGround() && Feet.Z < 2.0 && Feet.Y < -66.0)
		{
			Leg = 1;
		}
		if (WalkTinyPath(Person, Feet, {FVector(-530.0, -120.0, 0.0), FVector(-515.0, -60.0, 0.0), FVector(-240.0, -52.0, 0.0), FVector(-168.0, -56.0, 0.0), FVector(-168.0, -168.0, 52.0)}))
		{
			Shot(TEXT("k5_ayun"));
			if (M.Swing.bHeld && M.Swing.Angle > Reach)
			{
				WalkTiny(Person, Feet, FVector(Plate.X, Plate.Y, Feet.Z), 1.0);
				if (Feet.X < RdtGiant::TowerA.X0 + 3.0)
				{
					Hop(Person);
				}
			}
			else if (Person.IsOnGround() && !WalkTiny(Person, Feet, FVector(-172.0, -175.0, 52.0), 4.0))
			{
				Kirana.bGrip = false;
			}
			else
			{
				Kirana.bGrip = true;
			}
			// Terlepas dari menara: mulai mendaki lagi.
			if (Feet.Z < 20.0)
			{
				Leg = 2;
			}
		}
	}
	else if (M.Swing.bHeld && M.Swing.Angle < -Reach)
	{
		WalkTiny(Person, Feet, FVector(-420.0, -171.0, Feet.Z), 2.0);
		if (bOnPlate && Feet.X < Plate.X - 9.0)
		{
			Hop(Person);
		}
	}
	else if (bOnPlate)
	{
		Shot(TEXT("k5b_piring"));
		Kirana.bGrip = true;
	}
	if (bAboard && Feet.Z < 8.0)
	{
		bAboard = false;
		Leg = 1;
	}
}

void FRdtAutopilot::HuntWell(const AKiranaCharacter& Person, const FVector& Feet)
{
	const FRdtMemories& M = Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Memories;
	const FVector Boat = M.Well.GetBoat();
	const bool bOnBoat = Person.IsOnGround() && FVector::Dist2D(Feet, Boat) < 19.0 && Feet.Z > Boat.Z + 0.5 && Feet.Z < Boat.Z + 6.0;
	if (M.Toy != EToy::Well)
	{
		if (M.Toy != EToy::None)
		{
			UseToy(EToy::None);
		}
		else if (WalkDamarPath({FVector2D(1355.0, 1750.0), FVector2D(960.0, 1560.0), FVector2D(895.0, 1632.0)}))
		{
			UseToy(EToy::Well);
		}
	}
	else if (bOnBoat || bAboard)
	{
		Damar.Move.Y = 1.0;
	}

	bAboard |= bOnBoat && M.Well.Level > 8.0;
	if (bAboard && M.Well.Sail > 0.985)
	{
		WalkTiny(Person, Feet, RdtGiant::Hearts[int32(EMemory::Well)], 2.0);
	}
	else if (bAboard && Scenario == TEXT("kecil_cebur") && M.Well.Sail > 0.3)
	{
		// Sengaja melompat dari perahu di tengah jalan: dari air pun mejanya harus terjangkau.
		WalkTiny(Person, Feet, FVector(330.0, -40.0, Feet.Z), 2.0);
	}
	else if (bAboard)
	{
		if (M.Well.Level > 40.0)
		{
			Shot(TEXT("k6_perahu"));
		}
	}
	else if (WalkTinyPath(Person, Feet, {FVector(-415.0, -110.0, 0.0), FVector(-240.0, -20.0, 0.0), FVector(-125.0, 0.0, 0.0), FVector(208.0, 0.0, 0.0), FVector(222.0, 44.0, 0.0),
		FVector(222.0, 168.0, 72.0), FVector(262.0, 168.0, 0.0), FVector(262.0, 48.0, 0.0), FVector(458.0, -56.0, 0.0)}))
	{
		if (!M.Well.bPlugged)
		{
			Kirana.bInteract = FMath::Fmod(StepTime, 0.3) < 0.1;
		}
		else
		{
			if (!bBoarding)
			{
				bBoarding = WalkTiny(Person, Feet, FVector(269.0, 2.0, 0.0), 4.0);
			}
			else if (!bOnBoat)
			{
				WalkTiny(Person, Feet, FVector(269.0, 20.0, 4.6), 2.0);
			}
		}
	}
}

bool FRdtAutopilot::ClimbFence()
{
	UHouseStateSubsystem* House = Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	ADamarCharacter* Brother = House->Damar.Get();
	// Tempat berpijak yang dekat pagar, lalu arah yang dituju di luar kebun.
	struct FClimb
	{
		FVector2D From, To;
	};
	static const FClimb Tries[] = {{{1270.0, 850.0}, {1300.0, 450.0}}, {{1440.0, 850.0}, {1410.0, 450.0}}, {{1270.0, 850.0}, {1180.0, 450.0}}, {{1440.0, 850.0}, {1530.0, 450.0}}, {{1355.0, 900.0}, {1355.0, 450.0}},
		{{1700.0, 900.0}, {1700.0, 450.0}}, {{2480.0, 900.0}, {2480.0, 450.0}}, {{245.0, 940.0}, {190.0, 450.0}}, {{2330.0, 1240.0}, {2900.0, 1240.0}}, {{2430.0, 1700.0}, {2900.0, 1700.0}}, {{330.0, 2050.0}, {-200.0, 2050.0}},
		{{250.0, 2380.0}, {-200.0, 2380.0}}, {{1500.0, 2330.0}, {1500.0, 2900.0}}, {{1700.0, 2440.0}, {1700.0, 2900.0}}, {{1960.0, 2000.0}, {1960.0, 2900.0}}};
	constexpr int32 Count = UE_ARRAY_COUNT(Tries);
	if (Fence >= Count)
	{
		Finish(Climbed == 0, FString::Printf(TEXT("%d percobaan, lolos %d"), Count, Climbed));
		return true;
	}
	// Oyen disuruh menunggu, supaya yang diuji hanya pagarnya.
	House->Memories.Oyen.Daze = 1.0;
	const FVector Here = Brother->GetActorLocation();
	FenceTime += Game.GetWorld()->GetDeltaSeconds();
	if (FenceTime > 4.5 || Fence < 0)
	{
		const bool bOut = Fence >= 0 && !RdtGarden::IsInside(Here) && (Here.Y < 740.0 || Here.Y > 2580.0 || Here.X < 135.0 || Here.X > 2575.0);
		if (bOut)
		{
			++Climbed;
			UE_LOG(LogRdt, Display, TEXT("RDT_JATUH|%s|lolos percobaan %d di %s"), *Scenario, Fence, *Here.ToCompactString());
		}
		FenceTime = 0.0;
		if (++Fence < Count)
		{
			Brother->SetActorLocation(FVector(Tries[Fence].From, 230.0), false, nullptr, ETeleportType::TeleportPhysics);
		}
		return true;
	}
	if (FenceTime > 1.0)
	{
		WalkDamar(Tries[Fence].To);
		Damar.bJump = FMath::Fmod(FenceTime, 0.5) < 0.1;
	}
	return true;
}

void FRdtAutopilot::SolveBoss(const AKiranaCharacter& Person)
{
	if (Scenario == TEXT("bos_pagar") && ClimbFence())
	{
		return;
	}
	const UHouseStateSubsystem* House = Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FOyenSim& Oyen = House->Memories.Oyen;
	const FVector Feet = House->GetKiranaFeet();
	const FVector2D Brother(House->Damar->GetActorLocation());
	if (Oyen.Phase != SeenPhase)
	{
		SeenPhase = Oyen.Phase;
		UE_LOG(LogRdt, Display, TEXT("RDT_LANGKAH|%s|Oyen babak %d di detik %.1f"), *Scenario, Oyen.Phase + 1, Game.GetElapsed());
	}
	if (FMath::Fmod(Total, 2.0) < 0.017)
	{
		UE_LOG(LogRdt, Verbose, TEXT("RDT_LACAK|%.0f suasana %d %.1f dtk, Oyen %s, Damar %s, kaki %s, bola %.0f jendela %d, kena %d"), Total, int32(Oyen.Mood), Oyen.Time, *Oyen.Pos.ToString(),
			*Brother.ToString(), *Feet.ToCompactString(), Oyen.Ball, Oyen.Window, Oyen.Hits);
	}
	if (Feet.X > 230.0 || (Leg > 0 && Leg < 8))
	{
		// Masih di sisi dapur sesudah naik perahu: pulang lewat tangga bendungan, lalu lewat papan di atas lubang.
		if (Oyen.Mood == EOyen::Chasing || Oyen.Mood == EOyen::Swiping || Oyen.Mood == EOyen::Hooked)
		{
			// Sementara itu Damar tetap lari. Oyen tidak menunggu Kirana pulang.
			Flee(FVector2D(1500.0, 1650.0), 470.0);
		}
		WalkTinyPath(Person, Feet, {FVector(360.0, 120.0, 0.0), FVector(290.0, 30.0, 0.0), FVector(262.0, 46.0, 0.0), FVector(262.0, 168.0, 72.0), FVector(222.0, 168.0, 0.0),
			FVector(222.0, 44.0, 0.0), FVector(208.0, 0.0, 0.0), FVector(-125.0, 0.0, 0.0)});
		return;
	}
	// Di samping tangga menara ayunan: keluar ke depan dulu, supaya cakarnya terpancing ke lantai terbuka.
	const bool bBeside = Feet.X > -205.0 && Feet.X < -130.0 && Feet.Y < -45.0 && Feet.Z < 8.0;
	if (bBeside && Oyen.Phase == FOyenSim::Cling && (Oyen.Mood == EOyen::Aiming || (Oyen.Mood == EOyen::Stuck && Oyen.Time > 2.0 && !Oyen.CanPoke(Feet))))
	{
		WalkTiny(Person, Feet, FVector(Feet.X, -25.0, 0.0), 2.0);
		return;
	}
	if (Oyen.IsClinging() && Scenario == TEXT("bos_oleng") && !bToppled)
	{
		// Sengaja tidak menahan, untuk melihat Damar guling sekali.
		bToppled = FMath::Abs(Oyen.Lean) > 0.95;
		if (FMath::Abs(Oyen.Lean) > 0.7)
		{
			Shot(TEXT("b0_oleng"));
		}
	}
	else if (Oyen.IsClinging())
	{
		// Menahan badan ke arah lawannya, seperti orang meniti titian.
		const double Falls = Oyen.Lean + 0.45 * Oyen.LeanSpeed;
		Damar.Move.X = PressesKeys() ? (FMath::Abs(Falls) > 0.12 ? -FMath::Sign(Falls) : 0.0) : FMath::Clamp(-1.6 * Falls, -1.0, 1.0);
		Damar.Move.Y = 0.0;
		if (FMath::Abs(Oyen.Lean) > 0.14)
		{
			Shot(TEXT("b0_guncang"));
		}
	}
	bool bDucks = false;
	for (const FOyenSim::FDrop& Item : Oyen.Drops)
	{
		if (Item.Left > 0.0 && Item.Left < FOyenSim::DropFall - 0.25 && FVector2D::Distance(FVector2D(Feet), Item.Spot) < 14.5)
		{
			Shot(TEXT("b2c_rontok"));
			WalkTiny(Person, Feet, FVector(Item.Spot, 0.0) + (Feet - FVector(Item.Spot, Feet.Z)).GetSafeNormal(1.0e-4, FVector::RightVector) * 26.0, 2.0);
			bDucks = true;
		}
	}
	switch (Oyen.Mood)
	{
	case EOyen::Chasing:
	case EOyen::Swiping:
	case EOyen::Hooked:
	{
		if (Oyen.Mood == EOyen::Chasing && Oyen.Time > 1.0)
		{
			Shot(TEXT("b0_kejar"));
		}
		Flee(FVector2D(1500.0, 1650.0), 470.0);
		if (Oyen.Mood == EOyen::Swiping && Oyen.Time > 0.35)
		{
			WalkTiny(Person, Feet, FVector(Feet.X, Feet.Y > 20.0 ? -35.0 : 85.0, 0.0), 3.0);
		}
		else if (Oyen.Mood == EOyen::Hooked)
		{
			if (Oyen.Time < 0.12)
			{
				Hop(Person);
			}
			else if (Oyen.Time > FOyenSim::RakeTime)
			{
				Shot(TEXT("b0b_nyangkut"));
				WalkTiny(Person, Feet, FVector(Oyen.Paw.X, Oyen.Paw.Y, 0.0), 21.0);
				Kirana.bInteract = Oyen.CanPoke(Feet) && FMath::Fmod(Total, 0.3) < 0.1;
			}
		}
		break;
	}
	case EOyen::Aiming:
		// Memancing cakarnya di tengah ruangan, lalu lari ke samping begitu cakarnya berhenti mengejar.
		if (Oyen.Time > 0.7)
		{
			Shot(TEXT("b1_cakar"));
		}
		if (Oyen.Time < 1.4)
		{
			WalkTiny(Person, Feet, FVector(-330.0, 70.0, 0.0), 6.0);
		}
		else if (Oyen.Time > 1.75)
		{
			WalkTiny(Person, Feet, FVector(-210.0, 75.0, 0.0), 6.0);
		}
		break;
	case EOyen::Stuck:
		if (Oyen.Time > 0.3)
		{
			Shot(TEXT("b1b_nyangkut"));
		}
		WalkTiny(Person, Feet, FVector(Oyen.Paw.X, Oyen.Paw.Y, 0.0), 21.0);
		Kirana.bInteract = Oyen.CanPoke(Feet) && FMath::Fmod(Total, 0.3) < 0.1;
		break;
	case EOyen::Ticklish:
		if (Oyen.Time > 0.5)
		{
			Shot(TEXT("b1c_geli"));
		}
		if (!Oyen.CanPet(Brother))
		{
			WalkDamar(Oyen.Pos);
		}
		Damar.bInteract = Oyen.CanPet(Brother) && FMath::Fmod(Total, 0.3) < 0.1;
		WalkTiny(Person, Feet, FVector(Oyen.Paw.X, Oyen.Paw.Y, 0.0), 21.0);
		Kirana.bInteract = Oyen.CanPoke(Feet) && FMath::Fmod(Total, 0.24) < 0.1;
		break;
	case EOyen::Stalking:
		if (Oyen.Roar > 0.0 && Oyen.Roar < 1.6)
		{
			Shot(TEXT("b2_raung"));
		}
		WalkDamar(FVector2D(1400.0, 1620.0));
		if (!bDucks)
		{
			WalkTiny(Person, Feet, FVector(Oyen.Ball, FOyenSim::BallY + 13.0, 0.0), 6.0);
		}
		break;
	case EOyen::Crouching:
		if (Oyen.Time > 0.8)
		{
			Shot(TEXT("b2_bayangan"));
			const FVector2D Way = (Oyen.LeapTo - Oyen.LeapFrom).GetSafeNormal();
			WalkDamar(Brother + Way.GetRotated(90.0) * 120.0);
		}
		break;
	case EOyen::Pouncing:
		Shot(TEXT("b2_terkam"));
		WalkDamar(Brother + (Oyen.LeapTo - Oyen.LeapFrom).GetSafeNormal().GetRotated(90.0) * 120.0);
		break;
	case EOyen::Peeking:
	{
		if (Oyen.Time > 1.0)
		{
			Shot(TEXT("b3_ngintip"));
		}
		if (Oyen.IsBallAimed() && Oyen.Time > 1.4)
		{
			Shot(TEXT("b3a_segaris"));
		}
		const double Miss = FMath::Clamp(RdtGiant::WindowX[Oyen.Window], FOyenSim::BallMin, FOyenSim::BallMax) - Oyen.Ball;
		Damar.Tilt.X = Oyen.Kick >= 0.0 ? 0.0 : FMath::Clamp(Miss * 0.008 - Oyen.BallSpeed * 0.010, -0.65, 0.65);
		if (!bDucks)
		{
			WalkTiny(Person, Feet, FVector(Oyen.Ball, FOyenSim::BallY + 13.0, 0.0), 5.0);
		}
		Kirana.bInteract = Oyen.CanKick(Feet) && Oyen.IsBallAimed() && FMath::Fmod(Total, 0.3) < 0.1;
		break;
	}
	case EOyen::Tangled:
		Shot(TEXT("b3b_kena"));
		break;
	case EOyen::Sulking:
	case EOyen::Following:
	{
		PlaySong(Person, Feet);
		Shot(TEXT("b4_pulang"));
		const FVector2D Box(RdtGarden::Box);
		if (FVector2D::Distance(Oyen.Pos, Brother) > (Oyen.Mood == EOyen::Sulking ? 150.0 : 330.0))
		{
			WalkDamar(Oyen.Pos + (Brother - Oyen.Pos).GetSafeNormal() * 105.0);
		}
		else if (Oyen.Mood == EOyen::Following)
		{
			WalkDamar(Box + FVector2D(60.0, 90.0));
		}
		break;
	}
	case EOyen::Asleep:
		Shot(TEXT("b5_tidur"));
		break;
	default:
		break;
	}
}

void FRdtAutopilot::ShootPhotos()
{
	const UHouseStateSubsystem* House = Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	FRdtPhoto* Photo = Game.GetPhoto();
	const auto Fail = [this](const TCHAR* Why) { Finish(false, FString::Printf(TEXT("foto langkah %d: %s"), Step, Why)); };
	const bool bTap = FMath::Fmod(StepTime, 0.24) < 0.1;
	switch (Step)
	{
	case 0:
		if (StepTime > 1.6)
		{
			Homes[0] = House->Damar->GetActorLocation();
			Homes[1] = House->Kirana->GetActorLocation();
			Game.AskPhoto(0);
			Game.GetPhoto() || !Game.IsAsking() ? Fail(TEXT("terbuka tanpa menunggu Kirana setuju")) : Next();
		}
		break;
	case 1:
		// Kirana baru setuju sesudah sedetik, lewat tombol pakainya sendiri.
		if (StepTime > 0.7)
		{
			Shot(TEXT("0_ajakan"));
		}
		Kirana.bInteract = StepTime > 1.0 && bTap;
		if (Photo)
		{
			Next();
		}
		else if (StepTime > 6.0)
		{
			Fail(TEXT("ajakannya diterima tetapi tidak terbuka"));
		}
		break;
	case 2:
	{
		const FPhotoSim& Sim = Photo->GetSim();
		if (Photo->GetStage() == FRdtPhoto::EStage::Round)
		{
			Sim.Misses == 1 ? Next() : Fail(TEXT("lompatan pertama seharusnya meleset"));
			break;
		}
		if (StepTime > 1.0)
		{
			Shot(TEXT("1_jemput"));
		}
		if (Sim.Misses == 0)
		{
			// Lompatan pertama sengaja sebelum tangannya siap.
			Kirana.bJump = StepTime > 1.6 && bTap;
			if (Sim.Drop > 0.3)
			{
				Shot(TEXT("1_melayang"));
			}
		}
		else
		{
			const double Off = (Sim.Drop < 0.0 ? Sim.Ledge : Sim.DropX) - Sim.Hand;
			Damar.Move.X = FMath::Abs(Off) < 1.5 ? 0.0 : PressesKeys() ? FMath::Sign(Off) : FMath::Clamp(Off / 4.0, -1.0, 1.0);
			Kirana.Move.X = Sim.Drop < 0.0 && Sim.Ledge < -10.0 ? 0.8 : 0.0;
			Kirana.bJump = Sim.Drop < 0.0 && FMath::Abs(Off) < 3.0 && Kirana.Move.X == 0.0 && bTap;
			if (Sim.bCaught && Sim.Since > 0.35)
			{
				Shot(TEXT("2_hap"));
			}
		}
		if (StepTime > 25.0)
		{
			Fail(TEXT("tidak pernah tertangkap"));
		}
		break;
	}
	case 3:
	{
		const FPhotoSim& Sim = Photo->GetSim();
		if (Photo->GetStage() == FRdtPhoto::EStage::Round)
		{
			const bool bJump = ERound(Sim.Round) == ERound::Jump, bMiss = ERound(Sim.Round) == ERound::Own;
			if (Sim.RoundTime > 0.8 && !Sim.bSnap)
			{
				Shot(FString::Printf(TEXT("3_ronde%d"), Sim.Round + 1));
				// Di ronde bisikan Damar sengaja salah gaya.
				Damar.Move.X = !bJump && !bMiss && !Sim.IsReady(0) && bTap ? 1.0 : 0.0;
				Kirana.Move.X = !bJump && !Sim.IsReady(1) && bTap ? -1.0 : 0.0;
				Damar.bJump = Kirana.bJump = bJump && Sim.GetLeft() < 1.5 && bTap;
			}
			if (Photo->GetCheer() > 0.7)
			{
				Shot(FString::Printf(TEXT("3_ronde%d_hasil"), Sim.Round + 1));
			}
		}
		if (Photo->IsSaved())
		{
			if (Sim.Score != 3 || Game.Photos.Num() != FRdtPhoto::Shots || !FPaths::FileExists(Photo->GetFile()) || FRdtPhoto::Newest() != Photo->GetFile())
			{
				Finish(false, FString::Printf(TEXT("foto langkah 3: kompak %d, gambar %d, tersimpan %d"), Sim.Score, Game.Photos.Num(), FPaths::FileExists(Photo->GetFile())));
				return;
			}
			if (!FMath::IsNearlyEqual(House->Kirana->GetActorScale3D().X, 1.0, 0.03))
			{
				Fail(TEXT("sudah tiga kali kompak tetapi belum sama besar"));
				return;
			}
			Shot(TEXT("4_strip"));
			Next();
		}
		else if (StepTime > 45.0)
		{
			Fail(TEXT("strip tidak tersimpan"));
		}
		break;
	}
	case 4:
		// Setelah permainannya selesai: gaya bebas di telapak tangan.
		if (Photo->GetStage() == FRdtPhoto::EStage::Strip)
		{
			Kirana.Move.X = StepTime > 1.7 && bTap ? 1.0 : 0.0;
			if (StepTime > 8.0)
			{
				Fail(TEXT("gaya bebas tidak terbuka"));
			}
		}
		else if (Photo->GetStage() == FRdtPhoto::EStage::Posing && !Photo->GetBackdrop().bPalm)
		{
			// Belum ada kancing hati, jadi hanya dua tempat pertama yang terbuka.
			Photo->ChangeBackdrop(-1);
			const bool bPalm = Photo->GetBackdrop().bPalm;
			Photo->ChangeBackdrop(1);
			if (!bPalm || Photo->GetBackdrop().bPalm)
			{
				Fail(TEXT("tempat yang terkunci ikut terbuka"));
				return;
			}
			Photo->ChangeBackdrop(1);
			StepTime = 0.0;
		}
		else if (StepTime > 1.0)
		{
			Shot(TEXT("5_telapak"));
			if (StepTime > 1.3)
			{
				SeenPhotos = 0;
				Photo->Press();
				Next();
			}
		}
		break;
	case 5:
		// Tiap jepretan memakai gaya yang berbeda.
		if (Photo->GetTaken() != SeenPhotos && Photo->GetStage() == FRdtPhoto::EStage::Counting)
		{
			SeenPhotos = Photo->GetTaken();
			if (SeenPhotos > 0)
			{
				Photo->ChangePose(0, SeenPhotos);
				Photo->ChangePose(1, 2);
			}
		}
		if (Photo->IsSaved())
		{
			if (Game.Photos.Num() != FRdtPhoto::Shots || !FPaths::FileExists(Photo->GetFile()) || FRdtPhoto::Newest() != Photo->GetFile())
			{
				Fail(TEXT("strip tidak lengkap"));
				return;
			}
			Shot(TEXT("6_strip"));
			Next();
		}
		else if (StepTime > 25.0)
		{
			Fail(TEXT("strip tidak tersimpan"));
		}
		break;
	case 6:
		if (StepTime > 0.6)
		{
			Game.TogglePhoto();
			Next();
		}
		break;
	default:
		if (StepTime > 0.8)
		{
			const double Off = FMath::Max(FVector::Dist2D(House->Damar->GetActorLocation(), Homes[0]), FVector::Dist2D(House->Kirana->GetActorLocation(), Homes[1]));
			const bool bBack = Off < 12.0 && !Game.GetPhoto() && House->Kirana->GetActorScale3D().Equals(FVector::OneVector) && House->Kirana->IsOnGround();
			Shot(TEXT("7_kembali"));
			if (StepTime > 1.2)
			{
				Finish(bBack, FString::Printf(TEXT("diajak, disetujui, kompak 3 dari 4, dua strip tersimpan, kembali meleset %.1f cm"), Off));
			}
		}
		break;
	}
}
