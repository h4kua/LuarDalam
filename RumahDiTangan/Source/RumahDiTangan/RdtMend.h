#pragma once

#include "CoreMinimal.h"

/**
 * Letak benda di bagian Kincir. Angka lembah sama dengan LEMBAH dan kawan-kawannya di Tools/denah.py,
 * angka loteng sama dengan loteng_isi() dan loteng_rak() di folder Tools. Cm dunia untuk Luar, cm rumah untuk loteng.
 */
namespace RdtMend
{
	constexpr double Base = -260.0;
	constexpr double Water = -285.0;
	/** Atas tunggul, tempat rumah ditaruh. Sumbu X rumah menghadap ke lembah. */
	const FVector Stump(1060.0, -690.0, 89.0);
	const FVector Sling(1480.0, -430.0, 78.0);
	/** Gagak menjaga tali di pohon mati, tebing bersulur, pulau di tengah kolam. */
	constexpr int32 Blades = 3;
	const FVector BladeSpots[Blades] = {FVector(2000.0, -1430.0, Base + 189.0), FVector(1190.0, -2905.0, 184.0), FVector(720.0, -2000.0, Base + 214.0)};
	const FVector Nest(2150.0, -1470.0, Base + 338.0);

	constexpr int32 Buds = 3;
	const FVector2D BudSpots[Buds] = {FVector2D(1870.0, -1868.0), FVector2D(1915.0, -2002.0), FVector2D(1870.0, -2136.0)};

	/** Kuncup di pulau, yang menelan baling-baling ketiga. Aturannya sama dengan kuncup di sungai: hanya mekar selama disinari. */
	const FVector Cradle(720.0, -2000.0, Base + 190.0);

	/** Batang hanyut bolak-balik di sungai. */
	constexpr double LogY = -2000.0, LogFrom = 1400.0, LogTo = 945.0;
	const FVector Mushroom(1700.0, -2690.0, Base);
	/** Sulur di muka tebing: tengah badan pemanjat, dari kaki sampai bibirnya. */
	const FVector VineFoot(1700.0, -2758.0, Base + 150.0);
	constexpr double VineTop = 172.0;
	/** Tali luncur dari atas tebing ke tepi utara. */
	const FVector RopeFrom(1130.0, -2906.0, 358.0), RopeTo(620.0, -1420.0, Base + 252.0);

	/** Loteng. Atapnya miring ke dua sisi: tingginya RoofTop di tengah, turun RoofSlope tiap cm ke samping. */
	constexpr double RoofTop = 520.0, RoofSlope = 400.0 / 550.0;
	constexpr int32 Pegs = 3;
	const FVector PegSpots[Pegs] = {FVector(820.0, -450.0, 158.0), FVector(-330.0, -75.0, 203.0), FVector(-20.0, -430.0, 66.0)};
	const FVector Hatch(-620.0, 90.0, 0.0);
	const FVector HatchExit(-530.0, 100.0, 0.0);
	const FVector Chest(0.0, 160.0, 0.0);
	const FVector Lens(958.0, 0.0, 56.0);
	/** Papan ayun di celah titian. */
	const FVector Board(-40.0, -74.0, 460.0);
	/** Tangga tali di ruang bawah, dalam cm rumah. */
	const FVector Ladder(270.0, 60.0, 0.0);

	/**
	 * Bantuan melompat ke pijakan sempit: seberapa jauh kecepatan mendatar harus diubah supaya jatuhnya tepat di pijakan terdekat.
	 * Kosong kalau lompatannya memang tidak menuju ke sana.
	 */
	struct FLanding
	{
		FVector Spot;
		FVector2D Drift = FVector2D::ZeroVector;
		/** Setengah panjang sepanjang sumbu X. */
		double Half = 0.0;
	};
	/**
	 * Menahan lompatan yang akan mendarat melewati Limit, supaya jurang yang menunggu jembatan tidak bisa dilompati dengan ancang-ancang.
	 * Semua nilai di sepanjang satu sumbu. Height = tinggi kaki di atas lantai seberang. Mengembalikan kecepatan mendatar yang boleh dipakai.
	 */
	RUMAHDITANGAN_API double HoldBack(double At, double Speed, double Height, double Rise, double Gravity, double Limit);
	RUMAHDITANGAN_API TOptional<FVector2D> SteerJump(const FVector& Feet, const FVector& Velocity, double Gravity, TConstArrayView<FLanding> Landings);

	/** Mata Kirana saat memegang kaca pembesar, di dunia Luar. */
	const FVector Eye(1060.0, -800.0, 158.0);
}

enum class EMendEvent : uint8
{
	CrowCatches,
	CrowNotices,
	/** Batu pertama hanya mengoyak talinya, dan gagaknya langsung curiga. */
	RopeFrays,
	RopeCut,
	BladeLands,
	VaneHit,
	ChestLands,
	BudOpens,
	BudCloses,
	BladeFound,
	PegFound
};

/** Aturan bagian Kincir: gagak, teratai, batang hanyut, dan peti di balok. Tidak menyentuh dunia, jadi bisa diuji sendiri. */
struct RUMAHDITANGAN_API FMendSim
{
	/** Semua cara masuk ke bagian ini terjadi lewat empat keadaan ini. */
	bool bParked = false;
	bool bSling = false;
	bool bHasLens = false;
	bool bLensPlaced = false;
	/** Kincir sudah utuh dan terpasang. */
	bool bInstalled = false;

	uint8 Blades = 0, Pegs = 0;
	static constexpr uint8 All = 7;
	bool IsComplete() const { return Blades == All && Pegs == All; }
	static int32 Count(uint8 Mask) { return FMath::CountBits(Mask); }

	/** Kirana sedang memegang kaca pembesar. View: X = derajat ke kanan, Y = mendongak. */
	bool bScope = false;
	FVector2D View = FVector2D(0.0, -14.0);
	/** Tempat cahayanya jatuh. */
	TOptional<FVector> Light;
	FVector GetScopeWay() const;
	/** Cahaya datang nyaris mendatar, jadi yang diarahkan ke kelopak lewat di atas dasarnya dan jatuh jauh di belakang. Cahaya yang menyentuh bunga dianggap jatuh di bunga itu. */
	static FVector SettleLight(const FVector& Struck);

	struct FBud
	{
		double Warm = 0.0, Left = 0.0;
		bool bOpen = false;
	};
	FBud Buds[RdtMend::Buds];
	FBud Cradle;
	static constexpr double WarmTime = 0.7;
	static constexpr double OpenTime = 6.5;
	static constexpr double LightReach = 110.0;
	/** Tengah kuncup dari dasarnya, dan sejauh mana dari tengah itu cahaya masih mengenainya. */
	static constexpr double BudMiddle = 38.0;
	static constexpr double BudSize = 48.0;
	static FVector GetBudSpot(int32 Index) { return Index < RdtMend::Buds ? FVector(RdtMend::BudSpots[Index], RdtMend::Water) : RdtMend::Cradle; }

	/** Gagak: di sarang, mengejar cahaya, atau kembali. */
	enum class ECrow : uint8 { Nest, Chase, Back };
	ECrow Crow = ECrow::Nest;
	FVector CrowPos = RdtMend::Nest;
	double CrowDark = 0.0;
	/** Detik sejak menangkap batu, untuk gerakannya. */
	double CatchTime = 10.0;
	static constexpr double GuardReach = 330.0;
	bool IsGuarding() const;

	/** Detik sejak talinya putus dan sejak ayam atapnya kena. Negatif berarti belum. */
	int32 RopeHits = 0;
	static constexpr int32 RopeNeeds = 2;
	/** Selama ini gagak tidak tergoda cahaya. */
	double CrowWary = 0.0;
	static constexpr double CrowPatience = 1.5;
	double RopeTime = -1.0, VaneTime = -1.0;
	static constexpr double FallTime = 0.62;
	static constexpr double ChestTime = 0.9;
	bool HasBladeLanded() const { return RopeTime > FallTime; }
	bool HasChestLanded() const { return VaneTime > ChestTime; }
	FVector GetBlade(int32 Index) const;
	/** Tinggi peti dari lantai loteng. */
	double GetChestHeight() const;

	double LogTime = 0.0;
	static double LogAt(double Time);
	double GetLogX() const { return LogAt(LogTime); }
	double BoardTime = 0.0;
	double GetBoardAngle() const { return 6.5 * FMath::Sin(BoardTime * 1.45); }

	/** Batu ketapel mengenai tali bilah: putus, atau ditangkap gagak. */
	void HitRope();
	void HitVane();
	void Advance(double DeltaTime);
	TArray<EMendEvent> Events;
};
