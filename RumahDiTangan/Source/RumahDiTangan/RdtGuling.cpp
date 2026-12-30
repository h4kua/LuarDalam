// Gorong-gorong: Damar berjongkok sambil menggulingkan rumahnya, Kirana berlari dari lantai ke dinding ke langit-langit.
#include "Camera/CameraTypes.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HouseCarried.h"
#include "HouseStateSubsystem.h"
#include "RdtBody.h"
#include "RdtCharacters.h"
#include "RdtMath.h"
#include "RdtPipe.h"
#include "RdtSound.h"

namespace
{
	/** Dari tengah rumah ke badan Damar. */
	constexpr double Behind = 101.0;
}

void ADamarCharacter::Shove(const FRdtInput& Input, float DeltaTime)
{
	UHouseStateSubsystem* State = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FPipeSim& Sim = State->Pipe;
	State->bPeeking = false;
	PeekAlpha = PeekHold = 0.0f;
	GetMesh()->SetOwnerNoSee(false);
	URdtBody* Body = GetBody();
	Body->HoldAlpha = FMath::FInterpConstantTo(Body->HoldAlpha, 0.0f, DeltaTime, 3.0f);
	Body->Balance = FMath::Min(Body->Balance, Body->HoldAlpha);
	if (!State->bScene)
	{
		State->PipeNow.Push = FMath::Max(0.0, Input.Move.Y);
		State->PipeNow.Roll = FMath::Clamp(Input.Move.X + Input.Tilt.X, -1.0, 1.0);
	}
	// Badannya mengikuti rumah yang didorongnya. Lajunya tetap dihitung supaya kakinya melangkah.
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->SetMovementMode(MOVE_Flying);
	const bool bFlees = Sim.Stage == EPipeStage::Chase;
	Movement->MaxFlySpeed = bFlees ? FPipeSim::LightRun : FPipeSim::PushSpeed;
	Movement->BrakingDecelerationFlying = 900.0f;
	const FVector Goal = ARdtPipe::At(FVector(Sim.X - Behind, bFlees ? 0.75 * Sim.Lateral : 0.0, ARdtPipe::Mud + 98.0)), Here = GetActorLocation();
	const bool bFar = FVector::Dist(Goal, Here) > 160.0;
	if (Sim.Push > 0.1 && Goal.X > Here.X + 0.05)
	{
		AddMovementInput(FVector::ForwardVector, float(Sim.Push));
	}
	SetActorLocationAndRotation(bFar ? Goal : RdtMath::Ease(Here, Goal, DeltaTime, 14.0f), RdtMath::Ease(GetActorRotation(), FRotator::ZeroRotator, DeltaTime, 10.0f), false, nullptr, ETeleportType::TeleportPhysics);
	ToilStep = Sim.Push > 0.5 && (Sim.bStuck || Sim.bSnagged || Sim.Stage == EPipeStage::Plug) ? FMath::Min(1.0, ToilStep + 3.0 * DeltaTime) : FMath::Max(0.0, ToilStep - 3.0 * DeltaTime);
}

bool ADamarCharacter::ActShove(FRdtActing& Acting) const
{
	const UHouseStateSubsystem* State = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const ARdtPipe* Pipe = State->Beat == EStoryBeat::Gorong ? ARdtPipe::Find(GetWorld()) : nullptr;
	if (!Pipe || Pipe->Drift.IsSet())
	{
		return false;
	}
	const FPipeSim& Sim = State->Pipe;
	const FTransform& Space = GetMesh()->GetComponentTransform();
	const double Time = GetWorld()->GetTimeSeconds();
	// Setengah jalan putarannya ia mengangkat rusuk rumah itu dengan seluruh badan.
	const double Heave = Sim.Rolling != 0 ? FMath::Sin(FMath::Clamp(Sim.RollAge / FPipeSim::RollLong, 0.0, 1.0) * UE_DOUBLE_PI) : 0.0;
	Acting.Crouch = float(63.0 - 6.0 * Heave);
	Acting.Straddle = 9.0f;
	Acting.Lean = FVector2D(60.0 + 5.0 * ToilStep + (ToilStep > 0.1 ? 1.1 * FMath::Sin(Time * 24.0) : 0.0), -15.0 * Heave * Sim.Rolling);
	for (int32 Side = 0; Side < 2; ++Side)
	{
		Acting.Press(Side, Space.InverseTransformPosition(Pipe->GetHold(Side)), FVector(0.0, 1.0, -0.35), FVector(Side ? 1.0 : -1.0, 0.0, -0.4), 0.45);
	}
	Acting.Gaze = Pipe->GetHouse().GetLocation() + FVector(60.0, 0.0, 14.0);
	return true;
}

bool ADamarCharacter::ShoveCamera(float DeltaTime, FMinimalViewInfo& View)
{
	const UHouseStateSubsystem* State = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	if (State->Beat != EStoryBeat::Gorong)
	{
		return false;
	}
	const FPipeSim& Sim = State->Pipe;
	CrawlEye = FMath::Abs(CrawlEye - Sim.X) > 200.0 ? Sim.X : RdtMath::Ease(CrawlEye, Sim.X, double(DeltaTime), 5.0);
	View.Location = ARdtPipe::At(FVector(CrawlEye - 38.0, 0.0, 73.0));
	View.Rotation = (ARdtPipe::At(FVector(CrawlEye + 56.0, 0.0, -26.0)) - View.Location).Rotation();
	View.FOV = 88.0f;
	ChaseView = FMath::FInterpConstantTo(ChaseView, Sim.Stage == EPipeStage::Chase && Sim.Rolling == 0 ? 1.0f : 0.0f, DeltaTime, 0.9f);
	if (ChaseView > 0.0f)
	{
		// Dikejar air: dari belakang punggungnya, supaya yang menghadang di depan kelihatan. Makin dekat ombaknya, makin kameranya didesak maju.
		const float Share = FMath::SmoothStep(0.0f, 1.0f, ChaseView);
		const double Room = FMath::Clamp(Sim.Wave - 40.0, 70.0, 175.0);
		const FVector From = ARdtPipe::At(FVector(CrawlEye - Behind - Room, 0.35 * Sim.Lateral, 58.0)), To = ARdtPipe::At(FVector(CrawlEye + 210.0, 0.2 * Sim.Lateral, -16.0));
		View.Location = FMath::Lerp(View.Location, From, double(Share));
		View.Rotation = FMath::Lerp(View.Rotation, (To - From).Rotation(), Share);
	}
	// Waktu ia celaka, kameranya mundur ke belakang Damar supaya yang kena kelihatan.
	DownView = FMath::FInterpConstantTo(DownView, IsDown() ? 1.0f : 0.0f, DeltaTime, IsDown() ? 5.0f : 1.6f);
	if (DownView > 0.0f)
	{
		const float Share = FMath::SmoothStep(0.0f, 1.0f, DownView);
		const FVector Back = ARdtPipe::At(FVector(CrawlEye - Behind - 128.0, 30.0, 44.0)), Look = ARdtPipe::At(FVector(CrawlEye - Behind + 22.0, 0.0, 6.0));
		View.Location = FMath::Lerp(View.Location, Back, double(Share));
		View.Rotation = FMath::Lerp(View.Rotation, (Look - Back).Rotation(), Share);
	}
	return true;
}

bool AKiranaCharacter::Scurry(const FRdtInput& Input, float DeltaTime)
{
	UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	if (House->Beat != EStoryBeat::Gorong)
	{
		return false;
	}
	const FPipeSim& Sim = House->Pipe;
	bGripping = false;
	FVector2D Way = FVector2D::ZeroVector;
	if (!House->bScene)
	{
		Way = Input.Move.GetClampedToMaxSize(1.0);
		House->PipeNow.Walk = Way;
		House->PipeNow.bJump = Input.bJump;
		House->PipeNow.bUse = Input.bInteract;
	}
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->SetMovementMode(MOVE_Flying);
	Movement->MaxFlySpeed = FPipeSim::RunSpeed;
	Movement->BrakingDecelerationFlying = 2400.0f;
	if (Sim.bPulls)
	{
		SetActorRotation(RdtMath::Ease(GetActorRotation(), FRotator(0.0, FPipeSim::KnotAt(Sim.Knot) == 3 ? -90.0 : 90.0, 0.0), DeltaTime, 12.0f));
	}
	else if (Way.Size() > 0.1)
	{
		AddMovementInput(FVector(Way.Y, Way.X, 0.0).GetSafeNormal(), float(Way.Size()));
	}
	SetActorLocation(ARdtPipe::Room(FVector(Sim.Self.X, Sim.Self.Y, Sim.Self.Z - FPipeSim::Body + 96.0)), false, nullptr, ETeleportType::TeleportPhysics);
	if (Sim.bGround != bWasDown)
	{
		RdtAsset::Vary(this, Sim.bGround ? TEXT("bentur_kayu") : TEXT("wusss"), Sim.bGround ? 3 : 1, 0.22f, 0.05f, 1.4f);
		bWasDown = Sim.bGround;
	}
	return true;
}

bool AKiranaCharacter::ActScurry(FRdtActing& Acting) const
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const ARdtPipe* Pipe = House->Beat == EStoryBeat::Gorong ? ARdtPipe::Find(GetWorld()) : nullptr;
	if (!Pipe)
	{
		return false;
	}
	const FPipeSim& Sim = House->Pipe;
	const FTransform& Space = GetMesh()->GetComponentTransform();
	const double Time = GetWorld()->GetTimeSeconds();
	if (Pipe->Drift.IsSet())
	{
		Acting.Crouch = 26.0f;
		Acting.Straddle = 14.0f;
		Acting.Flail = 0.5f;
		return true;
	}
	if (!Sim.bGround)
	{
		Acting.bFloat = true;
		Acting.Kick = float(FMath::Clamp(0.3 + 0.0006 * FMath::Abs(Sim.Climb), 0.0, 0.6));
		Acting.Lean.X = float(FMath::Clamp(-0.02 * Sim.Climb, -9.0, 12.0));
	}
	if (Sim.Rolling != 0)
	{
		// Lantainya bergerak di bawah kakinya: lengan terbuka, badan melawan arah gulingannya.
		const double Part = FMath::Sin(FMath::Clamp(Sim.RollAge / FPipeSim::RollLong, 0.0, 1.0) * UE_DOUBLE_PI);
		Acting.Crouch = float(12.0 * Part);
		Acting.Straddle = float(10.0 * Part);
		Acting.Flail = float(0.55 * Part);
		return true;
	}
	if (Sim.bPulls)
	{
		const FVector Hold = Pipe->GetKnot();
		const double Heave = FMath::Sin(Time * 8.0);
		Acting.Crouch = float(22.0 + 3.0 * Heave);
		Acting.Straddle = 11.0f;
		Acting.Lean = FVector2D(FPipeSim::KnotAt(Sim.Knot) == 0 ? 42.0 + 5.0 * Heave : -12.0 - 5.0 * Heave, 0.0);
		for (int32 Side = 0; Side < 2; ++Side)
		{
			FVector Spot = Space.InverseTransformPosition(Hold) + FVector(Side ? -11.0 : 11.0, -16.0, 3.0 * Heave);
			Spot.Y = FMath::Clamp(Spot.Y, 41.0, 54.0);
			Acting.Grab(Side, Spot, FVector(0.0, 1.0, 0.0), FVector(0.0, 0.0, -1.0), 5.0);
		}
		Acting.Gaze = Hold;
		return true;
	}
	if (Sim.DoorLeft > FPipeSim::DoorLong - 0.45)
	{
		// Mendorong pintunya dengan kedua telapak dan bahu.
		const FVector Leaf = ARdtPipe::Room(FVector(FPipeSim::Long - 6.0, Sim.Self.Y, 0.0));
		const double Reach = FMath::Clamp(Space.InverseTransformPosition(Leaf).Y, 28.0, 50.0);
		Acting.Crouch = 12.0f;
		Acting.Lean = FVector2D(20.0, 0.0);
		for (int32 Side = 0; Side < 2; ++Side)
		{
			Acting.Press(Side, FVector(Side ? -17.0 : 17.0, Reach, 98.0), FVector(0.0, -1.0, 0.0), FVector(Side ? 0.2 : -0.2, 0.0, 1.0), 0.3);
		}
		return true;
	}
	if (Sim.Bar < 0 && Sim.Stage != EPipeStage::Plug)
	{
		for (int32 Side = 0; Side < 2; ++Side)
		{
			Acting.Grab(Side, FVector(Side ? -24.0 : 24.0, 38.0, 107.0), FVector(0.0, 1.0, 0.2), FVector(0.0, 0.0, 1.0), 4.5, FVector::XAxisVector);
		}
		Acting.Lean.X += -4.0;
		return true;
	}
	return !Sim.bGround;
}

bool AKiranaCharacter::ScurryCamera(FMinimalViewInfo& View) const
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	if (House->Beat != EStoryBeat::Gorong)
	{
		return false;
	}
	// Kameranya tetap tegak, supaya yang berputar rumahnya, bukan kepala pemainnya.
	View.Location = ARdtPipe::Room(FVector(-690.0, 0.0, 34.0));
	View.Rotation = FRotator(-3.0, 0.0, 0.0);
	View.FOV = 64.0f;
	return true;
}
