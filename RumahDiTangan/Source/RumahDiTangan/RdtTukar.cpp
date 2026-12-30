// Balai dan angkot: Damar mengangkat tiang tratag, Kirana jadi bayangan raksasa, lalu mereka bertukar tempat. Damar di dalam rumah, Kirana di atap angkot.
#include "Camera/CameraTypes.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HouseCarried.h"
#include "HouseStateSubsystem.h"
#include "RdtAngkot.h"
#include "RdtBalai.h"
#include "RdtBody.h"
#include "RdtCharacters.h"
#include "RdtGameMode.h"
#include "RdtMath.h"
#include "RdtSound.h"
#include "RdtTilt.h"
#include "RdtView.h"

namespace
{
	constexpr double Middle = 98.0;
	/** Sejauh ini dari tengah ruangan, berat Damar sudah penuh di sisi itu. */
	constexpr double Span = 250.0;
	/** Tempat Damar memegang lampu di jendela depan, cm rumah. */
	const FVector LampStand(-150.0, 170.0, 0.0);
}

bool ADamarCharacter::Brace(const FRdtInput& Input, float DeltaTime)
{
	UHouseStateSubsystem* State = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	State->BalaiNow.Pole = -1;
	State->BalaiNow.Steady = 0.0;
	const FVector Feet = GetActorLocation() - UHouseStateSubsystem::BalaiOrigin - FVector(0.0, 0.0, Middle);
	const int32 Pole = ARdtBalai::GetPoleNear(Feet);
	if (Input.Move.Size() > 0.35 || Pole < 0 || State->bCarried || State->bScene || State->Balai.bSpent || Out != EOut::None)
	{
		bPersists = false;
	}
	if (!bPersists)
	{
		return false;
	}
	State->BalaiNow.Pole = Pole;
	// Kanan di layarnya sendiri, dari mana pun kameranya melihat. Damar menghadap Y, jadi kanannya X negatif.
	State->BalaiNow.Steady = Input.Tilt.X * (FRotationMatrix(GetControlRotation()).GetScaledAxis(EAxis::Y).X > 0.0 ? -1.0 : 1.0);
	State->bPeeking = false;
	PeekAlpha = PeekHold = 0.0f;
	GetMesh()->SetOwnerNoSee(false);
	URdtBody* Body = GetBody();
	Body->HoldAlpha = FMath::FInterpConstantTo(Body->HoldAlpha, 0.0f, DeltaTime, 3.0f);
	Body->Balance = FMath::Min(Body->Balance, Body->HoldAlpha);
	GetCharacterMovement()->StopMovementImmediately();
	const FVector Goal = ARdtBalai::At(ARdtBalai::GetPoleStand(Pole)), Here = GetActorLocation();
	SetActorLocationAndRotation(RdtMath::Ease(Here, FVector(Goal.X, Goal.Y, Here.Z), DeltaTime, 9.0f), RdtMath::Ease(GetActorRotation(), FRotator(0.0, 90.0, 0.0), DeltaTime, 10.0f));
	return true;
}

void ADamarCharacter::Ferry(const FRdtInput& Input, float DeltaTime)
{
	UHouseStateSubsystem* State = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	FAngkotInput& Now = State->AngkotNow;
	const FAngkotSim& Sim = State->Angkot;
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	State->bPeeking = false;
	PeekAlpha = PeekHold = 0.0f;
	GetMesh()->SetOwnerNoSee(false);
	URdtBody* Body = GetBody();
	Body->HoldAlpha = FMath::FInterpConstantTo(Body->HoldAlpha, 0.0f, DeltaTime, 3.0f);
	Body->Balance = FMath::Min(Body->Balance, Body->HoldAlpha);
	const FVector Feet = GetActorLocation() - UHouseStateSubsystem::InteriorOrigin - FVector(0.0, 0.0, Middle);
	// Menghadap jendela depan, kanan jalan ada di sisi X negatif ruangannya.
	Now.Damar = State->Beat == EStoryBeat::Angkot ? FMath::Clamp(-Feet.X / Span, -1.0, 1.0) : 0.0;
	Now.bKnock = Input.bInteract && !State->bScene;
	// Rumahnya miring ke sisi yang talinya longgar, dan mendongak di tanjakan.
	const FVector2D Off = Sim.Stage != EAngkotStage::Climb ? Sim.GetShift() : FVector2D::ZeroVector;
	const double Time = GetWorld()->GetTimeSeconds(), Fast = State->Beat == EStoryBeat::Angkot ? FMath::Clamp(FMath::Abs(Sim.V) / 620.0, 0.0, 1.0) : 0.0;
	const FVector2D Lean(-13.0 * Off.X - (Sim.Stage == EAngkotStage::Climb ? 3.0 * Now.Damar : 0.0) + Fast * 0.9 * FMath::Sin(Time * 2.3), -9.0 * Off.Y + Fast * 0.7 * FMath::Sin(Time * 3.1));
	State->Tilt = RdtMath::Ease(State->Tilt, Lean, DeltaTime, 4.0f);
	Movement->MaxWalkSpeed = 330.0f;
	Movement->bOrientRotationToMovement = true;
	if (State->Beat == EStoryBeat::Angkot && Sim.Stage == EAngkotStage::Fog && !State->bScene)
	{
		// Kedua tangannya di lampu, jadi yang bergerak cuma arah sorotnya.
		Now.Aim = FMath::Clamp(Now.Aim + FMath::Clamp(Input.Move.X + Input.Tilt.X, -1.0, 1.0) * 1.5 * DeltaTime + Input.Look.X * 0.02, -1.0, 1.0);
		const FVector Goal = UHouseStateSubsystem::InteriorOrigin + LampStand;
		SetActorLocationAndRotation(RdtMath::Ease(GetActorLocation(), FVector(Goal.X, Goal.Y, GetActorLocation().Z), DeltaTime, 6.0f), RdtMath::Ease(GetActorRotation(), FRotator(0.0, 90.0 + 25.0 * Now.Aim, 0.0), DeltaTime, 9.0f));
		return;
	}
	MoveByCamera(Input.Move);
	if (Now.bKnock)
	{
		ToilStep = 0.0;
	}
	ToilStep = FMath::Min(10.0, ToilStep + DeltaTime);
}

bool ADamarCharacter::ActSwapped(FRdtActing& Acting, float DeltaTime)
{
	const UHouseStateSubsystem* State = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FTransform& Space = GetMesh()->GetComponentTransform();
	const double Time = GetWorld()->GetTimeSeconds();
	if (State->Beat == EStoryBeat::Balai && bPersists && State->BalaiNow.Pole >= 0)
	{
		const ARdtBalai* Place = ARdtBalai::Find(GetWorld());
		if (!Place)
		{
			return false;
		}
		const FBalaiSim& Sim = State->Balai;
		const double Up = Sim.Lift[State->BalaiNow.Pole], Weak = 1.0 - Sim.Arm;
		FVector Bar;
		const FVector Hold = Place->GetGrip(State->BalaiNow.Pole, Bar);
		const FVector Axis = Space.InverseTransformVectorNoScale(Bar);
		Acting.Crouch = float(FMath::Lerp(30.0, 4.0, Up) + 9.0 * Weak);
		Acting.Straddle = 9.0f;
		Acting.Lean = FVector2D(FMath::Lerp(20.0, 5.0, Up), 1.8 * Weak * FMath::Sin(Time * 29.0) + 11.0 * Sim.Sway * Up);
		for (int32 Side = 0; Side < 2; ++Side)
		{
			// Dua tangan di satu batang, yang kiri di atas.
			Acting.Grab(Side, Space.InverseTransformPosition(Hold + Bar * (Side ? -13.0 : 13.0)), FVector(Side ? 0.6 : -0.6, 0.5, 0.0), FVector(Side ? 0.4 : -0.4, 1.0, 0.0), 5.4, Axis);
		}
		Acting.Gaze = Hold + FVector(0.0, 60.0, 90.0);
		return true;
	}
	if (!State->bSwapped)
	{
		return false;
	}
	const FAngkotSim& Sim = State->Angkot;
	if (State->Beat == EStoryBeat::Angkot && Sim.Stage == EAngkotStage::Fog)
	{
		// Lampu Nenek dijulurkan ke jendela.
		for (int32 Side = 0; Side < 2; ++Side)
		{
			Acting.Hands[Side] = FVector(Side ? -13.0 : 13.0, 46.0, 128.0);
		}
		Acting.Lean.X += 7.0;
		return true;
	}
	if (ToilStep < 0.45)
	{
		// Mengetuk dinding tiga kali.
		Acting.Press(1, FVector(-16.0, 40.0 + 9.0 * FMath::Abs(FMath::Sin(ToilStep * 21.0)), 132.0), FVector(0.0, 0.2, 1.0), FVector(0.0, 1.0, 0.0), 0.8);
		return true;
	}
	return false;
}

bool ADamarCharacter::FerryCamera(float DeltaTime, FMinimalViewInfo& View)
{
	const UHouseStateSubsystem* State = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	if (!State->bSwapped)
	{
		return false;
	}
	const ARdtAngkot* Car = ARdtAngkot::Find(GetWorld());
	const EAngkotStage Stage = State->Angkot.Stage;
	if (Car && State->Beat == EStoryBeat::Angkot && Stage == EAngkotStage::Fog)
	{
		// Dari jendela depan: yang kelihatan cuma yang kena lampunya.
		View.Location = Car->GetRide().TransformPosition(FVector(150.0, 0.0, ARdtAngkot::Roof + 40.0));
		View.Rotation = (Car->GetRoad().GetRotation() * FRotator(-3.0, 9.0 * State->AngkotNow.Aim, 0.0).Quaternion()).Rotator();
		View.FOV = 66.0f;
		return true;
	}
	if (Car && State->Beat == EStoryBeat::Angkot && Stage == EAngkotStage::Climb)
	{
		// Dari belakang, rendah: kedua roda belakangnya, dan badan angkot yang amblas ke sisi Damar.
		View.Location = Car->GetRoad().TransformPosition(FVector(-640.0, 0.0, 96.0));
		View.Rotation = (Car->GetRoad().TransformPosition(FVector(-150.0, 0.0, 118.0)) - View.Location).Rotation();
		View.FOV = 62.0f;
		return true;
	}
	const FQuat Look = RdtTilt::CameraOffset(State->Tilt, 0.35f) * GetControlRotation().Quaternion();
	const FVector Neck = GetSmoothLocation() + FVector(0.0, 0.0, 60.0), Room = UHouseStateSubsystem::InteriorOrigin;
	RdtView::FRoom Walls;
	Walls.Walls = FBox(FVector(-562.0, -204.0, -1.0e5), FVector(562.0, 226.0, 1.0e5));
	Walls.bFront = true;
	const RdtView::FShot Shot = RdtView::StayInside(Neck - Room, Look, 430.0, Walls);
	View.Location = Room + Shot.Location;
	View.Rotation = Shot.Rotation.Rotator();
	View.FOV = 80.0f;
	if (Shot.Open < 0.5)
	{
		View.Location = PullIn(Neck, View.Location, DeltaTime, true);
	}
	return true;
}

bool AKiranaCharacter::Guard(const FRdtInput& Input, float DeltaTime)
{
	UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	if (House->bShade && House->Beat == EStoryBeat::Balai)
	{
		House->BalaiNow.Shadow = FVector2D(Input.Move.X, Input.Move.Y).GetClampedToMaxSize(1.0);
		bGripping = false;
		// Badannya ikut melangkah kecil supaya bayangannya hidup, tetapi tetap di depan jendelanya.
		const FVector Goal = UHouseStateSubsystem::InteriorOrigin + FVector(-150.0, 120.0, 0.0);
		const FVector Here = GetActorLocation();
		SetActorLocationAndRotation(RdtMath::Ease(Here, FVector(Goal.X, Goal.Y, Here.Z), DeltaTime, 7.0f), RdtMath::Ease(GetActorRotation(), FRotator(0.0, 90.0, 0.0), DeltaTime, 9.0f));
		if (Input.bInteract)
		{
			GetWorld()->GetAuthGameMode<ARdtGameMode>()->TryInteract(GetActorLocation());
		}
		return true;
	}
	House->BalaiNow.Shadow = FVector2D::ZeroVector;
	if (!House->bSwapped || House->Beat != EStoryBeat::Angkot)
	{
		return false;
	}
	const ARdtAngkot* Car = ARdtAngkot::Find(GetWorld());
	if (!Car || House->bScene)
	{
		return true;
	}
	const FAngkotSim& Sim = House->Angkot;
	FAngkotInput& Now = House->AngkotNow;
	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->SetMovementMode(MOVE_None);
	Now.Rope = -1;
	Now.bPull = Now.bDuck = false;
	Now.Throw = 0;
	Now.Lean = 0.0;
	FVector Goal;
	double Yaw = 0.0;
	if (Sim.Stage == EAngkotStage::Ropes)
	{
		// Kiri, kanan, atau belakang rumahnya.
		const int32 Was = RideSide;
		RideSide = Input.Move.X < -0.45 ? -1 : Input.Move.X > 0.45 ? 1 : FMath::Abs(Input.Move.Y) > 0.45 ? 0 : RideSide;
		const int32 Rope = RideSide < 0 ? 0 : RideSide > 0 ? 2 : 1;
		bRidePulls = RideSide == Was && Sim.bLoose[Rope] && (bRidePulls || Input.bInteract);
		Goal = RideSide == 0 ? FVector(-98.0, 0.0, 0.0) : FVector(-22.0, 71.0 * RideSide, 0.0);
		Yaw = RideSide == 0 ? 0.0 : -90.0 * RideSide;
		Now.Rope = Rope;
		Now.bPull = (bRidePulls || Input.bGrip) && FVector::Dist2D(RideSpot, Goal) < 14.0;
		RidePull = RdtMath::Ease(RidePull, Now.bPull && Sim.bLoose[Rope] ? 1.0 : 0.0, double(DeltaTime), 8.0);
	}
	else if (Sim.Stage == EAngkotStage::Fog)
	{
		Goal = FVector(-98.0, 0.0, 0.0);
		Now.Lean = Input.Move.X;
		Now.bDuck = Input.Move.Y < -0.4 || Input.bGrip || Input.bHold;
		// Tali belakang ada di depan lututnya. Tangannya cuma dua: menghindar berarti melepas talinya.
		RideSide = 0;
		bRidePulls = Sim.bLoose[1] && !Now.bDuck && FMath::Abs(Now.Lean) < 0.35 && (bRidePulls || Input.bInteract);
		Now.Rope = 1;
		Now.bPull = bRidePulls;
		RidePull = RdtMath::Ease(RidePull, Now.bPull ? 1.0 : 0.0, double(DeltaTime), 8.0);
	}
	else
	{
		RideSide = Input.Move.X < -0.35 ? -1 : Input.Move.X > 0.35 ? 1 : RideSide == 0 ? 1 : RideSide;
		Goal = FVector(-140.0, 36.0 * RideSide, 0.0);
		Yaw = 180.0;
		if (Input.bInteract && Sim.Fly < 0.0 && Sim.Side != 0)
		{
			Now.Throw = RideSide;
			RideThrow = 0.0;
			RdtAsset::Play(this, TEXT("wusss"), 0.4f, 1.2f);
		}
	}
	RideThrow = FMath::Min(1.0, RideThrow + DeltaTime / 0.6);
	// Berjalan di atap yang sempit: selalu lewat belakang rumah, tidak menembusnya.
	if (RideSpot.IsZero())
	{
		RideSpot = Goal;
	}
	const bool bAround = Sim.Stage == EAngkotStage::Ropes && RideSpot.X > -70.0 && RideSpot.Y * Goal.Y < 1.0;
	const FVector Next = bAround ? FVector(-98.0, RideSpot.Y, 0.0) : Goal.X > -70.0 && FMath::Abs(RideSpot.Y - Goal.Y) > 12.0 ? FVector(-98.0, Goal.Y, 0.0) : Goal;
	RideSpot += (Next - RideSpot).GetClampedToMaxSize(210.0 * DeltaTime);
	const FTransform& Ride = Car->GetRide();
	const double Lean = Sim.Stage == EAngkotStage::Fog ? Sim.Lean : 0.0;
	SetActorLocationAndRotation(Ride.TransformPosition(RideSpot + FVector(0.0, 20.0 * Lean, ARdtAngkot::Roof + 96.0)), RdtMath::Ease(GetActorRotation(), FRotator(0.0, Yaw + Ride.Rotator().Yaw, 0.0), DeltaTime, 10.0f), false, nullptr, ETeleportType::TeleportPhysics);
	return true;
}

bool AKiranaCharacter::ActSwapped(FRdtActing& Acting, float DeltaTime)
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const double Time = GetWorld()->GetTimeSeconds();
	if (House->bShade && House->Beat == EStoryBeat::Balai)
	{
		// Melambai besar-besar: yang melihatnya cuma lewat bayangan.
		const double Walk = FMath::Abs(House->Balai.ShadowSpeed) / 200.0;
		// Tangannya jauh dari kepala. Kalau tidak, ponconya menyatu dengan rambut dan bayangannya cuma gumpalan.
		Acting.Hands[0] = FVector(62.0, 6.0, 88.0 + 14.0 * FMath::Sin(Time * 5.0));
		Acting.Hands[1] = FVector(-50.0, 4.0, 60.0 + 4.0 * FMath::Sin(Time * 2.5));
		Acting.Crouch = float(3.0 + 5.0 * Walk * FMath::Abs(FMath::Sin(Time * 6.0)));
		Acting.Lean.Y = 5.0 * FMath::Sin(Time * 2.5);
		return true;
	}
	if (!House->bSwapped || House->Beat != EStoryBeat::Angkot)
	{
		return false;
	}
	const ARdtAngkot* Car = ARdtAngkot::Find(GetWorld());
	if (!Car)
	{
		return false;
	}
	const FAngkotSim& Sim = House->Angkot;
	const FTransform& Space = GetMesh()->GetComponentTransform();
	const double Jolt = Sim.Struck >= 0.0 ? FMath::Exp(-2.0 * Sim.Struck) : 0.0;
	Acting.bPlant = false;
	Acting.bFloat = true;
	Acting.Straddle = 9.0f;
	if ((Sim.Stage == EAngkotStage::Ropes || (Sim.Stage == EAngkotStage::Fog && RidePull > 0.3)) && !House->bScene)
	{
		const int32 Rope = RideSide < 0 ? 0 : RideSide > 0 ? 2 : 1;
		const FVector Knot = Car->GetRide().TransformPosition(ARdtAngkot::GetKnot(Rope) + FVector(0.0, 0.0, 20.0 + 14.0 * RidePull));
		const double Heave = RidePull * FMath::Sin(Time * 9.0);
		Acting.Crouch = float(40.0 + 6.0 * RidePull);
		Acting.Lean = FVector2D(22.0 - 26.0 * RidePull + 5.0 * Heave, 0.0);
		for (int32 Side = 0; Side < 2; ++Side)
		{
			// Talinya ditarik di depan badan, tidak pernah sampai menempel ke perut.
			FVector Spot = Space.InverseTransformPosition(Knot) + FVector(Side ? -8.0 : 8.0, -5.0 * RidePull - 3.0 * Heave, 4.0 * Heave);
			Spot.Y = FMath::Max(Spot.Y, 40.0);
			Acting.Grab(Side, Spot, FVector(0.0, 1.0, 0.0), FVector(0.0, 0.0, -1.0), 2.0);
		}
		Acting.Gaze = Knot;
		return true;
	}
	if (Sim.Stage == EAngkotStage::Fog || House->bScene)
	{
		// Merebah sampai dadanya di atas atap rumah, atau condong menjauhi dahannya.
		Acting.Crouch = float(26.0 + 38.0 * Sim.Duck);
		Acting.Lean = FVector2D(9.0 + 48.0 * Sim.Duck - 34.0 * Jolt, -34.0 * Sim.Lean);
		for (int32 Side = 0; Side < 2; ++Side)
		{
			const FVector Hold = Car->GetSeat().TransformPosition(FVector(Side ? -9.0 : 9.0, -8.0, 19.0));
			Acting.Press(Side, Space.InverseTransformPosition(Hold), FVector(0.0, 1.0, 0.1), FVector(0.0, 0.0, -1.0), 0.4);
		}
		Acting.Flail = float(0.8 * Jolt);
		return true;
	}
	// Ganjal: diayun dari samping badan, dilepas ke bawah.
	const double Swing = RideThrow < 1.0 ? FMath::Sin(RideThrow * UE_DOUBLE_PI) : 0.0;
	Acting.Crouch = float(18.0 + 16.0 * Swing);
	Acting.Lean = FVector2D(10.0 + 24.0 * Swing - 10.0 * Jolt, 0.0);
	Acting.Hands[1] = FVector(-24.0, 22.0 + 34.0 * Swing, 78.0 - 22.0 * Swing);
	Acting.Hands[0] = FVector(34.0, 6.0, 86.0 + 12.0 * Swing);
	Acting.Gaze = Car->GetRoad().TransformPosition(FVector(-210.0, 74.0 * RideSide, 0.0));
	return true;
}

bool AKiranaCharacter::GuardCamera(float DeltaTime, FMinimalViewInfo& View)
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	if (House->bShade && House->Beat == EStoryBeat::Balai)
	{
		const FTransform Eye = ARdtBalai::GetView();
		View.Location = Eye.GetLocation();
		View.Rotation = Eye.Rotator();
		View.FOV = 74.0f;
		return true;
	}
	const ARdtAngkot* Car = House->bSwapped && House->Beat == EStoryBeat::Angkot ? ARdtAngkot::Find(GetWorld()) : nullptr;
	if (!Car)
	{
		return false;
	}
	const FTransform& Road = Car->GetRoad();
	const EAngkotStage Stage = House->Angkot.Stage;
	const FVector From = Stage == EAngkotStage::Ropes ? FVector(-420.0, 40.0, 500.0) : Stage == EAngkotStage::Fog ? FVector(-430.0, 90.0, 410.0) : FVector(210.0, 0.0, 640.0);
	const FVector Aim = Stage == EAngkotStage::Ropes ? FVector(20.0, 0.0, 235.0) : Stage == EAngkotStage::Fog ? FVector(420.0, 0.0, 300.0) : FVector(-215.0, 0.0, 130.0);
	View.Location = Road.TransformPosition(From);
	View.Rotation = (Road.TransformPosition(Aim) - View.Location).Rotation();
	View.FOV = 72.0f;
	return true;
}
