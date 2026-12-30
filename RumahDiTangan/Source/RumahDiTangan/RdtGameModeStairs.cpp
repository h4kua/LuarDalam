// Bagian Tangga Ambruk: yang bisa dipakai kedua pemain di dapur, di ruang tangga, dan di halaman.
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "HouseStateSubsystem.h"
#include "RdtCharacters.h"
#include "RdtGameMode.h"
#include "RdtSound.h"
#include "RdtStairs.h"

EStairAct ARdtGameMode::FindStairAct(bool bDamar) const
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FStairSim& Sim = House->Stairs;
	const ADamarCharacter* Damar = House->Damar.Get();
	const AKiranaCharacter* Kirana = House->Kirana.Get();
	if (House->Beat != EStoryBeat::Tangga || !Damar || !Kirana)
	{
		return EStairAct::None;
	}
	if (bDamar)
	{
		// Rumahnya baru boleh ditaruh kalau Mbok Jum sudah minggir dan Kirana tidak lagi butuh dilempar.
		return House->bCarried && !House->Mend.bParked && Sim.IsStumpFree() && Sim.bTop && Damar->IsOnGround() && FVector::Dist2D(Damar->GetActorLocation(), RdtMend::Stump) < 200.0 ? EStairAct::Park : EStairAct::None;
	}
	const FVector Feet = House->GetKiranaFeet();
	if (!House->bStairs)
	{
		return Sim.bOpen && Sim.OpenTime > 1.9 && FVector::Dist2D(Feet, RdtMend::Ladder) < 85.0 && FMath::Abs(Feet.Z) < 60.0 ? EStairAct::GoUp : EStairAct::None;
	}
	if (!Kirana->IsOnGround())
	{
		return EStairAct::None;
	}
	const ARdtStairs* Stairs = ARdtStairs::Find(GetWorld());
	if (Stairs && Stairs->GetStand() == ARdtStairs::EStand::Basket && Sim.bBell[0] && !Sim.bBell[1])
	{
		return EStairAct::Pull;
	}
	if (Stairs && Sim.bTop && !Sim.IsStumpFree() && FMath::Abs(Feet.Z - RdtStairs::PushFrom.Z) < 30.0 && FVector::Dist2D(Feet, RdtStairs::PushFrom) < 95.0)
	{
		return EStairAct::Push;
	}
	for (int32 Index = 0; Index < 2; ++Index)
	{
		const RdtStairs::FLanding& Landing = RdtStairs::Landings[Index];
		if (FMath::Abs(Feet.Z - Landing.Top) < 40.0 && FVector::Dist2D(Feet, Landing.Bell) < 135.0)
		{
			return Index == 0 ? EStairAct::RingLow : EStairAct::RingHigh;
		}
	}
	if (House->Mend.bParked && FMath::Abs(Feet.Z - RdtStairs::DoorStep.Z) < 30.0 && FVector::Dist2D(Feet, RdtStairs::DoorStep) < 105.0)
	{
		return EStairAct::Leave;
	}
	if (Feet.Z < 40.0)
	{
		for (int32 Index = Sim.GetHighest(); Index >= 0; --Index)
		{
			if (FVector2D::Distance(FVector2D(Feet), FVector2D(RdtStairs::Landings[Index].RopeX, RdtStairs::Edge + 30.0)) < 80.0)
			{
				return Index == 0 ? EStairAct::RopeLow : Index == 1 ? EStairAct::RopeMiddle : EStairAct::RopeHigh;
			}
		}
		if (FVector::Dist2D(Feet, RdtStairs::Enter) < 62.0)
		{
			return EStairAct::GoDown;
		}
	}
	return EStairAct::None;
}

TPair<FString, FString> ARdtGameMode::GetStairPrompt(bool bDamar) const
{
	switch (FindStairAct(bDamar))
	{
	case EStairAct::Park: return {TEXT("P"), TEXT("taruh rumah")};
	case EStairAct::GoUp: return {TEXT("E"), TEXT("naik ke ruang tangga")};
	case EStairAct::GoDown: return {TEXT("E"), TEXT("turun ke dapur")};
	case EStairAct::RingLow:
	case EStairAct::RingHigh: return {TEXT("E"), TEXT("bunyikan lonceng")};
	case EStairAct::RopeLow:
	case EStairAct::RopeMiddle:
	case EStairAct::RopeHigh: return {TEXT("E"), TEXT("naik tangga tali")};
	case EStairAct::Pull: return {TEXT("E"), TEXT("tarik talinya")};
	case EStairAct::Push: return {TEXT("E"), TEXT("dorong jagung")};
	case EStairAct::Leave: return {TEXT("E"), TEXT("masuk ke loteng")};
	default: break;
	}
	const ARdtStairs* Stairs = bDamar ? ARdtStairs::Find(GetWorld()) : nullptr;
	return Stairs && Stairs->IsOnBed() ? TPair<FString, FString>(TEXT("Enter"), TEXT("lompat pas mendarat")) : TPair<FString, FString>();
}

TOptional<FVector> ARdtGameMode::DoStairAct(bool bDamar)
{
	UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const EStairAct Act = FindStairAct(bDamar);
	switch (Act)
	{
	case EStairAct::Park:
		ParkHouse();
		break;
	case EStairAct::GoUp:
		MoveToStairs(true);
		break;
	case EStairAct::GoDown:
		MoveToStairs(false);
		break;
	case EStairAct::RingLow:
	case EStairAct::RingHigh:
	{
		const int32 Bell = Act == EStairAct::RingLow ? 0 : 1;
		if (ARdtStairs* Stairs = ARdtStairs::Find(GetWorld()))
		{
			Stairs->Ring(Bell);
		}
		// Tangannya meraih talinya, bukan loncengnya.
		return UHouseStateSubsystem::StairsOrigin + RdtStairs::Landings[Bell].Bell - FVector(0.0, 0.0, 66.0);
	}
	case EStairAct::RopeLow:
		TakeRopeUp(0);
		break;
	case EStairAct::RopeMiddle:
		TakeRopeUp(1);
		break;
	case EStairAct::RopeHigh:
		TakeRopeUp(2);
		break;
	case EStairAct::Pull:
		if (ARdtStairs* Stairs = ARdtStairs::Find(GetWorld()))
		{
			Stairs->PullRope();
		}
		break;
	case EStairAct::Push:
		if (ARdtStairs* Stairs = ARdtStairs::Find(GetWorld()))
		{
			Stairs->PushCorn();
		}
		break;
	case EStairAct::Leave:
		House->bStairs = false;
		MoveToAttic(true);
		break;
	default:
		break;
	}
	return {};
}

void ARdtGameMode::PlaceInStairs(const FVector& Spot, double Yaw)
{
	UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	AKiranaCharacter* Kirana = House->Kirana.Get();
	House->bStairs = true;
	Kirana->GetCharacterMovement()->StopMovementImmediately();
	Kirana->SetActorLocationAndRotation(UHouseStateSubsystem::StairsOrigin + Spot + FVector(0.0, 0.0, 99.0), FRotator(0.0, Yaw, 0.0), false, nullptr, ETeleportType::TeleportPhysics);
	if (APlayerController* Player = Cast<APlayerController>(Kirana->GetController()); Player && Player->PlayerCameraManager)
	{
		Player->SetControlRotation(FRotator(-9.0, -90.0, 0.0));
		Player->PlayerCameraManager->StartCameraFade(1.0f, 0.0f, 0.6f, FLinearColor(0.03f, 0.015f, 0.01f));
	}
}

void ARdtGameMode::MoveToStairs(bool bUp)
{
	UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	AKiranaCharacter* Kirana = House->Kirana.Get();
	RdtAsset::Play(GetWorld(), TEXT("derit_halus1"), 0.7f, bUp ? 1.1f : 0.9f);
	if (bUp)
	{
		// Muncul dari tutup lantai, menghadap ke tangganya.
		PlaceInStairs(RdtStairs::Enter + FVector(0.0, -66.0, 0.0), -90.0);
		return;
	}
	House->bStairs = false;
	Kirana->GetCharacterMovement()->StopMovementImmediately();
	Kirana->SetActorLocation(UHouseStateSubsystem::InteriorOrigin + RdtMend::Ladder + FVector(0.0, 0.0, 99.0), false, nullptr, ETeleportType::TeleportPhysics);
	if (APlayerController* Player = Cast<APlayerController>(Kirana->GetController()); Player && Player->PlayerCameraManager)
	{
		Player->PlayerCameraManager->StartCameraFade(1.0f, 0.0f, 0.6f, FLinearColor(0.03f, 0.015f, 0.01f));
	}
}

void ARdtGameMode::TakeRopeUp(int32 Landing)
{
	const RdtStairs::FLanding& To = RdtStairs::Landings[Landing];
	RdtAsset::Play(GetWorld(), TEXT("derit_halus0"), 0.6f, 1.2f);
	RdtAsset::Play(GetWorld(), TEXT("pegang"), 0.6f);
	PlaceInStairs(FVector(To.RopeX, RdtStairs::Edge - 70.0, To.Top), -90.0);
}
