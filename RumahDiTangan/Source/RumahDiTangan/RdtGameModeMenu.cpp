// Panggung di belakang layar awal: judul, album bab, dan ruang tamu di balik halaman pengaturan.
#include "RdtGameMode.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/PointLight.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HouseCarried.h"
#include "HouseStateSubsystem.h"
#include "RdtCharacters.h"
#include "RdtFolk.h"
#include "RdtMath.h"
#include "RdtNight.h"
#include "RdtScene.h"
#include "RdtSound.h"
#include "RdtStory.h"
#include "RdtTitip.h"
#include "RumahDiTangan.h"

namespace
{
	/** Gambaran satu gamenya: Damar di tepi halaman menggendong rumah yang jendelanya menyala, dan pohon baikan di kejauhan. Cm dunia. */
	struct FTitleLook
	{
		FVector Damar{-6240.0, 150.0, 0.0};
		/** Rumahnya menghadap ke belakang Damar, jadi kameranya di belakang supaya jendelanya kelihatan. */
		double DamarYaw = 50.0;
		/** Kamera dan titik yang dilihatnya, terhadap kaki Damar. */
		FVector Eye{-392.0, -30.0, 118.0}, Aim{0.0, -62.0, 142.0};
		float Fov = 46.0f;
		/** Tengah jendela tempat Kirana bertumpu, cm rumah. */
		double Window = -430.0;
		/** Setinggi apa pijakan Kirana di balik dinding. */
		double Lift = 82.0;
		float Lamp = 900.0f;
		float Sensor = 60.0f;
		/** Jam cerita yang langitnya dipakai: fajar, lampu kampung masih menyala. */
		double Hour = 4.85;
	};
	const FTitleLook Look;

	/** Ruang tamu di balik pengaturan, dalam cm ruangan. */
	struct FRoomLook
	{
		FVector Eye{-100.0, 235.0, 122.0}, Aim{-330.0, -250.0, 118.0};
		float Fov = 58.0f, Stop = 1.4f;
		FVector Kirana{-148.0, -90.0, 0.0};
		double KiranaYaw = 92.0;
	};
	const FRoomLook Room;
}

void ARdtGameMode::OpenAlbum()
{
	bAlbum = true;
	Page = 0;
	// Halaman pertama yang bisa dimainkan tetapi belum pernah selesai.
	while (Progress->CanPlay(Page + 1) && Progress->GetBest(Page) > 0.0f)
	{
		++Page;
	}
	AirNow = AirFrom = FRdtChapter::All()[Page].Air;
	SetShare(1.0);
	AlbumCamera = GetWorld()->SpawnActor<ACameraActor>();
	AlbumCamera->GetCameraComponent()->SetConstraintAspectRatio(false);
	AlbumCamera->GetCameraComponent()->SetFieldOfView(58.0f);
	AlbumSong = RdtAsset::Loop(GetWorld(), TEXT("lagu"));
	for (int32 Index = 0; Index < 2; ++Index)
	{
		APointLight* Lamp = GetWorld()->SpawnActor<APointLight>();
		UPointLightComponent* Glow = CastChecked<UPointLightComponent>(Lamp->GetLightComponent());
		Glow->SetMobility(EComponentMobility::Movable);
		Glow->SetLightColor(FLinearColor(1.0f, 0.80f, 0.55f));
		Glow->SetAttenuationRadius(260.0f);
		Glow->SetSourceRadius(6.0f);
		Glow->SetCastShadows(Index == 1);
		Glow->SetIntensity(0.0f);
		AlbumLamps.Add(Lamp);
	}
}

void ARdtGameMode::CloseAlbum()
{
	for (APointLight* Lamp : AlbumLamps)
	{
		if (Lamp)
		{
			Lamp->Destroy();
		}
	}
	AlbumLamps.Reset();
	const UHouseStateSubsystem* State = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	if (AHouseCarried* House = State->House.Get())
	{
		House->bAiring = false;
		if (bTitleSet)
		{
			// Rumahnya kembali sebesar semula di tempatnya, sebelum ceritanya mulai.
			bTitleSet = false;
			UHouseStateSubsystem* Free = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
			House->GoHome();
			Free->HouseSize = 1.0;
		}
	}
	for (ARdtCharacter* Person : {static_cast<ARdtCharacter*>(State->Damar.Get()), static_cast<ARdtCharacter*>(State->Kirana.Get())})
	{
		if (Person)
		{
			Person->Pose.Reset();
			Person->Watch.Reset();
			Person->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
		}
	}
}

void ARdtGameMode::TakeStand(EStand Next)
{
	const UHouseStateSubsystem* State = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	AHouseCarried* House = State->House.Get();
	ARdtCharacter* Damar = State->Damar.Get();
	ARdtCharacter* Kirana = State->Kirana.Get();
	const FTransform Ground(House->GetActorRotation(), FVector(FVector2D(House->GetActorLocation()), 0.0));
	const FVector Inner = UHouseStateSubsystem::InteriorOrigin;
	const double Front = House->GetActorRotation().Yaw;
	BackNow = Next;
	House->bAiring = Next == EStand::Title;
	GetWorld()->GetSubsystem<UHouseStateSubsystem>()->bLightsOn = true;
	for (ARdtCharacter* Person : {Damar, Kirana})
	{
		Person->Pose.Reset();
		Person->Watch.Reset();
		Person->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	}
	Damar->PartnerSide = -1;
	Kirana->PartnerSide = 1;
	if (Next == EStand::Album)
	{
		FRdtScene::Place(Damar, Ground.TransformPosition(FVector(-262.0, 1180.0, 0.0)), Front + 90.0);
		FRdtScene::Place(Kirana, Ground.TransformPosition(FVector(212.0, 1290.0, 0.0)), Front + 90.0);
		return;
	}
	FRdtScene::Place(Damar, Look.Damar, Look.DamarYaw);
	if (!bTitleSet)
	{
		bTitleSet = true;
		UHouseStateSubsystem* Free = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
		Free->HouseSize = UHouseStateSubsystem::HouseScale;
		House->AttachToCarrier(Damar, true);
		ARdtNight::Build(GetWorld())->ShowRoof(false);
		ARdtNight::Find(GetWorld())->ShowTree();
	}
	if (Next == EStand::Title)
	{
		// Ia berdiri di atas sesuatu di balik dinding. Dari luar yang kelihatan cuma badan atasnya.
		Kirana->GetCharacterMovement()->StopMovementImmediately();
		Kirana->GetCharacterMovement()->SetMovementMode(MOVE_None);
		Kirana->SetActorLocationAndRotation(Inner + FVector(Look.Window, 214.0, Look.Lift + 96.0), FRotator(0.0, 90.0, 0.0), false, nullptr, ETeleportType::TeleportPhysics);
	}
	else
	{
		FRdtScene::Place(Kirana, Inner + Room.Kirana, Room.KiranaYaw);
	}
	const FTransform Body = House->Tilted->GetComponentTransform();
	for (int32 Index = 0; Index < AlbumLamps.Num(); ++Index)
	{
		// Satu cahaya jendela yang jatuh ke bahu Damar, satu lagi pantulan lembut dari depan supaya wajahnya tidak gelap.
		AlbumLamps[Index]->SetActorLocation(Index ? Look.Damar + FVector(-170.0, 130.0, 170.0) : Body.TransformPosition(FVector(Look.Window + 260.0, 20.0, 230.0)));
	}
}

void ARdtGameMode::PoseTitle()
{
	const UHouseStateSubsystem* State = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const AHouseCarried* House = State->House.Get();
	ARdtCharacter* Damar = State->Damar.Get();
	ARdtCharacter* Kirana = State->Kirana.Get();
	const FTransform Body = House->Tilted->GetComponentTransform();
	// Kirana ada di ruangan yang sesungguhnya, jadi arah pandangnya dihitung di sana. Yang tampak di jendela adalah kembarannya.
	const FVector HisFace = Damar->GetActorLocation() + FVector(0.0, 0.0, 50.0);
	const double Turn = FMath::Fmod(AlbumTime, 27.0);
	// Damar memandangi jalan yang harus ditempuh, dan sesekali melirik ke jendela di atasnya.
	Damar->Watch = Damar->GetActorLocation() + (Turn > 13.0 && Turn < 20.0 ? FVector(20500.0, 8200.0, 900.0) : FVector(-130.0, 260.0, 60.0));
	Kirana->Watch = Body.InverseTransformPosition(HisFace) + UHouseStateSubsystem::InteriorOrigin;
	// Drama kecil yang berulang: saling lihat, sama-sama buang muka, lalu akur lagi.
	Damar->Pose.Reset();
	Kirana->Pose.Reset();
	if (Turn > 8.0 && Turn < 13.5)
	{
		Damar->Pose = EPose::Ngambek;
	}
	else if (Turn > 18.0 && Turn < 21.0)
	{
		Damar->Pose = EPose::Peace;
	}
	if (Turn > 9.0 && Turn < 15.0)
	{
		// Pura-pura melihat ke arah lain.
		Kirana->Watch = Kirana->GetActorLocation() + FVector(190.0, 210.0, 70.0);
	}
	if (Turn > 19.0 && Turn < 22.5)
	{
		Kirana->Pose = EPose::Peace;
	}
}

void ARdtGameMode::ShowPoses(double Time, FVector& Eye, FRotator& View)
{
	// Uji rupa: Damar, Kirana, lalu ketiga warga memperagakan semua gayanya bergantian, dilihat dari kiri sampai kanan.
	constexpr double Each = 5.0;
	constexpr int32 Mine = int32(EPose::Count) + 1;
	const UHouseStateSubsystem* State = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	ARdtCharacter* People[] = {State->Damar.Get(), State->Kirana.Get()};
	const int32 Turn = FMath::FloorToInt32(Time / Each);
	const double Round = FMath::Lerp(-68.0, 68.0, FMath::Clamp((FMath::Fmod(Time, Each) - 1.0) / 3.4, 0.0, 1.0));
	FVector Middle = Look.Damar + FVector(0.0, 0.0, 104.0), Front = People[0]->GetActorForwardVector();
	double Far = 330.0;
	if (Turn < 2 * Mine)
	{
		const int32 Which = Turn % Mine;
		ARdtCharacter* Model = People[Turn / Mine];
		Model->Pose = Which == 0 ? TOptional<EPose>() : EPose(Which - 1);
		if (Turn >= Mine)
		{
			Model->Watch.Reset();
			Front = Model->GetActorForwardVector();
			Middle = Model->GetActorLocation() + FVector(0.0, 0.0, 2.0);
			Far = 250.0;
		}
	}
	else
	{
		const TCHAR Names[] = {TEXT('M'), TEXT('U'), TEXT('R')};
		const FVector Side = FVector::CrossProduct(FVector::UpVector, Front);
		for (int32 Index = 0; Index < 3; ++Index)
		{
			FFolkWish Wish;
			Wish.Spot = Look.Damar + Front * 40.0 + Side * (Index - 1) * 125.0;
			Wish.Yaw = Front.Rotation().Yaw;
			Wish.Pose = EFolkPose((Turn - 2 * Mine) % (int32(EFolkPose::Spool) + 1));
			Wish.Look = Wish.Spot + Front * 400.0 + FVector(0.0, 0.0, 130.0);
			ARdtFolk* Person = ARdtFolk::Find(GetWorld(), Names[Index]);
			Person = Person ? Person : ARdtFolk::Add(GetWorld(), Names[Index], Wish);
			Person->Wish = Wish;
			Person->SetActorHiddenInGame(false);
		}
		for (ARdtTitip* Keeper : TActorRange<ARdtTitip>(GetWorld()))
		{
			Keeper->SetActorTickEnabled(false);
		}
		People[0]->SetActorHiddenInGame(true);
		const_cast<AHouseCarried*>(State->House.Get())->SetActorHiddenInGame(true);
		Middle = Look.Damar + Front * 40.0 + FVector(0.0, 0.0, 88.0);
		Far = 430.0;
	}
	Eye = Middle + Front.RotateAngleAxis(Round, FVector::UpVector) * Far + FVector(0.0, 0.0, 12.0);
	View = (Middle - Eye).Rotation();
	AlbumCamera->GetCameraComponent()->PostProcessSettings.DepthOfFieldFstop = 32.0f;
	if (AlbumLamps.Num() > 0)
	{
		AlbumLamps[0]->SetActorLocation(Eye + FVector(0.0, 0.0, 70.0));
		AlbumLamps[0]->GetLightComponent()->SetIntensity(Look.Lamp * 1.4f);
	}
}

void ARdtGameMode::TickAlbum(float DeltaTime)
{
	AlbumTime += DeltaTime;
	PageTime += DeltaTime;
	if (AlbumSong.IsValid())
	{
		AlbumSong->SetVolumeMultiplier(FMath::Clamp(float(AlbumTime) * 0.3f, 0.001f, 0.72f) * FMath::Max(0.002f, RdtAsset::MusicVolume));
	}
	const UHouseStateSubsystem* State = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	APlayerController* Viewer = GetGameInstance()->GetFirstLocalPlayerController(GetWorld());
	const AHouseCarried* House = State->House.Get();
	ARdtCharacter* People[] = {State->Damar.Get(), State->Kirana.Get()};
	if (!House || !People[0] || !People[1] || !Viewer)
	{
		return;
	}
	if (!Homes[0].IsSet())
	{
		for (int32 Who = 0; Who < 2; ++Who)
		{
			Homes[Who] = People[Who]->GetActorTransform();
		}
	}
	// Membuka pengaturan: kamera terbang ke jendela tempat Kirana berdiri, menembusnya, lalu mendarat di ruang tamu. Kembali berarti keluar lagi.
	Dive = FMath::FInterpConstantTo(Dive, Menu->IsInside() ? 1.0 : 0.0, double(DeltaTime), 2.1);
	// Judul dan album memakai panggung yang berbeda. Layarnya berkedip gelap sebentar, dan di saat itu semuanya berpindah.
	BackNext = Dive >= 0.5 ? EStand::Room : Menu->IsOpen() ? EStand::Title : EStand::Album;
	const bool bCut = BackNow == EStand::None || BackNext == EStand::Room || BackNow == EStand::Room;
	const bool bMoves = BackNext != BackNow && !bCut;
	Dimmed = FMath::FInterpConstantTo(Dimmed, bMoves ? 1.0 : 0.0, double(DeltaTime), 5.0);
	const bool bFresh = BackNext != BackNow && (bCut || Dimmed > 0.99);
	if (bFresh)
	{
		TakeStand(BackNext);
	}
	// Cahaya halaman lama melebur ke halaman baru. Judulnya punya cahaya sendiri.
	if (const double Alpha = FMath::SmoothStep(0.0, 0.9, PageTime); PageTime < 1.2 || bFresh)
	{
		AirNow = FRdtAir::Mix(AirFrom, FRdtChapter::All()[Page].Air, Alpha);
		(BackNow == EStand::Title ? FRdtStory::AirAt(Look.Hour) : AirNow).Apply(*GetWorld());
	}
	for (int32 Index = 0; Index < AlbumLamps.Num(); ++Index)
	{
		// Nyalanya sedikit bergoyang, seperti lampu minyak.
		const float Flicker = 1.0f + 0.03f * float(FMath::Sin(AlbumTime * 7.3) + 0.6 * FMath::Sin(AlbumTime * 12.1 + 1.0));
		AlbumLamps[Index]->GetLightComponent()->SetIntensity(BackNow == EStand::Title ? Look.Lamp * (Index ? 0.5f : Flicker) : 0.0f);
	}
	if (BackNow == EStand::Title)
	{
		PoseTitle();
	}

	const FTransform Ground(House->GetActorRotation(), FVector(FVector2D(House->GetActorLocation()), 0.0));
	// Kamera turun dari langit saat game dibuka, lalu cuma bernapas pelan.
	const double Drop = 1.0 - FMath::SmoothStep(0.0, 4.2, AlbumTime);
	const FVector Breath(9.0 * FMath::Sin(AlbumTime * 0.21), 0.0, 5.0 * FMath::Sin(AlbumTime * 0.17));
	FVector Eye, Aim;
	float Fov = 58.0f;
	FPostProcessSettings& Lens = AlbumCamera->GetCameraComponent()->PostProcessSettings;
	Lens.bOverride_DepthOfFieldFstop = Lens.bOverride_DepthOfFieldFocalDistance = Lens.bOverride_DepthOfFieldSensorWidth = BackNow != EStand::Album;
	if (BackNow == EStand::Album)
	{
		Eye = Ground.TransformPosition(FVector(0.0, 1780.0, 265.0) + Breath * 2.0);
		Aim = Ground.TransformPosition(FVector(0.0, 0.0, -60.0));
	}
	else if (BackNow == EStand::Title)
	{
		Eye = Look.Damar + Look.Eye + Breath * 0.4 + FVector(-120.0, 0.0, 60.0) * Drop;
		Aim = Look.Damar + Look.Aim + FVector(0.0, 0.0, 190.0 * Drop);
		const double Push = FMath::Square(FMath::Min(1.0, Dive * 2.0));
		const FVector Pane = House->Tilted->GetComponentTransform().TransformPosition(FVector(Look.Window, 262.0, 178.0));
		Aim = FMath::Lerp(Aim, Pane, FMath::SmoothStep(0.0, 0.5, Dive));
		Eye = FMath::Lerp(Eye, Pane, 0.94 * Push);
		Fov = FMath::Lerp(Look.Fov, Look.Fov - 6.0f, float(Push));
		Lens.DepthOfFieldSensorWidth = Look.Sensor;
		Lens.DepthOfFieldFstop = 1.8f;
		Lens.DepthOfFieldFocalDistance = float(FVector::Dist(Eye, Pane));
	}
	else
	{
		const double Land = 1.0 - FMath::Square(1.0 - (Dive - 0.5) * 2.0);
		const FVector Inner = UHouseStateSubsystem::InteriorOrigin;
		Aim = Inner + Room.Aim;
		Eye = Inner + Room.Eye + Breath;
		Eye -= (Aim - Eye).GetSafeNormal() * 34.0 * (1.0 - Land);
		Fov = FMath::Lerp(Room.Fov + 10.0f, Room.Fov, float(Land));
		People[1]->Watch = Eye;
		// Sesekali bergaya, sesekali diam. Tidak pernah merentangkan tangan terus-terusan.
		const double Turn = FMath::Fmod(AlbumTime, 12.0);
		People[1]->Pose = Turn < 6.0 ? EPose::Peace : EPose::Keren;
		Lens.DepthOfFieldSensorWidth = 36.0f;
		Lens.DepthOfFieldFstop = Room.Stop;
		Lens.DepthOfFieldFocalDistance = float(FVector::Dist(Eye, People[1]->GetActorLocation()));
	}
	FRotator View = (Aim - Eye).Rotation();
	if (const TOptional<double> Close = Autopilot ? Autopilot->GetCloseUp() : TOptional<double>())
	{
		ShowPoses(*Close, Eye, View);
		Fov = 46.0f;
	}
	AlbumCamera->GetCameraComponent()->SetFieldOfView(Fov);
	AlbumCamera->SetActorLocationAndRotation(Eye, View);
	if (Viewer->GetViewTarget() != AlbumCamera)
	{
		Viewer->SetViewTarget(AlbumCamera);
	}
}
