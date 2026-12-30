// Cerita bagian Titipan Tetangga: rumahnya tidak mau berangkat sebelum tiga barang pinjaman pulang, dan Damar tahu siapa saja yang selama ini menemaninya.
#include "HouseCarried.h"
#include "RdtFolk.h"
#include "RdtCharacters.h"
#include "RdtGameMode.h"
#include "RdtPuffs.h"
#include "RdtScene.h"
#include "RdtSound.h"
#include "RdtStory.h"
#include "RdtTitip.h"

namespace
{
	FVector Inside(double X, double Y, double Z) { return UHouseStateSubsystem::InteriorOrigin + FVector(X, Y, Z); }

	FRdtShot Film(double Length, const FRdtMove& Camera, std::initializer_list<const TCHAR*> Lines = {})
	{
		FRdtShot Shot;
		Shot.Length = Length;
		Shot.Camera = Camera;
		Shot.Lines = Lines;
		return Shot;
	}

	/** Kirana hanya boleh dipindahkan kalau ia tidak sedang berdiri di papan jemuran. */
	void Stage(AKiranaCharacter* Kirana, const FVector& Spot, double Yaw)
	{
		if (Kirana && Kirana->GetPerch() <= 0.0)
		{
			FRdtScene::Place(Kirana, Spot, Yaw);
		}
	}
}

void FRdtStory::EnterTitip()
{
	// Kerannya ditutup: kincirnya sudah berputar sendiri, dan dapurnya harus kering.
	const double Wheel = House.Water.Wheel;
	House.Water = FWaterSim();
	House.Water.Wheel = Wheel;
	TitipWait = 0.0;
}

void FRdtStory::TickTitip(float DeltaTime)
{
	FTitipSim& Sim = House.Titip;
	ARdtTitip* Titip = ARdtTitip::Find(Game.GetWorld());
	if (!Titip)
	{
		Enter(EStoryBeat::Sup);
		return;
	}
	if (Once(TEXT("rak titipan")))
	{
		Hush();
		House.bNight ? PlayArrival() : PlayRack();
		return;
	}
	const TArray<ETitipEvent> News = MoveTemp(Sim.Events);
	Sim.Events.Reset();
	for (const ETitipEvent Event : News)
	{
		HearTitip(Event);
	}
	const FVector Here = House.Damar->GetActorLocation(), Feet = Here - FVector(0.0, 0.0, 96.0);
	if (Sim.Where == ETitip::Home && !Sim.bDone)
	{
		if (Sim.Age > 0.9)
		{
			// Yang punya barang sudah di depan mata: sapaan dari jauh tidak perlu disusulkan.
			ReleaseKept();
			Hush();
			Sim.Now == FTitipSim::Rantang ? PlayLetter() : Sim.Now == FTitipSim::Kentongan ? PlayRoster() : PlayPromise();
		}
		return;
	}
	if (Sim.bDone)
	{
		if (Once(TEXT("pamit")))
		{
			Hush();
			House.bNight ? PlayFlood() : PlayFarewell();
		}
		return;
	}

	const bool bFree = Lines.Num() == 0;
	if (Sim.Where == ETitip::Sky && Titip->LastBank >= RdtTitip::Banks - 1 && House.Damar->IsOnGround() && Feet.X > RdtTitip::BankSpots[RdtTitip::Banks - 1].X0 - 10.0)
	{
		Sim.GiveKite();
		return;
	}
	if (bFree && Sim.bGate && Here.X < -900.0 && Once(TEXT("masuk kampung")))
	{
		Say({TEXT("D Udah lama aku nggak lewat sini."), TEXT("K?Rumahmu kan di sini, Dam."), TEXT("D Ya lewat. Nunduk, ngebut, masuk rumah.")});
	}
	// Tidak ada tetangga yang membiarkan rumah sekecil itu lewat tanpa bertanya.
	const bool bIdle = House.Damar->IsOnGround() && !Sim.bMoving && Sim.Where <= ETitip::Plank;
	if (bIdle && Sim.Now == FTitipSim::Rantang && Here.Y > 560.0 && FVector2D::Distance(FVector2D(Here), RdtTitip::Homes[0].Stand) < 300.0 && Once(TEXT("bu minah")))
	{
		Hush();
		PlayNeighbor();
		return;
	}
	if (bIdle && Sim.Now == FTitipSim::Kentongan && FVector2D::Distance(FVector2D(Here), RdtTitip::Homes[1].Stand) < 300.0 && !Knows(TEXT("pak darto")) && Once(TEXT("jaga malam")))
	{
		Hush();
		PlayGuard();
		return;
	}
	// Tidak menunggu obrolan lain selesai: pemain yang cepat dulu tidak pernah berkenalan dengan Ucup.
	if (Sim.Now == FTitipSim::Layangan && Here.Y < -560.0 && Here.X < -1100.0 && Once(TEXT("sawah")))
	{
		SayKeep({TEXT("U?Mas Damar! Itu beli rumah-rumahan di mana?"), TEXT("D Ini rumah beneran, Cup!"), TEXT("U!Bohong!"), TEXT("D Jalannya cuma pematang ini. Selebar kakiku."), TEXT("K+Anginnya kencang di sini! Pas!")});
	}
	// Jurang lumpur pertama yang tidak mungkin dilompati sendiri. Ia mencoba dulu, atau diam cukup lama, baru kata itu keluar.
	if (Sim.Where == ETitip::Sky && Titip->LastBank == 2 && House.Damar->IsOnGround() && Sim.Mud < 0.0 && Feet.X > RdtTitip::BankSpots[2].X0)
	{
		TitipWait += DeltaTime;
		if (TitipWait > 0.7 && Titip->Boosts == 0 && Once(TEXT("minta tolong")))
		{
			Interrupt({TEXT("D Kejauhan ini. Nggak bakal nyampe."), TEXT("D ...Kir. Tarikin, dong."), TEXT("K?Apa? Nggak kedengaran."), TEXT("D Tolong, Kirana."),
				TEXT("K+Nah. Siap, benangnya udah kupegang!")});
		}
	}
}

void FRdtStory::HearTitip(ETitipEvent Event)
{
	const FTitipSim& Sim = House.Titip;
	const ARdtTitip* Titip = ARdtTitip::Find(Game.GetWorld());
	switch (Event)
	{
	case ETitipEvent::Taken:
		if (Sim.Now == FTitipSim::Rantang && Once(TEXT("ambil rantang")))
		{
			Interrupt({TEXT("K Berat. Ada tulisannya, Bu Minah."), TEXT("D Warungnya di seberang jalan. Kubawa ke sana.")});
		}
		else if (Sim.Now == FTitipSim::Kentongan && Once(TEXT("ambil kentongan")))
		{
			Interrupt({TEXT("K Ini bulat, gampang gelinding. Miringnya dikit aja, ya."), TEXT("D Siap.")});
		}
		else if (Sim.Now == FTitipSim::Layangan && Once(TEXT("ambil layangan")))
		{
			Interrupt({TEXT("K Ini punya Ucup. Dulu dia nitip ke aku."), TEXT("D Dia tiap sore di sawah. Lewat jalan kiri.")});
		}
		break;
	case ETitipEvent::PlankOut:
		if (Once(TEXT("papan jemuran")))
		{
			Interrupt({TEXT("K+Papan jemuran Nenek! Bisa jadi perosotan."), TEXT("D?Jadi barangnya diluncurin lewat jendela? ...Ya udah.")});
		}
		break;
	case ETitipEvent::Placed:
		if (Once(TEXT("ditaruh di papan")))
		{
			Interrupt({TEXT("K Kutahan dulu. Kamu yang miringin."), TEXT("D Jangan dilepas dulu. Jangan dilepas.")});
		}
		break;
	case ETitipEvent::Topples:
		if (Once(TEXT("hampir tumpah")))
		{
			Interrupt({TEXT("K!Eh, eh! Mau tumpah!"), TEXT("D Maaf, maaf. Kukurangin.")});
		}
		break;
	case ETitipEvent::Misses:
		++Dropped;
		if (Dropped == 3)
		{
			// Jatuh berkali-kali ada bekasnya, dan yang punya menyadarinya.
			Say({TEXT("K~Dam, penyok dikit. Dikit banget."), TEXT("D~Pas dibalikin, kamu yang ngomong.")});
		}
		if (Dropped == 6)
		{
			Say({TEXT("M?Itu bunyi apa jatuh terus dari tadi?"), TEXT("D+Bukan apa-apa, Bu!"), TEXT("K~Apa-apa, Bu.")});
		}
		if (Once(TEXT("meleset")))
		{
			Interrupt({TEXT("D?Lho, jatuh kok balik lagi ke papan?"), TEXT("J Belum sampai ke yang punya. Rumahnya belum rela.")});
		}
		break;
	case ETitipEvent::KiteUp:
		if (Once(TEXT("layangan naik")))
		{
			Interrupt({TEXT("K+Dam! Aku di luar! Di ujung papan!"), TEXT("D!Pegangan yang bener!"), TEXT("K+Rumahnya ikut ketarik! Kencang banget!"), TEXT("U+Itu layanganku! Itu layanganku!")});
		}
		break;
	case ETitipEvent::Stalls:
		if (Once(TEXT("layangan nukik")))
		{
			Interrupt({TEXT("K!Yah, nukik!"), TEXT("J Anginnya memang iseng di sini.")});
		}
		break;
	case ETitipEvent::Weak:
		if (Once(TEXT("benang kendur")))
		{
			Interrupt({TEXT("K Benangnya kendur. Nggak ada tenaganya.")});
		}
		break;
	case ETitipEvent::Tugs:
		if (Sim.Mud >= 0.0 && Once(TEXT("ditarik dari lumpur")))
		{
			Interrupt({TEXT("K+Hhngg! Dapat ikan lele, satu!"), TEXT("D!Itu aku!"), TEXT("U+Hahaha! Mas Damar jadi lele!")});
		}
		break;
	case ETitipEvent::Boosts:
		if (Titip && Titip->Boosts >= 2 && Once(TEXT("ditarik lagi")))
		{
			Interrupt({TEXT("D+Lagi! Lagi! Enak banget!"), TEXT("K+Bayar! Sekali tarik seribu!")});
		}
		else if (Once(TEXT("ditarik layangan")))
		{
			Interrupt({TEXT("D+Aku terbaaang!"), TEXT("K+Hahaha! Ringan juga ternyata kamu!"), TEXT("U+Wih, Mas Damar terbang!")});
		}
		break;
	default:
		break;
	}
}

void FRdtStory::PlayRack()
{
	ADamarCharacter* Damar = House.Damar.Get();
	AKiranaCharacter* Kirana = House.Kirana.Get();
	SceneSong = 0.35f;
	TArray<FRdtShot> Shots;
	// Damar melangkah ke gerbang bukit, dan rumahnya mengerem.
	FRdtShot Stop = Film(4.4, {FVector(2700.0, 46.0, 170.0), FVector(2620.0, 40.0, 185.0), FVector(2215.0, 0.0, 140.0), FVector(2215.0, 0.0, 152.0), 48.0f, 44.0f},
		{TEXT("D?Lho. Rumahnya kok narik ke belakang?")});
	Stop.Begin = [Damar] { FRdtScene::Place(Damar, FVector(2120.0, 0.0, 0.0), 0.0); };
	Stop.Act = [this, Damar, Pulled = MakeShared<int32>(0)](double Time)
	{
		if (Time < 100.0)
		{
			FRdtScene::Walk(Damar, FVector(2222.0, 0.0, 0.0), 0.5);
		}
		// Tiga tarikan, makin keras.
		const int32 Want = FMath::Min(3, FMath::FloorToInt32((Time - 0.3) / 0.75));
		if (Time < 100.0 && Want > *Pulled)
		{
			*Pulled = Want;
			House.Jolt += FVector(0.0, -7.0 - 3.0 * Want, 0.0);
			RdtAsset::Vary(Game.GetWorld(), TEXT("derit_halus"), 3, 0.9f, 0.0f, 0.72f);
			Damar->LaunchCharacter(FVector(-90.0, 0.0, 0.0), true, false);
		}
	};
	Shots.Add(MoveTemp(Stop));
	FRdtShot Knocks = Film(4.2, {Inside(-250.0, -70.0, 165.0), Inside(-290.0, -45.0, 150.0), Inside(-560.0, 70.0, 70.0), Inside(-575.0, 80.0, 62.0), 58.0f, 48.0f},
		{TEXT("K Dam, rak di ruang tamu bunyi. Tok, tok, tok."), TEXT("J Rak titipan. Isinya barang orang yang belum dibalikin.")});
	Knocks.Share = 0.0;
	Knocks.Begin = [Kirana]
	{
		Stage(Kirana, Inside(-440.0, 8.0, 0.0), 150.0);
		Kirana->Watch = Inside(-580.0, 88.0, 62.0);
	};
	Shots.Add(MoveTemp(Knocks));
	FRdtShot Close = Film(6.4, {Inside(-478.0, 40.0, 92.0), Inside(-486.0, 98.0, 98.0), Inside(-580.0, 84.0, 60.0), Inside(-582.0, 90.0, 78.0), 50.0f, 46.0f},
		{TEXT("K Rantang Bu Minah. Kentongan pos ronda. Layangan Ucup..."),
		TEXT("K+Nomor dua! Balikin yang dipinjam!")});
	Close.Share = 0.0;
	Close.Begin = [Kirana] { Stage(Kirana, Inside(-420.0, -40.0, 0.0), 140.0); };
	Shots.Add(MoveTemp(Close));
	// Menoleh ke barat: pintu pagarnya, warung, pos ronda, lalu sawahnya. Pemain tahu ke mana sebelum berangkat.
	FRdtShot Way = Film(7.0, {FVector(700.0, -120.0, 420.0), FVector(-330.0, -30.0, 470.0), FVector(-900.0, 0.0, 60.0), FVector(-1400.0, -60.0, 40.0), 52.0f, 62.0f},
		{TEXT("D Bu Minah yang punya warung. Ucup bocah sebelah. Semuanya di luar pagar barat."), TEXT("K+Ya udah, sekalian pamit."), TEXT("D Terus nanti kujawab apa kalau ditanya? Rumahnya segini."), TEXT("K Ya apa adanya."), TEXT("D Apa adanya itu yang susah.")});
	Way.Begin = [Damar] { FRdtScene::Place(Damar, FVector(2130.0, 0.0, 0.0), 180.0); };
	Shots.Add(MoveTemp(Way));
	Game.PlayScene(TEXT("rak_titipan"), MoveTemp(Shots), [this, Kirana]
	{
		Kirana->Watch.Reset();
		Say({TEXT("K Rantangnya duluan, deh. Bunyi terus dari tadi.")});
	});
}

const TArray<const TCHAR*>* FRdtStory::FindChat(bool bDamar, int32& Index) const
{
	if (bDamar && House.bPeeking)
	{
		// Mukanya sedang di jendela rumahnya sendiri. Mengobrol dengan tetangganya nanti.
		return nullptr;
	}
	/** Bahan obrolan tiap warga, dari yang pertama ditanyakan. From dan To: barang keberapa yang sedang diantar. */
	struct FChat
	{
		TCHAR Who;
		int32 From, To;
		TArray<const TCHAR*> Texts;
	};
	static const TArray<FChat> Chats = {
		{TEXT('M'), 0, 0, {TEXT("D Bu, maaf ya, jarang mampir."), TEXT("M Halah. Tiap lewat kamu nunduk terus. Kupikir nyari uang jatuh.")}},
		{TEXT('M'), 0, 2, {TEXT("K Bu Minah, lodehnya masih pakai petai?"), TEXT("M+Masih! Kamu dulu mindahin petainya ke piring Damar."), TEXT("D?Oh, itu kamu?!"), TEXT("K Kirain kamu suka.")}},
		{TEXT('M'), 1, 2, {TEXT("M Dam. Jadi dijual, rumahnya?"), TEXT("D~...Belum tahu, Bu."), TEXT("M Ya sudah. Kalau mau cerita, warungku buka sampai isya.")}},
		{TEXT('M'), 0, 2, {TEXT("M Rumah segitu, nyapunya enak, ya. Sekali sentil beres."), TEXT("K!Aku yang di dalam, Bu!")}},
		{TEXT('R'), 1, 1, {TEXT("D Tiap malam keliling, nggak ngantuk, Pak?"), TEXT("R Ngantuk. Makanya tidurnya siang. Sore juga. Barusan.")}},
		{TEXT('R'), 1, 2, {TEXT("K Pak Darto masih nyatat semua kejadian?"), TEXT("R Semua. Genteng pos bolong. Pelakunya Kirana, umur delapan, pakai mangga."), TEXT("K?Itu masih dicatat?!"), TEXT("D+Hahaha! Sampai sekarang!")}},
		{TEXT('R'), 2, 2, {TEXT("R Kalau rumahnya sudah gede lagi, lapor, ya."), TEXT("D Lapornya gimana, Pak?"), TEXT("R Ya kelihatan, sih. Tapi lapor saja.")}},
		{TEXT('R'), 2, 2, {TEXT("R Saya jaga rumah orang tiga tahun. Baru sekarang rumahnya yang lewat depan saya."), TEXT("D Sama, Pak. Saya juga baru kali ini nenteng rumah.")}}};
	const FTitipSim& Sim = House.Titip;
	if (House.Beat != EStoryBeat::Titipan || House.bScene || Lines.Num() > 0 || Sim.bDone || Sim.bMoving || Sim.Where > ETitip::Plank || !House.Damar.IsValid() || !House.Damar->IsOnGround())
	{
		return nullptr;
	}
	// Kirana ikut memanggil dari jendela ruang tamu.
	if (!bDamar && FVector::Dist2D(House.GetKiranaFeet(), FVector(-290.0, 205.0, 0.0)) > 105.0)
	{
		return nullptr;
	}
	const FVector Here = House.Damar->GetActorLocation();
	for (Index = 0; Index < Chats.Num(); ++Index)
	{
		const FChat& One = Chats[Index];
		const ARdtFolk* Folk = !Chatted.Contains(Index) && Sim.Now >= One.From && Sim.Now <= One.To ? ARdtFolk::Find(Game.GetWorld(), One.Who) : nullptr;
		if (Folk && FVector::Dist2D(Here, Folk->Wish.Spot) < 420.0 && Done.Contains(One.Who == TEXT('M') ? TEXT("bu minah") : TEXT("pak darto")))
		{
			return &One.Texts;
		}
	}
	return nullptr;
}

void FRdtStory::PlayNeighbor()
{
	ADamarCharacter* Damar = House.Damar.Get();
	AKiranaCharacter* Kirana = House.Kirana.Get();
	ARdtFolk* Minah = ARdtFolk::Find(Game.GetWorld(), TEXT('M'));
	const FVector Her = Minah->Wish.Spot, Way = FRotator(0.0, RdtTitip::WarungYaw, 0.0).Vector(), Side = FVector::UpVector ^ Way;
	// Persis tempat rantangnya nanti sampai ke bangku.
	const FVector Stand(RdtTitip::Homes[0].Stand, 0.0);
	SceneSong = 0.5f;
	TArray<FRdtShot> Shots;
	// Ia menyapa sambil mengaduk, baru melihat apa yang ditenteng Damar.
	FRdtShot Sees = Film(4.0, {Her + Way * 172.0 + Side * 42.0 + FVector(0.0, 0.0, 132.0), Her + Way * 148.0 + Side * 32.0 + FVector(0.0, 0.0, 130.0), Her + FVector(0.0, 0.0, 121.0), Her + FVector(0.0, 0.0, 124.0), 56.0f, 50.0f},
		{TEXT("M+Eh, Damar! Tumben ke... e copot, copot!"), TEXT("M?Rumahnya kok ditenteng?!")});
	Sees.Begin = [Damar, Stand, Her]
	{
		FRdtScene::Place(Damar, Stand, 95.0);
		Damar->Watch = Her + FVector(0.0, 0.0, 130.0);
	};
	Sees.Act = [this, Minah](double)
	{
		FFolkWish Now = Minah->Wish;
		const bool bShock = GetLine() && (GetLine()->Mood == ERdtMood::Surprised || Letters > 24.0);
		Now.Pose = bShock ? EFolkPose::Shock : EFolkPose::Wave;
		Now.Look = bShock ? House.House->GetActorLocation() : House.Damar->GetActorLocation() + FVector(0.0, 0.0, 44.0);
		Minah->Stage = Now;
	};
	Shots.Add(MoveTemp(Sees));
	Shots.Add(Film(3.0, {FVector(-640.0, 905.0, 150.0), FVector(-655.0, 890.0, 156.0), Stand + FVector(0.0, 0.0, 142.0), Stand + FVector(0.0, 0.0, 146.0), 48.0f, 42.0f},
		{TEXT("D Ceritanya panjang, Bu."), TEXT("M Tadi pagi masih gede, lho.")}));
	FRdtShot Inner = PeekShot(TEXT('M'), {TEXT("K Sore, Bu Minah!"), TEXT("M?Astaga, jendelanya bisa ngomong!"), TEXT("M+Kirana? Walah, kok jadi seimut ini! Udah makan belum?"), TEXT("K?Bu, jangan dicolek! Goyang semua!")}, TEXT("K?Bu, jangan"));
	Shots.Add(MoveTemp(Inner));
	FRdtShot Knows = Film(4.0, {Her + Way * 160.0 - Side * 44.0 + FVector(0.0, 0.0, 132.0), Her + Way * 138.0 - Side * 34.0 + FVector(0.0, 0.0, 131.0), Her + FVector(0.0, 0.0, 123.0), Her + FVector(0.0, 0.0, 126.0), 54.0f, 49.0f},
		{TEXT("M Oh. Kalian berantem, ya."), TEXT("D?Kok tahu?"), TEXT("M Dulu kakek nenekmu ribut soal garam, rumahnya tinggal segede kandang ayam."), TEXT("M Semalaman kutungguin. Takut keinjek kambing.")});
	Knows.Act = [this, Minah](double)
	{
		FFolkWish Now = Minah->Wish;
		Now.Pose = EFolkPose::Rest;
		Now.Look = House.Damar->GetActorLocation() + FVector(0.0, 0.0, 44.0);
		Minah->Stage = Now;
	};
	Shots.Add(MoveTemp(Knows));
	Game.PlayScene(TEXT("bu_minah"), MoveTemp(Shots), [this, Damar, Kirana]
	{
		Damar->Watch.Reset();
		Kirana->Watch.Reset();
		Say({TEXT("D Ini mau balikin rantang, Bu. Sebentar, ya."), TEXT("M?Rantang yang mana? Yang tiga tahun lalu?!")});
	});
}

void FRdtStory::PlayGuard()
{
	ADamarCharacter* Damar = House.Damar.Get();
	AKiranaCharacter* Kirana = House.Kirana.Get();
	ARdtFolk* Darto = ARdtFolk::Find(Game.GetWorld(), TEXT('R'));
	const FVector Him = Darto->Wish.Spot, Way = FRotator(0.0, 66.0, 0.0).Vector(), Side = FVector::UpVector ^ Way;
	const FVector Stand = Him + Way * 175.0 - Side * 66.0;
	SceneSong = 0.5f;
	TArray<FRdtShot> Shots;
	auto Act = [this, Darto](EFolkPose Pose, bool bHouse)
	{
		FFolkWish Now = Darto->Wish;
		Now.Pose = Pose;
		Now.Yaw = 60.0;
		Now.Look.Reset();
		if (Pose != EFolkPose::Sleep)
		{
			Now.Look = bHouse ? House.House->GetActorLocation() : House.Damar->GetActorLocation() + FVector(0.0, 0.0, 44.0);
		}
		Darto->Stage = Now;
	};
	FRdtShot Nap = Film(4.0, {Him + Way * 240.0 + Side * 90.0 + FVector(0.0, 0.0, 140.0), Him + Way * 195.0 + Side * 66.0 + FVector(0.0, 0.0, 140.0), Him + FVector(0.0, 0.0, 112.0), Him + FVector(0.0, 0.0, 122.0), 48.0f, 42.0f},
		{TEXT("K?Itu Pak Darto? Tidur sambil berdiri?"), TEXT("D Namanya juga jaga malam."), TEXT("R!Berhenti! Jangan gerak!")});
	Nap.Begin = [Damar, Stand, Him]
	{
		FRdtScene::Place(Damar, Stand, (Him - Stand).Rotation().Yaw);
		Damar->Watch = Him + FVector(0.0, 0.0, 130.0);
	};
	Nap.Act = [this, Act, bWoke = MakeShared<bool>(false)](double)
	{
		const bool bUp = *bWoke || (GetLine() && GetLine()->Who == TEXT('R'));
		if (bUp && !*bWoke)
		{
			*bWoke = true;
			Done.Add(TEXT("pak darto"));
			House.Jolt += FVector(0.0, 5.0, 7.0);
		}
		Act(bUp ? EFolkPose::Shock : EFolkPose::Sleep, true);
	};
	Shots.Add(MoveTemp(Nap));
	FRdtShot Thief = Film(4.0, {Him + Way * 90.0 + Side * 190.0 + FVector(0.0, 0.0, 165.0), Him + Way * 90.0 + Side * 165.0 + FVector(0.0, 0.0, 160.0), Him + Way * 85.0 + FVector(0.0, 0.0, 118.0), Him + Way * 85.0 + FVector(0.0, 0.0, 122.0), 66.0f, 62.0f},
		{TEXT("R!Rumah orang mau dibawa ke mana?!"), TEXT("D?Rumah saya sendiri, Pak."), TEXT("R!Semua maling ngomongnya begitu!")});
	Thief.Act = [Act](double) { Act(EFolkPose::Point, true); };
	Shots.Add(MoveTemp(Thief));
	Shots.Add(PeekShot(TEXT('R'), {TEXT("K!Pak Darto, ini Kirana! Aku di dalam!"), TEXT("R?Lho. Sekalian nyulik?")}, nullptr));
	FRdtShot Notes = Film(4.0, {Him + Way * 200.0 + Side * 60.0 + FVector(0.0, 0.0, 145.0), Him + Way * 168.0 + Side * 46.0 + FVector(0.0, 0.0, 142.0), Him + FVector(0.0, 0.0, 116.0), Him + FVector(0.0, 0.0, 122.0), 46.0f, 42.0f},
		{TEXT("R Saya catat dulu. Kehilangan, satu rumah."), TEXT("R Ditemukan, satu rumah. Lebih kecil."), TEXT("D Kait di posnya kosong, Pak?"), TEXT("R Nah, itu juga hilang. Kentongan. Tiga tahun!"), TEXT("K~Dam. Itu kan yang di rak kita.")});
	Notes.Act = [this, Act](double) { Act(GetLine() && GetLine()->Raw.StartsWith(TEXT("R Nah")) ? EFolkPose::Rest : EFolkPose::Write, false); };
	Shots.Add(MoveTemp(Notes));
	Game.PlayScene(TEXT("pak_darto"), MoveTemp(Shots), [this, Damar, Kirana]
	{
		Damar->Watch.Reset();
		Kirana->Watch.Reset();
		Done.Add(TEXT("pak darto"));
	});
}

FRdtShot FRdtStory::PeekShot(TCHAR Who, const TArray<const TCHAR*>& Texts, const TCHAR* Poke)
{
	// Dari dalam, wajah tetangga yang mendekat memenuhi jendela.
	AKiranaCharacter* Kirana = House.Kirana.Get();
	ARdtFolk* Folk = ARdtFolk::Find(Game.GetWorld(), Who);
	FRdtShot Peek = Film(4.0, {Inside(-262.0, -196.0, 152.0), Inside(-270.0, -150.0, 150.0), Inside(-290.0, 262.0, 158.0), Inside(-290.0, 262.0, 164.0), 62.0f, 58.0f});
	Peek.Lines = Texts;
	Peek.Share = 0.0;
	Peek.Begin = [Kirana]
	{
		Stage(Kirana, Inside(-352.0, 92.0, 0.0), 62.0);
		Kirana->Watch = Inside(-290.0, 330.0, 165.0);
	};
	Peek.Act = [this, Folk, Poke, bPoked = MakeShared<bool>(false)](double Time)
	{
		const double Size = Folk->GetWho() == TEXT('U') ? 0.86 : 1.0;
		// Datang dari jauh, berhenti begitu hidungnya hampir menempel di kaca. Di jarak ini tiap matanya mengisi satu jendela.
		const double Near = FMath::SmoothStep(0.0, 1.9, Time), Away = FMath::Lerp(150.0, 19.0 * Size, Near) + 1.2 * FMath::Sin(Time * 1.1);
		FFolkWish Now = ARdtTitip::AtWindow(House, Away, Size);
		Now.Pose = Time < 1.0 ? EFolkPose::Cheeks : EFolkPose::Rest;
		Folk->Stage = Now;
		if (Poke && !*bPoked && GetLine() && GetLine()->Raw.StartsWith(Poke))
		{
			*bPoked = true;
			House.Jolt += FVector(4.0, -13.0, 8.0);
			RdtAsset::Vary(Game.GetWorld(), TEXT("derit_halus"), 3, 0.9f, 0.0f, 0.9f);
		}
	};
	return Peek;
}

void FRdtStory::PlayLetter()
{
	ADamarCharacter* Damar = House.Damar.Get();
	ARdtTitip* Titip = ARdtTitip::Find(Game.GetWorld());
	ARdtFolk* Minah = ARdtFolk::Find(Game.GetWorld(), TEXT('M'));
	const FVector Thing = Titip->GetHome(FTitipSim::Rantang), Note = Titip->GetLetter() + FVector(0.0, 0.0, 14.0), Her = Minah->Wish.Spot;
	const FVector Out = FRotator(0.0, RdtTitip::WarungYaw - 22.0, 0.0).Vector(), Way = FRotator(0.0, RdtTitip::WarungYaw, 0.0).Vector(), Side = FVector::UpVector ^ Way;
	SceneSong = 0.5f;
	TArray<FRdtShot> Shots;
	FRdtShot Big = Film(3.6, {FVector(-560.0, 760.0, 190.0), FVector(-585.0, 790.0, 165.0), Thing + FVector(-20.0, 20.0, 46.0), Thing + FVector(-14.0, 20.0, 40.0), 58.0f, 50.0f},
		{TEXT("M+Rantangku! Eh, balik gede dia!")});
	Big.Begin = [this, Damar, Titip, Thing]
	{
		Titip->Cheer = 1.0;
		RdtAsset::Play(Game.GetWorld(), TEXT("tepuk"), 0.4f);
		FRdtScene::Place(Damar, FVector(RdtTitip::Homes[0].Stand, 0.0), 80.0);
		Damar->Watch = Thing;
	};
	Shots.Add(MoveTemp(Big));
	FRdtShot Letter = Film(5.5, {Note + Out * 92.0 + FVector(0.0, 0.0, 26.0), Note + Out * 74.0 + FVector(0.0, 0.0, 20.0), Note, Note, 40.0f, 38.0f},
		{TEXT("D?Ada suratnya. Buat aku?"), TEXT("M Dam, rantangnya nanti aja, besok kuisi lagi. Lodehnya jangan didiemin, basi."), TEXT("M?Lho, itu suratku yang dulu! Nggak pernah kebaca, ya?")});
	Letter.Begin = [Titip] { RdtAsset::Play(Titip, TEXT("ui_buka"), 0.6f); };
	Shots.Add(MoveTemp(Letter));
	FRdtShot Him = Film(5.0, {FVector(-640.0, 915.0, 150.0), FVector(-655.0, 900.0, 158.0), FVector(-757.0, 822.0, 138.0), FVector(-757.0, 822.0, 140.0), 48.0f, 42.0f},
		{TEXT("D~Yang tiap pagi di depan pintu... kukira itu dari Nenek."), TEXT("M Nenekmu waktu itu udah nggak kuat berdiri, Dam. Ya aku yang nyantolin.")});
	Him.Begin = [Damar, Her] { Damar->Watch = Her + FVector(0.0, 0.0, 130.0); };
	Shots.Add(MoveTemp(Him));
	FRdtShot Ask = Film(4.0, {Her + Way * 162.0 + Side * 40.0 + FVector(0.0, 0.0, 132.0), Her + Way * 138.0 + Side * 30.0 + FVector(0.0, 0.0, 131.0), Her + FVector(0.0, 0.0, 122.0), Her + FVector(0.0, 0.0, 126.0), 54.0f, 48.0f},
		{TEXT("D~...Enak, Bu. Lodehnya."), TEXT("M+Keasinan, kan? Ngaku aja."), TEXT("M Besok mau kumasakin apa? Eh... besok masih di sini, kan? Katanya rumahnya mau dijual."), TEXT("D ...Kentongannya dulu ya, Bu.")});
	Ask.Act = [this, Minah](double)
	{
		FFolkWish Now = Minah->Wish;
		Now.Pose = EFolkPose::Rest;
		Now.Look = House.Damar->GetActorLocation() + FVector(0.0, 0.0, 44.0);
		Minah->Stage = Now;
	};
	Shots.Add(MoveTemp(Ask));
	Game.PlayScene(TEXT("surat_minah"), MoveTemp(Shots), [this, Damar]
	{
		Damar->Watch.Reset();
		House.Titip.Next();
		SayKeep({TEXT("K Dam. Tadi dia nanya, lho."), TEXT("D Iya. Denger."), TEXT("K ...Pos rondanya di ujung jalan, kan?")});
	});
}

void FRdtStory::PlayRoster()
{
	ADamarCharacter* Damar = House.Damar.Get();
	ARdtTitip* Titip = ARdtTitip::Find(Game.GetWorld());
	ARdtFolk* Darto = ARdtFolk::Find(Game.GetWorld(), TEXT('R'));
	const FVector Board(-1576.0, -305.3, 195.0), Out = FRotator(0.0, 78.0, 0.0).Vector(), Guard = Darto->Wish.Spot;
	const FVector Way = FRotator(0.0, 66.0, 0.0).Vector(), Side = FVector::UpVector ^ Way;
	SceneSong = 0.5f;
	TArray<FRdtShot> Shots;
	FRdtShot Hang = Film(3.4, {RdtTitip::Hook + Out * 290.0 + FVector(40.0, 0.0, 10.0), RdtTitip::Hook + Out * 250.0 + FVector(30.0, 0.0, 0.0), RdtTitip::Hook + FVector(-20.0, 0.0, -36.0), RdtTitip::Hook + FVector(-20.0, 0.0, -26.0), 54.0f, 50.0f},
		{TEXT("R?Itu kentongan pos! Tiga tahun saya keliling mukul tutup panci!"), TEXT("D Yang minjam Kakek, Pak. Maaf.")});
	Hang.Begin = [this, Damar, Titip]
	{
		Titip->HangUp();
		Titip->Cheer = 0.6;
		FRdtScene::Place(Damar, FVector(RdtTitip::Homes[1].Stand, 0.0), 215.0);
		Damar->Watch = RdtTitip::Hook;
		RdtAsset::Vary(Game.GetWorld(), TEXT("kentongan"), 3, 0.8f);
	};
	Shots.Add(MoveTemp(Hang));
	Shots.Add(Film(6.0, {Board + Out * 190.0 + FVector(10.0, 0.0, 6.0), Board + Out * 128.0 + FVector(4.0, 0.0, 0.0), Board, Board, 48.0f, 44.0f},
		{TEXT("D?Jaga... rumah Nenek?"), TEXT("R Kang Ujang tukar Kamis. Minggu semua, bawa gorengan."), TEXT("K?Bawahnya, Dam. Sampai Kirana pulang. ...Aku?")}));
	FRdtShot Him = Film(4.0, {FVector(-1585.0, -160.0, 235.0), FVector(-1570.0, -150.0, 228.0), FVector(-1462.0, -76.0, 142.0), FVector(-1462.0, -76.0, 146.0), 46.0f, 40.0f},
		{TEXT("D~Jadi yang bunyi tiap malam itu...")});
	Him.Begin = [Damar, Guard] { Damar->Watch = Guard + FVector(0.0, 0.0, 130.0); };
	Shots.Add(MoveTemp(Him));
	FRdtShot Old = Film(4.0, {Guard + Way * 205.0 + Side * 62.0 + FVector(0.0, 0.0, 145.0), Guard + Way * 170.0 + Side * 48.0 + FVector(0.0, 0.0, 142.0), Guard + FVector(0.0, 0.0, 116.0), Guard + FVector(0.0, 0.0, 122.0), 46.0f, 41.0f},
		{TEXT("R Tutup panci. Maaf, berisik, ya?"), TEXT("D~Nggak. Saya jadi bisa tidur, Pak."), TEXT("R+Nah. Berarti besok saya pukul lebih kencang.")});
	Old.Act = [this, Darto](double)
	{
		FFolkWish Now = Darto->Wish;
		Now.Pose = EFolkPose::Rest;
		Now.Look = House.Damar->GetActorLocation() + FVector(0.0, 0.0, 44.0);
		Darto->Stage = Now;
	};
	Shots.Add(MoveTemp(Old));
	Game.PlayScene(TEXT("daftar_jaga"), MoveTemp(Shots), [this, Damar]
	{
		Damar->Watch.Reset();
		House.Titip.Next();
		SayKeep({TEXT("K Tinggal layangan."), TEXT("D Punya Ucup. Kamu yang ngomong, ya."), TEXT("K~...Iya.")});
	});
}

void FRdtStory::PlayPromise()
{
	ADamarCharacter* Damar = House.Damar.Get();
	AKiranaCharacter* Kirana = House.Kirana.Get();
	ARdtTitip* Titip = ARdtTitip::Find(Game.GetWorld());
	const FVector Boy = RdtTitip::Ucup;
	// Layangannya ditahan rendah searah angin, dan kameranya menunggu di balik punggungnya.
	const FVector Wind = FRotator(38.0, FTitipSim::WindYaw, 0.0).Vector(), Sail = Boy + FVector(-32.0, 31.0, 72.0) + Wind * 128.0;
	SceneSong = 0.55f;
	TArray<FRdtShot> Shots;
	FRdtShot Give = Film(4.2, {Boy + FVector(-330.0, 300.0, 175.0), Boy + FVector(-290.0, 275.0, 165.0), Boy + FVector(-40.0, 0.0, 95.0), Boy + FVector(-30.0, 0.0, 120.0), 58.0f, 52.0f},
		{TEXT("U+Layanganku! Yang hilang!"), TEXT("K+Pegang yang kencang, Cup!"), TEXT("U?Lho. Rumah-rumahannya bisa ngomong.")});
	Give.Begin = [Damar, Titip, Boy]
	{
		Titip->SetLow(true);
		FRdtScene::Place(Damar, FVector(Boy.X - 92.0, RdtTitip::BankY, Boy.Z), 0.0);
		Damar->Watch = Boy + FVector(0.0, 0.0, 100.0);
	};
	Shots.Add(MoveTemp(Give));
	Shots.Add(PeekShot(TEXT('U'), {TEXT("K Cup. Ini aku, Kirana."), TEXT("U?Mbak Kirana?! Kok muat?!"), TEXT("K!Cup! Jangan ditiup!")}, TEXT("K!Cup!")));
	FRdtShot Back = Film(5.6, {Sail + Wind * 190.0 + FVector(-26.0, 20.0, 0.0), Sail + Wind * 150.0, Sail, Sail, 44.0f, 40.0f},
		{TEXT("D Ada tulisannya. Cup, besok jam empat di sawah ya. Janji."), TEXT("K~Itu tulisanku.")});
	// Ucup sudah kembali ke pematangnya sesudah mengintip, dan layangannya ikut tangannya.
	Back.Begin = [this] { ARdtFolk::Find(Game.GetWorld(), TEXT('U'))->Stage.Reset(); };
	Shots.Add(MoveTemp(Back));
	FRdtShot Both = Film(5.4, {Boy + FVector(-20.0, 285.0, 128.0), Boy + FVector(-28.0, 245.0, 130.0), Boy + FVector(-48.0, 0.0, 92.0), Boy + FVector(-46.0, 0.0, 100.0), 56.0f, 50.0f},
		{TEXT("U Itu udah lama. Aku nungguin sampai magrib."), TEXT("K~...Maaf, Cup."), TEXT("U Nggak apa-apa. Aku udah bisa sendiri. Tapi belok kanannya belum."),
			TEXT("K+Besok kuajarin belok kanan."), TEXT("U!Jam berapa?"), TEXT("K Jam empat."), TEXT("U!Awas, lho.")});
	Both.Begin = [Titip] { Titip->SetLow(false); };
	Shots.Add(MoveTemp(Both));
	Game.PlayScene(TEXT("janji_ucup"), MoveTemp(Shots), [this, Damar, Kirana]
	{
		Damar->Watch.Reset();
		Kirana->Watch.Reset();
		House.Titip.Next();
	});
}

void FRdtStory::PlayFarewell()
{
	ADamarCharacter* Damar = House.Damar.Get();
	AKiranaCharacter* Kirana = House.Kirana.Get();
	ARdtTitip* Titip = ARdtTitip::Find(Game.GetWorld());
	SceneSong = 0.6f;
	TArray<FRdtShot> Shots;
	// Pulang lewat pintu pagar yang sama, dan kali ini ada yang mengantar.
	FRdtShot Bye = Film(5.6, {FVector(-520.0, 150.0, 205.0), FVector(-470.0, 120.0, 215.0), FVector(-930.0, 0.0, 95.0), FVector(-900.0, 0.0, 105.0), 52.0f, 48.0f},
		{TEXT("D Bu, Pak, Cup. Kami berangkat dulu."), TEXT("M+Ini, Dam, bawa! Pisang goreng! Yang di dalam kebagian nggak, ya?"), TEXT("R!Berhenti! ...Hati-hati di jalan. Silakan."), TEXT("U!Mbak Kirana! Jam empat!"), TEXT("K+Jam empat!")});
	Bye.FadeIn = 0.7f;
	Bye.Begin = [Damar, Titip]
	{
		Titip->SetFarewell(true);
		FRdtScene::Place(Damar, FVector(-745.0, 0.0, 0.0), 180.0);
		Damar->Watch = FVector(-1005.0, 0.0, 130.0);
	};
	Shots.Add(MoveTemp(Bye));
	FRdtShot Hill = Film(6.4, {FVector(2330.0, -270.0, 175.0), FVector(2290.0, -235.0, 190.0), RdtTitip::HillStand + FVector(0.0, 0.0, 55.0), RdtTitip::HillStand + FVector(0.0, 0.0, 75.0), 50.0f, 44.0f},
		{TEXT("D Udah semua. Udah pamit juga. Boleh lewat, nggak?")});
	Hill.FadeIn = 0.5f;
	Hill.Begin = [Damar, Kirana]
	{
		FRdtScene::Place(Damar, RdtTitip::HillStand * FVector(1.0, 1.0, 0.0), 0.0);
		Damar->Watch.Reset();
		Stage(Kirana, Inside(300.0, 60.0, 0.0), 0.0);
	};
	Hill.Act = [this, Nods = MakeShared<int32>(0)](double Time)
	{
		// Rumahnya mengangguk dua kali.
		const int32 Want = FMath::Min(2, FMath::FloorToInt32((Time - 2.6) / 0.62) + 1);
		if (Time < 100.0 && Want > *Nods)
		{
			*Nods = Want;
			House.Jolt += FVector(0.0, 11.0, 5.0);
			RdtAsset::Vary(Game.GetWorld(), TEXT("derit_halus"), 3, 0.8f, 0.0f, 1.25f);
		}
	};
	Shots.Add(MoveTemp(Hill));
	FRdtShot Fog = Film(5.0, {FVector(1720.0, 170.0, 235.0), FVector(1660.0, 150.0, 250.0), FVector(2400.0, 0.0, 150.0), FVector(2400.0, 0.0, 170.0), 56.0f, 60.0f},
		{TEXT("K+Ngangguk dia!"), TEXT("J Dari tadi, kek, pamitnya."), TEXT("K?Eh... kok jadi putih?")});
	Fog.Act = [this](double Time) { SetMist(FMath::SmoothStep(1.6, 5.0, Time)); };
	Shots.Add(MoveTemp(Fog));
	Game.PlayScene(TEXT("pamit"), MoveTemp(Shots), [this, Titip]
	{
		Titip->SetFarewell(false);
		ListAge = 0.0;
		Enter(EStoryBeat::Sup);
	});
}

FString FRdtStory::GetTitipObjective(bool bDamar) const
{
	const FTitipSim& Sim = House.Titip;
	const ARdtTitip* Titip = ARdtTitip::Find(Game.GetWorld());
	const FVector Here = House.Damar->GetActorLocation();
	if (!Titip || Sim.bDone || Sim.Where == ETitip::Home)
	{
		return FString();
	}
	if (Sim.Mud >= 0.0)
	{
		return bDamar ? TEXT("Goyang badanmu!") : Sim.Where == ETitip::Sky ? TEXT("Damar kecebur lumpur!") : TEXT("Damar kecebur lumpur");
	}
	if (Sim.Now == FTitipSim::Layangan)
	{
		const bool bField = Here.Y < -560.0 && Here.X < -1100.0;
		if (bDamar)
		{
			return !bField && Sim.Where != ETitip::Sky ? TEXT("Bawa layangan ke Ucup di sawah") : Sim.Where != ETitip::Sky ? TEXT("Cari cara nyeberangi sawah")
				: Titip->LastBank < 2 ? TEXT("Sampai ke tempat Ucup") : TEXT("Sampai ke tempat Ucup");
		}
		return Sim.Where == ETitip::Rack ? TEXT("Balikin layangan Ucup") : Sim.Where == ETitip::Arms ? (bField ? TEXT("Bantu Damar nyeberangi sawah") : TEXT("Cari tempat yang ada anginnya"))
			: Titip->LastBank < 2 ? TEXT("Jaga layangannya jangan jatuh") : TEXT("Bantu Damar nyeberang");
	}
	const bool bDish = Sim.Now == FTitipSim::Rantang, bThere = FVector2D::Distance(FVector2D(Here), RdtTitip::Homes[Sim.Now].Stand) < 170.0;
	if (bDamar)
	{
		return !bThere ? (bDish ? TEXT("Bawa rumahnya ke warung Bu Minah") : TEXT("Bawa rumahnya ke pos ronda")) : Sim.Where != ETitip::Plank ? TEXT("Tunggu Kirana siapin barangnya")
			: bDish ? TEXT("Kasih rantangnya ke Bu Minah") : TEXT("Balikin kentongan ke pos ronda");
	}
	switch (Sim.Where)
	{
	case ETitip::Rack: return bDish ? TEXT("Balikin rantang Bu Minah") : TEXT("Balikin kentongan pos ronda");
	case ETitip::Arms: return Sim.bPlank ? TEXT("Keluarkan barangnya dari rumah") : TEXT("Cari cara ngeluarin barangnya");
	default: return bThere ? TEXT("Awas, jangan sampai jatuh") : TEXT("Tunggu sampai di tempatnya");
	}
}

TOptional<FVector> FRdtStory::GetTitipGoal(bool bDamar) const
{
	const FTitipSim& Sim = House.Titip;
	const ARdtTitip* Titip = ARdtTitip::Find(Game.GetWorld());
	if (!Titip || Sim.bDone || Sim.Where == ETitip::Home)
	{
		return {};
	}
	if (!bDamar)
	{
		return Sim.Where == ETitip::Rack ? House.GetRoomSpace().TransformPosition(RdtTitip::Rack + FVector(0.0, 0.0, 70.0))
			: Sim.Where == ETitip::Arms ? House.GetRoomSpace().TransformPosition(RdtTitip::WindowStand + FVector(50.0, 0.0, 150.0)) : TOptional<FVector>();
	}
	const FVector Here = House.Damar->GetActorLocation();
	const FVector2D Flat(Here);
	if (Here.X > -900.0 && Here.Y < 780.0 && Here.Y > -780.0)
	{
		return RdtTitip::Gate + FVector(-60.0, 0.0, 130.0);
	}
	if (Sim.Now < FTitipSim::Layangan)
	{
		const RdtTitip::FHome& Home = RdtTitip::Homes[Sim.Now];
		return FVector2D::Distance(Flat, Home.Stand) < 90.0 ? TOptional<FVector>() : Sim.Now == FTitipSim::Rantang && Here.Y < 500.0 ? FVector(-1060.0, 640.0, 110.0) : FVector(Home.Stand, 120.0);
	}
	if (Here.Y > -640.0)
	{
		return FVector(-1310.0, -700.0, 110.0);
	}
	if (Here.X > -1800.0 && Here.Y > -870.0)
	{
		return FVector(-1890.0, -820.0, 190.0);
	}
	if (Titip->LastBank >= 2 && Sim.Where != ETitip::Sky)
	{
		return {};
	}
	const RdtTitip::FBank& Next = RdtTitip::BankSpots[FMath::Min(Titip->LastBank + 1, RdtTitip::Banks - 1)];
	return FVector((Next.X0 + Next.X1) * 0.5, RdtTitip::BankY, Next.Top + 40.0);
}

TPair<const TCHAR*, const TCHAR*> FRdtStory::GetTitipHint() const
{
	const FTitipSim& Sim = House.Titip;
	if (Sim.Where == ETitip::Rack)
	{
		return {TEXT("J Barangnya di rak kecil dekat jendela ruang tamu, Kirana."), TEXT("J Dekati rak TITIPAN di dinding kiri, lalu tekan {E}.")};
	}
	if (Sim.Now == FTitipSim::Layangan)
	{
		if (Sim.Where != ETitip::Sky)
		{
			return {TEXT("J Layangan butuh angin. Di sawah anginnya paling kencang."), TEXT("J Damar jalan ke sawah di kiri. Kirana bawa layangannya ke jendela dapur, lalu tekan {E}.")};
		}
		return {TEXT("J Benang yang kencang bisa ngangkat orang, Dam."), TEXT("J Kirana jaga layangannya di tengah angin. Begitu Damar lompat, tekan {E}!")};
	}
	if (Sim.Where == ETitip::Arms)
	{
		return Sim.bPlank ? TPair<const TCHAR*, const TCHAR*>{TEXT("J Papannya sudah keluar. Taruh barangnya di situ, Kirana."), TEXT("J Berdiri di depan jendela dapur sebelah kanan, lalu tekan {E}.")}
			: TPair<const TCHAR*, const TCHAR*>{TEXT("J Di jendela dapur ada papan jemuran. Bisa dijulurkan ke luar."), TEXT("J Bawa barangnya ke jendela di dinding kanan, lalu tekan {E}.")};
	}
	return Sim.Now == FTitipSim::Rantang ? TPair<const TCHAR*, const TCHAR*>{TEXT("J Rantang itu tinggi. Kalau kemiringan, dia oleng."), TEXT("J Damar sandarkan rumahnya di depan bangku, miringkan pelan. Kirana tahan {Shift}, lepas waktu hijau.")}
		: TPair<const TCHAR*, const TCHAR*>{TEXT("J Kentongan itu bulat. Miring sedikit saja sudah lari."), TEXT("J Damar sandarkan rumahnya di depan tikar, miringkan. Tunggu hijau, baru Kirana lepas {Shift}.")};
}
