// Celaka dan bangkit lagi: jatuh ke lubang, tercebur sungai, dan gepeng kena cakar.
// Yang celaka bangkit sendiri sesudah tiga puluh detik, dan memencet lompat berkali-kali mempercepatnya. Kalau pasangannya ikut celaka sebelum ia bangkit, bagiannya diulang dari awal (ARdtGameMode::CheckBoth).
#include "GameFramework/CharacterMovementComponent.h"
#include "HouseStateSubsystem.h"
#include "RdtBody.h"
#include "RdtCharacters.h"
#include "RdtGameMode.h"
#include "RdtPuffs.h"
#include "RdtRiver.h"
#include "RdtSound.h"

namespace
{
	/** Lead = gerak celakanya terlihat dulu, Heal = lama hatinya terisi kalau tidak dibantu tombol. */
	struct FOutTiming
	{
		double Lead, Heal;
	};
	constexpr FOutTiming Timings[] = {{0.0, 0.0}, {1.55, 30.0}, {1.75, 30.0}, {0.60, 30.0}, {0.30, 1.6}, {2.0, 30.0}, {0.5, 30.0}};
	// Dipencet lima kali sedetik, bangkitnya sekitar enam detik.
	constexpr double MashGain = 0.028;
	/** Lama kain menutup dan membuka lagi. */
	constexpr double CloseTime = 0.45, OpenTime = 0.5;
	/** Kain membuka sesudah bagian lemparan ini. */
	constexpr double OpenFrom = 0.3;
}

void ARdtCharacter::GoOut(EOut Kind, EHurt By)
{
	if (Out != EOut::None || Kind == EOut::None)
	{
		return;
	}
	Out = Kind;
	HurtBy = By;
	SteamAt = 0.0;
	OutTime = 0.0;
	Heal = 0.0;
	LandTime = -1.0;
	MashTime = 10.0;
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	RdtAsset::Play(GetWorld(), TEXT("kaget_") + Who, 0.9f);
	if (ARdtGameMode* Mode = GetWorld()->GetAuthGameMode<ARdtGameMode>(); Mode && Kind != EOut::Dizzy)
	{
		Mode->NoteScar(1);
	}
	if (Kind == EOut::River || Kind == EOut::Squash)
	{
		const FVector Speed = Movement->Velocity;
		Movement->StopMovementImmediately();
		Movement->SetMovementMode(MOVE_None);
		Drifting.Enter(GetActorLocation(), Speed);
	}
	if (Kind == EOut::Drown)
	{
		// Badannya melayang di air yang masih ada, lalu pelan-pelan turun.
		Movement->StopMovementImmediately();
		Movement->SetMovementMode(MOVE_None);
		ARdtPuffs::Splash(GetWorld(), GetActorLocation() + FVector(0.0, 0.0, 40.0), 40.0f, 18, 10.0f, 220.0f);
	}
	if (Kind == EOut::Faint)
	{
		const FVector Head = GetActorLocation() + FVector(0.0, 0.0, 60.0);
		if (By == EHurt::Soaked)
		{
			Wet = 38.0;
			ARdtPuffs::Splash(GetWorld(), Head, 46.0f, 26, 9.0f, 240.0f);
			RdtAsset::Play(GetWorld(), TEXT("cebur"), 0.8f, 0.9f);
		}
		// Yang di dalam rumah terpental sungguhan. Yang di atap mobil atau tergantung di balon tetap di pegangannya.
		if ((By == EHurt::Thrown || By == EHurt::Soaked) && Movement->IsMovingOnGround() && FVector::Dist2D(GetActorLocation(), UHouseStateSubsystem::InteriorOrigin) < 4000.0)
		{
			const FVector Shove = GetActorRightVector() * (FMath::RandBool() ? 1.0 : -1.0) - GetActorForwardVector() * 0.6;
			LaunchCharacter(Shove.GetSafeNormal() * 260.0 + FVector(0.0, 0.0, 230.0), true, true);
			RdtAsset::Play(GetWorld(), TEXT("bentur_lunak0"), 0.8f, 0.85f);
		}
		else if (By == EHurt::Blow)
		{
			ARdtPuffs::Dust(GetWorld(), Head, FVector(14.0, 14.0, 6.0), 6, 7.0f, 90.0f);
		}
	}
	if (Kind == EOut::Squash)
	{
		RdtAsset::Play(GetWorld(), TEXT("bentur_lunak0"), 0.9f, 0.7f);
	}
}

void ARdtCharacter::Mash()
{
	if (Out != EOut::None && OutTime > Timings[int32(Out)].Lead * 0.5)
	{
		Heal += Out == EOut::Dizzy ? 0.085 : MashGain;
		MashTime = 0.0;
		RdtAsset::Play(GetWorld(), TEXT("ui_lanjut"), 0.5f, 0.9f + 0.6f * float(FMath::Min(Heal, 1.0)));
	}
}

double ARdtCharacter::GetHealLeft() const
{
	return Out == EOut::None ? 0.0 : FMath::Max(0.0, 1.0 - Heal) * Timings[int32(Out)].Heal;
}

double ARdtCharacter::GetShut() const
{
	if (IsLeaping())
	{
		return FMath::Clamp(1.0 - (LeapTime - OpenFrom * LeapSpan) / OpenTime, 0.0, 1.0);
	}
	// Kain menutup setelah gerak celakanya terlihat. Yang gepeng dan pusing tidak ditutup: justru itu yang lucu.
	return Out == EOut::Pit || Out == EOut::River || Out == EOut::Drown ? FMath::Clamp((OutTime - Timings[int32(Out)].Lead) / CloseTime, 0.0, 1.0) : FMath::Clamp(1.0 - RiseTime / OpenTime, 0.0, 1.0) * (bCovered ? 1.0 : 0.0);
}

void ARdtCharacter::Rise()
{
	if (Out == EOut::None)
	{
		return;
	}
	const EOut Before = Out;
	const bool bFlown = IsLeaping();
	Out = EOut::None;
	Wet = Before == EOut::River || Before == EOut::Drown ? 38.0 : Wet;
	// Kainnya sudah mulai membuka di tengah lemparan.
	RiseTime = bFlown ? LeapTime - OpenFrom * LeapSpan : 0.0;
	bCovered = Before == EOut::Pit || Before == EOut::River || Before == EOut::Drown;
	LeapTime = -1.0;
	Tip(0.0, 0.0);
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	const FVector Feet = GetActorLocation() - FVector(0.0, 0.0, 90.0);
	Stretch = -0.24f;
	StretchSpeed = 7.0f;
	if (bFlown)
	{
		Movement->SetMovementMode(MOVE_Falling);
		Movement->Velocity = FVector(0.0, 0.0, -270.0);
		return;
	}
	if (Before != EOut::Dizzy && Before != EOut::Faint)
	{
		Movement->StopMovementImmediately();
		Movement->SetMovementMode(MOVE_Falling);
		// Dilempar kembali ke atas, jadi bangkitnya melompat dan bukan muncul begitu saja.
		LaunchCharacter(FVector(0.0, 0.0, Before == EOut::Squash ? 300.0 : 330.0), true, true);
	}
	switch (Before)
	{
	case EOut::Pit:
		RdtAsset::Play(GetWorld(), TEXT("ptuih"), 0.9f, FMath::FRandRange(0.95f, 1.08f));
		ARdtPuffs::Dust(GetWorld(), Feet, FVector(34.0, 34.0, 6.0), 12, 13.0f, 130.0f);
		break;
	case EOut::River:
	case EOut::Drown:
		RdtAsset::Play(GetWorld(), TEXT("cebur"), 0.6f, 1.35f);
		ARdtPuffs::Splash(GetWorld(), Feet + FVector(0.0, 0.0, 60.0), 34.0f, 18, 6.0f, 230.0f);
		break;
	case EOut::Squash:
		RdtAsset::Play(GetWorld(), TEXT("boing"), 0.9f, 1.25f);
		ARdtPuffs::Dust(GetWorld(), Feet, FVector(40.0, 40.0, 4.0), 8, 10.0f, 110.0f);
		break;
	default:
		break;
	}
}

void ARdtCharacter::Recover()
{
	if (Out == EOut::None)
	{
		return;
	}
	const bool bHeld = Out != EOut::Dizzy && GetCharacterMovement()->MovementMode == MOVE_None;
	Out = EOut::None;
	RiseTime = 10.0;
	bCovered = false;
	LeapTime = -1.0;
	Tip(0.0, 0.0);
	Flat = 0.0;
	if (bHeld)
	{
		GetCharacterMovement()->SetMovementMode(MOVE_Falling);
	}
}

void ARdtCharacter::LeapTo(const FVector& Target, double Delay, double Extra)
{
	if (Out == EOut::None || IsLeaping())
	{
		return;
	}
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->StopMovementImmediately();
	Movement->SetMovementMode(MOVE_None);
	LeapTime = 0.0;
	LandTime = -1.0;
	LeapFrom = GetActorLocation();
	LeapTarget = Target;
	LeapDelay = Delay;
	LeapExtra = Extra;
	LeapTip = TipForward;
	LeapSpan = RdtRiver::GetLeapTime(LeapFrom, LeapTarget);
	const FVector Feet = LeapFrom - FVector(0.0, 0.0, 90.0);
	RdtAsset::Play(GetWorld(), TEXT("lompat_") + Who, 0.8f, 1.1f);
	if (Out == EOut::River)
	{
		RdtAsset::Play(GetWorld(), TEXT("cebur"), 0.8f, 1.2f);
		ARdtPuffs::Splash(GetWorld(), LeapFrom + FVector(0.0, 0.0, 12.0), 48.0f, 26, 18.0f, 400.0f);
	}
	else
	{
		// Rumahnya meludahkan Kirana keluar dari lubang.
		RdtAsset::Play(GetWorld(), TEXT("ptuih"), 0.9f, FMath::FRandRange(0.95f, 1.08f));
		ARdtPuffs::Dust(GetWorld(), Feet, FVector(34.0, 34.0, 6.0), 12, 13.0f, 130.0f);
	}
}

void ARdtCharacter::TickOut(float DeltaTime)
{
	RiseTime += DeltaTime;
	MashTime += DeltaTime;
	if (Wet > 0.0 && Out == EOut::None)
	{
		const double Before = Wet;
		Wet -= DeltaTime;
		// Menetes makin jarang.
		const double Gap = FMath::GetMappedRangeValueClamped(FVector2D(38.0, 0.0), FVector2D(0.16, 0.8), Wet);
		if (FMath::FloorToInt(Before / Gap) != FMath::FloorToInt(Wet / Gap))
		{
			ARdtPuffs::Splash(GetWorld(), GetActorLocation() + FVector(FMath::FRandRange(-16.0, 16.0), FMath::FRandRange(-16.0, 16.0), FMath::FRandRange(-40.0, 10.0)), 3.0f, 1, 2.6f, 14.0f);
		}
	}
	// Mendarat keras di dasar lubang: gepeng sekejap, lalu terduduk melihat bintang.
	const bool bSplat = Out == EOut::Pit && LandTime >= 0.0 && LandTime < 0.16 && !KeepsHouse();
	Flat = FMath::FInterpConstantTo(Flat, Out == EOut::Squash ? 1.0 : bSplat ? 0.6 : 0.0, double(DeltaTime), Out == EOut::Squash || bSplat ? 16.0 : 5.0);
	if (Out == EOut::None)
	{
		return;
	}
	const FOutTiming& Timing = Timings[int32(Out)];
	OutTime += DeltaTime;
	if (IsLeaping())
	{
		LeapTime += DeltaTime;
		const double Share = FMath::Min(1.0, LeapTime / LeapSpan);
		SetActorLocation(RdtRiver::GetLeap(LeapFrom, LeapTarget, Share, LeapDelay, LeapExtra), false, nullptr, ETeleportType::TeleportPhysics);
		if (FVector::Dist2D(LeapFrom, LeapTarget) > 30.0)
		{
			const double Way = (LeapTarget - LeapFrom).Rotation().Yaw;
			SetActorRotation(FRotator(0.0, GetActorRotation().Yaw + FMath::Clamp(FMath::FindDeltaAngleDegrees(GetActorRotation().Yaw, Way), -540.0 * DeltaTime, 540.0 * DeltaTime), 0.0));
		}
		// Sekali jungkir balik, dan sudah tegak lagi sebelum mendarat.
		Tip(KeepsHouse() ? 0.0 : FMath::Lerp(LeapTip, 360.0, FMath::SmoothStep(0.05, 0.86, Share)), KeepsHouse() ? 0.0 : TipSide * (1.0 - Share));
		if (Share >= 1.0)
		{
			Rise();
		}
		return;
	}
	if (OutTime > Timing.Lead)
	{
		Heal += DeltaTime / Timing.Heal;
	}
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	if (Out == EOut::Pit)
	{
		if (LandTime >= 0.0)
		{
			LandTime += DeltaTime;
		}
		else if (Movement->IsMovingOnGround())
		{
			LandTime = 0.0;
			Movement->StopMovementImmediately();
			RdtAsset::Play(this, TEXT("bentur_lunak0"), 1.0f, 0.8f);
			ARdtPuffs::Dust(GetWorld(), GetActorLocation() - FVector(0.0, 0.0, 88.0), FVector(40.0, 40.0, 5.0), 14, 13.0f, 170.0f);
		}
	}
	if (Out == EOut::Pit && GetShut() >= 1.0 && Movement->MovementMode != MOVE_None)
	{
		// Rumah menangkapnya: tidak perlu jatuh lebih dalam lagi.
		Movement->StopMovementImmediately();
		Movement->SetMovementMode(MOVE_None);
	}
	if (Out == EOut::Drown)
	{
		// Tangannya masih menggapai ke atas sebentar, lalu badannya hanyut turun.
		AddActorWorldOffset(FVector(0.0, 0.0, -FMath::Clamp(OutTime - 0.7, 0.0, 1.0) * 26.0 * DeltaTime), true);
		if (IsHealed() && GetShut() >= 1.0)
		{
			Rise();
		}
	}
	if (Out == EOut::Faint && HurtBy == EHurt::Heat && (SteamAt -= DeltaTime) <= 0.0)
	{
		// Kepalanya mengepul dan keringatnya menetes, makin jarang sesudah ia mendingin.
		SteamAt = 0.16 + 0.5 * GetHeal();
		const FVector Head = GetActorLocation() + GetActorForwardVector() * 6.0 + FVector(0.0, 0.0, 34.0);
		ARdtPuffs::Steam(GetWorld(), Head, 2, 28.0f);
		ARdtPuffs::Splash(GetWorld(), Head, 12.0f, 1, 4.0f, 60.0f);
	}
	if (Out == EOut::Squash || Out == EOut::Dizzy || Out == EOut::Faint)
	{
		if (OutTime > Timing.Lead && IsHealed())
		{
			Rise();
		}
	}
}

void ARdtCharacter::ActOut(FRdtActing& Acting)
{
	Acting.Gaze.Reset();
	if (IsLeaping())
	{
		// Lutut ditekuk waktu berputar, lalu tangan dan kakinya membuka mencari tanah.
		const double Share = LeapTime / LeapSpan, Tuck = FMath::Sin(FMath::Clamp(Share / 0.86, 0.0, 1.0) * UE_DOUBLE_PI);
		Acting.Lean = FVector2D::ZeroVector;
		Acting.Sit = float(0.75 * Tuck);
		Acting.Flail = float(1.0 - 0.6 * Tuck);
		Acting.Kick = float(0.8 * (1.0 - Tuck));
		return;
	}
	switch (Out)
	{
	case EOut::Pit:
		if (LandTime < 0.0)
		{
			Acting.Flail = KeepsHouse() ? 0.0f : 1.0f;
			Acting.Kick = 1.0f;
			break;
		}
		if (KeepsHouse())
		{
			// Terbenam di lumpur: rumahnya tetap diangkat tinggi, badannya meronta pelan mencari pijakan.
			Acting.Kick = 0.35f;
			Acting.Lean = FVector2D(5.0 * FMath::Sin(LandTime * 2.3), 5.0 * FMath::Sin(LandTime * 1.7));
			break;
		}
		// Terduduk lemas, kepala dan badannya berputar pelan.
		Acting.Sit = float(FMath::Clamp((LandTime - 0.12) * 5.0, 0.0, 1.0));
		Acting.Lean = FVector2D(9.0 + 7.0 * FMath::Cos(LandTime * 6.5), 10.0 * FMath::Sin(LandTime * 6.5)) * Acting.Sit;
		Acting.Hands[0] = NearHead(FVector(17.0, 9.0, 4.0));
		break;
	case EOut::River:
	{
		// Menyelam, muncul megap-megap sambil melambai, lalu berenang gaya anjing melawan arus.
		const double Swim = Drifting.Swim, Beat = Drifting.Age * 6.4;
		Acting.Lean = FVector2D::ZeroVector;
		Acting.Crouch = 0.0f;
		Acting.Kick = float(1.0 - 0.25 * Swim);
		Acting.Flail = float(1.0 - Swim);
		for (int32 Side = 0; Side < 2 && Swim > 0.15; ++Side)
		{
			const double Phase = Beat + Side * UE_DOUBLE_PI, Sign = Side ? -1.0 : 1.0;
			// Menjulur ke depan di atas air, menekan ke bawah, lalu ditarik balik di dekat dada.
			Acting.Hands[Side] = NearHead(FVector(Sign * (21.0 + 5.0 * FMath::Sin(Phase)), 24.0 + 13.0 * FMath::Sin(Phase), 2.0 + 24.0 * FMath::Cos(Phase)));
		}
		Acting.Gaze = GetActorLocation() + GetActorForwardVector() * 230.0 + FVector(0.0, 0.0, 95.0 + 25.0 * FMath::Sin(Beat * 0.5));
		Tip(Drifting.GetPitch(), Drifting.GetRoll());
	}
		break;
	case EOut::Drown:
	{
		// Panik menggapai permukaan, lalu lemas: badan miring ke belakang, lengan terangkat hanyut.
		const double Limp = FMath::SmoothStep(0.6, 1.6, OutTime), Wave = OutTime * 2.2;
		Acting.bFloat = true;
		Acting.Flail = float(0.9 * (1.0 - Limp));
		Acting.Kick = float(FMath::Lerp(1.0, 0.12, Limp));
		if (Limp > 0.3)
		{
			for (int32 Side = 0; Side < 2; ++Side)
			{
				Acting.Hands[Side] = NearHead(FVector((Side ? -1.0 : 1.0) * (30.0 + 3.0 * FMath::Sin(Wave)), 12.0, 14.0 + 5.0 * FMath::Sin(Wave + Side)));
			}
		}
		Tip(-24.0 * Limp + 4.0 * FMath::Sin(Wave), 9.0 * Limp * FMath::Sin(Wave * 0.6));
		break;
	}
	case EOut::Squash:
		Acting.Straddle = 6.0f;
		break;
	case EOut::Faint:
	{
		// Di gorong-gorong tidak ada tempat untuk berdiri: ia tersungkur di tempatnya mendorong.
		const bool bLow = GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Beat == EStoryBeat::Gorong && IsA<ADamarCharacter>();
		const double Back = 1.0 - 0.6 * FMath::SmoothStep(0.8, 1.0, FMath::Min(Heal, 1.0));
		if (HurtBy == EHurt::Heat)
		{
			// Mundur kaget, terduduk, lalu mengipasi mukanya. Tangan yang lain menopang di belakang.
			const double Sat = FMath::SmoothStep(0.15, 0.6, OutTime) * Back, Fan = FMath::Sin(OutTime * 11.0);
			Acting.Flail = float(1.0 - FMath::SmoothStep(0.1, 0.45, OutTime));
			Acting.Kick = 0.0f;
			Acting.Sit = float(Sat);
			Acting.Lean = FVector2D(-15.0 + 2.0 * FMath::Sin(OutTime * 2.3), 3.0 * FMath::Sin(OutTime * 1.3)) * Sat;
			if (OutTime > 0.4)
			{
				Acting.Hands[0] = NearHead(FVector(12.0 + 7.0 * Fan, 24.0, -2.0 + 3.0 * Fan));
				Acting.Hands[1] = FVector(-27.0, -20.0, 30.0);
			}
			break;
		}
		if (HurtBy == EHurt::Thrown || HurtBy == EHurt::Soaked)
		{
			// Masih melayang: kaki dan tangannya kalang kabut. Sesudah jatuh terduduk memegangi kepala.
			const double Sat = FMath::SmoothStep(0.45, 0.75, OutTime) * Back;
			Acting.Flail = Acting.Kick = float(1.0 - FMath::SmoothStep(0.35, 0.6, OutTime));
			Acting.Sit = float(Sat);
			Acting.Lean = FVector2D(14.0 + 4.0 * FMath::Cos(OutTime * 2.6), 6.0 * FMath::Sin(OutTime * 2.6)) * Sat;
			if (OutTime > 0.6)
			{
				Acting.Hands[0] = NearHead(FVector(15.0, 7.0, 6.0));
				Acting.Hands[1] = NearHead(FVector(-15.0, 7.0, 6.0));
			}
			break;
		}
		// Lututnya lemas, dagunya jatuh ke dada, kedua lengannya menggantung. Hampir pulih: kepalanya terangkat lagi.
		const double Down = FMath::SmoothStep(0.0, 0.45, OutTime) * (1.0 - 0.6 * FMath::SmoothStep(0.8, 1.0, FMath::Min(Heal, 1.0))), Sag = FMath::Sin(OutTime * 1.7);
		Acting.Crouch = bLow ? 63.0f : float(34.0 * Down);
		Acting.Straddle = float(8.0 * Down);
		Acting.Lean = FVector2D(((bLow ? 44.0 : 26.0) + 2.5 * Sag) * Down, 5.0 * Sag * Down);
		Acting.Flail = Acting.Kick = Acting.Sit = 0.0f;
		for (int32 Side = 0; Side < 2; ++Side)
		{
			Acting.Hands[Side] = FVector((Side ? -1.0 : 1.0) * (24.0 + 1.5 * Sag), 16.0, 58.0 - 10.0 * Down);
		}
		// Tangan kanannya memegangi tempat yang kena.
		if (OutTime > 0.5)
		{
			Acting.Hands[0] = NearHead(FVector(10.0, 5.0, 14.0));
		}
		Acting.Gaze = GetActorLocation() + GetActorForwardVector() * 60.0 - FVector(0.0, 0.0, 60.0);
		break;
	}
	case EOut::Dizzy:
	{
		const double Ease = FMath::Clamp(1.3 - Heal, 0.0, 1.0);
		Acting.Lean = FVector2D(13.0 * FMath::Cos(OutTime * 8.0), 13.0 * FMath::Sin(OutTime * 8.0)) * Ease;
		Acting.Crouch = float(9.0 * Ease);
		break;
	}
	default:
		break;
	}
}
