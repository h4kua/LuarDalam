// Cerita Tempuran: rumahnya jadi satu-satunya lampu di dasar lembah, dan kincir Kakek yang ompong dipasangi bilahnya lagi.
#include "Engine/StaticMeshActor.h"
#include "HouseCarried.h"
#include "RdtBody.h"
#include "RdtChapters.h"
#include "RdtCharacters.h"
#include "RdtConfluence.h"
#include "RdtGameMode.h"
#include "RdtGutter.h"
#include "RdtMath.h"
#include "RdtMend.h"
#include "RdtPad.h"
#include "RdtPuffs.h"
#include "RdtScene.h"
#include "RdtSound.h"
#include "RdtStory.h"
#include "RumahDiTangan.h"

using namespace RdtConfluence;

namespace
{
	FVector At(double X, double Y, double Z) { return UHouseStateSubsystem::ConfluenceOrigin + FVector(X, Y, Z); }
	FVector Loft(double X, double Y, double Z) { return UHouseStateSubsystem::AtticOrigin + FVector(X, Y, Z); }
}

void FRdtStory::PrepareConfluence(int32 Rest)
{
	House.bNight = true;
	House.bGutter = false;
	House.Lamps.bPeer = false;
	SetNight();
	House.Kirana->WearGear();
	House.bLightsOn = true;
	Done.Append({TEXT("panci"), TEXT("jembatan jadi"), TEXT("lampu nyala"), TEXT("jatuh pertama")});
	if (ARdtGutter* Gutter = ARdtGutter::Find(Game.GetWorld()))
	{
		Gutter->Leave();
	}
	ARdtConfluence::Build(Game.GetWorld());
	FConfluenceSim& Sim = House.Confluence;
	Sim = FConfluenceSim();
	const EConfluence Stage = EConfluence(FMath::Clamp(Rest, 0, int32(EConfluence::Scale)));
	Sim.Enter(Stage);
	ADamarCharacter* Damar = House.Damar.Get();
	House.bAttic = true;
	House.Kirana->SetActorLocation(Loft(620.0, 60.0, 99.0), false, nullptr, ETeleportType::TeleportPhysics);
	// Menyerong dari beringin: tepat di depannya, kamera di belakang Damar terjepit batang.
	FVector Stand = FVector(260.0, -330.0, RootTop);
	const double Yaw = Stage == EConfluence::Roots ? 130.0 : 90.0;
	if (Stage == EConfluence::Lighthouse)
	{
		Stand = FVector(0.0, 160.0, 0.0);
	}
	else if (Stage > EConfluence::Lighthouse)
	{
		// Diulang di tengah jalan: rumahnya sudah di dudukannya.
		Sim.bParked = true;
		House.House->Park(ARdtConfluence::GetSeat(Stage >= EConfluence::Wheel));
		Stand = Stage >= EConfluence::Wheel ? WheelCradle * FVector(1.0, 1.0, 0.0) + FVector(180.0, 120.0, 0.0) : Cradle * FVector(1.0, 1.0, 0.0) + FVector(-180.0, 140.0, 0.0);
	}
	Damar->SetActorLocationAndRotation(ARdtConfluence::At(Stand) + FVector(0.0, 0.0, 99.0), FRotator(0.0, Yaw, 0.0), false, nullptr, ETeleportType::TeleportPhysics);
	Damar->GetController()->SetControlRotation(FRotator(-12.0, Yaw, 0.0));
	// Turun dari talang kakinya masih melayang tanpa berat. Di sini ia kembali berpijak dan menggendong rumahnya.
	Damar->GetCharacterMovement()->StopMovementImmediately();
	Damar->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
	if (!House.bCarried && !Sim.bParked)
	{
		House.House->AttachToCarrier(Damar, true);
	}
}

void FRdtStory::EnterConfluence()
{
	SetNight();
	ConfluenceWait = 0.0;
	if (House.Confluence.Stage > EConfluence::Roots)
	{
		Done.Append({TEXT("tiba di tempuran"), TEXT("rumah digantung"), TEXT("sampai dasar")});
	}
	if (House.Confluence.Stage > EConfluence::Lighthouse)
	{
		Done.Append({TEXT("rumah ditaruh"), TEXT("kincir ompong"), TEXT("jangan jauh")});
	}
}

void FRdtStory::ReachConfluence(EConfluence Stage)
{
	const bool bParked = House.Confluence.bParked;
	House.Confluence.Enter(Stage);
	House.Confluence.bParked = Stage == EConfluence::Scale || (Stage != EConfluence::Wheel && bParked);
	ConfluenceWait = 0.0;
	Game.GetProgress()->NightRest = int32(Stage);
	Game.GetProgress()->Store();
}

void FRdtStory::TickConfluence(float DeltaTime)
{
	FConfluenceSim& Sim = House.Confluence;
	if (Once(TEXT("tiba di tempuran")))
	{
		PlayConfluence();
		return;
	}
	EConfluenceEvent Event;
	while (Sim.Take(Event))
	{
		HearConfluence(Event);
		if (Game.GetScene())
		{
			return;
		}
	}
	const ADamarCharacter* Damar = House.Damar.Get();
	const FVector Feet = Damar->GetActorLocation() - UHouseStateSubsystem::ConfluenceOrigin - FVector(0.0, 0.0, 98.0);
	const bool bFree = Lines.Num() == 0;
	ConfluenceWait += DeltaTime;
	switch (Sim.Stage)
	{
	case EConfluence::Roots:
		if (Sim.bBusy && Once(TEXT("rumah digantung")))
		{
			ConfluenceWait = 0.0;
			Say({TEXT("K?Aku ngadep tebing, nih. Akarnya kelihatan semua."), TEXT("D Bagus. Terangin yang mau kupegang."), TEXT("K Yang mengkilap jangan. Itu licin.")});
		}
		else if (!Sim.bBusy && !Sim.Roots.IsEnd() && bFree && ConfluenceWait > 30.0 && Once(TEXT("ragu turun")))
		{
			Say({TEXT("K?Kok berhenti?"), TEXT("D Lagi ngitung akarnya.")});
		}
		break;
	case EConfluence::Lighthouse:
		if (!House.bCarried && Once(TEXT("rumah ditaruh")))
		{
			PlayToothless();
			return;
		}
		if (!House.bCarried && bFree && FVector::Dist2D(Feet, Cradle) > 700.0 && Once(TEXT("jangan jauh")))
		{
			Say({TEXT("K Jangan jauh-jauh."), TEXT("D?Takut?"), TEXT("K Nggak. Lampunya nggak nyampe.")});
		}
		else if (!House.bCarried && bFree && !Damar->IsLitHere() && ConfluenceWait > 14.0 && Once(TEXT("jalan gelap")))
		{
			Say({TEXT("D Kir, aku nggak lihat kakiku sendiri."), TEXT("K Bentar. Kugeser ke kamu.")});
		}
		else if (!House.bCarried && bFree && ConfluenceWait > 34.0 && Once(TEXT("lagu nenek")))
		{
			// Lagunya selalu putus di tempat yang sama. Lanjutannya baru ketemu di balai.
			Say({TEXT("K~Hmm hmm hmm... hmm hmm..."), TEXT("D?Itu lagunya Nenek, kan?"), TEXT("K Iya. Habis bagian itu aku lupa.")});
		}
		if (Sim.KnowsAll())
		{
			ReachConfluence(EConfluence::Log);
			Interrupt({TEXT("K Ketemu tiga-tiganya. Satu muter di tengah sungai."), TEXT("D Yang itu dulu, sebelum hanyut lagi. Ada batang gede di tepi."), TEXT("K?Terus ngedorong batangnya pakai apa?"), TEXT("J Keran talang di loteng. Airnya jatuh persis ke situ.")});
		}
		break;
	case EConfluence::Log:
		if (Sim.bBusy && Sim.Drift < 0.2 && bFree && ConfluenceWait > 8.0 && !(Sim.Blade & 1) && Sim.Flow < 0.1 && Once(TEXT("minta air")))
		{
			Say({TEXT("D Batangnya balik terus ke tepi. Airnya, Kir!"), TEXT("K Kerannya di belakang. Kutinggal dulu lampunya, ya.")});
		}
		if ((Sim.Blade & 1) && Sim.bBusy && Sim.Drift < 0.04)
		{
			Sim.bBusy = false;
			House.Damar->HopDown(ARdtConfluence::At(LogStand));
		}
		else if ((Sim.Blade & 1) && !Sim.bBusy && Damar->IsOnGround() && !House.Damar->IsToiling())
		{
			ReachConfluence(EConfluence::Crow);
			PlayFive();
		}
		break;
	case EConfluence::Crow:
		if (Sim.bBusy && bFree && Sim.Cliff.Row >= 3 && Once(TEXT("siapa gantiin")))
		{
			Say({TEXT("K?Dulu waktu ngurus Nenek, siapa yang gantiin kamu kalau malam?"), TEXT("D~...Satu lagi, Kir. Tebingnya licin nih.")});
		}
		break;
	case EConfluence::Lily:
		if ((Sim.Blade & 4) && Damar->IsOnGround() && Feet.Z > -20.0 && Feet.X > -1990.0)
		{
			ReachConfluence(EConfluence::Wheel);
			Interrupt({TEXT("D+Tiga! Lengkap."), TEXT("K Sekarang masang. Dari sini lampunya nggak sampai ke roda."), TEXT("D Ya udah, rumahnya ikut.")});
		}
		else if (bFree && ConfluenceWait > 20.0 && Feet.X < -1700.0 && !Sim.Bud[0].bOpen && Once(TEXT("bunga tidur")))
		{
			Say({TEXT("D Bunganya kuncup semua. Nggak bisa diinjak."), TEXT("K Mungkin dikira masih malam."), TEXT("D Ya emang masih malam.")});
		}
		break;
	case EConfluence::Wheel:
		if (Sim.bParked && Once(TEXT("rumah di roda")))
		{
			ConfluenceWait = 0.0;
			Say({TEXT("D Aku naik ke atasnya. Putar dikit-dikit, biar celahnya lewat."), TEXT("K Pakai keran, berarti. Kalau kekencengan bilang.")});
		}
		if (Sim.bRides && bFree && FMath::Abs(Sim.Stand) > 40.0 && Sim.Spin > 22.0 && Once(TEXT("roda kencang")))
		{
			Interrupt({TEXT("D!Kekencengan! Kakiku nggak nyampe!"), TEXT("K!Kukecilin, kukecilin!")});
		}
		break;
	case EConfluence::Scale:
		if (Sim.bBusy && Once(TEXT("injak timbangan")))
		{
			Say({TEXT("D Isi embernya pelan-pelan, Kir. Ikutin aku jalan."), TEXT("K Kayak nimbang beras."), TEXT("D Berasnya aku.")});
		}
		break;
	default:
		break;
	}
}

void FRdtStory::HearConfluence(EConfluenceEvent Event)
{
	FConfluenceSim& Sim = House.Confluence;
	UWorld* World = Game.GetWorld();
	ADamarCharacter* Damar = House.Damar.Get();
	AKiranaCharacter* Kirana = House.Kirana.Get();
	const FVector Here = Damar->GetActorLocation();
	const bool bFree = Lines.Num() == 0;
	switch (Event)
	{
	case EConfluenceEvent::Dark:
		if (Sim.Stage == EConfluence::Wheel)
		{
			if (Once(TEXT("paku gelap"))) { Interrupt({TEXT("D Pakunya nggak kelihatan. Lampu, Kir!")}); }
		}
		else if (Once(TEXT("akar gelap")))
		{
			Interrupt({TEXT("D Di situ gelap. Nggak berani aku.")});
		}
		else if (bFree && Once(TEXT("akar gelap lagi")))
		{
			Say({TEXT("D Lampunya ke sebelah sini dikit.")});
		}
		break;
	case EConfluenceEvent::Slipped:
		RdtAsset::Vary(World, TEXT("kaget_damar"), 1, 0.7f, 0.0f);
		RdtAsset::Vary(World, TEXT("bentur_lunak"), 3, 0.7f, 0.0f, 0.9f);
		ARdtPuffs::Dust(World, Here + FVector(0.0, 0.0, 60.0), FVector(26.0, 20.0, 20.0), 8, 9.0f, 90.0f);
		RdtPad::Rumble(Damar, 0.8f, 0.3f);
		if (Sim.Stage == EConfluence::Roots)
		{
			// Talinya tertarik, jadi yang di dalam ikut tersentak.
			House.Quake = FMath::Max(House.Quake, 0.7);
			House.Jolt += FVector(0.0, 12.0, 16.0);
			RdtPad::Rumble(Kirana, 0.6f, 0.3f);
			if (Once(TEXT("licin pertama")))
			{
				Interrupt({TEXT("D!Licin! Licin!"), TEXT("K!Talinya nahan! Kamu nggak apa-apa?"), TEXT("D Nggak apa-apa. Jantungku yang jatuh.")});
			}
		}
		break;
	case EConfluenceEvent::RootRest:
		RdtAsset::Play(World, TEXT("pegang"), 0.5f, 0.85f);
		if (Sim.Stage == EConfluence::Roots && Sim.Roots.Row == 4 && Once(TEXT("akar satu")))
		{
			Interrupt({TEXT("D Napas dulu. Akarnya gede di sini."), TEXT("K Dari jendela, kamu kayak cicak.")});
		}
		else if (Sim.Stage == EConfluence::Roots && Sim.Roots.Row == 8 && Once(TEXT("akar dua")))
		{
			Interrupt({TEXT("K?Kamu dulu sering lewat sini?"), TEXT("D Sama Kakek. Aku di punggungnya, sekarang kebalik.")});
		}
		break;
	case EConfluenceEvent::RootEnd:
		Sim.bBusy = false;
		Damar->HopDown(At(Sim.GetClimber().X, 150.0, 0.0));
		House.House->AttachToCarrier(Damar, true);
		Damar->GetController()->SetControlRotation(FRotator(-12.0, 90.0, 0.0));
		Blink(0.6);
		ReachConfluence(EConfluence::Lighthouse);
		Done.Add(TEXT("sampai dasar"));
		Interrupt({TEXT("K+Turun juga!"), TEXT("D Kakiku masih goyang."), TEXT("K?Itu di tengah kok ada tumpukan batu?"), TEXT("D Dudukan lampunya Kakek. Dulu dinyalain buat yang pulang malam."), TEXT("K Sekarang lampunya kita, dong.")});
		break;
	case EConfluenceEvent::Found:
	{
		RdtAsset::Play(World, TEXT("dapat"), 0.45f, 1.0f + 0.08f * FMath::CountBits(uint64(Sim.Found)));
		RdtPad::Rumble(Kirana, 0.3f, 0.12f);
		const int32 Last = Sim.Staring;
		if ((Sim.Found & 1) && Once(TEXT("lihat bilah sungai")))
		{
			Interrupt({TEXT("K Ada yang mengkilap, muter-muter di air!"), TEXT("D Bilahnya. Keisep pusaran.")});
		}
		else if ((Sim.Found & 2) && Once(TEXT("lihat bilah gagak")))
		{
			Interrupt({TEXT("K Di atas tebing sebelah sana! Ada sarang burung."), TEXT("D Gagak. Pasti dikira perhiasan.")});
		}
		else if ((Sim.Found & 4) && Once(TEXT("lihat bilah kolam")))
		{
			Interrupt({TEXT("K Satu ketindihan gerobak, di seberang kolam."), TEXT("D Gerobaknya Kang Ujang itu. Dicariin dari lebaran.")});
		}
		if (Last == INDEX_NONE && !Sim.bHook && Sim.Found == 7 && Once(TEXT("butuh galah")))
		{
			Say({TEXT("D Yang di sungai nggak kejangkau tangan. Aku cari galah dulu.")});
		}
		break;
	}
	case EConfluenceEvent::FishEye:
		RdtAsset::Vary(World, TEXT("cebur"), 1, 0.4f, 0.0f, 1.3f);
		Interrupt({TEXT("K+Itu satu! ...Yah, matanya kedip."), TEXT("D Ikan mas. Gede banget, ya?"), TEXT("K Dia melotot ke aku.")});
		break;
	case EConfluenceEvent::Bell:
		RdtAsset::Play(World, TEXT("lonceng_makan"), 0.3f, 1.5f);
		Interrupt({TEXT("K+Mengkilap! Ada bunyinya juga!"), TEXT("D Lonceng joran. Punya Pak Darto, kalau mancing ketiduran.")});
		break;
	case EConfluenceEvent::LogTipped:
		RdtAsset::Play(World, TEXT("kaget_damar"), 0.7f);
		if (Once(TEXT("kecebur batang")))
		{
			Interrupt({TEXT("D!Dingiiin!"), TEXT("K Badannya dilawanin ke sisi yang naik, Dam!")});
		}
		break;
	case EConfluenceEvent::HookMissed:
		RdtAsset::Vary(World, TEXT("wusss"), 1, 0.4f, 0.0f, 1.3f);
		if (bFree && Once(TEXT("galah meleset")))
		{
			Say({TEXT("D Meleset. Dia muter terus."), TEXT("K Tunggu pas lewat depanmu.")});
		}
		break;
	case EConfluenceEvent::LogBlade:
		RdtAsset::Play(World, TEXT("dapat"), 0.6f);
		RdtAsset::Vary(World, TEXT("bentur_kayu"), 3, 0.6f, 0.0f, 1.1f);
		Interrupt({TEXT("D+Kena! Tutup airnya, Kir, aku mau pulang!")});
		break;
	case EConfluenceEvent::CrowCall:
		RdtAsset::Vary(World, TEXT("gagak"), 3, 0.8f, 0.0f);
		if (Once(TEXT("gagak marah")))
		{
			Interrupt({TEXT("D!Dia ngincer kepalaku!"), TEXT("K!Kusilauin! Kusilauin!")});
		}
		break;
	case EConfluenceEvent::CrowFlees:
		RdtAsset::Vary(World, TEXT("gagak"), 3, 0.5f, 0.0f, 1.25f);
		RdtAsset::Play(World, TEXT("kibas"), 0.6f);
		if (bFree && Once(TEXT("gagak silau")))
		{
			Say({TEXT("K+Hus! Pergi sana!"), TEXT("D Lampunya jangan lupa balik ke batunya.")});
		}
		break;
	case EConfluenceEvent::CrowHits:
		RdtAsset::Play(World, TEXT("kibas"), 0.9f, 0.9f);
		RdtAsset::Play(World, TEXT("kaget_damar"), 0.7f);
		RdtPad::Rumble(Damar, 0.9f, 0.35f);
		ARdtPuffs::Dust(World, Here + FVector(-20.0, 0.0, 90.0), FVector(24.0, 24.0, 24.0), 10, 8.0f, 160.0f);
		break;
	case EConfluenceEvent::CrowTop:
		Sim.Blade |= 2;
		PlayNest();
		break;
	case EConfluenceEvent::BudOpens:
		RdtAsset::Vary(World, TEXT("daun_gugur"), 1, 0.4f, 0.0f, 1.35f);
		if (Once(TEXT("bunga mekar")))
		{
			Interrupt({TEXT("K+Mekar! Dikira matahari kali."), TEXT("D Tahan di situ. Aku lompat.")});
		}
		break;
	case EConfluenceEvent::BudShakes:
		RdtAsset::Vary(World, TEXT("daun_gugur"), 1, 0.3f, 0.0f, 0.8f);
		if (bFree && Once(TEXT("bunga gemetar")))
		{
			Say({TEXT("D?Kir, ini kok goyang-goyang?"), TEXT("K Mau tidur lagi dia. Cepetan!")});
		}
		break;
	case EConfluenceEvent::CartUp:
		RdtAsset::Vary(World, TEXT("derit"), 1, 0.7f, 0.0f, 0.9f);
		RdtAsset::Play(World, TEXT("dapat"), 0.6f);
		Interrupt({TEXT("D+Dapat! Jangan digeser dulu lampunya, aku balik."), TEXT("K Iya, iya. Bunganya kujagain.")});
		break;
	case EConfluenceEvent::Mounted:
		if (Once(TEXT("di atas roda")))
		{
			Interrupt({TEXT("D Oke, udah di atas. Goyang dikit rodanya."), TEXT("K?Dari sini kamu kecil banget."), TEXT("D Kamu yang kecil.")});
		}
		break;
	case EConfluenceEvent::Thrown:
		RdtAsset::Play(World, TEXT("kaget_damar"), 0.8f);
		RdtAsset::Play(World, TEXT("wusss"), 0.6f);
		RdtPad::Rumble(Damar, 0.8f, 0.3f);
		break;
	case EConfluenceEvent::Nailed:
		RdtAsset::Vary(World, TEXT("bentur_kayu"), 3, 0.8f, 0.0f, 0.8f);
		RdtAsset::Play(World, TEXT("dapat"), 0.5f, 1.0f + 0.08f * Sim.GetNailed());
		if (Sim.GetNailed() == 1 && Once(TEXT("bilah satu")))
		{
			Interrupt({TEXT("D+Satu!"), TEXT("K Pakunya masih kamu simpan di saku?"), TEXT("D Dari nambal genteng tadi.")});
		}
		else if (Sim.GetNailed() == 2 && Once(TEXT("bilah dua")))
		{
			Interrupt({TEXT("K Rodanya jadi enteng, ya."), TEXT("D Tinggal satu. Pelan-pelan.")});
		}
		break;
	case EConfluenceEvent::WheelDone:
		PlayWheel();
		break;
	case EConfluenceEvent::ScaleDip:
		RdtAsset::Play(World, TEXT("kaget_damar"), 0.7f);
		// Rumahnya ikut tercelup: airnya menghantam jendela dan Kirana terbanting.
		House.Jolt += FVector(7.0, 6.0, 0.0);
		Game.Harm(false, EHurt::Soaked);
		RdtAsset::Vary(World, TEXT("derit"), 1, 0.7f, 0.0f, 0.7f);
		if (Once(TEXT("timbangan turun")))
		{
			Interrupt({TEXT("D!Turun, turun, turun!"), TEXT("K Embernya kurang! Makin jauh kamu jalan, makin berat!")});
		}
		break;
	case EConfluenceEvent::ScaleSteep:
		if (bFree && Once(TEXT("timbangan nungging")))
		{
			Interrupt({TEXT("D Nungging, Kir! Sandalku merosot!"), TEXT("K Kebanyakan air. Kututup dulu.")});
		}
		break;
	case EConfluenceEvent::Crossed:
		PlayCrossing();
		break;
	default:
		break;
	}
}

void FRdtStory::PlayConfluence()
{
	ADamarCharacter* Damar = House.Damar.Get();
	AKiranaCharacter* Kirana = House.Kirana.Get();
	SceneSong = 0.35f;
	TArray<FRdtShot> Shots;
	// Dari seberang sungai: satu jendela menyala di bibir tebing, dan kampung di belakang kamera.
	FRdtShot Far;
	Far.Length = 6.0;
	Far.FadeIn = 1.2f;
	Far.Camera = {At(1500.0, 4300.0, 420.0), At(900.0, 3900.0, 520.0), At(500.0, 0.0, 560.0), At(200.0, 0.0, 760.0), 58.0f, 50.0f};
	Far.Begin = [Damar] { FRdtScene::Place(Damar, At(0.0, -200.0, RootTop), 90.0); };
	Far.Lines = {TEXT("K?Itu suara air, ya?"), TEXT("D Dua sungai. Ketemunya di bawah sini."), TEXT("K+Tempuran! Dulu kita nggak boleh main ke sini.")};
	Shots.Add(MoveTemp(Far));
	FRdtShot Pulley;
	Pulley.Length = 6.0;
	Pulley.Camera = {At(330.0, 240.0, 1390.0), At(290.0, 220.0, 1400.0), At(0.0, -120.0, 1370.0), At(0.0, 40.0, 1440.0), 56.0f, 50.0f};
	Pulley.Lines = {TEXT("D Katrolnya Kakek masih ada. Rumahnya kugantung, ya."), TEXT("K?Digantung? Aku di dalam, Dam."), TEXT("D Talinya kuikat ke pinggangku. Kalau aku jatuh, kamu yang nahan."), TEXT("K!Aku segede biji jagung!")};
	Pulley.Act = [Damar](double Time) { Damar->Watch = At(60.0, 330.0, Time > 2.5 ? 1200.0 : 1360.0); };
	Shots.Add(MoveTemp(Pulley));
	FRdtShot Lens;
	Lens.Length = 5.0;
	Lens.Share = 0.0;
	Lens.Camera = {Loft(610.0, -230.0, 210.0), Loft(650.0, -210.0, 205.0), Loft(960.0, 10.0, 190.0), Loft(970.0, 10.0, 200.0), 60.0f, 52.0f};
	Lens.Begin = [Kirana] { FRdtScene::Place(Kirana, Loft(800.0, 20.0, 0.0), 0.0); };
	Lens.Lines = {TEXT("K Kaca pembesarnya masih di jendela. Kutaruh lampu badai di belakangnya."), TEXT("D!Silau! Itu lampu apa matahari?"), TEXT("K+Lampu Kakek. Kamu jalan, aku yang nerangin.")};
	Lens.Act = [Kirana](double) { Kirana->Watch = Loft(1000.0, 0.0, 215.0); };
	Shots.Add(MoveTemp(Lens));
	Game.PlayScene(TEXT("tempuran"), MoveTemp(Shots), [Damar, Kirana]
	{
		Damar->Watch.Reset();
		Kirana->Watch.Reset();
	});
}

void FRdtStory::PlayToothless()
{
	ADamarCharacter* Damar = House.Damar.Get();
	House.Confluence.bLens = House.Confluence.bValve = false;
	ConfluenceWait = 0.0;
	SceneSong = 0.4f;
	TArray<FRdtShot> Shots;
	FRdtShot Down;
	Down.Length = 4.0;
	Down.Camera = {At(330.0, 1880.0, 300.0), At(290.0, 1850.0, 300.0), At(0.0, 1440.0, 230.0), At(0.0, 1440.0, 235.0), 52.0f, 46.0f};
	Down.Begin = [Damar] { FRdtScene::Place(Damar, At(-150.0, 1540.0, 0.0), 40.0); };
	Down.Lines = {TEXT("D Pas. Kayak dibikin buat rumah kita."), TEXT("K?Tanganmu nggak pegal dari tadi?"), TEXT("D Baru kerasa sekarang.")};
	Shots.Add(MoveTemp(Down));
	// Jembatan yang menungging, embernya yang kosong, lalu roda yang ompong: urutan sebabnya, supaya jelas kenapa bilahnya dicari.
	FRdtShot Tip;
	Tip.Length = 5.0;
	Tip.Camera = {At(2300.0, 1650.0, 330.0), At(2380.0, 1700.0, 340.0), At(3000.0, 3000.0, 20.0), At(2960.0, 2700.0, 20.0), 60.0f, 54.0f};
	Tip.Lines = {TEXT("D Itu jembatan timbang Kakek. Ujungnya nungging gitu, nggak bisa dilewatin."), TEXT("K?Kenapa bisa nungging?"), TEXT("D Embernya kosong. Air embernya dari kincir.")};
	Shots.Add(MoveTemp(Tip));
	FRdtShot Gap;
	Gap.Length = 5.5;
	Gap.Camera = {At(1450.0, 1650.0, 300.0), At(1520.0, 1700.0, 380.0), At(1900.0, 2480.0, 420.0), At(1900.0, 2480.0, 460.0), 60.0f, 52.0f};
	Gap.Lines = {TEXT("K Kincirnya ompong. Bilahnya kurang tiga."), TEXT("D Kebawa banjir minggu lalu. Paling nyangkut di sekitar sini."), TEXT("K Kucariin dari atas. Yang basah pasti mengkilap.")};
	Shots.Add(MoveTemp(Gap));
	Game.PlayScene(TEXT("ompong"), MoveTemp(Shots), [this]
	{
		Done.Add(TEXT("kincir ompong"));
		FRdtScene::Place(House.Kirana.Get(), Loft(760.0, 40.0, 0.0), 0.0);
	});
}

void FRdtStory::PlayFive()
{
	ADamarCharacter* Damar = House.Damar.Get();
	House.Confluence.bLens = House.Confluence.bValve = false;
	TArray<FRdtShot> Shots;
	FRdtShot Five;
	Five.Length = 4.5;
	Five.Camera = {At(250.0, 1700.0, 300.0), At(215.0, 1670.0, 292.0), At(-30.0, 1480.0, 232.0), At(-30.0, 1480.0, 236.0), 46.0f, 40.0f};
	Five.Begin = [Damar] { FRdtScene::Place(Damar, At(-70.0, 1610.0, 0.0), -70.0); };
	Five.Lines = {TEXT("D+Satu! Tos dulu."), TEXT("K+Jarimu aja, jangan sekepalan!"), TEXT("K Berikutnya yang di sarang gagak, ya."), TEXT("J~Yang itu kalian berdua saja. Aku jaga rumah.")};
	Five.Act = [this, Damar, bMet = MakeShared<bool>(false)](double Time)
	{
		Damar->Watch = ARdtConfluence::At(ARdtConfluence::GetEye(House));
		if (Time > 1.2 && !*bMet)
		{
			*bMet = true;
			Damar->Swat(ARdtConfluence::At(ARdtConfluence::GetEye(House)));
			RdtAsset::Vary(Game.GetWorld(), TEXT("bentur_lunak"), 3, 0.5f, 0.0f, 1.4f);
			House.Jolt += FVector(0.0, 0.0, 9.0);
		}
	};
	Shots.Add(MoveTemp(Five));
	Game.PlayScene(TEXT("tos"), MoveTemp(Shots), [Damar]
	{
		// Berdiri lepas dari dudukannya, menghadap tebing, supaya kameranya tidak terjepit batu.
		Damar->Watch.Reset();
		FRdtScene::Place(Damar, At(260.0, 1700.0, 0.0), 0.0);
		Damar->GetController()->SetControlRotation(FRotator(-12.0, 0.0, 0.0));
	});
}

void FRdtStory::PlayNest()
{
	ADamarCharacter* Damar = House.Damar.Get();
	House.Confluence.bLens = House.Confluence.bValve = false;
	const FVector Nest = FConfluenceSim::GetBlade(1);
	TArray<FRdtShot> Shots;
	FRdtShot Top;
	Top.Length = 6.0;
	Top.Camera = {ARdtConfluence::At(Nest + FVector(-460.0, 260.0, 190.0)), ARdtConfluence::At(Nest + FVector(-400.0, 240.0, 170.0)), ARdtConfluence::At(Nest + FVector(0.0, -40.0, 60.0)), ARdtConfluence::At(Nest + FVector(0.0, -30.0, 60.0)), 54.0f, 46.0f};
	Top.Begin = [this, Damar, Nest]
	{
		House.Confluence.bBusy = false;
		Damar->EndToil();
		FRdtScene::Place(Damar, ARdtConfluence::At(FVector(Nest.X - 30.0, Nest.Y - 170.0, RootTop)), 80.0);
		RdtAsset::Vary(Game.GetWorld(), TEXT("gagak"), 3, 0.5f, 0.0f, 0.9f);
	};
	Top.Act = [Damar, Nest](double) { Damar->Watch = ARdtConfluence::At(Nest); };
	Top.Lines = {TEXT("D Sendok, kancing, kunci sepeda. Bilah kita dijadiin lantai."), TEXT("K Bilang permisi."), TEXT("D Permisi, ya, Bu."), TEXT("K?Kunci sepedanya punya siapa?"), TEXT("D Punyaku. Tahun lalu.")};
	Top.FadeOut = 0.6f;
	Shots.Add(MoveTemp(Top));
	Game.PlayScene(TEXT("sarang"), MoveTemp(Shots), [this, Damar]
	{
		House.Confluence.bBusy = false;
		Damar->EndToil();
		Damar->Watch.Reset();
		FRdtScene::Place(Damar, ARdtConfluence::At(CrowFoot + FVector(-90.0, 0.0, 0.0)), 180.0);
		Damar->LookToward(ARdtConfluence::At(PondStand));
		ReachConfluence(EConfluence::Lily);
		Blink(0.7);
		Say({TEXT("D Dua. Tinggal yang di seberang kolam."), TEXT("K Jalannya jauh. Kuikutin pakai lampu.")});
	});
}

void FRdtStory::PlayWheel()
{
	ADamarCharacter* Damar = House.Damar.Get();
	House.Confluence.bLens = House.Confluence.bValve = false;
	SceneSong = 0.6f;
	TArray<FRdtShot> Shots;
	FRdtShot Turns;
	Turns.Length = 8.0;
	Turns.Camera = {At(1250.0, 1500.0, 260.0), At(1050.0, 1350.0, 420.0), At(1900.0, 2480.0, 420.0), At(2150.0, 2350.0, 330.0), 58.0f, 62.0f};
	Turns.Begin = [this, Damar]
	{
		ReachConfluence(EConfluence::Scale);
		Damar->EndToil();
		FRdtScene::Place(Damar, At(1560.0, 1840.0, 0.0), 60.0);
	};
	Turns.Act = [Damar](double) { Damar->Watch = At(1900.0, 2480.0, 560.0); };
	// Bunyinya yang bicara. Mereka cuma mendengarkan.
	Turns.Lines = {TEXT("K~...Bunyinya."), TEXT("D~Iya.")};
	Shots.Add(MoveTemp(Turns));
	FRdtShot Lit;
	Lit.Length = 5.0;
	Lit.Camera = {At(2350.0, 1500.0, 330.0), At(2450.0, 1560.0, 300.0), At(2950.0, 2300.0, 150.0), At(3000.0, 2600.0, 60.0), 58.0f, 54.0f};
	Lit.Lines = {TEXT("D Lampunya ikut nyala. Airnya udah naik ke pipa."), TEXT("K Berarti embernya bisa diisi dari keranku."), TEXT("D Aku nyeberang duluan, sekalian ngetes.")};
	Shots.Add(MoveTemp(Lit));
	Game.PlayScene(TEXT("berputar"), MoveTemp(Shots), [this, Damar]
	{
		if (House.Confluence.Stage != EConfluence::Scale)
		{
			ReachConfluence(EConfluence::Scale);
		}
		Damar->EndToil();
		Damar->Watch.Reset();
		FRdtScene::Place(Damar, At(1560.0, 1840.0, 0.0), 20.0);
	});
}

void FRdtStory::PlayCrossing()
{
	ADamarCharacter* Damar = House.Damar.Get();
	UWorld* World = Game.GetWorld();
	House.Confluence.bLens = House.Confluence.bValve = false;
	House.Confluence.bBusy = false;
	Damar->EndToil();
	SceneSong = 0.5f;
	const auto Seat = [this, Damar]
	{
		House.Confluence.Stage = EConfluence::Done;
		House.Confluence.Tilt = 0.0;
		House.Confluence.Level = 0.82;
		House.House->AttachToCarrier(Damar, true);
		FRdtScene::Place(Damar, At(3000.0, 4010.0, 0.0), 90.0);
	};
	TArray<FRdtShot> Shots;
	FRdtShot Tie;
	Tie.Length = 5.0;
	Tie.Camera = {At(3420.0, 4300.0, 240.0), At(3380.0, 4260.0, 235.0), At(3000.0, 3900.0, 100.0), At(3000.0, 3900.0, 110.0), 54.0f, 50.0f};
	Tie.Begin = [Damar] { FRdtScene::Place(Damar, At(3000.0, 4000.0, 0.0), -90.0); };
	Tie.Lines = {TEXT("D+Sampai! Embernya kuikat biar nggak goyang."), TEXT("K?Terus aku?"), TEXT("D Bentar. Kujemput.")};
	Tie.FadeOut = 0.5f;
	Shots.Add(MoveTemp(Tie));
	FRdtShot Prints;
	Prints.Length = 7.0;
	Prints.FadeIn = 0.6f;
	Prints.Camera = {At(3260.0, 4360.0, 150.0), At(3230.0, 4420.0, 140.0), At(3000.0, 4180.0, 60.0), At(3000.0, 4300.0, 20.0), 52.0f, 44.0f};
	Prints.Begin = [this, World, Seat]
	{
		Seat();
		if (AStaticMeshActor* Wet = World->SpawnActor<AStaticMeshActor>(At(3000.0, 4300.0, 2.0), FRotator(0.0, 90.0, 0.0)))
		{
			Wet->SetMobility(EComponentMobility::Movable);
			Wet->GetStaticMeshComponent()->SetStaticMesh(RdtAsset::Mesh(TEXT("SM_JejakBasah")));
			Wet->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("NoCollision"));
		}
		RdtAsset::Play(World, TEXT("lonceng_makan"), 0.16f, 1.9f);
	};
	Prints.Act = [Damar](double) { Damar->Watch = At(3000.0, 4680.0, 60.0); };
	Prints.Lines = {TEXT("K?Ini jejak siapa? Masih basah."), TEXT("D Barusan ada yang krincing. Kayak kalungnya Oyen."), TEXT("K?Dia ikut?"), TEXT("D Mana mungkin. Dia nggak pernah jauh dari kursi Nenek.")};
	Shots.Add(MoveTemp(Prints));
	Game.PlayScene(TEXT("menyeberang"), MoveTemp(Shots), [this, Damar]
	{
		Damar->Watch.Reset();
		Game.MoveToAttic(false);
		if (ARdtConfluence* Place = ARdtConfluence::Find(Game.GetWorld()))
		{
			Place->Leave();
		}
		PrepareBak(0);
		Enter(EStoryBeat::Bak);
	});
}

FString FRdtStory::GetConfluenceObjective(bool bDamar) const
{
	const FConfluenceSim& Sim = House.Confluence;
	switch (Sim.Stage)
	{
	case EConfluence::Roots:
		return bDamar ? (Sim.bBusy ? TEXT("Turun lewat akar yang kering") : TEXT("Gantung rumah di katrol beringin")) : TEXT("Terangi akar buat Damar");
	case EConfluence::Lighthouse:
		if (House.bCarried)
		{
			return bDamar ? TEXT("Taruh rumah di dudukan batu") : TEXT("Tunggu Damar naruh rumah");
		}
		if (bDamar)
		{
			return Sim.bHook ? TEXT("Bantu Kirana nyari bilah kincir") : TEXT("Cari galah di tepi kolam");
		}
		return Sim.Found == 7 ? FString(TEXT("Terangi jalan Damar")) : FString::Printf(TEXT("Cari bilah kincir pakai lampu (%d/3)"), FMath::CountBits(uint64(Sim.Found)));
	case EConfluence::Log:
		return bDamar ? (Sim.Blade & 1 ? TEXT("Balik ke tepi") : TEXT("Ambil bilah di tengah sungai")) : Sim.Blade & 1 ? TEXT("Tutup keran, biar Damar balik") : TEXT("Dorong batangnya pakai air, lalu terangi");
	case EConfluence::Crow:
		return bDamar ? TEXT("Ambil bilah di sarang gagak") : TEXT("Terangi tebing dan usir gagaknya");
	case EConfluence::Lily:
		return bDamar ? (Sim.Blade & 4 ? TEXT("Balik lewat bunga teratai") : TEXT("Ambil bilah di bawah gerobak")) : TEXT("Bikin teratainya mekar buat Damar");
	case EConfluence::Wheel:
		if (!Sim.bParked)
		{
			return bDamar ? (House.bCarried ? TEXT("Taruh rumah di dekat kincir") : TEXT("Ambil rumahnya, bawa ke kincir")) : TEXT("Ikut Damar ke kincir");
		}
		return bDamar ? FString::Printf(TEXT("Pasang bilah dari atas roda (%d/3)"), Sim.GetNailed()) : FString(TEXT("Putar rodanya pelan, lalu terangi"));
	case EConfluence::Scale:
		return bDamar ? TEXT("Nyeberang lewat jembatan timbang") : TEXT("Isi embernya, jaga jembatannya rata");
	default:
		return FString();
	}
}

TOptional<FVector> FRdtStory::GetConfluenceGoal(bool bDamar) const
{
	const FConfluenceSim& Sim = House.Confluence;
	const auto Out = [](const FVector& Spot) { return TOptional<FVector>(ARdtConfluence::At(Spot) + FVector(0.0, 0.0, 60.0)); };
	const TOptional<FVector> None;
	if (!bDamar)
	{
		if (Sim.bLens || Sim.bValve || House.bCarried)
		{
			return None;
		}
		// Kerannya dulu kalau yang dibutuhkan air, kacanya untuk yang lain.
		const bool bWater = (Sim.Stage == EConfluence::Log && Sim.bBusy && Sim.Drift < 0.7 && !(Sim.Blade & 1)) || (Sim.Stage == EConfluence::Scale && Sim.bBusy);
		return bWater ? TOptional<FVector>(UHouseStateSubsystem::AtticOrigin + ARdtConfluence::ValveStand + FVector(0.0, 0.0, 90.0)) : TOptional<FVector>(Loft(930.0, 0.0, 90.0));
	}
	if (Sim.bBusy)
	{
		return None;
	}
	switch (Sim.Stage)
	{
	case EConfluence::Roots: return Out(FVector(0.0, -90.0, RootTop));
	case EConfluence::Lighthouse: return House.bCarried ? Out(FVector(Cradle.X, Cradle.Y, 40.0)) : None;
	case EConfluence::Log: return Sim.Blade & 1 ? None : Out(LogStand);
	case EConfluence::Crow: return Out(CrowFoot);
	case EConfluence::Lily: return Sim.Blade & 4 ? Out(PondStand) : House.Damar->GetActorLocation().X > ARdtConfluence::At(PondStand).X + 200.0 ? Out(PondStand) : None;
	case EConfluence::Wheel: return Sim.bParked ? Out(WheelFoot) : House.bCarried ? Out(FVector(WheelCradle.X, WheelCradle.Y, 40.0)) : Out(FVector(Cradle.X, Cradle.Y, 40.0));
	case EConfluence::Scale: return Out(ScaleNear);
	default: return None;
	}
}

TPair<FString, FString> FRdtStory::GetConfluenceHow(bool bDamar) const
{
	using FHow = TPair<FString, FString>;
	const FConfluenceSim& Sim = House.Confluence;
	const FHow Follow(FString(), TEXT("Ikuti panah kuning"));
	if (!bDamar)
	{
		if (House.bCarried && Sim.Stage != EConfluence::Roots)
		{
			return FHow(FString(), TEXT("Sambil nunggu, lihat-lihat dulu"));
		}
		return Sim.bLens ? FHow(TEXT("{WASD}"), Sim.Stage == EConfluence::Lighthouse ? TEXT("sorot yang mengkilap, tahan sebentar") : TEXT("arahkan lampu, minta Damar kasih tahu"))
			: Sim.bValve ? FHow(TEXT("{WASD}"), TEXT("maju buka keran, mundur nutup")) : FHow(TEXT("{E}"), TEXT("jendela bulat: lampu. Pipa di pojok: air"));
	}
	if (!Sim.bBusy)
	{
		if (Sim.Stage == EConfluence::Lighthouse && !House.bCarried)
		{
			return Sim.bHook ? FHow(FString(), TEXT("Bantu tunjukin yang mengkilap")) : FHow(TEXT("{P}"), TEXT("dekati barangnya, lalu cabut"));
		}
		if (Sim.Stage == EConfluence::Lily)
		{
			return FHow(TEXT("{Enter}"), TEXT("lompat dari bunga ke bunga"));
		}
		return Follow;
	}
	switch (Sim.Stage)
	{
	case EConfluence::Roots: return FHow(TEXT("{Jalan}"), TEXT("turun atau geser ke pegangan yang terang"));
	case EConfluence::Log: return FHow(TEXT("{Jalan}"), TEXT("condong ke sisi yang naik, jaga imbang"));
	case EConfluence::Crow: return FHow(TEXT("{Jalan}"), TEXT("naik atau geser, hindari batu yang basah"));
	case EConfluence::Wheel: return FHow(TEXT("{Jalan}"), TEXT("jalan melawan putaran, cari celahnya"));
	case EConfluence::Scale: return FHow(TEXT("{Jalan}"), TEXT("maju pelan, tunggu jembatannya rata"));
	default: return Follow;
	}
}

TPair<const TCHAR*, const TCHAR*> FRdtStory::GetConfluenceHint() const
{
	const FConfluenceSim& Sim = House.Confluence;
	switch (Sim.Stage)
	{
	case EConfluence::Roots:
		return {TEXT("J Akar yang mengkilap itu basah. Kalian tahu sendiri lanjutannya."), TEXT("J Kalau bawahnya basah semua, geser dulu ke samping.")};
	case EConfluence::Lighthouse:
		return Sim.bHook ? TPair<const TCHAR*, const TCHAR*>{TEXT("J Logam basah suka pamer kalau disorot. Pelan saja geserinnya."), TEXT("J Ada yang di air, ada yang tinggi, ada yang ketindihan.")}
			: TPair<const TCHAR*, const TCHAR*>{TEXT("J Yang jauh di air perlu alat, Dam. Orang mancing suka ninggal barang."), TEXT("J Coba sisi kolam, dekat tebing.")};
	case EConfluence::Log:
		return {TEXT("J Kerannya bukan cuma buat mandi. Airnya jatuh di belakang batang."), TEXT("J Airnya ditutup, batangnya pulang sendiri.")};
	case EConfluence::Crow:
		return {TEXT("J Gagak itu teriak dulu, baru nyerang. Aku hafal."), TEXT("J Silaukan dia pas teriak. Kecepetan, dia cuma ngedip.")};
	case EConfluence::Lily:
		return {TEXT("J Teratai itu gampang dibohongi. Terang sedikit, dikira pagi."), TEXT("J Mekarnya sebentar. Yang mau diinjak berikutnya yang disorot.")};
	case EConfluence::Wheel:
		return {TEXT("J Rodanya berat. Sekali kencang, berhentinya lama."), TEXT("J Celahnya dibawa ke atas dulu, baru airnya ditutup.")};
	default:
		return {TEXT("J Makin ke ujung Damar jalan, makin berat dia ditimbang."), TEXT("J Embernya bocor. Kerannya jangan ditinggal.")};
	}
}
