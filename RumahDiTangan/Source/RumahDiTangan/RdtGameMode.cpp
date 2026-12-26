#include "RdtGameMode.h"
#include "RdtMath.h"
#include "GameFramework/WorldSettings.h"
#include "RdtBind.h"
#include "RdtPad.h"
#include "RdtPlayerController.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/AudioComponent.h"
#include "EngineUtils.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/GameUserSettings.h"
#include "AudioDevice.h"
#include "Kismet/KismetSystemLibrary.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerStart.h"
#include "HouseCarried.h"
#include "HouseKitchen.h"
#include "HouseStateSubsystem.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "RdtCharacters.h"
#include "RdtHUD.h"
#include "RdtPlaces.h"
#include "RdtPlayerController.h"
#include "RdtSound.h"
#include "RumahDiTangan.h"
#include "Framework/Application/SlateApplication.h"
#include "Widgets/SWindow.h"
#include "SlidingCabinet.h"

const FVector ARdtGameMode::KiranaStart(-210.0, 160.0, 130.0);
const FVector ARdtGameMode::SwitchLocation(585.0, -165.0, 120.0);

ARdtGameMode::ARdtGameMode()
{
	PrimaryActorTick.bCanEverTick = true;
	// Pemain otomatis tetap harus bisa menekan menu jeda.
	PrimaryActorTick.bTickEvenWhenPaused = true;
	PlayerControllerClass = ARdtPlayerController::StaticClass();
	HUDClass = ARdtHUD::StaticClass();
}

int32 ARdtGameMode::GetPlayerIndex(const AController* Controller)
{
	const APlayerController* Player = Cast<APlayerController>(Controller);
	return Player && Player->GetGameInstance() ? Player->GetGameInstance()->GetLocalPlayers().Find(Player->GetLocalPlayer()) : INDEX_NONE;
}

UClass* ARdtGameMode::GetDefaultPawnClassForController_Implementation(AController* InController)
{
	return GetPlayerIndex(InController) == 1 ? AKiranaCharacter::StaticClass() : ADamarCharacter::StaticClass();
}

AActor* ARdtGameMode::ChoosePlayerStart_Implementation(AController* Player)
{
	const FName Wanted = GetPlayerIndex(Player) == 1 ? TEXT("Dalam") : TEXT("Luar");
	for (APlayerStart* Start : TActorRange<APlayerStart>(GetWorld()))
	{
		if (Start->PlayerStartTag == Wanted)
		{
			return Start;
		}
	}
	return Super::ChoosePlayerStart_Implementation(Player);
}

void ARdtGameMode::BeginPlay()
{
	Super::BeginPlay();
	Menu = MakeUnique<FRdtMenu>(*this);

	if (GetGameInstance()->GetNumLocalPlayers() < 2)
	{
		UGameplayStatics::CreatePlayer(this, -1, true);
	}

	FString Scenario;
	if (FParse::Value(FCommandLine::Get(), TEXT("RdtAuto="), Scenario))
	{
		Autopilot = MakeUnique<FRdtAutopilot>(*this, Scenario);
	}
	RdtAsset::Warm(Sounds);

	const FString Slot = Autopilot ? TEXT("RumahDiTanganUji") : TEXT("RumahDiTangan");
	if (Autopilot)
	{
		UGameplayStatics::DeleteGameInSlot(Slot, 0);
	}
	Progress = URdtProgress::Load(Slot);
	if (Autopilot)
	{
		// Uji otomatis selalu mulai dari tombol bawaan, atau dari susunan yang sengaja diacak semuanya.
		Progress->Keys.Reset();
		if (FParse::Param(FCommandLine::Get(), TEXT("RdtTombolLain")))
		{
			Progress->Keys = RdtBind::Scramble();
		}
	}
	ApplySettings();
	if (!Autopilot && Progress->Window > 0 && IsFullscreen() != (Progress->Window == 2))
	{
		ToggleFullscreen();
	}
	// Mengulang bab memuat level lagi dengan nomor babnya. Tanpa nomor berarti baru dibuka, jadi mulai dari album.
	const FString Wanted = UGameplayStatics::ParseOption(OptionsString, TEXT("Bab"));
	if (Wanted.IsEmpty() && (Autopilot ? Autopilot->OpensAlbum() : !FParse::Param(FCommandLine::Get(), TEXT("RdtLewati"))))
	{
		OpenAlbum();
		if (!Autopilot || !Autopilot->SkipsTitle())
		{
			Menu->Open(EMenu::Title);
		}
		else
		{
			TitleView = 0.0;
		}
	}
	else
	{
		// Bagian terakhir yang dicapai, supaya mengulang tidak kembali ke awal bab.
		FString Part = UGameplayStatics::ParseOption(OptionsString, TEXT("Bagian"));
		if (Part.IsEmpty())
		{
			FParse::Value(FCommandLine::Get(), TEXT("RdtMulai="), Part);
		}
		if (Autopilot && !Autopilot->GetStart().IsEmpty())
		{
			Part = Autopilot->GetStart();
		}
		StartChapter(!Wanted.IsEmpty() ? FCString::Atoi(*Wanted) : Autopilot ? (Autopilot->PlaysIntro() ? 0 : 1) : FRdtPart::Find(Part).Chapter, FRdtPart::Find(Part).Beat);
	}
}

void ARdtGameMode::SetShare(double Share, bool bWipe)
{
	// Ukuran layar tidak boleh dianimasikan: layar Kirana yang hanya puluhan piksel lebarnya membuat GPU macet di peta bayangan.
	// Yang bergerak hanya kain di atasnya, digambar oleh ARdtHUD.
	ShareNow = Share;
	Curtain = bWipe ? 0.0 : 1.0;
	ApplyShare();
}

void ARdtGameMode::ApplyShare() const
{
	UGameViewportClient* Viewport = GetWorld()->GetGameViewport();
	if (!Viewport)
	{
		return;
	}
	Viewport->SetForceDisableSplitscreen(ShareNow > 0.999);
	TArray<FPerPlayerSplitscreenData>& Data = Viewport->SplitscreenInfo[ESplitScreenType::TwoPlayer_Vertical].PlayerData;
	Data[0].OriginX = 0.0f;
	Data[0].SizeX = Data[1].OriginX = float(ShareNow);
	Data[1].SizeX = float(1.0 - ShareNow);
}

void ARdtGameMode::SetPaused(bool bPause)
{
	if (bPause == Menu->IsOpen() || bAlbum || (bPause && bFinished))
	{
		return;
	}
	if (bPause)
	{
		Menu->Open(EMenu::Pause);
	}
	else
	{
		Menu->Close();
	}
	UGameplayStatics::SetGamePaused(this, bPause);
	RdtAsset::Play(GetWorld(), TEXT("ui_buka"), 0.6f, bPause ? 1.0f : 0.85f);
}

void ARdtGameMode::Continue()
{
	const FRdtPart& Part = FRdtPart::Find(Progress->Part);
	Menu->Close();
	StartChapter(Part.Chapter, Part.Beat);
}

void ARdtGameMode::StartFresh()
{
	Menu->Close();
	StartChapter(0);
}

void ARdtGameMode::Quit()
{
	UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false);
}

void ARdtGameMode::ApplySettings()
{
	if (FAudioDeviceHandle Device = GetWorld()->GetAudioDevice())
	{
		Device->SetTransientPrimaryVolume(Progress->Volume / 10.0f);
	}
	RdtAsset::MusicVolume = Progress->Music / 10.0f;
	ARdtPlayerController::LookScale = Progress->LookSpeed / 5.0f;
	AKiranaCharacter::CameraFollow = Progress->bFollow ? 0.3f : 0.0f;
	FRdtQuality::SetMode(Progress->Quality);
	RdtPad::bSwapped = Progress->bSwapPads;
	RdtPad::bRumble = Progress->bRumble;
	RdtKeys::MouseFor = Progress->MouseFor;
	RdtBind::Load(Progress->Keys);
	ARdtPlayerController::LookRise = Progress->bInvert ? -1.0f : 1.0f;
	if (GEngine && FApp::CanEverRender())
	{
		GEngine->DisplayGamma = 2.2f + 0.09f * (Progress->Bright - 5);
		// Uji otomatis memakai langkah waktunya sendiri.
		if (!Autopilot)
		{
			constexpr float Caps[] = {0.0f, 30.0f, 60.0f, 120.0f};
			GEngine->SetMaxFPS(Caps[FMath::Clamp(Progress->FrameCap, 0, 3)]);
		}
	}
	Progress->Store();
}

bool ARdtGameMode::IsFullscreen() const
{
	const UGameViewportClient* Viewport = GetWorld()->GetGameViewport();
	return Viewport && Viewport->Viewport && Viewport->IsFullScreenViewport();
}

void ARdtGameMode::FitWindow()
{
	UGameUserSettings* Screen = GEngine ? GEngine->GetGameUserSettings() : nullptr;
	UGameViewportClient* Viewport = GetWorld()->GetGameViewport();
	const TSharedPtr<SWindow> Window = Viewport ? Viewport->GetWindow() : nullptr;
	if (!Screen || !Window || !FSlateApplication::IsInitialized() || Window->GetWindowMode() != EWindowMode::Windowed || Window->IsWindowMaximized() || Window->IsWindowMinimized())
	{
		return;
	}
	FVector2D Size;
	Viewport->GetViewportSize(Size);
	const FSlateRect Work = FSlateApplication::Get().GetWorkArea(Window->GetRectInScreen());
	const FVector2D Room(Work.Right - Work.Left, Work.Bottom - Work.Top);
	const double Title = 40.0 * Window->GetDPIScaleFactor();
	if (Size.X < 1.0 || Room.X < 320.0)
	{
		return;
	}
	if (Size.X > Room.X || Size.Y + Title > Room.Y)
	{
		const double Fit = 0.94 * FMath::Min(Room.X / Size.X, (Room.Y - Title) / Size.Y);
		const FIntPoint Small(FMath::FloorToInt32(Size.X * Fit), FMath::FloorToInt32(Size.Y * Fit));
		Screen->SetFullscreenMode(EWindowMode::Windowed);
		Screen->SetScreenResolution(Small);
		Screen->ApplyResolutionSettings(false);
		Window->MoveWindowTo(FVector2D(Work.Left + (Room.X - Small.X) * 0.5, Work.Top + FMath::Max(0.0, (Room.Y - Title - Small.Y) * 0.5)));
		UE_LOG(LogRdt, Display, TEXT("RDT_JENDELA|%.0fx%.0f tidak muat di %.0fx%.0f, jadi %dx%d"), Size.X, Size.Y, Room.X, Room.Y, Small.X, Small.Y);
	}
}

void ARdtGameMode::ToggleFullscreen()
{
	UGameUserSettings* Screen = GEngine ? GEngine->GetGameUserSettings() : nullptr;
	if (!Screen || !GetWorld()->GetGameViewport())
	{
		return;
	}
	const bool bFull = !IsFullscreen();
	const FIntPoint Desktop = Screen->GetDesktopResolution();
	Screen->SetFullscreenMode(bFull ? EWindowMode::WindowedFullscreen : EWindowMode::Windowed);
	Screen->SetScreenResolution(bFull ? Desktop : FIntPoint(Desktop.X * 4 / 5, Desktop.Y * 4 / 5));
	Screen->ApplyResolutionSettings(false);
	FitTries = 0;
	Progress->Window = bFull ? 2 : 1;
	Progress->Store();
}

void ARdtGameMode::PlayScene(const TCHAR* Name, TArray<FRdtShot>&& Shots, TFunction<void()>&& Done)
{
	if (Shots.Num() == 0)
	{
		Done();
		return;
	}
	UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	House->Tilt = FVector2D::ZeroVector;
	House->bPeeking = false;
	Freeze(0.0);
	for (const bool bDamar : {true, false})
	{
		// Adegan tidak menunggu yang sedang celaka: ia langsung ditolong.
		ARdtCharacter* Person = bDamar ? static_cast<ARdtCharacter*>(House->Damar.Get()) : House->Kirana.Get();
		if (Person && Person->GetOut() != EOut::None)
		{
			if (Person->GetOut() == EOut::Pit || Person->GetOut() == EOut::River)
			{
				Rescue(bDamar);
			}
			Person->Recover();
		}
	}
	Scene.Reset();
	Scene = MakeUnique<FRdtScene>(*this, Name, MoveTemp(Shots), MoveTemp(Done));
	if (Autopilot && Autopilot->SkipsScenes())
	{
		Scene->Skip();
	}
}

void ARdtGameMode::NotePart(const FString& Name) const
{
	UE_LOG(LogRdt, Display, TEXT("RDT_BAGIAN|%s|%.1f"), *Name, Elapsed);
	const FString File = FPaths::ProjectSavedDir() / TEXT("UjiMiring/bagian.csv");
	const FString Text = (FPaths::FileExists(File) ? FString() : FString(TEXT("tanggal,bagian,mulai_detik,otomatis\n")))
		+ FString::Printf(TEXT("%s,%s,%.1f,%d\n"), *FDateTime::Now().ToIso8601(), *Name, Elapsed, Autopilot ? 1 : 0);
	FFileHelper::SaveStringToFile(Text, *File, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM, &IFileManager::Get(), FILEWRITE_Append);
}

void ARdtGameMode::ReachPart(EStoryBeat Beat)
{
	const FRdtPart* Part = FRdtPart::At(Beat);
	if (!Part || LastPart == Part->Key)
	{
		return;
	}
	LastPart = Part->Key;
	NotePart(LastPart);
	if (Progress->Part != Part->Key)
	{
		Progress->Part = Part->Key;
		Progress->Store();
	}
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
}

void ARdtGameMode::TickAlbum(float DeltaTime)
{
	AlbumTime += DeltaTime;
	PageTime += DeltaTime;
	if (AlbumSong.IsValid())
	{
		AlbumSong->SetVolumeMultiplier(FMath::Clamp(float(AlbumTime) * 0.3f, 0.001f, 0.72f) * FMath::Max(0.002f, RdtAsset::MusicVolume));
	}
	// Cahaya halaman lama melebur ke halaman baru.
	if (const double Alpha = FMath::SmoothStep(0.0, 0.9, PageTime); PageTime < 1.2)
	{
		AirNow = FRdtAir::Mix(AirFrom, FRdtChapter::All()[Page].Air, Alpha);
		AirNow.Apply(*GetWorld());
	}

	const UHouseStateSubsystem* State = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	APlayerController* Viewer = GetGameInstance()->GetFirstLocalPlayerController(GetWorld());
	const AHouseCarried* House = State->House.Get();
	ARdtCharacter* People[] = {State->Damar.Get(), State->Kirana.Get()};
	if (!House || !People[0] || !People[1] || !Viewer)
	{
		return;
	}
	// Di menu keduanya berdiri berdekatan di kanan layar. Di album mereka mengapit halamannya, rumahnya di belakang.
	constexpr double Far = 1780.0;
	const FVector Home = House->GetActorLocation();
	if (!Homes[0].IsSet())
	{
		AlbumWay = (People[0]->GetActorLocation() - Home).GetSafeNormal2D();
		for (int32 Who = 0; Who < 2; ++Who)
		{
			Homes[Who] = People[Who]->GetActorTransform();
		}
	}
	const bool bTitle = Menu->IsOpen();
	const FVector Side = FVector::CrossProduct(FVector::UpVector, -AlbumWay);
	for (int32 Who = 0; Who < 2; ++Who)
	{
		const FVector Spot = bTitle ? Home + AlbumWay * (Far - (Who ? 800.0 : 860.0)) + Side * (Who ? 125.0 : -5.0)
			: Home + AlbumWay * (Far - (Who ? 490.0 : 600.0)) + Side * (Who ? 212.0 : -262.0);
		if (AlbumTime <= DeltaTime * 1.5)
		{
			FRdtScene::Place(People[Who], Spot, AlbumWay.Rotation().Yaw);
		}
		People[Who]->PartnerSide = Who ? 1 : -1;
		if (!FRdtScene::Walk(People[Who], Spot, 0.8))
		{
			People[Who]->Pose.Reset();
			continue;
		}
		FRdtScene::Face(People[Who], People[Who]->GetActorLocation() + AlbumWay * 200.0 - Side * (bTitle ? 0.0 : Who ? 70.0 : -70.0));
		// Drama kecil yang berulang di menu: ngambek, lalu akur lagi, lalu bergaya.
		const double Turn = FMath::Fmod(AlbumTime, 24.0);
		People[Who]->Pose.Reset();
		if (bTitle && Turn > 6.0 && Turn < 10.5)
		{
			People[Who]->Pose = EPose::Ngambek;
		}
		else if (bTitle && Turn > 12.0 && Turn < 16.5)
		{
			People[Who]->Pose = EPose::Rangkul;
		}
		else if (bTitle && Turn > 19.0 && Turn < 22.0)
		{
			People[Who]->Pose = Who ? EPose::Heboh : EPose::Keren;
		}
	}
	TitleView = RdtMath::Ease(TitleView, bTitle ? 1.0 : 0.0, double(DeltaTime), 2.6);
	// Kamera turun dari langit saat game dibuka.
	const double Drop = 1.0 - FMath::SmoothStep(0.0, 4.2, AlbumTime);
	const FVector Way = AlbumWay.RotateAngleAxis(2.2 * FMath::Sin(AlbumTime * 0.21), FVector::UpVector);
	const FVector From = Home + Way * (Far + 260.0 * Drop) + FVector(0.0, 0.0, 205.0 + 14.0 * FMath::Sin(AlbumTime * 0.17) + 420.0 * Drop);
	FRotator View = (Home + FVector(0.0, 0.0, 42.0) - From).Rotation();
	View.Yaw -= 12.5 * TitleView;
	View.Pitch += 24.0 * Drop;
	// Membuka pengaturan: kamera terbang ke jendela depan, menembusnya, lalu mendarat di ruang tamu. Kembali berarti keluar lagi.
	Dive = FMath::FInterpConstantTo(Dive, Menu->IsInside() ? 1.0 : 0.0, double(DeltaTime), 2.1);
	FVector Eye = From;
	float Fov = 58.0f;
	FPostProcessSettings& Look = AlbumCamera->GetCameraComponent()->PostProcessSettings;
	Look.bOverride_DepthOfFieldFstop = Look.bOverride_DepthOfFieldFocalDistance = Look.bOverride_DepthOfFieldSensorWidth = Dive >= 0.5;
	if (Dive < 0.5)
	{
		const double Push = FMath::Square(Dive * 2.0);
		const FTransform Small = House->Tilted->GetComponentTransform();
		const FVector A = Small.TransformPosition(FVector(-14.5, 13.1, 8.7)), B = Small.TransformPosition(FVector(-14.5, -13.1, 8.7));
		const FVector Pane = FVector::DistSquared(A, From) < FVector::DistSquared(B, From) ? A : B;
		Eye = FMath::Lerp(From, Pane, 0.8 * Push);
		View = FMath::Lerp(View, View + ((Pane - From).Rotation() - View).GetNormalized(), FMath::SmoothStep(0.0, 0.5, Dive));
		Fov = FMath::Lerp(58.0f, 48.0f, float(Push));
	}
	else
	{
		const double Land = 1.0 - FMath::Square(1.0 - (Dive - 0.5) * 2.0);
		const FVector Room = UHouseStateSubsystem::InteriorOrigin;
		const FVector Seat = Room + FVector(70.0 + 10.0 * FMath::Sin(AlbumTime * 0.16), 216.0, 168.0), Aim = Room + FVector(-190.0, -250.0, 128.0);
		View = (Aim - Seat).Rotation();
		Eye = Seat - View.Vector() * 34.0 * (1.0 - Land);
		Fov = FMath::Lerp(78.0f, 66.0f, float(Land));
		Look.DepthOfFieldSensorWidth = 36.0f;
		Look.DepthOfFieldFstop = 2.0f;
		Look.DepthOfFieldFocalDistance = 70.0f;
	}
	if (const TOptional<double> Close = Autopilot ? Autopilot->GetCloseUp() : TOptional<double>())
	{
		const FVector Middle = (People[0]->GetActorLocation() + People[1]->GetActorLocation()) * 0.5 - FVector(0.0, 0.0, 14.0);
		Eye = Middle + AlbumWay.RotateAngleAxis(*Close, FVector::UpVector) * 300.0 + FVector(0.0, 0.0, 40.0);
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

void ARdtGameMode::TurnPage(int32 Step)
{
	const int32 Next = FMath::Clamp(Page + Step, 0, FRdtChapter::All().Num() - 1);
	if (!bAlbum || Next == Page)
	{
		return;
	}
	Page = Next;
	PageTime = 0.0;
	AirFrom = AirNow;
	RdtAsset::Play(GetWorld(), TEXT("ui_buka"), 0.6f, FMath::FRandRange(0.94f, 1.06f));
}

bool ARdtGameMode::PlayPage()
{
	if (!bAlbum || !Progress->CanPlay(Page))
	{
		RefuseTime = GetWorld()->GetTimeSeconds();
		RdtAsset::Play(GetWorld(), TEXT("derit_halus0"), 0.5f, 1.3f);
		return false;
	}
	RdtAsset::Play(GetWorld(), TEXT("ui_tugas"), 0.6f);
	StartChapter(Page);
	return true;
}

void ARdtGameMode::StartChapter(int32 Index, EStoryBeat From)
{
	Chapter = FMath::Clamp(Index, 0, 1);
	if (bAlbum)
	{
		bAlbum = false;
		FRdtChapter::All()[Chapter].Air.Apply(*GetWorld());
		const UHouseStateSubsystem* State = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
		ARdtCharacter* People[] = {State->Damar.Get(), State->Kirana.Get()};
		for (int32 Who = 0; Who < 2; ++Who)
		{
			if (People[Who] && Homes[Who].IsSet())
			{
				People[Who]->Pose.Reset();
				People[Who]->GetCharacterMovement()->StopMovementImmediately();
				People[Who]->SetActorTransform(*Homes[Who], false, nullptr, ETeleportType::TeleportPhysics);
			}
		}
		if (AlbumSong.IsValid())
		{
			AlbumSong->FadeOut(1.0f, 0.0f);
		}
		for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
		{
			It->Get()->SetViewTarget(It->Get()->GetPawn());
			if (It->Get()->PlayerCameraManager)
			{
				It->Get()->PlayerCameraManager->StartCameraFade(1.0f, 0.0f, 0.8f, FLinearColor(0.03f, 0.015f, 0.01f));
			}
		}
	}
	SetShare(0.5);
	ChapterStart = Elapsed = 0.0;
	Story = MakeUnique<FRdtStory>(*this, Chapter > 0 ? From : EStoryBeat::Bertengkar);
}

void ARdtGameMode::ReachChapter(int32 Index)
{
	if (Index <= Chapter)
	{
		return;
	}
	if (Progress->Finish(Chapter, float(Elapsed - ChapterStart)))
	{
		Progress->Store();
	}
	Chapter = Index;
	ChapterStart = Elapsed;
}

void ARdtGameMode::ReturnToAlbum()
{
	UGameplayStatics::OpenLevel(this, FName(*UGameplayStatics::GetCurrentLevelName(this)));
}

int32 ARdtGameMode::GetCrashCount() const
{
	const ASlidingCabinet* Cabinet = GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Cabinet.Get();
	return Cabinet ? Cabinet->GetSim().CrashCount : 0;
}

void ARdtGameMode::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	// Beberapa kali saja: jendela yang sengaja dibesarkan pemain sesudah itu tidak diganggu.
	if (FitTries > 0 && !Autopilot && GetWorld()->GetRealTimeSeconds() > 0.3 * (4 - FitTries))
	{
		--FitTries;
		FitWindow();
	}

	// Frame yang tersendat saat memuat tidak menghabiskan kainnya sekaligus.
	Veil = FMath::Max(0.0, Veil - FMath::Min(0.05, double(DeltaTime)));
	if (GetWorld()->IsPaused())
	{
		if (Autopilot)
		{
			Autopilot->Tick(DeltaTime);
		}
		return;
	}
	if (FreezeLeft > 0.0)
	{
		// Dihitung dengan waktu sungguhan, bukan waktu permainan yang sedang melambat.
		FreezeLeft -= DeltaTime / FMath::Max(0.001, double(GetWorldSettings()->TimeDilation));
		if (FreezeLeft <= 0.0)
		{
			GetWorldSettings()->SetTimeDilation(1.0f);
		}
	}
	Curtain = FMath::Min(1.0, Curtain + DeltaTime / 0.9);
	for (const bool bDamar : {true, false})
	{
		// Stiknya lepas atau baterainya habis: permainan menunggu, dan papan ketik langsung bisa dipakai.
		if (RdtKeys::UsesPad(bDamar) && !RdtPad::IsConnected(RdtPad::PlayerFor(bDamar)))
		{
			RdtKeys::Note(bDamar, false);
			if (!Autopilot)
			{
				SetPaused(true);
			}
		}
	}
	if (bAlbum)
	{
		TickAlbum(DeltaTime);
		if (Autopilot)
		{
			Autopilot->Tick(DeltaTime);
		}
		return;
	}
	if (!bFinished)
	{
		Elapsed += DeltaTime;
		++Frames;
	}

	SinceCrash += DeltaTime;
	if (GetCrashCount() != LastCrashCount)
	{
		LastCrashCount = GetCrashCount();
		GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Jolt += FVector(6.0, 2.0, 0.0);
		SinceCrash = 0.0;
	}

	Quality.Tick(DeltaTime);
	// Adegan dan percakapannya baru mulai setelah kainnya dibuka, jadi tidak ada kalimat yang terlewat.
	if (Veil > 0.35)
	{
		if (Autopilot)
		{
			Autopilot->Tick(DeltaTime);
		}
		return;
	}
	if (Scene)
	{
		Story->Tick(DeltaTime);
		if (!Scene->Tick(DeltaTime))
		{
			// Adegannya dibongkar dulu, karena akhirnya boleh langsung membuka adegan lain.
			const TFunction<void()> Done = MoveTemp(Scene->Done);
			Scene.Reset();
			SetShare(0.5, ShareNow > 0.9);
			Story->Hush();
			Done();
		}
	}
	else if (Photo)
	{
		Photo->Tick(DeltaTime);
	}
	else
	{
		AskLeft = CanTakePhoto() ? FMath::Max(0.0, AskLeft - DeltaTime) : 0.0;
		CheckFall(DeltaTime);
		CheckRiver(DeltaTime);
		CheckStuck(DeltaTime);
		Story->Tick(DeltaTime);
	}

	if (Autopilot)
	{
		Autopilot->Tick(DeltaTime);
	}
}

void ARdtGameMode::Freeze(double Seconds, double Scale)
{
	if (Seconds <= 0.0)
	{
		if (FreezeLeft > 0.0)
		{
			FreezeLeft = 0.0;
			GetWorldSettings()->SetTimeDilation(1.0f);
		}
		return;
	}
	if (Progress && Progress->bFreeze && !Scene && !Photo && Seconds > FreezeLeft)
	{
		FreezeLeft = Seconds;
		GetWorldSettings()->SetTimeDilation(float(Scale));
	}
}

void ARdtGameMode::Rescue(bool bDamar)
{
	UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	if (bDamar)
	{
		ADamarCharacter* Damar = House->Damar.Get();
		Damar->GetCharacterMovement()->StopMovementImmediately();
		Damar->SetBase(static_cast<UPrimitiveComponent*>(nullptr));
		Damar->SetActorLocation(DamarStand.Get(House->Spring.bInside ? UHouseStateSubsystem::SpringOrigin + RdtSpring::Enter + FVector(0.0, 0.0, 99.0) : House->Beat == EStoryBeat::Titipan ? (Damar->GetActorLocation().X < -866.0 ? FVector(-1060.0, 10.0, 120.0) : FVector(1500.0, 0.0, 98.0)) : House->Beat == EStoryBeat::Kincir && House->Mend.bParked ? FVector(1340.0, -1500.0, RdtMend::Base + 100.0) : FVector(1500.0, 0.0, 98.0)), false, nullptr, ETeleportType::TeleportPhysics);
		return;
	}
	AKiranaCharacter* Kirana = House->Kirana.Get();
	Kirana->GetCharacterMovement()->StopMovementImmediately();
	if (House->bTiny)
	{
		Kirana->SetActorLocation(SafeStand, false, nullptr, ETeleportType::TeleportPhysics);
		return;
	}
	if (House->bCellar)
	{
		MoveToCellar(true);
		return;
	}
	if (House->bStairs)
	{
		if (const int32 Landing = House->Stairs.GetHighest(); Landing >= 0)
		{
			TakeRopeUp(Landing);
		}
		else
		{
			MoveToStairs(true);
		}
		return;
	}
	// Setelah menyeberang, kembali ke sisi dapur supaya tidak mengulang dari awal.
	const FVector Spot = House->Beat >= EStoryBeat::Tangga ? FVector(290.0, 60.0, 100.0) : KiranaStart;
	Kirana->SetActorLocation(House->bAttic ? UHouseStateSubsystem::AtticOrigin + RdtMend::HatchExit + FVector(0.0, 0.0, 100.0) : UHouseStateSubsystem::InteriorOrigin + Spot, false, nullptr, ETeleportType::TeleportPhysics);
}

void ARdtGameMode::CheckFall(float DeltaTime)
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	AKiranaCharacter* Kirana = House->Kirana.Get();
	if (!Kirana || (Kirana->GetOut() != EOut::None && Kirana->GetOut() != EOut::Pit))
	{
		return;
	}
	if (Kirana->GetOut() == EOut::Pit)
	{
		if (!Kirana->IsLeaping() && Kirana->IsHealed() && Kirana->GetShut() >= 1.0)
		{
			ThrowBack(*Kirana, 0.42, 90.0);
		}
		return;
	}
	if (House->bTiny)
	{
		RememberStand(*Kirana, DeltaTime);
	}
	if (House->bTiny ? House->GetKiranaFeet().Z < -60.0 : Kirana->GetActorLocation().Z < UHouseStateSubsystem::InteriorOrigin.Z - 150.0)
	{
		++FallCount;
		Kirana->GoOut(EOut::Pit);
	}
}

bool ARdtGameMode::IsNearSwitch(const FVector& From) const
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	return !House->bLightsOn && FVector::Dist2D(From, UHouseStateSubsystem::InteriorOrigin + SwitchLocation) < 120.0;
}

bool ARdtGameMode::IsNearSink(const FVector& From) const
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	return House->Handle.Phase == EHandlePhase::Held && FVector::Dist2D(From, UHouseStateSubsystem::InteriorOrigin + AHouseKitchen::SinkLocation) < 130.0;
}

void ARdtGameMode::EndPlay(const EEndPlayReason::Type Reason)
{
	// Selagi kedua tokohnya masih ada: penutup foto mengembalikan mereka ke tempat semula.
	Photo.Reset();
	Scene.Reset();
	Super::EndPlay(Reason);
}

void ARdtGameMode::RememberStand(const AKiranaCharacter& Kirana, float DeltaTime)
{
	const UPrimitiveComponent* Base = Cast<UPrimitiveComponent>(Kirana.GetMovementBaseObject());
	const FVector Feet = GetWorld()->GetSubsystem<UHouseStateSubsystem>()->GetKiranaFeet();
	// Hanya pijakan yang diam, dan cukup jauh dari bibir lubang.
	if (!Kirana.IsOnGround() || !Base || Base->Mobility == EComponentMobility::Movable || (Feet.X > -108.0 && Feet.X < 208.0) || Feet.Z < -1.0)
	{
		StandTime = 0.0;
		return;
	}
	if (SafeStand.IsZero())
	{
		SafeStand = NextStand = Kirana.GetActorLocation();
	}
	StandTime += DeltaTime;
	if (StandTime > 0.5)
	{
		StandTime = 0.0;
		SafeStand = NextStand;
		NextStand = Kirana.GetActorLocation();
	}
}

void ARdtGameMode::NoteEffort(const ARdtCharacter& Person, const FRdtInput& Input, double Dt)
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	if (EffortBeat != House->Beat)
	{
		TellEffort();
		Effort = FRdtEffort();
		EffortBeat = House->Beat;
	}
	const int32 Who = &Person == House->Damar.Get() ? 0 : 1;
	const bool bOut = Person.GetOut() != EOut::None;
	Effort.Shares[Who].Falls += bOut && !bWasOut[Who] ? 1 : 0;
	bWasOut[Who] = bOut;
	Effort.Note(Who, Input, Dt);
	if (Story)
	{
		Story->Lessons.Feed(Who == 0, Input, *House, Dt);
	}
}

void ARdtGameMode::TellEffort()
{
	if (Effort.Time > 3.0)
	{
		const FRdtPart* EffortPart = FRdtPart::At(EffortBeat);
		UE_LOG(LogRdt, Display, TEXT("RDT_SIBUK|%s|%s"), EffortPart ? EffortPart->Key : *FString::FromInt(int32(EffortBeat)), *Effort.Describe());
	}
}

bool ARdtGameMode::CanTakePhoto() const
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const AHouseCarried* Carried = House->House.Get();
	return !bAlbum && !bFinished && !Scene && Story && House->bCarried && Carried && House->Beat >= EStoryBeat::Jembatan && House->Beat != EStoryBeat::Bos && House->Beat != EStoryBeat::Selesai && House->Beat != EStoryBeat::Balon && (House->Beat != EStoryBeat::Titipan || (House->Titip.Where == ETitip::Rack && House->Titip.Mud < 0.0)) && !House->bCellar && !House->bStairs && !House->Soup.IsCooking()
		&& !House->IsWashedOut() && House->Memories.Toy == EToy::None && House->Damar->GetOut() == EOut::None && House->Kirana->GetOut() == EOut::None && !Story->IsStaging();
}

void ARdtGameMode::TogglePhoto()
{
	if (Photo)
	{
		Photo.Reset();
		SetShare(0.5);
	}
	else if (CanTakePhoto())
	{
		AskLeft = 0.0;
		GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Tilt = FVector2D::ZeroVector;
		GetWorld()->GetSubsystem<UHouseStateSubsystem>()->bPeeking = false;
		Photo = MakeUnique<FRdtPhoto>(*this);
		SetShare(1.0);
	}
}

void ARdtGameMode::AskPhoto(int32 Who)
{
	if (Photo)
	{
		TogglePhoto();
		return;
	}
	if (!CanTakePhoto())
	{
		return;
	}
	const bool bCancel = AskLeft > 0.0 && (Who < 0 || bAgreed[Who]);
	if (AskLeft <= 0.0 || bCancel)
	{
		bAgreed[0] = bAgreed[1] = false;
		AskLeft = bCancel ? 0.0 : AskLong;
		RdtAsset::Play(this, bCancel ? TEXT("ui_lanjut") : TEXT("ui_buka"), 0.6f, bCancel ? 0.7f : 1.15f);
	}
	if (bCancel || Who < 0)
	{
		return;
	}
	bAgreed[Who] = true;
	if (bAgreed[0] && bAgreed[1])
	{
		TogglePhoto();
	}
}

void ARdtGameMode::DamarInteract()
{
	UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	ADamarCharacter* Damar = House->Damar.Get();
	if (!Damar)
	{
		return;
	}
	if (IsAsking() && !bAgreed[0])
	{
		AskPhoto(0);
	}
	else if (Story && Story->Rummage(true))
	{
		return;
	}
	else if (Story && Story->LiftHouse())
	{
		return;
	}
	else if (House->Beat == EStoryBeat::Tangga)
	{
		DoStairAct(true);
	}
	else if (House->Beat == EStoryBeat::Kincir)
	{
		DoMendAct(true);
	}
	else if (House->Beat == EStoryBeat::Sumber)
	{
		DoSpringAct(true);
	}
	else if (House->Beat == EStoryBeat::Sup || House->Beat == EStoryBeat::Balon)
	{
		DoSoupAct(true);
	}
	else if (House->Beat == EStoryBeat::Bos)
	{
		House->Memories.bPet = true;
	}
	else if (House->Memories.Toy != EToy::None)
	{
		Damar->Mount(EToy::None);
	}
	else if (House->bTiny && House->Beat == EStoryBeat::Kecil && Damar->IsOnGround())
	{
		if (const EToy Toy = ARdtGarden::FindToy(Damar->GetActorLocation()); Toy != EToy::None)
		{
			Damar->Mount(Toy);
		}
		else if (FVector::Dist2D(Damar->GetActorLocation(), RdtGarden::Camera) < 130.0)
		{
			TogglePhoto();
		}
	}
}

TPair<FString, FString> ARdtGameMode::GetPrompt(bool bDamar) const
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FRdtMemories& M = House->Memories;
	const ADamarCharacter* Damar = House->Damar.Get();
	const AKiranaCharacter* Kirana = House->Kirana.Get();
	if (!Damar || !Kirana)
	{
		return {};
	}
	if (IsAsking() && !bAgreed[bDamar ? 0 : 1])
	{
		return {bDamar ? TEXT("P") : TEXT("E"), TEXT("ikut foto")};
	}
	if (TPair<FString, FString> Found = Story ? Story->GetNookPrompt(bDamar) : TPair<FString, FString>(); !Found.Key.IsEmpty())
	{
		return Found;
	}
	if (House->Beat == EStoryBeat::Angkat)
	{
		return bDamar && House->House.IsValid() && FVector::Dist2D(Damar->GetActorLocation(), House->House->GetActorLocation()) < UHouseStateSubsystem::LiftReach ? TPair<FString, FString>(TEXT("P"), TEXT("angkat")) : TPair<FString, FString>();
	}
	if (House->Beat == EStoryBeat::Tangga)
	{
		if (TPair<FString, FString> Found = GetStairPrompt(bDamar); !Found.Key.IsEmpty() || House->bStairs)
		{
			return Found;
		}
	}
	if (House->Beat == EStoryBeat::Kincir)
	{
		if (TPair<FString, FString> Found = GetMendPrompt(bDamar); !Found.Key.IsEmpty() || House->bAttic)
		{
			return Found;
		}
	}
	if (House->Beat == EStoryBeat::Sumber)
	{
		if (TPair<FString, FString> Found = GetSpringPrompt(bDamar); !Found.Key.IsEmpty())
		{
			return Found;
		}
	}
	if (House->Beat == EStoryBeat::Titipan)
	{
		return GetTitipPrompt(bDamar);
	}
	if (House->Beat == EStoryBeat::Sup || House->Beat == EStoryBeat::Balon)
	{
		return GetSoupPrompt(bDamar);
	}
	const FVector Feet = House->GetKiranaFeet();
	if (bDamar)
	{
		if (House->Beat == EStoryBeat::Bos)
		{
			return M.Oyen.CanPet(FVector2D(Damar->GetActorLocation())) ? TPair<FString, FString>(TEXT("P"), TEXT("elus Oyen")) : TPair<FString, FString>();
		}
		if (!House->bTiny || House->Beat != EStoryBeat::Kecil)
		{
			return {};
		}
		if (M.Toy != EToy::None)
		{
			return {TEXT("P"), TEXT("turun")};
		}
		switch (ARdtGarden::FindToy(Damar->GetActorLocation()))
		{
		case EToy::Swing: return {TEXT("P"), TEXT("naik ayunan")};
		case EToy::Well: return {TEXT("P"), TEXT("putar sumur")};
		case EToy::Bike: return {TEXT("P"), TEXT("naik sepeda Kakek")};
		default: break;
		}
		return FVector::Dist2D(Damar->GetActorLocation(), RdtGarden::Camera) < 130.0 ? TPair<FString, FString>(TEXT("P"), TEXT("ajak foto")) : TPair<FString, FString>();
	}
	if (House->IsWashedOut())
	{
		return {};
	}
	if (IsNearSink(Kirana->GetActorLocation()))
	{
		return {TEXT("E"), TEXT("pasang gagang")};
	}
	if (IsNearSwitch(Kirana->GetActorLocation()))
	{
		return {TEXT("E"), TEXT("nyalakan lampu")};
	}
	if (House->bTiny && House->Beat == EStoryBeat::Bos)
	{
		return M.Oyen.CanPoke(Feet) ? TPair<FString, FString>(TEXT("E"), TEXT("kelitiki!"))
			: M.Oyen.CanKick(Feet) ? TPair<FString, FString>(TEXT("E"), M.Oyen.IsBallAimed() ? TEXT("tendang!") : TEXT("belum segaris"))
			: TPair<FString, FString>();
	}
	if (House->bTiny && House->Beat == EStoryBeat::Kecil)
	{
		if (IsNearDrain())
		{
			return {TEXT("E"), TEXT("tutup lubangnya")};
		}
		if (FVector::Dist2D(Feet, RdtGiant::Booth) < 14.0 && Feet.Z < 20.0)
		{
			return {TEXT("E"), TEXT("ajak foto")};
		}
	}
	return {};
}

bool ARdtGameMode::IsNearDrain() const
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FVector Feet = House->GetKiranaFeet();
	return !House->Memories.Well.bPlugged && !House->Memories.Has(EMemory::Well) && Feet.Z < 25.0 && FVector::Dist2D(Feet, RdtGiant::Drain) < 20.0;
}

TOptional<FVector> ARdtGameMode::TryInteract(const FVector& From)
{
	if (IsAsking() && !bAgreed[1])
	{
		AskPhoto(1);
		return {};
	}
	if (const TOptional<FVector> Found = Story ? Story->Rummage(false) : TOptional<FVector>())
	{
		return Found;
	}
	UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	if (House->bTiny)
	{
		FRdtMemories& M = House->Memories;
		const FVector Feet = House->GetKiranaFeet();
		if (House->Beat == EStoryBeat::Bos)
		{
			M.bPoke = M.Oyen.CanPoke(Feet) || M.Oyen.CanKick(Feet);
			return M.bPoke ? House->GetRoomSpace().TransformPosition(M.Oyen.Mood == EOyen::Stuck ? M.Oyen.Paw + FVector(0.0, 0.0, 8.0) : M.Oyen.GetBall()) : TOptional<FVector>();
		}
		if (IsNearDrain())
		{
			M.Well.bPlugged = true;
			RdtAsset::Play(GetWorld(), TEXT("ptuih"), 0.6f, 0.7f);
			return House->GetRoomSpace().TransformPosition(RdtGiant::Drain);
		}
		if (GetPrompt(false).Value == TEXT("ajak foto"))
		{
			AskPhoto(1);
		}
		return {};
	}
	if (House->Beat == EStoryBeat::Sup || House->Beat == EStoryBeat::Balon)
	{
		return DoSoupAct(false);
	}
	if (FindStairAct(false) != EStairAct::None)
	{
		return DoStairAct(false);
	}
	if (FindSpringAct(false) != ESpringAct::None)
	{
		return DoSpringAct(false);
	}
	if (House->Beat == EStoryBeat::Titipan)
	{
		return DoTitipAct(false);
	}
	if (FindMendAct(false) != EMendAct::None)
	{
		return DoMendAct(false);
	}
	if (IsNearSink(From))
	{
		House->Handle.Phase = EHandlePhase::Installed;
		House->Water.bTapOpen = true;
		return UHouseStateSubsystem::InteriorOrigin + AHouseKitchen::SinkLocation + FVector(0.0, 0.0, 110.0);
	}
	if (IsNearSwitch(From))
	{
		House->bLightsOn = true;
		return UHouseStateSubsystem::InteriorOrigin + SwitchLocation;
	}
	return {};
}

void ARdtGameMode::FinishStory()
{
	if (!bFinished)
	{
		bFinished = true;
		SetShare(1.0);
		WriteRecord();
		NotePart(TEXT("tamat"));
		Progress->Finish(Chapter, float(Elapsed - ChapterStart));
		Progress->Part.Reset();
		Progress->Store();
	}
}

void ARdtGameMode::WriteRecord() const
{
	const FString File = FPaths::ProjectSavedDir() / TEXT("UjiMiring/catatan.csv");
	FString Text;
	if (!FPaths::FileExists(File))
	{
		Text = TEXT("tanggal,waktu_detik,jatuh,tabrakan,fps_rata,kamera_ikut_miring,otomatis\n");
	}
	Text += FString::Printf(TEXT("%s,%.1f,%d,%d,%.0f,%.1f,%d\n"), *FDateTime::Now().ToIso8601(), Elapsed, FallCount, GetCrashCount(),
		Frames / FMath::Max(Elapsed, 0.01), AKiranaCharacter::CameraFollow, Autopilot ? 1 : 0);
	FFileHelper::SaveStringToFile(Text, *File, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM, &IFileManager::Get(), FILEWRITE_Append);
}

void ARdtGameMode::Restart()
{
	const FString Key = bFinished ? (Chapter > 0 ? FString(TEXT("jembatan")) : FString(TEXT("awal"))) : Progress->Part;
	UGameplayStatics::OpenLevel(this, FName(*UGameplayStatics::GetCurrentLevelName(this)), true, FString::Printf(TEXT("Bab=%d?Bagian=%s"), FRdtPart::Find(Key).Chapter, *Key));
}

const FRdtInput* ARdtGameMode::GetScriptedInput(bool bDamar) const
{
	return Autopilot && !Autopilot->UsesController() ? (bDamar ? &Autopilot->Damar : &Autopilot->Kirana) : nullptr;
}
