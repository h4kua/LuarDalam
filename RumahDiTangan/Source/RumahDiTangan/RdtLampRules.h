#pragma once

#include "CoreMinimal.h"

/** Mencocokkan lampu dari jendela bundar loteng. Damar memutar rumahnya, Kirana membidik yang halus. Sudutnya dihitung di luar, sabarnya di sini. */
struct FLampSim
{
	enum ELamp : int32 { Tree, Mill, Hall, Count };

	/** Di loteng: undakan di bawah jendela, dan mata yang mengintip. */
	static constexpr double StoolX = 930.0, StoolReach = 175.0;
	/** Pandangan Kirana sendiri terlalu sempit untuk mengganti badan Damar. */
	static constexpr double PanSide = 13.0, PanUp = 8.0, PanDown = 28.0;
	static constexpr double Near = 4.5, Long = 1.2;

	bool bPeer = false;
	/** Derajat: X ke kanan, Y ke atas. */
	FVector2D View = FVector2D(0.0, -8.0);
	bool bFound[Count] = {false, false, false};
	/** Yang sedang di tengah, atau -1, dan sudah berapa lama. */
	int32 Seen = -1;
	double Hold = 0.0;
	/** Sudah berapa lama mengintip tanpa melihat apa-apa. */
	double Blind = 0.0;

	bool IsDone() const { return bFound[Tree] && bFound[Mill] && bFound[Hall]; }
	int32 GetFound() const { return int32(bFound[Tree]) + int32(bFound[Mill]) + int32(bFound[Hall]); }

	static bool CanPeer(const FVector& Feet) { return FMath::Abs(Feet.X - StoolX) < StoolReach && FMath::Abs(Feet.Y) < 190.0; }

	void Pan(const FVector2D& Turn)
	{
		View = FVector2D(FMath::Clamp(View.X + Turn.X, -PanSide, PanSide), FMath::Clamp(View.Y + Turn.Y, -PanDown, PanUp));
	}

	/** Lampu yang paling dekat ke tengah pandangan, atau -1. Offs = arah tiap lampu dari mata, panjangnya bebas. */
	static int32 Pick(const FVector& Way, const FVector (&Offs)[Count])
	{
		int32 Best = -1;
		double Least = Near;
		for (int32 Lamp = 0; Lamp < Count; ++Lamp)
		{
			const double Angle = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(Way.GetSafeNormal() | Offs[Lamp].GetSafeNormal(), -1.0, 1.0)));
			if (Angle < Least)
			{
				Least = Angle;
				Best = Lamp;
			}
		}
		return Best;
	}

	/** Memajukan waktu. Mengembalikan lampu yang barusan dikenali, atau -1. */
	int32 Advance(double DeltaTime, int32 Lamp)
	{
		if (!bPeer)
		{
			Seen = -1;
			Hold = Blind = 0.0;
			return -1;
		}
		if (Lamp >= 0 && bFound[Lamp])
		{
			Lamp = -1;
		}
		Blind = Lamp >= 0 ? 0.0 : Blind + DeltaTime;
		if (Lamp != Seen)
		{
			Seen = Lamp;
			Hold = 0.0;
		}
		if (Lamp < 0)
		{
			return -1;
		}
		Hold += DeltaTime;
		if (Hold < Long)
		{
			return -1;
		}
		bFound[Lamp] = true;
		Seen = -1;
		Hold = 0.0;
		return Lamp;
	}
};
