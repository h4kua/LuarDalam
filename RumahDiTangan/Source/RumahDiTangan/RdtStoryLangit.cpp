// Jam cerita: langit, matahari, kabut, dan hujan bergerak pelan dari jam tiga pagi sampai jam delapan, tanpa lompatan di antara bagian.
#include "RdtChapters.h"
#include "RdtGameMode.h"
#include "RdtStory.h"
#include "RumahDiTangan.h"

namespace
{
	struct FSkyKey
	{
		double Hour;
		FRdtAir Air;
	};

	/** Sampai 5.35 lampu langitnya bulan yang turun ke barat. Sesudah itu matahari dari timur. Pindahnya saat keduanya gelap. */
	const FSkyKey Keys[] = {
		{3.00, {34.0, 128.0, 0.55f, 11000.0f, 0.75f, 0.010f, FLinearColor(0.012f, 0.020f, 0.040f), FLinearColor(0.88f, 0.98f, 1.16f), 0.55f}},
		{4.00, {33.0, 128.0, 0.60f, 10700.0f, 0.85f, 0.011f, FLinearColor(0.014f, 0.023f, 0.044f), FLinearColor(0.89f, 0.98f, 1.15f), 0.55f}},
		// Hujan: bulannya tertutup awan, dan kejauhannya memutih.
		{4.25, {31.0, 128.0, 0.34f, 9900.0f, 1.10f, 0.024f, FLinearColor(0.034f, 0.045f, 0.066f), FLinearColor(0.93f, 0.99f, 1.10f), 0.55f}},
		{4.45, {30.5, 129.0, 0.36f, 9600.0f, 1.18f, 0.026f, FLinearColor(0.040f, 0.050f, 0.074f), FLinearColor(0.93f, 0.99f, 1.10f), 0.55f}},
		{4.75, {28.0, 130.0, 0.72f, 9400.0f, 1.25f, 0.016f, FLinearColor(0.044f, 0.055f, 0.084f), FLinearColor(0.92f, 0.98f, 1.11f), 0.54f}},
		{5.10, {24.0, 131.0, 0.50f, 9000.0f, 1.48f, 0.017f, FLinearColor(0.080f, 0.085f, 0.130f), FLinearColor(0.94f, 0.98f, 1.09f), 0.52f}},
		{5.35, {21.0, 133.0, 0.02f, 7000.0f, 1.80f, 0.020f, FLinearColor(0.300f, 0.210f, 0.210f), FLinearColor(0.98f, 0.98f, 1.04f), 0.52f}},
		{5.36, {2.0, 197.0, 0.02f, 2700.0f, 1.80f, 0.020f, FLinearColor(0.310f, 0.215f, 0.210f), FLinearColor(0.98f, 0.98f, 1.04f), 0.52f}},
		{5.60, {4.5, 198.0, 5.2f, 2950.0f, 2.05f, 0.020f, FLinearColor(0.950f, 0.460f, 0.280f), FLinearColor(1.04f, 0.98f, 0.96f), 0.42f}},
		{5.95, {8.0, 200.0, 8.5f, 3500.0f, 2.30f, 0.018f, FLinearColor(1.050f, 0.550f, 0.320f), FLinearColor(1.05f, 0.99f, 0.95f), 0.35f}},
		{6.55, {12.5, 203.0, 8.8f, 3900.0f, 2.10f, 0.013f, FLinearColor(1.000f, 0.620f, 0.410f), FLinearColor(1.04f, 1.00f, 0.95f), 0.33f}},
		{7.15, {17.0, 206.0, 9.0f, 4300.0f, 1.90f, 0.009f, FLinearColor(0.950f, 0.700f, 0.500f), FLinearColor(1.03f, 1.00f, 0.95f), 0.32f}},
		{8.00, {25.0, 211.0, 9.2f, 4900.0f, 1.80f, 0.007f, FLinearColor(0.920f, 0.740f, 0.560f), FLinearColor(1.02f, 1.00f, 0.97f), 0.26f}},
	};

	/** Jam mulai dan jam selesai tiap bagian. Akhir satu bagian adalah awal bagian sesudahnya. */
	FVector2D Span(EStoryBeat Beat)
	{
		switch (Beat)
		{
		case EStoryBeat::Genteng: return FVector2D(3.00, 3.15);
		case EStoryBeat::Bertengkar:
		case EStoryBeat::Menyusut:
		case EStoryBeat::Angkat:
		case EStoryBeat::Intip:
		case EStoryBeat::Jembatan: return FVector2D(3.15, 3.25);
		case EStoryBeat::Tangga: return FVector2D(3.25, 3.35);
		case EStoryBeat::Talang: return FVector2D(3.35, 3.60);
		case EStoryBeat::Tempuran: return FVector2D(3.60, 4.05);
		case EStoryBeat::Bak: return FVector2D(4.05, 4.50);
		case EStoryBeat::Titipan: return FVector2D(4.50, 4.85);
		case EStoryBeat::Sumber: return FVector2D(4.85, 5.15);
		case EStoryBeat::Gorong: return FVector2D(5.15, 5.58);
		case EStoryBeat::Balai: return FVector2D(5.58, 6.05);
		case EStoryBeat::Angkot: return FVector2D(6.05, 6.35);
		case EStoryBeat::Lereng: return FVector2D(6.35, 6.55);
		case EStoryBeat::Kincir:
		case EStoryBeat::Air:
		case EStoryBeat::Sup: return FVector2D(6.55, 6.90);
		case EStoryBeat::Balon: return FVector2D(6.90, 7.10);
		case EStoryBeat::Kecil: return FVector2D(7.10, 7.35);
		case EStoryBeat::Bos: return FVector2D(7.35, 7.60);
		default: return FVector2D(7.60, 8.00);
		}
	}
}

FRdtAir FRdtStory::AirAt(double Hour)
{
	const int32 Last = UE_ARRAY_COUNT(Keys) - 1;
	for (int32 Index = 0; Index < Last; ++Index)
	{
		if (Hour < Keys[Index + 1].Hour)
		{
			return FRdtAir::Mix(Keys[Index].Air, Keys[Index + 1].Air, FMath::Clamp((Hour - Keys[Index].Hour) / (Keys[Index + 1].Hour - Keys[Index].Hour), 0.0, 1.0));
		}
	}
	return Keys[Last].Air;
}

double FRdtStory::StartHour(EStoryBeat Beat)
{
	return Span(Beat).X;
}

FRdtAir FRdtStory::GetAir() const
{
	return House.bNight ? AirAt(House.Hour) : FRdtChapter::All()[1].Air;
}

void FRdtStory::ApplySky()
{
	if (bUnder)
	{
		return;
	}
	FRdtAir Air = GetAir();
	// Kabut dan badai cuma mengubah terangnya. Mataharinya tetap di tempat jamnya, jadi bayangannya tidak ikut berputar.
	if (MistNow > 0.0)
	{
		FRdtAir White{25.0, 57.0, 6.0f, 5400.0f, 2.6f, 0.006f, FLinearColor(0.9f, 0.62f, 0.40f), FLinearColor(1.0f, 0.99f, 0.96f), 1.35f};
		White.SunHeight = Air.SunHeight;
		White.SunTurn = Air.SunTurn;
		Air = FRdtAir::Mix(Air, White, MistNow);
	}
	if (StormNow > 0.0)
	{
		FRdtAir Rage{17.0, 57.0, 5.4f, 3900.0f, 1.9f, 0.012f, FLinearColor(0.55f, 0.25f, 0.15f), FLinearColor(1.0f, 0.93f, 0.88f), 0.45f};
		if (House.bNight)
		{
			Rage.SunHeight = Air.SunHeight;
			Rage.SunTurn = Air.SunTurn;
		}
		Air = FRdtAir::Mix(Air, Rage, StormNow);
	}
	Air.Apply(*Game.GetWorld());
}

void FRdtStory::TickSky(float DeltaTime)
{
	if (!House.bNight)
	{
		return;
	}
	const FVector2D Hours = Span(House.Beat);
	// Tidak ada yang tahu pemainnya akan selama apa, jadi jamnya melambat sendiri mendekati akhir bagiannya.
	const double Aim = FMath::Lerp(Hours.X, Hours.Y, 1.0 - FMath::Exp(-BeatTime / 170.0));
	House.Hour = bClock ? FMath::FInterpConstantTo(House.Hour, FMath::Max(House.Hour, Aim), double(DeltaTime), 0.035) : Aim;
	// Menggeser matahari berarti menggambar ulang semua bayangan, jadi cukup beberapa detik sekali, sedikit-sedikit.
	SkyWait -= DeltaTime;
	if (!bClock || (SkyWait < 0.0 && FMath::Abs(House.Hour - SkyHour) > 0.0025))
	{
		if (int32(SkyHour * 4.0) != int32(House.Hour * 4.0))
		{
			UE_LOG(LogRdt, Display, TEXT("RDT_JAM|%.2f|babak %d|hujan %.2f"), House.Hour, int32(House.Beat), House.GetRain());
		}
		SkyWait = 1.2;
		SkyHour = House.Hour;
		bClock = true;
		ApplySky();
	}
}
