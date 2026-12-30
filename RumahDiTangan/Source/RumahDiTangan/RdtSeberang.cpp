// Menyeberangi lereng longsor: Damar melompat dari bongkah ke bongkah dan bergantung di rumahnya, Kirana duduk di bubungan melempar kait dan menahan talinya.
#include "Camera/CameraTypes.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HouseCarried.h"
#include "HouseStateSubsystem.h"
#include "RdtBody.h"
#include "RdtCharacters.h"
#include "RdtInput.h"
#include "RdtLereng.h"
#include "RdtMath.h"
#include "RdtPad.h"
#include "RdtPuffs.h"
#include "RdtSound.h"
#include "RdtTilt.h"

namespace
{
	constexpr double Middle = 96.0;
	/** Puncak genting bubungannya, cm rumah. */
	constexpr double RidgeTop = 582.0;
	/** Lama memanjat dari bergantung ke bongkahnya. */
	constexpr double LiftLong = 0.75;
}

void ADamarCharacter::ClimbTo(const FVector& Feet)
{
	SlopeLift = 0.0;
	SlopeFrom = GetActorLocation();
	SlopeTo = Feet + FVector(0.0, 0.0, Middle + 4.0);
}

bool ADamarCharacter::KeepsHouse() const
{
	const UHouseStateSubsystem* State = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	return State->Beat == EStoryBeat::Lereng && !State->bTrail && State->bCarried;
}

void ADamarCharacter::Cross(const FRdtInput& Input, float DeltaTime)
{
	UHouseStateSubsystem* State = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	AHouseCarried& Home = *State->House;
	FLerengSim& Sim = State->Lereng;
	FLerengInput& Now = State->LerengNow;
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	State->bPeeking = false;
	PeekAlpha = PeekHold = 0.0f;
	GetMesh()->SetOwnerNoSee(false);
	Home.SetHoldAlpha(0.0f);
	HoldHouse(Home);
	GetBody()->Balance = GetBody()->HoldAlpha;

	const FVector Feet = GetActorLocation() - UHouseStateSubsystem::LerengOrigin - FVector(0.0, 0.0, Middle);
	const bool bHangs = Sim.Hanging >= 0.0;
	// Tali yang ditahan menarik sisi depan rumahnya, jadi rumahnya mendongak ke arah akarnya.
	const FVector2D Lean = Sim.bHolding ? FVector2D(0.0, bHangs ? -9.0 : -5.0) : FVector2D::ZeroVector;
	State->Tilt = RdtTilt::StepTilt(State->Tilt, Out == EOut::None ? Lean : FVector2D::ZeroVector, DeltaTime);
	Movement->JumpZVelocity = float(FLerengSim::Hop);
	Movement->AirControl = 0.35f;
	Movement->MaxWalkSpeed = float(FLerengSim::RunSpeed);
	Movement->bOrientRotationToMovement = true;

	if (SlopeLift >= 0.0)
	{
		// Kakinya mencari tepi bongkahnya, lalu badannya diayun naik.
		SlopeLift = FMath::Min(1.0, SlopeLift + DeltaTime / LiftLong);
		const double Up = FMath::SmoothStep(0.0, 0.7, SlopeLift), Over = FMath::SmoothStep(0.3, 1.0, SlopeLift);
		SetActorLocation(FVector(FMath::Lerp(SlopeFrom.X, SlopeTo.X, Over), FMath::Lerp(SlopeFrom.Y, SlopeTo.Y, Over), FMath::Lerp(SlopeFrom.Z, SlopeTo.Z, Up) + 26.0 * FMath::Sin(Over * UE_DOUBLE_PI)), false, nullptr, ETeleportType::TeleportPhysics);
		if (SlopeLift >= 1.0)
		{
			SlopeLift = -1.0;
			Movement->SetMovementMode(MOVE_Falling);
			Movement->Velocity = FVector(0.0, 0.0, -60.0);
		}
		Now.X = GetActorLocation().X - UHouseStateSubsystem::LerengOrigin.X;
		Now.Z = 0.0;
		Now.bGround = Now.bClimb = false;
		return;
	}
	Now.X = Feet.X;
	Now.Z = Feet.Z;
	Now.bGround = IsOnGround();
	SlopeAir = Now.bGround ? 0.0 : SlopeAir + DeltaTime;
	Now.bClimb = bHangs && Input.bJump;
	Now.bDown = Out != EOut::None || (State->Kirana.IsValid() && State->Kirana->IsDown());
	if (bHangs)
	{
		if (Movement->MovementMode != MOVE_None)
		{
			Movement->StopMovementImmediately();
			Movement->SetMovementMode(MOVE_None);
			SlopeSway = 1.0;
		}
		// Berayun seperti bandul di bawah talinya, makin pelan. Tiap tarikan mengangkatnya sedikit.
		SlopeSway *= FMath::Exp(-0.55 * DeltaTime);
		const FVector Hang = UHouseStateSubsystem::LerengOrigin + FVector(Sim.HangX + 34.0 * SlopeSway * FMath::Sin(Sim.Hanging * 3.4), 0.0, -112.0 + 19.0 * Sim.Climbed + Middle);
		const FVector Here = GetActorLocation();
		SetActorLocation(RdtMath::Ease(Here, FVector(Hang.X, FMath::Clamp(Here.Y, UHouseStateSubsystem::LerengOrigin.Y - 90.0, UHouseStateSubsystem::LerengOrigin.Y + 90.0), Hang.Z), DeltaTime, 7.0f), false, nullptr, ETeleportType::TeleportPhysics);
		if (Input.bJump)
		{
			RdtAsset::Vary(this, TEXT("derit_halus"), 3, 0.4f, 0.0f, 0.8f + 0.08f * float(Sim.Climbed));
			RdtPad::Rumble(this, 0.3f, 0.08f);
		}
		return;
	}
	if (Movement->MovementMode == MOVE_None && Out == EOut::None)
	{
		Movement->SetMovementMode(MOVE_Falling);
	}
	if (Sim.On >= 0 && FLerengSim::GetSlabs()[Sim.On].Kind == ESlab::Rolls && Now.bGround && Out == EOut::None)
	{
		// Batangnya berputar ke arah lembah dan membawa kakinya.
		AddActorWorldOffset(FVector(0.0, (Sim.bEasy ? 55.0 : 78.0) * DeltaTime, 0.0), true);
	}
	Drift(Input);
	MoveByCamera(Input.Move);
	if (!Input.bJump)
	{
		return;
	}
	int32 Here = -1;
	while (FLerengSim::GetSlabs().IsValidIndex(Here + 1) && FLerengSim::GetSlabs()[Here + 1].From - 40.0 < Feet.X)
	{
		++Here;
	}
	const FVector Wish = GetLastMovementInputVector();
	if (Sim.CanPull(Feet.X) && SlopeAir < 0.14 && Wish.X > 0.2)
	{
		// Rumahnya ditarik ke depan, dan ia ikut terbawa. Menyampingnya cukup untuk sampai ke tengah bongkah berikutnya.
		const TArray<FSlab>& Slabs = FLerengSim::GetSlabs();
		double Side = 0.0;
		for (const FSlab& One : Slabs)
		{
			if (One.From > Feet.X)
			{
				Side = One.Y;
				break;
			}
		}
		LaunchCharacter(FVector(FLerengSim::PullSpeed, FMath::Clamp((Side - Feet.Y) / 0.8, -120.0, 120.0), FLerengSim::PullHop), true, true);
		RdtAsset::Play(this, TEXT("lompat_damar"), 0.7f, 0.95f);
		RdtAsset::Play(this, TEXT("jepret"), 0.45f, 0.7f);
		ARdtPuffs::Dust(GetWorld(), GetActorLocation() - FVector(0.0, 0.0, 90.0), FVector(26.0, 26.0, 4.0), 8, 11.0f, 130.0f);
		RdtPad::Rumble(this, 0.4f, 0.15f);
		RdtPad::Rumble(State->Kirana.Get(), 0.5f, 0.25f);
		return;
	}
	if (FLerengSim::IsWide(Here))
	{
		// Kelonggaran sesudah kakinya lepas dari tepi cuma untuk celah biasa.
		EdgeTime = 0.0;
	}
	PressJump();
}

bool ADamarCharacter::ActSlope(FRdtActing& Acting) const
{
	const UHouseStateSubsystem* State = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	if (State->Beat != EStoryBeat::Lereng || State->bTrail || State->bScene)
	{
		return false;
	}
	const FLerengSim& Sim = State->Lereng;
	const double Time = GetWorld()->GetTimeSeconds();
	if (SlopeLift >= 0.0)
	{
		const double Tuck = FMath::Sin(SlopeLift * UE_DOUBLE_PI);
		Acting.bFloat = true;
		Acting.bPlant = false;
		Acting.Sit = float(0.7 * Tuck);
		Acting.Lean = FVector2D(16.0 * Tuck, 0.0);
		return true;
	}
	if (Sim.Hanging >= 0.0)
	{
		// Dua tangannya tetap di dasar rumah, dan rumahnya yang digantung talinya. Kakinya menendang mencari pijakan.
		Acting.bFloat = true;
		Acting.bPlant = false;
		Acting.Kick = 0.75f;
		Acting.Lean = FVector2D(-11.0 * SlopeSway * FMath::Cos(Sim.Hanging * 3.4), 4.0 * FMath::Sin(Time * 2.1));
		Acting.Gaze = GetActorLocation() + FVector(140.0, 0.0, 60.0);
		return true;
	}
	if (!IsOnGround() && Sim.bHolding && Out == EOut::None)
	{
		// Ditarik dari atas: badannya tertinggal di belakang rumahnya.
		Acting.bFloat = true;
		Acting.Kick = 0.45f;
		Acting.Lean = FVector2D(-15.0, 0.0);
		return true;
	}
	if (Sim.On >= 0 && FLerengSim::GetSlabs()[Sim.On].Kind == ESlab::Rolls)
	{
		// Menjaga imbang di batang yang berputar.
		Acting.Straddle = 5.0f;
		Acting.Crouch = 7.0f;
		Acting.Lean.Y += 5.0 * FMath::Sin(Time * 4.0);
	}
	return false;
}

void AKiranaCharacter::SitOnRidge(bool bSits)
{
	bOnRidge = bSits;
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	if (!bSits)
	{
		return;
	}
	Movement->StopMovementImmediately();
	Movement->SetMovementMode(MOVE_None);
	const FVector Spot = UHouseStateSubsystem::InteriorOrigin + FVector(ARdtLereng::Seat.X, ARdtLereng::Seat.Y, RidgeTop + Middle - GetHip() + 6.0);
	// Kakinya di sisi atap yang menghadap ke depan Damar. Menoleh sedikit ke sisi yang dipilihnya.
	SetActorLocationAndRotation(Spot, FRotator(0.0, -90.0 + 14.0 * RidgeTurn, 0.0), false, nullptr, ETeleportType::TeleportPhysics);
}

bool AKiranaCharacter::Ridge(const FRdtInput& Input, float DeltaTime)
{
	UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	// Babaknya masih Lereng sampai jalan setapaknya habis, jadi yang sudah turun dari atap tidak boleh didudukkan lagi.
	if (!bOnRidge || House->Beat != EStoryBeat::Lereng || House->bTrail)
	{
		return false;
	}
	FLerengInput& Now = House->LerengNow;
	bGripping = false;
	Now.Aim = Input.Move.X < -0.4 ? -1 : Input.Move.X > 0.4 ? 1 : Now.Aim == 0 ? -1 : Now.Aim;
	Now.bThrow = Input.bInteract;
	Now.bHold = Input.bGrip || Input.bHold;
	RidgeTurn = RdtMath::Ease(RidgeTurn, double(Now.Aim), double(DeltaTime), 6.0);
	const FLerengSim& Sim = House->Lereng;
	RidgePull = RdtMath::Ease(RidgePull, Sim.bHolding ? 1.0 : 0.0, double(DeltaTime), 10.0);
	SitOnRidge(true);
	return true;
}

bool AKiranaCharacter::ActRidge(FRdtActing& Acting) const
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	if (!bOnRidge)
	{
		return false;
	}
	const FLerengSim& Sim = House->Lereng;
	const double Time = GetWorld()->GetTimeSeconds();
	Acting.bPlant = false;
	Acting.bFloat = true;
	Acting.Sit = 1.0f;
	const bool bRope = Sim.Hook == EHook::Bitten || Sim.Hook == EHook::Reels;
	if (bRope)
	{
		// Menggulung: tangannya bergantian. Menahan: badannya rebah ke belakang, dan gemetar waktu hampir tidak kuat.
		const double Haul = Sim.Hook == EHook::Reels ? FMath::Sin(Sim.HookTime * 15.0) : 0.0, Weak = Sim.bHolding ? FMath::Clamp((0.5 - Sim.Grip) * 2.0, 0.0, 1.0) : 0.0;
		Acting.Lean = FVector2D(7.0 - 27.0 * RidgePull + 2.2 * Weak * FMath::Sin(Time * 41.0) + 3.0 * Haul, 0.0);
		for (int32 Side = 0; Side < 2; ++Side)
		{
			const double Way = Side ? 1.0 : -1.0;
			Acting.Grab(Side, ARdtLereng::RopeHand + FVector(Side ? -4.0 : 4.0, 5.0 * Haul * Way, 2.5 * Way), FVector(0.0, 1.0, 0.0), FVector(0.0, 0.0, -1.0), 2.2);
		}
		if (Sim.Root >= 0)
		{
			Acting.Gaze = GetActorLocation() + GetActorForwardVector() * 300.0 + FVector(0.0, 0.0, 30.0);
		}
		return true;
	}
	const double Swing = Sim.GetSwing(), Fly = Sim.Hook == EHook::Flies ? FMath::Clamp(Sim.HookTime / 0.2, 0.0, 1.0) : 0.0;
	Acting.Lean = FVector2D(5.0 + 5.0 * Swing + 13.0 * Fly, 0.0);
	Acting.Hands[1] = ARdtLereng::GetSwingHand(Swing) + FVector(0.0, 16.0, 6.0) * Fly;
	// Tangan yang lain menopang di genting.
	Acting.Press(0, FVector(32.0, 6.0, float(GetHip()) - 2.0), FVector(0.4, 1.0, 0.0), FVector(0.0, 0.0, -1.0), 0.3);
	return true;
}

bool AKiranaCharacter::RidgeCamera(float DeltaTime, FMinimalViewInfo& View)
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	if (!bOnRidge || House->Beat != EStoryBeat::Lereng || House->bTrail || !House->House.IsValid())
	{
		return false;
	}
	// Dari belakang bubungan, di dunia yang sungguhan: Kirana sebesar jempol, dan lerengnya seluas-luasnya.
	const FVector Head = House->House->GetTilted().TransformPosition(FVector(ARdtLereng::Seat.X, 0.0, RidgeTop + 70.0));
	RidgeEye = RidgeEye.IsZero() || FVector::Dist(RidgeEye, Head) > 260.0 ? Head : RdtMath::Ease(RidgeEye, Head, DeltaTime, 14.0f);
	const FRotator Way(-11.0, 5.0 * RidgeTurn, 0.0);
	View.Location = RidgeEye - Way.Vector() * 27.0 + FVector(0.0, 0.0, 3.5);
	View.Rotation = Way;
	View.FOV = 76.0f;
	return true;
}
