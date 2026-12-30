// Pemain yang terjepit dilepas sendiri, dan menu jeda punya pilihan untuk kembali ke tempat aman.
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HouseCarried.h"
#include "HouseStateSubsystem.h"
#include "RdtCharacters.h"
#include "RdtGameMode.h"
#include "RdtPuffs.h"
#include "RdtSound.h"
#include "RumahDiTangan.h"

namespace
{
	/** Jarak antara dua jejak yang diingat, dan jarak paling dekat untuk dilepas. */
	constexpr double TrailGap = 80.0, LeastBack = 90.0;

	/** Benar kalau badannya masih bisa bergeser selangkah ke salah satu dari delapan arah. */
	bool HasWayOut(const ARdtCharacter& Person)
	{
		constexpr double Step = 45.0;
		const UCapsuleComponent* Body = Person.GetCapsuleComponent();
		// Diangkat setinggi anak tangga, supaya bibir lantai tidak terhitung dinding.
		const double Rise = Person.GetCharacterMovement()->MaxStepHeight * 0.5;
		const FCollisionShape Shape = FCollisionShape::MakeCapsule(Body->GetScaledCapsuleRadius() - 1.0f, Body->GetScaledCapsuleHalfHeight() - float(Rise) * 0.5f);
		const FVector From = Person.GetActorLocation() + FVector(0.0, 0.0, Rise * 0.5 + 1.0);
		FCollisionQueryParams Query(NAME_None, false, &Person);
		FCollisionResponseParams Answer;
		Body->InitSweepCollisionParams(Query, Answer);
		for (int32 Index = 0; Index < 8; ++Index)
		{
			const double Way = Index * 0.25 * UE_DOUBLE_PI;
			FHitResult Wall;
			if (!Person.GetWorld()->SweepSingleByChannel(Wall, From, From + FVector(FMath::Cos(Way), FMath::Sin(Way), 0.0) * Step, FQuat::Identity, Body->GetCollisionObjectType(), Shape, Query, Answer))
			{
				return true;
			}
		}
		return false;
	}
}

void ARdtGameMode::CheckStuck(float DeltaTime)
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const int32 Place = int32(House->Beat) * 128 + 8192 * (int32(House->Confluence.Stage) * 2 + House->Confluence.bBusy) + 64 * (House->bOutside || House->bUpper) + House->bAttic + 2 * House->bCellar + 4 * House->bTiny + 8 * House->Mend.bParked + 16 * House->bStairs + 32 * House->Spring.bInside;
	for (const bool bDamar : {true, false})
	{
		ARdtCharacter* Person = bDamar ? static_cast<ARdtCharacter*>(House->Damar.Get()) : House->Kirana.Get();
		FStuck& Mine = Stuck[bDamar ? 0 : 1];
		if (!Person)
		{
			continue;
		}
		const FVector Here = Person->GetActorLocation();
		const UCharacterMovementComponent* Movement = Person->GetCharacterMovement();
		if (Mine.Place != Place || FVector::Dist(Here, Mine.Last) > 400.0)
		{
			// Pindah bagian atau dipindahkan cerita: jejak yang lama tidak berlaku lagi.
			Mine = FStuck();
			Mine.Place = Place;
		}
		if (IsOffMap(bDamar, DeltaTime))
		{
			UE_LOG(LogRdt, Warning, TEXT("RDT_LUAR|%s|babak %d|di %s"), bDamar ? TEXT("Damar") : TEXT("Kirana"), int32(House->Beat), *Here.ToCompactString());
			Release(bDamar, false);
			Mine.Void = 0.0;
			continue;
		}
		const double Moved = FVector::Dist2D(Here, Mine.Last) / FMath::Max(DeltaTime, 0.001f);
		Mine.Last = Here;
		const bool bFree = Person->GetOut() == EOut::None && (Movement->IsMovingOnGround() || Movement->IsFalling()) && !Person->GetAttachParentActor() && !(bDamar && (House->Memories.Toy != EToy::None || House->Damar->IsToiling() || House->Spring.IsSailing() || House->Spring.SwarmAge < 1.6 || House->Titip.Mud >= 0.0));
		if (!bFree)
		{
			Mine.Held = Mine.Air = 0.0;
			Mine.Sides = 0;
			Mine.Anchor = Here;
			continue;
		}

		const UPrimitiveComponent* Base = Cast<UPrimitiveComponent>(Person->GetMovementBaseObject());
		if (Movement->IsMovingOnGround() && Base && Base->Mobility != EComponentMobility::Movable && (Mine.Trail.Num() == 0 || FVector::Dist(Mine.Trail.Last(), Here) > TrailGap))
		{
			Mine.Trail.Add(Here);
			if (Mine.Trail.Num() > 12)
			{
				// Yang pertama tetap disimpan: itu tempat masuknya bagian ini.
				Mine.Trail.RemoveAt(1);
			}
		}

		if (FVector::Dist(Here, Mine.Anchor) > 30.0)
		{
			Mine.Anchor = Here;
			Mine.Held = Mine.Air = 0.0;
			Mine.Sides = 0;
		}
		Mine.Air = Movement->IsFalling() ? Mine.Air + DeltaTime : 0.0;
		const FVector Push = Person->GetLastMovementInputVector();
		// Bolak-balik di tempat sempit, misalnya waktu menyeimbangkan rumah di gua, bukan terjepit: badannya tetap bergerak.
		if (Push.Size2D() > 0.4 && Moved < 40.0)
		{
			Mine.Held += DeltaTime;
			// Batasnya di arah serong. Kalau tepat di arah lurus, goyangan kecil saat mendorong satu dinding terhitung dua arah.
			Mine.Sides |= 1 << (FMath::FloorToInt32((FMath::RadiansToDegrees(FMath::Atan2(Push.Y, Push.X)) + 225.0) / 90.0) & 3);
		}
		// Mendorong satu dinding itu biasa, dan di pojok yang buntu tiga arah memang mentok semua. Di gua, Kirana malah sengaja menahan di pojok dapur
		// supaya rumahnya maju. Jadi selama masih ada arah yang lowong, keempat arahnya harus sudah dicoba dulu.
		const bool bWedged = Mine.Held > 1.8 && FMath::CountBits64(Mine.Sides) >= 3 && (FMath::CountBits64(Mine.Sides) == 4 || !HasWayOut(*Person));
		if (bWedged || Mine.Air > 1.2)
		{
			Release(bDamar, false);
		}
	}
}

bool ARdtGameMode::IsOffMap(bool bDamar, float DeltaTime)
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const ARdtCharacter* Person = bDamar ? static_cast<const ARdtCharacter*>(House->Damar.Get()) : House->Kirana.Get();
	const FVector Here = Person->GetActorLocation();
	FStuck& Mine = Stuck[bDamar ? 0 : 1];
	bool bLost = false;
	if (bDamar && !House->Spring.bInside && ((House->bNight && House->Beat <= EStoryBeat::Tangga) || House->Beat == EStoryBeat::Angkat || House->Beat == EStoryBeat::Intip || House->Beat == EStoryBeat::Jembatan || House->Beat == EStoryBeat::Tangga || House->Beat == EStoryBeat::Sumber || House->Beat == EStoryBeat::Air))
	{
		// Di bagian-bagian ini tempat Damar hanya halaman, dengan lorong di gerbang timur dan barat.
		const bool bLane = FMath::Abs(Here.Y) < 270.0;
		bLost = FMath::Abs(Here.Y) > 830.0 || Here.X < (bLane ? -1200.0 : -970.0) || Here.X > (bLane ? 2900.0 : 2470.0) || Here.Z < -60.0;
	}
	// Di jembatan gantung, jurangnya memang tanpa dasar. Yang terperosok ditolong CheckFall.
	// Di lantai atas, di bawah lubangnya memang tidak ada lantai yang padat. Yang jatuh ditolong ARdtLantai.
	if (House->Beat != EStoryBeat::Gorong && !bLost && !(House->bUpper && !bDamar) && !(House->bOutside && !bDamar) && Person->GetOut() == EOut::None && !Person->GetAttachParentActor() && Person->GetCharacterMovement()->IsFalling())
	{
		FHitResult Ground;
		FCollisionQueryParams Query;
		Query.AddIgnoredActor(Person);
		if (House->House.IsValid())
		{
			Query.AddIgnoredActor(House->House.Get());
		}
		bLost = !GetWorld()->LineTraceSingleByObjectType(Ground, Here, Here - FVector(0.0, 0.0, 4000.0), FCollisionObjectQueryParams(FCollisionObjectQueryParams::AllObjects), Query);
	}
	Mine.Void = bLost ? Mine.Void + DeltaTime : 0.0;
	return Mine.Void > 0.35;
}

void ARdtGameMode::Release(bool bDamar, bool bFarBack)
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	ARdtCharacter* Person = bDamar ? static_cast<ARdtCharacter*>(House->Damar.Get()) : House->Kirana.Get();
	FStuck& Mine = Stuck[bDamar ? 0 : 1];
	if (!Person || House->Beat == EStoryBeat::Gorong || House->Beat == EStoryBeat::Angkot || House->Beat == EStoryBeat::Lereng || (!bDamar && House->bShade) || (bDamar && (House->Damar->IsPersisting() || House->BakNow.bTow)) || (bDamar && (House->Memories.Toy != EToy::None || House->Damar->IsToiling() || House->Spring.IsSailing())) || (!bDamar && House->Kirana->GetPerch() > 0.0))
	{
		return;
	}
	const FVector From = Person->GetActorLocation();
	const UCapsuleComponent* Body = Person->GetCapsuleComponent();
	FCollisionQueryParams Query;
	Query.AddIgnoredActor(Person);
	if (House->House.IsValid())
	{
		Query.AddIgnoredActor(House->House.Get());
	}
	auto Fits = [&](const FVector& Spot)
	{
		return FVector::Dist(Spot, From) > LeastBack &&
			!GetWorld()->OverlapBlockingTestByChannel(Spot + FVector(0.0, 0.0, 4.0), FQuat::Identity, Body->GetCollisionObjectType(), FCollisionShape::MakeCapsule(Body->GetScaledCapsuleRadius() - 2.0f, Body->GetScaledCapsuleHalfHeight() - 2.0f), Query);
	};
	TOptional<FVector> Spot;
	if (bFarBack && Mine.Trail.Num() && Fits(Mine.Trail[0]))
	{
		Spot = Mine.Trail[0];
	}
	for (int32 Index = Mine.Trail.Num() - 1; Index >= 0 && !Spot.IsSet(); --Index)
	{
		if (Fits(Mine.Trail[Index]))
		{
			Spot = Mine.Trail[Index];
		}
	}
	if (Spot.IsSet())
	{
		Person->GetCharacterMovement()->StopMovementImmediately();
		Person->SetBase(static_cast<UPrimitiveComponent*>(nullptr));
		Person->SetActorLocation(*Spot + FVector(0.0, 0.0, 6.0), false, nullptr, ETeleportType::TeleportPhysics);
	}
	else
	{
		Rescue(bDamar);
	}
	Person->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
	RdtAsset::Play(Person, TEXT("boing"), 0.6f, 1.2f);
	ARdtPuffs::Dust(GetWorld(), Person->GetActorLocation() - FVector(0.0, 0.0, 88.0), FVector(30.0, 30.0, 5.0), 8, 10.0f, 100.0f);
	UE_LOG(LogRdt, Display, TEXT("RDT_LEPAS|%s|%s|dari %s ke %s"), bDamar ? TEXT("Damar") : TEXT("Kirana"), bFarBack ? TEXT("diminta") : TEXT("terjepit"), *From.ToCompactString(), *Person->GetActorLocation().ToCompactString());
	const int32 Kept = Mine.Place;
	Mine = FStuck();
	Mine.Place = Kept;
	Mine.Last = Mine.Anchor = Person->GetActorLocation();
}

void ARdtGameMode::ReturnToSafety()
{
	SetPaused(false);
	Release(true, true);
	Release(false, true);
}
