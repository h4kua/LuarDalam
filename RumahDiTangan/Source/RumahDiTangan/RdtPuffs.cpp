#include "RdtPuffs.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "RdtSound.h"

namespace
{
	constexpr int32 MaxPuffs = 160;
	/** Debu melayang dan ditahan udara, percikan jatuh. */
	constexpr double Fall[4] = {-25.0, 980.0, 980.0, -90.0};
	constexpr double Drag[4] = {2.6, 0.2, 0.1, 1.6};
}

ARdtPuffs::ARdtPuffs()
{
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	for (int32 Kind = 0; Kind < 4; ++Kind)
	{
		Shapes[Kind] = CreateDefaultSubobject<UInstancedStaticMeshComponent>(Kind == 3 ? TEXT("Steam") : Kind == 2 ? TEXT("Stones") : Kind ? TEXT("Splash") : TEXT("Dust"));
		Shapes[Kind]->SetupAttachment(RootComponent);
		Shapes[Kind]->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Shapes[Kind]->SetCastShadow(false);
	}
}

void ARdtPuffs::BeginPlay()
{
	Super::BeginPlay();
	for (int32 Kind = 0; Kind < 4; ++Kind)
	{
		if (Kind == 2)
		{
			Shapes[Kind]->SetStaticMesh(RdtAsset::Mesh(TEXT("SM_Batu_A")));
			continue;
		}
		Shapes[Kind]->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere")));
		Shapes[Kind]->SetMaterial(0, RdtAsset::Material(Kind == 3 ? TEXT("MI_Asap") : Kind ? TEXT("MI_Percik") : TEXT("MI_Debu")));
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

void ARdtPuffs::Steam(const UWorld* World, const FVector& Center, int32 Count, float Size)
{
	ARdtPuffs* Self = Find(World);
	for (int32 Index = 0; Self && Index < Count && Self->Puffs[3].Num() < MaxPuffs; ++Index)
	{
		const FVector Way(FMath::FRandRange(-1.0, 1.0), FMath::FRandRange(-1.0, 1.0), FMath::FRandRange(0.4, 1.0));
		Self->Puffs[3].Add({Center + Way * Size * 0.5, Way * FVector(40.0, 40.0, 90.0), Size * FMath::FRandRange(0.6f, 1.2f), 0.0f, FMath::FRandRange(0.8f, 1.6f)});
	}
}

void ARdtPuffs::Stones(const UWorld* World, const FVector& Head, double Ceiling, double Floor, int32 Count)
{
	ARdtPuffs* Self = Find(World);
	for (int32 Index = 0; Self && Index < Count; ++Index)
	{
		// Rontoknya tidak serempak: umur yang masih negatif berarti batunya masih menempel.
		FPuff Stone{FVector(Head.X + FMath::FRandRange(-14.0, 14.0), Head.Y + FMath::FRandRange(-14.0, 14.0), Ceiling), FVector(0.0, 0.0, -160.0), FMath::FRandRange(8.0f, 17.0f), -0.09f * Index, FMath::FRandRange(2.6f, 3.6f)};
		Stone.Head = Head.Z;
		Stone.Floor = Floor;
		Self->Puffs[2].Add(Stone);
	}
}

void ARdtPuffs::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	for (int32 Kind = 0; Kind < 4; ++Kind)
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
			if (Puff.Age < 0.0f)
			{
				continue;
			}
			Puff.Vel *= FMath::Exp(-Drag[Kind] * DeltaTime);
			Puff.Vel.Z -= Fall[Kind] * DeltaTime;
			Puff.Pos += Puff.Vel * DeltaTime;
			const float Phase = Puff.Age / Puff.Life;
			if (Kind == 2)
			{
				if (!Puff.bBounced && Puff.Pos.Z < Puff.Head)
				{
					Puff.bBounced = true;
					Puff.Vel = FVector(FMath::FRandRange(-110.0, 110.0), FMath::FRandRange(-110.0, 110.0), 130.0);
				}
				else if (Puff.Pos.Z < Puff.Floor && Puff.Vel.Z < 0.0)
				{
					Puff.Pos.Z = Puff.Floor;
					Puff.Vel *= FVector(0.5, 0.5, -0.28);
				}
				// Berputar selama bergerak, lalu mengecil di akhir umurnya.
				const double Big = Puff.Size / FMath::Max(1.0, 2.0 * Shapes[2]->GetStaticMesh()->GetBounds().SphereRadius);
				Places.Add(FTransform(FRotator(Puff.Pos.X * 4.0, Puff.Pos.Y * 4.0, Puff.Size * 20.0), Puff.Pos, FVector(Big * FMath::Max(0.001f, 1.0f - FMath::SmoothStep(0.85f, 1.0f, Phase)))));
				continue;
			}
			const float Scale = Puff.Size / 100.0f * (Kind == 1 ? 1.0f - Phase : FMath::Sin(FMath::Pow(Phase, 0.45f) * UE_PI));
			Places.Add(FTransform(FQuat::Identity, Puff.Pos, FVector(FMath::Max(Scale, 0.0001f))));
		}
		if (Shapes[Kind]->GetInstanceCount() > 0 || Places.Num() > 0)
		{
			Shapes[Kind]->ClearInstances();
			Shapes[Kind]->AddInstances(Places, false, true);
		}
	}
}
