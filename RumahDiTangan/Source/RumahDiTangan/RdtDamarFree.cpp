// Damar tanpa rumah di kepalanya: berlari, memanjat sulur, memantul di jamur, meluncur di tali, dan membidik ketapel.
#include "Camera/CameraTypes.h"
#include "RdtMath.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HouseStateSubsystem.h"
#include "RdtBody.h"
#include "RdtCharacters.h"
#include "RdtMend.h"
#include "RdtPuffs.h"
#include "RdtSound.h"
#include "RdtSpring.h"
#include "RdtTilt.h"
#include "RdtValley.h"

namespace
{
	constexpr float RunSpeed = 440.0f, AimWalkSpeed = 170.0f;
	constexpr float FreeJump = 465.0f;
	constexpr double ClimbSpeed = 165.0;
	/** Bidikan bertahan sekian detik setelah tombolnya dilepas, supaya sempat menekan P. */
	constexpr double AimHold = 1.6;
	/** Tengah badan di bawah tali luncur. */
	/** Tapak kaki ke tali: gagangnya 24 cm di bawah tali, setinggi rentangan lengannya. */
	/** Badannya menggantung di bawah dan sedikit di belakang gagang, jadi gagangnya di atas depan muka, bukan di belakang kepala. */
	constexpr double Hang = 101.0, HangBack = 31.0;
	/** Tempat berdiri setelah memanjat sampai bibir tebing. */
	const FVector ClimbExit(RdtMend::VineFoot.X, -2868.0, RdtMend::Base + 420.0 + 97.0);
	constexpr double MantleTime = 0.42;
}

void ADamarCharacter::Roam(const FRdtInput& Input, float DeltaTime)
{
	UHouseStateSubsystem* State = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	if (!State->Spring.bInside && !(State->Beat == EStoryBeat::Bak && State->Bak.bLoaded))
	{
		State->Tilt = RdtTilt::StepTilt(State->Tilt, FVector2D::ZeroVector, DeltaTime);
	}
	State->bPeeking = false;
	PeekHold = 0.0f;
	PeekAlpha = FMath::FInterpConstantTo(PeekAlpha, 0.0f, DeltaTime, 4.0f);
	// Kalau kameranya terdesak sampai ke kepala, badannya disembunyikan dulu dari layarnya sendiri.
	const bool bClose = CameraReach < 0.27;
	if (GetMesh()->bOwnerNoSee != bClose)
	{
		// Rambut, sarung, dan sandalnya ikut, supaya tidak tertinggal melayang.
		GetMesh()->SetOwnerNoSee(bClose);
		for (USceneComponent* Part : GetMesh()->GetAttachChildren())
		{
			if (UPrimitiveComponent* Worn = Cast<UPrimitiveComponent>(Part))
			{
				Worn->SetOwnerNoSee(bClose);
			}
		}
	}
	URdtBody* Body = GetBody();
	Body->HoldAlpha = FMath::FInterpConstantTo(Body->HoldAlpha, 0.0f, DeltaTime, 3.0f);
	Body->Balance = FMath::Min(Body->Balance, Body->HoldAlpha);
	ShotTime += DeltaTime;

	if (Way == EWay::Climb)
	{
		Climb(Input, DeltaTime);
		return;
	}
	if (Way == EWay::Zip)
	{
		Glide(Input, DeltaTime);
		return;
	}

	if (State->Spring.bInside && WorkInCave(Input, DeltaTime))
	{
		AimAlpha = 0.0f;
		return;
	}
	const bool bWantsAim = State->Beat == EStoryBeat::Kincir && State->Mend.bSling && (Input.bPeek || !Input.Tilt.IsNearlyZero());
	// Berlari membatalkan bidikan lebih cepat daripada diam.
	AimLeft = bWantsAim ? AimHold : FMath::Max(0.0, AimLeft - DeltaTime * (Input.Move.IsNearlyZero() ? 1.0 : 3.0));
	const bool bAims = AimLeft > 0.0 && Movement->IsMovingOnGround();
	AimAlpha = FMath::FInterpConstantTo(AimAlpha, bAims ? 1.0f : 0.0f, DeltaTime, 5.0f);
	if (bAims)
	{
		if (AController* Owning = GetController())
		{
			// Pelan di awal tekanan, supaya bidikan halus tetap mungkin dengan papan ketik.
			AimPush = bWantsAim && !Input.Tilt.IsNearlyZero() ? FMath::Min(1.0, AimPush + DeltaTime * 1.8) : 0.0;
			const FVector2D Turn = Input.Tilt.GetClampedToMaxSize(1.0) * FMath::Lerp(22.0, 78.0, AimPush) * DeltaTime;
			FRotator View = Owning->GetControlRotation();
			View.Yaw += Turn.X;
			View.Pitch = FMath::Clamp(FRotator::NormalizeAxis(View.Pitch) + Turn.Y, -50.0, 45.0);
			Owning->SetControlRotation(View);
		}
		SetActorRotation(FMath::RInterpConstantTo(GetActorRotation(), FRotator(0.0, GetControlRotation().Yaw, 0.0), DeltaTime, 700.0f));
	}
	Movement->bOrientRotationToMovement = !bAims;
	// Di dasar lembah yang gelap ia meraba. Begitu disorot Kirana, ia berani lari.
	Pace = RdtMath::Ease(Pace, State->Beat == EStoryBeat::Tempuran && !IsLitHere() ? 0.3 : State->BakNow.bTow ? 0.6 : 1.0, double(DeltaTime), 4.0);
	Movement->MaxWalkSpeed = (bAims ? AimWalkSpeed : RunSpeed) * Pace;
	Movement->JumpZVelocity = FreeJump;
	TOptional<FVector2D> Steer;
	const ARdtSpring* Cave = State->Spring.bInside ? ARdtSpring::Find(GetWorld()) : nullptr;
	const bool bPond = State->Beat == EStoryBeat::Tempuran && State->Confluence.Stage == EConfluence::Lily;
	if (State->Mend.bParked || Cave || bPond)
	{
		const FMendSim& M = State->Mend;
		TArray<RdtMend::FLanding, TInlineAllocator<5>> Landings;
		const FVector Sole = GetActorLocation() - FVector(0.0, 0.0, 96.0);
		if (Movement->IsMovingOnGround())
		{
			LeftFrom = -1;
		}
		// Pijakan yang baru saja ditinggalkan tidak ikut menarik, supaya lompatan ke tempat lain tidak diseret kembali.
		auto Offer = [&](int32 Key, const RdtMend::FLanding& Landing)
		{
			const FVector Off = Sole - Landing.Spot;
			if (Movement->IsMovingOnGround() && FMath::Abs(Off.X) < Landing.Half + 80.0 && FMath::Abs(Off.Y) < 80.0)
			{
				LeftFrom = Key;
			}
			if (Key != LeftFrom)
			{
				Landings.Add(Landing);
			}
		};
		if (Cave)
		{
			// Batu-batu kecil di gua. Yang menahan stiknya terus pun mendarat di batu, bukan melewatinya.
			for (int32 Index = 1; Index < 4; ++Index)
			{
				const RdtSpring::FFoothold& Stone = RdtSpring::Floor[Index];
				Offer(10 + Index, {UHouseStateSubsystem::SpringOrigin + FVector(Stone.At, Stone.Top), FVector2D::ZeroVector, Stone.Half.X - 38.0});
			}
			Offer(20, {Cave->GetDeck(), FVector2D::ZeroVector, RdtSpring::RaftHalf - 44.0});
		}
		else if (bPond)
		{
			for (int32 Index = 0; Index < FConfluenceSim::Buds; ++Index)
			{
				if (State->Confluence.Bud[Index].bOpen)
				{
					Offer(30 + Index, {UHouseStateSubsystem::ConfluenceOrigin + FConfluenceSim::GetBud(Index)});
				}
			}
		}
		else
		{
			Offer(0, {FVector(M.GetLogX(), RdtMend::LogY, RdtMend::Water + 46.0), FVector2D((FMendSim::LogAt(M.LogTime + 0.1) - M.GetLogX()) * 10.0, 0.0), 70.0});
			Offer(1, {RdtMend::Mushroom + FVector(0.0, 0.0, 84.0)});
			for (int32 Index = 0; Index < RdtMend::Buds; ++Index)
			{
				if (M.Buds[Index].bOpen)
				{
					Offer(2 + Index, {FVector(RdtMend::BudSpots[Index], RdtMend::Water + 7.0)});
				}
			}
		}
		if (Movement->IsFalling())
		{
			Steer = RdtMend::SteerJump(Sole, Movement->Velocity, -Movement->GetGravityZ(), Landings);
		}
	}
	Movement->AirControl = Steer ? 0.06f : 0.55f;
	if (!bAims && Movement->IsMovingOnGround())
	{
		// Di udara kameranya diam, supaya arah lompatannya tidak bergeser sendiri.
		Drift(Input);
	}
	MoveByCamera(Input.Move);
	if (Steer)
	{
		const FVector2D Nudge = Steer->GetClampedToMaxSize(2000.0 * DeltaTime);
		Movement->Velocity += FVector(Nudge, 0.0);
	}
	if (State->Mend.bParked && !Steer && Movement->IsFalling() && LeftFrom != 2 + RdtMend::Buds - 1 && GetActorLocation().X > 850.0)
	{
		// Sungainya hanya bisa diseberangi lewat ketiga teratai, bukan dengan ancang-ancang atau dari batang kayu.
		FVector& Speed = Movement->Velocity;
		const double Across = RdtMend::LogY - GetActorLocation().Y;
		if (Across < 215.0)
		{
			Speed.Y = -RdtMend::HoldBack(Across, -Speed.Y, GetActorLocation().Z - 96.0 - RdtMend::Water, Speed.Z, -Movement->GetGravityZ(), 190.0);
		}
	}
	if (Input.bJump)
	{
		AimLeft = 0.0;
		PressJump();
	}

	// Memantul di topi jamur.
	const FVector Here = GetActorLocation();
	const double Feet = Here.Z - 96.0;
	if (Movement->IsMovingOnGround() && FVector::Dist2D(Here, RdtMend::Mushroom) < 74.0 && Feet > RdtMend::Base + 30.0)
	{
		LaunchCharacter(FVector(0.0, 0.0, 800.0), false, true);
		RdtAsset::Play(this, TEXT("boing"), 0.9f, FMath::FRandRange(0.95f, 1.05f));
		ARdtPuffs::Dust(GetWorld(), Here - FVector(0.0, 0.0, 90.0), FVector(30.0, 30.0, 4.0), 8, 11.0f, 90.0f);
		if (ARdtValley* Valley = ARdtValley::Find(GetWorld()))
		{
			Valley->SquashMushroom();
		}
	}
	// Menempel sendiri ke sulur begitu tangannya sampai.
	NoGrab = FMath::Max(0.0, NoGrab - DeltaTime);
	const FVector Foot = RdtMend::VineFoot;
	if (NoGrab <= 0.0 && Movement->IsFalling() && FMath::Abs(Here.X - Foot.X) < 62.0 && Here.Y < Foot.Y + 34.0 && Here.Y > Foot.Y - 40.0 && Here.Z > Foot.Z - 20.0 && Here.Z < RdtMend::VineTop + 20.0)
	{
		SetWay(EWay::Climb);
		LookToward(FVector(Foot.X, Foot.Y - 400.0, 0.0));
		Along = FMath::Clamp(Here.Z, Foot.Z, RdtMend::VineTop);
		RdtAsset::Play(this, TEXT("pegang"), 0.7f);
	}
}

void ADamarCharacter::SetWay(EWay Next)
{
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Way = Next;
	WayTime = 0.0;
	AimLeft = 0.0;
	AimAlpha = 0.0f;
	if (Next != EWay::Walk)
	{
		Movement->StopMovementImmediately();
		Movement->SetMovementMode(MOVE_None);
		GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	}
	else
	{
		GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		Movement->SetMovementMode(MOVE_Falling);
	}
}

void ADamarCharacter::Climb(const FRdtInput& Input, float DeltaTime)
{
	WayTime += DeltaTime;
	const FVector Foot = RdtMend::VineFoot;
	const FRotator Facing(0.0, -90.0, 0.0);
	if (Mantle >= 0.0)
	{
		// Mengangkat badan melewati bibir tebing: naik dulu, baru maju.
		Mantle += DeltaTime / MantleTime;
		const double Up = FMath::SmoothStep(0.0, 0.65, Mantle), Over = FMath::SmoothStep(0.4, 1.0, Mantle);
		const FVector From(Foot.X, Foot.Y, RdtMend::VineTop);
		SetActorLocationAndRotation(FVector(ClimbExit.X, FMath::Lerp(From.Y, ClimbExit.Y, Over), FMath::Lerp(From.Z, ClimbExit.Z, Up)), Facing, false, nullptr, ETeleportType::TeleportPhysics);
		if (Mantle >= 1.0)
		{
			Mantle = -1.0;
			SetWay(EWay::Walk);
		}
		return;
	}
	const double Before = Along;
	Along += Input.Move.Y * ClimbSpeed * DeltaTime;
	ClimbStep += FMath::Abs(Along - Before) / 30.0;
	if (FMath::FloorToInt32(ClimbStep) != FMath::FloorToInt32(ClimbStep - FMath::Abs(Along - Before) / 30.0))
	{
		RdtAsset::Vary(this, TEXT("langkah_rumput"), 4, 0.5f, 0.1f, 1.2f);
	}
	if (Along >= RdtMend::VineTop)
	{
		Mantle = 0.0;
		RdtAsset::Play(this, TEXT("lompat_damar"), 0.5f, 0.9f);
	}
	const FVector Goal(Foot.X, Foot.Y, FMath::Min(Along, RdtMend::VineTop));
	SetActorLocationAndRotation(RdtMath::Ease(GetActorLocation(), Goal, DeltaTime, 16.0f), RdtMath::Ease(GetActorRotation(), Facing, DeltaTime, 14.0f), false, nullptr, ETeleportType::TeleportPhysics);
	if (Input.bJump || Along < Foot.Z - 4.0)
	{
		SetWay(EWay::Walk);
		NoGrab = 0.7;
		LaunchCharacter(FVector(0.0, 150.0, Input.bJump ? 240.0 : 0.0), true, true);
	}
}

void ADamarCharacter::TakeRope()
{
	SetWay(EWay::Zip);
	LookToward(RdtMend::RopeTo);
	Along = 0.0;
	RopeSpeed = 60.0;
	if (ARdtValley* Valley = ARdtValley::Find(GetWorld()))
	{
		Valley->TakeHandle();
	}
	RdtAsset::Play(this, TEXT("pegang"), 0.7f, 0.9f);
	RdtAsset::Play(this, TEXT("luncur"), 0.8f);
}

void ADamarCharacter::Glide(const FRdtInput& Input, float DeltaTime)
{
	WayTime += DeltaTime;
	const FVector Line = RdtMend::RopeTo - RdtMend::RopeFrom;
	const double Length = Line.Size();
	RopeSpeed = FMath::Min(760.0, RopeSpeed + 520.0 * DeltaTime);
	Along += RopeSpeed * DeltaTime;
	const FVector Dir = Line / Length;
	if (ARdtValley* Valley = ARdtValley::Find(GetWorld()))
	{
		Valley->Rider = FMath::Min(Along, Length);
	}
	// Badan tertinggal di belakang tangan saat melaju, lalu berayun ke depan.
	const FVector Goal = RdtMend::RopeFrom + Dir * FMath::Min(Along, Length) - Dir * HangBack - FVector(0.0, 0.0, Hang);
	const double Settle = FMath::SmoothStep(0.0, 0.25, WayTime);
	SetActorLocationAndRotation(FMath::Lerp(GetActorLocation(), Goal, Settle), RdtMath::Ease(GetActorRotation(), FRotator(0.0, Dir.Rotation().Yaw, 0.0), DeltaTime, 12.0f), false, nullptr, ETeleportType::TeleportPhysics);
	if (Along > Length * 0.95 || (Input.bJump && WayTime > 0.4))
	{
		SetWay(EWay::Walk);
		LaunchCharacter(Dir * FVector(1.0, 1.0, 0.0) * FMath::Min(RopeSpeed, 420.0) + FVector(0.0, 0.0, 130.0), true, true);
	}
}

void ADamarCharacter::Shoot()
{
	ARdtValley* Valley = ARdtValley::Find(GetWorld());
	if (!Valley || ShotTime < 0.45)
	{
		return;
	}
	ShotTime = 0.0;
	AimLeft = AimHold;
	const TPair<FVector, FVector> Aim = GetAim();
	Valley->Fling(GetMesh()->GetSocketLocation(TEXT("hand_l")), Aim.Key, Aim.Value);
}

TPair<FVector, FVector> ADamarCharacter::GetAim() const
{
	const FRotator View = GetControlRotation();
	const FVector Right = FRotationMatrix(FRotator(0.0, View.Yaw, 0.0)).GetUnitAxis(EAxis::Y);
	return {GetActorLocation() + FVector(0.0, 0.0, 76.0) + Right * 52.0, View.Vector()};
}

bool ADamarCharacter::ActFree(FRdtActing& Acting, float DeltaTime)
{
	ARdtValley* Valley = ARdtValley::Find(GetWorld());
	if (!Valley)
	{
		return false;
	}
	Valley->Held.Reset();
	Valley->Pouch.Reset();
	if (Way == EWay::Climb)
	{
		const double Turn = ClimbStep * UE_DOUBLE_PI;
		Acting = FRdtActing();
		Acting.bFloat = true;
		Acting.Sit = 1.0f;
		Acting.Lean = FVector2D(-4.0, 5.0 * FMath::Sin(Turn));
		for (int32 Side = 0; Side < 2; ++Side)
		{
			const double Sign = Side ? -1.0 : 1.0;
			// Telapaknya menjepit sulur dan diam di situ selama badannya naik.
			double Swing = 0.0;
			const double Height = GetMesh()->GetComponentLocation().Z / 30.0, Rung = RdtMath::HoldRung(Height, Side, Swing) + 1.0;
			Acting.Feet[Side] = FVector(Sign * 9.0, 25.0 - 13.0 * Swing, (Rung - Height) * 30.0 + 11.0);
			// Sulurnya tumbuh lurus ke atas. Telapaknya dari samping, jarinya melingkar di belakang batangnya.
			Acting.Grab(Side, FVector(Sign * 14.0, 34.0, 126.0 + Sign * 17.0 * FMath::Sin(Turn)), FVector(0.0, 1.0, 0.45), FVector(-Sign, 0.25, 0.0), 2.6, FVector::ZAxisVector);
		}
		Acting.Gaze = GetActorLocation() + FVector(0.0, -40.0, 160.0);
		return true;
	}
	if (Way == EWay::Zip)
	{
		Acting = FRdtActing();
		// Badannya bergantung lemas: tertinggal saat melaju, lalu berayun. Lututnya terlipat, bukan menendang-nendang.
		const double Sway = FMath::Sin(WayTime * 4.2) * FMath::Exp(-WayTime * 0.55);
		Acting.bFloat = true;
		Acting.Kick = 0.18f;
		Acting.Sit = 0.30f + 0.18f * float(Sway);
		Acting.Lean = FVector2D(-7.0 + 9.0 * Sway, 4.0 * FMath::Sin(WayTime * 2.6));
		if (Valley->Rider.IsSet())
		{
			const FTransform Bar = Valley->GetRideBar(*Valley->Rider) * GetMesh()->GetComponentTransform().Inverse();
			const FVector Along3D = Bar.GetUnitAxis(EAxis::Y);
			for (int32 Side = 0; Side < 2; ++Side)
			{
				Acting.Grab(Side, Bar.TransformPosition(FVector(0.0, Side ? 14.0 : -14.0, 0.0)), FVector(0.0, 0.25, 1.0), FVector(0.0, 1.0, -0.25), 1.8, Along3D);
			}
		}
		Acting.Gaze = GetActorLocation() + GetActorForwardVector() * 400.0 - FVector(0.0, 0.0, 60.0);
		return true;
	}
	if (AimAlpha > 0.05f)
	{
		// Tangan kiri menjulurkan ketapel, tangan kanan menarik karet ke pipi, lalu menyentak lepas.
		const FVector Way3D = GetControlRotation().Vector();
		const FTransform& Space = GetMesh()->GetComponentTransform();
		const FVector Forward = Space.InverseTransformVectorNoScale(Way3D);
		const FVector Shoulder(0.0, 6.0, 112.0);
		const double Pull = FMath::SmoothStep(0.12, 0.45, ShotTime);
		const FVector Up = (FVector::ZAxisVector - Forward * Forward.Z).GetSafeNormal(), Left = FVector::CrossProduct(Forward, Up).GetSafeNormal() * (FVector::CrossProduct(Forward, Up).X > 0.0 ? 1.0 : -1.0);
		// Kantongnya ditarik ke pipi kanan, jadi tangannya tidak menutupi mata.
		const FVector Fork = Shoulder - Left * 3.0 + Forward * 52.0 - Up * 15.0, Pouch = Fork + Up * 24.0 - Forward * FMath::Lerp(12.0, 34.0, Pull) - Left * 13.0 * Pull;
		Acting.Grab(0, Fork, Forward + Up * 0.35, -Left + Forward * 0.25, 3.0, Up);
		// Kantong karetnya dijepit ibu jari dan telunjuk di dekat pipi.
		Acting.Grab(1, Pouch, Forward + Left * 0.5, Left - Forward * 0.5, 1.0, Up);
		Acting.Gaze = GetActorLocation() + FVector(0.0, 0.0, 60.0) + Way3D * 500.0;
		Acting.Straddle += 5.0f;
		Acting.Lean.X -= 4.0 + 5.0 * (1.0 - Pull);
		// Muka ketapelnya di Y+, dan gagangnya digenggam di tengah.
		const FQuat Face = FRotator(GetControlRotation().Pitch, GetControlRotation().Yaw, 0.0).Quaternion() * FRotator(0.0, -90.0, 0.0).Quaternion();
		Valley->Held = FTransform(Face, GetBody()->GetGripSpot(0, 3.0) + Face * FVector(0.0, 0.0, 8.0), FVector(1.25));
		Valley->Pouch = GetBody()->GetGripSpot(1, 1.0);
		return true;
	}
	return false;
}

void ADamarCharacter::FreeCamera(float DeltaTime, FMinimalViewInfo& View)
{
	const UHouseStateSubsystem* State = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const double Aim = FMath::SmoothStep(0.0f, 1.0f, AimAlpha);
	if (Aim > 0.0)
	{
		const TPair<FVector, FVector> Over = GetAim();
		View.Location = FMath::Lerp(View.Location, Over.Key - Over.Value * 175.0, Aim);
		View.FOV = FMath::Lerp(View.FOV, 60.0f, float(Aim));
	}
	// Di dasar lembah kameranya naik sedikit dan menunduk, supaya bunga, jamur, dan kayu yang mau diinjak kelihatan sebelum dilompati.
	const FVector Here = GetActorLocation();
	ValleyView = RdtMath::Ease(ValleyView, Here.Z < -90.0 && Here.Z > -1000.0 && Way == EWay::Walk && !State->Spring.bInside ? 1.0f : 0.0f, DeltaTime, 1.6f);
	if (const double Lift = ValleyView * (1.0 - Aim); Lift > 0.001)
	{
		const FVector Neck = GetSmoothLocation() + FVector(0.0, 0.0, 80.0);
		const FRotator Down(FMath::Max(-65.0, FRotator::NormalizeAxis(View.Rotation.Pitch) - 13.0), View.Rotation.Yaw, View.Rotation.Roll);
		View.Location = FMath::Lerp(View.Location, Neck - Down.Vector() * 430.0, Lift);
		View.Rotation = FQuat::Slerp(View.Rotation.Quaternion(), Down.Quaternion(), Lift).Rotator();
	}
	SpeedView = RdtMath::Ease(SpeedView, Way == EWay::Zip ? 1.0f : 0.0f, DeltaTime, 3.0f);
	View.FOV += 10.0f * SpeedView;
	if (State->IsLoose())
	{
		View.Location = PullIn(GetActorLocation() + FVector(0.0, 0.0, 70.0), View.Location, DeltaTime);
	}
}
