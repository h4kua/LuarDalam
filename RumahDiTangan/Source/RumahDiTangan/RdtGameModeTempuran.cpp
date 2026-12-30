// Yang bisa ditekan di Tempuran: menggantung dan menaruh rumah, memanjat, menaiki batang dan roda, serta kaca pembesar dan keran di loteng.
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "HouseCarried.h"
#include "HouseStateSubsystem.h"
#include "RdtCharacters.h"
#include "RdtConfluence.h"
#include "RdtGameMode.h"
#include "RdtSound.h"
#include "RdtStory.h"

using namespace RdtConfluence;

EConfluenceAct ARdtGameMode::FindConfluenceAct(bool bDamar) const
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FConfluenceSim& Sim = House->Confluence;
	if (House->Beat != EStoryBeat::Tempuran || House->bScene || Sim.Stage == EConfluence::Done || !House->Damar.IsValid() || !House->Kirana.IsValid())
	{
		return EConfluenceAct::None;
	}
	if (!bDamar)
	{
		if (Sim.bLens || Sim.bValve)
		{
			return Sim.bLens ? EConfluenceAct::Lens : EConfluenceAct::Valve;
		}
		const FVector Feet = House->GetKiranaFeet();
		return !House->bAttic || !House->Kirana->IsOnGround() ? EConfluenceAct::None : FLampSim::CanPeer(Feet) ? EConfluenceAct::Lens : FVector::Dist2D(Feet, ARdtConfluence::ValveStand) < 120.0 ? EConfluenceAct::Valve : EConfluenceAct::None;
	}
	const ADamarCharacter* Damar = House->Damar.Get();
	const FVector Here = Damar->GetActorLocation() - UHouseStateSubsystem::ConfluenceOrigin - FVector(0.0, 0.0, 98.0);
	if (Damar->GetOut() != EOut::None)
	{
		return EConfluenceAct::None;
	}
	if (Sim.bBusy)
	{
		if (Sim.Stage == EConfluence::Log)
		{
			return Sim.Drift < 0.06 ? EConfluenceAct::Off : Sim.Drift > 0.8 && !(Sim.Blade & 1) ? EConfluenceAct::Jab : EConfluenceAct::None;
		}
		return Sim.Stage == EConfluence::Wheel && Sim.bRides && Sim.Thrown < 0.0 && Sim.GetNear() >= 0 && !Damar->IsPersisting() ? EConfluenceAct::Nail : EConfluenceAct::None;
	}
	const auto Near = [&Here](const FVector& Spot, double Within) { return FVector::Dist2D(Here, Spot) < Within && FMath::Abs(Here.Z - Spot.Z) < 260.0; };
	if (!Damar->IsOnGround())
	{
		return EConfluenceAct::None;
	}
	if (House->bCarried)
	{
		if (Sim.Stage == EConfluence::Roots)
		{
			return Near(FVector(0.0, -90.0, RootTop), 190.0) ? EConfluenceAct::Hang : EConfluenceAct::None;
		}
		const FVector& Seat = Sim.Stage == EConfluence::Wheel ? WheelCradle : Cradle;
		return Near(FVector(Seat.X, Seat.Y, 0.0), 220.0) && (Sim.Stage == EConfluence::Lighthouse || Sim.Stage == EConfluence::Wheel) ? EConfluenceAct::Seat : EConfluenceAct::None;
	}
	switch (Sim.Stage)
	{
	case EConfluence::Lighthouse:
		return !Sim.bHook && Near(Hook, 170.0) ? EConfluenceAct::Hook : EConfluenceAct::None;
	case EConfluence::Log:
		return !(Sim.Blade & 1) && Near(LogStand, 190.0) ? EConfluenceAct::Board : EConfluenceAct::None;
	case EConfluence::Crow:
		return Near(CrowFoot, 190.0) ? EConfluenceAct::Climb : EConfluenceAct::None;
	case EConfluence::Lily:
		return !(Sim.Blade & 4) && !Damar->IsPersisting() && FVector::Dist2D(Here, FConfluenceSim::GetBud(3)) < 95.0 ? EConfluenceAct::Lever : EConfluenceAct::None;
	case EConfluence::Wheel:
		return !Sim.bParked ? (Near(FVector(Cradle.X, Cradle.Y, 0.0), 220.0) ? EConfluenceAct::Lift : EConfluenceAct::None) : Near(WheelFoot, 210.0) ? EConfluenceAct::Mount : EConfluenceAct::None;
	case EConfluence::Scale:
		return Near(ScaleNear, 210.0) ? EConfluenceAct::Cross : EConfluenceAct::None;
	default:
		return EConfluenceAct::None;
	}
}

TPair<FString, FString> ARdtGameMode::GetConfluencePrompt(bool bDamar) const
{
	const FConfluenceSim& Sim = GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Confluence;
	const TCHAR* Text = nullptr;
	switch (FindConfluenceAct(bDamar))
	{
	case EConfluenceAct::Lens: Text = Sim.bLens ? TEXT("lepas kaca") : TEXT("arahkan lampu"); break;
	case EConfluenceAct::Valve: Text = Sim.bValve ? TEXT("lepas keran") : TEXT("pegang keran"); break;
	case EConfluenceAct::Hang: Text = TEXT("gantung rumah, lalu turun"); break;
	case EConfluenceAct::Seat: Text = TEXT("taruh rumah"); break;
	case EConfluenceAct::Lift: Text = TEXT("angkat rumah"); break;
	case EConfluenceAct::Hook: Text = TEXT("cabut galah"); break;
	case EConfluenceAct::Board: Text = TEXT("naik batang"); break;
	case EConfluenceAct::Off: Text = TEXT("turun ke tepi"); break;
	case EConfluenceAct::Jab: Text = TEXT("kait pakai galah"); break;
	case EConfluenceAct::Climb: Text = TEXT("panjat tebing"); break;
	case EConfluenceAct::Lever: Text = TEXT("tekan tuas gerobak"); break;
	case EConfluenceAct::Mount: Text = TEXT("panjat roda"); break;
	case EConfluenceAct::Nail: Text = TEXT("paku bilahnya"); break;
	case EConfluenceAct::Cross: Text = TEXT("nyeberang"); break;
	default: return {};
	}
	return {bDamar ? TEXT("P") : TEXT("E"), Text};
}

TOptional<FVector> ARdtGameMode::DoConfluenceAct(bool bDamar)
{
	UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	FConfluenceSim& Sim = House->Confluence;
	ADamarCharacter* Damar = House->Damar.Get();
	const EConfluenceAct Act = FindConfluenceAct(bDamar);
	switch (Act)
	{
	case EConfluenceAct::None:
		return {};
	case EConfluenceAct::Lens:
	case EConfluenceAct::Valve:
	{
		bool& bOn = Act == EConfluenceAct::Lens ? Sim.bLens : Sim.bValve;
		bOn = !bOn;
		RdtAsset::Play(GetWorld(), Act == EConfluenceAct::Lens ? TEXT("ui_buka") : TEXT("derit_halus1"), 0.6f, bOn ? 1.1f : 0.85f);
		if (APlayerController* Player = Cast<APlayerController>(House->Kirana->GetController()); Player && Player->PlayerCameraManager)
		{
			Player->PlayerCameraManager->StartCameraFade(1.0f, 0.0f, 0.35f, FLinearColor(0.008f, 0.010f, 0.020f));
		}
		return UHouseStateSubsystem::AtticOrigin + (Act == EConfluenceAct::Lens ? FVector(990.0, 0.0, 200.0) : ARdtConfluence::Valve + FVector(0.0, -26.0, 108.0));
	}
	case EConfluenceAct::Hang:
		RdtAsset::Vary(GetWorld(), TEXT("derit_halus"), 3, 0.7f, 0.0f, 0.8f);
		Sim.bBusy = true;
		Damar->StartToil();
		break;
	case EConfluenceAct::Seat:
		House->House->Park(ARdtConfluence::GetSeat(Sim.Stage == EConfluence::Wheel));
		Sim.bParked = true;
		RdtAsset::Vary(GetWorld(), TEXT("bentur_kayu"), 3, 0.6f, 0.0f, 0.75f);
		break;
	case EConfluenceAct::Lift:
		House->House->AttachToCarrier(Damar, false);
		if (AController* Eyes = Damar->GetController())
		{
			// Menghadap ke kincir. Kalau tidak, kameranya terjepit dudukan yang baru ditinggalkannya.
			Eyes->SetControlRotation(FRotator(-12.0, (WheelCradle - Cradle).Rotation().Yaw, 0.0));
		}
		RdtAsset::Vary(GetWorld(), TEXT("bentur_kayu"), 3, 0.4f, 0.0f, 0.9f);
		break;
	case EConfluenceAct::Hook:
		Sim.bHook = true;
		Damar->Nudge(ARdtConfluence::At(Hook) + FVector(0.0, 0.0, 40.0));
		RdtAsset::Play(GetWorld(), TEXT("dapat"), 0.5f, 0.95f);
		RdtAsset::Vary(GetWorld(), TEXT("bentur_kayu"), 3, 0.5f, 0.0f, 1.2f);
		break;
	case EConfluenceAct::Board:
	case EConfluenceAct::Climb:
	case EConfluenceAct::Mount:
	case EConfluenceAct::Cross:
		Sim.bBusy = true;
		Sim.Across = 0.0;
		if (Act == EConfluenceAct::Climb)
		{
			Sim.Cliff = FHoldWall::Cliff();
		}
		Damar->StartToil();
		RdtAsset::Play(GetWorld(), TEXT("pegang"), 0.7f, 0.95f);
		break;
	case EConfluenceAct::Off:
		Sim.bBusy = false;
		Damar->HopDown(ARdtConfluence::At(LogStand));
		break;
	case EConfluenceAct::Jab:
		// Tusukannya dihitung FConfluenceSim dari tombol yang sama.
		break;
	case EConfluenceAct::Lever:
	case EConfluenceAct::Nail:
		Damar->Persist();
		RdtAsset::Play(GetWorld(), TEXT("pegang"), 0.6f, 0.9f);
		break;
	}
	return Damar->GetActorLocation();
}
