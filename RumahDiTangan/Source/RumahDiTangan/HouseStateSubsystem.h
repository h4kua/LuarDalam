#pragma once

#include "CoreMinimal.h"
#include "RdtConfluenceRules.h"
#include "RdtAngkotRules.h"
#include "RdtPipeRules.h"
#include "RdtLantaiRules.h"
#include "RdtBakRules.h"
#include "RdtLerengRules.h"
#include "RdtBalaiRules.h"
#include "RdtGutterRules.h"
#include "RdtLampRules.h"
#include "RdtMemories.h"
#include "RdtMend.h"
#include "RdtNightRules.h"
#include "RdtSoup.h"
#include "RdtSpringRules.h"
#include "RdtTitipRules.h"
#include "RdtStairsRules.h"
#include "RdtWater.h"
#include "Subsystems/WorldSubsystem.h"
#include "HouseStateSubsystem.generated.h"

class ADamarCharacter;
class AHouseCarried;
class AKiranaCharacter;
class ASlidingCabinet;

/** Bagian cerita, berurutan. */
enum class EStoryBeat : uint8
{
	/** Perjalanan malam: Damar menambal genteng, Kirana turun dari bus dan menyeberangi jembatan gantung. Bab 1 mulai dari Bertengkar. */
	Genteng,
	Bertengkar,
	Menyusut,
	Angkat,
	Intip,
	Jembatan,
	/** Ruang tangganya ambruk: Kirana memanjat sisa-sisanya ke loteng, dilempar oleh lompatan Damar di antara barang Nenek. */
	Tangga,
	/** Perjalanan baru, malam hari: turun ke lembah lewat talang air Kakek. Bab 1 tidak pernah melewatinya. */
	Talang,
	/** Dasar lembah yang gelap: rumahnya jadi mercusuar, dan kincir Kakek dipasangi bilahnya lagi. */
	Tempuran,
	/** Rumahnya dinaikkan rakit lewat tiga bak air ke jalan kampung. */
	Bak,
	/** Rumahnya ditaruh dulu: Damar mencari bilah kincir di lembah, Kirana mencari pasak di loteng. */
	Kincir,
	/** Kincirnya utuh tetapi kering: menyusuri gua mata air Kakek di bawah halaman. */
	Sumber,
	Air,
	/** Tiga barang pinjaman dipulangkan ke kampung: rumahnya tidak mau berangkat sebelum pamit. */
	Titipan,
	/** Perjalanan malam: gorong-gorong kampung yang tersumbat. Rumahnya digulingkan, dan Kirana berlari di dinding. */
	Gorong,
	/** Perjalanan malam, matahari terbit: bayangan Kirana di layar tancap menuntun anak-anak keluar dari bawah tratag yang ditahan Damar. */
	Balai,
	/** Bertukar tempat: Kirana di atap angkot, Damar di dalam rumah yang diikat di sana. */
	Angkot,
	/** Jalannya putus: Damar melompati bongkah longsoran, Kirana di bubungan melempar kait dan menahan talinya. */
	Lereng,
	/** Kabut menutup jalan. Sup Nenek dimasak berdua: garam di gudang bawah, sereh, daun jeruk, lalu pancinya. */
	Sup,
	/** Uap supnya meniup selimut Nenek jadi balon, dan rumahnya terbang bersama Damar. */
	Balon,
	/** Kirana kecil hati: ruang yang sama, sepuluh kali lebih besar, dan kebun untuk Damar. */
	Kecil,
	/** Oyen menagih kardusnya. */
	Bos,
	Selesai
};

/**
 * Keadaan rumah yang dibaca kedua dunia. Area Luar dan Dalam hanya saling bicara lewat sini.
 */
UCLASS()
class RUMAHDITANGAN_API UHouseStateSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	/** Tengah lantai ruangan Dalam: 500 meter dari area Luar dan di bawah cakrawala. Samakan dengan susun_level.py. */
	static const FVector InteriorOrigin;

	/** Ukuran rumah di tangan Damar dibanding ruangan aslinya. */
	static constexpr double HouseScale = 1.0 / 20.0;

	/** Tengah lantai ruang raksasa. Samakan dengan RUANG_RAKSASA di Tools/denah.py. */
	static const FVector GiantOrigin;

	/** Tengah lantai loteng, dalam ukuran yang sama dengan ruang bawah. */
	static const FVector AtticOrigin;
	/** Tinggi lantai loteng dari lantai ruang bawah. */
	static constexpr double AtticHeight = 330.0;

	/** Tengah lantai gudang bawah. Samakan dengan RUANG_GUDANG di Tools/denah.py. */
	static const FVector CellarOrigin;

	/** Tengah lantai ruang tangga. Samakan dengan RUANG_TANGGA di Tools/denah.py. */
	static const FVector StairsOrigin;
	/** Lantai atas yang lapuk, di antara dapur dan ruang tangga. Tingginya sama dengan ruang bawah supaya jatuhnya dihitung sama. */
	static const FVector UpperOrigin;

	/** Permukaan air gua mata air. Samakan dengan RUANG_SUMBER di Tools/denah.py. */
	static const FVector SpringOrigin;

	/** Titik nol tebing talang, jauh di utara halaman. Titik jalurnya di Tools/jalur_talang.py. */
	static const FVector GutterOrigin;
	/** Tempuran di dasar lembah, malam hari. */
	static const FVector ConfluenceOrigin;
	/** Jalan setapak penyambung. Tiap jalan punya tempatnya sendiri, berjajar ke +Y. */
	static const FVector TrailOrigin;
	/** Halaman balai pagi hari, dan jalan atas yang dilewati angkot. */
	static const FVector BalaiOrigin;
	static const FVector AngkotOrigin;
	/** Jalan yang longsor, di antara angkot dan jalan setapak pulang. */
	static const FVector LerengOrigin;
	/** Tangga Air: permukaan kolam bawahnya. */
	static const FVector BakOrigin;
	/** Sumbu gorong-gorong, dan lorong rumah yang ikut berguling di dalamnya. */
	static const FVector PipeOrigin;
	static const FVector PipeRoomOrigin;

	EStoryBeat Beat = EStoryBeat::Bertengkar;

	/** Kirana sedang di loteng. */
	bool bAttic = false;
	/** Kirana sedang di gudang bawah. */
	bool bCellar = false;
	/** Kirana sedang di ruang tangga. */
	bool bStairs = false;
	/** Kirana sedang di lantai atas yang lapuk. Cuma di perjalanan malam. */
	bool bUpper = false;
	/** Kirana tidak berada di ruang bawah, jadi tidak terlihat dari luar. */
	bool IsAway() const { return bAttic || bCellar || bStairs || bUpper || bOutside || Beat == EStoryBeat::Gorong; }

	/** Perjalanan malam sedang dimainkan, bukan Bab 1. */
	bool bNight = false;
	/** Jam di cerita, misalnya 4.5 = setengah lima pagi. Bab 1 yang lama selalu siang. */
	double Hour = 12.0;
	/** 0 kering, 1 hujan: turun waktu mereka naik Tangga Air, reda waktu mereka di gorong-gorong. */
	double GetRain() const { return bNight ? FMath::SmoothStep(4.08, 4.30, Hour) * (1.0 - FMath::SmoothStep(4.42, 4.60, Hour)) : 0.0; }
	bool IsDark() const { return bNight && Hour < 5.45; }
	/** Berjalan kaki di antara dua tempat. Babaknya masih yang barusan selesai, tetapi aturannya tidak berlaku lagi. */
	bool bTrail = false;
	/** Kirana masih di luar, sebesar biasa: baru turun dari bus, atau sedang ribut di halaman. */
	bool bOutside = false;
	struct
	{
		FBridgeSim Bridge;
		FRoofSim Roof;
		/** Berapa kali Kirana terperosok dari jembatan. */
		int32 Slips = 0;
	} Night;

	FStairSim Stairs;
	FLantaiSim Upper;
	FMendSim Mend;
	FSpringSim Spring;
	FTitipSim Titip;
	/** Rumahnya disandarkan di depan bangku atau tikar tetangga: kemiringannya bertahan walau tangannya diam. */
	bool bLeaned = false;
	/** Rumahnya sedang tidak di kepala Damar, jadi ia bebas berlari dan melompat. */
	bool IsLoose() const { return Mend.bParked || Spring.bInside || ((Beat == EStoryBeat::Tempuran || Beat == EStoryBeat::Balai || Beat == EStoryBeat::Bak) && !bCarried); }
	/** Kirana sedang di kaca pembesar atau di keran Tempuran, jadi yang dilihatnya dunia luar. */
	bool IsAtLamp() const { return Beat == EStoryBeat::Tempuran && (Confluence.bLens || Confluence.bValve); }
	FSoupSim Soup;
	FGutterSim Gutter;
	/** Mencocokkan lampu dari loteng sebelum turun lewat talang. */
	FLampSim Lamps;
	FConfluenceSim Confluence;
	FBakSim Bak;
	FBakInput BakNow;
	/** Damar sudah berjongkok di dalam talang. */
	bool bGutter = false;
	FBalaiSim Balai;
	FBalaiInput BalaiNow;
	/** Rumahnya sudah di meja depan proyektor, dan Kirana sudah berdiri di jendelanya. */
	bool bSeated = false, bShade = false;
	FAngkotSim Angkot;
	FAngkotInput AngkotNow;
	FLerengSim Lereng;
	FLerengInput LerengNow;
	FPipeSim Pipe;
	FPipeInput PipeNow;
	/** Tertukar: Damar di dalam rumah, Kirana di luar. */
	bool bSwapped = false;
	FBalloonSim Balloon;

	/** Kirana sedang mungil dan berada di ruang raksasa. */
	bool bTiny = false;

	/** Dari cm rumah ke dunia, untuk ruangan tempat Kirana sedang berada. */
	FTransform GetRoomSpace() const;

	/** Telapak kaki Kirana dalam cm rumah. */
	FVector GetKiranaFeet() const;

	FRdtMemories Memories;

	/** Ukuran rumah di dunia Luar: 1 sebelum menyusut, HouseScale sesudahnya. */
	double HouseSize = 1.0;

	/** Rumah sudah di tangan Damar, jadi bisa dimiringkan. */
	bool bCarried = false;
	/** Sejauh ini Damar bisa meraih rumahnya, cm. */
	static constexpr double LiftReach = 130.0;
	/** Detik sejak rumahnya pertama kali diangkat. */
	double CarryAge = 0.0;
	/** Detik sejak Kirana mendarat keras di dalam, dan seberapa keras. Rumahnya ikut terlonjak. */
	double ThumpAge = 100.0;
	double ThumpHard = 0.0;
	/** Detik sejak Damar meminta Kirana loncat. */
	double AskAge = 1000.0;

	/** Sedang ada adegan: makhluk dan bahaya berhenti sampai pemain bisa bergerak lagi. */
	bool bScene = false;

	/** Rumah sedang marah: lampu berkedip. */
	bool bAngry = false;

	/** Miring saat ini dalam derajat. Lihat RdtTilt.h untuk arah sumbunya. */
	FVector2D Tilt = FVector2D::ZeroVector;

	/** Damar sedang memiringkan: atap dan dinding depan rumah kecil dibuka supaya isinya terlihat. */
	bool bPeeking = false;
	/** Atap dan dinding depan rumah kecilnya sedang dilepas: diintip, atau Oyen merogoh dan isinya perlu terlihat dari luar. */
	bool IsOpened() const { return bPeeking || (Beat == EStoryBeat::Bos && Memories.Oyen.IsReaching() && Memories.Oyen.Mood != EOyen::Hooked); }

	/** Kirana sudah menekan saklar. */
	bool bLightsOn = false;
	/** Kaleng di atas rak sudah terlihat dari jendela. Sebelum itu ia terjepit dan tidak ikut meluncur. */
	bool bTinSeen = false;
	/** Detik sejak bilah kincirnya terbang di adegan pembuka. Kurang dari nol berarti masih terpasang. */
	double BlowAge = -1.0;

	FWaterSim Water;
	FWaterShape WaterShape;
	FHandleSim Handle;

	/** Detik sejak Kirana hanyut keluar jendela. Negatif kalau ia ada di dalam. */
	double WashTime = -1.0;
	bool IsWashedOut() const { return WashTime >= 0.0; }

	TWeakObjectPtr<ASlidingCabinet> Cabinet;
	TWeakObjectPtr<AKiranaCharacter> Kirana;
	TWeakObjectPtr<ADamarCharacter> Damar;
	TWeakObjectPtr<AHouseCarried> House;

	/** Jumlah semua getaran dari langkah Damar. Tiap benda gantung di dalam membaca selisihnya sendiri. */
	FVector Jolt = FVector::ZeroVector;
	/** Goyangan kamera Damar dalam derajat: langkah, raungan, dan pendaratan Oyen raksasa. */
	double Quake = 0.0;

	/** Percepatan gravitasi di dalam ruangan. */
	FVector GetInteriorGravity() const;
};
