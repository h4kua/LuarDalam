// Cerita malam pembuka: Damar menambal genteng, Kirana pulang lewat jembatan gantung, mereka ribut, rumahnya mengecil, dan jembatannya putus.
#include "GameFramework/CharacterMovementComponent.h"
#include "HouseCarried.h"
#include "RdtCharacters.h"
#include "RdtGameMode.h"
#include "RdtMath.h"
#include "RdtNight.h"
#include "RdtPad.h"
#include "RdtPuffs.h"
#include "RdtScene.h"
#include "RdtSound.h"
#include "RdtStory.h"
#include "SlidingCabinet.h"

namespace
{
	const FVector FrontDoor(560.0, -290.0, 0.0);
	constexpr double HerEye = 113.0, HisEye = 134.0;
	/** Selama ini Kirana menunggu di halaman sebelum obrolannya dimulai juga, walaupun Damar belum selesai. */
	// Kirana sudah di halaman tetapi Damar belum selesai menambal. Lewat dari ini mereka tetap bertemu.
	constexpr double WaitLong = 6.0;

	FRdtShot Film(double Length, const FRdtMove& Camera, std::initializer_list<const TCHAR*> Lines = {})
	{
		FRdtShot Shot;
		Shot.Length = Length;
		Shot.Camera = Camera;
		Shot.Lines = Lines;
		return Shot;
	}

	void Turn(ARdtCharacter& Person, double Pitch, double Yaw)
	{
		if (AController* Player = Person.GetController())
		{
			Player->SetControlRotation(FRotator(Pitch, Yaw, 0.0));
		}
	}
}

void FRdtStory::PrepareNight(EStoryBeat Beat)
{
	SetNight();
	ARdtNight* Night = ARdtNight::Build(Game.GetWorld());
	AKiranaCharacter* Kirana = House.Kirana.Get();
	ADamarCharacter* Damar = House.Damar.Get();
	if (Beat != EStoryBeat::Genteng)
	{
		Settle();
		House.Night.Roof.Fixed = FRoofSim::Count;
		House.bLightsOn = true;
		Done.Append({TEXT("papan berdiri"), TEXT("jembatan putus"), TEXT("jatuh pertama")});
		Night->BreakBridge();
		Night->ShowTree();
		return;
	}
	NightRoom = Kirana->GetActorTransform();
	Night->RaiseBoard(0.0);
	House.bLightsOn = true;
	House.bOutside = true;
	FRdtScene::Place(Damar, FVector(-60.0, -90.0, 0.0), -40.0);
	Kirana->GetCharacterMovement()->StopMovementImmediately();
	Kirana->SetActorLocationAndRotation(ARdtNight::BusStop + FVector(0.0, 0.0, 99.0), FRotator::ZeroRotator, false, nullptr, ETeleportType::TeleportPhysics);
	Turn(*Kirana, -10.0, 0.0);
	Turn(*Damar, -10.0, 0.0);
}

void FRdtStory::Settle()
{
	ARdtNight* Night = ARdtNight::Find(Game.GetWorld());
	House.bOutside = false;
	Night->CloseGate(true);
	Night->ShowRoof(false);
	Night->RaiseBoard(1.0);
}

void FRdtStory::PlayBus()
{
	ADamarCharacter* Damar = House.Damar.Get();
	AKiranaCharacter* Kirana = House.Kirana.Get();
	const FVector Stop = ARdtNight::BusStop, Home = House.House->GetActorLocation();
	SceneSong = 0.35f;
	TArray<FRdtShot> Shots;
	// Satu putaran di atas bubungan: rumahnya dulu, lalu lampu-lampu yang nanti mereka datangi.
	FRdtShot Round = Film(7.5, {Home + FVector(-1500.0, -1250.0, 820.0), Home + FVector(-1250.0, 300.0, 760.0), Home + FVector(0.0, 0.0, 330.0), Home + FVector(1200.0, 700.0, 300.0), 58.0f, 52.0f});
	Round.FadeIn = 1.8f;
	Round.Begin = [Damar] { FRdtScene::Place(Damar, FVector(-60.0, -90.0, 0.0), -40.0); };
	Shots.Add(MoveTemp(Round));
	FRdtShot Bus = Film(4.5, {Stop + FVector(420.0, -330.0, 150.0), Stop + FVector(330.0, -270.0, 130.0), Stop + FVector(-160.0, 60.0, 100.0), Stop + FVector(-20.0, 0.0, 105.0), 56.0f, 48.0f},
		{TEXT("K Makasih, Pak. Iya, sendirian aja."), TEXT("K Gelap banget. Dulu kayaknya nggak segelap ini.")});
	Bus.Begin = [this, Kirana, Stop]
	{
		FRdtScene::Place(Kirana, Stop, 0.0);
		ARdtNight::Find(Game.GetWorld())->SendBus();
		RdtAsset::Play(Game.GetWorld(), TEXT("lori"), 0.35f, 0.6f);
	};
	Bus.Act = [Kirana, Stop](double Time) { Kirana->Watch = Time < 2.2 ? Stop + FVector(-500.0, 500.0, 120.0) : Stop + FVector(900.0, 0.0, 90.0); };
	Shots.Add(MoveTemp(Bus));
	Game.PlayScene(TEXT("bus_malam"), MoveTemp(Shots), [this, Damar, Kirana]
	{
		SceneSong = 0.0f;
		Damar->Watch.Reset();
		Kirana->Watch.Reset();
		Say({TEXT("D Papannya dulu. Keburu tetangga pada bangun."), TEXT("D Habis itu genteng. Bocor lagi, pas di atas kasur.")});
	});
}

bool FRdtStory::DoNightAct(bool bDamar)
{
	if (!House.bNight || House.Beat != EStoryBeat::Genteng || !bDamar || House.bScene)
	{
		return false;
	}
	const FVector Feet = House.Damar->GetActorLocation() - FVector(0.0, 0.0, 96.0);
	if (!Done.Contains(TEXT("papan berdiri")) && FVector::Dist(Feet, ARdtNight::Board) < 150.0)
	{
		Done.Add(TEXT("papan berdiri"));
		BoardAge = 0.0;
		House.Damar->Nudge(ARdtNight::Board + FVector(0.0, 0.0, 50.0));
		RdtAsset::Vary(Game.GetWorld(), TEXT("bentur_kayu"), 3, 0.7f, 0.0f, 0.8f);
		Interrupt({TEXT("D Tiga tahun di gudang, akhirnya keluar juga."), TEXT("D Tulisannya miring. Biarin, yang penting kebaca.")});
		return true;
	}
	if (House.Night.Roof.Start(Feet))
	{
		House.Damar->Nudge(FRoofSim::GetLeak(House.Night.Roof.Fixed) + FVector(0.0, 0.0, 20.0));
		RdtAsset::Vary(Game.GetWorld(), TEXT("bentur_keramik"), 3, 0.6f, 0.0f, 0.85f);
		return true;
	}
	if (FVector::Dist(Feet, ARdtNight::Laundry) < 150.0 && Once(TEXT("jemuran dilipat")))
	{
		House.Damar->Nudge(ARdtNight::Laundry + FVector(-70.0, -40.0, 55.0));
		Interrupt({TEXT("D?Lho, bajuku udah dilipat."), TEXT("D Kapan aku ngelipatnya? Kecapekan kali, ya, semalam.")});
		return true;
	}
	if (FVector::Dist2D(Feet, ARdtNight::Basket) < 230.0 && Once(TEXT("keranjang gantung")))
	{
		House.Damar->Nudge(ARdtNight::Basket + FVector(-65.0, -30.0, -150.0));
		RdtAsset::Vary(Game.GetWorld(), TEXT("derit_halus"), 3, 0.7f, 0.0f, 0.7f);
		Interrupt({TEXT("D Nggak mau naik. Dari dulu gitu, kalau di atas nggak ada bebannya."), TEXT("D Tidur lagi aja, Mbok.")});
		return true;
	}
	return false;
}

TPair<FString, FString> FRdtStory::GetNightPrompt(bool bDamar) const
{
	if (!House.bNight || House.Beat != EStoryBeat::Genteng || !bDamar || House.bScene || !House.Damar->IsOnGround())
	{
		return {};
	}
	const FVector Feet = House.Damar->GetActorLocation() - FVector(0.0, 0.0, 96.0);
	const TCHAR* Verb = !Done.Contains(TEXT("papan berdiri")) && FVector::Dist(Feet, ARdtNight::Board) < 150.0 ? TEXT("tancapkan papan")
		: House.Night.Roof.CanReach(Feet) ? TEXT("tambal genteng")
		: !Done.Contains(TEXT("jemuran dilipat")) && FVector::Dist(Feet, ARdtNight::Laundry) < 150.0 ? TEXT("lihat baju")
		: !Done.Contains(TEXT("keranjang gantung")) && FVector::Dist2D(Feet, ARdtNight::Basket) < 230.0 ? TEXT("tarik keranjang") : nullptr;
	return Verb ? TPair<FString, FString>(TEXT("P"), Verb) : TPair<FString, FString>();
}

void FRdtStory::TickRoof(float DeltaTime)
{
	const UWorld* World = Game.GetWorld();
	ARdtNight* Night = ARdtNight::Find(World);
	FRoofSim& Roof = House.Night.Roof;
	const FBridgeSim& Bridge = House.Night.Bridge;
	const ADamarCharacter* Damar = House.Damar.Get();
	const AKiranaCharacter* Kirana = House.Kirana.Get();
	if (Once(TEXT("turun dari bus")))
	{
		PlayBus();
		return;
	}
	if (BoardAge >= 0.0 && BoardAge < 1.2)
	{
		BoardAge += DeltaTime;
		Night->RaiseBoard(FMath::SmoothStep(0.15, 0.85, BoardAge));
	}
	if (Roof.Advance(DeltaTime))
	{
		RdtAsset::Vary(World, TEXT("bentur_keramik"), 3, 0.7f, 0.0f, 1.1f);
		RdtPad::Rumble(House.Damar.Get(), 0.3f, 0.12f);
		static const TCHAR* const Said[] = {TEXT("D Beres. ...Lho, sekarang di sebelah situ."), TEXT("D Pindah lagi. Sengaja, ya?"), TEXT("D Udah. Jangan pindah lagi.")};
		Interrupt({Said[FMath::Clamp(Roof.Fixed - 1, 0, 2)]});
	}
	const bool bFree = Lines.Num() == 0;
	const double Height = Damar->GetActorLocation().Z - 96.0;
	if (bFree && BeatTime > 16.0 && Knows(TEXT("papan berdiri")) && Once(TEXT("tutup panci")))
	{
		// Tiap malam, dari kampung. Baru nanti ketahuan itu tanda dari siapa untuk siapa.
		RdtAsset::Vary(House.Damar.Get(), TEXT("bentur_logam"), 3, 0.22f, 0.0f, 1.5f);
		Say({TEXT("D Tuh, Bu Minah mukul panci lagi. Tiap malam. Nggak ngantuk apa.")});
	}
	if (bFree && Height > 330.0 && Roof.Fixed == 0 && Once(TEXT("dari atap")))
	{
		Say({TEXT("D Lampion pohon baikan udah pada nyala. Pagi ini pestanya."), TEXT("D Nah, netesnya dari situ.")});
	}
	if (bFree && Height > 330.0 && Roof.Fixed == 2 && Once(TEXT("layar tancap")))
	{
		Say({TEXT("D Layar tancapnya masih kedip-kedip. Filmnya bubar dari tadi, padahal.")});
	}

	// Kirana di jembatan, sendirian, di layar satunya.
	if (Bridge.On >= 0 && bFree && Once(TEXT("naik jembatan")))
	{
		Say({TEXT("K Bunyinya masih sama.")});
	}
	if (Bridge.On == 24 && bFree && Once(TEXT("papan hilang")))
	{
		Say({TEXT("K?Papannya ada yang ilang? Siapa sih yang ngurus?")});
	}
	if (Bridge.Cracks > 0 && Once(TEXT("papan lapuk")))
	{
		Interrupt({TEXT("K!Eh, eh, eh! Lapuk!")});
	}
	if (House.Night.Slips > 0 && Once(TEXT("terperosok")))
	{
		Interrupt({TEXT("K!Untung talinya kepegang!")});
	}
	if (Bridge.Lingered() && bFree && Once(TEXT("berhenti lama")))
	{
		Say({TEXT("K~Kalau sekarang aku balik ke halte, nggak bakal ada yang tahu juga.")});
	}

	const bool bIn = Kirana->GetActorLocation().X > ARdtNight::Gate.X + 30.0;
	// Damar bisa turun dan menyusul sampai ke jembatan. Begitu berdekatan, mereka sudah bertemu, di mana pun itu.
	const bool bFace = FVector::Dist(Kirana->GetActorLocation(), Damar->GetActorLocation()) < 420.0 && Damar->IsOnGround() && Kirana->GetOut() == EOut::None && Damar->GetOut() == EOut::None;
	if (bFace)
	{
		Night->CloseGate(true);
		PlayMeeting();
		return;
	}
	if (!bIn)
	{
		return;
	}
	if (Once(TEXT("sampai gerbang")))
	{
		Night->CloseGate(true);
	}
	HereWait += DeltaTime;
	const bool bReadyToMeet = Knows(TEXT("papan berdiri")) && Roof.Fixed > 0 && Roof.Work < 0.0;
	if ((bReadyToMeet && Damar->IsOnGround() && (Lines.Num() == 0 || HereWait > 7.0)) || HereWait > WaitLong)
	{
		PlayMeeting();
	}
	else if (HereWait > 4.0 && bFree && Once(TEXT("sepi")))
	{
		Say({TEXT("K Lampunya nyala. Berarti Damar belum tidur.")});
	}
}

void FRdtStory::PlayMeeting()
{
	ADamarCharacter* Damar = House.Damar.Get();
	AKiranaCharacter* Kirana = House.Kirana.Get();
	const FVector Up(705.0, -120.0, FRoofSim::GetHeight(705.0) + 8.0), Yard(-430.0, -80.0, 0.0), Board = ARdtNight::Board;
	const FVector Facing(-0.87, -0.49, 0.0), Across(0.49, -0.87, 0.0), Hers = Board + Facing * 210.0, His = Board + FVector(150.0, 120.0, 0.0);
	const FVector HisEyes = Up + FVector(0.0, 0.0, HisEye), HerEyes = Yard + FVector(0.0, 0.0, HerEye);
	Hush();
	SceneSong = 0.3f;
	TArray<FRdtShot> Shots;
	const bool bBelow = Damar->GetActorLocation().Z - 96.0 < 150.0;
	if (bBelow)
	{
		// Damar sudah turun, jadi mereka bertemu berhadapan. Kalau adegannya tetap dari atap, Damar seperti melompat balik ke atas.
		const FVector Spot = Yard + FVector(230.0, 60.0, 0.0), SpotEyes = Spot + FVector(0.0, 0.0, HisEye);
		FRdtShot Face = Film(3.6, {HerEyes + FVector(-190.0, -120.0, 10.0), HerEyes + FVector(-165.0, -100.0, 10.0), SpotEyes, SpotEyes, 46.0f, 42.0f}, {TEXT("K?Dam?"), TEXT("D?...Kir? Jam segini?")});
		Face.Begin = [this, Damar, Kirana, Spot, Yard]
		{
			ARdtNight::Find(Game.GetWorld())->RaiseBoard(1.0);
			Done.Add(TEXT("papan berdiri"));
			House.Night.Roof.Work = -1.0;
			Damar->GetCharacterMovement()->StopMovementImmediately();
			FRdtScene::Place(Damar, Spot, (Yard - Spot).Rotation().Yaw);
			FRdtScene::Place(Kirana, Yard, (Spot - Yard).Rotation().Yaw);
		};
		Face.Act = [Damar, Kirana, SpotEyes, HerEyes](double) { Damar->Watch = HerEyes; Kirana->Watch = SpotEyes; };
		Shots.Add(MoveTemp(Face));
	}
	FRdtShot Hello = Film(3.4, {HerEyes + FVector(-190.0, -120.0, -6.0), HerEyes + FVector(-160.0, -96.0, 0.0), Up + FVector(0.0, 0.0, 30.0), Up + FVector(0.0, 0.0, 60.0), 44.0f, 36.0f}, {TEXT("K?Dam?"), TEXT("D?...Kir? Jam segini?")});
	Hello.Begin = [this, Damar, Kirana, Up, Yard]
	{
		ARdtNight::Find(Game.GetWorld())->RaiseBoard(1.0);
		Done.Add(TEXT("papan berdiri"));
		House.Night.Roof.Work = -1.0;
		Damar->GetCharacterMovement()->StopMovementImmediately();
		Damar->SetActorLocationAndRotation(Up + FVector(0.0, 0.0, 99.0), FRotator(0.0, 180.0, 0.0), false, nullptr, ETeleportType::TeleportPhysics);
		FRdtScene::Place(Kirana, Yard, 0.0);
	};
	auto See = [Damar, Kirana, HisEyes, HerEyes](double) { Damar->Watch = HerEyes; Kirana->Watch = HisEyes; };
	Hello.Act = See;
	if (!bBelow)
	{
		Shots.Add(MoveTemp(Hello));
	}
	// Dari belakang Damar ke bawah: adiknya kecil di halaman, dan jembatan gelap di belakangnya.
	FRdtShot Down = Film(3.6, {HisEyes + FVector(170.0, 78.0, 62.0), HisEyes + FVector(150.0, 66.0, 56.0), HerEyes + FVector(120.0, 0.0, 10.0), HerEyes + FVector(60.0, 0.0, 0.0), 56.0f, 50.0f},
		{TEXT("K Busnya sampainya jam segini. Kamu ngapain di atas?"), TEXT("D Nambal. Bocor.")});
	Down.Act = See;
	if (!bBelow)
	{
		Shots.Add(MoveTemp(Down));
	}
	FRdtShot Same = Film(3.0, {HerEyes + FVector(185.0, -92.0, 6.0), HerEyes + FVector(165.0, -80.0, 6.0), HerEyes - FVector(0.0, 0.0, 12.0), HerEyes - FVector(0.0, 0.0, 12.0), 42.0f, 38.0f},
		{TEXT("K+Dari dulu itu bocornya."), TEXT("D+Pindah-pindah dia.")});
	Same.Act = See;
	if (!bBelow)
	{
		Shots.Add(MoveTemp(Same));
	}
	// Papannya di antara mereka. Kirana yang lebih dulu melihatnya.
	FRdtShot Reads = Film(3.8, {Board + Facing * 330.0 + Across * 175.0 + FVector(0.0, 0.0, 132.0), Board + Facing * 285.0 + Across * 160.0 + FVector(0.0, 0.0, 126.0), Board + Facing * 60.0 + FVector(0.0, 0.0, 112.0), Board + Facing * 70.0 + FVector(0.0, 0.0, 112.0), 54.0f, 48.0f}, {TEXT("K~Dijual?")});
	Reads.Begin = [this, Damar, Kirana, Hers, His, Facing]
	{
		SceneSong = 0.0f;
		FRdtScene::Place(Kirana, Hers + Facing * 60.0, (-Facing).Rotation().Yaw);
		FRdtScene::Place(Damar, His, Facing.Rotation().Yaw);
	};
	Reads.Act = [Damar, Kirana, Hers, Board](double)
	{
		Kirana->Watch = Board + FVector(0.0, 0.0, 112.0);
		FRdtScene::Walk(Kirana, Hers, 0.5);
		Damar->Watch = Kirana->GetActorLocation() + FVector(0.0, 0.0, 40.0);
	};
	Shots.Add(MoveTemp(Reads));
	Game.PlayScene(TEXT("bertemu"), MoveTemp(Shots), [this, Damar, Kirana, Hers, His]
	{
		FRdtScene::Place(Kirana, Hers, (His - Hers).Rotation().Yaw);
		FRdtScene::Place(Damar, His, (Hers - His).Rotation().Yaw);
		Turn(*Kirana, -8.0, (His - Hers).Rotation().Yaw);
		Turn(*Damar, -8.0, (Hers - His).Rotation().Yaw);
		Damar->Watch.Reset();
		Kirana->Watch.Reset();
		Enter(EStoryBeat::Bertengkar);
	});
}

void FRdtStory::EnterQuarrel()
{
	// Pemain bebas berjalan selama mereka ribut. Yang bergetar bukan cuma suaranya.
	QuarrelLine = -1;
	QuarrelHits = 0;
	SayKeep({TEXT("D Aku mau jelasin."), TEXT("K!Kapan? Habis laku?"), TEXT("D Jam delapan orangnya cuma mau lihat-lihat."), TEXT("K!Jam delapan hari ini?"),
		TEXT("D!Tiga tahun, Kir. Yang nambal siapa?"), TEXT("K!Aku nggak diam aja, ya! Aku tiap bulan..."), TEXT("D?Tiap bulan apa?"), TEXT("K~...Nanti aja.")});
}

void FRdtStory::TickQuarrel(float DeltaTime)
{
	const FRdtLine* Line = GetLine();
	if (Line && GetLineNumber() != QuarrelLine)
	{
		QuarrelLine = GetLineNumber();
		if (Line->Mood == ERdtMood::Angry)
		{
			// Makin dekat berdirinya, makin keras getarnya.
			const double Near = FVector::Dist2D(House.Damar->GetActorLocation(), House.Kirana->GetActorLocation());
			const double Hard = FMath::GetMappedRangeValueClamped(FVector2D(150.0, 900.0), FVector2D(1.0, 0.45), Near);
			++QuarrelHits;
			ARdtNight::Find(Game.GetWorld())->Rattle(1.1 * Hard);
			House.Quake += 0.7 * Hard;
			RdtAsset::Vary(Game.GetWorld(), TEXT("derit_halus"), 3, float(0.8 * Hard), 0.0f, 0.6f);
			RdtAsset::Vary(Game.GetWorld(), TEXT("bentur_keramik"), 3, float(0.45 * Hard), 0.3f, 1.2f);
			RdtPad::Rumble(House.Damar.Get(), float(0.4 * Hard), 0.25f);
			RdtPad::Rumble(House.Kirana.Get(), float(0.4 * Hard), 0.25f);
			ARdtPuffs::Dust(Game.GetWorld(), House.House->GetActorLocation() + FVector(0.0, 0.0, 330.0), FVector(260.0, 600.0, 40.0), 14, 50.0f, 60.0f);
		}
	}
	House.HouseSize = RdtMath::Ease(House.HouseSize, 1.0 - 0.012 * QuarrelHits, DeltaTime, 9.0);
	if (Lines.Num() == 0 && BeatTime > 1.0 && Once(TEXT("banting pintu")))
	{
		PlaySlam();
	}
}

void FRdtStory::PlaySlam()
{
	ADamarCharacter* Damar = House.Damar.Get();
	AKiranaCharacter* Kirana = House.Kirana.Get();
	const FVector BackLow(-430.0, -560.0, 92.0);
	TArray<FRdtShot> Shots;
	FRdtShot Leave = Film(2.6, {FVector(230.0, -590.0, 172.0), FVector(250.0, -575.0, 170.0), FVector(560.0, -330.0, 118.0), FVector(590.0, -290.0, 118.0), 50.0f, 46.0f}, {TEXT("D?Kir. Kirana!")});
	Leave.Begin = [Damar, Kirana]
	{
		Kirana->Watch.Reset();
		FRdtScene::Place(Kirana, FVector(300.0, -335.0, 0.0), 10.0);
		FRdtScene::Place(Damar, FVector(-20.0, -120.0, 0.0), 0.0);
	};
	Leave.Act = [Damar, Kirana](double)
	{
		Damar->Watch = Kirana->GetActorLocation() + FVector(0.0, 0.0, 50.0);
		Kirana->Watch.Reset();
		FRdtScene::Walk(Kirana, FrontDoor, 0.95);
	};
	Shots.Add(MoveTemp(Leave));
	const double Now = House.HouseSize;
	FRdtShot Slam = Film(4.0, {BackLow + FVector(50.0, 14.0, 4.0), BackLow + FVector(130.0, 40.0, 8.0), FVector(700.0, -130.0, 230.0), FVector(740.0, -100.0, 250.0), 51.0f, 47.0f},
		{TEXT("K?Dam. Kuncinya patah."), TEXT("D?Kir, rumahnya kok ngecil?")});
	Slam.Shake = 0.35f;
	Slam.Begin = [this, Kirana]
	{
		RdtAsset::Play(Game.GetWorld(), TEXT("bentur_kayu0"), 1.0f, 0.7f);
		RdtAsset::Play(Game.GetWorld(), TEXT("bentur_logam0"), 0.6f, 1.6f);
		ARdtNight::Find(Game.GetWorld())->Rattle(1.6);
		Settle();
		Kirana->Watch.Reset();
		Kirana->GetCharacterMovement()->StopMovementImmediately();
		Kirana->SetActorTransform(NightRoom, false, nullptr, ETeleportType::TeleportPhysics);
		Turn(*Kirana, -12.0, NightRoom.Rotator().Yaw);
		House.bAngry = true;
	};
	Slam.Act = [this, Damar, Now](double Time)
	{
		Damar->Watch = House.House->GetActorLocation() + FVector(0.0, 0.0, 260.0);
		FRdtScene::Face(Damar, House.House->GetActorLocation(), 5.0);
		if (Time > 0.8 && Time < 100.0 && Once(TEXT("derit malam")))
		{
			RdtAsset::Play(Game.GetWorld(), TEXT("derit"), 0.9f);
			ARdtPuffs::Dust(Game.GetWorld(), House.House->GetActorLocation() + FVector(0.0, 0.0, 330.0), FVector(260.0, 600.0, 40.0), 20, 60.0f, 60.0f);
		}
		House.HouseSize = Now - 0.08 * FMath::SmoothStep(0.8, 0.95, Time);
	};
	Shots.Add(MoveTemp(Slam));
	Game.PlayScene(TEXT("banting"), MoveTemp(Shots), [this, Damar]
	{
		House.HouseSize = 1.0;
		Damar->Watch.Reset();
		// Cukup jauh untuk melihat seluruh rumahnya menyusut.
		FRdtScene::Place(Damar, FVector(-330.0, -30.0, 0.0), 0.0);
		Turn(*Damar, -6.0, 0.0);
		Enter(EStoryBeat::Menyusut);
	});
}

void FRdtStory::EnterNightPeek()
{
	ARdtNight::Find(Game.GetWorld())->ShowTree();
	RdtAsset::Play(Game.GetWorld(), TEXT("derit"), 0.7f);
	Say({TEXT("K?Eh, eh, eh! Pelan-pelan dong, Dam!"), TEXT("D Keluar dulu deh, Kir. Buka pintunya."),
		TEXT("K!Nggak bisa. Patahannya udah kucabut pakai jepit rambut, tetap nggak mau muter."),
		TEXT("D Bentar, kuintip. Agak miring, ya."), TEXT("K?Bentar, bentar! Aku pegangan dulu!")});
}

void FRdtStory::TickNightPeek(float DeltaTime)
{
	const FVector Here = House.Damar->GetActorLocation();
	if (House.bPeeking && Lines.Num() <= 1 && Once(TEXT("mata raksasa")))
	{
		InterruptKeep({TEXT("K?AAAA! Ada muka! Gede banget!"), TEXT("D Ini aku."), TEXT("K!Iya, tahu! Mundur dikit, lubang hidungmu kelihatan!"),
			TEXT("D?Telepon tukang kunci, deh. ...HP-ku ngecas di dapur."), TEXT("K Ada, nih. Tapi ikut ciut. Nggak ada sinyalnya."), TEXT("D?Punyamu?"), TEXT("K Mati dari di bus."),
			TEXT("D Ya udah, aku pinjam linggis ke seberang."), TEXT("K Aku cari-cari di sini. Kali aja ada kunci cadangannya.")});
	}
	if (Knows(TEXT("mata raksasa")) && Lines.Num() <= 1)
	{
		Done.Add(TEXT("cari kunci"));
	}
	if (Knows(TEXT("cari kunci")) && Here.X < -560.0 && FMath::Abs(Here.Y) < 330.0 && House.Damar->IsOnGround() && Lines.Num() == 0 && Once(TEXT("jembatan putus")))
	{
		PlayBroken();
		return;
	}
	// Dua-duanya harus tahu: jalannya putus, dan kuncinya ada di mana.
	if (Knows(TEXT("jembatan putus")) && Knows(TEXT("catatan pohon")) && Lines.Num() == 0 && Once(TEXT("pohon baikan")))
	{
		PlayFarTree();
	}
}

void FRdtStory::PlayBroken()
{
	ADamarCharacter* Damar = House.Damar.Get();
	AKiranaCharacter* Kirana = House.Kirana.Get();
	const FVector End(FBridgeSim::East, 0.0, 0.0), Stand(-700.0, 0.0, 0.0), Her = UHouseStateSubsystem::InteriorOrigin + FVector(-330.0, 108.0, 99.0);
	const FTransform Hers = Kirana->GetActorTransform();
	Hush();
	SceneSong = 0.0f;
	TArray<FRdtShot> Shots;
	FRdtShot Snap = Film(4.2, {FVector(-1560.0, -640.0, 130.0), FVector(-1500.0, -560.0, 110.0), End + FVector(60.0, 0.0, 30.0), End + FVector(-40.0, 0.0, -90.0), 56.0f, 52.0f}, {TEXT("D?Jembatannya!")});
	Snap.Shake = 0.3f;
	Snap.Begin = [this, Damar, Stand]
	{
		FRdtScene::Place(Damar, Stand, 180.0);
		RdtAsset::Play(Game.GetWorld(), TEXT("runtuh"), 0.9f, 1.1f);
		RdtAsset::Vary(Game.GetWorld(), TEXT("bentur_kayu"), 3, 0.9f, 0.0f, 0.7f);
		ARdtNight::Find(Game.GetWorld())->BreakBridge();
		ARdtPuffs::Dust(Game.GetWorld(), FVector(FBridgeSim::East - 200.0, 0.0, -20.0), FVector(260.0, 80.0, 60.0), 26, 40.0f, 200.0f);
	};
	Snap.Act = [Damar, End](double) { Damar->Watch = End + FVector(-300.0, 0.0, -60.0); };
	Shots.Add(MoveTemp(Snap));
	FRdtShot Rope = Film(5.0, {Stand + FVector(330.0, 210.0, 330.0), Stand + FVector(260.0, 170.0, 300.0), FVector(-1500.0, -20.0, -40.0), FVector(-2300.0, -20.0, -60.0), 60.0f, 54.0f},
		{TEXT("K?Kenapa? Kenapa jembatannya?"), TEXT("D Putus. Tinggal talinya."), TEXT("K~Barusan aku lewat situ, lho."), TEXT("J Ikut kaget, dia. Teriakan kalian sampai ke sana.")});
	Shots.Add(MoveTemp(Rope));
	// Cara gampangnya dicoba sekali, dan langsung ketahuan kenapa tidak boleh.
	FRdtShot Pry = Film(4.6, {Stand + FVector(-250.0, 90.0, 170.0), Stand + FVector(-210.0, 74.0, 172.0), Stand + FVector(20.0, 0.0, 168.0), Stand + FVector(20.0, 0.0, 172.0), 46.0f, 42.0f},
		{TEXT("D Kucongkel aja pintunya. Pakai obeng."), TEXT("K!Dam, stop! Stop! Plafonnya retak!"), TEXT("D ...Oke. Nggak jadi.")});
	Pry.Share = 0.5;
	Pry.Begin = [Kirana] { FRdtScene::Place(Kirana, UHouseStateSubsystem::InteriorOrigin + FVector(-330.0, 108.0, 0.0), 30.0); };
	Pry.Other = {Her + FVector(205.0, 116.0, 4.0), Her + FVector(190.0, 108.0, 8.0), Her + FVector(0.0, 0.0, 40.0), Her + FVector(0.0, 0.0, 52.0), 62.0f, 58.0f};
	Pry.Act = [this, Damar, Kirana, Her, Stand](double Time)
	{
		Damar->Watch = Stand + FVector(-60.0, 0.0, 180.0);
		Kirana->Watch = Her + FVector(60.0, 0.0, 210.0);
		if (Time > 1.6 && Time < 100.0 && Once(TEXT("plafon retak")))
		{
			RdtAsset::Vary(Game.GetWorld(), TEXT("bentur_keramik"), 3, 1.0f, 0.0f, 0.6f);
			RdtAsset::Play(Game.GetWorld(), TEXT("derit_marah"), 0.6f, 1.2f);
			ARdtPuffs::Dust(Game.GetWorld(), Her + FVector(30.0, 0.0, 170.0), FVector(90.0, 90.0, 8.0), 22, 16.0f, 30.0f);
			House.Jolt += FVector(5.0, 3.0, 0.0);
		}
	};
	Shots.Add(MoveTemp(Pry));
	Game.PlayScene(TEXT("jembatan_putus"), MoveTemp(Shots), [this, Damar, Kirana, Stand, Hers]
	{
		Kirana->SetActorTransform(Hers, false, nullptr, ETeleportType::TeleportPhysics);
		Damar->Watch.Reset();
		Kirana->Watch.Reset();
		FRdtScene::Place(Damar, Stand + FVector(60.0, 0.0, 0.0), 0.0);
		Turn(*Damar, -10.0, 0.0);
	});
}

void FRdtStory::PlayFarTree()
{
	ADamarCharacter* Damar = House.Damar.Get();
	SceneSong = 0.45f;
	const FTransform Stood = Damar->GetActorTransform();
	const FVector Look(1500.0, 620.0, 0.0), Tree = ARdtPlace::TreeOff, Way = (Tree - Look).GetSafeNormal2D(), Side = FVector::UpVector ^ Way;
	TArray<FRdtShot> Shots;
	FRdtShot Far = Film(6.0, {Look - Way * 330.0 - Side * 60.0 + FVector(0.0, 0.0, 190.0), Look - Way * 300.0 - Side * 20.0 + FVector(0.0, 0.0, 196.0), Look + Way * 900.0 + FVector(0.0, 0.0, 190.0), Look + Way * 900.0 + FVector(0.0, 0.0, 230.0), 56.0f, 34.0f},
		{TEXT("D Pohon baikan. Itu, yang lampionnya nyala."), TEXT("K Di seberang jurang, Dam."), TEXT("D Iya. Jembatannya baru aja kita putusin."), TEXT("K?Keranjang gantung Kakek?"), TEXT("D Barusan kucoba. Kurang berat, nggak mau jalan dia.")});
	Far.Begin = [Damar, Look, Way] { FRdtScene::Place(Damar, Look, Way.Rotation().Yaw); };
	Far.Act = [Damar, Tree](double) { Damar->Watch = Tree + FVector(0.0, 0.0, 1500.0); };
	Shots.Add(MoveTemp(Far));
	const FVector Comb = House.House->Tilted->GetComponentLocation() + FVector(0.0, 0.0, 34.0);
	(void)Comb;
	FRdtShot Plan = Film(5.0, {Look + Way * 235.0 + Side * 110.0 + FVector(0.0, 0.0, 165.0), Look + Way * 210.0 + Side * 96.0 + FVector(0.0, 0.0, 170.0), Look + FVector(0.0, 0.0, 165.0), Look + FVector(0.0, 0.0, 168.0), 48.0f, 44.0f},
		{TEXT("J Masih ada jalan lain. Bikinan Kakekmu. Gambarnya nempel di loteng."), TEXT("K?Naik lotengnya lewat mana?"), TEXT("J Lewat dapur.")});
	Shots.Add(MoveTemp(Plan));
	Game.PlayScene(TEXT("pohon_jauh"), MoveTemp(Shots), [this, Damar, Stood]
	{
		SceneSong = 0.0f;
		Damar->Watch.Reset();
		Damar->SetActorTransform(Stood, false, nullptr, ETeleportType::TeleportPhysics);
		Enter(EStoryBeat::Jembatan);
	});
}

void FRdtStory::LeaveYard()
{
	// Dari halaman yang asli ke tepi tebing yang sama, di tempat talangnya dibangun. Rumahnya kembali ke kepala Damar.
	House.Mend.bParked = false;
	House.House->AttachToCarrier(House.Damar.Get(), true);
	if (ARdtNight* Night = ARdtNight::Find(Game.GetWorld()))
	{
		Night->Leave();
	}
	PrepareGutter();
	Blink(0.8);
	Enter(EStoryBeat::Talang);
}

FString FRdtStory::GetNightObjective(bool bDamar) const
{
	switch (House.Beat)
	{
	case EStoryBeat::Genteng:
		if (bDamar)
		{
			return !Done.Contains(TEXT("papan berdiri")) ? TEXT("Tancapkan papan yang rebah di halaman") : House.Night.Roof.IsDone() ? TEXT("Turun dari atap") : TEXT("Tambal genteng yang bocor");
		}
		return House.Kirana->GetActorLocation().X < FBridgeSim::East ? TEXT("Pulang lewat jembatan gantung") : TEXT("Cari Damar di halaman");
	case EStoryBeat::Intip:
		if (!Done.Contains(TEXT("mata raksasa")))
		{
			return bDamar ? TEXT("Tahan {IJKL} buat ngintip") : FString();
		}
		if (bDamar)
		{
			return !Done.Contains(TEXT("jembatan putus")) ? TEXT("Pinjam linggis ke seberang jembatan") : FString(TEXT("Tunggu Kirana selesai mencari"));
		}
		return !Done.Contains(TEXT("catatan pohon")) ? TEXT("Cari kunci cadangan di ruang tamu") : FString(TEXT("Tunggu Damar dari jembatan"));
	default:
		return FString();
	}
}

TOptional<FVector> FRdtStory::GetNightGoal(bool bDamar) const
{
	if (House.Beat == EStoryBeat::Genteng)
	{
		if (bDamar)
		{
			const FRoofSim& Roof = House.Night.Roof;
			return !Done.Contains(TEXT("papan berdiri")) ? ARdtNight::Board + FVector(0.0, 0.0, 60.0) : Roof.IsDone() ? TOptional<FVector>()
				: House.Damar->GetActorLocation().Z < 330.0 ? ARdtNight::Ramp + FVector(-30.0, 0.0, 40.0) : FRoofSim::GetLeak(Roof.Fixed) + FVector(0.0, 0.0, 30.0);
		}
		return House.Kirana->GetActorLocation().X < FBridgeSim::West ? FVector(FBridgeSim::West - 20.0, 0.0, 90.0) : ARdtNight::Gate + FVector(0.0, 0.0, 90.0);
	}
	return House.Beat == EStoryBeat::Intip && bDamar && Knows(TEXT("cari kunci")) && !Knows(TEXT("jembatan putus")) ? FVector(-800.0, 0.0, 90.0) : TOptional<FVector>();
}
