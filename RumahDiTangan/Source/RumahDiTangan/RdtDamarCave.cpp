// Damar di gua Mata Air Kakek: menarik akar, memutar roda pintu air, dan menjaga imbang di rakit.
#include "Camera/CameraTypes.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HouseStateSubsystem.h"
#include "RdtBody.h"
#include "RdtCharacters.h"
#include "RdtMath.h"
#include "RdtSpring.h"

namespace
{
	/** Selama ini setelah satu tarikan, badannya masih di posisi menarik. */
	constexpr double HoldPull = 0.75;
	/** Bagian geladak yang bebas: rumahnya duduk di sisi belakang, dan ada tiang bendera di pojok. */
	constexpr double DeckHalf = 62.0, DeckNear = -2.0, DeckFar = 58.0;
}

bool ADamarCharacter::WorkInCave(const FRdtInput& Input, float DeltaTime)
{
	const UHouseStateSubsystem* State = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FSpringSim& Sim = State->Spring;
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	if (Sim.bAfloat)
	{
		const ARdtSpring* Spring = ARdtSpring::Find(GetWorld());
		if (!Spring)
		{
			return false;
		}
		// Kameranya di samping sumur, jadi arah stik sama dengan arah di layar.
		if (AController* Owning = GetController())
		{
			Owning->SetControlRotation(RdtMath::Ease(Owning->GetControlRotation(), FRotator(-12.0, -90.0, 0.0), DeltaTime, 5.0f));
		}
		const FVector Off = GetActorLocation() - Spring->GetDeck();
		FVector2D Move = Input.Move.GetClampedToMaxSize(1.0);
		// Di bibir geladak kakinya berhenti sendiri. Stik ke atas berarti menjauhi kamera, ke arah rumahnya.
		Move.X = Off.X > DeckHalf - 6.0 ? FMath::Min(Move.X, 0.0) : Off.X < 6.0 - DeckHalf ? FMath::Max(Move.X, 0.0) : Move.X;
		Move.Y = Off.Y > DeckFar - 6.0 ? FMath::Max(Move.Y, 0.0) : Off.Y < DeckNear + 6.0 ? FMath::Min(Move.Y, 0.0) : Move.Y;
		Movement->bOrientRotationToMovement = true;
		Movement->MaxWalkSpeed = 230.0f;
		MoveByCamera(Move);
		const FVector Inside(FMath::Clamp(Off.X, -DeckHalf, DeckHalf), FMath::Clamp(Off.Y, DeckNear, DeckFar), Off.Z);
		if (!Inside.Equals(Off, 0.1) && Sim.AfloatTime > 0.1)
		{
			SetActorLocation(Spring->GetDeck() + RdtMath::Ease(Off, Inside, DeltaTime, 14.0), false);
		}
		return true;
	}
	const bool bPulls = Sim.PullAge < HoldPull && Sim.Tears < FSpringSim::RootHits, bTurns = Sim.TurnAge < HoldPull && Sim.IsChained();
	const ARdtSpring* Cave = ARdtSpring::Find(GetWorld());
	const bool bLevers = Cave && Cave->GetPinAge() < 0.6;
	if ((bPulls || bTurns || bLevers) && Input.Move.Size() < 0.5 && Movement->IsMovingOnGround())
	{
		// Mundur selangkah demi selangkah selama akarnya memanjang, dan berdiri tegak lurus di depan rodanya.
		const FVector Stand = UHouseStateSubsystem::SpringOrigin + (bPulls ? RdtSpring::RootEnd + FVector(-12.0, 62.0 + 24.0 * Sim.Tension, 0.0) : bTurns ? RdtSpring::Wheel + FVector(0.0, 58.0, 0.0) : RdtSpring::Pin + FVector(12.0, 56.0, 0.0));
		const FVector Here = GetActorLocation(), Next = RdtMath::Ease(Here, FVector(Stand.X, Stand.Y, Here.Z), DeltaTime, 9.0);
		SetActorLocationAndRotation(Next, RdtMath::Ease(GetActorRotation(), FRotator(0.0, -90.0, 0.0), DeltaTime, 10.0f), true);
		Movement->bOrientRotationToMovement = false;
		return true;
	}
	return false;
}

bool ADamarCharacter::ActInCave(FRdtActing& Acting, float DeltaTime)
{
	const UHouseStateSubsystem* State = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FSpringSim& Sim = State->Spring;
	const ARdtSpring* Spring = ARdtSpring::Find(GetWorld());
	if (!State->Spring.bInside || !Spring)
	{
		return false;
	}
	const FTransform& Space = GetMesh()->GetComponentTransform();
	const double Time = GetWorld()->GetTimeSeconds();
	auto Local = [&Space](const FVector& Spot) { return Space.InverseTransformPosition(Spot); };
	const FVector Rail = UHouseStateSubsystem::SpringOrigin + FVector(Sim.X, RdtSpring::RailY, RdtSpring::HouseZ);

	if (Sim.SwarmAge < 1.3)
	{
		// Diserbu: menunduk, dan kedua tangannya mengusir yang terbang di atas rambut.
		Acting.Crouch += 14.0f;
		Acting.Straddle += 7.0f;
		Acting.Flail = 0.9f;
		Acting.Lean = FVector2D(-6.0, 7.0 * FMath::Sin(Time * 11.0));
		Acting.Gaze = GetActorLocation() + FVector(60.0 * FMath::Cos(Time * 5.0), 60.0 * FMath::Sin(Time * 5.0), 170.0);
		return true;
	}
	if (Sim.BonkAge < 0.8)
	{
		// Terjengkang, lalu mengusap jidatnya.
		const double Hit = FMath::Exp(-5.0 * Sim.BonkAge);
		Acting.Crouch += 8.0f;
		Acting.Straddle += 6.0f;
		Acting.Lean = FVector2D(-16.0 * Hit, 5.0 * FMath::Sin(Time * 9.0) * Hit);
		Acting.Press(1, FVector(-6.0, 24.0, 158.0 + 2.0 * FMath::Sin(Time * 12.0)), FVector(-0.2, 0.5, 0.8), FVector(0.0, -1.0, 0.0), 0.3);
		return true;
	}
	if (Sim.IsRiding() && Spring->IsOnPlank())
	{
		// Badannya melawan ayunan lorinya. Kalau diam di pinggir, ia berpegangan ke tali di sisi itu.
		const FVector Ahead = GetActorForwardVector(), Left = -GetActorRightVector();
		const double Still = 1.0 - FMath::Min(1.0, GetVelocity().Size2D() / 160.0), Lag = FMath::Clamp(1.1 * Sim.Swing, -9.0, 9.0);
		Acting.Straddle += 6.0f;
		Acting.Crouch += float(4.0 + 1.5 * FMath::Sin(Time * 1.9) + (Sim.IsDark() ? 7.0 : 0.0));
		Acting.Lean += FVector2D(-Lag * Ahead.X, -Lag * Left.X);
		const double Side = GetActorLocation().Y > UHouseStateSubsystem::SpringOrigin.Y + RdtSpring::PlankY ? 1.0 : -1.0;
		const FVector Rope = Local(Spring->GetRideRope(Side));
		const int32 Hand = Rope.X > 0.0 ? 0 : 1;
		if (Still > 0.6 && FMath::Abs(Rope.X) > 8.0 && FMath::Abs(Rope.X) < 62.0 && FMath::Abs(Rope.Y) < 46.0)
		{
			Acting.Grab(Hand, Rope, FVector(Hand ? -0.6 : 0.6, 0.6, 0.3), FVector(Hand ? -0.4 : 0.4, 0.8, 0.0), 1.6, FVector::ZAxisVector);
		}
		if (Sim.IsDark() && Still > 0.4)
		{
			// Gelap: tangan yang satu meraba ke depan.
			Acting.Hands[1 - Hand] = FVector((Hand ? 1.0 : -1.0) * (24.0 + 9.0 * FMath::Sin(Time * 2.1)), 46.0, 128.0 + 7.0 * FMath::Sin(Time * 1.6));
		}
		Acting.Gaze = GetActorLocation() + FVector(220.0, 0.0, Sim.IsDark() ? 40.0 : 90.0);
		return true;
	}
	if (Sim.bAfloat)
	{
		const double Off = (GetActorLocation().X - Spring->GetDeck().X) / DeckHalf;
		const double Tip = FMath::Clamp(Off + 0.7 * Sim.Lean, -1.0, 1.0);
		// Badannya selalu melawan arah olengnya, dan arahnya bergantung ke mana ia menghadap.
		const FVector Left = -GetActorRightVector(), Ahead = GetActorForwardVector();
		const double Sway = 1.0 - 0.5 * FMath::Min(1.0, GetVelocity().Size2D() / 200.0);
		Acting.Straddle += 7.0f;
		Acting.Crouch += 5.0f + 2.5f * float(FMath::Sin(Time * 1.7));
		Acting.Lean += FVector2D(-8.0 * Tip * Ahead.X, -8.0 * Tip * Left.X) * Sway;
		const int32 Next = Sim.NextBeam();
		const double Head = Next >= 0 ? RdtSpring::BeamSpots[Next].Z - Sim.Level - 38.0 : 1000.0;
		const bool bUnder = Next >= 0 && Sim.IsUnder(RdtSpring::BeamSpots[Next]);
		if (bUnder && Head < 330.0)
		{
			// Baloknya sudah dekat: menunduk, dan kedua tangan menahannya.
			const double Near = FMath::SmoothStep(330.0, 205.0, Head);
			Acting.Crouch += 26.0f * float(Near);
			Acting.Gaze = GetActorLocation() + FVector(0.0, 0.0, 200.0) + Ahead * 30.0;
			if (Near > 0.35)
			{
				const double Shove = Sim.Stuck >= 0 ? 2.0 * FMath::Sin(Time * 31.0) : 0.0;
				Acting.Press(0, FVector(22.0, 10.0, FMath::Min(164.0, Head) + Shove), FVector(0.3, 0.6, 0.6), FVector(0.0, 0.0, 1.0), 0.15);
				Acting.Press(1, FVector(-22.0, 10.0, FMath::Min(164.0, Head) - Shove), FVector(-0.3, 0.6, 0.6), FVector(0.0, 0.0, 1.0), 0.15);
			}
			return true;
		}
		if (GetVelocity().Size2D() < 90.0)
		{
			// Kedua tangan terentang, yang di sisi rendah lebih tinggi.
			const double Side = -8.0 * Tip * Left.X;
			Acting.Hands[0] = FVector(60.0, 8.0, 96.0 + 1.6 * Side + 3.0 * FMath::Sin(Time * 2.3));
			Acting.Hands[1] = FVector(-60.0, 8.0, 96.0 - 1.6 * Side + 3.0 * FMath::Sin(Time * 2.3 + 1.0));
		}
		Acting.Gaze = GetActorLocation() + (Sim.Level > 1150.0 ? FVector(0.0, -60.0, 320.0) : FVector(0.0, 0.0, 170.0) + Ahead * 160.0);
		return true;
	}
	if (Sim.PullAge < HoldPull && Sim.Tears < FSpringSim::RootHits)
	{
		// Seluruh berat badannya digantungkan ke belakang, dan setiap sentakan menekuk lututnya.
		const double Tug = FMath::Exp(-7.0 * Sim.PullAge) * FMath::Sin(FMath::Min(Sim.PullAge * 14.0, UE_DOUBLE_PI));
		Acting.Lean = FVector2D(-10.0 - 13.0 * Sim.Tension - 6.0 * Tug, 0.0);
		Acting.Crouch = 7.0f + 7.0f * float(Tug);
		Acting.Straddle = 8.0f;
		Acting.Grab(0, Local(Spring->GetKnot(false)), FVector(-0.35, 0.8, -0.35), FVector(-0.9, 0.0, 0.5), 2.4, FVector(0.0, 1.0, 0.25));
		Acting.Grab(1, Local(Spring->GetKnot(true)), FVector(0.35, 0.8, -0.35), FVector(0.9, 0.0, 0.5), 2.4, FVector(0.0, 1.0, 0.25));
		Acting.Gaze = Sim.Tension > FSpringSim::Taut ? Rail : Spring->GetKnot(true);
		return true;
	}
	if (Sim.TurnAge < HoldPull && Sim.IsChained())
	{
		const double Tug = FMath::Exp(-6.0 * Sim.TurnAge) * FMath::Sin(FMath::Min(Sim.TurnAge * 12.0, UE_DOUBLE_PI));
		Acting.Lean = FVector2D(9.0 + 5.0 * Tug, 7.0 * Tug);
		Acting.Crouch = 6.0f + 4.0f * float(Tug);
		Acting.Straddle = 8.0f;
		const FVector Hub = (Local(Spring->GetRim(false)) + Local(Spring->GetRim(true))) * 0.5;
		for (int32 Side = 0; Side < 2; ++Side)
		{
			// Jarinya melewati lingkaran roda dari luar, telapaknya ke arah porosnya.
			const FVector Rim = Local(Spring->GetRim(Side == 1)), Ray = (Rim - Hub).GetSafeNormal();
			Acting.Grab(Side, Rim, Ray * 0.7 + FVector(0.0, 0.75, 0.0), FVector(0.0, 0.7, 0.0) - Ray * 0.7, 2.2, FVector::CrossProduct(Ray, FVector::YAxisVector));
		}
		// Rantai yang kendur membuat rodanya terkunci, jadi ia menengok ke rumahnya.
		Acting.Gaze = Sim.IsChainTaut() ? Spring->GetRim(true) : Rail;
		return true;
	}
	if (Spring->GetPinAge() < 0.6)
	{
		const FVector Lever = Local(Spring->GetLever());
		if (Lever.Y > 12.0)
		{
			// Baru dipegang setelah badannya menghadap ke tuasnya, supaya lengannya tidak menembus punggung.
			Acting.Grab(1, Lever, FVector(0.0, 1.0, 0.2), FVector(1.0, 0.1, 0.0), 4.6, FVector::ZAxisVector);
		}
		Acting.Lean.X += 8.0 * FMath::Sin(UE_DOUBLE_PI * Spring->GetPinAge() / 0.6);
		return true;
	}
	if (IsOnGround() && GetVelocity().Size2D() < 40.0 && FMath::Fmod(Time, 9.0) < 3.0)
	{
		// Sambil menunggu, matanya mengikuti rumah yang lewat di rel.
		Acting.Gaze = Rail;
	}
	return false;
}

void ADamarCharacter::RaftCamera(float DeltaTime, FMinimalViewInfo& View)
{
	const FSpringSim& Sim = GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Spring;
	const bool bRides = Sim.bInside && Sim.bAfloat && Sim.AfloatTime > 0.7;
	RaftView = Sim.bInside ? FMath::FInterpConstantTo(RaftView, bRides ? 1.0f : 0.0f, DeltaTime, 0.8f) : 0.0f;
	if (RaftView <= 0.0f)
	{
		return;
	}
	const double Blend = FMath::SmoothStep(0.0f, 1.0f, RaftView);
	RaftLevel = RaftView < 0.05f ? Sim.Level : RdtMath::Ease(RaftLevel, Sim.Level, DeltaTime, 6.0);
	const FVector From = UHouseStateSubsystem::SpringOrigin + FVector(RdtSpring::ShaftX + 0.3 * Sim.RaftX, 578.0, RaftLevel + 232.0);
	const FVector To = UHouseStateSubsystem::SpringOrigin + FVector(RdtSpring::ShaftX + 0.45 * Sim.RaftX, 40.0, RaftLevel + 222.0);
	View.Location = FMath::Lerp(View.Location, From, Blend);
	View.Rotation = FQuat::Slerp(View.Rotation.Quaternion(), (To - From).Rotation().Quaternion(), Blend).Rotator();
	View.FOV = FMath::Lerp(View.FOV, 68.0f, float(Blend));
	CameraReach = FMath::Lerp(CameraReach, 1.0, Blend);
}
