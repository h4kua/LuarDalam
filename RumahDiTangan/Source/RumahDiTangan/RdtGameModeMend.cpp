#include "Camera/PlayerCameraManager.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "HouseCarried.h"
#include "HouseStateSubsystem.h"
#include "RdtValley.h"
#include "RdtRiver.h"
#include "RdtMath.h"
#include "RdtCharacters.h"
#include "RdtConfluence.h"
#include "RdtGameMode.h"
#include "RdtMend.h"
#include "RdtPuffs.h"
#include "RdtSound.h"
#include "WaterGate.h"
#include "EngineUtils.h"

namespace
{
	const FLinearColor Dusk(0.03f, 0.015f, 0.01f);

	void Blink(const ACharacter& Person, float Seconds)
	{
		if (APlayerController* Player = Cast<APlayerController>(Person.GetController()); Player && Player->PlayerCameraManager)
		{
			Player->PlayerCameraManager->StartCameraFade(0.5f, 0.0f, Seconds, Dusk);
		}
	}
}

EMendAct ARdtGameMode::FindMendAct(bool bDamar) const
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FMendSim& M = House->Mend;
	const ADamarCharacter* Damar = House->Damar.Get();
	const AKiranaCharacter* Kirana = House->Kirana.Get();
	if (House->Beat != EStoryBeat::Kincir || !Damar || !Kirana || M.bInstalled)
	{
		return EMendAct::None;
	}
	if (bDamar)
	{
		const FVector Here = Damar->GetActorLocation();
		if (Damar->IsAiming())
		{
			return EMendAct::Shoot;
		}
		if (!Damar->IsOnGround())
		{
			return EMendAct::None;
		}
		if (House->bCarried)
		{
			if (!M.IsComplete())
			{
				return FVector::Dist2D(Here, RdtMend::Stump) < 200.0 ? EMendAct::Park : EMendAct::None;
			}
			const AWaterGate* Gate = *TActorIterator<AWaterGate>(GetWorld());
			return Gate && FVector::Dist2D(Here, Gate->GetWheelLocation()) < 230.0 ? EMendAct::Install : EMendAct::None;
		}
		if (M.IsComplete() && FVector::Dist2D(Here, RdtMend::Stump) < 200.0 && FMath::Abs(Here.Z - 96.0) < 80.0)
		{
			return EMendAct::PickUp;
		}
		if (!M.bSling && FVector::Dist2D(Here, RdtMend::Sling) < 150.0)
		{
			return EMendAct::TakeSling;
		}
		return FVector::Dist2D(Here, RdtMend::RopeFrom) < 130.0 && Here.Z > RdtMend::RopeFrom.Z - 170.0 ? EMendAct::Zip : EMendAct::None;
	}
	if (!M.bParked)
	{
		return EMendAct::None;
	}
	const FVector Feet = House->GetKiranaFeet();
	if (!House->bAttic)
	{
		return FVector::Dist2D(Feet, RdtMend::Ladder) < 85.0 && FMath::Abs(Feet.Z) < 60.0 ? EMendAct::ClimbUp : EMendAct::None;
	}
	if (M.bScope)
	{
		return EMendAct::Scope;
	}
	if (M.HasChestLanded() && !M.bHasLens && FVector::Dist2D(Feet, RdtMend::Chest) < 110.0)
	{
		return EMendAct::OpenChest;
	}
	if (M.bHasLens && FVector::Dist2D(Feet, RdtMend::Lens) < 150.0)
	{
		return EMendAct::Scope;
	}
	return FVector::Dist2D(Feet, RdtMend::Hatch) < 105.0 && Feet.Z < 40.0 ? EMendAct::ClimbDown : EMendAct::None;
}

TPair<FString, FString> ARdtGameMode::GetMendPrompt(bool bDamar) const
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	switch (FindMendAct(bDamar))
	{
	case EMendAct::Park: return {TEXT("P"), TEXT("taruh rumah")};
	case EMendAct::PickUp: return {TEXT("P"), TEXT("angkat rumah")};
	case EMendAct::TakeSling: return {TEXT("P"), TEXT("ambil ketapel")};
	case EMendAct::Shoot: return {TEXT("P"), TEXT("lepas batu")};
	case EMendAct::Zip: return {TEXT("P"), TEXT("meluncur")};
	case EMendAct::Install: return {TEXT("P"), TEXT("pasang baling-baling")};
	case EMendAct::OpenChest: return {TEXT("E"), TEXT("buka peti Kakek")};
	case EMendAct::Scope: return {TEXT("E"), House->Mend.bScope ? TEXT("lepas") : House->Mend.bLensPlaced ? TEXT("arahkan cahaya") : TEXT("pasang kaca pembesar")};
	default: return {};
	}
}

TOptional<FVector> ARdtGameMode::DoMendAct(bool bDamar)
{
	UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	FMendSim& M = House->Mend;
	ADamarCharacter* Damar = House->Damar.Get();
	AKiranaCharacter* Kirana = House->Kirana.Get();
	AHouseCarried* Carried = House->House.Get();
	switch (FindMendAct(bDamar))
	{
	case EMendAct::Park:
		ParkHouse();
		break;
	case EMendAct::PickUp:
		if (House->bAttic)
		{
			MoveToAttic(false);
		}
		M.bParked = false;
		Carried->AttachToCarrier(Damar, false);
		RdtAsset::Play(GetWorld(), TEXT("derit"), 0.7f);
		break;
	case EMendAct::TakeSling:
		M.bSling = true;
		RdtAsset::Play(GetWorld(), TEXT("dapat"), 0.7f);
		break;
	case EMendAct::Shoot:
		Damar->Shoot();
		break;
	case EMendAct::Zip:
		Damar->TakeRope();
		break;
	case EMendAct::Install:
		M.bInstalled = true;
		// Air tumpah dari sisi kanan rumah. Hadapkan ke gerbang supaya sisi itu tepat di atas kincir.
		Damar->LookToward(Damar->GetActorLocation() + FVector(1000.0, 0.0, 0.0));
		break;
	case EMendAct::ClimbUp:
		{
			AKiranaCharacter* Climber = House->Kirana.Get();
			const FVector Foot = UHouseStateSubsystem::InteriorOrigin + RdtMend::Ladder;
			Climber->TakeLadder(Foot, 205.0, Foot, Climber->GetActorLocation().Y < Foot.Y ? 90.0 : -90.0, [this] { MoveToAttic(true); });
		}
		break;
	case EMendAct::ClimbDown:
		MoveToAttic(false);
		House->Kirana->ComeDown(UHouseStateSubsystem::InteriorOrigin + RdtMend::Ladder, 190.0, -90.0);
		break;
	case EMendAct::OpenChest:
		M.bHasLens = true;
		RdtAsset::Play(GetWorld(), TEXT("dapat"), 0.8f);
		ARdtPuffs::Splash(GetWorld(), UHouseStateSubsystem::AtticOrigin + RdtMend::Chest + FVector(0.0, 0.0, 30.0), 16.0f, 10, 4.0f, 170.0f);
		return UHouseStateSubsystem::AtticOrigin + RdtMend::Chest + FVector(0.0, 0.0, 34.0);
	case EMendAct::Scope:
		if (!M.bLensPlaced)
		{
			RdtAsset::Play(GetWorld(), TEXT("bentur_kayu0"), 0.5f, 1.5f);
		}
		M.bLensPlaced = true;
		M.bScope = !M.bScope;
		RdtAsset::Play(GetWorld(), TEXT("ui_buka"), 0.6f, M.bScope ? 1.1f : 0.85f);
		Blink(*Kirana, 0.35f);
		return UHouseStateSubsystem::AtticOrigin + RdtMend::Lens + FVector(0.0, 0.0, 100.0);
	default:
		break;
	}
	return {};
}

void ARdtGameMode::ParkHouse()
{
	UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	// Lantai rumah berada 15 cm di atas dasar pondasinya. Sumbu X rumah menghadap ke lembah.
	House->House->Park(FTransform(FRotator(0.0, -90.0, 0.0), RdtMend::Stump - FVector(0.0, 0.0, AHouseCarried::Foundation * UHouseStateSubsystem::HouseScale)));
	House->Mend.bParked = true;
	House->Damar->LookToward(RdtMend::Sling);
	RdtAsset::Play(GetWorld(), TEXT("bentur_kayu0"), 0.7f, 0.7f);
	RdtAsset::Play(GetWorld(), TEXT("derit"), 0.5f, 1.2f);
}

void ARdtGameMode::MoveToAttic(bool bUp, bool bSeen)
{
	UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	AKiranaCharacter* Kirana = House->Kirana.Get();
	House->bAttic = bUp;
	House->Mend.bScope = false;
	Kirana->GetCharacterMovement()->StopMovementImmediately();
	const FVector Spot = bUp ? UHouseStateSubsystem::AtticOrigin + RdtMend::HatchExit : UHouseStateSubsystem::InteriorOrigin + RdtMend::Ladder;
	Kirana->SetActorLocation(Spot + FVector(0.0, 0.0, 99.0), false, nullptr, ETeleportType::TeleportPhysics);
	RdtAsset::Play(GetWorld(), TEXT("derit_halus1"), 0.7f, bUp ? 1.15f : 0.9f);
	if (!bSeen)
	{
		Blink(*Kirana, 0.25f);
	}
}

void ARdtGameMode::ThrowBack(ARdtCharacter& Person, double Delay, double Extra)
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const bool bDamar = Person.IsA<ADamarCharacter>();
	const FVector From = Person.GetActorLocation();
	const FRotator Facing = Person.GetActorRotation();
	Rescue(bDamar);
	const FVector To = Person.GetActorLocation();
	// Ruang bawah tanah dan ruang tangga punya jalan pulang sendiri, dan ruangnya bisa berganti.
	if ((!bDamar && (House->bCellar || House->bStairs || House->bOutside)) || FVector::Dist(From, To) > 2200.0)
	{
		Person.Rise();
		return;
	}
	Person.SetActorLocationAndRotation(From, Facing, false, nullptr, ETeleportType::TeleportPhysics);
	Person.LeapTo(To, Delay, Extra);
}

void ARdtGameMode::CheckRiver(float DeltaTime)
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	ADamarCharacter* Damar = House->Damar.Get();
	if (Damar && House->Beat == EStoryBeat::Lereng && !House->bTrail)
	{
		// Terbenam di tanah yang longsor, lalu ditarik balik ke bongkah diam terakhir.
		if (Damar->GetOut() == EOut::Pit && !Damar->IsLeaping() && Damar->IsHealed() && Damar->GetShut() >= 1.0)
		{
			ThrowBack(*Damar, 0.0, 150.0);
		}
		return;
	}
	const bool bLocks = House->Beat == EStoryBeat::Bak, bNight = House->Beat == EStoryBeat::Tempuran || bLocks;
	if (!Damar || !House->IsLoose() || (bNight && Damar->IsToiling()))
	{
		if (!bNight || !Damar || !Damar->IsToiling())
		{
			// Dari batang atau roda ia dikembalikan ke tepi tempatnya naik, jadi yang itu tetap diingat.
			DamarStand.Reset();
		}
		return;
	}
	const FVector Here = Damar->GetActorLocation();
	const double Feet = Here.Z - 96.0;
	// Air di gua Kakek naik turun sendiri.
	const bool bCave = House->Spring.bInside;
	const double Surface = bCave ? UHouseStateSubsystem::SpringOrigin.Z + House->Spring.Level : bLocks ? UHouseStateSubsystem::BakOrigin.Z + House->Bak.GetSurfaceAt(Here.X - UHouseStateSubsystem::BakOrigin.X) : bNight ? UHouseStateSubsystem::ConfluenceOrigin.Z + RdtConfluence::Water : RdtMend::Water;
	if (Damar->GetOut() == EOut::River)
	{
		if (Damar->IsLeaping())
		{
			return;
		}
		// Terus terapung juga selama layarnya tertutup: Kirana masih melihatnya dari jendela.
		FRiverDrift& Drift = Damar->Drifting;
		if (Drift.Step(DeltaTime, Surface, bCave || bNight || Damar->GetOutTime() > 5.0 ? 0.0 : 78.0, House->Mend.bParked ? TOptional<double>(House->Mend.GetLogX()) : TOptional<double>()))
		{
			ARdtPuffs::Splash(GetWorld(), FVector(Here.X, Here.Y, Surface), 42.0f, 16, 16.0f, 260.0f);
			RdtAsset::Play(GetWorld(), TEXT("cebur"), 0.45f, 1.5f);
		}
		Damar->SetActorLocation(Drift.Pos, false, nullptr, ETeleportType::TeleportPhysics);
		if (!bCave)
		{
			// Menghadap ke tepi utara, ke arah rumah tempat Kirana mengintip.
			const double Way = 90.0 + 16.0 * FMath::Sin(Drift.Age * 1.1), Yaw = Damar->GetActorRotation().Yaw;
			Damar->SetActorRotation(FRotator(0.0, Yaw + FMath::FindDeltaAngleDegrees(Yaw, Way) * RdtMath::Share(DeltaTime, 3.0 * Drift.Swim + 0.01), 0.0));
		}
		RiverPuff -= DeltaTime;
		if (RiverPuff < 0.0 && !Drift.IsUnder(Surface))
		{
			// Cipratan kecil di tangan dan kakinya.
			RiverPuff = Drift.Swim > 0.5 ? 0.33 : 0.16;
			ARdtPuffs::Splash(GetWorld(), FVector(Here.X, Here.Y, Surface) + Damar->GetActorForwardVector() * (Drift.Swim > 0.5 ? FMath::RandBool() ? 52.0 : -62.0 : 0.0), 24.0f, 5, 9.0f, 130.0f);
		}
		if (Damar->IsHealed() && Damar->GetShut() >= 1.0)
		{
			ThrowBack(*Damar, 0.0, bCave ? 50.0 : 140.0);
			if (ARdtConfluence* Place = bNight && !bLocks ? ARdtConfluence::Find(GetWorld()) : nullptr)
			{
				Place->Fish.Toss(Damar->GetActorLocation(), Surface);
			}
			else if (ARdtValley* Valley = ARdtValley::Find(GetWorld()); Valley && !bCave && !bLocks)
			{
				Valley->Fish.Toss(Damar->GetActorLocation(), Surface);
			}
		}
		return;
	}
	if (Feet < Surface - 16.0 && Damar->GetOut() == EOut::None && !House->Spring.IsSailing())
	{
		++RiverCount;
		ARdtPuffs::Splash(GetWorld(), FVector(Here.X, Here.Y, Surface), 46.0f, 26, 24.0f, 400.0f);
		ARdtPuffs::Splash(GetWorld(), FVector(Here.X, Here.Y, Surface), 18.0f, 10, 15.0f, 640.0f);
		RdtAsset::Play(GetWorld(), TEXT("cebur"), 0.9f, 0.85f);
		RiverPuff = 0.0;
		Damar->GoOut(EOut::River);
		return;
	}
	const UPrimitiveComponent* Base = Cast<UPrimitiveComponent>(Damar->GetMovementBaseObject());
	RiverStandTime = Damar->IsOnGround() && Base && Base->Mobility != EComponentMobility::Movable && Feet > (bCave ? Surface - 14.0 : bLocks ? Surface + 18.0 : bNight ? Surface + 42.0 : RdtMend::Base - 6.0) ? RiverStandTime + DeltaTime : 0.0;
	if (RiverStandTime > 0.35)
	{
		RiverStandTime = 0.0;
		DamarStand = Here;
	}
}
