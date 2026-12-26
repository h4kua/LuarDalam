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
		{TEXT("bidik"), true, TEXT("{IJKL}"), TEXT("Bidik ketapel"), TEXT("Tahan sambil arahkan ke yang mau kamu tembak."),
			[](const FHouse& House) { return House.Beat == EStoryBeat::Kincir && House.Mend.bSling && House.Mend.bParked; }, Tilted},
		{TEXT("tembak"), true, TEXT("{Tembak}"), TEXT("Tembak"), TEXT("Tekan selagi membidik."),
			[](const FHouse& House) { return House.Beat == EStoryBeat::Kincir && House.Mend.bSling && House.Mend.bParked; }, Used, 25.0},
		{TEXT("senter"), false, TEXT("{WASD}"), TEXT("Arahkan cahaya"), TEXT("Cahayanya sampai ke tempat Damar di luar."),
			[](const FHouse& House) { return House.Mend.bParked && House.Mend.bScope; }, Walked, 25.0},
		{TEXT("lori"), false, TEXT("{AD}"), TEXT("Jalankan rumah"), TEXT("Rumahnya di atas rel. Berat badanmu yang bikin jalan."),
			[](const FHouse& House) { return House.Spring.bInside && !House.Spring.bAfloat; }, Strafed},
		{TEXT("lampu"), false, TEXT("{E}"), TEXT("Sentak tali lampu"), TEXT("Lampunya terang sebentar. Kelelawar nggak suka."),
			[](const FHouse& House) { return House.Spring.bInside && !House.Spring.bAfloat; }, Used},
		{TEXT("tuas"), true, TEXT("{P}"), TEXT("Tarik, putar"), TEXT("Buat tuas, akar, dan roda di dalam gua."),
			[](const FHouse& House) { return House.Spring.bInside && !House.Spring.bAfloat; }, Used, 14.0},
		{TEXT("rakit"), false, TEXT("{AD}"), TEXT("Pindah berat"), TEXT("Rakitnya oleng ke arah kalian berdiri."),
			[](const FHouse& House) { return House.Spring.bInside && House.Spring.bAfloat; }, Strafed, 16.0},
		{TEXT("rakit"), true, TEXT("{Jalan}"), TEXT("Pindah berat"), TEXT("Rakitnya oleng ke arah kalian berdiri."),
			[](const FHouse& House) { return House.Spring.bInside && House.Spring.bAfloat; }, Walked, 16.0},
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

void FRdtLessons::Feed(bool bDamar, const FRdtInput& Input, const UHouseStateSubsystem& House, double Dt)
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
				Known.Add(Index);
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
		Desk.Age += Dt;
		Desk.Progress = FMath::Min(1.0, Desk.Progress + One.Did(Input, House, Dt));
		if (Desk.Progress >= 1.0)
		{
			Known.Add(Index);
			Desk.DoneAge = 0.0;
		}
		else if (Desk.Age > One.Long)
		{
			Known.Add(Index);
			Desk = FDesk();
			Desk.Rest = 1.0;
		}
	}
}
