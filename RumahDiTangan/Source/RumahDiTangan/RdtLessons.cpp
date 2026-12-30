#include "RdtLessons.h"
#include "HouseCarried.h"
#include "HouseStateSubsystem.h"
#include "RdtCharacters.h"
#include "RdtInput.h"

namespace
{
	using FHouse = UHouseStateSubsystem;

	bool IsEarly(const FHouse& House) { return House.Beat >= EStoryBeat::Angkat && House.Beat <= EStoryBeat::Jembatan; }
	bool IsNearHouse(const FHouse& House) { return FVector::Dist2D(House.Damar->GetActorLocation(), House.House->GetActorLocation()) < FHouse::LiftReach; }

	double Walked(const FRdtInput& Input, const FHouse&, double Dt) { return Input.Move.Size() > 0.3 ? Dt / 0.9 : 0.0; }
	double Looked(const FRdtInput& Input, const FHouse&, double) { return Input.Look.Size() / 45.0; }
	double Used(const FRdtInput& Input, const FHouse&, double) { return Input.bInteract ? 1.0 : 0.0; }
	double Jumped(const FRdtInput& Input, const FHouse&, double) { return Input.bJump ? 1.0 : 0.0; }
	double Gripped(const FRdtInput& Input, const FHouse&, double Dt) { return Input.bGrip ? Dt / 1.0 : 0.0; }
	double Tilted(const FRdtInput& Input, const FHouse&, double Dt) { return Input.Tilt.Size() > 0.3 ? Dt / 1.2 : 0.0; }
	double Strafed(const FRdtInput& Input, const FHouse&, double Dt) { return FMath::Abs(Input.Move.X) > 0.3 ? Dt / 1.2 : 0.0; }
	double Never(const FRdtInput&, const FHouse&, double) { return 0.0; }

	// Urutannya sekaligus urutan mengajarkannya: yang di atas didahulukan kalau beberapa cocok.
	const FRdtLesson Lessons[] = {
		// Malam pembuka: keduanya masih di luar, sebesar biasa.
		{TEXT("jalan"), true, TEXT("{Jalan}"), TEXT("Jalan"), TEXT("Kamu Damar, yang jaga rumah."),
			[](const FHouse& House) { return House.Beat == EStoryBeat::Genteng; }, Walked},
		{TEXT("jalan"), false, TEXT("{WASD}"), TEXT("Jalan"), TEXT("Kamu Kirana, baru turun dari bus."),
			[](const FHouse& House) { return House.Beat == EStoryBeat::Genteng; }, Walked},
		{TEXT("lihat"), true, TEXT("{Kamera}"), TEXT("Lihat sekitar"), TEXT("Putar pandanganmu ke arah mana saja."),
			[](const FHouse& House) { return House.Beat == EStoryBeat::Genteng; }, Looked, 18.0},
		{TEXT("lihat"), false, TEXT("{KameraK}"), TEXT("Lihat sekitar"), TEXT("Putar pandanganmu ke arah mana saja."),
			[](const FHouse& House) { return House.Beat == EStoryBeat::Genteng; }, Looked, 18.0},
		{TEXT("pakai"), true, TEXT("{P}"), TEXT("Pakai"), TEXT("Buat angkat, buka, dan ambil barang."),
			[](const FHouse& House) { return House.Beat == EStoryBeat::Genteng && FVector::Dist2D(House.Damar->GetActorLocation(), FVector(120.0, -255.0, 0.0)) < 170.0; }, Used},
		{TEXT("lompat"), false, TEXT("{Spasi}"), TEXT("Lompat"), TEXT("Lari dulu, baru lompat, biar jauh."),
			[](const FHouse& House) { return House.Beat == EStoryBeat::Genteng && House.Night.Bridge.On >= FBridgeSim::Count - 11; }, Jumped},
		{TEXT("pakai"), true, TEXT("{P}"), TEXT("Pakai"), TEXT("Buat angkat, buka, dan ambil barang."),
			[](const FHouse& House) { return House.Beat == EStoryBeat::Angkat && IsNearHouse(House); }, Used},
		{TEXT("miring"), true, TEXT("{IJKL}"), TEXT("Miringkan rumah"), TEXT("Isinya ikut miring. Kirana bisa merosot."),
			[](const FHouse& House) { return IsEarly(House) && House.bCarried && House.CarryAge > 3.0; }, Tilted},
		{TEXT("jalan"), true, TEXT("{Jalan}"), TEXT("Jalan"), TEXT("Kamu Damar, yang di luar rumah."),
			[](const FHouse& House) { return IsEarly(House); }, Walked},
		{TEXT("lihat"), true, TEXT("{Kamera}"), TEXT("Lihat sekitar"), TEXT("Putar pandanganmu ke arah mana saja."),
			[](const FHouse& House) { return IsEarly(House); }, Looked, 18.0},
		{TEXT("pegangan"), false, TEXT("{Shift}"), TEXT("Pegangan"), TEXT("Tahan waktu rumahnya miring, biar nggak merosot."),
			[](const FHouse& House) { return IsEarly(House) && House.bCarried && House.CarryAge > 3.0; }, Gripped},
		{TEXT("lompat"), false, TEXT("{Spasi}"), TEXT("Lompat"), TEXT("Damar di luar bisa merasakannya."),
			[](const FHouse& House) { return IsEarly(House) && (House.bCarried || House.AskAge < 100.0); }, Jumped},
		{TEXT("jalan"), false, TEXT("{WASD}"), TEXT("Jalan"), TEXT("Kamu Kirana, yang di dalam rumah."),
			[](const FHouse& House) { return IsEarly(House); }, Walked},
		{TEXT("pakai"), false, TEXT("{E}"), TEXT("Pakai"), TEXT("Dekati barangnya dulu, baru tekan."),
			[](const FHouse& House) { return IsEarly(House) && House.bCarried && House.CarryAge > 14.0; }, Used},
		{TEXT("lihat"), false, TEXT("{KameraK}"), TEXT("Lihat sekitar"), TEXT("Kalau ada yang ketutupan, putar pandanganmu."),
			[](const FHouse& House) { return IsEarly(House) && House.bCarried && House.CarryAge > 24.0; }, Looked, 14.0},
		{TEXT("tanya"), true, TEXT("H"), TEXT("Tanya Pak Jago"), TEXT("Kalau mentok, panggil dia kapan saja."),
			[](const FHouse& House) { return House.Beat == EStoryBeat::Jembatan && House.CarryAge > 60.0; }, Never, 9.0},
		{TEXT("tanya"), false, TEXT("H"), TEXT("Tanya Pak Jago"), TEXT("Kalau mentok, panggil dia kapan saja."),
			[](const FHouse& House) { return House.Beat == EStoryBeat::Jembatan && House.CarryAge > 60.0; }, Never, 9.0},

		// Alat baru dikenalkan sekali, waktu pertama kali dipegang.
		{TEXT("lompat"), true, TEXT("{Enter}"), TEXT("Lompat"), TEXT("Kamu lompat, seisi rumah ikut mental."),
			[](const FHouse& House) { return House.Beat == EStoryBeat::Tangga && House.bStairs && !House.Mend.bParked; }, Jumped},
		{TEXT("putar"), true, TEXT("{Jalan}"), TEXT("Putar badan"), TEXT("Kamu hadap mana, rumahnya ikut hadap situ."),
			[](const FHouse& House) { return House.Beat == EStoryBeat::Talang && House.bAttic && House.Lamps.bPeer; }, Walked, 20.0},
		{TEXT("intip"), false, TEXT("{WASD}"), TEXT("Geser pandangan"), TEXT("Cuma sedikit. Sisanya minta Damar memutar rumah."),
			[](const FHouse& House) { return House.Beat == EStoryBeat::Talang && House.bAttic && House.Lamps.bPeer; }, Walked, 20.0},
		{TEXT("luncur"), true, TEXT("{Jalan}"), TEXT("Condong, rem, dorong"), TEXT("Samping buat condong, mundur ngerem, maju dorong."),
			[](const FHouse& House) { return House.bGutter; }, Walked, 20.0},
		{TEXT("pemberat"), false, TEXT("{AD}"), TEXT("Jadi pemberat"), TEXT("Rumahnya miring ke arah kamu berdiri."),
			[](const FHouse& House) { return House.bGutter; }, Strafed, 20.0},
		{TEXT("sorot"), false, TEXT("{WASD}"), TEXT("Arahkan lampu"), TEXT("Damar cuma bisa jalan cepat di tempat yang terang."),
			[](const FHouse& House) { return House.Beat == EStoryBeat::Tempuran && House.Confluence.bLens; }, Walked, 20.0},
		{TEXT("keran"), false, TEXT("{WASD}"), TEXT("Putar keran"), TEXT("Maju buka, mundur tutup. Dilepas, nutup sendiri."),
			[](const FHouse& House) { return House.Beat == EStoryBeat::Tempuran && House.Confluence.bValve; }, Walked, 20.0},
		{TEXT("panjat"), true, TEXT("{Jalan}"), TEXT("Pindah pegangan"), TEXT("Yang mengkilap licin. Yang gelap belum bisa dipegang."),
			[](const FHouse& House) { return House.Beat == EStoryBeat::Tempuran && House.Confluence.Stage == EConfluence::Roots && House.Confluence.bBusy; }, Walked, 20.0},
		{TEXT("imbang"), true, TEXT("{Jalan}"), TEXT("Jaga imbang"), TEXT("Batangnya oleng ke satu sisi, kamu ke sisi satunya."),
			[](const FHouse& House) { return House.Beat == EStoryBeat::Tempuran && House.Confluence.Stage == EConfluence::Log && House.Confluence.bBusy; }, Strafed, 20.0},
		{TEXT("roda"), true, TEXT("{Jalan}"), TEXT("Jalan di roda"), TEXT("Rodanya bawa kamu turun. Jalan terus ke puncaknya."),
			[](const FHouse& House) { return House.Beat == EStoryBeat::Tempuran && House.Confluence.Stage == EConfluence::Wheel && House.Confluence.bRides; }, Strafed, 20.0},
		{TEXT("engkol"), true, TEXT("{P}"), TEXT("Putar engkol"), TEXT("Sekali tekan, diputar sampai mentok. Jalan, dilepas."),
			[](const FHouse& House) { return House.Beat == EStoryBeat::Bak && House.Bak.Chamber == 0; }, Used, 25.0},
		{TEXT("hela"), true, TEXT("{P}"), TEXT("Ambil tali"), TEXT("Tekan dekat rakitnya, terus jalan buat menarik."),
			[](const FHouse& House) { return House.Beat == EStoryBeat::Bak && House.Bak.bLoaded && House.Bak.Chamber < 0; }, Used, 25.0},
		{TEXT("rata"), false, TEXT("{AD}"), TEXT("Jaga rata"), TEXT("Rakitnya miring ke arah kamu berdiri."),
			[](const FHouse& House) { return House.Beat == EStoryBeat::Bak && House.Bak.GetPour() > 0.1; }, Strafed, 20.0},
		{TEXT("timba"), false, TEXT("{E}"), TEXT("Timba air"), TEXT("Airnya ngumpul di sisi yang rendah. Buang dari situ."),
			[](const FHouse& House) { return House.Beat == EStoryBeat::Bak && House.Bak.Ship > 0.12 && House.Bak.Chamber < FBakSim::Chambers; }, Used, 25.0},
		{TEXT("guling"), true, TEXT("{Jalan}"), TEXT("Gulingkan rumah"), TEXT("Dorong ke samping. Atapnya harus pas ke celah."),
			[](const FHouse& House) { return House.Beat == EStoryBeat::Gorong && House.Pipe.bStuck; }, Strafed, 25.0},
		{TEXT("palang"), false, TEXT("{E}"), TEXT("Pindahkan palang"), TEXT("Cuma satu. Pasang di sisi yang mau jadi lantai."),
			[](const FHouse& House) { return House.Beat == EStoryBeat::Gorong && House.Pipe.bStuck; }, Used, 30.0},
		{TEXT("bayangan"), false, TEXT("{WASD}"), TEXT("Jadi raksasa"), TEXT("Maju ke lampu, bayanganmu membesar. Mundur, mengecil."),
			[](const FHouse& House) { return House.Beat == EStoryBeat::Balai && House.bShade; }, Walked, 20.0},
		{TEXT("tiang"), true, TEXT("{P}"), TEXT("Angkat tiang"), TEXT("Tahan terpalnya. Kalau tiangnya oleng, kamu cepat capek."),
			[](const FHouse& House) { return House.Beat == EStoryBeat::Balai && House.bSeated; }, Used, 30.0},
		{TEXT("tali"), false, TEXT("{E}"), TEXT("Tarik tali"), TEXT("Pindah ke sisi yang kendor dulu, baru tarik."),
			[](const FHouse& House) { return House.Beat == EStoryBeat::Angkot && House.Angkot.Stage == EAngkotStage::Ropes; }, Used, 25.0},
		{TEXT("ketuk"), true, TEXT("{P}"), TEXT("Ketuk dinding"), TEXT("Kasih tahu Kirana sisi yang kendor."),
			[](const FHouse& House) { return House.Beat == EStoryBeat::Angkot && House.Angkot.Stage == EAngkotStage::Ropes; }, Used, 25.0},
		{TEXT("merebah"), false, TEXT("{WASD}"), TEXT("Merebah dan condong"), TEXT("Mundur buat merebah. Samping buat menghindar."),
			[](const FHouse& House) { return House.Beat == EStoryBeat::Angkot && House.Angkot.Stage == EAngkotStage::Fog; }, Walked, 20.0},
		{TEXT("lampu"), true, TEXT("{Jalan}"), TEXT("Sorot jalan"), TEXT("Kirana nggak bisa lihat ke depan. Kamu matanya."),
			[](const FHouse& House) { return House.Beat == EStoryBeat::Angkot && House.Angkot.Stage == EAngkotStage::Fog; }, Walked, 20.0},
		{TEXT("ganjal"), false, TEXT("{E}"), TEXT("Lempar ganjal"), TEXT("Cuma nahan kalau rodanya lagi napak."),
			[](const FHouse& House) { return House.Beat == EStoryBeat::Angkot && House.Angkot.Stage == EAngkotStage::Climb; }, Used, 25.0},
		{TEXT("bongkah"), true, TEXT("{Enter}"), TEXT("Lompat terus"), TEXT("Tanahnya turun kalau kamu injak."),
			[](const FHouse& House) { return House.Beat == EStoryBeat::Lereng; }, Jumped, 20.0},
		{TEXT("kait"), false, TEXT("{E}"), TEXT("Lempar kait"), TEXT("Lepas waktu ayunannya ke depan."),
			[](const FHouse& House) { return House.Beat == EStoryBeat::Lereng; }, Used, 25.0},
		{TEXT("tahan"), false, TEXT("{Shift}"), TEXT("Tahan tali"), TEXT("Damar baru ketarik kalau talinya kamu tahan."),
			[](const FHouse& House) { return House.Beat == EStoryBeat::Lereng && House.Lereng.Hook == EHook::Bitten; }, Gripped, 25.0},
		{TEXT("bidik"), true, TEXT("{IJKL}"), TEXT("Bidik ketapel"), TEXT("Tahan sambil arahkan ke yang mau kamu tembak."),
			[](const FHouse& House) { return House.Beat == EStoryBeat::Kincir && House.Mend.bSling && House.Mend.bParked; }, Tilted},
		{TEXT("tembak"), true, TEXT("{Tembak}"), TEXT("Tembak"), TEXT("Tekan selagi membidik."),
			[](const FHouse& House) { return House.Beat == EStoryBeat::Kincir && House.Mend.bSling && House.Mend.bParked; }, Used, 25.0},
		{TEXT("senter"), false, TEXT("{WASD}"), TEXT("Arahkan cahaya"), TEXT("Cahayanya sampai ke tempat Damar di luar."),
			[](const FHouse& House) { return House.Mend.bParked && House.Mend.bScope; }, Walked, 25.0},
		{TEXT("lori"), false, TEXT("{AD}"), TEXT("Jalankan rumah"), TEXT("Rumahnya di atas rel. Berat badanmu yang bikin jalan."),
			[](const FHouse& House) { return House.Spring.bInside && !House.Spring.bAfloat; }, Strafed},
		{TEXT("lampu"), false, TEXT("{E}"), TEXT("Tarik tali lampu"), TEXT("Sekali buat matikan, sekali lagi buat nyalakan."),
			[](const FHouse& House) { return House.Spring.IsRiding() && House.Spring.bAboard; }, Used},
		{TEXT("papan"), true, TEXT("{Jalan}"), TEXT("Geser di papan"), TEXT("Ada batu yang menjuntai. Pindah ke sisi yang kosong."),
			[](const FHouse& House) { return House.Spring.IsRiding() && House.Spring.bAboard; }, Walked, 16.0},
		{TEXT("tuas"), true, TEXT("{P}"), TEXT("Tarik, putar"), TEXT("Buat tuas, akar, dan roda di dalam gua."),
			[](const FHouse& House) { return House.Spring.bInside && House.Spring.bDocked && !House.Spring.bAfloat; }, Used, 14.0},
		{TEXT("rakit"), false, TEXT("{AD}"), TEXT("Pindah berat"), TEXT("Rakitnya oleng ke arah kalian berdiri."),
			[](const FHouse& House) { return House.Spring.bInside && House.Spring.bAfloat; }, Strafed, 16.0},
		{TEXT("rakit"), true, TEXT("{Jalan}"), TEXT("Pindah berat"), TEXT("Rakitnya oleng ke arah kalian berdiri."),
			[](const FHouse& House) { return House.Spring.bInside && House.Spring.bAfloat; }, Walked, 16.0},
		{TEXT("sandar"), true, TEXT("{IJKL}"), TEXT("Miringkan pelan"), TEXT("Rumahnya bersandar, jadi miringnya bertahan."),
			[](const FHouse& House) { return House.Beat == EStoryBeat::Titipan && House.bLeaned && House.Titip.Where == ETitip::Plank; }, Tilted, 14.0},
		{TEXT("tahan"), false, TEXT("{Shift}"), TEXT("Tahan barangnya"), TEXT("Selama ditahan, dia diam. Lepas, dia meluncur."),
			[](const FHouse& House) { return House.Beat == EStoryBeat::Titipan && House.Titip.Where == ETitip::Plank; }, Gripped},
		{TEXT("layang"), false, TEXT("{AD}"), TEXT("Jaga layangan"), TEXT("Di tengah angin, benangnya paling kencang."),
			[](const FHouse& House) { return House.Beat == EStoryBeat::Titipan && House.Titip.Where == ETitip::Sky; }, Strafed},
		{TEXT("sentak"), false, TEXT("{E}"), TEXT("Sentak benang"), TEXT("Damar di ujung satunya ikut ketarik."),
			[](const FHouse& House) { return House.Beat == EStoryBeat::Titipan && House.Titip.Where == ETitip::Sky; }, Used, 25.0},
		{TEXT("kipas"), false, TEXT("{E}"), TEXT("Kipasi api"), TEXT("Terlalu sering, gosong. Terlalu jarang, padam."),
			[](const FHouse& House) { return House.Beat == EStoryBeat::Sup && House.Soup.IsCooking(); }, [](const FRdtInput& Input, const FHouse&, double) { return Input.bInteract ? 0.34 : 0.0; }},
		{TEXT("aduk"), true, TEXT("{IJKL}"), TEXT("Aduk panci"), TEXT("Goyang rumahnya memutar. Pelan saja."),
			[](const FHouse& House) { return House.Beat == EStoryBeat::Sup && House.Soup.IsCooking(); }, Tilted},
		{TEXT("ayun"), true, TEXT("{Jalan}"), TEXT("Berayun"), TEXT("Kamu bergantung di bawah. Ayunanmu menggeser rumah."),
			[](const FHouse& House) { return House.Beat == EStoryBeat::Balon && House.Balloon.bFlying; }, Walked},
		{TEXT("lempar"), true, TEXT("{Tembak}"), TEXT("Lempar jeruk"), TEXT("Buat ngusir yang ganggu."),
			[](const FHouse& House) { return House.Beat == EStoryBeat::Balon && House.Balloon.bFlying; }, Used, 25.0},
	};
}

TConstArrayView<FRdtLesson> FRdtLessons::All()
{
	return Lessons;
}

const FRdtLesson* FRdtLessons::Get(bool bDamar) const
{
	const int32 Now = Desks[bDamar ? 0 : 1].Now;
	return Now == INDEX_NONE ? nullptr : &Lessons[Now];
}

bool FRdtLessons::Knows(const TCHAR* Id, bool bDamar) const
{
	const int32 Index = All().IndexOfByPredicate([Id, bDamar](const FRdtLesson& One) { return One.bDamar == bDamar && FCString::Strcmp(One.Id, Id) == 0; });
	return Known.Contains(Index);
}

void FRdtLessons::SkipBasics()
{
	for (int32 Index = 0; Index < int32(UE_ARRAY_COUNT(Lessons)); ++Index)
	{
		if (FCString::Strcmp(Lessons[Index].Id, TEXT("tanya")) == 0)
		{
			return;
		}
		Known.Add(Index);
	}
}

void FRdtLessons::Learn(int32 Index)
{
	// Tombol yang sama bisa diajarkan di malam pembuka atau di Bab 1. Sekali bisa, kembarannya tidak muncul lagi.
	for (int32 Twin = 0; Twin < int32(UE_ARRAY_COUNT(Lessons)); ++Twin)
	{
		if (Lessons[Twin].bDamar == Lessons[Index].bDamar && FCString::Strcmp(Lessons[Twin].Id, Lessons[Index].Id) == 0)
		{
			Known.Add(Twin);
		}
	}
}

void FRdtLessons::Feed(bool bDamar, const FRdtInput& Input, const UHouseStateSubsystem& House, double Dt, bool bSeen)
{
	if (!House.Damar.IsValid() || !House.House.IsValid() || House.bScene)
	{
		return;
	}
	FDesk& Desk = Desks[bDamar ? 0 : 1];
	if (Desk.DoneAge >= 0.0)
	{
		Desk.DoneAge += Dt;
		if (Desk.DoneAge > 0.9)
		{
			Desk = FDesk();
			Desk.Rest = 0.5;
		}
		return;
	}
	Desk.Rest -= Dt;
	for (int32 Index = 0; Index < int32(UE_ARRAY_COUNT(Lessons)); ++Index)
	{
		const FRdtLesson& One = Lessons[Index];
		if (One.bDamar != bDamar || Known.Contains(Index) || !One.When(House))
		{
			if (Index == Desk.Now)
			{
				// Saatnya sudah lewat. Kartunya boleh kembali kalau nanti dibutuhkan lagi.
				Desk = FDesk();
			}
			continue;
		}
		if (Index != Desk.Now && (One.Did == &Walked || One.Did == &Looked))
		{
			// Jalan dan melihat sekitar yang dicoba tanpa disuruh juga dihitung bisa.
			double& Sum = Tried.FindOrAdd(Index);
			Sum += One.Did(Input, House, Dt);
			if (Sum > 1.6)
			{
				Learn(Index);
				continue;
			}
		}
		if (Desk.Now == INDEX_NONE && Desk.Rest <= 0.0)
		{
			Desk.Now = Index;
			Desk.Age = Desk.Progress = 0.0;
		}
		if (Desk.Now != Index)
		{
			if (Index < Desk.Now && Desk.Age > 4.0)
			{
				// Yang di atas lebih dibutuhkan sekarang. Yang tergeser kembali nanti kalau belum dicoba.
				Desk.Now = Index;
				Desk.Age = Desk.Progress = 0.0;
			}
			else
			{
				continue;
			}
		}
		Desk.Age += bSeen ? Dt : 0.0;
		Desk.Progress = FMath::Min(1.0, Desk.Progress + One.Did(Input, House, Dt));
		if (Desk.Progress >= 1.0)
		{
			Learn(Index);
			Desk.DoneAge = 0.0;
		}
		else if (Desk.Age > One.Long)
		{
			Learn(Index);
			Desk = FDesk();
			Desk.Rest = 1.0;
		}
	}
}
