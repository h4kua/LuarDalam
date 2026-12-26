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
		{FVector2D(-60.0, 70.0), FVector2D(200.0, 170.0), 60.0}, {FVector2D(350.0, 60.0), FVector2D(62.0, 66.0), 66.0}, {FVector2D(632.0, 150.0), FVector2D(60.0, 62.0), 60.0}, {FVector2D(925.0, 55.0), FVector2D(64.0, 64.0), 70.0},
		{FVector2D(1290.0, 80.0), FVector2D(140.0, 160.0), 60.0}, {FVector2D(1800.0, 85.0), FVector2D(228.0, 165.0), 230.0}, {FVector2D(2080.0, 95.0), FVector2D(52.0, 130.0), 160.0}, {FVector2D(2175.0, 90.0), FVector2D(50.0, 130.0), 105.0},
		{FVector2D(2385.0, 85.0), FVector2D(165.0, 165.0), 60.0}, {FVector2D(2925.0, 80.0), FVector2D(125.0, 160.0), 60.0}};

	/** Rel kerekan Kakek dan lantai rumah yang menggantung di situ. */
	constexpr double RailY = -135.0, RailZ = 335.0, HouseZ = 258.0;
	constexpr double RailFrom = -40.0, RailTo = 2700.0;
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
	constexpr double ShaftX = 2750.0, ShaftHalf = 292.0, ShaftTop = 1500.0;
	/** Balok penahan sumur: tinggi, sisi dindingnya, dan ujungnya terhadap tengah sumur. */
	struct FBeam
	{
		double Z;
		int32 Side;
		double Tip;
	};
	constexpr int32 Beams = 5;
	/** Jarak dari permukaan air sampai ke atas rambut Damar di rakit, dan dari permukaan air sampai rakitnya lewat seluruhnya. */
	constexpr double HeadRoom = 235.0, BeamPast = 52.0;
	/** Kiri, kanan, lalu dua balok yang menyisakan celah di tengah, dan terakhir kiri lagi. Jaraknya cukup untuk menyeberang. */
	inline const FBeam BeamSpots[Beams] = {{430.0, -1, 20.0}, {748.0, 1, -20.0}, {1062.0, -1, -128.0}, {1062.0, 1, 128.0}, {1372.0, -1, 34.0}};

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
	/** Damar menekan tombolnya sekali di depan akar, atau di depan roda pintu air. */
	bool bPull = false, bTurn = false, bPin = false;
	/** Kirana menyentak saklar lampu. */
	bool bFlash = false;
};

enum class ESpringEvent : uint8
{
	/** Kelelawarnya menyeret Damar kembali ke batu sebelumnya. */
	Swarm,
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
	Out
};

/** Aturan bagian Mata Air Kakek. Tidak menyentuh dunia, jadi bisa diuji sendiri. */
struct FSpringSim
{
	/** Miring paling besar karena berat Kirana, derajat. Di bawah batas geser, jadi ia sendiri tidak meluncur. */
	static constexpr double MostTilt = 7.5;
	/** Dorongan lori saat Kirana di ujung ruangan, dan gesekannya. Kecepatan paling tingginya sekitar 235 cm per detik. */
	static constexpr double Push = 210.0, Drag = 0.9, Brake = 4.2;
	/** Cahaya dari jendela rumah: sejauh ini kelelawarnya tidak berani mendekat, dan sejauh ini saat lampunya disentak. */
	static constexpr double Glow = 300.0, FlashGlow = 760.0, FlashLong = 1.6, FlashGap = 5.0;
	static constexpr double FearLong = 1.1;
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

	double X = 0.0, V = 0.0, Lean = 0.0;
	/** Ayunan rumah di talinya, derajat: tertinggal saat lorinya melaju, terlempar ke depan saat menabrak. */
	double Swing = 0.0, SwingSpeed = 0.0;
	double Fear = 0.0, FlashLeft = 0.0, FlashWait = 0.0;
	/** Sudah sekian detik sejak diseret kelelawar. */
	double SwarmAge = 100.0;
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
	double GetTilt() const { return bAfloat ? 3.4 * Lean + 1.8 * (Heave - Lean) + 0.7 * FMath::Sin(AfloatTime * 1.7) + 0.012 * RaftV : FMath::Clamp(MostTilt * Lean + Swing, -7.9, 7.9); }
	double GetReach() const { return FlashLeft > 0.0 ? FlashGlow : Glow; }

	/** Sedang di atas rakit di sumur. bAfloat sendiri tetap benar sesudah mereka keluar, supaya guanya tidak kembali ke keadaan awal. */
	bool IsSailing() const { return bInside && bAfloat; }

	/** Bagian gua yang ditinggali kelelawar. */
	static bool IsBatty(double At) { return At > 200.0 && At < 1110.0; }

	/** Rumahnya baru boleh lewat kalau penghalangnya sudah dibereskan. */
	double GetLimit() const { return !bPinned ? RdtSpring::HookTo : Tears < RootHits ? RdtSpring::RootX - 60.0 : RdtSpring::RailTo; }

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
		FlashLeft = FMath::Max(0.0, FlashLeft - Dt);
		FlashWait = FMath::Max(0.0, FlashWait - Dt);
		if (Now.bFlash && FlashWait <= 0.0)
		{
			FlashLeft = FlashLong;
			FlashWait = FlashGap;
		}
		if (bAfloat)
		{
			Sail(Dt, Now);
			return;
		}
		Roll(Dt);
		Scare(Dt, Now);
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
		bOpen = bPinned = bChained = bGateOpen = bAfloat = bDone = true;
		bInside = false;
		Tears = RootHits;
		GateTurn = 1.0;
		OpenTime = 100.0;
	}

private:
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
		if (X < RailFrom)
		{
			X = RailFrom;
			V = FMath::Max(0.0, -0.2 * V);
		}
		// Yang sudah dilewati bersama tidak perlu diulang: rumahnya tertahan pasak dan akar yang putus.
		const double Least = Tears >= RootHits ? RootX + 60.0 : bPinned ? HookTo : RailFrom;
		if (X < Least)
		{
			X = Least;
			V = FMath::Max(0.0, V);
		}
		if (!bWasTaut && IsChainTaut())
		{
			Tell(ESpringEvent::ChainTaut);
		}
		// Bandul: titik gantungnya dipercepat, badan rumahnya tertinggal.
		const double Kick = FMath::Clamp((V - Was) / FMath::Max(Dt, 1.0e-4), -4000.0, 4000.0);
		RdtMath::Spring(Swing, SwingSpeed, 0.0, 12.7, 1.5, Dt);
		SwingSpeed = FMath::Clamp(SwingSpeed - Kick * Dt * 0.055 * (FMath::Abs(Kick) > 700.0 ? 1.0 : 0.35), -26.0, 26.0);
	}

	void Scare(double Dt, const FSpringInput& Now)
	{
		const bool bDark = IsBatty(Now.Damar.X) && FMath::Abs(Now.Damar.X - X) > GetReach() && SwarmAge > 2.0;
		Fear = FMath::Clamp(Fear + (bDark ? 1.0 / FearLong : -2.2) * Dt, 0.0, 1.0);
		if (Fear >= 1.0 && Now.bGround)
		{
			Fear = 0.0;
			SwarmAge = 0.0;
			Tell(ESpringEvent::Swarm);
		}
	}

	void Sail(double Dt, const FSpringInput& Now)
	{
		using namespace RdtSpring;
		AfloatTime += Dt;
		GrazeAge += Dt;
		// Satu orang hanya bisa memiringkannya. Baru bergeser kalau keduanya berat ke sisi yang sama, dan berhenti begitu salah satu pergi.
		const double His = Now.bOnRaft ? FMath::Clamp((Now.Damar.X - ShaftX - RaftX) / 50.0, -1.0, 1.0) : 0.0;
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
			}
			RaftV *= -0.3;
		}
		// Airnya menunggu kalau Damar sedang tidak di rakit.
		if (AfloatTime < 1.6 || !Now.bOnRaft)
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
				// Baloknya tidak pernah menyerah sendiri: airnya menunggu sampai rakitnya digeser berdua.
				Stuck = Block;
				Tell(ESpringEvent::Scrape);
			}
		}
		else
		{
			Stuck = -1;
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
