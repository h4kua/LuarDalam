// Yang bisa dilakukan kedua pemain di bagian Sup dan Balon.
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "HouseCarried.h"
#include "HouseStateSubsystem.h"
#include "RdtCellar.h"
#include "RdtCharacters.h"
#include "RdtGameMode.h"
#include "RdtMend.h"
#include "RdtPad.h"
#include "RdtPuffs.h"
#include "RdtSound.h"

namespace
{
	/** Tangga tali di rak sereh. */
	const FVector GrassRope(560.0, -380.0, RdtCellar::Grass.Z);

	bool Near(const FVector& Feet, const FVector& Spot, double Reach)
	{
		return FVector::Dist2D(Feet, Spot) < Reach && FMath::Abs(Feet.Z - Spot.Z) < 60.0;
	}

	/** Bagian dinding gudang di depan Damar, atau -1. Kolom pertama Kirana ada di sebelah kiri Damar: mereka berhadapan di dinding yang sama. */
	int32 NearestWall(const FVector& Here)
	{
		const double Off = Here.X - RdtMend::Stump.X;
		return FMath::Abs(Off) > 105.0 || Here.Y < RdtMend::Stump.Y + 20.0 || Here.Y > RdtMend::Stump.Y + 150.0 ? -1 : Off < -26.0 ? 0 : Off > 26.0 ? 2 : 1;
	}

	/** Titik yang diketuk di fondasi rumahnya. */
	FVector KnockSpot(int32 Wall)
	{
		return RdtMend::Stump + FVector(22.0 * (Wall - 1), 15.0, 11.0);
	}

	int32 NearestWindow(const FBalloonSim& Sky, const FVector& Feet)
	{
		int32 Best = -1;
		double Least = 125.0;
		for (int32 Index = 0; Index < 2; ++Index)
		{
			if (const double Far = FVector::Dist2D(Feet, ARdtCellar::Windows[Index]); Sky.bOpen[Index] && Far < Least)
			{
				Least = Far;
				Best = Index;
			}
		}
		return Best;
	}
}

ESoupAct ARdtGameMode::FindSoupAct(bool bDamar) const
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FSoupSim& Soup = House->Soup;
	const ADamarCharacter* Damar = House->Damar.Get();
	const AKiranaCharacter* Kirana = House->Kirana.Get();
	if ((House->Beat != EStoryBeat::Sup && House->Beat != EStoryBeat::Balon) || !Damar || !Kirana || Story->IsStaging())
	{
		return ESoupAct::None;
	}
	const FVector Feet = House->GetKiranaFeet();
	if (House->Beat == EStoryBeat::Balon)
	{
		if (!House->Balloon.bFlying || House->Balloon.bLanded)
		{
			return ESoupAct::None;
		}
		if (bDamar)
		{
			return House->Balloon.CanKick() ? ESoupAct::Toss : ESoupAct::None;
		}
		return NearestWindow(House->Balloon, Feet) >= 0 ? ESoupAct::Shut : FVector::Dist2D(Feet, RdtCellar::Stove) < 135.0 ? ESoupAct::Fan : ESoupAct::None;
	}

	const FSoupSim::EStage Stage = Soup.GetStage();
	if (bDamar)
	{
		const FVector Here = Damar->GetActorLocation();
		if (!Damar->IsOnGround())
		{
			return ESoupAct::None;
		}
		if (House->bCarried)
		{
			if (Stage == FSoupSim::EStage::Grass)
			{
				return FVector::Dist2D(Here, RdtMend::Stump) < 200.0 ? ESoupAct::Park : ESoupAct::None;
			}
			return Stage == FSoupSim::EStage::Leaves && Soup.Leaf == FSoupSim::ELeaf::None && FVector::Dist2D(Here, RdtCellar::Tree) < 220.0 ? ESoupAct::Shake : ESoupAct::None;
		}
		if (Soup.bGrass)
		{
			return FVector::Dist2D(Here, RdtMend::Stump) < 200.0 ? ESoupAct::PickUp : ESoupAct::None;
		}
		return NearestWall(Here) >= 0 ? ESoupAct::Knock : ESoupAct::None;
	}

	if (!House->bCellar)
	{
		if (Stage <= FSoupSim::EStage::Grass)
		{
			return Soup.bHatch && Soup.bLidUp && Near(Feet, RdtCellar::Hatch, 100.0) ? ESoupAct::GoDown : ESoupAct::None;
		}
		if (!Soup.IsSliced() && Soup.Leaf != FSoupSim::ELeaf::Inside && FVector::Dist2D(Feet, RdtCellar::BoardStand) < 58.0)
		{
			return ESoupAct::Chop;
		}
		if (Stage == FSoupSim::EStage::Pot && FVector::Dist2D(Feet, RdtCellar::Stove) < 135.0)
		{
			// Garam boleh dulu, tetapi sereh yang masih utuh belum bisa masuk panci.
			return Soup.Added >= 3 ? ESoupAct::Fan : Soup.Added == 1 && !Soup.IsSliced() ? ESoupAct::None : ESoupAct::Add;
		}
		return ESoupAct::None;
	}
	if (!Soup.bUmbrella && Near(Feet, RdtCellar::Stand, 115.0))
	{
		return ESoupAct::TakeUmbrella;
	}
	if (!Soup.bSalt && Near(Feet, RdtCellar::Salt, 95.0))
	{
		return ESoupAct::TakeSalt;
	}
	if (Soup.bSalt && !Soup.bGrass && Near(Feet, RdtCellar::Grass, 95.0))
	{
		return ESoupAct::TakeGrass;
	}
	if (Soup.bSalt && Near(Feet, RdtCellar::Ledge, 115.0))
	{
		return ESoupAct::Scale;
	}
	if ((Soup.bUmbrella && Near(Feet, RdtCellar::Climb, 80.0)) || (Soup.bSalt && Near(Feet, RdtCellar::Rope, 80.0)) || (Soup.bGrass && Near(Feet, GrassRope, 90.0)))
	{
		return ESoupAct::GoUp;
	}
	return ESoupAct::None;
}

TPair<FString, FString> ARdtGameMode::GetSoupPrompt(bool bDamar) const
{
	const FSoupSim& Soup = GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Soup;
	switch (FindSoupAct(bDamar))
	{
	case ESoupAct::Park: return {TEXT("P"), TEXT("taruh rumah")};
	case ESoupAct::PickUp: return {TEXT("P"), TEXT("angkat rumah")};
	case ESoupAct::Knock:
	{
		const TCHAR* Names[] = {TEXT("ketuk kiri"), TEXT("ketuk tengah"), TEXT("ketuk kanan")};
		return {TEXT("P"), Names[NearestWall(GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Damar->GetActorLocation())]};
	}
	case ESoupAct::Shake: return {TEXT("P"), TEXT("goyang pohon")};
	case ESoupAct::Toss: return {TEXT("P"), TEXT("lempar jeruk!")};
	case ESoupAct::TakeUmbrella: return {TEXT("E"), TEXT("ambil payung")};
	case ESoupAct::TakeSalt: return {TEXT("E"), TEXT("ambil garam")};
	case ESoupAct::Scale: return {TEXT("E"), TEXT("panjat tangga tali")};
	case ESoupAct::TakeGrass: return {TEXT("E"), TEXT("petik sereh")};
	case ESoupAct::Chop: return {TEXT("E"), TEXT("iris sereh")};
	case ESoupAct::Add: return {TEXT("E"), Soup.Added == 0 ? TEXT("masukkan garam") : Soup.Added == 1 ? TEXT("masukkan sereh") : TEXT("masukkan daun jeruk")};
	case ESoupAct::Fan: return {TEXT("E"), TEXT("kipas apinya")};
	case ESoupAct::Shut: return {TEXT("E"), TEXT("tutup jendela")};
	default: return {};
	}
}

TOptional<FVector> ARdtGameMode::DoSoupAct(bool bDamar)
{
	UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	FSoupSim& Soup = House->Soup;
	ADamarCharacter* Damar = House->Damar.Get();
	AKiranaCharacter* Kirana = House->Kirana.Get();
	AHouseCarried* Carried = House->House.Get();
	ARdtCellar* Cellar = ARdtCellar::Find(GetWorld());
	const FVector Below = UHouseStateSubsystem::CellarOrigin, Kitchen = UHouseStateSubsystem::InteriorOrigin;
	switch (FindSoupAct(bDamar))
	{
	case ESoupAct::Park:
		Carried->Park(FTransform(FRotator(0.0, 180.0, 0.0), RdtMend::Stump - FVector(0.0, 0.0, AHouseCarried::Foundation * UHouseStateSubsystem::HouseScale)));
		House->Mend.bParked = true;
		RdtAsset::Play(GetWorld(), TEXT("bentur_kayu0"), 0.7f, 0.7f);
		RdtAsset::Play(GetWorld(), TEXT("derit"), 0.5f, 1.2f);
		break;
	case ESoupAct::PickUp:
		if (House->bCellar)
		{
			MoveToCellar(false);
		}
		House->Mend.bParked = false;
		Carried->AttachToCarrier(Damar, false);
		RdtAsset::Play(GetWorld(), TEXT("derit"), 0.7f);
		break;
	case ESoupAct::Knock:
	{
		const int32 Wall = NearestWall(Damar->GetActorLocation());
		Damar->Swat(KnockSpot(Wall));
		RdtPad::Rumble(Damar, 0.35f, 0.1f);
		RdtPad::Rumble(Kirana, 0.4f, 0.15f);
		if (Cellar)
		{
			Cellar->Knock(Wall, KnockSpot(Wall));
		}
		break;
	}
	case ESoupAct::Shake:
		Damar->Swat(RdtCellar::Tree + FVector(0.0, 0.0, 125.0));
		if (Soup.Shake() && Cellar)
		{
			Cellar->Rustle();
		}
		break;
	case ESoupAct::Toss:
	{
		const FVector Hand = Damar->GetMesh()->GetSocketLocation(TEXT("hand_r"));
		House->Balloon.Kick();
		Damar->Swat(Damar->GetActorLocation() + FVector(0.0, 0.0, 160.0));
		if (Cellar)
		{
			Cellar->Toss(Hand);
		}
		break;
	}
	case ESoupAct::GoDown:
	{
		MoveToCellar(true);
		const FVector Foot = House->Soup.bSalt ? RdtCellar::Rope : RdtCellar::Climb;
		House->Kirana->ComeDown(UHouseStateSubsystem::CellarOrigin + Foot, RdtCellar::High - Foot.Z - 130.0, Foot.Y > 100.0 ? 90.0 : -90.0);
	}
		break;
	case ESoupAct::GoUp:
	{
		AKiranaCharacter* Climber = House->Kirana.Get();
		const FVector Foot = UHouseStateSubsystem::CellarOrigin + GetCellarRope();
		Climber->TakeLadder(Foot, UHouseStateSubsystem::CellarOrigin.Z + RdtCellar::High - Foot.Z - 115.0, Foot, Climber->GetActorLocation().Y < Foot.Y ? 90.0 : -90.0, [this] { MoveToCellar(false); });
	}
		break;
	case ESoupAct::Scale:
	{
		// Tangga tali ke papan tempat garamnya. Papannya mulai tepat di belakang talinya.
		const FVector Foot = UHouseStateSubsystem::CellarOrigin + RdtCellar::Ledge;
		House->Kirana->TakeLadder(Foot, RdtCellar::Rope.Z, Foot + FVector(82.0, 0.0, RdtCellar::Rope.Z), 0.0);
	}
		break;
	case ESoupAct::TakeUmbrella:
		Soup.bUmbrella = true;
		RdtAsset::Play(GetWorld(), TEXT("dapat"), 0.8f);
		RdtAsset::Play(GetWorld(), TEXT("payung"), 0.7f);
		return Below + RdtCellar::Stand + FVector(0.0, 0.0, 90.0);
	case ESoupAct::TakeSalt:
		Soup.bSalt = true;
		RdtAsset::Play(GetWorld(), TEXT("dapat"), 0.9f);
		RdtAsset::Play(GetWorld(), TEXT("derit_halus0"), 0.7f);
		ARdtPuffs::Splash(GetWorld(), Below + RdtCellar::Salt + FVector(0.0, 0.0, 30.0), 16.0f, 12, 4.0f, 190.0f);
		return Below + RdtCellar::Salt + FVector(0.0, 0.0, 30.0);
	case ESoupAct::TakeGrass:
		Soup.bGrass = true;
		RdtAsset::Play(GetWorld(), TEXT("dapat"), 0.9f);
		ARdtPuffs::Splash(GetWorld(), Below + RdtCellar::Grass + FVector(0.0, 0.0, 40.0), 16.0f, 12, 4.0f, 190.0f);
		return Below + RdtCellar::Grass + FVector(0.0, 0.0, 45.0);
	case ESoupAct::Chop:
		if (Kirana->Cut())
		{
			++Soup.Slices;
			RdtAsset::Vary(GetWorld(), TEXT("iris"), 1, 0.6f, 0.05f, FMath::FRandRange(0.92f, 1.1f));
			if (Soup.IsSliced())
			{
				RdtAsset::Play(GetWorld(), TEXT("dapat"), 0.8f, 1.05f);
			}
		}
		return {};
	case ESoupAct::Add:
	{
		++Soup.Added;
		const FVector Pot = Kitchen + RdtCellar::Stove + FVector(0.0, 0.0, RdtCellar::PotTop);
		RdtAsset::Play(GetWorld(), TEXT("cebur"), 0.6f, 1.2f + 0.15f * Soup.Added);
		ARdtPuffs::Splash(GetWorld(), Pot, 16.0f, 10, 5.0f, 170.0f);
		return Pot;
	}
	case ESoupAct::Fan:
		House->Beat == EStoryBeat::Balon ? House->Balloon.Fan() : Soup.Fan();
		RdtAsset::Vary(GetWorld(), TEXT("kipas"), 1, 0.55f, 0.08f, FMath::FRandRange(0.92f, 1.1f));
		Kirana->Fan();
		ARdtPuffs::Splash(GetWorld(), Kitchen + RdtCellar::Stove + FVector(0.0, 30.0, 34.0), 14.0f, 3, 3.0f, 120.0f);
		return {};
	case ESoupAct::Shut:
	{
		const int32 Window = NearestWindow(House->Balloon, House->GetKiranaFeet());
		House->Balloon.Shut(Window);
		RdtAsset::Play(GetWorld(), TEXT("bentur_kayu0"), 0.8f, 1.15f);
		RdtPad::Rumble(Kirana, 0.4f, 0.15f);
		return Kitchen + ARdtCellar::Windows[Window];
	}
	default:
		break;
	}
	return {};
}

FVector ARdtGameMode::GetCellarRope() const
{
	const FVector Feet = GetWorld()->GetSubsystem<UHouseStateSubsystem>()->GetKiranaFeet();
	return FVector::Dist(Feet, RdtCellar::Climb) < 130.0 ? RdtCellar::Climb : FVector::Dist(Feet, GrassRope) < 130.0 ? GrassRope : RdtCellar::Rope;
}

void ARdtGameMode::MoveToCellar(bool bDown)
{
	UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	AKiranaCharacter* Kirana = House->Kirana.Get();
	House->bCellar = bDown;
	Kirana->GetCharacterMovement()->StopMovementImmediately();
	// Begitu garamnya ketemu, tangga tali di ujung sana menjadi jalan pintas.
	const FVector Spot = bDown ? UHouseStateSubsystem::CellarOrigin + (House->Soup.bSalt ? RdtCellar::Back : RdtCellar::Enter) : UHouseStateSubsystem::InteriorOrigin + RdtCellar::HatchExit;
	Kirana->SetActorLocation(Spot + FVector(0.0, 0.0, 99.0), false, nullptr, ETeleportType::TeleportPhysics);
	RdtAsset::Play(GetWorld(), TEXT("derit_halus1"), 0.7f, bDown ? 0.85f : 1.1f);
	if (APlayerController* Player = Cast<APlayerController>(Kirana->GetController()); Player && Player->PlayerCameraManager)
	{
		Player->PlayerCameraManager->StartCameraFade(0.5f, 0.0f, 0.25f, FLinearColor(0.03f, 0.015f, 0.01f));
	}
}
