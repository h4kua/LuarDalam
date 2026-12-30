// Isi aturan gorong-gorong. Penjelasannya di RdtPipeRules.h.
#include "RdtPipeRules.h"

namespace
{
	// Satu putaran di tempat kering dulu, lalu balik, lalu memutar jauh karena jalan pendeknya buntu, lalu dua yang airnya makin deras.
	constexpr FPipeGate Gates[] = {{430.0, 1, 0, 0.0}, {800.0, 0, 0, 0.10}, {1180.0, 3, -1, 0.10}, {1580.0, 1, 0, 0.12}, {1960.0, 2, 0, 0.15}};
	/** Arah dunia simpul akar yang harus ditarik, berurutan. */
	constexpr int32 KnotSpots[FPipeSim::Knots] = {1, 0, 3};
	constexpr FPipeSim::FThing Things[] = {{0, -120.0, -50.0, 46.0}, {1, 150.0, 225.0, 74.0}, {2, -60.0, -30.0, 34.0}, {2, 125.0, 155.0, 34.0}, {3, 140.0, 236.0, 92.0}};

	// Tiga babak: satu per satu dulu, lalu berselang-seling, lalu rapat sampai ujungnya.
	constexpr FPipeSnag Snags[] = {{760.0, EPipeSnag::Hump, 0, false}, {1450.0, EPipeSnag::Heap, 1, false}, {2250.0, EPipeSnag::Roots, 0, true},
		{3150.0, EPipeSnag::Hump, 0, false}, {3600.0, EPipeSnag::Heap, -1, false}, {4350.0, EPipeSnag::Roots, 0, false}, {4700.0, EPipeSnag::Heap, 1, true},
		{5450.0, EPipeSnag::Hump, 0, false}, {5800.0, EPipeSnag::Heap, -1, false}, {6500.0, EPipeSnag::Roots, 0, false}, {6780.0, EPipeSnag::Heap, 1, false}, {7480.0, EPipeSnag::Hump, 0, false}};

	/** Arah tegak lurus tiap sisi, ke luar, sesudah lorongnya diputar. */
	FVector2D NormalOf(int32 Side, double Angle)
	{
		const double A = FMath::DegreesToRadians(-90.0 + 90.0 * Side - Angle);
		return FVector2D(FMath::Cos(A), FMath::Sin(A));
	}
}

TConstArrayView<FPipeGate> FPipeSim::GetGates() { return Gates; }
TConstArrayView<FPipeSim::FThing> FPipeSim::GetThings() { return Things; }
TConstArrayView<FPipeSnag> FPipeSim::GetSnags() { return Snags; }
int32 FPipeSim::KnotAt(int32 Index) { return KnotSpots[FMath::Clamp(Index, 0, Knots - 1)]; }

void FPipeSim::StartAt(int32 Rest)
{
	*this = FPipeSim();
	const int32 Count = UE_ARRAY_COUNT(Gates);
	Gate = FMath::Clamp(Rest, 0, Count);
	if (Rest > Count)
	{
		Mud = UE_ARRAY_COUNT(Muds);
		Knot = Knots;
		Stage = EPipeStage::Chase;
		Begin(0);
		return;
	}
	if (Gate > 0)
	{
		X = Gates[Gate - 1].X + 60.0;
		Turn = Gates[Gate - 1].Roof;
		Bar = SideAt(0);
	}
	while (Mud < UE_ARRAY_COUNT(Muds) && Muds[Mud] <= X)
	{
		++Mud;
	}
	if (Gate == Count)
	{
		Stage = EPipeStage::Plug;
		X = End;
	}
}

bool FPipeSim::Take(EPipeEvent& Event)
{
	if (Events.Num() == 0)
	{
		return false;
	}
	Event = Events[0];
	Events.RemoveAt(0);
	return true;
}

double FPipeSim::GetAngle() const
{
	double Angle = 90.0 * Turn;
	if (Rolling != 0)
	{
		// Berat dulu waktu diangkat ke rusuknya, lalu jatuh sendiri, lalu membal sedikit.
		const double T = FMath::Clamp(RollAge / (Stage == EPipeStage::Plug ? PlugLong : RollLong), 0.0, 1.0);
		const double Up = FMath::Clamp(T / 0.88, 0.0, 1.0), Curve = Up * Up * (3.0 - 2.0 * Up);
		Angle += 90.0 * Rolling * (T < 0.88 ? Curve : 1.0 - 0.022 * FMath::Sin((T - 0.88) / 0.12 * UE_DOUBLE_PI));
	}
	else if (BalkAge < 0.9)
	{
		Angle += 17.0 * Balk * FMath::Sin(BalkAge / 0.9 * UE_DOUBLE_PI);
	}
	else if (Stage == EPipeStage::Chase)
	{
		// Makin ke tepi, makin miring mengikuti lengkung pipanya.
		Angle -= 0.5 * Lateral;
	}
	return Angle;
}

double FPipeSim::FloorAt(double AtX, double AtY, bool bThings) const
{
	const double Angle = GetAngle(), Inner = Half - Body;
	double Low = -1.0e6;
	for (int32 Side = 0; Side < 4; ++Side)
	{
		const FVector2D N = NormalOf(Side, Angle);
		// Yang masih hampir tegak dihitung sebagai dinding, di Walk.
		if (N.Y < -0.3)
		{
			Low = FMath::Max(Low, (Inner - N.X * AtY) / N.Y);
		}
	}
	if (bThings && Rolling == 0)
	{
		for (const FThing& Thing : Things)
		{
			if (Thing.Side == SideAt(0) && AtX > Thing.From - 16.0 && AtX < Thing.To + 16.0)
			{
				Low += Thing.High;
				break;
			}
		}
	}
	return Low;
}

bool FPipeSim::CanReach(int32 Side) const
{
	const int32 World = WorldOf(Side);
	if (Rolling != 0 || !bGround || FMath::Abs(Self.X - Panes[Side]) > 85.0)
	{
		return false;
	}
	return World == 0 ? FMath::Abs(Self.Y) < 105.0 : World == 1 ? Self.Y > 70.0 : World == 3 && Self.Y < -70.0;
}

int32 FPipeSim::GetBarSpot() const
{
	if ((Stage != EPipeStage::Crawl && Stage != EPipeStage::Chase) || Bar >= 0)
	{
		return -1;
	}
	if (Stage == EPipeStage::Chase)
	{
		return CanReach(0) ? 0 : -1;
	}
	for (int32 Side = 0; Side < 4; ++Side)
	{
		if (CanReach(Side))
		{
			return Side;
		}
	}
	return -1;
}

bool FPipeSim::CanPull() const
{
	return Stage == EPipeStage::Plug && Knot < Knots && WorldOf(OpenPane) == KnotSpots[Knot] && CanReach(OpenPane);
}

void FPipeSim::Walk(double Dt, const FPipeInput& Now)
{
	const FVector2D Want = Now.Walk.GetClampedToMaxSize(1.0) * RunSpeed * (Bar < 0 ? 0.86 : 1.0) * (1.0 - 0.3 * Water);
	const double Grip = bGround ? 11.0 : 4.0;
	Speed += (FVector2D(Want.Y, Want.X) - Speed) * (1.0 - FMath::Exp(-Grip * Dt));
	const double Angle = GetAngle();
	// Lantainya yang miring menyeret kakinya ke sudut paling rendah.
	const double Slope = (FloorAt(Self.X, Self.Y + 1.0, false) - FloorAt(Self.X, Self.Y - 1.0, false)) / 2.0;
	double DY = Speed.Y * Dt - (bGround ? FMath::Clamp(Slope, -1.4, 1.4) * 190.0 * Dt * (FMath::Abs(Slope) > 0.12 ? 1.0 : 0.0) : 0.0);
	double NewX = FMath::Clamp(Self.X + Speed.X * Dt, -Long + 45.0, Long - 45.0);
	// Barang yang dipaku: tidak bisa ditembus dari samping, harus dilompati.
	const double Foot = Self.Z;
	if (Rolling == 0 && FloorAt(NewX, Self.Y) > Foot + 20.0 && FloorAt(Self.X, Self.Y) <= Foot + 20.0)
	{
		NewX = Self.X;
		Speed.X = 0.0;
	}
	if (Rolling != 0)
	{
		// Waktu berguling, ia disingkirkan dari barang di kedua sisi yang sedang bertukar tempat.
		for (const FThing& Thing : Things)
		{
			const int32 World = WorldOf(Thing.Side);
			if ((World == 0 || World == (Rolling > 0 ? 1 : 3)) && NewX > Thing.From - 30.0 && NewX < Thing.To + 30.0)
			{
				const double Edge = NewX < 0.5 * (Thing.From + Thing.To) ? Thing.From - 30.0 : Thing.To + 30.0;
				NewX += FMath::Clamp(Edge - NewX, -340.0 * Dt, 340.0 * Dt);
			}
		}
	}
	double NewY = Self.Y + DY;
	const double Inner = Half - Body;
	for (int32 Pass = 0; Pass < 6; ++Pass)
	{
		const double Low = FMath::Max(FloorAt(NewX, NewY, false), Self.Z);
		for (int32 Side = 0; Side < 4; ++Side)
		{
			const FVector2D N = NormalOf(Side, Angle);
			for (const double Up : {0.0, 124.0})
			{
				const double Over = N.X * NewY + N.Y * (Low + Up) - Inner;
				if (Over > 0.0 && N.Y > -0.3 && FMath::Abs(N.X) > 0.25)
				{
					NewY -= FMath::Clamp(Over / N.X, -14.0, 14.0);
				}
			}
		}
	}
	// Barang di dinding samping menonjol ke dalam ruangan.
	if (Rolling == 0)
	{
		for (const FThing& Thing : Things)
		{
			const int32 World = WorldOf(Thing.Side);
			if ((World == 1 || World == 3) && NewX > Thing.From - Body && NewX < Thing.To + Body)
			{
				const double Most = Inner - Thing.High, Sign = World == 1 ? 1.0 : -1.0;
				if (NewY * Sign > Most)
				{
					// Datang dari depan atau belakang: tertahan. Sudah terlanjur di dalam: digeser ke tengah.
					NewY = Sign * FMath::Max(Most, FMath::Abs(NewY) - 420.0 * Dt);
				}
			}
		}
	}
	Self.X = NewX;
	Self.Y = FMath::Clamp(NewY, -Inner * 1.42, Inner * 1.42);
	const double Low = FloorAt(Self.X, Self.Y);
	if (bGround && Now.bJump && Rolling == 0 && Wait <= 0.0)
	{
		Climb = JumpSpeed;
		bGround = false;
	}
	if (bGround)
	{
		// Turun dari lemari jatuh sungguhan, sedangkan lantai yang berputar tetap menempel di kakinya.
		if (Self.Z - Low > 26.0 && Rolling == 0)
		{
			bGround = false;
			Climb = 0.0;
		}
		else
		{
			Self.Z = FMath::Max(Low, Self.Z + FMath::Clamp(Low - Self.Z, -700.0 * Dt, 1200.0 * Dt));
		}
	}
	if (!bGround)
	{
		Climb -= Gravity * Dt;
		Self.Z += Climb * Dt;
		if (Self.Z <= Low && Climb <= 0.0)
		{
			bStomp = bStomp || Climb < -300.0;
			Self.Z = Low;
			Climb = 0.0;
			bGround = true;
		}
	}
	// Kepalanya mentok langit-langit.
	for (int32 Side = 0; Side < 4; ++Side)
	{
		const FVector2D N = NormalOf(Side, GetAngle());
		if (N.Y > 0.3 && Self.Z + 124.0 > (Inner - N.X * Self.Y) / N.Y)
		{
			Self.Z = (Inner - N.X * Self.Y) / N.Y - 124.0;
			Climb = FMath::Min(Climb, 0.0);
		}
	}
	Self.Z = FMath::Max(Self.Z, Low);
}

void FPipeSim::Land()
{
	Turn += Rolling;
	Rolling = 0;
	RollAge = 0.0;
	Hold = 0.0;
	++Rolls;
	Events.Add(EPipeEvent::Landed);
	if (Stage == EPipeStage::Chase)
	{
		// Terguling dua kali sampai tegak lagi. Air yang masuk waktu sumbatnya jebol masih di dalam.
		Rolling = SideAt(0) != 0 ? 1 : 0;
		Bar = 0;
		Water = 0.9;
		return;
	}
	Water *= 0.35;
}

void FPipeSim::Advance(double Dt, const FPipeInput& Now)
{
	Time += Dt;
	BalkAge += Dt;
	if (Stage == EPipeStage::Done)
	{
		return;
	}
	bStomp = false;
	Walk(Dt, Now);
	Wait = FMath::Max(0.0, Wait - Dt);
	Push = Rolling == 0 && Wait <= 0.0 ? FMath::Clamp(Now.Push, 0.0, 1.0) : 0.0;
	const bool bPlug = Stage == EPipeStage::Plug, bChase = Stage == EPipeStage::Chase;
	if (Rolling != 0)
	{
		RollAge += Dt;
		if (RollAge >= (bPlug ? PlugLong : RollLong))
		{
			Land();
		}
	}
	else if (Wait <= 0.0 && BalkAge > 0.9 && !bChase)
	{
		const int32 Way = Now.Roll > 0.5 ? 1 : Now.Roll < -0.5 ? -1 : 0;
		Hold = Way != 0 && !bPulls ? Hold + Dt : 0.0;
		if (Hold > HoldLong)
		{
			Hold = 0.0;
			const FPipeGate* Near = !bPlug && Gate < UE_ARRAY_COUNT(Gates) ? &Gates[Gate] : nullptr;
			if (Near && Near->Stub == Way && bStuck)
			{
				Balk = Way;
				BalkAge = 0.0;
				Events.Add(EPipeEvent::Clang);
			}
			else if (!bPlug && Bar != SideAt(Way > 0 ? 1 : 3))
			{
				Balk = Way;
				BalkAge = 0.0;
				Water = FMath::Min(1.0, Water + (Near && Near->Leak > 0.0 ? 0.22 : 0.0));
				++Gushes;
				Events.Add(EPipeEvent::Gush);
			}
			else
			{
				Rolling = Way;
				RollAge = 0.0;
				Events.Add(EPipeEvent::Roll);
			}
		}
	}
	if (bChase)
	{
		Flee(Dt, Now);
		return;
	}
	if (bPlug)
	{
		// Simpulnya cuma mau lepas selama sumbatnya ditahan Damar.
		bPulls = CanPull() && Wait <= 0.0 && Now.Walk.Size() < 0.4 && (bPulls || Now.bUse);
		if (bPulls && Push > 0.5)
		{
			Pull += Dt / PullLong;
			if (Pull >= 1.0)
			{
				Pull = 0.0;
				bPulls = false;
				++Knot;
				Wait = 0.8;
				Events.Add(EPipeEvent::Knot);
				if (Knot >= Knots)
				{
					Stage = EPipeStage::Chase;
					Wait = 0.0;
					Wave = WaveFar;
					Rolling = 1;
					RollAge = 0.0;
					Events.Add(EPipeEvent::Burst);
				}
			}
		}
		else if (Pull > 0.0)
		{
			const bool bWas = Pull > 0.3;
			Pull = FMath::Max(0.0, Pull - 0.35 * Dt);
			if (bWas && Pull <= 0.3)
			{
				Events.Add(EPipeEvent::Slip);
			}
		}
		return;
	}
	if (Now.bUse && Rolling == 0 && Wait <= 0.0)
	{
		if (CanTakeBar())
		{
			Bar = -1;
			Events.Add(EPipeEvent::BarOff);
		}
		else if (const int32 Spot = GetBarSpot(); Spot >= 0)
		{
			Bar = Spot;
			Events.Add(EPipeEvent::BarOn);
		}
	}
	const FPipeGate* Next = Gate < UE_ARRAY_COUNT(Gates) ? &Gates[Gate] : nullptr;
	const bool bOpen = Rolling == 0 && Bar != SideAt(0);
	Water = FMath::Clamp(Water + Dt * (bOpen ? (Next ? Next->Leak : 0.15) : -0.16), 0.0, 1.0);
	if (Water >= 1.0)
	{
		Water = 0.0;
		Bar = SideAt(0);
		Wait = 2.0;
		++Floods;
		Events.Add(EPipeEvent::Flood);
	}
	// Jendela bawahnya terbuka: rumahnya berat kemasukan air, jadi tidak bisa didorong.
	if (Rolling == 0 && !bOpen && BalkAge > 0.9)
	{
		if (!bSunk && Mud < UE_ARRAY_COUNT(Muds) && X >= Muds[Mud])
		{
			bSunk = true;
			Deep = Mud % 2 ? -1 : 1;
			Loosen = 0.0;
			Events.Add(EPipeEvent::Sunk);
		}
		if (bSunk)
		{
			Loosen = FMath::Max(0.0, Loosen - 0.07 * Dt);
			if (bStomp && Push > 0.5 && Self.X > FrontFrom && Self.Y * Deep < -SideFrom)
			{
				Loosen += HeaveBy;
				Deep = -Deep;
				Events.Add(EPipeEvent::Heave);
				if (Loosen >= 1.0)
				{
					bSunk = false;
					++Mud;
					Events.Add(EPipeEvent::Free);
				}
			}
			return;
		}
		const double Goal = X + Push * PushSpeed * Dt;
		const double Edge = Next ? Next->X - Gap : End;
		if (Next && X <= Edge + 0.01 && GetRoof() != Next->Roof)
		{
			if (Goal >= Edge && !bStuck)
			{
				bStuck = true;
				Events.Add(EPipeEvent::Stuck);
			}
			X = FMath::Min(Goal, Edge);
		}
		else
		{
			X = FMath::Min(Goal, End);
			bStuck = bStuck && X < Edge + 2.0;
			if (Next && X > Next->X + Gap)
			{
				++Gate;
				bStuck = false;
				Events.Add(EPipeEvent::Passed);
			}
			else if (!Next && X >= End - 0.5)
			{
				Stage = EPipeStage::Plug;
				Pull = 0.0;
				Bar = SideAt(0);
				Events.Add(EPipeEvent::Plug);
			}
		}
	}
	// Di tengah celah rumahnya tidak bisa diguling.
	if (Next && X > Next->X - Gap + 2.0)
	{
		Hold = 0.0;
	}
}

void FPipeSim::Begin(int32 At)
{
	Snag = Back = At;
	X = End + (At > 0 ? Snags[At - 1].X + 60.0 : 0.0);
	Turn = Rolling = 0;
	Bar = 0;
	Water = At > 0 ? 0.0 : 0.9;
	Wave = WaveMost;
	Lateral = SideSpeed = DoorLeft = Soaked = Climb = 0.0;
	bSnagged = bCaught = false;
	Speed = FVector2D::ZeroVector;
	Self = FVector(180.0, 0.0, -(Half - Body));
	bGround = true;
	Wait = 0.6;
}

void FPipeSim::Retry() { Begin(Back); }

bool FPipeSim::CanClear(const FPipeSnag& Which) const
{
	return Which.Kind == EPipeSnag::Hump ? Water <= LightBy : Which.Kind == EPipeSnag::Roots ? Water >= HeavyBy : Lateral * Which.Side < -SideFree;
}

void FPipeSim::Flee(double Dt, const FPipeInput& Now)
{
	if (Rolling != 0)
	{
		// Gemuruhnya mendekat selama rumahnya masih terguling-guling.
		Wave = FMath::Max(WaveMost, Wave - 150.0 * Dt);
		return;
	}
	if (bCaught || Wait > 0.0)
	{
		return;
	}
	if (Now.bUse)
	{
		if (CanPour())
		{
			DoorLeft = DoorLong;
			Events.Add(EPipeEvent::Door);
		}
		else if (CanTakeBar())
		{
			Bar = -1;
			Events.Add(EPipeEvent::BarOff);
		}
		else if (GetBarSpot() >= 0)
		{
			Bar = 0;
			Events.Add(EPipeEvent::BarOn);
		}
	}
	const bool bOpen = Bar < 0;
	DoorLeft = FMath::Max(0.0, DoorLeft - Dt);
	Water = FMath::Clamp(Water + Dt * ((bOpen ? FillRate : 0.0) - (DoorLeft > 0.0 ? PourRate : 0.0)), 0.0, 1.0);
	Soaked = bOpen && Water >= 1.0 ? Soaked + Dt : 0.0;
	if (Soaked > DrownLong)
	{
		Water = Soaked = 0.0;
		Bar = 0;
		Wait = 2.0;
		++Floods;
		Events.Add(EPipeEvent::Flood);
		return;
	}
	// Yang berat susah dibelokkan. Yang ringan gampang, tetapi arusnya ikut menggoyang.
	const double Goal = Now.Roll * FMath::Lerp(74.0, 44.0, Water) + (1.0 - Water) * 9.0 * FMath::Sin(Time * 1.9) - 0.5 * Lateral;
	SideSpeed += (Goal - SideSpeed) * (1.0 - FMath::Exp(-FMath::Lerp(8.0, 4.0, Water) * Dt));
	double Next = FMath::Clamp(Lateral + SideSpeed * Dt, -SideMost, SideMost);
	const double Before = X;
	double Ahead = X + Push * FMath::Lerp(LightRun, HeavyRun, Water) * Dt;
	if (Snag < UE_ARRAY_COUNT(Snags))
	{
		const FPipeSnag& Here = Snags[Snag];
		const double Near = End + Here.X - SnagHalf;
		if (Ahead > Near && X <= Near + 0.01 && !CanClear(Here))
		{
			if (!bSnagged)
			{
				bSnagged = true;
				++Bumps;
				// Berhenti mendadak: yang di dalam terlempar ke depan.
				Speed.X += 230.0;
				Events.Add(EPipeEvent::Bump);
			}
			Ahead = Near;
		}
		else if (X > Near + 0.01 && Here.Kind == EPipeSnag::Heap)
		{
			// Di sampingnya, sampahnya menjadi dinding.
			Next = Here.Side > 0 ? FMath::Min(Next, -SideFree) : FMath::Max(Next, SideFree);
		}
		if (Ahead > End + Here.X + SnagHalf)
		{
			++Snag;
			bSnagged = false;
			Back = Here.bRest ? Snag : Back;
			Events.Add(EPipeEvent::Clear);
		}
	}
	Lateral = Next;
	X = Ahead;
	Wave = FMath::Min(WaveMost, Wave + (X - Before) - WaveRun * Dt);
	if (Wave <= 0.0)
	{
		Wave = 0.0;
		bCaught = true;
		++Catches;
		Events.Add(EPipeEvent::Caught);
	}
	else if (X >= Exit)
	{
		Stage = EPipeStage::Done;
		Events.Add(EPipeEvent::Done);
	}
}

int32 FPipeSim::GetWantedRoll() const
{
	if (Stage == EPipeStage::Plug)
	{
		// Jendela yang terbuka dibawa ke simpulnya. Sekali berguling ke kanan, sisi kanan turun ke bawah.
		const int32 Steps = (WorldOf(OpenPane) - KnotSpots[FMath::Min(Knot, Knots - 1)] + 4) % 4;
		return Steps == 0 ? 0 : Steps == 3 ? -1 : 1;
	}
	if (Gate >= UE_ARRAY_COUNT(Gates))
	{
		return 0;
	}
	const FPipeGate& Next = Gates[Gate];
	const int32 Steps = ((Next.Roof - Turn) % 4 + 4) % 4;
	const int32 Way = Steps == 0 ? 0 : Steps == 3 ? -1 : 1;
	return Way != 0 && Way == Next.Stub ? -Way : Way;
}

FPipeInput FPipeSim::GetWish() const
{
	FPipeInput Wish;
	if (Stage == EPipeStage::Chase)
	{
		Wish.Push = 1.0;
		if (Rolling != 0)
		{
			return Wish;
		}
		bool bHeavy = false, bLevel = false;
		double Root = 1.0e6;
		for (int32 Index = Snag; Index < UE_ARRAY_COUNT(Snags); ++Index)
		{
			const double Off = End + Snags[Index].X - X;
			if (Snags[Index].Kind == EPipeSnag::Heap)
			{
				if (Off < 240.0 && Wish.Roll == 0.0)
				{
					Wish.Roll = Lateral * Snags[Index].Side < -SideFree - 6.0 ? 0.0 : -Snags[Index].Side;
				}
			}
			else if (!bLevel)
			{
				bLevel = true;
				bHeavy = Snags[Index].Kind == EPipeSnag::Roots && Off < 460.0;
				Root = Off;
			}
		}
		const bool bEmpty = Water <= 0.08;
		const double Spot = bHeavy || Bar < 0 || bEmpty ? Panes[0] : DoorFrom + 35.0;
		const double Off = Spot - Self.X;
		if (FMath::Abs(Off) > 26.0)
		{
			Wish.Walk = FVector2D(FMath::Clamp(-Self.Y / 40.0, -1.0, 1.0), FMath::Sign(Off));
			const double Edge = Off > 0.0 ? Things[0].From - Self.X : Self.X - Things[0].To;
			Wish.bJump = Edge > 0.0 && Edge < 75.0;
			return Wish;
		}
		Wish.bUse = Spot > 0.0 ? CanPour() : bHeavy ? Bar >= 0 && Water < 0.75 && Root < 330.0 : Bar < 0;
		// Sudah cukup berat: pasang lagi palangnya supaya ia tidak tenggelam.
		Wish.bUse |= bHeavy && Bar < 0 && Water > 0.85;
		return Wish;
	}
	const int32 Way = Stage == EPipeStage::Plug || bStuck ? GetWantedRoll() : 0;
	int32 Goal = Stage == EPipeStage::Plug ? OpenPane : Way != 0 ? SideAt(Way > 0 ? 1 : 3) : SideAt(0);
	const bool bFetch = Stage == EPipeStage::Crawl && Bar >= 0 && Bar != Goal;
	Goal = bFetch ? Bar : Goal;
	const bool bReady = Stage == EPipeStage::Plug ? true : Bar == (Way != 0 ? SideAt(Way > 0 ? 1 : 3) : SideAt(0));
	Wish.Push = Way == 0 ? 1.0 : 0.0;
	Wish.Roll = Way != 0 && bReady && Rolling == 0 ? Way : 0.0;
	if (Rolling != 0 || (bReady && Stage == EPipeStage::Crawl))
	{
		if (bSunk && Rolling == 0)
		{
			const FVector2D To(-75.0 * Deep - Self.Y, 85.0 - Self.X);
			Wish.Walk = To.Size() > 24.0 ? FVector2D(FMath::Clamp(To.X / 40.0, -1.0, 1.0), FMath::Clamp(To.Y / 40.0, -1.0, 1.0)) : FVector2D::ZeroVector;
			Wish.bJump = bGround && Self.X > FrontFrom + 20.0 && Self.Y * Deep < -SideFrom - 12.0;
			for (const FThing& Thing : Things)
			{
				const double Ahead = Thing.From - Self.X;
				Wish.bJump |= Thing.Side == SideAt(0) && To.Y > 45.0 && Ahead > 0.0 && Ahead < 75.0;
			}
		}
		return Wish;
	}
	const int32 World = WorldOf(Goal);
	if (World == 2)
	{
		return Wish;
	}
	const FVector2D Spot(World == 0 ? 0.0 : World == 1 ? 130.0 : -130.0, Panes[Goal]);
	const FVector2D Off(Spot.X - Self.Y, Spot.Y - Self.X);
	if (CanReach(Goal) && FMath::Abs(Off.Y) < 60.0)
	{
		Wish.bUse = Stage == EPipeStage::Crawl || (!bPulls && CanPull());
		return Wish;
	}
	// Maju dulu di tengah lorong, baru merapat ke dindingnya.
	Wish.Walk = FMath::Abs(Off.Y) > 45.0 ? FVector2D(FMath::Clamp(-Self.Y / 40.0, -1.0, 1.0), FMath::Sign(Off.Y)) : FVector2D(FMath::Clamp(Off.X / 30.0, -1.0, 1.0), 0.0);
	for (const FThing& Thing : Things)
	{
		const double Ahead = Off.Y > 0.0 ? Thing.From - Self.X : Self.X - Thing.To;
		if (Thing.Side == SideAt(0) && FMath::Abs(Off.Y) > 45.0 && Ahead > 0.0 && Ahead < 75.0)
		{
			Wish.bJump = true;
		}
	}
	return Wish;
}
