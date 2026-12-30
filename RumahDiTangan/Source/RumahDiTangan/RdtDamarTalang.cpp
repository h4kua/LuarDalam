// Damar di talang tebing: duduk meluncur seperti di perosotan, mengerem dengan sandal, dan terguling ke semak kalau rumahnya tersangkut.
#include "Camera/CameraTypes.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HouseCarried.h"
#include "HouseStateSubsystem.h"
#include "RdtBody.h"
#include "RdtCharacters.h"
#include "RdtGameMode.h"
#include "RdtGutter.h"
#include "RdtMath.h"
#include "RdtPad.h"
#include "RdtSound.h"

namespace
{
	/** Dari telapak ke tengah badan. */
	constexpr double Middle = 98.0;
	/** Kamera di belakang, sepanjang talangnya, dan cukup rendah untuk ikut lewat di bawah batang celah. */
	constexpr double Behind = 430.0, Above = 216.0 - ARdtGutter::Seat, Ahead = 420.0;
}

bool ADamarCharacter::EnterGutter()
{
	UHouseStateSubsystem* State = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	if (State->Beat != EStoryBeat::Talang || State->bTrail || State->bGutter || State->bAttic || !State->bCarried || State->bScene || !IsOnGround() || FVector::Dist2D(GetActorLocation(), ARdtGutter::GetMouth()) > 190.0)
	{
		return false;
	}
	State->bGutter = true;
	State->Gutter.Start(State->Gutter.Rest);
	StepFrom = GetActorLocation();
	StepIn = SlideSit = 0.0;
	RdtAsset::Vary(this, TEXT("bentur_logam"), 3, 0.35f, 0.0f, 0.8f);
	return true;
}

void ADamarCharacter::Slide(const FRdtInput& Input, float DeltaTime)
{
	UHouseStateSubsystem* State = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	FGutterSim& Sim = State->Gutter;
	AHouseCarried* House = State->House.Get();
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	PeekAlpha = PeekHold = 0.0f;
	GetMesh()->SetOwnerNoSee(false);
	if (!bSliding)
	{
		bSliding = true;
		Movement->StopMovementImmediately();
		Movement->SetMovementMode(MOVE_None);
		GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	}
	StepIn = FMath::Min(1.0, StepIn + DeltaTime / 0.55);
	// Kakinya masuk dulu, baru pantatnya turun. Waktu terguling ia tidak lagi duduk.
	SlideSit = FMath::Clamp(SlideSit + (Sim.Phase == FGutterSim::EPhase::Fall ? -DeltaTime / 0.2 : StepIn >= 0.75 ? DeltaTime / 0.5 : 0.0), 0.0, 1.0);
	FGutterInput Now;
	// Stik jalan dan stik miring sama-sama berlaku: badannya memang satu.
	Now.Lean = FMath::Clamp(Input.Move.X + Input.Tilt.X, -1.0, 1.0);
	Now.bBrake = Input.Move.Y < -0.4;
	Now.bPush = Input.Move.Y > 0.4 && SlideSit >= 1.0;
	Now.Kirana = State->GetKiranaFeet().X;
	SlideLean = RdtMath::Ease(SlideLean, Now.Lean, DeltaTime, 9.0);
	SlideShove = RdtMath::Ease(SlideShove, Now.bPush && Sim.Phase == FGutterSim::EPhase::Rest ? 1.0 : 0.0, DeltaTime, 8.0);
	if (!State->bScene)
	{
		Sim.Advance(DeltaTime, Now);
	}
	State->bPeeking = false;
	const double Shake = Sim.Phase == FGutterSim::EPhase::Fall ? 9.0 * FMath::Exp(-1.6 * Sim.PhaseTime) * FMath::Sin(Sim.PhaseTime * 19.0) : 0.0;
	State->Tilt = FVector2D(Sim.Roll * FMath::Exp(Sim.Phase == FGutterSim::EPhase::Fall ? -1.2 * Sim.PhaseTime : 0.0) + Shake, 0.0);
	House->SetHoldAlpha(0.0f);
	HoldHouse(*House);

	const FVector Course = Sim.Way(Sim.Leg, Sim.S), Right = FVector::UpVector ^ Course.GetSafeNormal2D();
	FVector Spot = UHouseStateSubsystem::GutterOrigin + Sim.GetSpot() + FVector(0.0, 0.0, Middle);
	if (Sim.Phase == FGutterSim::EPhase::Fall)
	{
		if (const ARdtGutter* Gutter = ARdtGutter::Find(GetWorld()))
		{
			double Turn;
			Spot = Gutter->GetTumble(Turn) + FVector(0.0, 0.0, Middle);
		}
	}
	else
	{
		// Di tikungan badannya naik sedikit ke dinding talang.
		Spot += Right * (0.35 * Sim.GetFling()) - FVector(0.0, 0.0, ARdtGutter::Seat * FMath::SmoothStep(0.0, 1.0, SlideSit));
	}
	const double In = FMath::SmoothStep(0.0, 1.0, StepIn);
	const FVector Arc(0.0, 0.0, 26.0 * FMath::Sin(In * UE_DOUBLE_PI));
	const FRotator Facing(0.0, Course.Rotation().Yaw, 0.0);
	SetActorLocationAndRotation(FMath::Lerp(StepFrom, Spot, In) + Arc, RdtMath::Ease(GetActorRotation(), Facing, DeltaTime, 7.0f), false, nullptr, ETeleportType::TeleportPhysics);
	if (AController* Owning = GetController(); Owning && Input.Look.IsNearlyZero())
	{
		Owning->SetControlRotation(RdtMath::Ease(Owning->GetControlRotation(), FRotator(-10.0, Facing.Yaw, 0.0), DeltaTime, 3.2f));
	}
}

void ADamarCharacter::LeaveGutter(const FVector& Feet, double Yaw)
{
	GetWorld()->GetSubsystem<UHouseStateSubsystem>()->bGutter = false;
	bSliding = false;
	SlideSit = 0.0;
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	GetCharacterMovement()->SetMovementMode(MOVE_None);
	SetActorLocationAndRotation(Feet + FVector(0.0, 0.0, Middle), FRotator(0.0, Yaw, 0.0), false, nullptr, ETeleportType::TeleportPhysics);
}

bool ADamarCharacter::ActInGutter(FRdtActing& Acting, float DeltaTime)
{
	const UHouseStateSubsystem* State = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	if (!State->bGutter)
	{
		Acting.Lean.X += 26.0 * Stumble;
		Acting.Crouch += float(28.0 * Stumble);
		Acting.Kick = FMath::Max(Acting.Kick, float(0.7 * Stumble));
		return false;
	}
	const FGutterSim& Sim = State->Gutter;
	const double Time = GetWorld()->GetTimeSeconds(), Fast = FMath::Clamp(Sim.V / 700.0, 0.0, 1.0);
	const double In = FMath::SmoothStep(0.0, 1.0, StepIn);
	// Kaki bawaan animasinya mencari lantai yang tidak ada di talang, jadi dipakai pose diamnya sendiri.
	Acting.bPlant = false;
	Acting.bFloat = true;
	if (Sim.Phase == FGutterSim::EPhase::Fall)
	{
		const double Hit = FMath::SmoothStep(0.8, 1.1, Sim.PhaseTime);
		Acting.Kick = float(1.0 - Hit);
		Acting.Flail = 0.0f;
		Acting.Crouch = float(20.0 + 30.0 * Hit);
		Acting.Lean = FVector2D(FMath::Lerp(26.0 * FMath::Sin(Sim.PhaseTime * 9.0), -16.0, Hit), FMath::Lerp(22.0 * FMath::Cos(Sim.PhaseTime * 8.0), 8.0, Hit));
		return true;
	}
	// Duduk di dasar talang, kaki selonjor ke depan. Getaran sambungannya terasa di pantat dan lututnya.
	const double Sits = FMath::SmoothStep(0.0, 1.0, SlideSit);
	const double Hum = Fast * (1.3 * FMath::Sin(Time * 31.0) + 0.9 * FMath::Sin(Time * 19.0));
	SlideHeel = RdtMath::Ease(SlideHeel, Sim.bBraking ? 1.0 : 0.0, double(DeltaTime), 9.0);
	Acting.Sit = float(Sits);
	Acting.Pedal = 0.0f;
	Acting.Crouch = float((1.0 - Sits) * In * 26.0);
	// Badan rebah ke belakang mengikuti laju, makin rebah waktu tumit menahan, dan mengayun ke depan waktu mendorong lepas.
	Acting.Lean = FVector2D(Sits * (-3.0 - 4.0 * Fast - 7.0 * SlideHeel + 13.0 * SlideShove * FMath::Sin(Time * 6.0) + 0.5 * Hum), -In * (12.0 * SlideLean + 0.35 * Sim.Roll));
	const FVector Course = Sim.Way(Sim.Leg, Sim.S);
	const double Slope = Course.Z / FMath::Max(1.0e-3, Course.Size2D());
	for (int32 Side = 0; Side < 2; ++Side)
	{
		// Kaki di sisi condongnya menekan dinding talang, dan keduanya menjejak kalau mengerem.
		const double Flank = Side ? -1.0 : 1.0, Press = FMath::Max(0.0, -Flank * SlideLean);
		const double Reach = FMath::Lerp(47.0 - 3.0 * Side + 1.2 * FMath::Sin(Time * 2.3 + 2.0 * Side), 37.0, FMath::Max(SlideHeel, 0.8 * SlideShove));
		Acting.Feet[Side] = FVector(Flank * (15.0 + 7.0 * Press + 5.0 * SlideHeel), Reach, ARdtGutter::Seat + 10.0 + Slope * Reach + 5.0 * Press + (1.0 - SlideHeel) * FMath::Max(0.0, Hum));
	}
	const FVector Look = UHouseStateSubsystem::GutterOrigin + Sim.At(Sim.Leg, Sim.S + 500.0) + FVector(0.0, 0.0, 50.0);
	Acting.Gaze = Look;
	return true;
}

void ADamarCharacter::SlideCamera(float DeltaTime, FMinimalViewInfo& View)
{
	const UHouseStateSubsystem* State = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	SlideView = FMath::FInterpConstantTo(SlideView, bSliding ? 1.0f : 0.0f, DeltaTime, 1.4f);
	if (SlideView <= 0.0f)
	{
		return;
	}
	const FGutterSim& Sim = State->Gutter;
	const auto Track = [&Sim](double S)
	{
		// Sebelum dudukan, jalurnya diteruskan lurus ke belakang.
		const double Long = Sim.GetLeg(Sim.Leg).Long;
		const FVector Extra = S < 0.0 ? Sim.Way(Sim.Leg, 0.0) * S : S > Long ? Sim.Way(Sim.Leg, Long) * (S - Long) : FVector::ZeroVector;
		return UHouseStateSubsystem::GutterOrigin + Sim.At(Sim.Leg, FMath::Clamp(S, 0.0, Long)) + Extra;
	};
	const bool bFalls = Sim.Phase == FGutterSim::EPhase::Fall;
	const FVector From = Track(Sim.S - Behind) + FVector(0.0, 0.0, Above + (bFalls ? 60.0 : 0.0));
	const FVector Aim = bFalls ? GetActorLocation() : Track(Sim.S + Ahead) + FVector(0.0, 0.0, 105.0 - 0.8 * ARdtGutter::Seat);
	// Di tikungan balik dudukan, kameranya memutar, tidak meloncat.
	if (SlideFrom.IsZero())
	{
		SlideFrom = From;
		SlideAim = Aim;
	}
	const double Pull = Sim.Phase == FGutterSim::EPhase::Rest ? 2.6 : bFalls ? 3.5 : 9.0;
	SlidePull = RdtMath::Ease(SlidePull, Pull, DeltaTime, 1.5);
	const FVector Moved = (Sim.Phase == FGutterSim::EPhase::Ride ? Sim.Way(Sim.Leg, Sim.S) * Sim.V * DeltaTime : FVector::ZeroVector);
	SlideFrom = RdtMath::Ease(SlideFrom + Moved, From, DeltaTime, SlidePull);
	SlideAim = RdtMath::Ease(SlideAim + Moved, Aim, DeltaTime, SlidePull);
	// Untuk memeriksa pose dari samping: -RdtSamping.
	static const bool bAside = FParse::Param(FCommandLine::Get(), TEXT("RdtSamping"));
	if (bAside)
	{
		View.Location = GetActorLocation() + GetActorRightVector() * 230.0 + GetActorForwardVector() * 170.0 + FVector(0.0, 0.0, 130.0);
		View.Rotation = (GetActorLocation() - View.Location).Rotation();
		return;
	}
	const double Blend = FMath::SmoothStep(0.0f, 1.0f, SlideView);
	View.Location = FMath::Lerp(View.Location, SlideFrom, Blend);
	View.Rotation = FQuat::Slerp(View.Rotation.Quaternion(), (SlideAim - SlideFrom).Rotation().Quaternion(), Blend).Rotator();
	View.FOV = FMath::Lerp(View.FOV, float(78.0 + 8.0 * FMath::Clamp(Sim.V / 900.0, 0.0, 1.0)), float(Blend));
	if (!bSliding && SlideView <= 0.02f)
	{
		SlideFrom = FVector::ZeroVector;
	}
}
