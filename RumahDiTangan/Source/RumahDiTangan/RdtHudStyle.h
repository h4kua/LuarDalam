#pragma once

#include "CanvasItem.h"
#include "CanvasTypes.h"
#include "CoreMinimal.h"
#include "Engine/Canvas.h"

/** Huruf, warna, dan gerak yang dipakai semua gambar layar. Warnanya sama dengan di Tools/buat_ui.py. */
namespace RdtStyle
{
	inline const TCHAR* const Plain = TEXT("Biasa");
	inline const TCHAR* const Bold = TEXT("Tebal");
	inline const TCHAR* const Stitch = TEXT("Jahit");

	inline const FLinearColor Cream(FColor(250, 238, 212));
	inline const FLinearColor Ink(FColor(66, 38, 26));
	inline const FLinearColor Denim(FColor(58, 104, 164));
	inline const FLinearColor Mustard(FColor(214, 132, 28));
	inline const FLinearColor Brick(FColor(188, 58, 40));
	inline const FLinearColor Leaf(FColor(52, 122, 92));

	inline FLinearColor Faded(const FLinearColor& Color, float Alpha)
	{
		return Color.CopyWithNewOpacity(Color.A * Alpha);
	}

	/** Dari nol ke satu dengan sedikit kelewatan, seperti kain yang dikibaskan. */
	inline float Spring(double Age, double Speed = 11.0)
	{
		return Age <= 0.0 ? 0.0f : float(1.0 - FMath::Exp(-Speed * Age) * FMath::Cos(Speed * 1.4 * Age));
	}

	/** Memutar dan membesarkan semua yang digambar selama objek ini hidup. */
	struct FTwist
	{
		FCanvas* Target;
		FTwist(const UCanvas* Canvas, const FVector2D& Pivot, float Degrees, float Scale)
			: Target(Canvas->Canvas)
		{
			const FVector At(Pivot.X, Pivot.Y, 0.0);
			Target->PushRelativeTransform(FTranslationMatrix(-At) * FScaleMatrix(FVector(Scale, Scale, 1.0)) * FRotationMatrix(FRotator(0.0, Degrees, 0.0)) * FTranslationMatrix(At));
		}
		~FTwist() { Target->PopTransform(); }
	};
}
