#include "RdtNight.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HouseCarried.h"
#include "HouseStateSubsystem.h"
#include "OutsideView.h"
#include "RdtCharacters.h"
#include "RdtFolk.h"
#include "RdtHill.h"
#include "RdtPad.h"
#include "RdtPlaces.h"
#include "RdtPuffs.h"
#include "RdtScatter.h"
#include "RdtSound.h"
#include "RdtTitip.h"
#include "RdtValley.h"
#include "RdtVillage.h"
#include "RumahDiTangan.h"
#include "WaterGate.h"

const FVector ARdtNight::BusStop(-6520.0, 60.0, 0.0);
const FVector ARdtNight::Gate(-820.0, 0.0, 0.0);
const FVector ARdtNight::Board(120.0, -255.0, 0.0);
const FVector ARdtNight::Laundry(260.0, 372.0, 0.0);
const FVector ARdtNight::Basket(860.0, -850.0, 330.0);
const FVector ARdtNight::Ramp(129.0, 150.0, 0.0);

namespace
{
	/** Yang tetap dipakai dari halaman siang: isi pagarnya. */
	const FBox2D Yard(FVector2D(-985.0, -900.0), FVector2D(2600.0, 900.0));

	bool IsOutdoors(const FVector& Spot) { return Spot.X < 40000.0 && FMath::Abs(Spot.Y) < 100000.0 && Spot.X > -100000.0; }
}

ARdtNight::ARdtNight()
{
	// Papannya bergerak sebelum orangnya, supaya kakinya tidak tertinggal.
	PrimaryActorTick.TickGroup = TG_PrePhysics;
}

ARdtNight* ARdtNight::Find(const UWorld* World)
{
	for (ARdtNight* Found : TActorRange<ARdtNight>(World))
	{
		return Found;
	}
	return nullptr;
}

ARdtNight* ARdtNight::Build(UWorld* World)
{
	if (ARdtNight* Found = Find(World))
	{
		return Found;
	}
	ARdtNight* Made = World->SpawnActor<ARdtNight>();
	AOutsideView::Join(*Made);
	return Made;
}

void ARdtNight::HideDay()
{
	int32 Hidden = 0, Kept = 0;
	for (AActor* Actor : TActorRange<AActor>(GetWorld()))
	{
		if (Actor == this || Actor->IsA<ARdtPlace>() || Actor->IsA<AHouseCarried>() || Actor->IsA<APawn>())
		{
			continue;
		}
		if (Actor->IsA<ARdtVillage>() || Actor->IsA<ARdtFolk>() || Actor->IsA<ARdtHill>() || Actor->IsA<ARdtTitip>() || Actor->IsA<ARdtGarden>())
		{
			DayThings.Add(Actor);
			Actor->SetActorHiddenInGame(true);
			Actor->SetActorEnableCollision(false);
			++Hidden;
			continue;
		}
		if (Actor->IsA<ARdtValley>())
		{
			// Lembahnya hilang, tetapi tiang tempat Pak Jago bertengger juga miliknya.
			DayThings.Add(Actor);
			Actor->SetActorEnableCollision(false);
			for (UPrimitiveComponent* Part : TInlineComponentArray<UPrimitiveComponent*>(Actor))
			{
				const UStaticMeshComponent* Mesh = Cast<UStaticMeshComponent>(Part);
				// Tangga tali dan lubang di langit-langit dapur juga miliknya. Tanpa keduanya Kirana memanjat udara.
				static const TSet<FString> Stays = {TEXT("SM_AyamAtap"), TEXT("SM_TanggaTali"), TEXT("SM_PintuLoteng"), TEXT("SM_TutupLoteng"), TEXT("SM_Gembok")};
				if (!Mesh || !Stays.Contains(GetNameSafe(Mesh->GetStaticMesh())))
				{
					DayParts.Add(Part);
					Part->SetHiddenInGame(true);
				}
			}
			++Hidden;
			continue;
		}
		if (const ARdtScatter* Many = Cast<ARdtScatter>(Actor))
		{
			// Rumput dalam pagar disalin, sisanya ikut hilang bersama tanahnya.
			TArray<FTransform> Near;
			for (int32 Index = 0; Index < Many->Parts->GetInstanceCount(); ++Index)
			{
				FTransform Spot;
				Many->Parts->GetInstanceTransform(Index, Spot, true);
				if (Yard.IsInside(FVector2D(Spot.GetLocation())) && Spot.GetLocation().X > -860.0 && FMath::Abs(Spot.GetLocation().Y) < 745.0)
				{
					Near.Add(Spot);
				}
			}
			if (Near.Num())
			{
				UInstancedStaticMeshComponent* Part = PutMany(*Many->Parts->GetStaticMesh()->GetName(), Near, false);
				Part->ComponentTags.Reset();
				Part->SetCullDistances(2400, 3200);
			}
			DayThings.Add(Actor);
			Actor->SetActorHiddenInGame(true);
			Actor->SetActorEnableCollision(false);
			++Hidden;
			continue;
		}
		AStaticMeshActor* Thing = Cast<AStaticMeshActor>(Actor);
		const UStaticMeshComponent* Shape = Thing ? Thing->GetStaticMeshComponent() : nullptr;
		if (!Shape || !Shape->GetStaticMesh())
		{
			continue;
		}
		const FBoxSphereBounds Size = Shape->Bounds;
		if (!IsOutdoors(Size.Origin) || (!Actor->ActorHasTag(TEXT("Luar")) && !Actor->GetActorNameOrLabel().Contains(TEXT("Batas")) && !Shape->GetStaticMesh()->GetPathName().StartsWith(TEXT("/Engine"))))
		{
			continue;
		}
		const FString Name = Shape->GetStaticMesh()->GetName();
		const bool bWide = Size.BoxExtent.X > 700.0 || Size.BoxExtent.Y > 700.0;
		const bool bWall = Shape->GetStaticMesh()->GetPathName().StartsWith(TEXT("/Engine"));
		if (Yard.IsInside(FVector2D(Size.Origin)) && Size.Origin.Z > -150.0 && (!bWide || bWall))
		{
			if (Name == TEXT("SM_PapanJual"))
			{
				Sign = Thing;
			}
			else if (Name == TEXT("SM_Pohon_B") && FVector::Dist2D(Actor->GetActorLocation(), FVector(830.0, 560.0, 0.0)) < 40.0)
			{
				Tree = Thing;
			}
			else if (Name == TEXT("SM_Pot") || Name == TEXT("SM_Kotak") || Name == TEXT("SM_KotakSurat") || Name == TEXT("SM_Kursi"))
			{
				Thing->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
				Shaken.Emplace(Thing, Thing->GetActorTransform());
			}
			++Kept;
			continue;
		}
		DayThings.Add(Actor);
		Actor->SetActorHiddenInGame(true);
		Actor->SetActorEnableCollision(false);
		++Hidden;
	}
	UE_LOG(LogRdt, Display, TEXT("RDT_MALAM|disembunyikan %d|dipakai %d"), Hidden, Kept);
}

void ARdtNight::ShowDay()
{
	for (const TWeakObjectPtr<AActor>& Thing : DayThings)
	{
		if (AActor* Actor = Thing.Get())
		{
			Actor->SetActorHiddenInGame(false);
			Actor->SetActorEnableCollision(true);
		}
	}
	for (const TWeakObjectPtr<UPrimitiveComponent>& Thing : DayParts)
	{
		if (UPrimitiveComponent* Part = Thing.Get())
		{
			Part->SetHiddenInGame(false);
		}
	}
	UE_LOG(LogRdt, Display, TEXT("RDT_MALAM|dikembalikan %d benda dan %d bagian"), DayThings.Num(), DayParts.Num());
	DayThings.Reset();
	DayParts.Reset();
}

void ARdtNight::BuildBridge()
{
	for (int32 Index = 0; Index < FBridgeSim::Count; ++Index)
	{
		FPlank Now;
		Now.Rest = FTransform(FRotator(FBridgeSim::GetSlope(Index), 0.0, 0.0), FBridgeSim::GetRest(Index));
		if (!FBridgeSim::IsGone(Index))
		{
			UStaticMeshComponent* Step = Put(FBridgeSim::IsRotten(Index) ? TEXT("SM_PapanLapuk") : Index % 2 ? TEXT("SM_PapanGantung_A") : TEXT("SM_PapanGantung_B"), Now.Rest, true);
			Step->SetCollisionProfileName(TEXT("BlockAllDynamic"));
			Step->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
			Now.Board = Step;
		}
		else
		{
			Now.Board = Put(TEXT("SM_TaliBawah"), Now.Rest, true);
		}
		Now.Ropes = Put(TEXT("SM_TaliGantung"), Now.Rest, true);
		Planks.Add(Now);
	}
	Put(TEXT("SM_TiangGantung"), FTransform(FRotator(0.0, 180.0, 0.0), FVector(FBridgeSim::East + 14.0, 0.0, 0.0)));
	Put(TEXT("SM_TiangGantung"), FTransform(FVector(FBridgeSim::West - 14.0, 0.0, 0.0)));
	Glow(FVector(FBridgeSim::East + 14.0, 0.0, 185.0), Candle, 7.0f, 620.0f);
	Glow(FVector(FBridgeSim::West - 14.0, 0.0, 185.0), Candle, 7.0f, 620.0f);
	Ruin = Put(TEXT("SM_JembatanPutus"), FTransform(FVector(FBridgeSim::East, 0.0, 0.0)));
	Ruin->SetVisibility(false);
	// Tali pegangannya menahan orang di kiri dan kanan, juga di atas celah.
	const double Mid = (FBridgeSim::East + FBridgeSim::West) * 0.5, Half = (FBridgeSim::East - FBridgeSim::West) * 0.5;
	for (const double Side : {-1.0, 1.0})
	{
		Wall(FVector(Mid, Side * 92.0, 40.0), FVector(Half + 40.0, 16.0, 420.0));
		// Corong di kedua ujungnya, supaya tidak ada yang turun di samping tiangnya.
		Wall(FVector(FBridgeSim::East + 90.0, Side * 420.0, 150.0), FVector(24.0, 330.0, 420.0));
		Wall(FVector(FBridgeSim::East + 20.0, Side * 104.0, 150.0), FVector(80.0, 16.0, 420.0));
		Wall(FVector(FBridgeSim::West - 90.0, Side * 1500.0, 150.0), FVector(24.0, 1412.0, 420.0));
		Wall(FVector(FBridgeSim::West - 30.0, Side * 104.0, 150.0), FVector(80.0, 16.0, 420.0));
	}
	for (int32 Side = 0; Side < 2; ++Side)
	{
		SideGates[Side] = Wall(FVector(1355.0, Side ? 772.0 : -772.0, 150.0), FVector(190.0, 16.0, 420.0));
	}
	// Seberang: sebatas tepi jalan bus.
	for (const FVector4d& Edge : {FVector4d(-6700.0, -900.0, 1150.0, 24.0), FVector4d(-6700.0, 900.0, 1150.0, 24.0), FVector4d(-7560.0, 0.0, 24.0, 920.0)})
	{
		Wall(FVector(Edge.X, Edge.Y, 150.0), FVector(Edge.Z, Edge.W, 420.0));
	}
}

void ARdtNight::BuildRoof()
{
	RoofParts.Add(Put(TEXT("SM_TitianAtap"), FTransform(Ramp)));
	RoofParts.Add(Put(TEXT("SM_TumpukGenteng"), FTransform(FRotator(0.0, 24.0, 0.0), Ramp + FVector(20.0, 96.0, 0.0))));
	RoofParts.Add(Put(TEXT("SM_Jerami"), FTransform(FRotator(0.0, 70.0, 0.0), FVector(490.0, 500.0, -4.0), FVector(1.1))));
	RoofParts.Add(Put(TEXT("SM_Jerami"), FTransform(FRotator(0.0, 10.0, 0.0), FVector(1330.0, 250.0, -4.0), FVector(1.1))));

	// Dua bidang atap yang bisa diinjak, dan titiannya. Bentuk atapnya sendiri satu mesh bersama dinding, jadi tubuhnya dibuat terpisah.
	const double Pitch = FRoofSim::GetPitch(), Slant = FMath::Sqrt(FMath::Square(FRoofSim::HalfX) + FMath::Square(FRoofSim::Ridge - FRoofSim::Eave));
	auto Slab = [this](const FVector& Low, const FVector& High, double HalfY)
	{
		const FVector Way = High - Low, Up = (Way ^ FVector(0.0, Way.X > 0.0 ? -1.0 : 1.0, 0.0)).GetSafeNormal();
		const FVector Lift = Up.Z > 0.0 ? Up : -Up;
		UBoxComponent* Box = Wall((Low + High) * 0.5 - Lift * 9.0, FVector(Way.Size() * 0.5, HalfY, 9.0), Way.Rotation(), true);
		Box->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
		RoofBoxes.Add(Box);
	};
	const FVector Top(FRoofSim::MidX, 0.0, FRoofSim::Ridge + 7.0), Fall(FRoofSim::HalfX, 0.0, FRoofSim::Ridge - FRoofSim::Eave);
	Slab(Top + FVector(-Fall.X, 0.0, -Fall.Z), Top, FRoofSim::HalfY);
	Slab(Top + FVector(Fall.X, 0.0, -Fall.Z), Top, FRoofSim::HalfY);
	Slab(Ramp + FVector(-8.0, 0.0, 0.0), Ramp + FVector(502.0, 0.0, 394.0), 46.0);
	UE_LOG(LogRdt, Verbose, TEXT("RDT_ATAP|%.1f derajat|%.0f cm"), Pitch, Slant);

	for (int32 Index = 0; Index < FRoofSim::Count; ++Index)
	{
		const FVector Spot = FRoofSim::GetLeak(Index) + FVector(0.0, 0.0, 5.0);
		const FTransform Where(FRotator(-Pitch, Spot.X < FRoofSim::MidX ? 180.0 : 0.0, 0.0), Spot);
		Leaks.Add(Put(TEXT("SM_GentengGeser"), Where, true));
		Patches.Add(Put(TEXT("SM_GentengRapi"), Where, true));
		Leaks.Last()->SetVisibility(false);
		Patches.Last()->SetVisibility(false);
	}
	// Lampu badai di bubungan: tempat kerjanya kelihatan, dan dari jembatan Kirana melihat ada orang di atas.
	RoofParts.Add(Put(TEXT("SM_LampuKincir"), FTransform(FRotator::ZeroRotator, FVector(FRoofSim::MidX, 40.0, FRoofSim::Ridge + 8.0), FVector(0.12))));
	Glow(FVector(FRoofSim::MidX, 40.0, FRoofSim::Ridge + 95.0), Candle, 9.0f, 900.0f);
}

void ARdtNight::BuildValley()
{
	// Dasar lembahnya kelihatan dari jembatan: sungai, hutan, dan beberapa rumah yang lampunya masih menyala.
	const auto River = [](double Y) { return -3300.0 + 520.0 * FMath::Sin(Y / 1900.0 + 0.6) + 190.0 * FMath::Sin(Y / 730.0); };
	const auto Rise = [&River](double X, double Y) { return -1500.0 + 300.0 * (1.0 - FMath::Exp(-FMath::Pow(FMath::Max(FMath::Abs(X - River(Y)) - 330.0, 0.0) / 1100.0, 1.7))); };
	Put(TEXT("SM_TanahLembah"), FTransform::Identity)->SetCastShadow(false);
	Put(TEXT("SM_AirLembah"), FTransform::Identity)->SetCastShadow(false);
	Put(TEXT("SM_AirTerjunLembah"), FTransform(FRotator(0.0, 0.0, 0.0), FVector(-1030.0, -1500.0, 60.0)))->SetCastShadow(false);
	const FRandomStream Dice(505);
	TArray<FTransform> Woods[2], Bushes, Stones, Pillars[2];
	// Tiang batunya berdiri agak jauh dari jembatan, di kedua sisinya. Yang tinggi puncaknya hampir sejajar mata.
	static const FVector Stacks[] = {{-2050.0, -1250.0, 1.02}, {-4350.0, -1500.0, 0.92}, {-2750.0, -2700.0, 1.12}, {-4500.0, 1350.0, 0.98}, {-2300.0, 1700.0, 0.9}, {-1950.0, 3300.0, 1.1}, {-4100.0, 3100.0, 1.05}, {-4250.0, -3900.0, 1.15}};
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(Stacks); ++Index)
	{
		const FVector& One = Stacks[Index];
		const double High = Index % 2 ? 1080.0 : 1500.0, Base = Rise(One.X, One.Y) - 60.0;
		Pillars[Index % 2].Add(FTransform(FRotator(0.0, 77.0 * Index, 0.0), FVector(One.X, One.Y, Base), FVector(One.Z)));
		const FVector Top(One.X, One.Y, Base + (High + 22.0) * One.Z);
		Woods[Index % 2].Add(FTransform(FRotator(0.0, 51.0 * Index, 3.0), Top, FVector(0.72)));
		Bushes.Add(FTransform(FRotator(0.0, 90.0 * Index, 0.0), Top + FVector(52.0, -34.0, -12.0), FVector(0.7)));
		Bushes.Add(FTransform(FRotator(0.0, 40.0 * Index, 0.0), Top + FVector(-46.0, 48.0, -14.0), FVector(0.55)));
	}
	for (int32 Index = 0; Index < 230; ++Index)
	{
		const double X = Dice.FRandRange(-5250.0, -1350.0), Y = Dice.FRandRange(-6500.0, 6500.0);
		if (FMath::Abs(X - River(Y)) < 520.0)
		{
			continue;
		}
		const FTransform Spot(FRotator(0.0, Dice.FRandRange(0.0, 360.0), 0.0), FVector(X, Y, Rise(X, Y) - 30.0), FVector(Dice.FRandRange(0.9, 1.6)));
		(Index % 7 == 0 ? Stones : Index % 3 == 0 ? Bushes : Woods[Index % 2]).Add(Spot);
	}
	PutMany(TEXT("SM_TiangBatu_A"), Pillars[0], false);
	PutMany(TEXT("SM_TiangBatu_B"), Pillars[1], false);
	for (UInstancedStaticMeshComponent* Part : {PutMany(TEXT("SM_Pohon_A"), Woods[0], false), PutMany(TEXT("SM_Pohon_B"), Woods[1], false), PutMany(TEXT("SM_Semak_A"), Bushes, false), PutMany(TEXT("SM_Batu_B"), Stones, false)})
	{
		Part->SetCastShadow(false);
	}
	// Kampung hilir di tepi sungai.
	static const FVector Homes[] = {{-2560.0, 900.0, 200.0}, {-2380.0, 1330.0, 150.0}, {-4050.0, 700.0, 20.0}, {-2500.0, -900.0, 170.0}, {-4150.0, -650.0, -15.0}, {-4000.0, 2100.0, 35.0}};
	static const TCHAR* const Kinds[] = {TEXT("SM_RumahWargaA"), TEXT("SM_RumahWargaB"), TEXT("SM_RumahWargaC")};
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(Homes); ++Index)
	{
		const FVector Spot(Homes[Index].X, Homes[Index].Y, Rise(Homes[Index].X, Homes[Index].Y) - 6.0);
		Put(Kinds[Index % 3], FTransform(FRotator(0.0, Homes[Index].Z, 0.0), Spot))->SetCastShadow(false);
		Glow(Spot + FRotator(0.0, Homes[Index].Z, 0.0).RotateVector(FVector(330.0, 0.0, 210.0)), FLinearColor(1.0f, 0.62f, 0.26f), 9.0f, 900.0f);
	}
	// Cahaya bulan yang jatuh ke dasar lembah. Tanpa ini yang di bawah cuma hitam.
	for (const double Y : {-2600.0, 0.0, 2600.0})
	{
		Glow(FVector(-3300.0, Y, -350.0), FLinearColor(0.36f, 0.52f, 0.95f), 1.3f, 3000.0f);
	}
}

void ARdtNight::BeginPlay()
{
	Super::BeginPlay();
	HideDay();
	for (const TCHAR* Ground : {TEXT("SM_TanahMalam"), TEXT("SM_TanahMalamSeberang")})
	{
		UStaticMeshComponent* Land = Put(Ground, FTransform::Identity);
		Land->SetCollisionProfileName(TEXT("BlockAll"));
		Land->SetCastShadow(false);
	}
	Put(TEXT("SM_JurangHalaman"), FTransform::Identity);
	Put(TEXT("SM_JurangSeberang"), FTransform::Identity);
	BuildValley();
	BuildBridge();
	BuildRoof();
	FarLights(FVector::ZeroVector);

	// Rumput dan bunga di jalan setapak seberang.
	{
		const FRandomStream Seed(31);
		TArray<FTransform> Grass[3], Flowers, Stones;
		for (int32 Index = 0; Index < 900; ++Index)
		{
			const double X = Seed.FRandRange(-6900.0, -5640.0), Side = Index % 2 ? 1.0 : -1.0, Y = Side * (118.0 + 760.0 * FMath::Square(Seed.FRand()));
			const FTransform Spot(FRotator(0.0, Seed.FRandRange(0.0, 360.0), 0.0), FVector(X, Y, -1.0), FVector(Seed.FRandRange(0.8, 1.35)));
			(Index % 14 == 0 ? Flowers : Index % 61 == 0 ? Stones : Grass[Index % 3]).Add(Spot);
		}
		for (int32 Kind = 0; Kind < 3; ++Kind)
		{
			PutMany(Kind == 0 ? TEXT("SM_Rumput_A") : Kind == 1 ? TEXT("SM_Rumput_B") : TEXT("SM_Rumput_C"), Grass[Kind], false)->SetCullDistances(2200, 3000);
		}
		PutMany(TEXT("SM_Bunga_A"), Flowers, false)->SetCullDistances(2200, 3000);
		PutMany(TEXT("SM_Batu_B"), Stones, false);
	}

	// Bukit gelap di belakang rumah, dan tepi jalan bus di seberang.
	TArray<FTransform> Woods[2], Bushes;
	const FRandomStream Dice(77);
	for (int32 Index = 0; Index < 170; ++Index)
	{
		const double X = Dice.FRandRange(-900.0, 2500.0), Y = -Dice.FRandRange(1000.0, 3400.0), Far = -900.0 - Y;
		const double Z = 1500.0 * (1.0 - FMath::Exp(-FMath::Pow(Far / 2300.0, 1.5)));
		if (Index < 105)
		{
			Woods[Index % 2].Add(FTransform(FRotator(0.0, Dice.FRandRange(0.0, 360.0), 0.0), FVector(X, Y, Z * 0.88 - 20.0), FVector(Dice.FRandRange(1.0, 1.7))));
		}
		else
		{
			Bushes.Add(FTransform(FRotator(0.0, Dice.FRandRange(0.0, 360.0), 0.0), FVector(X, Y, Z * 0.9 - 8.0), FVector(Dice.FRandRange(0.9, 1.8))));
		}
	}
	for (int32 Index = 0; Index < 90; ++Index)
	{
		const double Side = Index % 2 ? 1.0 : -1.0, X = Dice.FRandRange(-10500.0, -5760.0), Y = Side * Dice.FRandRange(960.0, 2200.0) - (Side < 0.0 ? 900.0 : 0.0);
		if (FMath::Abs(X + 7050.0) > 420.0)
		{
			(Index < 56 ? Woods[Index % 2] : Bushes).Add(FTransform(FRotator(0.0, Dice.FRandRange(0.0, 360.0), 0.0), FVector(X, Y, -14.0), FVector(Dice.FRandRange(0.9, 1.5))));
		}
	}
	for (int32 Index = 0; Index < 26; ++Index)
	{
		Woods[Index % 2].Add(FTransform(FRotator(0.0, Index * 47.0, 0.0), FVector(-7900.0 - 210.0 * (Index % 5), -1500.0 + 125.0 * Index, -14.0), FVector(1.0 + 0.06 * (Index % 7))));
	}
	PutMany(TEXT("SM_Pohon_A"), Woods[0], false);
	PutMany(TEXT("SM_Pohon_B"), Woods[1], false);
	PutMany(TEXT("SM_Semak_A"), Bushes, false);

	// Keranjang gantung Kakek: Mbok Jum tidur di dalamnya, dan ujung satunya di seberang jurang.
	// Tiangnya di luar pagar selatan, supaya kabelnya lolos di samping atap dan lurus ke pohon baikan di timur.
	const FTransform Rig(FRotator(0.0, TreeOff.Rotation().Yaw + 180.0, 0.0), Basket);
	Put(TEXT("SM_TiangKeranjang"), FTransform(Rig.GetRotation(), Rig.TransformPosition(FVector(-40.0, 0.0, -Basket.Z))));
	Put(TEXT("SM_KabelKeranjang"), FTransform(Rig.GetRotation(), Rig.TransformPosition(FVector(-40.0, 0.0, 0.0))));
	Swing = Put(TEXT("SM_KeranjangGantung"), FTransform(Rig.GetRotation(), Rig.TransformPosition(FVector(75.0, 0.0, -18.0))), true);
	Hen = Put(TEXT("SM_Ayam"), FTransform(FRotator(0.0, 60.0, 0.0), Rig.TransformPosition(FVector(75.0, 0.0, -230.0)), FVector(1.3)), true);
	Put(TEXT("SM_LipatanBaju"), FTransform(FRotator(0.0, 20.0, 0.0), FVector(190.0, 330.0, 52.0)));

	// Kamar Nenek yang dikunci, di lantai bawah ruang tangga.
	Put(TEXT("SM_PintuKamar"), FTransform(FRotator(0.0, 180.0, 0.0), UHouseStateSubsystem::StairsOrigin + FVector(-190.0, 368.0, 0.0)));

	// Bus malamnya baru berhenti, lampu belakangnya masih merah.
	const FVector Stop(-7050.0, 260.0, 0.0);
	Bus.Add(Put(TEXT("SM_Bus"), FTransform(FRotator(0.0, 90.0, 0.0), Stop), true));
	BusLamp = Glow(Stop + FVector(0.0, -430.0, 130.0), FLinearColor(1.0f, 0.12f, 0.05f), 12.0f, 700.0f);
	Glow(FVector(-6480.0, -190.0, 260.0), White, 7.0f, 900.0f);
	Put(TEXT("SM_TiangListrik"), FTransform(FVector(-6480.0, -240.0, 0.0)));

	for (int32 Who = 0; Who < 2; ++Who)
	{
		for (int32 Layer = 0; Layer < 2; ++Layer)
		{
			UStaticMeshComponent* Veil = Put(TEXT("SM_Gerimis"), FTransform::Identity, true);
			Veil->SetCastShadow(false);
			Rain.Add(Veil);
		}
		Fills.Add(Glow(FVector::ZeroVector, FLinearColor(0.62f, 0.76f, 1.0f), 1.7f, 420.0f));
	}
	// Batas halamannya: yang di dekat gerbang barat hanya menahan Damar sampai adiknya masuk.
	GateBox = Wall(FVector(-905.0, 0.0, 150.0), FVector(16.0, 130.0, 420.0));
	if (AKiranaCharacter* Kirana = GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Kirana.Get())
	{
		Kirana->MoveIgnoreActorRemove(this);
		Kirana->GetCapsuleComponent()->IgnoreComponentWhenMoving(GateBox, true);
	}
	if (AStaticMeshActor* Found = Sign.Get())
	{
		Found->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
		SignRest = Found->GetActorTransform();
	}
	if (AStaticMeshActor* Found = Tree.Get())
	{
		Found->SetActorHiddenInGame(true);
		Found->SetActorEnableCollision(false);
	}
	if (AHouseCarried* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>()->House.Get())
	{
		House->OpenRoof(true);
	}
}

void ARdtNight::RaiseBoard(double Alpha)
{
	if (AStaticMeshActor* Found = Sign.Get())
	{
		// Rebah di rumput, lalu ditegakkan dan ditancapkan. Sesudah berdiri pun masih miring sedikit, seperti tulisannya.
		const double Up = FMath::Clamp(Alpha, 0.0, 1.0);
		const FQuat Lie = FQuat(SignRest.GetRotation().GetRightVector(), FMath::DegreesToRadians(-84.0 * (1.0 - Up))) * SignRest.GetRotation() * FRotator(0.0, 0.0, 4.0 * Up).Quaternion();
		Found->SetActorLocationAndRotation(SignRest.GetLocation() + FVector(0.0, 0.0, 9.0 * (1.0 - Up)), Lie);
		Found->SetActorEnableCollision(Up >= 1.0);
	}
}

void ARdtNight::ShowRoof(bool bShow)
{
	for (UStaticMeshComponent* Part : RoofParts)
	{
		Part->SetVisibility(bShow);
	}
	for (UBoxComponent* Box : RoofBoxes)
	{
		Box->SetCollisionEnabled(bShow ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
	}
	if (!bShow)
	{
		for (int32 Index = 0; Index < Leaks.Num(); ++Index)
		{
			Leaks[Index]->SetVisibility(false);
			Patches[Index]->SetVisibility(false);
		}
	}
	if (AHouseCarried* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>()->House.Get())
	{
		House->OpenRoof(bShow);
	}
}

void ARdtNight::CloseGate(bool bAll)
{
	if (AKiranaCharacter* Kirana = GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Kirana.Get())
	{
		Kirana->GetCapsuleComponent()->IgnoreComponentWhenMoving(GateBox, !bAll);
	}
}

void ARdtNight::ShowTree()
{
	if (AStaticMeshActor* Found = Tree.Get())
	{
		Found->SetActorHiddenInGame(false);
		Found->SetActorEnableCollision(true);
	}
}

void ARdtNight::BreakBridge()
{
	GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Night.Bridge.bBroken = true;
	for (const FPlank& Now : Planks)
	{
		Now.Board->SetVisibility(false);
		Now.Board->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Now.Ropes->SetVisibility(false);
	}
	Ruin->SetVisibility(true);
	// Keranjangnya ikut terguncang: Mbok Jum pindah tidur ke batang pohon.
	Hen->SetVisibility(false);
}

FVector ARdtNight::GetSafe() const
{
	const FBridgeSim& Bridge = GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Night.Bridge;
	return (Bridge.Safe >= FBridgeSim::Count ? FVector(FBridgeSim::West - 60.0, 0.0, 0.0) : Planks[Bridge.Safe].Board->GetComponentLocation()) + FVector(0.0, 0.0, 99.0);
}

void ARdtNight::MoveBridge(float DeltaTime)
{
	UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	FBridgeSim& Bridge = House->Night.Bridge;
	AKiranaCharacter* Kirana = House->Kirana.Get();
	if (Bridge.bBroken || !Kirana)
	{
		return;
	}
	const bool bHere = House->bOutside && !House->bScene;
	const FVector Feet = Kirana->GetActorLocation() - FVector(0.0, 0.0, 96.0);
	const int32 Before = Bridge.On;
	Bridge.Advance(FMath::Min(DeltaTime, 0.05f), bHere ? Feet : FVector(0.0, 0.0, 0.0), Kirana->GetVelocity().Size2D(), bHere && Kirana->IsOnGround());
	if (Bridge.On >= 0 && Bridge.On != Before && Bridge.On != Creaked)
	{
		Creaked = Bridge.On;
		RdtAsset::Vary(Kirana, TEXT("derit_halus"), 3, 0.24f, 0.0f, FMath::FRandRange(0.62f, 0.85f));
	}
	if (Bridge.Cracks > Cracks)
	{
		Cracks = Bridge.Cracks;
		RdtAsset::Play(Kirana, TEXT("bentur_kayu2"), 0.8f, 1.35f);
		RdtPad::Rumble(Kirana, 0.55f, 0.25f);
	}
	if (Bridge.Drops > Drops)
	{
		Drops = Bridge.Drops;
		RdtAsset::Play(Kirana, TEXT("bentur_kayu1"), 0.8f, 0.7f);
	}
	for (int32 Index = 0; Index < Planks.Num(); ++Index)
	{
		const FPlank& Now = Planks[Index];
		const double Sway = Bridge.GetSway(Index), Fell = Bridge.GetFall(Index);
		FTransform Spot = Now.Rest;
		Spot.AddToTranslation(FVector(0.0, Sway, -Bridge.Dip[Index]));
		Spot.SetRotation(Spot.GetRotation() * FRotator(0.0, 0.0, Sway * 0.55).Quaternion());
		Now.Ropes->SetWorldTransform(Spot);
		if (FBridgeSim::IsRotten(Index) && Bridge.Load[Index] > 0.0)
		{
			if (Fell > 0.0)
			{
				Now.Board->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				Now.Board->SetVisibility(Fell < FBridgeSim::FallTime);
				Spot.AddToTranslation(FVector(0.0, 0.0, -490.0 * Fell * Fell));
				Spot.SetRotation(Spot.GetRotation() * FRotator(110.0 * Fell, 0.0, 70.0 * Fell).Quaternion());
			}
			else
			{
				// Bergetar sebelum lepas.
				Spot.AddToTranslation(FVector(0.0, 0.0, 2.0 * FMath::Sin(Bridge.Load[Index] * 60.0) - 7.0 * Bridge.Load[Index]));
			}
		}
		Now.Board->SetWorldTransform(Spot);
	}
}

void ARdtNight::MoveRoof(float DeltaTime)
{
	UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FRoofSim& Roof = House->Night.Roof;
	if (House->HouseSize < 0.999 || !RoofBoxes.Num() || RoofBoxes[0]->GetCollisionEnabled() == ECollisionEnabled::NoCollision)
	{
		return;
	}
	for (int32 Index = 0; Index < Leaks.Num(); ++Index)
	{
		Leaks[Index]->SetVisibility(Index == Roof.Fixed);
		Patches[Index]->SetVisibility(Index < Roof.Fixed);
	}
	DripWait -= DeltaTime;
	if (!Roof.IsDone() && DripWait < 0.0)
	{
		// Tetesnya kedengaran dari jauh, dan kelihatan memercik di gentengnya.
		DripWait = 0.62;
		const FVector Leak = FRoofSim::GetLeak(Roof.Fixed);
		ARdtPuffs::Splash(GetWorld(), Leak + FVector(0.0, 0.0, 14.0), 9.0f, 4, 4.0f, 90.0f);
		if (const ADamarCharacter* Damar = House->Damar.Get())
		{
			const double Far = FVector::Dist(Damar->GetActorLocation(), Leak);
			RdtAsset::Vary(Damar, TEXT("alam_tetes"), 3, float(FMath::Clamp(1.1 - Far / 900.0, 0.12, 0.9)), 0.0f, 1.25f);
		}
	}
}

void ARdtNight::MoveRain(float DeltaTime)
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const double Time = GetWorld()->GetTimeSeconds();
	// Gerimis terakhir: habis pelan-pelan begitu rumahnya mengecil.
	RainLeft = FMath::Max(0.0, RainLeft - (House->Beat > EStoryBeat::Bertengkar ? DeltaTime / 6.0 : 0.0));
	const ARdtCharacter* People[] = {House->Damar.Get(), House->Kirana.Get()};
	for (int32 Who = 0; Who < 2; ++Who)
	{
		const bool bHere = People[Who] && (Who == 0 || House->bOutside);
		const FVector Here = People[Who] ? People[Who]->GetActorLocation() : FVector::ZeroVector;
		for (int32 Layer = 0; Layer < 2; ++Layer)
		{
			UStaticMeshComponent* Veil = Rain[Who * 2 + Layer];
			Veil->SetVisibility(bHere && RainLeft > 0.4 * Layer + 0.02);
			// Dua lapis bergantian turun, dibungkus tiap 900 cm. Kisinya diam di dunia supaya tidak ikut terseret kamera.
			const double Drop = FMath::Fmod(Time * 760.0 + 450.0 * Layer, 900.0);
			Veil->SetWorldLocation(FVector(FMath::GridSnap(Here.X, 1200.0) + 37.0 * Layer, FMath::GridSnap(Here.Y, 1200.0), Here.Z + 550.0 - Drop));
		}
		Fills[Who]->SetVisibility(bHere);
		if (bHere)
		{
			Fills[Who]->SetWorldLocation(Here - People[Who]->GetActorForwardVector() * 60.0 + FVector(0.0, 0.0, 190.0));
		}
	}
}

void ARdtNight::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	MoveBridge(DeltaTime);
	for (UBoxComponent* Shut : SideGates)
	{
		Shut->SetCollisionEnabled(GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Beat <= EStoryBeat::Tangga ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
	}
	MoveRoof(DeltaTime);
	MoveRain(DeltaTime);
	const double Time = GetWorld()->GetTimeSeconds();
	Swing->SetWorldRotation(FRotator(1.6 * FMath::Sin(Time * 0.9), TreeOff.Rotation().Yaw + 180.0, 1.1 * FMath::Sin(Time * 0.7)));

	if (BusAge >= 0.0 && Bus[0]->IsVisible())
	{
		BusAge += DeltaTime;
		const double Gone = 90.0 * BusAge * BusAge * FMath::SmoothStep(0.0, 1.5, BusAge);
		Bus[0]->SetWorldLocation(FVector(-7050.0, 260.0 + Gone, 0.0));
		BusLamp->SetWorldLocation(FVector(-7050.0, -170.0 + Gone, 130.0));
		if (Gone > 9000.0)
		{
			Bus[0]->SetVisibility(false);
			BusLamp->SetVisibility(false);
		}
	}
	// Barang halaman bergetar selama suaranya meninggi, lalu tenang lagi.
	if (Shiver > 0.0)
	{
		Shiver = FMath::Max(0.0, Shiver - 0.9 * DeltaTime);
		for (int32 Index = 0; Index < Shaken.Num(); ++Index)
		{
			if (AStaticMeshActor* Thing = Shaken[Index].Key.Get())
			{
				const double Beat = Time * 46.0 + Index * 1.7;
				Thing->SetActorLocationAndRotation(Shaken[Index].Value.GetLocation() + FVector(0.0, 0.0, 2.2 * Shiver * FMath::Abs(FMath::Sin(Beat))),
					Shaken[Index].Value.GetRotation() * FRotator(1.9 * Shiver * FMath::Sin(Beat * 0.9), 0.0, 1.6 * Shiver * FMath::Sin(Beat * 1.1)).Quaternion());
			}
		}
	}
}
