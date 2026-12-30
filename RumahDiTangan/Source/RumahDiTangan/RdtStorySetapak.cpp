// Berjalan kaki di antara dua tempat: obrolannya, dan masuk ke tempat berikutnya begitu ujungnya dilewati.
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "HouseCarried.h"
#include "HouseStateSubsystem.h"
#include "RdtCharacters.h"
#include "RdtGameMode.h"
#include "RdtSound.h"
#include "RdtStory.h"
#include "RdtTrail.h"
#include "RumahDiTangan.h"

void FRdtStory::TakeTrail(ETrail Way, EStoryBeat Next, TFunction<void()> Then)
{
	ARdtTrail::Build(Game.GetWorld(), Way);
	Trail = Way;
	TrailThen = MoveTemp(Then);
	TrailTime = 0.0;
	TrailFade = -1.0;
	House.bTrail = true;
	// Kalau dihentikan di jalan, "Lanjutkan" mulai dari tempat yang dituju.
	Game.ReachPart(Next);
	ADamarCharacter* Damar = House.Damar.Get();
	Damar->Watch.Reset();
	Damar->GetCharacterMovement()->StopMovementImmediately();
	Damar->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
	const double Yaw = (ARdtTrail::Path(ARdtTrail::Start + 200.0) - ARdtTrail::Path(ARdtTrail::Start)).Rotation().Yaw;
	Damar->SetActorLocationAndRotation(ARdtTrail::At(Way, ARdtTrail::Path(ARdtTrail::Start)) + FVector(0.0, 0.0, 104.0), FRotator(0.0, Yaw, 0.0), false, nullptr, ETeleportType::TeleportPhysics);
	Damar->GetController()->SetControlRotation(FRotator(-10.0, Yaw, 0.0));
	if (!House.bCarried)
	{
		House.House->AttachToCarrier(Damar, true);
	}
	Blink(0.7);
	UE_LOG(LogRdt, Display, TEXT("RDT_SETAPAK|mulai|%d"), int32(Way));
}

void FRdtStory::TickTrail(float DeltaTime)
{
	TrailTime += DeltaTime;
	const double X = House.Damar->GetActorLocation().X - ARdtTrail::At(Trail, FVector::ZeroVector).X;
	if (TrailFade >= 0.0)
	{
		TrailFade += DeltaTime;
		if (TrailFade > 0.4)
		{
			// Damar masih berjalan waktu gelap sekejap, dan di tempat berikutnya ia meneruskan langkahnya.
			UE_LOG(LogRdt, Display, TEXT("RDT_SETAPAK|sampai|%d|%.1f detik"), int32(Trail), TrailTime);
			House.bTrail = false;
			if (ARdtTrail* Place = ARdtTrail::Find(Game.GetWorld(), Trail))
			{
				Place->Leave();
			}
			const TFunction<void()> Then = MoveTemp(TrailThen);
			TrailThen = nullptr;
			Hush();
			Then();
		}
		return;
	}
	if (X > ARdtTrail::End)
	{
		TrailFade = 0.0;
		for (const APawn* Person : {static_cast<const APawn*>(House.Damar.Get()), static_cast<const APawn*>(House.Kirana.Get())})
		{
			if (const APlayerController* Player = Cast<APlayerController>(Person->GetController()); Player && Player->PlayerCameraManager)
			{
				Player->PlayerCameraManager->StartCameraFade(0.0f, 1.0f, 0.38f, FLinearColor::Black, false, true);
			}
		}
		return;
	}
	if (Lines.Num() > 0)
	{
		return;
	}
	const bool bCreek = X > ARdtTrail::Creek - 620.0, bTrunk = X > ARdtTrail::Trunk - 450.0;
	switch (Trail)
	{
	case ETrail::Banyan:
		if (Once(TEXT("setapak beringin")))
		{
			Say({TEXT("D Itu beringinnya, di ujung. Dulu Kakek ngikat perahu di akarnya."), TEXT("K?Perahu? Di atas tebing?"), TEXT("D Di bawahnya sungai, Kir.")});
		}
		else if (bCreek && Once(TEXT("setapak beringin parit")))
		{
			Say({TEXT("D Ada parit. Aku lompat, ya."), TEXT("K!Bilangnya pas mau lompat, jangan pas udah!")});
		}
		else if (bTrunk && Once(TEXT("setapak beringin batang")))
		{
			Say({TEXT("K?Kamu denger air nggak?"), TEXT("D Dua sungai ketemu di situ. Makanya namanya Tempuran.")});
		}
		break;
	case ETrail::Village:
		if (Once(TEXT("setapak kampung")))
		{
			Say({TEXT("K Kincirnya masih kedengeran."), TEXT("D Biarin. Jadi tahu pulangnya ke mana."), TEXT("D?Kir. Kok tumben pulang?"), TEXT("K~Dapat cuti."), TEXT("D?Tiga tahun baru dapat?"), TEXT("K~...Awas, Dam. Di depan becek.")});
		}
		else if (bCreek && Once(TEXT("setapak kampung parit")))
		{
			// Air dari kincir yang mereka betulkan sudah lebih dulu lewat sini.
			Say({TEXT("D?Parit ini biasanya kering, deh."), TEXT("K Kan kincirnya udah muter lagi."), TEXT("D~Deras juga, ya.")});
		}
		else if (bTrunk && Once(TEXT("setapak kampung gerbang")))
		{
			Say({TEXT("K+Bau bawang goreng! Ada yang masak!"), TEXT("D?Jam segini?")});
		}
		break;
	case ETrail::Home:
		if (Once(TEXT("setapak pulang")))
		{
			Say({TEXT("D Pelan-pelan. Tanahnya masih gembur."), TEXT("K Udah terang. Sejam setengah lagi jam delapan.")});
		}
		else if (bCreek && Once(TEXT("setapak pulang parit")))
		{
			Say({TEXT("K?Kok aku kayak kenal jalan ini."), TEXT("D Orang-orangan sawahnya kok pakai bajuku?")});
		}
		else if (bTrunk && Once(TEXT("setapak pulang pagar")))
		{
			Say({TEXT("K!Dam. Itu pagar kita."), TEXT("D?Masa?")});
		}
		break;
	}
}

FString FRdtStory::GetTrailObjective(bool bDamar) const
{
	if (!bDamar)
	{
		return TEXT("Temani Damar jalan");
	}
	return Trail == ETrail::Banyan ? TEXT("Jalan ke beringin di ujung setapak") : Trail == ETrail::Village ? TEXT("Jalan ke gerbang kampung") : TEXT("Turuni jalan setapaknya");
}

TPair<FString, FString> FRdtStory::GetTrailHow(bool bDamar) const
{
	return bDamar ? TPair<FString, FString>(TEXT("{Jalan}"), TEXT("ikuti jalannya, lompati paritnya")) : TPair<FString, FString>(TEXT("{Shift}"), TEXT("pegangan waktu Damar lompat"));
}

TOptional<FVector> FRdtStory::GetTrailGoal(bool bDamar) const
{
	const double X = House.Damar->GetActorLocation().X - ARdtTrail::At(Trail, FVector::ZeroVector).X;
	return bDamar ? TOptional<FVector>(ARdtTrail::At(Trail, ARdtTrail::Path(FMath::Min(X + 900.0, 3600.0))) + FVector(0.0, 0.0, 60.0)) : TOptional<FVector>();
}
