// Tangga Air: jalan ke kampung naik lewat undakan setinggi dada, jadi rumahnya dinaikkan rakit lewat tiga bak air peninggalan Kakek. Di ujungnya semua pintu airnya mereka tutup, dan itulah yang membuat parit kampung meluap.
#include "GameFramework/CharacterMovementComponent.h"
#include "HouseCarried.h"
#include "RdtBak.h"
#include "RdtCharacters.h"
#include "RdtGameMode.h"
#include "RdtPad.h"
#include "RdtPuffs.h"
#include "RdtScene.h"
#include "RdtSound.h"
#include "RdtStory.h"
#include "RdtTrail.h"
#include "RumahDiTangan.h"

namespace
{
	FVector At(double X, double Y, double Z) { return ARdtBak::At(X, Y, Z); }

	FRdtShot Film(double Length, const FRdtMove& Camera, std::initializer_list<const TCHAR*> Lines = {})
	{
		FRdtShot Shot;
		Shot.Length = Length;
		Shot.Camera = Camera;
		Shot.Lines = Lines;
		return Shot;
	}
}

void FRdtStory::PrepareBak(int32 Rest)
{
	ARdtBak::Build(Game.GetWorld());
	const int32 Chamber = FMath::Clamp(Rest - 1, -1, FBakSim::Chambers);
	House.Bak.StartAt(Chamber);
	House.BakNow = FBakInput();
	House.bAttic = House.bGutter = House.bSwapped = false;
	House.Tilt = FVector2D::ZeroVector;
	House.Water = FWaterSim();
	MendFloor();
	ADamarCharacter* Damar = House.Damar.Get();
	Damar->EndToil();
	Damar->GetCharacterMovement()->StopMovementImmediately();
	Damar->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
	Damar->SetActorLocationAndRotation(UHouseStateSubsystem::BakOrigin + ARdtBak::GetStart(Chamber) + FVector(0.0, 0.0, 99.0), FRotator::ZeroRotator, false, nullptr, ETeleportType::TeleportPhysics);
	Damar->GetController()->SetControlRotation(FRotator(-14.0, Chamber < 0 ? 12.0 : 0.0, 0.0));
	House.Kirana->SetActorLocation(UHouseStateSubsystem::InteriorOrigin + FVector(40.0, 40.0, 99.0), false, nullptr, ETeleportType::TeleportPhysics);
	if (Chamber >= 0)
	{
		Done.Append({TEXT("lihat tangga air"), TEXT("masuk bak"), TEXT("air naik")});
	}
	else if (!House.bCarried)
	{
		House.House->AttachToCarrier(Damar, true);
	}
}

void FRdtStory::EnterBak()
{
	SetNight();
	BakWait = 0.0;
}

void FRdtStory::TickBak(float DeltaTime)
{
	if (Once(TEXT("lihat tangga air")))
	{
		PlayBak();
		return;
	}
	EBakEvent Event;
	while (House.Bak.Take(Event))
	{
		HearBak(Event);
		if (Game.GetScene())
		{
			return;
		}
	}
	const FBakSim& Sim = House.Bak;
	BakWait += DeltaTime;
	if (Lines.Num() > 0 || Sim.Sunk >= 0.0)
	{
		return;
	}
	const double Pour = Sim.GetPour();
	if (Sim.bLoaded && Once(TEXT("rumah di rakit")))
	{
		BakWait = 0.0;
		Say({TEXT("K!Eh, eh. Goyang."), TEXT("D Namanya juga ngambang. Kamu jangan lari-lari dulu."), TEXT("D Talinya kuambil, ya. Kutarik dari darat.")});
	}
	else if (House.GetRain() > 0.35 && Sim.Ship < 0.2 && Once(TEXT("hujan deras")))
	{
		Say({TEXT("K!Dam, hujan! Deras banget!"), TEXT("D Tenang. Gentengnya kan udah kutambal."), TEXT("K ...Netes, Dam."), TEXT("D~Pindah lagi dia.")});
	}
	else if (Pour > 0.4 && FMath::Abs(Sim.Roll) > 0.3 && Once(TEXT("air jatuh")))
	{
		Say({TEXT("K!Airnya numpahin rumah sebelah kanan!"), TEXT("D Pindah ke kiri, Kir. Biar rata.")});
	}
	else if (Sim.Ship > 0.22 && Sim.Chamber < FBakSim::Chambers && Once(TEXT("lantai basah")))
	{
		Say({TEXT("K Lantainya basah semua. Ada gayung, nih, dekat pintu kucing."), TEXT("D Timba, Kir. Makin penuh makin berat nariknya.")});
	}
	else if (Sim.Chamber == 1 && Pour > 0.4 && Sim.Fill[1] > 0.55 && Once(TEXT("air pindah")))
	{
		Say({TEXT("K!Sekarang pindah ke kiri! Airnya plin-plan!"), TEXT("D Papannya emang melenceng dari dulu.")});
	}
	else if (Sim.Chamber == FBakSim::Chambers && Sim.Ship > FBakSim::Deep + 0.05 && Once(TEXT("air naik sendiri")))
	{
		Say({TEXT("K!Dam, airnya masuk sendiri sekarang! Lantainya udah di bawah!"), TEXT("D!Cukup, cukup! Pegangan, kutarik sekarang!")});
	}
	else if (Sim.Chamber == FBakSim::Chambers && !Sim.bUnder && BakWait > 13.0 && Done.Contains(TEXT("atap kejedot")) && Once(TEXT("bikin berat")))
	{
		Say({TEXT("K Tadi waktu airnya banyak, rumahnya turun, kan?"), TEXT("D~Kir. Jangan bilang..."), TEXT("K+Diisi lagi! Dari pintu kucing!"), TEXT("D Baru aja kamu keringin.")});
	}
}

void FRdtStory::HearBak(EBakEvent Event)
{
	UWorld* World = Game.GetWorld();
	const FBakSim& Sim = House.Bak;
	const ADamarCharacter* Damar = House.Damar.Get();
	const AKiranaCharacter* Kirana = House.Kirana.Get();
	const FVector Here = House.House->GetActorLocation();
	switch (Event)
	{
	case EBakEvent::Opened:
		RdtAsset::Vary(World, TEXT("bentur_kayu"), 3, 0.6f, 0.0f, 0.7f);
		RdtPad::Rumble(Damar, 0.35f, 0.12f);
		if (Sim.Chamber == FBakSim::Chambers - 1 && Once(TEXT("ditahan")))
		{
			Interrupt({TEXT("D Kebuka. Yang ini seret banget, gigi engkolnya tinggal separuh.")});
		}
		break;
	case EBakEvent::Shut:
		RdtAsset::Vary(World, TEXT("bentur_kayu"), 3, 0.9f, 0.0f, 0.6f);
		RdtPad::Rumble(Damar, 0.5f, 0.15f);
		if (Sim.Chamber == 1 && Once(TEXT("engkol seberang")))
		{
			Say({TEXT("D Engkol berikutnya di seberang."), TEXT("K?Kamu nyeberangnya gimana?"), TEXT("D Lewat atas pintunya. Kan udah ketutup.")});
		}
		break;
	case EBakEvent::Rush:
		if (Once(TEXT("air lewat")))
		{
			Interrupt({TEXT("D?Kok airnya lewat doang? Baknya nggak penuh-penuh."), TEXT("K?Pintu yang di belakangku udah ditutup belum?")});
		}
		break;
	case EBakEvent::Level:
		RdtAsset::Play(World, TEXT("dapat"), 0.35f, 1.0f);
		BakWait = 0.0;
		if (Once(TEXT("air naik")))
		{
			Interrupt({TEXT("K+Dindingnya turun! Eh, bukan. Aku yang naik!"), TEXT("D+Sejajar! Gini doang ternyata cara Kakek.")});
		}
		break;
	case EBakEvent::Passed:
		RdtAsset::Vary(World, TEXT("derit_halus"), 3, 0.5f, 0.0f, 0.8f);
		BakWait = 0.0;
		Game.GetProgress()->NightRest = Sim.Chamber + 1;
		Game.GetProgress()->Store();
		if (Sim.Chamber == 0 && Once(TEXT("masuk bak")))
		{
			Say({TEXT("D Masuk. Tutup yang belakang dulu, baru buka yang depan."), TEXT("K?Hafal banget."), TEXT("D Dulu tugasku duduk di karung, teriak \"tutup\".")});
		}
		else if (Sim.Chamber == FBakSim::Chambers && Once(TEXT("saluran atas")))
		{
			Say({TEXT("K+Udah di atas! Sampai!"), TEXT("D Belum. Arusnya ngelawan. Jangan kulepas talinya.")});
		}
		break;
	case EBakEvent::Bump:
		RdtAsset::Vary(World, TEXT("bentur_kayu"), 3, 0.5f, 0.0f, 0.9f);
		RdtPad::Rumble(Kirana, 0.3f, 0.12f);
		House.Quake = FMath::Max(House.Quake, 0.15);
		break;
	case EBakEvent::Aground:
		RdtAsset::Play(World, TEXT("geser"), 0.6f, 0.7f);
		RdtPad::Rumble(Damar, 0.4f, 0.2f);
		if (Once(TEXT("kandas")))
		{
			Interrupt({TEXT("D Kandas. Berat banget, Kir."), TEXT("K!Heh."), TEXT("D Airnya, maksudku.")});
		}
		break;
	case EBakEvent::Slip:
		RdtAsset::Play(World, TEXT("derit"), 0.7f, 0.8f);
		if (Once(TEXT("pintu ompong")))
		{
			Interrupt({TEXT("D!Lah, turun lagi! Kalau engkolnya kulepas, pintunya merosot."), TEXT("K?Terus yang narik rakit siapa?"), TEXT("D Tanganku cuma dua. Nih, tali tambatnya kulempar ke pintu kucing.")});
		}
		break;
	case EBakEvent::Roof:
		RdtAsset::Vary(World, TEXT("bentur_kayu"), 3, 0.8f, 0.0f, 1.0f);
		RdtPad::Rumble(Kirana, 0.5f, 0.15f);
		House.Quake = FMath::Max(House.Quake, 0.3);
		if (!Sim.bUnder && Once(TEXT("atap kejedot")))
		{
			BakWait = 0.0;
			Interrupt({TEXT("K!Duk! Atapnya kejedot!"), TEXT("D Jembatannya kerendahan."), TEXT("K?Atau rumahnya yang ketinggian?")});
		}
		break;
	case EBakEvent::Under:
		RdtAsset::Play(World, TEXT("dapat"), 0.4f, 1.05f);
		BakWait = 0.0;
		if (Once(TEXT("lolos jembatan")))
		{
			Interrupt({TEXT("K+Lolos! Tipis banget!"), TEXT("D Tahan dulu sampai lewat. Habis itu timba, di depan dangkal.")});
		}
		break;
	case EBakEvent::Slop:
		RdtAsset::Play(World, TEXT("cebur"), 0.5f, 1.25f);
		RdtPad::Rumble(Kirana, 0.4f, 0.2f);
		ARdtPuffs::Splash(World, UHouseStateSubsystem::InteriorOrigin + FVector(Sim.Roll > 0.0 ? 430.0 : -430.0, -200.0, 90.0), 40.0f, 12, 9.0f, 190.0f);
		if (Once(TEXT("air masuk jendela")))
		{
			Interrupt({TEXT("K!Masuk dari jendela! Rumahnya miring!"), TEXT("D Lari ke sisi yang naik, Kir!")});
		}
		break;
	case EBakEvent::Scoop:
		RdtAsset::Play(World, TEXT("cebur"), 0.3f, FMath::FRandRange(1.55f, 1.8f));
		ARdtPuffs::Splash(World, Here + FVector(0.0, Sim.Roll > 0.0 ? 34.0 : -34.0, 6.0), 9.0f, 6, 4.0f, 90.0f);
		RdtPad::Rumble(Kirana, 0.12f, 0.05f);
		break;
	case EBakEvent::Tug:
		RdtAsset::Vary(World, TEXT("derit_halus"), 3, 0.35f, 0.0f, 1.2f);
		RdtPad::Rumble(Kirana, 0.25f, 0.08f);
		if (Once(TEXT("tarik sendiri")))
		{
			Say({TEXT("K+Rumahnya maju! Aku narik rumah!"), TEXT("D Iya, tapi cepetan. Tanganku gemetar.")});
		}
		break;
	case EBakEvent::Sink:
		RdtAsset::Play(World, TEXT("cebur"), 0.9f, 0.7f);
		RdtPad::Rumble(Kirana, 0.8f, 0.4f);
		RdtPad::Rumble(Damar, 0.4f, 0.3f);
		House.Quake = FMath::Max(House.Quake, 0.4);
		ARdtPuffs::Splash(World, Here, 90.0f, 26, 16.0f, 240.0f);
		House.Kirana->GoOut(EOut::Drown);
		if (Once(TEXT("rumah tenggelam")))
		{
			Interrupt({TEXT("K!Dam! Airnya nggak berhenti!"), TEXT("D!Kirana! Tahan napas! Airnya kubuang!")});
		}
		break;
	case EBakEvent::Done:
		RdtAsset::Vary(World, TEXT("bentur_kayu"), 3, 0.6f, 0.0f, 0.8f);
		BakWait = 0.0;
		Say({TEXT("D Mentok. Turun sini aja, jalannya udah kelihatan.")});
		break;
	default:
		break;
	}
}

void FRdtStory::PlayBak()
{
	Hush();
	SceneSong = 0.4f;
	ADamarCharacter* Damar = House.Damar.Get();
	TArray<FRdtShot> Shots;
	FRdtShot Comes = Film(5.5, {At(120.0, -330.0, 190.0), At(170.0, -300.0, 170.0), At(-190.0, 40.0, 120.0), At(20.0, 150.0, 110.0), 56.0f, 50.0f},
		{TEXT("D Kampungnya di atas situ. Jalannya undakan batu."), TEXT("K?Setinggi dada kamu. Bisa sambil bawa rumah?"), TEXT("D Nggak.")});
	Comes.FadeIn = 0.9f;
	Comes.Begin = [Damar] { FRdtScene::Place(Damar, At(-250.0, 20.0, 30.0), 10.0); };
	Comes.Act = [Damar](double) { FRdtScene::Walk(Damar, At(60.0, 235.0, 30.0), 0.42); };
	Shots.Add(MoveTemp(Comes));
	Shots.Add(Film(6.5, {At(60.0, -60.0, 210.0), At(420.0, 40.0, 520.0), At(700.0, 0.0, 130.0), At(1700.0, 0.0, 420.0), 60.0f, 54.0f},
		{TEXT("D Kakek dulu naikin karung padi lewat air. Bak satu, bak dua, terus sampai atas."), TEXT("K?Air bisa naik tangga?"), TEXT("D Kalau pintunya ditutup satu-satu, bisa.")}));
	Shots.Add(Film(4.5, {At(200.0, 330.0, 150.0), At(230.0, 310.0, 120.0), At(330.0, 90.0, 10.0), At(330.0, 90.0, 10.0), 48.0f, 44.0f},
		{TEXT("D Rakitnya masih ada. Gedebok pisang."), TEXT("K?Rumahnya muat?"), TEXT("D~...Muat. Dipas-pasin.")}));
	Game.PlayScene(TEXT("tangga air"), MoveTemp(Shots), [this, Damar]
	{
		SceneSong = 0.0f;
		FRdtScene::Place(Damar, At(60.0, 235.0, 30.0), 10.0);
		Damar->GetController()->SetControlRotation(FRotator(-14.0, -6.0, 0.0));
	});
}

void FRdtStory::LiftFromRaft()
{
	House.House->AttachToCarrier(House.Damar.Get(), false);
	House.Water = FWaterSim();
	RdtAsset::Vary(Game.GetWorld(), TEXT("derit_halus"), 3, 0.5f, 0.0f, 0.9f);
	PlayBakDone();
}

void FRdtStory::PlayBakDone()
{
	Hush();
	ADamarCharacter* Damar = House.Damar.Get();
	const double Side = Damar->GetActorLocation().Y > UHouseStateSubsystem::BakOrigin.Y ? 1.0 : -1.0;
	TArray<FRdtShot> Shots;
	FRdtShot Look = Film(5.0, {At(3010.0, 70.0 * Side, 640.0), At(2990.0, 60.0 * Side, 620.0), At(2700.0, 235.0 * Side, 590.0), At(2700.0, 235.0 * Side, 590.0), 52.0f, 46.0f},
		{TEXT("K+Kita naik tangga pakai rumah."), TEXT("D Pintu airnya udah kututup semua. Rapi.")});
	Look.Begin = [Damar, Side] { FRdtScene::Place(Damar, At(2700.0, 262.0 * Side, 480.0), 0.0); };
	Shots.Add(MoveTemp(Look));
	FRdtShot Back = Film(6.0, {At(2860.0, 330.0 * Side, 760.0), At(2900.0, 330.0 * Side, 800.0), At(2100.0, 0.0, 440.0), At(1500.0, 0.0, 300.0), 58.0f, 54.0f},
		{TEXT("K?Terus airnya ke mana, kalau semua ditutup?"), TEXT("D~Ke... parit, kali."), TEXT("K?Kali?"), TEXT("D Kali.")});
	Back.Act = [Damar, Side](double) { FRdtScene::Walk(Damar, At(3080.0, 225.0 * Side, 480.0), 0.4); };
	Back.FadeOut = 0.5f;
	Shots.Add(MoveTemp(Back));
	Game.PlayScene(TEXT("pintu ditutup"), MoveTemp(Shots), [this]
	{
		if (ARdtBak* Place = ARdtBak::Find(Game.GetWorld()))
		{
			Place->Leave();
		}
		TakeTrail(ETrail::Village, EStoryBeat::Titipan, [this] { ReachVillage(); });
	});
}

FString FRdtStory::GetBakObjective(bool bDamar) const
{
	const FBakSim& Sim = House.Bak;
	if (!Sim.bLoaded)
	{
		return bDamar ? TEXT("Taruh rumahnya di rakit pisang") : TEXT("Tunggu Damar naruh rumahnya di rakit");
	}
	if (Sim.bDone)
	{
		return bDamar ? TEXT("Angkat rumahnya dari rakit") : TEXT("Siap-siap diangkat lagi");
	}
	if (Sim.Chamber < 0)
	{
		return bDamar ? TEXT("Tarik rakitnya masuk ke bak pertama") : TEXT("Jaga rumahnya tetap rata");
	}
	if (Sim.Chamber == FBakSim::Chambers)
	{
		if (!Sim.bUnder && Done.Contains(TEXT("atap kejedot")))
		{
			return bDamar ? TEXT("Tarik rakitnya lewat kolong jembatan") : TEXT("Bikin rumahnya lebih pendek dari jembatan");
		}
		return bDamar ? TEXT("Tarik rakitnya sampai ujung saluran") : Sim.Ship > FBakSim::Heavy ? TEXT("Buang airnya sebelum kandas") : TEXT("Jaga rumahnya tetap ringan");
	}
	if (Sim.bLine && Sim.Chamber == FBakSim::Chambers - 1)
	{
		return bDamar ? TEXT("Tahan pintunya biar nggak merosot") : TEXT("Tarik rumahnya lewat pintu yang ditahan Damar");
	}
	return bDamar ? TEXT("Penuhi baknya, lalu tarik rakit ke bak berikutnya") : Sim.GetPour() > 0.1 ? TEXT("Jaga rumahnya tetap rata") : Sim.Ship > 0.1 ? TEXT("Timba air yang masuk") : TEXT("Bantu Damar lihat dari jendela");
}

TOptional<FVector> FRdtStory::GetBakGoal(bool bDamar) const
{
	const FBakSim& Sim = House.Bak;
	if (!bDamar)
	{
		return Sim.bLine && Sim.Chamber == FBakSim::Chambers - 1 && !Done.Contains(TEXT("tarik sendiri")) ? UHouseStateSubsystem::InteriorOrigin + ARdtBak::Flap + FVector(0.0, 30.0, 60.0) : TOptional<FVector>();
	}
	if (!Sim.bLoaded)
	{
		return At(330.0, 90.0, 40.0);
	}
	if (Sim.Chamber == 0 && !House.BakNow.bTow)
	{
		// Bak pertama tempat belajar. Selebihnya mereka sudah tahu urutannya.
		const int32 Next = Sim.Open[0] > 0.0 ? 0 : Sim.Open[1] < 1.0 ? 1 : -1;
		if (Next >= 0)
		{
			return UHouseStateSubsystem::BakOrigin + ARdtBak::GetCrank(Next) + FVector(0.0, 0.0, 130.0);
		}
	}
	return {};
}

TPair<FString, FString> FRdtStory::GetBakHow(bool bDamar) const
{
	using FHow = TPair<FString, FString>;
	const FBakSim& Sim = House.Bak;
	const ARdtBak* Place = ARdtBak::Find(Game.GetWorld());
	if (bDamar)
	{
		if (!Sim.bLoaded || Sim.bDone)
		{
			return FHow(TEXT("{P}"), Sim.bDone ? TEXT("dekati rakitnya, lalu angkat") : TEXT("dekati rakitnya, lalu taruh"));
		}
		return House.BakNow.bTow ? FHow(TEXT("{Jalan}"), TEXT("jalan buat menarik, lepas kalau mau memutar engkol")) : FHow(TEXT("{P}"), TEXT("di engkol buat memutar, di dekat rakit buat ambil tali"));
	}
	if (!Sim.bLoaded || Sim.bDone)
	{
		return FHow(FString(), TEXT("Sambil nunggu, lihat-lihat dulu"));
	}
	const ARdtBak::EUse Use = Place ? Place->FindUse() : ARdtBak::EUse::None;
	if (Sim.CanTug() || (Sim.CanHatch() && Done.Contains(TEXT("atap kejedot"))))
	{
		return FHow(TEXT("{E}"), Sim.CanTug() ? TEXT("tarik talinya di pintu kucing, berulang-ulang") : Use == ARdtBak::EUse::Fill ? TEXT("timba air masuk, berulang-ulang") : TEXT("cari tempat air bisa masuk"));
	}
	return Sim.GetPour() > 0.1 ? FHow(TEXT("{AD}"), TEXT("lari ke sisi yang naik")) : Sim.Ship > 0.1 ? FHow(TEXT("{E}"), TEXT("berdiri di sisi yang rendah, lalu timba")) : FHow(TEXT("{AD}"), TEXT("rumahnya miring ke arah kamu berdiri"));
}

TPair<const TCHAR*, const TCHAR*> FRdtStory::GetBakHint() const
{
	const FBakSim& Sim = House.Bak;
	if (!Sim.bLoaded)
	{
		return {TEXT("J Undakannya nggak bisa dipanjat sambil nggendong rumah, Dam."), TEXT("J Rakitnya di pinggir kolam. Rumahnya taruh di situ.")};
	}
	if (Sim.Chamber == FBakSim::Chambers)
	{
		return {TEXT("J Rumah yang ringan ngambangnya tinggi. Yang berat?"), TEXT("J Kir, lewat pintu kucing kamu bisa ngambil air dari luar.")};
	}
	if (Sim.Chamber == FBakSim::Chambers - 1)
	{
		return {TEXT("J Yang satu menahan pintu, yang satu menarik."), TEXT("J Talinya masuk lewat pintu kucing, Kir. Tarik dari situ.")};
	}
	return {TEXT("J Bak bocor nggak bakal penuh. Lihat pintu belakangnya."), TEXT("J Tutup belakang, buka depan, tunggu sejajar, baru ditarik.")};
}
