#pragma once

#include "CoreMinimal.h"
#include "RdtMemories.h"
#include "RdtMend.h"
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
	Bertengkar,
	Menyusut,
	Angkat,
	Intip,
	Jembatan,
	/** Ruang tangganya ambruk: Kirana memanjat sisa-sisanya ke loteng, dilempar oleh lompatan Damar di antara barang Nenek. */
	Tangga,
	/** Rumahnya ditaruh dulu: Damar mencari bilah kincir di lembah, Kirana mencari pasak di loteng. */
	Kincir,
	/** Kincirnya utuh tetapi kering: menyusuri gua mata air Kakek di bawah halaman. */
	Sumber,
	Air,
	/** Tiga barang pinjaman dipulangkan ke kampung: rumahnya tidak mau berangkat sebelum pamit. */
	Titipan,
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

	/** Permukaan air gua mata air. Samakan dengan RUANG_SUMBER di Tools/denah.py. */
	static const FVector SpringOrigin;

	EStoryBeat Beat = EStoryBeat::Bertengkar;

	/** Kirana sedang di loteng. */
	bool bAttic = false;
	/** Kirana sedang di gudang bawah. */
	bool bCellar = false;
	/** Kirana sedang di ruang tangga. */
	bool bStairs = false;
	/** Kirana tidak berada di ruang bawah, jadi tidak terlihat dari luar. */
	bool IsAway() const { return bAttic || bCellar || bStairs; }

	FStairSim Stairs;
	FMendSim Mend;
	FSpringSim Spring;
	FTitipSim Titip;
	/** Rumahnya sedang tidak di kepala Damar, jadi ia bebas berlari dan melompat. */
	bool IsLoose() const { return Mend.bParked || Spring.bInside; }
	FSoupSim Soup;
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
