#include "RdtMemories.h"
#include "RdtMath.h"
#include "RdtTilt.h"

namespace
{
	constexpr double FixedStep = 1.0 / 120.0;
	constexpr double MaxCatchUp = 0.25;

	double Approach(double From, double To, double Step)
	{
		return From + FMath::Clamp(To - From, -Step, Step);
	}

	double Smooth(double A, double B, double X) { return FMath::SmoothStep(A, B, X); }

	/** Sudut titik tengah rel, dari Tools/denah.py. */
	const FVector RailPoints[] = {FVector(-180.0, 30.0, 0.0), FVector(-520.0, 30.0, 155.0), FVector(-560.0, -10.0, 155.0), FVector(-560.0, -140.0, 155.0)};
	constexpr double RailTurn = 40.0;

	struct FRound
	{
		FVector2D Center;
		double Radius;
	};
	const FRound Blocks[] = {{{770.0, 1690.0}, 105.0}, {{1960.0, 1900.0}, 110.0}, {{1355.0, 2230.0}, 150.0}, {{2250.0, 1330.0}, 110.0}, {{730.0, 1185.0}, 40.0},
		{{480.0, 1080.0}, 110.0}, {{640.0, 1080.0}, 110.0}, {{820.0, 1080.0}, 110.0}, {{980.0, 1080.0}, 110.0}, {{480.0, 1290.0}, 110.0}, {{640.0, 1290.0}, 110.0},
		{{820.0, 1290.0}, 110.0}, {{980.0, 1290.0}, 110.0}};
}

const FVector RdtGiant::Start(-330.0, 108.0, 0.0);
const FVector RdtGiant::Drain(470.0, -60.0, 0.0);
const FVector RdtGiant::Bank(-235.0, 172.0, 0.0);
const FVector RdtGiant::Booth(-128.0, 214.0, 0.0);
const FVector RdtGiant::Cushion(-470.0, -112.0, 9.0);
const FVector RdtGiant::Hearts[] = {FVector(-428.0, -166.0, 52.0), FVector(500.0, 176.0, 80.0), FVector(-575.0, -166.0, 158.0), FVector(-235.0, 192.0, 0.0)};

const FVector RdtGarden::Gate(1355.0, 760.0, 0.0);
const FVector RdtGarden::Swing(1355.0, 2230.0, 0.0);
const FVector RdtGarden::Well(770.0, 1690.0, 0.0);
const FVector RdtGarden::Bike(2250.0, 1330.0, 0.0);
const FVector RdtGarden::RampFoot(1918.0, 1762.0, 0.0);
const FVector RdtGarden::CoopDoor(1918.0, 1846.0, 52.0);
const FVector RdtGarden::Coop(1960.0, 1900.0, 0.0);
const FVector RdtGarden::Camera(1120.0, 1440.0, 0.0);
const FVector RdtGarden::Box(1650.0, 1080.0, 0.0);

bool RdtGarden::IsInside(const FVector& Point)
{
	return Point.X > 155.0 && Point.X < 2555.0 && Point.Y > 800.0 && Point.Y < 2560.0;
}

FVector2D RdtGarden::KeepClear(FVector2D Point, double Radius)
{
	Point.X = FMath::Clamp(Point.X, 200.0 + Radius, 2510.0 - Radius);
	Point.Y = FMath::Clamp(Point.Y, 830.0 + Radius, 2510.0 - Radius);
	for (const FRound& Block : Blocks)
	{
		const FVector2D Away = Point - Block.Center;
		const double Near = Block.Radius + Radius;
		if (Away.SizeSquared() < Near * Near)
		{
			Point = Block.Center + (Away.IsNearlyZero() ? FVector2D(1.0, 0.0) : Away.GetSafeNormal()) * Near;
		}
	}
	return Point;
}

int32 RdtGiant::BarUnder(const FVector& Feet)
{
	const int32 Bar = FMath::FloorToInt32((Feet.X - BarX) / BarWide);
	return Bar >= 0 && Bar < Bars && Feet.Y > BarY0 - 2.0 && Feet.Y < BarY1 + 2.0 && Feet.Z < BarTop + 3.0 && Feet.Z > BarTop - 3.0 ? Bar : -1;
}

void FSwingSim::Advance(double Push, bool bHold, double Dt)
{
	constexpr double Pull = 1.3, Drag = 0.10, Kick = 4.6;
	bHeld = bHold;
	if (bHold)
	{
		Speed = 0.0;
		Leftover = 0.0;
		return;
	}
	Leftover += FMath::Min(Dt, MaxCatchUp);
	while (Leftover >= FixedStep)
	{
		Leftover -= FixedStep;
		Speed += (-Pull * Angle - Drag * Speed + Kick * FMath::Clamp(Push, -1.0, 1.0)) * FixedStep;
		Angle += Speed * FixedStep;
		// Tidak pernah lebih tinggi dari batasnya, berapa pun kuatnya kaki mengayun.
		const double Reach = FMath::Sqrt(Angle * Angle + Speed * Speed / Pull);
		if (Reach > MaxAngle)
		{
			Angle *= MaxAngle / Reach;
			Speed *= MaxAngle / Reach;
		}
	}
}

FVector FSwingSim::PlateAt(double Angle)
{
	constexpr double Rope = 282.0, Ceiling = 320.0;
	const double Turn = FMath::DegreesToRadians(Angle);
	return FVector((RdtGiant::TowerA.X0 + RdtGiant::TowerB.X1) * 0.5 + Rope * FMath::Sin(Turn), -175.0, Ceiling - Rope * FMath::Cos(Turn));
}

void FWellSim::Advance(bool bTurn, double Dt)
{
	Dt = FMath::Min(Dt, MaxCatchUp);
	Spin = Approach(Spin, bTurn ? 1.1 : 0.0, Dt * (bTurn ? 2.2 : 3.4));
	const int32 Before = FMath::FloorToInt32(Turns / TurnsPerBucket);
	Turns += Spin * Dt;
	if (FMath::FloorToInt32(Turns / TurnsPerBucket) > Before)
	{
		++Buckets;
		Incoming += BucketRise;
	}
	const double Pour = FMath::Min(Incoming, 13.0 * Dt);
	Incoming -= Pour;
	const double Leak = bDone ? 14.0 : bPlugged ? (Spin > 0.3 ? 0.4 : 1.2) : 3.0 + Level * 0.9;
	Level = FMath::Clamp(Level + Pour - Leak * Dt, 0.0, Full);
	Sail = Approach(Sail, Level > 60.0 ? 1.0 : Level < 48.0 ? 0.0 : Sail, Dt * 0.30);
}

FVector FWellSim::GetBoat() const
{
	const double Way = Smooth(0.0, 1.0, Sail);
	return FVector(FMath::Lerp(269.0, 374.0, Way), FMath::Lerp(20.0, 190.0, Way), FMath::Max(Level, 2.6));
}

double FRailSim::GetLength()
{
	return FVector::Dist(RailPoints[0], RailPoints[1]) + RailTurn * UE_DOUBLE_HALF_PI + FVector::Dist(RailPoints[2], RailPoints[3]);
}

FTransform FRailSim::At(double Along)
{
	const double First = FVector::Dist(RailPoints[0], RailPoints[1]), Second = RailTurn * UE_DOUBLE_HALF_PI;
	const FVector Way = (RailPoints[1] - RailPoints[0]).GetSafeNormal();
	// Di ujung tanjakan moncongnya turun pelan-pelan. Kalau mendadak, yang duduk di atasnya terlempar semeter.
	const double Nose = Way.Rotation().Pitch * (1.0 - FMath::SmoothStep(First - 16.0, First + 16.0, Along));
	if (Along <= First)
	{
		return FTransform(FRotator(Nose, Way.Rotation().Yaw, 0.0), RailPoints[0] + Way * FMath::Max(Along, 0.0));
	}
	if (Along <= First + Second)
	{
		// Belok seperempat lingkaran ke arah rak.
		const double Turn = (Along - First) / RailTurn;
		const FVector Center(RailPoints[1].X, RailPoints[2].Y, RailPoints[1].Z);
		return FTransform(FRotator(Nose, 180.0 + FMath::RadiansToDegrees(Turn), 0.0), Center + FVector(-FMath::Sin(Turn), FMath::Cos(Turn), 0.0) * RailTurn);
	}
	return FTransform(FRotator(0.0, -90.0, 0.0), RailPoints[2] + FVector(0.0, -FMath::Min(Along - First - Second, 130.0), 0.0));
}

void FRailSim::Advance(double Pedal, bool bBell, double Dt)
{
	const double Climb = FVector::Dist(RailPoints[0], RailPoints[1]);
	GateOpen = Approach(GateOpen, bBell ? 1.0 : 0.0, FMath::Min(Dt, MaxCatchUp) * (bBell ? 2.4 : 1.1));
	Power = RdtMath::Ease(Power, Pedal, Dt, 7.0);
	Leftover += FMath::Min(Dt, MaxCatchUp);
	while (Leftover >= FixedStep)
	{
		Leftover -= FixedStep;
		// Tanpa kayuhan, mobilnya pelan-pelan mundur ke stasiun, juga di bagian yang datar.
		const double Slope = Along < Climb ? 15.0 : 9.0;
		Speed += (Power * 54.0 - Slope - Speed * 0.85) * FixedStep;
		Speed = FMath::Clamp(Speed, -26.0, 46.0);
		const double Before = Along;
		Along += Speed * FixedStep;
		bBlocked = GateOpen < 0.6 && Before <= GateAt && Along > GateAt;
		if (bBlocked)
		{
			Along = GateAt;
			Speed = 0.0;
		}
		if (Along <= 0.0 || Along >= GetLength())
		{
			Along = FMath::Clamp(Along, 0.0, GetLength());
			Speed = 0.0;
		}
	}
	bBlocked = GateOpen < 0.6 && Along >= GateAt - 0.5 && Along <= GateAt;
}

bool FMusicSim::Step(int32 Bar)
{
	if (Bar != Next)
	{
		// Nada sumbang masih menyambung sedikit, supaya pemula tidak langsung kehilangan lagunya.
		Streak = 0;
		Left = FMath::Min(Left + (Left > 0.0 ? 0.35 : 0.0), LongestSong);
		return false;
	}
	++Streak;
	Left = FMath::Min(FMath::Max(Left, 0.0) + 2.35, LongestSong);
	// Bilah berikutnya satu atau dua langkah dari sini, tidak pernah yang sama.
	Seed = Seed * 1103515245u + 12345u;
	const int32 Hop = 1 + int32((Seed >> 16) % 2);
	const bool bUp = ((Seed >> 20) & 1) != 0;
	Next = Bar + (bUp ? Hop : -Hop);
	if (Next < 0 || Next >= RdtGiant::Bars)
	{
		Next = Bar + (bUp ? -Hop : Hop);
	}
	return true;
}

void FMusicSim::Advance(double Dt)
{
	Left = FMath::Max(0.0, Left - Dt);
	if (Left <= 0.0)
	{
		Streak = 0;
	}
}

FHerdSim::FHerdSim()
{
	const FVector2D Homes[] = {{1650.0, 1330.0}, {1590.0, 1850.0}, {1150.0, 1760.0}};
	for (int32 Index = 0; Index < Count; ++Index)
	{
		Hens[Index].Pos = Hens[Index].Goal = Homes[Index];
		Hens[Index].Yaw = 130.0 * Index;
	}
}

int32 FHerdSim::CountInside() const
{
	int32 Total = 0;
	for (const FHen& Hen : Hens)
	{
		Total += Hen.Climb >= 1.0 ? 1 : 0;
	}
	return Total;
}

void FHerdSim::Advance(const FVector2D& Leader, bool bMusic, double Dt)
{
	const FVector2D Foot(RdtGarden::RampFoot);
	for (int32 Index = 0; Index < Count; ++Index)
	{
		FHen& Hen = Hens[Index];
		if (Hen.Climb >= 1.0)
		{
			continue;
		}
		if (Hen.Climb >= 0.0)
		{
			Hen.Climb = FMath::Min(1.0, Hen.Climb + Dt / 1.5);
			Hen.Pace = 90.0;
			Hen.Yaw = 90.0;
			Hen.Pos = FMath::Lerp(Foot, FVector2D(RdtGarden::CoopDoor), Hen.Climb);
			continue;
		}
		const FVector2D ToLeader = Leader - Hen.Pos;
		const double Far = ToLeader.Size();
		double Speed = 0.0;
		if (bMusic && FVector2D::Distance(Hen.Pos, Foot) < 45.0)
		{
			Hen.Climb = 0.0;
			continue;
		}
		if (bMusic && FVector2D::Distance(Hen.Pos, Foot) < 340.0 && Far < 420.0)
		{
			// Sudah dekat rumahnya sendiri: ia tahu jalannya.
			Hen.Goal = Foot;
			Speed = 190.0;
		}
		else if (bMusic && Far < 520.0)
		{
			// Berbaris di belakang Damar, masing-masing di tempatnya.
			const double Side = (Index - 1) * 0.55;
			Hen.Goal = Leader - ToLeader.GetSafeNormal().GetRotated(FMath::RadiansToDegrees(Side)) * (95.0 + 12.0 * Index);
			Speed = Far > 115.0 ? 245.0 : 0.0;
		}
		else if (!bMusic && Far < 200.0)
		{
			// Tanpa lagu, laki-laki yang menjunjung rumah itu menakutkan.
			Hen.Goal = Hen.Pos - ToLeader.GetSafeNormal() * 220.0;
			Speed = 270.0;
			Hen.Wait = 0.7;
		}
		else
		{
			Hen.Wait -= Dt;
			if (Hen.Wait < 0.0)
			{
				Hen.Wait = Random.FRandRange(1.4, 4.0);
				Hen.Goal = Hen.Pos + FVector2D(Random.FRandRange(-160.0, 160.0), Random.FRandRange(-160.0, 160.0));
				Hen.Goal = FVector2D(FMath::Clamp(Hen.Goal.X, 1080.0, 2150.0), FMath::Clamp(Hen.Goal.Y, 1180.0, 2080.0));
			}
			Speed = 60.0;
		}
		const FVector2D Way = Hen.Goal - Hen.Pos;
		const double Reach = Way.Size();
		Hen.Pace = Reach > 6.0 ? Speed : 0.0;
		if (Hen.Pace > 0.0)
		{
			FVector2D Next = Hen.Pos + Way / Reach * FMath::Min(Reach, Speed * Dt);
			// Tangga kandang ada di dekat kandangnya, jadi di sana tidak didorong keluar.
			if (FVector2D::Distance(Next, Foot) > 90.0)
			{
				Next = RdtGarden::KeepClear(Next, 18.0);
			}
			Hen.Pos = Next;
			const double Wanted = FMath::RadiansToDegrees(FMath::Atan2(Way.Y, Way.X));
			Hen.Yaw += FMath::Clamp(FRotator::NormalizeAxis(Wanted - Hen.Yaw), -420.0 * Dt, 420.0 * Dt);
		}
	}
	// Tidak saling menembus.
	for (int32 A = 0; A < Count; ++A)
	{
		for (int32 B = A + 1; B < Count; ++B)
		{
			if (Hens[A].Climb >= 0.0 || Hens[B].Climb >= 0.0)
			{
				continue;
			}
			const FVector2D Apart = Hens[A].Pos - Hens[B].Pos;
			const double Gap = Apart.Size();
			if (Gap < 38.0)
			{
				const FVector2D Move = (Gap > 0.1 ? Apart / Gap : FVector2D(1.0, 0.0)) * (38.0 - Gap) * 0.5;
				Hens[A].Pos += Move;
				Hens[B].Pos -= Move;
			}
		}
	}
}

void FOyenSim::Turn(EOyen Next)
{
	Mood = Next;
	Time = 0.0;
	Pace = 0.0;
}

void FOyenSim::Plan()
{
	// Makin kesal makin licik: mula-mula tidak memancing, lalu sekali, dan di kelitikan terakhir dua kali.
	Swats = Phase == 0 ? (Hits >= 3 ? 2 : Hits >= 1 ? 1 : 0) : Hits >= 2 ? 1 : 0;
}

void FOyenSim::Begin()
{
	Phase = Hits = 0;
	Pos = FVector2D(RdtGarden::Gate.X, 960.0);
	bRoused = true;
	Yaw = 90.0;
	Size = 2.75;
	Roar = 0.0;
	Plan();
	Turn(EOyen::Aiming);
}

void FOyenSim::Score()
{
	++Hits;
	if (Hits < HitsPerPhase)
	{
		Plan();
		Turn(Phase == 0 ? EOyen::Aiming : EOyen::Stalking);
		return;
	}
	Hits = 0;
	++Phase;
	Plan();
	Events.Add(Phase == 1 ? EOyenEvent::PhaseTwo : EOyenEvent::PhaseThree);
	Turn(Phase == 1 ? EOyen::Stalking : EOyen::Sulking);
	// Marahnya belum habis: ia mundur selangkah, meraung, dan membesar lagi melebihi tadi.
	Roar = Phase == 1 ? 2.2 : 0.0;
}

double FOyenSim::GetWantedSize() const
{
	if (Mood == EOyen::Waiting)
	{
		return bRoused ? 1.65 : 1.0;
	}
	return Mood >= EOyen::Sulking ? 1.0 : Phase == 0 ? 2.75 - 0.18 * Hits : Biggest - 0.28 * Hits;
}

void FOyenSim::KeepOff(const FVector2D& Damar, double Gap, double Speed, double Dt)
{
	const FVector2D To = Damar - Pos;
	const double Far = To.Size();
	const FVector2D Way = Far > 1.0 ? To / Far : FVector2D(0.0, 1.0);
	if (Far > Gap + 25.0)
	{
		Walk(Damar - Way * Gap, Speed, Dt);
		return;
	}
	Pace = Far < Gap - 12.0 ? 90.0 : 0.0;
	if (Pace > 0.0)
	{
		Pos = RdtGarden::KeepClear(Pos - Way * FMath::Min(Gap - Far, 260.0 * Dt), GetGirth());
	}
	const double Wanted = FMath::RadiansToDegrees(FMath::Atan2(Way.Y, Way.X));
	Yaw += FMath::Clamp(FRotator::NormalizeAxis(Wanted - Yaw), -300.0 * Dt, 300.0 * Dt);
}

void FOyenSim::Walk(const FVector2D& Goal, double Speed, double Dt)
{
	const FVector2D Way = Goal - Pos;
	const double Reach = Way.Size();
	if (Reach < 8.0)
	{
		Pace = 0.0;
		return;
	}
	Pace = Speed;
	Pos = RdtGarden::KeepClear(Pos + Way / Reach * FMath::Min(Reach, Speed * Dt), GetGirth());
	const double Wanted = FMath::RadiansToDegrees(FMath::Atan2(Way.Y, Way.X));
	Yaw += FMath::Clamp(FRotator::NormalizeAxis(Wanted - Yaw), -420.0 * Dt, 420.0 * Dt);
}

void FOyenSim::Balance(const FOyenInput& Input, double Far, double Dt)
{
	const bool bClings = Phase == 0 && Mood >= EOyen::Aiming && Mood <= EOyen::Stuck && Input.bUp && Far < GetStand() + 45.0;
	if (!bClings)
	{
		ClingTime = 0.0;
		Lean = RdtMath::Ease(Lean, 0.0, Dt, 6.0);
		LeanSpeed = ShoveLeft = Shove = 0.0;
		return;
	}
	ClingTime += Dt;
	if (!IsClinging())
	{
		return;
	}
	// Dicicil halus, supaya sama beratnya di semua fps.
	for (double Left = Dt; Left > 1e-6; Left -= FixedStep)
	{
		const double Step = FMath::Min(Left, FixedStep);
		ShoveLeft -= Step;
		if (ShoveLeft <= 0.0)
		{
			// Lama dan kuatnya tidak pernah persis sama, dan kadang ia mendorong ke sisi yang sama dua kali.
			++Shoves;
			ShoveLeft = 1.1 + 0.5 * FMath::Abs(FMath::Sin(Shoves * 2.3));
			const double Side = Shoves % 5 == 4 ? FMath::Sign(Shove) : Shove > 0.0 ? -1.0 : 1.0;
			// Dua dorongan pertama ringan, supaya yang baru pertama kali diguncang sempat mengerti.
			Shove = Side * (Shoves <= 2 ? 0.75 : 1.3 + 0.2 * Hits) * (0.8 + 0.3 * FMath::Abs(FMath::Sin(Shoves * 1.7)));
		}
		// Saat cakarnya tersangkut Oyen diam menarik, jadi Damar boleh bernapas.
		const double Weight = Mood == EOyen::Stuck ? 0.45 : 1.0;
		LeanSpeed += (1.2 * Lean + Shove * Weight + FMath::Clamp(Input.Steer, -1.0, 1.0) * SteerPush - 2.2 * LeanSpeed) * Step;
		Lean += LeanSpeed * Step;
	}
	if (FMath::Abs(Lean) >= 1.0)
	{
		Events.Add(EOyenEvent::Topple);
		Lean = FMath::Sign(Lean);
		ClingTime = 0.0;
		Plan();
		Turn(EOyen::Aiming);
	}
}

bool FOyenSim::CanPoke(const FVector& Feet) const
{
	return Mood == EOyen::Stuck && FVector2D::Distance(FVector2D(Feet), FVector2D(Paw)) < PokeReach;
}

FVector FOyenSim::GetBall() const
{
	const FVector Rest(Ball, BallY, 9.0);
	if (Kick < 0.0)
	{
		return Rest;
	}
	const FVector Goal(RdtGiant::WindowX[Window], RdtGiant::WindowY - 6.0, RdtGiant::WindowZ - 20.0);
	return FMath::Lerp(Rest, Goal, Kick) + FVector(0.0, 0.0, 70.0 * FMath::Sin(Kick * UE_DOUBLE_PI));
}

bool FOyenSim::IsBallAimed() const
{
	return FMath::Abs(Ball - FMath::Clamp(RdtGiant::WindowX[Window], BallMin, BallMax)) < 55.0;
}

bool FOyenSim::CanKick(const FVector& Feet) const
{
	return Mood == EOyen::Peeking && Kick < 0.0 && FVector2D::Distance(FVector2D(Feet), FVector2D(Ball, BallY)) < 24.0;
}

bool FOyenSim::CanPet(const FVector2D& Damar) const
{
	return Mood == EOyen::Ticklish && FVector2D::Distance(Damar, Pos) < GetPetReach();
}

void FOyenSim::Advance(const FOyenInput& Input, double Dt)
{
	Dt = FMath::Min(Dt, 0.1);
	Time += Dt;
	const FVector2D ToDamar = Input.Damar - Pos;
	const double Far = ToDamar.Size();
	auto Face = [this, Dt](const FVector2D& Way)
	{
		const double Wanted = FMath::RadiansToDegrees(FMath::Atan2(Way.Y, Way.X));
		Yaw += FMath::Clamp(FRotator::NormalizeAxis(Wanted - Yaw), -300.0 * Dt, 300.0 * Dt);
	};

	// Bola benang menggelinding mengikuti miring rumah, dan berhenti sendiri kalau rumahnya tegak.
	if (Kick < 0.0)
	{
		const double Down = FMath::Sin(FMath::DegreesToRadians(Input.Tilt.X)) * 300.0;
		// Dicicil halus, supaya menggelindingnya sama jauh di semua fps.
		for (double Left = Dt; Left > 1e-6; Left -= FixedStep)
		{
			const double Step = FMath::Min(Left, FixedStep);
			BallSpeed += (Down - BallSpeed * 1.5) * Step;
			if (FMath::Abs(Down) < 12.0)
			{
				BallSpeed = Approach(BallSpeed, 0.0, 90.0 * Step);
			}
			Ball += BallSpeed * Step;
		}
		if (Ball < BallMin || Ball > BallMax)
		{
			Ball = FMath::Clamp(Ball, BallMin, BallMax);
			BallSpeed *= -0.25;
		}
	}

	const double Wide = GetWantedSize();
	// Membesar menyentak, menyusut pelan seperti balon yang kempis.
	Size = FMath::Abs(Size - Wide) < 0.004 ? Wide : RdtMath::Ease(Size, Wide, Dt, Wide > Size ? 2.6 : 1.1);

	Balance(Input, Far, Dt);
	if (Phase == 0 && Mood == EOyen::Aiming && !Input.bUp)
	{
		// Damar masih pusing: rumahnya belum tegak lagi, jadi cakarnya juga belum datang.
		Time = FMath::Min(Time, 0.04);
	}
	if (Mood == EOyen::Stalking && !Input.bUp)
	{
		// Ia tidak menerkam orang yang masih terkapar.
		Time = 0.0;
	}

	switch (Mood)
	{
	case EOyen::Waiting:
	{
		// Mengejar sedikit lebih lambat dari lari Damar, lalu cemberut di luar pintu kebun.
		const bool bSafe = RdtGarden::IsInside(FVector(Input.Damar, 0.0));
		const FVector2D Goal = bSafe ? FVector2D(RdtGarden::Gate.X, 610.0) : Input.Damar - ToDamar.GetSafeNormal() * 190.0;
		const FVector2D Way = Goal - Pos;
		if (Way.Size() > 12.0 && (bSafe || Far > 190.0))
		{
			Pace = 315.0;
			Pos += Way.GetSafeNormal() * FMath::Min(Way.Size(), Pace * Dt);
			Face(Way);
		}
		else
		{
			Pace = 0.0;
			Face(ToDamar);
		}
		break;
	}

	case EOyen::Aiming:
	{
		// Di luar ia berdiri di depan Damar. Di dalam, cakarnya mengejar Kirana, sedikit tertinggal.
		KeepOff(Input.Damar, GetStand(), 390.0, Dt);
		const FVector Goal(FMath::Clamp(Input.Kirana.X, -560.0, 560.0), FMath::Clamp(Input.Kirana.Y, -190.0, 90.0), 0.0);
		int32 Best = 0;
		for (int32 Index = 1; Index < 4; ++Index)
		{
			Best = FMath::Abs(RdtGiant::WindowX[Index] - Goal.X) < FMath::Abs(RdtGiant::WindowX[Best] - Goal.X) ? Index : Best;
		}
		if (Time < 0.05)
		{
			Window = Best;
			Paw = FVector(RdtGiant::WindowX[Window], RdtGiant::WindowY + 10.0, RdtGiant::WindowZ - 25.0);
		}
		const FVector2D Way = FVector2D(Goal) - FVector2D(Paw);
		const FVector2D Step = Way.GetSafeNormal() * FMath::Min(Way.Size(), (62.0 + 14.0 * Hits) * Dt);
		// Berhenti mengejar sesaat sebelum menghantam, supaya pemain sempat menghindar.
		const double Aim = 2.4 - 0.25 * Hits;
		if (Time < Aim - 0.45)
		{
			Paw.X += Step.X;
			Paw.Y += Step.Y;
		}
		// Di atas menara ayunan atau lubang lantai ia menyingkir ke sisi yang lebih dekat dengan Kirana, supaya mendarat di lantai yang terjangkau.
		for (const RdtGiant::FSpan& Solid : RdtGiant::Blocked)
		{
			if (Paw.X > Solid.X0 && Paw.X < Solid.X1 && Paw.Y > Solid.Y0 && Paw.Y < Solid.Y1)
			{
				Paw.X = Goal.X < (Solid.X0 + Solid.X1) * 0.5 ? FMath::Max(Solid.X0, Paw.X - 150.0 * Dt) : FMath::Min(Solid.X1, Paw.X + 150.0 * Dt);
			}
		}
		Paw.Z = RdtMath::Ease(Paw.Z, 70.0 + 8.0 * FMath::Sin(Time * 5.0), Dt, 3.0);
		if (Time > Aim && Far < GetStand() + 95.0)
		{
			Turn(EOyen::Slamming);
		}
		break;
	}

	case EOyen::Slamming:
		Paw.Z = FMath::Max(0.0, 70.0 * (1.0 - FMath::Square(Time / 0.2)));
		if (Time > 0.2)
		{
			Paw.Z = 0.0;
			Events.Add(EOyenEvent::Slam);
			if (FVector2D::Distance(FVector2D(Input.Kirana), FVector2D(Paw)) < 13.0 && Input.Kirana.Z < 12.0)
			{
				Events.Add(EOyenEvent::HitKirana);
			}
			if (Swats > 0)
			{
				--Swats;
				Events.Add(EOyenEvent::Swat);
				Turn(EOyen::Aiming);
				// Langsung mengincar lagi dari tempat yang sama, dengan jeda yang cukup untuk lari.
				Time = 2.4 - 0.25 * Hits - 1.15;
				break;
			}
			Turn(EOyen::Stuck);
		}
		break;

	case EOyen::Stuck:
		if (Input.bPoke && CanPoke(Input.Kirana))
		{
			Events.Add(EOyenEvent::Tickled);
			Turn(EOyen::Ticklish);
		}
		else if (Time > 3.6)
		{
			Plan();
			Turn(EOyen::Aiming);
		}
		break;

	case EOyen::Ticklish:
		Paw.Z = RdtMath::Ease(Paw.Z, 150.0, Dt, 2.0);
		Paw.Y = RdtMath::Ease(Paw.Y, RdtGiant::WindowY - 30.0, Dt, 2.0);
		// Turun dari rumahnya dan duduk kegelian. Kepalanya pas di depan Damar.
		if (Far < GetNose())
		{
			KeepOff(Input.Damar, GetNose(), 0.0, Dt);
		}
		else
		{
			Pace = 0.0;
			Face(ToDamar);
		}
		if (Input.bPet && CanPet(Input.Damar))
		{
			Events.Add(EOyenEvent::Petted);
			Score();
		}
		else if (Time > 7.0)
		{
			Turn(EOyen::Aiming);
		}
		break;

	case EOyen::Stalking:
	{
		if (Roar > 0.0)
		{
			Roar -= Dt;
			Time = Pace = 0.0;
			Face(ToDamar);
			break;
		}
		if (Far < 380.0)
		{
			// Habis menerkam ia mundur dulu, bukan lewat menembus Damar.
			KeepOff(Input.Damar, 440.0, 230.0, Dt);
			break;
		}
		// Mengitari Damar dari jauh sambil merunduk.
		const FVector2D Side = ToDamar.GetSafeNormal().GetRotated(90.0);
		const double Ring = 540.0;
		Walk(Input.Damar - ToDamar.GetSafeNormal() * Ring + Side * 160.0, Far > 800.0 ? 440.0 : 230.0, Dt);
		if (Time > 2.6 - 0.3 * Hits && Far < 780.0 && Far > 300.0)
		{
			Turn(EOyen::Crouching);
		}
		break;
	}

	case EOyen::Crouching:
		Face(ToDamar);
		LeapFrom = Pos;
		if (Time < 0.75)
		{
			// Arahnya dikunci di sini. Sesudahnya Damar bisa menyingkir.
			LeapTo = RdtGarden::KeepClear(Input.Damar + ToDamar.GetSafeNormal() * 45.0, GetGirth());
		}
		if (Time > 1.25)
		{
			Events.Add(EOyenEvent::Leap);
			Turn(EOyen::Pouncing);
		}
		break;

	case EOyen::Pouncing:
	{
		const double Way = FMath::Min(1.0, Time / 0.6);
		Pos = FMath::Lerp(LeapFrom, LeapTo, Way);
		Pace = 600.0;
		// Di tengah lompatan badannya masih tinggi di udara, jadi yang berbahaya hanya turunnya.
		if (Way > 0.6 && FVector2D::Distance(Pos, Input.Damar) < GetHitReach())
		{
			Events.Add(EOyenEvent::HitDamar);
			// Yang kena moncongnya, jadi badannya berhenti sebelum Damar.
			Pos = RdtGarden::KeepClear(Input.Damar - (LeapTo - LeapFrom).GetSafeNormal() * GetNose() * 0.8, GetGirth());
			Turn(EOyen::Stalking);
		}
		else if (Way >= 1.0)
		{
			Pos = RdtGarden::KeepClear(Pos, GetGirth());
			Events.Add(EOyenEvent::Land);
			if (Swats > 0)
			{
				--Swats;
				Events.Add(EOyenEvent::Swat);
				Turn(EOyen::Crouching);
				break;
			}
			// Meleset. Kalau tidak bisa menerkam, ia mengintip isinya dulu.
			Window = Window == 0 ? 1 : 0;
			Kick = -1.0;
			Turn(EOyen::Peeking);
		}
		break;
	}

	case EOyen::Peeking:
		// Mukanya merapat ke jendela, tepat di balik rumah yang didekap Damar.
		KeepOff(Input.Damar, GetNose() + 25.0, 420.0, Dt);
		if (Kick >= 0.0)
		{
			Kick += Dt / 0.7;
			if (Kick >= 1.0)
			{
				Kick = -1.0;
				Events.Add(EOyenEvent::Bonk);
				Turn(EOyen::Tangled);
			}
		}
		else if (Input.bPoke && CanKick(Input.Kirana) && IsBallAimed())
		{
			Kick = 0.0;
		}
		else if (Time > 14.0)
		{
			Turn(EOyen::Stalking);
		}
		break;

	case EOyen::Tangled:
		if (Time > 2.2)
		{
			Score();
		}
		break;

	case EOyen::Sulking:
	case EOyen::Following:
	{
		const FVector2D Box(RdtGarden::Box);
		const bool bHears = Input.bMusic && Far < 620.0;
		if (bHears && FVector2D::Distance(Pos, Box) < 330.0)
		{
			if (Mood != EOyen::Following)
			{
				Turn(EOyen::Following);
			}
			const FVector2D Way = Box - Pos;
			Pace = 150.0;
			Pos += Way.GetSafeNormal() * FMath::Min(Way.Size(), 150.0 * Dt);
			Face(Way);
			if (FVector2D::Distance(Pos, Box) < 12.0)
			{
				Events.Add(EOyenEvent::Sleep);
				Turn(EOyen::Asleep);
			}
		}
		else if (bHears)
		{
			if (Mood != EOyen::Following)
			{
				Turn(EOyen::Following);
			}
			if (Far > 120.0)
			{
				Walk(Input.Damar - ToDamar.GetSafeNormal() * 100.0, 230.0, Dt);
			}
			else
			{
				Pace = 0.0;
				Face(ToDamar);
			}
		}
		else
		{
			if (Mood != EOyen::Sulking)
			{
				Turn(EOyen::Sulking);
			}
			Face(ToDamar);
		}
		break;
	}

	default:
		break;
	}
}
