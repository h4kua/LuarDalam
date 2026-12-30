#include "RdtPlace.h"
#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "RdtSound.h"

const FVector ARdtPlace::TreeOff(20500.0, 8200.0, -294.0);
const FVector ARdtPlace::MillOff(-1500.0, 15000.0, -5154.0);
const FVector ARdtPlace::HallOff(-19000.0, 12500.0, -3094.0);
const FLinearColor ARdtPlace::Candle(1.0f, 0.58f, 0.22f);
const FLinearColor ARdtPlace::White(0.85f, 0.92f, 1.0f);

ARdtPlace::ARdtPlace()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostPhysics;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	RootComponent->SetMobility(EComponentMobility::Static);
	Tags.Add(TEXT("Luar"));
}

void ARdtPlace::Leave()
{
	SetActorHiddenInGame(true);
	SetActorEnableCollision(false);
	SetActorTickEnabled(false);
	TInlineComponentArray<UPointLightComponent*> Lamps(this);
	for (UPointLightComponent* Lamp : Lamps)
	{
		Lamp->SetVisibility(false);
	}
}

UStaticMeshComponent* ARdtPlace::Put(const TCHAR* Mesh, const FTransform& Spot, bool bMoves)
{
	UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(this);
	Part->SetMobility(bMoves ? EComponentMobility::Movable : EComponentMobility::Static);
	Part->SetStaticMesh(RdtAsset::Mesh(Mesh));
	Part->SetCollisionProfileName(TEXT("NoCollision"));
	Part->SetupAttachment(RootComponent);
	Part->SetAbsolute(true, true, true);
	Part->SetRelativeTransform(Spot);
	Part->RegisterComponent();
	return Part;
}

UStaticMeshComponent* ARdtPlace::Soft(const FLinearColor& Color)
{
	UStaticMeshComponent* Part = Put(TEXT("SM_SinarAlas"), FTransform(Origin), true);
	Part->SetCastShadow(false);
	Part->CreateDynamicMaterialInstance(0)->SetVectorParameterValue(TEXT("Warna"), Color);
	return Part;
}

UInstancedStaticMeshComponent* ARdtPlace::PutMany(const TCHAR* Mesh, const TArray<FTransform>& Spots, bool bShadow)
{
	UInstancedStaticMeshComponent* Part = NewObject<UInstancedStaticMeshComponent>(this);
	Part->SetMobility(EComponentMobility::Static);
	Part->SetStaticMesh(RdtAsset::Mesh(Mesh));
	Part->SetCollisionProfileName(TEXT("NoCollision"));
	Part->SetCastShadow(bShadow);
	Part->ComponentTags.Add(TEXT("Jendela"));
	Part->SetupAttachment(RootComponent);
	Part->SetAbsolute(true, true, true);
	Part->SetRelativeLocation(Origin);
	Part->RegisterComponent();
	TArray<FTransform> Near = Spots;
	for (FTransform& Spot : Near)
	{
		Spot.AddToTranslation(-Origin);
	}
	Part->AddInstances(Near, false);
	return Part;
}

UBoxComponent* ARdtPlace::Wall(const FVector& Center, const FVector& Half, const FRotator& Turn, bool bSolid)
{
	UBoxComponent* Box = NewObject<UBoxComponent>(this);
	Box->SetMobility(EComponentMobility::Static);
	Box->SetBoxExtent(Half);
	Box->SetupAttachment(RootComponent);
	Box->SetAbsolute(true, true, true);
	Box->SetRelativeLocationAndRotation(Origin + Center, Turn);
	Box->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	if (!bSolid)
	{
		Box->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
		Box->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
	}
	Box->RegisterComponent();
	return Box;
}

UPointLightComponent* ARdtPlace::Glow(const FVector& Spot, const FLinearColor& Color, float Power, float Reach)
{
	UPointLightComponent* Lamp = NewObject<UPointLightComponent>(this);
	Lamp->SetMobility(EComponentMobility::Movable);
	Lamp->SetupAttachment(RootComponent);
	Lamp->SetAbsolute(true, true, true);
	Lamp->SetRelativeLocation(Spot);
	Lamp->SetCastShadows(false);
	Lamp->bUseInverseSquaredFalloff = false;
	Lamp->LightFalloffExponent = 2.2f;
	Lamp->SetLightColor(Color);
	Lamp->SetIntensity(Power);
	Lamp->SetAttenuationRadius(Reach);
	Lamp->RegisterComponent();
	return Lamp;
}

void ARdtPlace::Hamlet(const FVector& Top, double Facing, int32 Homes, int32 Seed, bool bMast)
{
	const FRandomStream Dice(Seed);
	constexpr double Hill = 1.4;
	const FRotator Turn(0.0, Facing, 0.0);
	Put(TEXT("SM_BukitPohon"), FTransform(FRotator(0.0, Facing + 70.0, 0.0), Top, FVector(Hill, Hill, 0.62)));
	Put(TEXT("SM_BukitPohon"), FTransform(FRotator(0.0, Facing + 200.0, 0.0), Top + Turn.RotateVector(FVector(-5200.0, 7400.0, -700.0)), FVector(1.5, 1.5, 0.5)));
	Put(TEXT("SM_BukitPohon"), FTransform(FRotator(0.0, Facing + 310.0, 0.0), Top + Turn.RotateVector(FVector(-4200.0, -7800.0, -1100.0)), FVector(1.6, 1.6, 0.5)));
	const TCHAR* const Kinds[] = {TEXT("SM_RumahWargaA"), TEXT("SM_RumahWargaB"), TEXT("SM_RumahWargaC")};
	TArray<FTransform> Woods[2], Lamps;
	for (int32 Index = 0; Index < Homes; ++Index)
	{
		// Berderet melengkung di lereng yang menghadap ke halaman.
		const double Row = Index % 2, Side = (Index - 0.5 * (Homes - 1)) * 700.0 + Dice.FRandRange(-120.0, 120.0), Out = 900.0 + Row * 760.0 - FMath::Abs(Side) * 0.18;
		const double Far = FVector2D(Out, Side).Size() / Hill;
		const FVector Spot = Top + Turn.RotateVector(FVector(Out, Side, -0.62 * 150.0 * FMath::Square(Far / 1200.0) - 20.0));
		Put(Kinds[(Index + Seed) % 3], FTransform(FRotator(0.0, Facing - 90.0 + Dice.FRandRange(-26.0, 26.0), 0.0), Spot, FVector(1.8)));
		Lamps.Add(FTransform(FRotator::ZeroRotator, Spot + Turn.RotateVector(FVector(520.0, 170.0, 330.0)), FVector(4.4)));
		for (int32 Tree = 0; Tree < 4; ++Tree)
		{
			Woods[Tree % 2].Add(FTransform(FRotator(0.0, Dice.FRandRange(0.0, 360.0), 0.0), Spot + Turn.RotateVector(FVector(Dice.FRandRange(-900.0, -350.0), Dice.FRandRange(-420.0, 420.0), -40.0)), FVector(Dice.FRandRange(1.2, 2.0))));
		}
	}
	// Jalan turunnya ditandai lampu-lampu kecil.
	for (int32 Index = 0; Index < 9; ++Index)
	{
		const double Out = 2100.0 + Index * 330.0, Far = Out / Hill;
		Lamps.Add(FTransform(FRotator::ZeroRotator, Top + Turn.RotateVector(FVector(Out, 700.0 * FMath::Sin(Index * 0.7), -0.62 * (420.0 + 1.45 * (Far - 1800.0)) * FMath::Clamp(Far / 1800.0, 0.6, 1.0) + 210.0)), FVector(3.4)));
	}
	PutMany(TEXT("SM_Lampion"), Lamps, false);
	PutMany(TEXT("SM_Pohon_A"), Woods[0], false);
	PutMany(TEXT("SM_Pohon_B"), Woods[1], false);
	Glow(Top + Turn.RotateVector(FVector(1900.0, 0.0, 620.0)), Candle, 26.0f, 3200.0f);
	if (bMast)
	{
		const FVector Foot = Top + Turn.RotateVector(FVector(-600.0, -900.0, -60.0));
		Put(TEXT("SM_TiangListrik"), FTransform(Turn, Foot, FVector(4.0, 4.0, 5.5)));
		UStaticMeshComponent* Red = Soft(FLinearColor(5.0f, 0.35f, 0.2f));
		Red->SetWorldTransform(FTransform(FQuat::FindBetweenNormals(FVector::UpVector, Turn.Vector()), Foot + FVector(0.0, 0.0, 3000.0), FVector(2.2)));
		Beacons.Add(Red);
	}
}

void ARdtPlace::FarLights(const FVector& Yard, bool bMill)
{
	// Dua arah yang dulu cuma langit dan gelap: dusun nelayan di timur, dusun kecil di balik tebing barat.
	// Yang timur harus di belakang kincir dan lebih jauh darinya, karena lampu kincir itu jawaban teka-teki di loteng.
	Hamlet(Yard + FVector(4200.0, 27500.0, -2300.0), -99.0, 9, 5, true);
	Hamlet(Yard + FVector(-5200.0, -15800.0, -700.0), 82.0, 6, 11, false);

	// Pohon baikan di seberang jurang, dengan tujuh lampion.
	const FVector Tree = Yard + TreeOff, Mill = Yard + MillOff, Hall = Yard + HallOff;
	Put(TEXT("SM_BukitPohon"), FTransform(Tree));
	Put(TEXT("SM_PohonLampion"), FTransform(FRotator(0.0, 25.0, 0.0), Tree - FVector(0.0, 0.0, 30.0), FVector(2.6)));
	TArray<FTransform> Lanterns;
	const FVector Toward = (Yard - Tree).GetSafeNormal2D(), Across = FVector::UpVector ^ Toward;
	for (int32 Index = 0; Index < 7; ++Index)
	{
		const double Side = (Index - 3) * 300.0;
		Lanterns.Add(FTransform(FRotator::ZeroRotator, Tree + Toward * (1150.0 - FMath::Abs(Side) * 0.35) + Across * Side + FVector(0.0, 0.0, 1500.0 + 90.0 * (Index % 3)), FVector(5.5)));
	}
	PutMany(TEXT("SM_Lampion"), Lanterns, false);
	Glow(Tree + Toward * 1500.0 + FVector(0.0, 0.0, 1500.0), Candle, 22.0f, 3600.0f);

	// Kincir di lembah dengan satu lampu putih, dan balai kampung yang layarnya berkedip.
	if (bMill)
	{
		Wheel = Put(TEXT("SM_Kincir"), FTransform(FRotator(0.0, 30.0, 0.0), Mill + FVector(0.0, 0.0, 500.0), FVector(9.0)));
		Put(TEXT("SM_LampuKincir"), FTransform(FRotator::ZeroRotator, Mill + FVector(260.0, -320.0, 760.0)));
		Glow(Mill + FVector(260.0, -420.0, 760.0), White, 14.0f, 1900.0f);
	}
	const TCHAR* const Homes[] = {TEXT("SM_RumahWargaA"), TEXT("SM_RumahWargaB"), TEXT("SM_RumahWargaC")};
	const FVector HomeSpots[] = {FVector(0.0, 0.0, 0.0), FVector(1500.0, 700.0, 120.0), FVector(-1700.0, 500.0, 60.0), FVector(3200.0, 1700.0, 380.0), FVector(-3300.0, 1500.0, 240.0)};
	Put(TEXT("SM_BukitPohon"), FTransform(FRotator(0.0, 140.0, 0.0), Hall + FVector(0.0, 1800.0, -40.0), FVector(1.5, 1.5, 0.5)));
	for (int32 Index = 0; Index < 5; ++Index)
	{
		Put(Homes[Index % 3], FTransform(FRotator(0.0, 250.0 + 20.0 * Index, 0.0), Hall + HomeSpots[Index], FVector(1.5)));
		Glow(Hall + HomeSpots[Index] + FVector(150.0, -650.0, 260.0), Candle, 6.0f, 900.0f);
	}
	const FVector Facing = (Yard - Hall).GetSafeNormal2D();
	Screen = Put(TEXT("SM_LayarTancap"), FTransform(Facing.Rotation(), Hall + Facing * 1100.0 + FVector(0.0, 0.0, 60.0), FVector(1.5)), true);
	Flicker = Glow(Hall + Facing * 1400.0 + FVector(0.0, 0.0, 500.0), White, 20.0f, 1800.0f);
	RoadHome = Yard;
	for (int32 Car = 0; Car < 2; ++Car)
	{
		CarGlow.Add(Glow(Yard, Car ? White : Candle, 16.0f, 900.0f));
		CarLamps.Add(Soft(FLinearColor(2.4f, 2.0f, 1.3f)));
		CarLamps.Add(Soft(FLinearColor(2.4f, 2.0f, 1.3f)));
	}
	for (const double Turn : {10.0, 130.0, 250.0})
	{
		Put(TEXT("SM_Pegunungan"), FTransform(FRotator(0.0, Turn, 0.0), Yard - FVector(0.0, 0.0, 4594.0) + FRotator(0.0, Turn + 40.0, 0.0).RotateVector(FVector(0.0, 62000.0, -2600.0))));
	}
}

void ARdtPlace::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	for (UStaticMeshComponent* Red : Beacons)
	{
		Red->SetVisibility(FMath::Fmod(GetWorld()->GetTimeSeconds(), 2.6) < 1.3);
	}
	if (Flicker)
	{
		// Layar tancapnya berkedip seperti film yang belum dimatikan.
		const double Time = GetWorld()->GetTimeSeconds();
		const bool bLit = FMath::Fmod(Time, 1.7) > 0.28 && FMath::Fmod(Time + 0.4, 2.9) > 0.16;
		Flicker->SetIntensity(bLit ? 14.0f + 10.0f * float(FMath::Abs(FMath::PerlinNoise1D(Time * 7.0))) * 2.0f : 1.0f);
		Screen->SetVisibility(bLit);
	}
	const FVector Foot(12000.0, 9000.0, -2500.0), Peak(19000.0, 8000.0, -600.0);
	for (int32 Car = 0; Car < CarGlow.Num(); ++Car)
	{
		const double Way = 0.5 - 0.5 * FMath::Cos(GetWorld()->GetTimeSeconds() * 0.055 + Car * 2.2);
		const FVector Here = RoadHome + FMath::Lerp(Foot, Peak, Way) + FVector(0.0, 700.0 * FMath::Sin(Way * 17.0), 0.0);
		CarGlow[Car]->SetWorldLocation(Here);
		const FVector Toward = (RoadHome - Here).GetSafeNormal(), Across = (FVector::UpVector ^ Toward).GetSafeNormal();
		for (int32 Side = 0; Side < 2; ++Side)
		{
			CarLamps[Car * 2 + Side]->SetWorldTransform(FTransform(FQuat::FindBetweenNormals(FVector::UpVector, Toward), Here + Toward * 60.0 + Across * (Side ? 75.0 : -75.0), FVector(0.9)));
		}
	}
}
