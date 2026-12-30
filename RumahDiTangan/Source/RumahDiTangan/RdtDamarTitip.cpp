// Damar menyandarkan rumah di depan bangku tetangga, supaya ia tinggal mengatur kemiringannya.
#include "GameFramework/Controller.h"
#include "HouseCarried.h"
#include "HouseStateSubsystem.h"
#include "RdtCharacters.h"
#include "RdtInput.h"
#include "RdtMath.h"
#include "RdtSound.h"
#include "RdtTitipRules.h"

bool ADamarCharacter::Lean(const FRdtInput& Input, float DeltaTime, FRdtInput& OutInput)
{
	UHouseStateSubsystem* State = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FTitipSim& Sim = State->Titip;
	const bool bMay = State->Beat == EStoryBeat::Titipan && !State->bScene && !State->bTrail && State->bCarried && !Sim.bDone && Sim.Now < FTitipSim::Layangan
		&& Sim.Where != ETitip::Rack && Sim.Where != ETitip::Home && FVector2D::Distance(FVector2D(GetActorLocation()), RdtTitip::Homes[Sim.Now].Stand) < RdtTitip::LeanReach;
	if (!bMay)
	{
		State->bLeaned = false;
		LeanTilt = LeanBack = 0.0;
		return false;
	}
	if (!State->bLeaned)
	{
		// Memiringkan rumah di depan bangkunya sudah berarti mau menuangkan barangnya, jadi tombol sandarnya tidak wajib.
		if (Input.Tilt.Size() < 0.3 && !(Input.bInteract && Sim.Where == ETitip::Plank))
		{
			return false;
		}
		State->bLeaned = true;
		LeanTilt = LeanBack = 0.0;
		RdtAsset::Vary(this, TEXT("bentur_kayu"), 3, 0.5f, 0.0f, 1.15f);
	}
	LeanBack = Input.Move.Y < -0.55 ? LeanBack + DeltaTime : 0.0;
	if (LeanBack > 0.3)
	{
		State->bLeaned = false;
		LeanTilt = LeanBack = 0.0;
		return false;
	}
	OutInput = FRdtInput();
	OutInput.bPeek = true;
	const double Nudge = FMath::Clamp(Input.Tilt.X + (FMath::Abs(Input.Move.X) > 0.3 ? Input.Move.X : 0.0), -1.0, 1.0);
	// Sesudah barangnya terbang, rumahnya diluruskan sendiri.
	LeanTilt = Sim.Where == ETitip::Plank || Sim.Where == ETitip::Arms ? FMath::Clamp(LeanTilt + Nudge * RdtTitip::LeanSpeed * DeltaTime, 0.0, RdtTitip::LeanMost) : FMath::FInterpConstantTo(LeanTilt, 0.0, double(DeltaTime), 30.0);
	if (AController* Owning = GetController())
	{
		FRotator View = Owning->GetControlRotation();
		View.Yaw = RdtMath::Ease(FRotator(0.0, View.Yaw, 0.0), FRotator(0.0, RdtTitip::Homes[Sim.Now].Yaw, 0.0), DeltaTime, 6.0f).Yaw;
		Owning->SetControlRotation(View);
	}
	return true;
}
