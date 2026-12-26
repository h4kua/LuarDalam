#include "HouseKitchen.h"
#include "RdtBody.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "HouseCarried.h"
#include "HouseStateSubsystem.h"
#include "ProceduralMeshComponent.h"
#include "RdtCharacters.h"
#include "RdtSound.h"
#include "WaterGate.h"

const FVector AHouseKitchen::SinkLocation(545.0, 0.0, 0.0);

AHouseKitchen::AHouseKitchen()
{
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));

	auto AddPart = [this](const TCHAR* Name, bool bSolid)
	{
		UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Part->SetupAttachment(RootComponent);
		if (bSolid)
		{
			Part->SetCollisionProfileName(TEXT("BlockAllDynamic"));
		}
		else
		{
			Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		}
		return Part;
	};
	Furniture = AddPart(TEXT("Furniture"), true);
	Slab = AddPart(TEXT("Slab"), true);
	Tin = AddPart(TEXT("Tin"), false);
	Handle = AddPart(TEXT("Handle"), false);
	TapStream = AddPart(TEXT("TapStream"), false);

	Water = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Water"));
	Water->SetupAttachment(RootComponent);
	Water->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Water->SetCastShadow(false);
}

void AHouseKitchen::BeginPlay()
{
	Super::BeginPlay();

	Furniture->SetStaticMesh(RdtAsset::Mesh(TEXT("SM_Dapur")));
	Slab->SetStaticMesh(RdtAsset::Mesh(TEXT("SM_Kardus")));
	Tin->SetStaticMesh(RdtAsset::Mesh(TEXT("SM_Kaleng")));
	Handle->SetStaticMesh(RdtAsset::Mesh(TEXT("SM_Gagang")));

	TapStream->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder")));
	TapStream->SetMaterial(0, RdtAsset::Material(TEXT("M_Air")));
	TapStream->SetRelativeLocation(FVector(566.0, 0.0, 88.0));
	TapStream->SetRelativeScale3D(FVector(0.05, 0.05, 0.28));
	TapStream->SetCastShadow(false);
	TapStream->SetVisibility(false);

	for (AWaterGate* Found : TActorRange<AWaterGate>(GetWorld()))
	{
		Gate = Found;
	}
}

void AHouseKitchen::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const AKiranaCharacter* Kirana = House->Kirana.Get();
	const AHouseCarried* Carried = House->House.Get();
	if (!Kirana || !Carried)
	{
		return;
	}

	MoveSlab(DeltaTime);

	if (House->Beat >= EStoryBeat::Air)
	{
		// Sebelum terlihat dari jendela, kalengnya terjepit buku dan tidak ikut meluncur. Kalau tidak, suratnya bisa terbaca terlalu awal.
		const FVector Feet = House->IsWashedOut() ? FVector(0.0, 0.0, 10000.0) : Kirana->GetActorLocation() - GetActorLocation() - FVector(0.0, 0.0, 96.0);
		if (House->bTinSeen || House->Handle.Phase != EHandlePhase::Shelf)
		{
			House->Handle.Advance(House->Tilt, Feet, DeltaTime);
		}
		House->Water.Advance(House->Tilt, Gate.IsValid() && Gate->Catches(Carried->GetPourPoint()), DeltaTime);
	}
	MoveHandle();

	TapStream->SetVisibility(House->Water.bTapOpen);
	Water->SetVisibility(House->Water.bTapOpen);
	if (House->Water.bTapOpen)
	{
		House->WaterShape.Build(House->Water, House->Tilt, GetWorld()->GetTimeSeconds());
		ShowWater(*Water, House->WaterShape);
	}
}

void AHouseKitchen::ShowWater(UProceduralMeshComponent& Mesh, const FWaterShape& Shape)
{
	if (Mesh.GetNumSections() == 0)
	{
		Mesh.CreateMeshSection(0, Shape.Points, Shape.Triangles, Shape.Normals, TArray<FVector2D>(), TArray<FColor>(), TArray<FProcMeshTangent>(), false);
		Mesh.SetMaterial(0, RdtAsset::Material(TEXT("M_Air")));
	}
	else
	{
		Mesh.UpdateMeshSection(0, Shape.Points, Shape.Normals, TArray<FVector2D>(), TArray<FColor>(), TArray<FProcMeshTangent>());
	}
}

void AHouseKitchen::MoveSlab(float DeltaTime)
{
	const EStoryBeat Beat = GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Beat;
	if (!Slab->IsVisible() || Beat < EStoryBeat::Menyusut)
	{
		return;
	}
	SlabTime += DeltaTime;
	// Berderak sebentar, lalu runtuh ke lubang.
	const double Fall = FMath::Max(0.0, SlabTime - 1.6);
	const double Shake = SlabTime < 1.6 ? FMath::Sin(SlabTime * 40.0) * 1.5 * SlabTime : 0.0;
	Slab->SetRelativeLocationAndRotation(FVector(0.0, 0.0, Shake - 490.0 * Fall * Fall), FRotator(Fall * 14.0, 0.0, Fall * 9.0));
	if (Fall > 0.05 || Beat > EStoryBeat::Menyusut)
	{
		Slab->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
	if (Fall > 1.4 || Beat > EStoryBeat::Menyusut)
	{
		Slab->SetVisibility(false);
	}
}

void AHouseKitchen::MoveHandle()
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FHandleSim& Sim = House->Handle;
	const float Time = GetWorld()->GetTimeSeconds();

	if (Sim.Phase == EHandlePhase::Shelf || Sim.Phase == EHandlePhase::Falling)
	{
		TinRest = Sim.Pos;
		Tin->SetRelativeLocationAndRotation(Sim.Pos, FRotator(0.0, 0.0, Sim.Phase == EHandlePhase::Falling ? (FHandleSim::Start.Z - Sim.Pos.Z) * 0.35 : 0.0));
	}
	else
	{
		// Kaleng tergeletak terbuka di tempat jatuhnya.
		Tin->SetRelativeLocationAndRotation(FVector(TinRest.X, TinRest.Y, 15.0), FRotator(0.0, 25.0, 90.0));
	}

	Handle->SetVisibility(Sim.Phase != EHandlePhase::Shelf && Sim.Phase != EHandlePhase::Falling);
	switch (Sim.Phase)
	{
	case EHandlePhase::Held:
		// Di antara kedua tangannya.
		Handle->SetWorldLocationAndRotation((House->Kirana->GetBody()->GetGripSpot(0, 2.0) + House->Kirana->GetBody()->GetGripSpot(1, 2.0)) * 0.5 - FVector(0.0, 0.0, 12.2), FRotator(0.0, House->Kirana->GetActorRotation().Yaw, 0.0));
		Handle->SetRelativeScale3D(FVector(1.3));
		break;
	case EHandlePhase::Installed:
		Handle->SetRelativeLocationAndRotation(FVector(591.0, 0.0, 108.0), FRotator(0.0, 45.0, 0.0));
		Handle->SetRelativeScale3D(FVector(1.0));
		break;
	default:
		Handle->SetRelativeLocationAndRotation(Sim.Pos, FRotator(0.0, Sim.Pos.X * 3.0, 0.0));
		Handle->SetRelativeScale3D(FVector(1.6));
		break;
	}
}
