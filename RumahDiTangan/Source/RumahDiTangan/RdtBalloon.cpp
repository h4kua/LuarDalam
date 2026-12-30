// Aturan terbang dengan balon perca: jalurnya, udara yang naik, bangau, awan dingin, dan gagak.
#include "RdtSoup.h"
#include "Algo/BinarySearch.h"
#include "RdtMath.h"

namespace
{
	FVector Curve(const FVector& A, const FVector& B, const FVector& C, const FVector& D, double T)
	{
		return 0.5 * (2.0 * B + (C - A) * T + (2.0 * A - 5.0 * B + 4.0 * C - D) * T * T + (3.0 * B - A - 3.0 * C + D) * T * T * T);
	}

	/** Asapnya condong ke arah angin kampung, lihat WindWay di RdtVillage.cpp. */
	const FVector SmokeLean = FVector(0.55, 0.83, 0.0).GetSafeNormal() * 110.0;

	/** Titik jalur: ujung sawah, ujung kampung, dan ujung angin atas adalah batas babaknya. */
	constexpr int32 Parts = 24, SawahEnds = 8, KampungEnds = 17, AtasEnds = 25;
	constexpr double TurnRadius = 520.0;

	/** Jerami yang dibakar di sawah selatan. */
	const FVector Straw[] = {FVector(-560.0, -2520.0, 158.0), FVector(-1290.0, -2230.0, 163.0), FVector(-1890.0, -1870.0, 205.0)};
	/** Cerobong rumah warga menurut home() di level.py, dan dapur umum di samping balai. */
	const FVector Kitchens[] = {FVector(-2138.0, -523.0, 648.0), FVector(-2151.0, 900.0, 642.0), FVector(-2718.0, 851.0, 757.0), FVector(-3616.0, 412.0, 893.0), FVector(-4236.0, 709.0, 1107.0), FVector(-4790.0, 1180.0, 616.0)};
}

void FBalloonSim::Measure()
{
	Lengths = {0.0};
	for (int32 Index = 1; Index < Path.Num(); ++Index)
	{
		Lengths.Add(Lengths.Last() + FVector::Dist(Path[Index - 1], Path[Index]));
	}
}

void FBalloonSim::Begin(const FVector& From)
{
	const FVector Marks[] = {From, FVector(From.X - 260.0, From.Y - 60.0, 420.0), FVector(900.0, -620.0, 660.0), FVector(520.0, -1500.0, 700.0), FVector(120.0, -2250.0, 740.0),
		// Sawah selatan.
		FVector(-560.0, -2560.0, 780.0), FVector(-1300.0, -2330.0, 860.0), FVector(-1830.0, -1840.0, 940.0), FVector(-2010.0, -1250.0, 1020.0),
		// Di atas atap kampung, sampai pelataran balai.
		FVector(-2150.0, -520.0, 1120.0), FVector(-2030.0, 220.0, 1160.0), FVector(-2130.0, 860.0, 1200.0), FVector(-2700.0, 1090.0, 1270.0), FVector(-3250.0, 700.0, 1350.0), FVector(-3640.0, 420.0, 1440.0), FVector(-4180.0, 610.0, 1580.0), FVector(-4640.0, 1160.0, 1700.0), FVector(-4600.0, 1900.0, 1790.0),
		// Angin atas: balik ke timur, melewati sawah utara sampai ke bukit.
		FVector(-3900.0, 2500.0, 1800.0), FVector(-2700.0, 2650.0, 1740.0), FVector(-1300.0, 2850.0, 1660.0), FVector(200.0, 3150.0, 1580.0), FVector(1700.0, 3150.0, 1520.0), FVector(3100.0, 2600.0, 1460.0), FVector(4200.0, 1500.0, 1380.0), FVector(4500.0, 300.0, 1220.0),
		// Turun lagi menjemput Oyen.
		FVector(3900.0, -420.0, 980.0), FVector(3000.0, -330.0, 640.0), FVector(2050.0, 60.0, 300.0), FVector(1250.0, 130.0, 98.0)};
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
	Measure();
	Along = Time = Side = SideSpeed = Up = Gust = Out = 0.0;
	Heat = 0.55;
	bFlying = true;
	bLanded = bCold = false;
	Leg = Taken = CrowsDone = Kicks = Scrapes = 0;
	Crow = ECrow::Away;
	Spot = From;
	Heading = FVector::ZeroVector;
	Hot = 0.0;
	const double Ends[] = {0.0, Lengths[SawahEnds * Parts], Lengths[KampungEnds * Parts], Lengths[AtasEnds * Parts]};
	Legs = {{Ends[0], Ends[1], 3}, {Ends[1], Ends[2], 4}, {Ends[2], Ends[3], 4}};
	const auto Within = [&](int32 Which, double Part) { return FMath::Lerp(Ends[Which], Ends[Which + 1], Part); };

	Rings.Reset();
	// Dua yang pertama di atas pohon lembah: tempat belajar, dan tidak ada yang mengganggu.
	Rings.Add({1500.0, -110.0, 10.0});
	Rings.Add({2650.0, 170.0, 60.0});
	const auto Smoke = [this](const FVector& Base)
	{
		const FVector Spot2 = Base + SmokeLean;
		double Best = UE_BIG_NUMBER, Where = 0.0;
		for (int32 Index = 0; Index < Path.Num(); ++Index)
		{
			if (const double Far = FVector::DistSquared2D(Path[Index], Spot2); Far < Best)
			{
				Best = Far;
				Where = Lengths[Index];
			}
		}
		const FVector Way = WayAt(Where);
		FRing& New = Rings.AddDefaulted_GetRef();
		New.Along = Where;
		New.Side = FVector::DotProduct(Spot2 - At(Where), FVector(-Way.Y, Way.X, 0.0));
		New.Kind = ELift::Smoke;
		New.Base = Base;
	};
	for (const FVector& Base : Straw)
	{
		Smoke(Base);
	}
	for (const FVector& Base : Kitchens)
	{
		Smoke(Base);
	}
	constexpr double BirdsAt[] = {0.09, 0.25, 0.41, 0.56, 0.71, 0.88}, BirdSide[] = {150.0, -170.0, 120.0, 190.0, -190.0, -130.0}, BirdUp[] = {40.0, -60.0, 95.0, -40.0, 70.0, 0.0};
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(BirdsAt); ++Index)
	{
		Rings.Add({Within(2, BirdsAt[Index]), BirdSide[Index], BirdUp[Index], ELift::Bird});
	}
	Rings.Sort([](const FRing& A, const FRing& B) { return A.Along < B.Along; });

	Flocks = {{Within(0, 0.78), 70.0, 1.0}, {Within(1, 0.30), 70.0, -1.0}, {Within(1, 0.80), -70.0, 1.0}, {Within(2, 0.335), -70.0, 1.0}, {Within(2, 0.79), 70.0, -1.0}};
	Clouds = {{Within(2, 0.17), -20.0, 0.0}, {Within(2, 0.49), 120.0, 40.0}, {Within(2, 0.50), -110.0, -60.0}, {Within(2, 0.635), 0.0, 20.0}, {Within(2, 0.95), 90.0, 0.0}};
	Kites.Reset();
	Snags = 0;
	// Sepasang demi sepasang, celahnya bergantian sisi.
	constexpr double Between[] = {-120.0, 125.0, -40.0, 150.0};
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(Between); ++Index)
	{
		const double Where = Ends[3] + 420.0 + 560.0 * Index;
		Kites.Add({Where, Between[Index] - 135.0, 45.0});
		Kites.Add({Where + 60.0, Between[Index] + 135.0, 70.0});
	}
	CrowAt = {Within(0, 0.60), Within(1, 0.18), Within(1, 0.60), Within(2, 0.12), Within(2, 0.44), Within(2, 0.68)};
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

bool FBalloonSim::IsInside(const FRing& Ring) const
{
	return FVector2D(Side - Ring.Side, Ring.Kind == ELift::Smoke ? 0.0 : Up - Ring.Up).Size() < GetReach();
}

bool FBalloonSim::IsFlockNear() const
{
	return Flocks.ContainsByPredicate([this](const FFlock& One) { return One.bTold && !One.bPassed; });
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

void FBalloonSim::Circle()
{
	FLeg& Mine = Legs[Leg];
	const double Where = Mine.End;
	const FVector Center = At(Where), Way = WayAt(Where);
	// Di sawah dan kampung berputar ke arah kampungnya, di bukit ke arah pohon.
	const double Turn = Leg < 2 ? -1.0 : 1.0;
	const FVector Right(-Way.Y * Turn, Way.X * Turn, 0.0);
	const int32 Next = FMath::Clamp(Algo::UpperBound(Lengths, Where), 1, Path.Num() - 1);
	TArray<FVector> Loop = {Center};
	constexpr int32 Bits = 48;
	for (int32 Index = 1; Index <= Bits; ++Index)
	{
		const double Angle = UE_DOUBLE_TWO_PI * Index / Bits;
		Loop.Add(Center + Right * TurnRadius * (1.0 - FMath::Cos(Angle)) + Way * TurnRadius * FMath::Sin(Angle));
	}
	const double Before = GetLength();
	Path.Insert(Loop, Next);
	Measure();
	const double Longer = GetLength() - Before;
	for (FRing& Ring : Rings)
	{
		Ring.Along += Ring.Along > Where ? Longer : 0.0;
	}
	for (FFlock& Flock : Flocks)
	{
		Flock.Along += Flock.Along > Where ? Longer : 0.0;
	}
	for (FCloud& Cloud : Clouds)
	{
		Cloud.Along += Cloud.Along > Where ? Longer : 0.0;
	}
	for (FKite& Kite : Kites)
	{
		Kite.Along += Kite.Along > Where ? Longer : 0.0;
	}
	for (double& Place : CrowAt)
	{
		Place += Place > Where ? Longer : 0.0;
	}
	for (int32 Index = Leg; Index < Legs.Num(); ++Index)
	{
		Legs[Index].End += Longer;
		Legs[Index].Start += Index > Leg ? Longer : 0.0;
	}
	for (int32 Index = 0; Index < 3; ++Index)
	{
		Rings.Add({Where + Longer * (0.22 + 0.28 * Index), Index == 1 ? 160.0 : -160.0, Index == 1 ? 40.0 : -30.0, Leg == 2 ? ELift::Bird : ELift::Leaf});
	}
	Rings.Sort([](const FRing& A, const FRing& B) { return A.Along < B.Along; });
	++Mine.Turns;
	Events.Add(EEvent::Again);
}

void FBalloonSim::RunCrow(double Dt)
{
	CrowTime += Dt;
	switch (Crow)
	{
	case ECrow::Away:
		if (CrowAt.IsValidIndex(CrowsDone) && Along > CrowAt[CrowsDone])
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
	const double Free = FMath::Clamp(FMath::Min(Along / 900.0, (Total - Along) / 1500.0), 0.0, 1.0);

	bCold = false;
	for (FCloud& Cloud : Clouds)
	{
		if (FMath::Abs(Along - Cloud.Along) < 170.0 && FVector2D(Side - Cloud.Side, Up - Cloud.Up).Size() < 125.0)
		{
			bCold = true;
			if (!Cloud.bTold)
			{
				Cloud.bTold = true;
				Events.Add(EEvent::Chills);
			}
		}
	}
	const double Leak = (bOpen[0] ? 0.07 : 0.0) + (bOpen[1] ? 0.07 : 0.0) + (Crow == ECrow::Pecking ? 0.05 : 0.0) + (bCold ? 0.26 : 0.0);
	Heat = FMath::Clamp(Heat - (0.085 + Leak) * Dt, 0.0, 1.0);
	Gust = FMath::Max(0.0, Gust - Dt);
	Up = RdtMath::Ease(Up, FMath::Min(UpReach, FMath::Lerp(-UpReach, UpReach, Heat) + 55.0 * FMath::Min(1.0, Gust)), Dt, 1.1);
	SideSpeed = RdtMath::Ease(SideSpeed, Move * 260.0 + GetCross(), Dt, 2.6);
	Side += SideSpeed * Dt;
	if (FMath::Abs(Side) > SideReach)
	{
		Side = FMath::Clamp(Side, -SideReach, SideReach);
		SideSpeed = 0.0;
	}
	// Arahnya dihaluskan: lingkaran yang baru disisipkan membelokkan jalurnya seketika.
	Heading = Heading.IsNearlyZero() ? WayAt(Along) : FMath::Lerp(Heading, WayAt(Along), 1.0 - FMath::Exp(-8.0 * Dt)).GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector);
	const FVector Way = Heading;
	Spot = At(Along) + (FVector(-Way.Y, Way.X, 0.0) * Side + FVector(0.0, 0.0, Up)) * Free;
	Spot.Z = FMath::Max(98.0, Spot.Z);

	for (FRing& Ring : Rings)
	{
		if (!Ring.bPassed && Along > Ring.Along)
		{
			Ring.bPassed = true;
			// Udara di balon yang hampir padam terlalu dingin buat ikut naik: tanpa Kirana, ayunan Damar percuma.
			if (Heat > 0.18 && IsInside(Ring))
			{
				Ring.bTaken = true;
				++Taken;
				if (IsClimbing())
				{
					++Legs[Leg].Taken;
				}
				// Angin naik menolong: balonnya terangkat, dan udara di dalamnya tidak cepat dingin.
				Gust = 1.4;
				Heat = FMath::Min(1.0, Heat + 0.04);
				Events.Add(EEvent::Ring);
			}
		}
	}
	for (FFlock& Flock : Flocks)
	{
		if (!Flock.bTold && Along > Flock.Along - 2700.0)
		{
			Flock.bTold = true;
			Events.Add(EEvent::FlockComes);
		}
		if (!Flock.bPassed && Along > Flock.Along)
		{
			Flock.bPassed = true;
			if (FMath::Abs(Up - Flock.Up) < FlockReach)
			{
				Heat = FMath::Max(0.0, Heat - 0.22);
				SideSpeed -= Flock.From * 210.0;
				Events.Add(EEvent::FlockHits);
			}
		}
	}

	for (FKite& Kite : Kites)
	{
		if (!Kite.bPassed && Along > Kite.Along)
		{
			Kite.bPassed = true;
			if (FMath::Abs(Side - Kite.Side) < KiteReach && Up < Kite.Up + 30.0)
			{
				// Talinya menahan sebentar, lalu putus: balonnya terlempar balik dan panasnya tumpah.
				Kite.bSnagged = true;
				++Snags;
				SideSpeed = (Side < Kite.Side ? -1.0 : 1.0) * 190.0;
				Heat = FMath::Max(0.0, Heat - 0.15);
				Events.Add(EEvent::Tangles);
			}
		}
	}

	Hot = Heat > 0.95 ? Hot + Dt : FMath::Max(0.0, Hot - 2.0 * Dt);
	if (Hot > 1.0)
	{
		Hot = 0.0;
		Heat = 0.62;
		Events.Add(EEvent::Boils);
	}

	// Apinya padam: balonnya turun sampai menyapu pucuk pohon, dan ketinggian yang sudah didapat hilang satu.
	Out = Heat < 0.02 ? Out + Dt : 0.0;
	if (Out > 3.5)
	{
		Out = 0.0;
		Heat = 0.16;
		++Scrapes;
		if (IsClimbing())
		{
			Legs[Leg].Taken = FMath::Max(0, Legs[Leg].Taken - 1);
		}
		Events.Add(EEvent::Scrapes);
	}

	RunCrow(Dt);

	if (IsClimbing() && Along > Legs[Leg].End)
	{
		if (Legs[Leg].Taken < Legs[Leg].Need)
		{
			Circle();
		}
		else
		{
			++Leg;
			Events.Add(EEvent::Climbed);
		}
	}
	if (Along >= Total - 1.0)
	{
		bFlying = false;
		bLanded = true;
		Events.Add(EEvent::Lands);
	}
}
