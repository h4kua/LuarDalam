#include "RdtLife.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "HouseCarried.h"
#include "HouseStateSubsystem.h"
#include "RdtCharacters.h"
#include "RdtSound.h"

namespace
{
	constexpr int32 ButterflyCount = 7, LeafCount = 22, MoteCount = 30;
	/** Arah angin di halaman: menyeberangi jalan, sedikit ke arah bukit. */
	const FVector WindWay(0.55, 0.83, 0.0);
	const FTransform Hidden(FQuat::Identity, FVector(0.0, 0.0, -30000.0), FVector(0.0001));

	/** Halaman dan kebun datar di nol, lembah lebih rendah. */
	double GroundAt(const FVector& Spot) { return Spot.Y < -1150.0 ? -260.0 : 0.0; }
	bool IsOpenAir(const FVector& Spot) { return Spot.X > -900.0 && Spot.X < 4600.0 && Spot.Y > -3300.0 && Spot.Y < 2700.0; }
}

ARdtLife::ARdtLife()
{
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	auto Make = [this](const TCHAR* Name)
	{
		UInstancedStaticMeshComponent* Part = CreateDefaultSubobject<UInstancedStaticMeshComponent>(Name);
		Part->SetupAttachment(RootComponent);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetCastShadow(false);
		Part->SetAffectDynamicIndirectLighting(false);
		return Part;
	};
	Wings = Make(TEXT("Wings"));
	Leaves = Make(TEXT("Leaves"));
	Motes[0] = Make(TEXT("Dust"));
	Motes[1] = Make(TEXT("Glow"));
}

void ARdtLife::BeginPlay()
{
	Super::BeginPlay();
	Wings->SetStaticMesh(RdtAsset::Mesh(TEXT("SM_SayapKupu")));
	Leaves->SetStaticMesh(RdtAsset::Mesh(TEXT("SM_DaunJingga")));
	for (int32 Kind = 0; Kind < 2; ++Kind)
	{
		Motes[Kind]->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere")));
		Motes[Kind]->SetMaterial(0, RdtAsset::Material(Kind ? TEXT("MI_Nyala_Wangi") : TEXT("MI_Debu")));
	}
	auto Fill = [](UInstancedStaticMeshComponent* Part, int32 Count)
	{
		TArray<FTransform> Places;
		Places.Init(Hidden, Count);
		Part->AddInstances(Places, false, true);
	};
	Fill(Wings, ButterflyCount * 2);
	Fill(Leaves, LeafCount);
	Fill(Motes[0], MoteCount);
	Fill(Motes[1], MoteCount);
	Butterflies.SetNum(ButterflyCount);
	Falling.SetNum(LeafCount);
	for (FButterfly& One : Butterflies)
	{
		One.Pos = One.Goal = FVector(0.0, 0.0, -30000.0);
		One.Vel = FVector::ZeroVector;
		One.Beat = FMath::FRandRange(0.0, 6.0);
		One.Size = FMath::FRandRange(0.75, 1.15);
	}
	for (FLeaf& One : Falling)
	{
		One.Pos = FVector(0.0, 0.0, -30000.0);
		// Tidak semuanya muncul pada saat yang sama.
		One.Age = -FMath::FRandRange(0.0, 9.0);
	}
	for (int32 Index = 0; Index < MoteCount; ++Index)
	{
		Specks.Add(FVector4(FMath::FRand(), FMath::FRand(), FMath::FRand(), FMath::FRand()));
	}
}

ARdtLife* ARdtLife::Find(const UWorld* World)
{
	for (ARdtLife* Actor : TActorRange<ARdtLife>(World))
	{
		return Actor;
	}
	return nullptr;
}

void ARdtLife::Gust(const UWorld* World)
{
	if (ARdtLife* Self = Find(World))
	{
		Self->GustAge = 0.0;
	}
}

double ARdtLife::GetWind(const UWorld* World)
{
	const ARdtLife* Self = Find(World);
	// Naik cepat, memuncak di detik kedua, lalu reda. Sama dengan bentuk suara S_alam_embus.
	return Self && Self->GustAge < 3.6 ? FMath::Square(FMath::Sin(UE_DOUBLE_PI * FMath::Pow(Self->GustAge / 3.6, 0.7))) : 0.0;
}

void ARdtLife::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	const double Dt = FMath::Min(double(DeltaTime), 0.1);
	Time += Dt;
	GustAge += Dt;
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	if (!House || !House->Damar.IsValid() || !House->Kirana.IsValid())
	{
		return;
	}
	const FVector Damar = House->Damar->GetActorLocation();
	TickButterflies(Damar, Dt);
	TickLeaves(Damar, Dt);
	TickMotes(*House);
}

void ARdtLife::TickButterflies(const FVector& Damar, double Dt)
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	// Kupu-kupu tidak keluar selama rumahnya marah atau halamannya berkabut.
	const bool bOut = IsOpenAir(Damar) && !House->bAngry && House->Beat != EStoryBeat::Sup;
	TArray<FTransform> Places;
	Places.Reserve(ButterflyCount * 2);
	for (FButterfly& One : Butterflies)
	{
		if (!bOut)
		{
			One.Pos.Z = -30000.0;
			Places.Add(Hidden);
			Places.Add(Hidden);
			continue;
		}
		if (FVector::Dist2D(One.Pos, Damar) > 1700.0 || One.Pos.Z < -5000.0)
		{
			const double Turn = FMath::FRandRange(0.0, 2.0 * UE_DOUBLE_PI);
			One.Pos = Damar + FVector(FMath::Cos(Turn), FMath::Sin(Turn), 0.0) * FMath::FRandRange(700.0, 1300.0);
			One.Pos.Z = GroundAt(One.Pos) + FMath::FRandRange(50.0, 130.0);
			One.Vel = FVector::ZeroVector;
			One.Wait = 0.0;
		}
		One.Wait -= Dt;
		const FVector Away = (One.Pos - Damar) * FVector(1.0, 1.0, 0.0);
		if (Away.Size() < 150.0 && One.Wait < 0.9)
		{
			// Terkejut: naik dan menjauh dari orang yang lewat.
			One.Goal = One.Pos + Away.GetSafeNormal() * 330.0 + FVector(0.0, 0.0, 130.0);
			One.Wait = 1.6;
		}
		else if (One.Wait < 0.0)
		{
			One.Goal = One.Pos + FVector(FMath::FRandRange(-190.0, 190.0), FMath::FRandRange(-190.0, 190.0), 0.0) + (Damar - One.Pos) * 0.12;
			One.Goal.Z = GroundAt(One.Goal) + FMath::FRandRange(32.0, 140.0);
			One.Wait = FMath::FRandRange(0.7, 2.2);
		}
		// Terbangnya naik turun setiap kepakan, seperti kupu-kupu sungguhan, dan terseret saat angin lewat.
		const FVector Pull = (One.Goal - One.Pos).GetClampedToMaxSize(120.0) * 3.2 + WindWay * GetWind(GetWorld()) * 260.0;
		One.Vel += (Pull - One.Vel * 2.6) * Dt;
		One.Pos += One.Vel * Dt;
		One.Beat += Dt * (9.0 + 0.05 * One.Vel.Size() + (One.Vel.Z > 0.0 ? 7.0 : 0.0));
		const double Flap = FMath::Sin(One.Beat * 2.0), Bob = 3.5 * FMath::Cos(One.Beat * 2.0);
		const FQuat Way = FRotator(8.0, One.Vel.SizeSquared2D() > 4.0 ? One.Vel.Rotation().Yaw : 0.0, 0.0).Quaternion();
		for (const double Side : {1.0, -1.0})
		{
			const FQuat Lift(FVector::ForwardVector, FMath::DegreesToRadians(Side * (22.0 + 52.0 * Flap)));
			Places.Add(FTransform(Way * Lift, One.Pos + FVector(0.0, 0.0, Bob), FVector(1.0, Side, 1.0) * One.Size));
		}
	}
	Wings->BatchUpdateInstancesTransforms(0, Places, true, true, true);
}

void ARdtLife::TickLeaves(const FVector& Damar, double Dt)
{
	const bool bOut = IsOpenAir(Damar);
	const double Wind = GetWind(GetWorld());
	TArray<FTransform> Places;
	Places.Reserve(LeafCount);
	const APlayerController* Viewer = GetWorld()->GetFirstPlayerController();
	const FVector Lens = Viewer && Viewer->PlayerCameraManager ? Viewer->PlayerCameraManager->GetCameraLocation() : Damar + FVector(0.0, 0.0, 9999.0);
	for (FLeaf& One : Falling)
	{
		One.Age += Dt;
		const double Ground = GroundAt(One.Pos) + 1.8;
		if (One.Age < 0.0 || !bOut)
		{
			Places.Add(Hidden);
			continue;
		}
		if (One.Pos.Z < -5000.0 || One.Down > 4.0 || FVector::Dist2D(One.Pos, Damar) > 1500.0)
		{
			// Muncul di atas pandangan, di sisi datangnya angin.
			const double Turn = FMath::FRandRange(0.0, 2.0 * UE_DOUBLE_PI);
			One.Pos = Damar + FVector(FMath::Cos(Turn), FMath::Sin(Turn), 0.0) * FMath::FRandRange(200.0, 1100.0) - WindWay * 160.0;
			One.Pos.Z = GroundAt(One.Pos) + FMath::FRandRange(360.0, 620.0);
			One.Vel = FVector(0.0, 0.0, -40.0);
			One.Turn = FRotator(FMath::FRandRange(0.0, 360.0), FMath::FRandRange(0.0, 360.0), 0.0);
			One.Spin = FRotator(FMath::FRandRange(-150.0, 150.0), FMath::FRandRange(-90.0, 90.0), FMath::FRandRange(-120.0, 120.0));
			One.Age = 0.0;
			One.Down = -1.0;
			One.Size = FMath::FRandRange(0.55, 1.0);
			One.Phase = FMath::FRandRange(0.0, 6.28);
		}
		if (One.Down < 0.0)
		{
			// Kecepatan jatuh daun dibatasi hambatan udara: gravitasi seimbang pada kira-kira 75 cm per detik.
			const double Swing = FMath::Sin(One.Age * 2.7 + One.Phase);
			const FVector Air = WindWay * (22.0 + 330.0 * Wind) + FVector(-WindWay.Y, WindWay.X, 0.0) * 62.0 * Swing + FVector(0.0, 0.0, 60.0 * Wind * FMath::Abs(Swing));
			One.Vel += ((Air - One.Vel) * FVector(2.2, 2.2, 13.0) + FVector(0.0, 0.0, -980.0)) * FMath::Min(Dt, 0.05);
			One.Pos += One.Vel * Dt;
			One.Turn += One.Spin * (Dt * (0.6 + 1.6 * Wind));
			One.Turn.Roll = 38.0 * Swing;
			if (One.Pos.Z < Ground)
			{
				One.Down = 0.0;
				One.Pos.Z = Ground;
				One.Turn = FRotator(4.0, One.Turn.Yaw, 6.0);
			}
		}
		else
		{
			One.Down += Dt;
			// Daun di tanah ikut terseret kalau anginnya kencang.
			One.Pos += WindWay * (90.0 * Wind * Dt);
		}
		const double Shown = FMath::SmoothStep(0.0, 0.5, One.Age) * (1.0 - FMath::SmoothStep(3.2, 4.0, One.Down))
			// Yang lewat persis di depan lensa menutupi setengah layar.
			* FMath::SmoothStep(70.0, 190.0, FVector::Dist(One.Pos, Lens));
		Places.Add(FTransform(One.Turn, One.Pos, FVector(FMath::Max(0.0001, One.Size * Shown))));
	}
	Leaves->BatchUpdateInstancesTransforms(0, Places, true, true, true);
}

void ARdtLife::TickMotes(const UHouseStateSubsystem& House)
{
	// Di gudang yang gelap bintiknya bercahaya seperti spora jamur, di ruangan lain hanya debu yang melayang di cahaya.
	const FVector Eye = House.Kirana->GetActorLocation();
	const int32 Kind = House.bCellar ? 1 : 0;
	const FVector Box(620.0, 620.0, 300.0);
	TArray<FTransform> Places;
	Places.Reserve(MoteCount);
	for (const FVector4& Speck : Specks)
	{
		// Tiap bintik menetap di ruangannya sendiri, dan berpindah ke sisi seberang saat Kirana menjauh.
		FVector Spot(Speck.X * Box.X + 9.0 * FMath::Sin(Time * 0.31 + Speck.W * 40.0), Speck.Y * Box.Y + 9.0 * FMath::Cos(Time * 0.27 + Speck.W * 70.0), Speck.Z * Box.Z + Time * (2.0 + 4.0 * Speck.W));
		for (int32 Axis = 0; Axis < 3; ++Axis)
		{
			const double Low = Eye[Axis] - Box[Axis] * 0.5;
			Spot[Axis] = Low + FMath::Fmod(FMath::Fmod(Spot[Axis] - Low, Box[Axis]) + Box[Axis], Box[Axis]);
		}
		const FVector Off = (Spot - Eye) / (Box * 0.5);
		const double Shown = 1.0 - FMath::SmoothStep(0.75, 1.0, Off.GetAbsMax());
		Places.Add(FTransform(FQuat::Identity, Spot, FVector(FMath::Max(0.0001, Shown * (Kind ? 0.014 : 0.0075) * (0.6 + Speck.W)))));
	}
	Motes[Kind]->BatchUpdateInstancesTransforms(0, Places, true, true, true);
	Motes[0]->SetVisibility(Kind == 0);
	Motes[1]->SetVisibility(Kind == 1);
}
