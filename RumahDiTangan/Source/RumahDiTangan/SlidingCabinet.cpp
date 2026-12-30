#include "SlidingCabinet.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HouseStateSubsystem.h"
#include "RdtCharacters.h"

const FVector ASlidingCabinet::HalfSize(145.0, 60.0, 45.0);

ASlidingCabinet::ASlidingCabinet()
{
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));

	Body = CreateDefaultSubobject<UBoxComponent>(TEXT("Body"));
	Body->SetupAttachment(RootComponent);
	Body->SetBoxExtent(HalfSize);
	Body->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	Body->SetRelativeLocation(FVector(FSlideSim().StartX, 0.0, HalfSize.Z));

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Body);
	Mesh->SetRelativeLocation(FVector(0.0, 0.0, -HalfSize.Z));
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	Beams = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Beams"));
	Beams->SetupAttachment(RootComponent);
	Beams->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ASlidingCabinet::BeginPlay()
{
	Super::BeginPlay();
	Sim.Reset();
	GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Cabinet = this;
}

void ASlidingCabinet::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	Sim.Advance(GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Tilt, DeltaTime);

	const FVector Center = GetBaseLocation() + FVector(0.0, 0.0, HalfSize.Z);
	if (Sim.Phase == ESlidePhase::Sliding && Sim.V != 0.0)
	{
		PushKirana(Center);
	}
	Body->SetRelativeLocation(Center);
	Beams->SetVisibility(Sim.Phase == ESlidePhase::Sliding);
}

void ASlidingCabinet::PushKirana(const FVector& Center) const
{
	AKiranaCharacter* Kirana = GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Kirana.Get();
	if (!Kirana)
	{
		return;
	}

	const double Radius = Kirana->GetCapsuleComponent()->GetScaledCapsuleRadius();
	const double HalfHeight = Kirana->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	FVector Local = Kirana->GetActorLocation() - GetActorLocation();
	const FVector Offset = Local - Center;

	const bool bInPath = FMath::Abs(Offset.X) < HalfSize.X + Radius && FMath::Abs(Offset.Y) < HalfSize.Y + Radius - 2.0;
	const bool bStandingOnTop = Offset.Z - HalfHeight > HalfSize.Z - 15.0;
	const bool bBelow = Offset.Z + HalfHeight < -HalfSize.Z;
	if (!bInPath || bStandingOnTop || bBelow)
	{
		return;
	}

	Local.X = Center.X + FMath::Sign(Offset.X) * (HalfSize.X + Radius + 1.0);
	constexpr double WallX = 600.0;
	if (FMath::Abs(Local.X) > WallX - Radius)
	{
		// Terjepit di dinding: naikkan ke atas bufet supaya tidak pernah tersangkut.
		Local.X = FMath::Sign(Local.X) * (WallX - Radius - 5.0);
		Local.Z = Center.Z + HalfSize.Z + HalfHeight + 3.0;
		Kirana->GetCharacterMovement()->StopMovementImmediately();
	}
	Kirana->SetActorLocation(GetActorLocation() + Local);
}

void ASlidingCabinet::Bridge()
{
	Sim.Reset();
	Sim.X = Sim.GapCenterX;
	Sim.Drop = Sim.DropDepth;
	Sim.Phase = ESlidePhase::Bridged;
}

void ASlidingCabinet::Stow()
{
	Sim.Reset();
	Sim.Phase = ESlidePhase::Bridged;
}
