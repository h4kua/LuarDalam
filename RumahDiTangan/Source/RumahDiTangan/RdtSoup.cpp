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
