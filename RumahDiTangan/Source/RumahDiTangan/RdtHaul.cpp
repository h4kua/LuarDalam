// Gerak keduanya di Tangga Air: Damar memutar engkol dan menghela rakit pakai tali, Kirana jadi pemberat, menimba, dan menarik tali tambat.
#include "GameFramework/CharacterMovementComponent.h"
#include "HouseCarried.h"
#include "HouseStateSubsystem.h"
#include "RdtBak.h"
#include "RdtBody.h"
#include "RdtCharacters.h"
#include "RdtInput.h"
#include "RdtMath.h"
#include "RdtPuffs.h"
#include "RdtSound.h"

namespace
{
	constexpr double Middle = 96.0;
}

bool ADamarCharacter::Haul(const FRdtInput& Input, float DeltaTime)
{
	UHouseStateSubsystem* State = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	FBakInput& Now = State->BakNow;
	const FBakSim& Sim = State->Bak;
	const FVector Feet = GetActorLocation() - UHouseStateSubsystem::BakOrigin - FVector(0.0, 0.0, Middle);
	Now.Gate = -1;
	Now.Hand = Feet.X;
	if (State->bCarried || State->bScene || Out != EOut::None)
	{
		bPersists = Now.bTow = false;
		return false;
	}
	const int32 Gate = ARdtBak::GetCrankNear(Feet);
	// Engkol yang sudah mentok dilepas sendiri. Yang ompong tidak, karena harus ditahan.
	if (Input.Move.Size() > 0.35 || Gate < 0 || (Sim.Latch == Gate && !FBakSim::IsWorn(Gate)))
	{
		bPersists = false;
	}
	if (bPersists)
	{
		Now.Gate = Gate;
		Now.bTow = false;
		State->bPeeking = false;
		PeekAlpha = PeekHold = 0.0f;
		GetMesh()->SetOwnerNoSee(false);
		URdtBody* Body = GetBody();
		Body->HoldAlpha = FMath::FInterpConstantTo(Body->HoldAlpha, 0.0f, DeltaTime, 3.0f);
		Body->Balance = FMath::Min(Body->Balance, Body->HoldAlpha);
		GetCharacterMovement()->StopMovementImmediately();
		const FVector Goal = UHouseStateSubsystem::BakOrigin + ARdtBak::GetStand(Gate), Here = GetActorLocation();
		SetActorLocationAndRotation(RdtMath::Ease(Here, FVector(Goal.X, Goal.Y, Here.Z), DeltaTime, 9.0f), RdtMath::Ease(GetActorRotation(), FRotator::ZeroRotator, DeltaTime, 10.0f));
		return true;
	}
	if (Now.bTow)
	{
		const double Off = Feet.X - Sim.X, Far = FMath::Abs(Off) - FBakSim::Rope;
		if (!Sim.bLoaded || Sim.bDone || Sim.Sunk >= 0.0 || FMath::Abs(Off) > FBakSim::Reach)
		{
			Now.bTow = false;
		}
		else if (Far > 0.0)
		{
			// Talinya kencang: langkahnya tertahan sampai rakitnya ikut.
			UCharacterMovementComponent* Movement = GetCharacterMovement();
			const double Toward = FMath::Sign(Off), Most = FMath::Max(0.0, Sim.V * Toward) + FMath::Max(0.0, 46.0 - Far) * 2.2;
			if (Movement->Velocity.X * Toward > Most)
			{
				Movement->Velocity.X = Most * Toward;
			}
		}
	}
	return false;
}

bool ADamarCharacter::ActHaul(FRdtActing& Acting)
{
	const UHouseStateSubsystem* State = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	ARdtBak* Place = State->Beat == EStoryBeat::Bak && !State->bTrail ? ARdtBak::Find(GetWorld()) : nullptr;
	if (!Place)
	{
		return false;
	}
	const FTransform& Space = GetMesh()->GetComponentTransform();
	const FBakInput& Now = State->BakNow;
	const FBakSim& Sim = State->Bak;
	if (bPersists && Now.Gate >= 0)
	{
		// Dua tangan di satu gagang, badannya ikut maju mundur bersama putarannya.
		const double Turn = Place->GetSpin(Now.Gate), Round = FMath::Sin(Turn), High = FMath::Cos(Turn);
		const FVector Hold = Place->GetHandle(Now.Gate);
		const FVector Bar = Space.InverseTransformVectorNoScale(FVector::YAxisVector);
		const bool bStuck = FBakSim::IsWorn(Now.Gate) && Sim.Open[Now.Gate] >= 1.0;
		const double Shiver = bStuck ? 0.9 * FMath::Sin(GetWorld()->GetTimeSeconds() * 31.0) : 0.0;
		Acting.Crouch = float(9.0 - 7.0 * High);
		Acting.Straddle = 8.0f;
		Acting.Lean = FVector2D(13.0 + 9.0 * Round + Shiver, 0.0);
		for (int32 Side = 0; Side < 2; ++Side)
		{
			Acting.Grab(Side, Space.InverseTransformPosition(Hold + FVector(0.0, Side ? 7.5 : -7.5, 0.0)), FVector(0.0, 0.7, 0.7), FVector(0.0, 0.7, -0.7), 2.8, Bar);
		}
		Acting.Gaze = UHouseStateSubsystem::BakOrigin + FVector(FBakSim::GateX(Now.Gate), 0.0, 150.0 * Now.Gate + 190.0 + 150.0 * Sim.Open[Now.Gate]);
		return true;
	}
	if (Now.bTow && !State->bScene)
	{
		// Talinya disampirkan di bahu kanan, kedua tangan menggenggam ujungnya di depan dada. Makin kencang, makin condong.
		const FVector Ring = Place->GetRing();
		const double Off = Now.Hand - Sim.X, Taut = FMath::Clamp((FMath::Abs(Off) - 110.0) / 110.0, 0.0, 1.0);
		const double Away = FVector::DotProduct(GetActorForwardVector(), (GetActorLocation() - Ring).GetSafeNormal2D()), Pull = Taut * FMath::Clamp(Away, 0.0, 1.0);
		const FVector Bar = FVector(-0.35, 0.72, -0.6).GetSafeNormal();
		Acting.Lean.X += 5.0 + 17.0 * Pull;
		Acting.Crouch += float(7.0 * Pull);
		for (int32 Side = 0; Side < 2; ++Side)
		{
			Acting.Grab(Side, Side ? FVector(-13.0, 25.0, 93.0) : FVector(-3.0, 30.0, 85.0), FVector(Side ? 0.8 : -0.8, 0.5, 0.2), FVector(Side ? 0.2 : -0.2, 0.3, 0.9), 1.3, Bar);
		}
		const FVector Hands = GetMesh()->GetSocketLocation(TEXT("hand_r")) * 0.5 + GetMesh()->GetSocketLocation(TEXT("hand_l")) * 0.5;
		const FVector Shoulder = GetMesh()->GetSocketLocation(TEXT("upperarm_r")) + FVector(0.0, 0.0, 9.0) - GetActorForwardVector() * 6.0 * FMath::Sign(Away);
		Place->Held = TPair<FVector, FVector>(Hands, Shoulder);
		return true;
	}
	return false;
}

void AKiranaCharacter::Bail()
{
	UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	// Beratnya kecil, tetapi rakitnya lebih kecil lagi.
	House->BakNow.Weight = House->bScene || Out != EOut::None ? 0.0 : FMath::Clamp(House->GetKiranaFeet().X / 300.0, -1.0, 1.0);
}

bool AKiranaCharacter::ActBail(FRdtActing& Acting)
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	ARdtBak* Place = House->Beat == EStoryBeat::Bak && !House->bTrail && !House->bScene ? ARdtBak::Find(GetWorld()) : nullptr;
	if (!Place)
	{
		return false;
	}
	const FBakSim& Sim = House->Bak;
	const FTransform& Space = GetMesh()->GetComponentTransform();
	const bool bFlap = FVector::Dist2D(House->GetKiranaFeet(), ARdtBak::Flap) < 120.0;
	if (bFlap && Sim.CanTug())
	{
		// Menghela tali dengan berat badannya: condong ke belakang, lalu maju lagi mengambil genggaman baru.
		const double Heave = Sim.SinceTug < 0.55 ? FMath::Sin(FMath::Min(1.0, Sim.SinceTug / 0.55) * UE_DOUBLE_PI) : 0.0;
		const FVector Mouth = Space.InverseTransformPosition(UHouseStateSubsystem::InteriorOrigin + ARdtBak::Flap + FVector(0.0, 0.0, 15.0));
		const double Reach = FMath::Lerp(37.0, 19.0, Heave);
		const FVector Mid(FMath::Clamp(Mouth.X * 0.35, -16.0, 16.0), Reach, 74.0);
		const FVector Bar = (Mouth - Mid).GetSafeNormal();
		Acting.Lean.X += 9.0 - 25.0 * Heave;
		Acting.Crouch += float(8.0 + 9.0 * Heave);
		Acting.Straddle = 8.0f;
		for (int32 Side = 0; Side < 2; ++Side)
		{
			Acting.Grab(Side, Mid + Bar * (Side ? -7.0 : 9.0), FVector(Side ? 0.7 : -0.7, 0.4, 0.5), FVector(Side ? 0.4 : -0.4, 0.6, 0.6), 2.0, Bar);
		}
		Acting.Gaze = UHouseStateSubsystem::InteriorOrigin + ARdtBak::Flap + FVector(0.0, 0.0, 20.0);
		Place->Pulled = Space.TransformPosition(Mid - Bar * 8.0);
		return true;
	}
	const double Time = Place->Swing;
	if (Time > 0.6 && Sim.Ship < 0.05 && !(bFlap && Sim.CanHatch()))
	{
		return false;
	}
	// Gayung batok: menciduk rendah, lalu melempar ke atas. Waktu mengisi, arahnya dibalik.
	const double Done = FMath::Clamp(Time / 0.42, 0.0, 1.0), Phase = Time > 0.6 ? 0.0 : Place->bSwingIn ? 1.0 - Done : Done;
	const double Lift = FMath::SmoothStep(0.25, 0.9, Phase), Dig = Time > 0.6 ? 0.0 : FMath::Sin(FMath::Clamp(Time / 0.42, 0.0, 1.0) * UE_DOUBLE_PI);
	const bool bBusy = Time <= 0.6;
	const FVector Hand = bBusy ? FMath::Lerp(FVector(-17.0, 34.0, 44.0), FVector(-22.0, 38.0, 104.0), Lift) : FVector(-25.0, 17.0, 70.0);
	const FVector Handle = bBusy ? FVector(0.1, 1.0, FMath::Lerp(-0.55, 0.5, Lift)).GetSafeNormal() : FVector(0.05, 1.0, -0.1).GetSafeNormal();
	Acting.Grab(1, Hand, FVector(0.75, 0.35, 0.2), FVector(0.6, 0.1, 0.7), 1.7, Handle);
	if (bBusy)
	{
		Acting.Hands[0] = FMath::Lerp(FVector(20.0, 26.0, 56.0), FVector(34.0, 10.0, 84.0), Lift);
		Acting.Lean.X += 21.0 * Dig * (1.0 - 0.6 * Lift);
		Acting.Crouch += float(20.0 * (1.0 - Lift) * (Done < 1.0 ? 1.0 : 0.0));
	}
	const FQuat Turn = FRotationMatrix::MakeFromXZ(Space.TransformVectorNoScale(Handle), FVector::UpVector).ToQuat();
	Place->Ladle = FTransform(Turn, Space.TransformPosition(Hand));
	return bBusy;
}
