#pragma once

#include "CoreMinimal.h"
#include "RdtMath.h"

/** Gaya di depan kamera. */
enum class EPose : uint8
{
	Peace,
	Rangkul,
	Lompat,
	Ngambek,
	Heboh,
	Keren,
	Count
};

/** Empat ronde, empat gambar di stripnya. */
enum class ERound : uint8
{
	/** Keduanya bergaya sama. */
	Same,
	/** Tiap orang diminta gaya yang berbeda. */
	Own,
	/** Tukar: menirukan gaya pasangannya di gambar sebelumnya. */
	Swap,
	/** Melompat bersamaan. */
	Jump,
	Count
};

/**
 * Aturan main foto bareng. Tidak menyentuh dunia, jadi bisa diuji sendiri.
 *   Jemput: Kirana berjalan di pinggir rumah dan melompat, Damar menggeser telapak tangannya untuk menangkap.
 *   Kompak: empat ronde bergaya. Tiap ronde yang kompak membuat Kirana lebih besar di fotonya, sampai sama besar dengan kakaknya.
 */
struct FPhotoSim
{
	enum class EPhase : uint8 { Catch, Rounds, Done };
	EPhase Phase = EPhase::Catch;

	// ---- Jemput. Semua cm, positif ke kanan di layar.
	static constexpr double LedgeHalf = 25.0, HandHalf = 27.0, Near = 6.5, DropLong = 0.62;
	/** Kirana di pinggir rumah, dan telapak tangan Damar. Mulainya di ujung yang berlawanan. */
	double Ledge = 17.0, LedgeSpeed = 0.0, Hand = -20.0, HandSpeed = 0.0;
	/** Detik sejak melompat, atau -1 selama masih berdiri di pinggir. */
	double Drop = -1.0;
	double DropX = 0.0;
	/** Detik sejak tertangkap atau meleset. */
	double Since = 0.0;
	int32 Misses = 0;
	bool bCaught = false, bMissed = false;
	double Clock = 0.0;

	// ---- Kompak.
	static constexpr int32 Rounds = int32(ERound::Count);
	/** Lama tiap ronde, detik. Makin lama makin cepat. Tiga detik terakhir dihitung mundur. */
	static constexpr double RoundLong[Rounds] = {6.4, 5.8, 5.6, 5.2};
	/** Beda waktu menekan lompat yang masih dianggap bareng. */
	static constexpr double Together = 0.34;
	int32 Round = 0;
	double RoundTime = 0.0;
	EPose Poses[2] = {EPose::Peace, EPose::Keren};
	EPose Wanted[2] = {EPose::Peace, EPose::Peace};
	/** Gaya di gambar sebelumnya, untuk ronde tukar. */
	EPose Last[2] = {EPose::Peace, EPose::Peace};
	double Hops[2] = {-1.0, -1.0};
	bool bMatched[Rounds] = {};
	int32 Score = 0;
	/** Gambarnya baru boleh diambil sekali tiap ronde. */
	bool bSnap = false;
	FRandomStream Dice;

	explicit FPhotoSim(int32 Seed = 1) : Dice(Seed) {}

	void Steer(double HandWay, double WalkWay, double Dt)
	{
		Clock += Dt;
		if (Phase != EPhase::Catch)
		{
			return;
		}
		// Lengan yang terentang tidak bisa diam betul: telapaknya hanyut pelan kalau tidak ditahan.
		HandSpeed = RdtMath::Ease(HandSpeed, HandWay * 46.0 + (HandWay == 0.0 ? 9.0 * FMath::Sin(Clock * 1.7) : 0.0), Dt, 7.0);
		Hand = FMath::Clamp(Hand + HandSpeed * Dt, -HandHalf, HandHalf);
		LedgeSpeed = Drop < 0.0 ? RdtMath::Ease(LedgeSpeed, WalkWay * 34.0, Dt, 10.0) : LedgeSpeed;
		if (Drop < 0.0)
		{
			Ledge = FMath::Clamp(Ledge + LedgeSpeed * Dt, -LedgeHalf, LedgeHalf);
			return;
		}
		Drop += Dt;
		if (!bCaught && !bMissed && Drop >= DropLong)
		{
			bCaught = FMath::Abs(DropX - Hand) < Near;
			bMissed = !bCaught;
			Misses += bMissed;
			Since = 0.0;
		}
		else if (bCaught || bMissed)
		{
			Since += Dt;
			if (bCaught && Since > 1.1)
			{
				Begin(0);
			}
			else if (bMissed && Since > 1.3)
			{
				// Naik lagi ke pinggir rumah, dari ujung yang lain.
				Ledge = Ledge > 0.0 ? -17.0 : 17.0;
				LedgeSpeed = 0.0;
				Drop = -1.0;
				bMissed = false;
			}
		}
	}

	/** Benar kalau tekanannya berarti sesuatu. */
	bool Hop(int32 Who)
	{
		if (Phase == EPhase::Catch && Who == 1 && Drop < 0.0)
		{
			Drop = 0.0;
			// Yang melompat sambil berjalan terbawa sedikit ke depan.
			DropX = FMath::Clamp(Ledge + LedgeSpeed * 0.28, -HandHalf, HandHalf);
			return true;
		}
		if (Phase == EPhase::Rounds && ERound(Round) == ERound::Jump && Hops[Who] < 0.0 && GetLeft() < 2.1)
		{
			Hops[Who] = RoundTime;
			return true;
		}
		return false;
	}

	void Turn(int32 Who, int32 Step)
	{
		constexpr int32 Total = int32(EPose::Count);
		Poses[Who] = EPose((int32(Poses[Who]) + Step + Total) % Total);
	}

	/** Lompatan dipilih lewat tombol lompat, jadi gaya Lompat tidak pernah diminta di ronde lain. */
	EPose Pick(EPose Not, EPose Nor)
	{
		EPose Found;
		do
		{
			Found = EPose(Dice.RandRange(0, int32(EPose::Count) - 1));
		}
		while (Found == Not || Found == Nor || Found == EPose::Lompat);
		return Found;
	}

	void Begin(int32 Index)
	{
		Phase = EPhase::Rounds;
		Round = Index;
		RoundTime = 0.0;
		bSnap = false;
		Hops[0] = Hops[1] = -1.0;
		switch (ERound(Index))
		{
		case ERound::Same:
			// Bukan gaya yang sedang dipakai, supaya keduanya harus mencari.
			Wanted[0] = Wanted[1] = Pick(Poses[0], Poses[1]);
			break;
		case ERound::Own:
			Wanted[0] = Pick(Poses[0], Poses[0]);
			Wanted[1] = Pick(Poses[1], Wanted[0]);
			break;
		case ERound::Swap:
			Wanted[0] = Last[1];
			Wanted[1] = Last[0];
			break;
		default:
			Wanted[0] = Wanted[1] = EPose::Lompat;
			break;
		}
	}

	double GetLeft() const { return RoundLong[Round] - RoundTime; }
	/** Angka hitung mundur 3-2-1, atau 0. */
	int32 GetCount() const { return Phase == EPhase::Rounds && GetLeft() < 2.1 && !bSnap ? FMath::Clamp(FMath::CeilToInt32(GetLeft() / 0.7), 0, 3) : 0; }
	bool IsReady(int32 Who) const { return ERound(Round) == ERound::Jump ? Hops[Who] >= 0.0 : Poses[Who] == Wanted[Who]; }

	bool IsMatched() const
	{
		return ERound(Round) == ERound::Jump ? Hops[0] >= 0.0 && Hops[1] >= 0.0 && FMath::Abs(Hops[0] - Hops[1]) <= Together : IsReady(0) && IsReady(1);
	}

	/** Benar tepat saat gambarnya harus diambil. */
	bool Advance(double Dt)
	{
		if (Phase != EPhase::Rounds || bSnap)
		{
			return false;
		}
		RoundTime += Dt;
		// Dijepret saat keduanya di puncak lompatan, atau begitu waktunya habis.
		const double Second = FMath::Max(Hops[0], Hops[1]);
		const bool bBothUp = ERound(Round) == ERound::Jump && Hops[0] >= 0.0 && Hops[1] >= 0.0 && RoundTime > Second + 0.16;
		if (GetLeft() > 0.0 && !bBothUp)
		{
			return false;
		}
		bSnap = true;
		bMatched[Round] = IsMatched();
		Score += bMatched[Round];
		Last[0] = Poses[0];
		Last[1] = Poses[1];
		return true;
	}

	/** Gambarnya sudah jadi: ronde berikutnya, atau selesai. */
	void Follow()
	{
		if (Round + 1 < Rounds)
		{
			Begin(Round + 1);
		}
		else
		{
			Phase = EPhase::Done;
		}
	}

	/** Besar Kirana di foto. Nol kali kompak: semungil di telapak tangan. Tiga kali: sama besar. */
	double GetSize() const
	{
		constexpr double Sizes[] = {0.17, 0.5, 0.76, 1.0};
		return Sizes[FMath::Min(Score, 3)];
	}
};
