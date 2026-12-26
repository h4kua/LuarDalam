#pragma once

#include "CoreMinimal.h"

/** Masukan satu pemain untuk satu frame, dari papan ketik, stik, atau pemain otomatis. */
struct FRdtInput
{
	FVector2D Move = FVector2D::ZeroVector;
	/** Derajat pada frame ini. X = belok kanan, Y = mendongak. */
	FVector2D Look = FVector2D::ZeroVector;
	/** Derajat kamera ikut berbelok sendiri pada frame ini, selagi pemainnya tidak memutar kamera. */
	double Drift = 0.0;
	/** Panjang maksimum 1. X = kanan, Y = depan. */
	FVector2D Tilt = FVector2D::ZeroVector;
	bool bPeek = false;
	bool bJump = false;
	bool bGrip = false;
	bool bInteract = false;
	/** Tombol lompat sedang ditahan: menapakkan kaki di ayunan, atau membunyikan bel sepeda. */
	bool bHold = false;
	/** Percepat dialog. */
	bool bSkip = false;
};
