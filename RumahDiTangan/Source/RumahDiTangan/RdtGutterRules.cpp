#include "RdtGutterRules.h"
#include "RdtGutterTrack.inl"

namespace
{
	constexpr double FixedStep = 1.0 / 120.0;

	/** Potongan jalur tempat S berada, dan bagiannya. */
	int32 Locate(const FGutterLeg& Leg, double S, double& Part)
	{
		const double Spot = FMath::Clamp(S / Leg.Long, 0.0, 1.0) * (Leg.Count - 1);
		const int32 Index = FMath::Min(FMath::FloorToInt32(Spot), Leg.Count - 2);
		Part = Spot - Index;
		return Index;
	}

	FVector Spot(const FGutterPoint& Point) { return FVector(Point.X, Point.Y, Point.Z); }
}

const FGutterLeg& FGutterSim::GetLeg(int32 Index)
{
	return GutterLegs[FMath::Clamp(Index, 0, Legs - 1)];
}

FVector FGutterSim::At(int32 Leg, double S)
{
	const FGutterLeg& Now = GetLeg(Leg);
	double Part;
	const int32 Index = Locate(Now, S, Part);
	return FMath::Lerp(Spot(Now.Points[Index]), Spot(Now.Points[Index + 1]), Part);
}

FVector FGutterSim::Way(int32 Leg, double S)
{
	// Diambil dari dua titik yang agak berjauhan, supaya arahnya tidak melompat di tiap sambungan.
	const double Long = GetLeg(Leg).Long;
	return (At(Leg, FMath::Min(S + 60.0, Long)) - At(Leg, FMath::Max(S - 60.0, 0.0))).GetSafeNormal();
}

double FGutterSim::Bend(int32 Leg, double S)
{
	const FGutterLeg& Now = GetLeg(Leg);
	double Part;
	const int32 Index = Locate(Now, S, Part);
	return FMath::Lerp(double(Now.Points[Index].Bend), double(Now.Points[Index + 1].Bend), Part) * 1.0e-5;
}

double FGutterSim::Miss(const FGutterGate& Which, double Roll)
{
	switch (Which.Kind)
	{
	case EGutterGate::Slit:
		return SlitNeed - Roll * Which.Side;
	case EGutterGate::Joint:
		return FMath::Abs(Roll) - JointMost;
	case EGutterGate::Post:
		return Roll * Which.Side - PostMost;
	default:
		return -1.0;
	}
}

const FGutterGate* FGutterSim::NextGate() const
{
	const FGutterLeg& Now = GetLeg(Leg);
	return Gate < Now.GateCount ? &Now.Gates[Gate] : nullptr;
}

double FGutterSim::GetEta() const
{
	const FGutterGate* Next = NextGate();
	return Next ? (Next->At - S) / FMath::Max(V, 60.0) : 100.0;
}

double FGutterSim::GetWish() const
{
	const FGutterGate* Next = NextGate();
	if (!Next || GetEta() > 1.15)
	{
		return 0.0;
	}
	return Next->Kind == EGutterGate::Slit ? Next->Side * (SlitNeed + 4.0) : Next->Kind == EGutterGate::Post ? -Next->Side * 2.0 : 0.0;
}

void FGutterSim::Enter(EPhase Next)
{
	Phase = Next;
	PhaseTime = 0.0;
}

void FGutterSim::Start(int32 AtRest)
{
	Leg = Rest = FMath::Clamp(AtRest, 0, LastRest);
	S = V = Roll = RollSpeed = Heat = Hook = 0.0;
	Gate = 0;
	bHot = bBraking = false;
	Enter(EPhase::Rest);
}

bool FGutterSim::Take(EGutterEvent& Event)
{
	if (Events.Num() == 0)
	{
		return false;
	}
	Event = Events[0];
	Events.RemoveAt(0);
	return true;
}

void FGutterSim::Advance(double Dt, const FGutterInput& Now)
{
	Left += FMath::Min(Dt, 0.25);
	while (Left >= FixedStep)
	{
		Left -= FixedStep;
		Step(FixedStep, Now);
	}
}

void FGutterSim::Cross(const FGutterGate& Which)
{
	const double Over = Miss(Which, Roll);
	if (Over <= 0.0)
	{
		++Cleans;
		Events.Add(EGutterEvent::Clean);
		return;
	}
	if (Over <= Scrape)
	{
		// Tergesek: melambat dan oleng, tetapi tidak lepas.
		++Grazes;
		V *= 0.62;
		RollSpeed += (Which.Kind == EGutterGate::Slit ? Which.Side : -FMath::Sign(Roll)) * 55.0;
		Events.Add(EGutterEvent::Graze);
		return;
	}
	Fault = Which.Kind;
	FaultSide = Which.Side;
	++Tries;
	++Falls;
	Events.Add(EGutterEvent::Snag);
	Enter(EPhase::Fall);
}

void FGutterSim::Step(double Dt, const FGutterInput& Now)
{
	PhaseTime += Dt;
	const double Weight = WeightAt(Now.Kirana);
	const FGutterLeg& Here = GetLeg(Leg);
	double Target = 0.0;
	switch (Phase)
	{
	case EPhase::Rest:
	{
		// Di dudukan rumahnya hanya mengangguk ke sisi yang berat.
		Target = 5.0 * Weight + 2.0 * Now.Lean;
		V = 0.0;
		Heat = FMath::Max(0.0, Heat - Dt / CoolLong);
		const bool bBoth = Now.bPush && Weight * HookSide(Rest) >= HookNeed;
		Hook = FMath::Clamp(Hook + (bBoth ? Dt / HookLong : -Dt / 0.5), 0.0, 1.0);
		if (Hook >= 1.0)
		{
			Hook = 0.0;
			V = 140.0;
			Events.Add(EGutterEvent::Loose);
			Enter(EPhase::Ride);
		}
		break;
	}
	case EPhase::Ride:
	{
		RideTime += Dt;
		Target = DamarTilt * FMath::Clamp(Now.Lean, -1.0, 1.0) + KiranaTilt * Weight + GetFling();
		bHot = bHot ? Heat > 0.4 : Heat >= 1.0;
		const bool bWas = bBraking;
		bBraking = Now.bBrake && !bHot;
		if (bWas && bHot)
		{
			Events.Add(EGutterEvent::Hot);
		}
		Heat = FMath::Clamp(Heat + (bBraking ? Dt / HeatLong : -Dt / CoolLong), 0.0, 1.0);
		// Sesudah beberapa kali jatuh di ruas yang sama, luncurannya sedikit lebih pelan. Syarat miringnya tidak berubah.
		const double Pace = Here.Speed * (1.0 - 0.06 * FMath::Min(Tries, 3)) * (bBraking ? BrakeSpeed : 1.0);
		V += FMath::Clamp(Pace - V, -520.0 * Dt, 270.0 * Dt);
		if (Leg < LastRest)
		{
			// Menjelang dudukan talangnya mendatar.
			V = FMath::Min(V, 60.0 + FMath::Sqrt(2.0 * 330.0 * FMath::Max(0.0, Here.Long - S)));
		}
		S += V * Dt;
		while (Phase == EPhase::Ride && Gate < Here.GateCount && S >= Here.Gates[Gate].At)
		{
			Cross(Here.Gates[Gate++]);
		}
		if (Phase == EPhase::Ride && S >= Here.Long)
		{
			if (Leg < LastRest)
			{
				Tries = 0;
				Start(Leg + 1);
				Events.Add(EGutterEvent::Arrive);
			}
			else if (Leg == LastRest)
			{
				Leg = Roll > 3.0 ? SteepLeg : GentleLeg;
				S -= Here.Long;
				Gate = 0;
				Events.Add(Leg == SteepLeg ? EGutterEvent::Steep : EGutterEvent::Gentle);
			}
			else
			{
				S = Here.Long;
				Events.Add(EGutterEvent::Landed);
				Enter(EPhase::Landed);
			}
		}
		break;
	}
	case EPhase::Fall:
		V = FMath::Max(0.0, V - 900.0 * Dt);
		if (PhaseTime >= FallLong)
		{
			Start(Rest);
		}
		return;
	case EPhase::Landed:
		V = FMath::Max(0.0, V - 700.0 * Dt);
		break;
	}
	RollSpeed += (Stiff * Stiff * (Target - Roll) - 2.0 * Stiff * RollSpeed) * Dt;
	Roll = FMath::Clamp(Roll + RollSpeed * Dt, -30.0, 30.0);
}
