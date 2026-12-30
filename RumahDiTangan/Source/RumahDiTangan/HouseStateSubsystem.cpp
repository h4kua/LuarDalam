#include "HouseStateSubsystem.h"
#include "RdtCharacters.h"
#include "RdtTilt.h"

const FVector UHouseStateSubsystem::InteriorOrigin(50000.0, 0.0, -10000.0);
const FVector UHouseStateSubsystem::GiantOrigin(50000.0, 60000.0, -10000.0);

const FVector UHouseStateSubsystem::AtticOrigin(50000.0, 30000.0, -10000.0);
const FVector UHouseStateSubsystem::CellarOrigin(50000.0, 90000.0, -10000.0);
const FVector UHouseStateSubsystem::StairsOrigin(50000.0, 120000.0, -10000.0);
const FVector UHouseStateSubsystem::UpperOrigin(50000.0, 270000.0, -10000.0);
const FVector UHouseStateSubsystem::SpringOrigin(50000.0, 150000.0, -10000.0);
const FVector UHouseStateSubsystem::GutterOrigin(0.0, -400000.0, 0.0);
const FVector UHouseStateSubsystem::ConfluenceOrigin(0.0, 400000.0, 0.0);
const FVector UHouseStateSubsystem::TrailOrigin(-400000.0, 400000.0, 0.0);
const FVector UHouseStateSubsystem::BakOrigin(400000.0, 400000.0, 0.0);
const FVector UHouseStateSubsystem::BalaiOrigin(-400000.0, 0.0, 0.0);
const FVector UHouseStateSubsystem::AngkotOrigin(400000.0, 0.0, 0.0);
const FVector UHouseStateSubsystem::LerengOrigin(400000.0, -400000.0, 0.0);
const FVector UHouseStateSubsystem::PipeOrigin(50000.0, 210000.0, -10000.0);
const FVector UHouseStateSubsystem::PipeRoomOrigin(50000.0, 240000.0, -9600.0);

FTransform UHouseStateSubsystem::GetRoomSpace() const
{
	if (bOutside)
	{
		return FTransform::Identity;
	}
	if (bAttic)
	{
		return FTransform(AtticOrigin);
	}
	if (bCellar)
	{
		return FTransform(CellarOrigin);
	}
	if (bUpper)
	{
		return FTransform(UpperOrigin);
	}
	if (bStairs)
	{
		return FTransform(StairsOrigin);
	}
	if (Beat == EStoryBeat::Gorong)
	{
		return FTransform(PipeRoomOrigin);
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
