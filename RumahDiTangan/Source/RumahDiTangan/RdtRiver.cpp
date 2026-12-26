#include "RdtRiver.h"
#include "RdtMath.h"

FVector RdtRiver::GetLeap(const FVector& From, const FVector& To, double Share, double Delay, double Extra)
{
	const double U = FMath::Clamp(Share, 0.0, 1.0);
	const double Rise = To.Z - From.Z;
	// Puncaknya selalu lebih tinggi dari titik yang tertinggi, berapa pun beda tingginya.
	const double Hump = FMath::Abs(Rise) * 0.25 + Extra;
	const double Along = Delay > 0.0 ? FMath::SmoothStep(Delay * 0.6, 1.0, U) : U;
	return FVector(FMath::Lerp(From.X, To.X, Along), FMath::Lerp(From.Y, To.Y, Along), From.Z + Rise * U + 4.0 * Hump * U * (1.0 - U));
}

double RdtRiver::GetLeapTime(const FVector& From, const FVector& To)
{
	return FMath::Clamp(0.70 + FVector::Dist2D(From, To) / 1700.0 + FMath::Abs(To.Z - From.Z) / 1700.0, 0.85, 1.6);
}

void FRiverDrift::Enter(const FVector& At, const FVector& Speed)
{
	*this = FRiverDrift();
	Pos = At;
	// Terpeleset pelan pun tetap menyelam sebentar.
	Vel = FVector(FVector2D(Speed).GetClampedToMaxSize(260.0), FMath::Clamp(Speed.Z, -640.0, -300.0));
}

bool FRiverDrift::Step(double Dt, double Surface, double Flow, const TOptional<double>& LogX)
{
	bool bPops = false;
	for (double Left = FMath::Min(Dt, 0.25); Left > 1e-6; Left -= 1.0 / 60.0)
	{
		const double Step = FMath::Min(Left, 1.0 / 60.0);
		Age += Step;
		// Ombak kecil dan kayuhannya sendiri mengangkat badannya pelan.
		const double Wave = 3.5 * FMath::Sin(Age * 3.1) + 2.5 * FMath::Sin(Age * 6.4 + 1.0) * Swim;
		RdtMath::Spring(Pos.Z, Vel.Z, Surface - Float + Wave, 33.0, 3.4, Step);
		// Arusnya menyeret, dan melambat sebelum batu pulau.
		FVector2D Aim(-Flow * (Flow > 0.0 ? FMath::SmoothStep(925.0, 1060.0, Pos.X) : 0.0), 0.0);
		if (LogX.IsSet() && Flow > 0.0)
		{
			// Berenang menyingkir dari batang hanyut, ke sisi yang sudah lebih dekat.
			const double Near = 1.0 - FMath::SmoothStep(150.0, 230.0, FMath::Abs(Pos.X - *LogX));
			const double Side = Pos.Y + 2000.0 >= 0.0 ? 1.0 : -1.0;
			Aim.Y = Side * Near * 190.0 * FMath::Clamp((105.0 - FMath::Abs(Pos.Y + 2000.0)) / 40.0, 0.0, 1.0);
		}
		const FVector2D Flat = RdtMath::Ease(FVector2D(Vel), Aim, Step, 2.6);
		Vel.X = Flat.X;
		Vel.Y = Flat.Y;
		Pos += FVector(Flat, 0.0) * Step;
		if (Flow > 0.0)
		{
			// Tepinya landai berumput: badannya tidak masuk ke tanah.
			Pos.Y = FMath::Clamp(Pos.Y, -2185.0, -1815.0);
		}
		Swim = FMath::SmoothStep(0.95, 1.75, Age);
		const bool bUnder = IsUnder(Surface);
		bPops |= bWasUnder && !bUnder;
		bWasUnder = bUnder;
	}
	return bPops;
}

double FRiverDrift::GetPitch() const
{
	// Saat menyelam badannya terguling ke depan, tegak lagi waktu muncul, lalu rebah untuk berenang.
	const double Tumble = 34.0 * FMath::Sin(FMath::Clamp(Age / 0.75, 0.0, 1.0) * UE_DOUBLE_PI);
	return Tumble + Swim * (46.0 + 5.0 * FMath::Sin(Age * 6.4));
}

double FRiverDrift::GetRoll() const
{
	return (1.0 - Swim) * 13.0 * FMath::Sin(Age * 5.3) * FMath::Min(1.0, Age * 2.0) + Swim * 11.0 * FMath::Sin(Age * 6.4 * 0.5);
}

void FFishSim::Step(double Dt, double Time, double Surface, const TOptional<FVector>& Prey)
{
	Wag += Dt * (4.0 + Vel.Size2D() * 0.035);
	if (Jump >= 0.0)
	{
		Jump += Dt;
		const double Share = Jump / JumpTime;
		Vel.Z = 760.0 - 1600.0 * Jump;
		Pos += Vel * Dt;
		Pitch = FMath::RadiansToDegrees(FMath::Atan2(Vel.Z, FMath::Max(140.0, Vel.Size2D())));
		if (Share >= 1.0)
		{
			Jump = -1.0;
			Vel *= 0.4;
		}
		return;
	}
	const double Turn = Time * 0.34;
	const double End = FMath::Abs(FMath::Cos(Turn));
	// Berkeliling di antara pulau dan teratai. Di kedua ujungnya ia menyelam, supaya lewat di bawah batang hanyut.
	FVector Aim(1335.0 + 350.0 * FMath::Cos(Turn), -2000.0 + 128.0 * FMath::Sin(Turn), Surface - 15.0 - 30.0 * FMath::SmoothStep(0.72, 0.9, End) + 3.0 * FMath::Sin(Time * 1.3));
	if (Prey.IsSet())
	{
		Aim = FVector(Prey->X + 46.0 * FMath::Cos(Time * 2.2), Prey->Y + 46.0 * FMath::Sin(Time * 2.2), Surface - 52.0);
	}
	const FVector Was = Pos;
	RdtMath::Spring(Pos, Vel, Aim, Prey.IsSet() ? 9.0 : 2.4, Prey.IsSet() ? 5.4 : 3.0, FMath::Min(Dt, 0.1));
	Pos.Z = FMath::Min(Pos.Z, Surface - 9.0);
	const FVector Moved = (Pos - Was) / FMath::Max(Dt, 0.004);
	if (Moved.Size2D() > 12.0)
	{
		Yaw += FMath::Clamp(FMath::FindDeltaAngleDegrees(Yaw, FMath::RadiansToDegrees(FMath::Atan2(Moved.Y, Moved.X))), -260.0 * Dt, 260.0 * Dt);
	}
	Pitch = RdtMath::Ease(Pitch, FMath::Clamp(Moved.Z * 0.25, -25.0, 25.0), Dt, 5.0);
}

void FFishSim::Toss(const FVector& From, double Surface)
{
	Jump = 0.0;
	// Muncul tepat di bawahnya, lalu melengkung ke depan dan masuk lagi ke air.
	Pos = FVector(FMath::Lerp(Pos.X, From.X, 0.85), FMath::Lerp(Pos.Y, From.Y, 0.85), Surface - 55.0);
	const double Way = Pos.X > 1300.0 ? -1.0 : 1.0;
	Vel = FVector(Way * 170.0, 0.0, 760.0);
	Yaw = Way > 0.0 ? 0.0 : 180.0;
}
