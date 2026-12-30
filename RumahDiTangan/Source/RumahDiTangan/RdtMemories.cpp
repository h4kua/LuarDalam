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
	/** Sumur beserta tiangnya, kandang, ayunan, dan sepeda. Tidak boleh saling menumpuk, karena celah di antara dua lingkaran menjebak badan yang didorong keluar. */
	const FRound Blocks[] = {{{805.0, 1712.0}, 148.0}, {{1960.0, 1900.0}, 110.0}, {{1355.0, 2230.0}, 150.0}, {{2250.0, 1330.0}, 110.0}};
	/** Empat bedeng dan orang-orangannya, sebagai satu petak. */
	const FBox2D Beds(FVector2D(370.0, 970.0), FVector2D(1090.0, 1400.0));

	/** Garis lurusnya tidak menembus petak bedeng yang dilebarkan sebesar Radius. */
	bool IsOpen(const FVector2D& From, const FVector2D& To, double Radius)
	{
		const FBox2D Wide = Beds.ExpandBy(Radius - 1.0);
		const FVector2D Way = To - From;
		double Enter = 0.0, Leave = 1.0;
		for (int32 Axis = 0; Axis < 2; ++Axis)
		{
			if (FMath::Abs(Way[Axis]) < 1e-6)
			{
				if (From[Axis] <= Wide.Min[Axis] || From[Axis] >= Wide.Max[Axis])
				{
					return true;
				}
				continue;
			}
			const double A = (Wide.Min[Axis] - From[Axis]) / Way[Axis], B = (Wide.Max[Axis] - From[Axis]) / Way[Axis];
			Enter = FMath::Max(Enter, FMath::Min(A, B));
			Leave = FMath::Min(Leave, FMath::Max(A, B));
		}
		return Enter >= Leave;
	}

	/** Menyerong ke samping benda bundar yang menghalangi. Tanpa ini, tujuan yang persis di baliknya membuat Oyen berjalan di tempat. */
	FVector2D Swerve(const FVector2D& From, const FVector2D& To, double Radius)
	{
		const FVector2D Way = (To - From).GetSafeNormal();
		for (const FRound& Block : Blocks)
		{
			const double Along = FVector2D::DotProduct(Block.Center - From, Way), Near = Block.Radius + Radius;
			const FVector2D Off = From + Way * Along - Block.Center;
			if (Along > 0.0 && Along < FVector2D::Distance(From, To) && Off.Size() < Near - 1.0)
			{
				return Block.Center + (Off.Size() < 0.5 ? Way.GetRotated(90.0) : Off.GetSafeNormal()) * (Near + 6.0);
			}
		}
		return To;
	}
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
	const FBox2D Wide = Beds.ExpandBy(Radius);
	if (Wide.IsInside(Point))
	{
		const double Gaps[] = {Point.X - Wide.Min.X, Wide.Max.X - Point.X, Point.Y - Wide.Min.Y, Wide.Max.Y - Point.Y};
		int32 Side = 0;
		for (int32 Index = 1; Index < 4; ++Index)
		{
			Side = Gaps[Index] < Gaps[Side] ? Index : Side;
		}
		Point[Side / 2] = Side % 2 ? Wide.Max[Side / 2] : Wide.Min[Side / 2];
	}
	return Point;
}

FVector2D RdtGarden::Around(const FVector2D& From, const FVector2D& To, double Radius)
{
	const FVector2D Goal = KeepClear(To, Radius);
	if (IsOpen(From, Goal, Radius))
	{
		return Swerve(From, Goal, Radius);
	}
	const FBox2D Wide = Beds.ExpandBy(Radius + 6.0);
	const FVector2D Corners[] = {Wide.Min, FVector2D(Wide.Max.X, Wide.Min.Y), Wide.Max, FVector2D(Wide.Min.X, Wide.Max.Y)};
	FVector2D Best = Goal;
	double Shortest = TNumericLimits<double>::Max();
	for (int32 Index = 0; Index < 4; ++Index)
	{
		if (!IsOpen(From, Corners[Index], Radius))
		{
			continue;
		}
		const double Start = FVector2D::Distance(From, Corners[Index]);
		double Rest = IsOpen(Corners[Index], Goal, Radius) ? FVector2D::Distance(Corners[Index], Goal) : TNumericLimits<double>::Max();
		for (const int32 Next : {(Index + 1) % 4, (Index + 3) % 4})
		{
			if (IsOpen(Corners[Next], Goal, Radius))
			{
				Rest = FMath::Min(Rest, FVector2D::Distance(Corners[Index], Corners[Next]) + FVector2D::Distance(Corners[Next], Goal));
			}
		}
		// Sudut yang sudah diinjak tidak dipilih lagi, supaya ia tidak berhenti di situ.
		if (Start > 4.0 && Start + Rest < Shortest)
		{
			Shortest = Start + Rest;
			Best = Corners[Index];
		}
	}
	return Swerve(From, Best, Radius);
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
		// Talinya ditahan: berhenti dalam sekejap, tetapi tidak seperti dipaku.
		constexpr double Grip = 18.0;
		const double Kept = FMath::Exp(-Grip * Dt);
		Angle += Speed * (1.0 - Kept) / Grip;
		Speed *= Kept;
		Leftover = 0.0;
		return;
	}
	Leftover += FMath::Min(Dt, MaxCatchUp);
	while (Leftover >= FixedStep)
	{
		Leftover -= FixedStep;
		// Mendorong melawan ayunan hampir tidak terasa, jadi irama yang meleset hanya memperlambat dan tidak menghapus yang sudah didapat.
		const double Rhythm = Push * Speed < 0.0 && FMath::Abs(Speed) > 0.5 ? 0.15 : 1.0;
		Speed += (-Pull * Angle - Drag * Speed + Kick * Rhythm * FMath::Clamp(Push, -1.0, 1.0)) * FixedStep;
		Angle += Speed * FixedStep;
		// Tidak pernah lebih tinggi dari batasnya, berapa pun kuatnya didorong.
		const double Reach = FMath::Sqrt(Angle * Angle + Speed * Speed / Pull);
		if (Reach > MaxAngle)
		{
			Angle *= MaxAngle / Reach;
			Speed *= MaxAngle / Reach;
		}
	}
}

void FSwingSim::Rest(double Dt)
{
	Dt = FMath::Min(Dt, 0.05);
	bHeld = false;
	Leftover = 0.0;
	Speed += (-36.0 * Angle - 12.0 * Speed) * Dt;
	Angle += Speed * Dt;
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

void FRailSim::Advance(double Pedal, bool bBell, double Dt, bool bEmpty)
{
	const double Climb = FVector::Dist(RailPoints[0], RailPoints[1]);
	GateOpen = Approach(GateOpen, bBell ? 1.0 : 0.0, FMath::Min(Dt, MaxCatchUp) * (bBell ? 2.4 : 1.1));
	Power = RdtMath::Ease(Power, Pedal, Dt, 7.0);
	Leftover += FMath::Min(Dt, MaxCatchUp);
	while (Leftover >= FixedStep)
	{
		Leftover -= FixedStep;
		// Tanpa kayuhan, mobilnya pelan-pelan mundur ke stasiun, juga di bagian yang datar.
		const bool bHomes = bEmpty && Power < 0.2 && Along > 45.0;
		const double Slope = bHomes ? 70.0 : Along < Climb ? 15.0 : 9.0;
		Speed += (Power * 54.0 - Slope - Speed * 0.85) * FixedStep;
		// Menjelang stasiun ia melambat lagi, karena Kirana mungkin sudah menunggu di situ.
		Speed = FMath::Clamp(Speed, bHomes ? -72.0 : -26.0, 46.0);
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

void FEscapeSim::ThrowKey(const FVector& From, const FVector& To)
{
	Key = EKey::Air;
	KeyAge = 0.0;
	KeyFrom = From;
	KeySpot = To;
}

void FEscapeSim::ThrowPot(const FVector& From)
{
	PotFrom = From;
	PotAge = 0.0;
	PotWait = PotRest;
	++Pots;
}

FVector FEscapeSim::GetKey() const
{
	const double Way = Key == EKey::Air ? FMath::Clamp(KeyAge / KeyFlies, 0.0, 1.0) : 1.0;
	return FMath::Lerp(KeyFrom, KeySpot, Way) + FVector(0.0, 0.0, 150.0 * FMath::Sin(Way * UE_DOUBLE_PI));
}

bool FEscapeSim::Advance(const FVector& Damar, bool bNear, FOyenSim& Oyen, double Dt)
{
	PotWait -= Dt;
	KeyAge += Dt;
	if (Key == EKey::Air && KeyAge > KeyFlies)
	{
		Key = EKey::Ground;
	}
	if (Key == EKey::Ground && FVector2D::Distance(FVector2D(Damar), FVector2D(KeySpot)) < 78.0)
	{
		Key = EKey::Held;
		KeyAge = 0.0;
	}
	if (PotAge >= 0.0)
	{
		const double Before = PotAge;
		PotAge += Dt;
		if (Before < PotFlies && PotAge >= PotFlies)
		{
			Oyen.Daze = DazeLong;
			Oyen.Events.Add(EOyenEvent::Bonk);
			if (Oyen.Mood == EOyen::Swiping)
			{
				Oyen.Mood = EOyen::Chasing;
			}
		}
		PotAge = PotAge > PotFlies + 0.8 ? -1.0 : PotAge;
	}
	bTurning &= bNear && Key == EKey::Held;
	const double Old = Work;
	Work = bTurning ? FMath::Min(1.0, Work + Dt / WorkLong) : FMath::Max(0.0, Work - Dt * 0.5);
	return Old < 1.0 && Work >= 1.0;
}

void FOyenSim::Turn(EOyen Next)
{
	Mood = Next;
	Time = 0.0;
	Pace = 0.0;
}

void FOyenSim::Plan()
{
	// Makin kesal makin licik: mula-mula tidak memancing, lalu sekali, dan di yang terakhir dua kali.
	Swats = Phase == Cling ? FMath::Min(Hits, 2) : Phase == Hunt ? FMath::Min(1 + Hits, 2) : 0;
}

void FOyenSim::Begin()
{
	Phase = Hits = Losses = 0;
	Pos = FVector2D(RdtGarden::Gate.X, 960.0);
	bRoused = true;
	bYard = false;
	Yaw = 90.0;
	Size = 2.75;
	Roar = Daze = 0.0;
	Rest = 1.6;
	Hurt[0] = Hurt[1] = 0;
	Plan();
	Turn(EOyen::Chasing);
}

void FOyenSim::Prowl()
{
	bYard = bRoused = true;
	Phase = Hits = 0;
	Rest = 1.8;
	Daze = 0.0;
	Hurt[0] = Hurt[1] = 0;
	Turn(EOyen::Chasing);
}

void FOyenSim::Calm()
{
	bYard = false;
	Daze = 0.0;
	Hurt[0] = Hurt[1] = 0;
	Turn(EOyen::Waiting);
}

void FOyenSim::Score()
{
	++Hits;
	if (Hits < HitsPerPhase)
	{
		Plan();
		Rest = 1.5;
		Turn(GetFirst());
		return;
	}
	Hits = 0;
	++Phase;
	Plan();
	Events.Add(Phase == Cling ? EOyenEvent::PhaseCling : Phase == Hunt ? EOyenEvent::PhaseHunt : EOyenEvent::PhaseHome);
	Turn(Phase == Home ? EOyen::Sulking : GetFirst());
	// Marahnya belum habis: ia mundur selangkah, meraung, dan membesar lagi melebihi tadi.
	Roar = Phase == Hunt ? 2.2 : Phase == Cling ? 1.2 : 0.0;
}

bool FOyenSim::Hit(int32 Who, EOyenEvent Event)
{
	Events.Add(Event);
	Heal[Who] = 9.0;
	if (++Hurt[Who] < MaxHurt)
	{
		return false;
	}
	// Rumahnya sempat terlepas. Babaknya mundur satu langkah, bukan dari awal.
	Hurt[0] = Hurt[1] = 0;
	Hits = FMath::Max(0, Hits - 1);
	++Losses;
	Plan();
	Rest = 2.6;
	for (FDrop& Item : Drops)
	{
		Item.Left = -100.0;
	}
	Events.Add(EOyenEvent::Downed);
	Turn(GetFirst());
	return true;
}

double FOyenSim::GetWantedSize() const
{
	if (Mood == EOyen::Waiting || bYard)
	{
		return bRoused ? 1.65 : 1.0;
	}
	return Mood >= EOyen::Sulking ? 1.0 : Phase == Run ? 2.75 - 0.12 * Hits : Phase == Cling ? 2.9 - 0.2 * Hits : Biggest - 0.3 * Hits;
}

void FOyenSim::Gallop(const FVector2D& Goal, double Speed, double Dt)
{
	const FVector2D Way = (bYard ? Goal : RdtGarden::Around(Pos, Goal, GetGirth())) - Pos;
	const double Wanted = FMath::RadiansToDegrees(FMath::Atan2(Way.Y, Way.X));
	const double Miss = FRotator::NormalizeAxis(Wanted - Yaw);
	// Badan sebesar itu tidak bisa berbelok di tempat. Belokan tajam Damar membuatnya tergelincir melebar.
	Yaw += FMath::Clamp(Miss, -165.0 * Dt, 165.0 * Dt);
	const bool bSlides = FMath::Abs(Miss) > 62.0 && Speed > 200.0;
	if (bSlides && !bSkids)
	{
		Events.Add(EOyenEvent::Skid);
	}
	bSkids = bSlides;
	Pace = Speed * (bSlides ? 0.5 : 1.0);
	const double Turned = FMath::DegreesToRadians(Yaw);
	const FVector2D Next = Pos + FVector2D(FMath::Cos(Turned), FMath::Sin(Turned)) * Pace * Dt;
	Pos = Clear(Next);
}

void FOyenSim::AimRake(const FVector& Feet)
{
	// Menyapu lantai tempat Kirana berdiri, dari satu sisi ke sisi lain, tanpa keluar dari bagian ruangan itu.
	const bool bLeft = Feet.X < 50.0;
	const double Low = bLeft ? -560.0 : 226.0, High = bLeft ? -124.0 : 560.0;
	const double Side = ++Rakes % 2 ? 1.0 : -1.0;
	RakeFrom = FMath::Clamp(Feet.X - 105.0 * Side, Low, High);
	RakeTo = FMath::Clamp(Feet.X + 62.0 * Side, Low, High);
	Window = 0;
	for (int32 Index = 1; Index < 4; ++Index)
	{
		Window = FMath::Abs(RdtGiant::WindowX[Index] - RakeTo) < FMath::Abs(RdtGiant::WindowX[Window] - RakeTo) ? Index : Window;
	}
	// Di samping menara ayunan cakarnya tidak bisa lewat, jadi ia menyapu di depannya.
	Paw = FVector(RakeFrom, FMath::Clamp(Feet.Y, bLeft ? -44.0 : -120.0, 90.0), 62.0);
	bRaked = false;
}

void FOyenSim::Chase(const FOyenInput& Input, double Far, double Dt)
{
	const double Gap = Far - GetNose();
	Rest -= Dt;
	if (Daze > 0.0)
	{
		Daze -= Dt;
		Pace = Time = 0.0;
		Rest = FMath::Max(Rest, 0.8);
		return;
	}
	if (!Input.bUp)
	{
		// Ia tidak menyabet orang yang masih terkapar. Mengitarinya dulu sambil menggeram.
		Time = Touch = 0.0;
		Rest = FMath::Max(Rest, 0.9);
		KeepOff(Input.Damar, GetNose() + 120.0, 190.0, Dt);
		return;
	}
	// Selalu sedikit lebih cepat dari Damar, menyusul kalau tertinggal, dan mengerem kalau hampir menginjaknya.
	const double Keen = Gap > 330.0 ? 1.4 : Gap > 70.0 ? 1.06 : Gap > 0.0 ? 0.85 : 0.45;
	Gallop(Input.Damar, Flee * (Rest > 0.6 ? FMath::Min(Keen, 0.82) : Keen), Dt);
	if (Mood != EOyen::Chasing)
	{
		return;
	}
	// Diam saja berarti tersundul.
	Touch = Gap < 6.0 && Rest <= 0.0 ? Touch + Dt : 0.0;
	if (Touch > 0.45)
	{
		Touch = 0.0;
		Rest = 1.6;
		Hit(0, EOyenEvent::HitDamar);
		return;
	}
	if (Rest <= 0.0 && Gap < 290.0 && Time > 0.4)
	{
		LeapFrom = Pos;
		LeapTo = Input.Damar;
		Turn(EOyen::Swiping);
	}
}

void FOyenSim::Tumble(const FOyenInput& Input, double Dt)
{
	for (FDrop& Item : Drops)
	{
		if (Item.Left < -50.0)
		{
			continue;
		}
		const double Before = Item.Left;
		Item.Left -= Dt;
		if (Before > 0.0 && Item.Left <= 0.0)
		{
			Events.Add(EOyenEvent::Crash);
			if (FVector2D::Distance(FVector2D(Input.Kirana), Item.Spot) < 11.0 && Input.Kirana.Z < 14.0)
			{
				Hit(1, EOyenEvent::HitKirana);
				return;
			}
		}
		if (Item.Left < -3.0)
		{
			Item.Left = -100.0;
		}
	}
}

void FOyenSim::KeepOff(const FVector2D& Damar, double Gap, double Speed, double Dt)
{
	const FVector2D To = Damar - Pos;
	const double Far = To.Size();
	const FVector2D Way = Far > 1.0 ? To / Far : FVector2D(0.0, 1.0);
	if (Far > Gap + 25.0)
	{
		// Damar di tengah bedeng: tunggu di tepi yang paling dekat dengannya, bukan di tepi tempat Oyen kebetulan datang.
		const FVector2D Spot = Damar - Way * Gap, Edge = Clear(Damar);
		const bool bTaken = FVector2D::Distance(Clear(Spot), Spot) > 1.0;
		if (!bTaken || FVector2D::Distance(Edge, Pos) > 10.0)
		{
			Walk(bTaken ? Edge : Spot, Speed, Dt);
			return;
		}
	}
	Pace = Far < Gap - 12.0 ? 90.0 : 0.0;
	if (Pace > 0.0)
	{
		Pos = Clear(Pos - Way * FMath::Min(Gap - Far, 260.0 * Dt));
	}
	const double Wanted = FMath::RadiansToDegrees(FMath::Atan2(Way.Y, Way.X));
	Yaw += FMath::Clamp(FRotator::NormalizeAxis(Wanted - Yaw), -300.0 * Dt, 300.0 * Dt);
}

void FOyenSim::Walk(const FVector2D& Goal, double Speed, double Dt)
{
	const FVector2D Way = (bYard ? Goal : RdtGarden::Around(Pos, Goal, GetGirth())) - Pos;
	const double Reach = Way.Size();
	// Yang menghentikannya cuma tujuan akhirnya, bukan sudut bedeng yang sedang ia putari.
	if (Reach < 0.01 || FVector2D::Distance(Clear(Goal), Pos) < 8.0)
	{
		Pace = 0.0;
		return;
	}
	Pace = Speed;
	Pos = Clear(Pos + Way / Reach * FMath::Min(Reach, Speed * Dt));
	const double Wanted = FMath::RadiansToDegrees(FMath::Atan2(Way.Y, Way.X));
	Yaw += FMath::Clamp(FRotator::NormalizeAxis(Wanted - Yaw), -420.0 * Dt, 420.0 * Dt);
}

void FOyenSim::Balance(const FOyenInput& Input, double Far, double Dt)
{
	const bool bClings = Phase == Cling && Roar <= 0.0 && Mood >= EOyen::Aiming && Mood <= EOyen::Stuck && Input.bUp && Far < GetStand() + 45.0;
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
			Shove = Side * (Shoves <= 2 ? 0.75 : 1.2 + 0.2 * Hits + 0.2 * GetFierce()) * (0.8 + 0.3 * FMath::Abs(FMath::Sin(Shoves * 1.7)));
		}
		// Saat cakarnya tersangkut Oyen menarik-narik lebih pelan.
		const double Weight = Mood == EOyen::Stuck ? 0.75 : 1.0;
		LeanSpeed += (1.2 * Lean + Shove * Weight + FMath::Clamp(Input.Steer, -1.0, 1.0) * SteerPush - 2.2 * LeanSpeed) * Step;
		Lean += LeanSpeed * Step;
	}
	if (FMath::Abs(Lean) >= 1.0)
	{
		Lean = FMath::Sign(Lean);
		ClingTime = 0.0;
		Plan();
		Turn(EOyen::Aiming);
		Hit(0, EOyenEvent::Topple);
	}
}

FTransform FOyenSim::GetPawPose(double Clock) const
{
	const FVector Shoulder(RdtGiant::WindowX[Window], RdtGiant::WindowY - 190.0, RdtGiant::WindowZ + 55.0);
	const double Laugh = Mood == EOyen::Ticklish ? FMath::Sin(Clock * 33.0) : 0.0;
	const double Tug = Mood == EOyen::Stuck || (Mood == EOyen::Hooked && Time > RakeTime) ? 1.8 * FMath::Abs(FMath::Sin(Clock * 9.0)) : 0.0;
	FVector Tip = Paw + FVector(2.2 * Laugh, -Tug, Tug * 0.5 + 1.0);
	if (Mood == EOyen::Swiping)
	{
		// Masih mengayun di luar: ujungnya baru sampai di balik jendela.
		Tip = FMath::Lerp(Shoulder, FVector(RdtGiant::WindowX[Window], RdtGiant::WindowY, RdtGiant::WindowZ - 10.0), 0.72);
	}
	else if (Mood == EOyen::Hooked && Time < 0.14)
	{
		Tip = FMath::Lerp(FVector(RdtGiant::WindowX[Window], RdtGiant::WindowY, RdtGiant::WindowZ - 10.0), Tip, FMath::SmoothStep(0.0, 0.14, Time));
	}
	return FTransform(FRotationMatrix::MakeFromXZ(Tip - Shoulder, FVector::UpVector).ToQuat(), Tip);
}

bool FOyenSim::CanPoke(const FVector& Feet) const
{
	const bool bCaught = Mood == EOyen::Stuck || Mood == EOyen::Ticklish || (Mood == EOyen::Hooked && Time > RakeTime);
	return bCaught && FVector2D::Distance(FVector2D(Feet), FVector2D(Paw)) < PokeReach;
}

FVector FOyenSim::GetBall() const
{
	const FVector Floor(Ball, BallY, 9.0);
	if (Kick < 0.0)
	{
		return Floor;
	}
	const FVector Goal(RdtGiant::WindowX[Window], RdtGiant::WindowY - 6.0, RdtGiant::WindowZ - 20.0);
	return FMath::Lerp(Floor, Goal, Kick) + FVector(0.0, 0.0, 70.0 * FMath::Sin(Kick * UE_DOUBLE_PI));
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

	if (!bSeen)
	{
		bSeen = true;
		LastDamar = Input.Damar;
		LastKirana = Input.Kirana;
	}
	if (Dt > 1.0e-5)
	{
		// Pindah tempat seketika, misalnya sesudah adegan, bukan lari.
		const FVector2D Step = (Input.Damar - LastDamar) / Dt;
		Flow = Step.Size() > 1500.0 ? FVector2D::ZeroVector : RdtMath::Ease(Flow, Step, Dt, 12.0);
		KiranaSpeed = FMath::Clamp((Input.Kirana.X - LastKirana.X) / Dt, -60.0, 60.0);
		LastDamar = Input.Damar;
		LastKirana = Input.Kirana;
	}
	PokeWait -= Dt;
	PetWait -= Dt;
	for (int32 Who = 0; Who < 2; ++Who)
	{
		Heal[Who] -= Dt;
		if (Hurt[Who] > 0 && Heal[Who] <= 0.0)
		{
			--Hurt[Who];
			// Bukan 9 penuh: angka itu tanda baru saja kena.
			Heal[Who] = 8.0;
		}
	}
	Tumble(Input, Dt);

	// Bola benang menggelinding mengikuti miring rumah, dan berhenti sendiri kalau rumahnya tegak. Kirana bisa mendorongnya dengan badan.
	if (Kick < 0.0)
	{
		const double Side = Ball - Input.Kirana.X;
		if (Phase == Hunt && FMath::Abs(Side) < 17.0 && FMath::Abs(Input.Kirana.Y - BallY) < 15.0 && Input.Kirana.Z < 12.0)
		{
			const double Push = Side < 0.0 ? -1.0 : 1.0;
			if (KiranaSpeed * Push > 6.0)
			{
				BallSpeed = Push * FMath::Max(BallSpeed * Push, KiranaSpeed * Push * 1.12);
			}
			else if (BallSpeed * Push < 0.0)
			{
				// Bola yang menggelinding ke arahnya tertahan badannya.
				BallSpeed *= FMath::Exp(-9.0 * Dt);
			}
		}
		BallSpeed -= (Phase == Hunt ? FMath::Clamp(Input.Sway, -900.0, 900.0) * 0.085 : 0.0) * Dt;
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
	if (Phase == Cling && Mood == EOyen::Aiming && !Input.bUp)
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
		// Damar sudah di balik pintu kebun.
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

	case EOyen::Chasing:
		if (Roar > 0.0)
		{
			Roar -= Dt;
			Time = Pace = 0.0;
			Face(ToDamar);
			break;
		}
		Chase(Input, Far, Dt);
		break;

	case EOyen::Swiping:
	{
		const double Tell = GetSwipeTell();
		if (!Input.bUp)
		{
			Turn(EOyen::Chasing);
			break;
		}
		if (Time < SwipeLock)
		{
			// Yang diincar tempat Damar nanti kalau ia terus lurus. Sesudah terkunci, ia harus berbelok.
			LeapTo = Input.Damar + Flow * (Tell - Time) * 0.92;
			if (!bYard)
			{
				AimRake(Input.Kirana);
			}
		}
		Chase(Input, Far, Dt);
		Paw.Z = RdtMath::Ease(Paw.Z, 34.0 + 6.0 * FMath::Sin(Time * 22.0), Dt, 6.0);
		if (Time < Tell)
		{
			break;
		}
		Events.Add(EOyenEvent::Slash);
		if (FVector2D::Distance(LeapTo, Input.Damar) < GetHitReach())
		{
			Turn(EOyen::Chasing);
			Rest = 1.5;
			Hit(0, EOyenEvent::HitDamar);
		}
		else if (bYard)
		{
			Turn(EOyen::Chasing);
			Rest = 1.0;
		}
		else
		{
			// Meleset dari Damar, masuk ke jendela. Cakarnya menyapu lantai, lalu kukunya tersangkut di papan.
			Grip = 3.4;
			Turn(EOyen::Hooked);
			Events.Add(EOyenEvent::Hook);
		}
		break;
	}

	case EOyen::Hooked:
	{
		if (!Input.bUp)
		{
			Turn(EOyen::Chasing);
			Rest = 1.2;
			break;
		}
		// Terseret di belakang rumahnya, melompat-lompat dengan kaki belakang.
		KeepOff(Input.Damar, GetStand(), 640.0, Dt);
		Pace = FMath::Max(Pace, Flow.Size());
		if (Time < RakeTime)
		{
			Paw.X = FMath::Lerp(RakeFrom, RakeTo, FMath::SmoothStep(0.0, 1.0, Time / RakeTime));
			Paw.Z = 0.0;
			if (!bRaked && FMath::Abs(Input.Kirana.X - Paw.X) < 13.0 && FMath::Abs(Input.Kirana.Y - Paw.Y) < 12.0 && Input.Kirana.Z < 5.0)
			{
				bRaked = true;
				Hit(1, EOyenEvent::HitKirana);
			}
			break;
		}
		// Selama Damar lari, talinya kencang dan kukunya tetap tersangkut. Kalau ia berhenti, Oyen sempat melepaskannya.
		Grip -= Dt * (Flow.Size() > 210.0 ? 1.0 : 2.8);
		if (Input.bPoke && CanPoke(Input.Kirana))
		{
			Events.Add(EOyenEvent::Pinched);
			Score();
		}
		else if (Grip <= 0.0)
		{
			Events.Add(EOyenEvent::Freed);
			Turn(EOyen::Chasing);
			Rest = 0.9;
		}
		break;
	}

	case EOyen::Aiming:
	{
		if (Roar > 0.0)
		{
			Roar -= Dt;
			Time = Pace = 0.0;
			Face(ToDamar);
			break;
		}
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
		const FVector2D Step = Way.GetSafeNormal() * FMath::Min(Way.Size(), (58.0 + 16.0 * Hits + 12.0 * GetFierce()) * Dt);
		// Berhenti mengejar sesaat sebelum menghantam, supaya pemain sempat menghindar.
		const double Aim = GetAim();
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
		// Jangkauannya cukup sampai tengah bedeng, tempat yang tidak bisa diinjak Oyen.
		if (Time > Aim && Far < GetStand() + 115.0)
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
				if (Hit(1, EOyenEvent::HitKirana))
				{
					break;
				}
			}
			if (Swats > 0)
			{
				--Swats;
				Events.Add(EOyenEvent::Swat);
				Turn(EOyen::Aiming);
				// Langsung mengincar lagi dari tempat yang sama, dengan jeda yang cukup untuk lari.
				Time = GetAim() - 1.15;
				break;
			}
			Turn(EOyen::Stuck);
		}
		break;

	case EOyen::Stuck:
		// Damar yang oleng membuat cakarnya cepat lepas.
		Time += Dt * 1.8 * FMath::Max(0.0, FMath::Abs(Lean) - 0.35);
		if (Input.bPoke && CanPoke(Input.Kirana))
		{
			Events.Add(EOyenEvent::Tickled);
			Turn(EOyen::Ticklish);
			Giggle = 2.6;
			Strokes = 0;
			PokeWait = PetWait = 0.15;
		}
		else if (Time > 3.6)
		{
			Plan();
			Turn(EOyen::Aiming);
		}
		break;

	case EOyen::Ticklish:
	{
		// Satu cakarnya masih di dalam dan terus menggeliat. Selama Kirana menggelitik ia tertawa, dan selama tertawa Damar bisa mengelusnya.
		Paw.Z = 2.0 + 2.0 * FMath::Abs(FMath::Sin(Time * 9.0));
		Giggle -= Dt;
		if (Input.bPoke && PokeWait <= 0.0 && CanPoke(Input.Kirana))
		{
			PokeWait = 0.16;
			Giggle = FMath::Min(3.0, Giggle + 0.55);
			Events.Add(EOyenEvent::Tickled);
		}
		// Kegelian, ia menggeliat menjauh sesudah tiap elusan. Damar harus berani maju lagi.
		const double Apart = GetNose() + (PetWait > 0.0 && Strokes > 0 ? 95.0 : 0.0);
		if (Far < Apart)
		{
			KeepOff(Input.Damar, Apart, 0.0, Dt);
		}
		else
		{
			Pace = 0.0;
			Face(ToDamar);
		}
		if (Input.bPet && PetWait <= 0.0 && CanPet(Input.Damar))
		{
			PetWait = 0.45;
			Events.Add(EOyenEvent::Petted);
			if (++Strokes >= StrokesNeeded)
			{
				Score();
			}
		}
		else if (Giggle <= 0.0)
		{
			Events.Add(EOyenEvent::Freed);
			Plan();
			Turn(EOyen::Aiming);
		}
		break;
	}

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
		Rest -= Dt;
		// Mengitari Damar dari jauh sambil merunduk.
		const FVector2D Side = ToDamar.GetSafeNormal().GetRotated(90.0);
		const double Ring = 540.0;
		Walk(Input.Damar - ToDamar.GetSafeNormal() * Ring + Side * 160.0, Far > 800.0 ? 440.0 : 230.0, Dt);
		if (Rest <= 0.0 && Time > 1.5 - 0.2 * Hits && Far < 780.0 && Far > 300.0)
		{
			bChained = false;
			Turn(EOyen::Crouching);
		}
		break;
	}

	case EOyen::Crouching:
		Face(ToDamar);
		LeapFrom = Pos;
		if (Time < GetLock())
		{
			// Arahnya dikunci di sini. Sesudahnya Damar bisa menyingkir.
			LeapTo = RdtGarden::KeepClear(Input.Damar + ToDamar.GetSafeNormal() * 45.0, GetGirth());
		}
		if (Time > GetLock() + 0.5)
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
			// Yang kena moncongnya, jadi badannya berhenti sebelum Damar.
			Pos = RdtGarden::KeepClear(Input.Damar - (LeapTo - LeapFrom).GetSafeNormal() * GetNose() * 0.8, GetGirth());
			Turn(EOyen::Stalking);
			Hit(0, EOyenEvent::HitDamar);
		}
		else if (Way >= 1.0)
		{
			Pos = RdtGarden::KeepClear(Pos, GetGirth());
			Events.Add(EOyenEvent::Land);
			// Tanahnya berguncang, dan barang di rak dalam rumah berjatuhan: satu tepat di tempat Kirana berdiri, sisanya di sekitarnya.
			const double Angle = Time * 7.0 + Pos.X;
			for (int32 Index = 0; Index < 2 + FMath::Min(Hits, 1); ++Index)
			{
				const FVector2D Off = Index == 0 ? FVector2D::ZeroVector : FVector2D(FMath::Cos(Angle + Index * 2.2), FMath::Sin(Angle + Index * 2.2)) * 27.0;
				const bool bLeft = Input.Kirana.X < 50.0;
				FDrop& Item = Drops[Index];
				Item.Spot = FVector2D(FMath::Clamp(Input.Kirana.X + Off.X, bLeft ? -560.0 : 226.0, bLeft ? -124.0 : 560.0), FMath::Clamp(Input.Kirana.Y + Off.Y, -190.0, 130.0));
				Item.Left = DropFall + 0.28 * Index;
			}
			if (Swats > 0)
			{
				--Swats;
				Events.Add(EOyenEvent::Swat);
				Turn(EOyen::Crouching);
				bChained = true;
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
		else if (Time > 11.0)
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
