#include "RdtChapters.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SkyLightComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/SkyLight.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"

const TCHAR* const FRdtChapter::End = TEXT("Ambil kunci cadangan di pohon baikan, di atas bukit. Berdua, sebelum pagi");

const TArray<FRdtChapter>& FRdtChapter::All()
{
	// Bab yang sudah jadi memakai cahaya bawaan level, yaitu nilai awal FRdtAir. Samakan dengan light() di Tools/unreal/level.py.
	static const TArray<FRdtChapter> Pages = {
		{TEXT("Rumah yang Ngambek"), TEXT("Ruang tamu"), TEXT("Halaman Nenek"),
			TEXT("Rumahnya mengecil dan bisa dimiringkan"), TEXT("Kuncinya patah, Kirana terkurung di dalam"), TEXT("Angkat rumahnya, cari cara mengeluarkan Kirana"), true, FRdtAir()},
		{TEXT("Kaleng Biskuit"), TEXT("Dapur"), TEXT("Kebun dan kincir air"),
			TEXT("Miring, air, lalu Kirana sekecil kancing"), TEXT("Kunci cadangannya di pohon baikan, di atas bukit"), TEXT("Betulkan kincir, buka gerbang, bawa rumah keluar dari halaman"), true, FRdtAir()},
		{TEXT("Kapal Selam Selokan"), TEXT("Kamar mandi"), TEXT("Selokan saat hujan besar"),
			TEXT("Rumahnya menyelam, jangan sampai kehabisan udara"), TEXT("Kenapa Kirana tidak pernah tahu Nenek sakit?"), TEXT("Seberangi selokan yang banjir"), false,
			{42.0, 40.0, 3.4f, 8200.0f, 3.4f, 0.030f, FLinearColor(0.25f, 0.32f, 0.40f), FLinearColor(0.90f, 0.99f, 1.08f), 0.55f}},
		{TEXT("Pasar Malam Kertas"), TEXT("Kamar mainan"), TEXT("Pasar malam"),
			TEXT("Gambar di kertas jadi benda sungguhan"), TEXT("Main lagi seperti waktu kecil, lalu tempatnya ketukar"), TEXT("Lewati pasar malam tanpa ketinggalan satu sama lain"), false,
			{34.0, 24.0, 0.75f, 11500.0f, 6.0f, 0.010f, FLinearColor(0.30f, 0.12f, 0.42f), FLinearColor(1.02f, 0.88f, 1.20f), 1.70f}},
		{TEXT("Angkot Keroncong"), TEXT("Ruang musik"), TEXT("Jalan kota dan angkot"),
			TEXT("Ketuk dinding dari luar, jadi musik di dalam"), TEXT("Sekarang gantian Kirana yang gendong rumahnya"), TEXT("Naik angkot sampai ke kaki bukit"), false,
			{66.0, 30.0, 11.0f, 5900.0f, 1.9f, 0.012f, FLinearColor(0.90f, 0.75f, 0.50f), FLinearColor(1.06f, 1.02f, 0.92f), 0.30f}},
		{TEXT("Layangan Badai"), TEXT("Loteng"), TEXT("Lereng gunung berangin"),
			TEXT("Rumahnya terbang ditarik layangan, cahaya jadi jalan"), TEXT("Dua rahasia yang Nenek titipkan ke mereka"), TEXT("Panjat lereng sebelum badainya datang"), false,
			{13.0, 96.0, 7.5f, 4300.0f, 3.2f, 0.030f, FLinearColor(0.75f, 0.50f, 0.75f), FLinearColor(1.00f, 0.95f, 1.08f), 0.60f}},
		{TEXT("Rumah Boneka"), TEXT("Kamar Nenek"), TEXT("Puncak bukit"),
			TEXT("Dua-duanya memegang rumah satu sama lain"), TEXT("Dijual atau dijaga? Diputuskan berdua"), TEXT("Sampai ke pohon oranye sebelum matahari terbit"), false,
			{11.0, 48.0, 11.0f, 3900.0f, 2.8f, 0.014f, FLinearColor(1.20f, 0.55f, 0.18f), FLinearColor(1.05f, 1.00f, 0.92f), 0.35f}},
	};
	return Pages;
}

const TArray<FRdtPart>& FRdtPart::All()
{
	static const TArray<FRdtPart> Parts = {
		{EStoryBeat::Bertengkar, TEXT("awal"), TEXT("Rumah yang Ngambek"), 0},
		{EStoryBeat::Jembatan, TEXT("jembatan"), TEXT("Lemari Jembatan"), 1},
		{EStoryBeat::Tangga, TEXT("tangga"), TEXT("Tangga Ambruk"), 1},
		{EStoryBeat::Kincir, TEXT("kincir"), TEXT("Kincir Ompong"), 1},
		{EStoryBeat::Sumber, TEXT("sumber"), TEXT("Mata Air Kakek"), 1},
		{EStoryBeat::Air, TEXT("air"), TEXT("Keran dan Kincir"), 1},
		{EStoryBeat::Titipan, TEXT("titipan"), TEXT("Titipan Tetangga"), 1},
		{EStoryBeat::Balon, TEXT("balon"), TEXT("Balon Kompor"), 1},
		{EStoryBeat::Kecil, TEXT("kecil"), TEXT("Kecil Hati"), 1},
		{EStoryBeat::Bos, TEXT("bos"), TEXT("Raja Kardus"), 1},
		// Cerita yang dilihat pemain. Bab 1 yang lama di atasnya hanya untuk uji.
		{EStoryBeat::Genteng, TEXT("genteng"), TEXT("Genteng Bocor"), 1},
		{EStoryBeat::Talang, TEXT("talang"), TEXT("Talang Kakek"), 1},
		{EStoryBeat::Tempuran, TEXT("tempuran"), TEXT("Tempuran"), 1},
		{EStoryBeat::Gorong, TEXT("gorong"), TEXT("Rumah Terguling"), 1},
		{EStoryBeat::Balai, TEXT("balai"), TEXT("Raksasa di Layar"), 1},
		{EStoryBeat::Angkot, TEXT("angkot"), TEXT("Numpang Angkot"), 1},
		{EStoryBeat::Sup, TEXT("sup"), TEXT("Sup Wangi"), 1},
	};
	return Parts;
}

const FRdtPart& FRdtPart::Find(const FString& Key)
{
	const FRdtPart* Found = All().FindByPredicate([&Key](const FRdtPart& Part) { return Key == Part.Key; });
	return Found ? *Found : All()[1];
}

const FRdtPart* FRdtPart::At(EStoryBeat Beat)
{
	return All().FindByPredicate([Beat](const FRdtPart& Part) { return Part.Beat == Beat; });
}

FRdtAir FRdtAir::Mix(const FRdtAir& A, const FRdtAir& B, double Alpha)
{
	const float T = float(Alpha);
	return {FMath::Lerp(A.SunHeight, B.SunHeight, Alpha), FMath::Lerp(A.SunTurn, B.SunTurn, Alpha), FMath::Lerp(A.SunPower, B.SunPower, T),
		FMath::Lerp(A.Kelvin, B.Kelvin, T), FMath::Lerp(A.Sky, B.Sky, T), FMath::Lerp(A.Fog, B.Fog, T), FMath::Lerp(A.Haze, B.Haze, T),
		FMath::Lerp(A.Tint, B.Tint, T), FMath::Lerp(A.Bias, B.Bias, T)};
}

void FRdtAir::Apply(const UWorld& World) const
{
	for (ADirectionalLight* Sun : TActorRange<ADirectionalLight>(&World))
	{
		Sun->SetActorRotation(FRotator(-SunHeight, SunTurn, 0.0));
		Sun->GetLightComponent()->SetIntensity(SunPower);
		Sun->GetLightComponent()->SetTemperature(Kelvin);
	}
	for (ASkyLight* Light : TActorRange<ASkyLight>(&World))
	{
		Light->GetLightComponent()->SetIntensity(Sky);
	}
	for (AExponentialHeightFog* Mist : TActorRange<AExponentialHeightFog>(&World))
	{
		Mist->GetComponent()->SetFogDensity(Fog);
		Mist->GetComponent()->SetDirectionalInscatteringColor(Haze);
	}
	for (APostProcessVolume* Volume : TActorRange<APostProcessVolume>(&World))
	{
		// Hanya rasa di luar. Ruangan di dalam punya volumenya sendiri.
		if (Volume->bUnbound)
		{
			Volume->Settings.bOverride_ColorGain = true;
			Volume->Settings.ColorGain = FVector4(Tint.R, Tint.G, Tint.B, 1.0);
			Volume->Settings.bOverride_AutoExposureBias = true;
			Volume->Settings.AutoExposureBias = Bias;
		}
	}
}

URdtProgress* URdtProgress::Load(const FString& Slot)
{
	URdtProgress* Found = Cast<URdtProgress>(UGameplayStatics::LoadGameFromSlot(Slot, 0));
	if (!Found)
	{
		Found = NewObject<URdtProgress>();
	}
	Found->Slot = Slot;
	return Found;
}

bool URdtProgress::CanPlay(int32 Chapter) const
{
	return FRdtChapter::All().IsValidIndex(Chapter) && FRdtChapter::All()[Chapter].bBuilt && Chapter <= Open;
}

float URdtProgress::GetBest(int32 Chapter) const
{
	return Best.IsValidIndex(Chapter) ? Best[Chapter] : 0.0f;
}

bool URdtProgress::Finish(int32 Chapter, float Seconds)
{
	if (!FRdtChapter::All().IsValidIndex(Chapter))
	{
		return false;
	}
	bool bChanged = false;
	if (Open < Chapter + 1 && FRdtChapter::All().IsValidIndex(Chapter + 1))
	{
		Open = Chapter + 1;
		bChanged = true;
	}
	if (Best.Num() <= Chapter)
	{
		Best.SetNumZeroed(Chapter + 1);
	}
	if (Seconds > 0.0f && (Best[Chapter] <= 0.0f || Seconds < Best[Chapter]))
	{
		Best[Chapter] = Seconds;
		bChanged = true;
	}
	return bChanged;
}

void URdtProgress::Store() const
{
	UGameplayStatics::SaveGameToSlot(const_cast<URdtProgress*>(this), Slot, 0);
}
