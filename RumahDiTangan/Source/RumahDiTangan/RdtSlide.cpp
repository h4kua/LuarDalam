#include "RdtSlide.h"
#include "RdtTilt.h"

namespace
{
	constexpr double FixedStep = 1.0 / 240.0;
	constexpr double MaxCatchUp = 0.25;
	constexpr double SettleSpeed = 100.0;
	constexpr double Bounce = 0.15;
}

void FSlideSim::Reset()
{
	X = StartX;
	V = Drop = DropV = Leftover = 0.0;
	Phase = ESlidePhase::Sliding;
	CrashCount = 0;
}

void FSlideSim::Advance(FVector2D TiltDeg, double Dt)
{
	const FVector Down = RdtTilt::LocalDown(RdtTilt::ClampTilt(TiltDeg));
	Leftover += FMath::Min(Dt, MaxCatchUp);
	while (Leftover >= FixedStep)
	{
		Leftover -= FixedStep;
		Step(Down, FixedStep);
	}
}

void FSlideSim::Step(const FVector& Down, double Dt)
{
	if (Phase == ESlidePhase::Bridged)
	{
		return;
	}

	if (Phase == ESlidePhase::Dropping)
	{
		X = FMath::FInterpConstantTo(X, GapCenterX, Dt, SettleSpeed);
		DropV += RdtTilt::Gravity * Dt;
		Drop += DropV * Dt;
		if (Drop >= DropDepth)
		{
			Drop = DropDepth;
			X = GapCenterX;
			V = DropV = 0.0;
			Phase = ESlidePhase::Bridged;
		}
		return;
	}

	const double Pull = RdtTilt::Gravity * Down.X;
	const double Grip = Friction * RdtTilt::Gravity * -Down.Z;

	if (V == 0.0)
	{
		if (FMath::Abs(Pull) > Grip)
		{
			V = (Pull - FMath::Sign(Pull) * Grip) * Dt;
		}
	}
	else
	{
		V += Pull * Dt;
		const double Brake = Grip * Dt;
		V = FMath::Abs(V) <= Brake ? 0.0 : V - FMath::Sign(V) * Brake;
	}

	X += V * Dt;

	if (FMath::Abs(X) > LimitX)
	{
		X = FMath::Sign(X) * LimitX;
		if (FMath::Abs(V) > CrashSpeed)
		{
			++CrashCount;
			V *= -Bounce;
		}
		else
		{
			V = 0.0;
		}
	}

	if (FMath::Abs(X - GapCenterX) <= CatchWindow && FMath::Abs(V) <= CatchSpeed)
	{
		Phase = ESlidePhase::Dropping;
		V = 0.0;
	}
}
