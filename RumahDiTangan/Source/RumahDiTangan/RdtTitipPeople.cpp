// Kedua tokoh di bagian Titipan Tetangga: Damar di lumpur dan ditarik layangan, Kirana membawa barang dan berdiri di ujung papan jemuran.
#include "Camera/CameraTypes.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HouseCarried.h"
#include "HouseStateSubsystem.h"
#include "RdtBody.h"
#include "RdtCharacters.h"
#include "RdtMath.h"
#include "RdtPuffs.h"
#include "RdtSound.h"
#include "RdtTilt.h"
#include "RdtTitip.h"

namespace
{
	double Smooth(double T) { return FMath::SmoothStep(0.0, 1.0, T); }

	/** Telapak kaki Kirana dari lantai dapur ke ujung papan: melangkah ke jendela, melompat ke ambang, lalu berjalan di papan. */
	FVector PerchPath(const FVector& From, double T)
	{
		const FVector Foot(496.0, RdtTitip::PlankY, 0.0), Sill(574.0, RdtTitip::PlankY, RdtTitip::PlankTop + 1.0);
		if (T < 0.2)
		{
			return FMath::Lerp(From, Foot, Smooth(T / 0.2));
		}
		if (T < 0.5)
		{
			// Naiknya mendahului majunya, supaya kakinya tidak menembus meja cuci piring.
			const double Along = (T - 0.2) / 0.3;
			return FVector(FMath::Lerp(Foot.X, Sill.X, FMath::Pow(Along, 2.4)), Foot.Y, Sill.Z * FMath::Sin(Along * UE_DOUBLE_HALF_PI) + 13.0 * FMath::Sin(Along * UE_DOUBLE_PI));
		}
		return FMath::Lerp(Sill, RdtTitip::Perch, Smooth((T - 0.5) / 0.5));
	}

	/** 1 selama badannya melewati lubang jendela, yang tingginya cuma 124 cm. */
	double Stoop(double T)
	{
		return FMath::SmoothStep(0.36, 0.52, T) * (1.0 - FMath::SmoothStep(0.72, 0.86, T));
	}
}

// ---------------------------------------------------------------- Damar

bool ADamarCharacter::ActInTitip(FRdtActing& Acting, float DeltaTime)
{
	const UHouseStateSubsystem* State = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	if (State->Beat != EStoryBeat::Titipan)
	{
		return false;
	}
	const ARdtTitip* Titip = ARdtTitip::Find(GetWorld());
	const FTitipSim& Sim = State->Titip;
	const double Time = GetWorld()->GetTimeSeconds();
	if (!Titip)
	{
		return false;
	}
	if (Sim.Mud >= 0.0)
	{
		// Kakinya terbenam: hanya pinggangnya yang bisa menggeliat, dan matanya mencari adiknya.
		const double Fresh = FMath::Exp(-1.6 * Sim.Mud);
		Acting.Lean += FVector2D(5.0 + 12.0 * Fresh + 4.0 * FMath::Sin(Time * 6.3), 9.0 * FMath::Sin(Time * 4.1));
		Acting.Crouch += 4.0f + 3.0f * float(FMath::Sin(Time * 6.3));
		Acting.Gaze = Sim.Mud < 0.7 ? GetActorLocation() + GetActorForwardVector() * 60.0 - FVector(0.0, 0.0, 90.0) : State->House->Tilted->GetComponentLocation() + FVector(0.0, 0.0, 30.0);
		return true;
	}
	if (Titip->BoostAge < 1.6 && !IsOnGround())
	{
		// Bergelantungan di rumah yang ditarik layangan: badannya tertinggal, kakinya mengayuh udara.
		const double Pull = 1.0 - FMath::SmoothStep(0.5, 1.3, Titip->BoostAge);
		Acting.Crouch = 0.0f;
		Acting.Kick = 0.45f + 0.45f * float(Pull);
		Acting.Lean = FVector2D(-15.0 * Pull + 8.0 * (1.0 - Pull), 4.0 * FMath::Sin(Time * 5.0));
		Acting.Gaze = GetActorLocation() + GetActorForwardVector() * 260.0 - FVector(0.0, 0.0, 70.0 * (1.0 - Pull));
		return true;
	}
	if (Sim.Where == ETitip::Sky && GetActorLocation().Y < -880.0 && IsOnGround())
	{
		// Pematang licin selebar dua telapak: langkahnya hati-hati, badannya menahan tarikan ke arah angin.
		const double Taut = 0.4 + 0.6 * Sim.Power;
		const FVector Wind = GetActorTransform().InverseTransformVectorNoScale(FRotator(0.0, FTitipSim::WindYaw, 0.0).Vector());
		Acting.Lean += FVector2D(-Wind.X, Wind.Y) * 6.0 * Taut;
		Acting.Straddle += 3.0f;
		Acting.Crouch += 3.0f;
		Acting.Gaze = GetVelocity().Size2D() < 40.0 ? Titip->GetKite() : GetActorLocation() + GetActorForwardVector() * 190.0 - FVector(0.0, 0.0, 80.0);
		return true;
	}
	return false;
}

void ADamarCharacter::ThrowCamera(float DeltaTime, FMinimalViewInfo& View)
{
	const UHouseStateSubsystem* State = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FTitipSim& Sim = State->Titip;
	const bool bThrows = State->Beat == EStoryBeat::Titipan && Sim.Now < FTitipSim::Layangan && !Sim.bDone
		&& (Sim.Where == ETitip::Plank || Sim.Where == ETitip::Flying || Sim.Where == ETitip::Lost || (Sim.Where == ETitip::Home && Sim.Age < 1.4));
	ThrowView = FMath::FInterpConstantTo(ThrowView, bThrows ? 1.0f : 0.0f, DeltaTime, 2.2f);
	const double Blend = Smooth(ThrowView) * Smooth(PeekAlpha);
	if (Blend <= 0.0)
	{
		return;
	}
	// Dari atas bahu kiri: rumahnya, papan jemurannya, dan tempat barangnya akan jatuh terlihat sekaligus.
	const FTransform Body(FRotator(0.0, GetActorRotation().Yaw, 0.0), GetActorLocation());
	const FVector From = Body.TransformPosition(FVector(-92.0, -78.0, 178.0)), To = Body.TransformPosition(FVector(62.0, 66.0, 0.0));
	View.Location = FMath::Lerp(View.Location, From, Blend);
	View.Rotation = FQuat::Slerp(View.Rotation.Quaternion(), (To - From).ToOrientationQuat(), Blend).Rotator();
	View.FOV = FMath::Lerp(View.FOV, 66.0f, float(Blend));
}

// ---------------------------------------------------------------- Kirana

void AKiranaCharacter::TickPerch(float DeltaTime)
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	const bool bWants = House->Beat == EStoryBeat::Titipan && House->Titip.Where == ETitip::Sky;
	if (Perch <= 0.0 && !bWants)
	{
		return;
	}
	if (House->bTiny || House->IsAway() || House->IsWashedOut())
	{
		Perch = PerchSteer = 0.0;
		return;
	}
	const FVector Origin = UHouseStateSubsystem::InteriorOrigin;
	if (Perch <= 0.0)
	{
		PerchFrom = House->GetKiranaFeet();
		PerchFrom.Z = 0.0;
		PerchYaw = GetActorRotation().Yaw;
		bGripping = false;
		Drift = FVector2D::ZeroVector;
		Movement->StopMovementImmediately();
		Movement->SetMovementMode(MOVE_None);
		RdtAsset::Play(this, TEXT("lompat_kirana"), 0.6f, 1.05f);
	}
	const double Before = Perch;
	Perch = FMath::FInterpConstantTo(Perch, bWants ? 1.0 : 0.0, double(DeltaTime), bWants ? 1.0 / 2.1 : 1.0 / 1.7);
	if (Perch >= 1.0)
	{
		// Pulangnya selalu ke lantai di depan jendela.
		PerchFrom = FVector(470.0, RdtTitip::PlankY, 0.0);
		PerchYaw = 0.0;
	}
	for (const double Step : {0.5, 0.68, 0.86})
	{
		if ((Before < Step) != (Perch < Step))
		{
			RdtAsset::Vary(this, TEXT("langkah_kayu"), 4, 0.6f, 0.0f, 1.15f);
		}
	}
	const double Sway = Perch >= 1.0 ? 0.4 * House->Titip.S : 0.0;
	const double Turn = Perch < 0.2 ? FMath::Lerp(PerchYaw, PerchYaw + FRotator::NormalizeAxis(-PerchYaw), Smooth(Perch / 0.2)) : Sway;
	SetActorLocationAndRotation(Origin + PerchPath(PerchFrom, Perch) + FVector(0.0, 0.0, 96.0 + 2.0), FRotator(0.0, Turn, 0.0), false, nullptr, ETeleportType::TeleportPhysics);
	if (Perch <= 0.0)
	{
		PerchSteer = 0.0;
		Movement->SetMovementMode(MOVE_Falling);
	}
}

bool AKiranaCharacter::WorkTitip(const FRdtInput& Input, float DeltaTime)
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FTitipSim& Sim = House->Titip;
	const bool bSky = House->Beat == EStoryBeat::Titipan && Sim.Where == ETitip::Sky;
	if (!bSky && Perch <= 0.0)
	{
		PerchSteer = 0.0;
		return false;
	}
	bGripping = false;
	PerchSteer = RdtMath::Ease(PerchSteer, bSky && Perch >= 1.0 ? FMath::Clamp(Input.Move.X, -1.0, 1.0) : 0.0, DeltaTime, 14.0);
	if (bSky && Perch >= 1.0 && (Input.bInteract || Input.bJump))
	{
		if (ARdtTitip* Titip = ARdtTitip::Find(GetWorld()))
		{
			Titip->PressTug();
		}
	}
	return true;
}

bool AKiranaCharacter::ActInTitip(FRdtActing& Acting, float DeltaTime)
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FTitipSim& Sim = House->Titip;
	const double Time = GetWorld()->GetTimeSeconds();
	if (Perch > 0.0)
	{
		const double Low = Stoop(Perch), Up = FMath::SmoothStep(0.2, 0.3, Perch) * (1.0 - FMath::SmoothStep(0.46, 0.56, Perch));
		Acting.Crouch = 40.0f * float(Low) + 6.0f;
		Acting.Lean = FVector2D(36.0 * Low + 6.0 * Up, 0.0);
		Acting.Straddle = 5.0f;
		if (Up > 0.0)
		{
			// Bertumpu dengan kedua tangan di ambang waktu melompat naik.
			const FTransform& Space = GetMesh()->GetComponentTransform();
			for (int32 Side = 0; Side < 2; ++Side)
			{
				const FVector Edge = UHouseStateSubsystem::InteriorOrigin + FVector(566.0, RdtTitip::PlankY + (Side ? 17.0 : -17.0), RdtTitip::PlankTop + 2.0);
				Acting.Press(Side, Space.InverseTransformPosition(Edge), FVector(0.0, 1.0, 0.0), FVector(0.0, 0.0, -1.0), 0.45);
			}
			Acting.Kick = 0.5f * float(Up);
		}
		if (Perch < 1.0 || Sim.Where != ETitip::Sky)
		{
			Acting.Crouch += 1.6f * float(FMath::Abs(FMath::Sin(Perch * 24.0)));
			return true;
		}
		// Memegang benang: condong ke belakang melawan tarikannya, dan tangannya mengulur bergantian.
		const double Fresh = FMath::Clamp(Sim.TugAge / 0.42, 0.0, 1.0), Heave = Fresh < 1.0 ? FMath::Sin(UE_DOUBLE_PI * FMath::Sqrt(Fresh)) : 0.0;
		const double Side = Sim.S / FTitipSim::Edge, Fear = FMath::Clamp((FMath::Abs(Sim.S) - FTitipSim::Good) / 20.0, 0.0, 1.0) + (Sim.Stall > 0.0 ? 1.0 : 0.0);
		Acting.Lean = FVector2D(-7.0 - 8.0 * Sim.Power - 12.0 * Heave, -12.0 * Side - 9.0 * PerchSteer);
		Acting.Crouch = 8.0f + 5.0f * float(Sim.Power) + 13.0f * float(Heave) + 1.4f * float(FMath::Sin(Time * 2.3));
		Acting.Straddle = 7.0f;
		FVector Pair[2];
		for (int32 Index = 0; Index < 2; ++Index)
		{
			const double Way = Index ? -1.0 : 1.0, Pay = FMath::Sin(Time * 2.6 + (Index ? UE_DOUBLE_PI : 0.0));
			Pair[Index] = FVector(Way * 5.0 + 9.0 * Side, 33.0 + 5.0 * Way * (1.0 - Heave) + 2.5 * Pay - 9.0 * Heave, 100.0 + 5.0 * Way + 3.0 * Pay - 32.0 * Heave + 1.2 * Fear * FMath::Sin(Time * 33.0 + Index));
		}
		if (const ARdtTitip* Titip = ARdtTitip::Find(GetWorld()))
		{
			// Tangan kanan memegang ujung benangnya, tangan kiri di depannya pada benang yang sama.
			const FTransform& Space = GetMesh()->GetComponentTransform();
			const FVector String = Space.InverseTransformVectorNoScale((ARdtTitip::ToRoom(*House, Titip->GetKite()) - Space.TransformPosition(Pair[1])).GetSafeNormal());
			const double Gap = 13.0 + 0.5 * (Pair[0].Y - Pair[1].Y);
			Acting.Grab(1, Pair[1], FVector(0.0, 1.0, -0.3), FVector(1.0, 0.0, 0.0), 0.5, String);
			Acting.Grab(0, Pair[1] + String * Gap, FVector(0.0, 1.0, -0.3), FVector(-1.0, 0.0, 0.0), 0.5, String);
			Acting.Gaze = GetActorLocation() + (ARdtTitip::ToRoom(*House, Titip->GetKite()) - GetActorLocation()).GetSafeNormal() * 500.0;
		}
		return true;
	}
	if (House->Beat != EStoryBeat::Titipan)
	{
		return false;
	}
	if (Sim.Where == ETitip::Arms)
	{
		// Barangnya setinggi dadanya: dipeluk dari bawah, badannya condong ke belakang mengimbangi beratnya.
		const double Wide = Sim.Now == FTitipSim::Rantang ? 11.2 : Sim.Now == FTitipSim::Kentongan ? 11.0 : 17.0;
		const double High = Sim.Now == FTitipSim::Rantang ? 74.0 : Sim.Now == FTitipSim::Kentongan ? 83.0 : 85.5, Deep = Sim.Now == FTitipSim::Layangan ? 35.0 : 34.9;
		const double Bob = 1.6 * FMath::Sin(Time * 9.0) * FMath::Clamp(GetVelocity().Size2D() / 200.0, 0.0, 1.0);
		for (int32 Side = 0; Side < 2; ++Side)
		{
			const double Sign = Side ? -1.0 : 1.0;
			const FVector Spot(Sign * Wide, Deep, High + Bob);
			if (Sim.Now == FTitipSim::Kentongan)
			{
				// Rebah melintang: disangga dari bawah, jarinya melingkar ke depan.
				Acting.Grab(Side, Spot, FVector(0.0, 1.0, 0.0), FVector(0.0, 0.0, 1.0), 7.4, FVector::XAxisVector);
			}
			else if (Sim.Now == FTitipSim::Rantang)
			{
				Acting.Press(Side, Spot, FVector(-Sign * 0.1, 1.0, 0.1), FVector(-Sign, 0.0, 0.25), 0.34);
			}
			else
			{
				// Rangka bawah layangan yang miring dari ujung sayap ke ekornya.
				Acting.Grab(Side, Spot, FVector(0.0, 1.0, 0.0), FVector(-Sign * 0.81, 0.0, 0.58), 0.6);
			}
		}
		Acting.Lean.X -= Sim.Now == FTitipSim::Layangan ? 2.0 : 6.0;
		Acting.Crouch += 3.0f;
		Acting.Straddle += 2.0f;
		return true;
	}
	if (Sim.Where == ETitip::Plank && Sim.X < 700.0 && (bGripping || Sim.Age < 0.45) && FVector::Dist2D(House->GetKiranaFeet(), RdtTitip::WindowStand) < 130.0)
	{
		// Bukan lantai yang dipegangnya, tapi barang di papan: badannya menjulur lewat ambang.
		const FTransform& Space = GetMesh()->GetComponentTransform();
		const FVector Thing = UHouseStateSubsystem::InteriorOrigin + FVector(FMath::Min(Sim.X, 590.0), RdtTitip::PlankY, RdtTitip::PlankTop + (Sim.Now == FTitipSim::Rantang ? 13.0 : 8.0));
		const double Slope = FMath::Clamp(FMath::Abs(House->Tilt.X) / 25.0, 0.0, 1.0), Shake = Slope * 0.8 * FMath::Sin(Time * 37.0);
		for (int32 Side = 0; Side < 2; ++Side)
		{
			const FVector Grip = Space.InverseTransformPosition(Thing + FVector(-3.0, (Side ? 1.0 : -1.0) * (Sim.Now == FTitipSim::Kentongan ? 19.6 : 11.9), 0.0));
			const double Sign = Side ? -1.0 : 1.0;
			Acting.Press(Side, FVector(Grip.X, FMath::Min(Grip.Y, 64.0), Grip.Z + Shake), FVector(-Sign * 0.1, 1.0, 0.0), FVector(-Sign, 0.1, 0.0), 0.3);
		}
		Acting.Lean.X += 21.0;
		Acting.Straddle = 7.0f;
		Acting.Crouch = 4.0f + 3.0f * float(Slope);
		Acting.Gaze = Thing + FVector(120.0, 0.0, 0.0);
		return true;
	}
	return false;
}

void AKiranaCharacter::PerchCamera(FMinimalViewInfo& View) const
{
	const double Alpha = FMath::SmoothStep(0.12, 0.92, Perch);
	if (Alpha <= 0.0)
	{
		return;
	}
	// Ikut keluar lewat lubang jendelanya, lalu berhenti di belakang bahunya dengan seluruh langit di depan.
	const FVector Origin = UHouseStateSubsystem::InteriorOrigin;
	const FVector A = View.Location, B = Origin + FVector(540.0, -20.0, 172.0), C = Origin + FVector(640.0, 12.0, 188.0), D = Origin + FVector(626.0, 58.0, 288.0);
	const double Rest = 1.0 - Alpha;
	View.Location = A * (Rest * Rest * Rest) + B * (3.0 * Rest * Rest * Alpha) + C * (3.0 * Rest * Alpha * Alpha) + D * (Alpha * Alpha * Alpha);
	const double Sway = GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Titip.S;
	const FQuat Look = FRotator(4.0, -9.0 + 0.45 * Sway, 0.0).Quaternion();
	View.Rotation = FQuat::Slerp(View.Rotation.Quaternion(), Look, FMath::SmoothStep(0.0, 0.7, Alpha)).Rotator();
	View.FOV = FMath::Lerp(View.FOV, 86.0f, float(Alpha));
}
