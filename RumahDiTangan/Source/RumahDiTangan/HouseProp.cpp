#include "HouseProp.h"
#include "Components/StaticMeshComponent.h"
#include "HouseStateSubsystem.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "RdtCharacters.h"
#include "RdtSound.h"
#include "RdtTilt.h"

namespace
{
	float GetFriction(EHouseWeight Weight)
	{
		switch (Weight)
		{
		case EHouseWeight::Ringan: return 0.14f;
		case EHouseWeight::Sedang: return 0.32f;
		default: return 0.53f;
		}
	}

	/** Kelentingan menurut bahannya: buah dan gulungan benang memantul, keramik hampir tidak. */
	float GetBounce(const FString& Noise)
	{
		return Noise == TEXT("bentur_lunak") ? 0.48f : Noise == TEXT("bentur_logam") ? 0.28f : Noise == TEXT("bentur_keramik") ? 0.12f : 0.2f;
	}

	/** Guncangan rumah sekecil ini hanya menggetarkan lampu. Yang lebih besar melontarkan mainan. */
	constexpr double JoltLeast = 1.4;
	/** Benda sebesar rumah jatuh lebih cepat supaya tidak melayang, tetapi tetap terasa berat. */
	constexpr double GiantFall = 3.0;
}

UHouseGravityComponent::UHouseGravityComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PrePhysics;
}

UHouseGravityComponent::EPlace UHouseGravityComponent::GetPlace(const FVector& Spot)
{
	auto Near = [&Spot](const FVector& Origin, double Reach) { return FVector::Dist(Spot, Origin) < Reach; };
	return Near(UHouseStateSubsystem::InteriorOrigin, 2500.0) ? EPlace::Room
		: Near(UHouseStateSubsystem::GiantOrigin, 12000.0) ? EPlace::Giant
		: Near(UHouseStateSubsystem::AtticOrigin, 4000.0) || Near(UHouseStateSubsystem::CellarOrigin, 4000.0) ? EPlace::Upstairs : EPlace::Yard;
}

void UHouseGravityComponent::BeginPlay()
{
	Super::BeginPlay();
	Home = GetOwner()->GetActorLocation();
	Place = GetPlace(Home);
	if (const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>())
	{
		SeenJolt = House->Jolt;
	}

	Body = Cast<UPrimitiveComponent>(GetOwner()->GetRootComponent());
	if (!Body)
	{
		return;
	}

	const UStaticMeshComponent* Shape = Cast<UStaticMeshComponent>(Body);
	const FString Name = Shape && Shape->GetStaticMesh() ? Shape->GetStaticMesh()->GetName() : FString();
	Noise = Name.Contains(TEXT("Toples")) || Name.Contains(TEXT("Cangkir")) ? TEXT("bentur_keramik")
		: Name.Contains(TEXT("Apel")) || Name.Contains(TEXT("Benang")) || Name.Contains(TEXT("Beruang")) ? TEXT("bentur_lunak")
		: Name.Contains(TEXT("Mobil")) ? TEXT("bentur_logam") : TEXT("bentur_kayu");

	UPhysicalMaterial* Surface = NewObject<UPhysicalMaterial>(this);
	Surface->Friction = Surface->StaticFriction = GetFriction(Weight);
	Surface->bOverrideFrictionCombineMode = true;
	Surface->FrictionCombineMode = EFrictionCombineMode::Min;
	Surface->Restitution = GetBounce(Noise);

	Body->SetPhysMaterialOverride(Surface);
	Body->SetEnableGravity(false);
	Body->SetSimulatePhysics(true);
	if (Weight == EHouseWeight::Ringan && Place != EPlace::Giant)
	{
		// Mainan yang bisa diinjak menjadi papan luncur ke dalam lubang, jadi Kirana menembusnya dan hanya menendang.
		Body->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	}
	else
	{
		Body->SetWalkableSlopeOverride(FWalkableSlopeOverride(WalkableSlope_Unwalkable, 0.0f));
	}
}

void UHouseGravityComponent::Kick(const ACharacter& Person)
{
	const FBoxSphereBounds& Bounds = Body->Bounds;
	const FVector Away = Bounds.Origin - Person.GetNavAgentLocation();
	const double Distance = Away.Size2D();
	if (Away.Z < -Bounds.BoxExtent.Z || Away.Z - Bounds.BoxExtent.Z > 180.0 || Distance > 30.0 + Bounds.SphereRadius * 0.7)
	{
		return;
	}
	const FVector Out = Distance > 1.0 ? Away.GetSafeNormal2D() : Person.GetActorForwardVector();
	const double Wanted = 40.0 + 1.25 * FMath::Max(0.0, Person.GetVelocity() | Out);
	const double Missing = Wanted - (Body->GetPhysicsLinearVelocity() | Out);
	if (Missing > 0.0)
	{
		Body->AddImpulse((Out + FVector(0.0, 0.0, 0.2)) * Missing, NAME_None, true);
	}
}

void UHouseGravityComponent::Knock()
{
	// Kecepatan yang berubah mendadak berarti baru menabrak sesuatu.
	const FVector Velocity = Body->GetPhysicsLinearVelocity();
	const double Hit = (Velocity - LastVelocity).Size();
	LastVelocity = Velocity;
	const double Now = GetWorld()->GetTimeSeconds();
	if (Hit > 70.0 && Now > 1.0 && Now - LastKnock > 0.16)
	{
		LastKnock = Now;
		RdtAsset::Vary(this, Noise, 3, FMath::Clamp(float(Hit) / 420.0f, 0.12f, 0.7f), 0.05f, Weight == EHouseWeight::Ringan ? 1.0f : 0.72f);
	}
}

void UHouseGravityComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	if (!Body || !House)
	{
		return;
	}

	if (GetOwner()->GetActorLocation().Z < Home.Z - 500.0 * (Place == EPlace::Giant ? 10.0 : 1.0) && Place != EPlace::Room)
	{
		// Tercebur atau terlempar keluar: kembali ke tempatnya semula, bukan hilang.
		GetOwner()->SetActorLocation(Home + FVector(0.0, 0.0, 30.0), false, nullptr, ETeleportType::ResetPhysics);
		Body->SetPhysicsLinearVelocity(FVector::ZeroVector);
		LastVelocity = FVector::ZeroVector;
	}
	if (const FVector Shake = House->Jolt - SeenJolt; Place != EPlace::Yard && Shake.SizeSquared() > 0.0)
	{
		SeenJolt = House->Jolt;
		if (const double Force = Shake.Size(); Force > JoltLeast)
		{
			// Rumahnya dibanting: semua yang ringan terlontar, yang berat hanya bergeser sedikit.
			const double Lightness = Weight == EHouseWeight::Ringan ? 1.0 : Weight == EHouseWeight::Sedang ? 0.35 : 0.0;
			const double Vary = 0.75 + 0.5 * FMath::Frac(FMath::Abs(Home.X * 0.37 + Home.Y * 0.11));
			Body->AddImpulse((Shake.GetSafeNormal2D() * 7.0 + FVector(0.0, 0.0, 17.0)) * FMath::Min(Force, 10.0) * Lightness * Vary * (Place == EPlace::Giant ? 2.6 : 1.0), NAME_None, true);
			if (Lightness > 0.0)
			{
				Body->AddAngularImpulseInDegrees(FMath::VRand() * 28.0 * FMath::Min(Force, 10.0) * Lightness, NAME_None, true);
			}
		}
	}
	if (Place == EPlace::Yard)
	{
		if (Weight == EHouseWeight::Ringan && House->Damar.IsValid())
		{
			Kick(*House->Damar);
		}
		if (Body->IsAnyRigidBodyAwake())
		{
			Knock();
			Body->AddForce(FVector(0.0, 0.0, -RdtTilt::Gravity), NAME_None, true);
		}
		return;
	}
	if (!House->Tilt.Equals(LastTilt, 0.05))
	{
		LastTilt = House->Tilt;
		Body->WakeAllRigidBodies();
	}
	if (Weight == EHouseWeight::Ringan && House->Kirana.IsValid())
	{
		Kick(*House->Kirana);
	}

	// Benda yang tidur tidak diberi gaya, supaya tetap tidur dan hemat.
	const FVector Local = Body->GetComponentLocation() - UHouseStateSubsystem::InteriorOrigin;
	const double Depth = FWaterShape::Surface(House->Water, House->Tilt, Local.X, Local.Y) - Local.Z;
	const bool bAfloat = Place == EPlace::Room && Depth > 0.0 && House->Water.bTapOpen;
	if (bAfloat)
	{
		Body->WakeAllRigidBodies();
	}
	if (Body->IsAnyRigidBodyAwake())
	{
		Knock();
		Body->AddForce(House->GetInteriorGravity() * (Place == EPlace::Giant ? GiantFall : 1.0), NAME_None, true);
		if (bAfloat)
		{
			// Mengapung: dorongan naik sesuai kedalaman, ditahan supaya tidak melompat keluar air.
			const double Lift = RdtTilt::Gravity * FMath::Min(Depth / 14.0, 1.8);
			Body->AddForce(FVector(0.0, 0.0, Lift) - Body->GetPhysicsLinearVelocity() * 2.5, NAME_None, true);
		}
	}
}

AHouseProp::AHouseProp()
{
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetCollisionProfileName(UCollisionProfile::PhysicsActor_ProfileName);
	Mesh->SetMobility(EComponentMobility::Movable);
	Mesh->CanCharacterStepUpOn = ECB_No;
	SetRootComponent(Mesh);

	HouseGravity = CreateDefaultSubobject<UHouseGravityComponent>(TEXT("HouseGravity"));
}
