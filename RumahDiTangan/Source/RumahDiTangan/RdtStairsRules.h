#pragma once

#include "CoreMinimal.h"
#include "RdtMath.h"

/**
 * Letak ruang tangga (cm rumah, nol di tengah lantainya) dan tumpukan barang Nenek di halaman (cm dunia).
 * Semua pijakannya barang yang memang wajar ada di situ; yang bergerak hanya bergerak karena ulah Damar.
 * Angka yang sama ada di Tools/denah.py.
 */
namespace RdtStairs
{
	constexpr double LX = 620.0, LY = 380.0, High = 1080.0;
	/** Tepi depan anak tangga dan bordes. Belakangnya dinding. */
	constexpr double Edge = -50.0;
	/** Tengah pijakan di sepanjang dinding belakang. */
	constexpr double Lane = -200.0;

	/** Potongan dua anak tangga yang masih menempel di dinding: tepi kirinya, dan tinggi anak tangga pertamanya. */
	inline const FVector2D Pieces[5] = {FVector2D(-275.0, 102.0), FVector2D(-45.0, 146.0), FVector2D(195.0, 184.0), FVector2D(-125.0, 690.0), FVector2D(105.0, 730.0)};
	constexpr double StepWide = 55.0, StepRise = 17.0;

	struct FLanding
	{
		double X0, X1, Top;
		/** Tangga tali pulang: sekali sampai, tidak perlu mengulang dari bawah. */
		double RopeX;
		FVector Bell;
	};
	inline const FLanding Landings[3] = {
		{420.0, 620.0, 290.0, 520.0, FVector(578.0, -345.0, 442.0)},
		{-620.0, -505.0, 540.0, -560.0, FVector(-560.0, -345.0, 692.0)},
		{335.0, 620.0, 820.0, 372.0, FVector::ZeroVector}};

	/** Keranjang cucian di kawat jemuran dalam. Diamnya di atas bordes pertama. */
	constexpr double BasketFrom = 470.0, BasketTo = -110.0, BasketTop = 320.0, BasketLane = -300.0, BasketHalf = 55.0;
	/** Rak koper di dinding, dan lampu roda pedati. Keduanya cuma sampai kalau lompatannya dibarengi. */
	inline const FBox Shelf(FVector(-385.0, -380.0, 418.0), FVector(-275.0, -260.0, 430.0));
	inline const FVector Lamp(-330.0, -135.0, 700.0);
	constexpr double LampWide = 60.0;

	inline const FVector Enter(-390.0, 190.0, 0.0);
	inline const FVector Door(616.0, -246.0, 820.0);
	inline const FVector DoorStep(555.0, -198.0, 820.0);
	/** Tempat Kirana melangkah masuk dari lantai atas. */
	inline const FVector Arrive(-400.0, 190.0, 0.0);

	// Halaman.
	inline const FBox Crate(FVector(660.0, -200.0, 0.0), FVector(740.0, -120.0, 42.0));
	inline const FBox Table(FVector(655.0, -400.0, 0.0), FVector(755.0, -290.0, 84.0));
	inline const FBox Drawers(FVector(975.0, -400.0, 0.0), FVector(1075.0, -290.0, 84.0));
	inline const FBox Bed(FVector(950.0, -190.0, 70.0), FVector(1120.0, -110.0, 105.0));
	inline const FBox Ledge(FVector(950.0, -190.0, 0.0), FVector(1120.0, -72.0, 70.0));
	inline const FBox Wardrobe(FVector(830.0, -200.0, 0.0), FVector(930.0, -110.0, 215.0));
	/** Papan setrika yang tergeletak dari meja ke laci: tengah permukaannya. */
	inline const FVector Plank(865.0, -345.0, 92.0);
	constexpr double PlankLong = 122.0, PlankWide = 28.0;
	/** Tempat ayam-ayam berpesta jagung kalau permainannya dimulai dari bagian sesudahnya. */
	inline const FVector CornSpot(700.0, -640.0, 0.0);
	/** Pintu kucing Oyen di dinding belakang bordes atas: tengah ambangnya. Lebar dan tinggi lubangnya 80 dan 78 cm. */
	inline const FVector CatDoor(455.0, -380.0, 820.0);
	constexpr double CatDoorHigh = 78.0;
	/** Simpanan jagung burung gereja. Yang pertama tepat di depan pintu kucing, sisanya antre dari kanan. */
	constexpr int32 Pile = 5;
	inline const FVector PileSpots[Pile] = {FVector(455.0, -308.0, 845.0), FVector(512.0, -322.0, 845.0), FVector(560.0, -345.0, 845.0), FVector(398.0, -338.0, 845.0), FVector(520.0, -340.0, 889.0)};
	/** Tempat Kirana berdiri saat mendorong. */
	inline const FVector PushFrom(455.0, -240.0, 820.0);
	/** Tiga di papan setrika, dua di kasur, dan Mbok Jum di batang pohon. */
	constexpr int32 Hens = 6;
	constexpr int32 OldHen = 5;
}

/** Yang perlu diketahui ruang tangga setiap saat. */
struct FStairInput
{
	/** Miring rumah ke kanan-kiri, derajat. Positif berarti sisi X positif turun. */
	double Tilt = 0.0;
	/** Damar sedang di udara karena melompat, atau karena memantul di kasur. */
	bool bHop = false, bBounce = false;
	/** Damar berjalan atau melompat: rumahnya terguncang. */
	bool bMoving = false;
};

/**
 * Mbok Jum digiring menjauh dari batang pohon: Kirana mendorong biji jagung keluar dari rumah, Damar berjalan pelan di depannya.
 * Ayamnya budek dan rabun, jadi hanya mengejar biji yang dekat. Jejaknya putus, ia pulang.
 */
struct FHenLure
{
	/** Sejauh ini ia masih melihat jagung, secepat ini ia berjalan, dan selama ini ia mematuk satu biji. */
	static constexpr double Sees = 190.0, Pace = 105.0, EatLong = 0.42;
	/** Selama ini ia celingukan sebelum menyerah, dan sejauh ini dari batang ia tidak ingat pulang lagi. */
	static constexpr double Patience = 3.4, Away = 350.0;
	static constexpr int32 Most = 24;

	enum class EMood : uint8 { Asleep, Chasing, Eating, Looking, Going, Free };
	EMood Mood = EMood::Asleep;
	FVector2D Nest = FVector2D(1060.0, -690.0), Spot = Nest;
	/** Detik di suasana hati yang sekarang. */
	double Time = 0.0;
	int32 Eaten = 0, Lost = 0;

	struct FCrumb
	{
		int32 Id = 0;
		FVector2D At = FVector2D::ZeroVector;
		double Age = 0.0;
	};
	/** Biji yang tidak dimakan selama ini diambil lagi oleh burung gereja, supaya halamannya tidak penuh. */
	static constexpr double Stale = 15.0;
	TArray<FCrumb> Crumbs;
	int32 NextId = 1;

	int32 Drop(const FVector2D& At)
	{
		if (Crumbs.Num() >= Most)
		{
			Crumbs.RemoveAt(0);
		}
		Crumbs.Add({NextId, At});
		return NextId++;
	}

	bool Has(int32 Id) const { return Crumbs.ContainsByPredicate([Id](const FCrumb& One) { return One.Id == Id; }); }

	/** Banyaknya biji yang masih kelihatan olehnya. */
	int32 CountNear(double Within = Sees) const
	{
		int32 Count = 0;
		for (const FCrumb& One : Crumbs)
		{
			Count += FVector2D::Distance(One.At, Spot) < Within ? 1 : 0;
		}
		return Count;
	}

	int32 FindNear() const
	{
		int32 Best = INDEX_NONE;
		for (int32 Index = 0; Index < Crumbs.Num(); ++Index)
		{
			if (FVector2D::Distance(Crumbs[Index].At, Spot) < Sees && (Best == INDEX_NONE || FVector2D::DistSquared(Crumbs[Index].At, Spot) < FVector2D::DistSquared(Crumbs[Best].At, Spot)))
			{
				Best = Index;
			}
		}
		return Best;
	}

	double GetAway() const { return FVector2D::Distance(Spot, Nest); }

	void Advance(double Dt)
	{
		Time += Dt;
		if (Mood == EMood::Free)
		{
			return;
		}
		if (GetAway() > Away)
		{
			Turn(EMood::Free);
			return;
		}
		for (int32 Index = Crumbs.Num() - 1; Index >= 0; --Index)
		{
			if ((Crumbs[Index].Age += Dt) > Stale && Mood != EMood::Eating)
			{
				Crumbs.RemoveAt(Index);
			}
		}
		const int32 Best = FindNear();
		switch (Mood)
		{
		case EMood::Asleep:
			// Bijinya harus jatuh dulu sebentar di dekat paruhnya, baru ia melek.
			if (Best == INDEX_NONE)
			{
				Time = 0.0;
			}
			else if (Time > 0.5)
			{
				Turn(EMood::Chasing);
			}
			break;
		case EMood::Eating:
			if (Time > EatLong)
			{
				if (Best != INDEX_NONE)
				{
					Crumbs.RemoveAt(Best);
					++Eaten;
				}
				Turn(EMood::Chasing);
			}
			break;
		case EMood::Going:
			if (Best != INDEX_NONE)
			{
				Turn(EMood::Chasing);
			}
			else if (Step(Nest, Dt) < 1.0)
			{
				Turn(EMood::Asleep);
			}
			break;
		default:
			if (Best == INDEX_NONE)
			{
				if (Mood == EMood::Chasing)
				{
					++Lost;
					Turn(EMood::Looking);
				}
				else if (Time > Patience)
				{
					Turn(EMood::Going);
				}
			}
			else if (Mood == EMood::Looking)
			{
				Turn(EMood::Chasing);
			}
			else if (Step(Crumbs[Best].At, Dt) < 12.0)
			{
				Turn(EMood::Eating);
			}
			break;
		}
	}

private:
	void Turn(EMood To)
	{
		Mood = To;
		Time = 0.0;
	}

	/** Melangkah ke sana, dan kembalikan sisa jaraknya. */
	double Step(const FVector2D& To, double Dt)
	{
		const FVector2D Way = To - Spot;
		const double Far = Way.Size();
		Spot += Far > 0.01 ? Way / Far * FMath::Min(Far, Pace * Dt) : FVector2D::ZeroVector;
		return FMath::Max(0.0, Far - Pace * Dt);
	}
};

/** Aturan main bagian Tangga Ambruk. Tidak menyentuh dunia, jadi bisa diuji sendiri. */
struct FStairSim
{
	/** Kecepatan lompat Kirana: sendirian, dibarengi lompatan Damar, dan dibarengi pantulan kasur. Naiknya 55, 133, dan 209 cm. */
	static constexpr double Plain = 330.0, Shared = 510.0, Mega = 640.0;
	/** Lompat bareng tidak harus tepat: Kirana boleh terlambat sekian detik sesudah Damar mendarat, atau lebih dulu sekian detik. */
	static constexpr double Grace = 0.28, Early = 0.28;
	/** Pantulan kasur untuk Damar. Naiknya 138 cm, cukup sampai ke atas lemari. */
	static constexpr double BedJump = 520.0;
	/**
	 * Secepat apa kasurnya melempar balik. Injakan pertama dari tempat lain, atau menolak tepat waktu, terlempar penuh.
	 * Tanpa menolak, pantulannya mengecil sendiri lalu berhenti, seperti kasur sungguhan. Nol berarti diam.
	 */
	static double GetBounce(double Fall, bool bFresh, double PressAge)
	{
		const double Rest = Fall * 0.6;
		return Fall > 150.0 && (bFresh || PressAge < 0.26) ? BedJump : Rest > 130.0 ? FMath::Min(Rest, BedJump * 0.9) : 0.0;
	}
	static constexpr double SwayLong = 3.4, SwayWide = 26.0;
	/** Selama Kirana di ruang tangga, rumahnya cukup dimiringkan sedikit. */
	static constexpr float MaxTilt = 15.0f;

	/** Gembok di langit-langit dapur sudah dilepas rumahnya, dan sudah berapa detik. */
	bool bOpen = false;
	double OpenTime = 0.0;
	bool bBell[2] = {false, false};
	/** Kirana sudah pernah sampai di bordes paling atas. */
	bool bTop = false;
	FHenLure Hen;
	/** Mbok Jum sudah pindah, jadi batang pohonnya kosong. */
	bool IsStumpFree() const { return Hen.Mood == FHenLure::EMood::Free; }

	double Basket = RdtStairs::BasketFrom, BasketSpeed = 0.0;
	/** Kirana baru saja menarik talinya. Tanpa ditarik, keranjangnya cuma merayap. */
	double PullLeft = 0.0;
	static constexpr double PullLong = 0.55, Crawl = 0.4;
	void Pull() { PullLeft = PullLong; }
	/** Seberapa kencang lampunya berayun, 0 sampai 1. Damar diam, ayunannya mereda. */
	double Sway = 0.0, SwayTime = 0.0;
	double HopLeft = 0.0, MegaLeft = 0.0;
	/** Banyaknya lompatan bareng yang berhasil. */
	int32 Lifts = 0, Megas = 0;
	/** Banyaknya pantulan penuh Damar di kasur. */
	int32 Bounces = 0;
	/** Jatuh ke tanah secepat ini, dari atas lemari atau dari pantulan kasur yang meleset, membuat Damar ketindihan rumahnya. Turunnya harus lewat kasur atau laci. */
	static constexpr double HardFall = 630.0;
	int32 Crashes = 0;

	double GetLift() const { return MegaLeft > 0.0 ? Mega : HopLeft > 0.0 ? Shared : Plain; }

	/** Kirana sudah telanjur melompat sebelum Damar: sisa tenaganya disusulkan. */
	static double CatchUp(double Speed, double Age, double Lift) { return Age < Early && Lift > Plain ? Speed + Lift - Plain : Speed; }

	void Advance(double Dt, const FStairInput& Now)
	{
		OpenTime += bOpen ? Dt : 0.0;
		HopLeft = Now.bHop ? Grace : FMath::Max(0.0, HopLeft - Dt);
		MegaLeft = Now.bBounce ? Grace : FMath::Max(0.0, MegaLeft - Dt);

		// Gesekan katrolnya menahan sampai 5 derajat, dan remnya terasa begitu rumahnya ditegakkan.
		const double Slope = FMath::Sign(Now.Tilt) * FMath::Max(0.0, FMath::Abs(Now.Tilt) - 5.0);
		PullLeft = FMath::Max(0.0, PullLeft - Dt);
		const double Goal = FMath::Clamp(Slope * 17.0, -150.0, 150.0) * (PullLeft > 0.0 ? 1.0 : Crawl);
		BasketSpeed = RdtMath::Ease(BasketSpeed, Goal, Dt, Slope == 0.0 ? 9.0 : 2.4);
		Basket += BasketSpeed * Dt;
		if (Basket > RdtStairs::BasketFrom || Basket < RdtStairs::BasketTo)
		{
			Basket = FMath::Clamp(Basket, RdtStairs::BasketTo, RdtStairs::BasketFrom);
			BasketSpeed = 0.0;
		}

		Sway = FMath::FInterpConstantTo(Sway, Now.bMoving ? 1.0 : 0.0, Dt, Now.bMoving ? 1.1 : 0.55);
		SwayTime += Dt;
		Hen.Advance(Dt);
	}

	double GetSway() const { return FMath::Lerp(3.0, SwayWide, FMath::SmoothStep(0.0, 1.0, Sway)) * FMath::Sin(SwayTime * UE_DOUBLE_TWO_PI / SwayLong); }

	FVector GetLamp() const { return RdtStairs::Lamp + FVector(GetSway(), 0.0, 0.0); }
	FVector GetBasket() const { return FVector(Basket, RdtStairs::BasketLane, RdtStairs::BasketTop); }

	/** Bordes tertinggi yang tangga talinya sudah turun, -1 kalau belum ada. */
	int32 GetHighest() const { return bTop ? 2 : bBell[1] ? 1 : bBell[0] ? 0 : -1; }

	/** Untuk mulai dari bagian sesudahnya: semuanya sudah terjadi. */
	void Finish()
	{
		bOpen = bBell[0] = bBell[1] = bTop = true;
		Hen.Mood = FHenLure::EMood::Free;
		Hen.Spot = FVector2D(RdtStairs::CornSpot);
		OpenTime = 100.0;
	}
};
