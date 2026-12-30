#pragma once

#include "Components/StaticMeshComponent.h"
#include "CoreMinimal.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "HouseCarried.h"
#include "HouseStateSubsystem.h"
#include "RdtCharacters.h"
#include "RdtSound.h"

/** Jari Damar yang masuk lewat jendela dan tangan Kirana yang memegangnya, dilihat dari kedua dunia sekaligus. Dipakai adegan jari di talang dan adegan bertukar di balai. */
struct FRdtHands
{
	TWeakObjectPtr<AStaticMeshActor> In, Out, Palm;
	/** 0 baru masuk, 1 sudah sekecil jari Kirana. */
	double Leak = 0.0;
	double Reach = 0.0;

	void Make(UWorld* World)
	{
		In = Add(World, TEXT("SM_JariDamar"));
		Out = Add(World, TEXT("SM_JariDamar"));
		Palm = Add(World, TEXT("SM_TanganKirana"));
	}

	void Show(const UHouseStateSubsystem& House, bool bAlive)
	{
		AKiranaCharacter* Kirana = House.Kirana.Get();
		if (!In.IsValid() || !Out.IsValid() || !Palm.IsValid() || !Kirana)
		{
			return;
		}
		const FVector Room = UHouseStateSubsystem::InteriorOrigin;
		const double Shake = 1.6 * FMath::Sin(House.GetWorld()->GetTimeSeconds() * 23.0) * (0.4 + Leak);
		const double Size = FMath::Lerp(1.0, 0.34, Leak), Grown = FMath::Lerp(1.0, 3.4, Leak);
		// Jarinya masuk terjulur, lalu menekuk mencengkeram ambang. Selama mengecil, ruas yang menekuk tetap di ambangnya.
		const FTransform Finger(FRotator(65.0 * (1.0 - Reach), -90.0 + Shake, 0.0), Room + FVector(-150.0, 262.0 + 175.0 * (1.0 - Reach), 113.0 + 39.0 * Size), FVector(Size));
		const FTransform Hers(FRotator(-2.0, 90.0 - Shake, 0.0), Room + FVector(-118.0, 262.0 - 30.0 * (1.0 - Reach), 113.0 + 59.0 * Size + 2.9 * Grown), FVector(Grown));
		const FTransform Outward = FTransform(Room).Inverse() * House.House->Tilted->GetComponentTransform();
		In->SetActorTransform(Finger);
		Out->SetActorTransform(Finger * Outward);
		Palm->SetActorTransform(Hers * Outward);
		Palm->SetActorHiddenInGame(Leak <= 0.0);
		if (bAlive)
		{
			const FVector Hold = Finger.TransformPosition(FVector(52.0, 0.0, -62.0));
			const FVector Here = Kirana->GetActorLocation();
			Kirana->SetActorLocation(FVector(Hold.X, FMath::Min(Hold.Y - 40.0, Room.Y + 196.0), Here.Z));
			Kirana->SetActorRotation(FRotator(0.0, 90.0, 0.0));
			Kirana->Clasp = Hold;
			Kirana->ClaspWide = 22.0 * Size;
		}
		else
		{
			Kirana->Clasp.Reset();
		}
	}

	void Drop(const UHouseStateSubsystem& House)
	{
		if (AKiranaCharacter* Kirana = House.Kirana.Get())
		{
			Kirana->Clasp.Reset();
		}
		if (ADamarCharacter* Damar = House.Damar.Get())
		{
			Damar->Stumble = 0.0;
			Damar->Watch.Reset();
		}
		for (const TWeakObjectPtr<AStaticMeshActor>& One : {In, Out, Palm})
		{
			if (One.IsValid())
			{
				One->Destroy();
			}
		}
	}

private:
	static AStaticMeshActor* Add(UWorld* World, const TCHAR* Mesh)
	{
		AStaticMeshActor* Made = World->SpawnActor<AStaticMeshActor>();
		Made->SetMobility(EComponentMobility::Movable);
		Made->GetStaticMeshComponent()->SetStaticMesh(RdtAsset::Mesh(Mesh));
		Made->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("NoCollision"));
		return Made;
	}
};
