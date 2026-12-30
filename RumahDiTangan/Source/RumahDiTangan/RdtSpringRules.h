#pragma once

#include "CoreMinimal.h"
#include "RdtMath.h"

/**
 * Letak gua Mata Air Kakek di bawah halaman, cm dunia dari SpringOrigin. Airnya di nol, jalannya ke arah X positif.
 * Angka yang sama ada di Tools/denah.py.
 */
namespace RdtSpring
{
	/** Di halaman: pintu tanah di dekat gerbang kampung, tempat mereka turun, dan sumur tua di sebelah kincir, tempat mereka keluar. */
	inline const FVector Door(-620.0, -330.0, 0.0), DoorStep(-620.0, -196.0, 98.0);
	inline const FVector Lid(2130.0, -330.0, 0.0), LidStep(2008.0, -168.0, 98.0);
	/** Kaki tangga di dalam gua. */
	inline const FVector Enter(-170.0, 96.0, 60.0);

	/** Pijakan: tengah, setengah ukuran, dan tinggi permukaannya. Urutannya urutan jalannya. */
	struct FFoothold
	{
		FVector2D At, Half;
		double Top;
	};
	constexpr int32 Footholds = 10;
	inline const FFoothold Floor[Footholds] = {
		{FVector2D(-60.0, 70.0), FVector2D(200.0, 170.0), 60.0},
		// Tiga batu loncatan ini sudah ambruk ke air. Menyeberangnya hanya bisa naik papan gantung yang ditarik lori.
		{FVector2D(350.0, 60.0), FVector2D(62.0, 66.0), -200.0}, {FVector2D(632.0, 150.0), FVector2D(60.0, 62.0), -200.0}, {FVector2D(925.0, 55.0), FVector2D(64.0, 64.0), -200.0},
		{FVector2D(1290.0, 80.0), FVector2D(140.0, 160.0), 60.0}, {FVector2D(1800.0, 85.0), FVector2D(228.0, 165.0), 230.0}, {FVector2D(2080.0, 95.0), FVector2D(52.0, 130.0), 160.0}, {FVector2D(2175.0, 90.0), FVector2D(50.0, 130.0), 105.0},
		{FVector2D(2385.0, 85.0), FVector2D(165.0, 165.0), 60.0}, {FVector2D(2925.0, 80.0), FVector2D(125.0, 160.0), 60.0}};

	/** Papan gantung di samping rumah: ikut lorinya dari tepi pertama sampai merapat di teras seberang. */
	constexpr double RideFrom = 205.0, RideDock = 1085.0, PlankY = -10.0, PlankTop = 60.0;
	inline const FVector2D PlankHalf(60.0, 75.0);
	/** Tempat kelelawar tidur. Rumahnya harus gelap selama lewat di bawahnya. */
	struct FRoost
	{
		double From, To;
	};
	constexpr int32 Roosts = 3;
	inline const FRoost RoostSpots[Roosts] = {{360.0, 470.0}, {620.0, 780.0}, {900.0, 1040.0}};
	/** Batu runcing yang menjuntai sampai setinggi kepala, dan setengah papan yang tertutup olehnya. Dua di antaranya ada di tempat yang harus dilewati gelap-gelapan. */
	struct FSpike
	{
		double X;
		int32 Side;
	};
	constexpr int32 Spikes = 4;
	inline const FSpike SpikeSpots[Spikes] = {{540.0, 1}, {715.0, -1}, {850.0, 1}, {985.0, -1}};

	/** Rel kerekan Kakek dan lantai rumah yang menggantung di situ. */
	constexpr double RailY = -135.0, RailZ = 335.0, HouseZ = 258.0;
	constexpr double RailTo = 2700.0;
	/** Di antara dua titik ini tali angkatnya tersangkut ke lori: makin ke kanan rumahnya, makin naik papannya. */
	constexpr double HookFrom = 1250.0, HookTo = 1560.0;
	inline const FVector Lift(1495.0, 70.0, 0.0);
	constexpr double LiftHalf = 62.0, LiftLow = 56.0, LiftHigh = 226.0;
	/** Tuas rem rel, di pinggir teras atas. */
	inline const FVector Pin(1690.0, -38.0, 230.0);
	/** Akar kusut di rel, dan ujungnya yang menjuntai ke teras. */
	constexpr double RootX = 2310.0;
	inline const FVector RootEnd(2330.0, 40.0, 60.0);
	/** Di ChainX kait rantai pintu air menyambar lori. Rantainya baru kencang kalau rumahnya ditarik mundur sampai lewat ChainPull. */
	constexpr double ChainX = 2655.0, ChainPull = 2610.0;
	inline const FVector Wheel(2985.0, 150.0, 60.0);
	inline const FVector Gate(3052.0, -30.0, 20.0);

	/** Rakit: mula-mula menjadi pijakan di antara dua teras, lalu naik bersama airnya di sumur tua. */
	constexpr double RaftHalf = 88.0, RaftY = 70.0, RaftFrom = 2675.0;
	/** Di bawah tinggi ini rakitnya masih terjepit di antara dua teras. */
	constexpr double RaftFree = 84.0, RaftLeft = -110.0, RaftRight = -40.0;
	constexpr double ShaftX = 2750.0, ShaftHalf = 292.0, ShaftTop = 2772.0;
	/** Balok penahan sumur: tinggi, sisi dindingnya, dan ujungnya terhadap tengah sumur. */
	struct FBeam
	{
		double Z;
		int32 Side;
		double Tip;
	};
	constexpr int32 Beams = 11;
	/** Jarak dari permukaan air sampai ke atas rambut Damar di rakit, dan dari permukaan air sampai rakitnya lewat seluruhnya. */
	constexpr double HeadRoom = 235.0, BeamPast = 52.0;
	/**
	 * Kiri, kanan, celah di tengah, kiri: di sini mereka belajar. Lalu kanan, celah yang mepet ke kanan, celah yang mepet ke kiri, dan kiri lagi: tiap kali harus menyeberang jauh.
	 * Samakan dengan SUMBER_SUMUR di denah.py kalau tingginya berubah.
	 */
	inline const FBeam BeamSpots[Beams] = {{430.0, -1, 20.0}, {748.0, 1, -20.0}, {1062.0, -1, -128.0}, {1062.0, 1, 128.0}, {1372.0, -1, 34.0},
		{1690.0, 1, -34.0}, {2008.0, -1, -24.0}, {2008.0, 1, 232.0}, {2326.0, -1, -232.0}, {2326.0, 1, 24.0}, {2644.0, -1, 10.0}};

	/** Tempat Kakek meninggalkan alat, cangkir, dan balsemnya. */
	inline const FVector Notes[3] = {FVector(92.0, -62.0, 60.0), FVector(1962.0, -44.0, 230.0), FVector(2492.0, -46.0, 60.0)};

	/** Tali lampu di dapur, cm rumah: ditarik Kirana supaya jendelanya menyala terang sesaat. */
	inline const FVector Cord(428.0, -40.0, 318.0);
}

/** Yang perlu diketahui mata air setiap saat. */
struct FSpringInput
{
	/** Tempat Kirana berdiri di ruangannya, cm rumah. */
	double Kirana = 0.0;
	/** Telapak kaki Damar dari SpringOrigin. */
	FVector Damar = FVector::ZeroVector;
	bool bGround = false;
	/** Damar berdiri di papan angkat, atau di rakit. */
	bool bOnLift = false, bOnRaft = false;
	/** Damar berdiri di papan gantung. */
	bool bOnPlank = false;
	/** Damar menekan tombolnya sekali di depan akar, atau di depan roda pintu air. */
	bool bPull = false, bTurn = false, bPin = false;
	/** Kirana menarik tali lampu: mati, atau nyala lagi. */
	bool bFlash = false;
	/** Yang sedang pingsan di rakit, dan Kirana sedang berpegangan. */
	bool bDamarDown = false, bKiranaDown = false, bHold = false;
};

enum class ESpringEvent : uint8
{
	/** Kelelawarnya bangun dan mendorong lorinya mundur. */
	Swarm,
	LampOut,
	LampBack,
	/** Damar terbentur batu yang menjuntai. */
	Bonk,
	/** Papannya merapat di teras seberang. */
	Docked,
	Hooked,
	Pinned,
	RootTears,
	RootHolds,
	RootGone,
	ChainTaut,
	/** Kait rantai pintu air menyambar lori. */
	Chained,
	GateSpits,
	GateOpens,
	Afloat,
	Scrape,
	/** Airnya naik terus selagi kepala Damar tertahan balok. */
	Squeeze,
	/** Rakitnya nyaris terbalik waktu Kirana sendirian menyeimbangkannya. */
	Topple,
	/** Rakitnya menghantam dinding dengan laju penuh, dan Kirana tidak berpegangan. */
	Slam,
	Out
};

/** Aturan bagian Mata Air Kakek. Tidak menyentuh dunia, jadi bisa diuji sendiri. */
struct FSpringSim
{
	/** Miring paling besar karena berat Kirana, derajat. Di bawah batas geser, jadi ia sendiri tidak meluncur. */
	static constexpr double MostTilt = 7.5;
	/** Dorongan lori saat Kirana di ujung ruangan, dan gesekannya. Kecepatan paling tingginya sekitar 235 cm per detik. */
	static constexpr double Push = 210.0, Drag = 0.9, Brake = 4.2;
	/** Jangkauan cahaya jendela, dan sisanya waktu lampunya dimatikan. */
	static constexpr double Glow = 330.0, DarkGlow = 70.0;
	/** Kirana tidak tahan gelap lebih lama dari ini, dan sesudah nyala lampunya butuh jeda sebelum bisa ditarik lagi. */
	static constexpr double DarkLong = 3.0, DarkGap = 0.9;
	/** Selama ini disorot, kelelawarnya bangun. */
	static constexpr double FearLong = 0.5;
	/** Akarnya hanya putus kalau ditabrak secepat ini selagi ditarik kencang. */
	static constexpr double RamSpeed = 150.0, Taut = 0.55;
	static constexpr int32 RootHits = 3;
	static constexpr double RiseSpeed = 46.0;
	/** Rakitnya hanya mau bergeser kalau beratnya lebih dari ini. Satu orang di ujung beratnya 1, jadi sendirian paling-paling bikin miring. */
	static constexpr double HeaveNeed = 1.15, HeavePush = 215.0;

	/** Gembok lubangnya sudah dilepas rumahnya, dan sudah berapa detik. */
	bool bOpen = false;
	double OpenTime = 0.0;
	/** Mereka sedang di dalam gua. */
	bool bInside = false;
	double InsideTime = 0.0;

	double X = RdtSpring::RideFrom, V = 0.0, Lean = 0.0;
	/** Ayunan rumah di talinya, derajat: tertinggal saat lorinya melaju, terlempar ke depan saat menabrak. */
	double Swing = 0.0, SwingSpeed = 0.0;
	double Fear = 0.0, DarkLeft = 0.0, DarkWait = 0.0;
	/** Sudah sekian detik sejak diserbu kelelawar, sejak Damar terbentur, dan ke mana lorinya terdorong. */
	double SwarmAge = 100.0, BonkAge = 100.0, TossTo = 0.0;
	/** Papannya sudah merapat, Damar sedang di atasnya, dan sejauh mana relnya sudah pernah disorot. */
	bool bDocked = false, bAboard = false;
	double Seen = 0.0;
	bool IsRiding() const { return bInside && !bDocked; }
	bool IsDark() const { return DarkLeft > 0.0; }
	bool bHooked = false, bPinned = false;
	double Tension = 0.0;
	int32 Tears = 0;
	/** Sudah sekian detik sejak akarnya ditabrak. */
	double RamAge = 100.0;
	bool bRamWhole = false;
	/** Rantai pintu airnya sudah menyambar lori. */
	bool bChained = false;
	double GateTurn = 0.0;
	/** Sudah sekian detik sejak rodanya diputar, dan sejak pintunya batuk. */
	double TurnAge = 100.0, SpitAge = 100.0, PullAge = 100.0;
	bool bGateOpen = false;
	double FloodTime = 0.0;
	/** Tinggi air, dan rakitnya. */
	double Level = 0.0;
	double RaftX = RdtSpring::RaftFrom - RdtSpring::ShaftX, RaftV = 0.0;
	/** Rumahnya sudah pindah dari lori ke rakit. */
	bool bAfloat = false;
	double AfloatTime = 0.0;
	/** Rakitnya sedang terganjal balok ini, -1 kalau tidak. */
	int32 Stuck = -1;
	/** Sudah sekian detik kepala Damar tertahan balok. Baloknya makin ke atas makin tidak sabar. */
	double StuckTime = 0.0;
	static constexpr double PatienceLow = 5.0, PatienceHigh = 3.4;
	static double GetPatience(int32 Beam) { return FMath::Lerp(PatienceLow, PatienceHigh, double(Beam) / (RdtSpring::Beams - 1)); }
	/** Selagi Damar pingsan rakitnya diayun air. Kirana harus berdiri di sisi yang terangkat. */
	static constexpr double SwellLong = 6.2, SwellMost = 1.5, TipMost = 1.2, TipLong = 1.0;
	double SwellTime = 0.0, TipTime = 0.0;
	double GetSwell() const { return SwellMost * FMath::SmoothStep(0.0, 1.5, SwellTime) * FMath::Sin(UE_DOUBLE_TWO_PI * SwellTime / SwellLong); }
	/** Lebih cepat dari ini menghantam dinding, yang tidak berpegangan terlempar. Hantaman pertama cuma tanda bahaya. */
	static constexpr double SlamSpeed = 120.0;
	int32 Slams = 0;
	double SlamAge = 100.0;
	/** Berat gabungan di rakit, -2 sampai 2, dan sudah berapa lama hanya satu orang yang mendorong. */
	double Heave = 0.0, SoloTime = 0.0;
	/** Jeda sejak rakitnya terakhir menggesek balok dari samping. */
	double GrazeAge = 100.0;
	bool bDone = false;
	TArray<ESpringEvent> Events;

	/** Tengah dapur: di sini rumahnya rata, jadi lorinya mengerem. */
	static constexpr double Middle = 405.0;
	/** Berat Kirana di dapur, -1 sampai 1. Ke kiri mundur, ke kanan maju. */
	static double LeanAt(double Spot) { return FMath::Sign(Spot - Middle) * FMath::Clamp((FMath::Abs(Spot - Middle) - 26.0) / 104.0, 0.0, 1.0); }

	/** Miring yang terasa di dalam rumah. Selalu di bawah batas geser. */
	double GetTilt() const { return bAfloat ? 3.4 * Lean + 1.8 * (Heave - Lean) + 0.7 * FMath::Sin(AfloatTime * 1.7) + 0.012 * RaftV + 2.6 * GetSwell() : FMath::Clamp(MostTilt * Lean + Swing, -7.9, 7.9); }
	double GetReach() const { return IsDark() ? DarkGlow : Glow; }

	/** Sedang di atas rakit di sumur. bAfloat sendiri tetap benar sesudah mereka keluar, supaya guanya tidak kembali ke keadaan awal. */
	bool IsSailing() const { return bInside && bAfloat; }

	/** Rumah yang di sini tepat di bawah kelelawar tidur: nomor sarangnya, atau -1. */
	static int32 GetRoost(double At)
	{
		for (int32 Index = 0; Index < RdtSpring::Roosts; ++Index)
		{
			if (At > RdtSpring::RoostSpots[Index].From && At < RdtSpring::RoostSpots[Index].To)
			{
				return Index;
			}
		}
		return -1;
	}
	/** Setengah papan yang aman untuk batu berikutnya: -1 atau 1. */
	int32 GetSafeSide() const
	{
		for (const RdtSpring::FSpike& Spike : RdtSpring::SpikeSpots)
		{
			if (X < Spike.X + 4.0)
			{
				return -Spike.Side;
			}
		}
		return 0;
	}
	/** Untuk penguji: seberapa jauh Kirana ke kanan sekarang, dan apakah lampunya perlu ditarik. */
	double GetRideWeight() const
	{
		if (!bAboard || SwarmAge < 1.6)
		{
			return 0.0;
		}
		// Belum boleh gelap lagi, tetapi sarangnya sudah dekat: mengerem dulu.
		for (const RdtSpring::FRoost& One : RdtSpring::RoostSpots)
		{
			if (X < One.From && !IsDark() && One.From - X < 26.0 + 0.5 * FMath::Max(V, 0.0) && (DarkWait > 0.0 || V > 60.0))
			{
				return V > 25.0 ? -0.6 : 0.0;
			}
			if (X < One.From && IsDark() && One.From - X < 60.0 + 0.5 * FMath::Max(V, 0.0) && (One.To - X) / 95.0 > DarkLeft)
			{
				return V > 25.0 ? -0.6 : 0.0;
			}
		}
		return 1.0;
	}
	bool WantsCord() const
	{
		for (const RdtSpring::FRoost& One : RdtSpring::RoostSpots)
		{
			if (bAboard && !IsDark() && DarkWait <= 0.0 && X < One.To && One.From - X < 40.0)
			{
				return true;
			}
		}
		return false;
	}

	/** Rumahnya baru boleh lewat kalau penghalangnya sudah dibereskan. */
	double GetLimit() const { return !bDocked ? RdtSpring::RideDock : !bPinned ? RdtSpring::HookTo : Tears < RootHits ? RdtSpring::RootX - 60.0 : RdtSpring::RailTo; }

	/** Tinggi papan angkat, 0 sampai 1. */
	double GetLifted() const { return bPinned ? 1.0 : FMath::Clamp((X - RdtSpring::HookFrom) / (RdtSpring::HookTo - RdtSpring::HookFrom), 0.0, 1.0); }
	double GetLiftTop() const { return FMath::Lerp(RdtSpring::LiftLow, RdtSpring::LiftHigh, GetLifted()); }

	bool IsChained() const { return bChained && !bGateOpen; }
	bool IsChainTaut() const { return IsChained() && X < RdtSpring::ChainPull; }

	double GetRaftTop() const { return FMath::Max(0.0, Level) + 38.0; }

	/** Rakitnya berada di bawah balok ini. */
	static bool IsUnder(const RdtSpring::FBeam& Beam, double At) { return Beam.Side < 0 ? At - RdtSpring::RaftHalf < Beam.Tip : At + RdtSpring::RaftHalf > Beam.Tip; }
	bool IsUnder(const RdtSpring::FBeam& Beam) const { return IsUnder(Beam, RaftX); }

	void Tell(ESpringEvent What) { Events.Add(What); }

	void Advance(double Dt, const FSpringInput& Now)
	{
		OpenTime += bOpen ? Dt : 0.0;
		if (!bInside || bDone)
		{
			return;
		}
		InsideTime += Dt;
		SwarmAge += Dt;
		RamAge += Dt;
		TurnAge = Now.bTurn && IsChained() ? 0.0 : TurnAge + Dt;
		PullAge = Now.bPull ? 0.0 : PullAge + Dt;
		SpitAge += Dt;
		Lean = RdtMath::Ease(Lean, LeanAt(Now.Kirana), Dt, 7.0);
		bAboard = Now.bOnPlank;
		BonkAge += Dt;
		if (IsDark())
		{
			// Jeda sebentar, supaya tombol yang terpencet dua kali tidak langsung menyalakannya lagi.
			DarkLeft = (Now.bFlash && DarkLeft < DarkLong - 0.35) || bDocked ? 0.0 : FMath::Max(0.0, DarkLeft - Dt);
			if (!IsDark())
			{
				DarkWait = DarkGap;
				Tell(ESpringEvent::LampBack);
			}
		}
		else if (DarkWait > 0.0)
		{
			DarkWait = FMath::Max(0.0, DarkWait - Dt);
		}
		else if (Now.bFlash && !bDocked)
		{
			DarkLeft = DarkLong;
			Tell(ESpringEvent::LampOut);
		}
		Seen = IsDark() ? Seen : FMath::Max(Seen, X + Glow);
		if (bAfloat)
		{
			Sail(Dt, Now);
			return;
		}
		if (IsRiding())
		{
			Ride(Dt, Now);
			return;
		}
		Roll(Dt);
		if (Now.bPin && !bPinned && GetLifted() > 0.8)
		{
			bPinned = true;
			Tell(ESpringEvent::Pinned);
		}
		Tension = FMath::Clamp(Tension - 0.36 * Dt + (Now.bPull && bPinned && Tears < RootHits ? 0.27 : 0.0), 0.0, 1.0);
		if (IsChained())
		{
			const double Was = GateTurn;
			// Rodanya cuma mau diputar selama rantainya kencang. Kalau kendur, ia berputar balik pelan-pelan, tetapi tidak melewati gigi yang sudah terkunci.
			const double Locked = FMath::FloorToDouble(GateTurn * 3.0 + 1.0e-6) / 3.0;
			GateTurn = IsChainTaut() ? FMath::Min(1.0, GateTurn + (Now.bTurn ? 0.056 : 0.0)) : FMath::Max(Locked, GateTurn - 0.05 * Dt);
			if (FMath::FloorToInt32(GateTurn * 3.0 + 1.0e-6) > FMath::FloorToInt32(Was * 3.0 + 1.0e-6))
			{
				if (GateTurn >= 1.0 - 1.0e-6)
				{
					bGateOpen = true;
					Tell(ESpringEvent::GateOpens);
				}
				else
				{
					// Pintunya batuk: airnya menyentak rantai dan rumahnya terlempar ke kanan.
					V += 250.0;
					SpitAge = 0.0;
					Tell(ESpringEvent::GateSpits);
				}
			}
		}
		if (bGateOpen)
		{
			FloodTime += Dt;
			// Berhenti setinggi mata kaki di teras, supaya yang belum naik rakit masih sempat berjalan ke sana.
			Level = FMath::Min(70.0, 13.0 * FMath::Max(0.0, FloodTime - 1.2));
			if (FloodTime > 5.0 && Now.bOnRaft)
			{
				bAfloat = true;
				AfloatTime = 0.0;
				Tell(ESpringEvent::Afloat);
			}
		}
	}

	/** Untuk mulai dari bagian sesudahnya. */
	void Finish()
	{
		bDocked = bOpen = bPinned = bChained = bGateOpen = bAfloat = bDone = true;
		bInside = false;
		Tears = RootHits;
		GateTurn = 1.0;
		OpenTime = 100.0;
	}

private:
	/** Menyeberang: Damar di papan gantung, Kirana di setir dan di tali lampu. Tidak ada jalan lain, jadi tidak ada yang bisa lewat sendirian. */
	void Ride(double Dt, const FSpringInput& Now)
	{
		using namespace RdtSpring;
		const double Was = V, Before = X;
		if (SwarmAge < 1.3)
		{
			// Didorong ramai-ramai sampai sebelum sarangnya, mulus dari kecepatan yang sedang berjalan.
			const double Next = RdtMath::Ease(X, TossTo, Dt, 3.2);
			V = (Next - X) / FMath::Max(Dt, 1.0e-4);
			X = Next;
			Fear = 0.0;
		}
		else
		{
			// Tanpa Damar lorinya ditahan kait di tepian, dan kalau ia jatuh di tengah jalan relnya yang landai membawanya pulang.
			const double Pull = bAboard ? 0.52 * Push * Lean : -150.0;
			// Waktu gelap Kirana sering harus ke tengah buat menarik talinya, jadi di tengah lorinya cuma meluncur, tidak mengerem.
			V += (Pull - V * (bAboard && FMath::Abs(Lean) < 0.04 && !IsDark() ? 2.6 : Drag)) * Dt;
			X += V * Dt;
		}
		for (const FSpike& Spike : SpikeSpots)
		{
			if (Before < Spike.X && X >= Spike.X && bAboard && (Now.Damar.Y - PlankY) * Spike.Side > -14.0)
			{
				X = Spike.X - 6.0;
				V = -150.0;
				BonkAge = 0.0;
				Tell(ESpringEvent::Bonk);
				break;
			}
		}
		if (X <= RideFrom)
		{
			X = RideFrom;
			V = FMath::Max(0.0, V);
		}
		const int32 Under = GetRoost(X);
		const bool bLit = bAboard && !IsDark() && Under >= 0 && SwarmAge > 2.0;
		Fear = FMath::Clamp(Fear + (bLit ? 1.0 / FearLong : -2.2) * Dt, 0.0, 1.0);
		if (Fear >= 1.0)
		{
			Fear = 0.0;
			SwarmAge = 0.0;
			TossTo = FMath::Max(RideFrom, RoostSpots[Under].From - 85.0);
			Tell(ESpringEvent::Swarm);
		}
		if (X >= RideDock)
		{
			X = RideDock;
			V *= 0.2;
			bDocked = true;
			Fear = 0.0;
			Tell(ESpringEvent::Docked);
		}
		Rock(Dt, Was);
	}

	/** Bandul: titik gantungnya dipercepat, badan rumahnya tertinggal. */
	void Rock(double Dt, double Was)
	{
		const double Kick = FMath::Clamp((V - Was) / FMath::Max(Dt, 1.0e-4), -4000.0, 4000.0);
		RdtMath::Spring(Swing, SwingSpeed, 0.0, 12.7, 1.5, Dt);
		SwingSpeed = FMath::Clamp(SwingSpeed - Kick * Dt * 0.055 * (FMath::Abs(Kick) > 700.0 ? 1.0 : 0.35), -26.0, 26.0);
	}

	void Roll(double Dt)
	{
		using namespace RdtSpring;
		const bool bWasTaut = IsChainTaut();
		const bool bLifting = !bPinned && X > HookFrom;
		// Papan angkat menarik balik lewat katrolnya, dan rantai pintu air menarik ke kanan.
		const double Chain = bWasTaut ? 60.0 + 1.6 * (ChainPull - X) : 0.0;
		const double Pull = Push * Lean - (bLifting ? 88.0 : 0.0) + Chain;
		const double Was = V;
		V += (Pull - V * (FMath::Abs(Lean) < 0.04 && !bLifting && !bWasTaut ? Brake : Drag)) * Dt;
		const double Before = X;
		X += V * Dt;
		if (!bChained && Tears >= RootHits && X >= ChainX)
		{
			bChained = true;
			Tell(ESpringEvent::Chained);
		}
		if (!bHooked && X > HookFrom)
		{
			bHooked = true;
			Tell(ESpringEvent::Hooked);
		}
		const double Most = GetLimit();
		if (X > Most)
		{
			X = Most;
			if (bPinned && Tears < RootHits && Before < Most && V > 60.0)
			{
				// Menabrak akar: putus selembar kalau cukup cepat dan sedang ditarik kencang, kalau tidak ya mantul.
				bRamWhole = V < RamSpeed || Tension < Taut;
				RamAge = 0.0;
				Tears += bRamWhole ? 0 : 1;
				Tell(bRamWhole ? ESpringEvent::RootHolds : Tears >= RootHits ? ESpringEvent::RootGone : ESpringEvent::RootTears);
				Tension = bRamWhole ? Tension * 0.6 : 0.0;
				V = bRamWhole ? -0.75 * V : Tears >= RootHits ? 60.0 : -0.55 * V;
			}
			else
			{
				V = FMath::Min(0.0, -0.2 * V);
			}
		}
		// Yang sudah dilewati bersama tidak perlu diulang: rumahnya tertahan pasak dan akar yang putus.
		const double Least = Tears >= RootHits ? RootX + 60.0 : bPinned ? HookTo : RideDock;
		if (X < Least)
		{
			X = Least;
			V = FMath::Max(0.0, V);
		}
		if (!bWasTaut && IsChainTaut())
		{
			Tell(ESpringEvent::ChainTaut);
		}
		Rock(Dt, Was);
	}

	void Sail(double Dt, const FSpringInput& Now)
	{
		using namespace RdtSpring;
		AfloatTime += Dt;
		GrazeAge += Dt;
		// Satu orang hanya bisa memiringkannya. Baru bergeser kalau keduanya berat ke sisi yang sama, dan berhenti begitu salah satu pergi.
		SlamAge += Dt;
		SwellTime = Now.bDamarDown ? SwellTime + Dt : 0.0;
		TipTime = Now.bDamarDown && !Now.bKiranaDown && FMath::Abs(GetSwell() + Lean) > TipMost ? TipTime + Dt : FMath::Max(0.0, TipTime - 2.0 * Dt);
		if (TipTime > TipLong)
		{
			TipTime = 0.0;
			Tell(ESpringEvent::Topple);
		}
		const double His = Now.bOnRaft && !Now.bDamarDown ? FMath::Clamp((Now.Damar.X - ShaftX - RaftX) / 50.0, -1.0, 1.0) : 0.0;
		Heave = His + Lean;
		const double Over = FMath::Max(0.0, FMath::Abs(Heave) - HeaveNeed) / (2.0 - HeaveNeed);
		SoloTime = Over <= 0.0 && FMath::Max(FMath::Abs(His), FMath::Abs(Lean)) > 0.8 ? SoloTime + Dt : 0.0;
		RaftV += (HeavePush * FMath::Sign(Heave) * Over - (Over > 0.0 ? 1.2 : 2.6) * RaftV) * Dt;
		const double Was = RaftX;
		RaftX += RaftV * Dt;
		double Low = RaftHalf - ShaftHalf, High = ShaftHalf - RaftHalf;
		if (Level < RaftFree)
		{
			Low = RaftLeft;
			High = RaftRight;
		}
		for (int32 Index = 0; Index < Beams; ++Index)
		{
			// Selama badannya sejajar balok, rakitnya tidak bisa kembali ke bawah balok itu.
			const FBeam& Beam = BeamSpots[Index];
			if (Level > Beam.Z - HeadRoom && Level < Beam.Z + BeamPast)
			{
				Low = Beam.Side < 0 ? FMath::Max(Low, Beam.Tip + RaftHalf) : Low;
				High = Beam.Side > 0 ? FMath::Min(High, Beam.Tip - RaftHalf) : High;
			}
		}
		if (RaftX < Low || RaftX > High)
		{
			RaftX = FMath::Clamp(RaftX, FMath::Min(Low, FMath::Max(Was, High)), FMath::Max(High, FMath::Min(Was, Low)));
			if (FMath::Abs(RaftV) > 45.0 && GrazeAge > 0.5)
			{
				GrazeAge = 0.0;
				Tell(ESpringEvent::Scrape);
				if (FMath::Abs(RaftV) > SlamSpeed && SlamAge > 3.0)
				{
					SlamAge = 0.0;
					if (++Slams > 1 && !Now.bHold && !Now.bKiranaDown)
					{
						Tell(ESpringEvent::Slam);
					}
				}
			}
			RaftV *= -0.3;
		}
		// Airnya menunggu kalau Damar sedang tidak di rakit, atau sedang pingsan di atasnya.
		if (AfloatTime < 1.6 || !Now.bOnRaft || Now.bDamarDown)
		{
			return;
		}
		const double Before = Level;
		Level += RiseSpeed * FMath::SmoothStep(1.6, 3.2, AfloatTime) * Dt;
		const int32 Block = GetBlock(Before);
		if (Block >= 0)
		{
			Level = BeamSpots[Block].Z - HeadRoom;
			if (Stuck != Block)
			{
				// Baloknya tidak pernah menyerah sendiri: rakitnya harus digeser berdua.
				Stuck = Block;
				StuckTime = 0.0;
				Tell(ESpringEvent::Scrape);
			}
			// Airnya terus naik di badan Damar. Kalau Kirana sedang pingsan, waktunya dua kali lebih longgar.
			StuckTime += Now.bKiranaDown ? 0.5 * Dt : Dt;
			if (StuckTime > GetPatience(Block))
			{
				// Rakitnya melorot sedikit dari bawah balok, jadi Damar tidak terjepit lagi waktu bangun.
				StuckTime = 0.0;
				Stuck = -1;
				Level -= 24.0;
				Tell(ESpringEvent::Squeeze);
			}
		}
		else
		{
			Stuck = -1;
			StuckTime = 0.0;
		}
		// Sebelum rambut Damar menyentuh bibir sumur dari bawah.
		if (Level > ShaftTop - 186.0)
		{
			bDone = true;
			Tell(ESpringEvent::Out);
		}
	}

	/** Balok yang menahan rakit saat airnya naik dari Before ke Level. Kepala Damar yang lebih dulu sampai. */
	int32 GetBlock(double Before) const
	{
		for (int32 Index = 0; Index < RdtSpring::Beams; ++Index)
		{
			const double Stop = RdtSpring::BeamSpots[Index].Z - RdtSpring::HeadRoom;
			if (Before <= Stop + 0.01 && Level > Stop && IsUnder(RdtSpring::BeamSpots[Index]))
			{
				return Index;
			}
		}
		return -1;
	}

public:
	/** Balok berikutnya di atas rakit, -1 kalau tinggal langit. Yang berpasangan disebut yang pertama. */
	int32 NextBeam() const
	{
		for (int32 Index = 0; Index < RdtSpring::Beams; ++Index)
		{
			if (Level < RdtSpring::BeamSpots[Index].Z + RdtSpring::BeamPast)
			{
				return Index;
			}
		}
		return -1;
	}

	/** Tempat rakit yang aman untuk melewati balok berikutnya, dari kiri ke kanan. */
	/** Untuk penguji: ke sisi mana keduanya harus berdiri sekarang, -1, 0, atau 1. */
	double GetWay() const
	{
		const FVector2D Safe = GetSafe();
		const double Off = (Safe.X + Safe.Y) * 0.5 - RaftX - 0.42 * RaftV;
		return FMath::Abs(Off) < 9.0 ? 0.0 : FMath::Sign(Off);
	}

	FVector2D GetSafe() const
	{
		FVector2D Safe(RdtSpring::RaftHalf - RdtSpring::ShaftHalf, RdtSpring::ShaftHalf - RdtSpring::RaftHalf);
		const int32 Next = NextBeam();
		for (int32 Index = 0; Next >= 0 && Index < RdtSpring::Beams; ++Index)
		{
			const RdtSpring::FBeam& Beam = RdtSpring::BeamSpots[Index];
			if (Beam.Z == RdtSpring::BeamSpots[Next].Z)
			{
				(Beam.Side < 0 ? Safe.X : Safe.Y) = Beam.Tip - Beam.Side * RdtSpring::RaftHalf;
			}
		}
		return Safe;
	}
};
