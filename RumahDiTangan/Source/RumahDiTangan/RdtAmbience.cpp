#include "RdtAmbience.h"
#include "Components/AudioComponent.h"
#include "HouseCarried.h"
#include "HouseStateSubsystem.h"
#include "RdtCharacters.h"
#include "RdtGameMode.h"
#include "RdtLife.h"
#include "RdtMath.h"
#include "RdtSound.h"

namespace
{
	/** Urutannya sama dengan EBed. */
	const TCHAR* const BedNames[] = {TEXT("alam_halaman"), TEXT("alam_lembah"), TEXT("alam_sungai"), TEXT("alam_langit"), TEXT("alam_gua"), TEXT("ruangan"), TEXT("alam_loteng"), TEXT("alam_gudang"), TEXT("alam_raksasa")};
	constexpr double BedVolume[] = {0.85, 0.80, 0.90, 0.85, 0.80, 0.50, 0.70, 0.75, 0.70};

	/** Bunyi kecil di satu tempat: nama, banyaknya rekaman, jeda terpendek dan terpanjang, keras, dan nada. */
	struct FKind
	{
		int32 Bed;
		const TCHAR* Name;
		int32 Count;
		double Soon, Late;
		float Volume, Pitch;
		/** Makhluk hidup diam selama suasananya tegang. */
		bool bAlive;
	};
	const FKind Kinds[] = {
		{0, TEXT("alam_burung"), 5, 2.4, 7.5, 0.80f, 1.0f, true},
		{0, TEXT("alam_pipit"), 3, 6.0, 15.0, 0.60f, 1.0f, true},
		{0, TEXT("alam_tekukur"), 2, 15.0, 32.0, 0.62f, 1.0f, true},
		{0, TEXT("alam_lebah"), 2, 13.0, 28.0, 0.50f, 1.0f, true},
		{0, TEXT("alam_bambu"), 3, 11.0, 24.0, 0.60f, 1.0f, false},
		// Kampungnya: gamelan latihan dari balai di atas, dan kerbau di balik pagar.
		{0, TEXT("alam_balai"), 3, 20.0, 46.0, 0.50f, 1.0f, false},
		{0, TEXT("alam_kerbau"), 2, 24.0, 52.0, 0.50f, 1.0f, true},
		{1, TEXT("alam_kodok"), 3, 4.0, 11.0, 0.42f, 1.0f, true},
		{1, TEXT("alam_burung"), 5, 6.0, 14.0, 0.45f, 0.9f, true},
		{1, TEXT("alam_tekukur"), 2, 18.0, 36.0, 0.50f, 0.94f, true},
		{3, TEXT("alam_embus"), 3, 5.0, 10.0, 0.55f, 1.1f, false},
		{4, TEXT("alam_tetes"), 3, 1.1, 3.6, 0.75f, 0.9f, false},
		{4, TEXT("alam_embus"), 3, 11.0, 26.0, 0.30f, 0.6f, false},
		{5, TEXT("alam_ketuk"), 2, 17.0, 38.0, 0.42f, 1.0f, false},
		{5, TEXT("alam_gelas"), 2, 22.0, 48.0, 0.42f, 1.0f, false},
		{6, TEXT("alam_cicit"), 2, 12.0, 28.0, 0.60f, 1.0f, true},
		{6, TEXT("alam_ketuk"), 2, 13.0, 30.0, 0.45f, 0.85f, false},
		{7, TEXT("alam_tetes"), 3, 2.4, 7.0, 0.70f, 1.0f, false},
		{7, TEXT("alam_cicit"), 2, 20.0, 45.0, 0.45f, 0.9f, true},
		// Di ruang raksasa bunyi yang sama terdengar jauh lebih besar.
		{8, TEXT("alam_ketuk"), 2, 10.0, 24.0, 0.65f, 0.55f, false},
		{8, TEXT("alam_gelas"), 2, 14.0, 32.0, 0.60f, 0.6f, false},
	};

	void Close(TWeakObjectPtr<UAudioComponent>& Sound)
	{
		if (Sound.IsValid())
		{
			Sound->Stop();
			Sound->DestroyComponent();
		}
		Sound.Reset();
	}
}

FRdtAmbience::FRdtAmbience(ARdtGameMode& InGame, UHouseStateSubsystem& InHouse)
	: Game(InGame)
	, House(InHouse)
{
	for (const FKind& Kind : Kinds)
	{
		Calls.Add({FMath::FRandRange(0.4, Kind.Late)});
	}
}

const UObject* FRdtAmbience::OwnerOf(int32 Bed) const
{
	return Bed < Room ? static_cast<const UObject*>(House.Damar.Get()) : House.Kirana.Get();
}

bool FRdtAmbience::IsTense() const
{
	return House.bAngry || House.Beat == EStoryBeat::Bos;
}

void FRdtAmbience::Tick(float DeltaTime, bool bTalking)
{
	if (!House.Damar.IsValid() || !House.Kirana.IsValid())
	{
		return;
	}
	const double Dt = FMath::Min(double(DeltaTime), 0.1);
	RdtAsset::Listen(*Game.GetWorld());
	RdtAsset::SetTalking(bTalking);
	TickBeds(Dt, bTalking);
	TickCalls(Dt, bTalking);
	TickTune(Dt, bTalking);
}

void FRdtAmbience::TickBeds(double Dt, bool bTalking)
{
	const FVector Damar = House.Damar->GetActorLocation();
	const bool bFlying = House.Beat == EStoryBeat::Balon && House.Balloon.bFlying;
	const bool bCave = House.Spring.bInside;
	const double InValley = bFlying || bCave ? 0.0 : FMath::SmoothStep(850.0, 1350.0, -Damar.Y);
	Beds[Yard].Here = bFlying || bCave ? 0.0 : 1.0 - InValley;
	Beds[Valley].Here = InValley;
	// Airnya terdengar lebih dulu daripada terlihat.
	Beds[River].Here = bFlying || bCave ? 0.0 : FMath::Square(FMath::Clamp(1.0 - FMath::Abs(Damar.Y + 2000.0) / 1250.0, 0.0, 1.0));
	Beds[Sky].Here = bFlying ? 1.0 : 0.0;
	Beds[Cave].Here = bCave ? 1.0 : 0.0;
	Beds[Attic].Here = House.bAttic || House.bUpper ? 1.0 : House.bStairs ? 0.7 : 0.0;
	Beds[Cellar].Here = House.bCellar ? 1.0 : 0.0;
	RdtAsset::SetEcho(*Game.GetWorld(), House.bCellar ? 0.55f : bCave ? 0.50f : House.bStairs ? 0.42f : House.bAttic || House.bUpper ? 0.28f : 0.0f);
	Beds[Giant].Here = House.bTiny ? 1.0 : 0.0;
	Beds[Room].Here = House.IsAway() || House.bTiny ? 0.0 : 1.0;
	for (int32 Index = 0; Index < BedCount; ++Index)
	{
		FBed& Bed = Beds[Index];
		// Ada yang bicara atau musik yang main: latarnya mundur, bukan ikut berebut.
		// Halaman yang berkabut terdengar teredam.
		const double Calm = Index == Yard && House.Beat == EStoryBeat::Sup ? 0.6 : 1.0, Quiet = (bTalking ? 0.4 : 1.0) * (1.0 - 0.45 * (RdtAsset::MusicVolume > 0.05f ? FMath::Min(1.0, TuneVolume * 2.0) : 0.0));
		const double Aim = Bed.Here * BedVolume[Index] * Calm * Quiet * (IsTense() ? 0.25 : 1.0);
		if (!Bed.bOpen && Aim > 0.01)
		{
			Bed.Sound = RdtAsset::Loop(OwnerOf(Index), BedNames[Index]);
			Bed.bOpen = true;
		}
		Bed.Volume = RdtMath::Ease(Bed.Volume, Aim, Dt, 1.6);
		if (Bed.bOpen && Aim <= 0.0 && Bed.Volume < 0.004)
		{
			Close(Bed.Sound);
			Bed.bOpen = false;
		}
		if (Bed.Sound.IsValid())
		{
			Bed.Sound->SetVolumeMultiplier(FMath::Max(0.001f, float(Bed.Volume)));
		}
	}
}

void FRdtAmbience::TickCalls(double Dt, bool bTalking)
{
	const UWorld* World = Game.GetWorld();
	// Angin lewat sesekali: terdengar, dan daun, lampion, serta kupu-kupunya ikut bergerak.
	GustWait -= Dt;
	if (GustWait < 0.0)
	{
		GustWait = FMath::FRandRange(14.0, 30.0);
		ARdtLife::Gust(World);
		if (const double Outside = Beds[Yard].Here + Beds[Valley].Here; Outside > 0.3)
		{
			RdtAsset::Vary(OwnerOf(Yard), TEXT("alam_embus"), 3, 0.45f, 1.0f);
		}
	}
	Hush = FMath::Max(0.0, Hush - Dt);
	for (int32 Index = 0; Index < Calls.Num(); ++Index)
	{
		const FKind& Kind = Kinds[Index];
		// Burung, lebah, dan gamelan latihan baru mulai sesudah terang.
		const FString Name = Kind.Name;
		if (House.IsDark() && (Name == TEXT("alam_burung") || Name == TEXT("alam_pipit") || Name == TEXT("alam_tekukur") || Name == TEXT("alam_lebah") || Name == TEXT("alam_balai")))
		{
			continue;
		}
		if (Beds[Kind.Bed].Here < 0.4 || (Kind.bAlive && IsTense()))
		{
			continue;
		}
		Calls[Index].Wait -= Dt;
		// Bergiliran, dan menunggu orangnya selesai bicara.
		if (Calls[Index].Wait < 0.0 && Hush <= 0.0 && !bTalking)
		{
			Calls[Index].Wait = 1.35 * FMath::FRandRange(Kind.Soon, Kind.Late);
			Hush = FMath::FRandRange(1.4, 3.0);
			RdtAsset::Vary(OwnerOf(Kind.Bed), Kind.Name, Kind.Count, Kind.Volume * FMath::FRandRange(0.6f, 1.0f), 0.2f, Kind.Pitch);
		}
	}
}

const TCHAR* FRdtAmbience::WantTune() const
{
	if (Game.GetScene() || House.bAngry)
	{
		return nullptr;
	}
	switch (House.Beat)
	{
	case EStoryBeat::Jembatan:
	case EStoryBeat::Tangga:
	case EStoryBeat::Air:
		return TEXT("lagu_rumah");
	case EStoryBeat::Talang:
		// Selama masih di halaman, cuma suara malamnya.
		return House.bGutter ? TEXT("lagu_gua") : nullptr;
	case EStoryBeat::Tempuran:
		// Sebelum rodanya berputar, cuma sungai dan jangkrik.
		return House.Confluence.Stage >= EConfluence::Scale ? TEXT("lagu_lembah") : nullptr;
	case EStoryBeat::Bak:
		return House.Bak.Chamber >= 0 ? TEXT("lagu_lembah") : nullptr;
	case EStoryBeat::Gorong:
		return TEXT("lagu_gua");
	case EStoryBeat::Balai:
		return House.bSeated ? TEXT("lagu_dapur") : nullptr;
	case EStoryBeat::Lereng:
		return TEXT("lagu_lembah");
	case EStoryBeat::Angkot:
		return House.Angkot.Stage == EAngkotStage::Fog ? TEXT("lagu_gua") : TEXT("lagu_lembah");
	case EStoryBeat::Titipan:
		// Di langit musiknya ikut terbang.
		return House.Titip.Where == ETitip::Sky ? TEXT("lagu_langit") : TEXT("lagu_kebun");
	case EStoryBeat::Kincir:
		return TEXT("lagu_lembah");
	case EStoryBeat::Sumber:
		return House.Spring.bInside ? TEXT("lagu_gua") : TEXT("lagu_lembah");
	case EStoryBeat::Sup:
		return TEXT("lagu_dapur");
	case EStoryBeat::Balon:
		return TEXT("lagu_langit");
	case EStoryBeat::Kecil:
		// Dikejar Oyen di halaman: lagunya sama dengan nanti waktu melawannya.
		return House.Memories.Oyen.bYard ? TEXT("lagu_oyen") : TEXT("lagu_kebun");
	case EStoryBeat::Bos:
		return TEXT("lagu_oyen");
	default:
		return nullptr;
	}
}

void FRdtAmbience::TickTune(double Dt, bool bTalking)
{
	const TCHAR* Want = WantTune();
	const bool bKeeps = House.Beat == EStoryBeat::Bos || House.Memories.Oyen.bYard || House.Beat == EStoryBeat::Balon;
	Rest = FMath::Max(0.0, Rest - Dt);
	TuneAge += Dt;
	if (TuneName && !bKeeps && TuneAge > 88.0)
	{
		// Musik yang tidak pernah berhenti lama-lama tidak terdengar lagi. Setelah jeda, ia terasa baru.
		Rest = FMath::Max(Rest, 24.0);
	}
	const bool bPlays = Want && Rest <= 0.0;
	const bool bSame = TuneName && Want && FCString::Strcmp(TuneName, Want) == 0;
	const double Aim = bPlays && bSame ? (bKeeps ? 0.62 : 0.50) * (bTalking ? 0.28 : 1.0) : 0.0;
	TuneVolume = RdtMath::Ease(TuneVolume, Aim, Dt, Aim > TuneVolume ? 1.2 : bTalking ? 5.0 : 1.8);
	if (Aim <= 0.0 && TuneVolume < 0.004 && TuneName)
	{
		Close(Tune);
		TuneName = nullptr;
	}
	if (!TuneName && bPlays)
	{
		Tune = RdtAsset::Loop(Game.GetWorld(), Want);
		TuneName = Want;
		TuneAge = 0.0;
	}
	if (Tune.IsValid())
	{
		Tune->SetVolumeMultiplier(FMath::Max(0.001f, float(TuneVolume) * RdtAsset::MusicVolume));
	}
}
