// Cerita bagian Tangga Ambruk: Kirana memanjat sisa tangga ke loteng, Damar melemparnya dengan melompat di antara barang Nenek.
#include "RdtCharacters.h"
#include "RdtGameMode.h"
#include "RdtMend.h"
#include "RdtScene.h"
#include "RdtSound.h"
#include "RdtStairs.h"
#include "RdtStory.h"

void FRdtStory::EnterStairs()
{
	StairsWait = LastWait = 0.0;
	Say({TEXT("K+Sampai dapur! Eh, gembok di langit-langit itu jatuh sendiri."),
		TEXT("D?Kamu apain?"),
		TEXT("K Nggak kuapa-apain. Lewat doang."),
		TEXT("J+Nah, gitu, dong! ...Eh. Maksudku, wah. Kok bisa, ya."),
		TEXT("K+Berarti lotengnya bisa dibuka! Aku naik, ya."),
		TEXT("D Bentar, aku cari tempat naruh rumah. Berat, tahu.")});
}

void FRdtStory::TickStairs(float DeltaTime)
{
	FStairSim& Sim = House.Stairs;
	const FVector Damar = House.Damar->GetActorLocation(), Feet = House.GetKiranaFeet();
	if (House.bUpper)
	{
		TickUpper(DeltaTime);
		return;
	}
	const ARdtStairs* Stairs = ARdtStairs::Find(Game.GetWorld());
	if (!Stairs)
	{
		return;
	}
	if (House.bAttic)
	{
		if (House.bNight)
		{
			LeaveYard();
			return;
		}
		Enter(EStoryBeat::Kincir);
		return;
	}
	// Gemboknya jatuh tepat saat Pak Jago menyebutnya. Yang melompati obrolan tetap mendapatkannya.
	if (!Sim.bOpen && (BeatTime > 4.2 || (BeatTime > 1.0 && Lines.Num() == 0)))
	{
		Sim.bOpen = true;
	}
	if (House.bStairs && Once(TEXT("ruang tangga")))
	{
		Interrupt({TEXT("K!Yah, tangganya rontok. Sisa potongan nempel di dinding."),
			TEXT("D?Kuat nggak diinjak?"),
			TEXT("K Yang nempel, kuat. Kalau jatuh... ada tumpukan cucian sih, di bawah.")});
	}

	// 1. Bordes pertama ketinggian: di sini lompat bareng dikenalkan.
	const RdtStairs::FLanding* Landings = RdtStairs::Landings;
	const bool bGround = House.Kirana->IsOnGround();
	const bool bShort = House.bStairs && bGround && Feet.X > 190.0 && Feet.X < 330.0 && Feet.Z > 170.0 && Feet.Z < 230.0;
	StairsWait = bShort ? StairsWait + DeltaTime : 0.0;
	if (StairsWait > 0.4 && Sim.Lifts == 0 && Once(TEXT("ketinggian")))
	{
		Interrupt({TEXT("K Yang itu ketinggian. Nggak nyampe."),
			TEXT("D?Aku bisa bantu apa dari sini?")});
	}
	if (Sim.Lifts > 0 && Once(TEXT("lempar")))
	{
		Interrupt({TEXT("K+Wiiii! Aku terbang!"), TEXT("D+Hahaha! Lagi, lagi!")});
	}
	if (Sim.bBell[0] && Once(TEXT("lonceng pertama")))
	{
		PlayOldHen();
		return;
	}

	// 2. Keranjang jemuran, lalu rak koper.
	if (Stairs->GetStand() == ARdtStairs::EStand::Basket && Sim.Basket > RdtStairs::BasketFrom - 40.0 && Once(TEXT("keranjang")))
	{
		Interrupt({TEXT("K Aku udah di keranjang. ...Nggak jalan."), TEXT("D Ya datar.")});
	}
	if (Stairs->GetStand() == ARdtStairs::EStand::Basket && Sim.Basket < RdtStairs::BasketTo + 60.0 && Once(TEXT("ujung kawat")))
	{
		Interrupt({TEXT("K+Mentok! Rak kopernya tinggal sedikit lagi.")});
	}
	if (Sim.bBell[1] && Once(TEXT("lonceng kedua")))
	{
		Interrupt({TEXT("K+Ada lonceng lagi! Ting ting ting!"),
			TEXT("D+Ayam di kasur pada kabur. Eh, kasurnya masih mantul, lho!"),
			TEXT("K Lampu gantungnya tinggi banget. Lompat biasa mana sampai.")});
	}

	// 3. Lampu roda, lalu sisa tangga terakhir.
	if (Sim.Megas > 0 && Once(TEXT("lempar tinggi")))
	{
		if (House.bNight)
		{
			Interrupt({TEXT("K!Tinggi bangeeet!"), TEXT("D Ssst! Tetangga pada tidur."), TEXT("K+Yang mantul-mantul siapa?")});
		}
		else
		Interrupt({TEXT("K!Tinggi bangeeet!"), TEXT("U?Mas Damar ngapain mantul-mantul?"), TEXT("D Olahraga, Cup!"), TEXT("K?Siapa?"), TEXT("D Ucup. Anak sebelah. Dulu kamu gendong-gendong, itu.")});
	}
	if (Sim.Bounces >= (Sim.Megas > 0 ? 5 : 9) && Lines.Num() == 0 && Once(TEXT("mantul terus")))
	{
		Say({TEXT("K!Dam, perabotnya ikut lompat semua!"), TEXT("D+Habis enak, Kir.")});
	}
	if (Stairs->GetStand() == ARdtStairs::EStand::Lamp && Once(TEXT("lampu goyang")))
	{
		Interrupt({TEXT("K!Dam, diam! Jangan gerak! Lampunya goyang!"), TEXT("D Iya! Ini aku turun, ini aku diam.")});
	}

	// Satu lompatan lagi dari potongan terakhir.
	const bool bLast = House.bStairs && bGround && !Sim.bTop && Feet.X > 100.0 && Feet.X < 230.0 && Feet.Z > 720.0 && Feet.Z < 770.0;
	LastWait = bLast ? LastWait + DeltaTime : 0.0;
	if (LastWait > 0.3 && Once(TEXT("sekali lagi")))
	{
		Interrupt({TEXT("K+Dikit lagi. Pintunya udah kelihatan!")});
	}

	// Mbok Jum di batang pohon: Kirana yang punya jagungnya, Damar yang bisa mendekatinya.
	const double Near = FVector::Dist2D(Damar, RdtMend::Stump);
	if (Sim.bBell[0] && !Sim.IsStumpFree() && !Sim.bTop && Near < 300.0 && Once(TEXT("mbok jum")))
	{
		Interrupt({TEXT("D Nah, batang pohon itu pas. Permisi, Mbok? ...Mbok?"),
			TEXT("J Percuma. Bangunnya cuma kalau nyium jagung."), TEXT("D Masa aku ngantongin jagung.")});
	}
	if (Sim.bTop && Once(TEXT("bordes atas")))
	{
		Interrupt({TEXT("K+Sampai! Yah, pintunya macet."),
			TEXT("J Rumahnya goyang terus, ya macet. Taruh dulu di batang pohon, Dam."),
			TEXT("D Lagi ditidurin Mbok Jum."),
			TEXT("K?Eh, ini ada karung jagung. Ada tulisannya, buat Jum."),
			TEXT("J~Stok Nenek itu. Masih ada, ternyata.")});
	}
	if (Sim.Hen.Mood == FHenLure::EMood::Chasing && !Sim.IsStumpFree() && Once(TEXT("ayam bangun")))
	{
		Interrupt({TEXT("D+Bangun dia! Langsung nyari jagungnya!")});
	}
	if (Sim.Hen.Lost > 0 && Sim.Hen.Mood == FHenLure::EMood::Looking && Once(TEXT("jejak putus")))
	{
		Interrupt({TEXT("J!Kejauhan! Dia rabun, Dam!")});
	}
	if (Sim.IsStumpFree() && Once(TEXT("jagung")))
	{
		PlayCorn();
		return;
	}
	if (House.Mend.bParked && Once(TEXT("rumah diam")))
	{
		Interrupt({TEXT("D Nah. Diam, kan?"), TEXT("K+Kebuka! Aku masuk, ya!")});
	}
}

void FRdtStory::PlayOldHen()
{
	ADamarCharacter* Damar = House.Damar.Get();
	const FVector Nest = RdtMend::Stump;
	Hush();
	TArray<FRdtShot> Shots;
	FRdtShot Run;
	Run.Length = 3.4;
	Run.Camera = {FVector(745.0, 170.0, 122.0), FVector(740.0, 118.0, 96.0), FVector(800.0, -120.0, 52.0), FVector(778.0, -66.0, 26.0), 60.0f, 54.0f};
	Run.Lines = {TEXT("K+Lonceng makan Nenek! Masih nyaring!"), TEXT("D?Ayamnya pada lari! Dikira mau dikasih makan.")};
	Shots.Add(MoveTemp(Run));
	// Yang satu ini tetap mendengkur. Baru diperkenalkan di sini, jauh sebelum batang pohonnya dibutuhkan.
	FRdtShot Sleeps;
	Sleeps.Length = 4.4;
	Sleeps.Camera = {Nest + FVector(150.0, 172.0, 34.0), Nest + FVector(108.0, 128.0, 30.0), Nest + FVector(0.0, 0.0, -10.0), Nest + FVector(0.0, 0.0, -4.0), 52.0f, 46.0f};
	Sleeps.Card = TEXT("MBOK JUM");
	Sleeps.CardNote = TEXT("Ayam kesayangan Nenek");
	Sleeps.Lines = {TEXT("D?Itu yang satu kok nggak ikut?"), TEXT("J Mbok Jum. Ayam pertamanya Nenek. Sudah budek.")};
	Sleeps.Begin = [this] { RdtAsset::Vary(Game.GetWorld(), TEXT("kotek"), 3, 0.6f, 0.0f, 0.62f); };
	Shots.Add(MoveTemp(Sleeps));
	FRdtShot Waits;
	Waits.Length = 6.0;
	Waits.Camera = {Nest + FVector(-210.0, 235.0, 92.0), Nest + FVector(-262.0, 292.0, 120.0), Nest + FVector(0.0, 0.0, 14.0), Nest + FVector(20.0, -20.0, 34.0), 48.0f, 54.0f};
	Waits.Lines = {House.bNight ? TEXT("J Tidurnya selalu di situ. Dulu Nenek datang bawa jagung, disuapin di pangkuan.") : TEXT("J Tiap sore dia di batang pohon itu. Dulu Nenek datang bawa jagung, disuapin di pangkuan."), TEXT("K~Dia belum tahu?"), TEXT("J~Siapa yang tega ngasih tahu ayam.")};
	Shots.Add(MoveTemp(Waits));
	Game.PlayScene(TEXT("mbok_jum"), MoveTemp(Shots), [this, Damar]
	{
		Damar->Watch.Reset();
		Say({TEXT("K Bagian sini copot semua. Tapi ada keranjang jemuran, gantung di kawat."), TEXT("D Rodanya masih ada, tuh. Kelihatan dari sini.")});
	});
}

void FRdtStory::PlayCorn()
{
	ADamarCharacter* Damar = House.Damar.Get();
	AKiranaCharacter* Kirana = House.Kirana.Get();
	const ARdtStairs* Stairs = ARdtStairs::Find(Game.GetWorld());
	const FVector Meal = Stairs->GetFeast(), Side = (RdtMend::Stump - Meal).GetSafeNormal2D(), Across = FVector::UpVector ^ Side;
	Hush();
	// Damar minggir ke tempat yang lapang, dan kameranya di seberangnya, supaya ayam-ayamnya di tengah.
	FVector Away = -Across;
	for (const FVector& Way : {-Across, Across, -Side, (-Across - Side).GetSafeNormal(), (Across - Side).GetSafeNormal()})
	{
		if (!Game.GetWorld()->OverlapBlockingTestByChannel(Meal + Way * 150.0 + FVector(0.0, 0.0, 112.0), FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(44.0f, 92.0f)))
		{
			Away = Way;
			break;
		}
	}
	const FVector Turn = FVector::UpVector ^ Away, Eye = FRdtScene::Pick(Game.GetWorld(), Meal + FVector(0.0, 0.0, 40.0), {Meal - Away * 215.0 + Turn * 80.0 + FVector(0.0, 0.0, 125.0), Meal - Away * 215.0 - Turn * 80.0 + FVector(0.0, 0.0, 125.0), Meal + Turn * 230.0 + FVector(0.0, 0.0, 125.0), Meal - Turn * 230.0 + FVector(0.0, 0.0, 125.0)});
	const FVector Aim = Meal + Away * 60.0;
	TArray<FRdtShot> Shots;
	FRdtShot Feast;
	Feast.Length = 4.6;
	Feast.Camera = {Eye, FMath::Lerp(Eye, Aim, 0.1), Aim + FVector(0.0, 0.0, 42.0), Aim + FVector(0.0, 0.0, 30.0), 64.0f, 58.0f};
	Feast.Lines = {TEXT("K+Nih, Mbok! Semuanya!"), TEXT("J?Lho, lho, dia pindah! Sepuluh tahun nggak pernah jalan sejauh itu!")};
	Feast.Begin = [Damar, Meal, Away] { FRdtScene::Place(Damar, Meal + Away * 150.0, (-Away).Rotation().Yaw); };
	Feast.Act = [Damar, Meal](double) { Damar->Watch = Meal + FVector(0.0, 0.0, 20.0); };
	Shots.Add(MoveTemp(Feast));
	FRdtShot Vow;
	Vow.Length = 5.4;
	// Mbok Jum dari dekat, dan Kirana yang mengatakannya, bersebelahan.
	Vow.Share = 0.5;
	const FVector Old = Meal + FRotator(0.0, RdtStairs::OldHen * 60.0 + 20.0, 0.0).Vector() * (44.0 + 9.0 * (RdtStairs::OldHen % 3)) + FVector(0.0, 0.0, 34.0);
	const FVector Near = (Eye - Old).GetSafeNormal2D();
	Vow.Camera = {Old + Near * 150.0 + FVector(0.0, 0.0, 46.0), Old + Near * 122.0 + FVector(0.0, 0.0, 34.0), Old, Old + FVector(0.0, 0.0, 4.0), 46.0f, 42.0f};
	const FVector Her = Kirana->GetActorLocation() + FVector(0.0, 0.0, 6.0), Front = Kirana->GetActorForwardVector(), Hand = Kirana->GetActorRightVector();
	const FVector Spot = FRdtScene::Pick(Game.GetWorld(), Her, {Her + Front * 215.0 + Hand * 50.0, Her + Front * 215.0 - Hand * 50.0, Her + Hand * 165.0, Her - Hand * 165.0, Her - Front * 165.0});
	Vow.Other = {Spot, FMath::Lerp(Spot, Her, 0.12), Her, Her, 58.0f, 54.0f};
	Vow.Act = [Kirana, Spot](double)
	{
		FRdtScene::Face(Kirana, Spot, 6.0);
		Kirana->Watch = Spot;
	};
	Vow.Lines = {TEXT("K~Mbok... Nenek udah nggak pulang. Besok aku yang bawain jagungnya, ya."), TEXT("D?Besok? Kamu kan balik ke kota."), TEXT("K ...Taruh dulu rumahnya, sana.")};
	if (House.bNight)
	{
		Vow.Lines = {TEXT("K~Nih, Mbok. Jagung. Dikit dulu."), TEXT("D?Kamu masih inget dia sukanya jagung?"), TEXT("K Ya inget, lah.")};
	}
	Shots.Add(MoveTemp(Vow));
	Game.PlayScene(TEXT("jagung"), MoveTemp(Shots), [Damar, Kirana] { Damar->Watch.Reset(); Kirana->Watch.Reset(); });
}

FString FRdtStory::GetStairsObjective(bool bDamar) const
{
	const FStairSim& Sim = House.Stairs;
	const FVector Feet = House.GetKiranaFeet();
	if (House.bUpper)
	{
		return GetUpperObjective(bDamar);
	}
	if (bDamar)
	{
		if (House.Mend.bParked)
		{
			return TEXT("Tunggu Kirana masuk loteng");
		}
		if (Sim.bTop)
		{
			return Sim.IsStumpFree() ? TEXT("Taruh rumah di batang pohon") : TEXT("Ajak Mbok Jum pindah dari batang pohon");
		}
		if (!House.bStairs)
		{
			return TEXT("Lihat-lihat barang Nenek dulu");
		}
		return Sim.bBell[1] ? TEXT("Bantu Kirana sampai ke lampu gantung") : TEXT("Bantu Kirana naik ke loteng");
	}
	if (!House.bStairs)
	{
		return Sim.bOpen ? TEXT("Naik tangga tali di dapur") : FString();
	}
	if (Sim.bTop)
	{
		return House.Mend.bParked ? TEXT("Masuk ke loteng") : Sim.IsStumpFree() ? TEXT("Tunggu rumahnya ditaruh") : TEXT("Cari cara buka pintu loteng");
	}
	if (Sim.bBell[1])
	{
		return Feet.Z > 640.0 ? TEXT("Seberangi sisa tangga ke pintu loteng") : TEXT("Naik ke lampu gantung");
	}
	if (Sim.bBell[0])
	{
		return Feet.Z > 400.0 ? TEXT("Terus naik ke loteng") : TEXT("Cari jalan ke seberang");
	}
	return Feet.Z > 280.0 ? TEXT("Terus naik ke loteng") : TEXT("Naik ke loteng");
}

TOptional<FVector> FRdtStory::GetStairsGoal(bool bDamar) const
{
	const FStairSim& Sim = House.Stairs;
	if (House.bUpper)
	{
		return {};
	}
	if (bDamar)
	{
		if (House.Mend.bParked)
		{
			return {};
		}
		if (Sim.bTop)
		{
			// Selama Mbok Jum sedang diajak jalan, yang dilihat ayamnya, bukan panah.
			return Sim.IsStumpFree() || Sim.Hen.Mood == FHenLure::EMood::Asleep ? RdtMend::Stump : TOptional<FVector>();
		}
		if (!Sim.bBell[1])
		{
			return {};
		}
		// Naiknya bertahap: peti, meja, papan setrika, laci, kasur. Panahnya selalu ke pijakan berikutnya.
		const FVector Here = House.Damar->GetActorLocation() - FVector(0.0, 0.0, 96.0);
		auto Top = [](const FBox& Box) { return FVector(Box.GetCenter().X, Box.GetCenter().Y, Box.Max.Z + 20.0); };
		if (Here.Z < 34.0)
		{
			return Top(RdtStairs::Crate);
		}
		if (Here.Z < 78.0)
		{
			return Top(RdtStairs::Table);
		}
		if (Here.Y < -285.0 && Here.X < 965.0)
		{
			return Top(RdtStairs::Drawers);
		}
		return Top(RdtStairs::Bed);
	}
	auto Room = [this](const FVector& Spot) { return House.GetRoomSpace().TransformPosition(Spot); };
	if (!House.bStairs)
	{
		return Sim.bOpen ? Room(RdtMend::Ladder + FVector(0.0, 0.0, 60.0)) : TOptional<FVector>();
	}
	const FVector Feet = House.GetKiranaFeet();
	if (Sim.bTop)
	{
		return House.Mend.bParked ? Room(RdtStairs::DoorStep + FVector(40.0, 0.0, 90.0)) : Sim.IsStumpFree() || FVector::Dist2D(Feet, RdtStairs::PushFrom) < 95.0 ? TOptional<FVector>() : Room(RdtStairs::PileSpots[0] + FVector(0.0, 0.0, 70.0));
	}
	const int32 Highest = Sim.GetHighest();
	if (Highest >= 0 && Feet.Z < 60.0)
	{
		return Room(FVector(RdtStairs::Landings[Highest].RopeX, RdtStairs::Edge + 20.0, 80.0));
	}
	auto Piece = [](int32 Index) { return FVector(RdtStairs::Pieces[Index].X + RdtStairs::StepWide, RdtStairs::Lane, RdtStairs::Pieces[Index].Y + 40.0); };
	if (!Sim.bBell[0])
	{
		return Room(Feet.Z > 270.0 ? RdtStairs::Landings[0].Bell - FVector(0.0, 0.0, 50.0) : Feet.X < -290.0 ? Piece(0) : Feet.X < -60.0 ? Piece(1) : Feet.X < 180.0 ? Piece(2) : FVector(500.0, RdtStairs::Lane, 320.0));
	}
	if (!Sim.bBell[1])
	{
		if (Feet.Z > 520.0)
		{
			return Room(RdtStairs::Landings[1].Bell - FVector(0.0, 0.0, 50.0));
		}
		return Room(Feet.Z > 415.0 ? FVector(-555.0, RdtStairs::Lane, 570.0) : ARdtStairs::Find(Game.GetWorld())->GetStand() == ARdtStairs::EStand::Basket ? RdtStairs::Shelf.GetCenter() + FVector(0.0, 0.0, 30.0) : Sim.GetBasket() + FVector(0.0, 0.0, 30.0));
	}
	return Room(Feet.Z < 640.0 ? Sim.GetLamp() + FVector(0.0, 0.0, 25.0) : Feet.X < -135.0 ? Piece(3) : Feet.X < 95.0 ? Piece(4) : FVector(450.0, RdtStairs::Lane, 850.0));
}

TPair<const TCHAR*, const TCHAR*> FRdtStory::GetStairsHint() const
{
	const FStairSim& Sim = House.Stairs;
	if (House.bUpper)
	{
		return GetUpperHint();
	}
	if (!House.bStairs)
	{
		return {TEXT("J Ada tangga tali di dapur, Kirana. Naik saja."), TEXT("J Jalan saja ke tangga tali itu.")};
	}
	if (House.Mend.bParked)
	{
		return {TEXT("J Pintunya sudah kebuka, Kirana."), TEXT("J Jalan ke pintu di kanan atas.")};
	}
	if (Sim.bTop && Sim.IsStumpFree())
	{
		return {TEXT("J Taruh rumahnya di batang pohon, Dam. Di sebelah kanan jalan."), TEXT("J Ikuti panah kuning ke batang pohon, lalu tekan {P}.")};
	}
	if (Sim.bTop)
	{
		return {TEXT("J Kirana dorong jagungnya keluar, Damar jalan pelan di depan Mbok Jum."), TEXT("J Kirana: berdiri di depan pintu kucing, tekan {E} berkali-kali. Damar: jangan jauh-jauh dari ayamnya.")};
	}
	if (Sim.bBell[1])
	{
		return {TEXT("J Kasurnya mantul, Dam. Kalau kamu mantul, Kirana ikut terlempar tinggi."), TEXT("J Damar: peti, meja, papan setrika, laci, kasur. Kirana lompat waktu Damar di udara.")};
	}
	if (Sim.bBell[0])
	{
		return {TEXT("J Keranjang jemurannya jalan kalau rumahnya miring."), TEXT("J Damar miringkan ke kiri, Kirana tarik talinya pakai {E}. Kalau sudah mentok, tegakkan, lalu lompat.")};
	}
	return {TEXT("J Kalau ketinggian, minta Damar ikut lompat."), TEXT("J Damar tekan {Enter}, Kirana tekan {Spasi}. Hampir bareng juga boleh.")};
}
