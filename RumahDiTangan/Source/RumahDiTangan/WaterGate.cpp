#include "WaterGate.h"
#include "RdtMath.h"
#include "Components/StaticMeshComponent.h"
#include "HouseCarried.h"
#include "HouseStateSubsystem.h"
#include "RdtCharacters.h"
#include "RdtPuffs.h"
#include "RdtSound.h"

const FVector AWaterGate::WheelOffset(-200.0, 215.0, 40.0);

namespace
{
	/** Ukuran kucing sungguhan. Dari jendela Kirana ia sebesar bus. */
	constexpr double CatScale = 0.13;
	constexpr double WheelScale = 0.65;
	/** Nomor bilah yang hilang dari sepuluh. Samakan dengan kincir_ompong() di Tools/buat_lembah.py. */
	constexpr int32 Lost[] = {1, 4, 8};
	constexpr double FlyTime = 0.55;
}

AWaterGate::AWaterGate()
{
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));

	auto AddPart = [this](const TCHAR* Name, const FVector& Location, bool bSolid)
	{
		UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Part->SetupAttachment(RootComponent);
		Part->SetRelativeLocation(Location);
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
	Wheel = AddPart(TEXT("Wheel"), WheelOffset, false);
	Stand = AddPart(TEXT("Stand"), FVector(WheelOffset.X, WheelOffset.Y, 0.0), true);
	LeftLeaf = AddPart(TEXT("LeftLeaf"), FVector(0.0, -165.0, 0.0), true);
	RightLeaf = AddPart(TEXT("RightLeaf"), FVector(0.0, 165.0, 0.0), true);
	Wheel->SetRelativeScale3D(FVector(WheelScale));
	for (int32 Index = 0; Index < 3; ++Index)
	{
		Blades[Index] = AddPart(*FString::Printf(TEXT("Blade%d"), Index), FVector::ZeroVector, false);
		Blades[Index]->SetupAttachment(Wheel);
		Blades[Index]->SetVisibility(false);
	}
	Stand->SetRelativeScale3D(FVector(WheelScale));
	Cat = AddPart(TEXT("Cat"), FVector(430.0, 0.0, 0.0), false);
	CatEyes = AddPart(TEXT("CatEyes"), FVector(430.0, 0.0, 0.0), false);
}

void AWaterGate::BeginPlay()
{
	Super::BeginPlay();
	Wheel->SetStaticMesh(RdtAsset::Mesh(TEXT("SM_KincirOmpong")));
	for (UStaticMeshComponent* Blade : Blades)
	{
		Blade->SetStaticMesh(RdtAsset::Mesh(TEXT("SM_BilahKincir")));
	}
	Stand->SetStaticMesh(RdtAsset::Mesh(TEXT("SM_Dudukan")));
	LeftLeaf->SetStaticMesh(RdtAsset::Mesh(TEXT("SM_Gerbang")));
	RightLeaf->SetStaticMesh(RdtAsset::Mesh(TEXT("SM_Gerbang")));
	Cat->SetStaticMesh(RdtAsset::Mesh(TEXT("SM_Oyen")));
	CatEyes->SetStaticMesh(RdtAsset::Mesh(TEXT("SM_OyenMata")));
	CatEyes->SetVisibility(false);
}

bool AWaterGate::Catches(const FVector& Point) const
{
	return FVector::Dist2D(Point, GetWheelLocation()) < 90.0;
}

namespace
{
	FTransform GetSlot(int32 Index)
	{
		const double Turn = UE_DOUBLE_TWO_PI * Lost[Index] / 10.0;
		return FTransform(FQuat(FVector::XAxisVector, Turn - UE_DOUBLE_HALF_PI), FVector(0.0, 50.0 * FMath::Cos(Turn), 50.0 * FMath::Sin(Turn)));
	}
}

void AWaterGate::BlowBlades()
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const bool bIntro = House->Beat <= EStoryBeat::Menyusut && House->BlowAge < 5.0;
	for (int32 Index = 0; Index < 3; ++Index)
	{
		UStaticMeshComponent* Blade = Blades[Index];
		Blade->SetVisibility(bIntro);
		if (!bIntro)
		{
			continue;
		}
		const double Flying = House->BlowAge - 0.25 - 0.45 * Index;
		const FTransform Slot = GetSlot(Index);
		if (Flying < 0.0)
		{
			// Sebelum lepas, bilahnya bergetar makin keras di dudukannya.
			const double Shiver = House->BlowAge < 0.0 ? 0.0 : 0.09 * FMath::Sin(House->BlowAge * 61.0 + Index * 2.0);
			Blade->SetRelativeTransform(FTransform(FQuat(FVector::XAxisVector, Shiver) * Slot.GetRotation(), Slot.GetLocation()));
			continue;
		}
		// Lintasan benda yang dilempar: naik, diterbangkan angin ke selatan, dan berputar seperti biji mahoni.
		const FTransform Rest = Slot * Wheel->GetComponentTransform();
		const FVector Way(-70.0 + 55.0 * Index, -470.0 - 90.0 * Index, 430.0 - 40.0 * Index);
		const FVector Spot = Rest.GetLocation() + Way * Flying + FVector(0.0, -60.0, -115.0) * Flying * Flying;
		const FQuat Spin = FQuat(FVector(0.35, 0.2, 0.91).GetSafeNormal(), 8.5 * Flying) * FQuat(FVector::XAxisVector, 3.0 * Flying);
		Blade->SetWorldLocationAndRotation(Spot, Spin * Rest.GetRotation());
	}
}

void AWaterGate::ShowBlades(float DeltaTime)
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	if (!House->Mend.bInstalled)
	{
		BlowBlades();
	}
	if (!House->Mend.bInstalled || InstallTime > 3.0)
	{
		return;
	}
	if (House->Beat != EStoryBeat::Kincir)
	{
		// Dimulai dari titik simpan sesudahnya: sudah terpasang.
		InstallTime = 3.0;
	}
	else if (InstallTime <= 0.0 && House->Damar.IsValid())
	{
		InstallFrom = House->Damar->GetActorLocation() + FVector(0.0, 0.0, 30.0);
	}
	const double Before = InstallTime;
	InstallTime += DeltaTime;
	for (int32 Index = 0; Index < 3; ++Index)
	{
		const double Start = 0.28 * Index, Alpha = FMath::Clamp((InstallTime - Start) / FlyTime, 0.0, 1.0);
		const FTransform Slot = GetSlot(Index);
		const FVector Hand = Wheel->GetComponentTransform().InverseTransformPosition(InstallFrom);
		const FVector Spot = FMath::Lerp(Hand, Slot.GetLocation(), FMath::SmoothStep(0.0, 1.0, Alpha)) + FVector(0.0, 0.0, 90.0 * FMath::Sin(Alpha * UE_DOUBLE_PI));
		Blades[Index]->SetVisibility(Alpha > 0.0);
		Blades[Index]->SetRelativeLocationAndRotation(Spot, FQuat(FVector::XAxisVector, (1.0 - Alpha) * 11.0) * Slot.GetRotation());
		if (Before < Start + FlyTime && InstallTime >= Start + FlyTime && InstallTime < 3.0)
		{
			RdtAsset::Play(GetWorld(), TEXT("bentur_kayu0"), 0.8f, 0.9f + 0.14f * Index);
			ARdtPuffs::Dust(GetWorld(), Blades[Index]->GetComponentLocation(), FVector(10.0), 5, 11.0f, 60.0f);
		}
	}
}

void AWaterGate::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	ShowBlades(DeltaTime);

	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const AHouseCarried* Carried = House->House.Get();
	const bool bDriven = Carried && House->Water.IsPouring() && Catches(Carried->GetPourPoint());

	Speed = RdtMath::Ease(Speed, bDriven ? 60.0 + House->Water.PourRate * 5.0 : 0.0, DeltaTime, bDriven ? 3.0f : 1.2f);
	Angle = FMath::Fmod(Angle + Speed * DeltaTime, 360.0);
	Wheel->SetRelativeRotation(FRotator(0.0, 0.0, Angle));

	Opened = RdtMath::Ease(Opened, House->Water.Wheel, DeltaTime, 4.0f);
	LeftLeaf->SetRelativeRotation(FRotator(0.0, -95.0 * Opened, 0.0));
	RightLeaf->SetRelativeRotation(FRotator(0.0, 180.0 + 95.0 * Opened, 0.0));

	// Napas tidur yang pelan.
	const double Breath = 1.0 + 0.018 * FMath::Sin(GetWorld()->GetTimeSeconds() * (bCatAwake ? 3.2 : 1.3));
	Cat->SetRelativeScale3D(FVector(CatScale, CatScale, CatScale * Breath));
	CatEyes->SetRelativeScale3D(FVector(CatScale, CatScale, CatScale * Breath));
	CatEyes->SetVisibility(bCatAwake && !bCatGone);
	Cat->SetVisibility(!bCatGone);
}
