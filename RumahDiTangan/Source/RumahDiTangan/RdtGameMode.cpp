#include "RdtGameMode.h"
#include "RdtFolk.h"
#include "RdtRamai.h"
#include "RdtPuffs.h"
#include "RdtPad.h"
#include "RdtBak.h"
#include "RdtBalai.h"
#include "RdtConfluence.h"
#include "RdtLantai.h"
#include "RdtLereng.h"
#include "RdtNight.h"
#include "RdtTeman.h"
#include "RdtMath.h"
#include "GameFramework/WorldSettings.h"
#include "RdtBind.h"
#include "RdtPad.h"
#include "RdtWords.h"
#include "RdtPlayerController.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/AudioComponent.h"
#include "EngineUtils.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/PostProcessVolume.h"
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
#include "RdtGutter.h"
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

	bAgain = UGameplayStatics::HasOption(OptionsString, TEXT("Ulang"));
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
			BackNext = EStand::Album;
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
		if (Autopilot && !Autopilot->GetStart().IsEmpty() && !bAgain)
		{
			Part = Autopilot->GetStart();
		}
		FParse::Value(FCommandLine::Get(), TEXT("RdtDudukan="), RestAsked);
		if (const FString Rest = UGameplayStatics::ParseOption(OptionsString, TEXT("Dudukan")); !Rest.IsEmpty())
		{
			RestAsked = FCString::Atoi(*Rest);
		}
		const EStoryBeat Asked = FRdtPart::Find(Part).Beat;
		GetWorld()->GetSubsystem<UHouseStateSubsystem>()->bNight = UGameplayStatics::HasOption(OptionsString, TEXT("Malam")) || FParse::Param(FCommandLine::Get(), TEXT("RdtMalam")) || (Autopilot && Autopilot->PlaysNight()) || Asked == EStoryBeat::Genteng || Asked == EStoryBeat::Talang || Asked == EStoryBeat::Tempuran || Asked == EStoryBeat::Bak || Asked == EStoryBeat::Gorong || Asked == EStoryBeat::Balai || Asked == EStoryBeat::Angkot || Asked == EStoryBeat::Lereng;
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
	if (!PauseVeil)
	{
		PauseVeil = GetWorld()->SpawnActor<APostProcessVolume>();
		PauseVeil->bUnbound = true;
		PauseVeil->Priority = 50.0f;
		FPostProcessSettings& Soft = PauseVeil->Settings;
		Soft.bOverride_DepthOfFieldFstop = Soft.bOverride_DepthOfFieldFocalDistance = Soft.bOverride_DepthOfFieldSensorWidth = Soft.bOverride_ColorSaturation = true;
		Soft.DepthOfFieldFstop = 1.2f;
		Soft.DepthOfFieldFocalDistance = 22.0f;
		Soft.DepthOfFieldSensorWidth = 36.0f;
		Soft.ColorSaturation = FVector4(0.8, 0.8, 0.8, 1.0);
	}
	PauseVeil->bEnabled = bPause;
	UGameplayStatics::SetGamePaused(this, bPause);
	RdtAsset::Play(GetWorld(), TEXT("ui_buka"), 0.6f, bPause ? 1.0f : 0.85f);
}

void ARdtGameMode::Continue()
{
	StartNight();
}

void ARdtGameMode::StartFresh()
{
	StartNight(true);
}

void ARdtGameMode::StartNight(bool bFresh)
{
	Menu->Close();
	GetWorld()->GetSubsystem<UHouseStateSubsystem>()->bNight = true;
	// Tempuran panjang, jadi yang dilanjutkan tahapnya, bukan awalnya.
	RestAsked = !bFresh && (Progress->NightPart == TEXT("tempuran") || Progress->NightPart == TEXT("bak") || Progress->NightPart == TEXT("gorong") || Progress->NightPart == TEXT("balai") || Progress->NightPart == TEXT("angkot")) ? Progress->NightRest : RestAsked;
	StartChapter(1, bFresh || Progress->NightPart.IsEmpty() ? EStoryBeat::Genteng : FRdtPart::Find(Progress->NightPart).Beat);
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
	// -RdtInggris dipakai uji otomatis, supaya simpanan pemain tidak ikut berubah.
	static const bool bForced = FParse::Param(FCommandLine::Get(), TEXT("RdtInggris"));
	RdtWords::SetEnglish(bForced || Progress->Language == 1);
	RdtKeys::MouseFor = Progress->MouseFor;
	RdtTeman::Choice = Progress->FriendFor;
	// -RdtTeman=2 dipakai uji, supaya tidak menunggu Parsec.
	FParse::Value(FCommandLine::Get(), TEXT("RdtTeman="), RdtTeman::Choice);
	RdtTeman::Start();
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
	if ((Autopilot && Autopilot->SkipsScenes()) || (bAgain && Elapsed < 3.0))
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
	const bool bNight = GetWorld()->GetSubsystem<UHouseStateSubsystem>()->bNight;
	if (!Part || LastPart == Part->Key || (bNight && Beat == EStoryBeat::Bertengkar))
	{
		return;
	}
	LastPart = Part->Key;
	NotePart(LastPart);
	// Simpanan Bab 1 yang lama tidak ditimpa ceritanya yang sekarang.
	FString& Kept = bNight ? Progress->NightPart : Progress->Part;
	if (Kept != Part->Key)
	{
		Progress->NightRest = 0;
	}
	if (Kept != Part->Key)
	{
		Kept = Part->Key;
		Progress->Store();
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
		CloseAlbum();
		FRdtChapter::All()[Chapter].Air.Apply(*GetWorld());
		const UHouseStateSubsystem* State = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
		ARdtCharacter* People[] = {State->Damar.Get(), State->Kirana.Get()};
		for (int32 Who = 0; Who < 2; ++Who)
		{
			if (People[Who] && Homes[Who].IsSet())
			{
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
	if (From <= EStoryBeat::Bertengkar)
	{
		Progress->Scars = 0;
	}
	Story = MakeUnique<FRdtStory>(*this, Chapter > 0 ? From : EStoryBeat::Bertengkar);
	NoteScar(0);
	if (!ARdtRamai::Find(GetWorld()))
	{
		GetWorld()->SpawnActor<ARdtRamai>();
	}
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
		if (PauseVeil)
		{
			// Selama mengatur gambar, permainannya dibiarkan jernih supaya perubahannya kelihatan.
			PauseVeil->bEnabled = Menu->IsOpen() && Menu->GetPage() != EMenu::Settings;
		}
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
			const bool bSkipped = Scene->WasSkipped();
			Scene.Reset();
			SetShare(0.5, ShareNow > 0.9);
			Story->Hush(bSkipped);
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
		WalkDamarIn();
		CheckBoth(DeltaTime);
		TickGreet(DeltaTime);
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
		if (House->Beat == EStoryBeat::Talang)
		{
			Damar->SetActorLocation(ARdtGutter::GetYard() + FVector(0.0, 0.0, 99.0), false, nullptr, ETeleportType::TeleportPhysics);
			return;
		}
		if (House->bSwapped)
		{
			Damar->SetActorLocation(UHouseStateSubsystem::InteriorOrigin + FVector(-20.0, 60.0, 99.0), false, nullptr, ETeleportType::TeleportPhysics);
			return;
		}
		if (House->bTrail)
		{
			const ETrail Way = Story->GetTrail();
			const double Along = FMath::Clamp(Damar->GetActorLocation().X - ARdtTrail::At(Way, FVector::ZeroVector).X - 150.0, ARdtTrail::Start, ARdtTrail::End - 100.0);
			Damar->SetActorLocation(ARdtTrail::At(Way, ARdtTrail::Path(Along)) + FVector(0.0, 0.0, 130.0), false, nullptr, ETeleportType::TeleportPhysics);
			return;
		}
		if (House->Beat == EStoryBeat::Lereng)
		{
			const ARdtLereng* Slope = ARdtLereng::Find(GetWorld());
			Damar->SetActorLocation(ARdtLereng::At(Slope->GetTop(House->Lereng.Rest)) + FVector(0.0, 0.0, 99.0), false, nullptr, ETeleportType::TeleportPhysics);
			return;
		}
		if (House->Beat == EStoryBeat::Bak)
		{
			Damar->SetActorLocation(DamarStand.Get(UHouseStateSubsystem::BakOrigin + ARdtBak::GetStart(House->Bak.Chamber) + FVector(0.0, 0.0, 99.0)), false, nullptr, ETeleportType::TeleportPhysics);
			return;
		}
		if (House->Beat == EStoryBeat::Balai)
		{
			Damar->SetActorLocation(DamarStand.Get(ARdtBalai::At(FVector(560.0, -480.0, 0.0)) + FVector(0.0, 0.0, 99.0)), false, nullptr, ETeleportType::TeleportPhysics);
			return;
		}
		if (House->Beat == EStoryBeat::Tempuran)
		{
			// Ke pijakan terakhirnya, atau ke samping dudukan rumahnya.
			const bool bTop = House->Confluence.Stage == EConfluence::Roots;
			const FVector Near = bTop ? FVector(0.0, -300.0, RdtConfluence::RootTop) : FVector(-180.0, RdtConfluence::Cradle.Y + 140.0, 0.0);
			Damar->SetActorLocation(DamarStand.Get(ARdtConfluence::At(Near) + FVector(0.0, 0.0, 99.0)), false, nullptr, ETeleportType::TeleportPhysics);
			return;
		}
		Damar->SetActorLocation(DamarStand.Get(House->Spring.bInside ? UHouseStateSubsystem::SpringOrigin + RdtSpring::Enter + FVector(0.0, 0.0, 99.0) : House->Beat == EStoryBeat::Titipan ? (Damar->GetActorLocation().X < -866.0 ? FVector(-1060.0, 10.0, 120.0) : FVector(1500.0, 0.0, 98.0)) : House->Beat == EStoryBeat::Kincir && House->Mend.bParked ? FVector(1340.0, -1500.0, RdtMend::Base + 100.0) : FVector(1500.0, 0.0, 98.0)), false, nullptr, ETeleportType::TeleportPhysics);
		return;
	}
	AKiranaCharacter* Kirana = House->Kirana.Get();
	Kirana->GetCharacterMovement()->StopMovementImmediately();
	if (House->bOutside)
	{
		const ARdtNight* Night = ARdtNight::Find(GetWorld());
		Kirana->SetActorLocation(Kirana->GetActorLocation().X > FBridgeSim::East ? ARdtNight::Gate + FVector(60.0, 0.0, 99.0) : Night->GetSafe(), false, nullptr, ETeleportType::TeleportPhysics);
		return;
	}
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
	if (House->bUpper)
	{
		Kirana->SetActorLocation(ARdtLantai::At(RdtLantai::GetRest(House->Upper.Rest)) + FVector(0.0, 0.0, 99.0), false, nullptr, ETeleportType::TeleportPhysics);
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

void ARdtGameMode::NoteScar(int32 Count)
{
	Progress->Scars += Count;
	if (AHouseCarried* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>()->House.Get())
	{
		House->ShowScars(Progress->Scars);
	}
}

TOptional<FVector> ARdtGameMode::Greet(bool bDamar)
{
	UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	ARdtCharacter* Self = bDamar ? static_cast<ARdtCharacter*>(House->Damar.Get()) : House->Kirana.Get();
	const bool bHome = House->bCarried && !House->bOutside && !House->bTiny;
	if (!bHome || House->bScene || GreetAge < 0.7 || !Self->IsOnGround() || Self->GetOut() != EOut::None || House->bPeeking || (Autopilot && !Autopilot->Greets()))
	{
		return {};
	}
	GreetAge = 0.0;
	Greeter = bDamar ? 0 : 1;
	++GreetCount;
	const ARdtCharacter* Other = bDamar ? static_cast<ARdtCharacter*>(House->Kirana.Get()) : House->Damar.Get();
	RdtAsset::Vary(Self, TEXT("bentur_kayu"), 3, 0.5f, 0.0f, bDamar ? 0.8f : 1.35f);
	if (bDamar)
	{
		// Terasa di dalam: lampunya berayun, debunya rontok dari balok.
		House->Jolt += FVector(FMath::FRandRange(-1.5, 1.5), 2.6, 1.6);
		RdtAsset::Vary(Other, TEXT("bentur_kayu"), 3, 0.7f, 0.0f, 0.55f);
		ARdtPuffs::Dust(GetWorld(), Other->GetActorLocation() + FVector(40.0, 30.0, 150.0), FVector(90.0, 60.0, 4.0), 8, 5.0f, 24.0f);
	}
	else
	{
		// Terasa di luar: rumahnya terlonjak sedikit di atas kepala Damar.
		House->ThumpAge = 0.0;
		House->ThumpHard = 2.4;
		RdtAsset::Vary(Other, TEXT("bentur_kayu"), 3, 0.35f, 0.0f, 1.8f);
	}
	RdtPad::Rumble(Other, 0.25f, 0.12f);
	// Ketukannya terdengar juga di sekitar Damar: kodok dan burung kabur, warga membalas melambai.
	const FVector Loud = House->Damar->GetActorLocation();
	if (ARdtRamai* Life = ARdtRamai::Find(GetWorld()))
	{
		Life->Scare(Loud, 520.0);
	}
	for (ARdtFolk* Person : TActorRange<ARdtFolk>(GetWorld()))
	{
		if (!Person->IsHidden() && FVector::Dist(Person->GetActorLocation(), Loud) < 1100.0)
		{
			Person->Hail(Loud + FVector(0.0, 0.0, 60.0));
		}
	}
	return Self->GetActorLocation() + Self->GetActorForwardVector() * 46.0 + FVector(0.0, 0.0, 26.0);
}

void ARdtGameMode::TickGreet(float DeltaTime)
{
	const double Before = GreetAge;
	GreetAge += DeltaTime;
	GreetTalk += DeltaTime;
	if (Before < 0.55 && GreetAge >= 0.55)
	{
		// Yang lain membalas dengan ketukan, dan sesekali dengan obrolan.
		UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
		RdtAsset::Vary(GetWorld(), TEXT("bentur_kayu"), 3, 0.3f, 0.0f, Greeter ? 0.8f : 1.35f);
		if (Greeter == 0)
		{
			House->Kirana->Fiddle(House->Kirana->GetActorLocation() + House->Kirana->GetActorForwardVector() * 44.0 + FVector(0.0, 0.0, 30.0));
		}
		if (GreetTalk > 22.0 && Story && Story->ChatGreeting(Greeter == 0))
		{
			GreetTalk = 0.0;
		}
	}
}

void ARdtGameMode::Harm(bool bDamar, EHurt By)
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	ARdtCharacter* Two[] = {House->Damar.Get(), House->Kirana.Get()};
	if (!Two[0] || !Two[1] || House->bScene || BothDown >= 0.0)
	{
		return;
	}
	const int32 Who = Two[bDamar ? 0 : 1]->IsDown() ? (bDamar ? 1 : 0) : (bDamar ? 0 : 1);
	if (Two[Who]->IsDown())
	{
		return;
	}
	// Yang tadinya selamat ikut celaka karena guncangannya, bukan karena benda yang sama.
	Two[Who]->GoOut(EOut::Faint, Who == (bDamar ? 0 : 1) ? By : EHurt::Thrown);
	RdtPad::Rumble(Two[Who], 0.9f, 0.5f);
	Story->CallOut(Who == 0);
}

void ARdtGameMode::CheckBoth(float DeltaTime)
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const ARdtCharacter* Two[] = {House->Damar.Get(), House->Kirana.Get()};
	if (BothDown < 0.0)
	{
		if (!Two[0] || !Two[1] || !Two[0]->IsDown() || !Two[1]->IsDown() || Story->IsStaging())
		{
			return;
		}
		BothDown = 0.0;
		Story->Hush(true);
		RdtAsset::Play(this, TEXT("kaget_kirana"), 0.7f, 0.8f);
		UE_LOG(LogRdt, Display, TEXT("RDT_BERDUA|%s|%.1f"), LastPart.IsEmpty() ? TEXT("-") : *LastPart, Elapsed);
	}
	const double Before = BothDown;
	BothDown += DeltaTime;
	if (Before < 3.2 && BothDown >= 3.2)
	{
		const bool bNight = House->bNight;
		const FString Key = bNight ? Progress->NightPart.IsEmpty() ? FString(TEXT("genteng")) : Progress->NightPart : Progress->Part;
		Progress->NightRest = 0;
		Progress->Scars += 2;
		Progress->Store();
		UGameplayStatics::OpenLevel(this, FName(*UGameplayStatics::GetCurrentLevelName(this)), true, FString::Printf(TEXT("Bab=%d?Bagian=%s?Ulang=1"), bNight ? 1 : FRdtPart::Find(Key).Chapter, *Key) + (bNight ? TEXT("?Malam=1") : TEXT("")));
	}
}

void ARdtGameMode::CheckFall(float DeltaTime)
{
	UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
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
	if (House->bOutside)
	{
		if (Kirana->GetActorLocation().Z < -430.0)
		{
			++FallCount;
			++House->Night.Slips;
			Kirana->GoOut(EOut::Pit);
		}
		return;
	}
	if (House->bTiny ? House->GetKiranaFeet().Z < -60.0 : Kirana->GetActorLocation().Z < UHouseStateSubsystem::InteriorOrigin.Z - 150.0)
	{
		++FallCount;
		Kirana->GoOut(EOut::Pit);
	}
}

bool ARdtGameMode::IsNearTable() const
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	return House->Beat == EStoryBeat::Balai && House->bCarried && !House->bScene && FVector::Dist2D(House->Damar->GetActorLocation(), ARdtBalai::At(ARdtBalai::Table)) < 190.0;
}

void ARdtGameMode::DoBakAct()
{
	UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	ADamarCharacter* Damar = House->Damar.Get();
	ARdtBak* Place = ARdtBak::Find(GetWorld());
	if (!Place || House->bScene)
	{
		return;
	}
	const FVector Here = Damar->GetActorLocation();
	if (Place->CanLoad(Here))
	{
		Place->Load();
	}
	else if (Place->CanLift(Here))
	{
		Story->LiftFromRaft();
	}
	else if (!House->bCarried && House->Bak.bLoaded && ARdtBak::GetCrankNear(Here - UHouseStateSubsystem::BakOrigin - FVector(0.0, 0.0, 96.0)) >= 0 && !Damar->IsPersisting())
	{
		Damar->Persist();
	}
	else if (House->BakNow.bTow)
	{
		House->BakNow.bTow = false;
	}
	else if (Place->CanTakeRope(Here) && !Damar->IsPersisting())
	{
		House->BakNow.bTow = true;
		RdtAsset::Play(GetWorld(), TEXT("pegang"), 0.4f, 0.8f);
	}
}

TPair<FString, FString> ARdtGameMode::GetBakPrompt(bool bDamar) const
{
	using FAsk = TPair<FString, FString>;
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const ARdtBak* Place = ARdtBak::Find(GetWorld());
	if (!Place || House->bScene || House->bTrail)
	{
		return FAsk();
	}
	if (!bDamar)
	{
		switch (Place->FindUse())
		{
		case ARdtBak::EUse::Pull: return FAsk(TEXT("E"), TEXT("tarik tali"));
		case ARdtBak::EUse::Fill: return FAsk(TEXT("E"), TEXT("timba air masuk"));
		case ARdtBak::EUse::Scoop: return FAsk(TEXT("E"), TEXT("buang air"));
		default: return FAsk();
		}
	}
	const FBakSim& Sim = House->Bak;
	const FVector Here = House->Damar->GetActorLocation();
	if (Place->CanLoad(Here))
	{
		return FAsk(TEXT("P"), TEXT("taruh di rakit"));
	}
	if (Place->CanLift(Here))
	{
		return FAsk(TEXT("P"), TEXT("angkat rumah"));
	}
	if (House->bCarried || !Sim.bLoaded || House->Damar->IsPersisting())
	{
		return FAsk();
	}
	if (const int32 Gate = ARdtBak::GetCrankNear(Here - UHouseStateSubsystem::BakOrigin - FVector(0.0, 0.0, 96.0)); Gate >= 0)
	{
		return FAsk(TEXT("P"), FBakSim::IsWorn(Gate) || Sim.bRises[Gate] ? TEXT("buka pintu") : TEXT("tutup pintu"));
	}
	return House->BakNow.bTow ? FAsk(TEXT("P"), TEXT("lepas tali")) : Place->CanTakeRope(Here) ? FAsk(TEXT("P"), TEXT("ambil tali")) : FAsk();
}

int32 ARdtGameMode::GetPoleHere() const
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	return House->Beat == EStoryBeat::Balai && House->bSeated && !House->bScene && !House->Balai.bSpent && !House->Damar->IsPersisting()
		? ARdtBalai::GetPoleNear(House->Damar->GetActorLocation() - UHouseStateSubsystem::BalaiOrigin) : -1;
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
		Story->Lessons.Feed(Who == 0, Input, *House, Dt, Progress->bLessons && Story->CanTeach());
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
	return !bAlbum && !bFinished && !Scene && Story && !House->bNight && House->bCarried && Carried && House->Beat >= EStoryBeat::Jembatan && House->Beat != EStoryBeat::Bos && House->Beat != EStoryBeat::Talang && House->Beat != EStoryBeat::Selesai && House->Beat != EStoryBeat::Balon && (House->Beat != EStoryBeat::Titipan || (House->Titip.Where == ETitip::Rack && House->Titip.Mud < 0.0)) && !House->bCellar && !House->bStairs && !House->Soup.IsCooking()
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
	if (GetPrompt(true).Key.IsEmpty() && !(IsAsking() && !bAgreed[0]) && Greet(true))
	{
		return;
	}
	if (IsAsking() && !bAgreed[0])
	{
		AskPhoto(0);
	}
	else if (CanLean() || House->bLeaned)
	{
		// Disandarkan di ADamarCharacter::Lean.
		return;
	}
	else if (Story && Story->Rummage(true))
	{
		return;
	}
	else if (Story && Story->DoNightAct(true))
	{
		return;
	}
	else if (Story && Story->LiftHouse())
	{
		return;
	}
	else if (Story && Story->DoEscapeAct(true))
	{
		return;
	}
	else if (House->Beat == EStoryBeat::Tangga)
	{
		DoStairAct(true);
	}
	else if (House->bTrail)
	{
		// Tidak ada yang dipakai di jalan setapak.
	}
	else if (House->Beat == EStoryBeat::Talang)
	{
		Damar->EnterGutter();
	}
	else if (House->Beat == EStoryBeat::Tempuran)
	{
		DoConfluenceAct(true);
	}
	else if (House->Beat == EStoryBeat::Bak)
	{
		DoBakAct();
	}
	else if (House->Beat == EStoryBeat::Balai)
	{
		if (IsNearTable())
		{
			Story->SeatHouse();
		}
		else if (GetPoleHere() >= 0)
		{
			Damar->Persist();
		}
	}
	else if (House->Beat == EStoryBeat::Gorong || House->Beat == EStoryBeat::Angkot || House->Beat == EStoryBeat::Lereng)
	{
		// Ketukannya dibaca langsung dari tombolnya, di ADamarCharacter::Ferry.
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
		if (House->Memories.CanTakeCollar() && ARdtGarden::IsNearCoop(Damar->GetActorLocation()))
		{
			House->Memories.Toss = 0.0;
			Damar->Swat(RdtGarden::CoopDoor + FVector(0.0, 0.0, 30.0));
			RdtAsset::Play(GetWorld(), TEXT("petok"), 0.9f, 1.1f);
		}
		else if (const EToy Toy = ARdtGarden::FindToy(Damar->GetActorLocation()); Toy != EToy::None)
		{
			Damar->Mount(Toy);
		}
		else if (FVector::Dist2D(Damar->GetActorLocation(), RdtGarden::Camera) < 130.0)
		{
			// Mengajak, bukan menarik: Kirana bisa sedang memanjat di dalam.
			AskPhoto(0);
		}
	}
}

TPair<FString, FString> ARdtGameMode::GetPrompt(bool bDamar) const
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FRdtMemories& M = House->Memories;
	const ADamarCharacter* Damar = House->Damar.Get();
	const AKiranaCharacter* Kirana = House->Kirana.Get();
	if (!Damar || !Kirana || (bDamar ? Damar->IsDown() : Kirana->IsDown()))
	{
		return {};
	}
	if (IsAsking() && !bAgreed[bDamar ? 0 : 1])
	{
		return {bDamar ? TEXT("P") : TEXT("E"), TEXT("ikut foto")};
	}
	if (bDamar && CanLean())
	{
		// Barangnya sudah di papan: mengobrolnya nanti.
		return GetTitipPrompt(true);
	}
	if (TPair<FString, FString> Found = Story ? Story->GetNookPrompt(bDamar) : TPair<FString, FString>(); !Found.Key.IsEmpty())
	{
		return Found;
	}
	if (TPair<FString, FString> Found = Story ? Story->GetEscapePrompt(bDamar) : TPair<FString, FString>(); !Found.Key.IsEmpty())
	{
		return Found;
	}
	if (TPair<FString, FString> Found = Story ? Story->GetNightPrompt(bDamar) : TPair<FString, FString>(); !Found.Key.IsEmpty())
	{
		return Found;
	}
	if (House->Beat == EStoryBeat::Angkat)
	{
		return bDamar && House->House.IsValid() && FVector::Dist2D(Damar->GetActorLocation(), House->House->GetActorLocation()) < UHouseStateSubsystem::LiftReach ? TPair<FString, FString>(TEXT("P"), TEXT("angkat")) : TPair<FString, FString>();
	}
	if (House->Beat == EStoryBeat::Tangga)
	{
		if (TPair<FString, FString> Found = GetStairPrompt(bDamar); !Found.Key.IsEmpty() || House->bStairs || House->bUpper)
		{
			return Found;
		}
	}
	if (House->Beat == EStoryBeat::Talang)
	{
		if (!bDamar)
		{
			const bool bNear = House->bAttic && (House->Lamps.bPeer || FLampSim::CanPeer(House->GetKiranaFeet()));
			return bNear ? TPair<FString, FString>(TEXT("E"), House->Lamps.bPeer ? TEXT("berhenti mengintip") : TEXT("intip jendela")) : TPair<FString, FString>();
		}
		return TPair<FString, FString>();
	}
	if (House->Beat == EStoryBeat::Tempuran)
	{
		return GetConfluencePrompt(bDamar);
	}
	if (House->Beat == EStoryBeat::Bak)
	{
		return GetBakPrompt(bDamar);
	}
	if (House->Beat == EStoryBeat::Balai)
	{
		return !bDamar ? TPair<FString, FString>() : IsNearTable() ? TPair<FString, FString>(TEXT("P"), TEXT("taruh rumah")) : GetPoleHere() >= 0 ? TPair<FString, FString>(TEXT("P"), TEXT("angkat tiang")) : TPair<FString, FString>();
	}
	if (House->Beat == EStoryBeat::Gorong)
	{
		const FPipeSim& Sim = House->Pipe;
		using FAsk = TPair<FString, FString>;
		return bDamar || House->bScene || Sim.bPulls ? FAsk() : Sim.CanPull() ? FAsk(TEXT("E"), TEXT("tarik simpul")) : Sim.CanPour() && Sim.Water > 0.02 ? FAsk(TEXT("E"), TEXT("buka pintu")) : Sim.CanTakeBar() ? FAsk(TEXT("E"), TEXT("cabut palang")) : Sim.GetBarSpot() >= 0 ? FAsk(TEXT("E"), TEXT("pasang palang")) : FAsk();
	}
	if (House->Beat == EStoryBeat::Lereng)
	{
		return {};
	}
	if (House->Beat == EStoryBeat::Angkot)
	{
		const FAngkotSim& Sim = House->Angkot;
		if (bDamar || House->bScene)
		{
			return {};
		}
		const bool bRope = Sim.Stage != EAngkotStage::Climb && House->AngkotNow.Rope >= 0 && Sim.bLoose[House->AngkotNow.Rope] && !House->AngkotNow.bPull;
		return bRope ? TPair<FString, FString>(TEXT("E"), TEXT("tarik tali")) : TPair<FString, FString>();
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
			return {TEXT("P"), TEXT("angkat rumahnya")};
		}
		if (M.CanTakeCollar() && ARdtGarden::IsNearCoop(Damar->GetActorLocation()))
		{
			return {TEXT("P"), TEXT("ambil kancingnya")};
		}
		switch (ARdtGarden::FindToy(Damar->GetActorLocation()))
		{
		case EToy::Swing: return {TEXT("P"), TEXT("dudukkan di ayunan")};
		case EToy::Well: return {TEXT("P"), TEXT("taruh di bangku")};
		case EToy::Bike: return {TEXT("P"), TEXT("taruh di boncengan")};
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
		return M.Oyen.CanPoke(Feet) ? TPair<FString, FString>(TEXT("E"), M.Oyen.Mood == EOyen::Hooked ? TEXT("cubit!") : TEXT("kelitiki!"))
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
	if (Story && Story->DoEscapeAct(false))
	{
		return UHouseStateSubsystem::InteriorOrigin + FVector(FEscapeSim::WindowX, -240.0, 150.0);
	}
	if (House->bTiny)
	{
		FRdtMemories& M = House->Memories;
		const FVector Feet = House->GetKiranaFeet();
		if (House->Beat == EStoryBeat::Bos)
		{
			M.bPoke = M.Oyen.CanPoke(Feet) || M.Oyen.CanKick(Feet);
			return M.bPoke ? House->GetRoomSpace().TransformPosition(M.Oyen.Mood == EOyen::Peeking ? M.Oyen.GetBall() : M.Oyen.Paw + FVector(0.0, 0.0, 8.0)) : TOptional<FVector>();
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
	if (House->Beat == EStoryBeat::Tempuran)
	{
		return DoConfluenceAct(false);
	}
	if (House->Beat == EStoryBeat::Bak && !House->bTrail)
	{
		ARdtBak* Place = ARdtBak::Find(GetWorld());
		return Place ? Place->Use() : TOptional<FVector>();
	}
	if (House->bTrail || House->Beat == EStoryBeat::Gorong || House->Beat == EStoryBeat::Balai || House->Beat == EStoryBeat::Angkot || House->Beat == EStoryBeat::Lereng)
	{
		return {};
	}
	if (House->Beat == EStoryBeat::Talang)
	{
		FLampSim& Lamps = House->Lamps;
		if (!House->bAttic || (!Lamps.bPeer && !FLampSim::CanPeer(House->GetKiranaFeet())))
		{
			return {};
		}
		Lamps.bPeer = !Lamps.bPeer;
		Lamps.View = FVector2D(0.0, -8.0);
		RdtAsset::Play(GetWorld(), TEXT("ui_buka"), 0.6f, Lamps.bPeer ? 1.1f : 0.85f);
		if (APlayerController* Player = Cast<APlayerController>(House->Kirana->GetController()); Player && Player->PlayerCameraManager)
		{
			Player->PlayerCameraManager->StartCameraFade(1.0f, 0.0f, 0.35f, FLinearColor(0.008f, 0.010f, 0.020f));
		}
		return UHouseStateSubsystem::AtticOrigin + FVector(990.0, 0.0, 200.0);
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
		if (GetWorld()->GetSubsystem<UHouseStateSubsystem>()->bNight)
		{
			Progress->NightPart.Reset();
			Progress->Store();
			return;
		}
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
	if (const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>(); House->bNight)
	{
		const FString Rest = !bFinished && House->bGutter ? FString::Printf(TEXT("?Dudukan=%d"), House->Gutter.Rest)
			: !bFinished && House->Beat == EStoryBeat::Tempuran ? FString::Printf(TEXT("?Dudukan=%d"), int32(House->Confluence.Stage))
			: !bFinished && (House->Beat == EStoryBeat::Bak || House->Beat == EStoryBeat::Gorong || House->Beat == EStoryBeat::Balai || House->Beat == EStoryBeat::Angkot || House->Beat == EStoryBeat::Lereng) ? FString::Printf(TEXT("?Dudukan=%d"), Progress->NightRest) : FString();
		const FString Key = bFinished || Progress->NightPart.IsEmpty() ? FString(TEXT("genteng")) : Progress->NightPart;
		UGameplayStatics::OpenLevel(this, FName(*UGameplayStatics::GetCurrentLevelName(this)), true, FString::Printf(TEXT("Bab=1?Malam=1?Bagian=%s"), *Key) + Rest);
		return;
	}
	const FString Key = bFinished ? (Chapter > 0 ? FString(TEXT("jembatan")) : FString(TEXT("awal"))) : Progress->Part;
	UGameplayStatics::OpenLevel(this, FName(*UGameplayStatics::GetCurrentLevelName(this)), true, FString::Printf(TEXT("Bab=%d?Bagian=%s"), FRdtPart::Find(Key).Chapter, *Key));
}

const FRdtInput* ARdtGameMode::GetScriptedInput(bool bDamar) const
{
	return Autopilot && !Autopilot->UsesController() ? (bDamar ? &Autopilot->Damar : &Autopilot->Kirana) : nullptr;
}
