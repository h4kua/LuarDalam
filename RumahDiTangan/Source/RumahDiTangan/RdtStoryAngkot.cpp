// Menumpang angkot Bang Togar ke jalan atas, dengan tempat yang tertukar: Kirana di atap, Damar di dalam rumah. Sampai longsoran di depan halaman mereka sendiri.
#include "GameFramework/CharacterMovementComponent.h"
#include "HouseCarried.h"
#include "RdtAngkot.h"
#include "RdtBalai.h"
#include "RdtBody.h"
#include "RdtCharacters.h"
#include "RdtGameMode.h"
#include "RdtMath.h"
#include "RdtPad.h"
#include "RdtPuffs.h"
#include "RdtScene.h"
#include "RdtSound.h"
#include "RdtStory.h"
#include "RumahDiTangan.h"

namespace
{
	FVector Room(double X, double Y, double Z) { return UHouseStateSubsystem::InteriorOrigin + FVector(X, Y, Z); }
	/** Jalan atas, sebelum menanjak. */
	FVector At(double X, double Y, double Z) { return UHouseStateSubsystem::AngkotOrigin + FVector(X, Y, Z); }

	FRdtShot Film(double Length, const FRdtMove& Camera, std::initializer_list<const TCHAR*> Lines = {})
	{
		FRdtShot Shot;
		Shot.Length = Length;
		Shot.Camera = Camera;
		Shot.Lines = Lines;
		return Shot;
	}

	const FVector Rear(-98.0, 0.0, 0.0);
}

void FRdtStory::PrepareRide(int32 Rest)
{
	UWorld* World = Game.GetWorld();
	ARdtAngkot* Car = ARdtAngkot::Build(World);
	House.Angkot = FAngkotSim();
	House.AngkotNow = FAngkotInput();
	House.bSeated = false;
	const EAngkotStage Stage = EAngkotStage(FMath::Clamp(Rest, 0, int32(EAngkotStage::Climb)));
	House.Angkot.Start(Stage);
	Trade(true, At(Rear.X, Rear.Y, ARdtAngkot::Roof));
	SitOnRoof(Rear, 0.0);
	House.House->Hang(Car->GetSeat(), FQuat::Identity);
	House.Damar->GetController()->SetControlRotation(FRotator(-12.0, 90.0, 0.0));
	if (Rest > 0)
	{
		Done.Append({TEXT("naik angkot"), TEXT("tali pertama")});
	}
}

void FRdtStory::SitOnRoof(const FVector& Spot, double Yaw) const
{
	// Selama adegan tidak ada yang menggerakkannya, jadi tempatnya di atap yang bergoyang dihitung di sini.
	const ARdtAngkot* Car = ARdtAngkot::Find(Game.GetWorld());
	AKiranaCharacter* Kirana = House.Kirana.Get();
	Kirana->GetCharacterMovement()->StopMovementImmediately();
	Kirana->GetCharacterMovement()->SetMovementMode(MOVE_None);
	Kirana->RideSpot = Spot;
	Kirana->SetActorLocationAndRotation(Car->GetRide().TransformPosition(Spot + FVector(0.0, 0.0, ARdtAngkot::Roof + 96.0)), FRotator(0.0, Yaw, 0.0), false, nullptr, ETeleportType::TeleportPhysics);
}

void FRdtStory::EnterRide()
{
	ApplySky();
	SetMist(House.Angkot.Stage == EAngkotStage::Fog ? 0.55 : 0.04);
	RideWait = 0.0;
}

void FRdtStory::TickRide(float DeltaTime)
{
	if (Once(TEXT("naik angkot")))
	{
		PlayRide();
		return;
	}
	EAngkotEvent Event;
	while (House.Angkot.Take(Event))
	{
		HearRide(Event);
		if (Game.GetScene())
		{
			return;
		}
	}
	const FAngkotSim& Sim = House.Angkot;
	const bool bFree = Lines.Num() == 0;
	RideWait += DeltaTime;
	// Kabutnya turun dan naik pelan-pelan, bukan sekejap.
	RideMist = RdtMath::Ease(RideMist, Sim.Stage == EAngkotStage::Fog ? 0.55 : 0.04, double(DeltaTime), 0.8);
	SetMist(RideMist);
	if (!bFree)
	{
		return;
	}
	if (Sim.Stage == EAngkotStage::Ropes && Sim.S > 5200.0 && Once(TEXT("rasanya di dalam")))
	{
		Say({TEXT("D?Kir, kamu semalaman begini? Semuanya geser."), TEXT("K+Baru tahu, kan?"), TEXT("D Pantesan kamu teriak-teriak.")});
	}
	else if (Sim.Stage == EAngkotStage::Ropes && Sim.S > 8300.0 && Once(TEXT("satu keluar satu masuk")))
	{
		Say({TEXT("K?Dam. Tiap aku keluar, kamu yang ketarik masuk. Nggak bisa dua-duanya?"), TEXT("D Kayaknya rumahnya nggak mau kosong."), TEXT("K~Berarti tetap harus pakai kunci.")});
	}
	else if (Sim.Stage == EAngkotStage::Ropes && Sim.S > 11500.0 && Once(TEXT("amplop togar")))
	{
		// Bang Togar yang dulu membawa amplopnya. Baru dijelaskan di kebun.
		RdtAsset::Play(Game.GetWorld(), TEXT("klakson"), 0.25f);
		Say({TEXT("K Bang Togar nanya, aku masih suka nitip amplop nggak."), TEXT("D?Amplop apa?"), TEXT("K~...Nanti aja. Talinya, Dam!")});
	}
	else if (Sim.Stage == EAngkotStage::Ropes && Sim.S > 18500.0 && Once(TEXT("karung gerak")))
	{
		Say({TEXT("K?Dam, karung jagungnya barusan gerak."), TEXT("D Jalannya kan jelek."), TEXT("K Yang lain diam semua.")});
	}
	else if (Sim.Stage == EAngkotStage::Fog && Sim.S > 9000.0 && Once(TEXT("rasanya di luar")))
	{
		Say({TEXT("K Pegal juga, ya. Jagain rumah dari luar."), TEXT("D~Lama-lama biasa."), TEXT("K~Harusnya nggak usah dibiasain sendirian.")});
	}
	else if (Sim.Stage == EAngkotStage::Fog && Sim.S > 21000.0 && Once(TEXT("celengan berat")))
	{
		Say({TEXT("D?Celengan ayam di lemari kok berat banget?"), TEXT("K Punya Nenek. Jangan digoyang-goyang.")});
	}
}

void FRdtStory::HearRide(EAngkotEvent Event)
{
	UWorld* World = Game.GetWorld();
	const FAngkotSim& Sim = House.Angkot;
	const bool bFree = Lines.Num() == 0;
	ADamarCharacter* Damar = House.Damar.Get();
	AKiranaCharacter* Kirana = House.Kirana.Get();
	const ARdtAngkot* Car = ARdtAngkot::Find(World);
	switch (Event)
	{
	case EAngkotEvent::Loose:
		RdtAsset::Vary(World, TEXT("derit"), 1, 0.6f, 0.0f, 1.2f);
		House.Quake = FMath::Max(House.Quake, 0.3);
		if (Once(TEXT("tali pertama")))
		{
			Interrupt({TEXT("D!Miring! Rumahnya miring!"), TEXT("K?Talinya kendor. Yang sebelah mana?"), TEXT("D Aku berdiri di sisi satunya. Kamu tarik talinya!")});
		}
		else if (Sim.Stage == EAngkotStage::Fog && Once(TEXT("tali di kabut")))
		{
			Interrupt({TEXT("K!Tali belakang kendor lagi! Harus kutarik!"), TEXT("D Tarik aja. Nanti aku teriak kalau ada apa-apa.")});
		}
		break;
	case EAngkotEvent::Tight:
		RdtAsset::Play(World, TEXT("jepret"), 0.5f, 0.8f);
		RdtPad::Rumble(Kirana, 0.3f, 0.15f);
		if (Once(TEXT("tali kencang")))
		{
			Interrupt({TEXT("K+Kencang! Simpulnya simpul Kakek."), TEXT("D Lurus lagi. Mantap.")});
		}
		break;
	case EAngkotEvent::Lurch:
		RdtAsset::Vary(World, TEXT("bentur_kayu"), 3, 0.8f, 0.0f, 0.7f);
		RdtAsset::Play(World, TEXT("klakson"), 0.3f, 0.95f);
		// Rumahnya terguling dan ditahan warga: yang di dalam terbanting ke dinding.
		Game.Harm(true, EHurt::Thrown);
		RdtPad::Rumble(Damar, 0.8f, 0.4f);
		RdtPad::Rumble(Kirana, 0.8f, 0.4f);
		House.Quake = FMath::Max(House.Quake, 0.8);
		if (bFree)
		{
			Say({TEXT("K!Hampir jatuh rumahnya!"), TEXT("D Pelan, Bang! Pelan!")});
		}
		break;
	case EAngkotEvent::Knock:
		RdtAsset::Vary(World, TEXT("bentur_kayu"), 3, 0.7f, 0.0f, 1.4f);
		if (Car)
		{
			// Dari luar kelihatan debu di dinding yang diketuk.
			ARdtPuffs::Dust(World, Car->GetSeat().TransformPosition(FVector(-31.0 * Sim.KnockSide, 0.0, 14.0)), FVector(3.0, 5.0, 5.0), 9, 7.0f, 70.0f);
			House.Jolt += FVector(3.0 * Sim.KnockSide, 0.0, 0.0);
		}
		break;
	case EAngkotEvent::Seen:
		RdtAsset::Play(World, TEXT("dapat"), 0.3f, 1.2f);
		if (Once(TEXT("ada kabel")))
		{
			Interrupt({TEXT("D!Awas, Kir! Di depan ada yang melintang!"), TEXT("K!Bilang yang jelas! Nunduk apa minggir?!")});
		}
		break;
	case EAngkotEvent::Dodge:
		RdtAsset::Vary(World, TEXT("wusss"), 1, 0.5f, 0.0f, 1.1f);
		RdtPad::Rumble(Kirana, 0.25f, 0.1f);
		if (Sim.Dodges == 4 && Once(TEXT("empat lewat")))
		{
			Say({TEXT("K+Lewat lagi! Terus, Dam, matamu bagus!"), TEXT("D Lampunya yang bagus.")});
		}
		break;
	case EAngkotEvent::Struck:
		if (Sim.Falls == 3)
		{
			// Rumahnya tertinggal helaian di dahan: tiap tiga kali jatuh, gentengnya lepas satu.
			Say({TEXT("D!Genteng kita copot satu! Nyangkut di dahan!"), TEXT("K!Ya makanya bilang lebih cepat!")});
			Game.NoteScar(1);
		}
		Game.Harm(false);
		RdtAsset::Vary(World, TEXT("bentur_lunak"), 3, 0.8f, 0.0f, 0.9f);
		RdtPad::Rumble(Kirana, 0.9f, 0.4f);
		House.Quake = FMath::Max(House.Quake, 0.5);
		if (Once(TEXT("kena dahan")))
		{
			Interrupt({TEXT("K!Aduh! Mukaku!"), TEXT("D Bang Togar mundur dulu. Kita ulang."), TEXT("K Kasih tahunya sebelum kena, dong!")});
		}
		break;
	case EAngkotEvent::Slip:
		RdtAsset::Vary(World, TEXT("geser"), 1, 0.7f, 0.0f, 0.8f);
		House.Quake = FMath::Max(House.Quake, 0.4);
		if (Once(TEXT("roda selip")))
		{
			Interrupt({TEXT("D!Rodanya selip! Kelihatan dari sini!"), TEXT("K?Sebelah mana? Aku megang ganjel, nih!"), TEXT("D Kutindih dulu biar napak. Baru lempar!")});
		}
		break;
	case EAngkotEvent::Bite:
		RdtAsset::Vary(World, TEXT("bentur_kayu"), 3, 0.9f, 0.0f, 0.7f);
		RdtPad::Rumble(Kirana, 0.5f, 0.2f);
		if (Sim.Bitten == 1 && Once(TEXT("ganjal satu")))
		{
			Interrupt({TEXT("K+Kena! Berhenti dia!"), TEXT("D Tiga lagi. Jangan sampai habis.")});
		}
		else if (Sim.Bitten == 3 && Once(TEXT("ganjal tiga")))
		{
			Interrupt({TEXT("K!Ganjelnya tinggal satu, Dam!"), TEXT("D Satu cukup.")});
		}
		break;
	case EAngkotEvent::Miss:
		RdtAsset::Vary(World, TEXT("bentur_kayu"), 3, 0.5f, 0.0f, 1.2f);
		if (Once(TEXT("ganjal meleset")))
		{
			Interrupt({TEXT("K!Yah, mental!"), TEXT("D Rodanya belum napak. Tunggu aku pindah.")});
		}
		break;
	case EAngkotEvent::Back:
		RdtAsset::Play(World, TEXT("klakson"), 0.3f, 0.95f);
		RdtPad::Rumble(Damar, 0.6f, 0.4f);
		if (bFree && Once(TEXT("mundur jauh")))
		{
			Say({TEXT("K!Mundur! Mundur, Dam!"), TEXT("D Ketahan ganjel yang tadi. Coba lagi!")});
		}
		break;
	case EAngkotEvent::Stage:
		RideWait = 0.0;
		Game.GetProgress()->NightRest = FMath::Min(int32(Sim.Stage), int32(EAngkotStage::Climb));
		Game.GetProgress()->Store();
		if (Sim.Stage == EAngkotStage::Fog && Once(TEXT("masuk kabut angkot")))
		{
			Interrupt({TEXT("K!Dam, kabut! Aku nggak lihat apa-apa!"), TEXT("D Lampu Nenek masih di jendela. Kusorotin ke depan."), TEXT("K Aku cuma lihat punggung rumah. Kamu yang bilang, ya!")});
		}
		else if (Sim.Stage == EAngkotStage::Climb && Once(TEXT("tanjakan")))
		{
			RdtAsset::Play(World, TEXT("klakson"), 0.35f, 0.95f);
			Interrupt({TEXT("K+Kabutnya habis! Eh... kok nanjaknya curam banget?"), TEXT("D!Kok kita mundur?!"), TEXT("K Di atap ada ganjel kayu. Empat!")});
		}
		break;
	case EAngkotEvent::Done:
		PlaySlide();
		break;
	default:
		break;
	}
}

void FRdtStory::PlayRide()
{
	ADamarCharacter* Damar = House.Damar.Get();
	AKiranaCharacter* Kirana = House.Kirana.Get();
	UWorld* World = Game.GetWorld();
	SceneSong = 0.45f;
	ARdtAngkot* Car = ARdtAngkot::Build(World);
	Car->Speed = 520.0;
	TArray<FRdtShot> Shots;
	FRdtShot Road = Film(6.0, {At(900.0, 420.0, 210.0), At(760.0, 380.0, 250.0), At(60.0, 0.0, 160.0), At(0.0, 0.0, 180.0), 56.0f, 50.0f},
		{TEXT("K+Bang Togar nggak nanya apa-apa! Dikira oleh-oleh!"), TEXT("D?Terus kamu bilang apa?"), TEXT("K Kubilang, iya, rapuh. Jangan dibanting.")});
	Road.FadeIn = 0.8f;
	Road.Begin = [World] { RdtAsset::Play(World, TEXT("klakson"), 0.5f); };
	Road.Act = [this](double) { SitOnRoof(Rear, 0.0); };
	Shots.Add(MoveTemp(Road));
	FRdtShot Roof = Film(6.0, {At(210.0, -230.0, 330.0), At(190.0, -250.0, 322.0), At(-60.0, 0.0, 282.0), At(-60.0, 0.0, 280.0), 50.0f, 44.0f},
		{TEXT("K~Rumahnya berat juga, ya. Kamu gendong ini dari tadi?"), TEXT("D Dari jam tiga."), TEXT("K?Kok nggak bilang?"), TEXT("D~Kamu nggak nanya.")});
	Roof.Act = [this, Kirana](double)
	{
		SitOnRoof(Rear, 0.0);
		Kirana->Watch = House.House->GetActorLocation() + FVector(0.0, 0.0, 20.0);
	};
	Shots.Add(MoveTemp(Roof));
	FRdtShot Inside = Film(5.5, {Room(360.0, -60.0, 180.0), Room(330.0, -40.0, 172.0), Room(-60.0, 60.0, 110.0), Room(-60.0, 60.0, 112.0), 62.0f, 58.0f},
		{TEXT("D Kir, piringnya jalan sendiri."), TEXT("J Selamat datang. Pegangannya di situ. Kalau miring, larinya ke situ."), TEXT("D?Pak Jago tiap hari begini?"), TEXT("J~Sejak jam tiga.")});
	Inside.Share = 0.0;
	Inside.Begin = [Damar] { FRdtScene::Place(Damar, Room(-60.0, 60.0, 0.0), 40.0); };
	Inside.Act = [this](double) { SitOnRoof(Rear, 0.0); };
	Shots.Add(MoveTemp(Inside));
	Game.PlayScene(TEXT("angkot"), MoveTemp(Shots), [this, Damar, Kirana, World]
	{
		Kirana->Watch.Reset();
		SceneSong = 0.0f;
		ARdtAngkot::Build(World)->Speed.Reset();
		FRdtScene::Place(Damar, Room(-20.0, 60.0, 0.0), 90.0);
		Damar->GetController()->SetControlRotation(FRotator(-14.0, 90.0, 0.0));
	});
}

void FRdtStory::PlaySlide()
{
	ADamarCharacter* Damar = House.Damar.Get();
	AKiranaCharacter* Kirana = House.Kirana.Get();
	UWorld* World = Game.GetWorld();
	SceneSong = 0.5f;
	Hush();
	ARdtAngkot* Car = ARdtAngkot::Build(World);
	Car->Speed = 420.0;
	Car->Block(2100.0);
	TArray<FRdtShot> Shots;
	FRdtShot Top = Film(5.5, {At(620.0, 330.0, 330.0), At(560.0, 300.0, 340.0), At(-40.0, 0.0, 240.0), At(-40.0, 0.0, 240.0), 56.0f, 50.0f},
		{TEXT("K+Sampai! Kita sampai atas!"), TEXT("D+Hahaha! Seangkot teriak semua tadi!"), TEXT("K+Kamu yang paling kenceng!")});
	Top.Act = [this, Car](double Time)
	{
		SitOnRoof(Rear, 0.0);
		Car->Speed = FMath::Lerp(420.0, 0.0, FMath::SmoothStep(3.0, 6.0, Time));
	};
	Shots.Add(MoveTemp(Top));
	FRdtShot Slide = Film(6.0, {At(-420.0, 210.0, 470.0), At(-380.0, 170.0, 500.0), At(900.0, 0.0, 130.0), At(900.0, 60.0, 110.0), 60.0f, 54.0f},
		{TEXT("K~Yah. Longsor."), TEXT("D Bang Togar bilang, jam tiga tadi masih bisa lewat."), TEXT("K?Terus kita turun di sini?"), TEXT("D Turun aja. Di bawah situ ada jalan setapak.")});
	Slide.Begin = [Car, World]
	{
		Car->Speed = 0.0;
		RdtAsset::Play(World, TEXT("klakson"), 0.3f, 0.95f);
	};
	Slide.Act = [this](double) { SitOnRoof(Rear, 0.0); };
	Shots.Add(MoveTemp(Slide));
	FRdtShot Back = Film(6.0, {At(-320.0, 200.0, 330.0), At(-290.0, 180.0, 315.0), At(-60.0, 0.0, 262.0), At(-50.0, 0.0, 256.0), 48.0f, 42.0f},
		{TEXT("D Rumahnya kubawa lagi, sini. Udah nggak gemetar."), TEXT("K?Betah nggak di dalam?"), TEXT("D Kasurmu empuk."), TEXT("K~Di sini anginnya enak. ...Ya udah. Pegangan lagi.")});
	Back.Act = [this, Kirana](double)
	{
		SitOnRoof(Rear, 0.0);
		Kirana->Watch = House.House->GetActorLocation() + FVector(0.0, 0.0, 14.0);
	};
	Shots.Add(MoveTemp(Back));
	Game.PlayScene(TEXT("longsor"), MoveTemp(Shots), [this, Damar, Kirana, Car, World]
	{
		Kirana->Watch.Reset();
		Car->Speed.Reset();
		const FVector Halt(1750.0, 0.0, 0.0);
		Trade(false, Halt);
		House.House->AttachToCarrier(Damar, true);
		Flash(1.2f);
		RdtAsset::Play(World, TEXT("menyusut"), 0.6f, 1.3f);
		TakeTrail(ETrail::Home, EStoryBeat::Sup, [this]
		{
			Blink(0.6);
			PlayDawn();
		});
	});
}

FString FRdtStory::GetRideObjective(bool bDamar) const
{
	switch (House.Angkot.Stage)
	{
	case EAngkotStage::Ropes:
		return bDamar ? TEXT("Jaga rumahnya tetap tegak di atas angkot") : TEXT("Kencangkan tali yang kendor");
	case EAngkotStage::Fog:
		return bDamar ? TEXT("Cari halangan di kabut, kasih tahu Kirana") : TEXT("Hindari halangan yang disebut Damar");
	default:
		return bDamar ? FString(TEXT("Cari roda yang selip, lalu tindih")) : FString::Printf(TEXT("Ganjal roda yang selip, %d dari %d"), House.Angkot.Bitten, FAngkotSim::Chocks);
	}
}

TPair<FString, FString> FRdtStory::GetRideHow(bool bDamar) const
{
	using FHow = TPair<FString, FString>;
	switch (House.Angkot.Stage)
	{
	case EAngkotStage::Ropes:
		return bDamar ? FHow(TEXT("{Jalan}"), TEXT("berdiri di sisi yang terangkat biar lurus lagi")) : FHow(TEXT("{WASD}"), TEXT("pindah ke sisi yang kendor, lalu tarik"));
	case EAngkotStage::Fog:
		return bDamar ? FHow(TEXT("{Jalan}"), TEXT("arahkan lampu ke kiri dan kanan")) : FHow(TEXT("{WASD}"), TEXT("mundur buat merebah, samping buat condong"));
	default:
		return bDamar ? FHow(TEXT("{Jalan}"), TEXT("jalan ke sisi roda itu, beratmu ikut menekan")) : FHow(TEXT("{WASD}"), TEXT("pilih sisi yang disebut Damar, lalu lempar"));
	}
}

TPair<const TCHAR*, const TCHAR*> FRdtStory::GetRideHint() const
{
	switch (House.Angkot.Stage)
	{
	case EAngkotStage::Ropes:
		return {TEXT("J Yang di dalam tahu miringnya ke mana. Yang di luar pegang talinya."), TEXT("J Ketuk dindingnya, Dam. Dari luar kedengeran sebelah mana.")};
	case EAngkotStage::Fog:
		return {TEXT("J Sorot pelan, kiri tengah kanan. Jangan diam di satu tempat."), TEXT("J Kir, merebahnya jangan kecepetan. Nggak bisa lama.")};
	default:
		return {TEXT("J Roda yang melayang nggak bisa diganjal. Tekan dulu."), TEXT("J Satu lihat rodanya, satu pegang kayunya. Ngobrol, dong.")};
	}
}
