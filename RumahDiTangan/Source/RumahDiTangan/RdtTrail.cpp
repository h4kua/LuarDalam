// Jalan setapak penyambung: tanah, pemandangan tiap tujuan, dan cahaya dari jendela rumahnya.
#include "RdtTrail.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "HouseCarried.h"
#include "HouseStateSubsystem.h"
#include "OutsideView.h"
#include "RdtCharacters.h"
#include "RdtConfluenceRules.h"

namespace
{
	const FLinearColor Candle(1.0f, 0.72f, 0.40f);
	FVector ZeroOf(ETrail Kind) { return UHouseStateSubsystem::TrailOrigin + FVector(0.0, 60000.0 * int32(Kind), 0.0); }
	/** Lereng di kiri dan lembah di kanan, sama dengan setapak() tanpa gelombang kecilnya. */
	double SlopeAt(double Off)
	{
		const double Left = FMath::Max(0.0, -Off - 330.0), Right = FMath::Max(0.0, Off - 330.0);
		return 1100.0 * (1.0 - FMath::Exp(-Left / 1500.0)) - 1300.0 * (1.0 - FMath::Exp(-FMath::Pow(Right / 1500.0, 1.3)));
	}
}

ARdtTrail* ARdtTrail::Find(const UWorld* World, ETrail Kind)
{
	for (ARdtTrail* Found : TActorRange<ARdtTrail>(World))
	{
		if (Found->Way == Kind)
		{
			return Found;
		}
	}
	return nullptr;
}

ARdtTrail* ARdtTrail::Build(UWorld* World, ETrail Kind)
{
	if (ARdtTrail* Found = Find(World, Kind))
	{
		return Found;
	}
	ARdtTrail* Made = World->SpawnActorDeferred<ARdtTrail>(ARdtTrail::StaticClass(), FTransform::Identity);
	Made->Way = Kind;
	Made->Origin = ZeroOf(Kind);
	Made->FinishSpawning(FTransform::Identity);
	AOutsideView::Join(*Made);
	return Made;
}

FVector ARdtTrail::Path(double X)
{
	const double Held = FMath::Clamp(X, -300.0, 3900.0);
	return FVector(X, 170.0 * FMath::Sin(Held * UE_DOUBLE_TWO_PI / 3600.0), -0.06 * Held);
}

FVector ARdtTrail::At(ETrail Kind, const FVector& Spot) { return ZeroOf(Kind) + Spot; }

FTransform ARdtTrail::Side(double X, double Off, double Yaw, double Size, double Raise) const
{
	return FTransform(FRotator(0.0, Yaw, 0.0), Origin + Path(X) + FVector(0.0, Off, SlopeAt(Off) + Raise), FVector(Size));
}

void ARdtTrail::BeginPlay()
{
	Super::BeginPlay();
	const FTransform Here(Origin);
	Put(TEXT("SM_TanahSetapak"), Here)->SetCollisionProfileName(TEXT("BlockAll"));
	Put(TEXT("SM_AirSungaiSetapak"), Here)->SetCastShadow(false);
	// Lerengnya terlalu curam untuk ditempuh. Batasnya mengikuti lengkung jalannya.
	for (double X = -200.0; X < 3900.0; X += 300.0)
	{
		const FVector Mid = (Path(X) + Path(X + 300.0)) * 0.5;
		const double Yaw = (Path(X + 300.0) - Path(X)).Rotation().Yaw;
		for (const double Off : {-345.0, 335.0})
		{
			Wall(Mid + FVector(0.0, Off, 260.0), FVector(170.0, 20.0, 330.0), FRotator(0.0, Yaw, 0.0));
		}
	}
	Wall(Path(-60.0) + FVector(0.0, 0.0, 260.0), FVector(20.0, 380.0, 330.0));
	Wall(Path(3860.0) + FVector(0.0, 0.0, 260.0), FVector(20.0, 380.0, 330.0));
	FarLights(Origin + FVector(1800.0, 0.0, 400.0), false);
	Dress();
	Fill = Glow(Origin, FLinearColor(1.0f, 0.76f, 0.52f), 2.6f, 620.0f);
	Beam = NewObject<USpotLightComponent>(this);
	Beam->SetMobility(EComponentMobility::Movable);
	Beam->SetupAttachment(RootComponent);
	Beam->SetAbsolute(true, true, true);
	Beam->SetCastShadows(false);
	Beam->bUseInverseSquaredFalloff = false;
	Beam->LightFalloffExponent = 1.6f;
	Beam->SetLightColor(Candle);
	Beam->SetIntensity(9.0f);
	Beam->SetAttenuationRadius(1900.0f);
	Beam->SetInnerConeAngle(16.0f);
	Beam->SetOuterConeAngle(44.0f);
	Beam->RegisterComponent();
}

void ARdtTrail::Dress()
{
	const FRandomStream Dice(300 + int32(Way));
	TArray<FTransform> Trees[2], Bushes[2], Grass[2], Flowers;
	for (int32 Index = 0; Index < 90; ++Index)
	{
		const double X = Dice.FRandRange(-900.0, 5200.0), Off = Index % 3 ? -Dice.FRandRange(470.0, 2800.0) : Dice.FRandRange(620.0, 2600.0);
		Trees[Index % 2].Add(Side(X, Off, Dice.FRandRange(0.0, 360.0), Dice.FRandRange(0.8, 1.5), -40.0));
	}
	for (int32 Index = 0; Index < 80; ++Index)
	{
		const double X = Dice.FRandRange(-400.0, 4300.0), Off = (Index % 2 ? 1.0 : -1.0) * Dice.FRandRange(230.0, 760.0);
		if (FMath::Abs(X - Creek) > 190.0)
		{
			Bushes[Index / 2 % 2].Add(Side(X, Off, Dice.FRandRange(0.0, 360.0), Dice.FRandRange(0.6, 1.15), -12.0));
		}
	}
	for (int32 Index = 0; Index < 1500; ++Index)
	{
		const double X = Dice.FRandRange(-300.0, 4000.0), Off = (Index % 2 ? 1.0 : -1.0) * (112.0 + 640.0 * FMath::Square(Dice.FRand()));
		if (FMath::Abs(X - Creek) > 140.0)
		{
			(Index % 12 ? Grass[Index % 2] : Flowers).Add(Side(X, Off, Dice.FRandRange(0.0, 360.0), Dice.FRandRange(0.8, 1.35), -2.0));
		}
	}
	const TCHAR* const TreeNames[] = {TEXT("SM_Pohon_A"), TEXT("SM_Pohon_B")};
	const TCHAR* const BushNames[] = {TEXT("SM_Semak_A"), TEXT("SM_Semak_B")};
	const TCHAR* const GrassNames[] = {TEXT("SM_Rumput_A"), TEXT("SM_Rumput_B")};
	for (int32 Kind = 0; Kind < 2; ++Kind)
	{
		PutMany(TreeNames[Kind], Trees[Kind]);
		PutMany(BushNames[Kind], Bushes[Kind], false);
		PutMany(GrassNames[Kind], Grass[Kind], false)->SetCullDistances(2200, 3000);
	}
	PutMany(TEXT("SM_Bunga_A"), Flowers, false)->SetCullDistances(2200, 3000);

	const auto Lamp = [this](double X, double Off)
	{
		Put(TEXT("SM_TiangLampion"), Side(X, Off));
		Glow(Side(X, Off).GetLocation() + FVector(0.0, 0.0, 210.0), Candle, 9.0f, 620.0f);
	};
	if (Way == ETrail::Banyan)
	{
		// Di belakang jerami tempat mereka mendarat, di depan beringin yang makin besar.
		Put(TEXT("SM_Jerami"), Side(-20.0, -150.0, 20.0, 1.25));
		Put(TEXT("SM_Beringin"), FTransform(FRotator::ZeroRotator, Origin + Path(4350.0) - FVector(0.0, -520.0, RdtConfluence::RootTop + 60.0)));
		Glow(Origin + Path(3900.0) + FVector(0.0, 0.0, 330.0), FLinearColor(0.75f, 0.85f, 1.0f), 10.0f, 1300.0f);
		Put(TEXT("SM_Orangan"), Side(980.0, 245.0, 150.0, 1.1));
		Put(TEXT("SM_SawahA"), Side(1000.0, 900.0, 0.0, 1.0, 30.0));
		Put(TEXT("SM_Gerobak"), Side(2160.0, -235.0, 24.0));
	}
	else if (Way == ETrail::Village)
	{
		Put(TEXT("SM_Gapura"), Side(3650.0, 0.0));
		for (const double X : {700.0, 2150.0, 3100.0})
		{
			Lamp(X, X < 1000.0 || X > 3000.0 ? -170.0 : 175.0);
		}
		Put(TEXT("SM_SawahB"), Side(900.0, 900.0, 0.0, 1.0, 30.0));
		Put(TEXT("SM_SawahC"), Side(2400.0, 950.0, 0.0, 1.0, 30.0));
		Put(TEXT("SM_Orangan"), Side(2300.0, 250.0, 200.0, 1.1));
		Put(TEXT("SM_Sepeda"), Side(3230.0, -215.0, 70.0));
		Put(TEXT("SM_RumahWargaA"), Side(4300.0, -640.0, 60.0, 1.0, -30.0));
		Put(TEXT("SM_RumahWargaC"), Side(4550.0, 520.0, 110.0, 1.0, 20.0));
		Glow(Side(4250.0, -300.0).GetLocation() + FVector(0.0, 0.0, 260.0), Candle, 14.0f, 1500.0f);
		for (const double X : {3350.0, 3480.0})
		{
			Put(TEXT("SM_Umbul"), Side(X, X < 3400.0 ? 190.0 : -200.0));
		}
	}
	else
	{
		// Angkotnya masih kelihatan di belakang, pintu pagar halaman di depan.
		Put(TEXT("SM_Angkot"), Side(-260.0, 0.0, 200.0));
		Put(TEXT("SM_WargaB"), Side(-30.0, 165.0, -20.0));
		Put(TEXT("SM_PagarPintu"), Side(3650.0, 0.0));
		for (int32 Index = 1; Index < 5; ++Index)
		{
			for (const double Flank : {-1.0, 1.0})
			{
				Put(TEXT("SM_Pagar"), Side(3650.0, Flank * (60.0 + 190.0 * Index), 90.0));
			}
		}
		Put(TEXT("SM_PohonJeruk"), Side(4050.0, -260.0, 0.0, 1.0, -8.0));
		Put(TEXT("SM_Kandang"), Side(4150.0, 260.0, 200.0));
		Put(TEXT("SM_Jemuran"), Side(4400.0, -40.0, 90.0));
		Put(TEXT("SM_Orangan"), Side(1150.0, 245.0, 160.0, 1.1));
		Put(TEXT("SM_SawahA"), Side(1200.0, 900.0, 0.0, 1.0, 30.0));
		Put(TEXT("SM_SawahC"), Side(2500.0, 950.0, 0.0, 1.0, 30.0));
	}
}

void ARdtTrail::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const bool bLit = House->bTrail && Way != ETrail::Home && House->Damar.IsValid() && House->House.IsValid() && !IsHidden();
	Fill->SetVisibility(bLit);
	Beam->SetVisibility(bLit);
	if (bLit)
	{
		// Jendela depan rumahnya menerangi jalan yang dituju.
		const FVector Ahead = House->Damar->GetActorForwardVector();
		Fill->SetWorldLocation(House->Damar->GetActorLocation() - Ahead * 130.0 + FVector(0.0, 0.0, 190.0));
		Beam->SetWorldLocationAndRotation(House->House->GetActorLocation() + Ahead * 45.0 + FVector(0.0, 0.0, 14.0), (Ahead - FVector(0.0, 0.0, 0.16)).Rotation());
	}
}
