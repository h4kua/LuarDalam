#include "HouseStateSubsystem.h"
#include "RdtCharacters.h"
#include "RdtTilt.h"

const FVector UHouseStateSubsystem::InteriorOrigin(50000.0, 0.0, -10000.0);
const FVector UHouseStateSubsystem::GiantOrigin(50000.0, 60000.0, -10000.0);

const FVector UHouseStateSubsystem::AtticOrigin(50000.0, 30000.0, -10000.0);
const FVector UHouseStateSubsystem::CellarOrigin(50000.0, 90000.0, -10000.0);
const FVector UHouseStateSubsystem::StairsOrigin(50000.0, 120000.0, -10000.0);
const FVector UHouseStateSubsystem::SpringOrigin(50000.0, 150000.0, -10000.0);

FTransform UHouseStateSubsystem::GetRoomSpace() const
{
	if (bAttic)
	{
		return FTransform(AtticOrigin);
	}
	if (bCellar)
	{
		return FTransform(CellarOrigin);
	}
	if (bStairs)
	{
		return FTransform(StairsOrigin);
	}
	return bTiny ? FTransform(FQuat::Identity, GiantOrigin, FVector(RdtGiant::Scale)) : FTransform(InteriorOrigin);
}

FVector UHouseStateSubsystem::GetKiranaFeet() const
{
	return Kirana.IsValid() ? GetRoomSpace().InverseTransformPosition(Kirana->GetActorLocation() - FVector(0.0, 0.0, 96.0)) : FVector::ZeroVector;
}

FVector UHouseStateSubsystem::GetInteriorGravity() const
{
	return RdtTilt::LocalDown(Tilt) * RdtTilt::Gravity;
}
