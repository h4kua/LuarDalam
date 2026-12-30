#include "RdtSound.h"
#include "Components/AudioComponent.h"
#include "Engine/FontFace.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Misc/PackageName.h"
#include "GameFramework/PlayerController.h"
#include "RdtCharacters.h"
#include "RdtMixer.h"
#include "RdtWords.h"
#include "RumahDiTangan.h"
#include "Sound/ReverbEffect.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"

namespace
{
	template <typename T>
	T* Load(const FString& Path)
	{
		T* Asset = LoadObject<T>(nullptr, *Path);
		if (!Asset)
		{
			UE_LOG(LogRdt, Error, TEXT("RDT_HASIL|aset tidak ada: %s"), *Path);
		}
		return Asset;
	}

	/** Titik dengar, dan seberapa jauh ke samping bunyi tiap pemain. Pengeras suara kiri dan kanan ada di 30 derajat. */
	const FVector Ear(0.0, 0.0, 50000.0);
	constexpr double SideAngle = 13.0;

	float Echo = 0.0f;
	FRdtMixer Mixer;

	/** Hanya untuk arah. Kerasnya tetap diatur pemanggilnya. Yang di dalam ruang bergema juga dikirim ke gemanya. */
	USoundAttenuation* SideOnly(bool bEchoes = false)
	{
		static USoundAttenuation* Both[2] = {nullptr, nullptr};
		USoundAttenuation*& Settings = Both[bEchoes ? 1 : 0];
		if (!Settings)
		{
			Settings = NewObject<USoundAttenuation>(GetTransientPackage());
			Settings->AddToRoot();
			Settings->Attenuation.bAttenuate = false;
			Settings->Attenuation.bSpatialize = true;
			Settings->Attenuation.SpatializationAlgorithm = SPATIALIZATION_Default;
			Settings->Attenuation.bEnableReverbSend = bEchoes;
			Settings->Attenuation.ReverbSendMethod = EReverbSendMethod::Manual;
		}
		if (bEchoes)
		{
			Settings->Attenuation.ManualReverbSendLevel = Echo;
		}
		return Settings;
	}

	TOptional<FVector> SideOf(const UObject* Owner)
	{
		const double Side = !Owner ? 0.0 : Owner->IsA<ADamarCharacter>() ? -1.0 : Owner->IsA<AKiranaCharacter>() ? 1.0 : 0.0;
		if (Side == 0.0)
		{
			return {};
		}
		return Ear + FRotator(0.0, Side * SideAngle, 0.0).Vector() * 100.0;
	}

	UAudioComponent* Start(const UObject* Owner, USoundBase* Sound, float Volume, float Pitch, bool bAutoDestroy)
	{
		if (const TOptional<FVector> Spot = SideOf(Owner))
		{
			return UGameplayStatics::SpawnSoundAtLocation(Owner, Sound, *Spot, FRotator::ZeroRotator, Volume, Pitch, 0.0f, SideOnly(bAutoDestroy && Echo > 0.0f && Owner->IsA<AKiranaCharacter>()), nullptr, bAutoDestroy);
		}
		return UGameplayStatics::SpawnSound2D(Owner, Sound, Volume, Pitch, 0.0f, nullptr, false, bAutoDestroy);
	}
}

void RdtAsset::Listen(const UWorld& World)
{
	for (FConstPlayerControllerIterator Each = World.GetPlayerControllerIterator(); Each; ++Each)
	{
		if (APlayerController* Player = Each->Get(); Player && Player->IsLocalController())
		{
			Player->SetAudioListenerOverride(nullptr, Ear, FRotator::ZeroRotator);
		}
	}
}

void RdtAsset::SetEcho(const UWorld& World, float Amount)
{
	if (FMath::IsNearlyEqual(Amount, Echo))
	{
		return;
	}
	Echo = Amount;
	static const FName Tag(TEXT("RdtGema"));
	if (Amount <= 0.0f)
	{
		UGameplayStatics::DeactivateReverbEffect(&World, Tag);
		return;
	}
	// Loteng kayu: pendek dan hangat. Gudang batu: lebih panjang, tetapi tetap gelap supaya tidak mendesis.
	UReverbEffect* Hall = NewObject<UReverbEffect>(GetTransientPackage());
	Hall->Density = 1.0f;
	Hall->Diffusion = 0.9f;
	Hall->Gain = 0.32f;
	Hall->GainHF = 0.45f;
	Hall->DecayTime = 0.7f + 2.6f * Amount;
	Hall->DecayHFRatio = 0.5f;
	Hall->ReflectionsGain = 0.12f;
	Hall->LateGain = 1.1f;
	UGameplayStatics::ActivateReverbEffect(&World, Hall, Tag, 1.0f, 1.0f, 0.4f);
}

float RdtAsset::MusicVolume = 0.7f;

/** Bunyi panjang yang mungkin masih terdengar waktu dialog berikutnya mulai. */
static TArray<TWeakObjectPtr<UAudioComponent>> Tails;

UStaticMesh* RdtAsset::Mesh(const TCHAR* Name)
{
	return Load<UStaticMesh>(FString::Printf(TEXT("/Game/Model/%s.%s"), Name, Name));
}

UMaterialInterface* RdtAsset::Material(const TCHAR* Name)
{
	return Load<UMaterialInterface>(FString::Printf(TEXT("/Game/Material/%s.%s"), Name, Name));
}

UTexture2D* RdtAsset::Picture(const TCHAR* Name)
{
	return Load<UTexture2D>(FString::Printf(TEXT("/Game/Tekstur/T_UI_%s.T_UI_%s"), Name, Name));
}

UObject* RdtAsset::Letters(const TCHAR* Name)
{
	return Load<UFontFace>(FString::Printf(TEXT("/Game/Huruf/F_%s.F_%s"), Name, Name));
}

void RdtAsset::Play(const UObject* World, const FString& Name, float Volume, float Pitch)
{
	FString File = Name;
	if (Name.StartsWith(TEXT("kaget_")) || Name.StartsWith(TEXT("lompat_")) || Name.StartsWith(TEXT("gumam_")))
	{
		// Seruannya punya tiga rekaman, dari suara yang sama dengan percakapannya. Tidak pernah yang sama dua kali berturut-turut.
		static TMap<FString, int32> Lasts;
		int32& Last = Lasts.FindOrAdd(Name);
		Last = (Last + FMath::RandRange(1, 2)) % 3;
		File += FString::FromInt(Last);
	}
	if (USoundBase* Sound = Load<USoundBase>(FString::Printf(TEXT("/Game/Suara/S_%s.S_%s"), *File, *File)))
	{
		const TOptional<FVector> Spot = SideOf(World);
		const double Now = World->GetWorld()->GetTimeSeconds(), Long = Sound->GetDuration() / FMath::Max(Pitch, 0.1f);
		const int32 Side = !Spot ? 0 : Spot->Y < 0.0 ? -1 : 1;
		const float Gain = Mixer.Ask(Name, Side, Now, Long);
		// Dibaca Tools/ukur_ramai.py untuk membandingkan ramainya dengan dan tanpa pengatur.
		UE_LOG(LogRdt, Verbose, TEXT("RDT_BUNYI|%.3f|%s|%d|%.2f|%.2f|%.2f|%d"), Now, *Name, Side, Volume, Gain, Long, Mixer.bTalking ? 1 : 0);
		if (Gain <= 0.0f)
		{
			return;
		}
		Volume *= Gain;
		if (Long > 0.9 && !Mixer.bTalking && FRdtMixer::KindOf(Name) != ENoise::Free)
		{
			// Yang panjang diingat, supaya ekornya bisa dipelankan kalau sebentar lagi ada yang bicara.
			Tails.RemoveAll([](const TWeakObjectPtr<UAudioComponent>& Tail) { return !Tail.IsValid() || !Tail->IsPlaying(); });
			Tails.Add(Spot ? UGameplayStatics::SpawnSoundAtLocation(World, Sound, *Spot, FRotator::ZeroRotator, Volume, Pitch, 0.0f, SideOnly(Echo > 0.0f && World->IsA<AKiranaCharacter>())) : UGameplayStatics::SpawnSound2D(World, Sound, Volume, Pitch));
		}
		else if (Spot)
		{
			UGameplayStatics::PlaySoundAtLocation(World, Sound, *Spot, FRotator::ZeroRotator, Volume, Pitch, 0.0f, SideOnly(Echo > 0.0f && World->IsA<AKiranaCharacter>()));
		}
		else
		{
			UGameplayStatics::PlaySound2D(World, Sound, Volume, Pitch);
		}
	}
}

void RdtAsset::Vary(const UObject* World, const TCHAR* Name, int32 Count, float Volume, float Gap, float Pitch)
{
	struct FLast
	{
		double Time = -1000.0;
		int32 Index = 0;
	};
	static TMap<FName, FLast> Lasts;
	FLast& Last = Lasts.FindOrAdd(Name);
	const double Now = World->GetWorld()->GetTimeSeconds();
	// Waktu dunia kembali ke nol setelah level dimuat ulang.
	if (Now >= Last.Time && Now - Last.Time < Gap)
	{
		return;
	}
	Last.Time = Now;
	Last.Index = Count > 1 ? (Last.Index + FMath::RandRange(1, Count - 1)) % Count : 0;
	Play(World, Count > 1 ? FString::Printf(TEXT("%s%d"), Name, Last.Index) : FString(Name), Volume * FMath::FRandRange(0.85f, 1.0f), Pitch * FMath::FRandRange(0.93f, 1.07f));
}

void RdtAsset::SetTalking(bool bTalking)
{
	if (bTalking && !Mixer.bTalking)
	{
		for (const TWeakObjectPtr<UAudioComponent>& Tail : Tails)
		{
			if (Tail.IsValid() && Tail->IsPlaying())
			{
				Tail->AdjustVolume(0.25f, 0.3f);
			}
		}
		Tails.Reset();
	}
	Mixer.bTalking = bTalking;
}

float RdtAsset::GetRoom()
{
	return Mixer.bTalking ? 0.5f : 1.0f;
}

void RdtAsset::Warm(TArray<TObjectPtr<UObject>>& Keep)
{
	TArray<UObject*> Found;
	EngineUtils::FindOrLoadAssetsByPath(TEXT("/Game/Suara"), Found, EngineUtils::ATL_Regular);
	Keep.Append(Found);
}

UAudioComponent* RdtAsset::Speak(const UObject* World, const FString& Line, float Volume)
{
	// Namanya dihitung dari kalimat Indonesianya, juga untuk suara Inggris, sama dengan Tools/buat_suara_tokoh.py.
	const FString Name = FString::Printf(TEXT("%s_%08x"), RdtWords::IsEnglish() ? TEXT("S_en") : TEXT("S_vo"), FCrc::StrCrc32(*Line));
	const FString Path = TEXT("/Game/Suara/") + Name;
	if (!FPackageName::DoesPackageExist(Path))
	{
		UE_LOG(LogRdt, Verbose, TEXT("RDT_BISU|%.2f|%s"), World->GetWorld()->GetAudioTimeSeconds(), *Line);
		return nullptr;
	}
	// Dipakai untuk teks di video promosi: -LogCmds="LogRdt Verbose".
	UE_LOG(LogRdt, Verbose, TEXT("RDT_UCAP|%.2f|%s"), World->GetWorld()->GetAudioTimeSeconds(), *Line);
	USoundBase* Sound = Load<USoundBase>(Path + TEXT(".") + Name);
	// Semua ucapan terdengar dari tengah, sama keras dan tanpa gema. Kalau ikut sisi tokohnya, separuh kalimat pelan di satu telinga.
	return Sound ? UGameplayStatics::SpawnSound2D(World, Sound, FMath::Max(Volume, 0.001f), 1.0f, 0.0f, nullptr, false, true) : nullptr;
}

UAudioComponent* RdtAsset::Loop(const UObject* World, const FString& Name)
{
	USoundBase* Sound = Load<USoundBase>(FString::Printf(TEXT("/Game/Suara/S_%s.S_%s"), *Name, *Name));
	UAudioComponent* Audio = Sound ? Start(World, Sound, 1.0f, 1.0f, false) : nullptr;
	if (Audio)
	{
		Audio->bIsVirtualized = true;
		Audio->SetVolumeMultiplier(0.001f);
	}
	return Audio;
}
