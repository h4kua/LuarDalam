// Bagian Tangga Ambruk: yang bisa dipakai kedua pemain di dapur, di ruang tangga, dan di halaman.
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "HouseStateSubsystem.h"
#include "RdtCharacters.h"
#include "RdtGameMode.h"
#include "RdtGutter.h"
#include "RdtLantai.h"
#include "RdtSound.h"
#include "RdtSoup.h"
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
	if (Kirana->IsOnLadder())
	{
		return EStairAct::None;
	}
	const FVector Feet = House->GetKiranaFeet();
	if (House->bUpper)
	{
		return Kirana->IsOnGround() && Kirana->GetOut() == EOut::None && ARdtLantai::IsAtDoor(Feet) ? EStairAct::Through : EStairAct::None;
	}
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
		// Di cerita malam jalan turunnya lantai yang ambrol tadi, dan tidak ada lagi yang perlu diambil di dapur.
		if (!House->bNight && FVector::Dist2D(Feet, RdtStairs::Enter) < 62.0)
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
	case EStairAct::RingLow:
	case EStairAct::RingHigh: return {TEXT("E"), TEXT("bunyikan lonceng")};
	case EStairAct::Pull: return {TEXT("E"), TEXT("tarik talinya")};
	case EStairAct::Push: return {TEXT("E"), TEXT("dorong jagung")};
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
	{
		AKiranaCharacter* Kirana = House->Kirana.Get();
		const FVector Foot = UHouseStateSubsystem::InteriorOrigin + RdtMend::Ladder;
		// Tangganya bisa dipanjat dari dua sisi. Ia menghadap ke arah datangnya.
		Kirana->TakeLadder(Foot, 205.0, Foot, Kirana->GetActorLocation().Y < Foot.Y ? 90.0 : -90.0, [this, House]
		{
			if (House->bNight && !House->Upper.bDone)
			{
				MoveToUpper();
			}
			else
			{
				MoveToStairs(true);
			}
		});
		break;
	}
	case EStairAct::GoDown:
		MoveToStairs(false);
		House->Kirana->ComeDown(UHouseStateSubsystem::InteriorOrigin + RdtMend::Ladder, 190.0, -90.0);
		break;
	case EStairAct::Through:
		// Masuk ruang tangga lewat pintunya, bukan lewat tutup lantai.
		House->Upper.bDone = true;
		House->bUpper = false;
		PlaceInStairs(RdtStairs::Arrive, -90.0, true);
		if (ARdtLantai* Upper = ARdtLantai::Find(GetWorld()))
		{
			Upper->Leave();
		}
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
		MoveToAttic(true, true);
		break;
	default:
		break;
	}
	return {};
}

void ARdtGameMode::WalkDamarIn()
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	ADamarCharacter* Damar = House->Damar.Get();
	const FVector2D Push = Damar ? FVector2D(Damar->GetLastMovementInputVector()) : FVector2D::ZeroVector;
	if (Push.Size() < 0.5 || House->bScene)
	{
		return;
	}
	const bool bGutter = House->Beat == EStoryBeat::Talang && !House->bGutter;
	if (!bGutter && FindSpringAct(true) != ESpringAct::Down)
	{
		return;
	}
	const FVector2D To = FVector2D(bGutter ? ARdtGutter::GetMouth() : RdtSpring::Door) - FVector2D(Damar->GetActorLocation());
	if (To.Size() > 135.0 || (To.GetSafeNormal() | Push.GetSafeNormal()) < 0.6)
	{
		return;
	}
	if (bGutter)
	{
		Damar->EnterGutter();
	}
	else
	{
		DoSpringAct(true);
	}
}

bool ARdtGameMode::WalkThrough(const FVector2D& Push)
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FVector2D Feet(House->GetKiranaFeet());
	FVector2D Goal;
	double Near = 70.0;
	switch (const EStairAct Act = FindStairAct(false))
	{
	case EStairAct::GoUp: Goal = FVector2D(RdtMend::Ladder); break;
	case EStairAct::GoDown: Goal = FVector2D(RdtStairs::Enter); Near = 45.0; break;
	case EStairAct::Through: Goal = FVector2D(RdtLantai::Door); Near = 58.0; break;
	case EStairAct::Leave: Goal = FVector2D(RdtStairs::DoorStep); break;
	case EStairAct::RopeLow:
	case EStairAct::RopeMiddle:
	case EStairAct::RopeHigh: Goal = FVector2D(RdtStairs::Landings[int32(Act) - int32(EStairAct::RopeLow)].RopeX, RdtStairs::Edge + 13.0); break;
	default:
	{
		const EMendAct Mend = FindMendAct(false);
		const ESoupAct Soup = FindSoupAct(false);
		if (Mend == EMendAct::ClimbUp || Mend == EMendAct::ClimbDown)
		{
			Goal = FVector2D(Mend == EMendAct::ClimbUp ? RdtMend::Ladder : RdtMend::Hatch);
		}
		else if (Soup == ESoupAct::GoDown || Soup == ESoupAct::GoUp || Soup == ESoupAct::Scale)
		{
			Goal = FVector2D(Soup == ESoupAct::GoDown ? RdtCellar::Hatch : Soup == ESoupAct::Scale ? RdtCellar::Ledge : GetCellarRope());
		}
		else
		{
			// Gagang pintu yang digembok dicoba begitu ia mendorongnya.
			return Story && Story->TryLock(Push);
		}
		break;
	}
	}
	// Cuma lewat di dekatnya belum berarti mau naik: arah jalannya harus ke sana.
	const FVector2D To = Goal - Feet;
	if (To.Size() > Near || (To.GetSafeNormal() | Push) < 0.6)
	{
		return false;
	}
	if (FindStairAct(false) != EStairAct::None)
	{
		DoStairAct(false);
	}
	else if (FindMendAct(false) != EMendAct::None)
	{
		DoMendAct(false);
	}
	else
	{
		DoSoupAct(false);
	}
	House->Kirana->RestDoors(1.2);
	return true;
}

void ARdtGameMode::PlaceInStairs(const FVector& Spot, double Yaw, bool bSeen)
{
	UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	AKiranaCharacter* Kirana = House->Kirana.Get();
	House->bStairs = true;
	Kirana->GetCharacterMovement()->StopMovementImmediately();
	Kirana->SetActorLocationAndRotation(UHouseStateSubsystem::StairsOrigin + Spot + FVector(0.0, 0.0, 99.0), FRotator(0.0, Yaw, 0.0), false, nullptr, ETeleportType::TeleportPhysics);
	// Lewat ambang yang isinya sudah kelihatan, pandangannya dibiarkan bersambung.
	if (APlayerController* Player = Cast<APlayerController>(Kirana->GetController()); !bSeen && Player && Player->PlayerCameraManager)
	{
		Player->SetControlRotation(FRotator(-9.0, -90.0, 0.0));
		Player->PlayerCameraManager->StartCameraFade(0.5f, 0.0f, 0.25f, FLinearColor(0.03f, 0.015f, 0.01f));
	}
}

void ARdtGameMode::MoveToUpper()
{
	UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	AKiranaCharacter* Kirana = House->Kirana.Get();
	ARdtLantai::Build(GetWorld());
	RdtAsset::Play(GetWorld(), TEXT("derit_halus1"), 0.7f, 1.1f);
	House->bUpper = true;
	Kirana->GetCharacterMovement()->StopMovementImmediately();
	Kirana->SetActorLocationAndRotation(ARdtLantai::At(RdtLantai::Enter) + FVector(0.0, 0.0, 99.0), FRotator(0.0, 0.0, 0.0), false, nullptr, ETeleportType::TeleportPhysics);
	if (APlayerController* Player = Cast<APlayerController>(Kirana->GetController()); Player && Player->PlayerCameraManager)
	{
		Player->SetControlRotation(FRotator(-12.0, -90.0, 0.0));
		Player->PlayerCameraManager->StartCameraFade(0.5f, 0.0f, 0.25f, FLinearColor(0.03f, 0.015f, 0.01f));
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
		Player->PlayerCameraManager->StartCameraFade(0.5f, 0.0f, 0.25f, FLinearColor(0.03f, 0.015f, 0.01f));
	}
}

void ARdtGameMode::TakeRopeUp(int32 Landing)
{
	const RdtStairs::FLanding& To = RdtStairs::Landings[Landing];
	RdtAsset::Play(GetWorld(), TEXT("derit_halus0"), 0.6f, 1.2f);
	const FVector Room = UHouseStateSubsystem::StairsOrigin;
	GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Kirana->TakeLadder(Room + FVector(To.RopeX, RdtStairs::Edge + 13.0, 0.0), To.Top, Room + FVector(To.RopeX, RdtStairs::Edge - 70.0, To.Top), -90.0);
}
