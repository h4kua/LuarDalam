#include "RdtHill.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "RdtLife.h"
#include "RdtSound.h"

namespace
{
	constexpr int32 LeafCount = 34, BirdCount = 9;
	constexpr double LanternSize = 1.5;
	const FTransform Hidden(FQuat::Identity, FVector(0.0, 0.0, -30000.0), FVector(0.0001));
}

ARdtHill::ARdtHill()
{
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	auto Make = [this](const TCHAR* Name)
	{
		UInstancedStaticMeshComponent* Part = CreateDefaultSubobject<UInstancedStaticMeshComponent>(Name);
		Part->SetupAttachment(RootComponent);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetCastShadow(false);
		return Part;
	};
	Lanterns[0] = Make(TEXT("Dark"));
	Lanterns[1] = Make(TEXT("Bright"));
	Leaves = Make(TEXT("Leaves"));
	Birds = Make(TEXT("Birds"));
}

void ARdtHill::BeginPlay()
{
	Super::BeginPlay();
	for (UInstancedStaticMeshComponent* Part : Lanterns)
	{
		Part->SetStaticMesh(RdtAsset::Mesh(TEXT("SM_Lampion")));
	}
	if (const int32 Paper = Lanterns[0]->GetMaterialIndex(TEXT("Lampion_Nyala")); Paper != INDEX_NONE)
	{
		Lanterns[0]->SetMaterial(Paper, RdtAsset::Material(TEXT("MI_Lampion_Padam")));
	}
	Leaves->SetStaticMesh(RdtAsset::Mesh(TEXT("SM_DaunJingga")));
	Birds->SetStaticMesh(RdtAsset::Mesh(TEXT("SM_SayapBurung")));
	auto Fill = [](UInstancedStaticMeshComponent* Part, int32 Count)
	{
		TArray<FTransform> Places;
		Places.Init(Hidden, Count);
		Part->AddInstances(Places, false, true);
	};
	Fill(Lanterns[0], GetCount());
	Fill(Lanterns[1], GetCount());
	Fill(Leaves, LeafCount);
	Fill(Birds, BirdCount * 2);
	Ages.Init(100.0, GetCount());
	Place();
}

ARdtHill* ARdtHill::Find(const UWorld* World)
{
	for (ARdtHill* Actor : TActorRange<ARdtHill>(World))
	{
		return Actor;
	}
	return nullptr;
}

void ARdtHill::SetLit(int32 Count)
{
	Count = FMath::Clamp(Count, 0, GetCount());
	for (int32 Index = Lit; Index < Count && Ages.IsValidIndex(Index); ++Index)
	{
		Ages[Index] = 0.0;
	}
	bPlaced &= Count == Lit;
	Lit = Count;
}

void ARdtHill::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	Time += FMath::Min(DeltaTime, 0.1f);
	for (double& Age : Ages)
	{
		Age += DeltaTime;
	}
	// Dari dalam halaman bukitnya jarang terlihat, jadi tidak perlu dihitung terus.
	if (!bPlaced || Lanterns[0]->WasRecentlyRendered(0.5f) || Lanterns[1]->WasRecentlyRendered(0.5f) || Leaves->WasRecentlyRendered(0.5f))
	{
		Place();
	}
}

void ARdtHill::Place()
{
	bPlaced = true;
	const double Wind = ARdtLife::GetWind(GetWorld());
	TArray<FTransform> Dark, Bright;
	for (int32 Index = 0; Index < GetCount(); ++Index)
	{
		const bool bOnPath = Index < PathHooks.Num();
		const FVector& Hook = bOnPath ? PathHooks[Index] : TreeHooks[Index - PathHooks.Num()];
		// Bandul sepanjang satu meter lebih berayun akar(g / panjang) radian per detik, yaitu kira-kira 2,6.
		const double Turn = Time * 2.6 + Hook.X * 0.013 + Hook.Y * 0.021, Swing = 3.0 + 9.0 * Wind;
		const FRotator Lean(Swing * FMath::Sin(Turn), Index * 47.0, 0.7 * Swing * FMath::Sin(Turn * 0.83 + 1.1));
		// Yang baru menyala membesar sebentar, seperti api yang menyambar sumbunya.
		const double Pop = 1.0 + 0.55 * FMath::Exp(-4.0 * Ages[Index]) * FMath::Sin(FMath::Min(Ages[Index] * 14.0, UE_DOUBLE_PI));
		const FTransform Spot(Lean, Hook, FVector(LanternSize * (bOnPath ? 1.0 : 1.35) * Pop));
		const bool bLit = Index < Lit;
		Dark.Add(bLit ? Hidden : Spot);
		Bright.Add(bLit ? Spot : Hidden);
	}
	Lanterns[0]->BatchUpdateInstancesTransforms(0, Dark, true, true, true);
	Lanterns[1]->BatchUpdateInstancesTransforms(0, Bright, true, true, true);

	const FVector Tree = GetActorLocation();
	TArray<FTransform> Places;
	for (int32 Index = 0; Index < LeafCount; ++Index)
	{
		// Tiap daun punya jalur jatuhnya sendiri yang berulang, dihitung langsung dari waktu.
		const double Seed = FMath::Frac(Index * 0.618034), Other = FMath::Frac(Index * 0.754878), Pace = 62.0 + 30.0 * Other;
		const double High = 760.0 + 420.0 * Seed, Fallen = FMath::Fmod(Time * Pace + Seed * 4000.0, High + 220.0), Far = 160.0 + 700.0 * FMath::Sqrt(Other);
		const double Around = Index * 2.399963, Sway = FMath::Sin(Time * 1.9 + Index);
		const FVector Spot = Tree + FVector(FMath::Cos(Around) * Far + 0.16 * Fallen + 34.0 * Sway, FMath::Sin(Around) * Far + 0.24 * Fallen + 34.0 * FMath::Cos(Time * 1.6 + Index), FMath::Max(High - Fallen, 18.0));
		const bool bDown = Fallen > High - 18.0;
		Places.Add(FTransform(FRotator(bDown ? 4.0 : Time * 90.0 + Index * 50.0, Index * 77.0, bDown ? 0.0 : 40.0 * Sway), Spot, FVector(1.7 * FMath::SmoothStep(0.0, 60.0, Fallen) * (1.0 - FMath::SmoothStep(High + 120.0, High + 215.0, Fallen)) + 0.0001)));
	}
	Leaves->BatchUpdateInstancesTransforms(0, Places, true, true, true);

	Places.Reset();
	for (int32 Index = 0; Index < BirdCount; ++Index)
	{
		// Kawanan yang berputar pelan di atas pohon, masing-masing sedikit di belakang yang lain.
		const double Turn = Time * 0.16 - 0.13 * Index - 0.05 * (Index % 3), Far = 1500.0 + 150.0 * (Index % 3);
		const FVector Spot = Tree + FVector(FMath::Cos(Turn) * Far, FMath::Sin(Turn) * Far, 1750.0 + 90.0 * (Index % 4) + 80.0 * FMath::Sin(Time * 0.4 + Index));
		const FQuat Way = FRotator(0.0, FMath::RadiansToDegrees(Turn) + 90.0, 0.0).Quaternion() * FQuat(FVector::ForwardVector, FMath::DegreesToRadians(-14.0));
		// Mengepak beberapa kali, lalu melayang.
		const double Beat = Time * 8.0 + Index * 1.7, Work = FMath::SmoothStep(-0.35, 0.25, FMath::Sin(Time * 0.7 + Index * 1.3));
		for (const double Side : {1.0, -1.0})
		{
			Places.Add(FTransform(Way * FQuat(FVector::ForwardVector, FMath::DegreesToRadians(Side * (10.0 + 34.0 * Work * FMath::Sin(Beat)))), Spot, FVector(1.0, Side, 1.0) * 1.9));
		}
	}
	Birds->BatchUpdateInstancesTransforms(0, Places, true, true, true);
}
