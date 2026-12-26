// Celaka dan bangkit lagi: jatuh ke lubang, tercebur sungai, dan gepeng kena cakar.
// Tidak ada yang mati: rumah yang hidup menangkap Kirana, dan saudaranya menunggu. Memencet lompat berkali-kali mempercepatnya.
#include "GameFramework/CharacterMovementComponent.h"
#include "RdtBody.h"
#include "RdtCharacters.h"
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
	constexpr FOutTiming Timings[] = {{0.0, 0.0}, {1.55, 2.1}, {1.75, 2.1}, {0.60, 1.9}, {0.30, 1.6}};
	constexpr double MashGain = 0.085;
	/** Lama kain menutup dan membuka lagi. */
	constexpr double CloseTime = 0.45, OpenTime = 0.5;
	/** Kain membuka sesudah bagian lemparan ini. */
	constexpr double OpenFrom = 0.3;
}

void ARdtCharacter::GoOut(EOut Kind)
{
	if (Out != EOut::None || Kind == EOut::None)
	{
		return;
	}
	Out = Kind;
	OutTime = 0.0;
	Heal = 0.0;
	LandTime = -1.0;
	MashTime = 10.0;
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	RdtAsset::Play(GetWorld(), TEXT("kaget_") + Who, 0.9f);
	if (Kind == EOut::River || Kind == EOut::Squash)
	{
		const FVector Speed = Movement->Velocity;
		Movement->StopMovementImmediately();
		Movement->SetMovementMode(MOVE_None);
		Drifting.Enter(GetActorLocation(), Speed);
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
		Heal += MashGain;
		MashTime = 0.0;
		RdtAsset::Play(GetWorld(), TEXT("ui_lanjut"), 0.5f, 0.9f + 0.6f * float(FMath::Min(Heal, 1.0)));
	}
}

double ARdtCharacter::GetShut() const
{
	if (IsLeaping())
	{
		return FMath::Clamp(1.0 - (LeapTime - OpenFrom * LeapSpan) / OpenTime, 0.0, 1.0);
	}
	// Kain menutup setelah gerak celakanya terlihat. Yang gepeng dan pusing tidak ditutup: justru itu yang lucu.
	return Out == EOut::Pit || Out == EOut::River ? FMath::Clamp((OutTime - Timings[int32(Out)].Lead) / CloseTime, 0.0, 1.0) : FMath::Clamp(1.0 - RiseTime / OpenTime, 0.0, 1.0) * (bCovered ? 1.0 : 0.0);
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
	// Kainnya sudah mulai membuka di tengah lemparan.
	RiseTime = bFlown ? LeapTime - OpenFrom * LeapSpan : 0.0;
	bCovered = Before == EOut::Pit || Before == EOut::River;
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
	if (Before != EOut::Dizzy)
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
	// Mendarat keras di dasar lubang: gepeng sekejap, lalu terduduk melihat bintang.
	const bool bSplat = Out == EOut::Pit && LandTime >= 0.0 && LandTime < 0.16;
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
		Tip(FMath::Lerp(LeapTip, 360.0, FMath::SmoothStep(0.05, 0.86, Share)), TipSide * (1.0 - Share));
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
	if (Out == EOut::Squash || Out == EOut::Dizzy)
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
			Acting.Flail = Acting.Kick = 1.0f;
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
	case EOut::Squash:
		Acting.Straddle = 6.0f;
		break;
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
