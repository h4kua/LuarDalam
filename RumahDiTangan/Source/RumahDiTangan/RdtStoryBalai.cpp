// Balai waktu matahari terbit: tratag yang ambruk, bayangan raksasa di layar tancap, lalu keduanya bertukar tempat.
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "HouseCarried.h"
#include "RdtBalai.h"
#include "RdtBody.h"
#include "RdtCharacters.h"
#include "RdtGameMode.h"
#include "RdtHands.h"
#include "RdtMath.h"
#include "RdtPad.h"
#include "RdtPuffs.h"
#include "RdtScene.h"
#include "RdtSound.h"
#include "RdtStory.h"
#include "RumahDiTangan.h"

namespace
{
	FVector At(double X, double Y, double Z) { return UHouseStateSubsystem::BalaiOrigin + FVector(X, Y, Z); }
	FVector Room(double X, double Y, double Z) { return UHouseStateSubsystem::InteriorOrigin + FVector(X, Y, Z); }

	FRdtShot Film(double Length, const FRdtMove& Camera, std::initializer_list<const TCHAR*> Lines = {})
	{
		FRdtShot Shot;
		Shot.Length = Length;
		Shot.Camera = Camera;
		Shot.Lines = Lines;
		return Shot;
	}

	const FVector Arrive(800.0, -600.0, 0.0);
	const FVector ByTable(560.0, -520.0, 0.0);
}

void FRdtStory::Flash(float Seconds) const
{
	for (const APawn* Person : {static_cast<const APawn*>(House.Damar.Get()), static_cast<const APawn*>(House.Kirana.Get())})
	{
		const APlayerController* Player = Person ? Cast<APlayerController>(Person->GetController()) : nullptr;
		if (Player && Player->PlayerCameraManager)
		{
			Player->PlayerCameraManager->StartCameraFade(1.0f, 0.0f, Seconds, FLinearColor(1.0f, 0.96f, 0.88f), false, false);
		}
	}
}

void FRdtStory::PrepareHall(int32 Rest)
{
	ARdtBalai::Build(Game.GetWorld());
	House.Balai = FBalaiSim();
	House.BalaiNow = FBalaiInput();
	House.bSeated = House.bShade = House.bSwapped = false;
	ADamarCharacter* Damar = House.Damar.Get();
	Damar->GetCharacterMovement()->StopMovementImmediately();
	Damar->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
	const FVector Stand = Rest > 0 ? ByTable : Arrive;
	Damar->SetActorLocationAndRotation(ARdtBalai::At(Stand) + FVector(0.0, 0.0, 99.0), FRotator(0.0, 130.0, 0.0), false, nullptr, ETeleportType::TeleportPhysics);
	Damar->GetController()->SetControlRotation(FRotator(-10.0, 130.0, 0.0));
	House.Kirana->SetActorLocation(Room(-150.0, 60.0, 99.0), false, nullptr, ETeleportType::TeleportPhysics);
	House.Balai.bEasy = Game.IsAgain();
	if (Rest > 0)
	{
		// Diulang di tengah: rumahnya sudah di meja, dan rombongan yang sudah keluar tidak diulang.
		House.House->Park(ARdtBalai::GetSeat());
		House.Balai.Start(FMath::Clamp(Rest, 0, FBalaiSim::Rounds - 1));
		House.bSeated = House.bShade = true;
		Done.Append({TEXT("tiba di balai"), TEXT("raksasa"), TEXT("anak pertama")});
	}
	else if (!House.bCarried)
	{
		House.House->AttachToCarrier(Damar, true);
	}
}

void FRdtStory::EnterHall()
{
	ApplySky();
	SetMist(0.05);
	HallWait = 0.0;
}

void FRdtStory::SeatHouse()
{
	House.House->Park(ARdtBalai::GetSeat());
	House.Balai.Start(0);
	House.bSeated = House.bShade = true;
	RdtAsset::Vary(Game.GetWorld(), TEXT("bentur_kayu"), 3, 0.7f, 0.0f, 0.8f);
}

void FRdtStory::TickHall(float DeltaTime)
{
	if (Once(TEXT("tiba di balai")))
	{
		PlayHall();
		return;
	}
	if (House.bSeated && Once(TEXT("raksasa")))
	{
		PlayGiant();
		return;
	}
	const bool bFree = Lines.Num() == 0;
	HallWait += DeltaTime;
	if (!House.bSeated)
	{
		if (bFree && HallWait > 24.0 && Once(TEXT("pegal di balai")))
		{
			Say({TEXT("K?Kamu mau ngangkat terpal sambil bawa rumah?"), TEXT("D Iya, iya. Kutaruh dulu. Itu ada meja.")});
		}
		return;
	}
	EBalaiEvent Event;
	while (House.Balai.Take(Event))
	{
		HearHall(Event);
		if (Game.GetScene())
		{
			return;
		}
	}
	const FBalaiSim& Sim = House.Balai;
	if (bFree && Sim.Size < FBalaiSim::Small && HallWait > 14.0 && Sim.GetInside() == 0 && Once(TEXT("bayangan kecil")))
	{
		Say({TEXT("D Bayanganmu kekecilan, Kir. Anaknya merem lagi."), TEXT("K?Maju ke lampunya, ya?")});
	}
	else if (bFree && House.BalaiNow.Pole < 0 && HallWait > 22.0 && Sim.GetInside() == 0 && Once(TEXT("terpal berat")))
	{
		Say({TEXT("K Dia udah bangun, tapi terpalnya nutupin jalan."), TEXT("D Tiangnya rebah semua. Kuangkat satu-satu.")});
	}
}

void FRdtStory::HearHall(EBalaiEvent Event)
{
	const UWorld* World = Game.GetWorld();
	const FBalaiSim& Sim = House.Balai;
	const bool bFree = Lines.Num() == 0;
	switch (Event)
	{
	case EBalaiEvent::Follow:
		HallWait = 0.0;
		RdtAsset::Vary(World, TEXT("langkah_karpet"), 4, 0.4f, 0.0f, 1.3f);
		if (Once(TEXT("anak ikut")))
		{
			Interrupt({TEXT("K+Dia ngikutin aku! Sini, sini..."), TEXT("D Jangan cepat-cepat. Langkahnya kecil.")});
		}
		break;
	case EBalaiEvent::Scared:
		RdtAsset::Play(World, TEXT("geram"), 0.25f, 1.7f);
		if (Once(TEXT("bayangan seram")))
		{
			Interrupt({TEXT("K?Kok dia mundur?"), TEXT("D Kegedean, Kir! Kamu kayak mau makan orang.")});
		}
		break;
	case EBalaiEvent::Duck:
		RdtAsset::Vary(World, TEXT("daun_gugur"), 1, 0.4f, 0.0f, 0.7f);
		if (Once(TEXT("anak jongkok")))
		{
			Interrupt({TEXT("K!Dam, terpalnya turun! Dia jongkok di bawahnya!"), TEXT("D Bentar, aku pindah tiang!")});
		}
		break;
	case EBalaiEvent::Topple:
		RdtAsset::Vary(World, TEXT("bentur_kayu"), 3, 0.9f, 0.0f, 0.7f);
		House.Quake = FMath::Max(House.Quake, 0.3);
		ARdtPuffs::Dust(World, House.Damar->GetActorLocation(), FVector(40.0, 40.0, 30.0), 14, 12.0f, 110.0f);
		Game.Harm(true);
		break;
	case EBalaiEvent::Burnt:
		RdtAsset::Play(World, TEXT("menyusut"), 0.5f, 1.3f);
		Game.Harm(false, EHurt::Heat);
		if (Once(TEXT("kepanasan lampu")))
		{
			Interrupt({TEXT("K!Panas! Lampunya panas banget!"), TEXT("D Jangan nempel ke lampu, Kir!")});
		}
		break;
	case EBalaiEvent::Tired:
		RdtPad::Rumble(House.Damar.Get(), 0.6f, 0.4f);
		RdtAsset::Vary(World, TEXT("derit"), 1, 0.6f, 0.0f, 0.8f);
		if (Once(TEXT("lengan habis")))
		{
			Interrupt({TEXT("D!Tanganku! Lepas dulu, nggak kuat!"), TEXT("K Dari jam tiga nggendong rumah, sih.")});
		}
		else if (bFree && Sim.Round == 2 && Once(TEXT("lengan gemetar")))
		{
			Say({TEXT("K?Dam, tanganmu gemetar."), TEXT("D Nggak. Dingin aja.")});
		}
		break;
	case EBalaiEvent::Out:
		RdtAsset::Play(World, TEXT("dapat"), 0.45f, 1.0f + 0.05f * Sim.Kids.Num());
		if (Once(TEXT("anak pertama")))
		{
			Interrupt({TEXT("D+Keluar satu! Langsung nemplok ke bapaknya."), TEXT("K+Dadah, raksasanya pamit dulu!")});
		}
		break;
	case EBalaiEvent::Cat:
		RdtAsset::Vary(World, TEXT("langkah_raksasa"), 1, 0.35f, 0.0f, 1.2f);
		if (Once(TEXT("bayangan kucing")))
		{
			Interrupt({TEXT("K?Dam. Itu bukan bayanganku."), TEXT("D Paling kucing lewat depan lampu."), TEXT("K?Kucing apa segede itu?")});
		}
		break;
	case EBalaiEvent::CatGone:
		if (Once(TEXT("kucing pergi")))
		{
			Say({TEXT("J~Aku nggak lihat apa-apa. Lanjut."), TEXT("K Anak-anaknya malah ketawa. Yuk, lihat sini lagi!")});
		}
		break;
	case EBalaiEvent::Round:
		HallWait = 0.0;
		Game.GetProgress()->NightRest = Sim.Round;
		Game.GetProgress()->Store();
		if (Sim.Round == 1 && Once(TEXT("rombongan dua")))
		{
			Say({TEXT("K Masih ada lagi. Tiga, sarungnya numpuk."), TEXT("D Bangunin sekalian. Tungguin yang paling belakang, ya.")});
		}
		else if (Sim.Round == 2 && Once(TEXT("rombongan tiga")))
		{
			Say({TEXT("D Tinggal tiga yang di pojok."), TEXT("K?Kuat, kan?"), TEXT("D Kuat.")});
		}
		break;
	case EBalaiEvent::Done:
		PlaySwap();
		break;
	default:
		break;
	}
}

void FRdtStory::PlayHall()
{
	ADamarCharacter* Damar = House.Damar.Get();
	AKiranaCharacter* Kirana = House.Kirana.Get();
	UWorld* World = Game.GetWorld();
	SceneSong = 0.4f;
	const auto Eyes = [](double X, double Y, double Z) { return ARdtBalai::At(Arrive) + FVector(X, Y, Z); };
	TArray<FRdtShot> Shots;
	FRdtShot Out = Film(5.0, {At(600.0, -1130.0, 190.0), At(580.0, -1090.0, 200.0), At(1060.0, -720.0, 110.0), At(960.0, -670.0, 130.0), 58.0f, 52.0f},
		{TEXT("K+Hujaaan! Hujannya dari bawah!"), TEXT("D+Keluar airnya, Kir! Berhasil!")});
	Out.FadeIn = 0.8f;
	Out.Begin = [Damar, World]
	{
		FRdtScene::Place(Damar, At(Arrive.X, Arrive.Y, 0.0), 160.0);
		RdtAsset::Play(World, TEXT("cebur"), 0.8f, 0.9f);
	};
	Out.Act = [World, Last = -1.0](double Time) mutable
	{
		if (Time - Last > 0.16 && Time < 4.0)
		{
			Last = Time;
			ARdtPuffs::Splash(World, At(1240.0, -860.0, 110.0), 46.0f, 9, 9.0f, float(FMath::Lerp(420.0, 160.0, Time / 4.0)));
		}
	};
	Shots.Add(MoveTemp(Out));
	FRdtShot Sun = Film(6.0, {Eyes(190.0, -250.0, 190.0), Eyes(240.0, -330.0, 270.0), At(380.0, 180.0, 170.0), At(380.0, 260.0, 190.0), 60.0f, 56.0f},
		{TEXT("K?Dam. Itu matahari."), TEXT("D?Kita keluar di belakang balai. Kok ramai banget?"), TEXT("K Tratagnya ambruk. Kena luapan parit tadi.")});
	Sun.Begin = [Damar] { Damar->Watch = At(400.0, 100.0, 150.0); };
	Shots.Add(MoveTemp(Sun));
	FRdtShot Mats = Film(6.0, {At(-520.0, -330.0, 210.0), At(-470.0, -300.0, 190.0), At(-250.0, 10.0, 50.0), At(-200.0, 10.0, 60.0), 54.0f, 48.0f},
		{TEXT("K?Itu anak-anak, ya? Yang bungkus sarung?"), TEXT("D Habis nonton layar tancap, ketiduran di dalam."), TEXT("D Bapaknya manggil dari luar. Nggak ada yang berani lewat, gelap.")});
	Shots.Add(MoveTemp(Mats));
	FRdtShot Hum = Film(6.0, {At(-40.0, -1000.0, 165.0), At(-65.0, -970.0, 160.0), At(-310.0, -770.0, 112.0), At(-310.0, -770.0, 114.0), 46.0f, 42.0f},
		{TEXT("K?Dengar nggak? Ibu itu nyanyi."), TEXT("D Itu lagunya Nenek."), TEXT("K?Kok berhenti di tengah?"), TEXT("D~Nunggu yang nyaut. Dulu Nenek yang nyaut.")});
	Hum.Begin = [World] { RdtAsset::Play(World, TEXT("tuntas"), 0.5f, 0.75f); };
	Shots.Add(MoveTemp(Hum));
	FRdtShot Lamp = Film(5.0, {At(700.0, -1010.0, 210.0), At(660.0, -1000.0, 200.0), At(430.0, -700.0, 110.0), At(430.0, -500.0, 170.0), 56.0f, 52.0f},
		{TEXT("K?Proyektornya masih nyala?"), TEXT("D Filmnya habis, orangnya keburu panik."), TEXT("D Aku bantu angkat terpalnya. Kamu kutaruh di meja dulu, ya.")});
	Lamp.Begin = [Kirana] { FRdtScene::Place(Kirana, Room(-150.0, 60.0, 0.0), 90.0); };
	Shots.Add(MoveTemp(Lamp));
	Game.PlayScene(TEXT("balai"), MoveTemp(Shots), [Damar]
	{
		Damar->Watch.Reset();
		FRdtScene::Place(Damar, At(Arrive.X, Arrive.Y, 0.0), 160.0);
		Damar->GetController()->SetControlRotation(FRotator(-10.0, 160.0, 0.0));
	});
}

void FRdtStory::PlayGiant()
{
	ADamarCharacter* Damar = House.Damar.Get();
	AKiranaCharacter* Kirana = House.Kirana.Get();
	UWorld* World = Game.GetWorld();
	SceneSong = 0.4f;
	House.Balai.Shadow = 430.0;
	House.Balai.Size = 0.95;
	const FTransform View = ARdtBalai::GetView();
	TArray<FRdtShot> Shots;
	FRdtShot Huge = Film(5.0, {View.GetLocation(), View.GetLocation() + FVector(0.0, 130.0, -20.0), At(430.0, 600.0, 400.0), At(430.0, 600.0, 460.0), 64.0f, 58.0f},
		{TEXT("K!AAA! Dam! Ada raksasa di layar!"), TEXT("D Itu kamu, Kir."), TEXT("K?...Itu aku?")});
	Huge.Begin = [this, Damar, Kirana, World]
	{
		FRdtScene::Place(Damar, At(ByTable.X, ByTable.Y, 0.0), 90.0);
		FRdtScene::Place(Kirana, Room(-150.0, 120.0, 0.0), 90.0);
		Damar->Watch = At(430.0, 640.0, 500.0);
		RdtAsset::Vary(World, TEXT("langkah_raksasa"), 1, 0.5f, 0.0f, 0.9f);
	};
	Shots.Add(MoveTemp(Huge));
	FRdtShot Wave = Film(5.5, {At(-560.0, -260.0, 150.0), At(-520.0, -250.0, 160.0), At(-60.0, 200.0, 170.0), At(100.0, 420.0, 260.0), 62.0f, 58.0f},
		{TEXT("K+Aku gedeee! Lihat, tanganku segede pohon!"), TEXT("D Eh, ada yang bangun. Dia nengok ke layarnya."), TEXT("K+Halo! Ikut raksasa, yuk!")});
	Wave.Act = [this](double Time)
	{
		House.Balai.Size = FMath::Lerp(0.95, 0.5, FMath::SmoothStep(0.0, 2.5, Time));
		House.Balai.Shadow = FMath::Lerp(430.0, 60.0, FMath::SmoothStep(0.0, 4.0, Time));
	};
	Shots.Add(MoveTemp(Wave));
	Game.PlayScene(TEXT("raksasa"), MoveTemp(Shots), [this, Damar]
	{
		Damar->Watch.Reset();
		House.Balai.Shadow = -60.0;
		House.Balai.Size = 0.2;
		HallWait = 0.0;
		FRdtScene::Place(Damar, At(ByTable.X, ByTable.Y + 40.0, 0.0), 110.0);
		Damar->GetController()->SetControlRotation(FRotator(-8.0, 110.0, 0.0));
	});
}

void FRdtStory::PlaySwap()
{
	ADamarCharacter* Damar = House.Damar.Get();
	AKiranaCharacter* Kirana = House.Kirana.Get();
	UWorld* World = Game.GetWorld();
	House.bShade = false;
	SceneSong = 0.5f;
	Hush();
	const TSharedRef<FRdtHands> Hands = MakeShared<FRdtHands>();
	const FVector Behind = At(ARdtBalai::Table.X, ARdtBalai::Table.Y, 0.0) + FVector(-20.0, 118.0, 0.0);
	TArray<FRdtShot> Shots;
	FRdtShot Cheer = Film(5.5, {At(1560.0, -520.0, 230.0), At(1500.0, -470.0, 250.0), At(1000.0, 60.0, 120.0), At(700.0, 80.0, 170.0), 58.0f, 54.0f},
		{TEXT("K+Keluar semua! Tratagnya berdiri lagi!"), TEXT("D Bapak-bapaknya udah megang tiangnya. Beres."), TEXT("K?Raksasanya nggak dikasih tepuk tangan?")});
	Cheer.Begin = [World, Damar]
	{
		ARdtBalai::Build(World)->Raise();
		RdtAsset::Play(World, TEXT("tuntas"), 0.6f);
		FRdtScene::Place(Damar, At(700.0, -330.0, 0.0), 90.0);
	};
	Shots.Add(MoveTemp(Cheer));
	FRdtShot Horn = Film(6.0, {At(330.0, -240.0, 170.0), At(350.0, -270.0, 165.0), Behind + FVector(0.0, -60.0, 110.0), Behind + FVector(0.0, -60.0, 112.0), 50.0f, 44.0f},
		{TEXT("D Itu klaksonnya Bang Togar. Dia mau nganter layangan pesta ke atas."), TEXT("K?Ke pohon? Kita nebeng, dong!"), TEXT("D Bentar... rumahnya kuangkat dulu.")});
	Horn.Begin = [World, Damar, Behind]
	{
		RdtAsset::Play(World, TEXT("klakson"), 0.45f);
		FRdtScene::Place(Damar, Behind, -90.0);
	};
	Horn.Act = [this, Damar](double Time)
	{
		Damar->Watch = House.House->GetActorLocation() + FVector(0.0, 0.0, 20.0);
		Damar->Stumble = Time > 2.0 ? 0.35 : 0.0;
	};
	Shots.Add(MoveTemp(Horn));
	FRdtShot Hold = Film(6.5, {}, {TEXT("K?Dam. Tanganmu gemetar banget."), TEXT("D~...Iya."), TEXT("K Sini. Jarimu aja."), TEXT("D~Kir, aku capek."), TEXT("K~Gantian, ya.")});
	Hold.Share = 0.5;
	Hold.Track = [this](FRdtMove& Camera)
	{
		const auto Above = [Outer = House.House->Tilted->GetComponentTransform()](double X, double Y, double Z) { return Outer.TransformPosition(FVector(X, Y, Z)); };
		Camera = {Above(270.0, 760.0, 330.0), Above(250.0, 730.0, 315.0), Above(-128.0, 300.0, 150.0), Above(-120.0, 310.0, 150.0), 32.0f, 29.0f};
	};
	Hold.Other = {Room(10.0, 40.0, 165.0), Room(-5.0, 55.0, 162.0), Room(-150.0, 210.0, 124.0), Room(-148.0, 222.0, 128.0), 58.0f, 50.0f};
	Hold.Begin = [this, World, Hands, Kirana, Damar]
	{
		Damar->Stumble = 0.0;
		FRdtScene::Place(Kirana, Room(-150.0, 120.0, 0.0), 90.0);
		Hands->Make(World);
	};
	Hold.Act = [this, World, Hands, bHums = false](double Time) mutable
	{
		// Kali ini tidak ada yang menarik tangannya kembali.
		Hands->Reach = FMath::SmoothStep(0.0, 0.8, Time);
		Hands->Leak = FMath::SmoothStep(3.0, 9.0, Time);
		Hands->Show(House, Time > 1.0);
		if (Time > 3.0 && !bHums)
		{
			bHums = true;
			RdtAsset::Play(World, TEXT("menyusut"), 0.8f, 1.2f);
			House.Quake = FMath::Max(House.Quake, 1.2);
		}
	};
	Shots.Add(MoveTemp(Hold));
	FRdtShot Inside = Film(5.0, {Room(330.0, -40.0, 175.0), Room(290.0, -30.0, 168.0), Room(-60.0, 60.0, 120.0), Room(-60.0, 60.0, 128.0), 62.0f, 56.0f},
		{TEXT("D?...Kir? Kok ada sofa?"), TEXT("D!Aku di dalam! Aku di dalam rumah!")});
	Inside.Share = 0.0;
	Inside.Begin = [this, World, Hands, Behind, Damar]
	{
		Hands->Drop(House);
		Trade(true, Behind);
		Flash(0.9f);
		RdtAsset::Play(World, TEXT("brak"), 0.5f, 1.4f);
		Damar->GetBody()->Mood = int32(ERdtMood::Surprised);
	};
	Inside.Act = [Damar](double Time) { Damar->Watch = Time < 2.0 ? Room(-300.0, 60.0, 90.0) : Room(300.0, 100.0, 250.0); };
	Shots.Add(MoveTemp(Inside));
	FRdtShot Outside = Film(6.0, {At(300.0, -260.0, 150.0), At(330.0, -290.0, 150.0), Behind + FVector(0.0, -40.0, 112.0), Behind + FVector(0.0, -40.0, 112.0), 52.0f, 46.0f},
		{TEXT("K!Dam! Aku di luar! Kakiku kena rumput!"), TEXT("K?Rumahnya kecil banget. Kamu kecil banget!"), TEXT("D Baru tahu, kan?"), TEXT("K+Oke. Sekarang aku yang bawa. Pegangan!")});
	Outside.Begin = [Kirana, World]
	{
		Kirana->Watch = At(ARdtBalai::Table.X, ARdtBalai::Table.Y, 110.0);
		RdtAsset::Play(World, TEXT("kaget_kirana"), 0.6f);
	};
	Outside.FadeOut = 0.6f;
	Shots.Add(MoveTemp(Outside));
	Game.PlayScene(TEXT("tukar"), MoveTemp(Shots), [this, Damar, Kirana, Hands]
	{
		Hands->Drop(House);
		Kirana->Watch.Reset();
		Damar->Stumble = 0.0;
		SceneSong = 0.0f;
		PrepareRide(0);
		Enter(EStoryBeat::Angkot);
	});
}

void FRdtStory::Trade(bool bSwapped, const FVector& Outside)
{
	ADamarCharacter* Damar = House.Damar.Get();
	AKiranaCharacter* Kirana = House.Kirana.Get();
	for (ARdtCharacter* Person : {static_cast<ARdtCharacter*>(Damar), static_cast<ARdtCharacter*>(Kirana)})
	{
		Person->GetCharacterMovement()->StopMovementImmediately();
		Person->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
		Person->Watch.Reset();
	}
	House.bSwapped = House.bOutside = bSwapped;
	House.bShade = House.bAttic = false;
	House.Tilt = FVector2D::ZeroVector;
	const FVector In = Room(-60.0, 60.0, 0.0);
	FRdtScene::Place(Damar, bSwapped ? In : Outside, bSwapped ? 40.0 : 0.0);
	FRdtScene::Place(Kirana, bSwapped ? Outside : In, bSwapped ? -90.0 : 40.0);
}

FString FRdtStory::GetHallObjective(bool bDamar) const
{
	if (!House.bSeated)
	{
		return bDamar ? FString(TEXT("Taruh rumahnya di meja proyektor")) : FString(TEXT("Lihat apa yang terjadi di balai"));
	}
	const int32 Left = House.Balai.GetLeft();
	return bDamar ? FString::Printf(TEXT("Angkat terpalnya biar anak-anak bisa lewat, tinggal %d"), Left) : FString::Printf(TEXT("Tuntun anak-anak keluar pakai bayanganmu, tinggal %d"), Left);
}

TOptional<FVector> FRdtStory::GetHallGoal(bool bDamar) const
{
	return bDamar && !House.bSeated ? ARdtBalai::At(ARdtBalai::Table) + FVector(0.0, 0.0, 30.0) : TOptional<FVector>();
}

TPair<FString, FString> FRdtStory::GetHallHow(bool bDamar) const
{
	using FHow = TPair<FString, FString>;
	if (!House.bSeated)
	{
		return bDamar ? FHow(TEXT("{P}"), TEXT("dekati mejanya, lalu taruh")) : FHow(FString(), TEXT("Sambil nunggu, lihat-lihat dulu"));
	}
	return !bDamar ? FHow(TEXT("{WASD}"), TEXT("samping menggeser, maju membesar, mundur mengecil"))
		: House.BalaiNow.Pole >= 0 ? FHow(TEXT("{IJKL}"), TEXT("tegakkan tiangnya kalau oleng")) : FHow(TEXT("{P}"), TEXT("dekati tiangnya, lalu angkat"));
}

TPair<const TCHAR*, const TCHAR*> FRdtStory::GetHallHint() const
{
	if (!House.bSeated)
	{
		return {TEXT("J Taruh dulu rumahnya. Tanganmu cuma dua."), TEXT("J Mejanya yang di depan lampu itu.")};
	}
	return {TEXT("J Anak kecil itu takut sama yang besar, dan nggak lihat yang kecil."), TEXT("J Tanganmu nggak kuat lama, Dam. Biar mereka berhenti dulu di sela tiang.")};
}
