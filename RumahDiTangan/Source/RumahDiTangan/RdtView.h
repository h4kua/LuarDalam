#pragma once

#include "CoreMinimal.h"

/** Tempat kamera di dalam ruangan tertutup. */
namespace RdtView
{
	struct FShot
	{
		FVector Location;
		FQuat Rotation;
		/** Seberapa penuh kameranya memakai sisi depan yang terbuka, 0 sampai 1. */
		double Open = 0.0;
	};

	/** Ruangan berdinding satu sisi: dari dalam dindingnya terlihat, dari luar tembus pandang. Semua angka dihitung dari pusat ruangan. */
	struct FRoom
	{
		FBox Walls;
		/** Sisi depannya (Y+) terbuka seperti rumah boneka, tetapi hanya untuk kamera yang memandang lurus ke dalam. */
		bool bFront = false;
		/** Atap miring: Z + Slope * |Y| tidak boleh melewati Ridge. Nol berarti langit-langitnya datar. */
		double Slope = 0.0, Ridge = 0.0;

		double GetCeiling(double Y) const { return Slope > 0.0 ? FMath::Min(Walls.Max.Z, Ridge - Slope * FMath::Abs(Y)) : Walls.Max.Z; }
	};

	/** Arah mundur kamera di bidang datar, dalam radian, dan sejauh apa kameranya boleh mundur ke sana. */
	struct FBoom
	{
		double Turn = 0.0, Reach = 0.0, Open = 0.0;
	};

	/** Seberapa jauh kamera bisa mundur ke arah Turn. Kalau ada dinding, arahnya dibelokkan sedikit menyusuri dinding itu,
	 *  jadi pemain yang berjalan di pinggir ruangan tetap dilihat dari jauh. Pitch = kosinus dongak kamera. */
	inline FBoom GetBoom(const FVector& Focus, double Turn, double Far, double Pitch, const FRoom& Room)
	{
		constexpr double Bend = 24.0 * UE_DOUBLE_PI / 180.0;
		const double Flat = FMath::Max(1.0, Far * Pitch);
		FBoom Boom{Turn, Far};
		if (Room.bFront)
		{
			// Di tengah rumah boleh serong. Di dekat ujungnya harus lurus, supaya halaman di sampingnya tidak ikut kelihatan.
			const double Ahead = FMath::Cos(Turn) > 0.0 ? Room.Walls.Max.X - Focus.X : Focus.X - Room.Walls.Min.X;
			const double Middle = FMath::Clamp(Ahead / (Flat * FMath::Abs(FMath::Cos(Turn)) + 150.0), 0.0, 1.0);
			Boom.Open = FMath::SmoothStep(FMath::Lerp(0.62, 0.34, Middle), FMath::Lerp(0.95, 0.68, Middle), FMath::Sin(Turn));
		}
		const double Space[4] = {Room.Walls.Max.X - Focus.X, Room.Walls.Max.Y + Far * Boom.Open - Focus.Y, Focus.X - Room.Walls.Min.X, Focus.Y - Room.Walls.Min.Y};
		for (int32 Pass = 0; Pass < 2; ++Pass)
		{
			for (int32 Side = 0; Side < 4; ++Side)
			{
				// Sudut terhadap dinding ini: 0 = tepat menghadapnya, seperempat putaran = sejajar.
				const double Off = FMath::UnwindRadians(Boom.Turn - Side * UE_DOUBLE_HALF_PI);
				if (FMath::Abs(Off) >= UE_DOUBLE_HALF_PI)
				{
					continue;
				}
				const double Room1 = FMath::Max(0.0, Space[Side]);
				if (Pass == 1)
				{
					Boom.Reach = FMath::Min(Boom.Reach, Room1 / FMath::Max(1e-4, FMath::Cos(Off) * Pitch));
					continue;
				}
				const double Clear = FMath::Acos(FMath::Min(1.0, Room1 / Flat));
				if (Clear > FMath::Abs(Off))
				{
					const double Turned = FMath::Min(Clear, FMath::Abs(Off) + Bend * FMath::Sin(FMath::Abs(Off)));
					Boom.Turn += FMath::Sign(Off) * (Turned - FMath::Abs(Off));
				}
			}
		}
		return Boom;
	}

	/** Kamera sejauh Far di belakang Focus, tetapi tidak pernah keluar dari ruangannya.
	 *  Makin dekat ke dinding, kameranya makin naik dan menunduk ke depan tokohnya, jadi tokohnya tidak menutupi layar.
	 *  Di bawah atap yang rendah kameranya meluncur turun mengikuti atap dan tetap memandang tokohnya.
	 *  Hasilnya hanya bergantung pada tempat dan arah, jadi geraknya mulus tanpa perlu dihaluskan. */
	inline FShot StayInside(const FVector& Focus, const FQuat& View, double Far, const FRoom& Room)
	{
		const FVector Back = -View.GetForwardVector();
		const double Pitch = Back.Size2D(), Turn = FMath::Atan2(Back.Y, Back.X);
		const FBoom Boom = GetBoom(Focus, Turn, Far, Pitch, Room);
		const double Open = Boom.Open;
		// Jaraknya mulai berkurang sebelum kameranya sampai ke dinding. Tanpa ini kameranya melompat begitu melewati arah sejajar dinding.
		constexpr double Grid = 3.0 * UE_DOUBLE_PI / 180.0, Rate = 16.0 * 180.0 / UE_DOUBLE_PI;
		double Reach = Boom.Reach;
		const int32 Middle = FMath::RoundToInt32(Turn / Grid);
		for (int32 Node = Middle - 10; Node <= Middle + 10; ++Node)
		{
			Reach = FMath::Min(Reach, GetBoom(Focus, Node * Grid, Far, Pitch, Room).Reach + Rate * FMath::Abs(Node * Grid - Turn));
		}
		const FVector Away(FMath::Cos(Boom.Turn) * Pitch, FMath::Sin(Boom.Turn) * Pitch, Back.Z);

		const double Tight = 1.0 - FMath::SmoothStep(40.0, FMath::Min(300.0, Far), Reach);
		FShot Shot{Focus + Away * Reach, View, Open};
		Shot.Location.Z += 105.0 * Tight;
		if (Tight > 0.0)
		{
			const FVector Ahead = Focus - FVector(Back.X, Back.Y, 0.0).GetSafeNormal() * 150.0 * Tight - Shot.Location;
			const FQuat Down = FRotationMatrix::MakeFromXZ(Ahead, View.GetUpVector()).ToQuat();
			Shot.Rotation = FQuat::Slerp(View, Down, FMath::Min(1.0, Tight * 1.6));
		}
		if (const double Over = Shot.Location.Z - Room.GetCeiling(Shot.Location.Y); Over > 0.0)
		{
			// Titik yang dipandang di depan tokohnya tetap di tempat yang sama di layar walau kameranya turun.
			const FVector Target = Focus - FVector(Back.X, Back.Y, 0.0).GetSafeNormal() * 150.0;
			const FVector Before = (Target - Shot.Location).GetSafeNormal();
			Shot.Location.Z -= Over;
			Shot.Rotation = FQuat::FindBetweenNormals(Before, (Target - Shot.Location).GetSafeNormal()) * Shot.Rotation;
		}
		if (Open > 0.0)
		{
			// Di dekat ujung rumah kameranya bergeser ke tengah, supaya yang mengisi layar tetap isi ruangan, bukan halaman di sampingnya.
			const double Out = FMath::Max(0.0, Shot.Location.Y - Room.Walls.Max.Y);
			const double Edge = 0.55 * Out, Shift = 150.0 * Open;
			Shot.Location.X -= FMath::Clamp(Shot.Location.X + Edge - Room.Walls.Max.X, 0.0, Shift);
			Shot.Location.X += FMath::Clamp(Room.Walls.Min.X + Edge - Shot.Location.X, 0.0, Shift);
		}
		return Shot;
	}
}
