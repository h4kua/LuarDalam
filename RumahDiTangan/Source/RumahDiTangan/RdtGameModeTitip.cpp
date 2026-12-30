// Yang bisa dilakukan Kirana di bagian Titipan Tetangga. Damar cukup dengan berjalan, memiringkan rumah, dan melompat.
#include "HouseStateSubsystem.h"
#include "RdtCharacters.h"
#include "RdtGameMode.h"
#include "RdtTitip.h"

ETitipAct ARdtGameMode::FindTitipAct(bool bDamar) const
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FTitipSim& Sim = House->Titip;
	const AKiranaCharacter* Kirana = House->Kirana.Get();
	if (bDamar || House->Beat != EStoryBeat::Titipan || !Kirana || Sim.bDone || House->bScene)
	{
		return ETitipAct::None;
	}
	const FVector Feet = House->GetKiranaFeet();
	switch (Sim.Where)
	{
	case ETitip::Rack:
		return Kirana->IsOnGround() && FVector::Dist2D(Feet, RdtTitip::RackStand) < 100.0 ? ETitipAct::Take : ETitipAct::None;
	case ETitip::Arms:
		if (Sim.Now == FTitipSim::Layangan && (!House->Damar.IsValid() || House->Damar->GetActorLocation().Y > -560.0 || House->Damar->GetActorLocation().X > -1100.0))
		{
			// Di tengah kampung anginnya tertutup pohon.
			return ETitipAct::None;
		}
		return Kirana->IsOnGround() && FVector::Dist2D(Feet, RdtTitip::WindowStand) < 95.0 ? (Sim.bPlank ? ETitipAct::Put : ETitipAct::Push) : ETitipAct::None;
	case ETitip::Sky:
		return Kirana->GetPerch() >= 1.0 ? ETitipAct::Tug : ETitipAct::None;
	default:
		return ETitipAct::None;
	}
}

bool ARdtGameMode::CanLean() const
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FTitipSim& Sim = House->Titip;
	return House->Beat == EStoryBeat::Titipan && !House->bLeaned && !House->bScene && !Sim.bDone && Sim.Now < FTitipSim::Layangan && Sim.Where == ETitip::Plank && House->Damar.IsValid()
		&& FVector2D::Distance(FVector2D(House->Damar->GetActorLocation()), RdtTitip::Homes[Sim.Now].Stand) < RdtTitip::LeanReach;
}

TPair<FString, FString> ARdtGameMode::GetTitipPrompt(bool bDamar) const
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FTitipSim& Sim = House->Titip;
	if (bDamar)
	{
		if (CanLean())
		{
			return {TEXT("P"), TEXT("sandarkan rumahnya")};
		}
		return Sim.Mud >= 0.0 ? TPair<FString, FString>(TEXT("Enter"), TEXT("goyang badan!")) : TPair<FString, FString>();
	}
	switch (FindTitipAct(bDamar))
	{
	case ETitipAct::Take: return {TEXT("E"), Sim.Now == FTitipSim::Rantang ? TEXT("angkat rantangnya") : Sim.Now == FTitipSim::Kentongan ? TEXT("angkat kentongannya") : TEXT("ambil layangannya")};
	case ETitipAct::Push: return {TEXT("E"), TEXT("dorong papan jemurannya")};
	case ETitipAct::Put: return {TEXT("E"), Sim.Now == FTitipSim::Layangan ? TEXT("terbangkan!") : TEXT("taruh di papan")};
	case ETitipAct::Tug: return Sim.Mud >= 0.0 ? TPair<FString, FString>(TEXT("E"), TEXT("tarik Damar!")) : TPair<FString, FString>();
	default: break;
	}
	const AKiranaCharacter* Kirana = House->Kirana.Get();
	if (Kirana && Sim.Where == ETitip::Plank && !Kirana->IsGripping() && !Sim.bMoving && FVector::Dist2D(House->GetKiranaFeet(), RdtTitip::WindowStand) < 130.0)
	{
		return {TEXT("Shift"), TEXT("tahan barangnya")};
	}
	return {};
}

TOptional<FVector> ARdtGameMode::DoTitipAct(bool bDamar)
{
	FTitipSim& Sim = GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Titip;
	const FVector Origin = UHouseStateSubsystem::InteriorOrigin;
	switch (FindTitipAct(bDamar))
	{
	case ETitipAct::Take:
	{
		const FVector Spot = Origin + RdtTitip::Shelves[Sim.Now] + FVector(0.0, 0.0, 14.0);
		Sim.Take();
		return Spot;
	}
	case ETitipAct::Push:
		Sim.PushPlank();
		return Origin + RdtTitip::Hinge + FVector(-20.0, 0.0, 4.0);
	case ETitipAct::Put:
		Sim.Put();
		return Origin + RdtTitip::Hinge + FVector(-30.0, 0.0, 10.0);
	default:
		return {};
	}
}
