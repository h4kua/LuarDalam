#pragma once

#include "CoreMinimal.h"
#include "RdtPlace.h"
#include "RdtTrail.generated.h"

class UPointLightComponent;
class USpotLightComponent;

/** Ke mana jalan setapaknya menuju. */
enum class ETrail : uint8
{
	/** Dari tumpukan jerami di ujung talang ke beringin di atas Tempuran. */
	Banyan,
	/** Dari jembatan timbang ke gerbang kampung. */
	Village,
	/** Dari jalan atas yang longsor turun ke pintu pagar halaman sendiri. */
	Home,
};

/** Jalan setapak penyambung antar tempat, supaya pemain berjalan sendiri dan tidak mendadak pindah. Bentuk tanahnya setapak() di Tools/buat_balai.py. */
UCLASS()
class RUMAHDITANGAN_API ARdtTrail : public ARdtPlace
{
	GENERATED_BODY()

public:
	static constexpr double Start = 120.0;
	static constexpr double Creek = 1650.0;
	static constexpr double Trunk = 2650.0;
	static constexpr double End = 3420.0;

	static ARdtTrail* Find(const UWorld* World, ETrail Kind);
	static ARdtTrail* Build(UWorld* World, ETrail Kind);
	/** Titik di tengah jalan, terhadap titik nolnya. */
	static FVector Path(double X);
	static FVector At(ETrail Kind, const FVector& Spot);

	ETrail Way = ETrail::Banyan;

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

private:
	void Dress();
	FTransform Side(double X, double Off, double Yaw = 0.0, double Size = 1.0, double Raise = 0.0) const;

	UPROPERTY(Transient)
	TObjectPtr<UPointLightComponent> Fill;
	UPROPERTY(Transient)
	TObjectPtr<USpotLightComponent> Beam;
};
