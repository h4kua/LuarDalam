// Cerita bagian talang: malam, jembatannya putus, dan satu-satunya jalan ke bawah adalah talang air Kakek di tebing.
#include "Engine/StaticMeshActor.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HouseCarried.h"
#include "RdtBody.h"
#include "RdtChapters.h"
#include "RdtCharacters.h"
#include "RdtGameMode.h"
#include "RdtGutter.h"
#include "RdtHands.h"
#include "RdtMath.h"
#include "RdtMend.h"
#include "RdtPad.h"
#include "RdtPuffs.h"
#include "RdtScene.h"
#include "RdtSound.h"
#include "RdtStory.h"
#include "RumahDiTangan.h"
#include "SlidingCabinet.h"

namespace
{
	FVector Bluff(double X, double Y, double Z) { return UHouseStateSubsystem::GutterOrigin + FVector(X, Y, Z); }

	/** Benda peraga untuk satu adegan. */
	AStaticMeshActor* Prop(UWorld* World, const TCHAR* Mesh, const FTransform& Spot)
	{
		AStaticMeshActor* Made = World->SpawnActor<AStaticMeshActor>(Spot.GetLocation(), Spot.Rotator());
		Made->SetMobility(EComponentMobility::Movable);
		Made->GetStaticMeshComponent()->SetStaticMesh(RdtAsset::Mesh(Mesh));
		Made->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("NoCollision"));
		Made->SetActorTransform(Spot);
		return Made;
	}
}

void FRdtStory::SetNight()
{
	static const FRdtAir Night{34.0, 128.0, 0.55f, 11000.0f, 0.75f, 0.010f, FLinearColor(0.012f, 0.020f, 0.040f), FLinearColor(0.88f, 0.98f, 1.16f), 0.55f};
	Night.Apply(*Game.GetWorld());
}

void FRdtStory::PrepareGutter()
{
	House.bNight = true;
	MendFloor();
	House.Kirana->WearGear();
	House.bLightsOn = true;
	Done.Append({TEXT("panci"), TEXT("jembatan jadi"), TEXT("lampu nyala"), TEXT("jatuh pertama")});
	ARdtGutter::Build(Game.GetWorld());
	// Menghadap ke dinding tebing, jadi dari loteng belum ada lampu yang kelihatan.
	House.Damar->SetActorLocationAndRotation(ARdtGutter::GetYard() + FVector(0.0, 0.0, 99.0), FRotator(0.0, FMath::IsNearlyZero(double(Game.GetRestAsked() + 1)) ? -35.0 : 0.0, 0.0), false, nullptr, ETeleportType::TeleportPhysics);
	House.Damar->GetController()->SetControlRotation(FRotator(-12.0, 0.0, 0.0));
	Prop(Game.GetWorld(), TEXT("SM_AlbumFoto"), FTransform(FRotator(0.0, 24.0, 0.0), UHouseStateSubsystem::AtticOrigin + FVector(-150.0, -330.0, 1.0)));
	if (AStaticMeshActor* Map = Prop(Game.GetWorld(), TEXT("SM_PetaLampu"), FTransform(UHouseStateSubsystem::AtticOrigin + FVector(996.0, -190.0, 190.0))))
	{
		Map->GetStaticMeshComponent()->SetCastShadow(false);
	}
	const bool bAbove = Game.GetRestAsked() < 0;
	House.bAttic = bAbove;
	House.Kirana->SetActorLocation(bAbove ? UHouseStateSubsystem::AtticOrigin + RdtMend::HatchExit + FVector(0.0, 0.0, 99.0) : UHouseStateSubsystem::InteriorOrigin + FVector(60.0, 60.0, 101.0), false, nullptr, ETeleportType::TeleportPhysics);
}

void FRdtStory::EnterGutter()
{
	SetNight();
	GutterWait = 0.0;
	if (const int32 Rest = Game.GetRestAsked(); Rest >= 0)
	{
		// Diulang di tengah jalan: langsung di dudukan terakhir.
		Done.Append({TEXT("malam di tebing"), TEXT("jari di jendela"), TEXT("masuk talang")});
		House.Gutter.Start(Rest);
		House.bGutter = true;
	}
}

void FRdtStory::TickGutter(float DeltaTime)
{
	FGutterSim& Sim = House.Gutter;
	const UWorld* World = Game.GetWorld();
	if (Once(TEXT("malam di tebing")))
	{
		PlayNight();
		return;
	}
	EGutterEvent Event;
	while (Sim.Take(Event))
	{
		HearGutter(Event);
		if (Game.GetScene())
		{
			return;
		}
	}
	const bool bFree = Lines.Num() == 0;
	if (House.bAttic)
	{
		TickLamps(DeltaTime);
		return;
	}
	if (!House.bGutter)
	{
		GutterWait += DeltaTime;
		if (GutterWait > 25.0 && bFree && Once(TEXT("ayo turun")))
		{
			Say({TEXT("K Masih di atas, nih. Jadi turun nggak?"), TEXT("D Jadi. Lagi ngumpulin niat.")});
		}
		return;
	}
	if (Once(TEXT("masuk talang")))
	{
		GutterWait = 0.0;
		Interrupt({TEXT("D Hup. Rumahnya pas di dudukan. Tinggal dorong.")});
	}
	if (Sim.Phase == FGutterSim::EPhase::Rest)
	{
		// Mendorong sendirian dulu, dan tidak mau lepas. Baru dari situ ketahuan kaitnya di sisi Kirana.
		const bool bPushes = House.Damar->IsShoving();
		GutterWait = bPushes && Sim.Hook <= 0.0 ? GutterWait + DeltaTime : FMath::Max(0.0, GutterWait - 0.3 * DeltaTime);
		if (GutterWait > 1.6 && Once(TEXT("kait nyangkut")))
		{
			Interrupt({TEXT("D!Hhngg! Kaitnya nyangkut, nggak mau lepas."), TEXT("K?Bunyinya di bawah kakiku. Coba kuinjak-injak, ya."), TEXT("D Boleh. Sambil kudorong.")});
		}
	}
	if (Sim.Phase == FGutterSim::EPhase::Fall && Sim.PhaseTime > 1.45 && !bGutterDark)
	{
		bGutterDark = true;
		Dim(0.0f, 1.0f, 0.6f);
	}
	else if (Sim.Phase != FGutterSim::EPhase::Fall && bGutterDark)
	{
		bGutterDark = false;
		Blink(0.7);
		RdtAsset::Vary(World, TEXT("bentur_logam"), 3, 0.35f, 0.0f, 0.8f);
	}
}

void FRdtStory::TickLamps(float DeltaTime)
{
	FLampSim& Lamps = House.Lamps;
	const UWorld* World = Game.GetWorld();
	const int32 Found = Lamps.Advance(DeltaTime, Lamps.bPeer ? ARdtGutter::GetLamp(House) : -1);
	if (Found >= 0)
	{
		RdtAsset::Play(World, TEXT("dapat"), 0.45f, 1.0f + 0.08f * Lamps.GetFound());
		RdtPad::Rumble(House.Kirana.Get(), 0.3f, 0.12f);
	}
	if (Found == FLampSim::Tree)
	{
		Interrupt({TEXT("K Tujuh lampion. Itu pohon baikan."), TEXT("K~Kunci cadangannya digantung di situ, kata Nenek."), TEXT("D Lurus doang, padahal. Coba ada jembatannya.")});
	}
	else if (Found == FLampSim::Mill)
	{
		Interrupt({TEXT("K+Putih, sendirian, di bawah banget. Kincir Kakek!"), TEXT("D Berarti talangnya beneran turun ke situ.")});
	}
	else if (Found == FLampSim::Hall)
	{
		Interrupt({TEXT("K?Yang itu kedip-kedip. Layar tancap di balai?"), TEXT("D Filmnya lupa dimatiin. Dari situ ada jalan muter ke pohon.")});
	}
	const bool bFree = Lines.Num() == 0;
	if (Lamps.IsDone())
	{
		if (bFree && Once(TEXT("jari di jendela")))
		{
			PlayFinger();
		}
		return;
	}
	GutterWait += DeltaTime;
	if (bFree && Lamps.bPeer && Once(TEXT("mengintip lampu")))
	{
		Say({TEXT("K Aku udah di jendela. Putar pelan-pelan, Dam."), TEXT("D?Ke kiri apa kanan?"), TEXT("K?Kiriku apa kirimu?")});
	}
	else if (bFree && Lamps.Blind > 14.0 && Once(TEXT("cuma gelap")))
	{
		Say({TEXT("K Gelap. Cuma bukit."), TEXT("D Aku putar lagi. Bilang kalau ada yang nyala.")});
	}
	else if (bFree && Lamps.Blind > 30.0 && Once(TEXT("masih gelap")))
	{
		Say({TEXT("K?Kamu muternya kecepetan, nggak sih?"), TEXT("D Kamu ngedipnya kelamaan.")});
	}
	else if (bFree && !Lamps.bPeer && GutterWait > 30.0 && Lamps.GetFound() == 0 && Once(TEXT("ayo ngintip")))
	{
		Say({TEXT("D?Udah kelihatan apa aja dari situ?"), TEXT("K Bentar. Jendela bundarnya di ujung sana.")});
	}
}

void FRdtStory::Dim(float From, float To, float Seconds) const
{
	for (const APawn* Person : {static_cast<const APawn*>(House.Damar.Get()), static_cast<const APawn*>(House.Kirana.Get())})
	{
		const APlayerController* Player = Person ? Cast<APlayerController>(Person->GetController()) : nullptr;
		if (Player && Player->PlayerCameraManager)
		{
			Player->PlayerCameraManager->StartCameraFade(From, To, Seconds, FLinearColor(0.008f, 0.010f, 0.020f), false, true);
		}
	}
}

void FRdtStory::HearGutter(EGutterEvent Event)
{
	const FGutterSim& Sim = House.Gutter;
	const UWorld* World = Game.GetWorld();
	const FVector Here = House.Damar->GetActorLocation();
	const bool bFree = Lines.Num() == 0;
	switch (Event)
	{
	case EGutterEvent::Loose:
		RdtAsset::Play(World, TEXT("jepret"), 0.7f, 0.8f);
		RdtAsset::Vary(World, TEXT("bentur_logam"), 3, 0.6f, 0.0f, 1.1f);
		House.Quake = FMath::Max(House.Quake, 0.25);
		if (Once(TEXT("lepas dudukan")))
		{
			Interrupt({TEXT("D!Waaa! Jalan, jalan!"), TEXT("K!Aku belum siap!")});
		}
		break;
	case EGutterEvent::Clean:
		RdtAsset::Play(World, TEXT("wusss"), 0.35f, FMath::FRandRange(0.95f, 1.1f));
		if (bFree && Sim.Cleans == 1 && Once(TEXT("celah pertama")))
		{
			Say({TEXT("K?Barusan miringnya sengaja, kan?"), TEXT("D Anggap aja sengaja.")});
		}
		else if (bFree && Sim.Leg == 1 && Sim.Gate > 4 && Once(TEXT("mulai lancar")))
		{
			Say({TEXT("K+Eh, kita lumayan jago."), TEXT("D Jangan diomongin. Nanti nyangkut.")});
		}
		break;
	case EGutterEvent::Graze:
		RdtAsset::Vary(World, TEXT("bentur_kayu"), 3, 0.65f, 0.0f, 0.9f);
		ARdtPuffs::Dust(World, Here + FVector(0.0, 0.0, 70.0), FVector(30.0, 30.0, 16.0), 7, 9.0f, 120.0f);
		RdtPad::Rumble(House.Damar.Get(), 0.5f, 0.18f);
		RdtPad::Rumble(House.Kirana.Get(), 0.5f, 0.18f);
		House.Quake = FMath::Max(House.Quake, 0.4);
		if (bFree && Once(TEXT("kegesek")))
		{
			Say({TEXT("K!Kegesek! Catnya, Dam!"), TEXT("D Catnya dari dulu juga ngelupas.")});
		}
		break;
	case EGutterEvent::Snag:
		RdtAsset::Play(World, TEXT("brak"), 0.85f, 0.85f);
		RdtAsset::Play(World, TEXT("kaget_kirana"), 0.7f);
		ARdtPuffs::Dust(World, Here + FVector(0.0, 0.0, 60.0), FVector(50.0, 50.0, 30.0), 16, 16.0f, 190.0f);
		RdtPad::Rumble(House.Damar.Get(), 1.0f, 0.4f);
		RdtPad::Rumble(House.Kirana.Get(), 0.8f, 0.4f);
		House.Quake = FMath::Max(House.Quake, 1.0);
		Game.Freeze(0.08);
		// Yang salah baru diterangkan sesudah terjadi, sekali untuk tiap jenisnya.
		if (Sim.Fault == EGutterGate::Slit && Once(TEXT("nyangkut celah")))
		{
			Interrupt({TEXT("D!Nyangkut! Kurang miring!"), TEXT("K Miringnya bareng, dong. Kasih aba-aba.")});
		}
		else if (Sim.Fault == EGutterGate::Joint && Once(TEXT("nyangkut sambungan")))
		{
			Interrupt({TEXT("D!Pipanya muter! Sambungannya longgar!"), TEXT("K?Berarti di situ harus tegak?")});
		}
		else if (Sim.Fault == EGutterGate::Post && Once(TEXT("nyangkut tiang")))
		{
			Interrupt({TEXT("D!Kena tiang! Tikungannya ngelempar kita!"), TEXT("K Aku juga kelempar, tahu.")});
		}
		else if (Sim.Tries >= 3 && Once(TEXT("jatuh terus")))
		{
			Interrupt({TEXT("K Semaknya hafal sama kita."), TEXT("D Pelan dikit, ya. Kurem lebih awal.")});
		}
		break;
	case EGutterEvent::Hot:
		ARdtPuffs::Dust(World, Here - FVector(0.0, 0.0, 88.0), FVector(16.0, 16.0, 6.0), 10, 14.0f, 70.0f);
		if (Once(TEXT("sandal panas")))
		{
			Interrupt({TEXT("D!Panas, panas! Sandalku berasap!")});
		}
		break;
	case EGutterEvent::Arrive:
		RdtAsset::Vary(World, TEXT("bentur_logam"), 3, 0.6f, 0.0f, 0.75f);
		RdtAsset::Play(World, TEXT("dapat"), 0.4f, 0.9f);
		House.Quake = FMath::Max(House.Quake, 0.3);
		GutterWait = 0.0;
		if (Sim.Rest == 1 && Once(TEXT("dudukan satu")))
		{
			Interrupt({TEXT("K Lampu halamannya udah nggak kelihatan."), TEXT("D~Iya. Baru sebentar, padahal."), TEXT("K Napas dulu, Dam.")});
		}
		else if (Sim.Rest == 2 && Once(TEXT("dudukan dua")))
		{
			Interrupt({TEXT("K?Itu di depan netes semua?"), TEXT("D Sambungannya tua. Terakhir dibenerin Kakek."), TEXT("K Berarti lama banget.")});
		}
		else if (Sim.Rest == 3 && Once(TEXT("dudukan tiga")))
		{
			Interrupt({TEXT("D Talangnya cabang dua. Kanan curam, kiri muter jauh."), TEXT("K?Yang nggak bikin mual yang mana?"), TEXT("D Nggak ada.")});
		}
		break;
	case EGutterEvent::Steep:
		Interrupt({TEXT("K!Kenapa yang curaaam!")});
		break;
	case EGutterEvent::Gentle:
		Interrupt({TEXT("K+Nah, yang ini aku suka.")});
		break;
	case EGutterEvent::Landed:
		if (Once(TEXT("sampai lembah")))
		{
			PlayLanding();
		}
		break;
	default:
		break;
	}
}

void FRdtStory::PlayNight()
{
	ADamarCharacter* Damar = House.Damar.Get();
	const FVector Attic = UHouseStateSubsystem::AtticOrigin;
	SceneSong = 0.5f;
	TArray<FRdtShot> Shots;
	// Dari belakang Damar ke seberang jurang: tujuh lampion pohon baikan.
	FRdtShot Far;
	Far.Length = 5.0;
	Far.Camera = {Bluff(-760.0, -20.0, 4800.0), Bluff(-740.0, 10.0, 4810.0), Bluff(2200.0, 500.0, 4850.0), Bluff(2200.0, 780.0, 4900.0), 58.0f, 46.0f};
	Far.FadeIn = 1.4f;
	Far.Lines = {TEXT("K?Jembatannya beneran putus?"), TEXT("D Tinggal talinya. Kita harus muter.")};
	if (Knows(TEXT("jembatan putus")))
	{
		// Yang main dari awal sudah melihatnya sendiri.
		Far.Lines = {TEXT("D Ini ujung halaman kita. Bawahnya nggak kelihatan apa-apa.")};
	}
	Far.Act = [Damar](double) { Damar->Watch = ARdtGutter::Tree + FVector(0.0, 0.0, 1500.0); };
	Shots.Add(MoveTemp(Far));
	FRdtShot Up;
	Up.Length = 5.0;
	Up.Share = 0.0;
	Up.Camera = {Attic + FVector(-250.0, 330.0, 190.0), Attic + FVector(-230.0, 320.0, 185.0), Attic + FVector(-530.0, 90.0, 110.0), Attic + FVector(-500.0, 80.0, 110.0), 56.0f, 52.0f};
	Up.Lines = {TEXT("K Aku di loteng. Dari sini kelihatan jauh, kok."), TEXT("D Cari lampu yang masih nyala. Biar tahu turunnya ke mana."), TEXT("K Di dinding ada gambarnya Kakek. Lampunya tiga.")};
	Up.Begin = [this, Attic] { FRdtScene::Place(House.Kirana.Get(), Attic + RdtMend::HatchExit, 20.0); };
	Shots.Add(MoveTemp(Up));
	Game.PlayScene(TEXT("tebing"), MoveTemp(Shots), [Damar] { Damar->Watch.Reset(); });
}

void FRdtStory::PlayFinger()
{
	ADamarCharacter* Damar = House.Damar.Get();
	AKiranaCharacter* Kirana = House.Kirana.Get();
	UWorld* World = Game.GetWorld();
	const FVector Room = UHouseStateSubsystem::InteriorOrigin;
	Hush();
	House.Lamps.bPeer = false;
	House.bAttic = false;
	GutterWait = 0.0;
	SceneSong = 0.4f;
	FRdtScene::Place(Kirana, Room + FVector(60.0, 40.0, 0.0), 140.0);
	FRdtScene::Place(Damar, Bluff(-250.0, 300.0, 4594.0), 80.0);

	// Jari dan tangannya diatur di ruang rumah, lalu ditiru di luar dengan ukuran luar.
	const TSharedRef<FRdtHands> Hands = MakeShared<FRdtHands>();
	const auto Show = [this, Hands](bool bAlive) { Hands->Show(House, bAlive); };
	const auto Drop = [this, Hands] { Hands->Drop(House); };

	TArray<FRdtShot> Shots;
	FRdtShot Slip;
	Slip.Length = 5.0;
	Slip.Camera = {Bluff(130.0, 640.0, 4760.0), Bluff(90.0, 610.0, 4770.0), Bluff(-250.0, 300.0, 4730.0), Bluff(-250.0, 310.0, 4700.0), 50.0f, 44.0f};
	Slip.Lines = {TEXT("D Udah jelas. Kincir dulu. Kupanjat aja ke bawah."), TEXT("K?Satu tangan? Sambil bawa rumah?"), TEXT("D!Bisa. Nih, lihat... eh, eh!")};
	Slip.Act = [this, Damar, bSlipped = MakeShared<bool>(false)](double Time)
	{
		Damar->Watch = Bluff(-150.0, 700.0, 4300.0);
		if (!*bSlipped && GetLine() && GetLine()->Raw.Contains(TEXT("Nih, lihat")))
		{
			*bSlipped = true;
			House.Jolt += FVector(6.0, 18.0, -14.0);
			House.Quake = FMath::Max(House.Quake, 0.8);
			RdtAsset::Vary(Game.GetWorld(), TEXT("bentur_kayu"), 3, 0.6f, 0.0f, 0.9f);
			ARdtPuffs::Dust(Game.GetWorld(), Damar->GetActorLocation() + FVector(20.0, 50.0, -90.0), FVector(40.0, 30.0, 8.0), 14, 12.0f, 130.0f);
			RdtPad::Rumble(Damar, 0.9f, 0.3f);
		}
		Damar->Stumble = RdtMath::Ease(Damar->Stumble, *bSlipped ? 1.0 : 0.25, double(Game.GetWorld()->GetDeltaSeconds()), *bSlipped ? 9.0 : 3.0);
	};
	Shots.Add(MoveTemp(Slip));

	FRdtShot Catch;
	Catch.Length = 4.0;
	Catch.Share = 0.0;
	Catch.Camera = {Room + FVector(70.0, -10.0, 172.0), Room + FVector(50.0, 0.0, 168.0), Room + FVector(-156.0, 200.0, 122.0), Room + FVector(-156.0, 210.0, 122.0), 60.0f, 52.0f};
	Catch.Lines = {TEXT("K!Jari! Jarimu masuk!"), TEXT("D!Pegang! Jangan dilepas dulu!"), TEXT("K!Udah kupegang!")};
	Catch.Begin = [World, Hands]
	{
		Hands->Make(World);
		RdtAsset::Play(World, TEXT("brak"), 0.6f, 1.1f);
		RdtAsset::Play(World, TEXT("kaget_kirana"), 0.6f);
	};
	Catch.Act = [Hands, Show](double Time)
	{
		Hands->Reach = FMath::SmoothStep(0.0, 0.35, Time);
		Show(Time > 0.25);
	};
	Shots.Add(MoveTemp(Catch));

	FRdtShot Leak;
	Leak.Length = 5.5;
	Leak.Share = 0.5;
	Leak.Track = [this](FRdtMove& Camera)
	{
		const auto Above = [Outer = House.House->Tilted->GetComponentTransform()](double X, double Y, double Z) { return Outer.TransformPosition(FVector(X, Y, Z)); };
		Camera = {Above(270.0, 760.0, 330.0), Above(250.0, 730.0, 315.0), Above(-128.0, 300.0, 150.0), Above(-120.0, 310.0, 150.0), 32.0f, 29.0f};
	};
	Leak.Other = {Room + FVector(10.0, 40.0, 165.0), Room + FVector(-5.0, 55.0, 162.0), Room + FVector(-150.0, 210.0, 124.0), Room + FVector(-148.0, 222.0, 128.0), 58.0f, 50.0f};
	Leak.Lines = {TEXT("K?Dam, kok jarimu makin kecil?"), TEXT("D!Tanganmu yang makin gede!"), TEXT("K!Lepas, lepas, lepas!")};
	Leak.Act = [this, World, Hands, Show, bLoose = MakeShared<double>(-1.0)](double Time)
	{
		if (*bLoose < 0.0 && GetLine() && GetLine()->Raw.Contains(TEXT("lepas, lepas")) && Time > 4.0)
		{
			*bLoose = Time;
			House.Jolt += FVector(0.0, -14.0, 10.0);
			RdtAsset::Play(World, TEXT("jepret"), 0.7f, 1.2f);
		}
		const bool bHeld = *bLoose < 0.0;
		Hands->Leak = bHeld ? FMath::SmoothStep(0.4, 4.4, Time) : FMath::Max(0.0, 1.0 - (Time - *bLoose) * 5.0);
		Hands->Reach = bHeld ? 1.0 : FMath::Max(0.0, 1.0 - (Time - *bLoose) * 3.5);
		Show(bHeld);
	};
	Shots.Add(MoveTemp(Leak));

	FRdtShot Odd;
	Odd.Length = 5.0;
	Odd.Share = 0.5;
	Odd.Camera = {Bluff(-30.0, 560.0, 4735.0), Bluff(-40.0, 545.0, 4732.0), Bluff(-250.0, 300.0, 4745.0), Bluff(-250.0, 300.0, 4745.0), 42.0f, 38.0f};
	Odd.Other = {Room + FVector(-330.0, -60.0, 165.0), Room + FVector(-325.0, -50.0, 160.0), Room + FVector(-200.0, 110.0, 105.0), Room + FVector(-200.0, 110.0, 108.0), 58.0f, 52.0f};
	Odd.Lines = {TEXT("K?Barusan itu apa?"), TEXT("D Nggak tahu."), TEXT("K?Kalau ditarik terus, aku bisa keluar, dong?"), TEXT("D!Jangan."), TEXT("K?Lho, kenapa?"), TEXT("D~Pokoknya jangan.")};
	Odd.Begin = [this, Drop, Room, Kirana]
	{
		Drop();
		FRdtScene::Place(Kirana, Room + FVector(-200.0, 110.0, 0.0), -130.0);
	};
	Shots.Add(MoveTemp(Odd));

	// Mulut talangnya, lalu menyusur turun sampai gelap.
	FRdtShot Down;
	Down.Length = 6.5;
	Down.Camera = {Bluff(-160.0, 330.0, 4800.0), Bluff(520.0, 520.0, 4840.0), Bluff(260.0, 0.0, 4600.0), Bluff(2300.0, 420.0, 4260.0), 62.0f, 58.0f};
	Down.Lines = {TEXT("D Lewat talang Kakek aja. Turunnya sampai ke kincir."), TEXT("K?Talang air?! Kamu mau bawa rumah lewat situ?"), TEXT("D Dulu Kakek nurunin lemari lewat sini. Utuh, kok.")};
	Down.Begin = [Damar] { FRdtScene::Place(Damar, ARdtGutter::GetYard(), 0.0); };
	Down.Act = [Damar](double) { Damar->Watch = Bluff(900.0, 0.0, 4480.0); };
	Shots.Add(MoveTemp(Down));
	FRdtShot In;
	In.Length = 5.0;
	In.Share = 0.5;
	In.Camera = {Bluff(-160.0, 230.0, 4735.0), Bluff(-170.0, 215.0, 4730.0), Bluff(-430.0, -60.0, 4745.0), Bluff(-430.0, -60.0, 4745.0), 42.0f, 38.0f};
	In.Other = {Room + FVector(-150.0, 205.0, 170.0), Room + FVector(-130.0, 200.0, 165.0), Room + FVector(60.0, 40.0, 100.0), Room + FVector(60.0, 40.0, 105.0), 66.0f, 60.0f};
	In.Lines = {TEXT("K Lemarinya nggak ada orangnya, Dam."), TEXT("D Makanya. Tolong pegang sebentar. Imbangin dari dalam."), TEXT("K Aku bantu rumahnya. Belum berarti aku nggak marah."), TEXT("D Iya. Marahnya sambil jalan.")};
	In.Begin = [this, Room] { FRdtScene::Place(House.Kirana.Get(), Room + FVector(60.0, 40.0, 0.0), 140.0); };
	In.Act = [Damar](double) { Damar->Watch.Reset(); };
	Shots.Add(MoveTemp(In));
	Game.PlayScene(TEXT("jari"), MoveTemp(Shots), [this, Damar, Kirana, Room, Drop]
	{
		Drop();
		FRdtScene::Place(Damar, ARdtGutter::GetYard(), 0.0);
		FRdtScene::Place(Kirana, Room + FVector(60.0, 40.0, 0.0), 140.0);
	});
}

void FRdtStory::PlayLanding()
{
	ADamarCharacter* Damar = House.Damar.Get();
	// Lembahnya terbuka ke arah +Y. Damar menghadap ke situ, membelakangi tebing yang barusan dituruninya.
	const FVector Stand = ARdtGutter::Find(Game.GetWorld())->GetValley(), Way(0.0, 1.0, 0.0), Right(-1.0, 0.0, 0.0);
	Hush();
	RdtAsset::Vary(Game.GetWorld(), TEXT("bentur_lunak"), 3, 0.9f, 0.0f, 0.8f);
	SceneSong = 0.35f;
	const double Yaw = Way.Rotation().Yaw;
	TArray<FRdtShot> Shots;
	FRdtShot Land;
	Land.Length = 4.2;
	Land.FadeIn = 0.5f;
	Land.Camera = {Stand + Way * 330.0 + Right * 170.0 + FVector(0.0, 0.0, 150.0), Stand + Way * 350.0 + Right * 150.0 + FVector(0.0, 0.0, 160.0), Stand + FVector(0.0, 0.0, 125.0), Stand + FVector(0.0, 0.0, 135.0), 52.0f, 48.0f};
	Land.Begin = [Damar, Stand, Yaw] { Damar->LeaveGutter(Stand, Yaw); };
	Land.Lines = {TEXT("D Udah. Udah sampai."), TEXT("K?Kok gelap banget?")};
	Shots.Add(MoveTemp(Land));
	// Mundur dan naik: yang menyala di lembah itu cuma satu jendela.
	FRdtShot Dark;
	Dark.Length = 9.0;
	Dark.Camera = {Stand + Way * 620.0 + Right * 160.0 + FVector(0.0, 0.0, 300.0), Stand + Way * 2600.0 + Right * 300.0 + FVector(0.0, 0.0, 1300.0), Stand + FVector(0.0, 0.0, 150.0), Stand + FVector(0.0, 0.0, 150.0), 52.0f, 46.0f};
	Dark.Lines = {TEXT("D Lampu kampungnya ketutup tebing semua."), TEXT("K Berarti yang nyala cuma kita."), TEXT("D~...Jangan dimatiin, ya.")};
	Dark.FadeOut = 1.6f;
	Shots.Add(MoveTemp(Dark));
	Game.PlayScene(TEXT("lembah_malam"), MoveTemp(Shots), [this]
	{
		if (ARdtGutter* Gutter = ARdtGutter::Find(Game.GetWorld()))
		{
			Gutter->Leave();
		}
		TakeTrail(ETrail::Banyan, EStoryBeat::Tempuran, [this]
		{
			PrepareConfluence(0);
			Blink(0.8);
			Enter(EStoryBeat::Tempuran);
		});
	});
}

FString FRdtStory::GetGutterObjective(bool bDamar) const
{
	const FGutterSim& Sim = House.Gutter;
	if (House.bAttic)
	{
		return bDamar ? FString(TEXT("Putar rumahnya, bantu Kirana mencari lampu")) : FString(TEXT("Cari tiga lampu di gambar Kakek"));
	}
	if (!House.bGutter)
	{
		return bDamar ? FString(TEXT("Masuk ke talang Kakek")) : FString(TEXT("Tunggu Damar turun"));
	}
	return Sim.Phase == FGutterSim::EPhase::Rest ? TEXT("Lepaskan rumah dari dudukannya") : TEXT("Turun sampai lembah tanpa tersangkut");
}

TOptional<FVector> FRdtStory::GetGutterGoal(bool bDamar) const
{
	if (House.bAttic)
	{
		return bDamar || House.Lamps.bPeer ? TOptional<FVector>() : UHouseStateSubsystem::AtticOrigin + FVector(FLampSim::StoolX, 0.0, 60.0);
	}
	return bDamar && !House.bGutter ? ARdtGutter::GetMouth() + FVector(0.0, 0.0, 30.0) : TOptional<FVector>();
}

TPair<const TCHAR*, const TCHAR*> FRdtStory::GetGutterHint() const
{
	if (House.bAttic)
	{
		return {TEXT("J Jendela lotengku cuma di satu ujung. Yang di luar mutar, yang di dalam teriak."), TEXT("J Lampu itu nggak lari. Pelan saja mutarnya.")};
	}
	if (!House.bGutter)
	{
		return {TEXT("J Mulut talangnya di ujung halaman, Dam. Duduk, jangan berdiri."), TEXT("J Kirana duduk manis dulu. Sebentar lagi kerjaannya banyak.")};
	}
	if (House.Gutter.Phase == FGutterSim::EPhase::Rest)
	{
		return {TEXT("J Kaitnya di bawah lantai. Yang di luar dorong, yang di dalam jadi pemberat."), TEXT("J Kaitnya cuma di satu sisi. Salah injak, ya diam saja dia.")};
	}
	return {TEXT("J Satu orang miringnya nanggung. Bareng, baru muat."), TEXT("J Tikungan suka melempar rumah ke luar. Lawan ke arah sebaliknya.")};
}
