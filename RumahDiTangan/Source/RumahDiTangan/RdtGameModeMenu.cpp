// Panggung di belakang layar awal: judul, album bab, dan ruang tamu di balik halaman pengaturan.
#include "RdtGameMode.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/PointLight.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HouseCarried.h"
#include "HouseStateSubsystem.h"
#include "RdtCharacters.h"
#include "RdtMath.h"
#include "RdtScene.h"
#include "RdtSound.h"
#include "RumahDiTangan.h"

namespace
{
	/** Semua letak dalam cm rumah: X ke kanan muka rumah, Y keluar dari pintu depan, Z dari tanah. */
	struct FTitleLook
	{
		FVector Eye{-430.0, 980.0, 165.0}, Aim{-542.0, 250.0, 240.0};
		float Fov = 50.0f;
		/** Tengah jendela tempat Kirana bertumpu. */
		double Window = -430.0;
		FVector2D Damar{-585.0, 350.0};
		double DamarYaw = 40.0;
		float Lamp = 15000.0f;
		/** Setinggi apa pijakan Kirana di balik dinding. */
		double Lift = 82.0;
		/** Lensa besar: pohon di belakang kabur, rumahnya tampak seperti mainan. */
		float Sensor = 160.0f;
		/** Matahari hampir tenggelam: halaman mulai biru, dan ruang tamu jadi yang paling hangat. */
		FRdtAir Air{4.5, 60.0, 7.5f, 3700.0f, 3.6f, 0.013f, FLinearColor(0.8f, 0.5f, 0.42f), FLinearColor(0.96f, 1.0f, 1.08f), 0.95f};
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
		Glow->SetAttenuationRadius(900.0f);
		Glow->SetSourceRadius(14.0f);
		Glow->SetCastShadows(Index == 0);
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
	FRdtScene::Place(Damar, Ground.TransformPosition(FVector(Look.Damar, 0.0)), Front + Look.DamarYaw);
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
		AlbumLamps[Index]->SetActorLocation(Body.TransformPosition(Index ? FVector(Look.Window > 0.0 ? -300.0 : 300.0, 0.0, 240.0) : FVector(Look.Window + 40.0, 70.0, 262.0)));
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
	const FVector HerFace = Body.TransformPosition(Kirana->GetActorLocation() - UHouseStateSubsystem::InteriorOrigin);
	Damar->Watch = HerFace;
	Kirana->Watch = Body.InverseTransformPosition(HisFace) + UHouseStateSubsystem::InteriorOrigin;
	// Drama kecil yang berulang: saling lihat, sama-sama buang muka, lalu akur lagi.
	const double Turn = FMath::Fmod(AlbumTime, 27.0);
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
		(BackNow == EStand::Title ? Look.Air : AirNow).Apply(*GetWorld());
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
		const FVector From = Look.Eye + Breath + FVector(0.0, 240.0, 380.0) * Drop;
		Eye = Ground.TransformPosition(From);
		Aim = Ground.TransformPosition(Look.Aim + FVector(0.0, 0.0, 420.0 * Drop));
		const double Push = FMath::Square(FMath::Min(1.0, Dive * 2.0));
		const FVector Pane = House->Tilted->GetComponentTransform().TransformPosition(FVector(Look.Window, 262.0, 178.0));
		Aim = FMath::Lerp(Aim, Pane, FMath::SmoothStep(0.0, 0.5, Dive));
		Eye = FMath::Lerp(Eye, Pane, 0.72 * Push);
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
		Lens.DepthOfFieldSensorWidth = 36.0f;
		Lens.DepthOfFieldFstop = Room.Stop;
		Lens.DepthOfFieldFocalDistance = float(FVector::Dist(Eye, People[1]->GetActorLocation()));
	}
	FRotator View = (Aim - Eye).Rotation();
	if (const TOptional<double> Close = Autopilot ? Autopilot->GetCloseUp() : TOptional<double>())
	{
		const FVector Middle = Ground.TransformPosition(FVector(Look.Window, 262.0, 200.0));
		Eye = Middle + (Ground.GetUnitAxis(EAxis::Y)).RotateAngleAxis(*Close, FVector::UpVector) * 330.0;
		View = (Middle - Eye).Rotation();
		Fov = 52.0f;
	}
	AlbumCamera->GetCameraComponent()->SetFieldOfView(Fov);
	AlbumCamera->SetActorLocationAndRotation(Eye, View);
	if (Viewer->GetViewTarget() != AlbumCamera)
	{
		Viewer->SetViewTarget(AlbumCamera);
	}
}
