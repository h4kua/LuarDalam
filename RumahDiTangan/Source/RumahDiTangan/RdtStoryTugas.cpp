// Baris kedua di bawah tugas: tombol yang berguna sekarang dan akibatnya. Yang disebut kemampuannya, bukan jawaban teka-tekinya.
#include "HouseCarried.h"
#include "HouseStateSubsystem.h"
#include "RdtCharacters.h"
#include "RdtStory.h"
#include "SlidingCabinet.h"

namespace
{
	using FHow = TPair<FString, FString>;

	const TCHAR* const Wait = TEXT("Sambil nunggu, lihat-lihat dulu");
}

FHow FRdtStory::GetHow(bool bDamar) const
{
	const FMendSim& M = House.Mend;
	const FRdtMemories& Past = House.Memories;
	const FHow None, Idle(FString(), Wait), Follow(FString(), TEXT("Ikuti panah kuning"));
	if (!House.Damar.IsValid() || !House.Kirana.IsValid() || GetObjective(bDamar).IsEmpty())
	{
		return None;
	}
	if (House.bTrail)
	{
		return GetTrailHow(bDamar);
	}
	switch (House.Beat)
	{
	case EStoryBeat::Genteng:
		if (!bDamar)
		{
			return Follow;
		}
		return FHow(TEXT("{P}"), !Done.Contains(TEXT("papan berdiri")) ? TEXT("dekati papannya, lalu tancapkan") : House.Night.Roof.IsDone() ? TEXT("turun lewat papan yang tadi") : TEXT("dekati yang bocor, lalu tambal"));
	case EStoryBeat::Angkat:
		return bDamar ? FHow(TEXT("{P}"), TEXT("dekati rumahnya, lalu angkat")) : None;
	case EStoryBeat::Intip:
		if (!Done.Contains(TEXT("mata raksasa")))
		{
			return None;
		}
		if (House.bNight)
		{
			return bDamar ? (Done.Contains(TEXT("jembatan putus")) ? Idle : Follow) : Done.Contains(TEXT("catatan pohon")) ? Idle : FHow(TEXT("{E}"), TEXT("dekati barang, lalu periksa"));
		}
		return FHow(bDamar ? TEXT("{P}") : TEXT("{E}"), TEXT("dekati barang, lalu periksa"));
	case EStoryBeat::Jembatan:
		if (House.Cabinet->GetSim().Phase == ESlidePhase::Bridged)
		{
			return bDamar ? FHow(FString(), TEXT("Tahan rumahnya tetap tegak")) : Follow;
		}
		return bDamar ? FHow(TEXT("{IJKL}"), TEXT("miringkan rumah, isinya ikut geser")) : FHow(TEXT("{Shift}"), TEXT("tahan, biar kamu nggak ikut merosot"));
	case EStoryBeat::Tangga:
		if (House.bUpper)
		{
			return bDamar ? FHow(TEXT("{IJKL}"), TEXT("miringkan rumah, perabotnya meluncur")) : FHow(TEXT("{Spasi}"), TEXT("lompat ke perabot, jangan ke lubang"));
		}
		if (bDamar)
		{
			return M.bParked ? Idle : House.Stairs.bTop ? (House.Stairs.IsStumpFree() ? FHow(TEXT("{P}"), TEXT("dekati batang pohon, lalu taruh")) : FHow(TEXT("{P}"), TEXT("periksa sekitar batang pohon")))
				: House.bStairs ? (House.Stairs.bBell[1] ? FHow(TEXT("{Enter}"), TEXT("lompat, isi rumah ikut mental")) : FHow(TEXT("{IJKL}"), TEXT("miringkan rumah, isinya ikut geser"))) : None;
		}
		return !House.bStairs ? FHow(TEXT("{WASD}"), TEXT("jalan ke tangganya")) : House.Stairs.bTop && !House.Stairs.IsStumpFree() ? FHow(TEXT("{E}"), TEXT("periksa barang di dekat pintu")) : FHow(TEXT("{Spasi}"), TEXT("lompat, minta Damar geser barangnya"));
	case EStoryBeat::Talang:
		if (House.bAttic)
		{
			return bDamar ? FHow(TEXT("{Jalan}"), TEXT("putar badan, rumahnya ikut berputar")) : House.Lamps.bPeer ? FHow(TEXT("{WASD}"), TEXT("geser pandangan, minta Damar berputar")) : FHow(TEXT("{E}"), TEXT("dekati jendela bulat, lalu intip"));
		}
		if (!House.bGutter)
		{
			return bDamar ? FHow(TEXT("{Jalan}"), TEXT("jalan ke mulut talangnya")) : Idle;
		}
		return bDamar ? FHow(TEXT("{Jalan}"), TEXT("condong ke samping, mundur buat ngerem")) : FHow(TEXT("{AD}"), TEXT("rumah miring ke arah kamu berdiri"));
	case EStoryBeat::Tempuran:
		return GetConfluenceHow(bDamar);
	case EStoryBeat::Bak:
		return GetBakHow(bDamar);
	case EStoryBeat::Gorong:
		return GetPipeHow(bDamar);
	case EStoryBeat::Balai:
		return GetHallHow(bDamar);
	case EStoryBeat::Angkot:
		return GetRideHow(bDamar);
	case EStoryBeat::Lereng:
		return GetSlopeHow(bDamar);
	case EStoryBeat::Kincir:
		if (bDamar)
		{
			return !M.bParked || M.IsComplete() || M.Blades == FMendSim::All ? FHow(TEXT("{P}"), TEXT("ikuti panah kuning, lalu tekan")) : M.bSling ? FHow(TEXT("{IJKL}"), TEXT("bidik, lalu tembak pakai ketapel")) : FHow(TEXT("{P}"), TEXT("dekati barang, lalu ambil"));
		}
		return !M.bParked ? FHow(TEXT("{Shift}"), TEXT("tahan buat pegangan")) : M.IsComplete() ? Idle : M.bScope ? FHow(TEXT("{WASD}"), TEXT("arahkan cahaya ke luar")) : FHow(TEXT("{E}"), TEXT("dekati barang, lalu pakai"));
	case EStoryBeat::Sumber:
		if (!House.Spring.bInside)
		{
			return bDamar ? FHow(TEXT("{P}"), TEXT("dekati barang, lalu periksa")) : FHow(TEXT("{E}"), TEXT("dekati sakelar, lalu nyalakan"));
		}
		if (House.Spring.IsRiding())
		{
			return bDamar ? (House.Spring.bAboard ? FHow(TEXT("{Jalan}"), TEXT("geser ke sisi papan yang kosong")) : Follow) : FHow(TEXT("{AD}"), TEXT("rumah meluncur ke arah kamu berdiri"));
		}
		return House.Spring.bAfloat ? FHow(bDamar ? TEXT("{Jalan}") : TEXT("{AD}"), TEXT("rakitnya oleng ke arah kalian berdiri")) : bDamar ? FHow(TEXT("{P}"), TEXT("tarik atau putar yang di dekatmu")) : FHow(TEXT("{AD}"), TEXT("rumah meluncur ke arah kamu berdiri"));
	case EStoryBeat::Air:
		if (House.Handle.Phase < EHandlePhase::Held || bDamar)
		{
			return bDamar ? FHow(TEXT("{IJKL}"), TEXT("miringkan rumah, isinya ikut geser")) : FHow(TEXT("{E}"), TEXT("dekati barang, lalu periksa"));
		}
		return !House.Water.bTapOpen ? FHow(TEXT("{E}"), TEXT("dekati keran, lalu pasang")) : FHow(TEXT("{Spasi}"), TEXT("naik ke tempat yang tinggi"));
	case EStoryBeat::Titipan:
		if (House.Titip.Where == ETitip::Sky)
		{
			return bDamar ? FHow(TEXT("{Enter}"), TEXT("lompat waktu benangnya disentak")) : FHow(TEXT("{AD}"), TEXT("jaga layangan tetap di tengah"));
		}
		return bDamar ? (House.bLeaned ? FHow(TEXT("{IJKL}"), TEXT("miringkan pelan, dilepas pun bertahan")) : House.Titip.Where == ETitip::Plank && !GetTitipGoal(true) ? FHow(TEXT("{P}"), TEXT("sandarkan rumahnya di depan bangku")) : Follow) : House.Titip.Where == ETitip::Plank ? FHow(TEXT("{Shift}"), TEXT("tahan barangnya, lepas biar meluncur")) : FHow(TEXT("{E}"), TEXT("dekati barang, lalu ambil"));
	case EStoryBeat::Sup:
		if (House.Soup.IsCooking())
		{
			return bDamar ? FHow(TEXT("{IJKL}"), TEXT("putar pelan-pelan buat mengaduk")) : FHow(TEXT("{E}"), TEXT("kipasi api, jangan terlalu sering"));
		}
		return bDamar ? (M.bParked ? FHow(TEXT("{P}"), TEXT("ketuk dinding rumahnya, tanya Kirana yang mana")) : House.bCellar && !House.Soup.bSalt ? FHow(TEXT("{IJKL}"), TEXT("miringkan rumahnya, tanya Kirana ke mana")) : FHow(TEXT("{P}"), TEXT("dekati, lalu pakai"))) : House.bCellar && !House.Soup.bGrass ? FHow(TEXT("{Spasi}"), TEXT("lompat waktu pijakannya dekat")) : FHow(TEXT("{E}"), TEXT("dekati barang, lalu pakai"));
	case EStoryBeat::Balon:
		return bDamar ? FHow(TEXT("{Jalan}"), TEXT("berayun ke daun, asap, atau burung yang naik")) : FHow(TEXT("{E}"), TEXT("kipasi api, tutup jendela yang terbuka"));
	case EStoryBeat::Kecil:
		if (!House.bTiny)
		{
			return bDamar ? FHow(TEXT("{Jalan}"), TEXT("lari, belok mendadak")) : FHow(TEXT("{E}"), TEXT("ambil, lalu lempar dari jendela"));
		}
		return bDamar ? (Past.Toy == EToy::None ? FHow(TEXT("{P}"), TEXT("taruh rumah di mainan, lalu mainkan")) : None) : FHow(TEXT("{Spasi}"), TEXT("lompat, minta Damar gerakkan rumahnya"));
	default:
		// Selama dikejar Oyen, tugasnya sendiri sudah berupa aba-aba.
		return None;
	}
}
