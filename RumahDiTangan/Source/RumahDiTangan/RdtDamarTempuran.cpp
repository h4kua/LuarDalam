// Damar di Tempuran: memanjat akar dan tebing, berdiri di batang hanyut, berjalan di atas roda, dan menyeberangi jembatan timbang.
#include "Camera/CameraTypes.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HouseCarried.h"
#include "HouseStateSubsystem.h"
#include "RdtBody.h"
#include "RdtCharacters.h"
#include "RdtConfluence.h"
#include "RdtMath.h"
#include "RdtSound.h"

using namespace RdtConfluence;

namespace
{
	/** Dari telapak ke tengah badan. */
	constexpr double Middle = 98.0;
	/** Jarak badannya dari muka batu selama memanjat. */
	constexpr double Clearing = 44.0;

	double Pick(double From, double To, double Share) { return FMath::SmoothStep(From, To, Share); }
}

void ADamarCharacter::StartToil()
{
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	StepFrom = GetActorLocation();
	StepIn = 0.0;
	HopIn = 1.0;
	bToils = true;
	bPersists = false;
	Movement->StopMovementImmediately();
	Movement->SetMovementMode(MOVE_None);
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
}

void ADamarCharacter::HopDown(const FVector& Feet)
{
	StepFrom = GetActorLocation();
	HopGoal = Feet + FVector(0.0, 0.0, Middle);
	HopIn = 0.0;
	RdtAsset::Play(this, TEXT("lompat_damar"), 0.5f);
}

void ADamarCharacter::EndToil()
{
	bToils = bPersists = false;
	HopIn = 1.0;
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	GetCharacterMovement()->SetMovementMode(MOVE_Falling);
	if (ARdtConfluence* Place = ARdtConfluence::Find(GetWorld()))
	{
		Place->Pole.Reset();
	}
}

bool ADamarCharacter::IsLitHere() const
{
	const UHouseStateSubsystem* State = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FConfluenceSim& Sim = State->Confluence;
	const FVector Here = GetActorLocation() - UHouseStateSubsystem::ConfluenceOrigin;
	// Dekat rumahnya sendiri selalu kelihatan. Selebihnya menurut sorot Kirana, dan lampu bengkel sesudah menyala.
	return Sim.Stage >= EConfluence::Scale || FVector::Dist2D(Here, Sim.Eye) < 520.0 || Sim.IsLit(Here, FConfluenceSim::Spread * 1.6);
}

bool ADamarCharacter::Toil(const FRdtInput& Input, float DeltaTime)
{
	UHouseStateSubsystem* State = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	FConfluenceSim& Sim = State->Confluence;
	AHouseCarried* House = State->House.Get();
	const FVector& Zero = UHouseStateSubsystem::ConfluenceOrigin;
	if (Input.Move.Size() > 0.35)
	{
		bPersists = false;
	}
	if (!State->bScene)
	{
		FConfluenceInput Now;
		Now.Move = StepIn >= 1.0 || !Sim.bBusy ? Input.Move : FVector2D::ZeroVector;
		Now.bHold = bPersists;
		Now.bPress = Input.bInteract && StepIn >= 1.0 && Sim.Drift > 0.1;
		Now.Feet = GetActorLocation() - Zero - FVector(0.0, 0.0, Middle);
		Now.Eye = ARdtConfluence::GetEye(*State);
		if (State->bCarried)
		{
			// Selama rumahnya digendong, kacanya ikut menghadap ke depan. Kalau tidak, yang kelihatan cuma ubun-ubun Damar.
			const double Ahead = State->House->Tilted->GetComponentRotation().Yaw, Base = Sim.Facing();
			const double Side = Ahead + FMath::Clamp(FMath::UnwindDegrees(Base + Sim.View.X - Ahead), -70.0, 70.0);
			const double Pull = FMath::Min(1.0, DeltaTime * 6.0);
			Sim.View.X = FMath::UnwindDegrees(Sim.View.X + FMath::UnwindDegrees(Side - Base - Sim.View.X) * Pull);
			Sim.View.Y += (FMath::Clamp(Sim.View.Y, -8.0, 30.0) - Sim.View.Y) * Pull;
		}
		const int32 Nails = Sim.GetNailed();
		Sim.Advance(DeltaTime, Now);
		if (Sim.GetNailed() > Nails || (Sim.Stage == EConfluence::Wheel && Sim.bBusy && Sim.GetNear() < 0) || (Sim.Stage == EConfluence::Lily && Sim.Lever >= 1.0))
		{
			bPersists = false;
		}
	}
	if (!bToils)
	{
		return false;
	}
	PeekAlpha = PeekHold = 0.0f;
	GetMesh()->SetOwnerNoSee(false);
	State->bPeeking = false;
	State->Tilt = RdtMath::Ease(State->Tilt, FVector2D::ZeroVector, DeltaTime, 4.0f);
	ToilPush = RdtMath::Ease(ToilPush, Input.Move, DeltaTime, 9.0f);
	URdtBody* Body = GetBody();
	Body->HoldAlpha = FMath::FInterpConstantTo(Body->HoldAlpha, 0.0f, DeltaTime, 3.0f);
	Body->Balance = FMath::Min(Body->Balance, Body->HoldAlpha);
	if (HopIn < 1.0)
	{
		HopIn = FMath::Min(1.0, HopIn + DeltaTime / 0.6);
		const FVector Leap = HopGoal - StepFrom;
		SetActorLocationAndRotation(FMath::Lerp(StepFrom, HopGoal, HopIn) + FVector(0.0, 0.0, 60.0 * FMath::Sin(HopIn * UE_DOUBLE_PI)), RdtMath::Ease(GetActorRotation(), FRotator(0.0, Leap.Rotation().Yaw, 0.0), DeltaTime, 9.0f), false, nullptr, ETeleportType::TeleportPhysics);
		if (HopIn >= 1.0)
		{
			EndToil();
			RdtAsset::Play(this, TEXT("mendarat"), 0.5f);
		}
		return true;
	}
	if (!Sim.bBusy)
	{
		// Tercebur, atau adegannya yang mengambil alih.
		EndToil();
		return false;
	}
	StepIn = FMath::Min(1.0, StepIn + DeltaTime / 0.6);
	FVector Feet = GetActorLocation() - Zero;
	double Yaw = GetActorRotation().Yaw;
	switch (Sim.Stage)
	{
	case EConfluence::Roots:
		Feet = Sim.GetClimber() + FVector(0.0, Clearing, 0.0);
		Yaw = -90.0;
		break;
	case EConfluence::Crow:
		Feet = Sim.GetClimber() - FVector(Clearing, 0.0, 0.0);
		Yaw = 0.0;
		break;
	case EConfluence::Log:
		Feet = Sim.GetLog() + FVector(-9.0 * Sim.Lean, 0.0, 17.0 + 3.0 * FMath::Sin(Sim.Time * 1.9));
		Yaw = 90.0;
		break;
	case EConfluence::Wheel:
		if (Sim.Thrown >= 0.0)
		{
			// Terlempar ke sisi yang turun, lalu masuk kolam di depan roda.
			const double U = FMath::Clamp(Sim.Thrown / 1.3, 0.0, 1.0), Side = Sim.Stand > 0.0 ? 1.0 : -1.0;
			const FVector From = FConfluenceSim::GetRim(Sim.Stand), To(WheelHub.X + Side * 640.0, 2320.0, Water - 30.0);
			Feet = FMath::Lerp(From, To, U) + FVector(0.0, 0.0, 420.0 * U * (1.0 - U));
			Yaw += 300.0 * DeltaTime;
		}
		else if (!Sim.bRides)
		{
			// Tangganya di sisi dekat, lalu melangkah ke puncak roda.
			const double Up = FMath::Clamp(Sim.Climb / 0.8, 0.0, 1.0), Over = Pick(0.8, 1.0, Sim.Climb);
			Feet = FMath::Lerp(FVector(WheelHub.X, WheelHub.Y - 205.0 + 40.0 * Up, FMath::Lerp(14.0, 862.0, Up)), FConfluenceSim::GetRim(0.0), Over);
			Yaw = 90.0;
		}
		else
		{
			Feet = FConfluenceSim::GetRim(Sim.Stand);
			// Menghadap ke puncak: ia selalu berjalan melawan putarannya. Selagi memaku, menghadap celahnya.
			const double Goes = FMath::Abs(Input.Move.X) > 0.2 ? (Input.Move.X > 0.0 ? 180.0 : 0.0) : 90.0;
			Yaw = FMath::Abs(FMath::FindDeltaAngleDegrees(Yaw, Goes)) < 1.0 ? Goes : Goes;
		}
		break;
	case EConfluence::Scale:
		Feet = Sim.GetBridge(Sim.Across);
		Yaw = Input.Move.Y < -0.3 ? -90.0 : 90.0;
		break;
	default:
		break;
	}
	const double In = Pick(0.0, 1.0, StepIn);
	SetActorLocationAndRotation(FMath::Lerp(StepFrom, Zero + Feet + FVector(0.0, 0.0, Middle), In) + FVector(0.0, 0.0, 30.0 * FMath::Sin(In * UE_DOUBLE_PI)), RdtMath::Ease(GetActorRotation(), FRotator(0.0, Yaw, 0.0), DeltaTime, 9.0f), false, nullptr, ETeleportType::TeleportPhysics);
	// Langkahnya terdengar dari kayu atau batu yang dipijaknya.
	const double Paces = FMath::Abs(Sim.Stage == EConfluence::Wheel ? Input.Move.X * 2.1 : Sim.Stage == EConfluence::Scale ? Input.Move.Y * 1.7 : 0.0);
	const int32 Before = FMath::FloorToInt32(ToilStep);
	ToilStep += (Sim.Stage == EConfluence::Wheel && !Sim.bRides ? 3.2 : Paces) * DeltaTime;
	if (FMath::FloorToInt32(ToilStep) != Before)
	{
		RdtAsset::Vary(this, TEXT("langkah_kayu"), 4, 0.45f, 0.08f);
	}
	if (Sim.Stage == EConfluence::Roots && House)
	{
		// Rumahnya turun bersama Damar di tali yang sama, dan terayun oleh tiap gerakannya.
		const double Fell = Sim.Roots.Slip >= 0.0 ? FMath::Exp(-2.2 * Sim.Roots.Slip) : 0.0;
		SwingPush = RdtMath::Ease(SwingPush, Sim.Roots.Step < 1.0 ? 1.0 : 0.35, double(DeltaTime), 1.6);
		const double Sway = FMath::Sin(Sim.Time * 1.35) * (4.0 + 5.0 * SwingPush) + 15.0 * Fell * FMath::Sin(Sim.Time * 9.0);
		const FVector Hung(330.0 * FMath::Tan(FMath::DegreesToRadians(Sway)) * 0.45, 330.0, FMath::Min(Sim.GetClimber().Z + 105.0, RootTop + 260.0));
		const FTransform Goal(FRotator(0.0, -90.0 + 0.6 * Sway, 0.0), Zero + Hung);
		if (StepIn < 1.0)
		{
			// Diangkat dulu dari kepalanya, baru digeser, supaya rambutnya tidak menembus lantai rumah.
			House->Hang(FTransform(FQuat::Slerp(House->GetActorQuat(), Goal.GetRotation(), In), FMath::Lerp(House->GetActorLocation(), Goal.GetLocation(), In) + FVector(0.0, 0.0, StepIn < 0.3 ? 420.0 * DeltaTime : 0.0)), FQuat::Identity);
		}
		else
		{
			House->Hang(Goal, FRotator(0.0, 0.0, 0.7 * Sway).Quaternion());
		}
		State->Tilt = FVector2D(0.35 * Sway, 0.0);
	}
	if (AController* Owning = GetController())
	{
		Owning->SetControlRotation(FRotator(-14.0, Sim.Stage == EConfluence::Roots ? -90.0 : Sim.Stage == EConfluence::Crow ? 0.0 : 90.0, 0.0));
	}
	return true;
}

bool ADamarCharacter::ActInConfluence(FRdtActing& Acting, float DeltaTime)
{
	const UHouseStateSubsystem* State = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FConfluenceSim& Sim = State->Confluence;
	if (State->Beat != EStoryBeat::Tempuran)
	{
		return false;
	}
	const FVector& Zero = UHouseStateSubsystem::ConfluenceOrigin;
	const FTransform& Space = GetMesh()->GetComponentTransform();
	const double Time = GetWorld()->GetTimeSeconds();
	if (!bToils)
	{
		if (Sim.Stage == EConfluence::Lily && bPersists)
		{
			// Menekan tuasnya dengan seluruh berat badan.
			Acting.Lean.X += 24.0 + 5.0 * FMath::Sin(Time * 5.0);
			Acting.Crouch += float(10.0 + 14.0 * Sim.Lever);
			for (int32 Side = 0; Side < 2; ++Side)
			{
				Acting.Press(Side, FVector(Side ? -13.0 : 13.0, 42.0, 82.0 - 26.0 * Sim.Lever), FVector(0.0, 1.0, 0.0), FVector(0.0, 0.0, -1.0));
			}
			return true;
		}
		return false;
	}
	Acting = FRdtActing();
	Acting.bFloat = true;
	if (HopIn < 1.0)
	{
		Acting.Kick = 0.4f;
		return true;
	}
	const auto Grip = [&](int32 Side, const FVector& World, const FVector& Bar, double Radius)
	{
		FVector Spot = Space.InverseTransformPosition(World);
		Spot.X += Side ? -9.0 : 9.0;
		Acting.Grab(Side, Spot, FVector(0.0, 0.6, 0.8), FVector(0.0, 1.0, -0.4), Radius, Bar);
	};
	switch (Sim.Stage)
	{
	case EConfluence::Roots:
	case EConfluence::Crow:
	{
		const bool bRoots = Sim.Stage == EConfluence::Roots;
		const FHoldWall& Wall = bRoots ? Sim.Roots : Sim.Cliff;
		if (Wall.Slip >= 0.0 && Wall.Slip < 1.0)
		{
			// Lepas dari pegangannya: tangan mencari-cari, kaki menendang, sampai talinya menahan.
			const double Loose = 1.0 - Pick(0.7, 1.0, Wall.Slip);
			Acting.Kick = float(0.9 * Loose);
			Acting.Flail = float(0.55 * Loose);
			Acting.Lean = FVector2D(-20.0 * Loose, 14.0 * FMath::Sin(Wall.Slip * 8.0) * Loose);
			return true;
		}
		const double Step = Wall.Step;
		const FVector Clear = bRoots ? FVector(0.0, 13.0, 0.0) : FVector(-13.0, 0.0, 0.0);
		const FVector From = Zero + Clear + Sim.GetHold(Wall, (Wall.FromLane - 1) * FHoldWall::LaneWide, Wall.FromRow), To = Zero + Clear + Sim.GetHold(Wall, (Wall.Lane - 1) * FHoldWall::LaneWide, Wall.Row);
		// Tangan di sisi tujuan berangkat lebih dulu, yang satunya menyusul.
		const int32 Lead = Wall.Lane > Wall.FromLane || (Wall.Lane == Wall.FromLane && (Wall.Row & 1)) ? 1 : 0;
		for (int32 Side = 0; Side < 2; ++Side)
		{
			const double Go = Side == Lead ? Pick(0.0, 0.55, Step) : Pick(0.45, 1.0, Step);
			Grip(Side, FMath::Lerp(From, To, Go) + Clear * 1.6 * FMath::Sin(Go * UE_DOUBLE_PI), FVector::XAxisVector, 5.0);
		}
		const double Turn = (Wall.FromRow + (Wall.Row - Wall.FromRow) * Step + (Wall.Row == Wall.FromRow ? Step : 0.0)) * UE_DOUBLE_PI;
		Acting.Sit = 1.0f;
		// Telapaknya menginjak pegangan yang di bawahnya. Di akar pegangannya terlalu rapat, jadi telapaknya menjepit batangnya. Kaki seberang tangan yang berangkat menyusul paling akhir.
		const auto Tread = [&](int32 Lane, int32 Row)
		{
			return Zero + Clear * 0.6 + Sim.GetHold(Wall, (Lane - 1) * FHoldWall::LaneWide, Row) + FVector(0.0, 0.0, bRoots ? -114.0 : 15.0 - Wall.Pitch);
		};
		for (int32 Side = 0; Side < 2; ++Side)
		{
			const double Go = Side == Lead ? Pick(0.4, 0.95, Step) : Pick(0.15, 0.7, Step);
			const FVector Sole = FMath::Lerp(Tread(Wall.FromLane, Wall.FromRow), Tread(Wall.Lane, Wall.Row), Go) + Clear * 1.3 * FMath::Sin(Go * UE_DOUBLE_PI);
			Acting.Feet[Side] = Space.InverseTransformPosition(Sole) + FVector(Side ? -10.0 : 10.0, -7.0, 0.0);
		}
		Acting.Lean = FVector2D(-6.0, 5.0 * FMath::Sin(Turn));
		Acting.Gaze = Step < 1.0 ? To : bRoots ? GetActorLocation() + FVector(0.0, -30.0, -160.0) : Zero + Sim.GetCrow();
		return true;
	}
	case EConfluence::Log:
	{
		const double Jab = Sim.Jab < 0.55 ? FMath::Sin(FMath::Clamp(Sim.Jab / 0.55, 0.0, 1.0) * UE_DOUBLE_PI) : 0.0;
		Acting.Crouch = float(12.0 + 8.0 * FMath::Abs(Sim.Lean) + 10.0 * Jab);
		Acting.Straddle = 13.0f;
		Acting.Lean = FVector2D(4.0 + 17.0 * Jab, -26.0 * Sim.Lean);
		// Galahnya melintang di depan badan sebagai penyeimbang, dan dijulurkan waktu mengait.
		const FVector Hold(0.0, 34.0 + 26.0 * Jab, 86.0 - 6.0 * Jab);
		const double Turn = FMath::Lerp(8.0, 86.0, FMath::Max(Jab, Pick(0.7, 0.85, Sim.Drift) * 0.72));
		const FVector Bar = FRotator(-7.0 - 9.0 * Jab, Turn, 0.0).RotateVector(FVector(1.0, 0.0, 0.32 * Sim.Lean)).GetSafeNormal();
		Acting.Grab(0, Hold - Bar * 4.0, FVector(0.0, 0.8, 0.5), FVector(0.0, 0.3, -1.0), 2.6, Bar);
		Acting.Grab(1, Hold - Bar * 36.0, FVector(0.0, 0.8, 0.5), FVector(0.0, 0.3, -1.0), 2.6, Bar);
		if (ARdtConfluence* Place = ARdtConfluence::Find(GetWorld()))
		{
			Place->Pole = FTransform(Space.TransformVectorNoScale(Bar).ToOrientationQuat(), Space.TransformPosition(Hold));
		}
		Acting.Gaze = Zero + Sim.GetFloater();
		return true;
	}
	case EConfluence::Wheel:
		if (Sim.Thrown >= 0.0)
		{
			Acting.Kick = 1.0f;
			Acting.Flail = 1.0f;
			Acting.Lean = FVector2D(30.0 * FMath::Sin(Sim.Thrown * 7.0), 20.0);
			return true;
		}
		if (!Sim.bRides)
		{
			const double Turn = Sim.Climb * 9.0 * UE_DOUBLE_PI;
			Acting.Sit = 1.0f;
			for (int32 Side = 0; Side < 2; ++Side)
			{
				const double Sign = Side ? -1.0 : 1.0;
				double Swing = 0.0;
				// Anak tangga pertama dan jaraknya sama dengan kuda-kuda roda di Tools/buat_tempuran.py.
				constexpr double Pitch = 848.0 / 26.0;
				const double Height = (Space.GetLocation().Z - Zero.Z - WheelHub.Z + 386.0) / Pitch, Rung = RdtMath::HoldRung(Height, Side, Swing) + 1.0;
				Acting.Feet[Side] = FVector(Sign * 9.0, 25.0 - 13.0 * Swing, (Rung - Height) * Pitch + 11.0);
				Acting.Grab(Side, FVector(Sign * 19.0, 34.0, 122.0 + Sign * 15.0 * FMath::Sin(Turn)), FVector(0.0, 1.0, 0.4), FVector(-Sign, 0.25, 0.0), 2.6, FVector::ZAxisVector);
			}
			return true;
		}
		if (bPersists)
		{
			// Berlutut di celahnya. Tangan kanan mengayun palu, kiri menahan bilahnya.
			const double Hit = FMath::Abs(FMath::Sin(Time * 6.5));
			Acting.Crouch = 34.0f;
			Acting.Lean = FVector2D(26.0, 0.0);
			Acting.Press(0, FVector(17.0, 40.0, 34.0), FVector(0.0, 1.0, 0.0), FVector(0.0, 0.0, -1.0));
			Acting.Grab(1, FVector(-14.0, 38.0, 44.0 + 42.0 * Hit), FVector(0.4, 0.8, 0.0), FVector(1.0, 0.0, 0.0), 2.2, FVector(0.0, 0.7, 0.7));
			Acting.Gaze = GetActorLocation() + GetActorForwardVector() * 40.0 - FVector(0.0, 0.0, 90.0);
			return true;
		}
		break;
	default:
		break;
	}
	// Berjalan di kayu yang bergerak: lutut ditekuk, badan mengimbangi miringnya.
	const bool bWheel = Sim.Stage == EConfluence::Wheel;
	const double Walks = FMath::Min(1.0, FMath::Abs(bWheel ? ToilPush.X : ToilPush.Y));
	Acting.Crouch = 7.0f;
	Acting.Straddle = 4.0f;
	Acting.Sit = float(0.13 * Walks);
	Acting.Pedal = float(0.75 * Walks);
	Acting.Crank = ToilStep * UE_DOUBLE_PI;
	Acting.Flail = float(bWheel ? 0.10 * Pick(26.0, 54.0, FMath::Abs(Sim.Stand)) * 5.0 : 0.35 * Pick(7.0, 14.0, FMath::Abs(Sim.Tilt)));
	Acting.Lean = bWheel ? FVector2D(6.0 * Walks, 0.0) : FVector2D(FMath::Clamp(-Sim.Tilt * 0.8, -14.0, 14.0), 3.0 * FMath::Sin(Time * 2.0));
	Acting.Gaze = GetActorLocation() + GetActorForwardVector() * 260.0 - FVector(0.0, 0.0, 40.0);
	return true;
}

void ADamarCharacter::ToilCamera(float DeltaTime, FMinimalViewInfo& View)
{
	const UHouseStateSubsystem* State = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	if (State->Beat != EStoryBeat::Tempuran)
	{
		ToilView = 0.0f;
		return;
	}
	const FConfluenceSim& Sim = State->Confluence;
	ToilView = FMath::FInterpConstantTo(ToilView, bToils && HopIn >= 1.0 ? 1.0f : 0.0f, DeltaTime, 1.5f);
	if (ToilView <= 0.0f)
	{
		ToilFrom = FVector::ZeroVector;
		return;
	}
	const FVector Him = GetActorLocation();
	FVector From = ToilFrom, Aim = ToilAim;
	float Wide = 66.0f;
	if (bToils)
	{
		switch (Sim.Stage)
		{
		case EConfluence::Roots:
			// Serong dari kanan: Damar, pegangan di bawahnya, dan rumah yang bergantung kelihatan bersama.
			From = Him + FVector(-330.0, 470.0, 40.0);
			Aim = FVector(UHouseStateSubsystem::ConfluenceOrigin.X + 20.0, Him.Y + 90.0, Him.Z - 45.0);
			break;
		case EConfluence::Crow:
			From = Him + FVector(-520.0, -90.0, 40.0);
			Aim = Him + FVector(0.0, 0.0, 85.0);
			break;
		case EConfluence::Log:
			From = Him + FVector(60.0, -430.0, 150.0);
			Aim = Him + FVector(0.0, 240.0, 0.0);
			break;
		case EConfluence::Wheel:
			From = UHouseStateSubsystem::ConfluenceOrigin + FVector(WheelHub.X, WheelHub.Y - 780.0, FMath::Max(300.0, Him.Z + 120.0 - UHouseStateSubsystem::ConfluenceOrigin.Z));
			Aim = FVector(FMath::Lerp(UHouseStateSubsystem::ConfluenceOrigin.X + WheelHub.X, Him.X, 0.55), Him.Y, Him.Z - 40.0);
			Wide = 70.0f;
			break;
		case EConfluence::Scale:
			From = Him + FVector(150.0, -430.0, 175.0);
			Aim = Him + FVector(0.0, 260.0, 20.0);
			break;
		default:
			break;
		}
	}
	if (ToilFrom.IsZero())
	{
		ToilFrom = From;
		ToilAim = Aim;
	}
	ToilFrom = RdtMath::Ease(ToilFrom, From, DeltaTime, 5.0f);
	ToilAim = RdtMath::Ease(ToilAim, Aim, DeltaTime, 6.5f);
	const double Blend = FMath::SmoothStep(0.0f, 1.0f, ToilView);
	View.Location = FMath::Lerp(View.Location, ToilFrom, Blend);
	View.Rotation = FQuat::Slerp(View.Rotation.Quaternion(), (ToilAim - ToilFrom).Rotation().Quaternion(), Blend).Rotator();
	View.FOV = FMath::Lerp(View.FOV, Wide, float(Blend));
}
