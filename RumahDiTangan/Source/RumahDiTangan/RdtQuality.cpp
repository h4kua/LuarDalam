#include "RdtQuality.h"
#include "DynamicRHI.h"
#include "Engine/Engine.h"
#include "HAL/PlatformTime.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "RumahDiTangan.h"
#include "Scalability.h"

namespace
{
	int32 CurrentLevel = 0;
	/** Pilihan pemain, lihat SetMode. */
	int32 CurrentMode = 0;

	/** Shader dan tekstur masih dimuat di detik-detik pertama, jadi beratnya belum mewakili permainan. */
	constexpr double WarmUp = 6.0;
	/** Lama kewalahan sebelum mutunya turun. */
	constexpr double Patience = 2.5;
}

FRdtQuality::FRdtQuality()
{
	FParse::Value(FCommandLine::Get(), TEXT("RdtAnggaran="), Budget);
	int32 Forced = 0;
	if (FParse::Value(FCommandLine::Get(), TEXT("RdtMutu="), Forced) && Forced != CurrentLevel)
	{
		Apply(FMath::Clamp(Forced, 0, LowestLevel));
	}
}

int32 FRdtQuality::GetLevel()
{
	return CurrentLevel;
}

void FRdtQuality::SetMode(int32 Mode)
{
	if (Mode != CurrentMode && FApp::CanEverRender())
	{
		Apply(Mode == 1 ? 2 : Mode == 2 ? 1 : 0);
	}
	CurrentMode = Mode;
}

bool FRdtQuality::Judge(double GpuMs, float DeltaTime)
{
	Age += DeltaTime;
	// Nilai yang sangat besar berarti jendelanya ditutup, laptopnya tidur, atau shader sedang dibuat.
	if (Age < WarmUp || GpuMs <= 0.0 || GpuMs > 250.0)
	{
		return false;
	}
	Smooth = Smooth == 0.0 ? GpuMs : FMath::Lerp(Smooth, GpuMs, 1.0 - FMath::Exp(-1.5 * DeltaTime));
	Heavy = Smooth > Budget * 1.10 ? Heavy + DeltaTime : FMath::Max(0.0, Heavy - 2.0 * DeltaTime);
	if (Heavy < Patience)
	{
		return false;
	}
	// Setelah turun, ukur dari awal supaya tidak langsung turun dua tingkat.
	Heavy = 0.0;
	Smooth = 0.0;
	Age = WarmUp - 1.5;
	return true;
}

void FRdtQuality::Tick(float DeltaTime)
{
	// Waktu merekam, jamnya buatan dan lambatnya bukan dari gamenya. Dulu semua videonya jadi bermutu paling rendah.
	if (CurrentMode != 3 && !FApp::UseFixedTimeStep() && CurrentLevel < LowestLevel && FApp::CanEverRender() && Judge(FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()), DeltaTime))
	{
		Apply(CurrentLevel + 1);
	}
}

void FRdtQuality::Apply(int32 Level)
{
	CurrentLevel = Level;
	Scalability::FQualityLevels Quality = Scalability::GetQualityLevels();
	const int32 Main = FMath::Max(1, 3 - Level);
	// Lumen mati di tingkat 1, padahal suasana hangatnya datang dari situ. Jadi cahaya pantul paling rendah di tingkat 2.
	Quality.SetGlobalIlluminationQuality(FMath::Max(2, Main));
	Quality.SetReflectionQuality(FMath::Max(2, Main));
	Quality.SetShadowQuality(Main);
	Quality.SetAntiAliasingQuality(Main);
	Quality.SetEffectsQuality(Main);
	Quality.SetPostProcessQuality(Main);
	Scalability::SetQualityLevels(Quality, true);

	if (GEngine)
	{
		GEngine->Exec(nullptr, *FString::Printf(TEXT("r.Lumen.Reflections.Allow %d"), Level < 2 ? 1 : 0));
		GEngine->Exec(nullptr, *FString::Printf(TEXT("r.VolumetricCloud %d"), Level < 3 ? 1 : 0));
		GEngine->Exec(nullptr, *FString::Printf(TEXT("r.DynamicRes.MinScreenPercentage %d"), Level < 2 ? 50 : 42));
	}
	UE_LOG(LogRdt, Display, TEXT("RDT_MUTU|tingkat %d dari %d"), Level, LowestLevel);
}
