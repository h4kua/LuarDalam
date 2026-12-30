// Cerita bagian Kincir: Damar mencari bilah di lembah, Kirana menemukan loteng Kakek dan menerangi jalannya.
#include "HouseCarried.h"
#include "RdtCharacters.h"
#include "RdtGameMode.h"
#include "RdtMend.h"
#include "RdtPad.h"
#include "RdtPuffs.h"
#include "RdtSound.h"
#include "RdtStory.h"
#include "RdtValley.h"

void FRdtStory::EnterMend()
{
	PlayAttic();
}

void FRdtStory::PlayAttic()
{
	ADamarCharacter* Damar = House.Damar.Get();
	AKiranaCharacter* Kirana = House.Kirana.Get();
	const FVector Attic = UHouseStateSubsystem::AtticOrigin, Stump = RdtMend::Stump;
	const FVector His = Stump * FVector(1.0, 1.0, 0.0) + FVector(70.0, 150.0, 0.0);
	TArray<FRdtShot> Shots;
	FRdtShot Finds;
	Finds.Length = 7.0;
	Finds.Share = 0.0;
	Finds.FadeIn = 0.5f;
	Finds.Camera = {Attic + FVector(-770.0, -40.0, 215.0), Attic + FVector(-700.0, -60.0, 245.0), Attic + FVector(-330.0, 60.0, 62.0), Attic + FVector(-60.0, 40.0, 92.0), 74.0f, 68.0f};
	Finds.Lines = {TEXT("K?Dam, ini bukan sarang tikus! Ini bengkel Kakek!"), TEXT("D Nenek bilangnya sarang tikus."), TEXT("J+Biar kalian nggak main gergaji."), TEXT("K+Lengkap banget, lho. Tapi baling-balingnya nggak ada.")};
	Finds.Begin = [Kirana, Attic] { FRdtScene::Place(Kirana, Attic + RdtMend::HatchExit, 0.0); };
	Finds.Act = [Kirana, Attic](double Time)
	{
		Kirana->Watch = Attic + FVector(300.0 * FMath::Sin(Time * 0.5) + 200.0, 260.0 * FMath::Cos(Time * 0.7), 190.0);
		if (Time < 100.0)
		{
			FRdtScene::Walk(Kirana, Attic + FVector(-330.0, 70.0, 0.0), 0.4);
		}
	};
	Shots.Add(MoveTemp(Finds));
	FRdtShot Away;
	Away.Length = 6.0;
	Away.Camera = {FVector(1170.0, -420.0, 200.0), FVector(1290.0, -560.0, 215.0), FVector(1355.0, -760.0, 80.0), FVector(1420.0, -1500.0, -60.0), 58.0f, 62.0f};
	Away.Lines = {TEXT("D Ya kan mental pas kita teriak-teriak. Jatuhnya ke lembah, belakang pagar."), TEXT("J Tiga biji, nyebar. Nyangkutnya di mana, aku nggak lihat."), TEXT("D Kuambil, deh. Jalannya curam, rumahnya kutinggal di sini, ya.")};
	Away.Begin = [Damar, His] { FRdtScene::Place(Damar, His, -110.0); };
	Shots.Add(MoveTemp(Away));
	FRdtShot Vow;
	Vow.Length = 5.0;
	Vow.Camera = {Stump + FVector(250.0, 205.0, 60.0), Stump + FVector(218.0, 180.0, 56.0), Stump + FVector(40.0, 78.0, 30.0), Stump + FVector(40.0, 78.0, 34.0), 52.0f, 48.0f};
	Vow.Lines = {TEXT("K~Oh. Ditinggal."), TEXT("D Bentar doang, Kir. Kelihatan kok dari jendela."), TEXT("J Tuh, pintu pagarnya sudah dibukain. Baik ya, rumahnya.")};
	Vow.Act = [Damar, Stump](double)
	{
		Damar->Watch = Stump + FVector(0.0, 0.0, 34.0);
		FRdtScene::Face(Damar, Stump, 5.0);
	};
	Shots.Add(MoveTemp(Vow));
	Game.PlayScene(TEXT("loteng"), MoveTemp(Shots), [Damar, Kirana]
	{
		Damar->Watch.Reset();
		Kirana->Watch.Reset();
	});
}

void FRdtStory::PlayValley()
{
	const FVector Low(0.0, 0.0, RdtMend::Base);
	TArray<FRdtShot> Shots;
	FRdtShot Wide;
	Wide.Length = 5.0;
	Wide.Camera = {FVector(1330.0, -930.0, 170.0), FVector(1380.0, -1130.0, 130.0), FVector(1500.0, -2000.0, -220.0), FVector(1560.0, -2300.0, -160.0), 66.0f, 62.0f};
	Wide.Lines = {TEXT("D?Ini lembah yang dulu? Kok jadi luas begini."), TEXT("K Tiap Minggu kita ke sini, Dam. Bekalnya telur dadar.")};
	Shots.Add(MoveTemp(Wide));
	// Tiga baling-baling, tiga penghalang. Pemain melihat masalahnya, bukan jawabannya.
	FRdtShot Crow;
	Crow.Length = 5.0;
	Crow.Camera = {FVector(1700.0, -1235.0, -70.0), FVector(1745.0, -1262.0, -40.0), FMath::Lerp(RdtMend::BladeSpots[0], RdtMend::Nest, 0.45), FMath::Lerp(RdtMend::BladeSpots[0], RdtMend::Nest, 0.74), 62.0f, 60.0f};
	Crow.Lines = {TEXT("D+Itu satu! Digantung di pohon kering. ...Ada yang jagain."), TEXT("J Si Gagak. Apa yang mengilap, dia ambil. Sendok Nenek sudah tiga.")};
	Crow.Begin = [this] { RdtAsset::Vary(Game.GetWorld(), TEXT("gagak"), 3, 0.7f, 0.0f); };
	Shots.Add(MoveTemp(Crow));
	FRdtShot Cliff;
	Cliff.Length = 3.6;
	Cliff.Camera = {FVector(1500.0, -2330.0, 90.0), FVector(1400.0, -2480.0, 235.0), RdtMend::BladeSpots[1] + FVector(60.0, 0.0, -20.0), RdtMend::BladeSpots[1], 50.0f, 42.0f};
	Cliff.Lines = {TEXT("D Satu di atas tebing. Seberang sungai, lagi.")};
	Shots.Add(MoveTemp(Cliff));
	FRdtShot Bite;
	Bite.Length = 5.4;
	Bite.Camera = {RdtMend::Cradle + FVector(330.0, 210.0, 96.0), RdtMend::Cradle + FVector(230.0, 150.0, 74.0), RdtMend::Cradle + FVector(0.0, 0.0, 34.0), RdtMend::Cradle + FVector(0.0, 0.0, 40.0), 48.0f, 42.0f};
	Bite.Lines = {TEXT("D?Yang satu lagi... dimakan bunga?"), TEXT("K Itu teratai Nenek. Nggak pernah mekar, kurang matahari.")};
	Shots.Add(MoveTemp(Bite));
	Game.PlayScene(TEXT("lembah"), MoveTemp(Shots), [] {});
}

void FRdtStory::PlayLens()
{
	const FVector Glass = UHouseStateSubsystem::AtticOrigin + RdtMend::Lens;
	const FVector Bud(RdtMend::BudSpots[0], RdtMend::Water);
	const FVector2D Before = House.Mend.View;
	const FVector Her = House.Kirana->GetActorLocation(), Behind = (Her - Glass).GetSafeNormal2D(), Beside = FVector::UpVector ^ Behind, Aim = Her + FVector(0.0, 0.0, 40.0);
	const FVector From = FRdtScene::Pick(Game.GetWorld(), Aim, {Her + Behind * 150.0 + Beside * 95.0 + FVector(0.0, 0.0, 150.0), Her + Behind * 150.0 - Beside * 95.0 + FVector(0.0, 0.0, 150.0), Her + Beside * 230.0 + FVector(0.0, 0.0, 80.0), Her - Beside * 230.0 + FVector(0.0, 0.0, 80.0)});
	Hush();
	TArray<FRdtShot> Shots;
	FRdtShot Sees;
	Sees.Length = 3.0;
	Sees.Share = 0.0;
	Sees.Camera = {From, FMath::Lerp(From, Aim, 0.12), FMath::Lerp(Aim, Glass + FVector(0.0, 0.0, 60.0), 0.35), FMath::Lerp(Aim, Glass + FVector(0.0, 0.0, 60.0), 0.45), 62.0f, 58.0f};
	Sees.Lines = {TEXT("K+Dam! Kamu kelihatan dari sini!"), TEXT("K Kacanya ngumpulin cahaya. Coba kuarahin ke sungai...")};
	Shots.Add(MoveTemp(Sees));
	// Cahayanya menyapu air sampai ke sebuah kuncup, dan kuncupnya membuka. Tidak ada yang menerangkan aturannya.
	FRdtShot Blooms;
	Blooms.Length = 5.6;
	Blooms.Camera = {Bud + FVector(110.0, 235.0, 96.0), Bud + FVector(85.0, 190.0, 80.0), Bud + FVector(0.0, -30.0, 16.0), Bud + FVector(0.0, -14.0, 14.0), 56.0f, 50.0f};
	Blooms.Lines = {TEXT("D?Kir, bunganya mekar! Itu kamu?"), TEXT("K+Iya, aku! Eh, daunnya kuat diinjak, kayaknya.")};
	Blooms.Act = [this, Bud, Before](double Time)
	{
		FMendSim& M = House.Mend;
		if (Time > 100.0)
		{
			M.View = Before;
			return;
		}
		const FVector Goal = Bud + FVector(-260.0, 90.0, 0.0) * (1.0 - FMath::SmoothStep(0.2, 1.7, Time));
		const FRotator Way = (Goal - RdtMend::Eye).Rotation();
		M.View = FVector2D(FRotator::NormalizeAxis(Way.Yaw + 90.0), Way.Pitch);
	};
	Shots.Add(MoveTemp(Blooms));
	Game.PlayScene(TEXT("cahaya"), MoveTemp(Shots), [this] { Done.Add(TEXT("mekar")); });
}

void FRdtStory::TickMend(float DeltaTime)
{
	const UWorld* World = Game.GetWorld();
	FMendSim& M = House.Mend;
	const FVector Damar = House.Damar->GetActorLocation();
	const TArray<EMendEvent> Events = MoveTemp(M.Events);
	M.Events.Reset();
	for (const EMendEvent Event : Events)
	{
		switch (Event)
		{
		case EMendEvent::CrowCatches:
			RdtAsset::Vary(World, TEXT("gagak"), 3, 0.9f);
			RdtAsset::Play(World, TEXT("pegang"), 0.7f, 1.4f);
			if (Once(TEXT("gagak tangkap")))
			{
				Interrupt({TEXT("D?Lah, batuku ditangkap gagaknya."),
					TEXT("D Nggak mau jauh-jauh dia dari baling-balingnya."),
					TEXT("K Yang mengilap diambil semua, ya... Hmm.")});
			}
			break;
		case EMendEvent::CrowNotices:
			RdtAsset::Vary(World, TEXT("gagak"), 3, 0.7f, 1.0f, 1.15f);
			if (Once(TEXT("gagak lihat")))
			{
				Interrupt({TEXT("K+Dia ngejar cahayaku! Sini, sini, pus... eh, burung."), TEXT("D+Sarangnya kosong, tuh!")});
			}
			break;
		case EMendEvent::RopeFrays:
			RdtAsset::Play(World, TEXT("jepret"), 0.7f, 0.8f);
			RdtAsset::Vary(World, TEXT("gagak"), 3, 0.9f, 0.2f, 1.2f);
			RdtPad::Rumble(House.Damar.Get(), 0.4f, 0.12f);
			Interrupt({TEXT("D?Baru robek talinya! Sekali lagi!"), TEXT("K!Yah, sadar dia! Balik!")});
			break;
		case EMendEvent::RopeCut:
			RdtAsset::Play(World, TEXT("bentur_kayu0"), 0.6f, 1.6f);
			break;
		case EMendEvent::BladeLands:
			RdtAsset::Play(World, TEXT("bentur_kayu0"), 0.9f, 0.8f);
			Game.Freeze(0.07);
			ARdtPuffs::Dust(World, M.GetBlade(0) - FVector(0.0, 0.0, 20.0), FVector(30.0, 30.0, 6.0), 9, 13.0f, 70.0f);
			Interrupt({TEXT("D+Kena! Jatuh dia!"), TEXT("K+Gila, jago juga kita.")});
			break;
		case EMendEvent::VaneHit:
			RdtAsset::Play(World, TEXT("kaleng"), 0.9f, 1.3f);
			Game.Freeze(0.07);
			House.Jolt += FVector(3.0, 2.0, 0.0);
			Interrupt({TEXT("J!Aduuuh! Pusing, pusing, pusing!")});
			break;
		case EMendEvent::ChestLands:
			RdtAsset::Play(World, TEXT("brak"), 0.8f, 1.1f);
			Game.Freeze(0.09);
			House.Jolt += FVector(-4.0, 3.0, 0.0);
			RdtPad::Rumble(House.Kirana.Get(), 0.6f, 0.25f);
			ARdtPuffs::Dust(World, UHouseStateSubsystem::AtticOrigin + RdtMend::Chest, FVector(50.0, 40.0, 8.0), 14, 26.0f, 110.0f);
			Say({TEXT("K?Ada peti turun!"), TEXT("K Peti Kakek! Yang digantung tinggi-tinggi biar nggak kita bongkar."), TEXT("D+Bongkar.")});
			break;
		case EMendEvent::BudOpens:
			RdtAsset::Play(World, TEXT("mekar"), 0.8f, FMath::FRandRange(0.94f, 1.06f));
			if (Once(TEXT("mekar")))
			{
				Interrupt({TEXT("K+Mekar! Kena cahaya langsung mekar!"), TEXT("D+Gede amat. Kuinjak, ya.")});
			}
			break;
		case EMendEvent::BudCloses:
			RdtAsset::Play(World, TEXT("mekar"), 0.4f, 0.6f);
			break;
		case EMendEvent::BladeFound:
			RdtAsset::Play(World, TEXT("dapat"), 0.9f);
			switch (FMendSim::Count(M.Blades))
			{
			case 1:
				Say({TEXT("D+Satu! Kurang dua."), TEXT("K Kamu kok nggak ngos-ngosan, sih?"), TEXT("D Ngos-ngosan. Kutahan.")});
				break;
			case 2:
				Say({TEXT("D+Dua! Satu lagi."), TEXT("K Dam. Dulu waktu ngurus Nenek, siapa yang gantiin kamu kalau malam?"), TEXT("D ...Satu lagi, Kir. Tebingnya licin nih.")});
				break;
			default:
				Say({TEXT("D+Lengkap! Tiga-tiganya!"), TEXT("K+Sini, pulang. Kubikinin teh. ...Eh, nggak bisa, ya.")});
				break;
			}
			break;
		case EMendEvent::PegFound:
			RdtAsset::Play(World, TEXT("dapat"), 0.7f, 1.25f);
			switch (FMendSim::Count(M.Pegs))
			{
			case 1:
				Say({TEXT("K+Paku kayunya dapat satu! Ada tulisan Kakeknya."), TEXT("H Jangan dipinjam.")});
				break;
			case 2:
				Say({TEXT("K+Dua! Ini ada tulisannya juga."), TEXT("H Sudah dibilang jangan.")});
				break;
			default:
				Say({TEXT("K+Tiga!"), TEXT("H Ya sudah, ambil saja."), TEXT("D+Nyerah dia.")});
				break;
			}
			break;
		}
	}

	if (M.bSling && Once(TEXT("ketapel")))
	{
		Interrupt({TEXT("D+Ketapelku! Disita Kakek waktu aku mecahin jendela."), TEXT("K Jendela kamarku.")});
	}
	if (House.bAttic && (Lines.Num() == 0 || BeatTime > 30.0) && Once(TEXT("loteng")))
	{
		InterruptKeep({TEXT("K Ada peti digantung. Tinggi banget, nggak nyampe."),
			TEXT("J Talinya nyambung ke kakiku. Tapi aku karatan, nggak kuat muter sendiri."),
			TEXT("D+Oh. Perlu dibantu muter, ya?"), TEXT("J?Kenapa lihat-lihat begitu?")});
	}
	if (M.bHasLens && Once(TEXT("kaca pembesar")))
	{
		Interrupt({TEXT("K+Wih, kaca pembesar Kakek! Berat!"), TEXT("D Kakek pakai itu buat manggil Nenek dari kebun. Dikedip-kedipin."),
			TEXT("K Sekali, makan. Dua kali, kangen. Tiga kali, ada ular masuk dapur."), TEXT("D Terang banget lho itu, dari kebun.")});
	}
	if (M.bScope && Once(TEXT("mengintip keluar")))
	{
		PlayLens();
		return;
	}
	if (Game.GetRiverCount() != LastRiver)
	{
		LastRiver = Game.GetRiverCount();
		if (LastRiver == 1)
		{
			Interrupt({TEXT("D?Dingin! Dingin! Dingin!"),
				TEXT("K+Hahaha! Mukamu, Dam!")});
		}
	}
	if (M.IsComplete() && M.bParked && Lines.Num() == 0 && Once(TEXT("semua lengkap")))
	{
		Say({TEXT("D Baling-baling udah. Paku kayunya?"), TEXT("K+Udah juga! Jemput, Dam.")});
	}

	if (M.IsComplete() && !M.bParked && Once(TEXT("ditutup lagi")))
	{
		Say({TEXT("J Lembah sama lotengnya ditutup lagi. Sudah beres di situ."), TEXT("D+Tinggal dipasang. Yuk.")});
	}

	if (M.bInstalled)
	{
		InstalledTime += DeltaTime;
		if (InstalledTime > 1.8)
		{
			Enter(EStoryBeat::Sumber);
		}
		return;
	}

	if (M.bParked && Damar.Y < -905.0 && Damar.X < 1700.0 && House.Damar->IsOnGround() && !M.IsComplete() && Once(TEXT("lembah")))
	{
		Hush();
		PlayValley();
		return;
	}
	if (M.bParked && (M.Blades & 2) && Damar.X < 860.0 && Damar.Z > RdtMend::Base + 180.0 && !M.Cradle.bOpen && Lines.Num() == 0 && Once(TEXT("kuncup pulau")))
	{
		Say({TEXT("D!Hhngg! Nggak mau lepas! Digigit kencang banget!"), TEXT("K Bentar, bentar. Aku mikir.")});
	}
	// Kesulitan pertama Damar di tepi sungai.
	if (M.bParked && Damar.Y < -1690.0 && Damar.X > 1500.0 && !Done.Contains(TEXT("mekar")) && Lines.Num() == 0 && Once(TEXT("tepi sungai")))
	{
		Say({TEXT("D Lebar juga sungainya. Bunganya kuncup semua, lagi."), TEXT("K Teduh sih, situ.")});
	}
	if (M.bParked && FVector::Dist2D(Damar, RdtMend::Mushroom) < 210.0 && Lines.Num() == 0 && Once(TEXT("jamur")))
	{
		Say({TEXT("D?Waduh, jamurnya empuk. Hampir mental.")});
	}
	if (M.bParked && FVector::Dist2D(Damar, FVector(RdtMend::LogFrom, RdtMend::LogY, 0.0)) < 420.0 && Lines.Num() == 0 && Once(TEXT("batang")))
	{
		Say({TEXT("D Ada kayu hanyut bolak-balik. Nggak capek apa.")});
	}
}

FString FRdtStory::GetMendObjective(bool bDamar) const
{
	const FMendSim& M = House.Mend;
	const int32 Blades = FMendSim::Count(M.Blades), Pegs = FMendSim::Count(M.Pegs);
	if (M.bInstalled)
	{
		return FString();
	}
	if (bDamar)
	{
		if (!M.bParked)
		{
			return M.IsComplete() ? TEXT("Bawa rumah ke kincir, pasang baling-balingnya") : TEXT("Taruh rumah di batang pohon");
		}
		if (M.IsComplete())
		{
			return TEXT("Jemput Kirana di batang pohon");
		}
		if (!M.bSling)
		{
			return TEXT("Cari baling-baling kincir (0/3)");
		}
		if (M.VaneTime < 0.0 && Done.Contains(TEXT("loteng")))
		{
			return TEXT("Bantu Kirana nurunkan peti");
		}
		if (M.Blades == FMendSim::All)
		{
			return TEXT("Kembali ke rumah, tunggu Kirana");
		}
		return FString::Printf(TEXT("Cari baling-baling kincir (%d/3)"), Blades);
	}
	if (!M.bParked)
	{
		return M.IsComplete() ? FString() : FString(TEXT("Pegangan, rumahnya mau ditaruh"));
	}
	if (M.IsComplete())
	{
		return TEXT("Tunggu dijemput Damar");
	}
	if (!House.bAttic)
	{
		return TEXT("Naik tangga ke loteng");
	}
	if (M.HasChestLanded() && !M.bHasLens)
	{
		return TEXT("Lihat isi peti Kakek");
	}
	if (M.bHasLens && !M.bLensPlaced)
	{
		return TEXT("Cari cara bantu Damar dari loteng");
	}
	if (M.bScope)
	{
		return M.Blades == FMendSim::All ? TEXT("Baling-baling sudah lengkap. Cari paku kayunya") : TEXT("Bantu Damar dari jendela bulat");
	}
	return M.Pegs == FMendSim::All ? FString(TEXT("Bantu Damar dari jendela bulat")) : FString::Printf(TEXT("Cari paku kayu di loteng (%d/3)"), Pegs);
}
