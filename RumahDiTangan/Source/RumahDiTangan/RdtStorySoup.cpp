// Cerita bagian Sup dan Balon: kabut menutup jalan, sup Nenek dimasak berdua, lalu uapnya menerbangkan rumah.
#include "Camera/PlayerCameraManager.h"
#include "Components/AudioComponent.h"
#include "Engine/PostProcessVolume.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "HouseCarried.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "RdtCellar.h"
#include "RdtChapters.h"
#include "RdtCharacters.h"
#include "RdtGameMode.h"
#include "RdtMend.h"
#include "RdtPad.h"
#include "RdtPuffs.h"
#include "RdtSound.h"
#include "RdtStory.h"
#include "WaterGate.h"

void FRdtStory::SetMist(double Amount)
{
	Amount = FMath::Clamp(Amount, 0.0, 1.0);
	if (FMath::Abs(Amount - MistNow) < 0.002 && !(Amount == 0.0 && MistNow > 0.0))
	{
		return;
	}
	MistNow = Amount;
	ApplySky();
	if (!MistShade.IsValid())
	{
		if (UMaterialInterface* Shade = RdtAsset::Material(TEXT("M_Kabut")))
		{
			// Induknya bukan dunia: dunia yang masih dipegang benda ini tidak bisa dibuang saat bagiannya diulang, dan gamenya mati.
			MistShade.Reset(UMaterialInstanceDynamic::Create(Shade, GetTransientPackage()));
		}
	}
	if (!MistShade.IsValid())
	{
		return;
	}
	MistShade->SetScalarParameterValue(TEXT("Tebal"), float(Amount));
	for (APostProcessVolume* Volume : TActorRange<APostProcessVolume>(Game.GetWorld()))
	{
		if (Volume->bUnbound)
		{
			// Bobot nol berarti langkahnya dilewati, jadi kabut yang sudah pergi tidak berbiaya.
			Volume->Settings.AddBlendable(MistShade.Get(), Amount > 0.0 ? 1.0f : 0.0f);
		}
	}
}

void FRdtStory::EnterSoup()
{
	if (House.bNight)
	{
		Say({TEXT("K Resep sup Nenek ditempel di dinding dapur. Kucari dulu."), TEXT("D?Aku ngapain?"), TEXT("K Perutmu bunyi sampai sini. Itu aja dulu.")});
		return;
	}
	Say({TEXT("D?Lah, jalannya ke mana?"),
		TEXT("K Habis hujan semalam, kena matahari. Ya jadi kabut."),
		TEXT("D Halah, lurus doang. Trabas."),
		TEXT("K!Pelan-pelan, Daaam!")});
}

void FRdtStory::TickSoup(float DeltaTime)
{
	const UWorld* World = Game.GetWorld();
	FSoupSim& Soup = House.Soup;
	const FVector Below = UHouseStateSubsystem::CellarOrigin, Kitchen = UHouseStateSubsystem::InteriorOrigin;
	const FVector Damar = House.Damar->GetActorLocation(), Feet = House.GetKiranaFeet();
	if (!Soup.bCooked && !House.bNight)
	{
		SetMist(MistNow < 0.0 ? 0.0 : FMath::FInterpConstantTo(MistNow, 1.0, double(DeltaTime), 0.4));
	}

	const TArray<ESoupEvent> Events = MoveTemp(Soup.Events);
	Soup.Events.Reset();
	for (const ESoupEvent Event : Events)
	{
		switch (Event)
		{
		case ESoupEvent::DrawerOut:
			RdtAsset::Vary(World, TEXT("geser"), 1, 0.7f, 0.0f, 1.25f);
			if (Once(TEXT("laci keluar")))
			{
				Interrupt({TEXT("K!Lacinya keluar sendiri! Dam, itu kamu?"), TEXT("D Aku ngetuk dindingnya. Serangga aja kaget, apalagi laci.")});
			}
			break;
		case ESoupEvent::DrawerShut:
			RdtAsset::Vary(World, TEXT("bentur_kayu"), 3, 0.35f, 0.0f, 1.2f);
			break;
		case ESoupEvent::DrawerStuck:
			RdtAsset::Vary(World, TEXT("derit"), 1, 0.5f, 0.0f, 1.3f);
			if (Once(TEXT("laci seret")))
			{
				Interrupt({TEXT("K Yang itu seret. Nongol dikit doang."), TEXT("D Ketuk lagi, dong?"), TEXT("K Yang keras!")});
			}
			break;
		case ESoupEvent::Climbs:
			RdtAsset::Play(World, TEXT("dapat"), 0.5f, 0.9f + 0.1f * Soup.Round);
			if (Soup.Round == 2 && Once(TEXT("laci dua")))
			{
				Say({TEXT("K Nenek ngetuk lemari ini tiap masak. Tak, tak, tak."), TEXT("D Kirain ngusir tikus."), TEXT("K+Ternyata lacinya macet dari dulu.")});
			}
			break;
		case ESoupEvent::StirFlips:
			RdtAsset::Play(World, TEXT("kentongan1"), 0.7f, 1.3f);
			RdtPad::Rumble(House.Damar.Get(), 0.35f, 0.15f);
			if (Lines.Num() == 0)
			{
				Say({Soup.Quarter == 1 ? TEXT("K!Balik arah, Dam! Nempel di pinggir supnya!") : Soup.Quarter == 2 ? TEXT("K Balik lagi! Nenek ngaduknya juga gitu.") : TEXT("K+Sekali lagi! Bentar lagi matang!")});
			}
			break;
		case ESoupEvent::LeafFalls:
			RdtAsset::Play(World, TEXT("daun_gugur"), 0.8f);
			if (Once(TEXT("daun pertama")))
			{
				Interrupt({TEXT("D+Ini dia, wangi jeruk! Yah... daunnya ketiup."), TEXT("K Aku kebagian anginnya doang.")});
			}
			break;
		case ESoupEvent::LeafInside:
			RdtAsset::Play(World, TEXT("daun_gugur"), 0.7f, 1.25f);
			RdtAsset::Play(World, TEXT("payung"), 0.5f, 1.1f);
			if (Once(TEXT("daun masuk")))
			{
				Interrupt({TEXT("K?Ada daun segede karpet! Bentar, payungnya kubalik!")});
			}
			break;
		case ESoupEvent::LeafMissed:
			RdtAsset::Play(World, TEXT("salah"), 0.4f, 1.2f);
			if (Once(TEXT("daun luput")))
			{
				Say({TEXT("D Yah. Luput."), TEXT("K Barusan ada yang lewat di atas cerobong!")});
			}
			break;
		case ESoupEvent::LeafWasted:
			RdtAsset::Play(World, TEXT("salah"), 0.4f, 1.2f);
			if (Once(TEXT("daun kotor")))
			{
				Say({TEXT("K Yah, jatuh ke lantai. Kotor."), TEXT("D Masih banyak, tenang.")});
			}
			break;
		case ESoupEvent::LeafCaught:
			RdtAsset::Play(World, TEXT("dapat"), 0.8f, 0.95f + 0.08f * Soup.Leaves);
			ARdtPuffs::Splash(World, Kitchen + Feet + FVector(0.0, 0.0, 130.0), 30.0f, 10, 4.0f, 150.0f);
			if (Soup.Leaves == 1)
			{
				Say({TEXT("K+Dapat satu! Wangi banget!"), TEXT("J Kakek yang tanam pohon itu. Bijinya nemu di jalan.")});
			}
			else if (Soup.Leaves == 2)
			{
				SayKeep({TEXT("K Kamu dulu sering bikin sup ini?"), TEXT("D Tiap hari. Rasanya beda-beda terus."), TEXT("K?Nenek nggak protes?"), TEXT("D Dikasih nilai. Paling tinggi enam setengah.")});
			}
			else if (Soup.Leaves == 3)
			{
				Say({TEXT("K+Tiga! Satu lagi. Anginnya makin kencang, nih."), TEXT("D Kamu jangan jauh-jauh dari cerobong.")});
			}
			else
			{
				Say({TEXT("K+Empat! Cukup, cukup!"), TEXT("K Cerobongnya kusumpal selimut dulu, biar nggak masuk lagi."), TEXT("D+Sip. Ke tungku!")});
			}
			break;
		case ESoupEvent::Boils:
			break;
		}
	}

	Soup.bHatch |= Done.Contains(TEXT("resep")) && Lines.Num() <= 1 && !Game.GetScene();
	if (House.bCellar && Once(TEXT("gudang")))
	{
		Interrupt({TEXT("K Gudang bawah. Tangganya ambruk sebagian."), TEXT("D?Garamnya kelihatan?"),
			TEXT("K Kelihatan. Di ujung sana, pas di atas rak.")});
	}
	if (Soup.bUmbrella && Once(TEXT("payung")))
	{
		Interrupt({TEXT("K+Payung Nenek. Kubawa, ah. Atapnya masih bocor."), TEXT("K Di tengah ada tampah bawang digantung. Kejauhan buat dilompati."),
			TEXT("D?Digantung? Kalau rumahnya kumiringin, ikut goyang, dong?"),
			TEXT("K!Goyang! Pelan-pelan, Dam!")});
	}
	if (Soup.bSalt && Once(TEXT("garam")))
	{
		Interrupt({TEXT("K+Garam! Dapat, Dam!"), TEXT("K Eh, ada tangga tali turun. Enak, nggak muter."),
			TEXT("K Serehnya di atas lemari jamu. Tinggi."),
			TEXT("J Laci lemari itu macet. Nenek ngetuk dindingnya dari luar, baru mau keluar."),
			TEXT("D Berarti rumahnya kutaruh dulu. Tanganku penuh.")});
	}
	if (Soup.bSalt && House.Mend.bParked && Once(TEXT("rumah ditaruh lagi")))
	{
		Interrupt({TEXT("D Udah kutaruh. Ketuk mana, Kir?"), House.bCellar ? TEXT("K Kanan dulu. Yang paling bawah.") : TEXT("K Bentar, aku turun dulu!"),
			TEXT("D?Kananmu apa kananku?")});
	}
	if (Soup.bGrass && Once(TEXT("sereh")))
	{
		Interrupt({TEXT("K+Sereh! Tanganku langsung bau dapur."), TEXT("D+Tinggal daun jeruk, bagianku. Naik ke dapur, ya, kujemput.")});
	}
	if (Soup.GetStage() == FSoupSim::EStage::Leaves && House.bCarried && !House.bCellar && Once(TEXT("cari daun")))
	{
		Say({TEXT("D Daun kembar, daun kembar... Banyak amat pohonnya."),
			TEXT("K Goyangin satu-satu. Nanti kan rontok."),
			TEXT("K Aku ngiris serehnya dulu.")});
	}
	if (Soup.IsSliced() && Soup.Added == 0 && Lines.Num() == 0 && Once(TEXT("sereh teriris")))
	{
		Say({TEXT("K+Udah keiris semua! Tipis-tipis, nih."), TEXT("D?Jarimu masih sepuluh?")});
	}
	if (Soup.Added == 1 && Once(TEXT("masuk satu")))
	{
		Say({TEXT("K Garam dulu. Secukupnya, katanya."), TEXT("D?Secukupnya itu berapa?"), TEXT("K Nah, itu.")});
	}
	if (Soup.IsCooking() && Once(TEXT("mulai masak")))
	{
		Soup.bTold = false;
		Interrupt({TEXT("K Aku kipasin apinya, kamu ngaduk!"), TEXT("D?Ngaduk gimana? Aku kan di luar."), TEXT("J Pancinya ikut rumahnya, Dam.")});
	}
	if (Done.Contains(TEXT("masuk kabut")) && Lines.Num() <= 1)
	{
		Done.Add(TEXT("masak aja"));
	}
	Soup.bTold |= Lines.Num() == 0;
	if (Soup.IsCooking() && Soup.Cook > 0.45 && Lines.Num() == 0 && Once(TEXT("setengah matang")))
	{
		Say({TEXT("K+Wah, mulai wangi!"), TEXT("D+Terus, terus! Pegal dikit nggak apa-apa!")});
	}
	if (Soup.IsCooking() && Soup.Heat >= FSoupSim::HotFrom && Once(TEXT("kepanasan")))
	{
		Interrupt({TEXT("K?Kepanasan! Panas, panas! Stop dulu!")});
	}
	if (Soup.bCooked && Once(TEXT("sup matang")))
	{
		Hush();
		PlayAroma();
		return;
	}

	if (House.bNight)
	{
		if (Gate.IsValid() && Damar.X > Gate->GetActorLocation().X - 60.0)
		{
			House.Damar->SetActorLocation(FVector(Gate->GetActorLocation().X - 60.0, Damar.Y, Damar.Z), false, nullptr, ETeleportType::TeleportPhysics);
			if (Lines.Num() == 0 && Once(TEXT("jalan longsor")))
			{
				Say({TEXT("D Jalannya amblas dari sini. Nggak bisa lewat."), TEXT("K Makanya lewat atas.")});
			}
		}
		return;
	}
	// Damar mencoba menembus kabut sendirian: seperti Kakek dulu, ia keluar di tempat yang sama.
	if (Gate.IsValid() && Damar.X > Gate->GetActorLocation().X + 320.0)
	{
		ADamarCharacter* Lost = House.Damar.Get();
		Lost->GetCharacterMovement()->StopMovementImmediately();
		Lost->SetActorLocationAndRotation(FVector(Gate->GetActorLocation().X - 260.0, 0.0, Damar.Z + 2.0), FRotator(0.0, 180.0, 0.0), false, nullptr, ETeleportType::TeleportPhysics);
		if (APlayerController* Player = Cast<APlayerController>(Lost->GetController()))
		{
			Player->SetControlRotation(FRotator(-14.0, 180.0, 0.0));
			if (Player->PlayerCameraManager)
			{
				Player->PlayerCameraManager->StartCameraFade(1.0f, 0.0f, 1.1f, FLinearColor(0.8f, 0.77f, 0.7f));
			}
		}
		if (Once(TEXT("masuk kabut")))
		{
			Interrupt({TEXT("D?Lho. Aku kan lurus. Kok nyampe halaman lagi?"), TEXT("J Persis Kakekmu. Tiga jam dia muter di situ."), TEXT("K?Terus pulangnya?"),
				TEXT("J Nenek masak sup. Kakek ikut baunya."), TEXT("K+Nomor tiga! Makan dulu!"), TEXT("D+Pas. Perutku udah bunyi dari tadi. Hafal resepnya nggak?"),
				TEXT("K Nggak. Tapi ada kok, ditempel di dinding dapur.")});
		}
	}
}

FString FRdtStory::GetSoupObjective(bool bDamar) const
{
	const FSoupSim& Soup = House.Soup;
	switch (Soup.GetStage())
	{
	case FSoupSim::EStage::Salt:
		if (!Done.Contains(TEXT("masuk kabut")))
		{
			return bDamar ? TEXT("Coba tembus kabutnya, jalan lurus") : FString();
		}
		if (!Done.Contains(TEXT("resep")))
		{
			return bDamar ? TEXT("Tunggu Kirana cari resepnya") : TEXT("Cari resep sup Nenek di dapur");
		}
		if (!Soup.bHatch)
		{
			return FString();
		}
		if (!House.bCellar)
		{
			return bDamar ? TEXT("Tunggu Kirana turun ke gudang") : TEXT("Cari garam di gudang bawah");
		}
		if (!Soup.bUmbrella)
		{
			return bDamar ? TEXT("Tunggu Kirana di gudang") : TEXT("Cari garam di gudang bawah");
		}
		return bDamar ? TEXT("Miringkan rumah biar tampahnya mendekat ke Kirana") : TEXT("Lewati tampah gantung, ambil garam di seberang");
	case FSoupSim::EStage::Grass:
		if (!House.Mend.bParked)
		{
			return bDamar ? TEXT("Bantu Kirana ambil sereh") : TEXT("Tunggu rumahnya ditaruh");
		}
		return bDamar ? TEXT("Ketuk dinding yang disebut Kirana") : !House.bCellar ? TEXT("Ambil sereh di gudang") : TEXT("Naik ke sereh lewat laci lemari");
	case FSoupSim::EStage::Leaves:
		if (House.Mend.bParked)
		{
			return bDamar ? TEXT("Jemput Kirana di batang pohon") : House.bCellar ? TEXT("Naik ke dapur") : TEXT("Tunggu dijemput Damar");
		}
		if (House.bCellar)
		{
			return bDamar ? TEXT("Tunggu Kirana naik ke dapur") : TEXT("Naik ke dapur");
		}
		return Soup.Leaf == FSoupSim::ELeaf::Outside ? FString(bDamar ? TEXT("Jangan sampai daunnya jatuh!") : TEXT("Damar dapat daun!"))
			: Soup.Leaf == FSoupSim::ELeaf::Inside ? FString(bDamar ? TEXT("Kirana lagi nangkap daunnya") : TEXT("Tangkap daunnya!"))
			: bDamar && Soup.Shakes == 0 ? FString(TEXT("Cari pohon jeruk: daunnya kembar"))
			: bDamar ? FString::Printf(TEXT("Kumpulkan daun jeruk (%d/%d)"), Soup.Leaves, FSoupSim::LeavesNeeded) : !Soup.IsSliced() ? FString(TEXT("Siapkan serehnya")) : FString::Printf(TEXT("Kumpulkan daun jeruk (%d/%d)"), Soup.Leaves, FSoupSim::LeavesNeeded);
	case FSoupSim::EStage::Pot:
		if (!Soup.IsCooking())
		{
			return bDamar ? TEXT("Tahan, Kirana lagi masukin bahan") : !Soup.IsSliced() ? TEXT("Siapkan serehnya") : TEXT("Masukkan bahannya ke panci");
		}
		return !bDamar ? TEXT("Masak supnya sampai matang") : TEXT("Masak supnya sampai matang");
	default:
		return FString();
	}
}

void FRdtStory::EnterBalloon()
{
	ListAge = 0.0;
	Say({TEXT("K?Dam, selimut di cerobong kok melembung?"),
		TEXT("D?Kok enteng, ya, rumahnya..."),
		TEXT("J!Uapnya nggak bisa keluar! Pegangan, Dam!"),
		TEXT("D?Kakiku nggak napak! Kiiir!"),
		TEXT("K+Hahaha! Kita terbang! Apinya biar aku!")});
}

void FRdtStory::TickBalloon(float DeltaTime)
{
	const UWorld* World = Game.GetWorld();
	FBalloonSim& Sky = House.Balloon;
	if (BeatTime > 1.0 && Once(TEXT("mengembang")))
	{
		RdtAsset::Play(World, TEXT("mengembang"), 0.9f);
	}
	if (BeatTime > 4.4 && !Sky.bFlying && !Sky.bLanded && House.bCarried)
	{
		Sky.Begin(House.Damar->GetActorLocation());
		if (House.bNight)
		{
			// Angin bawah membawa mereka menyeberangi jurang, balik ke atas kampung.
			UnveilVillage();
		}
		RdtAsset::Play(World, TEXT("menyusut"), 0.5f, 1.5f);
		ARdtPuffs::Dust(World, House.Damar->GetActorLocation() - FVector(0.0, 0.0, 90.0), FVector(50.0, 50.0, 6.0), 12, 16.0f, 90.0f);
	}
	// Di atas, kabutnya tinggal selapis tipis. Begitu mendarat semuanya sudah jernih.
	const double Length = FMath::Max(1.0, Sky.GetLength());
	// Pagi itu udaranya sudah bersih: dari atas, daun yang berputar harus kelihatan dari jauh.
	const double Thick = House.bNight ? 0.03 : 0.22;
	SetMist(FMath::FInterpConstantTo(FMath::Max(0.0, MistNow), Sky.bFlying ? Thick * FMath::Clamp(1.3 - Sky.Along / Length * 1.4, 0.0, 1.0) : Thick, double(DeltaTime), 0.3));

	const TArray<FBalloonSim::EEvent> Events = MoveTemp(Sky.Events);
	Sky.Events.Reset();
	for (const FBalloonSim::EEvent Event : Events)
	{
		switch (Event)
		{
		case FBalloonSim::EEvent::Ring:
			RdtAsset::Play(World, TEXT("angin_naik"), 0.8f, 0.95f + 0.03f * (Sky.Taken % 8));
			ARdtPuffs::Splash(World, Sky.GetSpot() + FVector(0.0, 0.0, 60.0), 40.0f, 10, 6.0f, 190.0f);
			if (Sky.Taken == 1 && Lines.Num() == 0)
			{
				Say({TEXT("D+Kir, daunnya muter ke atas! Kita keangkat!"), TEXT("J Itu angin naik. Tandanya macam-macam: daun, asap, burung yang muter.")});
			}
			else if (Sky.Rings.ContainsByPredicate([&Sky](const FBalloonSim::FRing& One) { return One.bTaken && One.Kind == ELift::Smoke; }) && Lines.Num() == 0 && Once(TEXT("asap balon")))
			{
				Say({TEXT("D+Asap juga ngangkat, Kir! Perih di mata, tapi naik!")});
			}
			break;
		case FBalloonSim::EEvent::CrowComes:
			RdtAsset::Vary(World, TEXT("gagak"), 3, 0.8f);
			if (Once(TEXT("gagak balon")))
			{
				Interrupt({TEXT("D?Itu gagak yang tadi! Selimutnya diincar!"), TEXT("K!Usir, Dam! Ada apa di tasmu?")});
			}
			break;
		case FBalloonSim::EEvent::CrowPecks:
			RdtAsset::Play(World, TEXT("kibas"), 0.7f, 0.8f);
			House.Jolt += FVector(3.0, -2.0, 0.0);
			RdtPad::Rumble(House.Damar.Get(), 0.4f, 0.2f);
			break;
		case FBalloonSim::EEvent::CrowLeaves:
			RdtAsset::Vary(World, TEXT("gagak"), 3, 0.7f, 0.2f, 1.15f);
			if (Sky.Kicks == 1 && Lines.Num() == 0)
			{
				Say({TEXT("D+Doyan jeruk dia! Oalah, lapar.")});
			}
			break;
		case FBalloonSim::EEvent::WindowOpens:
			RdtAsset::Play(World, TEXT("brak"), 0.6f, 1.2f);
			House.Jolt += FVector(2.0, 3.0, 0.0);
			RdtPad::Rumble(House.Kirana.Get(), 0.5f, 0.2f);
			if (Once(TEXT("jendela balon")))
			{
				Interrupt({TEXT("K?Jendelanya kebuka! Panasnya keluar semua!")});
			}
			break;
		case FBalloonSim::EEvent::Again:
			RdtAsset::Play(World, TEXT("kibas"), 0.9f, 0.6f);
			RdtAsset::Play(World, TEXT("derit"), 0.6f, 1.1f);
			if (Once(TEXT("muter balon")))
			{
				Interrupt({TEXT("J?Kurang tinggi! Muter sekali lagi!"), TEXT("D Oke. Yang naik-naik jangan sampai lewat."), TEXT("K Naik turunnya aku. Bilang aja, Dam!")});
			}
			else
			{
				Interrupt({TEXT("J Muter lagi. Sedikit lagi!"), TEXT("K!Fokus, Dam, fokus!")});
			}
			break;
		case FBalloonSim::EEvent::Climbed:
			RdtAsset::Play(World, TEXT("tuntas"), 0.35f, 1.1f);
			if (Sky.Leg == 1)
			{
				SayKeep({TEXT("D?Kir... itu kampung. Semalaman jalan, balik lagi ke sini."), TEXT("K+Dari atas kecil banget, ya. Lebih kecil dari kita."),
					TEXT("U!Mbak Kirana! Rumahnya terbang!"), TEXT("M!Pak Darto, kejar! Nanti jatuh!")});
			}
			else if (Sky.Leg == 2)
			{
				SayKeep({TEXT("D+Nah! Belok, Kir! Kita belok ke timur!"), TEXT("J Itu angin atas. Sekarang jangan sampai turun.")});
			}
			break;
		case FBalloonSim::EEvent::FlockComes:
		{
			RdtAsset::Play(World, TEXT("kibas"), 0.4f, 1.3f);
			// Kirana tidak bisa melihatnya. Damar memberi tahu di dua barisan pertama, sesudah itu urusan pemainnya.
			const FBalloonSim::FFlock* Next = Sky.Flocks.FindByPredicate([](const FBalloonSim::FFlock& One) { return One.bTold && !One.bPassed; });
			if (Next && Next->Up > 0.0 && Once(TEXT("bangau atas")))
			{
				Interrupt({TEXT("D!Bangau di atas kita! Turunin, Kir!")});
			}
			else if (Next && Next->Up < 0.0 && Once(TEXT("bangau bawah")))
			{
				Interrupt({TEXT("D!Bangau lewat di bawah! Naikin, Kir!")});
			}
			break;
		}
		case FBalloonSim::EEvent::FlockHits:
			RdtAsset::Play(World, TEXT("kibas"), 0.9f, 0.9f);
			Game.Harm(true);
			House.Jolt += FVector(4.0, 4.0, 0.0);
			RdtPad::Rumble(House.Damar.Get(), 0.7f, 0.35f);
			RdtPad::Rumble(House.Kirana.Get(), 0.5f, 0.25f);
			break;
		case FBalloonSim::EEvent::Chills:
			RdtAsset::Play(World, TEXT("menyusut"), 0.4f, 0.7f);
			if (Once(TEXT("awan balon")))
			{
				Interrupt({TEXT("K?Kok dingin? Apinya ngecil sendiri!"), TEXT("D Kita masuk awan. Kuhindari, kamu kipasin!")});
			}
			break;
		case FBalloonSim::EEvent::Scrapes:
			RdtAsset::Play(World, TEXT("brak"), 0.6f, 0.9f);
			Game.Harm(true);
			House.Jolt += FVector(6.0, 5.0, 0.0);
			RdtPad::Rumble(House.Damar.Get(), 0.9f, 0.4f);
			RdtPad::Rumble(House.Kirana.Get(), 0.7f, 0.3f);
			ARdtPuffs::Dust(World, Sky.GetSpot() - FVector(0.0, 0.0, 80.0), FVector(60.0, 60.0, 20.0), 14, 12.0f, 150.0f);
			if (Sky.Scrapes % 3 == 1)
			{
				Interrupt({TEXT("K!Apinya mati!"), TEXT("D!Kakiku nyangkut pucuk pohon! Nyalain, Kir!")});
			}
			break;
		case FBalloonSim::EEvent::Boils:
			RdtAsset::Play(World, TEXT("menyusut"), 0.7f, 0.8f);
			House.Quake = FMath::Max(House.Quake, 0.4);
			// Tutup pancinya terangkat: uap menyembur dan kuahnya tumpah ke arah Kirana.
			ARdtPuffs::Steam(World, House.Kirana->GetActorLocation() + House.Kirana->GetActorForwardVector() * 55.0 + FVector(0.0, 0.0, 20.0), 26, 34.0f);
			ARdtPuffs::Splash(World, House.Kirana->GetActorLocation() + House.Kirana->GetActorForwardVector() * 60.0, 22.0f, 14, 9.0f, 170.0f);
			Game.Harm(false, EHurt::Heat);
			if (Once(TEXT("panci meluap")))
			{
				Interrupt({TEXT("K!Pancinya meluap! Panas!"), TEXT("D!Apinya kegedean! Pelan-pelan, Kir!")});
			}
			break;
		case FBalloonSim::EEvent::Tangles:
			RdtAsset::Play(World, TEXT("jepret"), 0.8f, 1.3f);
			RdtAsset::Play(World, TEXT("kaget_damar"), 0.6f);
			House.Jolt += FVector(4.0, 5.0, 0.0);
			RdtPad::Rumble(House.Damar.Get(), 0.7f, 0.3f);
			RdtPad::Rumble(House.Kirana.Get(), 0.6f, 0.25f);
			if (Once(TEXT("nyangkut layangan")))
			{
				Interrupt({TEXT("D!Kakiku kejerat tali! Putus!"), TEXT("K!Besok kita ganti layangannya!")});
			}
			break;
		case FBalloonSim::EEvent::Lands:
			RdtAsset::Play(World, TEXT("brak"), 0.5f, 0.8f);
			RdtPad::Rumble(House.Damar.Get(), 0.7f, 0.3f);
			House.Jolt += FVector(4.0, 3.0, 0.0);
			ARdtPuffs::Dust(World, House.Damar->GetActorLocation() - FVector(0.0, 0.0, 90.0), FVector(60.0, 60.0, 8.0), 16, 18.0f, 120.0f);
			break;
		}
	}
	if (Sky.bFlying && Sky.Along > 3000.0 && Sky.Leg == 0 && Lines.Num() == 0 && Once(TEXT("arah balon")))
	{
		SayKeep({TEXT("K?Kok malah ke barat? Pohonnya kan di timur!"), TEXT("J Angin bawah maunya ke situ. Yang ke timur ada di atas. Naik dulu.")});
	}
	if (Sky.bFlying && Sky.Leg == 2 && Sky.Along > Sky.Legs[2].Start + 1900.0 && Lines.Num() == 0 && Once(TEXT("ngobrol di atas")))
	{
		SayKeep({TEXT("D~Kir. Waktu di rumah sakit, Nenek minta sup ini."), TEXT("D~Besok kubikinin, kubilang."),
			TEXT("K~...Nanti kita taruh semangkuk di teras, ya. Buat dia."), TEXT("D~Iya. Yang nggak asin.")});
	}
	if (Sky.bFlying && !Sky.IsClimbing() && Once(TEXT("turun")))
	{
		Interrupt({TEXT("D?Kir, lihat bawah! Itu Oyen! Di gerbang, sendirian!"),
			TEXT("K?Ya ampun, nomor empat! Kita ninggalin dia!"),
			TEXT("D Belok, Kir, belok! Jemput dulu!"),
			TEXT("J Awas tali layangan! Anak-anak ngiketnya semalaman!")});
	}
	if (Sky.bLanded)
	{
		LandedTime += DeltaTime;
		SetMist(FMath::FInterpConstantTo(FMath::Max(0.0, MistNow), 0.0, double(DeltaTime), 0.5));
		if (LandedTime > 1.4 && Lines.Num() == 0)
		{
			SetMist(0.0);
			Enter(EStoryBeat::Kecil);
		}
	}
}

FString FRdtStory::GetBalloonObjective(bool bDamar) const
{
	const FBalloonSim& Sky = House.Balloon;
	if (!Sky.bFlying)
	{
		return FString();
	}
	if (bDamar)
	{
		if (Sky.CanKick() || !Sky.IsClimbing())
		{
			return Sky.CanKick() ? TEXT("Usir gagaknya!") : Sky.IsKiteNear() ? TEXT("Selip di antara tali layangan") : TEXT("Jemput Oyen");
		}
		const FBalloonSim::FLeg& Leg = Sky.Legs[Sky.Leg];
		return Sky.IsFlockNear() ? FString(TEXT("Bangau lewat! Kasih tahu Kirana")) : FString::Printf(TEXT("Cari angin naik (%d/%d)"), FMath::Min(Leg.Taken, Leg.Need), Leg.Need);
	}
	return Sky.bOpen[0] || Sky.bOpen[1] ? TEXT("Panasnya bocor!") : Sky.bCold || Sky.Heat < 0.12 ? TEXT("Apinya hampir padam!") : Sky.Heat > 0.85 ? TEXT("Awas, kepanasan!") : TEXT("Jaga rumahnya tetap terbang");
}
