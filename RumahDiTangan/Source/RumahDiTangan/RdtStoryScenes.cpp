// Adegan-adegan Bab 1. Letaknya dalam cm dunia Luar, sama dengan yard() dan garden() di Tools/unreal/level.py.
#include "RdtBody.h"
#include "RdtStory.h"
#include "Engine/StaticMeshActor.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HouseCarried.h"
#include "RdtChapters.h"
#include "RdtCharacters.h"
#include "RdtGameMode.h"
#include "RdtHill.h"
#include "RdtPhoto.h"
#include "RdtPad.h"
#include "RdtPuffs.h"
#include "RdtSoup.h"
#include "RdtScene.h"
#include "RdtSound.h"
#include "RdtValley.h"

namespace
{
	/** Pucuk pohon jingga di puncak bukit. */
	const FVector HillTree(8400.0, 0.0, 1480.0);
	const FVector FrontDoor(560.0, -290.0, 0.0);
	/** Setinggi mata, dari tanah. */
	// Tinggi mata di atas tanah, diukur dari gambar.
	constexpr double HerEye = 113.0, HisEye = 134.0;

	FRdtShot Film(double Length, const FRdtMove& Camera, std::initializer_list<const TCHAR*> Lines = {})
	{
		FRdtShot Shot;
		Shot.Length = Length;
		Shot.Camera = Camera;
		Shot.Lines = Lines;
		return Shot;
	}
}

void FRdtStory::PlayOpening()
{
	ADamarCharacter* Damar = House.Damar.Get();
	AKiranaCharacter* Kirana = House.Kirana.Get();
	const FTransform Room = Kirana->GetActorTransform();
	// Papan DIJUAL menghadap ke arah datangnya Kirana. Damar berdiri di antara keduanya.
	const FVector Board(120.0, -255.0, 0.0), Facing(-0.87, -0.49, 0.0), Across(0.49, -0.87, 0.0);
	const FVector His = Board + Facing * 74.0, Hers = Board + Facing * 262.0;
	const FVector HerEyes = Hers + FVector(0.0, 0.0, HerEye), HisEyes = His + FVector(0.0, 0.0, HisEye);
	// Bidikan sedikit di bawah mata: sisi bawah layar dipakai kotak dialog.
	const FVector Lower(0.0, 0.0, -13.0);
	const double HisYaw = Facing.Rotation().Yaw;
	auto Quarrel = [Damar, Kirana, HerEyes, HisEyes](double)
	{
		Damar->Watch = HerEyes;
		Kirana->Watch = HisEyes;
	};
	auto OnHim = [HisEyes, Facing, Across, Lower](double Far, double Near, float Wide, float Tight)
	{
		return FRdtMove{HisEyes + Facing * Far + Across * 62.0 + FVector(0.0, 0.0, -4.0), HisEyes + Facing * Near + Across * 50.0 + FVector(0.0, 0.0, -4.0), HisEyes + Lower, HisEyes + Lower, Wide, Tight};
	};
	auto OnHer = [HerEyes, Facing, Across, Lower](double Far, double Near, float Wide, float Tight)
	{
		return FRdtMove{HerEyes - Facing * Far + Across * 96.0 + FVector(0.0, 0.0, 12.0), HerEyes - Facing * Near + Across * 86.0 + FVector(0.0, 0.0, 10.0), HerEyes + Lower, HerEyes + Lower, Wide, Tight};
	};
	TArray<FRdtShot> Shots;

	// Kirana pulang membawa kejutan, dan Damar yang paling terkejut. Tidak ada yang menerangkan masalahnya: pemain melihat papannya lebih dulu daripada Kirana.
	FRdtShot Village = Film(7.0, {FVector(-4650.0, -330.0, 1640.0), FVector(-1500.0, -140.0, 430.0), FVector(-2300.0, 120.0, 420.0), FVector(700.0, -60.0, 170.0), 58.0f, 48.0f},
		{TEXT("N Yang paling ujung itu rumah Nenek. Gentengnya bocor dua, jangan bilang siapa-siapa."), TEXT("N Kirana tiga tahun nggak ke sini. Nah, itu dia. Bawaannya kayak mau pindahan.")});
	Village.FadeIn = 1.8f;
	Village.Begin = [this, Damar, Kirana, Board, Across]
	{
		SceneSong = 0.55f;
		FRdtScene::Place(Damar, Board + FVector(-72.0, 95.0, 0.0), -60.0);
		FRdtScene::Place(Kirana, FVector(-560.0, -330.0, 0.0), 0.0);
	};
	Shots.Add(MoveTemp(Village));

	FRdtShot Sign = Film(3.6, {Board + Facing * 330.0 + Across * 40.0 + FVector(0.0, 0.0, 122.0), Board + Facing * 285.0 + Across * 20.0 + FVector(0.0, 0.0, 124.0), Board + FVector(-20.0, 20.0, 122.0), Board + FVector(-20.0, 20.0, 120.0), 48.0f, 44.0f},
		{TEXT("K+Daaam! Aku pulaaang!"), TEXT("D?Kir?! Lho, kok nggak ngabarin?")});
	Sign.Act = [this, Damar, Board, His, Kirana](double Time)
	{
		// Papannya baru dipandanginya, lalu suara itu datang, dan ia buru-buru menutupinya dengan badan.
		const FRdtLine* Line = GetLine();
		if (Line && Line->bDamar)
		{
			Damar->Watch = Kirana->GetActorLocation() + FVector(0.0, 0.0, 40.0);
			FRdtScene::Walk(Damar, His, 0.9);
		}
		else
		{
			Damar->Watch = Board + FVector(0.0, 0.0, 110.0);
		}
	};
	Shots.Add(MoveTemp(Sign));

	FRdtShot Comes = Film(3.0, {FVector(-20.0, -520.0, 128.0), FVector(-10.0, -500.0, 128.0), FVector(-330.0, -350.0, 100.0), Hers + FVector(0.0, 0.0, 100.0), 52.0f, 44.0f},
		{TEXT("K+Ya kejutan! Eh, kamu beres-beres buat aku?")});
	Comes.Begin = [Damar, Kirana, His, HisYaw]
	{
		FRdtScene::Place(Damar, His, HisYaw);
		FRdtScene::Place(Kirana, FVector(-420.0, -360.0, 0.0), 0.0);
	};
	Comes.Act = [Damar, Kirana, Hers, HisEyes](double)
	{
		Damar->Watch = Kirana->GetActorLocation() + FVector(0.0, 0.0, 30.0);
		Kirana->Watch = HisEyes;
		FRdtScene::Walk(Kirana, Hers, 0.8);
	};
	Shots.Add(MoveTemp(Comes));

	FRdtShot Hides = Film(3.0, OnHim(235.0, 215.0, 44.0f, 41.0f),
		{TEXT("D ...Iya. Gitu, deh."), TEXT("K?Itu apaan di belakangmu?"), TEXT("D?Nggak. Bukan apa-apa.")});
	Hides.Begin = [this, Damar, Kirana, His, Hers, HisYaw]
	{
		SceneSong = 0.12f;
		FRdtScene::Place(Damar, His, HisYaw);
		FRdtScene::Place(Kirana, Hers, HisYaw + 180.0);
	};
	Hides.Act = Quarrel;
	Shots.Add(MoveTemp(Hides));

	FRdtShot Reads = Film(2.4, OnHer(190.0, 165.0, 42.0f, 36.0f), {TEXT("K?Di... ju... al."), TEXT("K~Rumah Nenek mau kamu jual?")});
	Reads.Begin = [this] { SceneSong = 0.0f; };
	Reads.Act = [Damar, Kirana, HerEyes, Board](double)
	{
		Damar->Watch = HerEyes;
		Kirana->Watch = Board + FVector(0.0, 0.0, 120.0);
	};
	Shots.Add(MoveTemp(Reads));

	FRdtShot Told = Film(1.8, OnHim(200.0, 185.0, 40.0f, 37.0f), {TEXT("D~Besok pagi orangnya datang. Aku mau ngomong kok, Kir, cuma...")});
	Told.Act = Quarrel;
	Shots.Add(MoveTemp(Told));

	FRdtShot Angry = Film(1.5, OnHer(170.0, 150.0, 38.0f, 34.0f), {TEXT("K!Cuma apa? Nunggu laku dulu?")});
	Angry.Act = Quarrel;
	Shots.Add(MoveTemp(Angry));

	// Tiap teriakan membuat rumahnya ciut sedikit. Pemain melihat aturannya sebelum ada yang menjelaskan.
	auto Flinch = [this](double Time, double From, double By, const TCHAR* Name)
	{
		if (Time > From && Time < 100.0 && Once(Name))
		{
			RdtAsset::Play(Game.GetWorld(), TEXT("derit"), 0.9f);
			ARdtPuffs::Dust(Game.GetWorld(), House.House->GetActorLocation() + FVector(0.0, 0.0, 330.0), FVector(260.0, 600.0, 40.0), 20, 60.0f, 60.0f);
		}
		return By * FMath::SmoothStep(From, From + 0.15, Time);
	};
	FRdtShot Tired = Film(1.8, OnHim(180.0, 165.0, 40.0f, 36.0f), {TEXT("D!Tiga tahun kamu nggak pulang! Datang-datang marah!")});
	Tired.Act = Quarrel;
	Shots.Add(MoveTemp(Tired));

	const FVector BackLow(-430.0, -560.0, 92.0);
	// Dari samping, supaya keduanya dan rumahnya terlihat bersamaan.
	FRdtShot Creak = Film(4.0, {FVector(-300.0, -690.0, 100.0), FVector(-270.0, -672.0, 104.0), FVector(700.0, -130.0, 225.0), FVector(700.0, -130.0, 225.0), 62.0f, 59.0f},
		{TEXT("D?Kir... rumahnya barusan ngecil, nggak, sih?"), TEXT("K!Jangan ngalihin!")});
	Creak.Shake = 0.2f;
	Creak.Act = [this, Damar, Kirana, HisEyes, Flinch](double Time)
	{
		Damar->Watch = House.House->GetActorLocation() + FVector(0.0, 0.0, 260.0);
		FRdtScene::Face(Damar, House.House->GetActorLocation(), 5.0);
		Kirana->Watch = HisEyes;
		House.HouseSize = 1.0 - Flinch(Time, 0.15, 0.06, TEXT("derit pertama"));
	};
	Shots.Add(MoveTemp(Creak));

	FRdtShot Leave = Film(2.6, {FVector(230.0, -590.0, 172.0), FVector(250.0, -575.0, 170.0), FVector(560.0, -330.0, 118.0), FVector(590.0, -290.0, 118.0), 50.0f, 46.0f},
		{TEXT("K!Aku nggak mau keluar sebelum papan itu dicabut!")});
	Leave.Begin = [Kirana]
	{
		Kirana->Watch.Reset();
		FRdtScene::Place(Kirana, FVector(330.0, -330.0, 0.0), 10.0);
	};
	Leave.Act = [Damar, Kirana](double)
	{
		Damar->Watch = Kirana->GetActorLocation() + FVector(0.0, 0.0, 50.0);
		Kirana->Watch.Reset();
		FRdtScene::Walk(Kirana, FrontDoor, 0.9);
	};
	Shots.Add(MoveTemp(Leave));

	FRdtShot Slam = Film(3.6, {BackLow + FVector(50.0, 14.0, 4.0), BackLow + FVector(130.0, 40.0, 8.0), FVector(700.0, -130.0, 230.0), FVector(740.0, -100.0, 250.0), 51.0f, 47.0f},
		{TEXT("K?Dam. Kuncinya patah."), TEXT("D?Kir, ngecil lagi rumahnya!")});
	Slam.Shake = 0.35f;
	Slam.Begin = [this, Damar, Kirana, Room]
	{
		RdtAsset::Play(Game.GetWorld(), TEXT("bentur_kayu0"), 1.0f, 0.7f);
		RdtAsset::Play(Game.GetWorld(), TEXT("bentur_logam0"), 0.6f, 1.6f);
		Kirana->Watch.Reset();
		Kirana->GetCharacterMovement()->StopMovementImmediately();
		Kirana->SetActorTransform(Room, false, nullptr, ETeleportType::TeleportPhysics);
		House.bAngry = true;
	};
	Slam.Act = [this, Damar, Flinch](double Time)
	{
		Damar->Watch = House.House->GetActorLocation() + FVector(0.0, 0.0, 260.0);
		FRdtScene::Face(Damar, House.House->GetActorLocation(), 5.0);
		House.HouseSize = 0.94 - Flinch(Time, 0.7, 0.07, TEXT("derit kedua"));
	};
	Shots.Add(MoveTemp(Slam));

	// Hentakan rumahnya merontokkan kincir di ujung halaman. Inilah sebabnya gerbang tidak bisa dibuka nanti.
	FRdtShot Blown = Film(4.2, {FVector(1890.0, -60.0, 120.0), FVector(1850.0, -40.0, 135.0), FVector(2200.0, 215.0, 70.0), FVector(2050.0, -560.0, 330.0), 56.0f, 62.0f},
		{TEXT("D?Kincirnya! Baling-balingnya copot!"), TEXT("K?Apaan? Apaan lagi?!")});
	Blown.Shake = 0.25f;
	Blown.Begin = [this]
	{
		House.BlowAge = 0.0;
		RdtAsset::Play(Game.GetWorld(), TEXT("derit_marah"), 0.8f, 1.15f);
		RdtAsset::Play(Game.GetWorld(), TEXT("brak"), 0.7f, 1.2f);
		ARdtPuffs::Dust(Game.GetWorld(), FVector(2200.0, 215.0, 30.0), FVector(60.0, 60.0, 20.0), 14, 22.0f, 160.0f);
	};
	Blown.Act = [this](double Time) { House.BlowAge = Time; };
	Shots.Add(MoveTemp(Blown));

	Game.PlayScene(TEXT("pembuka"), MoveTemp(Shots), [this, Damar]
	{
		SceneSong = 0.0f;
		LightHill();
		House.HouseSize = 1.0;
		House.BlowAge = 100.0;
		// Cukup jauh untuk melihat seluruh rumahnya menyusut.
		FRdtScene::Place(Damar, FVector(-330.0, -30.0, 0.0), 0.0);
		Enter(EStoryBeat::Menyusut);
	});
}

void FRdtStory::PlayJago()
{
	ADamarCharacter* Damar = House.Damar.Get();
	AKiranaCharacter* Kirana = House.Kirana.Get();
	const FVector Home = House.House->GetActorLocation(), Her = Kirana->GetActorLocation();
	const FVector His = Home + FVector(-215.0, -10.0, 0.0);
	TArray<FRdtShot> Shots;
	FRdtShot Small = Film(3.4, {Home + FVector(118.0, -92.0, 62.0), Home + FVector(104.0, -84.0, 66.0), Home + FVector(-150.0, 0.0, 78.0), Home + FVector(-150.0, 0.0, 92.0), 58.0f, 54.0f},
		{TEXT("D?Kir? Kirana?! Rumahnya tinggal segede koper!"), TEXT("K!Koper apanya! Kamu tuh yang jadi raksasa!")});
	Small.Share = 0.5;
	Small.Other = {Her + FVector(190.0, -96.0, 40.0), Her + FVector(172.0, -90.0, 40.0), Her + FVector(0.0, 0.0, 14.0), Her + FVector(0.0, 0.0, 16.0), 56.0f, 52.0f};
	Small.Begin = [Damar, His] { FRdtScene::Place(Damar, His, 0.0); };
	Small.Act = [Damar, Kirana, Home, Her](double)
	{
		Damar->Watch = Home + FVector(0.0, 0.0, 20.0);
		Kirana->Watch = Her + FVector(300.0, -160.0, 60.0);
	};
	Shots.Add(MoveTemp(Small));

	// Penunjuk anginnya berderit, melawan angin, lalu menoleh. Namanya muncul sebelum ia sempat menerangkan apa pun.
	const FVector Comb = ARdtValley::GetVane(House);
	FRdtShot Wakes = Film(4.2, {Comb + FVector(84.0, 58.0, 4.0), Comb + FVector(70.0, 48.0, 4.0), Comb + FVector(0.0, 0.0, -9.0), Comb + FVector(0.0, 0.0, -7.0), 48.0f, 44.0f}, {TEXT("J+KUKURUYUUUK! Rumahnya yang ciut! Damar dari dulu ya segitu!")});
	Wakes.Card = TEXT("PAK JAGO");
	Wakes.CardNote = TEXT("Ayam penunjuk angin, 40 tahun di atap");
	Wakes.Begin = [this] { RdtAsset::Play(Game.GetWorld(), TEXT("derit_halus1"), 0.9f, 1.4f); };
	Shots.Add(MoveTemp(Wakes));

	const FVector Face = His + FVector(10.0, 0.0, HisEye - 10.0);
	FRdtShot Shock = Film(2.6, {Face + FVector(225.0, 82.0, -52.0), Face + FVector(190.0, 70.0, -46.0), Face + FVector(0.0, 0.0, -20.0), Face + FVector(0.0, 0.0, -14.0), 46.0f, 42.0f}, {TEXT("D?Ayam atapnya ngomong?!"), TEXT("K?Ayam mana?!")});
	Shock.Act = [Damar, Comb](double) { Damar->Watch = Comb; };
	Shots.Add(MoveTemp(Shock));

	FRdtShot Who = Film(5.0, {Comb + FVector(106.0, -34.0, 10.0), Comb + FVector(88.0, -24.0, 6.0), Comb + FVector(0.0, 0.0, -14.0), Comb + FVector(0.0, 0.0, -10.0), 46.0f, 42.0f},
		{TEXT("J Yang bikin aku Kakek kalian, dari kaleng kerupuk. Tiap pagi aku ngobrol sama Nenek."), TEXT("J Kalian tiap hari lewat di bawahku, dari kecil. Permisi saja nggak pernah.")});
	Shots.Add(MoveTemp(Who));

	// Aturannya disebut sekali, dengan jelas, sambil melihat akibatnya.
	FRdtShot Rule = Film(7.0, {Home + FVector(70.0, 330.0, 130.0), Home + FVector(50.0, 285.0, 122.0), Home + FVector(-88.0, 0.0, 44.0), Home + FVector(-82.0, 0.0, 42.0), 60.0f, 56.0f},
		{TEXT("J Dulu Kakek janji ke Nenek, rumah ini selalu segede hati orang yang tinggal di dalamnya."), TEXT("J Lha barusan kalian teriak-teriakan. Ya segini jadinya."), TEXT("K~Segini doang."), TEXT("J Angkat, Dam. Pelan-pelan, isinya adikmu.")});
	Rule.Act = [Damar, Home](double) { Damar->Watch = Home + FVector(0.0, 0.0, 24.0); };
	Shots.Add(MoveTemp(Rule));
	Game.PlayScene(TEXT("jago"), MoveTemp(Shots), [this, Damar, Kirana, His]
	{
		Once(TEXT("kokok"));
		FRdtScene::Place(Damar, His, 0.0);
		Damar->Watch.Reset();
		Kirana->Watch.Reset();
	});
}

void FRdtStory::PlayTree()
{
	ADamarCharacter* Damar = House.Damar.Get();
	SceneSong = 0.5f;
	const FTransform Stood = Damar->GetActorTransform();
	const FVector Spot = Stood.GetLocation(), Front = Damar->GetActorForwardVector(), Side = Damar->GetActorRightVector();
	TArray<FRdtShot> Shots;
	// Pot yang benar, sesudah dicari. Tangannya penuh, jadi yang membaca Kirana, dari jendela. Daftarnya menjelaskan semua yang akan mereka kerjakan sampai akhir bab.
	FRdtShot Pot = Film(4.0, {FVector(1750.0, 145.0, 62.0), FVector(1768.0, 161.0, 54.0), FVector(1868.0, 259.0, 18.0), FVector(1852.0, 247.0, 0.0), 50.0f, 40.0f},
		{TEXT("D?Nah, ini! ...Kok cuma kertas. Kir, bacain, tanganku penuh."),
			TEXT("C Kuncinya nggak di sini. Kugantung di pohon baikan. Sebelum naik, urus dulu ini."),
			TEXT("C Satu, betulkan yang rusak. Dua, balikin yang dipinjam. Kakekmu itu kebiasaan."),
			TEXT("C Tiga, makan dulu. Empat, lihat kanan-kiri, jangan ada yang ditinggal."),
			TEXT("C Naiknya berdua, ya. Awas kalau sendiri."), TEXT("K+Neneeek...")});
	Pot.Begin = [this, Damar]
	{
		FRdtScene::Place(Damar, FVector(1792.0, 309.0, 0.0), -24.0);
		LeanPot(24.0);
		if (AStaticMeshActor* Note = Game.GetWorld()->SpawnActor<AStaticMeshActor>(FVector(1846.0, 245.0, 2.0), FRotator(16.0, 216.0, 0.0)))
		{
			Note->SetMobility(EComponentMobility::Movable);
			Note->GetStaticMeshComponent()->SetStaticMesh(RdtAsset::Mesh(TEXT("SM_CatatanKunci")));
			Note->GetStaticMeshComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		}
	};
	Pot.Act = [Damar](double) { Damar->Watch = FVector(1855.0, 250.0, 10.0); };
	Shots.Add(MoveTemp(Pot));
	// Pohonnya baru ditunjukkan sekarang, saat pemain sudah punya alasan untuk peduli.
	Shots.Add(Film(6.5, {FVector(3700.0, -900.0, 720.0), FVector(4700.0, -620.0, 900.0), HillTree - FVector(500.0, 60.0, 330.0), HillTree - FVector(300.0, 60.0, 190.0), 52.0f, 45.0f},
		{TEXT("K Kalau habis ribut sama Kakek, kuncinya pasti digantung di sana."), TEXT("D Biar yang mau masuk rumah naik bukit dulu.")}));
	Shots.Add(Film(6.0, {FVector(7560.0, 640.0, 850.0), FVector(7480.0, 520.0, 870.0), FVector(8290.0, 40.0, 1130.0), FVector(8290.0, 0.0, 1090.0), 58.0f, 54.0f},
		{TEXT("K+Berdua. Sampai atas udah ngos-ngosan, lupa tadi ribut apa. Terus nyalain lampion."), TEXT("D~Udah lama nggak ada yang nyalain.")}));
	FRdtShot Alone = Film(4.6, {Spot + Front * 330.0 + Side * 170.0 + FVector(0.0, 0.0, 40.0), Spot + Front * 295.0 + Side * 150.0 + FVector(0.0, 0.0, 44.0), Spot + Front * 20.0 + FVector(0.0, 0.0, 62.0), Spot + Front * 20.0 + FVector(0.0, 0.0, 66.0), 58.0f, 53.0f},
		{TEXT("D Ya udah, aku aja yang naik. Kamu tunggu sini."), TEXT("K?Dam! Dam, plafonnya turun!"), TEXT("D?Oke! Oke! Kubawa! Berdua, berdua!")});
	Alone.Begin = [this, Damar, Stood]
	{
		SceneSong = 0.0f;
		Damar->Watch.Reset();
		Damar->SetActorTransform(Stood, false, nullptr, ETeleportType::TeleportPhysics);
	};
	Alone.Act = [this](double Time)
	{
		// Rumahnya menjawab sendiri: ditinggal berarti ciut lagi, dibawa berarti lega.
		const FRdtLine* Line = GetLine();
		if (Line && Line->IsKirana() && Once(TEXT("takut ditinggal")))
		{
			ShiverFrom = Time;
			RdtAsset::Play(Game.GetWorld(), TEXT("derit_marah"), 0.8f, 1.2f);
			RdtAsset::Play(Game.GetWorld(), TEXT("menyusut"), 0.5f, 1.4f);
			ARdtPuffs::Dust(Game.GetWorld(), House.House->GetActorLocation(), FVector(26.0, 26.0, 10.0), 10, 12.0f, 70.0f);
			House.Jolt += FVector(0.0, 0.0, 6.0);
		}
		const double Since = ShiverFrom < 0.0 ? 0.0 : Time - ShiverFrom;
		House.HouseSize = UHouseStateSubsystem::HouseScale * (1.0 - 0.22 * FMath::SmoothStep(0.0, 0.2, Since) + 0.22 * FMath::SmoothStep(2.6, 3.4, Since));
	};
	Shots.Add(MoveTemp(Alone));
	Game.PlayScene(TEXT("pohon"), MoveTemp(Shots), [this, Damar, Stood]
	{
		LeanPot(0.0);
		Tipped.Reset();
		Damar->Watch.Reset();
		Damar->SetActorTransform(Stood, false, nullptr, ETeleportType::TeleportPhysics);
		SceneSong = 0.0f;
		House.HouseSize = UHouseStateSubsystem::HouseScale;
		Enter(EStoryBeat::Jembatan);
	});
}

void FRdtStory::PlayGate()
{
	SceneSong = 0.5f;
	TArray<FRdtShot> Shots;
	Shots.Add(Film(2.8, {FVector(1930.0, -250.0, 175.0), FVector(2040.0, -200.0, 165.0), FVector(2400.0, 0.0, 160.0), FVector(2420.0, 0.0, 170.0), 50.0f, 46.0f}));
	if (!House.IsWashedOut())
	{
		// Kincirnya sudah tidak butuh air lagi, jadi Kirana menutup kerannya dan dapurnya surut.
		AKiranaCharacter* Kirana = House.Kirana.Get();
		const FVector Room = UHouseStateSubsystem::InteriorOrigin, Tap = Room + FVector(585.0, 0.0, 112.0);
		FRdtShot Shut = Film(3.2, {Tap + FVector(-235.0, 175.0, 95.0), Tap + FVector(-260.0, 160.0, 80.0), Tap + FVector(-60.0, 10.0, -10.0), Tap + FVector(-80.0, 10.0, -35.0), 54.0f, 58.0f});
		Shut.Share = 0.0;
		Shut.Begin = [Kirana, Room, Tap]
		{
			FRdtScene::Place(Kirana, Room + FVector(505.0, 0.0, 0.0), 0.0);
			Kirana->Watch = Tap;
			Kirana->Fiddle(Tap);
		};
		Shut.Act = [this](double Time)
		{
			if (Time > 0.45 && House.Water.bTapOpen)
			{
				House.Water.bTapOpen = false;
				RdtAsset::Play(Game.GetWorld(), TEXT("derit"), 0.6f, 1.5f);
			}
		};
		Shots.Add(MoveTemp(Shut));
	}
	FRdtShot Road = Film(8.0, {FVector(2300.0, -40.0, 230.0), FVector(2480.0, -30.0, 300.0), FVector(3300.0, 60.0, 260.0), FVector(8400.0, 0.0, 1000.0), 54.0f, 30.0f},
		{TEXT("K?Eh, lampion di bukit nyala sendiri!"),
			TEXT("J Satu lampion, satu kali akur. Kuhitung dari atap, lho."),
			TEXT("K+Berarti tinggal nggak berantem sampai atas."),
			TEXT("D Berat, itu.")});
	Road.Begin = [this]
	{
		if (ARdtHill* Hill = ARdtHill::Find(Game.GetWorld()))
		{
			Hill->SetLit(0);
		}
	};
	Road.Act = [this](double Time) { LightLanterns(Time, 0, 0.5, 0.9); };
	Shots.Add(MoveTemp(Road));
	Game.PlayScene(TEXT("gerbang"), MoveTemp(Shots), [this]
	{
		House.Water.bTapOpen = false;
		House.Kirana->Watch.Reset();
		ListAge = 0.0;
		Say({TEXT("D+Gerbangnya kebuka! Nomor satu beres. Tuh, bisa kan kita."),
			TEXT("K+Aku yang mikir, kamu yang basah. Adil.")});
	});
}

void FRdtStory::LightLanterns(double Time, int32 From, double Delay, double Gap)
{
	ARdtHill* Hill = ARdtHill::Find(Game.GetWorld());
	const int32 Want = From + FMath::Clamp(FMath::FloorToInt32((Time - Delay) / Gap) + 1, 0, ARdtHill::PerChapter);
	if (Hill && Want > Hill->GetLit())
	{
		Hill->SetLit(Want);
		RdtAsset::Play(Game.GetWorld(), TEXT("dapat"), 0.6f, 0.9f + 0.12f * Want);
	}
}

void FRdtStory::PlayAroma()
{
	ADamarCharacter* Damar = House.Damar.Get();
	AKiranaCharacter* Kirana = House.Kirana.Get();
	const FVector Room = UHouseStateSubsystem::InteriorOrigin, Pot = Room + RdtCellar::Stove + FVector(0.0, 0.0, RdtCellar::PotTop);
	SceneSong = 0.55f;
	RdtAsset::Play(Game.GetWorld(), TEXT("dapat"), 0.9f, 0.75f);
	TArray<FRdtShot> Shots;
	FRdtShot Ready = Film(3.6, {Pot + FVector(-150.0, 205.0, 60.0), Pot + FVector(-105.0, 165.0, 50.0), Pot + FVector(20.0, 10.0, 22.0), Pot + FVector(16.0, 6.0, 26.0), 48.0f, 42.0f},
		{TEXT("K+Matang! Ih, wanginya persis!")});
	Ready.Share = 0.0;
	Ready.Begin = [Kirana, Room, Pot]
	{
		FRdtScene::Place(Kirana, Room + FVector(415.0, -115.0, 0.0), -128.0);
		Kirana->Watch = Pot;
	};
	Shots.Add(MoveTemp(Ready));
	if (House.bNight)
	{
		// Sarapan dulu. Uapnya sudah mulai mengangkat selimut di cerobong.
		const FVector Halt(1750.0, 0.0, 0.0);
		FRdtShot Eat = Film(6.0, {Halt + FVector(255.0, 90.0, 158.0), Halt + FVector(225.0, 74.0, 162.0), Halt + FVector(0.0, 0.0, 140.0), Halt + FVector(0.0, 0.0, 150.0), 48.0f, 44.0f},
			{TEXT("D+Semangkuk dulu. Laper dari jam tiga."), TEXT("K~Dulu kamu masak ini sendirian, ya, buat Nenek."), TEXT("D+Enam setengah, kata Nenek. Yang ini delapan, lah.")});
		Eat.Begin = [Damar, Kirana, Halt]
		{
			Kirana->Watch.Reset();
			FRdtScene::Place(Damar, Halt, 0.0);
			Damar->GetBody()->Mood = int32(ERdtMood::Happy);
		};
		Shots.Add(MoveTemp(Eat));
		Game.PlayScene(TEXT("sarapan"), MoveTemp(Shots), [this, Damar, Halt]
		{
			FRdtScene::Place(Damar, Halt, 0.0);
			PrepareLate(EStoryBeat::Balon);
			SkipCooking();
			Enter(EStoryBeat::Balon);
		});
		return;
	}
	FRdtShot Clears = Film(6.0, {FVector(1390.0, 60.0, 190.0), FVector(1330.0, 40.0, 235.0), FVector(2400.0, 0.0, 95.0), FVector(2700.0, 0.0, 170.0), 56.0f, 50.0f},
		{TEXT("D?Kir, kabutnya minggir! Beneran ngikut wanginya!"), TEXT("K~Dulu kamu masak ini sendirian, ya, buat Nenek."), TEXT("D+Enam setengah, kata Nenek. Yang ini delapan, lah.")});
	Clears.Begin = [Damar, Kirana]
	{
		Kirana->Watch.Reset();
		FRdtScene::Place(Damar, FVector(1750.0, 0.0, 0.0), 0.0);
	};
	Clears.Act = [this](double Time) { SetMist(1.0 - 0.78 * FMath::SmoothStep(0.2, 3.2, Time)); };
	Shots.Add(MoveTemp(Clears));
	Game.PlayScene(TEXT("wangi"), MoveTemp(Shots), [this, Damar, Kirana]
	{
		Kirana->Watch.Reset();
		FRdtScene::Place(Damar, FVector(1750.0, 0.0, 0.0), 0.0);
		SetMist(0.22);
		Enter(EStoryBeat::Balon);
	});
}

void FRdtStory::PlayCatName()
{
	ADamarCharacter* Damar = House.Damar.Get();
	const FVector Cat(House.Memories.Oyen.Pos, 0.0), Stand(1400.0, 1520.0, 0.0);
	const double Toward = (Cat - Stand).Rotation().Yaw;
	// Kameranya setinggi pucuk rumput dan hampir tidak naik: Oyen yang tumbuh sampai memenuhi layar.
	FRdtShot Name = Film(5.4, {Cat + FVector(-225.0, 330.0, 88.0), Cat + FVector(-300.0, 505.0, 98.0), Cat + FVector(0.0, 20.0, 78.0), Cat + FVector(0.0, 40.0, 172.0), 58.0f, 72.0f});
	Name.Card = TEXT("OYEN");
	Name.CardNote = TEXT("Raja Kotak Kardus");
	Name.Shake = 0.22f;
	Name.Begin = [this, Damar, Stand, Toward]
	{
		House.Memories.Oyen.Size = 1.65;
		FRdtScene::Place(Damar, Stand, Toward);
		RdtAsset::Play(Game.GetWorld(), TEXT("geram"), 1.0f, 0.9f);
	};
	Name.Act = [this, Cat, Before = 0.0](double Time) mutable
	{
		// Mendarat, lalu membesar dalam tiga sentakan seperti rumahnya dulu mengecil, dan meraung.
		constexpr double Beats[] = {1.3, 2.1, 2.9}, Gains[] = {0.32, 0.36, 0.42};
		FOyenSim& Oyen = House.Memories.Oyen;
		const UWorld* World = Game.GetWorld();
		Oyen.Size = 1.65;
		for (int32 Index = 0; Index < 3; ++Index)
		{
			const double Since = Time - Beats[Index];
			Oyen.Size += Since <= 0.0 ? 0.0 : Gains[Index] * (1.0 - FMath::Exp(-7.0 * Since) * FMath::Cos(15.0 * Since));
			if (Before < Beats[Index] && Since >= 0.0)
			{
				RdtAsset::Play(World, TEXT("langkah_raksasa"), 1.0f, 0.95f - 0.1f * Index);
				RdtAsset::Play(World, TEXT("menyusut"), 0.6f, 0.75f - 0.1f * Index);
				ARdtPuffs::Dust(World, Cat + FVector(0.0, 0.0, 8.0), FVector(80.0 + 30.0 * Index, 80.0 + 30.0 * Index, 8.0), 14, 24.0f, 200.0f);
			}
		}
		if (Before < 0.75 && Time >= 0.75)
		{
			RdtAsset::Play(World, TEXT("langkah_raksasa"), 0.9f, 1.1f);
			ARdtPuffs::Dust(World, Cat + FVector(0.0, 0.0, 6.0), FVector(50.0, 50.0, 6.0), 12, 20.0f, 170.0f);
		}
		if (Before < 3.4 && Time >= 3.4)
		{
			RdtAsset::Play(World, TEXT("raung"), 1.0f, 0.9f);
			for (APawn* Person : {static_cast<APawn*>(House.Damar.Get()), static_cast<APawn*>(House.Kirana.Get())})
			{
				RdtPad::Rumble(Person, 0.9f, 1.0f);
			}
		}
		Oyen.Roar = Time > 3.4 ? FMath::Max(0.0, 5.2 - Time) : 0.0;
		SetStorm(0.75 * FMath::SmoothStep(1.0, 3.6, Time));
		Before = Time;
	};
	// Damar dari depan, dari bawah: rumah di kepalanya gemetar, dan itu bukan ulah rumahnya.
	const FVector Ahead = (Cat - Stand).GetSafeNormal2D(), Beside = FVector::UpVector ^ Ahead;
	FRdtShot Scared = Film(5.0, {Stand + Ahead * 205.0 + Beside * 60.0 + FVector(0.0, 0.0, 96.0), Stand + Ahead * 175.0 + Beside * 48.0 + FVector(0.0, 0.0, 104.0), Stand + FVector(0.0, 0.0, 119.0), Stand + FVector(0.0, 0.0, 122.0), 58.0f, 52.0f},
		{TEXT("D!I-itu kucing apa macan?!"), TEXT("K?Dam, kok rumahnya getar?"), TEXT("D~Itu lututku.")});
	Scared.Begin = [this] { House.Memories.Oyen.Roar = 0.0; };
	TArray<FRdtShot> Shots;
	Shots.Add(MoveTemp(Name));
	Shots.Add(MoveTemp(Scared));
	SceneSong = 0.0f;
	Game.PlayScene(TEXT("oyen"), MoveTemp(Shots), [this]
	{
		House.Memories.Oyen.Begin();
		SayKeep({TEXT("K?Ada kaki kucing di jendela! Segede bus!"),
			TEXT("D!Dia minta kardusnya! Aku kabur ya, Kir, aku kabur!"),
			TEXT("K!Heh! Aku masih di dalam!")}, 2);
	});
}

void FRdtStory::SetStorm(double Amount)
{
	if (FMath::Abs(Amount - StormNow) < 0.002 && !(Amount == 0.0 && StormNow > 0.0))
	{
		return;
	}
	StormNow = Amount;
	static const FRdtAir Rage{17.0, 57.0, 5.4f, 3900.0f, 1.9f, 0.012f, FLinearColor(0.55f, 0.25f, 0.15f), FLinearColor(1.0f, 0.93f, 0.88f), 0.45f};
	FRdtAir::Mix(GetAir(), Rage, Amount).Apply(*Game.GetWorld());
}

void FRdtStory::PlayEnding()
{
	ADamarCharacter* Damar = House.Damar.Get();
	AKiranaCharacter* Kirana = House.Kirana.Get();
	const FVector Halt(2440.0, 0.0, 0.0), Room = UHouseStateSubsystem::InteriorOrigin;
	auto Darken = [this](double Time, double From)
	{
		// Matahari turun menjadi jingga tua, dan sebagian mendung Bab 2 sudah menunggu di belakangnya.
		static const FRdtAir Dusk{9.0, 48.0, 12.0f, 3500.0f, 2.6f, 0.012f, FLinearColor(1.25f, 0.56f, 0.20f), FLinearColor(1.06f, 1.00f, 0.92f), 0.30f};
		FRdtAir::Mix(FRdtChapter::All()[1].Air, Dusk, FMath::SmoothStep(0.0, 6.0, From + Time)).Apply(*Game.GetWorld());
	};
	TArray<FRdtShot> Shots;
	if (ARdtHill* Hill = ARdtHill::Find(Game.GetWorld()))
	{
		Hill->SetLit(ARdtHill::PerChapter);
	}
	// Kejutannya sudah dititipkan sejak pintu itu macet: kuncinya patah sebelum sempat diputar, dan gembok di rumah ini selalu lepas sendiri.
	const FVector Comb = Halt + FVector(0.0, 0.0, 98.0) + Damar->GetActorTransform().InverseTransformVectorNoScale(ARdtValley::GetVane(House) - Damar->GetActorLocation());
	const FVector HisFace = Halt + FVector(14.0, 0.0, 150.0), HerFace = Room + FVector(-420.0, -40.0, 118.0);
	auto Creak = [this](float Pitch)
	{
		House.Jolt += FVector(0.0, 7.0, 4.0);
		RdtAsset::Vary(Game.GetWorld(), TEXT("derit_halus"), 3, 0.9f, 0.0f, Pitch);
	};
	FRdtShot Asks = Film(5.0, {Halt + FVector(430.0, -250.0, 150.0), Halt + FVector(370.0, -215.0, 165.0), Halt + FVector(0.0, 0.0, 128.0), Halt + FVector(0.0, 0.0, 136.0), 50.0f, 46.0f},
		{TEXT("K Tunggu, deh. Kunciku tadi patah sendiri. Belum kuputar, lho."), TEXT("D?Gembok loteng juga lepas sendiri. Gudang. Pintu tanah."), TEXT("K Pak Jago. Kok diam?")});
	Asks.FadeIn = 0.6f;
	Asks.Begin = [this, Damar, Kirana, Halt, Room]
	{
		SceneSong = 0.0f;
		SetStorm(0.0);
		House.Memories.Oyen.Pos = FVector2D(Halt) + FVector2D(20.0, -95.0);
		House.Memories.Oyen.Size = 1.0;
		House.Memories.Oyen.Roar = House.Memories.Oyen.Lean = 0.0;
		FRdtScene::Place(Damar, Halt, 0.0);
		FRdtScene::Place(Kirana, Room + FVector(-420.0, -40.0, 0.0), 0.0);
	};
	Shots.Add(MoveTemp(Asks));
	FRdtShot Tells = Film(6.0, {Comb + FVector(150.0, -95.0, 18.0), Comb + FVector(112.0, -70.0, 10.0), Comb, Comb, 40.0f, 36.0f},
		{TEXT("J ..."), TEXT("J~Aku yang patahin."), TEXT("J~Ayam kaleng mana bisa ngomong, Dam. Dari tadi yang ngomong ini rumahnya.")});
	Shots.Add(MoveTemp(Tells));
	// Kirana baru sadar ia berdiri di dalam lawan bicaranya.
	FRdtShot Inside = Film(6.0, {HerFace + FVector(215.0, -75.0, 6.0), HerFace + FVector(170.0, -60.0, 2.0), HerFace + FVector(0.0, 0.0, -14.0), HerFace + FVector(0.0, 0.0, -10.0), 50.0f, 46.0f},
		{TEXT("K?Jadi... kamu yang ngurung aku?"), TEXT("J~Kalau pintunya kebuka, kamu balik ke kota. Damar jual aku. Aku sepi lagi.")});
	Inside.Share = 0.0;
	Inside.Begin = [Creak] { Creak(0.8f); };
	Inside.Act = [Kirana, HerFace, Room](double Time)
	{
		// Matanya menyusuri langit-langit, dari satu sudut ke sudut lain.
		Kirana->Watch = Room + FVector(-190.0 + 40.0 * FMath::Sin(Time * 0.9), -75.0 + 110.0 * FMath::Sin(Time * 0.8), 215.0);
	};
	Shots.Add(MoveTemp(Inside));
	FRdtShot Quiet = Film(5.0, {HisFace + FVector(265.0, 86.0, -8.0), HisFace + FVector(230.0, 74.0, -4.0), HisFace + FVector(0.0, 0.0, -24.0), HisFace + FVector(0.0, 0.0, -20.0), 46.0f, 42.0f},
		{TEXT("D~Ya ngomong, dong."), TEXT("J~Kalian saja nggak pernah ngomong. Aku belajar dari siapa?"), TEXT("D~...Iya, sih.")});
	Shots.Add(MoveTemp(Quiet));
	FRdtShot Promise = Film(5.0, {Halt + FVector(330.0, 230.0, 165.0), Halt + FVector(290.0, 205.0, 175.0), Halt + FVector(0.0, 0.0, 124.0), Halt + FVector(0.0, 0.0, 132.0), 50.0f, 47.0f},
		{TEXT("K Ya udah. Bukain, sekarang."), TEXT("J~Nggak bisa. Yang patah ya patah. Sisa satu, yang di atas sana."), TEXT("K Berarti kamu ikut naik. Bertiga. Awas bohong lagi."), TEXT("J+Janji!")});
	Promise.Begin = [this, Kirana, Creak]
	{
		SceneSong = 0.6f;
		Kirana->Watch.Reset();
		Creak(1.25f);
	};
	Shots.Add(MoveTemp(Promise));
	FRdtShot Walk = Film(5.0, {FVector(3180.0, -210.0, 120.0), FVector(3240.0, -150.0, 135.0), FVector(2560.0, -20.0, 104.0), FVector(2900.0, -20.0, 112.0), 52.0f, 48.0f},
		{TEXT("N Mbok Jum pindah tidur ke teras. Katanya besok ada yang bawa jagung.")});
	Walk.FadeIn = 0.7f;
	// Kali ini Oyen tidak ditinggal: ia berlari kecil di samping Damar sampai ke bukit.
	auto Heel = [this, Damar]
	{
		FOyenSim& Oyen = House.Memories.Oyen;
		Oyen.bRoused = true;
		Oyen.Mood = EOyen::Following;
		Oyen.Size = 1.0;
		Oyen.Roar = Oyen.Lean = 0.0;
		Oyen.Pace = FMath::Max(90.0, Damar->GetVelocity().Size2D());
		Oyen.Yaw = 0.0;
		Oyen.Pos = FVector2D(Damar->GetActorLocation()) + FVector2D(25.0, -88.0);
	};
	Walk.Begin = [this, Damar, Heel]
	{
		SetStorm(0.0);
		FRdtScene::Place(Damar, FVector(2440.0, 0.0, 0.0), 0.0);
		Heel();
		RdtAsset::Play(Game.GetWorld(), TEXT("meong"), 0.6f, 1.2f);
	};
	Walk.Act = [Damar, Darken, Heel](double Time)
	{
		Heel();
		Damar->GetBody()->Mood = int32(ERdtMood::Happy);
		FRdtScene::Walk(Damar, FVector(3500.0, 0.0, 0.0), 0.45);
		Darken(Time, 0.0);
	};
	Shots.Add(MoveTemp(Walk));
	FRdtShot Away = Film(6.0, {FVector(2560.0, -140.0, 200.0), FVector(2300.0, -60.0, 640.0), FVector(5200.0, 0.0, 420.0), FVector(8400.0, 0.0, 700.0), 50.0f, 44.0f},
		{TEXT("N Rumah itu ya begitu. Kangen, tapi ngomongnya muter-muter. Mirip siapa, coba."), TEXT("N Kuncinya masih di atas. Pembelinya datang pagi-pagi.")});
	Away.FadeOut = 1.4f;
	Away.Act = [this, Damar, Darken, Heel](double Time)
	{
		Heel();
		FRdtScene::Walk(Damar, FVector(4200.0, 0.0, 0.0), 0.45);
		Darken(Time, 5.0);
		// Dua lampion berikutnya menyala saat ia lewat di bawahnya.
		LightLanterns(Time, ARdtHill::PerChapter, 1.2, 1.6);
	};
	Shots.Add(MoveTemp(Away));
	// Halamannya kosong, tinggal papan itu. Petunjuknya sudah ada: tulisan yang miring, sama dengan resep di dinding dapur.
	const FVector Sign(120.0, -255.0, 119.0), Fore(-0.87, -0.49, 0.0);
	FRdtShot Twist = Film(9.0, {Sign + Fore * 420.0 + FVector(0.0, 0.0, 20.0), Sign + Fore * 128.0 + FVector(0.0, 0.0, 2.0), Sign + FVector(0.0, 0.0, 14.0), Sign, 50.0f, 44.0f},
		{TEXT("N Oh iya. Papan dijual itu memang Damar yang pasang."), TEXT("N Tapi lihat tulisannya. Miring, kan?"), TEXT("N Itu tulisanku.")});
	Twist.FadeIn = 1.0f;
	Twist.FadeOut = 1.6f;
	Twist.Begin = [this] { SceneSong = 0.0f; };
	Twist.Act = [this, Creaked = false](double Time) mutable
	{
		if (!Creaked && Time > 2.0)
		{
			Creaked = true;
			RdtAsset::Vary(Game.GetWorld(), TEXT("derit_halus"), 3, 0.7f, 0.0f, 0.7f);
		}
	};
	Shots.Add(MoveTemp(Twist));
	Game.PlayScene(TEXT("penutup"), MoveTemp(Shots), [this] { Game.FinishStory(); });
}
