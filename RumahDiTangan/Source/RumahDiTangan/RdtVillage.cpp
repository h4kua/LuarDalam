#include "RdtVillage.h"
#include "RdtMath.h"
#include "RdtCharacters.h"
#include "HouseStateSubsystem.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "RdtLife.h"
#include "RdtSound.h"

namespace
{
	constexpr int32 PuffCount = 7, ThreadCount = 9, DancerCount = 12, HeronCount = 7;
	/** Arah angin, sama dengan RdtLife. */
	const FVector WindWay = FVector(0.55, 0.83, 0.0).GetSafeNormal();
	const TCHAR* const Names[] = {nullptr, TEXT("SM_KitiranBaling"), TEXT("SM_LayanganA"), TEXT("SM_LayanganB"), nullptr, TEXT("SM_Kerbau"), TEXT("SM_KerbauKepala"), TEXT("SM_WargaA"), TEXT("SM_WargaB"), TEXT("SM_WargaC"), TEXT("SM_SayapBurung")};
}

ARdtVillage::ARdtVillage()
{
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	for (int32 Index = 0; Index < PartCount; ++Index)
	{
		UInstancedStaticMeshComponent* Part = CreateDefaultSubobject<UInstancedStaticMeshComponent>(*FString::Printf(TEXT("Isi%d"), Index));
		Part->SetupAttachment(RootComponent);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetCastShadow(Index == Buffalo);
		Part->SetAffectDynamicIndirectLighting(false);
		Parts[Index] = Part;
	}
}

void ARdtVillage::BeginPlay()
{
	Super::BeginPlay();
	for (int32 Index = 0; Index < PartCount; ++Index)
	{
		if (Names[Index])
		{
			Parts[Index]->SetStaticMesh(RdtAsset::Mesh(Names[Index]));
		}
	}
	Parts[Smoke]->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere")));
	Parts[Smoke]->SetMaterial(0, RdtAsset::Material(TEXT("MI_Asap")));
	Parts[Thread]->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder")));
	Parts[Thread]->SetMaterial(0, RdtAsset::Material(TEXT("MI_Kain_Putih")));
	Place(0.0);
}

void ARdtVillage::Put(EPart Part, const TArray<FTransform>& Places)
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

FVector ARdtVillage::KiteAt(const FVector& Hand, int32 Index, double Time, double Wind)
{
	// Benang sepanjang ini selalu tegang, jadi layangannya hanya bisa bergerak di permukaan bola di sekitar tangan pemegangnya.
	const double Long = 1500.0 + 260.0 * (Index % 3), Pace = Time * 0.42 + Index * 2.1;
	// Makin kencang anginnya, makin tinggi layangannya.
	const double Rise = FMath::DegreesToRadians(43.0 + 9.0 * Wind + 4.0 * FMath::Sin(Pace * 1.31));
	const double Side = 13.0 * FMath::Sin(Pace) + 4.0 * FMath::Sin(Pace * 2.7 + 1.0);
	const FVector Way = WindWay.RotateAngleAxis(Side, FVector::UpVector);
	return Hand + (Way * FMath::Cos(Rise) + FVector::UpVector * FMath::Sin(Rise)) * Long;
}

void ARdtVillage::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	const double Dt = FMath::Min(double(DeltaTime), 0.1);
	Time += Dt;
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	if (House->Damar.IsValid())
	{
		Guest = House->Damar->GetActorLocation();
		if (!bGawked && !House->bScene && House->Beat == EStoryBeat::Titipan && Guest.X < -980.0)
		{
			bGawked = true;
			Gawk = 5.0;
		}
	}
	Gawk -= Dt;
	Stare = RdtMath::Ease(Stare, Gawk > 0.0 ? 1.0 : 0.0, Dt, 5.0);
	Steps += Dt * (1.0 - Stare);
	bool bSeen = false;
	for (const UInstancedStaticMeshComponent* Part : Parts)
	{
		bSeen |= Part->WasRecentlyRendered(0.4f);
	}
	if (bSeen)
	{
		Place(Dt);
	}
}

void ARdtVillage::Place(double Dt)
{
	const double Wind = ARdtLife::GetWind(GetWorld());
	Spin = FMath::Fmod(Spin + Dt * (150.0 + 420.0 * Wind), 360.0);
	TArray<FTransform> Places;

	for (int32 Index = 0; Index < Chimneys.Num(); ++Index)
	{
		for (int32 Puff = 0; Puff < PuffCount; ++Puff)
		{
			// Asapnya naik cepat selagi panas, lalu melebar dan hanyut mengikuti angin.
			const double Age = FMath::Frac(Time / 9.0 + double(Puff) / PuffCount + Index * 0.37);
			const double Rise = 330.0 * (1.0 - FMath::Square(1.0 - Age)), Drift = (120.0 + 150.0 * Wind) * Age * Age;
			const FVector Sway(9.0 * FMath::Sin(Time * 0.9 + Puff * 2.0 + Index), 9.0 * FMath::Cos(Time * 0.7 + Puff * 1.7), 0.0);
			const double Size = (0.22 + 0.95 * Age) * FMath::SmoothStep(0.0, 0.08, Age) * (1.0 - FMath::SmoothStep(0.62, 1.0, Age));
			Places.Add(FTransform(FRotator::ZeroRotator, Chimneys[Index] + WindWay * Drift + Sway * Age + FVector(0.0, 0.0, Rise), FVector(Size + 0.0001)));
		}
	}
	Put(Smoke, Places);

	Places.Reset();
	for (int32 Index = 0; Index < Mills.Num(); ++Index)
	{
		// Ekornya membuat mukanya selalu menghadap angin.
		Places.Add(FTransform(FRotator(0.0, WindWay.Rotation().Yaw + 180.0 + 6.0 * FMath::Sin(Time * 0.6 + Index), 0.0).Quaternion() * FQuat(FVector::ForwardVector, FMath::DegreesToRadians(Spin * (1.0 + 0.13 * Index) + Index * 40.0)), Mills[Index]));
	}
	Put(Mill, Places);

	TArray<FTransform> Kites[2], Threads;
	TArray<FTransform> Folk[3];
	for (int32 Index = 0; Index < Flyers.Num(); ++Index)
	{
		const FVector Hand = Flyers[Index] + FVector(0.0, 0.0, 112.0), Kite = KiteAt(Hand, Index, Time, Wind);
		const FVector Next = KiteAt(Hand, Index, Time + 0.1, Wind);
		// Miring ke arah geraknya, dan mukanya menghadap benangnya.
		const FVector Out = (Kite - Hand).GetSafeNormal(), Right = FVector::CrossProduct(FVector::UpVector, Out).GetSafeNormal();
		const double Bank = FMath::Clamp(FVector::DotProduct(Next - Kite, Right) * 1.6, -32.0, 32.0);
		const FQuat Face = FRotationMatrix::MakeFromXZ(Out, FVector::UpVector).ToQuat() * FQuat(FVector::ForwardVector, FMath::DegreesToRadians(Bank));
		Kites[Index % 2].Add(FTransform(Face, Kite, FVector(1.5)));
		for (int32 Piece = 0; Piece < ThreadCount; ++Piece)
		{
			auto At = [&](double T) { return FMath::Lerp(Hand, Kite, T) - FVector(0.0, 0.0, 150.0 * (1.0 - 0.7 * Wind) * T * (1.0 - T)); };
			const FVector A = At(double(Piece) / ThreadCount), B = At(double(Piece + 1) / ThreadCount);
			Threads.Add(FTransform(FRotationMatrix::MakeFromZ(B - A).ToQuat(), (A + B) * 0.5, FVector(0.016, 0.016, (B - A).Size() / 100.0)));
		}
		// Yang memegang benang mundur-mundur kecil sambil menengadah.
		const double Pull = FMath::Sin(Time * 1.7 + Index);
		const double Away = FMath::Clamp(FRotator::NormalizeAxis((Guest - Flyers[Index]).Rotation().Yaw - Out.Rotation().Yaw), -110.0, 110.0);
		Folk[Index % 3].Add(FTransform(FRotator((9.0 + 3.0 * Pull) * (1.0 - Stare), Out.Rotation().Yaw + Away * Stare, 0.0), Flyers[Index] - Out.GetSafeNormal2D() * (8.0 + 8.0 * Pull), FVector(0.86)));
	}
	Put(KiteA, Kites[0]);
	Put(KiteB, Kites[1]);
	Put(Thread, Threads);

	TArray<FTransform> Heads;
	for (int32 Index = 0; Index < Buffaloes.Num(); ++Index)
	{
		const FTransform& Spot = Buffaloes[Index];
		// Lama merumput, lalu mengangkat kepala sebentar sambil mengunyah.
		const double Cycle = FMath::Fmod(Time + Index * 7.3, 17.0);
		const double Up = FMath::SmoothStep(0.0, 1.4, Cycle) * (1.0 - FMath::SmoothStep(5.2, 6.8, Cycle));
		const double Chew = Up > 0.8 ? 1.6 * FMath::Sin(Time * 7.0) : 2.6 * FMath::Sin(Time * 2.6 + Index);
		const FRotator Look(FMath::Lerp(-56.0, 2.0, Up) + Chew, (12.0 + 16.0 * Up) * FMath::Sin(Time * 0.5 + Index * 2.0), 0.0);
		Heads.Add(FTransform(Look, FVector(96.0, 0.0, FMath::Lerp(112.0, 126.0, Up))) * Spot);
	}
	Put(Buffalo, Buffaloes);
	Put(Head, Heads);

	for (int32 Index = 0; Index < DancerCount; ++Index)
	{
		// Berkeliling sambil melompat kecil bersama-sama, dua ketukan sekali.
		const double Beat = Steps * 2.0 * UE_DOUBLE_PI * 0.95, Turn = UE_DOUBLE_TWO_PI * Index / DancerCount + Steps * 0.10;
		const double Hop = FMath::Max(0.0, FMath::Sin(Beat + (Index % 2) * 0.35)) * (1.0 - Stare);
		const FVector Way(FMath::Cos(Turn), FMath::Sin(Turn), 0.0);
		const FVector Squash(1.0 - 0.05 * Hop, 1.0 - 0.05 * Hop, 0.96 + 0.08 * Hop);
		const double Facing = FMath::RadiansToDegrees(Turn) + 180.0 + 24.0 * FMath::Sin(Beat * 0.5);
		const double Away = FRotator::NormalizeAxis((Guest - Dance - Way * 235.0).Rotation().Yaw - Facing);
		Folk[Index % 3].Add(FTransform(FRotator(0.0, Facing + Away * Stare, 7.0 * FMath::Sin(Beat * 0.5) * (1.0 - Stare) + Stare * 5.0 * FMath::Sin(Time * 1.3 + Index)), Dance + Way * 235.0 + FVector(0.0, 0.0, 20.0 * Hop), Squash * (0.92 + 0.05 * (Index % 4))));
	}
	Put(FolkA, Folk[0]);
	Put(FolkB, Folk[1]);
	Put(FolkC, Folk[2]);

	Places.Reset();
	for (int32 Index = 0; Index < HeronCount; ++Index)
	{
		// Bangau pulang ke sarang: satu barisan miring yang memutar jauh di atas sawah.
		const double Turn = -Time * 0.055 + 0.05 * FMath::Abs(Index - 3) + 2.4, Far = 4300.0 + 130.0 * (Index - 3);
		const FVector Spot(700.0 + FMath::Cos(Turn) * Far, 900.0 + FMath::Sin(Turn) * Far, 1650.0 + 60.0 * FMath::Sin(Time * 0.5 + Index));
		const FQuat Way = FRotator(0.0, FMath::RadiansToDegrees(Turn) - 90.0, 0.0).Quaternion() * FQuat(FVector::ForwardVector, FMath::DegreesToRadians(8.0));
		const double Flap = 26.0 * FMath::Sin(Time * 4.2 + Index * 0.9);
		for (const double Side : {1.0, -1.0})
		{
			Places.Add(FTransform(Way * FQuat(FVector::ForwardVector, FMath::DegreesToRadians(Side * Flap)), Spot, FVector(2.3, 2.3 * Side, 2.3)));
		}
	}
	Put(Heron, Places);
}
