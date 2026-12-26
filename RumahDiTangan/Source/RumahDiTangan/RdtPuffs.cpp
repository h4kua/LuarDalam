#include "RdtPuffs.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "RdtSound.h"

namespace
{
	constexpr int32 MaxPuffs = 160;
	/** Debu melayang dan ditahan udara, percikan jatuh. */
	constexpr double Fall[2] = {-25.0, 980.0};
	constexpr double Drag[2] = {2.6, 0.2};
}

ARdtPuffs::ARdtPuffs()
{
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	for (int32 Kind = 0; Kind < 2; ++Kind)
	{
		Shapes[Kind] = CreateDefaultSubobject<UInstancedStaticMeshComponent>(Kind ? TEXT("Splash") : TEXT("Dust"));
		Shapes[Kind]->SetupAttachment(RootComponent);
		Shapes[Kind]->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Shapes[Kind]->SetCastShadow(false);
	}
}

void ARdtPuffs::BeginPlay()
{
	Super::BeginPlay();
	for (int32 Kind = 0; Kind < 2; ++Kind)
	{
		Shapes[Kind]->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere")));
		Shapes[Kind]->SetMaterial(0, RdtAsset::Material(Kind ? TEXT("MI_Percik") : TEXT("MI_Debu")));
	}
}

ARdtPuffs* ARdtPuffs::Find(const UWorld* World)
{
	for (ARdtPuffs* Actor : TActorRange<ARdtPuffs>(World))
	{
		return Actor;
	}
	return nullptr;
}

void ARdtPuffs::Dust(const UWorld* World, const FVector& Center, const FVector& Spread, int32 Count, float Size, float Speed)
{
	ARdtPuffs* Self = Find(World);
	for (int32 Index = 0; Self && Index < Count && Self->Puffs[0].Num() < MaxPuffs; ++Index)
	{
		const FVector Way(FMath::FRandRange(-1.0, 1.0), FMath::FRandRange(-1.0, 1.0), FMath::FRandRange(0.0, 0.5));
		Self->Puffs[0].Add({Center + Way * Spread, Way * Speed, Size * FMath::FRandRange(0.5f, 1.2f), 0.0f, FMath::FRandRange(0.7f, 1.4f)});
	}
}

void ARdtPuffs::Splash(const UWorld* World, const FVector& Center, float Spread, int32 Count, float Size, float Speed)
{
	ARdtPuffs* Self = Find(World);
	for (int32 Index = 0; Self && Index < Count && Self->Puffs[1].Num() < MaxPuffs; ++Index)
	{
		const FVector Way(FMath::FRandRange(-1.0, 1.0), FMath::FRandRange(-1.0, 1.0), FMath::FRandRange(0.6, 1.8));
		Self->Puffs[1].Add({Center + Way * FVector(Spread, Spread, 0.0), Way * Speed, Size * FMath::FRandRange(0.4f, 1.0f), 0.0f, FMath::FRandRange(0.3f, 0.6f)});
	}
}

void ARdtPuffs::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	for (int32 Kind = 0; Kind < 2; ++Kind)
	{
		TArray<FPuff>& List = Puffs[Kind];
		TArray<FTransform> Places;
		for (int32 Index = List.Num() - 1; Index >= 0; --Index)
		{
			FPuff& Puff = List[Index];
			Puff.Age += DeltaTime;
			if (Puff.Age >= Puff.Life)
			{
				List.RemoveAtSwap(Index);
				continue;
			}
			Puff.Vel *= FMath::Exp(-Drag[Kind] * DeltaTime);
			Puff.Vel.Z -= Fall[Kind] * DeltaTime;
			Puff.Pos += Puff.Vel * DeltaTime;
			const float Phase = Puff.Age / Puff.Life;
			const float Scale = Puff.Size / 100.0f * (Kind ? 1.0f - Phase : FMath::Sin(FMath::Pow(Phase, 0.45f) * UE_PI));
			Places.Add(FTransform(FQuat::Identity, Puff.Pos, FVector(FMath::Max(Scale, 0.0001f))));
		}
		if (Shapes[Kind]->GetInstanceCount() > 0 || Places.Num() > 0)
		{
			Shapes[Kind]->ClearInstances();
			Shapes[Kind]->AddInstances(Places, false, true);
		}
	}
}
