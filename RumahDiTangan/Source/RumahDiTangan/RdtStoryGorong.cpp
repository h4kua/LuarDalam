// Gorong-gorong kampung: jalan keluar satu-satunya dari sumur tua, dan sumbat akar di ujungnya yang membuat parit di atas meluap. Sampai mereka terseret keluar ke belakang balai.
#include "GameFramework/CharacterMovementComponent.h"
#include "HouseCarried.h"
#include "RdtBody.h"
#include "RdtCharacters.h"
#include "RdtGameMode.h"
#include "RdtMath.h"
#include "RdtPad.h"
#include "RdtPipe.h"
#include "RdtPuffs.h"
#include "RdtScene.h"
#include "RdtSound.h"
#include "RdtStory.h"
#include "RumahDiTangan.h"

namespace
{
	FRdtShot Film(double Length, const FRdtMove& Camera, std::initializer_list<const TCHAR*> Lines = {})
	{
		FRdtShot Shot;
		Shot.Length = Length;
		Shot.Camera = Camera;
		Shot.Lines = Lines;
		return Shot;
	}

	FVector At(double X, double Y, double Z) { return ARdtPipe::At(FVector(X, Y, Z)); }
	FVector Room(double X, double Y, double Z) { return ARdtPipe::Room(FVector(X, Y, Z)); }
}

void FRdtStory::PreparePipe(int32 Rest)
{
	ARdtPipe::Build(Game.GetWorld());
	House.Pipe.StartAt(Rest);
	House.PipeNow = FPipeInput();
	House.bSwapped = false;
	House.Tilt = FVector2D::ZeroVector;
	ADamarCharacter* Damar = House.Damar.Get();
	Damar->GetCharacterMovement()->StopMovementImmediately();
	Damar->GetCharacterMovement()->SetMovementMode(MOVE_Flying);
	Damar->SetActorLocationAndRotation(At(House.Pipe.X - 101.0, 0.0, ARdtPipe::Mud + 98.0), FRotator::ZeroRotator, false, nullptr, ETeleportType::TeleportPhysics);
	Damar->GetController()->SetControlRotation(FRotator(-10.0, 0.0, 0.0));
	AKiranaCharacter* Kirana = House.Kirana.Get();
	Kirana->GetCharacterMovement()->StopMovementImmediately();
	Kirana->GetCharacterMovement()->SetMovementMode(MOVE_Flying);
	Kirana->SetActorLocationAndRotation(Room(House.Pipe.Self.X, House.Pipe.Self.Y, House.Pipe.Self.Z - FPipeSim::Body + 96.0), FRotator::ZeroRotator, false, nullptr, ETeleportType::TeleportPhysics);
	if (Rest > 0)
	{
		Done.Append({TEXT("masuk gorong"), TEXT("mentok pertama"), TEXT("guling pertama")});
	}
}

void FRdtStory::EnterPipe()
{
	SetCave(true);
	SetMist(0.0);
	PipeWait = 0.0;
}

void FRdtStory::TickPipe(float DeltaTime)
{
	if (Once(TEXT("masuk gorong")))
	{
		PlayPipe();
		return;
	}
	EPipeEvent Event;
	while (House.Pipe.Take(Event))
	{
		HearPipe(Event);
		if (Game.GetScene())
		{
			return;
		}
	}
	const FPipeSim& Sim = House.Pipe;
	PipeWait += DeltaTime;
	if (Lines.Num() > 0 || Sim.Rolling != 0)
	{
		return;
	}
	if (Sim.Stage == EPipeStage::Crawl && Sim.SideAt(0) == 2 && Once(TEXT("jalan di plafon")))
	{
		Say({TEXT("K+Dam! Aku berdiri di plafon!"), TEXT("D?Enak nggak?"), TEXT("K Pantesan cicak betah.")});
	}
	else if (Sim.Gate == 2 && !Sim.bStuck && Once(TEXT("pusing nggak")))
	{
		Say({TEXT("D?Kir, kamu pusing nggak?"), TEXT("K Pusing. Tapi jangan berhenti, nanti malah kerasa.")});
	}
	else if (Sim.Gate == 4 && !Sim.bStuck && Once(TEXT("hujan berhenti")))
	{
		Say({TEXT("D?Di atas udah terang belum, ya?"), TEXT("K Dari sini mana kelihatan."), TEXT("D~Rasanya udah seminggu kita di bawah.")});
	}
}

void FRdtStory::HearPipe(EPipeEvent Event)
{
	UWorld* World = Game.GetWorld();
	const FPipeSim& Sim = House.Pipe;
	const ADamarCharacter* Damar = House.Damar.Get();
	const AKiranaCharacter* Kirana = House.Kirana.Get();
	const ARdtPipe* Pipe = ARdtPipe::Find(World);
	const FVector Here = Pipe ? Pipe->GetHouse().GetLocation() : FVector::ZeroVector;
	switch (Event)
	{
	case EPipeEvent::Sunk:
		RdtAsset::Vary(World, TEXT("bentur_lunak"), 3, 0.9f, 0.0f, 0.6f);
		RdtPad::Rumble(Damar, 0.6f, 0.25f);
		House.Quake = FMath::Max(House.Quake, 0.2);
		ARdtPuffs::Splash(World, Here - FVector(0.0, 0.0, 14.0), 20.0f, 20, 2.2f, 60.0f);
		PipeWait = 0.0;
		if (Once(TEXT("amblas pertama")))
		{
			Interrupt({TEXT("D!Amblas! Lumpurnya nyedot."), TEXT("K?Terus aku ngapain?"), TEXT("D Lompat di depan, di sisi yang naik. Pas aku dorong!")});
		}
		break;
	case EPipeEvent::Heave:
		RdtAsset::Vary(World, TEXT("bentur_kayu"), 3, 0.7f, 0.0f, 0.75f);
		RdtPad::Rumble(Damar, 0.5f, 0.15f);
		RdtPad::Rumble(Kirana, 0.4f, 0.12f);
		House.Quake = FMath::Max(House.Quake, 0.3);
		ARdtPuffs::Splash(World, Here + FVector(-24.0, 0.0, -14.0), 14.0f, 16, 1.8f, 110.0f);
		break;
	case EPipeEvent::Free:
		RdtAsset::Play(World, TEXT("cebur"), 0.4f, 1.5f);
		PipeWait = 0.0;
		if (Once(TEXT("lepas lumpur")))
		{
			Interrupt({TEXT("K+Jalan lagi!"), TEXT("D+Berat juga kamu, ya."), TEXT("K!Heh!")});
		}
		break;
	case EPipeEvent::Stuck:
		RdtAsset::Vary(World, TEXT("bentur_kayu"), 3, 0.7f, 0.0f, 0.8f);
		RdtPad::Rumble(Damar, 0.5f, 0.15f);
		House.Quake = FMath::Max(House.Quake, 0.25);
		PipeWait = 0.0;
		if (Once(TEXT("mentok pertama")))
		{
			Interrupt({TEXT("D!Mentok! Atapnya nyangkut."), TEXT("D Lubangnya nyisa di sebelah kanan. Rumahnya harus miring ke sana."), TEXT("K?Sebentar. Kalau dinding kanan jadi lantai, airnya masuk lewat jendela situ, dong?")});
		}
		break;
	case EPipeEvent::Roll:
		RdtAsset::Vary(World, TEXT("geser"), 1, 0.8f, 0.0f, 0.75f);
		RdtAsset::Vary(World, TEXT("derit"), 1, 0.5f, 0.0f, 0.8f);
		RdtPad::Rumble(Damar, 0.4f, 0.6f);
		RdtPad::Rumble(Kirana, 0.3f, 0.6f);
		break;
	case EPipeEvent::Landed:
		RdtAsset::Vary(World, TEXT("bentur_kayu"), 3, 0.9f, 0.0f, 0.65f);
		RdtPad::Rumble(Damar, 0.7f, 0.2f);
		RdtPad::Rumble(Kirana, 0.8f, 0.25f);
		House.Quake = FMath::Max(House.Quake, 0.45);
		ARdtPuffs::Splash(World, Here - FVector(0.0, 0.0, 16.0), 22.0f, 28, 1.8f, 120.0f);
		PipeWait = 0.0;
		if (Once(TEXT("guling pertama")))
		{
			Interrupt({TEXT("K!Dinding jadi lantai! Aku nginjek rak buku!"), TEXT("D+Masih hidup, kan?"), TEXT("K+Lagi! Eh, jangan. Palangnya dulu!")});
		}
		break;
	case EPipeEvent::Passed:
		RdtAsset::Play(World, TEXT("dapat"), 0.35f, 1.0f);
		PipeWait = 0.0;
		Game.GetProgress()->NightRest = Sim.Gate;
		Game.GetProgress()->Store();
		if (Sim.Gate == 1 && Once(TEXT("celah pertama")))
		{
			Say({TEXT("D+Lewat! Betonnya langsung ambrol, tuh."), TEXT("K?Masih ada lagi?"), TEXT("D Masih. Airnya juga mulai ada.")});
		}
		break;
	case EPipeEvent::Gush:
		RdtAsset::Play(World, TEXT("cebur"), 0.6f, 1.2f);
		RdtPad::Rumble(Kirana, 0.7f, 0.3f);
		House.Quake = FMath::Max(House.Quake, 0.4);
		if (Once(TEXT("belum dipalang")))
		{
			Interrupt({TEXT("K!Airnya masuk! Jendela situ belum kupalang!"), TEXT("D Kubalikin dulu. Bilang kalau udah.")});
		}
		break;
	case EPipeEvent::Clang:
		RdtAsset::Vary(World, TEXT("bentur_logam"), 3, 0.9f, 0.0f, 0.8f);
		RdtPad::Rumble(Damar, 0.8f, 0.2f);
		House.Quake = FMath::Max(House.Quake, 0.3);
		if (Once(TEXT("kena pipa")))
		{
			Interrupt({TEXT("D!Aduh, ada pipa besi. Nggak bisa ke situ."), TEXT("K?Terus?"), TEXT("D Muter jauh. Siap-siap lari.")});
		}
		else
		{
			// Sekali tanda bahaya, sesudahnya batu lapuk di langit-langitnya rontok ke kepala Damar.
			RdtAsset::Vary(World, TEXT("bentur_keramik"), 3, 0.7f, 0.0f, 0.7f);
			ARdtPuffs::Dust(World, Damar->GetActorLocation() + FVector(0.0, 0.0, 30.0), FVector(20.0, 24.0, 10.0), 16, 9.0f, 60.0f);
			ARdtPuffs::Stones(World, FVector(FVector2D(Damar->GetActorLocation()) + FVector2D(34.0, 0.0), ARdtPipe::At(FVector::ZeroVector).Z + 38.0), ARdtPipe::At(FVector::ZeroVector).Z + 80.0, ARdtPipe::At(FVector::ZeroVector).Z + ARdtPipe::Mud + 3.0, 9);
			Game.Harm(true);
		}
		break;
	case EPipeEvent::BarOff:
		RdtAsset::Vary(World, TEXT("bentur_kayu"), 3, 0.4f, 0.0f, 1.4f);
		RdtPad::Rumble(Kirana, 0.25f, 0.08f);
		if (Sim.Gate > 0 && Once(TEXT("palang dicabut")))
		{
			Interrupt({TEXT("K!Yang bawah nyemprot! Cepetan, Dam!")});
		}
		break;
	case EPipeEvent::BarOn:
		RdtAsset::Play(World, TEXT("jepret"), 0.45f, 0.75f);
		RdtAsset::Vary(World, TEXT("bentur_kayu"), 3, 0.5f, 0.0f, 1.1f);
		RdtPad::Rumble(Kirana, 0.35f, 0.1f);
		break;
	case EPipeEvent::Flood:
		RdtAsset::Play(World, TEXT("cebur"), 0.8f, 0.8f);
		RdtPad::Rumble(Damar, 0.6f, 0.5f);
		RdtPad::Rumble(Kirana, 0.8f, 0.5f);
		House.Kirana->GoOut(EOut::Drown);
		if (Once(TEXT("kebanjiran")))
		{
			Interrupt({TEXT("K!Kelelep! Angkat, Dam, angkat!"), TEXT("D Udah, airnya kubuang. Ulang dari sini, pelan-pelan.")});
		}
		break;
	case EPipeEvent::Plug:
		RdtAsset::Vary(World, TEXT("bentur_lunak"), 3, 0.9f, 0.0f, 0.6f);
		RdtPad::Rumble(Damar, 0.6f, 0.3f);
		PipeWait = 0.0;
		Game.GetProgress()->NightRest = Sim.Gate;
		Game.GetProgress()->Store();
		if (Once(TEXT("ketemu sumbat")))
		{
			Interrupt({TEXT("D!Ini dia sumbatnya. Rumahnya masuk, kejepit pas."), TEXT("K Di luar jendela ada akar disimpul. Gede banget."), TEXT("D Dari sini gelap. Aku nggak lihat apa-apa."), TEXT("D~Ikut kamu aja, Kir. Kiri apa kanan?")});
		}
		break;
	case EPipeEvent::Knot:
		RdtAsset::Play(World, TEXT("akar_putus"), 0.9f);
		RdtPad::Rumble(Damar, 0.7f, 0.3f);
		RdtPad::Rumble(Kirana, 0.9f, 0.3f);
		House.Quake = FMath::Max(House.Quake, 0.6);
		PipeWait = 0.0;
		if (Sim.Knot == 1 && Once(TEXT("simpul satu")))
		{
			Interrupt({TEXT("K+Lepas! Masih ada lagi, tempatnya pindah."), TEXT("D Sebut aja ke mana.")});
		}
		else if (Sim.Knot == 2 && Once(TEXT("simpul dua")))
		{
			Interrupt({TEXT("D!Goyang, Kir! Airnya nyembur dari pinggir!"), TEXT("K!Tinggal satu!")});
		}
		break;
	case EPipeEvent::Slip:
		RdtAsset::Vary(World, TEXT("derit"), 1, 0.6f, 0.0f, 0.7f);
		if (Once(TEXT("simpul balik")))
		{
			Interrupt({TEXT("K!Yah, kenceng lagi! Tahan sumbatnya dari situ, Dam!")});
		}
		break;
	case EPipeEvent::Burst:
		// Sumbatnya lepas, akarnya ikut menarik tutup saluran di belakang, dan air parit yang selama ini tertahan masuk semua.
		RdtAsset::Play(World, TEXT("brak"), 1.0f, 0.8f);
		RdtAsset::Play(World, TEXT("cebur"), 0.9f, 0.6f);
		RdtPad::Rumble(Damar, 0.9f, 0.6f);
		RdtPad::Rumble(Kirana, 0.9f, 0.6f);
		House.Quake = FMath::Max(House.Quake, 0.9);
		ARdtPuffs::Splash(World, At(FPipeSim::End - 10.0, 0.0, 0.0), 50.0f, 60, 3.2f, 320.0f);
		PipeWait = 0.0;
		Game.GetProgress()->NightRest = FPipeSim::GetGates().Num() + 1;
		Game.GetProgress()->Store();
		if (Once(TEXT("dikejar air")))
		{
			Interrupt({TEXT("K+Copot! Sumbatnya hanyut!"), TEXT("D?Kok gemuruhnya dari belakang?"), TEXT("J Air parit. Dari tadi nunggu jalan, dia."), TEXT("D!Lari, Kir! Lari!")});
		}
		break;
	case EPipeEvent::Bump:
	{
		const FPipeSnag& Snag = FPipeSim::GetSnags()[Sim.Snag];
		RdtAsset::Vary(World, Snag.Kind == EPipeSnag::Hump ? TEXT("bentur_keramik") : TEXT("bentur_kayu"), 3, 0.9f, 0.0f, 0.7f);
		RdtPad::Rumble(Damar, 0.8f, 0.25f);
		RdtPad::Rumble(Kirana, 0.8f, 0.25f);
		House.Quake = FMath::Max(House.Quake, 0.7);
		ARdtPuffs::Splash(World, Here + FVector(26.0, 0.0, -12.0), 16.0f, 24, 2.2f, 170.0f);
		if (Snag.Kind == EPipeSnag::Hump && Once(TEXT("nyangkut gundukan")))
		{
			Interrupt({TEXT("D!Nyangkut di bawah! Rumahnya keberatan air!"), TEXT("K Kubuang lewat pintu depan!")});
		}
		else if (Snag.Kind == EPipeSnag::Roots && Once(TEXT("nyangkut akar")))
		{
			Interrupt({TEXT("D!Atapnya nyangkut akar! Kurang rendah!"), TEXT("K?Berarti diberatin? Bentar, palangnya kucabut!")});
		}
		else if (Snag.Kind == EPipeSnag::Heap && Once(TEXT("nyangkut sampah")))
		{
			Interrupt({TEXT("D!Ada sampah numpuk! Kugeser dulu!")});
		}
		break;
	}
	case EPipeEvent::Clear:
		RdtAsset::Vary(World, TEXT("wusss"), 1, 0.4f, 0.0f, 1.1f);
		PipeWait = 0.0;
		if (Sim.Snag == 3 && Once(TEXT("masih dikejar")))
		{
			Interrupt({TEXT("K?Masih di belakang airnya?"), TEXT("D!Masih! Jangan ditengok!")});
		}
		else if (Sim.Snag == 8 && Once(TEXT("mulai terang")))
		{
			Interrupt({TEXT("D!Aku lihat terang! Dikit lagi!"), TEXT("K!Kakiku udah kayak agar-agar!")});
		}
		break;
	case EPipeEvent::Door:
		RdtAsset::Vary(World, TEXT("bentur_kayu"), 3, 0.7f, 0.0f, 0.7f);
		RdtAsset::Play(World, TEXT("cebur"), 0.5f, 1.3f);
		RdtPad::Rumble(Kirana, 0.4f, 0.15f);
		break;
	case EPipeEvent::Caught:
		RdtAsset::Play(World, TEXT("cebur"), 1.0f, 0.55f);
		RdtPad::Rumble(Kirana, 0.9f, 0.6f);
		House.Quake = FMath::Max(House.Quake, 1.0);
		ARdtPuffs::Splash(World, Damar->GetActorLocation(), 60.0f, 68, 3.6f, 330.0f);
		Game.Harm(true, EHurt::Soaked);
		break;
	case EPipeEvent::Done:
		PlayBurst();
		break;
	default:
		break;
	}
}

void FRdtStory::PlayPipe()
{
	Hush();
	SceneSong = 0.4f;
	TArray<FRdtShot> Shots;
	FRdtShot In = Film(6.0, {At(330.0, 34.0, 26.0), At(290.0, 26.0, 18.0), At(80.0, 0.0, -14.0), At(80.0, 0.0, -10.0), 60.0f, 50.0f},
		{TEXT("D?Sumurnya ditutup papan dari atas. Jalannya tinggal ini."), TEXT("J Itu gorong-gorong kampung. Ujungnya di belakang balai."), TEXT("K?Airnya kok diam aja?")});
	In.FadeIn = 0.8f;
	In.Act = [this](double Time)
	{
		// Dari dasar sumur ia merangkak masuk sambil mendorong rumahnya, jadi pemain melihat sendiri lewat mana mereka pergi.
		const double Done = FMath::Clamp(Time / 3.6, 0.0, 1.0);
		House.Pipe.X = FPipeSim::Start - 120.0 * (1.0 - Done);
		House.Pipe.Push = Done < 1.0 ? 1.0 : 0.0;
	};
	Shots.Add(MoveTemp(In));
	Shots.Add(Film(7.0, {At(300.0, 16.0, 44.0), At(2140.0, 10.0, 30.0), At(700.0, 0.0, -10.0), At(2380.0, 0.0, 0.0), 72.0f, 56.0f},
		{TEXT("J Ujungnya ketutup akar. Makanya parit di atas meluap ke jalan."), TEXT("D Berarti kalau dibuka, airnya punya jalan. Kita juga.")}));
	FRdtShot Hall = Film(6.5, {Room(-640.0, 40.0, 20.0), Room(-600.0, 20.0, 10.0), Room(-200.0, 0.0, -60.0), Room(-150.0, 0.0, -60.0), 56.0f, 50.0f},
		{TEXT("K Aku di lorong belakang. Barangnya dipaku semua sama Kakek, sejak gempa."), TEXT("D Bagus. Rumahnya mau kugulingin. Tegak nggak muat."), TEXT("K!Digulingin?!")});
	Hall.Share = 0.0;
	Shots.Add(MoveTemp(Hall));
	Game.PlayScene(TEXT("gorong"), MoveTemp(Shots), [this]
	{
		House.Pipe.X = FPipeSim::Start;
		House.Pipe.Push = 0.0;
		SceneSong = 0.0f;
		Say({TEXT("K Palang jendelanya tinggal satu. Yang jadi lantai kupalang, biar airnya nggak masuk."), TEXT("D Oke. Aku bilang mau guling ke mana, kamu lari ke situ.")});
	});
}

void FRdtStory::PlayBurst()
{
	Hush();
	SceneSong = 0.5f;
	UWorld* World = Game.GetWorld();
	ARdtPipe* Pipe = ARdtPipe::Build(World);
	ADamarCharacter* Damar = House.Damar.Get();
	TArray<FRdtShot> Shots;
	// Ombaknya menyusul juga di ujung larinya, dan mengangkat rumah beserta Damar.
	FRdtShot Snap = Film(2.6, {At(FPipeSim::Exit + 200.0, 26.0, 40.0), At(FPipeSim::Exit + 170.0, 20.0, 34.0), At(FPipeSim::Exit - 80.0, 0.0, -4.0), At(FPipeSim::Exit - 60.0, 0.0, 0.0), 68.0f, 60.0f}, {TEXT("D!Nggak keburu! Pegangan!")});
	Snap.Shake = 0.8f;
	Snap.Begin = [World]
	{
		RdtAsset::Play(World, TEXT("brak"), 1.0f, 0.8f);
		RdtAsset::Play(World, TEXT("cebur"), 1.0f, 0.7f);
	};
	Snap.Act = [this, World, Last = -1.0](double Time) mutable
	{
		House.Pipe.Wave = FMath::Max(0.0, 330.0 - 190.0 * Time);
		House.Pipe.bCaught = House.Pipe.Wave < 20.0;
		if (Time - Last > 0.08)
		{
			Last = Time;
			ARdtPuffs::Splash(World, At(FPipeSim::Exit - 130.0 - House.Pipe.Wave, FMath::FRandRange(-60.0, 60.0), FMath::FRandRange(-40.0, 40.0)), 24.0f, 20, 2.9f, 300.0f);
		}
	};
	Shots.Add(MoveTemp(Snap));
	// Rumahnya hanyut dengan Damar bergantung di belakangnya. Kameranya ikut, dan titik terangnya membesar.
	FRdtShot Ride = Film(5.2, {}, {TEXT("K!Jendela belakang kubuka! Biar nggak tenggelam!"), TEXT("D!Rumahnya kupegang! Kir, itu terang!")});
	Ride.Shake = 0.5f;
	Ride.FadeOut = 0.7f;
	Ride.Begin = [Pipe] { Pipe->Drift = -1700.0; };
	Ride.Act = [Pipe, Damar, World, Last = -1.0](double Time) mutable
	{
		const double Way = -1700.0 + 330.0 * Time;
		Pipe->Drift = Way;
		const double X = FPipeSim::Exit + Way;
		Damar->SetActorLocationAndRotation(At(X - 100.0, 5.0 * FMath::Sin(Time * 4.0), ARdtPipe::Mud + 74.0), FRotator(-52.0, 0.0, 8.0 * FMath::Sin(Time * 3.0)), false, nullptr, ETeleportType::TeleportPhysics);
		if (Time - Last > 0.07)
		{
			Last = Time;
			ARdtPuffs::Splash(World, At(X + FMath::FRandRange(-120.0, 60.0), FMath::FRandRange(-50.0, 50.0), ARdtPipe::Mud + 6.0), 26.0f, 18, 2.5f, 190.0f);
		}
	};
	Ride.Track = [Pipe](FRdtMove& Camera)
	{
		const double X = FPipeSim::Exit + Pipe->Drift.Get(0.0);
		Camera.From = Camera.To = At(X + 190.0, 30.0, 34.0);
		Camera.LookFrom = Camera.LookTo = At(X - 40.0, 0.0, -14.0);
		Camera.FovFrom = Camera.FovTo = 66.0f;
	};
	Shots.Add(MoveTemp(Ride));
	Game.PlayScene(TEXT("sumbat"), MoveTemp(Shots), [this, Pipe]
	{
		SceneSong = 0.0f;
		Pipe->Drift.Reset();
		Pipe->Leave();
		SetCave(false);
		PrepareLate(EStoryBeat::Balai);
		PrepareHall(0);
		Enter(EStoryBeat::Balai);
	});
}

FString FRdtStory::GetPipeObjective(bool bDamar) const
{
	const FPipeSim& Sim = House.Pipe;
	if (Sim.Stage == EPipeStage::Chase)
	{
		return bDamar ? TEXT("Lari sebelum airnya nyusul") : TEXT("Atur beratnya rumah biar nggak nyangkut");
	}
	if (Sim.Stage != EPipeStage::Crawl)
	{
		return bDamar ? FString(TEXT("Putar sumbatnya ke arah yang disebut Kirana, lalu tahan")) : FString::Printf(TEXT("Tarik simpul akar dari jendela yang pecah, tinggal %d"), FPipeSim::Knots - Sim.Knot);
	}
	if (Sim.bSunk)
	{
		return bDamar ? TEXT("Dorong terus, bilang sisi mana yang amblas") : TEXT("Lompat di ujung depan, di sisi yang terangkat");
	}
	return bDamar ? (Sim.bStuck ? TEXT("Gulingkan rumahnya sampai atapnya pas di celah") : TEXT("Dorong rumahnya sampai ujung gorong-gorong")) : Sim.bStuck ? TEXT("Palang jendela di sisi yang disebut Damar") : TEXT("Jaga jendela bawah tetap dipalang");
}

TPair<FString, FString> FRdtStory::GetPipeHow(bool bDamar) const
{
	using FHow = TPair<FString, FString>;
	const FPipeSim& Sim = House.Pipe;
	if (Sim.Stage == EPipeStage::Chase)
	{
		return bDamar ? FHow(TEXT("{Jalan}"), TEXT("maju terus, geser kiri kanan")) : FHow(TEXT("{E}"), TEXT("palang di belakang buat isi air, pintu di depan buat buang"));
	}
	if (Sim.Stage != EPipeStage::Crawl)
	{
		return bDamar ? FHow(TEXT("{Jalan}"), TEXT("kiri kanan buat memutar, maju buat menahan")) : FHow(TEXT("{E}"), TEXT("bawa jendela yang pecah ke simpulnya, lalu tarik"));
	}
	if (Sim.bSunk && !bDamar)
	{
		return FHow(TEXT("{Spasi}"), TEXT("lompat di sisi yang terangkat waktu Damar mendorong"));
	}
	return bDamar ? (Sim.bStuck ? FHow(TEXT("{Jalan}"), TEXT("kasih tahu Kirana arahnya, lalu tahan ke situ")) : FHow(TEXT("{Jalan}"), TEXT("maju buat mendorong"))) : FHow(TEXT("{E}"), TEXT("cabut palang, bawa lari, lalu pasang"));
}

TPair<const TCHAR*, const TCHAR*> FRdtStory::GetPipeHint() const
{
	if (House.Pipe.Stage == EPipeStage::Chase)
	{
		return {TEXT("J Teriakin apa yang di depan, Dam. Kirana nggak lihat."), TEXT("J Penuh air dia turun, kosong dia naik. Kayak gayung.")};
	}
	return House.Pipe.Stage != EPipeStage::Crawl ? TPair<const TCHAR*, const TCHAR*>{TEXT("J Yang satu lihat akarnya, yang satu pegang rumahnya. Ngobrol, dong."), TEXT("J Kir, yang bisa kamu raih cuma lewat jendela yang pecah.")}
		: TPair<const TCHAR*, const TCHAR*>{TEXT("J Lihat bentuk celahnya, Dam. Mana yang bolong, ke situ atapnya."), TEXT("J Palang dulu, baru guling. Jangan kebalik.")};
}
