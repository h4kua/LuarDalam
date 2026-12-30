// Cerita malam dari kampung sampai tamat: bagian lama yang dipakai lagi, kalimatnya yang diganti, jam dan cahayanya, lalu banjir, subuh, dan pulang.
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/PointLight.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/TextRenderActor.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HouseCarried.h"
#include "RdtChapters.h"
#include "RdtCharacters.h"
#include "RdtBody.h"
#include "RdtConfluence.h"
#include "RdtFolk.h"
#include "RdtGameMode.h"
#include "RdtHill.h"
#include "RdtMath.h"
#include "RdtNight.h"
#include "RdtPad.h"
#include "RdtPuffs.h"
#include "RdtScene.h"
#include "RdtSound.h"
#include "RdtSpring.h"
#include "RdtStory.h"
#include "RdtTitip.h"
#include "RdtValley.h"
#include "RumahDiTangan.h"
#include "SlidingCabinet.h"

namespace
{
	FVector Room(double X, double Y, double Z) { return UHouseStateSubsystem::InteriorOrigin + FVector(X, Y, Z); }

	FRdtShot Film(double Length, const FRdtMove& Camera, std::initializer_list<const TCHAR*> Lines = {})
	{
		FRdtShot Shot;
		Shot.Length = Length;
		Shot.Camera = Camera;
		Shot.Lines = Lines;
		return Shot;
	}

	AStaticMeshActor* Prop(UWorld* World, const TCHAR* Mesh, const FTransform& Spot)
	{
		AStaticMeshActor* Made = World->SpawnActor<AStaticMeshActor>(Spot.GetLocation(), Spot.Rotator());
		Made->SetMobility(EComponentMobility::Movable);
		Made->GetStaticMeshComponent()->SetStaticMesh(RdtAsset::Mesh(Mesh));
		Made->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("NoCollision"));
		Made->SetActorTransform(Spot);
		return Made;
	}

	/** Tiga warga berkumpul mengelilingi satu titik, lalu semuanya memandang ke tempat yang sama. Diulang tiap gambar adegan. */
	void Gather(UWorld* World, const FVector& Center, const FVector& Look, const TArray<FVector>& Spots, const TArray<EFolkPose>& Poses)
	{
		constexpr TCHAR Names[] = {TEXT('M'), TEXT('R'), TEXT('U')};
		for (int32 Index = 0; Index < 3; ++Index)
		{
			if (ARdtFolk* Person = ARdtFolk::Find(World, Names[Index]))
			{
				FFolkWish Now;
				Now.Spot = Center + Spots[Index];
				FHitResult Ground;
				FCollisionQueryParams Skip;
				Skip.AddIgnoredActor(Person);
				if (World->LineTraceSingleByChannel(Ground, Now.Spot + FVector(0.0, 0.0, 150.0), Now.Spot - FVector(0.0, 0.0, 200.0), ECC_WorldStatic, Skip))
				{
					Now.Spot.Z = Ground.ImpactPoint.Z;
				}
				Now.Yaw = (Look - Now.Spot).Rotation().Yaw;
				Now.Look = Look;
				Now.Pose = Poses[Index];
				Person->Stage = Now;
			}
		}
	}

	/** Halaman Nenek: di dalam pagarnya. */
	bool InYard(const FVector& Spot) { return Spot.X > -850.0 && Spot.X < 2420.0 && FMath::Abs(Spot.Y) < 750.0; }
}

TArray<const TCHAR*> FRdtStory::Tonight(const TCHAR* Old)
{
	// Kalimat bagian lama yang bertentangan dengan ceritanya sekarang. Kosong berarti dibuang. Yang tidak ada di sini masih benar.
	static const TMap<FString, TArray<const TCHAR*>> Swaps = {
		// Kampung, setengah lima pagi.
		{TEXT("K?Rumahmu kan di sini, Dam."), {TEXT("K?Kamu kan belanja ke sini, Dam.")}},
		{TEXT("D Ya lewat. Nunduk, ngebut, masuk rumah."), {TEXT("D Ya belanja. Nunduk, bayar, pulang.")}},
		{TEXT("D Dia tiap sore di sawah. Lewat jalan kiri."), {TEXT("D Itu anaknya, di sawah. Katanya habis hujan anginnya bagus. Lewat jalan kiri.")}},
		{TEXT("M Ya sudah. Kalau mau cerita, warungku buka sampai isya."), {TEXT("M Ya sudah. Kalau mau cerita, malam ini aku nggak tidur, kok.")}},
		{TEXT("M Tadi pagi masih gede, lho."), {TEXT("M Kemarin sore masih gede, lho.")}},
		{TEXT("K Sore, Bu Minah!"), {TEXT("K Belum tidur, Bu Minah?")}},
		// Bawah tanah.
		{TEXT("D+Kepasang semua! ...Kok nggak muter?"), {TEXT("K?Eh, dengar nggak? Ada yang ngetuk dari bawah. Tok, tok, tok.")}},
		{TEXT("K Selokannya kering. Keran dapur juga cuma batuk."), {}},
		{TEXT("K?Eh, dengar nggak? Pipanya bunyi. Tok, tok, tok."), {}},
		{TEXT("J Dari mata air Kakek, di bawah halaman. Pintu airnya jatuh nutup waktu rumahnya ciut."), {TEXT("J Itu saluran Kakek. Pintu airnya jatuh nutup, jadi airnya nggak bisa lewat.")}},
		{TEXT("J Mata airnya di ujung, di balik pintu besi yang jatuh itu."), {TEXT("J Buangannya di ujung, di balik pintu besi yang jatuh itu.")}},
		{TEXT("J Itu sumur tua. Airnya nanti ngangkat kalian sampai halaman."), {TEXT("J Itu sumur tua. Airnya nanti ngangkat kalian sampai ke belakang balai.")}},
		{TEXT("K?Dam... ini semua ada di bawah halaman kita?"), {TEXT("K?Dam... ini semua ada di bawah kampung?")}},
		{TEXT("D Cangkirnya juga dua, Kir."), {TEXT("D Cangkirnya juga dua, Kir."), TEXT("D Di dindingnya ada tulisan. Kopi, titik dua, Ratmi."), TEXT("K?Ratmi siapa?"), TEXT("D Nggak kenal.")}},
		// Terbang.
		{TEXT("K?Dam, selimut di cerobong kok melembung?"), {TEXT("K+Udah kuikat ke cerobong! Kompornya kunyalain, ya!")}},
		{TEXT("J!Uapnya nggak bisa keluar! Pegangan, Dam!"), {TEXT("J!Naik! Dia naik! Pegangan, Dam!")}},
		{TEXT("K+Hahaha! Kita terbang! Apinya biar aku!"), {TEXT("K+Hahaha! Bisa! Apinya biar aku!")}},
		{TEXT("D~Kir. Waktu di rumah sakit, Nenek minta sup ini."), {TEXT("K Kalau ingat Nenek, kamu ingat apanya dulu?")}},
		{TEXT("D~Besok kubikinin, kubilang."), {TEXT("D Sandalnya. Diseret gitu. Sret, sret.")}},
		{TEXT("K~...Nanti kita taruh semangkuk di teras, ya. Buat dia."), {TEXT("K+Hahaha! Iya! Dari dapur aja kedengeran!")}},
		{TEXT("K+Besok kuajarin belok kanan."), {TEXT("K+Nanti sore kuajarin belok kanan.")}},
		{TEXT("D~Iya. Yang nggak asin."), {TEXT("D~Sekarang sepi banget, Kir."), TEXT("D?Eh, ada kertas terbang dari jendelamu. Tiket bus. Nanti sore, jam empat?"), TEXT("K~Buat jaga-jaga. Siapa tahu kamu nggak mau bukain pintu."), TEXT("D Ya kubukain, lah."), TEXT("K~Tiap bulan aku beli tiketnya, Dam. Baru yang ini jadi naik.")}},
		{TEXT("K?Ya ampun, nomor empat! Kita ninggalin dia!"), {TEXT("K?Ya ampun! Dia ngikutin kita dari semalam!")}},
		// Kebun: kuitansinya terbaca, dan keduanya jujur tetapi mengira yang lain bohong.
		{TEXT("K!Kebiasaan! Kardus dibuang, rumah dijual, aku tahunya belakangan terus!"), {TEXT("K?Dam, ada kertas masuk lewat jendela. Kuitansi... rumah sakit?"), TEXT("D!Itu dari tasku. Jangan dibaca!"),
			TEXT("K!Nenek dirawat dua minggu, dan aku nggak dikasih tahu?!")}},
		{TEXT("D!Ngabarin ke mana? Telepon aja nggak pernah kamu angkat!"), {TEXT("D!Ngabarin ke mana? Telepon aja nggak pernah kamu angkat!"), TEXT("K!Aku ngirim uang tiap bulan, Dam! Buat genteng!"), TEXT("D!Kiriman apa? Nggak pernah ada kiriman!")}},
		{TEXT("K+Celengannya kebuka! Ada kancing, ada... surat utang?"), {TEXT("K+Celengannya kebuka! Ada kancing, ada... amplop?"), TEXT("K?Dam, ini amplopku! Buat Nenek, buat genteng. Masih utuh semua!"), TEXT("D?Berapa?")}},
		{TEXT("K!Damar pinjam lima ribu. Dam! Ini tabunganku!"), {TEXT("K Dua puluh empat. Yang di atas ada tulisannya."), TEXT("C Uang Kirana. Damar jangan dikasih tahu dulu, nanti dia merasa disindir.")}},
		{TEXT("D Buat makan ayam! Kamu sendiri yang nangis minta ayamnya jangan dijual."), {TEXT("D~...Jadi kamu beneran ngirim.")}},
		{TEXT("K Oh iya. ...Tetap utang, ya. Lima ribu."), {TEXT("K~Kukira kamu tahu.")}},
		{TEXT("K Enak aja."), {TEXT("K Enak aja."), TEXT("D~Kir. Soal rumah sakit itu, Nenek yang minta aku diam. Harusnya tetap kubilang."), TEXT("K~Aku juga nggak pernah nanya. Maaf, ya."), TEXT("D~Sama.")}},
		{TEXT("D~Yang kubuang kemarin selimutnya Nenek. Nggak kulihat dulu isinya."), {TEXT("D~Yang kubuang kemarin isinya sandal Nenek. Nggak kulihat dulu.")}},
		// Pulang.
		{TEXT("K Eh, kancing yang terakhir ada tulisannya. Kecil banget."), {TEXT("D Tinggal kuncinya, di pohon itu. Coba keranjang Kakek lagi.")}},
		{TEXT("C Tanya kakakmu soal rumah sakit."), {TEXT("K?Bukannya semalam nggak mau jalan?")}},
		{TEXT("K?Rumah sakit apa, Dam?"), {TEXT("D Kurang berat. Sekarang kan ada Oyen.")}},
		{TEXT("D~...Nanti ya, sambil jalan. Udah mau hujan."), {}},
		{TEXT("K+Yen, bangun! Kali ini ikut. Nomor empat, kan?"), {TEXT("K+Yen, bangun! Kali ini kamu ikut.")}},
	};
	const TArray<const TCHAR*>* Found = Swaps.Find(Old);
	return Found ? *Found : TArray<const TCHAR*>{Old};
}

void FRdtStory::MendFloor()
{
	if (!Once(TEXT("lantai ditambal")))
	{
		return;
	}
	// Lubang lantainya sudah ditutup papan bekas tangga, dan lemarinya kembali ke dinding.
	House.Cabinet->Stow();
	AStaticMeshActor* Planks = Prop(Game.GetWorld(), TEXT("SM_PapanTambalan"), FTransform(UHouseStateSubsystem::InteriorOrigin));
	Planks->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("BlockAllDynamic"));
}

void FRdtStory::PrepareLate(EStoryBeat Beat)
{
	// Sama persis baik sampai di sini dengan bermain maupun lewat "Lanjutkan".
	UWorld* World = Game.GetWorld();
	House.bNight = true;
	House.bGutter = House.bAttic = false;
	House.Lamps.bPeer = false;
	House.bLightsOn = true;
	House.Kirana->WearGear();
	House.Stairs.Finish();
	House.Mend.bInstalled = House.Mend.bSling = true;
	House.Mend.bParked = false;
	House.Mend.Blades = House.Mend.Pegs = FMendSim::All;
	House.Mend.RopeTime = House.Mend.VaneTime = 100.0;
	House.Handle.Phase = LastHandle = EHandlePhase::Installed;
	House.Water = FWaterSim();
	House.Water.Wheel = 1.0;
	Done.Append({TEXT("panci"), TEXT("jembatan jadi"), TEXT("lampu nyala"), TEXT("lampu gua"), TEXT("jatuh pertama"), TEXT("keran terbuka"), TEXT("gerbang terbuka"),
		TEXT("masuk kabut"), TEXT("masak aja"), TEXT("kabar air")});
	if (Beat != EStoryBeat::Sup)
	{
		Done.Add(TEXT("resep"));
	}
	MendFloor();
	if (Beat != EStoryBeat::Titipan)
	{
		House.Titip.Finish();
		Done.Append({TEXT("rak titipan"), TEXT("pamit"), TEXT("bu minah"), TEXT("pak darto")});
	}
	if (Beat >= EStoryBeat::Gorong)
	{
		House.Spring.Finish();
	}
	const bool bVillage = Beat == EStoryBeat::Titipan || Beat == EStoryBeat::Sumber;
	ShowYard(!bVillage);
	ShowVillage(bVillage);
	if (Beat == EStoryBeat::Sumber)
	{
		Flood(1.0);
	}
	if (bVillage)
	{
		const bool bGuest = Beat == EStoryBeat::Titipan;
		House.Damar->SetActorLocationAndRotation(bGuest ? FVector(-1690.0, 112.0, 98.0) : FVector(-800.0, 0.0, 98.0), FRotator(0.0, 0.0, 0.0), false, nullptr, ETeleportType::TeleportPhysics);
		House.Damar->GetController()->SetControlRotation(FRotator(-12.0, 0.0, 0.0));
		House.Kirana->SetActorLocation(Room(300.0, 60.0, 100.0), false, nullptr, ETeleportType::TeleportPhysics);
	}
	if (Beat == EStoryBeat::Sup)
	{
		// Di tengah halaman mereka sendiri, menghadap jalan yang amblas.
		House.Damar->SetActorLocationAndRotation(FVector(1750.0, 0.0, 98.0), FRotator::ZeroRotator, false, nullptr, ETeleportType::TeleportPhysics);
		House.Kirana->SetActorLocation(UHouseStateSubsystem::InteriorOrigin + FVector(300.0, 60.0, 100.0), false, nullptr, ETeleportType::TeleportPhysics);
	}
	UE_LOG(LogRdt, Display, TEXT("RDT_MALAM_LANJUT|babak %d|lampu %d"), int32(Beat), VillageLamps.Num());
}

void FRdtStory::ShowYard(bool bShow)
{
	// Dari kampung, yang tampak di balik pagar cuma lapangan gelap. Halaman mereka sendiri jauh di seberang jurang.
	if (bShow)
	{
		for (const TWeakObjectPtr<AActor>& Thing : YardThings)
		{
			if (AActor* Actor = Thing.Get())
			{
				Actor->SetActorHiddenInGame(false);
				Actor->SetActorEnableCollision(true);
			}
		}
		YardThings.Reset();
		return;
	}
	for (AStaticMeshActor* Thing : TActorRange<AStaticMeshActor>(Game.GetWorld()))
	{
		const UStaticMesh* Mesh = Thing->GetStaticMeshComponent()->GetStaticMesh();
		const FBoxSphereBounds Size = Thing->GetStaticMeshComponent()->Bounds;
		if (!Mesh || Thing->IsHidden() || !Thing->ActorHasTag(TEXT("Luar")) || !InYard(Size.Origin) || Size.BoxExtent.GetMax() > 700.0 || Mesh->GetPathName().StartsWith(TEXT("/Engine"))
			|| Mesh->GetName().StartsWith(TEXT("SM_Pagar")) || Mesh->GetName().Contains(TEXT("PintuTanah")) || Mesh->GetName().StartsWith(TEXT("SM_Rumput")))
		{
			continue;
		}
		Thing->SetActorHiddenInGame(true);
		Thing->SetActorEnableCollision(false);
		YardThings.Add(Thing);
	}
}

void FRdtStory::UnveilVillage()
{
	for (const TWeakObjectPtr<AActor>& Thing : VillageThings)
	{
		if (Thing.IsValid())
		{
			Thing->SetActorHiddenInGame(false);
		}
	}
	VillageThings.Reset();
}

void FRdtStory::ShowVillage(bool bShow)
{
	UWorld* World = Game.GetWorld();
	UnveilVillage();
	if (!bShow)
	{
		for (const TWeakObjectPtr<AActor>& Lamp : VillageLamps)
		{
			if (Lamp.IsValid())
			{
				Lamp->Destroy();
			}
		}
		VillageLamps.Reset();
		if (AActor* Water = FloodWater.Get())
		{
			Water->Destroy();
		}
		// Sesudah terlempar dari sumur, kampungnya jauh lagi. Yang tersisa di balik pagar cuma kabut dan padang.
		for (AStaticMeshActor* Thing : TActorRange<AStaticMeshActor>(World))
		{
			const FBoxSphereBounds Size = Thing->GetStaticMeshComponent()->Bounds;
			const bool bWest = Size.Origin.X < -880.0 || (Size.Origin.X < 0.0 && FMath::Abs(Size.Origin.Y) > 770.0);
			if (Thing->ActorHasTag(TEXT("Luar")) && !Thing->IsHidden() && bWest && Size.Origin.X > -5200.0 && Size.BoxExtent.GetMax() < 900.0)
			{
				Thing->SetActorHiddenInGame(true);
				VillageThings.Add(Thing);
			}
		}
		for (ARdtFolk* Person : TActorRange<ARdtFolk>(World))
		{
			Person->SetActorHiddenInGame(true);
			VillageThings.Add(Person);
		}
		return;
	}
	if (VillageLamps.Num() > 0)
	{
		return;
	}
	// Pagi ini pesta, jadi lampunya belum ada yang mati: warung, pos ronda, pagar, pematang, dan ujung jalan.
	const TPair<FVector, float> Lamps[] = {{FVector(-800.0, 1080.0, 235.0), 900.0f}, {FVector(-1620.0, -40.0, 235.0), 800.0f}, {FVector(-1060.0, 90.0, 230.0), 750.0f},
		{FVector(-1080.0, 620.0, 260.0), 800.0f}, {FVector(-1320.0, -560.0, 260.0), 850.0f}, {FVector(-1800.0, -900.0, 240.0), 800.0f}, {FVector(-900.0, -960.0, 300.0), 950.0f}, {FVector(-160.0, -960.0, 260.0), 800.0f}};
	for (const TPair<FVector, float>& One : Lamps)
	{
		APointLight* Lamp = World->SpawnActor<APointLight>(One.Key, FRotator::ZeroRotator);
		Lamp->SetMobility(EComponentMobility::Movable);
		UPointLightComponent* Glow = CastChecked<UPointLightComponent>(Lamp->GetLightComponent());
		Glow->SetCastShadows(false);
		Glow->bUseInverseSquaredFalloff = false;
		Glow->LightFalloffExponent = 2.2f;
		Glow->SetLightColor(FLinearColor(1.0f, 0.58f, 0.22f));
		Glow->SetIntensity(5.0f);
		Glow->SetAttenuationRadius(One.Value);
		Glow->MarkRenderStateDirty();
		VillageLamps.Add(Lamp);
		VillageLamps.Add(Prop(World, TEXT("SM_Lampion"), FTransform(FRotator(0.0, One.Key.X, 0.0), One.Key + FVector(0.0, 0.0, 95.0), FVector(0.8))));
	}
}

void FRdtStory::Flood(double Amount)
{
	// Paritnya mampet, dan kincir yang mereka betulkan terus menaikkan air.
	FHitResult Lane;
	const FVector Dip(-1070.0, 0.0, 0.0);
	const double Ground = Game.GetWorld()->LineTraceSingleByChannel(Lane, Dip + FVector(0.0, 0.0, 150.0), Dip - FVector(0.0, 0.0, 200.0), ECC_WorldStatic) ? Lane.ImpactPoint.Z : 0.0;
	UE_LOG(LogRdt, Verbose, TEXT("RDT_BANJIR|tanah %.1f|%s|naik %.2f"), Ground, *GetNameSafe(Lane.GetActor()), Amount);
	const FVector Spot(-310.0, 0.0, Ground + 60.0 + FMath::Lerp(-14.0, 9.0, Amount));
	if (!FloodWater.IsValid())
	{
		FloodWater = Prop(Game.GetWorld(), TEXT("SM_AirTempuran"), FTransform(FRotator(0.0, 90.0, 0.0), Spot, FVector(0.2, 1.0, 1.0)));
		FloodWater->GetStaticMeshComponent()->SetCastShadow(false);
	}
	FloodWater->SetActorLocation(Spot);
}

void FRdtStory::HoldVillage()
{
	// Kampung ini belum punya jalan ke mana-mana: pagar timurnya tertutup sampai ada yang mengizinkan masuk ke pintu tanahnya.
	ADamarCharacter* Damar = House.Damar.Get();
	const bool bGuest = House.Beat == EStoryBeat::Titipan;
	if (!House.bNight || House.bScene || House.Spring.bInside || House.Spring.bDone || (!bGuest && House.Beat != EStoryBeat::Sumber))
	{
		return;
	}
	const FVector Here = Damar->GetActorLocation();
	const double Edge = bGuest ? -965.0 : -360.0;
	if (Here.X <= Edge || (bGuest && FMath::Abs(Here.Y) > 300.0))
	{
		return;
	}
	Damar->SetActorLocation(FVector(Edge, Here.Y, Here.Z), false, nullptr, ETeleportType::None);
	UCharacterMovementComponent* Movement = Damar->GetCharacterMovement();
	Movement->Velocity.X = FMath::Min(0.0, Movement->Velocity.X);
}

void FRdtStory::ReachVillage()
{
	// Dari ujung jembatan timbang ke kampung. Loteng, sungai, dan jurangnya sudah lewat.
	Game.MoveToAttic(false);
	if (ARdtConfluence* Place = ARdtConfluence::Find(Game.GetWorld()))
	{
		Place->Leave();
	}
	if (ARdtNight* Night = ARdtNight::Find(Game.GetWorld()))
	{
		Night->ShowDay();
	}
	House.House->AttachToCarrier(House.Damar.Get(), true);
	PrepareLate(EStoryBeat::Titipan);
	Enter(EStoryBeat::Titipan);
}

void FRdtStory::PlayArrival()
{
	ADamarCharacter* Damar = House.Damar.Get();
	AKiranaCharacter* Kirana = House.Kirana.Get();
	SceneSong = 0.4f;
	TArray<FRdtShot> Shots;
	FRdtShot Comes = Film(6.0, {FVector(-2250.0, 330.0, 330.0), FVector(-2080.0, 260.0, 290.0), FVector(-1200.0, 60.0, 90.0), FVector(-1150.0, 120.0, 100.0), 58.0f, 52.0f},
		{TEXT("D Kampung. Lampunya masih nyala semua."), TEXT("K?Jam setengah lima, Dam. Pada nggak tidur?"), TEXT("D Pagi ini pesta. Dapurnya jalan semalaman.")});
	Comes.FadeIn = 1.4f;
	Comes.Begin = [Damar, Kirana]
	{
		Damar->Watch.Reset();
		FRdtScene::Place(Damar, FVector(-1900.0, 118.0, 0.0), 0.0);
		FRdtScene::Place(Kirana, Room(-230.0, 125.0, 0.0), 180.0);
	};
	Comes.Act = [Damar](double) { FRdtScene::Walk(Damar, FVector(-1640.0, 112.0, 0.0), 0.3); };
	Shots.Add(MoveTemp(Comes));
	FRdtShot Stop = Film(4.0, {FVector(-1130.0, 200.0, 235.0), FVector(-1190.0, 185.0, 235.0), FVector(-1620.0, 112.0, 185.0), FVector(-1620.0, 112.0, 195.0), 48.0f, 46.0f},
		{TEXT("D?Lho. Rumahnya kok narik ke belakang?")});
	Stop.Begin = [Damar] { FRdtScene::Place(Damar, FVector(-1640.0, 112.0, 0.0), 0.0); };
	Stop.Act = [this, Damar, Pulled = MakeShared<int32>(0)](double Time)
	{
		const int32 Want = FMath::Min(3, FMath::FloorToInt32((Time - 0.3) / 0.75));
		if (Time < 100.0 && Want > *Pulled)
		{
			*Pulled = Want;
			House.Jolt += FVector(0.0, -7.0 - 3.0 * Want, 0.0);
			RdtAsset::Vary(Game.GetWorld(), TEXT("derit_halus"), 3, 0.9f, 0.0f, 0.72f);
			Damar->LaunchCharacter(FVector(-70.0, 0.0, 0.0), true, false);
		}
	};
	Shots.Add(MoveTemp(Stop));
	FRdtShot Knocks = Film(4.2, {Room(-310.0, 98.0, 160.0), Room(-340.0, 97.0, 146.0), Room(-570.0, 112.0, 78.0), Room(-578.0, 104.0, 68.0), 60.0f, 54.0f},
		{TEXT("K Dam, rak di ruang tamu bunyi. Tok, tok, tok."), TEXT("J Rak titipan. Isinya barang orang yang belum dibalikin.")});
	Knocks.Share = 0.0;
	Knocks.Begin = [Kirana]
	{
		FRdtScene::Place(Kirana, Room(-470.0, 172.0, 0.0), 215.0);
		Kirana->Watch = Room(-580.0, 88.0, 62.0);
	};
	Shots.Add(MoveTemp(Knocks));
	FRdtShot Close = Film(6.4, {Room(-478.0, 40.0, 92.0), Room(-486.0, 98.0, 98.0), Room(-580.0, 84.0, 60.0), Room(-582.0, 90.0, 78.0), 50.0f, 46.0f},
		{TEXT("K Rantang Bu Minah. Kentongan pos ronda. Layangan Ucup..."), TEXT("D~Aduh. Udah tiga tahun itu."), TEXT("K+Ya udah, balikin. Sekalian nanya jalan ke seberang.")});
	Close.Share = 0.0;
	Close.Begin = [Kirana] { FRdtScene::Place(Kirana, Room(-250.0, 130.0, 0.0), 180.0); };
	Shots.Add(MoveTemp(Close));
	FRdtShot Way = Film(6.0, {FVector(-1290.0, 30.0, 205.0), FVector(-1330.0, 50.0, 205.0), FVector(-1640.0, 112.0, 178.0), FVector(-1640.0, 112.0, 182.0), 46.0f, 44.0f},
		{TEXT("D Terus nanti kujawab apa kalau ditanya? Rumahnya segini."), TEXT("K Ya apa adanya."), TEXT("D Apa adanya itu yang susah.")});
	Way.Begin = [Damar] { FRdtScene::Place(Damar, FVector(-1640.0, 112.0, 0.0), 0.0); };
	Shots.Add(MoveTemp(Way));
	Game.PlayScene(TEXT("kampung"), MoveTemp(Shots), [this, Kirana]
	{
		Kirana->Watch.Reset();
		SceneSong = 0.0f;
		Say({TEXT("K Rantangnya duluan, deh. Bunyi terus dari tadi.")});
	});
}

void FRdtStory::PlayFlood()
{
	ADamarCharacter* Damar = House.Damar.Get();
	SceneSong = 0.3f;
	const FVector Faces(-1020.0, 0.0, 130.0);
	const auto Stand = [this, Damar](EFolkPose Pose)
	{
		Gather(Game.GetWorld(), FVector(-1030.0, 0.0, 0.0), Damar->GetActorLocation() + FVector(0.0, 0.0, 60.0), {FVector(0.0, 85.0, 0.0), FVector(25.0, -20.0, 0.0), FVector(-35.0, -95.0, 0.0)}, {Pose, Pose, Pose});
	};
	TArray<FRdtShot> Shots;
	FRdtShot Ask = Film(5.0, {FVector(-1420.0, 120.0, 230.0), FVector(-1385.0, 110.0, 222.0), FVector(-1050.0, -10.0, 105.0), FVector(-1050.0, -10.0, 112.0), 50.0f, 46.0f},
		{TEXT("D Kuncinya patah, Bu. Cadangannya di pohon baikan, jembatannya putus. Ada jalan lain?"), TEXT("M?Putus?! Lha, tukang kuncinya kan di seberang juga! Pak Surya nanti lewat mana?"), TEXT("U?Mas Damar. Kok kakiku basah, ya?")});
	Ask.FadeIn = 0.7f;
	Ask.Begin = [this, Damar, Faces]
	{
		FRdtScene::Place(Damar, FVector(-1235.0, 0.0, 0.0), 0.0);
		Damar->Watch = Faces;
		Flood(0.0);
	};
	Ask.Act = [Stand](double) { Stand(EFolkPose::Rest); };
	Shots.Add(MoveTemp(Ask));
	FRdtShot Rise = Film(5.0, {FVector(-1210.0, 40.0, 62.0), FVector(-1290.0, 70.0, 150.0), FVector(-1060.0, -5.0, 12.0), FVector(-1050.0, -5.0, 70.0), 56.0f, 60.0f},
		{TEXT("R!Air naik! Paritnya luber!"), TEXT("M!Berasku! Tikarnya! Angkat, angkat!")});
	Rise.Begin = [this]
	{
		RdtAsset::Play(Game.GetWorld(), TEXT("tumpah"), 0.7f, 0.8f);
		RdtAsset::Vary(Game.GetWorld(), TEXT("bentur_logam"), 3, 0.7f, 0.0f, 1.2f);
	};
	Rise.Act = [this, Stand](double Time) { Stand(EFolkPose::Shock); Flood(FMath::SmoothStep(0.0, 4.0, Time)); };
	Shots.Add(MoveTemp(Rise));
	FRdtShot Guilt = Film(5.0, {FVector(-1000.0, 38.0, 190.0), FVector(-1015.0, 36.0, 190.0), FVector(-1235.0, 0.0, 165.0), FVector(-1235.0, 0.0, 170.0), 50.0f, 47.0f},
		{TEXT("K?Dam. Ini air dari kincir kita, bukan?"), TEXT("D~Kincirnya jalan terus, salurannya mampet."), TEXT("R Pintu salurannya di balik pagar. Kakekmu yang gembok."), TEXT("K Berarti kita yang buka.")});
	Guilt.Begin = [this, Damar]
	{
		Flood(1.0);
		Damar->Watch = FVector(-1010.0, 105.0, 120.0);
	};
	Guilt.Act = [Stand](double) { Stand(EFolkPose::Point); };
	Shots.Add(MoveTemp(Guilt));
	Game.PlayScene(TEXT("banjir"), MoveTemp(Shots), [this, Damar]
	{
		Flood(1.0);
		Damar->Watch.Reset();
		SceneSong = 0.0f;
		ListAge = 0.0;
		// Tetap di tempatnya mengobrol: lewat pintu pagarnya dijalani sendiri.
		Damar->GetController()->SetControlRotation(FRotator(-12.0, 0.0, 0.0));
		Enter(EStoryBeat::Sumber);
	});
}

void FRdtStory::PlayDawn()
{
	ADamarCharacter* Damar = House.Damar.Get();
	AKiranaCharacter* Kirana = House.Kirana.Get();
	const FVector Halt(1750.0, 0.0, 0.0), Eyes = Halt + FVector(0.0, 0.0, 150.0);
	SceneSong = 0.55f;
	TArray<FRdtShot> Shots;
	FRdtShot Sun = Film(6.0, {FVector(1180.0, -260.0, 210.0), FVector(1230.0, -210.0, 235.0), FVector(2300.0, 60.0, 190.0), FVector(2300.0, 60.0, 230.0), 58.0f, 52.0f},
		{TEXT("D?Lho. Ini kan halaman kita."), TEXT("K~Muter semalaman, baliknya ke sini lagi.")});
	Sun.FadeIn = 0.8f;
	Sun.Begin = [this, Damar, Kirana, Halt]
	{
		SetMist(0.14);
		FRdtScene::Place(Damar, Halt, 0.0);
		Damar->Watch = FVector(4000.0, 200.0, 400.0);
		FRdtScene::Place(Kirana, Room(380.0, 60.0, 0.0), 180.0);
	};
	Shots.Add(MoveTemp(Sun));
	FRdtShot Small = Film(5.0, {Eyes + FVector(270.0, 95.0, 4.0), Eyes + FVector(235.0, 82.0, 6.0), Eyes - FVector(0.0, 0.0, 22.0), Eyes - FVector(0.0, 0.0, 16.0), 46.0f, 42.0f},
		{TEXT("K~Yah. Aku kecil lagi."), TEXT("D?Mau di luar terus?"), TEXT("K Pengen. Tapi kamu nyetir rumahnya jelek.")});
	Shots.Add(MoveTemp(Small));
	FRdtShot Idea = Film(6.0, {Room(130.0, -40.0, 140.0), Room(165.0, -30.0, 136.0), Room(380.0, 60.0, 96.0), Room(380.0, 60.0, 98.0), 50.0f, 46.0f},
		{TEXT("K Jembatannya putus, jalannya longsor. Tinggal lewat atas."), TEXT("D?Atas mana?"), TEXT("K+Selimut Nenek gede. Cerobongnya bolong. Tinggal panasnya."), TEXT("D!Kir. Jangan bilang..."), TEXT("K Harus panas yang awet. Air doang cepat dingin, kuah berminyak nggak."), TEXT("D+Sup Nenek! Sekalian sarapan!")});
	Idea.Share = 0.0;
	Shots.Add(MoveTemp(Idea));
	Game.PlayScene(TEXT("subuh"), MoveTemp(Shots), [this, Damar]
	{
		Damar->Watch.Reset();
		SceneSong = 0.0f;
		PrepareLate(EStoryBeat::Sup);
		FRdtScene::Place(Damar, FVector(1750.0, 0.0, 0.0), 0.0);
		Enter(EStoryBeat::Sup);
	});
}

void FRdtStory::SkipCooking()
{
	House.Soup.bHatch = House.Soup.bUmbrella = House.Soup.bSalt = House.Soup.bGrass = House.Soup.bCooked = true;
	House.Soup.Round = RdtCellar::Rounds;
	House.Soup.Leaves = FSoupSim::LeavesNeeded;
	House.Soup.Added = 3;
}

void FRdtStory::PlayHome()
{
	ADamarCharacter* Damar = House.Damar.Get();
	AKiranaCharacter* Kirana = House.Kirana.Get();
	UWorld* World = Game.GetWorld();
	if (ARdtHill* Hill = ARdtHill::Find(World))
	{
		Hill->SetLit(Hill->GetCount());
	}
	auto Cat = [this](const FVector& Spot, double Yaw, EOyen Mood, double Pace)
	{
		FOyenSim& Oyen = House.Memories.Oyen;
		Oyen.bRoused = true;
		Oyen.Mood = Mood;
		Oyen.Size = 1.0;
		Oyen.Roar = Oyen.Lean = 0.0;
		Oyen.Pace = Pace;
		Oyen.Yaw = Yaw;
		Oyen.Pos = FVector2D(Spot);
	};
	auto Grin = [Damar] { Damar->GetBody()->Mood = int32(ERdtMood::Happy); };
	TArray<FRdtShot> Shots;

	// 1. Keranjang Kakek akhirnya mau jalan. Difoto dari bawah, yang ada di belakangnya cuma langit pagi.
	constexpr double Big = 1.5;
	const FVector Rope(3600.0, -4200.0, 2600.0), Way = FVector(1.0, 0.0, 0.13).GetSafeNormal();
	const TSharedRef<TWeakObjectPtr<AStaticMeshActor>> Basket = MakeShared<TWeakObjectPtr<AStaticMeshActor>>();
	const TSharedRef<TWeakObjectPtr<AStaticMeshActor>> Cable = MakeShared<TWeakObjectPtr<AStaticMeshActor>>();
	const auto Ride = [Damar, Basket, Rope, Way](double Along, double Time)
	{
		const FVector Spot = Rope + Way * Along + FVector(0.0, 0.0, 3.0 * FMath::Sin(Time * 1.7));
		if (AStaticMeshActor* Car = Basket->Get())
		{
			Car->SetActorLocationAndRotation(Spot, FRotator(1.6 * FMath::Sin(Time * 1.3), 0.0, 1.2 * FMath::Sin(Time * 0.9)));
		}
		Damar->GetCharacterMovement()->SetMovementMode(MOVE_Flying);
		Damar->GetCharacterMovement()->Velocity = FVector::ZeroVector;
		Damar->SetActorLocationAndRotation(Spot + FVector(0.0, 0.0, -212.0 * Big + 98.0), FRotator(0.0, 20.0, 0.0), false, nullptr, ETeleportType::TeleportPhysics);
	};
	const auto Track = [Rope, Way](double Along, const FVector& Off, double Lower) { return Rope + Way * Along + Off - FVector(0.0, 0.0, Lower); };
	FRdtShot Lifts = Film(6.0, {Track(0.0, FVector(340.0, -640.0, -60.0), 0.0), Track(260.0, FVector(300.0, -720.0, -190.0), 0.0), Track(0.0, FVector::ZeroVector, 150.0), Track(300.0, FVector::ZeroVector, 145.0), 50.0f, 54.0f},
		{TEXT("D+Jalan! Dia jalan, Kir!"), TEXT("K+Dari semalam cuma kurang satu kucing!")});
	Lifts.FadeIn = 0.8f;
	Lifts.Begin = [this, World, Basket, Cable, Rope, Way]
	{
		SceneSong = 0.7f;
		SetStorm(0.0);
		SetMist(0.0);
		Resize(false);
		ApplySky();
		*Basket = Prop(World, TEXT("SM_KeranjangGantung"), FTransform(FRotator::ZeroRotator, Rope, FVector(Big)));
		*Cable = Prop(World, TEXT("SM_KabelKeranjang"), FTransform(Way.Rotation(), Rope + Way * 3600.0 + FVector(0.0, 0.0, 20.0), FVector(1.6, 2.0, 0.02)));
		House.Memories.Oyen.Pos = FVector2D(2600.0, 0.0);
		RdtAsset::Vary(World, TEXT("derit_halus"), 3, 0.8f, 0.0f, 0.9f);
	};
	Lifts.Act = [Ride, Grin](double Time) { Ride(50.0 * Time, Time); Grin(); };
	Shots.Add(MoveTemp(Lifts));
	FRdtShot Above = Film(7.0, {Track(500.0, FVector(420.0, -430.0, -160.0), 0.0), Track(700.0, FVector(400.0, -470.0, -170.0), 0.0), Track(500.0, FVector::ZeroVector, 170.0), Track(750.0, FVector::ZeroVector, 165.0), 46.0f, 48.0f},
		{TEXT("K?Itu di bawah pada ngapain?"), TEXT("D Nambal jembatan. Pakai bambu sisa tenda."), TEXT("K?Kamu yang minta?"), TEXT("D Nggak. ...Iya, sih. Tadi nitip pesan ke Pak Darto.")});
	Above.Act = [Ride](double Time) { Ride(500.0 + 40.0 * Time, Time + 6.0); };
	Above.FadeOut = 0.6f;
	Shots.Add(MoveTemp(Above));

	// 2. Pohon baikan: enam lampion kertas, satu kaleng.
	const FVector Peak(8130.0, 120.0, 0.0);
	FHitResult Ground;
	FCollisionQueryParams Skip;
	World->LineTraceSingleByChannel(Ground, Peak + FVector(0.0, 0.0, 3000.0), Peak - FVector(0.0, 0.0, 500.0), ECC_Visibility, Skip);
	const FVector Top = Ground.bBlockingHit ? Ground.ImpactPoint : Peak + FVector(0.0, 0.0, 600.0), Can = Top + FVector(95.0, 0.0, 205.0);
	const TSharedRef<TWeakObjectPtr<AStaticMeshActor>> Tin = MakeShared<TWeakObjectPtr<AStaticMeshActor>>();
	const TSharedRef<TWeakObjectPtr<AStaticMeshActor>> Key = MakeShared<TWeakObjectPtr<AStaticMeshActor>>();
	FRdtShot Tree = Film(6.0, {Top + FVector(-620.0, -420.0, 120.0), Top + FVector(-520.0, -360.0, 130.0), Top + FVector(60.0, 0.0, 400.0), Top + FVector(40.0, 0.0, 185.0), 62.0f, 52.0f},
		{TEXT("K Banyak banget lampionnya. Yang mana?"), TEXT("D Kertas, kertas, kertas... yang itu kok kaleng?"), TEXT("K+Nenek nggak percaya sama kertas!")});
	Tree.FadeIn = 0.8f;
	Tree.Begin = [this, World, Damar, Basket, Cable, Tin, Top, Can, Cat]
	{
		for (const TSharedRef<TWeakObjectPtr<AStaticMeshActor>>& Old : {Basket, Cable})
		{
			if (Old->IsValid())
			{
				(*Old)->Destroy();
			}
		}
		Damar->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
		Damar->SetActorLocationAndRotation(Top + FVector(0.0, 0.0, 98.0), FRotator::ZeroRotator, false, nullptr, ETeleportType::TeleportPhysics);
		Damar->Watch = Can;
		*Tin = Prop(World, TEXT("SM_Kaleng"), FTransform(FRotator(0.0, 0.0, 6.0), Can, FVector(1.1)));
		Prop(World, TEXT("SM_TaliGantung"), FTransform(FRotator::ZeroRotator, Can + FVector(0.0, 0.0, 20.0)));
		Cat(Top + FVector(-60.0, -110.0, 0.0), 0.0, EOyen::Following, 0.0);
	};
	Shots.Add(MoveTemp(Tree));
	FRdtShot Takes = Film(5.0, {Top + FVector(300.0, 170.0, 165.0), Top + FVector(265.0, 150.0, 168.0), Top + FVector(30.0, 0.0, 158.0), Top + FVector(25.0, 0.0, 162.0), 48.0f, 45.0f},
		{TEXT("K+Dapat! Masih mengkilap, Dam!"), TEXT("D~Kir. Pak Jago dari tadi diam.")});
	Takes.Begin = [World, Tin, Key, Top]
	{
		(*Tin)->Destroy();
		*Key = Prop(World, TEXT("SM_KunciKebun"), FTransform(FRotator(0.0, 60.0, 0.0), Top + FVector(72.0, 20.0, 196.0), FVector(0.7)));
		RdtAsset::Play(World, TEXT("dapat"), 0.9f);
		RdtAsset::Vary(World, TEXT("bentur_logam"), 3, 0.5f, 0.0f, 1.5f);
	};
	Takes.Act = [Grin](double) { Grin(); };
	Shots.Add(MoveTemp(Takes));

	// 3. Pak Jago mengaku. Mereka yang menyimpulkannya, bukan ia yang memberi tahu.
	const FVector HerFace = Room(380.0, 60.0, 118.0);
	const auto Creak = [this](float Pitch)
	{
		House.Jolt += FVector(0.0, 7.0, 4.0);
		RdtAsset::Vary(Game.GetWorld(), TEXT("derit_halus"), 3, 0.9f, 0.0f, Pitch);
	};
	FRdtShot Asks = Film(6.0, {HerFace + FVector(-215.0, -75.0, 6.0), HerFace + FVector(-170.0, -60.0, 2.0), HerFace + FVector(0.0, 0.0, -14.0), HerFace + FVector(0.0, 0.0, -10.0), 50.0f, 46.0f},
		{TEXT("K Pak Jago. Yang di dalam rumah kamu tahu semua. Yang di luar salah terus."), TEXT("J Ayam kaleng kan kupingnya cuma satu."), TEXT("K?Kamu ini ayamnya, atau rumahnya?")});
	Asks.Share = 0.0;
	Asks.Begin = [Kirana, Key]
	{
		(*Key)->Destroy();
		FRdtScene::Place(Kirana, Room(380.0, 60.0, 0.0), 180.0);
	};
	Asks.Act = [Kirana](double Time) { Kirana->Watch = Room(150.0 + 40.0 * FMath::Sin(Time * 0.9), 25.0 + 110.0 * FMath::Sin(Time * 0.8), 215.0); };
	Shots.Add(MoveTemp(Asks));
	FRdtShot Tells = Film(7.0, {FVector::ZeroVector, FVector::ZeroVector, FVector::ZeroVector, FVector::ZeroVector, 40.0f, 36.0f},
		{TEXT("J ..."), TEXT("J~Rumahnya. Dari dulu."), TEXT("J~Amplopnya aku tahu. Kuitansinya juga. Aku diam aja, takut kalian ribut, terus aku yang dijual."), TEXT("D~Kami tetap ribut, sih."), TEXT("J+Iya. Nggak ngaruh ternyata.")});
	Tells.Track = [this](FRdtMove& Camera)
	{
		const FVector Comb = ARdtValley::GetVane(House);
		Camera.From = Comb + FVector(150.0, -95.0, 18.0);
		Camera.To = Comb + FVector(112.0, -70.0, 10.0);
		Camera.LookFrom = Camera.LookTo = Comb;
	};
	Tells.Begin = [Creak] { Creak(0.8f); };
	Tells.FadeOut = 0.7f;
	Shots.Add(MoveTemp(Tells));

	// 4. Pulang. Kunci diputar dari luar, palang didorong dari dalam, dan rumahnya menarik napas sampai sebesar dulu.
	const FVector His(-330.0, -30.0, 0.0), BackLow(-430.0, -560.0, 92.0), Porch(545.0, -330.0, 0.0);
	FRdtShot Count = Film(5.5, {FVector(180.0, -520.0, 150.0), FVector(200.0, -470.0, 145.0), FVector(560.0, -40.0, 60.0), FVector(560.0, -40.0, 60.0), 50.0f, 46.0f},
		{TEXT("D Siap? Aku muter dari luar."), TEXT("K Aku dorong dari dalam."), TEXT("D Satu."), TEXT("K Dua.")});
	Count.Track = [this](FRdtMove& Camera)
	{
		const FVector Small = House.House->GetActorLocation();
		Camera.From = Small + FVector(-330.0, 210.0, 150.0);
		Camera.To = Small + FVector(-270.0, 180.0, 130.0);
		Camera.LookFrom = Camera.LookTo = Small + FVector(-15.0, -30.0, 38.0);
	};
	Count.FadeIn = 0.9f;
	Count.Begin = [this, Damar, Cat]
	{
		SceneSong = 0.35f;
		ShowVillage(false);
		for (const TWeakObjectPtr<AActor>& Thing : VillageThings)
		{
			if (Thing.IsValid())
			{
				Thing->SetActorHiddenInGame(false);
			}
		}
		VillageThings.Reset();
		House.House->GoHome();
		Damar->GetBody()->HoldAlpha = 0.0f;
		House.HouseSize = UHouseStateSubsystem::HouseScale;
		const FVector Small = House.House->GetActorLocation();
		FRdtScene::Place(Damar, Small + FVector(-50.0, -105.0, 0.0), 65.0);
		Damar->Watch = Small;
		Cat(Small + FVector(60.0, -190.0, 0.0), 110.0, EOyen::Following, 0.0);
	};
	Shots.Add(MoveTemp(Count));
	FRdtShot Grows = Film(6.0, {BackLow + FVector(50.0, 14.0, 4.0), BackLow + FVector(-60.0, -30.0, 40.0), FVector(700.0, -130.0, 150.0), FVector(740.0, -100.0, 260.0), 51.0f, 58.0f}, {TEXT("J!Awas kaki, Dam! Aku mau gede lagi!")});
	Grows.Shake = 0.3f;
	Grows.Begin = [this, World, Damar, His, Cat]
	{
		FRdtScene::Place(Damar, His, 0.0);
		Damar->Watch = House.House->GetActorLocation() + FVector(0.0, 0.0, 260.0);
		Cat(His + FVector(-70.0, 120.0, 0.0), 0.0, EOyen::Following, 0.0);
		RdtAsset::Vary(World, TEXT("bentur_logam"), 3, 0.9f, 0.0f, 1.1f);
	};
	Grows.Act = [this, World, Before = 0.0](double Time) mutable
	{
		constexpr double Beats[] = {1.0, 1.9, 2.8};
		constexpr double Sizes[] = {0.05, 0.16, 0.45, 1.0};
		double Size = Sizes[0];
		for (int32 Index = 0; Index < 3; ++Index)
		{
			Size = FMath::Lerp(Size, Sizes[Index + 1], FMath::SmoothStep(Beats[Index], Beats[Index] + 0.3, Time));
			if (Before < Beats[Index] && Time >= Beats[Index] && Time < 100.0)
			{
				RdtAsset::Play(World, TEXT("menyusut"), 0.9f, 0.9f - 0.12f * Index);
				ARdtPuffs::Dust(World, House.House->GetActorLocation() + FVector(0.0, 0.0, 30.0), FVector(120.0 + 120.0 * Index, 160.0 + 180.0 * Index, 20.0), 18, 34.0f, 190.0f);
				RdtPad::Rumble(House.Damar.Get(), 0.7f, 0.3f);
			}
		}
		House.HouseSize = Size;
		Before = Time;
	};
	Shots.Add(MoveTemp(Grows));
	const FVector HerStand(215.0, -335.0, 0.0), HisStand(190.0, -495.0, 0.0);
	FRdtShot Out = Film(6.0, {FVector(-190.0, -470.0, 150.0), FVector(-150.0, -450.0, 148.0), FVector(330.0, -385.0, 118.0), FVector(205.0, -415.0, 122.0), 54.0f, 48.0f},
		{TEXT("K~...Hai."), TEXT("D~Hai."), TEXT("D Kamu lebih pendek dari yang kuingat."), TEXT("K!Kamu yang ketinggian!")});
	Out.Begin = [this, World, Damar, Kirana, Porch, HisStand]
	{
		House.HouseSize = 1.0;
		House.bOutside = true;
		SceneSong = 0.8f;
		RdtAsset::Play(World, TEXT("brak"), 0.5f, 1.3f);
		FRdtScene::Place(Damar, HisStand, 0.0);
		Kirana->Watch.Reset();
		FRdtScene::Place(Kirana, Porch, 180.0);
	};
	Out.Act = [Damar, Kirana, HerStand, Grin](double)
	{
		FRdtScene::Walk(Kirana, HerStand, 0.75);
		Damar->Watch = Kirana->GetActorLocation() + FVector(0.0, 0.0, 50.0);
		Kirana->Watch = Damar->GetActorLocation() + FVector(0.0, 0.0, 60.0);
		FRdtScene::Face(Damar, Kirana->GetActorLocation());
		Grin();
	};
	Shots.Add(MoveTemp(Out));

	// 5. Pak Surya dan ibunya. Jawabannya belum ada, dan itu boleh.
	const FVector Surya(-640.0, -20.0, 0.0), Ratmi(-600.0, -110.0, 0.0);
	const auto Settle = [Damar, Kirana, HisStand, HerStand](const FVector& Look)
	{
		Damar->Watch = Look;
		Kirana->Watch = Look;
		FRdtScene::Face(Damar, Look);
		FRdtScene::Face(Kirana, Look);
	};
	FRdtShot Guests = Film(8.0, {FVector(430.0, -520.0, 190.0), FVector(330.0, -478.0, 180.0), FVector(-560.0, -60.0, 95.0), FVector(-560.0, -60.0, 105.0), 48.0f, 40.0f},
		{TEXT("D Itu Pak Surya. Yang mau beli."), TEXT("K?Yang di sebelahnya... Bu Ratmi, ya? Yang di foto sama Nenek?"), TEXT("K+Dia ngangguk! Yang nyanyi tadi itu dia, Dam!")});
	Guests.FadeIn = 0.7f;
	Guests.Begin = [this, World, Damar, Kirana, HisStand, HerStand, Surya, Ratmi]
	{
		FRdtScene::Place(Damar, HisStand, 180.0);
		FRdtScene::Place(Kirana, HerStand, 180.0);
		Prop(World, TEXT("SM_WargaB"), FTransform(FRotator(0.0, -10.0, 0.0), Surya, FVector(1.06)));
		Prop(World, TEXT("SM_WargaC"), FTransform(FRotator(0.0, -4.0, 0.0), Ratmi, FVector(0.9)));
		if (ARdtTitip* Titip = ARdtTitip::Find(World))
		{
			Titip->SetFarewell(true);
		}
		for (ARdtFolk* Person : TActorRange<ARdtFolk>(World))
		{
			Person->SetActorHiddenInGame(false);
		}
		RdtAsset::Play(World, TEXT("tuntas"), 0.4f, 0.75f);
	};
	const auto Crowd = [World] { Gather(World, FVector(-700.0, -40.0, 0.0), FVector(200.0, -410.0, 120.0), {FVector(0.0, 130.0, 0.0), FVector(20.0, -190.0, 0.0), FVector(60.0, 210.0, 0.0)}, {EFolkPose::Rest, EFolkPose::Rest, EFolkPose::Wave}); };
	Guests.Act = [Settle, Crowd, Surya](double) { Crowd(); Settle(Surya + FVector(0.0, 0.0, 140.0)); };
	Shots.Add(MoveTemp(Guests));
	FRdtShot Answer = Film(6.0, {FVector(-170.0, -405.0, 150.0), FVector(-140.0, -407.0, 150.0), FVector(200.0, -415.0, 125.0), FVector(200.0, -415.0, 128.0), 46.0f, 43.0f},
		{TEXT("D Pak, maaf. Kami belum bisa jawab hari ini."), TEXT("K Minggu depan, jam delapan. Kami ngobrol dulu berdua."), TEXT("D+Boleh, katanya.")});
	Answer.Act = [Settle, Surya](double) { Settle(Surya + FVector(0.0, 0.0, 140.0)); };
	Shots.Add(MoveTemp(Answer));

	// Rumah yang sering celaka pulang penuh tambalan, dan Pak Surya melihatnya.
	const int32 Scars = Game.GetScars();
	FRdtShot Mended = Film(6.5, {FVector(300.0, -760.0, 330.0), FVector(390.0, -720.0, 360.0), FVector(860.0, -90.0, 500.0), FVector(880.0, -60.0, 520.0), 46.0f, 40.0f}, {});
	Mended.Lines = Scars < 3 ? TArray<const TCHAR*>{TEXT("K+Rumahnya masih utuh, Dam. Kita bawa keliling semalaman."), TEXT("D+Jangan bilang-bilang. Nanti jatuh gentengnya.")}
		: Scars < 10 ? TArray<const TCHAR*>{TEXT("D~Nambah tambalan, deh. Yang itu waktu aku kecebur."), TEXT("K Yang sebelahnya waktu aku. Impas.")}
		: TArray<const TCHAR*>{TEXT("K~Gentengnya habis, Dam. Isinya tambalan semua."), TEXT("D~Pak Surya nawar turun, nih, kayaknya."), TEXT("K+Bagus. Biar nggak jadi beli.")};
	Mended.Act = [Settle](double) { Settle(FVector(870.0, -60.0, 420.0)); };
	Shots.Add(MoveTemp(Mended));

	// 6. Papan yang membuat mereka bertengkar. Tulisannya miring, sama seperti semua catatan di dapur.
	const FVector Sign(120.0, -255.0, 119.0), Fore(-0.87, -0.49, 0.0);
	FRdtShot Board = Film(8.0, {Sign + Fore * 330.0 + FVector(0.0, 0.0, 20.0), Sign + Fore * 175.0 + FVector(0.0, 0.0, 6.0), Sign + FVector(0.0, 0.0, 10.0), Sign, 50.0f, 46.0f},
		{TEXT("K?Tulisannya miring. Ini bukan tulisanmu, Dam."), TEXT("D~Tulisan Nenek. Papannya kutemu di gudang, udah jadi."), TEXT("K~Berarti Nenek juga pernah capek."), TEXT("K Kardusnya masih ada yang kosong, kan?")});
	Board.FadeIn = 0.8f;
	Board.Begin = [this, Damar, Kirana]
	{
		FRdtScene::Place(Damar, FVector(330.0, -480.0, 0.0), 120.0);
		FRdtScene::Place(Kirana, FVector(330.0, -80.0, 0.0), -120.0);
	};
	Shots.Add(MoveTemp(Board));
	FRdtShot Chalk = Film(4.5, {Sign + Fore * 195.0 + FVector(0.0, 0.0, 16.0), Sign + Fore * 225.0 + FVector(0.0, 0.0, 18.0), Sign + FVector(0.0, 0.0, 18.0), Sign + FVector(0.0, 0.0, 18.0), 48.0f, 50.0f}, {TEXT("K+Nah. Belum.")});
	Chalk.Begin = [this, World]
	{
		RdtAsset::Vary(World, TEXT("bentur_kayu"), 3, 0.4f, 0.0f, 1.6f);
		// Sobekan kardus "KENANGAN" dipaku di atas papannya, jadi terbaca: belum dijual.
		for (AStaticMeshActor* Thing : TActorRange<AStaticMeshActor>(World))
		{
			if (GetNameSafe(Thing->GetStaticMeshComponent()->GetStaticMesh()) == TEXT("SM_PapanJual"))
			{
				const FTransform At = Thing->GetActorTransform();
				const FQuat Tilted = At.GetRotation() * FQuat(FRotator(0.0, 0.0, 5.0));
				AStaticMeshActor* Strip = World->SpawnActor<AStaticMeshActor>(At.TransformPosition(FVector(5.0, 0.0, 163.0)), Tilted.Rotator());
				Strip->SetMobility(EComponentMobility::Movable);
				Strip->GetStaticMeshComponent()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
				Strip->GetStaticMeshComponent()->SetMaterial(0, RdtAsset::Material(TEXT("MI_Kardus")));
				Strip->SetActorScale3D(FVector(0.012, 0.92, 0.27));
				ATextRenderActor* Word = World->SpawnActor<ATextRenderActor>(At.TransformPosition(FVector(6.2, 0.0, 163.0)), Tilted.Rotator());
				Word->GetTextRender()->SetMobility(EComponentMobility::Movable);
				UTextRenderComponent* Text = Word->GetTextRender();
				Text->SetText(FText::FromString(TEXT("BELUM")));
				Text->SetHorizontalAlignment(EHTA_Center);
				Text->SetVerticalAlignment(EVRTA_TextCenter);
				Text->SetWorldSize(27.0f);
				Text->SetTextRenderColor(FColor(40, 26, 18));
				break;
			}
		}
	};
	Shots.Add(MoveTemp(Chalk));

	// 7. Sarapan, lalu genteng yang sama dengan menit pertama. Kali ini berdua.
	const FVector Mat(-120.0, -150.0, 1.0);
	FRdtShot Meal = Film(8.0, {FVector(-460.0, -520.0, 230.0), FVector(-420.0, -480.0, 215.0), Mat + FVector(0.0, 0.0, 60.0), Mat + FVector(0.0, 0.0, 70.0), 54.0f, 48.0f},
		{TEXT("M+Sarapan! Yang ini nggak kuantar diam-diam lagi!"), TEXT("R Saya catat. Kirana sudah pulang. Jaga malamnya bubar."), TEXT("U!Mbak! Jam empat, lho!"), TEXT("K+Iya, Cup! Busnya biar jalan sendiri."), TEXT("K?Kok tehku netes?")});
	Meal.FadeIn = 0.8f;
	Meal.Begin = [this, World, Damar, Kirana, Mat, Cat]
	{
		Prop(World, TEXT("SM_TikarRonda"), FTransform(FRotator(0.0, 20.0, 0.0), Mat, FVector(2.2, 1.6, 1.0)));
		Prop(World, TEXT("SM_Rantang"), FTransform(FRotator(0.0, 40.0, 0.0), Mat + FVector(10.0, 0.0, 2.0)));
		for (const FVector& Cup : {FVector(45.0, -30.0, 2.0), FVector(-20.0, -45.0, 2.0)})
		{
			Prop(World, TEXT("SM_Cangkir"), FTransform(FRotator::ZeroRotator, Mat + Cup));
		}
		FRdtScene::Place(Damar, Mat + FVector(-130.0, 40.0, 0.0), 0.0);
		FRdtScene::Place(Kirana, Mat + FVector(120.0, -60.0, 0.0), 160.0);
		Damar->Watch = Mat;
		Kirana->Watch = Mat;
		Cat(Mat + FVector(30.0, 110.0, 0.0), -90.0, EOyen::Following, 0.0);
	};
	Meal.Act = [World, Mat, Grin](double)
	{
		Grin();
		Gather(World, Mat, Mat + FVector(-60.0, 0.0, 110.0), {FVector(-20.0, 165.0, 0.0), FVector(145.0, 110.0, 0.0), FVector(195.0, 20.0, 0.0)}, {EFolkPose::Rest, EFolkPose::Write, EFolkPose::Wave});
	};
	Shots.Add(MoveTemp(Meal));
	FRdtShot Roof = Film(9.0, {FVector(-330.0, -430.0, 170.0), FVector(-900.0, -700.0, 760.0), FVector(300.0, -150.0, 330.0), FVector(800.0, -60.0, 300.0), 52.0f, 60.0f},
		{TEXT("D Genteng kita bolong lagi."), TEXT("K?Kita?"), TEXT("D+Kita."), TEXT("K+Ya udah. Kamu yang naik, aku yang ngoper.")});
	Roof.Begin = [Damar, Kirana]
	{
		const FVector Eaves(800.0, -60.0, 470.0);
		Damar->Watch = Eaves;
		Kirana->Watch = Eaves;
	};
	Roof.Act = [Damar, Kirana](double)
	{
		FRdtScene::Face(Damar, FVector(800.0, -60.0, 0.0));
		FRdtScene::Face(Kirana, FVector(800.0, -60.0, 0.0));
	};
	Roof.FadeOut = 1.8f;
	Shots.Add(MoveTemp(Roof));
	Game.PlayScene(TEXT("pulang"), MoveTemp(Shots), [this] { Game.FinishStory(); });
}
