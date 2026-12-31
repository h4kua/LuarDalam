#pragma once

#include "CoreMinimal.h"

/** Hitungan gerak yang hasilnya sama di 30, 60, maupun 144 bingkai per detik. */
namespace RdtMath
{
	/** Bagian jarak yang ditempuh dalam Dt. Di 60 bingkai per detik sama persis dengan FMath::FInterpTo. */
	inline double Share(double Dt, double Speed)
	{
		return Speed <= 0.0 ? 1.0 : 1.0 - FMath::Pow(1.0 - FMath::Min(Speed / 60.0, 0.98), FMath::Max(Dt, 0.0) * 60.0);
	}

	/** Mendekat cepat lalu melambat. */
	template <typename T, typename U>
	T Ease(const T& Now, const U& Aim, double Dt, double Speed)
	{
		if constexpr (std::is_arithmetic_v<T>)
		{
			return T(Now + (Aim - Now) * Share(Dt, Speed));
		}
		else if constexpr (std::is_same_v<T, FRotator>)
		{
			return (Now + (Aim - Now).GetNormalized() * Share(Dt, Speed)).GetNormalized();
		}
		else
		{
			return Now + (Aim - Now) * Share(Dt, Speed);
		}
	}

	/** Pegas teredam x'' = Stiffness (Aim - x) - Damping x', diselesaikan dengan rumusnya, bukan dicicil per bingkai.
	 *  Karena itu tidak pernah meledak dan tidak berubah rasa saat bingkainya tersendat. */
	template <typename T, typename U>
	void Spring(T& Now, T& Speed, const U& Aim, double Stiffness, double Damping, double Dt)
	{
		const double Half = Damping * 0.5, Gap = Stiffness - Half * Half, Root = FMath::Sqrt(FMath::Abs(Gap));
		const double Fade = FMath::Exp(-Half * Dt);
		double C = 1.0, S = Dt;
		if (Root > 1e-4)
		{
			C = Gap > 0.0 ? FMath::Cos(Root * Dt) : 0.5 * (FMath::Exp(Root * Dt) + FMath::Exp(-Root * Dt));
			S = (Gap > 0.0 ? FMath::Sin(Root * Dt) : 0.5 * (FMath::Exp(Root * Dt) - FMath::Exp(-Root * Dt))) / Root;
		}
		const auto Off = Now - Aim;
		const auto Was = Speed;
		Now = T(Aim + (Off * (C + Half * S) + Was * S) * Fade);
		Speed = T((Was * (C - Half * S) - Off * (Stiffness * S)) * Fade);
	}

	/** Anak tangga tempat satu kaki atau tangan berada saat badannya setinggi Height anak tangga. Tiap anggota badan diam di satu anak tangga, lalu pindah dua sekaligus. */
	inline double HoldRung(double Height, double Late, double& OutSwing)
	{
		const double Half = (Height + Late) * 0.5, Whole = FMath::FloorToDouble(Half), Part = Half - Whole;
		const double Go = FMath::SmoothStep(0.55, 1.0, Part);
		OutSwing = FMath::Sin(Go * UE_DOUBLE_PI);
		return 2.0 * (Whole + Go) - Late;
	}
}
