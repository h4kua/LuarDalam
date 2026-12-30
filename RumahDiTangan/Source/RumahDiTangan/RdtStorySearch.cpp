// Mencari barang: tempat-tempat yang bisa diperiksa, dan panah yang baru muncul kalau pemainnya sendiri yang meminta.
// Yang salah pun berisi sesuatu: lelucon, kenangan, atau tanda untuk bagian berikutnya.
#include "Engine/StaticMeshActor.h"
#include "EngineUtils.h"
#include "HouseCarried.h"
#include "HouseKitchen.h"
#include "RdtCellar.h"
#include "RdtCharacters.h"
#include "RdtGameMode.h"
#include "RdtPuffs.h"
#include "RdtSound.h"
#include "RdtSoup.h"
#include "RdtSpring.h"
#include "RdtStory.h"

namespace
{
	/** Lama satu pot dimiringkan. */
	constexpr double TipLong = 1.1;

	enum class EHunt : uint8 { Key, Handle, Recipe, Tree, Coop, NightKey, NightRoom, NightAttic };

	struct FNook
	{
		EHunt Hunt;
		bool bDamar;
		/** Di luar: titik dunia. Di dalam: cm rumah, di lantai tempat orangnya berdiri. */
		FVector Spot;
		double Near;
		const TCHAR* Verb;
		const TCHAR* Sound;
		/** Yang dicari memang di sini. */
		bool bRight;
		TArray<const TCHAR*> Lines;
	};

	const TArray<FNook>& Nooks()
	{
		static const TArray<FNook> All = {
			// Kunci cadangan: Damar memeriksa pot di halaman, Kirana mencari catatan pot yang mana.
			{EHunt::Key, true, FVector(600.0, -205.0, 0.0), 125.0, TEXT("intip bawah pot"), TEXT("bentur_keramik0"), false, {TEXT("D Pot depan pintu... kosong. Cacing doang."), TEXT("K Ya iyalah, siapa juga yang naruh di situ.")}},
			{EHunt::Key, true, FVector(600.0, 60.0, 0.0), 125.0, TEXT("intip bawah pot"), TEXT("bentur_keramik1"), false, {TEXT("D?Kelereng! Ini punyaku, hilang waktu kelas tiga!"), TEXT("K Oh. Itu aku yang ngumpetin. Udah mau kubalikin, kok.")}},
			{EHunt::Key, true, FVector(596.0, 430.0, 0.0), 130.0, TEXT("intip bawah pot"), TEXT("bentur_keramik2"), false, {TEXT("D Nggak ada. Potnya habis dicakarin Oyen."), TEXT("K Masih suka nyakar dia kalau ngambek?"), TEXT("D Belakangan malah tiap hari.")}},
			{EHunt::Key, true, FVector(2310.0, -205.0, 0.0), 125.0, TEXT("intip bawah pot"), TEXT("bentur_keramik0"), false, {TEXT("D Siput. Maaf, Put. Tidur lagi, gih.")}},
			{EHunt::Key, true, FVector(1880.0, 270.0, 0.0), 125.0, TEXT("intip bawah pot"), TEXT("bentur_keramik1"), true, {}},
			{EHunt::Key, false, FVector(-158.0, -168.0, 0.0), 80.0, TEXT("buka laci"), TEXT("bentur_kayu1"), false, {TEXT("K Laci satu, karet gelang. Laci dua... karet gelang."), TEXT("D Laci tiga nggak usah dibuka. Karet gelang.")}},
			{EHunt::Key, false, FVector(-290.0, -172.0, 0.0), 75.0, TEXT("cek belakang TV"), TEXT("bentur_kayu2"), false, {TEXT("K+Lho, remote TV! Ada di belakang sini!"), TEXT("D!Setahun, Kir. Setahun aku ganti channel pakai gagang sapu.")}},
			{EHunt::Key, false, FVector(-430.0, -172.0, 0.0), 75.0, TEXT("cek mesin jahit"), TEXT("kaleng"), false, {TEXT("K+Kaleng biskuit! ...Benang."), TEXT("D Ya iyalah benang.")}},
			{EHunt::Key, false, FVector(-460.0, 130.0, 0.0), 85.0, TEXT("cek kursi goyang"), TEXT("bentur_lunak1"), false, {TEXT("K Bantalnya bulu kucing semua."), TEXT("D Oyen tidurnya di situ terus sekarang.")}},
			{EHunt::Key, false, FVector(-545.0, -160.0, 0.0), 80.0, TEXT("cek rak buku"), TEXT("daun_gugur"), true,
				{TEXT("K+Ini dia, buku catatan Nenek!"), TEXT("C Pot depan pintu kegampangan. Kupindah ke dekat jemuran."), TEXT("D+Jemuran! Yang sebelah sana!")}},

			// Malam pembuka: kunci cadangan. Kaleng biskuitnya menipu Kirana seperti waktu kecil.
			{EHunt::NightKey, false, FVector(-430.0, -172.0, 0.0), 75.0, TEXT("buka kaleng biskuit"), TEXT("kaleng"), false, {TEXT("K+Kaleng biskuit! Lapar banget aku. ...Benang."), TEXT("D Kamu masih ketipu?"), TEXT("K+Tiap kali. Berat amat, buat jarum doang."), TEXT("J!Tutup lagi. Nanti jarumnya hilang.")}},
			{EHunt::NightKey, false, FVector(-158.0, -168.0, 0.0), 80.0, TEXT("buka laci"), TEXT("bentur_kayu1"), false, {TEXT("K Laci satu, karet gelang. Laci dua... karet gelang."), TEXT("D Laci tiga nggak usah dibuka. Karet gelang.")}},
			{EHunt::NightKey, false, FVector(-290.0, -172.0, 0.0), 75.0, TEXT("cek belakang TV"), TEXT("bentur_kayu2"), false, {TEXT("K+Lho, remote TV! Ada di belakang sini!"), TEXT("D!Setahun, Kir. Setahun aku ganti channel pakai gagang sapu.")}},
			{EHunt::NightKey, false, FVector(-460.0, 130.0, 0.0), 85.0, TEXT("cek kursi goyang"), TEXT("bentur_lunak1"), false, {TEXT("K Bantalnya bulu kucing semua."), TEXT("D Oyen tidurnya di situ terus sekarang.")}},
			{EHunt::NightKey, false, FVector(-545.0, -160.0, 0.0), 80.0, TEXT("cek rak buku"), TEXT("daun_gugur"), true,
				{TEXT("K Buku resep Nenek. Di pinggirnya ada tulisan miring."), TEXT("C Kunci cadangan di pohon baikan. Ambilnya berdua."), TEXT("K Kalau habis ribut sama Kakek, kuncinya pasti digantung di sana."), TEXT("D Biar yang mau masuk rumah naik bukit dulu.")}},
			// Boleh dilewatkan: kamar yang dikunci di ruang tangga, dan album di loteng.
			{EHunt::NightRoom, false, FVector(-190.0, 330.0, 0.0), 95.0, TEXT("buka pintu"), TEXT("bentur_logam1"), false, {TEXT("K?Kamar Nenek kok digembok?"), TEXT("D Gudang, sekarang."), TEXT("K ...Oh.")}},
			{EHunt::NightAttic, false, FVector(-150.0, -330.0, 0.0), 100.0, TEXT("buka album"), TEXT("ui_buka"), false,
				{TEXT("K+Nenek masih gadis! Di panggung pesta. Tulisannya, aku sama Ratmi."), TEXT("D?Ratmi siapa?"), TEXT("K Nggak tahu. Ini Kakek sama Nenek di keranjang gantung, ketawa berdua."), TEXT("K~Halaman terakhirnya kosong.")}},

			// Gagang keran: Kirana membuka satu per satu di dapur, Damar mengintip dari atas.
			{EHunt::Handle, false, FVector(262.0, -160.0, 0.0), 80.0, TEXT("buka lemari bawah"), TEXT("bentur_logam1"), false, {TEXT("K Panci. Panci. Panci lagi. Buat apa, sih, sebanyak ini?"), TEXT("D Kalau lebaran kan sekampung makannya di sini.")}},
			{EHunt::Handle, false, FVector(360.0, 105.0, 0.0), 80.0, TEXT("cek tempat beras"), TEXT("bentur_lunak0"), false, {TEXT("K Tempat beras. Isinya... beras."), TEXT("D Syukurlah.")}},
			{EHunt::Handle, false, FVector(505.0, 28.0, 0.0), 75.0, TEXT("cek bawah wastafel"), TEXT("bentur_logam0"), false, {TEXT("K Bawah wastafel cuma ember. Embernya juga bocor.")}},
			{EHunt::Handle, false, FVector(470.0, 108.0, 0.0), 60.0, TEXT("buka laci meja"), TEXT("bentur_logam2"), false, {TEXT("K?Sendok, garpu... ih, surat cinta Kakek!"), TEXT("D!Tutup. Tutup lagi, Kir.")}},

			// Kunci kebun, dicari sambil dikejar Oyen. Lemari pancinya pernah dibuka waktu mencari gagang keran, tetapi waktu itu isinya tidak dilihat satu-satu.
			{EHunt::Coop, false, FVector(552.0, -170.0, 0.0), 85.0, TEXT("cek balik resep"), TEXT("daun_gugur"), false, {TEXT("K!Balik resep! ...Cicak! Aaa!"), TEXT("D!Kunci, Kir, bukan cicak!")}},
			{EHunt::Coop, false, FVector(505.0, 28.0, 0.0), 75.0, TEXT("cek ember"), TEXT("bentur_logam0"), false, {TEXT("K!Ember! Kosong! Masih bocor!")}},
			{EHunt::Coop, false, FVector(470.0, 108.0, 0.0), 60.0, TEXT("obrak-abrik laci"), TEXT("bentur_logam2"), false, {TEXT("K!Sendok! Garpu! Surat cinta lagi!"), TEXT("D!Kiiir!")}},
			{EHunt::Coop, false, FVector(360.0, 105.0, 0.0), 80.0, TEXT("rogoh tempat beras"), TEXT("karung"), false, {TEXT("K!Beras! Ya iyalah, beras!"), TEXT("D!Jangan masak dulu, Kir!")}},
			{EHunt::Coop, false, FVector(262.0, -160.0, 0.0), 80.0, TEXT("bongkar lemari panci"), TEXT("bentur_logam1"), true,
				{TEXT("K+Dapat! Di dalam panci yang paling bawah!"), TEXT("D!Lempar, Kir! Lewat jendela dapur!")}},

			// Resep sup di dinding dapur, lalu pohon yang daunnya kembar.
			{EHunt::Recipe, false, FVector(552.0, -180.0, 0.0), 95.0, TEXT("baca resep"), TEXT("ui_buka"), true,
				{TEXT("C Garam, sereh, daun jeruk. Ngaduknya berdua, kalau sendirian pasti gosong."), TEXT("K Garam sama serehnya di gudang bawah."), TEXT("C Daun jeruknya petik di halaman. Cari yang kembar, jangan asal petik."),
					TEXT("D?Daun kok kembar?"), TEXT("K Nyambung dua, kayak angka delapan. Itu bagianmu."), TEXT("K?Eh, gembok gudangnya lepas. Lapar juga kali, rumahnya.")}},
			{EHunt::Tree, true, FVector(1980.0, -500.0, 0.0), 175.0, TEXT("goyang pohon"), TEXT("daun_gugur"), false, {TEXT("D?Aduh! Mangga. Pas banget di ubun-ubun."), TEXT("K+Bukan itu. Tapi simpan, simpan.")}},
			{EHunt::Tree, true, FVector(830.0, 560.0, 0.0), 175.0, TEXT("goyang pohon"), TEXT("daun_gugur"), false, {TEXT("D!Semut! Semut! Aduh, masuk baju!"), TEXT("K Yang daunnya kembar, Dam. Itu pohon semut.")}},
			{EHunt::Tree, true, FVector(180.0, -640.0, 0.0), 175.0, TEXT("goyang pohon"), TEXT("daun_gugur"), false, {TEXT("D Daunnya satu-satu. Bukan ini."), TEXT("K Cium aja. Kalau wangi jeruk, betul.")}},
		};
		return All;
	}
}

int32 FRdtStory::FindNook(bool bDamar) const
{
	const ARdtCharacter* Person = bDamar ? static_cast<const ARdtCharacter*>(House.Damar.Get()) : House.Kirana.Get();
	if (!Person || !Person->IsOnGround() || bStaging || Game.GetScene())
	{
		return INDEX_NONE;
	}
	const FVector Here = bDamar ? Person->GetActorLocation() : House.GetKiranaFeet();
	int32 Best = INDEX_NONE;
	double Least = 1e9;
	for (int32 Index = 0; Index < Nooks().Num(); ++Index)
	{
		const FNook& Nook = Nooks()[Index];
		const double Far = FVector::Dist2D(Here, Nook.Spot);
		if (Nook.bDamar == bDamar && Far < Nook.Near && Far < Least && !Checked.Contains(Index) && IsHunting(int32(Nook.Hunt), bDamar))
		{
			Best = Index;
			Least = Far;
		}
	}
	return Best;
}

bool FRdtStory::IsHunting(int32 Hunt, bool bDamar) const
{
	switch (EHunt(Hunt))
	{
	case EHunt::Key:
		return !House.bNight && House.Beat == EStoryBeat::Intip && Done.Contains(TEXT("cari kunci")) && !Done.Contains(TEXT("kertas kunci")) && (bDamar || !Done.Contains(TEXT("catatan pot")));
	case EHunt::Handle:
		return House.Beat == EStoryBeat::Air && !House.bTinSeen;
	case EHunt::Recipe:
		return House.Beat == EStoryBeat::Sup && Done.Contains(TEXT("masak aja")) && !Done.Contains(TEXT("resep"));
	case EHunt::NightKey:
		return House.bNight && House.Beat == EStoryBeat::Intip && Done.Contains(TEXT("cari kunci")) && !Done.Contains(TEXT("catatan pohon"));
	case EHunt::NightRoom:
		return House.bNight && House.Beat == EStoryBeat::Tangga && House.bStairs && House.GetKiranaFeet().Z < 40.0;
	case EHunt::NightAttic:
		return House.bNight && House.Beat == EStoryBeat::Talang && House.bAttic && !House.Lamps.bPeer;
	case EHunt::Coop:
		return House.Memories.Escape.bOn && House.Memories.Escape.Key == FEscapeSim::EKey::Lost;
	default:
		return House.Beat == EStoryBeat::Sup && House.Soup.GetStage() == FSoupSim::EStage::Leaves && House.bCarried && !House.Mend.bParked && House.Soup.Shakes == 0;
	}
}

TOptional<FVector> FRdtStory::GetNookSpot(bool bDamar) const
{
	// Untuk pemain otomatis: dua yang salah dulu, baru yang benar, seperti orang yang memang sedang mencari.
	int32 Wrong = 0;
	TOptional<FVector> Right, Next;
	for (int32 Index = 0; Index < Nooks().Num(); ++Index)
	{
		const FNook& Nook = Nooks()[Index];
		if (Nook.bDamar != bDamar || Nook.Hunt == EHunt::NightRoom || Nook.Hunt == EHunt::NightAttic || !IsHunting(int32(Nook.Hunt), bDamar))
		{
			continue;
		}
		if (Nook.bRight)
		{
			Right = Nook.Spot;
		}
		else if (Checked.Contains(Index))
		{
			++Wrong;
			if (Nook.Hunt == EHunt::Handle && Wrong >= 2)
			{
				return {};
			}
		}
		else if (!Next)
		{
			Next = Nook.Spot;
		}
	}
	return Right && (Wrong >= 2 || !Next) ? Right : Next;
}

bool FRdtStory::TryLock(const FVector2D& Push)
{
	const int32 Found = FindNook(false);
	if (Found == INDEX_NONE || Nooks()[Found].Hunt != EHunt::NightRoom || Push.Y < 0.6)
	{
		return false;
	}
	Rummage(false);
	return false;
}

TPair<FString, FString> FRdtStory::GetNookPrompt(bool bDamar) const
{
	const int32 Found = FindNook(bDamar);
	if (Found != INDEX_NONE && Nooks()[Found].Hunt == EHunt::NightRoom)
	{
		return {};
	}
	if (int32 Chat = 0; Found == INDEX_NONE && FindChat(bDamar, Chat))
	{
		return {bDamar ? TEXT("P") : TEXT("E"), TEXT("ngobrol")};
	}
	return Found == INDEX_NONE ? TPair<FString, FString>() : TPair<FString, FString>(bDamar ? TEXT("P") : TEXT("E"), Nooks()[Found].Verb);
}

TOptional<FVector> FRdtStory::Rummage(bool bDamar)
{
	const int32 Found = FindNook(bDamar);
	if (int32 Chat = 0; Found == INDEX_NONE)
	{
		if (const TArray<const TCHAR*>* Texts = FindChat(bDamar, Chat))
		{
			Chatted.Add(Chat);
			Say(*Texts);
			return bDamar ? House.Damar->GetActorLocation() + House.Damar->GetActorForwardVector() * 40.0 : UHouseStateSubsystem::InteriorOrigin + FVector(-290.0, 262.0, 160.0);
		}
		return {};
	}
	const FNook& Nook = Nooks()[Found];
	UWorld* World = Game.GetWorld();
	Checked.Add(Found);
	RdtAsset::Play(World, Nook.Sound, 0.7f, FMath::FRandRange(0.93f, 1.07f));
	const FVector Spot = bDamar ? Nook.Spot : House.GetRoomSpace().TransformPosition(Nook.Spot * FVector(1.12, 1.12, 1.0)) + FVector(0.0, 0.0, 80.0);
	if (bDamar)
	{
		House.Damar->Nudge(Spot);
		if (Nook.Hunt == EHunt::Key)
		{
			TipPot(Spot);
		}
		else
		{
			ARdtPuffs::Splash(World, Spot + FVector(0.0, 0.0, 260.0), 90.0f, 14, 9.0f, 60.0f);
		}
	}
	else
	{
		ARdtPuffs::Dust(World, Spot - FVector(0.0, 0.0, 20.0), FVector(20.0, 20.0, 14.0), 7, 9.0f, 45.0f);
	}
	if (Nook.bRight)
	{
		RdtAsset::Play(World, TEXT("dapat"), 0.6f, 1.1f);
		Done.Add(Nook.Hunt == EHunt::Recipe ? TEXT("resep") : Nook.Hunt == EHunt::NightKey ? TEXT("catatan pohon") : Nook.Hunt == EHunt::Coop ? TEXT("kunci kebun") : bDamar ? TEXT("kertas kunci") : TEXT("catatan pot"));
		if (Nook.Hunt == EHunt::Coop)
		{
			House.Memories.Escape.Key = FEscapeSim::EKey::Found;
		}
	}
	if (Nook.bRight)
	{
		// Yang dicari sudah ketemu: pesan yang menyuruh mencarinya basi.
		ReleaseKept();
	}
	if (HasKept())
	{
		// Tujuannya belum selesai diucapkan. Laci kosong cukup dijawab bunyinya.
	}
	else if (!Nook.Lines.IsEmpty())
	{
		Interrupt(Nook.Lines);
	}
	else
	{
		Hush();
	}
	return Spot;
}

void FRdtStory::TipPot(const FVector& Spot)
{
	for (AStaticMeshActor* Pot : TActorRange<AStaticMeshActor>(Game.GetWorld()))
	{
		const UStaticMeshComponent* Shape = Pot->GetStaticMeshComponent();
		if (Shape && GetNameSafe(Shape->GetStaticMesh()) == TEXT("SM_Pot") && FVector::Dist2D(Pot->GetActorLocation(), Spot) < 30.0)
		{
			Pot->SetMobility(EComponentMobility::Movable);
			Tipped = Pot;
			TipRest = Pot->GetActorTransform();
			TipAge = 0.0;
			return;
		}
	}
}

void FRdtStory::LeanPot(double Angle)
{
	if (AStaticMeshActor* Pot = Tipped.Get())
	{
		// Terungkit menjauhi Damar, bertumpu di bibir alasnya, bukan berputar di tengah tanah.
		const FVector From = House.Damar->GetActorLocation();
		const FVector Away = (TipRest.GetLocation() - From).GetSafeNormal2D();
		const FVector Axis = FVector::CrossProduct(FVector::UpVector, Away);
		const FVector Pivot = TipRest.GetLocation() + Away * 17.0 * TipRest.GetScale3D().X;
		const FQuat Turn(Axis, FMath::DegreesToRadians(Angle));
		Pot->SetActorLocationAndRotation(Pivot + Turn.RotateVector(TipRest.GetLocation() - Pivot), Turn * TipRest.GetRotation());
	}
}

void FRdtStory::TickSearch(float DeltaTime)
{
	if (Tipped.IsValid() && TipAge < TipLong)
	{
		TipAge += DeltaTime;
		const double Way = FMath::Clamp(TipAge / TipLong, 0.0, 1.0);
		// Diangkat pelan, ditahan sebentar, lalu jatuh kembali ke tempatnya.
		LeanPot(26.0 * FMath::SmoothStep(0.0, 0.35, Way) * (1.0 - FMath::Square(FMath::SmoothStep(0.72, 1.0, Way))));
		if (TipAge >= TipLong)
		{
			LeanPot(0.0);
			RdtAsset::Vary(Game.GetWorld(), TEXT("bentur_keramik"), 3, 0.5f, 0.1f);
			Tipped.Reset();
		}
	}

	// Gagang keran: sesudah dua tempat dibuka Kirana, kalengnya baru terlihat dari atas, oleh Damar yang mengintip.
	if (House.Beat == EStoryBeat::Air && !House.bTinSeen)
	{
		int32 Opened = 0;
		for (int32 Index = 0; Index < Nooks().Num(); ++Index)
		{
			Opened += Nooks()[Index].Hunt == EHunt::Handle && Checked.Contains(Index) ? 1 : 0;
		}
		TinLook = House.bPeeking && (Opened >= 2 || HintStep >= 2) && Lines.Num() == 0 ? TinLook + DeltaTime : 0.0;
		if (TinLook > 0.7)
		{
			House.bTinSeen = true;
			ReleaseKept();
			Interrupt({TEXT("D?Eh, dari sini kelihatan! Ada kaleng di atas rak!"),
				TEXT("D Oh iya, gagangnya kumasukin kaleng Nenek. Sejak itu nggak kubuka-buka."),
				TEXT("K?Tinggi banget. Nuruninnya gimana?")});
		}
		else if (Opened >= 2 && Lines.Num() == 0 && !House.bPeeking && Once(TEXT("minta diintip")))
		{
			Say({TEXT("K Yang di bawah udah kubongkar semua. Nggak ada, Dam."), TEXT("D?Masa? Yakin?")});
		}
	}
}

bool FRdtStory::IsSearching(bool bDamar) const
{
	const FMendSim& M = House.Mend;
	switch (House.Beat)
	{
	case EStoryBeat::Intip:
		return IsHunting(int32(House.bNight ? EHunt::NightKey : EHunt::Key), bDamar) && !(House.bNight && bDamar);
	case EStoryBeat::Kincir:
		return M.bParked && !M.bInstalled && (bDamar ? M.Blades != FMendSim::All : House.bAttic && M.Pegs != FMendSim::All && !(M.HasChestLanded() && !M.bLensPlaced));
	case EStoryBeat::Sumber:
		return bDamar && !House.Spring.bInside && !House.Spring.bOpen;
	case EStoryBeat::Air:
		return !House.bTinSeen;
	case EStoryBeat::Sup:
		return IsHunting(int32(bDamar ? EHunt::Tree : EHunt::Recipe), bDamar);
	case EStoryBeat::Kecil:
		if (IsHunting(int32(EHunt::Coop), bDamar) && !bDamar)
		{
			return true;
		}
		return House.bTiny && House.Memories.Toy == EToy::None && House.Memories.Herd.CountInside() == 0 && !House.Memories.Music.IsPlaying();
	default:
		return false;
	}
}

TOptional<FVector> FRdtStory::GetShownGoal(bool bDamar) const
{
	// Teka-teki dan barang yang dicari tidak pernah ditunjuk. Panah untuk pindah tempat dan untuk yang lama diam, atau kalau pemainnya sudah dua kali bertanya.
	constexpr double Lost = 22.0;
	return HintStep >= 2 || IsTravel(bDamar) || (StillTime > Lost && !IsSearching(bDamar)) ? GetGoal(bDamar) : TOptional<FVector>();
}

bool FRdtStory::IsTravel(bool bDamar) const
{
	// Benar kalau tugasnya sendiri sudah menyebut tempatnya, jadi panahnya tidak membocorkan apa-apa.
	const FMendSim& M = House.Mend;
	switch (House.Beat)
	{
	case EStoryBeat::Genteng:
	case EStoryBeat::Angkat:
	case EStoryBeat::Jembatan:
	case EStoryBeat::Bos:
		return true;
	case EStoryBeat::Intip:
		return House.bNight && bDamar;
	case EStoryBeat::Tangga:
		return bDamar ? House.Stairs.bTop && House.Stairs.IsStumpFree() : !House.bStairs || (House.Stairs.bTop && M.bParked);
	case EStoryBeat::Talang:
		return bDamar;
	case EStoryBeat::Tempuran:
	case EStoryBeat::Bak:
	case EStoryBeat::Gorong:
	case EStoryBeat::Balai:
	case EStoryBeat::Angkot:
	case EStoryBeat::Lereng:
		return true;
	case EStoryBeat::Kincir:
		return bDamar ? !M.bParked || M.IsComplete() || M.Blades == FMendSim::All : !House.bAttic || (M.HasChestLanded() && !M.bHasLens);
	case EStoryBeat::Sumber:
		return bDamar && House.Spring.bOpen && !House.Spring.bInside;
	case EStoryBeat::Air:
		return bDamar && House.Water.Wheel >= 1.0;
	case EStoryBeat::Titipan:
		// Jalan ke rumah tetangga. Di sawah jalannya sendiri yang jadi teka-teki.
		return bDamar && House.Titip.Now < FTitipSim::Layangan;
	case EStoryBeat::Sup:
		return bDamar ? !Done.Contains(TEXT("masuk kabut")) || House.Soup.GetStage() == FSoupSim::EStage::Grass : House.Soup.bHatch && !House.bCellar && House.Soup.GetStage() <= FSoupSim::EStage::Grass;
	case EStoryBeat::Kecil:
		return !House.bTiny && !(IsHunting(int32(EHunt::Coop), bDamar) && !bDamar);
	default:
		return false;
	}
}

TOptional<FVector> FRdtStory::GetHuntGoal(bool bDamar) const
{
	for (const FNook& Nook : Nooks())
	{
		if (Nook.bRight && Nook.bDamar == bDamar && IsHunting(int32(Nook.Hunt), bDamar))
		{
			return bDamar ? Nook.Spot + FVector(0.0, 0.0, 50.0) : House.GetRoomSpace().TransformPosition(Nook.Spot + FVector(0.0, 0.0, 90.0));
		}
	}
	return {};
}

TPair<const TCHAR*, const TCHAR*> FRdtStory::GetHuntHint() const
{
	if (IsHunting(int32(EHunt::NightKey), false))
	{
		return {TEXT("J Nenek kalian apa-apa dicatat. Termasuk naruh kunci."), TEXT("J Lihat rak buku di ujung ruang tamu, Kirana. Tekan {E}.")};
	}
	if (IsHunting(int32(EHunt::Key), true))
	{
		return Done.Contains(TEXT("catatan pot")) ? TPair<const TCHAR*, const TCHAR*>{TEXT("J Jemurannya ada daster Nenek, Dam. Kelihatan dari mana-mana."), TEXT("J Potnya di sebelah kanan jalan, dekat gerbang. Tekan {P}.")}
			: TPair<const TCHAR*, const TCHAR*>{TEXT("J Damar cek potnya, Kirana cek ruang tamu. Nenek suka nyatet."), TEXT("J Lihat rak buku di ujung ruang tamu, Kirana. Tekan {E}.")};
	}
	if (IsHunting(int32(EHunt::Handle), false))
	{
		return {TEXT("J Kirana buka-buka yang bawah. Damar kan tinggi, bisa lihat yang atas."), TEXT("J Damar, tahan {IJKL} sebentar. Lihat ATAS rak dapurnya.")};
	}
	if (House.Beat == EStoryBeat::Sup && !Done.Contains(TEXT("masuk kabut")))
	{
		return {TEXT("J Katanya lurus doang. Coba aja, Dam."), TEXT("J Jalan lewat gerbang, Dam. Masuk ke kabutnya.")};
	}
	if (IsHunting(int32(EHunt::Recipe), false))
	{
		return {TEXT("J Nenek suka nempel kertas di dinding, Kirana."), TEXT("J Kertasnya di dinding dapur, dekat lemari. Tekan {E}.")};
	}
	if (IsHunting(int32(EHunt::Tree), true) && !House.bCellar)
	{
		return {TEXT("J Daun jeruk purut itu nyambung dua. Coba goyang satu-satu, Dam."), TEXT("J Pohonnya di sebelah kanan jalan, dekat gerbang. Tekan {P}.")};
	}
	return {nullptr, nullptr};
}

int32 FRdtStory::GetListDone() const
{
	return House.Beat >= EStoryBeat::Selesai ? 4 : House.Beat >= EStoryBeat::Balon ? 3 : House.Beat >= EStoryBeat::Sup ? 2 : House.Beat == EStoryBeat::Titipan || (House.Beat == EStoryBeat::Air && House.Water.Wheel >= 1.0) ? 1 : 0;
}

const TArray<const TCHAR*>& FRdtStory::GetList()
{
	static const TArray<const TCHAR*> List = {TEXT("Betulkan yang rusak"), TEXT("Balikin yang dipinjam"), TEXT("Makan dulu"), TEXT("Jangan ada yang ditinggal")};
	return List;
}
