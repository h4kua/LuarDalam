#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HangingLamp.generated.h"

class UPointLightComponent;

/** Benda gantung: lampu, tanaman, dan bumbu. Penunjuk arah gravitasi yang paling mudah dibaca di dalam ruangan. */
UCLASS()
class RUMAHDITANGAN_API AHangingLamp : public AActor
{
	GENERATED_BODY()

public:
	AHangingLamp();

	/** Titik asal model ada di langit-langit, lampunya menggantung ke bawah. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rumah")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rumah")
	TObjectPtr<UPointLightComponent> Light;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rumah")
	float DimIntensity = 1500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rumah")
	float BrightIntensity = 9000.0f;

	/** Kursi goyang: hanya mengayun ke depan dan belakang, dan tidak sampai terguling. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rumah")
	bool bRocks = false;

	virtual void BeginPlay() override;

	virtual void Tick(float DeltaTime) override;

private:
	FVector Swing = FVector::DownVector;
	FVector SeenJolt = FVector::ZeroVector;
	FVector SwingSpeed = FVector::ZeroVector;
	FQuat StartRotation = FQuat::Identity;
	double Stiffness = 28.0;
};
