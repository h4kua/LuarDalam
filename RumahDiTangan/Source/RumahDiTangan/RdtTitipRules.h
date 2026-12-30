#pragma once

#include "CoreMinimal.h"

/**
 * Bagian Titipan Tetangga: tiga barang pinjaman dikembalikan sebelum rumahnya mau pergi.
 * Letaknya dalam cm dunia Luar, kecuali yang ditulis "ruang": cm ruangan Kirana. Samakan dengan TITIP_* di Tools/denah.py.
 */
namespace RdtTitip
{
	/** Pintu pagar barat ke jalan kampung. */
	inline const FVector Gate(-900.0, 0.0, 0.0);
	inline constexpr double GateHalf = 105.0;
	/** Rumahnya mengerem di sini: Damar tidak bisa lebih dekat ke gerbang bukit. */
	inline constexpr double Leash = 2235.0;

	/** Jalan yang boleh dilewati di luar pagar: kapsul dari A ke B. Pagar bambunya mengikuti garis luar gabungannya. */
	struct FLane
	{
		FVector2D A, B;
		double R;
	};
	inline const FLane Lanes[] = {
		{{-860.0, 0.0}, {-1110.0, 5.0}, 60.0},
		{{-1110.0, 5.0}, {-1270.0, 15.0}, 75.0},
		{{-1270.0, 15.0}, {-1700.0, 112.0}, 115.0},
		// Ke warung Bu Minah.
		{{-1060.0, 10.0}, {-1060.0, 690.0}, 85.0},
		{{-1060.0, 690.0}, {-925.0, 825.0}, 75.0},
		{{-925.0, 825.0}, {-655.0, 880.0}, 52.0},
		// Ke sawah.
		{{-1310.0, 20.0}, {-1310.0, -720.0}, 85.0},
		{{-1310.0, -720.0}, {-1890.0, -800.0}, 70.0},
		{{-1890.0, -800.0}, {-1920.0, -985.0}, 70.0},
		// Depan pos ronda.
		{{-1470.0, 50.0}, {-1475.0, -50.0}, 70.0},
		// Pematang.
		{{-1920.0, -1010.0}, {-1740.0, -1010.0}, 50.0},
		{{-1680.0, -1010.0}, {-330.0, -1010.0}, 130.0},
		{{-400.0, -1010.0}, {-40.0, -1010.0}, 50.0}};

	/** Titik terdekat yang boleh diinjak. Benar kalau titiknya sudah boleh. */
	inline bool OnLane(const FVector2D& Spot, FVector2D& OutNear)
	{
		double Best = 1.0e9;
		for (const FLane& Lane : Lanes)
		{
			const FVector2D Way = Lane.B - Lane.A;
			const double T = FMath::Clamp(FVector2D::DotProduct(Spot - Lane.A, Way) / FMath::Max(1.0, Way.SizeSquared()), 0.0, 1.0);
			const FVector2D Middle = Lane.A + Way * T, Off = Spot - Middle;
			const double Over = Off.Size() - Lane.R;
			if (Over <= 0.0)
			{
				OutNear = Spot;
				return true;
			}
			if (Over < Best)
			{
				Best = Over;
				OutNear = Middle + Off.GetSafeNormal() * Lane.R;
			}
		}
		return false;
	}
	/** Di luar pagar barat dan utara. Di dalam halaman, yang menahan tetap pagarnya. */
	inline bool IsOutside(const FVector2D& Spot) { return Spot.X < -866.0 || (Spot.X < 0.0 && Spot.Y > 772.0); }

	/** Pematang sawah: petak tanah yang boleh dipijak, dari barat ke timur. */
	struct FBank
	{
		double X0, X1, Top;
	};
	inline constexpr int32 Banks = 5;
	inline constexpr FBank BankSpots[Banks] = {{-2000.0, -1800.0, 165.0}, {-1620.0, -1450.0, 150.0}, {-1270.0, -1100.0, 125.0}, {-760.0, -540.0, 100.0}, {-200.0, 20.0, 90.0}};
	inline constexpr double BankY = -1010.0, BankHalf = 55.0;
	/** Lumpur sawah di antaranya. */
	inline constexpr FBank Mud[] = {{-1800.0, -1535.0, 100.0}, {-1535.0, -1185.0, 70.0}, {-1185.0, -650.0, 45.0}, {-650.0, -100.0, 35.0}};
	inline constexpr double MudNear = -830.0, MudFar = -1190.0;
	/** Permukaan lumpur di titik ini, kosong di luar sawah. */
	inline TOptional<double> MudAt(const FVector& Spot)
	{
		if (Spot.Y < MudFar || Spot.Y > MudNear)
		{
			return {};
		}
		for (const FBank& Cell : Mud)
		{
			if (Spot.X >= Cell.X0 && Spot.X < Cell.X1)
			{
				return Cell.Top;
			}
		}
		return {};
	}
	/** Pematang di bawah titik ini, atau -1. */
	inline int32 BankAt(const FVector& Feet, double Slack = 24.0)
	{
		for (int32 Index = 0; Index < Banks; ++Index)
		{
			const FBank& One = BankSpots[Index];
			if (Feet.X > One.X0 - Slack && Feet.X < One.X1 + Slack && FMath::Abs(Feet.Y - BankY) < BankHalf + Slack && FMath::Abs(Feet.Z - One.Top) < 20.0)
			{
				return Index;
			}
		}
		return INDEX_NONE;
	}

	/** Tempat barangnya pulang: tengahnya, arah memanjangnya, setengah panjang, setengah lebar. */
	struct FHome
	{
		FVector At;
		FVector2D Way;
		double Long, Wide;
		/** Damar sebaiknya berdiri di sini, dan menghadap ke sini. */
		FVector2D Stand;
		double Yaw;
	};
	/** Bangku warung, lalu tikar di pos ronda. Tingginya diisi dari letak barangnya di level. */
	inline const FHome Homes[2] = {
		{FVector(-744.0, 960.0, 52.0), FVector2D(0.951, 0.309), 84.0, 34.0, FVector2D(-757.0, 822.0), 18.0},
		{FVector(-1556.0, -210.0, 119.6), FVector2D(-0.978, 0.208), 78.0, 52.0, FVector2D(-1462.0, -76.0), 168.0}};
	/** Sejauh ini dari tempat berdirinya, rumahnya sudah bisa disandarkan. */
	inline constexpr double LeanReach = 170.0;
	/** Selama disandarkan, miringnya berubah sekian derajat per detik dan tidak lebih dari ini. */
	inline constexpr double LeanSpeed = 15.0, LeanMost = 32.0;
	/** Jatuhnya boleh meleset sejauh ini dari bangkunya, karena pemiliknya ikut menggeser wadahnya. */
	inline constexpr double LeanLong = 36.0, LeanWide = 46.0;
	/** Ucup, di ujung timur pematang. */
	inline const FVector Ucup(-60.0, -1010.0, 90.0);
	/** Warung Bu Minah, dan tempat ia berdiri di balik mejanya. Samakan dengan TITIP_WARUNG di denah.py. */
	inline const FVector Warung(-803.0, 1141.6, 4.0);
	inline constexpr double WarungYaw = -72.0;
	inline const FVector Minah(-6.0, 15.0, 24.0);
	/** Pak Darto di samping pos ronda, di sebelah kaitnya. Tingginya dicari dari tanahnya. */
	inline const FVector Guard(-1650.0, -82.0, 40.0);
	/** Kait kosong di pos ronda: di sini kentongan kecilnya digantung. */
	inline const FVector Hook(-1597.5, -117.8, 178.0);
	/** Sesudah semuanya pulang, Damar berdiri di sini waktu kabutnya turun. */
	inline const FVector HillStand(2050.0, 0.0, 98.0);

	// ---- ruang Kirana ----
	/** Rak titipan di dinding kiri, tempat berdiri di depannya, dan tiap barangnya. */
	inline const FVector Rack(-580.0, 88.0, 62.0);
	inline const FVector RackStand(-516.0, 74.0, 0.0);
	inline const FVector Shelves[3] = {FVector(-577.0, 79.0, 62.0), FVector(-577.0, 88.0, 20.4), FVector(-587.0, 92.0, 112.0)};
	/** Papan jemuran berengsel di ambang jendela dapur. Barang meluncur dari From ke To. */
	inline const FVector Hinge(602.0, -38.0, 120.0);
	inline constexpr double PlankY = -38.0, PlankTop = 120.0, From = 566.0, To = 800.0;
	inline const FVector WindowStand(498.0, -38.0, 0.0);
	/** Tempat Kirana berdiri di ujung papan sambil memegang benang. */
	inline const FVector Perch(772.0, -38.0, 120.0);
	/** Lengkung ujung papan, cm ruang. */
	inline double LipAt(double X) { return X > 780.0 ? 0.35 * 10.0 * FMath::Square((X - 780.0) / 20.0) : 0.0; }
}

/** Tempat barang yang sedang dipulangkan. */
enum class ETitip : uint8 { Rack, Arms, Plank, Flying, Lost, Sky, Home };

/** Kejadian yang perlu dibunyikan, digambar, atau diceritakan. */
enum class ETitipEvent : uint8 { Taken, PlankOut, Placed, Slips, Topples, Leaves, Misses, Returns, Lands, KiteUp, Tugs, Weak, Boosts, Stalls, KiteHome };

struct FTitipInput
{
	/** Miring rumah, derajat. Positif = ujung papan turun. */
	double Tilt = 0.0;
	/** Kirana menahan barangnya. */
	bool bHold = false;
	/** Tinggi ujung papan dari permukaan sasarannya, cm Luar. */
	double Drop = 60.0;
	/** Perkiraan jatuhnya sekarang ada di sasaran. */
	bool bAim = false;
	/** Layangan: kemudi -1 sampai 1, sentakan benang, Damar baru melompat, dan Damar di udara. */
	double Steer = 0.0;
	bool bTug = false, bJumped = false, bAir = false;
	/** Sejauh mana Damar di pematang, 0 di barat sampai 1 di timur. */
	double Along = 0.0;
};

/** Hukum geraknya dihitung di ukuran Kirana: papan 2,3 meter dan gravitasi sungguhan. */
struct FTitipSim
{
	static constexpr int32 Things = 3;
	/** Rantang tinggi dan gampang oleng, kentongan bulat dan gampang menggelinding, layangan ditiup angin. */
	enum EThing : int32 { Rantang, Kentongan, Layangan };

	int32 Now = Rantang;
	ETitip Where = ETitip::Rack;
	/** Papan jemurannya sudah dijulurkan ke luar jendela. */
	bool bPlank = false;
	double PlankAge = 0.0;
	/** Pintu pagar kampung: sudah dibuka, dan seberapa lebar. */
	bool bGate = false;
	double GateOpen = 0.0;
	bool bDone = false;
	TArray<ETitipEvent> Events;

	/** Letak barang di papan, cm ruang, dan kecepatannya. */
	double X = RdtTitip::From, V = 0.0;
	/** Seberapa oleng, 0 sampai 1. */
	double Wobble = 0.0;
	double Roll = 0.0;
	/** Detik di keadaan ini. */
	double Age = 0.0;
	bool bHeld = false, bHit = false, bMoving = false;
	/** Damar di dalam lumpur sekian detik. Kurang dari nol berarti tidak. */
	double Mud = -1.0;
	int32 Misses = 0;
	/** Kecepatan lepas dari ujung papan di dunia Luar, dan lama terbangnya. */
	double ExitSpeed = 0.0, FlyLong = 0.45;

	static constexpr double Gravity = 981.0;
	/** Ujung papannya melengkung ke atas sedikit, seperti ujung perosotan. */
	static constexpr double Lip = 0.35;
	/** Miring yang mulai membuat rantang oleng. */
	static constexpr double Steep = 24.0;
	static constexpr double LostLong = 1.1, HomeLong = 0.4;

	/** Percepatan di papan untuk miring ini, dengan gesekan. Now diam = gesek diam. */
	double Pull(double Tilt, double Speed) const
	{
		const double Lean = FMath::DegreesToRadians(Tilt);
		if (Now == Kentongan)
		{
			// Silinder pejal yang menggelinding: dua pertiga tarikannya, hambatan gulingnya kecil.
			const double Drive = Gravity * 2.0 / 3.0 * FMath::Sin(Lean), Drag = 26.0;
			return FMath::Abs(Speed) < 1.0 && FMath::Abs(Drive) < Drag ? 0.0 : Drive - Drag * (FMath::Abs(Speed) < 1.0 ? FMath::Sign(Drive) : FMath::Sign(Speed));
		}
		const double Drive = Gravity * FMath::Sin(Lean), Grip = Gravity * FMath::Cos(Lean) * (FMath::Abs(Speed) < 1.0 ? 0.24 : 0.20);
		return FMath::Abs(Speed) < 1.0 && FMath::Abs(Drive) < Grip ? 0.0 : Drive - Grip * (FMath::Abs(Speed) < 1.0 ? FMath::Sign(Drive) : FMath::Sign(Speed));
	}

	/** Laju saat sampai di ujung papan kalau dilepas sekarang: v² = v0² + 2 a s. Nol kalau tidak akan sampai. */
	double GetExit(double Tilt) const
	{
		const double Speed = bHeld ? 0.0 : FMath::Max(0.0, V), Acc = Pull(Tilt, 100.0);
		const double Square = Speed * Speed + 2.0 * Acc * FMath::Max(0.0, RdtTitip::To - X);
		return Square > 0.0 && (Speed > 1.0 || Pull(Tilt, 0.0) > 0.0) ? FMath::Sqrt(Square) : 0.0;
	}
	/** Lama terbang dan jauhnya dari ujung papan, cm Luar. Begitu keluar rumah, lajunya ikut membesar bersama barangnya. */
	static double FlightTime(double Speed, double Drop)
	{
		const double Up = Lip * Speed;
		return FMath::Max(0.12, (Up + FMath::Sqrt(FMath::Max(0.0, Up * Up + 2.0 * Gravity * Drop))) / Gravity);
	}
	static double GetReach(double Speed, double Drop) { return Speed * FlightTime(Speed, Drop); }

	bool IsLoose() const { return Where == ETitip::Plank && bMoving; }
	/** Ukuran barang di dunia Luar, dari 1/20 sampai 1. */
	double GetGrow() const
	{
		if (Where == ETitip::Home)
		{
			// Mengembang sedikit kelebihan, lalu pas.
			const double T = FMath::Min(1.0, Age / HomeLong);
			return FMath::Lerp(0.16, 1.0, FMath::Clamp(1.0 + 2.7 * FMath::Cube(T - 1.0) + 1.7 * FMath::Square(T - 1.0), 0.0, 1.2));
		}
		return Where == ETitip::Flying && bHit ? FMath::Lerp(0.05, 0.16, FMath::Clamp(Age / FlyLong, 0.0, 1.0)) : 0.05;
	}

	void Go(ETitip Next)
	{
		Where = Next;
		Age = 0.0;
	}
	bool Take()
	{
		if (Where != ETitip::Rack || bDone)
		{
			return false;
		}
		Go(ETitip::Arms);
		Events.Add(ETitipEvent::Taken);
		return true;
	}
	/** Menjulurkan papan jemuran ke luar jendela. */
	bool PushPlank()
	{
		if (bPlank)
		{
			return false;
		}
		bPlank = true;
		PlankAge = 0.0;
		Events.Add(ETitipEvent::PlankOut);
		return true;
	}
	/** Menaruh barang di papan. Layangan langsung diterbangkan dari ujungnya. */
	bool Put()
	{
		if (Where != ETitip::Arms || !bPlank)
		{
			return false;
		}
		X = RdtTitip::From;
		V = Wobble = 0.0;
		bMoving = false;
		if (Now == Layangan)
		{
			Go(ETitip::Sky);
			S = SV = Power = 0.0;
			Stall = 0.0;
			Events.Add(ETitipEvent::KiteUp);
			return true;
		}
		Go(ETitip::Plank);
		Events.Add(ETitipEvent::Placed);
		return true;
	}
	/** Barang berikutnya, sesudah adegannya selesai. */
	void Next()
	{
		if (Where != ETitip::Home)
		{
			return;
		}
		if (++Now >= Things)
		{
			Now = Layangan;
			bDone = true;
			return;
		}
		Go(ETitip::Rack);
	}
	/** Seolah semuanya sudah dipulangkan. */
	void Finish()
	{
		Now = Layangan;
		Where = ETitip::Home;
		Age = 100.0;
		bPlank = true;
		PlankAge = 100.0;
		Grow = 1.0;
		bDone = true;
	}
	/** Layangannya sampai di tangan Ucup. */
	void GiveKite()
	{
		if (Where == ETitip::Sky)
		{
			Go(ETitip::Home);
			Events.Add(ETitipEvent::KiteHome);
		}
	}

	// ---- layangan ----
	/** Simpangan dari arah angin, derajat, dan kecepatannya. */
	double S = 0.0, SV = 0.0;
	/** Tegangnya benang, 0 sampai 1. Sentakan hanya kuat kalau benangnya tegang. */
	double Power = 0.0;
	/** Menukik selama sekian detik lagi. */
	double Stall = 0.0;
	double TugAge = 100.0, JumpAge = 100.0;
	/** Besarnya layangan, 0.05 sampai 1: makin dekat pemiliknya makin besar. */
	double Grow = 0.05;
	static constexpr double Good = 18.0, Edge = 42.0, Enough = 0.6;
	/** Sentakan boleh sedikit mendahului lompatan, dan boleh sedikit terlambat. */
	static constexpr double Early = 0.45, Late = 0.60;
	/** Tarikan ke atas untuk Damar, dan ringannya selama ditarik. */
	static constexpr double BoostUp = 360.0, BoostWeight = 0.7;

	double Gust() const { return FMath::Sin(SkyTime * 0.9) + 0.6 * FMath::Sin(SkyTime * 2.13 + 1.3) + 0.35 * FMath::Sin(SkyTime * 3.7 + 0.4); }
	/** Angin bertiup ke arah ini di dunia Luar, sama dengan RdtLife. */
	static constexpr double WindYaw = 56.5;
	double GetRise() const { return 42.0 - 0.25 * FMath::Abs(S) - (Stall > 0.0 ? 30.0 * FMath::Sin(UE_DOUBLE_PI * FMath::Clamp(Stall / 1.5, 0.0, 1.0)) : 0.0); }

	void Advance(double Dt, const FTitipInput& Input)
	{
		Age += Dt;
		PlankAge += Dt;
		GateOpen = FMath::Clamp(GateOpen + (bGate ? Dt / 1.1 : -Dt / 0.9), 0.0, 1.0);
		switch (Where)
		{
		case ETitip::Plank:
			Slide(Dt, Input);
			break;
		case ETitip::Flying:
			if (Age >= FlyLong)
			{
				Go(bHit ? ETitip::Home : ETitip::Lost);
				Misses += bHit ? 0 : 1;
				Events.Add(bHit ? ETitipEvent::Lands : ETitipEvent::Misses);
			}
			break;
		case ETitip::Lost:
			if (Age >= LostLong)
			{
				// Belum sampai ke pemiliknya, jadi rumahnya menariknya pulang.
				Go(ETitip::Plank);
				X = RdtTitip::From;
				V = Wobble = 0.0;
				bMoving = false;
				Events.Add(ETitipEvent::Returns);
			}
			break;
		case ETitip::Sky:
			Fly(Dt, Input);
			break;
		default:
			break;
		}
	}

private:
	double SkyTime = 0.0;

	void Slide(double Dt, const FTitipInput& Input)
	{
		// Baru ditaruh: tangannya masih di barangnya sebentar.
		bHeld = Input.bHold || Age < 0.45;
		const bool bWas = bMoving;
		if (bHeld)
		{
			V = 0.0;
			bMoving = false;
			Wobble = FMath::Max(0.0, Wobble - 1.6 * Dt);
		}
		else
		{
			const double Before = V;
			V += Pull(Input.Tilt, V) * Dt;
			if (Before * V < 0.0)
			{
				V = 0.0;
			}
			X += V * Dt;
			if (X < RdtTitip::From)
			{
				X = RdtTitip::From;
				V = 0.0;
			}
			bMoving = FMath::Abs(V) > 1.0;
			if (Now == Rantang)
			{
				Wobble = FMath::Max(0.0, Wobble + (Input.Tilt > Steep ? (Input.Tilt - Steep) / 11.0 * 1.5 : -0.7) * Dt);
			}
			Roll += V * Dt;
		}
		if (bMoving && !bWas)
		{
			Events.Add(ETitipEvent::Slips);
		}
		if (Wobble >= 1.0)
		{
			// Hampir tumpah: Kirana menangkapnya, dan mulai lagi dari ambang jendela.
			Wobble = 0.0;
			X = RdtTitip::From;
			V = 0.0;
			bMoving = false;
			Age = -0.35;
			Events.Add(ETitipEvent::Topples);
			return;
		}
		if (X >= RdtTitip::To)
		{
			ExitSpeed = FMath::Max(V, 30.0);
			FlyLong = FlightTime(ExitSpeed, Input.Drop);
			bHit = Input.bAim;
			bMoving = false;
			Go(ETitip::Flying);
			Events.Add(ETitipEvent::Leaves);
		}
	}

	void Fly(double Dt, const FTitipInput& Input)
	{
		SkyTime += Dt;
		TugAge += Dt;
		JumpAge += Dt;
		Grow = FMath::Max(Grow, FMath::Lerp(0.05, 1.0, FMath::Clamp(Input.Along, 0.0, 1.0)));
		if (Stall > 0.0)
		{
			// Menukik, lalu angin membawanya kembali ke tengah.
			Stall = FMath::Max(0.0, Stall - Dt);
			SV = 0.0;
			S *= FMath::Exp(-2.2 * Dt);
			Power = 0.0;
			return;
		}
		SV += (130.0 * FMath::Clamp(Input.Steer, -1.0, 1.0) + 24.0 * Gust() + 0.9 * S - 2.0 * SV) * Dt;
		S += SV * Dt;
		if (FMath::Abs(S) > Edge)
		{
			Stall = 1.5;
			Events.Add(ETitipEvent::Stalls);
			return;
		}
		Power = FMath::Clamp(Power + (FMath::Abs(S) < Good ? Dt / 1.5 : -Dt / 2.2), 0.0, 1.0);
		if (Input.bJumped)
		{
			JumpAge = 0.0;
		}
		if (Input.bTug)
		{
			if (Power < Enough)
			{
				Events.Add(ETitipEvent::Weak);
			}
			else
			{
				TugAge = 0.0;
				Power = 0.25;
				Events.Add(ETitipEvent::Tugs);
			}
		}
		if (TugAge < Early && JumpAge < Late && Input.bAir)
		{
			TugAge = JumpAge = 100.0;
			Events.Add(ETitipEvent::Boosts);
		}
	}
};
