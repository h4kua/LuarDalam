// Yang bisa dilakukan tiap pemain di gua Mata Air Kakek, dan pintu masuk serta keluarnya.
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "HouseCarried.h"
#include "HouseStateSubsystem.h"
#include "RdtCharacters.h"
#include "RdtGameMode.h"
#include "RdtSound.h"
#include "RdtSpring.h"

namespace
{
	/** Berdiri di sini, setinggi pijakannya, cukup dekat untuk meraih benda itu. */
	bool Reaches(const FVector& Feet, const FVector& Thing, double Near)
	{
		return FVector::Dist2D(Feet, Thing) < Near && FMath::Abs(Feet.Z - Thing.Z) < 44.0;
	}
}

ESpringAct ARdtGameMode::FindSpringAct(bool bDamar) const
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FSpringSim& Sim = House->Spring;
	const ADamarCharacter* Damar = House->Damar.Get();
	const AKiranaCharacter* Kirana = House->Kirana.Get();
	if (House->Beat != EStoryBeat::Sumber || !Damar || !Kirana || Sim.bDone)
	{
		return ESpringAct::None;
	}
	const FVector Sole = Damar->GetActorLocation() - FVector(0.0, 0.0, 96.0) - UHouseStateSubsystem::SpringOrigin;
	if (!bDamar)
	{
		const FVector Feet = House->GetKiranaFeet();
		// Talinya hanya ditawarkan selama papannya masih menyeberang, supaya tidak ada tombol tanpa guna.
		const bool bUseful = Sim.IsRiding() && Sim.bAboard && Sim.DarkWait <= 0.0;
		return bUseful && Kirana->IsOnGround() && FMath::Abs(Feet.X - FSpringSim::Middle) < 95.0 && FMath::Abs(Feet.Y - RdtSpring::Cord.Y) < 150.0 ? ESpringAct::Flash : ESpringAct::None;
	}
	if (!Damar->IsOnGround() || Damar->GetOut() != EOut::None)
	{
		return ESpringAct::None;
	}
	if (!Sim.bInside)
	{
		return Sim.bOpen && Sim.OpenTime > 1.4 && House->bCarried && FVector::Dist2D(Damar->GetActorLocation(), RdtSpring::Door) < 200.0 ? ESpringAct::Down : ESpringAct::None;
	}
	if (!Sim.bPinned)
	{
		return Sim.GetLifted() > 0.8 && Reaches(Sole, RdtSpring::Pin, 125.0) ? ESpringAct::Pin : ESpringAct::None;
	}
	if (Sim.Tears < FSpringSim::RootHits)
	{
		return Reaches(Sole, RdtSpring::RootEnd, 125.0) ? ESpringAct::Pull : ESpringAct::None;
	}
	return Sim.IsChained() && Reaches(Sole, RdtSpring::Wheel, 135.0) ? ESpringAct::Turn : ESpringAct::None;
}

TPair<FString, FString> ARdtGameMode::GetSpringPrompt(bool bDamar) const
{
	switch (FindSpringAct(bDamar))
	{
	case ESpringAct::Down: return {TEXT("P"), TEXT("turun ke gua")};
	case ESpringAct::Pin: return {TEXT("P"), TEXT("kunci relnya")};
	case ESpringAct::Pull: return {TEXT("P"), TEXT("tarik akarnya, terus!")};
	case ESpringAct::Turn: return {TEXT("P"), TEXT("putar rodanya, terus!")};
	case ESpringAct::Flash: return {TEXT("E"), GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Spring.IsDark() ? TEXT("nyalakan lampu") : TEXT("matikan lampu")};
	default: return {};
	}
}

TOptional<FVector> ARdtGameMode::DoSpringAct(bool bDamar)
{
	ARdtSpring* Spring = ARdtSpring::Find(GetWorld());
	if (!Spring)
	{
		return {};
	}
	switch (FindSpringAct(bDamar))
	{
	case ESpringAct::Down:
		EnterSpring();
		break;
	case ESpringAct::Pin:
		Spring->PressPin();
		break;
	case ESpringAct::Pull:
		Spring->PressPull();
		break;
	case ESpringAct::Turn:
		Spring->PressTurn();
		break;
	case ESpringAct::Flash:
		Spring->PressCord();
		RdtAsset::Play(GetWorld(), TEXT("saklar"), 0.8f, 1.25f);
		return UHouseStateSubsystem::InteriorOrigin + RdtSpring::Cord - FVector(0.0, 0.0, 162.0);
	default:
		break;
	}
	return {};
}

void ARdtGameMode::EnterSpring()
{
	UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	ADamarCharacter* Damar = House->Damar.Get();
	House->Spring.bOpen = House->Spring.bInside = true;
	House->bPeeking = false;
	House->Tilt = FVector2D::ZeroVector;
	DamarStand.Reset();
	RiverStandTime = 0.0;
	Damar->GetCharacterMovement()->StopMovementImmediately();
	Damar->SetBase(static_cast<UPrimitiveComponent*>(nullptr));
	Damar->SetActorLocationAndRotation(UHouseStateSubsystem::SpringOrigin + RdtSpring::Enter + FVector(0.0, 0.0, 99.0), FRotator::ZeroRotator, false, nullptr, ETeleportType::TeleportPhysics);
	if (APlayerController* Player = Cast<APlayerController>(Damar->GetController()); Player && Player->PlayerCameraManager)
	{
		Player->SetControlRotation(FRotator(-10.0, 0.0, 0.0));
		Player->PlayerCameraManager->StartCameraFade(1.0f, 0.0f, 0.9f, FLinearColor(0.01f, 0.012f, 0.015f));
	}
	RdtAsset::Vary(Damar, TEXT("langkah_batu"), 4, 0.8f, 0.0f, 0.8f);
	RdtAsset::Play(GetWorld(), TEXT("derit_halus1"), 0.7f, 0.8f);
}

void ARdtGameMode::LeaveSpring()
{
	UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	ADamarCharacter* Damar = House->Damar.Get();
	House->Spring.Finish();
	House->Tilt = FVector2D::ZeroVector;
	DamarStand.Reset();
	Damar->GetCharacterMovement()->StopMovementImmediately();
	Damar->SetBase(static_cast<UPrimitiveComponent*>(nullptr));
	Damar->SetActorLocationAndRotation(RdtSpring::LidStep, FRotator(0.0, 90.0, 0.0), false, nullptr, ETeleportType::TeleportPhysics);
	House->House->AttachToCarrier(Damar, true);
	if (APlayerController* Player = Cast<APlayerController>(Damar->GetController()); Player && Player->PlayerCameraManager)
	{
		Player->SetControlRotation(FRotator(-10.0, 40.0, 0.0));
		Player->PlayerCameraManager->StartCameraFade(1.0f, 0.0f, 0.5f, FLinearColor(0.85f, 0.92f, 0.95f));
	}
}
