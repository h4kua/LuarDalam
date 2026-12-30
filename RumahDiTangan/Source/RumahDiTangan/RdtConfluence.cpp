#include "RdtConfluence.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "HouseCarried.h"
#include "HouseStateSubsystem.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "OutsideView.h"
#include "RdtCharacters.h"
#include "RdtMath.h"
#include "RdtMend.h"
#include "RdtPuffs.h"
#include "RdtSound.h"
#include "RdtConfluencePlan.inl"

using namespace RdtConfluence;

namespace
{
	const FVector& Zero = UHouseStateSubsystem::ConfluenceOrigin;
	/** Lubang-lubang pancurannya, sama dengan pipa() di Tools/buat_tempuran.py. */
	const FVector Spouts[] = {FVector(-890.0, 2010.0, 178.0), FVector(2400.0, 2400.0, 466.0), FVector(2895.0, 2130.0, 386.0)};
	const FLinearColor Gold(3.4f, 2.3f, 1.0f);

	FTransform Spot(double X, double Y, double Z, double Yaw = 0.0, double Size = 1.0)
	{
		return FTransform(FRotator(0.0, Yaw, 0.0), Zero + FVector(X, Y, Z), FVector(Size));
	}
}

const FVector ARdtConfluence::Valve(-560.0, 470.0, 0.0);
const FVector ARdtConfluence::ValveStand(-560.0, 380.0, 0.0);

FVector ARdtConfluence::At(const FVector& Here) { return Zero + Here; }

FTransform ARdtConfluence::GetSeat(bool bWheel)
{
	return FTransform(FRotator(0.0, 90.0, 0.0), Zero + (bWheel ? WheelCradle : Cradle) - FVector(0.0, 0.0, AHouseCarried::Foundation * UHouseStateSubsystem::HouseScale));
}

FVector ARdtConfluence::GetEye(const UHouseStateSubsystem& House)
{
	return House.House->Tilted->GetComponentTransform().TransformPosition(FVector(1030.0, 0.0, 215.0 + UHouseStateSubsystem::AtticHeight)) - Zero;
}

ARdtConfluence* ARdtConfluence::Find(const UWorld* World)
{
	for (ARdtConfluence* Found : TActorRange<ARdtConfluence>(World))
	{
		return Found;
	}
	return nullptr;
}

ARdtConfluence* ARdtConfluence::Build(UWorld* World)
{
	if (ARdtConfluence* Found = Find(World))
	{
		return Found;
	}
	ARdtConfluence* Made = World->SpawnActor<ARdtConfluence>();
	AOutsideView::Join(*Made);
	return Made;
}

ARdtConfluence::ARdtConfluence()
{
	Origin = Zero;
}

void ARdtConfluence::BeginPlay()
{
	Super::BeginPlay();
	const FTransform Here(Zero);
	Put(TEXT("SM_TanahTempuran"), Here)->SetCollisionProfileName(TEXT("BlockAll"));
	Put(TEXT("SM_AirTempuran"), Here)->SetCastShadow(false);
	for (const TCHAR* Mesh : {TEXT("SM_TebingTempuran"), TEXT("SM_Beringin"), TEXT("SM_AkarTebing"), TEXT("SM_PipaTempuran")})
	{
		Put(Mesh, Here);
	}
	Put(TEXT("SM_DudukanBatu"), FTransform(Zero + FVector(Cradle.X, Cradle.Y, 0.0)))->SetCollisionProfileName(TEXT("BlockAll"));
	Put(TEXT("SM_DudukanBatu"), FTransform(Zero + FVector(WheelCradle.X, WheelCradle.Y, WheelCradle.Z - Cradle.Z)))->SetCollisionProfileName(TEXT("BlockAll"));
	Put(TEXT("SM_TiangRoda"), FTransform(Zero + WheelHub));
	Put(TEXT("SM_TiangTimbang"), FTransform(Zero + ScaleNear + FVector(0.0, ScaleLong * 0.5, 0.0)));
	Put(TEXT("SM_SarangGagak"), FTransform(Zero + FVector(FVector2D(FConfluenceSim::GetBlade(1)), RootTop)));

	// Dinding tebing. Lembahnya di kiri arah garisnya.
	for (int32 Index = 0; Index + 1 < int32(UE_ARRAY_COUNT(ConfluenceCliff)); ++Index)
	{
		const FVector2D From = ConfluenceCliff[Index], To = ConfluenceCliff[Index + 1], Way = (To - From).GetSafeNormal(), Out(-Way.Y, Way.X);
		Wall(FVector((From + To) * 0.5 - Out * 62.0, 560.0), FVector((To - From).Size() * 0.5 + 20.0, 60.0, 640.0), FRotator(0.0, FMath::RadiansToDegrees(FMath::Atan2(Way.Y, Way.X)), 0.0), true);
	}
	// Padang di atas tebing: lantai, batang beringin, dan batas yang tidak kelihatan.
	Wall(FVector(0.0, -760.0, RootTop - 50.0), FVector(900.0, 760.0, 50.0));
	// Batang beringin juga menahan kamera. Dulu kamera Damar bisa masuk ke dalamnya.
	Wall(FVector(0.0, -520.0, RootTop + 250.0), FVector(125.0, 125.0, 260.0), FRotator::ZeroRotator, true);
	Wall(FVector(0.0, 22.0, RootTop + 200.0), FVector(900.0, 20.0, 260.0));
	Wall(FVector(0.0, -1180.0, RootTop + 200.0), FVector(900.0, 20.0, 260.0));
	Wall(FVector(-680.0, -500.0, RootTop + 200.0), FVector(20.0, 700.0, 260.0));
	Wall(FVector(680.0, -500.0, RootTop + 200.0), FVector(20.0, 700.0, 260.0));
	// Sungainya cuma diseberangi lewat batang, roda, dan jembatan. Kolamnya cuma dari sisi timur.
	Wall(FVector(0.0, 2425.0, 260.0), FVector(4400.0, 20.0, 360.0));
	Wall(FVector(-2250.0, 330.0, 260.0), FVector(20.0, 415.0, 360.0));
	Wall(FVector(-2250.0, 2100.0, 260.0), FVector(20.0, 345.0, 360.0));
	Edges = {Wall(FVector(0.0, 2150.0, 260.0), FVector(4400.0, 20.0, 360.0)), Wall(FVector(-1975.0, 1250.0, 260.0), FVector(20.0, 560.0, 360.0))};

	TArray<FTransform> Dry[2], Wet[2];
	const FConfluenceSim Fresh;
	for (const bool bCliff : {false, true})
	{
		const FHoldWall& Side = bCliff ? Fresh.Cliff : Fresh.Roots;
		for (int32 Row = 0; Row <= Side.Rows; ++Row)
		{
			for (int32 Lane = 0; Lane < FHoldWall::Lanes; ++Lane)
			{
				if (const TCHAR Kind = Side.At(Row, Lane); Kind != TCHAR('.'))
				{
					(Kind == TCHAR('x') ? Wet : Dry)[bCliff ? 1 : 0].Add(FTransform(FRotator(0.0, bCliff ? 90.0 : 0.0, 0.0), Zero + Fresh.GetHold(Side, (Lane - 1) * FHoldWall::LaneWide, Row), FVector(1.25)));
				}
			}
		}
	}
	PutMany(TEXT("SM_PeganganAkar"), Dry[0]);
	PutMany(TEXT("SM_PeganganLicin"), Wet[0]);
	PutMany(TEXT("SM_PeganganBatu"), Dry[1]);
	PutMany(TEXT("SM_PeganganBatuLicin"), Wet[1]);

	TArray<FTransform> Plants[UE_ARRAY_COUNT(ConfluencePlantNames)];
	for (const FConfluencePlant& Plant : ConfluencePlants)
	{
		Plants[Plant.Kind].Add(FTransform(FRotator(0.0, Plant.Yaw, 0.0), Zero + FVector(Plant.X, Plant.Y, Plant.Z), FVector(Plant.Size)));
	}
	for (int32 Kind = 0; Kind < int32(UE_ARRAY_COUNT(ConfluencePlantNames)); ++Kind)
	{
		PutMany(ConfluencePlantNames[Kind], Plants[Kind], Kind < 2);
	}
	Dress();

	Log = Put(TEXT("SM_BatangHanyut"), Here, true);
	Whirl = Put(TEXT("SM_Pusaran"), Here, true);
	Whirl->SetCastShadow(false);
	Gaff = Put(TEXT("SM_Gancu"), Here, true);
	Rod = Put(TEXT("SM_JoranLonceng"), Here, true);
	Cart = Put(TEXT("SM_Gerobak"), Here, true);
	Turner = Put(TEXT("SM_RodaBesar"), FTransform(Zero + WheelHub), true);
	Bridge = Put(TEXT("SM_JembatanTimbang"), Here, true);
	Bucket = Put(TEXT("SM_EmberTimbang"), Here, true);
	Fill = Put(TEXT("SM_IsiEmber"), Here, true);
	Rope = Put(TEXT("SM_TaliLuncur"), Here, true);
	for (int32 Index = 0; Index < FConfluenceSim::Blades; ++Index)
	{
		Blades.Add(Put(TEXT("SM_BilahRoda"), Here, true));
		Nailed.Add(Put(TEXT("SM_BilahRoda"), Here, true));
		Glints.Add(Soft(Gold));
	}
	for (int32 Index = 0; Index < FConfluenceSim::Buds; ++Index)
	{
		Shut.Add(Put(TEXT("SM_Kuncup"), Here, true));
		Open.Add(Put(TEXT("SM_Teratai"), Here, true));
		UBoxComponent* Pad = NewObject<UBoxComponent>(this);
		Pad->SetMobility(EComponentMobility::Static);
		Pad->SetBoxExtent(FVector(56.0, 56.0, 12.0));
		Pad->SetupAttachment(RootComponent);
		Pad->SetAbsolute(true, true, true);
		Pad->SetRelativeLocation(Zero + FVector(FVector2D(FConfluenceSim::GetBud(Index)), Water - 5.0));
		Pad->SetCollisionProfileName(TEXT("BlockAllDynamic"));
		Pad->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
		Pad->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
		Pad->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Pad->RegisterComponent();
		Pads.Add(Pad);
	}
	for (int32 Index = 0; Index < int32(UE_ARRAY_COUNT(Spouts)); ++Index)
	{
		Streams.Add(Put(TEXT("SM_PancuranAir"), Here, true));
		Streams.Last()->SetCastShadow(false);
	}
	Crow = Put(TEXT("SM_Gagak"), Here, true);
	for (int32 Side = 0; Side < 2; ++Side)
	{
		Wings.Add(Put(TEXT("SM_GagakSayap"), Here, true));
	}
	FishBody = Put(TEXT("SM_IkanMas"), Here, true);
	FishTail = Put(TEXT("SM_IkanMasEkor"), Here, true);
	Fish.Pos = Zero + FConfluenceSim::GetDecoy(0) - FVector(0.0, 0.0, 30.0);
	LastCrow = Zero + FConfluenceSim::GetBlade(1);

	// Keran Kakek di loteng.
	const FVector Pipe = UHouseStateSubsystem::AtticOrigin + Valve;
	for (UStaticMeshComponent* Part : {Put(TEXT("SM_KeranLoteng"), FTransform(Pipe)), Put(TEXT("SM_LensaKakek"), FTransform(FRotator(0.0, 90.0, 0.0), UHouseStateSubsystem::AtticOrigin + FVector(1006.0, 0.0, 215.0)))})
	{
		Part->SetCastShadow(false);
	}
	Tap = Put(TEXT("SM_KeranLotengRoda"), FTransform(Pipe + FVector(0.0, -26.0, 108.0)), true);
	Wall(Pipe + FVector(0.0, 30.0, 80.0) - Zero, FVector(24.0, 40.0, 80.0));

	Beam = Put(TEXT("SM_Sinar"), Here, true);
	Beam->SetCastShadow(false);
	Beam->CreateDynamicMaterialInstance(0)->SetVectorParameterValue(TEXT("Warna"), FLinearColor(0.75f, 0.57f, 0.34f));
	Pool = Soft(FLinearColor(1.9f, 1.45f, 0.85f));
	Glare = Soft(Gold);
	Lamp = NewObject<USpotLightComponent>(this);
	Lamp->SetMobility(EComponentMobility::Movable);
	Lamp->SetupAttachment(RootComponent);
	Lamp->SetAbsolute(true, true, true);
	Lamp->SetCastShadows(false);
	Lamp->SetIntensityUnits(ELightUnits::Candelas);
	Lamp->bUseInverseSquaredFalloff = false;
	Lamp->LightFalloffExponent = 0.05f;
	Lamp->SetLightColor(FLinearColor(1.0f, 0.84f, 0.70f));
	Lamp->SetAttenuationRadius(6200.0f);
	Lamp->SetInnerConeAngle(0.0f);
	Lamp->RegisterComponent();
	Window = NewObject<USpotLightComponent>(this);
	Window->SetMobility(EComponentMobility::Movable);
	Window->SetupAttachment(RootComponent);
	Window->SetAbsolute(true, true, true);
	Window->SetCastShadows(false);
	Window->bUseInverseSquaredFalloff = false;
	Window->LightFalloffExponent = 1.6f;
	Window->SetLightColor(Candle);
	Window->SetIntensity(9.0f);
	Window->SetAttenuationRadius(1900.0f);
	Window->SetInnerConeAngle(16.0f);
	Window->SetOuterConeAngle(46.0f);
	Window->RegisterComponent();
	Back = Glow(Zero, FLinearColor(1.0f, 0.76f, 0.52f), 2.2f, 620.0f);

	RiverSound = RdtAsset::Loop(this, TEXT("alam_sungai"));
	PourSound = RdtAsset::Loop(this, TEXT("deras"));
	WheelSound = RdtAsset::Loop(this, TEXT("kincir"));
}

void ARdtConfluence::Dress()
{
	// Tiap kelompok menjawab satu pertanyaan: siapa yang menaruhnya di situ. Yang dekat jalan bisa dikomentari, lihat RdtStoryLook.cpp.
	auto Put1 = [this](const TCHAR* Mesh, double X, double Y, double Z, double Yaw = 0.0, double Size = 1.0) { return Put(Mesh, Spot(X, Y, Z, Yaw, Size)); };
	auto Solid = [](UStaticMeshComponent* Part) { Part->SetCollisionProfileName(TEXT("BlockAll")); };
	// Di bawah beringin: bangku tempat Kakek menunggu ikan, dan ayunan yang tinggal talinya.
	Solid(Put1(TEXT("SM_BangkuKakek"), -330.0, -330.0, RootTop, 205.0));
	Put1(TEXT("SM_Cangkir"), -330.0, -330.0, RootTop + 52.0, 30.0, 1.2);
	// Bengkel di samping roda: meja kerja, bilah gagal, dan orang-orangan yang bajunya baju Kakek.
	Solid(Put1(TEXT("SM_MejaKayu"), 1440.0, 1290.0, 0.0, 12.0));
	Put1(TEXT("SM_KotakSurat"), 1520.0, 1180.0, 0.0, 40.0);
	Solid(Put1(TEXT("SM_TumpukGenteng"), 1290.0, 1150.0, 0.0, 20.0));
	Put1(TEXT("SM_KincirOmpong"), 1660.0, 1090.0, 0.0, 200.0, 0.9);
	Solid(Put1(TEXT("SM_Tunggul"), 1390.0, 1450.0, -4.0, 0.0, 0.8));
	Put1(TEXT("SM_Orangan"), 2480.0, 1160.0, 0.0, 250.0);
	Solid(Put1(TEXT("SM_KarungJagung"), 2620.0, 1560.0, 0.0, 65.0));
	Solid(Put1(TEXT("SM_KarungJagung"), 2700.0, 1500.0, 0.0, 10.0));
	// Tempat ibu-ibu mencuci: batu datar, ember, dan jemuran yang lupa diangkat.
	Put1(TEXT("SM_Jemuran"), -1250.0, 960.0, 0.0, 20.0);
	Put1(TEXT("SM_SumurTimba"), -860.0, 1660.0, 0.0, 15.0, 1.3);
	Solid(Put1(TEXT("SM_Batu_A"), -780.0, 1740.0, -30.0, 40.0, 0.9));
	// Rakit tertambat dan perahu tua yang jadi pot, di hilir.
	Put1(TEXT("SM_RakitDrum"), 480.0, 2330.0, Water - 6.0, 12.0);
	Put1(TEXT("SM_Lampion"), 480.0, 2330.0, 130.0, 0.0, 1.1);
	Put1(TEXT("SM_PapanGantung_B"), 480.0, 2330.0, 132.0, 0.0, 0.6);
	Lamps.Add(Glow(Zero + FVector(480.0, 2300.0, 150.0), Candle, 3.6f, 900.0f));
	// Jalan setapak ke kampung di seberang: gapura, tiang listrik, rumah-rumah, sawah, dan kerbau yang tidur berdiri.
	Put1(TEXT("SM_Gapura"), 3000.0, 4480.0, 0.0, 90.0, 1.2);
	Lamps.Add(Glow(Zero + FVector(3000.0, 4420.0, 330.0), Candle, 5.0f, 1300.0f));
	for (int32 Index = 0; Index < 6; ++Index)
	{
		Put1(TEXT("SM_TiangListrik"), 3500.0 - 1350.0 * Index, 5150.0 + 140.0 * FMath::Sin(Index * 1.7), -10.0, 90.0, 1.2);
	}
	const TCHAR* const Homes[] = {TEXT("SM_RumahWargaA"), TEXT("SM_RumahWargaB"), TEXT("SM_RumahWargaC")};
	const FVector HomeSpots[] = {FVector(1500.0, 6300.0, 10.0), FVector(-350.0, 6900.0, 10.0), FVector(4300.0, 6500.0, 10.0), FVector(-2700.0, 6400.0, 10.0), FVector(-4700.0, 7300.0, 20.0)};
	for (int32 Index = 0; Index < int32(UE_ARRAY_COUNT(HomeSpots)); ++Index)
	{
		const FVector& Home = HomeSpots[Index];
		Put1(Homes[Index % 3], Home.X, Home.Y, Home.Z, 255.0 + 17.0 * Index, 1.2);
		Glow(Zero + Home + FVector(60.0, -560.0, 230.0), Candle, 5.0f, 1000.0f);
	}
	// Dua petak padi: yang satu masih hijau, yang satu sudah boleh dipanen.
	for (const bool bRipe : {false, true})
	{
		TArray<FTransform> Rows;
		for (int32 Index = 0; Index < 98; ++Index)
		{
			const FVector Spot(-2250.0 + (bRipe ? 1980.0 : 0.0) + 122.0 * (Index % 14), 4960.0 + 108.0 * (Index / 14) + 30.0 * FMath::Sin(Index * 2.3), 1200.0);
			FHitResult Ground;
			if (GetWorld()->LineTraceSingleByChannel(Ground, Zero + Spot, Zero + Spot - FVector(0.0, 0.0, 1600.0), ECC_Visibility))
			{
				Rows.Add(FTransform(FRotator(0.0, 90.0 * (Index % 4), 0.0), Ground.ImpactPoint, FVector(1.0, 1.0, 1.1 + 0.15 * FMath::Sin(Index * 1.7))));
			}
		}
		PutMany(bRipe ? TEXT("SM_PadiEmas") : TEXT("SM_Padi"), Rows, false);
	}
	Put1(TEXT("SM_Orangan"), -900.0, 5000.0, 0.0, 280.0, 1.2);
	Put1(TEXT("SM_Kerbau"), 900.0, 4720.0, 0.0, 200.0);
	Put1(TEXT("SM_KerbauKepala"), 900.0, 4720.0, 0.0, 200.0);
	Put1(TEXT("SM_Bedeng"), 1900.0, 5000.0, 0.0, 95.0, 1.2);
	for (int32 Index = 0; Index < 5; ++Index)
	{
		// Umbul pesta kampung, menuntun mata ke arah balai. Talinya direntang di antara dua bambu.
		const double Turn = 8.0 * Index, West = -2300.0 - 640.0 * Index, North = 4820.0 + 60.0 * Index;
		Put1(TEXT("SM_Umbul"), West, North, 340.0, Turn, 1.05);
		Put1(TEXT("SM_KitiranTiang"), West + 318.0 * FMath::Cos(FMath::DegreesToRadians(Turn)), North + 318.0 * FMath::Sin(FMath::DegreesToRadians(Turn)), 0.0, 90.0 + Turn);
	}
	// Lampu-lampu bengkel: mati sampai rodanya berputar.
	for (const FVector& Post : {FVector(1560.0, 2010.0, 0.0), FVector(2230.0, 2010.0, 0.0), FVector(2850.0, 1960.0, 0.0), FVector(3150.0, 1960.0, 0.0)})
	{
		Put1(TEXT("SM_TiangLampion"), Post.X, Post.Y, Post.Z, 180.0);
		Lamps.Add(Glow(Zero + Post + FVector(0.0, 0.0, 250.0), Candle, 0.0f, 900.0f));
	}
	FarLights(Zero + FVector(0.0, 0.0, 4594.0), false);

	Guard = Put(TEXT("SM_WargaA"), Spot(0.0, 4900.0, 0.0), true);
	GuardLamp = Glow(Zero, FLinearColor(1.0f, 0.93f, 0.75f), 7.0f, 700.0f);
	for (int32 Index = 0; Index < int32(UE_ARRAY_COUNT(FlyShy)); ++Index)
	{
		Flies.Add(Soft(FLinearColor(1.5f, 3.2f, 0.45f)));
	}
	for (int32 Index = 0; Index < 5; ++Index)
	{
		Bats.Add(Put(TEXT("SM_Kelelawar"), FTransform(Zero), true));
		for (int32 Side = 0; Side < 2; ++Side)
		{
			Bats.Add(Put(TEXT("SM_KelelawarSayap"), FTransform(Zero), true));
		}
	}
}

void ARdtConfluence::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	Time += DeltaTime;
	UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	if (House->bScene && House->Confluence.Stage >= EConfluence::Scale)
	{
		// Selama adegan aturannya berhenti, tetapi rodanya tidak.
		House->Confluence.Turn = FMath::Fmod(House->Confluence.Turn + 22.0 * DeltaTime, 360.0);
	}
	for (UBoxComponent* Edge : Edges)
	{
		// Rumahnya tidak dibawa masuk air. Tanpa rumah, tepinya terbuka.
		if (const ECollisionEnabled::Type Want = House->bCarried ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision; Edge->GetCollisionEnabled() != Want)
		{
			Edge->SetCollisionEnabled(Want);
		}
	}
	Shine(DeltaTime);
	MoveWater(DeltaTime);
	MoveCrow(DeltaTime);
	MoveBuds(DeltaTime);
	MoveWheel(DeltaTime);
	MoveLife(DeltaTime);
}

void ARdtConfluence::Shine(float DeltaTime)
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FConfluenceSim& Sim = House->Confluence;
	const ADamarCharacter* Damar = House->Damar.Get();
	const AHouseCarried* Carried = House->House.Get();
	if (!Damar || !Carried)
	{
		return;
	}
	const bool bBears = House->bCarried;
	const FVector Ahead = Damar->GetActorForwardVector();
	Window->SetVisibility(bBears);
	Window->SetWorldLocationAndRotation(Carried->GetActorLocation() + Ahead * 45.0 + FVector(0.0, 0.0, 14.0), (Ahead - FVector(0.0, 0.0, 0.16)).Rotation());
	Back->SetWorldLocation(Damar->GetActorLocation() + (bBears ? Ahead * -170.0 : FVector(0.0, Sim.Stage == EConfluence::Roots ? 190.0 : -190.0, 0.0)) + FVector(0.0, 0.0, 130.0));

	const FVector Eye = Zero + Sim.Eye, Way = Sim.GetWay();
	const bool bOn = !bBears && !House->bScene && !Sim.Eye.IsNearlyZero();
	if (bOn)
	{
		FHitResult Struck;
		FCollisionQueryParams Query;
		Query.AddIgnoredActor(Damar);
		Query.AddIgnoredActor(Carried);
		FVector End = Eye + Way * 5600.0, Up = -Way;
		if (GetWorld()->LineTraceSingleByChannel(Struck, Eye, End, ECC_Visibility, Query))
		{
			End = Struck.ImpactPoint;
			Up = Struck.ImpactNormal;
		}
		const bool bWet = (Way.Z < -0.01) && (End.Z < Zero.Z + Water);
		if (bWet)
		{
			End = Eye + Way * ((Zero.Z + Water - Eye.Z) / Way.Z);
			Up = FVector::UpVector;
		}
		SpotNow = Shown < 0.05 ? End : RdtMath::Ease(SpotNow, End, DeltaTime, 26.0f);
		SpotUp = Up;
	}
	// Tanpa yang memegang kacanya, sorotnya tetap di situ, cuma redup.
	Shown = RdtMath::Ease(Shown, bOn ? Sim.bLens ? 1.0 : 0.55 : 0.0, double(DeltaTime), 8.0);
	const bool bShow = Shown > 0.03;
	for (UStaticMeshComponent* Part : {Beam.Get(), Pool.Get(), Glare.Get()})
	{
		Part->SetVisibility(bShow);
	}
	Lamp->SetVisibility(bShow);
	if (bShow)
	{
		const FVector Along = SpotNow - Eye;
		const double Long = FMath::Max(50.0, Along.Size());
		const double Wide = FMath::Min(1.0, Long / 420.0) * Sim.GetSpread() / 50.0;
		Beam->SetWorldTransform(FTransform(Along.ToOrientationQuat(), Eye, FVector(Long / 100.0, Wide * 0.8 * Shown, Wide * 0.8 * Shown)));
		Pool->SetWorldTransform(FTransform(FQuat::FindBetweenNormals(FVector::UpVector, SpotUp), SpotNow + SpotUp * 6.0, FVector(Sim.GetSpread() / 50.0 * Shown)));
		if (const APlayerController* Player = Cast<APlayerController>(Damar->GetController()); Player && Player->PlayerCameraManager)
		{
			const FVector Toward = (Player->PlayerCameraManager->GetCameraLocation() - Eye).GetSafeNormal();
			Glare->SetWorldTransform(FTransform(FQuat::FindBetweenNormals(FVector::UpVector, Toward), Eye + Toward * 14.0, FVector(0.6 * Shown * (1.0 + 0.05 * FMath::Sin(Time * 7.0) * FMath::Sin(Time * 2.3)))));
		}
		const double Lead = FMath::Min(420.0, Long * 0.45), Left = FMath::Max(120.0, Long - Lead);
		Lamp->SetWorldLocationAndRotation(Eye + Along.GetSafeNormal() * Lead, Along.ToOrientationQuat());
		Lamp->SetOuterConeAngle(float(FMath::RadiansToDegrees(FMath::Atan2(Sim.GetSpread(), Left))));
		Lamp->SetIntensity(float(9.0 * Shown));
	}
	// Bilah yang kena cahaya membalas dengan kilau, kelihatan dari kedua layar.
	for (int32 Index = 0; Index < FConfluenceSim::Blades; ++Index)
	{
		const FVector Here = Index == 0 ? Sim.GetFloater() : FConfluenceSim::GetBlade(Index);
		const bool bGone = Sim.Blade >> Index & 1, bShines = !bGone && bOn && Sim.IsLit(FConfluenceSim::GetBlade(Index));
		Blades[Index]->SetVisibility(!bGone);
		Glints[Index]->SetVisibility(bShines);
		const FRotator Lies = Index == 0 ? FRotator(78.0 + 5.0 * FMath::Sin(Time * 1.7), FMath::RadiansToDegrees(Sim.Swirl), 0.0) : Index == 1 ? FRotator(38.0, 20.0, 0.0) : FRotator(64.0, 90.0, 0.0);
		Blades[Index]->SetWorldTransform(FTransform(Lies, Zero + Here));
		if (bShines)
		{
			const FVector Toward = (Eye - Zero - Here).GetSafeNormal();
			Glints[Index]->SetWorldTransform(FTransform(FQuat::FindBetweenNormals(FVector::UpVector, Toward), Zero + Here + Toward * 40.0, FVector(1.5 + 0.7 * FMath::Sin(Time * 9.0))));
		}
	}
}

void ARdtConfluence::MoveWater(float DeltaTime)
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FConfluenceSim& Sim = House->Confluence;
	const int32 Which = Sim.Stage <= EConfluence::Log ? 0 : Sim.Stage < EConfluence::Scale ? 1 : 2;
	const FVector Hang = Zero + ScaleNear;
	// Jembatannya berayun di porosnya. Lengan embernya di ujung dekat.
	const FVector Pivot = Hang + FVector(0.0, ScaleLong * 0.5, 0.0);
	const FQuat Sway(FVector::XAxisVector, FMath::DegreesToRadians(Sim.Tilt));
	Bridge->SetWorldLocationAndRotation(Pivot, Sway);
	const FVector Arm = Pivot + Sway.RotateVector(FVector(-150.0, -ScaleLong * 0.5 + 20.0, -6.0));
	Bucket->SetWorldLocationAndRotation(Arm, FRotator(0.0, 0.0, 3.0 * FMath::Sin(Time * 1.6)));
	Fill->SetVisibility(Sim.Level > 0.03);
	Fill->SetWorldTransform(FTransform(FQuat::Identity, Arm + FVector(0.0, 0.0, FMath::Lerp(-160.0, -76.0, Sim.Level)), FVector(0.9 + 0.12 * Sim.Level, 0.9 + 0.12 * Sim.Level, 1.0)));
	for (int32 Index = 0; Index < Streams.Num(); ++Index)
	{
		const double Flow = Index == Which && !House->bCarried ? Sim.Flow : 0.0;
		const double Long = Index == 2 ? Spouts[2].Z + Zero.Z - Arm.Z + FMath::Lerp(160.0, 76.0, Sim.Level) : Index == 1 ? 190.0 : Spouts[0].Z - Water;
		Streams[Index]->SetVisibility(Flow > 0.03);
		Streams[Index]->SetWorldTransform(FTransform(FRotator(0.0, 40.0 * FMath::Sin(Time * 3.0), 0.0), Zero + Spouts[Index], FVector(0.4 + 1.1 * Flow, 0.4 + 1.1 * Flow, FMath::Max(0.1, Long / 100.0))));
		if (Flow > 0.1 && Drip <= 0.0)
		{
			ARdtPuffs::Splash(GetWorld(), Zero + Spouts[Index] - FVector(0.0, 0.0, Long), 30.0f, 4, float(6.0 + 8.0 * Flow), float(90.0 + 120.0 * Flow));
		}
	}
	Drip = Drip <= 0.0 ? 0.14 : Drip - DeltaTime;
	if (PourSound)
	{
		PourSound->SetVolumeMultiplier(FMath::Max(0.001f, float(0.34 * Sim.Flow) * RdtAsset::GetRoom()));
	}
	if (RiverSound)
	{
		RiverSound->SetVolumeMultiplier(FMath::Max(0.001f, 0.34f * RdtAsset::GetRoom()));
	}
	Tap->SetWorldRotation(FRotator(-400.0 * Sim.Want, 0.0, 0.0));

	const FVector Body = Zero + Sim.GetLog();
	Log->SetVisibility(Sim.Stage <= EConfluence::Crow);
	Log->SetWorldLocationAndRotation(Body + FVector(0.0, 0.0, 3.0 * FMath::Sin(Time * 1.9)), FQuat(FVector::ZAxisVector, FMath::DegreesToRadians(90.0)) * FQuat(FVector::XAxisVector, FMath::DegreesToRadians(18.0 * Sim.Lean)));
	Whirl->SetWorldLocationAndRotation(Zero + Sim.GetWhirl() + FVector(0.0, 0.0, 2.0), FRotator(0.0, FMath::RadiansToDegrees(Time * 0.95), 0.0));
	Gaff->SetVisibility(!Sim.bHook || Pole.IsSet());
	Gaff->SetWorldTransform(Pole.Get(FTransform(FRotator(14.0, 118.0, 0.0), Zero + Hook + FVector(0.0, 0.0, 34.0))));
	Rod->SetWorldTransform(FTransform(FRotator(3.0 * FMath::Sin(Time * 1.1), 20.0, 0.0), Zero + FConfluenceSim::GetDecoy(1) - FVector(190.0, 60.0, 190.0)));
	const double Tip = FMath::SmoothStep(0.0, 1.0, Sim.Blade & 4 ? 1.0 : Sim.Lever);
	Cart->SetWorldLocationAndRotation(Zero + FConfluenceSim::GetCart(), FRotator(58.0 * Tip, 0.0, 0.0));
	const bool bHangs = Sim.Stage == EConfluence::Roots && Sim.bBusy && House->House.IsValid();
	Rope->SetVisibility(bHangs);
	if (bHangs)
	{
		// Dari katrol di dahan ke bubungan rumahnya.
		const FVector Top = Zero + FVector(0.0, 330.0, RootTop + 505.0), Low = House->House->GetActorLocation() + FVector(0.0, 0.0, 42.0);
		Rope->SetWorldTransform(FTransform((Low - Top).ToOrientationQuat(), Top, FVector((Low - Top).Size() / 100.0, 1.0, 1.0)));
	}
}

void ARdtConfluence::MoveCrow(float DeltaTime)
{
	const FConfluenceSim& Sim = GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Confluence;
	const bool bHunts = Sim.Stage == EConfluence::Crow && Sim.bBusy;
	const FVector Nest = FConfluenceSim::GetBlade(1) + FVector(-70.0, -40.0, 6.0);
	const FVector Goal = Zero + (bHunts ? Sim.GetCrow() : Nest);
	FVector Here = RdtMath::Ease(LastCrow, Goal, DeltaTime, bHunts && Sim.CrowWait < 0.45 ? 30.0f : 6.0f);
	const FVector Move = (Here - LastCrow) / FMath::Max(DeltaTime, 0.004f);
	LastCrow = Here;
	const FVector Look = Move.Size2D() > 60.0 ? Move : Zero + Sim.GetClimber() - Here;
	CrowYaw += FMath::Clamp(FRotator::NormalizeAxis(Look.Rotation().Yaw - CrowYaw), -480.0 * DeltaTime, 480.0 * DeltaTime);
	Flap = RdtMath::Ease(Flap, Move.Size() > 60.0 || (bHunts && Sim.IsCalling()) ? 1.0 : 0.0, double(DeltaTime), 9.0);
	const double Beat = FMath::Sin(Time * 21.0);
	const FTransform Body(FRotator(bHunts && Sim.IsCalling() ? 14.0 * FMath::Sin(Time * 26.0) : 3.0 * FMath::Sin(Time * 2.3), CrowYaw, 0.0), Here + FVector(0.0, 0.0, Flap * 5.0 * FMath::Cos(Time * 21.0)), FVector(1.7));
	Crow->SetWorldTransform(Body);
	for (int32 Side = 0; Side < 2; ++Side)
	{
		const double Sign = Side ? -1.0 : 1.0;
		const FQuat Fold(FVector::ZAxisVector, FMath::DegreesToRadians(Sign * 74.0 * (1.0 - Flap)));
		const FQuat Lift(FVector::XAxisVector, FMath::DegreesToRadians(Sign * (Flap * (12.0 + 48.0 * Beat) - 26.0 * (1.0 - Flap))));
		Wings[Side]->SetWorldTransform(FTransform(Lift * Fold, FVector(4.0, Sign * 11.0, 29.0), FVector(1.0, Sign, 1.0)) * Body);
	}
}

void ARdtConfluence::MoveBuds(float DeltaTime)
{
	const FConfluenceSim& Sim = GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Confluence;
	for (int32 Index = 0; Index < FConfluenceSim::Buds; ++Index)
	{
		const FConfluenceSim::FBud& Bud = Sim.Bud[Index];
		const FVector Here = Zero + FVector(FVector2D(FConfluenceSim::GetBud(Index)), Water);
		Bloom[Index] = RdtMath::Ease(Bloom[Index], Bud.bOpen ? 1.0 : 0.0, double(DeltaTime), 9.0);
		// Hampir menutup: kelopaknya gemetar dulu.
		const double Shake = Bud.bOpen && Bud.Left < 2.2 ? 6.0 * (1.0 - Bud.Left / 2.2) * FMath::Sin(Time * 34.0) : 0.0;
		const double Warm = Bud.Warm / FConfluenceSim::WarmTime;
		Shut[Index]->SetVisibility(Bloom[Index] < 0.95);
		Open[Index]->SetVisibility(Bloom[Index] > 0.05);
		Shut[Index]->SetWorldTransform(FTransform(FRotator(0.0, 70.0 * Index, 5.0 * Warm * FMath::Sin(Time * 24.0)), Here, FVector(FMath::Max(0.02, (1.0 - Bloom[Index]) * 1.5 * (1.0 + 0.15 * Warm)))));
		Open[Index]->SetWorldTransform(FTransform(FRotator(Shake, 70.0 * Index, Shake * 0.6), Here + FVector(0.0, 0.0, 1.5 * FMath::Sin(Time * 1.4 + Index)), FVector(FMath::Max(0.02, Bloom[Index]))));
		if (const ECollisionEnabled::Type Want = Bud.bOpen ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision; Pads[Index]->GetCollisionEnabled() != Want)
		{
			Pads[Index]->SetCollisionEnabled(Want);
		}
	}
}

void ARdtConfluence::MoveWheel(float DeltaTime)
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FConfluenceSim& Sim = House->Confluence;
	const FTransform Whole(FRotator(-Sim.Turn, 0.0, 0.0), Zero + WheelHub);
	Turner->SetWorldTransform(Whole);
	for (int32 Index = 0; Index < FConfluenceSim::Blades; ++Index)
	{
		Nailed[Index]->SetVisibility(Sim.Nail[Index] > 0.0);
		const double Angle = FConfluenceSim::GetGap(Index) * 360.0 / FConfluenceSim::Paddles, Turned = FMath::DegreesToRadians(Angle);
		const double Loose = Sim.Nail[Index] < 1.0 ? 7.0 * FMath::Sin(Time * 17.0) * (1.0 - Sim.Nail[Index]) : 0.0;
		Nailed[Index]->SetWorldTransform(FTransform(FRotator(-Angle + Loose, 0.0, 0.0), FVector(FMath::Sin(Turned), 0.0, FMath::Cos(Turned)) * 399.0) * Whole);
	}
	const bool bRuns = Sim.Stage >= EConfluence::Scale;
	const double Fast = bRuns ? 22.0 : FMath::Abs(Sim.Spin);
	if (WheelSound)
	{
		WheelSound->SetVolumeMultiplier(FMath::Max(0.001f, float(FMath::Min(0.5, Fast / 46.0)) * RdtAsset::GetRoom()));
		WheelSound->SetPitchMultiplier(float(0.6 + Fast / 90.0));
	}
	// Ketukan kayunya yang dulu selalu terdengar dari halaman: tok, tiap satu bilah lewat.
	Knock += Fast * DeltaTime / 30.0;
	if (Knock >= 1.0)
	{
		Knock -= 1.0;
		RdtAsset::Vary(GetWorld(), TEXT("bentur_kayu"), 3, bRuns ? 0.22f : 0.14f, 0.0f, 0.62f);
	}
	Lit = RdtMath::Ease(Lit, bRuns ? 1.0 : 0.0, double(DeltaTime), 0.9);
	for (int32 Index = 2; Index < Lamps.Num(); ++Index)
	{
		// Menyala satu per satu ke arah jembatannya.
		const double Now = FMath::SmoothStep(0.18 * (Index - 2), 0.18 * (Index - 2) + 0.3, Lit);
		Lamps[Index]->SetIntensity(float(5.2 * Now * (1.0 + 0.06 * FMath::Sin(Time * 6.0 + Index * 2.0))));
	}
}

void ARdtConfluence::MoveLife(float DeltaTime)
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FConfluenceSim& Sim = House->Confluence;
	const ADamarCharacter* Damar = House->Damar.Get();
	if (!Damar)
	{
		return;
	}
	const FVector Him = Damar->GetActorLocation();
	const APlayerController* Player = Cast<APlayerController>(Damar->GetController());
	const FVector Seen = Player && Player->PlayerCameraManager ? Player->PlayerCameraManager->GetCameraLocation() : Him;
	// Kunang-kunang: berkerumun di alang-alang dekat jalan berikutnya, dan minggir kalau didekati.
	static const FVector Swarms[] = {FVector(-420.0, 420.0, 110.0), FVector(520.0, 900.0, 90.0), FVector(-1500.0, 900.0, 80.0), FVector(-2150.0, 620.0, 90.0), FVector(2300.0, 1500.0, 110.0), FVector(3350.0, 1700.0, 90.0)};
	for (int32 Index = 0; Index < Flies.Num(); ++Index)
	{
		const double Seed = Index * 7.31, Slow = Time * (0.32 + 0.05 * (Index % 5));
		FVector Here = Zero + Swarms[Index % UE_ARRAY_COUNT(Swarms)] + FVector(190.0 * FMath::Sin(Slow + Seed), 190.0 * FMath::Sin(Slow * 1.31 + Seed * 2.0), 55.0 * FMath::Sin(Slow * 1.7 + Seed));
		const FVector Off = Here - Him;
		FlyShy[Index] = RdtMath::Ease(FlyShy[Index], FMath::Clamp(1.0 - Off.Size2D() / 260.0, 0.0, 1.0), double(DeltaTime), 2.2);
		Here += FVector(FVector2D(Off).GetSafeNormal() * 210.0, 90.0) * FlyShy[Index];
		const double Blink = FMath::Max(0.0, FMath::Sin(Time * 1.6 + Seed * 3.0));
		const FVector Toward = (Seen - Here).GetSafeNormal();
		Flies[Index]->SetWorldTransform(FTransform(FQuat::FindBetweenNormals(FVector::UpVector, Toward), Here, FVector(0.015 + 0.10 * Blink)));
	}
	// Kelelawar buah pulang-pergi ke beringin.
	for (int32 Index = 0; Index * 3 < Bats.Num(); ++Index)
	{
		const double Slow = Time * (0.34 + 0.03 * Index) + Index * 1.9;
		const FVector Mid(500.0 * Index - 900.0, 900.0, 1500.0 + 110.0 * Index), Half(1700.0, 1100.0, 160.0);
		const FVector Here = Mid + Half * FVector(FMath::Sin(Slow), FMath::Sin(Slow * 2.0) * 0.6, FMath::Sin(Slow * 3.0));
		const FVector Next = Mid + Half * FVector(FMath::Sin(Slow + 0.05), FMath::Sin((Slow + 0.05) * 2.0) * 0.6, FMath::Sin((Slow + 0.05) * 3.0));
		const FTransform Body((Next - Here).Rotation(), Zero + Here, FVector(2.2));
		Bats[Index * 3]->SetWorldTransform(Body);
		for (int32 Side = 0; Side < 2; ++Side)
		{
			const double Sign = Side ? -1.0 : 1.0;
			Bats[Index * 3 + 1 + Side]->SetWorldTransform(FTransform(FQuat(FVector::XAxisVector, FMath::DegreesToRadians(Sign * 48.0 * FMath::Sin(Time * 15.0 + Index))), FVector::ZeroVector, FVector(1.0, Sign, 1.0)) * Body);
		}
	}
	// Peronda: bolak-balik di jalan seberang, berhenti di ujung untuk menyenter ke sungai.
	const double Trip = FMath::Fmod(Time, 124.0), Go = Trip < 54.0 ? Trip / 54.0 : Trip < 62.0 ? 1.0 : Trip < 116.0 ? 1.0 - (Trip - 62.0) / 54.0 : 0.0;
	const bool bStands = (Trip > 54.0 && Trip < 62.0) || Trip > 116.0;
	const FVector Walks = Zero + FVector(FMath::Lerp(2700.0, -2100.0, Go), 4760.0, bStands ? 0.0 : 4.0 * FMath::Abs(FMath::Sin(Time * 5.0)));
	const double Faces = bStands ? -90.0 : Trip < 54.0 ? 180.0 : 0.0;
	Guard->SetWorldLocationAndRotation(Walks, FRotator(0.0, Faces, bStands ? 0.0 : 2.5 * FMath::Sin(Time * 5.0)));
	GuardLamp->SetWorldLocation(Walks + FRotator(0.0, Faces + (bStands ? 26.0 * FMath::Sin(Time * 0.9) : 0.0), 0.0).RotateVector(FVector(210.0, 20.0, 70.0)));
	// Ikan masnya mondar-mandir di bawah kilau yang menipu. Kalau Damar tercebur, ia yang mengantar.
	const TOptional<FVector> Prey = Damar->GetOut() == EOut::River ? TOptional<FVector>(Him) : TOptional<FVector>(Zero + FConfluenceSim::GetDecoy(0) + FVector(150.0 * FMath::Sin(Time * 0.5), 90.0 * FMath::Cos(Time * 0.7), 0.0));
	Fish.Step(DeltaTime, Time, Zero.Z + Water, Prey);
	const FTransform Body(FRotator(Fish.Pitch, Fish.Yaw + 7.0 * FMath::Sin(Fish.Wag), 0.0), Fish.Pos, FVector(1.9));
	FishBody->SetWorldTransform(Body);
	FishTail->SetWorldTransform(FTransform(FRotator(0.0, 24.0 * FMath::Sin(Fish.Wag - 0.8), 0.0), FVector(-44.0, 0.0, 0.0)) * Body);
}
