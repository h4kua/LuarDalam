#include "HangingLamp.h"
#include "RdtMath.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "HouseStateSubsystem.h"
#include "RdtCharacters.h"

AHangingLamp::AHangingLamp()
{
	PrimaryActorTick.bCanEverTick = true;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetMobility(EComponentMobility::Movable);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetCastShadow(false);
	SetRootComponent(Mesh);

	Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("Light"));
	Light->SetupAttachment(Mesh);
	Light->SetRelativeLocation(FVector(0.0, 0.0, -115.0));
	Light->SetLightColor(FLinearColor(1.0f, 0.82f, 0.58f));
	Light->SetAttenuationRadius(1100.0f);
}

void AHangingLamp::BeginPlay()
{
	Super::BeginPlay();
	StartRotation = GetActorQuat();
	Light->SetVisibility(BrightIntensity > 0.0f);
	// Tiap benda berayun dengan irama sendiri.
	Stiffness = 28.0 + 12.0 * FMath::Frac(FMath::Abs(GetActorLocation().X) * 0.0137);
}

void AHangingLamp::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();

	// Pegas teredam menuju arah gravitasi, dihitung dengan rumusnya supaya stabil di fps rendah.
	constexpr double Damping = 2.2;
	const FVector Target = House->GetInteriorGravity().GetSafeNormal();
	SwingSpeed += House->Jolt - SeenJolt;
	SeenJolt = House->Jolt;
	if (const AKiranaCharacter* Kirana = House->Kirana.Get(); Kirana && !bRocks)
	{
		// Tersenggol kepala atau tangan Kirana.
		const FBoxSphereBounds& Bounds = Mesh->Bounds;
		const FVector Away = Bounds.Origin - Kirana->GetActorLocation();
		if (Away.Size2D() < Bounds.BoxExtent.X + 42.0 && FMath::Abs(Away.Z) < Bounds.BoxExtent.Z + 90.0)
		{
			SwingSpeed += Kirana->GetVelocity().GetClampedToMaxSize(500.0) * 0.012 * FMath::Min(1.0f, DeltaTime * 12.0f);
		}
	}
	RdtMath::Spring(Swing, SwingSpeed, Target, Stiffness, Damping, FMath::Min(double(DeltaTime), 0.1));
	if (bRocks)
	{
		const FVector Front = StartRotation.GetAxisY();
		const double Angle = FMath::Clamp(FMath::Atan2(Swing | Front, -Swing.Z) * 0.7, -0.24, 0.24);
		SetActorRotation(FQuat::FindBetweenNormals(FVector::DownVector, FVector::DownVector * FMath::Cos(Angle) + Front * FMath::Sin(Angle)) * StartRotation);
	}
	else
	{
		SetActorRotation(FQuat::FindBetweenVectors(FVector::DownVector, Swing) * StartRotation);
	}

	// Di gua lampunya ditarik mati supaya kelelawarnya tidak bangun. Sisanya cukup untuk melihat perabot yang paling dekat.
	const bool bOut = House->Spring.bInside && House->Spring.IsDark();
	float Goal = bOut ? 0.12f * DimIntensity : House->bLightsOn ? BrightIntensity : DimIntensity;
	if (House->bAngry)
	{
		// Berkedip pelan, di bawah tiga kali per detik, supaya aman untuk mata.
		const float Time = GetWorld()->GetTimeSeconds() + GetActorLocation().X * 0.01f;
		Goal *= 0.55f + 0.45f * FMath::Sin(Time * 2.0f * UE_PI * 1.6f);
		SwingSpeed += FVector(FMath::Sin(Time * 6.0f), FMath::Cos(Time * 4.7f), 0.0) * DeltaTime * 3.0;
	}
	Light->SetIntensity(RdtMath::Ease(Light->Intensity, Goal, DeltaTime, House->Spring.bInside ? 14.0f : 5.0f));
}
