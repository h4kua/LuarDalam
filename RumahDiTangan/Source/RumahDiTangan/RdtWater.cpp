#include "RdtWater.h"
#include "RdtTilt.h"

namespace
{
	constexpr double FixedStep = 1.0 / 120.0;
	constexpr double MaxCatchUp = 0.25;

	constexpr double FillPit = 75.0;
	constexpr double FillRoom = 9.0;
	constexpr double DrainPit = 90.0;
	constexpr double DrainRoom = 24.0;

	/** Kelas ringan: mulai meluncur di 8 derajat. */
	constexpr double LightFriction = 0.14;
	constexpr double GapMin = -100.0;
	constexpr double GapMax = 200.0;
	constexpr double BridgeHalfWidth = 62.0;
	constexpr double ReturnDelay = 1.4;

	double Slide(double Velocity, double Push, double Normal, double Dt)
	{
		const double Friction = LightFriction * RdtTilt::Gravity * Normal;
		if (Velocity == 0.0 && FMath::Abs(Push) <= Friction)
		{
			return 0.0;
		}
		const double Direction = Velocity != 0.0 ? FMath::Sign(Velocity) : FMath::Sign(Push);
		const double Next = Velocity + (Push - Direction * Friction) * Dt;
		// Gesekan boleh menghentikan benda, tetapi tidak membaliknya.
		return Velocity != 0.0 && Next * Velocity < 0.0 ? 0.0 : Next;
	}
}

const FVector FHandleSim::Start(500.0, -226.0, 255.0);

void FWaterSim::Advance(FVector2D TiltDeg, bool bHitsWheel, double Dt)
{
	Leftover += FMath::Min(Dt, MaxCatchUp);
	while (Leftover >= FixedStep)
	{
		Leftover -= FixedStep;
		if (bTapOpen)
		{
			Level += (Level < 0.0 ? FillPit : FillRoom) * FixedStep;
		}
		else
		{
			// Keran ditutup: airnya surut lewat celah di dasar lubang lantai.
			Level = FMath::Max(PitBottom, Level - (Level < 0.0 ? DrainPit : DrainRoom) * FixedStep);
		}

		const double Over = TiltDeg.X - PourStartDeg;
		const double Depth = FMath::Clamp(Level / 10.0, 0.0, 1.0);
		PourRate = Over > 0.0 ? (6.0 + 24.0 * FMath::Min(Over / 23.0, 1.0)) * Depth : 0.0;
		Level = FMath::Min(Level - PourRate * FixedStep, FullLevel);
		if (bHitsWheel)
		{
			Wheel = FMath::Min(1.0, Wheel + PourRate * FixedStep / WheelNeeds);
		}
	}
}

void FHandleSim::Advance(FVector2D TiltDeg, const FVector& Feet, double Dt)
{
	const FVector Down = RdtTilt::LocalDown(RdtTilt::ClampTilt(TiltDeg));
	Leftover += FMath::Min(Dt, MaxCatchUp);
	while (Leftover >= FixedStep)
	{
		Leftover -= FixedStep;
		Step(Down, FixedStep);
	}

	const bool bReachable = Phase == EHandlePhase::Floor || Phase == EHandlePhase::Falling;
	if (bReachable && FVector::Dist2D(Feet, Pos) < GrabDistance && Pos.Z - Feet.Z < 170.0)
	{
		Phase = EHandlePhase::Held;
	}
}

void FHandleSim::Step(const FVector& Down, double Dt)
{
	const double Gravity = RdtTilt::Gravity;
	switch (Phase)
	{
	case EHandlePhase::Shelf:
		Vel.X = Slide(Vel.X, Down.X * Gravity, -Down.Z, Dt);
		Pos.X += Vel.X * Dt;
		if (Pos.X > Start.X)
		{
			// Tertahan tumpukan buku.
			Pos.X = Start.X;
			Vel.X = 0.0;
		}
		if (Pos.X < ShelfEndX)
		{
			Phase = EHandlePhase::Falling;
			Vel = FVector(Vel.X * 0.15, 45.0, 0.0);
		}
		break;

	case EHandlePhase::Falling:
		Vel.Z -= Gravity * Dt;
		Pos += Vel * Dt;
		if (Pos.Z <= 0.0)
		{
			Pos.Z = 0.0;
			Vel = FVector::ZeroVector;
			Phase = EHandlePhase::Floor;
		}
		break;

	case EHandlePhase::Floor:
		Vel.X = Slide(Vel.X, Down.X * Gravity, -Down.Z, Dt);
		Vel.Y = Slide(Vel.Y, Down.Y * Gravity, -Down.Z, Dt);
		Pos += Vel * Dt;
		if (FMath::Abs(Pos.X) > 525.0)
		{
			Pos.X = FMath::Sign(Pos.X) * 525.0;
			Vel.X *= -0.3;
		}
		if (FMath::Abs(Pos.Y) > 225.0)
		{
			Pos.Y = FMath::Sign(Pos.Y) * 225.0;
			Vel.Y *= -0.3;
		}
		if (Pos.X > GapMin && Pos.X < GapMax && FMath::Abs(Pos.Y) > BridgeHalfWidth)
		{
			Phase = EHandlePhase::Lost;
			LostTime = 0.0;
			++LostCount;
		}
		break;

	case EHandlePhase::Lost:
		Vel.Z -= Gravity * Dt;
		Pos.Z = FMath::Max(Pos.Z + Vel.Z * Dt, -290.0);
		LostTime += Dt;
		if (LostTime > ReturnDelay)
		{
			Phase = EHandlePhase::Shelf;
			Pos = Start;
			Vel = FVector::ZeroVector;
		}
		break;

	default:
		break;
	}
}

double FWaterShape::Surface(const FWaterSim& Sim, FVector2D TiltDeg, double X, double Y)
{
	// Kemiringan permukaan sengaja kecil, supaya meja tetap jadi tempat aman.
	const FVector Down = RdtTilt::LocalDown(TiltDeg);
	return Sim.Level + (Down.X * X + Down.Y * Y) * 0.1;
}

void FWaterShape::Build(const FWaterSim& Sim, FVector2D TiltDeg, double Time)
{
	constexpr int32 CountX = 24, CountY = 5;
	constexpr double SizeX = 50.0, SizeY = 100.0;
	const bool bFirst = Triangles.IsEmpty();
	Points.Reset();
	Normals.Reset();

	auto Quad = [this, bFirst](const FVector& A, const FVector& B, const FVector& C, const FVector& D, const FVector& Normal)
	{
		const int32 Base = Points.Num();
		Points.Append({A, B, C, D});
		Normals.Append({Normal, Normal, Normal, Normal});
		if (bFirst)
		{
			Triangles.Append({Base, Base + 1, Base + 2, Base, Base + 2, Base + 3});
		}
	};
	auto Top = [&](double X, double Y, double Bottom)
	{
		const double Wave = FMath::Sin(X * 0.021 + Time * 2.3) * 1.6 + FMath::Sin(Y * 0.034 - Time * 1.7) * 1.2;
		const double Height = Surface(Sim, TiltDeg, X, Y) + Wave;
		// Kalau kering, titiknya disembunyikan di bawah lantai.
		return FVector(X, Y, FMath::Max(Height, Bottom - 2.0));
	};

	for (int32 IX = 0; IX < CountX; ++IX)
	{
		const double X0 = -600.0 + IX * SizeX, X1 = X0 + SizeX;
		const double Bottom = X0 >= GapMin && X1 <= GapMax ? Sim.PitBottom : 0.0;
		for (int32 IY = 0; IY < CountY; ++IY)
		{
			const double Y0 = -250.0 + IY * SizeY, Y1 = Y0 + SizeY;
			Quad(Top(X0, Y0, Bottom), Top(X0, Y1, Bottom), Top(X1, Y1, Bottom), Top(X1, Y0, Bottom), FVector::UpVector);
		}
		const FVector Left = Top(X0, 249.0, Bottom), Right = Top(X1, 249.0, Bottom);
		Quad(Left, FVector(X0, 249.0, Bottom - 2.0), FVector(X1, 249.0, Bottom - 2.0), Right, FVector::RightVector);
	}
}
