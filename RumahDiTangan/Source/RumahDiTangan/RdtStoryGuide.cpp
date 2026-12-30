// Pak Jago si penunjuk arah: tujuan berikutnya, petunjuk, dan memanggil pemain yang menjauh dari ceritanya.
#include "HouseCarried.h"
#include "HouseKitchen.h"
#include "RdtCellar.h"
#include "RdtChapters.h"
#include "RdtCharacters.h"
#include "RdtGameMode.h"
#include "RdtPlaces.h"
#include "RdtSound.h"
#include "RdtStory.h"
#include "RdtTitip.h"
#include "RdtValley.h"
#include "SlidingCabinet.h"
#include "WaterGate.h"

namespace
{
	/** Detik tanpa tugas baru sebelum Pak Jago menolong sendiri. */
	constexpr double Patience = 45.0;
	/** Sejauh ini (cm) menjauh dari tujuan, dan selama ini, baru dipanggil balik. */
	constexpr double StrayFar[] = {750.0, 420.0};
	constexpr double StrayLong = 5.0;
	constexpr double CallGap = 24.0;

	/** Gambang Nenek di ruang raksasa, cm rumah. */
	const FVector Chime(RdtGiant::BarX + RdtGiant::BarWide * RdtGiant::Bars * 0.5, (RdtGiant::BarY0 + RdtGiant::BarY1) * 0.5, RdtGiant::BarTop);
}

TOptional<FVector> FRdtStory::GetGoal(bool bDamar) const
{
	const ADamarCharacter* Damar = House.Damar.Get();
	const AHouseCarried* Carried = House.House.Get();
	if (!Damar || !Carried || !House.Kirana.IsValid() || bStaging || Game.GetScene())
	{
		return {};
	}
	if (House.bTrail)
	{
		return GetTrailGoal(bDamar);
	}
	const FVector Here = Damar->GetActorLocation();
	const FMendSim& M = House.Mend;
	const FRdtMemories& Past = House.Memories;
	auto Room = [this](const FVector& Spot) { return House.GetRoomSpace().TransformPosition(Spot); };
	if (const TOptional<FVector> Hunted = GetHuntGoal(bDamar))
	{
		return Hunted;
	}
	if (House.Beat == EStoryBeat::Sup && !House.Soup.bHatch)
	{
		return bDamar && !Done.Contains(TEXT("masuk kabut")) && Lines.Num() == 0 ? FVector(2780.0, 0.0, 60.0) : TOptional<FVector>();
	}
	if (House.bNight && House.Beat <= EStoryBeat::Intip && House.Beat != EStoryBeat::Angkat)
	{
		return GetNightGoal(bDamar);
	}
	switch (House.Beat)
	{
	case EStoryBeat::Angkat:
		return bDamar ? Carried->GetActorLocation() + FVector(0.0, 0.0, 40.0) : TOptional<FVector>();

	case EStoryBeat::Jembatan:
		return !bDamar && House.Cabinet->GetSim().Phase == ESlidePhase::Bridged ? Room(FVector(290.0, 60.0, 20.0)) : TOptional<FVector>();

	case EStoryBeat::Tangga:
		return GetStairsGoal(bDamar);

	case EStoryBeat::Sumber:
		return GetSpringGoal(bDamar);

	case EStoryBeat::Titipan:
		return GetTitipGoal(bDamar);

	case EStoryBeat::Talang:
		return GetGutterGoal(bDamar);
	case EStoryBeat::Tempuran:
		return GetConfluenceGoal(bDamar);
	case EStoryBeat::Balai:
		return GetHallGoal(bDamar);
	case EStoryBeat::Bak:
		return GetBakGoal(bDamar);
	case EStoryBeat::Gorong:
	case EStoryBeat::Angkot:
		return {};
	case EStoryBeat::Lereng:
		return GetSlopeGoal(bDamar);
	case EStoryBeat::Kincir:
		if (M.bInstalled)
		{
			return {};
		}
		if (bDamar)
		{
			if (!M.bParked)
			{
				return M.IsComplete() && Gate.IsValid() ? Gate->GetWheelLocation() : RdtMend::Stump;
			}
			if (M.IsComplete() || M.Blades == FMendSim::All)
			{
				return RdtMend::Stump;
			}
			if (!M.bSling)
			{
				return RdtMend::Sling;
			}
			if (M.VaneTime < 0.0 && Done.Contains(TEXT("loteng")))
			{
				return ARdtValley::GetVane(House);
			}
			if (!(M.Blades & 1))
			{
				return M.GetBlade(0);
			}
			if (!(M.Blades & 2))
			{
				// Bunga di sungai, jamur, sulur tebing, lalu bilahnya.
				return Here.Y > RdtMend::BudSpots[2].Y - 60.0 ? FVector(RdtMend::BudSpots[Here.Y > RdtMend::BudSpots[0].Y ? 0 : Here.Y > RdtMend::BudSpots[1].Y ? 1 : 2], RdtMend::Water + 20.0)
					: Here.Z < 150.0 ? RdtMend::VineFoot : M.GetBlade(1);
			}
			return FVector::Dist2D(Here, RdtMend::BladeSpots[2]) > 420.0 ? FVector(RdtMend::LogFrom, RdtMend::LogY, RdtMend::Water + 30.0) : M.GetBlade(2);
		}
		if (!M.bParked || M.IsComplete())
		{
			return {};
		}
		if (!House.bAttic)
		{
			return Room(RdtMend::Ladder + FVector(0.0, 0.0, 60.0));
		}
		if (M.HasChestLanded() && !M.bHasLens)
		{
			return Room(RdtMend::Chest + FVector(0.0, 0.0, 30.0));
		}
		if (M.bScope)
		{
			return {};
		}
		if (M.bHasLens && (!M.bLensPlaced || M.Blades != FMendSim::All))
		{
			return Room(RdtMend::Lens + FVector(0.0, 0.0, 60.0));
		}
		for (int32 Index = 0; Index < RdtMend::Pegs; ++Index)
		{
			if (!(M.Pegs & (1 << Index)))
			{
				return Room(RdtMend::PegSpots[Index]);
			}
		}
		return {};

	case EStoryBeat::Air:
		if (House.IsWashedOut())
		{
			return {};
		}
		if (bDamar)
		{
			if (House.Handle.Phase < EHandlePhase::Held || !Gate.IsValid())
			{
				return {};
			}
			return House.Water.Wheel < 1.0 ? Gate->GetWheelLocation() : Gate->GetActorLocation() + FVector(150.0, 0.0, 110.0);
		}
		if (House.Handle.Phase < EHandlePhase::Held)
		{
			return Room(House.Handle.Pos);
		}
		if (!House.Water.bTapOpen && House.Water.Wheel < 1.0)
		{
			return Room(AHouseKitchen::SinkLocation);
		}
		return House.Water.Wheel < 1.0 ? Room(FVector(465.0, 190.0, 84.0)) : TOptional<FVector>();

	case EStoryBeat::Sup:
	{
		const FSoupSim& Soup = House.Soup;
		switch (Soup.GetStage())
		{
		case FSoupSim::EStage::Salt:
			if (bDamar)
			{
				return {};
			}
			return Room(!House.bCellar ? RdtCellar::Hatch : !Soup.bUmbrella ? RdtCellar::Stand + FVector(0.0, 0.0, 120.0) : RdtCellar::Salt + FVector(0.0, 0.0, 50.0));
		case FSoupSim::EStage::Grass:
			if (bDamar)
			{
				return !House.Mend.bParked ? RdtMend::Stump : TOptional<FVector>();
			}
			if (!House.Mend.bParked)
			{
				return {};
			}
			return Room(!House.bCellar ? RdtCellar::Hatch : House.GetKiranaFeet().Z < 150.0 ? RdtCellar::Ledge + FVector(0.0, 0.0, 130.0) : RdtCellar::Grass + FVector(0.0, 0.0, 80.0));
		case FSoupSim::EStage::Leaves:
			if (bDamar)
			{
				return House.Mend.bParked ? RdtMend::Stump : House.bCellar ? TOptional<FVector>() : Soup.Leaf == FSoupSim::ELeaf::Outside ? FVector(Soup.Drop, 60.0) : RdtCellar::Tree + FVector(0.0, 0.0, 150.0);
			}
			if (House.bCellar)
			{
				const FVector Feet = House.GetKiranaFeet();
				return Room(Feet.Z > 420.0 ? FVector(560.0, -380.0, RdtCellar::Grass.Z + 70.0) : Feet.Z < 150.0 ? RdtCellar::Ledge + FVector(0.0, 0.0, 130.0) : RdtCellar::Rope + FVector(0.0, 0.0, 70.0));
			}
			return Soup.Leaf == FSoupSim::ELeaf::Inside ? Room(FVector(Soup.Land, 40.0)) : !Soup.IsSliced() ? Room(RdtCellar::Board + FVector(0.0, 0.0, 34.0)) : TOptional<FVector>();
		case FSoupSim::EStage::Pot:
			return bDamar ? TOptional<FVector>() : Room(Soup.IsSliced() ? RdtCellar::Stove + FVector(0.0, 0.0, 110.0) : RdtCellar::Board + FVector(0.0, 0.0, 34.0));
		default:
			return {};
		}
	}

	case EStoryBeat::Balon:
		if (!House.Balloon.bFlying)
		{
			return {};
		}
		if (bDamar)
		{
			for (const FBalloonSim::FRing& Ring : House.Balloon.Rings)
			{
				if (!Ring.bPassed)
				{
					return House.Balloon.GetRing(Ring) + FVector(0.0, 0.0, 60.0);
				}
			}
			return {};
		}
		return Room(House.Balloon.bOpen[0] ? ARdtCellar::Windows[0] : House.Balloon.bOpen[1] ? ARdtCellar::Windows[1] : RdtCellar::Stove + FVector(0.0, 0.0, 110.0));

	case EStoryBeat::Kecil:
	{
		if (!House.bTiny)
		{
			const ARdtGarden* Garden = ARdtGarden::Find(Game.GetWorld());
			const FEscapeSim& Escape = Past.Escape;
			if (!bDamar)
			{
				if (Escape.Key == FEscapeSim::EKey::Lost && Escape.bOn)
				{
					return GetHuntGoal(false);
				}
				return Escape.bOn ? Room(FVector(FEscapeSim::WindowX, FEscapeSim::WindowY, 120.0)) : TOptional<FVector>();
			}
			if (Escape.Key == FEscapeSim::EKey::Air || Escape.Key == FEscapeSim::EKey::Ground)
			{
				return Escape.KeySpot + FVector(0.0, 0.0, 60.0);
			}
			return (Garden && Garden->bGateOpen) || Escape.Key == FEscapeSim::EKey::Held ? RdtGarden::Gate + FVector(0.0, 60.0, 110.0) : TOptional<FVector>();
		}
		if (Past.Found == FRdtMemories::AllFound)
		{
			return {};
		}
		const bool bHerding = Past.Music.IsPlaying() && !Past.Has(EMemory::Hens) && Past.Herd.CountInside() < FHerdSim::Count;
		if (bDamar)
		{
			if (Past.Toy != EToy::None)
			{
				return {};
			}
			if (Past.CanTakeCollar())
			{
				return RdtGarden::CoopDoor + FVector(0.0, 0.0, 60.0);
			}
			if (bHerding)
			{
				return RdtGarden::RampFoot + FVector(0.0, 0.0, 60.0);
			}
			const TPair<EMemory, FVector> Toys[] = {{EMemory::Swing, RdtGarden::Swing}, {EMemory::Well, RdtGarden::Well}, {EMemory::Bike, RdtGarden::Bike}};
			TOptional<FVector> Near;
			for (const TPair<EMemory, FVector>& Toy : Toys)
			{
				if (!Past.Has(Toy.Key) && (!Near || FVector::Dist2D(Here, Toy.Value) < FVector::Dist2D(Here, *Near)))
				{
					Near = Toy.Value + FVector(0.0, 0.0, 110.0);
				}
			}
			return Near;
		}
		switch (Past.Toy)
		{
		case EToy::Swing:
			if (!Past.Has(EMemory::Swing))
			{
				const FVector Feet = House.GetKiranaFeet();
				return Room(Feet.X < RdtGiant::TowerB.X1 + 8.0 && Feet.Z > 40.0 ? RdtGiant::Hearts[0] : FVector(-168.0, -175.0, RdtGiant::TowerA.Top + 8.0));
			}
			break;
		case EToy::Well:
			if (!Past.Has(EMemory::Well))
			{
				return Room(!Past.Well.bPlugged ? RdtGiant::Drain + FVector(0.0, 0.0, 8.0) : Past.Well.Sail > 0.9 ? RdtGiant::Hearts[1] : Past.Well.GetBoat() + FVector(0.0, 0.0, 10.0));
			}
			break;
		case EToy::Bike:
			if (!Past.Has(EMemory::Bike))
			{
				return Past.Rail.Along < 20.0 ? Room(FVector(-182.0, 55.0, 18.0)) : Room(RdtGiant::Hearts[2]);
			}
			break;
		default:
			break;
		}
		if (!Past.Has(EMemory::Hens))
		{
			return Past.Herd.CountInside() == FHerdSim::Count ? Room(RdtGiant::Hearts[3]) : bHerding ? TOptional<FVector>() : Room(Chime);
		}
		return {};
	}

	case EStoryBeat::Bos:
	{
		const FOyenSim& Oyen = Past.Oyen;
		if (bDamar)
		{
			return Oyen.Mood == EOyen::Ticklish || Oyen.Mood == EOyen::Sulking ? FVector(Oyen.Pos, 60.0 + 60.0 * Oyen.Size) : Oyen.Mood == EOyen::Following ? RdtGarden::Box + FVector(0.0, 0.0, 70.0) : TOptional<FVector>();
		}
		if (Oyen.Phase < FOyenSim::Hunt)
		{
			return Oyen.Mood == EOyen::Stuck || (Oyen.Mood == EOyen::Hooked && Oyen.Time > FOyenSim::RakeTime) ? Room(Oyen.Paw + FVector(0.0, 0.0, 14.0)) : TOptional<FVector>();
		}
		return Oyen.Phase == FOyenSim::Hunt ? Room(Oyen.GetBall() + FVector(0.0, 0.0, 14.0)) : Oyen.Mood == EOyen::Asleep || Past.Music.IsPlaying() ? TOptional<FVector>() : Room(Chime);
	}

	default:
		return {};
	}
}

TPair<const TCHAR*, const TCHAR*> FRdtStory::GetHint() const
{
	const FMendSim& M = House.Mend;
	const FRdtMemories& Past = House.Memories;
	if (const TPair<const TCHAR*, const TCHAR*> Hunted = GetHuntHint(); Hunted.Key)
	{
		return Hunted;
	}
	if (House.bTrail)
	{
		return {TEXT("J Ikuti jalannya, Dam. Cuma satu."), TEXT("J Paritnya dangkal. Kecebur juga nggak apa-apa.")};
	}
	if (House.bNight && House.Beat < EStoryBeat::Angkat)
	{
		// Pak Jago belum bicara.
		return {nullptr, nullptr};
	}
	switch (House.Beat)
	{
	case EStoryBeat::Angkat:
		return {TEXT("J Rumahnya di depanmu, Dam. Dekati saja."), TEXT("J Ikuti panah kuning sampai ke rumahnya, Dam, lalu tekan {P}.")};
	case EStoryBeat::Intip:
		return {TEXT("J Miringkan sedikit rumahnya, Dam. Atapnya nanti kebuka."), TEXT("J Tahan {IJKL}, Dam. Nanti Kirana kelihatan.")};
	case EStoryBeat::Jembatan:
		if (House.Cabinet->GetSim().Phase == ESlidePhase::Bridged)
		{
			return {TEXT("J Lemarinya sudah pas. Ayo nyeberang, Kirana."), TEXT("J Damar diam dulu. Kirana jalan di atas lemari ke dapur.")};
		}
		if (!Done.Contains(TEXT("lemari geser")))
		{
			return {TEXT("J Apa yang terjadi di dalam kalau rumahnya dimiringkan, Dam?"), TEXT("J Tahan {IJKL}, Dam. Lihat barang yang paling besar.")};
		}
		return {TEXT("J Lemari itu bisa jadi jembatan, asal berhenti di atas lubang."), TEXT("J Kirana tahan {Shift}. Damar miringkan ke arah lubang, lalu tegakkan pelan-pelan.")};
	case EStoryBeat::Tangga:
		return GetStairsHint();
	case EStoryBeat::Sumber:
		return GetSpringHint();
	case EStoryBeat::Titipan:
		return GetTitipHint();
	case EStoryBeat::Talang:
		return GetGutterHint();
	case EStoryBeat::Tempuran:
		return GetConfluenceHint();
	case EStoryBeat::Bak:
		return GetBakHint();
	case EStoryBeat::Gorong:
		return GetPipeHint();
	case EStoryBeat::Balai:
		return GetHallHint();
	case EStoryBeat::Angkot:
		return GetRideHint();
	case EStoryBeat::Lereng:
		return GetSlopeHint();
	case EStoryBeat::Kincir:
		if (!M.bParked)
		{
			return M.IsComplete() ? TPair<const TCHAR*, const TCHAR*>{TEXT("J Semua sudah lengkap. Bawa ke kincir, Dam."), TEXT("J Berdiri dekat kincir di samping gerbang, lalu tekan {P}.")}
				: TPair<const TCHAR*, const TCHAR*>{TEXT("J Taruh rumahnya di batang pohon, Dam. Di sebelah kanan jalan."), TEXT("J Ikuti panah kuning ke batang pohon, lalu tekan {P}.")};
		}
		if (!M.bSling)
		{
			return {TEXT("J Kakek suka naruh barang di kursinya, Dam."), TEXT("J Ada ketapel di kursi Kakek. Dekati, lalu tekan {P}.")};
		}
		if (M.VaneTime < 0.0)
		{
			return House.bAttic ? TPair<const TCHAR*, const TCHAR*>{TEXT("J Hhh... ya sudah. Tembak aku saja, Dam. Pelan-pelan ya."), TEXT("J Arahkan pakai {IJKL} ke aku, terus tekan {Tembak}. Aku merem.")}
				: TPair<const TCHAR*, const TCHAR*>{TEXT("J Kirana, tangga itu ke loteng. Coba naik."), TEXT("J Dekati tangga di dapur, Kirana, lalu tekan {E}.")};
		}
		if (M.HasChestLanded() && !M.bLensPlaced)
		{
			return M.bHasLens ? TPair<const TCHAR*, const TCHAR*>{TEXT("J Kaca itu cocok buat jendela bulat, Kirana."), TEXT("J Bawa kacanya ke jendela bulat, lalu tekan {E}.")}
				: TPair<const TCHAR*, const TCHAR*>{TEXT("J Petinya sudah turun. Isinya apa, ya?"), TEXT("J Dekati peti di tengah loteng, Kirana, lalu tekan {E}.")};
		}
		if (!(M.Blades & 1))
		{
			return {TEXT("J Gagak itu gampang tergoda benda berkilau."), TEXT("J Kirana senterin gagaknya, bawa menjauh. Lalu Damar tembak talinya.")};
		}
		if (!(M.Blades & 2))
		{
			return {TEXT("J Yang satu nyangkut di atas tebing. Nyeberangnya lewat bunga."), TEXT("J Kirana senterin bunganya sampai mekar. Damar lompat di atasnya.")};
		}
		if (!(M.Blades & 4))
		{
			return {TEXT("J Yang satu lagi di pulau tengah kolam."), TEXT("J Damar naik kayu hanyut ke pulau. Kirana senterin bunganya sampai mekar.")};
		}
		return {TEXT("J Paku kayunya ada di loteng. Kakek suka naruh di tempat tinggi."), TEXT("J Ikuti panah kuning, Kirana. Naik lewat peti dan papan.")};
	case EStoryBeat::Air:
		if (House.Handle.Phase < EHandlePhase::Held)
		{
			return {TEXT("J Kalengnya di rak atas. Miringkan rumahnya biar jatuh, Dam."), TEXT("J Miringkan ke kiri sampai kalengnya jatuh. Kirana tinggal ambil.")};
		}
		if (!House.Water.bTapOpen && House.Water.Wheel < 1.0)
		{
			return {TEXT("J Gagangnya buat keran di dapur, Kirana."), TEXT("J Ikuti panah ke keran, Kirana, lalu tekan {E}.")};
		}
		if (House.Water.Wheel < 1.0)
		{
			return {TEXT("J Kincirnya butuh air. Di dapur airnya kebanyakan."), TEXT("J Damar berdiri dekat kincir, miringkan ke kanan. Kirana naik ke meja dulu.")};
		}
		return {TEXT("J Gerbangnya sudah kebuka. Ayo jalan!"), TEXT("J Jalan lurus lewat gerbang, Dam.")};
	case EStoryBeat::Sup:
	{
		const FSoupSim& Soup = House.Soup;
		switch (Soup.GetStage())
		{
		case FSoupSim::EStage::Salt:
			if (!House.bCellar)
			{
				return {TEXT("J Garam Nenek disimpan di bawah lantai dapur."), TEXT("J Ikuti panah kuning ke lubang di lantai, Kirana, lalu tekan {E}.")};
			}
			if (!Soup.bUmbrella)
			{
				return {TEXT("J Payung Nenek ada di dekatmu, Kirana."), TEXT("J Dekati payungnya, Kirana, lalu tekan {E}.")};
			}
			return {TEXT("J Tampah itu cuma digantung. Rumahnya miring, dia ikut."), TEXT("J Damar miringkan rumah pakai {IJKL}, Kirana lompat waktu tampahnya paling dekat.")};
		case FSoupSim::EStage::Grass:
			if (!House.Mend.bParked)
			{
				return {TEXT("J Tanganmu harus kosong dulu, Dam."), TEXT("J Taruh rumahnya di batang pohon, Dam. Ikuti panah, lalu tekan {P}.")};
			}
			if (!House.bCellar)
			{
				return {TEXT("J Serehnya di gudang, Kirana. Turun dulu."), TEXT("J Ikuti panah kuning ke lubang di lantai, Kirana, lalu tekan {E}.")};
			}
			return {TEXT("J Lemari itu nempel di dinding yang diketuk Damar. Kananmu kirinya dia."), TEXT("J Kirana sebut lacinya, Damar ketuk dindingnya pakai {P}. Naik satu, baru minta yang berikutnya.")};
		case FSoupSim::EStage::Leaves:
			if (House.Mend.bParked)
			{
				return {TEXT("J Serehnya sudah dapat. Jemput Kirana, Dam."), TEXT("J Dekati batang pohon, Dam, lalu tekan {P}.")};
			}
			if (House.bCellar)
			{
				return {TEXT("J Naik dulu, Kirana. Daunnya jatuh ke dapur."), TEXT("J Ikuti panah kuning ke tangga tali, Kirana, lalu tekan {E}.")};
			}
			return {TEXT("J Daunnya bisa masuk lewat cerobong."), TEXT("J Damar goyang pohon, lalu berdiri di lingkaran terang. Kirana iris sereh sambil siap tangkap.")};
		case FSoupSim::EStage::Pot:
			return Soup.IsCooking() ? TPair<const TCHAR*, const TCHAR*>{TEXT("J Sup itu urusan berdua. Satu ngipas, satu ngaduk."), TEXT("J Kirana tekan {E} pelan-pelan. Damar putar {IJKL}, ikuti bola putihnya.")}
				: !Soup.IsSliced() ? TPair<const TCHAR*, const TCHAR*>{TEXT("J Serehnya masih utuh, Kirana."), TEXT("J Dekati talenan di meja dapur, Kirana, lalu tekan {E} berkali-kali.")}
				: TPair<const TCHAR*, const TCHAR*>{TEXT("J Tungkunya di dapur, Kirana."), TEXT("J Dekati tungku, Kirana, lalu tekan {E} tiga kali.")};
		default:
			return {nullptr, nullptr};
		}
	}
	case EStoryBeat::Balon:
		return {TEXT("J Api besar bikin naik. Jendela terbuka bikin turun."), TEXT("J Kirana kipas api dan tutup jendela. Damar berayun, lempar jeruk ke gagak.")};
	case EStoryBeat::Kecil:
		if (!House.bTiny)
		{
			if (Past.Escape.Key == FEscapeSim::EKey::Lost)
			{
				return {TEXT("J Kucing sebesar itu susah belok. Belok mendadak, Dam!"), TEXT("J Kirana, panci sebanyak itu belum kamu buka satu-satu. Coba yang paling bawah.")};
			}
			return {TEXT("J Kirana, berdiri di jendela dapur, terus lempar!"), TEXT("J Ambil kuncinya, Dam, bawa ke pintu kebun. Kirana lempar panci pas dia dekat.")};
		}
		if (Past.Toy == EToy::Swing && !Past.Has(EMemory::Swing))
		{
			return {TEXT("J Rumahnya diayun, lampu di dalam ikut goyang."), TEXT("J Damar dorong sampai tinggi, lalu tahan {Enter}. Kirana lompat ke lampunya.")};
		}
		if (Past.Toy == EToy::Well && !Past.Has(EMemory::Well))
		{
			return Past.Well.bPlugged ? TPair<const TCHAR*, const TCHAR*>{TEXT("J Sedikit lagi, Dam. Airnya sudah naik."), TEXT("J Damar tahan {Atas} terus. Kirana naik ke perahu.")}
				: TPair<const TCHAR*, const TCHAR*>{TEXT("J Airnya kok nggak naik? Pasti ada yang bocor."), TEXT("J Kirana, tutup lubang di lantai dapur dulu. Ikuti panah kuning.")};
		}
		if (Past.Toy == EToy::Bike && !Past.Has(EMemory::Bike))
		{
			return {TEXT("J Kabel dinamonya nyambung ke rel di dalam. Kakekmu yang masang."), TEXT("J Kirana naik ke atap mobil. Damar gowes. Ada palang? Bunyikan bel!")};
		}
		if (!Past.Has(EMemory::Hens) && CountDone() == 3)
		{
			return {TEXT("J Ayam-ayam itu suka sekali lagu Nenek."), TEXT("J Kirana injak kayu yang nyala. Damar jalan ke kandang, ayamnya ikut.")};
		}
		return {TEXT("J Kirana nggak sampai ke atas. Rumahnya coba diajak main, Dam."), TEXT("J Ikuti panah kuning, Dam. Taruh rumahnya di situ, tekan {P}.")};
	case EStoryBeat::Bos:
		switch (Past.Oyen.Phase)
		{
		case FOyenSim::Run:
			return {TEXT("J Jangan lari lurus, Dam. Tanah yang merah itu tempat cakarnya jatuh."),
				TEXT("J Damar belok, terus tetap lari. Kirana lompati cakarnya, lalu tekan {E} pas nyangkut.")};
		case FOyenSim::Cling:
			return {TEXT("J Segede apa pun, dia tetap kucing. Pasti geli kalau dikelitikin."), TEXT("J Damar lawan guncangannya. Kirana tekan {E} berkali-kali pas kakinya nyangkut. Selagi dia geli, Damar elus.")};
		case FOyenSim::Hunt:
			return {TEXT("J Oyen nggak pernah tahan lihat benang."), TEXT("J Lari dari bayangannya dulu. Waktu dia ngintip, Damar gelindingkan benang ke matanya. Kirana tendang.")};
		default:
			return {TEXT("J Dia cuma mau tidur. Lagu Nenek pasti manjur."), TEXT("J Kirana main piano kayu terus. Damar jalan pelan ke kardus.")};
		}
	default:
		return {nullptr, nullptr};
	}
}

int32 FRdtStory::CountDone() const
{
	return House.Memories.CountFound();
}

void FRdtStory::AskJago()
{
	++JagoAsks;
	if (Lines.Num() > 0 || bStaging || Game.GetScene() || Game.GetPhoto())
	{
		return;
	}
	const TPair<const TCHAR*, const TCHAR*> Hint = GetHint();
	if (!Hint.Key)
	{
		return;
	}
	Say({HintStep == 0 ? Hint.Key : Hint.Value});
	++HintStep;
	StillTime = 0.0;
	CallWait = CallGap * 0.5;
}

void FRdtStory::TickGuide(float DeltaTime)
{
	CallWait -= DeltaTime;
	if (Lines.Num() > 0 || bStaging || Game.GetPhoto())
	{
		return;
	}
	StillTime += DeltaTime;
	const int32 Help = Game.GetProgress()->HintRate;
	if (Help > 0 && StillTime > (Help == 1 ? 2.2 * Patience : Patience))
	{
		AskJago();
		return;
	}
	for (int32 Who = 0; Who < 2; ++Who)
	{
		const bool bDamar = Who == 0;
		FStray& Stray = Strays[Who];
		const TOptional<FVector> Goal = GetShownGoal(bDamar);
		const ARdtCharacter* Person = bDamar ? static_cast<const ARdtCharacter*>(House.Damar.Get()) : House.Kirana.Get();
		if (!Goal || !Person || !Person->IsOnGround())
		{
			Stray.Time = 0.0;
			if (!Goal)
			{
				Stray.Goal = FVector::ZeroVector;
			}
			continue;
		}
		const double Far = FVector::Dist2D(Person->GetActorLocation(), *Goal);
		if (FVector::Dist(Stray.Goal, *Goal) > 120.0)
		{
			Stray.Goal = *Goal;
			Stray.Best = Far;
			Stray.Time = 0.0;
		}
		Stray.Best = FMath::Min(Stray.Best, Far);
		const double Slack = StrayFar[Who] * (!bDamar && House.bTiny ? RdtGiant::Scale : 1.0);
		Stray.Time = Far > Stray.Best + Slack ? Stray.Time + DeltaTime : 0.0;
		if (Stray.Time > StrayLong && CallWait < 0.0)
		{
			static const TCHAR* const His[] = {TEXT("J?Eh, Dam! Mau ke mana? Jalannya ke sini!"), TEXT("J Dam, jangan jauh-jauh. Kirana ikut kebawa, lho."), TEXT("J!DAMAAAR! Balik! Kirana nungguin kamu!")};
			static const TCHAR* const Hers[] = {TEXT("J?Kirana, mau ke mana? Damar nungguin, tuh."), TEXT("J Kirana, balik dulu. Damar butuh bantuanmu."), TEXT("J!KIRANAAA! Jalan-jalannya nanti saja!")};
			Say({(bDamar ? His : Hers)[Calls++ % 3]});
			RdtAsset::Play(Game.GetWorld(), TEXT("kokok"), 0.35f, 1.15f);
			CallWait = CallGap;
			Stray.Best = Far;
			Stray.Time = 0.0;
			return;
		}
	}
}
