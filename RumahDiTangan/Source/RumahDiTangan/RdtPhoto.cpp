#include "RdtPhoto.h"
#include "RdtBody.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Texture2D.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "HouseStateSubsystem.h"
#include "ImageUtils.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "RdtCharacters.h"
#include "RdtGameMode.h"
#include "RdtInput.h"
#include "HouseCarried.h"
#include "RdtMath.h"
#include "RdtPad.h"
#include "RdtPuffs.h"
#include "RdtSound.h"
#include "RumahDiTangan.h"
#include "UnrealClient.h"

namespace
{
	constexpr double CountTime = 2.4;
	constexpr double PalmScale = 0.17;
	/** Besar Kirana di pinggir rumahnya. Begitu melompat keluar, badannya mulai membesar. */
	constexpr double LedgeScale = 0.105;
	/** Lama bersorak atau meringis sebelum ronde berikutnya. */
	constexpr double CheerLong = 1.35;
	/** Titik nol permainan jemput di badan Damar, cm ke kanan layar. */
	constexpr double CatchMiddle = -9.0, CatchReach = 0.9;
	constexpr int32 PictureWide = 720, PictureHigh = 480;
}

const TArray<FRdtBackdrop>& FRdtBackdrop::All()
{
	static const TArray<FRdtBackdrop> List = {
		{TEXT("Halaman Nenek"), FVector2D(1930.0, 20.0), FVector2D(-1.0, 0.0), {}},
		{TEXT("Di telapak tangan"), FVector2D(1930.0, 20.0), FVector2D(-1.0, 0.12), {}, true},
		{TEXT("Ayunan Kakek"), FVector2D(1355.0, 2040.0), FVector2D(0.0, -1.0), EMemory::Swing},
		{TEXT("Sumur perahu"), FVector2D(930.0, 1520.0), FVector2D(0.70, -0.71), EMemory::Well},
		{TEXT("Sepeda onthel"), FVector2D(2140.0, 1200.0), FVector2D(-0.64, -0.77), EMemory::Bike},
		{TEXT("Kandang ayam"), FVector2D(1770.0, 1730.0), FVector2D(-0.62, -0.78), EMemory::Hens},
	};
	return List;
}

const TCHAR* FRdtPhoto::GetPoseName(EPose Pose)
{
	const TCHAR* Names[] = {TEXT("dua jari"), TEXT("rangkul"), TEXT("lompat"), TEXT("ngambek"), TEXT("heboh"), TEXT("sok keren")};
	return Names[int32(Pose)];
}

FRdtPhoto::FRdtPhoto(ARdtGameMode& InGame)
	: Game(InGame)
{
	const UHouseStateSubsystem* House = Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	People[0] = House->Damar.Get();
	People[1] = House->Kirana.Get();
	for (int32 Who = 0; Who < 2; ++Who)
	{
		Homes[Who] = People[Who]->GetActorTransform();
		Views[Who] = People[Who]->GetControlRotation();
	}
	Camera = Game.GetWorld()->SpawnActor<ACameraActor>();
	Camera->GetCameraComponent()->SetConstraintAspectRatio(false);
	Camera->GetCameraComponent()->SetFieldOfView(46.0f);
	Replay();
}

void FRdtPhoto::Replay()
{
	Sim = FPhotoSim(FMath::Rand());
	Stage = EStage::Catch;
	StageTime = 0.0;
	Taken = Backdrop = 0;
	Cheer = -1.0;
	bScored = true;
	Size = LedgeScale;
	SizeSpeed = Dip = DipSpeed = 0.0;
	SavedFile.Reset();
	Game.Photos.Reset();
	Arrange();
	RdtAsset::Play(Game.GetWorld(), TEXT("ui_buka"), 0.6f);
}

bool FRdtPhoto::IsHeld() const
{
	return Stage == EStage::Catch || (bScored && Stage != EStage::Posing && Stage != EStage::Counting ? Sim.Score == 0 : GetBackdrop().bPalm);
}

FVector FRdtPhoto::GetPalm() const
{
	return People[0]->GetBody()->GetGripSpot(1, -1.0) + FVector(0.0, 0.0, 0.4);
}

void FRdtPhoto::Read(int32 Who, const FRdtInput& Input)
{
	Ways[Who] = FMath::Clamp(Input.Move.X, -1.0, 1.0);
	auto Edge = [](double Value) { return Value > 0.5 ? 1 : Value < -0.5 ? -1 : 0; };
	const FIntPoint Now(Edge(Input.Move.X), Edge(Input.Move.Y));
	if (Now.X != Pushed[Who].X)
	{
		ChangePose(Who, Now.X);
	}
	if (Now.Y != Pushed[Who].Y)
	{
		ChangeBackdrop(Now.Y);
	}
	Pushed[Who] = Now;
	if (Input.bJump)
	{
		IsGame() ? Hop(Who) : Press();
	}
}

void FRdtPhoto::Hop(int32 Who)
{
	if (!IsGame() || !Sim.Hop(Who))
	{
		return;
	}
	const UWorld* World = Game.GetWorld();
	if (Stage == EStage::Catch)
	{
		RdtAsset::Vary(World, TEXT("lompat_kirana"), 1, 0.7f, 0.0f, 1.1f);
		return;
	}
	People[Who]->Pose = EPose::Lompat;
	if (Who && IsHeld())
	{
		PalmHop = 0.0;
	}
	else
	{
		// Lompatan foto dibuat rendah, supaya kepalanya tidak keluar dari bingkai.
		People[Who]->LaunchCharacter(FVector(0.0, 0.0, Who ? 235.0 * FMath::Sqrt(Size) : 205.0), true, true);
	}
	RdtAsset::Play(World, TEXT("ui_lanjut"), 0.6f, Who ? 1.3f : 1.0f);
}

FRdtPhoto::~FRdtPhoto()
{
	UGameViewportClient::OnScreenshotCaptured().Remove(Listener);
	for (int32 Who = 0; Who < 2; ++Who)
	{
		People[Who]->Pose.Reset();
		People[Who]->bPalm = false;
		People[Who]->PalmShift = FVector2D::ZeroVector;
		People[Who]->Shuffle = 0.0;
		People[Who]->bTumbles = false;
		People[Who]->SetActorScale3D(FVector::OneVector);
		People[Who]->SetActorEnableCollision(true);
		People[Who]->GetCharacterMovement()->StopMovementImmediately();
		People[Who]->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
		People[Who]->SetActorTransform(Homes[Who], false, nullptr, ETeleportType::TeleportPhysics);
		if (APlayerController* Viewer = Cast<APlayerController>(People[Who]->GetController()))
		{
			Viewer->SetControlRotation(Views[Who]);
			Viewer->SetViewTarget(People[Who]);
		}
	}
	if (Camera.IsValid())
	{
		Camera->Destroy();
	}
}

bool FRdtPhoto::IsOpen(int32 Index) const
{
	const FRdtBackdrop& Place = FRdtBackdrop::All()[Index];
	return !Place.Needs.IsSet() || Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Memories.Has(*Place.Needs);
}

void FRdtPhoto::Arrange()
{
	const FRdtBackdrop& Place = GetBackdrop();
	const FVector Facing = FVector(Place.Facing, 0.0).GetSafeNormal();
	const FVector Side = FVector::CrossProduct(FVector::UpVector, Facing);
	const FVector Center(Place.Spot, 0.0);
	const bool bOnPalm = IsHeld();
	const double Big = IsGame() ? Size : bOnPalm ? PalmScale : 1.0;
	for (int32 Who = 0; Who < 2; ++Who)
	{
		// Dilihat dari kamera, Damar di kiri dan Kirana di kanan.
		const FVector Spot = Center + Side * (bOnPalm ? (Who ? 0.0 : 6.0) : Who ? -40.0 : 44.0) + FVector(0.0, 0.0, 260.0);
		FHitResult Hit;
		FCollisionQueryParams Query;
		Query.AddIgnoredActor(People[0]);
		Query.AddIgnoredActor(People[1]);
		Game.GetWorld()->LineTraceSingleByChannel(Hit, Spot, Spot - FVector(0.0, 0.0, 600.0), ECC_Visibility, Query);
		const bool bHeld = Who == 1 && bOnPalm;
		const double Scale = Who ? Big : 1.0;
		this->Ground[Who] = Hit.bBlockingHit ? Hit.ImpactPoint.Z : 0.0;
		const FVector Stand = FVector(Spot.X, Spot.Y, this->Ground[Who]) + FVector(0.0, 0.0, 98.0 * Scale);
		UCharacterMovementComponent* Movement = People[Who]->GetCharacterMovement();
		Movement->StopMovementImmediately();
		People[Who]->SetActorScale3D(FVector(Scale));
		// Kirana di telapak tangan berada di dalam ruang gerak Damar. Tanpa ini Damar terdorong keluar dari foto.
		People[Who]->SetActorEnableCollision(!bHeld);
		Movement->SetMovementMode(bHeld ? MOVE_None : MOVE_Falling);
		People[Who]->SetActorLocationAndRotation(Stand, (Facing + Side * (Stage == EStage::Catch ? 0.0 : Who ? 0.22 : -0.22)).Rotation(), false, nullptr, ETeleportType::TeleportPhysics);
		People[Who]->PartnerSide = Who ? -1 : 1;
		People[Who]->bPalm = bOnPalm;
		People[Who]->PalmShift = FVector2D::ZeroVector;
		People[Who]->Shuffle = 0.0;
		People[Who]->bTumbles = false;
		People[Who]->Pose = IsGame() ? Sim.Poses[Who] : Poses[Who];
	}
	const bool bCatch = Stage == EStage::Catch;
	const FVector Focus = Center + FVector(0.0, 0.0, bCatch ? 176.0 : bOnPalm ? 126.0 : 112.0);
	const FVector From = Center + Facing * (bCatch ? 335.0 : bOnPalm ? 265.0 : 380.0) + FVector(0.0, 0.0, bCatch ? 196.0 : bOnPalm ? 138.0 : 142.0);
	Camera->SetActorLocationAndRotation(From, (Focus - From).Rotation());
}

void FRdtPhoto::ChangePose(int32 Who, int32 Step)
{
	if (Step == 0 || Stage == EStage::Catch)
	{
		return;
	}
	if (Stage == EStage::Strip)
	{
		if (StageTime > 1.5 && IsSaved())
		{
			// Permainannya sudah selesai: sekarang bebas bergaya dan memilih tempat.
			Stage = EStage::Posing;
			StageTime = 0.0;
			bScored = false;
			Arrange();
		}
		return;
	}
	if (Stage == EStage::Round)
	{
		if (Sim.bSnap || Sim.Hops[Who] >= 0.0)
		{
			return;
		}
		const bool bWas = Sim.IsReady(Who);
		Sim.Turn(Who, Step);
		People[Who]->Pose = Sim.Poses[Who];
		RdtAsset::Play(Game.GetWorld(), TEXT("ui_lanjut"), 0.5f, Who ? 1.15f : 0.9f);
		if (!bWas && Sim.IsReady(Who) && ERound(Sim.Round) == ERound::Same)
		{
			RdtAsset::Play(Game.GetWorld(), TEXT("hitung"), 0.5f, 1.5f);
		}
		return;
	}
	const int32 Total = int32(EPose::Count);
	Poses[Who] = EPose((int32(Poses[Who]) + Step + Total) % Total);
	People[Who]->Pose = Poses[Who];
	RdtAsset::Play(Game.GetWorld(), TEXT("ui_lanjut"), 0.5f, Who ? 1.15f : 0.9f);
}

void FRdtPhoto::ChangeBackdrop(int32 Step)
{
	if (Step == 0 || Stage != EStage::Posing)
	{
		return;
	}
	const int32 Total = FRdtBackdrop::All().Num();
	do
	{
		Backdrop = (Backdrop + Step + Total) % Total;
	}
	while (!IsOpen(Backdrop));
	Arrange();
	RdtAsset::Play(Game.GetWorld(), TEXT("ui_buka"), 0.4f, 1.1f);
}

void FRdtPhoto::Press()
{
	if (Stage == EStage::Posing)
	{
		Stage = EStage::Counting;
		StageTime = 0.0;
		Taken = 0;
		bScored = false;
		SavedFile.Reset();
		Game.Photos.Reset();
	}
	else if (Stage == EStage::Strip && StageTime > 1.5)
	{
		if (bScored)
		{
			Replay();
			return;
		}
		Stage = EStage::Posing;
		StageTime = 0.0;
	}
}

void FRdtPhoto::TickCatch(float DeltaTime)
{
	const UWorld* World = Game.GetWorld();
	const bool bWasCaught = Sim.bCaught, bWasMissed = Sim.bMissed;
	Sim.Steer(Ways[0], Ways[1], DeltaTime);
	const FVector Facing = FVector(GetBackdrop().Facing, 0.0).GetSafeNormal(), Right = -FVector::CrossProduct(FVector::UpVector, Facing);
	const AHouseCarried* House = World->GetSubsystem<UHouseStateSubsystem>()->House.Get();
	auto Across = [&](double X, double Out) { return People[0]->GetActorLocation() * FVector(1.0, 1.0, 0.0) + Right * (CatchMiddle + X * CatchReach) + Facing * Out; };
	RdtMath::Spring(Dip, DipSpeed, 0.0, 190.0, 11.0, FMath::Min(double(DeltaTime), 0.05));
	People[0]->PalmShift = FVector2D(CatchMiddle + 34.0 + Sim.Hand * CatchReach, Dip);
	const double Top = House->Tilted->GetComponentTransform().TransformPosition(FVector::ZeroVector).Z;
	const FVector Palm = GetPalm();
	FVector Feet = Across(Sim.Ledge, 15.5) + FVector(0.0, 0.0, Top);
	double Shown = LedgeScale;
	People[1]->Shuffle = Sim.Drop < 0.0 ? Sim.LedgeSpeed / 34.0 : 0.0;
	People[1]->bTumbles = Sim.Drop >= 0.0 && !Sim.bCaught;
	if (Sim.Drop >= 0.0)
	{
		// Lompatan sungguhan: naik sedikit, lalu jatuh dengan gravitasi yang sama sampai setinggi telapak tangan.
		constexpr double Long = FPhotoSim::DropLong, Gravity = 980.0;
		const double Part = FMath::Min(1.0, Sim.Drop / Long);
		const double Up = (Palm.Z - Top) / Long + 0.5 * Gravity * Long;
		Feet = FMath::Lerp(Across(Sim.Ledge, 15.5), Across(Sim.DropX, 46.0), Part);
		Feet.Z = Top + Up * Sim.Drop - 0.5 * Gravity * Sim.Drop * Sim.Drop;
		Shown = FMath::Lerp(LedgeScale, PalmScale, FMath::SmoothStep(0.0, 1.0, Part));
	}
	if (Sim.bCaught)
	{
		Feet = FMath::Lerp(Feet, Palm, 1.0);
		Shown = PalmScale;
		if (!bWasCaught)
		{
			DipSpeed -= 95.0;
			RdtAsset::Play(World, TEXT("pegang"), 0.8f);
			RdtAsset::Play(World, TEXT("boing"), 0.35f, 1.7f);
			ARdtPuffs::Dust(World, Palm, FVector(5.0, 5.0, 1.0), 6, 3.0f, 30.0f);
			RdtPad::Rumble(People[0], 0.35f, 0.12f);
			People[1]->Pose = EPose::Heboh;
		}
	}
	else if (Sim.bMissed && !bWasMissed)
	{
		RdtAsset::Play(World, TEXT("kaget_kirana"), 0.7f);
	}
	else if (!Sim.bMissed && bWasMissed)
	{
		ARdtPuffs::Dust(World, Feet, FVector(4.0, 3.0, 2.0), 6, 3.0f, 25.0f);
	}
	Size = Shown;
	People[1]->SetActorScale3D(FVector(Shown));
	People[1]->SetActorLocation(Feet + FVector(0.0, 0.0, 96.0 * Shown), false, nullptr, ETeleportType::TeleportPhysics);
	if (Sim.Phase == FPhotoSim::EPhase::Rounds)
	{
		Stage = EStage::Round;
		StageTime = 0.0;
		Arrange();
		RdtAsset::Play(World, TEXT("ui_buka"), 0.5f, 1.2f);
	}
}

void FRdtPhoto::TickRound(float DeltaTime)
{
	const UWorld* World = Game.GetWorld();
	const int32 Before = Sim.GetCount();
	if (Sim.Advance(DeltaTime))
	{
		Capture();
	}
	if (const int32 Count = Sim.GetCount(); Count != Before && Count > 0)
	{
		RdtAsset::Play(World, TEXT("hitung"), 0.6f, Count == 1 ? 1.25f : 1.0f);
	}
	PalmHop += DeltaTime;
	if (Cheer < 0.0)
	{
		return;
	}
	const double Was = Cheer;
	Cheer += DeltaTime;
	if (Was < 0.25 && Cheer >= 0.25)
	{
		if (Sim.bMatched[Sim.Round])
		{
			// Kompak: Kirana membesar satu tingkat sambil memantul.
			RdtAsset::Play(World, TEXT("cincin"), 0.8f, 1.0f + 0.12f * Sim.Score);
			if (Sim.Score <= 3)
			{
				RdtAsset::Play(World, TEXT("mengembang"), 0.6f, 1.2f);
			}
			ARdtPuffs::Dust(World, People[1]->GetActorLocation(), FVector(20.0, 20.0, 26.0) * FMath::Max(0.3, Size), 10, 9.0f, 70.0f);
			if (IsHeld() || Sim.Score == 1)
			{
				Arrange();
			}
		}
		else
		{
			RdtAsset::Play(World, TEXT("ui_lanjut"), 0.6f, 0.6f);
		}
	}
	if (Cheer > CheerLong)
	{
		Cheer = -1.0;
		Sim.Follow();
		if (Sim.Phase == FPhotoSim::EPhase::Done)
		{
			Stage = EStage::Strip;
			StageTime = 0.0;
			StripArea = FBox2D(ForceInit);
			RdtAsset::Play(World, Sim.Score >= 3 ? TEXT("tuntas") : TEXT("ui_buka"), 0.8f);
			return;
		}
		for (int32 Who = 0; Who < 2; ++Who)
		{
			People[Who]->Pose = Sim.Poses[Who];
		}
		RdtAsset::Play(World, TEXT("ui_buka"), 0.5f, 1.2f);
	}
}

int32 FRdtPhoto::GetCount() const
{
	return Stage == EStage::Counting ? FMath::Clamp(FMath::CeilToInt32((CountTime - 0.3 - StageTime) / 0.7), 0, 3) : 0;
}

void FRdtPhoto::Tick(float DeltaTime)
{
	const int32 Before = GetCount();
	StageTime += DeltaTime;
	Flash = FMath::Max(0.0f, Flash - DeltaTime * 2.6f);
	const UWorld* World = Game.GetWorld();
	APlayerController* Viewer = Cast<APlayerController>(People[0]->GetController());
	if (Viewer && Camera.IsValid() && Viewer->GetViewTarget() != Camera.Get())
	{
		Viewer->SetViewTarget(Camera.Get());
	}
	if (Stage == EStage::Catch)
	{
		TickCatch(DeltaTime);
	}
	else if (Stage == EStage::Round)
	{
		TickRound(DeltaTime);
	}
	Ways[0] = Ways[1] = 0.0;
	if (Stage != EStage::Catch && IsHeld())
	{
		// Berdiri di telapak tangan kanan Damar, ikut naik turun bersama napasnya.
		const double Up = PalmHop < 0.36 ? 95.0 * PalmHop - 264.0 * PalmHop * PalmHop : 0.0;
		People[1]->SetActorLocation(GetPalm() + FVector(0.0, 0.0, 96.0 * PalmScale + FMath::Max(0.0, Up)), false, nullptr, ETeleportType::TeleportPhysics);
	}
	else if (bScored && Stage != EStage::Catch)
	{
		// Membesar seperti balon ditiup: lewat sedikit, lalu pas. Telapak kakinya tetap di tanah.
		const double Goal = Sim.GetSize();
		RdtMath::Spring(Size, SizeSpeed, Goal, 150.0, 13.0, FMath::Min(double(DeltaTime), 0.05));
		if (FMath::Abs(People[1]->GetActorScale3D().X - Size) > 0.0005)
		{
			People[1]->SetActorScale3D(FVector(Size));
			if (People[1]->IsOnGround())
			{
				const FVector Now = People[1]->GetActorLocation();
				People[1]->SetActorLocation(FVector(Now.X, Now.Y, Ground[1] + 98.0 * Size), false, nullptr, ETeleportType::TeleportPhysics);
			}
		}
	}

	if (Stage == EStage::Counting)
	{
		if (const int32 Count = GetCount(); Count != Before && Count > 0)
		{
			RdtAsset::Play(World, TEXT("hitung"), 0.6f, 1.0f);
		}
		// Yang bergaya lompat melompat sesaat sebelum jepretan.
		if (StageTime > CountTime - 0.26 && !bJumped)
		{
			bJumped = true;
			for (int32 Who = 0; Who < 2; ++Who)
			{
				if (Poses[Who] == EPose::Lompat && !(Who && GetBackdrop().bPalm))
				{
					// Lompatan foto dibuat rendah, supaya kepalanya tidak keluar dari bingkai.
					People[Who]->LaunchCharacter(FVector(0.0, 0.0, Who ? 235.0 : 205.0), true, true);
				}
			}
		}
		if (StageTime > CountTime && !bCapturing)
		{
			Capture();
		}
	}
	else if (Stage == EStage::Strip && !IsSaved() && !bCapturing && StageTime > 1.3 && (StripArea.bIsValid || !FApp::CanEverRender()))
	{
		Capture();
	}
}

void FRdtPhoto::Capture()
{
	if (!FApp::CanEverRender())
	{
		// Tanpa layar tidak ada gambar, tetapi urutannya tetap bisa diuji.
		TArray<FColor> Blank;
		Blank.Init(FColor(200, 170, 120), 64 * 36);
		StripArea = FBox2D(FVector2D(4.0, 2.0), FVector2D(24.0, 34.0));
		bCapturing = true;
		Receive(64, 36, Blank);
		return;
	}
	bCapturing = true;
	UGameViewportClient::OnScreenshotCaptured().Remove(Listener);
	Listener = UGameViewportClient::OnScreenshotCaptured().AddRaw(this, &FRdtPhoto::Receive);
	FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Foto/sementara.png"), false, false);
}

void FRdtPhoto::Receive(int32 Width, int32 Height, const TArray<FColor>& Colors)
{
	if (!bCapturing)
	{
		return;
	}
	bCapturing = false;
	UGameViewportClient::OnScreenshotCaptured().Remove(Listener);
	if (Stage == EStage::Strip)
	{
		const FIntRect Area(FMath::Clamp(FMath::FloorToInt32(StripArea.Min.X), 0, Width - 1), FMath::Clamp(FMath::FloorToInt32(StripArea.Min.Y), 0, Height - 1),
			FMath::Clamp(FMath::CeilToInt32(StripArea.Max.X), 1, Width), FMath::Clamp(FMath::CeilToInt32(StripArea.Max.Y), 1, Height));
		TArray<FColor> Cut;
		Cut.Reserve(Area.Area());
		for (int32 Y = Area.Min.Y; Y < Area.Max.Y; ++Y)
		{
			for (int32 X = Area.Min.X; X < Area.Max.X; ++X)
			{
				Cut.Add(Colors[Y * Width + X].WithAlpha(255));
			}
		}
		TArray64<uint8> File;
		FImageUtils::PNGCompressImageArray(Area.Width(), Area.Height(), TArrayView64<const FColor>(Cut.GetData(), Cut.Num()), File);
		SavedFile = Folder() / FString::Printf(TEXT("foto_%s.png"), *FDateTime::Now().ToString(TEXT("%Y%m%d_%H%M%S")));
		const bool bSaved = FFileHelper::SaveArrayToFile(File, *SavedFile);
		UE_LOG(LogRdt, Display, TEXT("RDT_FOTO|%s|%s"), bSaved ? TEXT("tersimpan") : TEXT("gagal"), *SavedFile);
		return;
	}

	// Potong tengah layar ke perbandingan 3:2, lalu kecilkan dengan rata-rata.
	const double Shape = double(PictureWide) / PictureHigh;
	const double Wide = FMath::Min(double(Width), Height * Shape), High = Wide / Shape;
	const double Left = (Width - Wide) * 0.5, Top = (Height - High) * 0.5;
	UTexture2D* Picture = UTexture2D::CreateTransient(PictureWide, PictureHigh, PF_B8G8R8A8);
	FColor* Pixels = static_cast<FColor*>(Picture->GetPlatformData()->Mips[0].BulkData.Lock(LOCK_READ_WRITE));
	for (int32 Y = 0; Y < PictureHigh; ++Y)
	{
		for (int32 X = 0; X < PictureWide; ++X)
		{
			const int32 X0 = int32(Left + Wide * X / PictureWide), X1 = FMath::Max(X0 + 1, int32(Left + Wide * (X + 1) / PictureWide));
			const int32 Y0 = int32(Top + High * Y / PictureHigh), Y1 = FMath::Max(Y0 + 1, int32(Top + High * (Y + 1) / PictureHigh));
			int32 Sum[3] = {0, 0, 0}, Total = 0;
			for (int32 V = Y0; V < FMath::Min(Y1, Height); ++V)
			{
				for (int32 U = X0; U < FMath::Min(X1, Width); ++U)
				{
					const FColor& Color = Colors[V * Width + U];
					Sum[0] += Color.R;
					Sum[1] += Color.G;
					Sum[2] += Color.B;
					++Total;
				}
			}
			Total = FMath::Max(Total, 1);
			Pixels[Y * PictureWide + X] = FColor(Sum[0] / Total, Sum[1] / Total, Sum[2] / Total);
		}
	}
	Picture->GetPlatformData()->Mips[0].BulkData.Unlock();
	Picture->SRGB = true;
	Picture->UpdateResource();
	Game.Photos.Add(Picture);

	++Taken;
	Flash = 1.0f;
	bJumped = false;
	StageTime = 0.0;
	RdtAsset::Play(Game.GetWorld(), TEXT("jepret"), 0.8f);
	if (Stage == EStage::Round)
	{
		Cheer = 0.0;
		return;
	}
	if (Taken >= Shots)
	{
		Stage = EStage::Strip;
		StripArea = FBox2D(ForceInit);
	}
}

FString FRdtPhoto::Folder()
{
	return FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("Foto"));
}

FString FRdtPhoto::Newest()
{
	TArray<FString> Files;
	IFileManager::Get().FindFiles(Files, *(Folder() / TEXT("foto_*.png")), true, false);
	Files.Sort();
	return Files.Num() > 0 ? Folder() / Files.Last() : FString();
}
