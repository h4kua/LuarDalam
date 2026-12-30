// Tangga Air: menggerakkan pintu, permukaan air, rakit, dan tali menurut FBakSim. Kendali Damar dan Kirana di RdtHaul.cpp, ceritanya di RdtStoryBak.cpp.
#include "RdtBak.h"
#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "EngineUtils.h"
#include "HouseCarried.h"
#include "HouseStateSubsystem.h"
#include "OutsideView.h"
#include "RdtCharacters.h"
#include "RdtMath.h"
#include "RdtPuffs.h"
#include "RdtSound.h"
#include "RdtTilt.h"

namespace
{
	const FVector& Zero = UHouseStateSubsystem::BakOrigin;
	/** Tinggi ambang pintu dari dasar bak yang di atasnya, dan naiknya daun pintu kalau terbuka. */
	constexpr double SillDrop = -10.0, Raise = 190.0, Top = 190.0;
	constexpr double Axle = 104.0, Arm = 20.0;
	constexpr double Deck = 17.0;
	/** Rakit dan rumahnya turun sebanyak ini kalau penuh air. */
	constexpr double Draft = 50.0;
	/** Tonggak tempat tali tambatnya diikat, di hulu pintu ompong. */
	const FVector Stake(2085.0, 196.0, 500.0);

	FTransform Spot(double X, double Y, double Z, double Yaw = 0.0, double Size = 1.0)
	{
		return FTransform(FRotator(0.0, Yaw, 0.0), Zero + FVector(X, Y, Z), FVector(Size));
	}

	FTransform Stretch(const FVector& A, const FVector& B, double Thick)
	{
		const FVector Way = B - A;
		return FTransform(FRotationMatrix::MakeFromZ(Way.IsNearlyZero() ? FVector::UpVector : Way).ToQuat(), A, FVector(Thick, Thick, FMath::Max(Way.Size(), 1.0) / 100.0));
	}
}

const FVector ARdtBak::Flap(0.0, -238.0, 0.0);

ARdtBak* ARdtBak::Find(const UWorld* World)
{
	for (ARdtBak* Found : TActorRange<ARdtBak>(World))
	{
		return Found;
	}
	return nullptr;
}

ARdtBak* ARdtBak::Build(UWorld* World)
{
	if (ARdtBak* Found = Find(World))
	{
		return Found;
	}
	ARdtBak* Made = World->SpawnActor<ARdtBak>();
	AOutsideView::Join(*Made);
	return Made;
}

ARdtBak::ARdtBak()
{
	Origin = Zero;
}

FVector ARdtBak::At(double X, double Y, double Z) { return Zero + FVector(X, Y, Z); }

double ARdtBak::Bank(double X)
{
	const int32 Passed = X < FBakSim::GateX(0) - 12.0 ? 0 : X < FBakSim::GateX(1) - 12.0 ? 1 : X < FBakSim::GateX(2) - 12.0 ? 2 : 3;
	return 30.0 + 150.0 * Passed;
}

FVector ARdtBak::GetCrank(int32 Gate)
{
	// Engkol pintu ketiga di tepi seberang, jadi Damar harus menyeberang lewat atas pintu yang baru ditutupnya.
	// Agak ke luar dan ke depan, supaya tiang gawangannya tidak menutupi pemutarnya dari kamera.
	const double X = FBakSim::GateX(Gate) + 130.0;
	return FVector(X, Gate == 2 ? -344.0 : 344.0, Bank(X));
}

FVector ARdtBak::GetStand(int32 Gate)
{
	const FVector Crank = GetCrank(Gate);
	return Crank + FVector(-50.0, Crank.Y > 0.0 ? -61.0 : 61.0, 0.0);
}

int32 ARdtBak::GetCrankNear(const FVector& Feet)
{
	for (int32 Gate = 0; Gate < FBakSim::Gates; ++Gate)
	{
		if (FVector::Dist(Feet, GetStand(Gate)) < 92.0)
		{
			return Gate;
		}
	}
	return -1;
}

FVector ARdtBak::GetStart(int32 Chamber)
{
	const double X = Chamber < 0 ? -190.0 : FBakSim::GateX(Chamber) + 150.0;
	return FVector(X, Chamber < 0 ? 40.0 : Chamber == 2 ? -250.0 : 250.0, Bank(X));
}

void ARdtBak::BeginPlay()
{
	Super::BeginPlay();
	const FTransform Here(Zero);
	Put(TEXT("SM_TanahBak"), Here)->SetCollisionProfileName(TEXT("BlockAll"));
	Put(TEXT("SM_BatuBak"), Here);
	for (int32 Gate = 0; Gate < FBakSim::Gates; ++Gate)
	{
		const double X = FBakSim::GateX(Gate), Sill = 150.0 * Gate + SillDrop;
		Put(TEXT("SM_KusenBak"), Spot(X, 0.0, Sill));
		Doors.Add(Put(TEXT("SM_DaunBak"), Spot(X, 0.0, Sill), true));
		UBoxComponent* Plank = NewObject<UBoxComponent>(this);
		Plank->SetMobility(EComponentMobility::Movable);
		Plank->SetBoxExtent(FVector(27.0, 156.0, 90.0));
		Plank->SetupAttachment(RootComponent);
		Plank->SetAbsolute(true, true, true);
		Plank->SetWorldLocation(Zero + FVector(X, 0.0, Sill + Top - 91.0));
		Plank->SetCollisionProfileName(TEXT("BlockAllDynamic"));
		Plank->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
		Plank->RegisterComponent();
		Tops.Add(Plank);
		const FVector Crank = GetCrank(Gate);
		const FVector Flip(1.0, Crank.Y > 0.0 ? 1.0 : -1.0, 1.0);
		Put(TEXT("SM_EngkolBak"), FTransform(FRotator::ZeroRotator, Zero + Crank, Flip));
		Drums.Add(Put(TEXT("SM_EngkolBakRoda"), FTransform(FRotator::ZeroRotator, Zero + Crank + FVector(0.0, 0.0, Axle), Flip), true));
		Wall(Crank + FVector(0.0, 0.0, 60.0), FVector(12.0, 16.0, 60.0));
		if (Gate < 3)
		{
			// Dua kali lompat ke tepi atas. Tanpa rumah bisa, sambil menggendong rumah tidak.
			for (const double Flank : {-1.0, 1.0})
			{
				// Rapat ke dinding: celah selebar kaki di belakangnya bisa menjepit Damar.
				const FVector Foot(X - 58.0, 372.0 * Flank, Bank(X - 58.0));
				Put(TEXT("SM_BatuLoncat"), Spot(Foot.X, Foot.Y, Foot.Z, 90.0 * Gate + (Flank > 0.0 ? 0.0 : 180.0)));
				Wall(Foot + FVector(0.0, 0.0, 38.0), FVector(46.0, 48.0, 38.0), FRotator::ZeroRotator, true);
			}
		}
	}
	Put(TEXT("SM_JembatanRendah"), Spot(FBakSim::Bridge, 0.0, FBakSim::Low(3) + 37.0));
	Wall(FVector(FBakSim::Bridge, 0.0, FBakSim::Low(3) + 45.0), FVector(34.0, 232.0, 8.0), FRotator::ZeroRotator, true);
	Put(TEXT("SM_Tunggul"), FTransform(FRotator(0.0, 30.0, 0.0), Zero + Stake - FVector(0.0, 0.0, 22.0), FVector(0.34, 0.34, 0.6)));

	Waters.Add(Put(TEXT("SM_AirSungaiBakBawah"), Here, true));
	for (int32 Index = 0; Index < FBakSim::Chambers; ++Index)
	{
		Waters.Add(Put(TEXT("SM_AirSungaiBak"), Spot(FBakSim::GateX(Index), 0.0, FBakSim::Low(Index)), true));
	}
	Waters.Add(Put(TEXT("SM_AirSungaiBakAtas"), Spot(0.0, 0.0, FBakSim::Low(3)), true));
	Fall = Put(TEXT("SM_AirSungaiBakJatuh"), Here, true);
	Fall->SetVisibility(false);
	for (UStaticMeshComponent* Sheet : Waters)
	{
		Sheet->SetCastShadow(false);
	}
	Fall->SetCastShadow(false);
	Raft = Put(TEXT("SM_RakitGedebok"), Spot(330.0, Side, 0.0), true);
	for (int32 Index = 0; Index < 26; ++Index)
	{
		UStaticMeshComponent* Cord = Put(TEXT("SM_TaliGua"), Here, true);
		Cord->SetCastShadow(Index < 12);
		Lines.Add(Cord);
	}

	// Di dalam rumah: pintu kucing Oyen, gayung, dan ujung tali yang masuk.
	const auto Inside = [this](const TCHAR* Mesh, const FVector& Where)
	{
		AStaticMeshActor* Thing = GetWorld()->SpawnActor<AStaticMeshActor>(UHouseStateSubsystem::InteriorOrigin + Where, FRotator::ZeroRotator);
		Thing->SetMobility(EComponentMobility::Movable);
		Thing->GetStaticMeshComponent()->SetStaticMesh(RdtAsset::Mesh(Mesh));
		Thing->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("NoCollision"));
		return Thing;
	};
	Frame = Inside(TEXT("SM_LubangKucing"), Flap);
	Door = Inside(TEXT("SM_PintuKucing"), Flap + FVector(0.0, 2.6, 43.0));
	Door->SetActorScale3D(FVector(0.44, 0.7, 0.5));
	Dipper = Inside(TEXT("SM_GayungBatok"), Flap + FVector(70.0, 24.0, 3.0));
	for (int32 Index = 0; Index < 5; ++Index)
	{
		Twine.Add(Inside(TEXT("SM_TaliGua"), Flap));
	}

	for (const double Flank : {-1.0, 1.0})
	{
		Wall(FVector(1500.0, 452.0 * Flank, 420.0), FVector(2100.0, 20.0, 700.0));
	}
	Wall(FVector(-360.0, 0.0, 300.0), FVector(20.0, 480.0, 500.0));
	Wall(FVector(3260.0, 0.0, 700.0), FVector(20.0, 480.0, 500.0));

	Fill = Glow(Zero, FLinearColor(1.0f, 0.76f, 0.52f), 2.1f, 640.0f);
	Beam = NewObject<USpotLightComponent>(this);
	Beam->SetMobility(EComponentMobility::Movable);
	Beam->SetupAttachment(RootComponent);
	Beam->SetAbsolute(true, true, true);
	Beam->SetCastShadows(false);
	Beam->bUseInverseSquaredFalloff = false;
	Beam->LightFalloffExponent = 1.6f;
	Beam->SetLightColor(Candle);
	Beam->SetIntensity(5.5f);
	Beam->SetAttenuationRadius(1500.0f);
	Beam->SetInnerConeAngle(18.0f);
	Beam->SetOuterConeAngle(50.0f);
	Beam->RegisterComponent();
	PourSound = RdtAsset::Loop(this, TEXT("deras"));
	CrankSound = RdtAsset::Loop(this, TEXT("kincir"));
	FarLights(Zero + FVector(1500.0, 0.0, 700.0));
}

void ARdtBak::Dress()
{
	const FRandomStream Dice(77);
	// Letaknya dijatuhkan ke tanah, karena terasnya berkelok.
	const auto Ground = [this](double X, double Y, double& Z, double& Flat)
	{
		FHitResult Hit;
		if (!GetWorld()->LineTraceSingleByChannel(Hit, Zero + FVector(X, Y, 4000.0), Zero + FVector(X, Y, -3000.0), ECC_Visibility))
		{
			return false;
		}
		Z = Hit.ImpactPoint.Z - Zero.Z;
		Flat = Hit.ImpactNormal.Z;
		return true;
	};
	double Z = 0.0, Flat = 0.0;
	// Sawah di teras yang sama tingginya dengan bak: airnya memang dibuat untuk ini.
	TArray<FTransform> Rice[2], Trees[2], Bushes[2], Grass[2], Flowers;
	for (int32 Index = 0; Index < 620; ++Index)
	{
		const double X = -150.0 + 118.0 * (Index % 31), Row = double(Index / 31 % 10), Flank = Index < 310 ? -1.0 : 1.0, Y = Flank * (560.0 + 112.0 * Row) + 20.0 * FMath::Sin(Index * 1.9);
		if (Index % 31 % 8 != 7 && Ground(X, Y, Z, Flat) && Flat > 0.93)
		{
			Rice[Index / 31 % 10 > 5].Add(Spot(X, Y, Z - 2.0, 90.0 * (Index % 4), 0.95 + 0.1 * FMath::Sin(Index * 1.7)));
		}
	}
	for (int32 Index = 0; Index < 110; ++Index)
	{
		const double X = Dice.FRandRange(-1500.0, 5200.0), Y = (Index % 2 ? 1.0 : -1.0) * Dice.FRandRange(1800.0, 4600.0);
		if (Ground(X, Y, Z, Flat))
		{
			Trees[Index / 2 % 2].Add(Spot(X, Y, Z - 30.0, Dice.FRandRange(0.0, 360.0), Dice.FRandRange(0.8, 1.5)));
		}
	}
	for (int32 Index = 0; Index < 74; ++Index)
	{
		const double X = Dice.FRandRange(-900.0, 3900.0), Y = (Index % 2 ? 1.0 : -1.0) * Dice.FRandRange(465.0, 540.0);
		if (Ground(X, Y, Z, Flat))
		{
			Bushes[Index / 2 % 2].Add(Spot(X, Y, Z - 10.0, Dice.FRandRange(0.0, 360.0), Dice.FRandRange(0.5, 0.95)));
		}
	}
	for (int32 Index = 0; Index < 1500; ++Index)
	{
		// Rumput di tepi jalannya: rapat di pinggir batu dan di kaki pagar, jarang di tengah.
		const double X = Dice.FRandRange(-300.0, 3250.0), Off = Dice.FRand(), Y = (Index % 2 ? 1.0 : -1.0) * (Off < 0.35 ? Dice.FRandRange(198.0, 222.0) : Dice.FRandRange(352.0, 530.0));
		bool bClear = FMath::Abs(X - FBakSim::Bridge) > 60.0;
		for (int32 Gate = 0; Gate < FBakSim::Gates; ++Gate)
		{
			bClear &= FMath::Abs(X - FBakSim::GateX(Gate) + 50.0) > 80.0 && FVector2D::Distance(FVector2D(X, Y), FVector2D(GetStand(Gate))) > 90.0;
		}
		if (bClear && Ground(X, Y, Z, Flat) && Flat > 0.9)
		{
			(Index % 13 ? Grass[Index / 2 % 2] : Flowers).Add(Spot(X, Y, Z - 2.0, Dice.FRandRange(0.0, 360.0), Dice.FRandRange(0.7, 1.2)));
		}
	}
	PutMany(TEXT("SM_Padi"), Rice[0], false)->SetCullDistances(5200, 6400);
	PutMany(TEXT("SM_PadiEmas"), Rice[1], false)->SetCullDistances(5200, 6400);
	const TCHAR* const TreeNames[] = {TEXT("SM_Pohon_A"), TEXT("SM_Pohon_B")};
	const TCHAR* const BushNames[] = {TEXT("SM_Semak_A"), TEXT("SM_Semak_B")};
	const TCHAR* const GrassNames[] = {TEXT("SM_Rumput_A"), TEXT("SM_Rumput_B")};
	for (int32 Kind = 0; Kind < 2; ++Kind)
	{
		PutMany(TreeNames[Kind], Trees[Kind], false);
		PutMany(BushNames[Kind], Bushes[Kind], false);
		PutMany(GrassNames[Kind], Grass[Kind], false)->SetCullDistances(2000, 2800);
	}
	PutMany(TEXT("SM_Bunga_A"), Flowers, false)->SetCullDistances(2000, 2800);

	const auto Stand = [this, &Ground](const TCHAR* Mesh, double X, double Y, double Yaw, double Size = 1.0, double Sink = 0.0)
	{
		double High = 0.0, Unused = 0.0;
		Ground(X, Y, High, Unused);
		return Put(Mesh, Spot(X, Y, High - Sink, Yaw, Size));
	};
	// Bekas pangkalan karung padi di bawah, dan pisang yang batangnya jadi rakit.
	Stand(TEXT("SM_Gerobak"), -130.0, 330.0, 24.0);
	Stand(TEXT("SM_KarungJagung"), 30.0, 372.0, 20.0, 1.0, 3.0);
	Stand(TEXT("SM_KarungJagung"), 88.0, 392.0, 75.0, 0.9, 3.0);
	Stand(TEXT("SM_BangkuBambu"), 120.0, -345.0, 180.0);
	for (const FVector4& Clump : {FVector4(240.0, 560.0, 10.0, 1.15), FVector4(90.0, 610.0, 130.0, 1.0), FVector4(-240.0, -540.0, 60.0, 1.2), FVector4(1180.0, -560.0, 200.0, 1.05), FVector4(2520.0, 600.0, 90.0, 1.2), FVector4(2650.0, 660.0, 10.0, 0.9)})
	{
		Stand(TEXT("SM_Pisang"), Clump.X, Clump.Y, Clump.Z, Clump.W, 4.0);
	}
	Stand(TEXT("SM_Orangan"), 1010.0, 640.0, 200.0, 1.1);
	Stand(TEXT("SM_Orangan"), 2050.0, -720.0, 20.0, 1.1);
	Stand(TEXT("SM_Bedeng"), 1650.0, 1040.0, 250.0, 1.1);
	Stand(TEXT("SM_RumahWargaB"), 2700.0, -1500.0, 60.0, 1.1, 14.0);
	Stand(TEXT("SM_RumahWargaA"), 3700.0, 1150.0, 230.0, 1.1, 14.0);
	Stand(TEXT("SM_Kerbau"), 480.0, 1280.0, 200.0);
	Stand(TEXT("SM_KerbauKepala"), 480.0, 1280.0, 200.0);
	Stand(TEXT("SM_KarungJagung"), 2830.0, -330.0, 10.0, 1.0, 3.0);
	Stand(TEXT("SM_KarungJagung"), 2895.0, -352.0, 80.0, 0.9, 3.0);
	Stand(TEXT("SM_Gapura"), 3560.0, 0.0, 0.0, 1.0);
	// Tiap undakan ada lampunya, jadi dari bawah kelihatan sampai mana tangganya.
	const FVector2D Posts[] = {FVector2D(300.0, -392.0), FVector2D(690.0, 396.0), FVector2D(1130.0, -396.0), FVector2D(1620.0, 396.0), FVector2D(2140.0, -396.0), FVector2D(2700.0, 396.0)};
	for (const FVector2D& Post : Posts)
	{
		const UStaticMeshComponent* Pole = Stand(TEXT("SM_TiangLampion"), Post.X, Post.Y, Post.Y > 0.0 ? 180.0 : 0.0);
		Glow(Pole->GetComponentLocation() + FVector(0.0, 0.0, 215.0), Candle, 9.0f, 760.0f);
	}
	Glow(Zero + FVector(2700.0, -1300.0, 1000.0), Candle, 8.0f, 1200.0f);
	Glow(Zero + FVector(3500.0, 900.0, 800.0), Candle, 8.0f, 1200.0f);
}

bool ARdtBak::CanLoad(const FVector& Damar) const
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	return House->bCarried && !House->Bak.bLoaded && !House->bScene && FVector::Dist2D(Damar, Zero + FVector(330.0, 215.0, 0.0)) < 150.0;
}

bool ARdtBak::CanTakeRope(const FVector& Damar) const
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FBakSim& Sim = House->Bak;
	return Sim.bLoaded && !Sim.bDone && !House->bScene && Sim.Sunk < 0.0 && FMath::Abs(Damar.X - Zero.X - Sim.X) < 400.0;
}

bool ARdtBak::CanLift(const FVector& Damar) const
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	return House->Bak.bDone && !House->bCarried && !House->bScene && FMath::Abs(Damar.X - Zero.X - House->Bak.X) < 190.0;
}

void ARdtBak::Load()
{
	UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	// Turun ke rakitnya dulu, baru rakitnya yang memegangnya.
	House->House->Park(GetSeat());
	House->Bak.bLoaded = true;
	Landed = 0.0;
}

ARdtBak::EUse ARdtBak::FindUse() const
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FBakSim& Sim = House->Bak;
	if (House->bScene || !Sim.bLoaded || Sim.bDone || Sim.Sunk >= 0.0)
	{
		return EUse::None;
	}
	const bool bFlap = FVector::Dist2D(House->GetKiranaFeet(), Flap) < 110.0;
	if (bFlap && Sim.CanTug())
	{
		return EUse::Pull;
	}
	if (bFlap && Sim.CanHatch())
	{
		return EUse::Fill;
	}
	return Sim.CanScoop(House->BakNow.Weight) ? EUse::Scoop : EUse::None;
}

TOptional<FVector> ARdtBak::Use()
{
	UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const EUse Now = FindUse();
	if (Now == EUse::Pull)
	{
		House->BakNow.bTug = true;
	}
	else if (Now == EUse::Fill)
	{
		Dip = 0.34;
		Swing = 0.0;
		bSwingIn = true;
	}
	else if (Now == EUse::Scoop && House->Bak.SinceScoop > FBakSim::ScoopWait)
	{
		House->BakNow.bScoop = true;
		Swing = 0.0;
		bSwingIn = false;
	}
	return {};
}

FVector ARdtBak::GetHandle(int32 Gate) const
{
	const FVector Crank = GetCrank(Gate);
	return Zero + Crank + FVector(Arm * FMath::Sin(Spin[Gate]), Crank.Y > 0.0 ? -61.0 : 61.0, Axle + Arm * FMath::Cos(Spin[Gate]));
}

FVector ARdtBak::GetRing() const { return Raft->GetComponentTransform().TransformPosition(FVector(66.0, 0.0, 15.0)); }

FTransform ARdtBak::GetSeat() const
{
	const FBakSim& Sim = GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Bak;
	const double Water = Sim.GetSurface(Sim.Chamber) - Draft * Sim.Ship + 1.2 * FMath::Sin(Bobs * 1.3);
	return FTransform(FRotator(0.0, 90.0, 0.0), Zero + FVector(Sim.X, Side, Water + Deck - AHouseCarried::Foundation * UHouseStateSubsystem::HouseScale));
}

void ARdtBak::Show(TObjectPtr<UStaticMeshComponent>& Part, bool bShow)
{
	if (Part->IsVisible() != bShow)
	{
		Part->SetVisibility(bShow);
	}
}

void ARdtBak::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (!bDressed)
	{
		// Tanahnya baru bisa diraba sesudah dunia fisikanya sempat berputar sekali.
		FHitResult Hit;
		bDressed = GetWorld()->LineTraceSingleByChannel(Hit, Zero + FVector(0.0, 300.0, 900.0), Zero + FVector(0.0, 300.0, -300.0), ECC_Visibility);
		if (bDressed)
		{
			Dress();
		}
	}
	UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	FBakSim& Sim = House->Bak;
	if (House->Beat == EStoryBeat::Bak && !House->bTrail && !House->bScene)
	{
		Dip = FMath::Max(0.0, Dip - DeltaTime);
		House->BakNow.bHatch = Dip > 0.0;
		Sim.Advance(DeltaTime, House->BakNow);
		House->BakNow.bScoop = House->BakNow.bTug = false;
	}
	Swing = FMath::Min(10.0, Swing + DeltaTime);
	Bobs += DeltaTime;
	Move(DeltaTime);
	Pour(DeltaTime);
	Ropes(DeltaTime);
	Held.Reset();
	Pulled.Reset();
	Ladle.Reset();
}

void ARdtBak::Leave()
{
	// Barang di dalam rumah tidak ikut hilang bersama tempatnya. Tanpa ini gayungnya tertinggal melayang di depan Kirana.
	Ladle.Reset();
	Dipper->SetActorTransform(FTransform(FRotator(0.0, 20.0, 0.0), UHouseStateSubsystem::InteriorOrigin + Flap + FVector(76.0, 26.0, 12.0)));
	Door->SetActorRotation(FRotator::ZeroRotator);
	for (const auto& One : Twine)
	{
		One->SetActorHiddenInGame(true);
	}
	Super::Leave();
}

void ARdtBak::Move(float DeltaTime)
{
	UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FBakSim& Sim = House->Bak;
	double Turning = 0.0;
	for (int32 Gate = 0; Gate < FBakSim::Gates; ++Gate)
	{
		const double Goal = Sim.Open[Gate], Speed = (Goal - Was[Gate]) / FMath::Max(DeltaTime, 0.001f);
		Was[Gate] = Goal;
		// Daun pintunya berat: naiknya sedikit tersendat di tiap gigi.
		Up[Gate] = RdtMath::Ease(Up[Gate], Goal, double(DeltaTime), 16.0);
		Spin[Gate] += (Goal * 4.0 * UE_DOUBLE_TWO_PI - Spin[Gate]) * FMath::Min(1.0, DeltaTime * 14.0);
		Turning = FMath::Max(Turning, FMath::Abs(Speed));
		const double Z = 150.0 * Gate + SillDrop + Raise * Up[Gate];
		Doors[Gate]->SetWorldLocation(Zero + FVector(FBakSim::GateX(Gate), 0.0, Z));
		Tops[Gate]->SetWorldLocation(Zero + FVector(FBakSim::GateX(Gate), 0.0, Z + Top - 91.0));
		const double Mirror = GetCrank(Gate).Y > 0.0 ? 1.0 : -1.0;
		Drums[Gate]->SetWorldRotation(FQuat(FVector::YAxisVector, Spin[Gate]));
		Drums[Gate]->SetWorldScale3D(FVector(1.0, Mirror, 1.0));
	}
	if (CrankSound)
	{
		CrankSound->SetVolumeMultiplier(RdtMath::Ease(CrankSound->VolumeMultiplier, float(FMath::Clamp(Turning * 0.9, 0.0, 0.5)), DeltaTime, 9.0f));
	}
	for (int32 Index = 0; Index < FBakSim::Chambers; ++Index)
	{
		Waters[Index + 1]->SetWorldLocation(Zero + FVector(FBakSim::GateX(Index), 0.0, Sim.GetSurface(Index)));
	}

	// Rakitnya merapat ke tepi tempat Damar menarik, dan ke tepi waktu dimuat dan dibongkar.
	const ADamarCharacter* Damar = House->Damar.Get();
	const double Bank = Damar && Damar->GetActorLocation().Y < Zero.Y ? -1.0 : 1.0;
	Side = RdtMath::Ease(Side, !Sim.bLoaded ? 86.0 : Sim.bDone ? 86.0 * Bank : House->BakNow.bTow ? 34.0 * Bank : Side * 0.98, double(DeltaTime), Sim.bLoaded ? 1.1 : 20.0);
	const double Lean = 11.0 * Sim.Roll;
	const double Time = GetWorld()->GetTimeSeconds();
	if (Sim.bLoaded && !House->bCarried)
	{
		const double Pitch = FMath::Clamp(-0.035 * Sim.V, -4.0, 4.0) + 0.7 * FMath::Sin(Time * 1.1);
		House->Tilt = RdtMath::Ease(House->Tilt, FVector2D(Lean + 0.8 * FMath::Sin(Time * 0.83), Pitch), DeltaTime, 6.0f);
		House->Water.Level = Sim.Ship > 0.03 ? FMath::Lerp(1.0, 74.0, Sim.Ship) : -300.0;
	}
	const FTransform Seat = GetSeat();
	const FQuat Tip = Sim.bLoaded ? FQuat(FVector::XAxisVector, FMath::DegreesToRadians(House->Tilt.X)) * FQuat(FVector::YAxisVector, FMath::DegreesToRadians(-House->Tilt.Y)) : FQuat::Identity;
	const FVector Float = Seat.GetLocation() + FVector(0.0, 0.0, AHouseCarried::Foundation * UHouseStateSubsystem::HouseScale - Deck);
	Raft->SetWorldLocationAndRotation(Float, Tip);
	if (Landed >= 0.0)
	{
		Landed += DeltaTime;
		if (Landed > 1.0)
		{
			Landed = -1.0;
			RdtAsset::Vary(this, TEXT("bentur_kayu"), 3, 0.6f, 0.0f, 0.8f);
			ARdtPuffs::Splash(GetWorld(), Float, 70.0f, 14, 8.0f, 120.0f);
		}
	}
	else if (Sim.bLoaded && !House->bCarried && House->Beat == EStoryBeat::Bak && !House->bTrail)
	{
		// Rumahnya berputar bersama rakitnya, bukan di atasnya.
		House->House->Hang(FTransform(Seat.GetRotation(), Float + Tip.RotateVector(FVector(0.0, 0.0, Deck - AHouseCarried::Foundation * UHouseStateSubsystem::HouseScale))), RdtTilt::HouseRotation(House->Tilt));
	}
	const bool bGlows = House->Beat == EStoryBeat::Bak && House->House.IsValid();
	Fill->SetVisibility(bGlows);
	Beam->SetVisibility(bGlows);
	if (bGlows)
	{
		const FVector Lit = House->House->GetActorLocation(), Ahead = House->bCarried && Damar ? Damar->GetActorForwardVector() : FVector::ForwardVector;
		Fill->SetWorldLocation(Lit + FVector(-60.0, 0.0, 80.0));
		Beam->SetWorldLocationAndRotation(Lit + Ahead * 45.0 + FVector(0.0, 0.0, 14.0), (Ahead - FVector(0.0, 0.0, 0.10)).Rotation());
	}
}

void ARdtBak::Pour(float DeltaTime)
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FBakSim& Sim = House->Bak;
	const double Flow = Sim.GetPour();
	Show(Fall, Flow > 0.02);
	if (PourSound)
	{
		PourSound->SetVolumeMultiplier(RdtMath::Ease(PourSound->VolumeMultiplier, float(0.75 * Flow), DeltaTime, 5.0f));
	}
	if (Flow <= 0.02)
	{
		return;
	}
	const int32 Gate = Sim.Chamber + 1;
	const double X = FBakSim::GateX(Gate), High = 150.0 * Gate - 4.0, Drop = FMath::Max(12.0, High - Sim.GetSurface(Sim.Chamber)), Aside = Sim.GetPourSide();
	// Makin berat sebelah, makin sempit jatuhnya dan makin merapat ke sisi itu.
	const double Wide = FMath::Lerp(1.0, 0.46, FMath::Abs(Aside)) * FMath::Lerp(0.55, 1.0, Flow);
	const FVector Now = Fall->GetComponentScale();
	const FVector Lip = Fall->GetComponentLocation() - Zero;
	Fall->SetWorldLocation(Zero + FVector(X - 20.0, RdtMath::Ease(Lip.Y, 74.0 * Aside, double(DeltaTime), 3.0), High));
	Fall->SetWorldScale3D(FVector(1.0 + 0.05 * FMath::Sin(Bobs * 9.0), RdtMath::Ease(Now.Y, Wide, double(DeltaTime), 4.0), (Drop + 6.0) / 100.0));
	Foam -= DeltaTime;
	if (Foam < 0.0)
	{
		Foam = 0.09;
		const FVector Foot = Zero + FVector(X - 62.0, Lip.Y + FMath::FRandRange(-110.0, 110.0) * Wide, Sim.GetSurface(Sim.Chamber) + 2.0);
		ARdtPuffs::Splash(GetWorld(), Foot, 26.0f, 5, 9.0f, 60.0f + 110.0f * float(Flow));
	}
}

void ARdtBak::Line(int32 Index, const FVector& A, const FVector& B, double Thick)
{
	Show(Lines[Index], true);
	Lines[Index]->SetWorldTransform(Stretch(A, B, Thick));
}

void ARdtBak::Ropes(float DeltaTime)
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FBakSim& Sim = House->Bak;
	int32 Used = 0;
	for (int32 Gate = 0; Gate < FBakSim::Gates; ++Gate)
	{
		// Dari cincin pintunya naik ke kerek, lewat palang, lalu turun ke gulungan engkol.
		const double Sill = 150.0 * Gate + SillDrop, X = FBakSim::GateX(Gate);
		const FVector Crank = GetCrank(Gate);
		const double Flank = Crank.Y > 0.0 ? 1.0 : -1.0;
		for (const double Off : {-70.0, 70.0})
		{
			Line(Used++, Zero + FVector(X, Off, Sill + 200.0 + Raise * Up[Gate]), Zero + FVector(X, Off, Sill + 392.0), 0.5);
		}
		Line(Used++, Zero + FVector(X, 70.0 * Flank, Sill + 402.0), Zero + Crank + FVector(8.0, 0.0, Axle + 6.0), 0.5);
	}
	// Tali rakitnya: ke tangan Damar, atau tergeletak di geladak.
	const FVector Ring = GetRing();
	if (Held)
	{
		const FVector Shoulder = Held->Value;
		const double Slack = FMath::Clamp(1.0 - FVector::Dist(Ring, Shoulder) / 330.0, 0.0, 1.0);
		constexpr int32 Parts = 7;
		FVector Last = Ring;
		for (int32 Part = 1; Part <= Parts; ++Part)
		{
			const double T = double(Part) / Parts;
			FVector Next = FMath::Lerp(Ring, Shoulder, T);
			Next.Z -= (8.0 + 90.0 * Slack) * 4.0 * T * (1.0 - T);
			Line(Used++, Last, Next, 0.62);
			Last = Next;
		}
		Line(Used++, Last, Held->Key, 0.62);
	}
	// Tali tambat: dari tonggak ke rumahnya, masuk lewat pintu kucing.
	const bool bIn = Sim.bLine && Sim.Chamber == FBakSim::Chambers - 1 && !House->bCarried;
	const FVector Hole = House->House.IsValid() ? House->House->Tilted->GetComponentTransform().TransformPosition(Flap + FVector(0.0, -14.0, 20.0)) : FVector::ZeroVector;
	if (bIn)
	{
		const FVector Mid = FMath::Lerp(Zero + Stake, Hole, 0.5) - FVector(0.0, 0.0, FMath::Lerp(26.0, 3.0, FMath::Clamp(1.0 - Sim.SinceTug * 1.6, 0.0, 1.0)));
		Line(Used++, Zero + Stake, Mid, 0.4);
		Line(Used++, Mid, Hole, 0.4);
	}
	for (; Used < Lines.Num(); ++Used)
	{
		Show(Lines[Used], false);
	}

	// Di dalam: daun pintunya tersibak oleh tali atau gayung, dan ujung talinya di lantai atau di tangan Kirana.
	const FVector Room = UHouseStateSubsystem::InteriorOrigin;
	FlapTurn = RdtMath::Ease(FlapTurn, bIn ? 34.0 : bSwingIn && Swing < 0.4 ? 66.0 : 0.0, double(DeltaTime), 11.0);
	Door->SetActorRotation(FRotator(0.0, 0.0, -FlapTurn));
	const FVector Mouth = Room + Flap + FVector(0.0, 3.0, 15.0);
	TArray<FVector, TInlineAllocator<6>> Way;
	if (Pulled)
	{
		Way = {Mouth, FMath::Lerp(Mouth, *Pulled, 0.5) - FVector(0.0, 0.0, 3.0), *Pulled, *Pulled + FVector(9.0, 16.0, -38.0), FVector(Pulled->X + 16.0, Pulled->Y + 34.0, Room.Z + 3.0)};
	}
	else
	{
		Way = {Mouth, Room + Flap + FVector(4.0, 34.0, 4.0), Room + Flap + FVector(34.0, 58.0, 3.0), Room + Flap + FVector(76.0, 52.0, 3.0), Room + Flap + FVector(96.0, 22.0, 3.0)};
	}
	for (int32 Index = 0; Index < Twine.Num(); ++Index)
	{
		const bool bShow = bIn && Index + 1 < Way.Num();
		Twine[Index]->SetActorHiddenInGame(!bShow);
		if (bShow)
		{
			Twine[Index]->SetActorTransform(Stretch(Way[Index], Way[Index + 1], 1.5));
		}
	}
	Dipper->SetActorTransform(Ladle.Get(FTransform(FRotator(0.0, 20.0, 0.0), Room + Flap + FVector(76.0, 26.0, 12.0))));
}
