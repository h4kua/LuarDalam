// Cerita bagian Mata Air Kakek: kincirnya kering, pipanya mengetuk, dan mereka turun bareng ke gua di bawah halaman.
#include "GameFramework/CharacterMovementComponent.h"
#include "HouseCarried.h"
#include "RdtChapters.h"
#include "RdtCharacters.h"
#include "RdtGameMode.h"
#include "RdtMath.h"
#include "RdtPuffs.h"
#include "RdtScene.h"
#include "RdtSound.h"
#include "RdtSpring.h"
#include "RdtStory.h"

namespace
{
	FVector Cave(double X, double Y, double Z) { return UHouseStateSubsystem::SpringOrigin + FVector(X, Y, Z); }
}

void FRdtStory::EnterSpring()
{
	CaveWait = 0.0;
	if (House.bLightsOn)
	{
		// Lampunya sudah dinyalakan pemain dari tadi, jadi tidak perlu dirayakan.
		Done.Add(TEXT("lampu gua"));
	}
	SayKeep({TEXT("D+Kepasang semua! ...Kok nggak muter?"),
		TEXT("K Selokannya kering. Keran dapur juga cuma batuk."),
		TEXT("K?Eh, dengar nggak? Pipanya bunyi. Tok, tok, tok."),
		TEXT("J Dari mata air Kakek, di bawah halaman. Pintu airnya jatuh nutup waktu rumahnya ciut."),
		TEXT("D?Yang digembok itu? Kakek nggak pernah bolehin kita masuk."),
		TEXT("J Malu dia. Lihat saja sendiri nanti."),
		TEXT("D?Di bawah situ... gelap, ya?"),
		TEXT("K+Rumahnya kan ada lampunya. Kuterangin!")});
}

void FRdtStory::SetCave(bool bIn)
{
	// Di bawah tanah tidak ada matahari. Yang menerangi hanya lentera, jamur, dan jendela rumah.
	static const FRdtAir Under{25.0, 57.0, 0.0f, 4900.0f, 0.06f, 0.0f, FLinearColor(0.10f, 0.16f, 0.20f), FLinearColor::White, 0.15f};
	bUnder = bIn;
	bIn ? Under.Apply(*Game.GetWorld()) : ApplySky();
}

void FRdtStory::TickSpring(float DeltaTime)
{
	const UWorld* World = Game.GetWorld();
	FSpringSim& Sim = House.Spring;
	ARdtSpring* Spring = ARdtSpring::Find(World);
	if (!Spring)
	{
		Enter(EStoryBeat::Air);
		return;
	}
	const ADamarCharacter* Damar = House.Damar.Get();
	const FVector Here = Damar->GetActorLocation();
	const TArray<ESpringEvent> News = MoveTemp(Sim.Events);
	Sim.Events.Reset();

	if (!Sim.bInside)
	{
		// Ketukannya terdengar dari pintunya, makin jelas makin dekat.
		const double Gap = FVector::Dist2D(Here, RdtSpring::Door);
		CaveWait -= DeltaTime;
		if (!Sim.bOpen && CaveWait < 0.0)
		{
			CaveWait = 2.4;
			RdtAsset::Vary(World, TEXT("alam_ketuk"), 2, float(FMath::Lerp(0.75, 0.15, FMath::Clamp(Gap / 2600.0, 0.0, 1.0))), 0.0f, 0.8f);
		}
		if (House.bLightsOn && Lines.Num() == 0 && Once(TEXT("lampu gua")))
		{
			Say({TEXT("K+Nah. Kelihatan nggak dari luar?"), TEXT("D+Kelihatan. Kayak bawa lentera.")});
		}
		if (!Sim.bOpen && House.bLightsOn && House.bCarried && Gap < 270.0 && Damar->IsOnGround())
		{
			Sim.bOpen = true;
			RdtAsset::Vary(World, TEXT("bentur_logam"), 3, 0.7f, 0.0f, 0.9f);
			Interrupt({TEXT("D?Gemboknya jatuh sendiri. Belum kupegang, lho."), TEXT("J+Dibukain, itu. Turunnya berdua, ya.")});
		}
		if (Sim.bOpen && Sim.OpenTime > 1.5 && Once(TEXT("daun pintu gua")))
		{
			RdtAsset::Play(World, TEXT("brak"), 0.7f, 0.8f);
			ARdtPuffs::Dust(World, RdtSpring::Door + FVector(0.0, 0.0, 20.0), FVector(110.0, 60.0, 8.0), 18, 20.0f, 110.0f);
		}
		return;
	}

	if (Once(TEXT("turun ke gua")))
	{
		SetCave(true);
		// Obrolan soal ketukan dan pintunya basi begitu mereka sudah di dalam.
		ReleaseKept();
		Hush();
		PlayCave();
		return;
	}
	for (const ESpringEvent Event : News)
	{
		HearSpring(Event);
	}
	if (Sim.bDone)
	{
		if (Once(TEXT("keluar dari sumur")))
		{
			Hush();
			PlayWell();
		}
		return;
	}

	const FVector Local = Here - UHouseStateSubsystem::SpringOrigin;
	const bool bFree = Lines.Num() == 0;
	// Barang yang ditinggalkan Kakek dikomentari waktu Damar lewat. Kirana cuma mendengar, jadi ia yang bertanya.
	const TCHAR* const Marks[] = {TEXT("cangkul Kakek"), TEXT("kaleng balsem"), TEXT("cangkul kedua")};
	for (int32 Index = 0; Index < 3; ++Index)
	{
		// Kedua cangkul adalah petunjuk rahasia Nenek, jadi tidak menunggu obrolan lain selesai, dan tetap terlihat walaupun Damar melompat waktu lewat.
		const bool bClue = Index != 1, bNear = Index == 2 ? Sim.Tears >= FSpringSim::RootHits && Local.X > 2300.0 && Local.X < 2900.0
			: FVector::Dist2D(Local, RdtSpring::Notes[Index]) < (bClue ? 260.0 : 190.0) && FMath::Abs(Local.Z - 96.0 - RdtSpring::Notes[Index].Z) < (bClue ? 170.0 : 70.0);
		if ((!bFree && !bClue) || Done.Contains(Marks[Index]) || !bNear)
		{
			continue;
		}
		Done.Add(Marks[Index]);
		if (Index == 0)
		{
			Say({TEXT("D Ini cangkul Kakek. Cangkir kopinya juga masih di sini."), TEXT("K Cangkirnya satu? Gali sepanjang ini sendirian?"), TEXT("D Kayaknya.")});
		}
		else if (Index == 1)
		{
			Say({TEXT("D Kaleng balsem. Satu, dua... tujuh. Kosong semua."), TEXT("K?Pantesan dulu dia bau balsem terus! Kutanya, katanya minyak rambut."), TEXT("D ...Aku percaya, lho.")});
		}
		else
		{
			SayKeep({TEXT("D Lho. Di sini cangkulnya dua."), TEXT("K?Dua?"), TEXT("D Yang satu lebih pendek. Gagangnya dibalut kain merah."), TEXT("K?Itu kain Nenek! Nenek ikut gali?!"), TEXT("D Cangkirnya juga dua, Kir.")});
		}
		return;
	}
	if (Sim.Fear > 0.35 && Once(TEXT("kelelawar")))
	{
		Interrupt({TEXT("D!Kelelawarnya melek! Silau, kayaknya!")});
	}
	if (Sim.IsDark() && Sim.DarkLeft < 2.4 && Done.Contains(TEXT("digotong")) && Once(TEXT("ngobrol gelap")))
	{
		InterruptKeep({TEXT("D Masih di situ?"), TEXT("K!Ngomong terus, jangan berhenti."), TEXT("D?Ngomong apa?"), TEXT("K!Apa aja!"), TEXT("D Cabai naik lagi.")});
	}
	if (bFree && !Sim.bPinned && Sim.X > 1180.0 && Local.X > 1160.0 && Local.Z < 200.0 && Once(TEXT("papan angkat")))
	{
		Say({TEXT("D Teras atasnya ketinggian. Ada papan digantung tali, sih."), TEXT("K Talinya panjang, lho. Ujungnya sampai rel sini.")});
	}
	if (bFree && Sim.bPinned && Sim.Tears == 0 && (Sim.X > 2100.0 || Local.X > 2230.0) && Once(TEXT("akar")))
	{
		Say({TEXT("K Ada akar melintang di rel. Nggak bisa lewat."), TEXT("D Ujungnya nyampe sini. Alot, kayak karet."), TEXT("K+Boleh kutabrak nggak?")});
	}
	if (bFree && Sim.IsChained() && Local.X > 2790.0 && Once(TEXT("roda pintu air")))
	{
		Say({TEXT("D Nah, ini yang nahan airnya. Pintu besi, rodanya karatan."), TEXT("K Rantainya nyangkut di lori kita, tuh."), TEXT("D Diam aja, Kir. Aku bisa.")});
	}
	// Mencoba sendirian dulu, dan gagal. Baru sesudah itu ia mau dibantu.
	CaveWait = Sim.IsChained() && !Sim.IsChainTaut() && Sim.TurnAge < 0.6 ? CaveWait + DeltaTime : FMath::Max(0.0, CaveWait - 0.2 * DeltaTime);
	if (CaveWait > 1.6 && Done.Contains(TEXT("roda pintu air")) && Once(TEXT("roda kendur")))
	{
		Interrupt({TEXT("D!Hhngg! Muter dikit, balik lagi!"), TEXT("K+Butuh balsem?"), TEXT("D ...Butuh bantuan.")});
	}
	if (Sim.bAfloat)
	{
		const double High = Sim.Level;
		// Dicoba sendirian dulu, dan cuma miring. Bergesernya baru kalau berdua.
		if (Sim.SoloTime > 1.6 && Once(TEXT("rakit miring")))
		{
			Interrupt({TEXT("D?Kok cuma miring?"), TEXT("K Kurang berat, kali. Kita kan ada dua di sini.")});
		}
		if (FMath::Abs(Sim.RaftV) > 70.0 && Done.Contains(TEXT("rakit miring")) && Once(TEXT("rakit jalan")))
		{
			Interrupt({TEXT("K+Jalan! Jalan rakitnya!"), TEXT("D+Oh, ke arah yang sama!")});
		}
		if (bFree && High > RdtSpring::ShaftTop - 380.0 && Once(TEXT("langit")))
		{
			Say({TEXT("D?Kir, itu langit!"), TEXT("K+Bau rumput! Dikit lagi!")});
		}
	}
	else if (Sim.bGateOpen && Sim.FloodTime > 9.0 && bFree && !Spring->IsAboard() && Once(TEXT("naik rakit")))
	{
		Say({TEXT("K!Dam! Rakitnya! Naik ke rakit!")});
	}
}

void FRdtStory::HearSpring(ESpringEvent Event)
{
	const FSpringSim& Sim = House.Spring;
	switch (Event)
	{
	case ESpringEvent::Swarm:
		if (Once(TEXT("digotong")))
		{
			InterruptKeep({TEXT("D!Aduh, aduh! Kita didorong balik!"), TEXT("K?Mereka benci lampuku, ya?"), TEXT("D Coba kamu baru mau tidur terus disorot senter.")});
		}
		break;
	case ESpringEvent::LampOut:
		if (Once(TEXT("lampu mati")))
		{
			Interrupt({TEXT("K!Gelap banget, Dam. Aku nggak suka gelap."), TEXT("D Bentar aja. Aku di sini.")});
		}
		break;
	case ESpringEvent::Bonk:
		if (Once(TEXT("kejedot batu")))
		{
			Interrupt({TEXT("D!Aduh, jidatku! Ada batu gantung!"), TEXT("K?Kok nggak minggir?"), TEXT("D Kan gelap!")});
		}
		break;
	case ESpringEvent::Docked:
		InterruptKeep({TEXT("D+Nyampe. Aku turun, ya."), TEXT("K?Lampunya boleh nyala terus sekarang?"), TEXT("D Boleh. Makasih, Kir.")});
		break;
	case ESpringEvent::Hooked:
		if (Once(TEXT("tali angkat")))
		{
			Interrupt({TEXT("K?Lorinya nyangkut tali. Berat!"), TEXT("D+Papannya naik! Terus, terus, tahan!")});
		}
		break;
	case ESpringEvent::Pinned:
		Interrupt({TEXT("D+Udah kukunci. Lepas aja."), TEXT("K Fiuh. Kakiku gemetaran.")});
		break;
	case ESpringEvent::RootHolds:
		if (Once(TEXT("akar mantul")))
		{
			Interrupt(Sim.Tension < 0.2 ? TArray<const TCHAR*>{TEXT("K!Aduh, mantul!"), TEXT("D?Kok malah melar?")}
				: TArray<const TCHAR*>{TEXT("K Mantul lagi. Kurang ngebut, nih."), TEXT("D Udah mau putus itu!")});
		}
		break;
	case ESpringEvent::RootTears:
		if (Sim.Tears == 1)
		{
			Interrupt({TEXT("K+Putus satu! Lagi, lagi!")});
		}
		else
		{
			Interrupt({TEXT("D+Dua! Sekali lagi!")});
		}
		break;
	case ESpringEvent::RootGone:
		RdtAsset::Play(Game.GetWorld(), TEXT("dapat"), 0.7f, 1.1f);
		Interrupt({TEXT("K+Hancuuur! Seru banget!"), TEXT("D Ingetin aku jangan pernah berdiri di depanmu.")});
		break;
	case ESpringEvent::GateSpits:
		Interrupt(FMath::RoundToInt32(Sim.GateTurn * 3.0) == 1 ? TArray<const TCHAR*>{TEXT("K?Waaa! Rumahnya ditendang air!"), TEXT("D+Pintunya batuk! Mau kebuka, tuh!")}
			: TArray<const TCHAR*>{TEXT("D!Sepatuku basah!"), TEXT("K+Punyaku kering. Sekali lagi!")});
		break;
	case ESpringEvent::GateOpens:
		Interrupt({TEXT("D?Kebuka! Kebuka! ...Kok airnya banyak banget?"), TEXT("K!Naik ke rakit, Dam! Cepat!")});
		break;
	case ESpringEvent::Afloat:
		PlayRaft();
		break;
	case ESpringEvent::Scrape:
		if (Sim.Stuck >= 0 && Once(TEXT("kepala kejedot")))
		{
			Interrupt({TEXT("D!Aduh, kepalaku! Kejedot balok!"), TEXT("K!Airnya masih naik! Ayo geser bareng!")});
		}
		break;
	case ESpringEvent::Squeeze:
		Game.Harm(true, EHurt::Blow);
		break;
	case ESpringEvent::Topple:
	case ESpringEvent::Slam:
		Game.Harm(false, EHurt::Thrown);
		break;
	default:
		break;
	}
}

void FRdtStory::PlayCave()
{
	ADamarCharacter* Damar = House.Damar.Get();
	TArray<FRdtShot> Shots;
	FRdtShot Down;
	Down.Length = 4.6;
	Down.Camera = {Cave(330.0, 300.0, 190.0), Cave(250.0, 330.0, 215.0), Cave(-120.0, -20.0, 190.0), Cave(-60.0, -40.0, 215.0), 62.0f, 56.0f};
	Down.FadeIn = 0.9f;
	Down.Lines = {TEXT("D Ada lori Kakek. Rumahnya kugantung di sini, ya. Aku butuh dua tangan."), TEXT("K?Dam... ini semua ada di bawah halaman kita?")};
	Down.Act = [Damar](double) { Damar->Watch = Cave(200.0, -80.0, 300.0); };
	Shots.Add(MoveTemp(Down));
	// Kirana bergeser sedikit, dan lorinya melaju. Keduanya melihatnya bersamaan, jadi tidak ada yang perlu menerangkan siapa yang menyetir.
	AKiranaCharacter* Kirana = House.Kirana.Get();
	const FVector Room = UHouseStateSubsystem::InteriorOrigin;
	FRdtShot Drive;
	Drive.Length = 6.4;
	Drive.Share = 0.5;
	Drive.Camera = {Cave(170.0, 330.0, 235.0), Cave(210.0, 345.0, 235.0), Cave(20.0, -100.0, 275.0), Cave(110.0, -100.0, 275.0), 62.0f, 60.0f};
	Drive.Other = {Room + FVector(405.0, 250.0, 165.0), Room + FVector(425.0, 240.0, 160.0), Room + FVector(405.0, -20.0, 95.0), Room + FVector(440.0, -20.0, 95.0), 78.0f, 74.0f};
	Drive.Lines = {TEXT("K?Eh, eh! Aku geser dikit, lorinya jalan!"), TEXT("D+Berarti kamu yang nyetir, Kir. Dari dalam."), TEXT("K?Ngeremnya gimana?!")};
	Drive.Begin = [this, Damar, Kirana, Room]
	{
		House.Spring.X = RdtSpring::RideFrom;
		House.Spring.V = 0.0;
		FRdtScene::Place(Kirana, Room + FVector(FSpringSim::Middle, -8.0, 0.0), -90.0);
	};
	Drive.Act = [this, Damar, Kirana, Room, Last = 0.0](double Time) mutable
	{
		FSpringSim& Sim = House.Spring;
		if (Time > 100.0)
		{
			Sim.X = RdtSpring::RideFrom;
			Sim.V = Sim.Lean = 0.0;
			FRdtScene::Place(Kirana, Room + FVector(FSpringSim::Middle, -8.0, 0.0), -90.0);
			return;
		}
		const double Step = FMath::Clamp(Time - Last, 0.0, 0.05);
		Last = Time;
		FRdtScene::Walk(Kirana, Room + FVector(FSpringSim::Middle + (Time > 0.7 && Time < 2.7 ? 128.0 : 0.0), -8.0, 0.0), 0.7);
		const double Weight = FSpringSim::LeanAt((Kirana->GetActorLocation() - Room).X);
		Sim.Lean = RdtMath::Ease(Sim.Lean, Weight, Step, 7.0);
		Sim.V += (FSpringSim::Push * 0.55 * Sim.Lean - Sim.V * (FMath::Abs(Sim.Lean) < 0.04 ? FSpringSim::Brake : FSpringSim::Drag)) * Step;
		Sim.X = FMath::Clamp(Sim.X + Sim.V * Step, RdtSpring::RideFrom, RdtSpring::RideFrom + 120.0);
		Damar->Watch = Cave(Sim.X, RdtSpring::RailY, RdtSpring::RailZ);
	};
	Shots.Add(MoveTemp(Drive));
	// Menyusuri rel sampai ke pintu airnya: pemain tahu mau ke mana sebelum mulai.
	FRdtShot Along;
	Along.Length = 7.0;
	Along.Camera = {Cave(260.0, 250.0, 330.0), Cave(2350.0, 215.0, 285.0), Cave(900.0, 0.0, 260.0), Cave(3040.0, -30.0, 120.0), 70.0f, 52.0f};
	Along.Lines = {TEXT("J Mata airnya di ujung, di balik pintu besi yang jatuh itu."), TEXT("J Yang gelantungan itu kelelawar. Lagi pada tidur. Pelan-pelan.")};
	Shots.Add(MoveTemp(Along));
	Game.PlayScene(TEXT("gua"), MoveTemp(Shots), [this, Damar]
	{
		Damar->Watch.Reset();
		House.Spring.V = 0.0;
		Say({TEXT("D Batu pijakannya udah ambruk semua. Tinggal papan gantung di samping lori."), TEXT("K+Naik, Dam! Biar aku yang nganterin, sekali-sekali.")});
	});
}

void FRdtStory::PlayRaft()
{
	ADamarCharacter* Damar = House.Damar.Get();
	Hush();
	TArray<FRdtShot> Shots;
	FRdtShot Lands;
	Lands.Length = 3.4;
	Lands.Camera = {Cave(2560.0, 330.0, 215.0), Cave(2590.0, 345.0, 205.0), Cave(2690.0, 60.0, 160.0), Cave(2680.0, 60.0, 150.0), 60.0f, 54.0f};
	Lands.Lines = {TEXT("D+Hap! Rumahnya kebawa!")};
	Lands.Act = [this, Damar](double) { Damar->Watch = House.House->GetActorLocation(); };
	Shots.Add(MoveTemp(Lands));
	// Dari permukaan air ke atas: semua balok yang menunggu, dan langit kecil di ujungnya.
	FRdtShot Above;
	Above.Length = 6.0;
	Above.Camera = {Cave(2735.0, 250.0, 190.0), Cave(2745.0, 235.0, 330.0), Cave(2750.0, 60.0, 620.0), Cave(2750.0, 70.0, 1500.0), 66.0f, 58.0f};
	Above.Lines = {TEXT("J Itu sumur tua. Airnya nanti ngangkat kalian sampai halaman."), TEXT("D?Baloknya melintang semua. Mana muat rakitnya."), TEXT("K Ada celahnya, kok. Tapi pindah-pindah.")};
	Above.Act = [Damar](double) { Damar->Watch = Cave(2750.0, 80.0, 900.0); };
	Shots.Add(MoveTemp(Above));
	Game.PlayScene(TEXT("rakit"), MoveTemp(Shots), [Damar] { Damar->Watch.Reset(); });
}

void FRdtStory::PlayWell()
{
	ADamarCharacter* Damar = House.Damar.Get();
	ARdtSpring* Spring = ARdtSpring::Find(Game.GetWorld());
	if (House.bNight)
	{
		// Malam ini sumurnya tertutup papan. Jalan keluarnya gorong-gorong, ke belakang balai.
		Game.LeaveSpring();
		PrepareLate(EStoryBeat::Gorong);
		PreparePipe(0);
		Enter(EStoryBeat::Gorong);
		return;
	}
	SceneSong = 0.5f;
	TArray<FRdtShot> Shots;
	FRdtShot Out;
	Out.Length = 5.4;
	Out.Camera = {FVector(1760.0, 160.0, 150.0), FVector(1800.0, 120.0, 175.0), FVector(2120.0, -320.0, 90.0), FVector(2090.0, -270.0, 150.0), 62.0f, 54.0f};
	Out.Lines = {TEXT("K+Hujaaan! Hujannya dari bawah!"), TEXT("D+Keluar airnya, Kir! Berhasil!")};
	Out.Begin = [this, Damar, Spring]
	{
		SetCave(false);
		Game.LeaveSpring();
		if (Spring)
		{
			Spring->Burst();
		}
		RdtAsset::Play(Damar, TEXT("lompat_damar"), 0.9f, 1.1f);
	};
	Out.Act = [Damar, bLanded = false](double Time) mutable
	{
		// Terlempar keluar bersama airnya, lalu mendarat di rumput di depan sumur. Lengkungnya dihitung dari waktunya sendiri, bukan diserahkan ke mesin
		// fisika, jadi jatuhnya selalu di tempat yang sama, juga kalau adegannya dilewati.
		const FVector From = RdtSpring::Lid + FVector(-10.0, 26.0, 190.0), To = RdtSpring::LidStep;
		constexpr double Long = 1.05;
		UCharacterMovementComponent* Movement = Damar->GetCharacterMovement();
		if (Time < Long)
		{
			const double Gravity = -Movement->GetGravityZ(), Rise = (To.Z - From.Z) / Long + 0.5 * Gravity * Long;
			const FVector Flat = (To - From) * FVector(1.0, 1.0, 0.0) / Long;
			Movement->SetMovementMode(MOVE_Falling);
			Movement->Velocity = Flat + FVector(0.0, 0.0, Rise - Gravity * Time);
			Damar->SetActorLocation(From + Flat * Time + FVector(0.0, 0.0, Rise * Time - 0.5 * Gravity * Time * Time), false, nullptr, ETeleportType::TeleportPhysics);
		}
		else if (!bLanded)
		{
			bLanded = true;
			FRdtScene::Place(Damar, FVector(To.X, To.Y, 0.0), Damar->GetActorRotation().Yaw);
			RdtAsset::Vary(Damar, TEXT("langkah_rumput"), 4, 1.0f, 0.0f, 0.8f);
			ARdtPuffs::Splash(Damar->GetWorld(), To - FVector(0.0, 0.0, 92.0), 50.0f, 16, 8.0f, 200.0f);
		}
		if (Time > 1.4)
		{
			Damar->Watch = RdtSpring::Lid + FVector(0.0, 0.0, 210.0);
			FRdtScene::Face(Damar, RdtSpring::Lid);
		}
	};
	Shots.Add(MoveTemp(Out));
	Game.PlayScene(TEXT("sumur"), MoveTemp(Shots), [this, Damar]
	{
		Damar->Watch.Reset();
		Enter(EStoryBeat::Air);
	});
}

FString FRdtStory::GetSpringObjective(bool bDamar) const
{
	const FSpringSim& Sim = House.Spring;
	const FVector Sole = House.Damar->GetActorLocation() - FVector(0.0, 0.0, 96.0) - UHouseStateSubsystem::SpringOrigin;
	if (!Sim.bInside)
	{
		if (bDamar)
		{
			return Sim.bOpen ? TEXT("Turun ke gua Kakek") : TEXT("Cari asal suara ketukan");
		}
		return House.bLightsOn ? FString() : FString(TEXT("Bikin rumahnya terang buat Damar"));
	}
	if (Sim.bAfloat)
	{
		return bDamar ? TEXT("Awas balok!") : TEXT("Awas balok!");
	}
	if (Sim.bGateOpen)
	{
		return bDamar ? TEXT("Naik ke rakit!") : TEXT("Pegangan, airnya naik!");
	}
	if (!Sim.bPinned)
	{
		if (Sim.IsRiding())
		{
			return bDamar ? (Sim.bAboard ? TEXT("Awas batu yang menjuntai") : TEXT("Naik ke papan gantung")) : Sim.bAboard ? TEXT("Antar Damar lewat sarang kelelawar") : TEXT("Tunggu Damar naik ke papan");
		}
		if (Sole.X < 1110.0)
		{
			return bDamar ? (House.bNight ? TEXT("Cari saluran buangan Kakek") : TEXT("Cari mata air Kakek")) : (House.bNight ? TEXT("Temani Damar ke saluran buangan") : TEXT("Temani Damar ke mata air"));
		}
		if (Sole.Z > 150.0)
		{
			return bDamar ? TEXT("Bikin papannya nggak turun lagi") : TEXT("Tahan! Damar lagi di atas");
		}
		return bDamar ? TEXT("Naik ke teras atas") : TEXT("Bantu Damar naik ke teras atas");
	}
	if (Sim.Tears < FSpringSim::RootHits)
	{
		return bDamar ? FString::Printf(TEXT("Singkirkan akarnya (%d/3)"), Sim.Tears) : Sim.Tension > FSpringSim::Taut ? FString(TEXT("SEKARANG!")) : FString(TEXT("Bantu Damar singkirkan akarnya"));
	}
	if (!Sim.bChained)
	{
		return bDamar ? TEXT("Terus ke ujung gua") : TEXT("Temani Damar ke ujung gua");
	}
	return bDamar ? TEXT("Buka pintu airnya") : Sim.IsChainTaut() ? TEXT("Tahan terus!") : TEXT("Bantu Damar buka pintu air");
}

TOptional<FVector> FRdtStory::GetSpringGoal(bool bDamar) const
{
	const FSpringSim& Sim = House.Spring;
	if (!bDamar)
	{
		return !Sim.bInside && !House.bLightsOn ? UHouseStateSubsystem::InteriorOrigin + ARdtGameMode::SwitchLocation : TOptional<FVector>();
	}
	if (!Sim.bInside)
	{
		return RdtSpring::Door + FVector(0.0, 0.0, 70.0);
	}
	const FVector Sole = House.Damar->GetActorLocation() - FVector(0.0, 0.0, 96.0) - UHouseStateSubsystem::SpringOrigin;
	auto Spot = [](int32 Index) { return UHouseStateSubsystem::SpringOrigin + FVector(RdtSpring::Floor[Index].At, RdtSpring::Floor[Index].Top + 30.0); };
	if (Sim.bAfloat)
	{
		return {};
	}
	if (Sim.IsRiding())
	{
		return Sim.bAboard ? TOptional<FVector>() : UHouseStateSubsystem::SpringOrigin + FVector(Sim.X, RdtSpring::PlankY, RdtSpring::PlankTop + 40.0);
	}
	if (Sim.bGateOpen)
	{
		const ARdtSpring* Spring = ARdtSpring::Find(Game.GetWorld());
		return Spring ? Spring->GetDeck() + FVector(0.0, 0.0, 30.0) : TOptional<FVector>();
	}
	if (Sim.bChained && Sole.X > 2800.0)
	{
		return UHouseStateSubsystem::SpringOrigin + RdtSpring::Wheel + FVector(0.0, 0.0, 80.0);
	}
	// Selalu pijakan berikutnya, bukan ujungnya sekaligus.
	for (int32 Index = 4; Index < RdtSpring::Footholds; ++Index)
	{
		if (Sole.X < RdtSpring::Floor[Index].At.X - RdtSpring::Floor[Index].Half.X)
		{
			if (Index == 5)
			{
				return UHouseStateSubsystem::SpringOrigin + RdtSpring::Lift + FVector(0.0, 0.0, Sim.GetLiftTop() + 30.0);
			}
			if (Index == 9)
			{
				break;
			}
			return Spot(Index);
		}
		if (Index == 5 && !Sim.bPinned && Sole.X > 1560.0)
		{
			return UHouseStateSubsystem::SpringOrigin + RdtSpring::Pin + FVector(0.0, 0.0, 80.0);
		}
	}
	return Sim.Tears < FSpringSim::RootHits ? UHouseStateSubsystem::SpringOrigin + RdtSpring::RootEnd + FVector(0.0, 0.0, 110.0) : Spot(9);
}

TPair<const TCHAR*, const TCHAR*> FRdtStory::GetSpringHint() const
{
	const FSpringSim& Sim = House.Spring;
	if (!Sim.bInside)
	{
		if (!House.bLightsOn)
		{
			return {TEXT("J Di bawah gelap. Nyalakan lampu dapurnya dulu, Kirana."), TEXT("J Saklarnya di dinding kanan dapur. Dekati, lalu tekan {E}.")};
		}
		return Sim.bOpen ? TPair<const TCHAR*, const TCHAR*>{TEXT("J Pintunya sudah kebuka, Dam."), TEXT("J Berdiri di depan pintu tanah, lalu tekan {P}.")}
			: TPair<const TCHAR*, const TCHAR*>{TEXT("J Dengar ketukannya, Dam. Makin dekat makin keras."), TEXT("J Di dekat gerbang kampung. Ikuti panah kuning ke pintu kayu di tanah.")};
	}
	if (Sim.bAfloat)
	{
		return {TEXT("J Rakitnya ikut berat kalian berdua. Jalan ke arah yang sama."), TEXT("J Lihat baloknya. Kalau baloknya di kiri, dua-duanya ke kanan.")};
	}
	if (Sim.bGateOpen)
	{
		return {TEXT("J Naik ke rakit, Dam! Airnya sudah naik."), TEXT("J Rakitnya di antara dua teras. Lompat pakai {Enter}.")};
	}
	if (!Sim.bPinned)
	{
		if (Sim.IsRiding())
		{
			return {TEXT("J Selama gelap, kelelawarnya tidur. Batunya dihafalkan dulu sebelum gelap."), TEXT("J Kirana ke kanan: maju. Dekat sarang, tarik tali lampu pakai {E}. Damar geser ke sisi papan yang kosong.")};
		}
		return {TEXT("J Papan itu naik kalau rumahnya maju."), TEXT("J Damar berdiri di papan. Kirana jalan ke kanan terus sampai Damar menarik tuasnya pakai {P}.")};
	}
	if (Sim.Tears < FSpringSim::RootHits)
	{
		return {TEXT("J Akar lembek nggak bisa putus. Harus ditarik kencang dulu."), TEXT("J Damar tekan {P} berkali-kali. Kirana ke kiri dulu, lalu lari ke kanan waktu akarnya kencang.")};
	}
	if (!Sim.bChained)
	{
		return {TEXT("J Majukan rumahnya sampai ujung, Kirana."), TEXT("J Kirana jalan ke kanan. Damar lompat ke rakit, lalu ke teras seberang.")};
	}
	return {TEXT("J Rodanya cuma mau muter kalau rantainya kencang."), TEXT("J Kirana jalan ke kiri dan tahan di situ. Damar tekan {P} berkali-kali di depan roda.")};
}
