#pragma once

#include "CoreMinimal.h"
#include "RdtInput.h"

/**
 * Seberapa repot masing-masing pemain di satu bagian. Dipakai untuk menyamakan porsi Damar dan Kirana,
 * supaya tidak ada yang cuma menonton. Dicatat pemain otomatis ke log sebagai RDT_SIBUK.
 */
struct FRdtEffort
{
	struct FShare
	{
		/** Detik memegang kendali: berjalan, memiringkan, membidik. */
		double Busy = 0.0;
		/** Detik hanya menahan satu tombol, misalnya berpegangan. */
		double Holding = 0.0;
		/** Banyaknya tekanan: lompat dan pakai. */
		int32 Presses = 0;
		/** Berapa kali jatuh, tercebur, atau celaka. */
		int32 Falls = 0;
		double Idle = 0.0, LongestIdle = 0.0, IdleFrom = 0.0;
		/** Sisa waktu perhatian sesudah satu tekanan: mengaduk atau mengipas dengan ketukan juga pekerjaan. */
		double Attention = 0.0;
		bool bJumped = false, bUsed = false;
	};

	/** Satu ketukan menyita perhatian selama ini, detik. */
	static constexpr double TapLong = 0.5;
	double Time = 0.0;
	FShare Shares[2];

	void Note(int32 Who, const FRdtInput& Input, double Dt)
	{
		FShare& Share = Shares[Who];
		Time += Who == 0 ? Dt : 0.0;
		Share.Attention = Input.bJump || Input.bInteract ? TapLong : FMath::Max(0.0, Share.Attention - Dt);
		const bool bSteers = Input.Move.Size() > 0.2 || Input.Tilt.Size() > 0.2 || Input.Look.Size() > 0.05 || Share.Attention > 0.0;
		const bool bHolds = !bSteers && (Input.bGrip || Input.bHold || Input.bPeek);
		Share.Busy += bSteers ? Dt : 0.0;
		Share.Holding += bHolds ? Dt : 0.0;
		Share.Presses += (Input.bJump && !Share.bJumped) + (Input.bInteract && !Share.bUsed);
		Share.bJumped = Input.bJump;
		Share.bUsed = Input.bInteract;
		Share.Idle = bSteers || bHolds ? 0.0 : Share.Idle + Dt;
		if (Share.Idle > Share.LongestIdle)
		{
			Share.LongestIdle = Share.Idle;
			Share.IdleFrom = Time - Share.Idle;
		}
	}

	/** Perbandingan waktu sibuk Kirana terhadap Damar. 1 berarti sama repot. */
	double GetBalance() const { return Shares[1].Busy / FMath::Max(0.1, Shares[0].Busy); }

	FString Describe() const
	{
		auto One = [this](const FShare& Share)
		{
			return FString::Printf(TEXT("sibuk %.0f%% tahan %.0f%% tekan %d celaka %d nganggur terlama %.1f mulai detik %.0f"), 100.0 * Share.Busy / FMath::Max(0.1, Time), 100.0 * Share.Holding / FMath::Max(0.1, Time), Share.Presses, Share.Falls, Share.LongestIdle, Share.IdleFrom);
		};
		return FString::Printf(TEXT("%.0f detik|Damar %s|Kirana %s|imbang %.2f"), Time, *One(Shares[0]), *One(Shares[1]), GetBalance());
	}
};
