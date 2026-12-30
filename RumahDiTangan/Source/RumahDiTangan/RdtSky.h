#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RdtSoup.h"
#include "RdtSky.generated.h"

class UHouseStateSubsystem;
class UInstancedStaticMeshComponent;

/** Yang terlihat di udara selama Balon: asap dapur dan jerami, daun yang terangkat, burung yang menumpang angin naik, barisan bangau, dan sisa awan hujan. Aturannya di FBalloonSim. */
UCLASS()
class RUMAHDITANGAN_API ARdtSky : public AActor
{
	GENERATED_BODY()

public:
	ARdtSky();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

private:
	enum EPart : uint8 { Puffs, Leaves, Wings, WingBodies, Fluff, Herons, HeronBodies, Clouds, Fires, Straws, Stoves, KitesA, KitesB, Strings, PartCount };

	UPROPERTY(Transient)
	TObjectPtr<UInstancedStaticMeshComponent> Parts[PartCount];

	double Time = 0.0;
	bool bShown = false;

	void Put(EPart Part, const TArray<FTransform>& Places);
	void AddLift(const FBalloonSim& Sky, const FBalloonSim::FRing& Ring, double Fade, TArray<FTransform>* Lists);
};
