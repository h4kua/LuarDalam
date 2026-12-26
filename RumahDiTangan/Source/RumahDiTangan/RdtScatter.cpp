#include "RdtScatter.h"
#include "Components/InstancedStaticMeshComponent.h"

ARdtScatter::ARdtScatter()
{
	Parts = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Parts"));
	Parts->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Parts->SetMobility(EComponentMobility::Static);
	SetRootComponent(Parts);
}
