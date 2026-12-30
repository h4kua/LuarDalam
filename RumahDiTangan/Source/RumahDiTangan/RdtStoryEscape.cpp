// Dikejar Oyen di halaman: Damar lari dan berbelok, Kirana mencari kunci kebun di dapur sambil melempari Oyen dengan panci.
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "HouseCarried.h"
#include "RdtCharacters.h"
#include "RdtGameMode.h"
#include "RdtPad.h"
#include "RdtPlaces.h"
#include "RdtPuffs.h"
#include "RdtSound.h"
#include "RdtStory.h"

void FRdtStory::Blink(double Seconds) const
{
	for (const APawn* Person : {static_cast<const APawn*>(House.Damar.Get()), static_cast<const APawn*>(House.Kirana.Get())})
	{
		const APlayerController* Player = Person ? Cast<APlayerController>(Person->GetController()) : nullptr;
		if (Player && Player->PlayerCameraManager)
		{
			Player->PlayerCameraManager->StartCameraFade(1.0f, 0.0f, float(Seconds), FLinearColor(0.03f, 0.015f, 0.01f));
		}
	}
}

FVector FRdtStory::FindKeySpot() const
{
	// Jatuh di depan Damar yang sedang lari, tidak di dalam benda, dan tidak di belakang Oyen.
	const UWorld* World = Game.GetWorld();
	const FVector Here = House.Damar->GetActorLocation();
	const FVector2D Cat(House.Memories.Oyen.Pos);
	const FVector Ahead = House.Damar->GetActorForwardVector().GetSafeNormal2D();
	FVector Best = Here;
	double Most = -1.0;
	for (int32 Index = 0; Index < 12; ++Index)
	{
		const FVector Way = Ahead.RotateAngleAxis(30.0 * Index, FVector::UpVector);
		FVector Spot = Here + Way * 300.0;
		Spot.X = FMath::Clamp(Spot.X, 120.0, 2560.0);
		Spot.Y = FMath::Clamp(Spot.Y, -560.0, 640.0);
		Spot.Z = 60.0;
		FCollisionQueryParams Query;
		Query.AddIgnoredActor(House.Damar.Get());
		if (World->OverlapBlockingTestByChannel(Spot, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeSphere(45.0f), Query))
		{
			continue;
		}
		const double Worth = FVector2D::Distance(FVector2D(Spot), Cat) + 220.0 * (Way | Ahead);
		if (Worth > Most)
		{
			Most = Worth;
			Best = Spot;
		}
	}
	return FVector(FVector2D(Best), 8.0);
}

bool FRdtStory::DoEscapeAct(bool bDamar)
{
	FEscapeSim& Escape = House.Memories.Escape;
	const FVector Feet = House.GetKiranaFeet();
	const FVector Roof = House.House.IsValid() ? House.House->Tilted->GetComponentLocation() + FVector(0.0, 0.0, 25.0) : House.Damar->GetActorLocation();
	if (!Escape.bOn)
	{
		return false;
	}
	if (bDamar)
	{
		if (!CanTurnKey())
		{
			return false;
		}
		Escape.bTurning = true;
		RdtAsset::Play(Game.GetWorld(), TEXT("bentur_logam1"), 0.7f, 1.3f);
		return true;
	}
	if (Escape.CanThrowKey(Feet))
	{
		Escape.ThrowKey(Roof, FindKeySpot());
		RdtAsset::Play(Game.GetWorld(), TEXT("wusss"), 0.8f, 1.2f);
		Interrupt({TEXT("K!Dam! Tangkap!"), TEXT("D!Mana, mana, mana?!")});
		return true;
	}
	if (Escape.CanThrowPot(Feet))
	{
		Escape.ThrowPot(Roof);
		RdtAsset::Play(Game.GetWorld(), TEXT("wusss"), 0.9f, 0.9f);
		if (Once(TEXT("panci pertama")))
		{
			Interrupt({TEXT("K!Nih, Yen, panci!"), TEXT("D+Kena! Ternyata ada gunanya juga panci sebanyak itu!")});
		}
		return true;
	}
	return false;
}

bool FRdtStory::CanTurnKey() const
{
	const FEscapeSim& Escape = House.Memories.Escape;
	const ADamarCharacter* Damar = House.Damar.Get();
	return Escape.bOn && Escape.Key == FEscapeSim::EKey::Held && !Escape.bTurning && Damar && Damar->GetOut() == EOut::None
		&& FVector2D::Distance(FVector2D(Damar->GetActorLocation()), FVector2D(RdtGarden::Gate)) < 150.0;
}

TPair<FString, FString> FRdtStory::GetEscapePrompt(bool bDamar) const
{
	const FEscapeSim& Escape = House.Memories.Escape;
	const FVector Feet = House.GetKiranaFeet();
	if (bDamar)
	{
		return CanTurnKey() ? TPair<FString, FString>(TEXT("P"), TEXT("buka gemboknya")) : TPair<FString, FString>();
	}
	return Escape.CanThrowKey(Feet) ? TPair<FString, FString>(TEXT("E"), TEXT("lempar kuncinya"))
		: Escape.CanThrowPot(Feet) ? TPair<FString, FString>(TEXT("E"), TEXT("lempar panci!")) : TPair<FString, FString>();
}

FString FRdtStory::GetEscapeObjective(bool bDamar) const
{
	const FEscapeSim& Escape = House.Memories.Escape;
	if (!Escape.bOn)
	{
		return FString();
	}
	const bool bLeft = House.Memories.Oyen.Mood == EOyen::Swiping;
	switch (Escape.Key)
	{
	case FEscapeSim::EKey::Lost:
		return bDamar ? (bLeft ? TEXT("BELOK!") : TEXT("Lari! Jangan sampai kena cakar")) : TEXT("Cari kunci kebun di dapur");
	case FEscapeSim::EKey::Found:
		return bDamar ? (bLeft ? TEXT("BELOK!") : TEXT("Lari! Jangan sampai kena cakar")) : TEXT("Lempar kuncinya dari jendela dapur");
	case FEscapeSim::EKey::Air:
	case FEscapeSim::EKey::Ground:
		return bDamar ? TEXT("Ambil kuncinya!") : TEXT("Lempari Oyen dari jendela!");
	default:
		return bDamar ? (Escape.bTurning ? TEXT("Tahan, sedikit lagi!") : TEXT("Buka gembok pintu kebun!")) : TEXT("Lempari Oyen, kasih Damar waktu!");
	}
}

void FRdtStory::TickEscape(float DeltaTime)
{
	const UWorld* World = Game.GetWorld();
	ADamarCharacter* Damar = House.Damar.Get();
	ARdtGarden* Garden = ARdtGarden::Find(World);
	FOyenSim& Oyen = House.Memories.Oyen;
	FEscapeSim& Escape = House.Memories.Escape;
	if (!Escape.bOn)
	{
		return;
	}
	const FEscapeSim::EKey Before = Escape.Key;
	const bool bWasTurning = Escape.bTurning;
	const bool bNear = Damar->GetOut() == EOut::None && FVector2D::Distance(FVector2D(Damar->GetActorLocation()), FVector2D(RdtGarden::Gate)) < 165.0;
	const bool bOpened = Escape.Advance(Damar->GetActorLocation(), bNear, Oyen, DeltaTime);
	if (Before == FEscapeSim::EKey::Air && Escape.Key == FEscapeSim::EKey::Ground)
	{
		RdtAsset::Play(World, TEXT("bentur_logam0"), 0.8f, 1.4f);
	}
	if (Before != FEscapeSim::EKey::Held && Escape.Key == FEscapeSim::EKey::Held)
	{
		RdtAsset::Play(World, TEXT("dapat"), 0.7f, 1.1f);
		Interrupt({TEXT("D!Dapat! Aku ke pintu! Halangin dia, Kir!"), TEXT("K!Panci masih banyak!")});
	}
	if (bWasTurning && !Escape.bTurning && !bOpened)
	{
		RdtAsset::Play(World, TEXT("bentur_logam2"), 0.6f, 0.8f);
	}
	if (bOpened && Garden)
	{
		Garden->bGateOpen = true;
		RdtAsset::Play(World, TEXT("gerbang"), 0.8f, 1.3f);
	}
	if (Escape.Key == FEscapeSim::EKey::Lost && BeatTime > 24.0 && Lines.Num() == 0 && Once(TEXT("capek lari")))
	{
		Say({TEXT("D!Kir! Kakiku tinggal dua, nih! Cepetan!"), TEXT("K!Ini juga dapurnya goyang-goyang terus!")});
	}

	const TArray<EOyenEvent> Events = MoveTemp(Oyen.Events);
	Oyen.Events.Reset();
	const FVector CatSpot(Oyen.Pos, 60.0);
	for (const EOyenEvent Event : Events)
	{
		switch (Event)
		{
		case EOyenEvent::Slash:
			PlaySlash();
			break;
		case EOyenEvent::Skid:
			PlaySkid();
			break;
		case EOyenEvent::Bonk:
			RdtAsset::Play(World, TEXT("bentur_logam1"), 1.0f, 0.8f);
			RdtAsset::Play(World, TEXT("meong"), 0.9f, 1.1f);
			ARdtPuffs::Splash(World, CatSpot + FVector(0.0, 0.0, 70.0), 60.0f, 10, 6.0f, 130.0f);
			break;
		case EOyenEvent::HitDamar:
			Damar->KnockBack(CatSpot);
			Game.Freeze(0.12);
			House.Quake = FMath::Max(House.Quake, 2.2);
			RdtAsset::Play(World, TEXT("cakar"), 1.0f, 0.9f);
			RdtAsset::Play(World, TEXT("bentur_lunak0"), 0.9f, 0.7f);
			if (Once(TEXT("kena cakar halaman")))
			{
				Interrupt({TEXT("D!Aduh! Kena punggungku!"), TEXT("J!Jangan lurus terus, Dam! Belok!")});
			}
			break;
		case EOyenEvent::Downed:
			Escape.bTurning = false;
			Escape.Work = 0.0;
			// Oyen mundur ke seberang halaman, dan kuncinya tidak hilang.
			Oyen.Pos = FVector2D(Damar->GetActorLocation().X > 1300.0 ? 250.0 : 2500.0, -380.0);
			ShowDowned();
			break;
		default:
			break;
		}
	}
}

void FRdtStory::PlaySlash()
{
	const FOyenSim& Oyen = House.Memories.Oyen;
	const UWorld* World = Game.GetWorld();
	RdtAsset::Play(World, TEXT("cakar"), 0.9f, FMath::FRandRange(0.95f, 1.1f));
	ARdtPuffs::Dust(World, FVector(Oyen.LeapTo, 8.0), FVector(45.0, 45.0, 8.0), 14, 15.0f, 190.0f);
	House.Quake = FMath::Max(House.Quake, 1.1);
	House.Jolt += FVector(0.0, 0.0, 4.0);
	RdtPad::Rumble(House.Damar.Get(), 0.5f, 0.14f);
}

void FRdtStory::PlaySkid()
{
	const FOyenSim& Oyen = House.Memories.Oyen;
	ARdtPuffs::Dust(Game.GetWorld(), FVector(Oyen.Pos, 6.0), FVector(40.0, 40.0, 6.0), 9, 14.0f, 130.0f);
	RdtAsset::Vary(Game.GetWorld(), TEXT("bentur_lunak"), 2, 0.5f, 0.1f);
}

void FRdtStory::ShowDowned()
{
	// Hampir direbut: layarnya gelap sekejap, Oyen mundur, dan babaknya mundur satu langkah saja.
	Blink(1.1);
	House.Jolt += FVector(8.0, 6.0, 10.0);
	RdtAsset::Play(Game.GetWorld(), TEXT("brak"), 1.0f, 0.75f);
	RdtAsset::Play(Game.GetWorld(), TEXT("raung"), 0.8f, 0.95f);
	for (APawn* Person : {static_cast<APawn*>(House.Damar.Get()), static_cast<APawn*>(House.Kirana.Get())})
	{
		RdtPad::Rumble(Person, 1.0f, 0.5f);
	}
	if (Once(TEXT("hampir direbut")))
	{
		Interrupt({TEXT("K!Dam! Dam, bangun! Rumahnya hampir diambil!"), TEXT("J Tarik napas dulu. Dia juga capek. Sekali lagi, ya.")});
	}
}
