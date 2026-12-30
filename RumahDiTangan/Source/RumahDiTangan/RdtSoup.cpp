#include "RdtSoup.h"
#include "RdtMath.h"
#include "RdtTilt.h"

void FSoupSim::Rock(double Tilt, double Dt)
{
	for (int32 Index = 0; Index < 2; ++Index)
	{
		// Bandul biasa: yang berubah arah bawahnya, jadi tampahnya menyusul lalu kebablasan sedikit.
		const double Down = FMath::DegreesToRadians(Tilt);
		for (double Left = Dt; Left > 0.0; Left -= 1.0 / 120.0)
		{
			const double Step = FMath::Min(Left, 1.0 / 120.0);
			LeanSpeed[Index] += (-RdtTilt::Gravity / Rope * FMath::Sin(Lean[Index] - Down) - 2.2 * LeanSpeed[Index]) * Step;
			Lean[Index] = FMath::Clamp(Lean[Index] + LeanSpeed[Index] * Step, -0.8, 0.8);
		}
	}
}

double FSoupSim::GetGap(int32 From) const
{
	using namespace RdtCellar;
	const double Ends[] = {LedgeEnd, GetDish(0) + Dish, Stack + Crate, GetDish(1) + Dish}, Starts[] = {GetDish(0) - Dish, Stack - Crate, GetDish(1) - Dish, RackStart};
	return Starts[From] - Ends[From];
}

void FSoupSim::Knock(int32 Drawer, int32 Standing)
{
	for (int32 Index = 0; Index < RdtCellar::Drawers; ++Index)
	{
		// Getarannya menutup laci yang lain, kecuali yang tertahan badan Kirana.
		if (Index != Drawer && Index != Standing && bOut[Index])
		{
			bOut[Index] = false;
			Events.Add(ESoupEvent::DrawerShut);
		}
	}
	if (Drawer == RdtCellar::Drawers - 1 && !bLoose)
	{
		bLoose = true;
		Events.Add(ESoupEvent::DrawerStuck);
		return;
	}
	if (!bOut[Drawer])
	{
		Events.Add(ESoupEvent::DrawerOut);
	}
	bOut[Drawer] = true;
	Stays[Drawer] = StayTime;
}

void FSoupSim::AdvanceDrawers(int32 Standing, double Dt)
{
	for (int32 Index = 0; Index < RdtCellar::Drawers; ++Index)
	{
		if (Index == Standing)
		{
			Stays[Index] = FMath::Max(Stays[Index], 1.5);
			if (Round < Index + 1)
			{
				Round = Index + 1;
				Events.Add(ESoupEvent::Climbs);
			}
		}
		else if (bOut[Index] && (Stays[Index] -= Dt) < 0.0)
		{
			bOut[Index] = false;
			Events.Add(ESoupEvent::DrawerShut);
		}
	}
}

bool FSoupSim::Shake()
{
	if (Leaf != ELeaf::None || Leaves >= LeavesNeeded)
	{
		return false;
	}
	// Jatuhnya selalu di sisi pohon yang menghadap jalan, bergantian tempat.
	const double Angle = FMath::DegreesToRadians(-150.0 + 36.0 * ((Shakes * 3) % 4) + 9.0 * FMath::Sin(Shakes * 2.3));
	Drop = FVector2D(RdtCellar::Tree) + FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * 262.0;
	++Shakes;
	Leaf = ELeaf::Outside;
	LeafTime = 0.0;
	Events.Add(ESoupEvent::LeafFalls);
	return true;
}

FVector FSoupSim::GetLeafOutside() const
{
	const double T = FMath::Clamp(LeafTime / OutsideTime, 0.0, 1.0);
	const FVector2D From = FMath::Lerp(FVector2D(RdtCellar::Tree), Drop, 0.45);
	// Berayun seperti daun sungguhan, makin tenang mendekati bawah.
	const double Sway = (34.0 + 9.0 * (Shakes % 4)) * (1.0 - T) * FMath::Sin(LeafTime * 3.4);
	const FVector2D Way = (Drop - FVector2D(RdtCellar::Tree)).GetSafeNormal();
	const FVector2D Flat = FMath::Lerp(From, Drop, FMath::Min(1.0, T * 1.5)) + FVector2D(-Way.Y, Way.X) * Sway;
	return FVector(Flat, FMath::Lerp(DropFrom, DropTo, T));
}

FVector FSoupSim::GetLeafInside() const
{
	const double T = FMath::Clamp(LeafTime / InsideTime, 0.0, 1.0);
	const double Sway = 1.0 - T * 0.7;
	return FVector(Land.X + 46.0 * Sway * FMath::Sin(LeafTime * 2.9), Land.Y + 26.0 * Sway * FMath::Sin(LeafTime * 2.1 + 0.8), FMath::Lerp(305.0, 4.0, T));
}

void FSoupSim::AdvanceLeaf(double Dt, const FVector2D& Chimney, const FVector& Feet, bool bInKitchen)
{
	if (Leaf == ELeaf::None)
	{
		return;
	}
	LeafTime += Dt;
	if (Leaf == ELeaf::Outside)
	{
		if (LeafTime < OutsideTime)
		{
			return;
		}
		const FVector2D Off = Drop - Chimney;
		if (Off.Size() > ChimneyReach)
		{
			Leaf = ELeaf::None;
			Events.Add(ESoupEvent::LeafMissed);
			return;
		}
		// Meleset sedikit di luar berarti jauh di dalam.
		Land = FVector2D(FMath::Clamp(400.0 + Off.X * 4.0, 280.0, 500.0), FMath::Clamp(60.0 + Off.Y * 4.0, -60.0, 120.0));
		Leaf = ELeaf::Inside;
		LeafTime = 0.0;
		Events.Add(ESoupEvent::LeafInside);
		return;
	}
	const FVector Here = GetLeafInside();
	if (bInKitchen && FVector::Dist2D(Here, Feet) < CatchReach && Here.Z < Feet.Z + CatchHeight && Here.Z > Feet.Z + 20.0)
	{
		++Leaves;
		Leaf = ELeaf::None;
		Events.Add(ESoupEvent::LeafCaught);
	}
	else if (LeafTime >= InsideTime)
	{
		Leaf = ELeaf::None;
		Events.Add(ESoupEvent::LeafWasted);
	}
}

void FSoupSim::AdvanceCook(double Dt)
{
	if (!IsCooking())
	{
		return;
	}
	Heat = FMath::Max(0.0, Heat - 0.13 * Dt);
	FlipAge += Dt;
	// Diaduk = sendoknya berputar. Arah pertamanya pilihan Damar, dan sesudah itu yang diminta selalu kebalikan dari yang sedang ia lakukan.
	Spoon = RdtMath::Ease(Spoon, Stick.GetClampedToMaxSize(1.0), Dt, 14.0);
	constexpr double Rim = 0.35;
	double Turn = 0.0;
	if (Spoon.Size() > Rim)
	{
		if (LastStir.Size() > Rim)
		{
			Turn = FMath::FindDeltaAngleRadians(FMath::Atan2(LastStir.Y, LastStir.X), FMath::Atan2(Spoon.Y, Spoon.X));
			// Menyeberang lewat tengah panci bukan mengaduk.
			Turn = FMath::Abs(Turn) > 2.2 ? 0.0 : Turn;
		}
		LastStir = Spoon;
	}
	StirAngle += Turn;
	Swirl = RdtMath::Ease(Swirl, Dt > 0.0 ? Turn / Dt : 0.0, Dt, 2.4);
	if (StirWay == 0 && FMath::Abs(Swirl) > 1.0)
	{
		StirWay = Swirl > 0.0 ? 1 : -1;
	}
	const double Rate = FMath::Clamp(Swirl * StirWay / 2.0, 0.0, 1.0);
	Stir = RdtMath::Ease(Stir, Rate, Dt, Rate > Stir ? 6.0 : 2.0);
	const double Good = (IsHeatGood() ? 0.5 : Heat > WarmFrom ? 0.25 : 0.0) + 0.5 * FMath::Min(1.0, Stir * 1.6);
	Cook = FMath::Min(1.0, Cook + Dt / CookTime * (Good > 0.75 ? Good : Good * 0.4));
	if (!bTold)
	{
		Cook = FMath::Min(Cook, 1.0 / Turns - 0.02);
	}
	if (Heat >= HotFrom)
	{
		// Kepanasan: supnya meluap dan mundur sedikit, tetapi tidak pernah melewati seperempat yang sudah lewat.
		Cook = FMath::Max(double(Quarter) / Turns, Cook - 0.03 * Dt);
	}
	if (const int32 Reached = FMath::Min(Turns - 1, FMath::FloorToInt32(Cook * Turns)); Reached > Quarter)
	{
		Quarter = Reached;
		if (StirWay != 0)
		{
			StirWay = FMath::Abs(Swirl) > 0.7 ? (Swirl > 0.0 ? -1 : 1) : -StirWay;
			FlipAge = 0.0;
			Events.Add(ESoupEvent::StirFlips);
		}
	}
	if (Cook >= 1.0)
	{
		bCooked = true;
		Events.Add(ESoupEvent::Boils);
	}
}

namespace
{
	FVector Curve(const FVector& A, const FVector& B, const FVector& C, const FVector& D, double T)
	{
		return 0.5 * (2.0 * B + (C - A) * T + (2.0 * A - 5.0 * B + 4.0 * C - D) * T * T + (3.0 * B - A - 3.0 * C + D) * T * T * T);
	}
}

void FBalloonSim::Begin(const FVector& From)
{
	// Keliling: jalan, atas lembah, ujung kebun, lalu turun ke halaman.
	const FVector Marks[] = {From, FVector(From.X - 260.0, From.Y - 60.0, 420.0), FVector(700.0, -260.0, 560.0), FVector(350.0, -1100.0, 560.0), FVector(800.0, -2050.0, 420.0),
		FVector(1500.0, -2350.0, 420.0), FVector(2250.0, -1750.0, 500.0), FVector(2450.0, -700.0, 620.0), FVector(2150.0, 700.0, 620.0), FVector(2050.0, 1650.0, 540.0),
		FVector(1300.0, 2100.0, 520.0), FVector(560.0, 1500.0, 540.0), FVector(520.0, 620.0, 520.0), FVector(860.0, 160.0, 330.0), FVector(1250.0, 130.0, 98.0)};
	constexpr int32 Parts = 24;
	Path.Reset();
	const int32 Count = UE_ARRAY_COUNT(Marks);
	for (int32 Index = 0; Index + 1 < Count; ++Index)
	{
		for (int32 Part = 0; Part < Parts; ++Part)
		{
			Path.Add(Curve(Marks[FMath::Max(0, Index - 1)], Marks[Index], Marks[Index + 1], Marks[FMath::Min(Count - 1, Index + 2)], double(Part) / Parts));
		}
	}
	Path.Add(Marks[Count - 1]);
	Lengths = {0.0};
	for (int32 Index = 1; Index < Path.Num(); ++Index)
	{
		Lengths.Add(Lengths.Last() + FVector::Dist(Path[Index - 1], Path[Index]));
	}
	Along = Time = Side = SideSpeed = Up = Gust = 0.0;
	Heat = 0.55;
	bFlying = true;
	bLanded = false;
	Lap = Taken = CrowsDone = Kicks = 0;
	LapAge = 100.0;
	Spot = From;
	Rings.Reset();
	const double From1 = 1300.0, To1 = GetLength() - 1500.0;
	for (int32 Index = 0; Index < Hoops; ++Index)
	{
		Rings.Add({FMath::Lerp(From1, To1, double(Index) / (Hoops - 1)), SideReach * 0.8 * FMath::Sin(Index * 1.25), UpReach * 0.6 * FMath::Sin(Index * 0.8 + 0.9)});
	}
}

FVector FBalloonSim::At(double Distance) const
{
	if (Path.Num() == 0)
	{
		return FVector::ZeroVector;
	}
	const int32 Next = FMath::Clamp(Algo::UpperBound(Lengths, Distance), 1, Path.Num() - 1);
	const double T = FMath::Clamp((Distance - Lengths[Next - 1]) / FMath::Max(0.01, Lengths[Next] - Lengths[Next - 1]), 0.0, 1.0);
	return FMath::Lerp(Path[Next - 1], Path[Next], T);
}

FVector FBalloonSim::WayAt(double Distance) const
{
	const FVector Way = At(Distance + 90.0) - At(FMath::Max(0.0, Distance - 90.0));
	return FVector(Way.X, Way.Y, 0.0).GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector);
}

FVector FBalloonSim::GetRing(const FRing& Ring) const
{
	const FVector Way = WayAt(Ring.Along);
	return At(Ring.Along) + FVector(-Way.Y, Way.X, 0.0) * Ring.Side + FVector(0.0, 0.0, Ring.Up);
}

bool FBalloonSim::Kick()
{
	if (!CanKick())
	{
		return false;
	}
	Crow = ECrow::Kicked;
	CrowTime = 0.0;
	++Kicks;
	Events.Add(EEvent::CrowLeaves);
	return true;
}

void FBalloonSim::Shut(int32 Window)
{
	bOpen[Window] = false;
}

void FBalloonSim::Advance(double Dt, double Move)
{
	if (!bFlying)
	{
		return;
	}
	Time += Dt;
	const double Total = GetLength();
	// Pelan saat lepas landas dan mendarat.
	const double Pace = FMath::Clamp(FMath::Min(Time / 2.5, (Total - Along) / 420.0), 0.22, 1.0);
	Along = FMath::Min(Total, Along + Speed * Pace * Dt);
	// Di awal dan akhir jalurnya sendiri yang menentukan.
	const double Free = FMath::Clamp(FMath::Min(Along / 900.0, (Total - Along) / 1100.0), 0.0, 1.0);

	const double Leak = (bOpen[0] ? 0.07 : 0.0) + (bOpen[1] ? 0.07 : 0.0) + (Crow == ECrow::Pecking ? 0.05 : 0.0);
	Heat = FMath::Clamp(Heat - (0.085 + Leak) * Dt, 0.0, 1.0);
	Gust = FMath::Max(0.0, Gust - Dt);
	Up = RdtMath::Ease(Up, FMath::Min(UpReach, FMath::Lerp(-UpReach, UpReach, Heat) + 55.0 * FMath::Min(1.0, Gust)), Dt, 1.1);
	SideSpeed = RdtMath::Ease(SideSpeed, Move * 260.0, Dt, 2.6);
	Side += SideSpeed * Dt;
	if (FMath::Abs(Side) > SideReach)
	{
		Side = FMath::Clamp(Side, -SideReach, SideReach);
		SideSpeed = 0.0;
	}
	const FVector Way = WayAt(Along);
	Spot = At(Along) + (FVector(-Way.Y, Way.X, 0.0) * Side + FVector(0.0, 0.0, Up)) * Free;
	LapAge += Dt;
	Spot += LapShift * (1.0 - FMath::SmoothStep(0.0, LapBlend, LapAge));
	Spot.Z = FMath::Max(98.0, Spot.Z);

	for (FRing& Ring : Rings)
	{
		if (!Ring.bPassed && Along > Ring.Along)
		{
			Ring.bPassed = true;
			// Pusarannya setinggi rumah di atas kepala Damar, jadi yang dihitung hanya selisih samping dan tinggi.
			if (FVector2D(Side - Ring.Side, Up - Ring.Up).Size() < RingReach * (1.0 + 0.3 * Lap))
			{
				Ring.bTaken = true;
				++Taken;
				// Angin naik menolong: balonnya terangkat, dan udara di dalamnya tidak cepat dingin.
				Gust = 1.4;
				Heat = FMath::Min(1.0, Heat + 0.04);
				Events.Add(EEvent::Ring);
			}
		}
	}

	CrowTime += Dt;
	switch (Crow)
	{
	case ECrow::Away:
		if (CrowsDone < Crows && Along > Total * (0.14 + 0.125 * CrowsDone))
		{
			++CrowsDone;
			Crow = ECrow::Coming;
			CrowTime = 0.0;
			Events.Add(EEvent::CrowComes);
			// Kepak sayapnya sekaligus membuka satu jendela dapur, jadi keduanya sama-sama sibuk.
			if (CrowsDone > 1)
			{
				bOpen[CrowsDone % 2] = true;
				Events.Add(EEvent::WindowOpens);
			}
		}
		break;
	case ECrow::Coming:
		if (CrowTime > ComeTime)
		{
			Crow = ECrow::Pecking;
			CrowTime = 0.0;
			Events.Add(EEvent::CrowPecks);
		}
		break;
	case ECrow::Pecking:
		if (CrowTime > PeckTime)
		{
			Crow = ECrow::Kicked;
			CrowTime = 0.0;
		}
		break;
	case ECrow::Kicked:
		if (CrowTime > 1.6)
		{
			Crow = ECrow::Away;
		}
		break;
	}

	if (Along > Total - 1380.0 && Taken < RingsNeeded && Lap < LastLap)
	{
		// Belum cukup tinggi buat menyeberang. Selimutnya membelok kembali ke awal jalurnya, dan pusaran yang terlewat muncul lagi.
		++Lap;
		const FVector Here = Spot;
		constexpr double Back = 700.0;
		Along = Back;
		LapAge = 0.0;
		LapShift = Here - (At(Along) + (FVector(-WayAt(Along).Y, WayAt(Along).X, 0.0) * Side + FVector(0.0, 0.0, Up)) * FMath::Clamp(Along / 900.0, 0.0, 1.0));
		for (FRing& Ring : Rings)
		{
			Ring.bPassed = Ring.bTaken || Ring.Along < Back + Speed * LapBlend;
		}
		Events.Add(EEvent::Again);
	}
	if (Along >= Total - 1.0)
	{
		bFlying = false;
		bLanded = true;
		Events.Add(EEvent::Lands);
	}
}
