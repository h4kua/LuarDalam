#include "RdtConfluenceRules.h"

using namespace RdtConfluence;

namespace
{
	// Baris 0 = tempat berpijak. Tiap baris punya paling sedikit satu pegangan kering yang terjangkau dari baris sebelumnya, lihat Rdt.Tempuran.Pegangan.
	const TCHAR* const RootPlan[] = {TEXT(".o."), TEXT("oox"), TEXT("xo."), TEXT(".xo"), TEXT("ooo"), TEXT("o.x"), TEXT("ox."), TEXT("xo."), TEXT("ooo"), TEXT("x.o"), TEXT(".xo"), TEXT("xox"), TEXT("ooo")};
	const TCHAR* const CliffPlan[] = {TEXT(".o."), TEXT("ox."), TEXT("o.x"), TEXT("ooo"), TEXT("x.o"), TEXT(".xo"), TEXT("xo."), TEXT("ooo"), TEXT("oxx"), TEXT("xo."), TEXT(".o.")};

	double Wrap(double Angle) { return FMath::UnwindDegrees(Angle); }
	double Toward(double From, double To, double Most) { return From + FMath::Clamp(To - From, -Most, Most); }
}

FHoldWall FHoldWall::Roots()
{
	FHoldWall Wall;
	Wall.Plan = RootPlan;
	Wall.Rows = UE_ARRAY_COUNT(RootPlan) - 1;
	Wall.Pitch = ClimbTop / Wall.Rows;
	Wall.Rests = {0, 4, 8, 12};
	return Wall;
}

FHoldWall FHoldWall::Cliff()
{
	FHoldWall Wall;
	Wall.Plan = CliffPlan;
	Wall.Rows = UE_ARRAY_COUNT(CliffPlan) - 1;
	Wall.Pitch = 120.0;
	Wall.Rests = {0, 3, 7, 10};
	return Wall;
}

FVector2D FHoldWall::Where() const
{
	const double Alpha = FMath::SmoothStep(0.0, 1.0, Step);
	return FVector2D((FMath::Lerp(double(FromLane), double(Lane), Alpha) - 1.0) * LaneWide, FMath::Lerp(double(FromRow), double(Row), Alpha));
}

FIntPoint FHoldWall::Aim(int32 Side, int32 Along) const
{
	const FIntPoint Goal(Row + Along, Lane + Side);
	return At(Goal.X, Goal.Y) == TCHAR('.') ? FIntPoint(Row, Lane) : Goal;
}

FIntPoint FHoldWall::Best() const
{
	// Dari ujung ke belakang: berapa langkah lagi dari tiap pegangan kering.
	constexpr int32 Far = 1000;
	TArray<int32> Left;
	Left.Init(Far, (Rows + 1) * Lanes);
	const auto Read = [&](int32 InRow, int32 InLane) { return At(InRow, InLane) == TCHAR('o') ? Left[InRow * Lanes + InLane] : Far; };
	for (int32 InRow = Rows; InRow >= Row; --InRow)
	{
		for (int32 Pass = 0; Pass < Lanes; ++Pass)
		{
			for (int32 InLane = 0; InLane < Lanes; ++InLane)
			{
				if (At(InRow, InLane) == TCHAR('o'))
				{
					int32& Now = Left[InRow * Lanes + InLane];
					Now = InRow == Rows ? 0 : FMath::Min(Now, 1 + FMath::Min(FMath::Min3(Read(InRow + 1, InLane - 1), Read(InRow + 1, InLane), Read(InRow + 1, InLane + 1)), FMath::Min(Read(InRow, InLane - 1), Read(InRow, InLane + 1))));
				}
			}
		}
	}
	FIntPoint Pick = FIntPoint::ZeroValue;
	int32 Least = Far;
	for (const FIntPoint& Push : {FIntPoint(0, 1), FIntPoint(-1, 1), FIntPoint(1, 1), FIntPoint(-1, 0), FIntPoint(1, 0)})
	{
		if (const int32 Now = Read(Row + Push.Y, Lane + Push.X); Now < Least)
		{
			Least = Now;
			Pick = Push;
		}
	}
	return Pick;
}

void FHoldWall::Fall()
{
	Slip = 0.0;
	FromRow = Row;
	FromLane = Lane;
}

bool FConfluenceSim::Take(EConfluenceEvent& Out)
{
	if (Events.IsEmpty())
	{
		return false;
	}
	Out = Events[0];
	Events.RemoveAt(0);
	return true;
}

FVector FConfluenceSim::GetWay() const
{
	return FRotator(View.Y, Facing() + View.X, 0.0).Vector();
}

void FConfluenceSim::AimAt(const FVector& Spot)
{
	const FRotator Way = (Spot - Eye).Rotation();
	View = FVector2D::ZeroVector;
	Pan(FVector2D(Wrap(Way.Yaw - Facing()), Way.Pitch));
}

void FConfluenceSim::Pan(const FVector2D& Move)
{
	const bool bWall = Stage == EConfluence::Roots;
	const double Side = bWall ? 50.0 : 130.0;
	View = FVector2D(FMath::Clamp(View.X + Move.X, -Side, Side), FMath::Clamp(View.Y + Move.Y, bWall ? -60.0 : -75.0, bWall ? 30.0 : 40.0));
}

bool FConfluenceSim::IsLit(const FVector& Spot, double Wide) const
{
	const FVector Off = Spot - Eye, Way = GetWay();
	const double Far = Off | Way;
	return Far > 0.0 && (Off - Way * Far).Size() < (Wide > 0.0 ? Wide : GetSpread());
}

FVector FConfluenceSim::GetHold(const FHoldWall& Wall, double Side, double Along) const
{
	FVector Spot = GetFeet(Wall, Side, Along);
	Spot.Z = FMath::Min(Spot.Z + Reach, RootTop - 5.0);
	return Spot;
}

FVector FConfluenceSim::GetFeet(const FHoldWall& Wall, double Side, double Along) const
{
	// Akarnya di dinding utara, turun. Tebing gagak di dinding timur, naik. Kanan Damar selalu kanan jalurnya.
	return &Wall == &Roots ? FVector(Side, 0.0, ClimbTop - Along * Wall.Pitch) : FVector(CrowFoot.X + 110.0, CrowFoot.Y + Side, Along * Wall.Pitch);
}

FVector FConfluenceSim::GetClimber() const
{
	const FHoldWall& Wall = Stage == EConfluence::Crow ? Cliff : Roots;
	if (Wall.Slip >= 0.0)
	{
		const FVector From = GetFeet(Wall, (Wall.FromLane - 1) * FHoldWall::LaneWide, Wall.FromRow), To = GetFeet(Wall, (Wall.RestLane - 1) * FHoldWall::LaneWide, Wall.Rest);
		if (&Wall == &Roots)
		{
			// Sarungnya terikat di akar terakhir: jatuh semeter lebih, terayun, lalu tertarik balik.
			const double Drop = FMath::Square(FMath::Clamp(Wall.Slip / 0.35, 0.0, 1.0)) * (1.0 - FMath::SmoothStep(0.5, FHoldWall::SlipLong, Wall.Slip));
			return FMath::Lerp(From, To, FMath::SmoothStep(0.35, FHoldWall::SlipLong, Wall.Slip)) - FVector(0.0, 0.0, 130.0 * Drop);
		}
		return FMath::Lerp(From, To, FMath::Square(FMath::Clamp(Wall.Slip / 0.9, 0.0, 1.0)));
	}
	const FVector2D Now = Wall.Where();
	return GetFeet(Wall, Now.X, Now.Y);
}

void FConfluenceSim::TickWall(FHoldWall& Wall, double DeltaTime, const FConfluenceInput& Input)
{
	if (Wall.Slip >= 0.0)
	{
		Wall.Slip += DeltaTime;
		if (Wall.Slip > FHoldWall::SlipLong)
		{
			Wall.Slip = -1.0;
			Wall.Row = Wall.FromRow = Wall.Rest;
			Wall.Lane = Wall.FromLane = Wall.RestLane;
			Wall.Step = 1.0;
		}
		return;
	}
	if (Wall.Step < 1.0)
	{
		const bool bSees = IsLit(GetHold(Wall, (Wall.Lane - 1) * FHoldWall::LaneWide, Wall.Row));
		Wall.Step += DeltaTime * Wall.Speed * (bSees ? 1.0 : 0.38);
		if (Wall.Step >= 1.0)
		{
			Wall.Step = 1.0;
			if (Wall.At(Wall.Row, Wall.Lane) == TCHAR('x'))
			{
				++Falls;
				Wall.Fall();
				Say(EConfluenceEvent::Slipped);
			}
			else if (Wall.Rests.Contains(Wall.Row) && Wall.Row > Wall.Rest)
			{
				Wall.Rest = Wall.Row;
				Wall.RestLane = Wall.Lane;
				Say(Wall.Row == Wall.Rows ? (&Wall == &Roots ? EConfluenceEvent::RootEnd : EConfluenceEvent::CrowTop) : EConfluenceEvent::RootRest);
			}
		}
		return;
	}
	if (Wall.IsEnd() || Input.Move.Size() < 0.45)
	{
		return;
	}
	const bool bDown = &Wall == &Roots;
	const int32 Side = FMath::Abs(Input.Move.X) > 0.38 ? (Input.Move.X > 0.0 ? 1 : -1) : 0;
	const int32 Along = FMath::Abs(Input.Move.Y) > 0.38 ? ((Input.Move.Y > 0.0) != bDown ? 1 : -1) : 0;
	const FIntPoint Goal = Wall.Aim(Side, Along);
	if (Goal == FIntPoint(Wall.Row, Wall.Lane))
	{
		return;
	}
	// Di akar ia menunggu lampu. Di tebing ia boleh meraba dalam gelap, tapi lambat dan tidak melihat mana yang licin.
	if (bDown && !IsLit(GetHold(Wall, (Goal.Y - 1) * FHoldWall::LaneWide, Goal.X)))
	{
		if (Stare <= 0.0)
		{
			Stare = 2.5;
			Say(EConfluenceEvent::Dark);
		}
		return;
	}
	Wall.FromRow = Wall.Row;
	Wall.FromLane = Wall.Lane;
	Wall.Row = Goal.X;
	Wall.Lane = Goal.Y;
	Wall.Step = 0.0;
}

FVector FConfluenceSim::GetBlade(int32 Index)
{
	return Index == 0 ? FVector(-900.0, 3480.0, Water + 20.0) : Index == 1 ? FVector(CrowFoot.X + 200.0, CrowFoot.Y + 130.0, 1275.0) : GetCart() + FVector(0.0, 0.0, 70.0);
}

FVector FConfluenceSim::GetDecoy(int32 Index)
{
	return Index == 0 ? FVector(650.0, 3150.0, Water) : FVector(-2900.0, 828.0, 190.0);
}

void FConfluenceSim::TickSearch(double DeltaTime)
{
	int32 Now = -1;
	for (int32 Index = 0; bLens && Index < Blades + Decoys; ++Index)
	{
		const bool bBlade = Index < Blades;
		if (!(bBlade ? Found >> Index & 1 : Fooled >> (Index - Blades) & 1) && IsLit(bBlade ? GetBlade(Index) : GetDecoy(Index - Blades)))
		{
			Now = Index;
		}
	}
	Stare = Now >= 0 && Now == Staring ? Stare + DeltaTime : 0.0;
	Staring = Now;
	if (Stare < 0.8)
	{
		return;
	}
	Stare = 0.0;
	if (Now < Blades)
	{
		Found |= 1 << Now;
		Say(EConfluenceEvent::Found);
		return;
	}
	Fooled |= 1 << (Now - Blades);
	Say(Now == Blades ? EConfluenceEvent::FishEye : EConfluenceEvent::Bell);
}

FVector FConfluenceSim::GetWhirl() const
{
	return FVector(-900.0 + 230.0 * FMath::Sin(Time * 0.21), 3480.0, Water);
}

FVector FConfluenceSim::GetLog() const
{
	return FVector(FMath::Lerp(LogStand.X, GetWhirl().X, FMath::SmoothStep(0.15, 0.9, Drift)), 2170.0 + DriftLong * Drift, Water + 14.0);
}

FVector FConfluenceSim::GetFloater() const
{
	return GetWhirl() + FVector(165.0 * FMath::Sin(Swirl), -165.0 * FMath::Cos(Swirl), 16.0);
}

bool FConfluenceSim::CanHook() const
{
	return Drift > 0.84 && FMath::Abs(FMath::UnwindRadians(Swirl)) < 0.62 && IsLit(GetFloater(), Spread * 1.25);
}

void FConfluenceSim::TickLog(double DeltaTime, const FConfluenceInput& Input)
{
	Swirl = FMath::Fmod(Swirl + DeltaTime * 0.95, UE_DOUBLE_TWO_PI);
	Jab += DeltaTime;
	if (!bBusy)
	{
		Drift = Toward(Drift, 0.0, DeltaTime * 0.3);
		return;
	}
	// Air dari kerannya mendorong ke tengah, arusnya menyeret balik ke tepi. Di pusaran batangnya tertahan sebentar, cukup buat Kirana lari dari keran ke lampu.
	const double Drag = Drift > 0.84 && !(Blade & 1) ? 0.016 : 0.11;
	Drift = FMath::Clamp(Drift + (0.30 * Flow - Drag) * DeltaTime, 0.0, 1.0);
	const double Rough = FMath::SmoothStep(0.05, 0.8, Drift);
	LeanSpeed += (2.0 * Lean + 2.1 * Rough * FMath::Sin(Time * 1.9) * FMath::Sin(Time * 0.63 + 0.4) + 5.2 * Input.Move.X - 2.4 * LeanSpeed) * DeltaTime;
	Lean = Rough > 0.0 ? Lean + LeanSpeed * DeltaTime : 0.0;
	if (Input.bPress && Jab > 0.7 && !(Blade & 1))
	{
		Jab = 0.0;
		if (CanHook())
		{
			Blade |= 1;
			Say(EConfluenceEvent::LogBlade);
		}
		else
		{
			LeanSpeed += Lean < 0.0 ? -0.9 : 0.9;
			Say(EConfluenceEvent::HookMissed);
		}
	}
	if (FMath::Abs(Lean) > 1.0)
	{
		++Falls;
		bBusy = false;
		Lean = LeanSpeed = 0.0;
		Say(EConfluenceEvent::LogTipped);
	}
}

FVector FConfluenceSim::GetCrow() const
{
	const FVector Over = GetClimber();
	const FVector Perch(CrowFoot.X + 70.0, CrowFoot.Y + 430.0 * CrowSide, FMath::Clamp(Over.Z + 330.0, 300.0, 1420.0));
	if (CrowAway > 0.0)
	{
		const double Out = FMath::Clamp(FMath::Min(CrowAway, 5.0 - CrowAway) * 1.1, 0.0, 1.0);
		return Perch + FVector(-700.0, 500.0 * CrowSide, 420.0) * Out;
	}
	return FMath::Lerp(Perch, Over + FVector(-60.0, 0.0, 130.0), FMath::Square(FMath::Clamp(1.0 - CrowWait / 0.45, 0.0, 1.0)));
}

void FConfluenceSim::TickCrow(double DeltaTime)
{
	const bool bExposed = bBusy && Cliff.Row > 0 && !Cliff.IsEnd() && Cliff.Slip < 0.0;
	if (CrowAway > 0.0)
	{
		CrowAway -= DeltaTime;
		return;
	}
	if (!bExposed)
	{
		CrowWait = FMath::Max(CrowWait, 3.0);
		return;
	}
	const bool bWarned = IsCalling();
	if (IsLit(GetCrow()) && CrowWait < 4.0 && CrowWait > 0.45)
	{
		// Yang disorot terlalu dini cuma mengedip, dan yang sudah menukik tidak bisa dihentikan lagi.
		CrowAway = 5.0;
		CrowWait = 4.2;
		CrowSide = -CrowSide;
		Say(EConfluenceEvent::CrowFlees);
		return;
	}
	CrowWait -= DeltaTime;
	if (!bWarned && IsCalling())
	{
		Say(EConfluenceEvent::CrowCall);
	}
	if (CrowWait <= 0.0)
	{
		CrowWait = 5.0;
		CrowAway = 2.6;
		++Falls;
		Cliff.Step = 1.0;
		Cliff.Fall();
		Say(EConfluenceEvent::CrowHits);
	}
}

FVector FConfluenceSim::GetBud(int32 Index)
{
	static const FVector Spots[Buds] = {FVector(-2170.0, 1250.0, Water + 34.0), FVector(-2390.0, 1400.0, Water + 34.0), FVector(-2370.0, 1070.0, Water + 34.0), FVector(-2600.0, 1240.0, Water + 34.0)};
	return Spots[Index];
}

FVector FConfluenceSim::GetCart()
{
	return FVector(-2790.0, 1230.0, Water + 40.0);
}

void FConfluenceSim::TickLily(double DeltaTime, const FConfluenceInput& Input)
{
	for (int32 Index = 0; Index < Buds; ++Index)
	{
		FBud& Now = Bud[Index];
		if (IsLit(GetBud(Index) + FVector(0.0, 0.0, 30.0), 120.0))
		{
			Now.Warm = FMath::Min(WarmTime, Now.Warm + DeltaTime);
			if (Now.Warm >= WarmTime)
			{
				if (!Now.bOpen)
				{
					Now.bOpen = true;
					Say(EConfluenceEvent::BudOpens);
				}
				Now.Left = OpenTime;
			}
			continue;
		}
		Now.Warm = FMath::Max(0.0, Now.Warm - DeltaTime);
		if (Now.bOpen)
		{
			const double Before = Now.Left;
			Now.Left -= DeltaTime;
			if (Before > 2.0 && Now.Left <= 2.0)
			{
				Say(EConfluenceEvent::BudShakes);
			}
			if (Now.Left <= 0.0)
			{
				Now.bOpen = false;
				Say(EConfluenceEvent::BudCloses);
			}
		}
	}
	const bool bAt = FVector::Dist2D(Input.Feet, GetBud(3)) < 95.0 && Input.Feet.Z > Water - 5.0;
	if (Blade & 4)
	{
		return;
	}
	Lever = bAt && Input.bHold ? Lever + DeltaTime / LeverTime : FMath::Max(0.0, Lever - DeltaTime * 0.8);
	if (Lever >= 1.0)
	{
		Lever = 1.0;
		Blade |= 4;
		Say(EConfluenceEvent::CartUp);
	}
}

FVector FConfluenceSim::GetRim(double Angle, double Out)
{
	const double Turned = FMath::DegreesToRadians(Angle);
	return WheelHub + FVector(FMath::Sin(Turned), 0.0, FMath::Cos(Turned)) * (WheelRadius + Out);
}

double FConfluenceSim::GetGapAngle(int32 Index) const
{
	return Wrap(Turn + GetGap(Index) * 360.0 / Paddles);
}

int32 FConfluenceSim::GetNear() const
{
	for (int32 Index = 0; Index < Blades; ++Index)
	{
		if (Nail[Index] < 1.0 && FMath::Abs(Wrap(GetGapAngle(Index) - Stand)) < 11.0)
		{
			return Index;
		}
	}
	return -1;
}

int32 FConfluenceSim::GetNailed() const
{
	int32 Count = 0;
	for (const double Now : Nail)
	{
		Count += Now >= 1.0 ? 1 : 0;
	}
	return Count;
}

void FConfluenceSim::TickWheel(double DeltaTime, const FConfluenceInput& Input)
{
	// Rodanya berat: ia menyusul bukaan keran pelan-pelan. Tanpa air ia berhenti.
	Spin = FMath::Lerp(Spin, Flow * (GetNailed() == Blades ? 26.0 : 40.0), FMath::Min(1.0, DeltaTime * 0.9));
	Turn = FMath::Fmod(Turn + Spin * DeltaTime, 360.0);
	if (Thrown >= 0.0)
	{
		Thrown += DeltaTime;
		if (Thrown > 1.4)
		{
			Thrown = -1.0;
			bBusy = bRides = false;
			Climb = 0.0;
		}
		return;
	}
	if (!bBusy)
	{
		return;
	}
	if (!bRides)
	{
		Climb += DeltaTime / 2.2;
		if (Climb >= 1.0)
		{
			bRides = true;
			Stand = 0.0;
			Say(EConfluenceEvent::Mounted);
		}
		return;
	}
	const int32 Near = GetNear();
	// Pakunya kecil: tanpa lampu ia cuma bisa meraba.
	const bool bWants = Near >= 0 && Input.bHold && Spin < Calm, bNails = bWants && IsLit(GetRim(Stand));
	if (bWants && !bNails && Stare <= 0.0)
	{
		Stare = 4.0;
		Say(EConfluenceEvent::Dark);
	}
	if (bNails)
	{
		// Berlutut di celahnya, terbawa roda.
		Stand += Spin * DeltaTime;
		Nail[Near] += DeltaTime / NailTime;
		if (Nail[Near] >= 1.0)
		{
			Nail[Near] = 1.0;
			Say(EConfluenceEvent::Nailed);
			if (GetNailed() == Blades)
			{
				Say(EConfluenceEvent::WheelDone);
			}
		}
	}
	else
	{
		Stand += (Spin - Walk * FMath::Clamp(Input.Move.X, -1.0, 1.0)) * DeltaTime;
	}
	if (FMath::Abs(Stand) > Throw)
	{
		++Falls;
		Thrown = 0.0;
		Say(EConfluenceEvent::Thrown);
	}
}

FVector FConfluenceSim::GetBridge(double At) const
{
	const double Off = (At - 0.5) * ScaleLong, Slope = FMath::DegreesToRadians(Tilt);
	return ScaleNear + FVector(0.0, 0.5 * ScaleLong + Off * FMath::Cos(Slope), Off * FMath::Sin(Slope));
}

void FConfluenceSim::TickScale(double DeltaTime, const FConfluenceInput& Input)
{
	// Embernya bocor sedikit, jadi kerannya tidak bisa dibuka sekali lalu ditinggal.
	Level = FMath::Clamp(Level + (0.17 * Flow - 0.045) * DeltaTime, 0.0, 1.0);
	const double Weight = bBusy ? GetNeed(Across) : 0.05;
	Tilt = FMath::Lerp(Tilt, FMath::Clamp((Level - Weight) * 46.0, -20.0, 20.0), FMath::Min(1.0, DeltaTime * 2.2));
	if (Sink >= 0.0)
	{
		Sink += DeltaTime;
		if (Sink > 1.2)
		{
			Sink = -1.0;
			Across = 0.0;
			bBusy = false;
		}
		return;
	}
	if (!bBusy)
	{
		return;
	}
	// Papannya licin. Yang tidak kelihatan diinjak pelan-pelan.
	Across = FMath::Clamp(Across + (IsLit(GetBridge(Across), Spread * 1.3) ? 0.105 : 0.048) * FMath::Clamp(Input.Move.Y, -1.0, 1.0) * DeltaTime, 0.0, 1.0);
	if (Tilt > 10.0)
	{
		// Terlalu menanjak: sandalnya melorot balik.
		Across = FMath::Max(0.0, Across - 0.022 * (Tilt - 10.0) * DeltaTime * 2.0);
		if (Tilt > 13.0 && Stare <= 0.0)
		{
			Stare = 5.0;
			Say(EConfluenceEvent::ScaleSteep);
		}
	}
	if (Tilt < -13.0 && Across > 0.35)
	{
		++Falls;
		Sink = 0.0;
		Say(EConfluenceEvent::ScaleDip);
		return;
	}
	if (Across >= 1.0 && FMath::Abs(Tilt) < 6.0)
	{
		bBusy = false;
		Say(EConfluenceEvent::Crossed);
	}
}

void FConfluenceSim::Enter(EConfluence Next)
{
	Stage = Next;
	StageTime = 0.0;
	Stare = 0.0;
	Staring = -1;
	bBusy = bValve = bRides = false;
	Want = Flow = 0.0;
	// Yang dimuat dari tengah jalan membawa semua yang didapat sebelumnya.
	bParked = Next >= EConfluence::Log && Next <= EConfluence::Lily;
	if (Next >= EConfluence::Log)
	{
		Found = 7;
		bHook = true;
	}
	Blade = Next >= EConfluence::Wheel ? 7 : Next == EConfluence::Lily ? 3 : Next == EConfluence::Crow ? 1 : 0;
	if (Next >= EConfluence::Scale)
	{
		for (double& Now : Nail)
		{
			Now = 1.0;
		}
	}
}

void FConfluenceSim::Advance(double DeltaTime, const FConfluenceInput& Input)
{
	Time += DeltaTime;
	StageTime += DeltaTime;
	Eye = Input.Eye;
	if (Stage != EConfluence::Lighthouse)
	{
		Stare = FMath::Max(0.0, Stare - DeltaTime);
	}
	// Kerannya berpegas: dilepas berarti menutup sendiri.
	Want = bValve ? Want : 0.0;
	Flow = Toward(Flow, Want, DeltaTime * 1.6);
	switch (Stage)
	{
	case EConfluence::Roots:
		if (bBusy)
		{
			TickWall(Roots, DeltaTime, Input);
		}
		break;
	case EConfluence::Lighthouse:
		TickSearch(DeltaTime);
		break;
	case EConfluence::Log:
		TickLog(DeltaTime, Input);
		break;
	case EConfluence::Crow:
		if (bBusy)
		{
			TickWall(Cliff, DeltaTime, Input);
		}
		TickCrow(DeltaTime);
		break;
	case EConfluence::Lily:
		TickLily(DeltaTime, Input);
		break;
	case EConfluence::Wheel:
		TickWheel(DeltaTime, Input);
		break;
	case EConfluence::Scale:
		TickScale(DeltaTime, Input);
		Turn = FMath::Fmod(Turn + 22.0 * DeltaTime, 360.0);
		break;
	default:
		Turn = FMath::Fmod(Turn + 22.0 * DeltaTime, 360.0);
		break;
	}
}
