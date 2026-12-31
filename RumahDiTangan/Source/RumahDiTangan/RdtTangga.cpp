// Kirana memanjat tangga tali di dalam rumah: memegang begitu ia berjalan ke tangganya, lalu naik dengan arah jalan. Tidak ada tombol yang memindahkannya.

#include "RdtCharacters.h"
#include "RdtBody.h"
#include "HouseStateSubsystem.h"
#include "RdtMath.h"
#include "RdtSound.h"
#include "RdtGameMode.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"

namespace
{
	/** Jarak badan ke talinya, cm. */
	constexpr double ToRope = 31.0;
	/** Anak tangganya tiap sekian cm. */
	constexpr double RungStep = 30.0;
	/** Detik untuk mengangkat badan melewati bibirnya. */
	constexpr double Heave = 0.55;
	/** Tengah kapsul di atas telapak kaki. */
	constexpr double Waist = 98.0;
	/** Letak anak tangga di SM_TanggaTali, diukur dari ujung atasnya: yang teratas, jaraknya, dan banyaknya. Sama dengan tangga_tali di Tools/buat_jelajah.py. */
	constexpr double FirstRung = -26.0, RungPitch = 28.5;
	constexpr int32 RungCount = 10;

	/** Tangga tali yang tergantung paling dekat dengan titik itu. */
	UStaticMeshComponent* FindRope(const UWorld* World, const FVector& Foot)
	{
		UStaticMeshComponent* Best = nullptr;
		double Nearest = 70.0;
		for (const AActor* Actor : TActorRange<AActor>(World))
		{
			for (UStaticMeshComponent* Part : TInlineComponentArray<UStaticMeshComponent*>(Actor))
			{
				const double Far = FVector::Dist2D(Part->GetComponentLocation(), Foot);
				if (Far < Nearest && Part->IsVisible() && Part->GetComponentLocation().Z > Foot.Z && GetNameSafe(Part->GetStaticMesh()) == TEXT("SM_TanggaTali"))
				{
					Nearest = Far;
					Best = Part;
				}
			}
		}
		return Best;
	}
}

void AKiranaCharacter::TakeLadder(const FVector& Foot, double Top, const FVector& Land, double Yaw, TFunction<void()> Then)
{
	Rungs = FRungs();
	Rungs.bOn = true;
	Rungs.Foot = Foot;
	Rungs.Top = Top;
	Rungs.Land = Land;
	Rungs.Yaw = Yaw;
	Rungs.Then = MoveTemp(Then);
	Rungs.Rope = FindRope(GetWorld(), Foot);
	bGripping = false;
	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->SetMovementMode(MOVE_None);
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	RdtAsset::Play(this, TEXT("pegang"), 0.6f);
}

void AKiranaCharacter::ComeDown(const FVector& Foot, double From, double Yaw)
{
	TakeLadder(Foot, From + 200.0, Foot, Yaw);
	Rungs.bDown = true;
	Rungs.Along = From;
	const FRotator Facing(0.0, Yaw, 0.0);
	SetActorLocationAndRotation(Foot - Facing.Vector() * ToRope + FVector(0.0, 0.0, From + Waist), Facing, false, nullptr, ETeleportType::TeleportPhysics);
}

void AKiranaCharacter::DropLadder()
{
	if (!Rungs.bOn)
	{
		return;
	}
	Rungs.bOn = false;
	Rungs.Rest = 0.9;
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	GetCharacterMovement()->SetMovementMode(MOVE_Falling);
}

bool AKiranaCharacter::ClimbLadder(const FRdtInput& Input, float DeltaTime)
{
	ARdtGameMode* Game = GetWorld()->GetAuthGameMode<ARdtGameMode>();
	if (!Rungs.bOn)
	{
		Rungs.Rest = FMath::Max(0.0, Rungs.Rest - DeltaTime);
		const FVector Toward = GetLastMovementInputVector();
		return Rungs.Rest <= 0.0 && Out == EOut::None && Toward.Size2D() > 0.5 && Game && Game->WalkThrough(FVector2D(Toward).GetSafeNormal());
	}
	if (Out != EOut::None)
	{
		DropLadder();
		return false;
	}
	const FRotator Facing(0.0, Rungs.Yaw, 0.0);
	const FVector Hold = Rungs.Foot - Facing.Vector() * ToRope;
	if (Rungs.Over >= 0.0)
	{
		Rungs.Over += DeltaTime / Heave;
		Rungs.Step += DeltaTime * 2.0;
		if (Rungs.Then)
		{
			// Kepalanya sudah lewat lubangnya. Ia terus naik sampai layarnya gelap, lalu muncul di ruangan atas.
			SetActorLocation(Hold + FVector(0.0, 0.0, Rungs.Top + Waist + 60.0 * Rungs.Over), false, nullptr, ETeleportType::TeleportPhysics);
			if (Rungs.Over >= 1.0)
			{
				const TFunction<void()> Then = MoveTemp(Rungs.Then);
				DropLadder();
				Then();
			}
			return true;
		}
		const double Up = FMath::SmoothStep(0.0, 0.65, Rungs.Over), Ahead = FMath::SmoothStep(0.4, 1.0, Rungs.Over);
		const FVector From = Hold + FVector(0.0, 0.0, Rungs.Top - 96.0 + Waist), To = Rungs.Land + FVector(0.0, 0.0, Waist + 1.0);
		SetActorLocationAndRotation(FVector(FMath::Lerp(From.X, To.X, Ahead), FMath::Lerp(From.Y, To.Y, Ahead), FMath::Lerp(From.Z, To.Z, Up)), Facing, false, nullptr, ETeleportType::TeleportPhysics);
		if (Rungs.Over >= 1.0)
		{
			DropLadder();
		}
		return true;
	}
	const double Before = Rungs.Along, End = Rungs.Then ? Rungs.Top : Rungs.Top - 96.0;
	Rungs.Along += (Rungs.bDown ? -210.0 : Input.Move.Y * (End > 400.0 ? 230.0 : 170.0)) * DeltaTime;
	const double Step = Rungs.Step;
	Rungs.Step += FMath::Abs(Rungs.Along - Before) / RungStep;
	if (FMath::FloorToInt32(Rungs.Step) != FMath::FloorToInt32(Step))
	{
		RdtAsset::Vary(this, TEXT("derit_halus"), 3, 0.22f, 0.0f, 1.5f);
	}
	if (Rungs.Along >= End)
	{
		Rungs.Over = 0.0;
		if (const APlayerController* Player = Cast<APlayerController>(GetController()); Rungs.Then && Player && Player->PlayerCameraManager)
		{
			Player->PlayerCameraManager->StartCameraFade(0.0f, 1.0f, float(Heave), FLinearColor(0.03f, 0.015f, 0.01f), false, true);
		}
	}
	SetActorLocationAndRotation(RdtMath::Ease(GetActorLocation(), Hold + FVector(0.0, 0.0, FMath::Clamp(Rungs.Along, 0.0, End) + Waist), DeltaTime, 16.0f), RdtMath::Ease(GetActorRotation(), Facing, DeltaTime, 14.0f), false, nullptr, ETeleportType::TeleportPhysics);
	if (Input.bJump || Rungs.Along < -4.0)
	{
		DropLadder();
		LaunchCharacter(-Facing.Vector() * (Input.bJump ? 150.0 : 60.0), true, true);
	}
	return true;
}

bool AKiranaCharacter::ActLadder(FRdtActing& Acting) const
{
	if (!Rungs.bOn)
	{
		return false;
	}
	const double Turn = Rungs.Step * UE_DOUBLE_PI, Wave = FMath::Sin(Turn);
	Acting = FRdtActing();
	Acting.bFloat = true;
	Acting.Sit = 1.0f;
	Acting.Pedal = 0.9f;
	Acting.Crank = Turn;
	Acting.Lean = FVector2D(-3.0, 4.0 * Wave);
	for (int32 Side = 0; Side < 2; ++Side)
	{
		const double Sign = Side ? -1.0 : 1.0;
		// Tali sampingnya lurus ke atas. Tangan yang satu meraih waktu yang lain menahan.
		Acting.Grab(Side, FVector(Sign * 17.0, ToRope, 112.0 + Sign * 14.0 * Wave), FVector(0.0, 1.0, 0.4), FVector(-Sign, 0.25, 0.0), 2.0, FVector::ZAxisVector);
	}
	const FTransform Space = GetMesh()->GetComponentTransform();
	if (Rungs.Over >= 0.0 && !Rungs.Then)
	{
		// Di bibirnya: kedua telapak menekan lantai atas, lalu badannya terangkat melewatinya.
		const FVector Ahead = FRotator(0.0, Rungs.Yaw, 0.0).Vector();
		for (int32 Side = 0; Side < 2; ++Side)
		{
			Acting.Hands[Side].Reset();
			Acting.Grips[Side].Reset();
			FVector Edge = Rungs.Foot + Ahead * 16.0;
			Edge.Z = Rungs.Land.Z;
			const FVector Near = Space.InverseTransformPosition(Edge) + FVector(Side ? -23.0 : 23.0, 0.0, 0.0);
			if (Rungs.Over < 0.72)
			{
				Acting.Press(Side, Near, FVector::YAxisVector, -FVector::ZAxisVector);
			}
		}
	}
	// Tali yang masih terurai belum punya anak tangga di bawah: tunggu sampai ujungnya dekat lantai.
	else if (const UStaticMeshComponent* Rope = Rungs.Rope.Get(); Rope && Rope->GetComponentTransform().TransformPosition(FVector(0.0, 0.0, FirstRung - RungPitch * (RungCount - 1))).Z < Rungs.Foot.Z + 90.0)
	{
		const FTransform Hang = Rope->GetComponentTransform();
		const double Pitch = RungPitch * Hang.GetScale3D().Z, Lowest = FirstRung - RungPitch * (RungCount - 1);
		const double Height = (Space.GetLocation().Z - Hang.TransformPosition(FVector(0.0, 0.0, Lowest)).Z) / Pitch;
		const double Mirror = FVector::DotProduct(Space.TransformVectorNoScale(FVector::XAxisVector), Hang.GetUnitAxis(EAxis::X)) < 0.0 ? -1.0 : 1.0;
		auto OnRope = [&](double Across, double Rung)
		{
			return Space.InverseTransformPosition(Hang.TransformPosition(FVector(Mirror * Across, 0.0, Lowest + RungPitch * Rung)));
		};
		for (int32 Side = 0; Side < 2; ++Side)
		{
			const double Sign = Side ? -1.0 : 1.0;
			double Swing = 0.0;
			// Kaki kiri dan tangan kanan pindah bersamaan. Di bawah anak tangga terakhir masih ada lantai.
			const double Tread = FMath::Clamp(RdtMath::HoldRung(Height, Side, Swing) + 1.0, -1.0, RungCount - 1.0);
			Acting.Feet[Side] = OnRope(Sign * 9.0, Tread) + FVector(0.0, -9.0 - 13.0 * Swing, 11.0 + 3.0 * Swing);
			const double Reach = FMath::Min(RdtMath::HoldRung(Height, 1 - Side, Swing) + 131.0 / Pitch, RungCount - 0.6);
			Acting.Grab(Side, OnRope(Sign * 17.0, Reach) - FVector(0.0, 9.0 * Swing, 0.0), FVector(0.0, 1.0, 0.4), FVector(-Sign, 0.25, 0.0), 2.4, FVector::ZAxisVector);
		}
	}
	Acting.Gaze = GetActorLocation() + FRotator(0.0, Rungs.Yaw, 0.0).Vector() * 60.0 + FVector(0.0, 0.0, 150.0);
	return true;
}
