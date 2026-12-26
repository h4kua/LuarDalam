#include "RdtTilt.h"

namespace RdtTilt
{
	FVector2D ClampTilt(FVector2D Deg)
	{
		const double Size = Deg.Size();
		return Size > MaxTiltDeg ? Deg * (MaxTiltDeg / Size) : Deg;
	}

	FVector LocalDown(FVector2D Deg)
	{
		const double Size = Deg.Size();
		if (Size < UE_KINDA_SMALL_NUMBER)
		{
			return FVector::DownVector;
		}
		const FVector2D Dir = Deg / Size;
		double Sin, Cos;
		FMath::SinCos(&Sin, &Cos, FMath::DegreesToRadians(Size));
		return FVector(Sin * Dir.X, -Sin * Dir.Y, -Cos);
	}

	FQuat HouseRotation(FVector2D Deg)
	{
		return FQuat::FindBetweenNormals(LocalDown(Deg), FVector::DownVector);
	}

	FVector2D StepTilt(FVector2D Current, FVector2D Target, double Dt)
	{
		Target = ClampTilt(Target);
		const double Rate = Target.IsNearlyZero() ? ReturnRate : TiltRate;
		const FVector2D Delta = Target - Current;
		const double Step = Rate * Dt;
		const double Distance = Delta.Size();
		return Distance <= Step ? Target : Current + Delta * (Step / Distance);
	}

	FVector2D DriftVelocity(FVector2D Deg)
	{
		const double Size = Deg.Size();
		if (Size <= DriftStartDeg)
		{
			return FVector2D::ZeroVector;
		}
		const double Alpha = FMath::Min(1.0, (Size - DriftStartDeg) / (MaxTiltDeg - DriftStartDeg));
		return FVector2D(Deg.X, -Deg.Y) / Size * (Alpha * MaxDriftSpeed);
	}

	FQuat CameraOffset(FVector2D Deg, double Follow)
	{
		return FQuat::Slerp(FQuat::Identity, HouseRotation(Deg), Follow).Inverse();
	}
}
