#include "RdtSky.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "HouseStateSubsystem.h"
#include "Materials/MaterialInterface.h"
#include "RdtMath.h"
#include "RdtSound.h"

namespace
{
	/** Seberapa jauh ke depan dan ke belakang yang digambar, cm jalur. */
	constexpr double Ahead = 5600.0, Behind = 900.0;
	constexpr int32 PuffCount = 20, LeafCount = 26, GliderCount = 5, FluffCount = 16, HeronCount = 9;

	/** Bilangan acak yang tetap untuk satu benda, 0 sampai 1. */
	double Seed(int32 Index) { return FMath::Frac(FMath::Sin(Index * 12.9898 + 4.1) * 43758.5453); }
}

ARdtSky::ARdtSky()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostPhysics;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	for (int32 Index = 0; Index < PartCount; ++Index)
	{
		UInstancedStaticMeshComponent* Part = CreateDefaultSubobject<UInstancedStaticMeshComponent>(*FString::Printf(TEXT("Langit%d"), Index));
		Part->SetupAttachment(RootComponent);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetCastShadow(Index == Herons || Index == Straws || Index == Stoves);
		Part->SetAffectDynamicIndirectLighting(false);
		Parts[Index] = Part;
	}
}

void ARdtSky::BeginPlay()
{
	Super::BeginPlay();
	UStaticMesh* Ball = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	const auto Wear = [this](EPart Part, UStaticMesh* Mesh, const TCHAR* Skin = nullptr)
	{
		Parts[Part]->SetStaticMesh(Mesh);
		if (Skin)
		{
			Parts[Part]->SetMaterial(0, RdtAsset::Material(Skin));
		}
	};
	Wear(Puffs, Ball, TEXT("MI_Asap"));
	Wear(Leaves, RdtAsset::Mesh(TEXT("SM_DaunJingga")));
	Wear(Wings, RdtAsset::Mesh(TEXT("SM_ElangSayap")));
	Wear(Fluff, Ball, TEXT("MI_Kain_Putih"));
	Wear(Herons, RdtAsset::Mesh(TEXT("SM_BangauSayap")));
	Wear(HeronBodies, RdtAsset::Mesh(TEXT("SM_BangauBadan")));
	Wear(WingBodies, RdtAsset::Mesh(TEXT("SM_ElangBadan")));
	Wear(Clouds, Ball, TEXT("MI_Awan"));
	Wear(Fires, Ball, TEXT("MI_Nyala_Api"));
	Wear(Straws, RdtAsset::Mesh(TEXT("SM_Jerami")));
	Wear(Stoves, RdtAsset::Mesh(TEXT("SM_TungkuSup")));
	Wear(KitesA, RdtAsset::Mesh(TEXT("SM_LayanganA")));
	Wear(KitesB, RdtAsset::Mesh(TEXT("SM_LayanganB")));
	Wear(Strings, LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder")), TEXT("MI_Kain_Putih"));
}

void ARdtSky::Put(EPart Part, const TArray<FTransform>& Places)
{
	if (Parts[Part]->GetInstanceCount() != Places.Num())
	{
		Parts[Part]->ClearInstances();
		Parts[Part]->AddInstances(Places, false, true);
	}
	else if (Places.Num() > 0)
	{
		Parts[Part]->BatchUpdateInstancesTransforms(0, Places, true, true, true);
	}
}

void ARdtSky::AddLift(const FBalloonSim& Sky, const FBalloonSim::FRing& Ring, double Fade, TArray<FTransform>* Lists)
{
	// Balon dan badan Damar bergantung di sekitar titik ini, jadi pusatnya sedikit di atas kepala.
	const FVector Middle = Sky.GetRing(Ring) + FVector(0.0, 0.0, 50.0);
	const int32 Own = FMath::RoundToInt(Middle.X * 0.37 + Middle.Y * 0.11);
	const double Live = 1.0 - Fade;
	switch (Ring.Kind)
	{
	case ELift::Smoke:
	{
		// Dari mulut cerobong sampai melewati balonnya, makin tinggi makin gemuk dan makin condong.
		const double Tall = Middle.Z + 280.0 - Ring.Base.Z, Reach = Middle.Z - Ring.Base.Z;
		for (int32 Index = 0; Index < PuffCount; ++Index)
		{
			const double Age = FMath::Frac(Time * 170.0 / Tall + double(Index) / PuffCount), Rise = Tall * Age, T = Rise / Reach;
			const FVector Lean = FVector(Middle.X - Ring.Base.X, Middle.Y - Ring.Base.Y, 0.0) * T * T;
			const FVector Sway(14.0 * FMath::Sin(Time * 0.8 + Index * 2.0 + Own), 14.0 * FMath::Cos(Time * 0.6 + Index * 1.7), 0.0);
			const double Size = (0.34 + 1.25 * Age) * FMath::SmoothStep(0.0, 0.05, Age) * (1.0 - FMath::SmoothStep(0.80, 1.0, Age)) * (0.85 + 0.3 * Seed(Index)) * Live;
			// Yang dilewati balon tersibak ke samping.
			const FVector Aside = FVector(Seed(Index + 7) - 0.5, Seed(Index + 31) - 0.5, 0.2) * 420.0 * Fade;
			Lists[Puffs].Add(FTransform(FRotator(0.0, Index * 47.0, 0.0), Ring.Base + Lean + Sway * Age + Aside + FVector(0.0, 0.0, Rise), FVector(Size + 0.001, Size + 0.001, Size * 0.86 + 0.001)));
		}
		const bool bField = Ring.Base.Y < -1500.0, bYard = Ring.Base.X < -4700.0;
		if (bField || bYard)
		{
			Lists[bField ? Straws : Stoves].Add(FTransform(FRotator(0.0, Own * 31.0, 0.0), Ring.Base - FVector(0.0, 0.0, bField ? 0.0 : 6.0), FVector(bField ? 0.8 : 2.2)));
			for (int32 Index = 0; Index < 4; ++Index)
			{
				const double Lick = 0.5 + 0.5 * FMath::Sin(Time * (9.0 + Index) + Index * 2.0), Way = Index * 1.7;
				Lists[Fires].Add(FTransform(FRotator(0.0, Index * 80.0, 0.0), Ring.Base + FVector(46.0 * FMath::Cos(Way), 46.0 * FMath::Sin(Way), (bField ? 40.0 : 60.0) + 26.0 * Lick), FVector(0.22, 0.22, 0.45 + 0.35 * Lick)));
			}
		}
		break;
	}
	case ELift::Leaf:
		// Daun lepas dari pucuk pohon di bawahnya, melingkar, dan makin lebar waktu naik.
		for (int32 Index = 0; Index < LeafCount; ++Index)
		{
			const double Age = FMath::Frac(Time * (0.13 + 0.03 * Seed(Index)) + Seed(Index + 3)), Turn = Time * (1.5 + 0.5 * Seed(Index + 9)) + Index * 2.4;
			const double Far = (34.0 + 62.0 * Age) * (0.7 + 0.6 * Seed(Index + 5)) + 260.0 * Fade;
			const double Size = 3.6 * (0.75 + 0.5 * Seed(Index + 1)) * FMath::SmoothStep(0.0, 0.12, Age) * (1.0 - FMath::SmoothStep(0.86, 1.0, Age)) * Live;
			const FVector Spot(Far * FMath::Cos(Turn), Far * FMath::Sin(Turn), -300.0 + 520.0 * Age + 9.0 * FMath::Sin(Time * 3.0 + Index) + 200.0 * Fade);
			Lists[Leaves].Add(FTransform(FRotator(55.0 * FMath::Sin(Time * 2.3 + Index), FMath::RadiansToDegrees(Turn) + 90.0, 70.0 * FMath::Sin(Time * 1.9 + Index * 1.3)), Middle + Spot, FVector(Size + 0.001)));
		}
		break;
	case ELift::Bird:
		for (int32 Index = 0; Index < GliderCount; ++Index)
		{
			// Sayapnya direntang diam, badannya miring ke dalam. Sesekali mengepak dua kali.
			const double Turn = -Time * 0.95 + Index * UE_DOUBLE_TWO_PI / GliderCount, Far = 118.0 + 18.0 * FMath::Sin(Index * 2.2) + 340.0 * Fade;
			const FVector Spot(Far * FMath::Cos(Turn), Far * FMath::Sin(Turn), 34.0 * (Index - 2) + 12.0 * FMath::Sin(Time * 0.7 + Index) + 240.0 * Fade);
			const double Beat = FMath::Frac(Time * 0.21 + Seed(Index)), Flap = 9.0 + (Beat < 0.14 || Fade > 0.0 ? 34.0 * FMath::Sin(Time * 22.0) : 2.0 * FMath::Sin(Time * 1.7 + Index));
			const FQuat Way = FRotator(4.0, FMath::RadiansToDegrees(Turn) - 90.0, 0.0).Quaternion() * FQuat(FVector::ForwardVector, FMath::DegreesToRadians(-24.0));
			const double Size = 1.15 * FMath::Max(0.02, Live);
			const FTransform Trunk(Way, Middle + Spot, FVector(Size));
			Lists[WingBodies].Add(Trunk);
			for (const double Side : {1.0, -1.0})
			{
				Lists[Wings].Add(FTransform(FQuat(FVector::ForwardVector, FMath::DegreesToRadians(Side * Flap)), FVector(2.0, Side * 3.0, 1.6), FVector(1.0, Side, 1.0)) * Trunk);
			}
		}
		// Bulu kapuk dari pohon randu di lereng ikut terangkat, jadi arah anginnya terbaca.
		for (int32 Index = 0; Index < FluffCount; ++Index)
		{
			const double Age = FMath::Frac(Time * 0.16 + Seed(Index + 13)), Turn = Time * 0.8 + Index * 2.4, Far = 20.0 + 75.0 * Seed(Index + 2) + 200.0 * Fade;
			const double Size = 0.052 * (0.6 + 0.8 * Seed(Index + 4)) * FMath::Sin(UE_DOUBLE_PI * Age) * Live;
			Lists[Fluff].Add(FTransform(FRotator::ZeroRotator, Middle + FVector(Far * FMath::Cos(Turn), Far * FMath::Sin(Turn), -220.0 + 430.0 * Age), FVector(Size + 0.0005)));
		}
		break;
	}
}

void ARdtSky::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	const double Dt = FMath::Min(double(DeltaTime), 0.1);
	Time += Dt;
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FBalloonSim& Sky = House->Balloon;
	if (House->Beat != EStoryBeat::Balon || !Sky.bFlying)
	{
		if (bShown)
		{
			bShown = false;
			for (int32 Index = 0; Index < PartCount; ++Index)
			{
				Put(EPart(Index), {});
			}
		}
		return;
	}
	bShown = true;
	TArray<FTransform> Lists[PartCount];
	const auto Near = [&Sky](double Where) { return Where < Sky.Along + Ahead && Where > Sky.Along - Behind; };
	for (const FBalloonSim::FRing& Ring : Sky.Rings)
	{
		if (Near(Ring.Along))
		{
			// Asap dapur tidak habis karena dilewati. Yang buyar cuma sesaat, lalu mengepul lagi.
			const double Passed = Ring.bTaken ? (Sky.Along - Ring.Along) / FBalloonSim::Speed : 0.0;
			const double Fade = Ring.Kind == ELift::Smoke ? 0.55 * FMath::Clamp(Passed / 0.5, 0.0, 1.0) : FMath::Clamp(Passed / 0.9, 0.0, 1.0);
			AddLift(Sky, Ring, Fade, Lists);
		}
	}
	for (int32 Which = 0; Which < Sky.Flocks.Num(); ++Which)
	{
		const FBalloonSim::FFlock& Flock = Sky.Flocks[Which];
		if (!Near(Flock.Along) || Sky.Along > Flock.Along + 700.0)
		{
			continue;
		}
		// Tiba di tengah jalur tepat waktu balonnya sampai, dalam barisan miring selebar jalurnya.
		const FVector Way = Sky.WayAt(Flock.Along), Right(-Way.Y, Way.X, 0.0), Heading = Right * -Flock.From;
		const FVector Lead = Sky.At(Flock.Along) + Heading * (Sky.Along - Flock.Along) * 0.85 + FVector(0.0, 0.0, Flock.Up + 60.0);
		for (int32 Index = 0; Index < HeronCount; ++Index)
		{
			const int32 Row = (Index + 1) / 2;
			const double Hand = Index % 2 ? 1.0 : -1.0;
			const FVector Spot = Lead + Heading * (190.0 - 74.0 * Row) + Way * Hand * 82.0 * Row + FVector(0.0, 0.0, 9.0 * FMath::Sin(Time * 2.0 + Index));
			const double Flap = 8.0 + 27.0 * FMath::Sin(Time * 5.6 + Index * 0.8);
			// Badannya turun waktu sayapnya naik, seperti burung besar sungguhan.
			const FTransform Trunk(FRotator(2.0, Heading.Rotation().Yaw, 0.0), Spot - FVector(0.0, 0.0, 0.16 * Flap), FVector(1.7));
			Lists[HeronBodies].Add(Trunk);
			for (const double Side : {1.0, -1.0})
			{
				Lists[Herons].Add(FTransform(FQuat(FVector::ForwardVector, FMath::DegreesToRadians(Side * Flap)), FVector(3.0, Side * 2.6, 2.0), FVector(1.0, Side, 1.0)) * Trunk);
			}
		}
	}
	for (int32 Which = 0; Which < Sky.Kites.Num(); ++Which)
	{
		const FBalloonSim::FKite& Kite = Sky.Kites[Which];
		if (!Near(Kite.Along))
		{
			continue;
		}
		const FVector Way = Sky.WayAt(Kite.Along), Right(-Way.Y, Way.X, 0.0), Foot = Sky.At(Kite.Along) + Right * Kite.Side;
		// Yang talinya putus terpelanting, lalu melayang jatuh.
		const double Lost = Kite.bSnagged ? (Sky.Along - Kite.Along) / FBalloonSim::Speed : 0.0;
		const FVector Top = Foot + FVector(0.0, 0.0, Kite.Up + 60.0) + Right * 9.0 * FMath::Sin(Time * 1.3 + Which) + Right * 260.0 * Lost * (Which % 2 ? 1.0 : -1.0) - FVector(0.0, 0.0, 150.0 * Lost * Lost);
		const FRotator Face((-Way).Rotation() + FRotator(-24.0 + 5.0 * FMath::Sin(Time * 2.1 + Which), 0.0, 12.0 * FMath::Sin(Time * 1.7 + Which * 2.0) + 420.0 * Lost));
		Lists[Which % 2 ? KitesB : KitesA].Add(FTransform(Face, Top, FVector(0.8)));
		if (!Kite.bSnagged)
		{
			const FVector Peg(Foot.X, Foot.Y, -60.0), Line = Top - Peg;
			Lists[Strings].Add(FTransform(FRotationMatrix::MakeFromZ(Line).ToQuat(), 0.5 * (Top + Peg), FVector(0.022, 0.022, Line.Size() / 100.0)));
		}
	}
	for (int32 Which = 0; Which < Sky.Clouds.Num(); ++Which)
	{
		const FBalloonSim::FCloud& Cloud = Sky.Clouds[Which];
		if (!Near(Cloud.Along))
		{
			continue;
		}
		const FVector Way = Sky.WayAt(Cloud.Along), Middle = Sky.At(Cloud.Along) + FVector(-Way.Y, Way.X, 0.0) * Cloud.Side + FVector(0.0, 0.0, Cloud.Up + 50.0);
		for (int32 Index = 0; Index < 11; ++Index)
		{
			const double Turn = Index * 2.4 + Which, Far = 118.0 * FMath::Sqrt(Index / 10.0), Size = 1.75 - 0.75 * Far / 118.0 + 0.3 * Seed(Index + Which * 5);
			Lists[Clouds].Add(FTransform(FRotator(0.0, Index * 40.0, 0.0), Middle + FVector(Far * FMath::Cos(Turn), Far * FMath::Sin(Turn), 34.0 * (Seed(Index + Which) - 0.4) + 6.0 * FMath::Sin(Time * 0.6 + Index)), FVector(Size, Size, Size * 0.62)));
		}
	}
	for (int32 Index = 0; Index < PartCount; ++Index)
	{
		Put(EPart(Index), Lists[Index]);
	}
}
