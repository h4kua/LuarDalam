#include "RdtMend.h"

TOptional<FVector2D> RdtMend::SteerJump(const FVector& Feet, const FVector& Velocity, double Gravity, TConstArrayView<FLanding> Landings)
{
	constexpr double Reach = 175.0;
	TOptional<FVector2D> Best;
	double Least = Reach;
	for (const FLanding& Landing : Landings)
	{
		const double Under = Velocity.Z * Velocity.Z + 2.0 * Gravity * (Feet.Z - Landing.Spot.Z);
		if (Under <= 0.0)
		{
			continue;
		}
		const double Time = (Velocity.Z + FMath::Sqrt(Under)) / Gravity;
		if (Time < 0.05)
		{
			continue;
		}
		const FVector2D Spot = FVector2D(Landing.Spot) + Landing.Drift * Time;
		const FVector2D Way(Velocity);
		FVector2D Miss = Spot - (FVector2D(Feet) + Way * Time);
		Miss.X = FMath::Sign(Miss.X) * FMath::Max(0.0, FMath::Abs(Miss.X) - Landing.Half);
		const FVector2D Toward = Spot - FVector2D(Feet);
		// Melompat di tempat atau menjauh berarti pemainnya tidak menginginkan pijakan ini.
		if (Miss.Size() < Least && (Toward.Size() < 95.0 || FVector2D::DotProduct(Toward.GetSafeNormal(), Way) > 90.0))
		{
			Least = Miss.Size();
			Best = Miss / Time;
		}
	}
	return Best;
}

double RdtMend::HoldBack(double At, double Speed, double Height, double Rise, double Gravity, double Limit)
{
	const double Under = Rise * Rise + 2.0 * Gravity * Height;
	if (Speed <= 0.0 || Under <= 0.0)
	{
		return Speed;
	}
	const double Time = (Rise + FMath::Sqrt(Under)) / Gravity;
	return Time < 0.02 ? Speed : FMath::Min(Speed, FMath::Max(0.0, Limit - At) / Time);
}

FVector FMendSim::GetScopeWay() const
{
	return FRotator(View.Y, -90.0 + View.X, 0.0).Vector();
}

FVector FMendSim::SettleLight(const FVector& Struck)
{
	// Yang paling dekat dengan bidikan menang, entah lewat kelopaknya atau lewat titik jatuhnya. Nilai 1 berarti di tepi jangkauan.
	FVector Result = Struck;
	double Closest = 1.0;
	for (int32 Index = 0; Index <= RdtMend::Buds; ++Index)
	{
		const FVector Foot = GetBudSpot(Index);
		const double Ground = FVector::Dist2D(Struck, Foot) / LightReach;
		const double Petal = FMath::PointDistToSegment(Foot + FVector(0.0, 0.0, BudMiddle), RdtMend::Eye, Struck) / BudSize;
		if (FMath::Min(Ground, Petal) < Closest)
		{
			Closest = FMath::Min(Ground, Petal);
			Result = Ground < 1.0 && Ground <= Petal ? Struck : Foot;
		}
	}
	return Result;
}

bool FMendSim::IsGuarding() const
{
	return FVector::Dist2D(CrowPos, RdtMend::BladeSpots[0]) < GuardReach;
}

FVector FMendSim::GetBlade(int32 Index) const
{
	FVector Spot = RdtMend::BladeSpots[Index];
	if (Index == 0 && RopeTime >= 0.0)
	{
		const double Fall = FMath::Clamp(RopeTime / FallTime, 0.0, 1.0);
		Spot.Z = FMath::Lerp(Spot.Z, RdtMend::Base + 24.0, Fall * Fall);
	}
	return Spot;
}

double FMendSim::GetChestHeight() const
{
	constexpr double High = 318.0;
	// Talinya melorot sebentar dulu, baru lepas.
	const double Fall = FMath::Clamp((VaneTime - 0.3) / (ChestTime - 0.3), 0.0, 1.0);
	return High * (1.0 - Fall * Fall);
}

double FMendSim::LogAt(double Time)
{
	// Berhenti dulu di tiap ujung, supaya ada waktu melompat.
	constexpr double Wait = 1.9, Drift = 4.4, Round = 2.0 * (Wait + Drift);
	const double T = FMath::Fmod(Time, Round);
	const double There = FMath::SmoothStep(0.0, 1.0, (T - Wait) / Drift), Back = FMath::SmoothStep(0.0, 1.0, (T - 2.0 * Wait - Drift) / Drift);
	return FMath::Lerp(RdtMend::LogFrom, RdtMend::LogTo, There - Back);
}

void FMendSim::HitRope()
{
	if (RopeTime >= 0.0)
	{
		return;
	}
	if (IsGuarding())
	{
		CatchTime = 0.0;
		Events.Add(EMendEvent::CrowCatches);
		return;
	}
	if (++RopeHits < RopeNeeds)
	{
		CrowWary = 1.8;
		Events.Add(EMendEvent::RopeFrays);
		return;
	}
	RopeTime = 0.0;
	Events.Add(EMendEvent::RopeCut);
}

void FMendSim::HitVane()
{
	if (VaneTime < 0.0)
	{
		VaneTime = 0.0;
		Events.Add(EMendEvent::VaneHit);
	}
}

void FMendSim::Advance(double DeltaTime)
{
	LogTime += DeltaTime;
	BoardTime += DeltaTime;
	CatchTime += DeltaTime;
	auto Step = [this, DeltaTime](double& Time, double At, EMendEvent Event)
	{
		if (Time < 0.0)
		{
			return;
		}
		const bool bBefore = Time <= At;
		Time += DeltaTime;
		if (bBefore && Time > At)
		{
			Events.Add(Event);
		}
	};
	Step(RopeTime, FallTime, EMendEvent::BladeLands);
	Step(VaneTime, ChestTime, EMendEvent::ChestLands);

	for (int32 Index = 0; Index <= RdtMend::Buds; ++Index)
	{
		FBud& Bud = Index < RdtMend::Buds ? Buds[Index] : Cradle;
		const bool bLit = Light.IsSet() && FVector2D::Distance(FVector2D(*Light), Index < RdtMend::Buds ? RdtMend::BudSpots[Index] : FVector2D(RdtMend::Cradle)) < LightReach;
		Bud.Warm = FMath::Clamp(Bud.Warm + (bLit ? DeltaTime : -0.7 * DeltaTime), 0.0, WarmTime);
		Bud.Left = bLit && Bud.bOpen ? OpenTime : FMath::Max(0.0, Bud.Left - DeltaTime);
		if (!Bud.bOpen && Bud.Warm >= WarmTime)
		{
			Bud.bOpen = true;
			Bud.Left = OpenTime;
			Events.Add(EMendEvent::BudOpens);
		}
		else if (Bud.bOpen && Bud.Left <= 0.0)
		{
			Bud.bOpen = false;
			Bud.Warm = 0.0;
			Events.Add(EMendEvent::BudCloses);
		}
	}

	// Cahaya yang jatuh di dekat gagak atau di sekitar pohonnya menarik perhatiannya.
	CrowWary = FMath::Max(0.0, CrowWary - DeltaTime);
	const bool bSees = CrowWary <= 0.0 && Light.IsSet() && FMath::Min(FVector::Dist2D(*Light, CrowPos), FVector::Dist2D(*Light, RdtMend::Nest)) < (Crow == ECrow::Chase ? 900.0 : 480.0);
	CrowDark = bSees ? 0.0 : CrowDark + DeltaTime;
	if (bSees && Crow != ECrow::Chase)
	{
		Crow = ECrow::Chase;
		Events.Add(EMendEvent::CrowNotices);
	}
	else if (Crow == ECrow::Chase && (CrowDark > CrowPatience || CrowWary > 0.0))
	{
		Crow = ECrow::Back;
	}
	const FVector Goal = Crow == ECrow::Chase ? (bSees ? *Light + FVector(0.0, 0.0, 6.0) : CrowPos) : RdtMend::Nest;
	const FVector Way = Goal - CrowPos;
	const double Far = Way.Size(), Reach = 520.0 * DeltaTime * FMath::Clamp(Far / 120.0, 0.25, 1.0);
	CrowPos = Far <= Reach ? Goal : CrowPos + Way * (Reach / Far);
	if (Crow == ECrow::Back && Far < 4.0)
	{
		Crow = ECrow::Nest;
	}
}
