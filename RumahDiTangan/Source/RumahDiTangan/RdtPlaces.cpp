#include "RdtPlaces.h"
#include "RumahDiTangan.h"
#include "RdtMath.h"
#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMeshActor.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "HouseCarried.h"
#include "HouseProp.h"
#include "HouseStateSubsystem.h"
#include "RdtCharacters.h"
#include "RdtPad.h"
#include "RdtPuffs.h"
#include "RdtSound.h"

namespace
{
	const FVector SwingPivot(1355.0, 2230.0, 242.0);
	const FVector Saddle(-24.0, 0.0, 81.0);
	const FVector CrankMount(96.0, 0.0, 128.0);
	constexpr double PedalHeight = 46.0;

	FQuat AboutX(double Degrees) { return FQuat(FVector::XAxisVector, FMath::DegreesToRadians(Degrees)); }
	FQuat AboutY(double Degrees) { return FQuat(FVector::YAxisVector, FMath::DegreesToRadians(Degrees)); }
	FTransform BikeSpace() { return FTransform(FRotator(0.0, 180.0, 0.0), RdtGarden::Bike); }

	template <typename T>
	T* FindOnly(const UWorld* World)
	{
		for (T* Found : TActorRange<T>(World))
		{
			return Found;
		}
		return nullptr;
	}
}

const FVector ARdtGarden::BeadSpots[] = {FVector(690.0, 1840.0, 34.0), FVector(2110.0, 2010.0, 34.0), FVector(730.0, 1120.0, 34.0),
	FVector(2440.0, 2440.0, 34.0), FVector(300.0, 2430.0, 34.0), FVector(2390.0, 1010.0, 34.0)};
const FVector ARdtGiantRoom::BeadSpots[] = {FVector(-430.0, -228.0, 4.0), FVector(-572.0, 200.0, 4.0), FVector(-470.0, -112.0, 46.0),
	FVector(560.0, 215.0, 4.0), FVector(445.0, -232.0, 4.0), FVector(242.0, -180.0, 76.0)};

ARdtGarden* ARdtGarden::Find(const UWorld* World) { return FindOnly<ARdtGarden>(World); }
ARdtGiantRoom* ARdtGiantRoom::Find(const UWorld* World) { return FindOnly<ARdtGiantRoom>(World); }

UStaticMeshComponent* ARdtGarden::Add(const TCHAR* Mesh, USceneComponent* Parent)
{
	UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(FName(FString::Printf(TEXT("Bagian%d"), Wanted.Num())));
	Part->SetupAttachment(Parent ? Parent : RootComponent.Get());
	Part->SetCollisionProfileName(TEXT("NoCollision"));
	Wanted.Add({Part, Mesh});
	return Part;
}

ARdtGarden::ARdtGarden()
{
	PrimaryActorTick.bCanEverTick = true;
	Tags.Add(TEXT("Luar"));
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	RootComponent->SetMobility(EComponentMobility::Movable);

	Swing = Add(TEXT("SM_Ayunan"));
	Crank = Add(TEXT("SM_SumurEngkol"));
	Bucket = Add(TEXT("SM_SumurTimba"));
	Wheels[0] = Add(TEXT("SM_SepedaRoda"));
	Wheels[1] = Add(TEXT("SM_SepedaRoda"));
	Pedals = Add(TEXT("SM_SepedaEngkol"));
	Gate = Add(TEXT("SM_PintuKebun"));
	for (TObjectPtr<UStaticMeshComponent>& Hen : Hens)
	{
		Hen = Add(TEXT("SM_Ayam"));
	}
	for (TObjectPtr<UStaticMeshComponent>& Pearl : Pearls)
	{
		Pearl = Add(TEXT("SM_Manik"));
	}
	Box = Add(TEXT("SM_KotakKucing"));

	Cat = CreateDefaultSubobject<USceneComponent>(TEXT("Oyen"));
	Cat->SetupAttachment(RootComponent);
	Trunk = Add(TEXT("SM_KucingBadan"), Cat);
	Head = Add(TEXT("SM_KucingKepala"), Cat);
	Tail = Add(TEXT("SM_KucingEkor"), Cat);
	for (TObjectPtr<UStaticMeshComponent>& Leg : Legs)
	{
		Leg = Add(TEXT("SM_KucingKaki"), Cat);
	}
	Asleep = Add(TEXT("SM_Oyen"));
	Snarl = Add(TEXT("SM_KucingGalak"), Cat);
	Landing = Add(TEXT(""));
	Landing->SetCastShadow(false);

	Stream = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Stream"));
	Stream->SetupAttachment(RootComponent);
	Stream->SetCollisionProfileName(TEXT("NoCollision"));
	Stream->SetCastShadow(false);
}

void ARdtGarden::BeginPlay()
{
	for (const TPair<UStaticMeshComponent*, FString>& Part : Wanted)
	{
		if (!Part.Value.IsEmpty())
		{
			Part.Key->SetStaticMesh(RdtAsset::Mesh(*Part.Value));
		}
	}
	Super::BeginPlay();
	Gate->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	Gate->SetRelativeLocation(RdtGarden::Gate + FVector(58.0, 0.0, 0.0));
	for (int32 Index = 0; Index < Beads; ++Index)
	{
		Pearls[Index]->SetRelativeLocation(BeadSpots[Index]);
	}
	Box->SetRelativeLocation(RdtGarden::Box);
	Asleep->SetRelativeTransform(FTransform(FRotator(0.0, 180.0, 0.0), RdtGarden::Box + FVector(20.0, 0.0, 10.0), FVector(0.105)));
	Stream->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder")));
	Landing->SetStaticMesh(Stream->GetStaticMesh());
	// Merah, supaya tidak tertukar dengan penanda kuning yang artinya "ke sini".
	Landing->SetMaterial(0, RdtAsset::Material(TEXT("MI_Penanda")));
	Landing->CreateDynamicMaterialInstance(0)->SetVectorParameterValue(TEXT("Warna"), FLinearColor(0.85f, 0.06f, 0.02f));
	Landing->SetVisibility(false);
	Stream->SetMaterial(0, RdtAsset::Material(TEXT("MI_Percik")));
	CatSpot = FVector(GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Memories.Oyen.Pos, 0.0);
	MoveToys(0.0f);

	CollectThin(false);

	// Atap dan tiangnya tidak ikut di kerangka tabrakan model, jadi kamera pernah masuk ke dalam dan layar Damar tertutup balok.
	const TPair<const TCHAR*, FBox> Insides[] = {{TEXT("SM_PosRonda"), FBox(FVector(-88.0, -103.0, 62.0), FVector(88.0, 103.0, 320.0))}, {TEXT("SM_Warung"), FBox(FVector(-106.0, -144.0, 10.0), FVector(112.0, 144.0, 350.0))}};
	for (const AStaticMeshActor* Home : TActorRange<AStaticMeshActor>(GetWorld()))
	{
		for (const TPair<const TCHAR*, FBox>& Inside : Insides)
		{
			if (GetNameSafe(Home->GetStaticMeshComponent()->GetStaticMesh()) == Inside.Key)
			{
				UBoxComponent* Filling = NewObject<UBoxComponent>(this);
				Filling->SetBoxExtent(Inside.Value.GetExtent());
				Filling->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
				Filling->SetCollisionResponseToAllChannels(ECR_Ignore);
				Filling->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
				Filling->ComponentTags.Add(TEXT("IsiBangunan"));
				Filling->SetWorldTransform(FTransform(Inside.Value.GetCenter()) * Home->GetActorTransform());
				Filling->RegisterComponent();
			}
		}
	}
}

void ARdtGarden::CollectThin(bool bDoors)
{
	TArray<UStaticMeshComponent*> Shapes;
	for (const AActor* Plant : TActorRange<AActor>(GetWorld()))
	{
		TInlineComponentArray<UStaticMeshComponent*> Own(Plant);
		Shapes.Append(Own);
	}
	for (UStaticMeshComponent* Mesh : Shapes)
	{
		const FString Kind = Mesh && !Mesh->IsA<UInstancedStaticMeshComponent>() ? GetNameSafe(Mesh->GetStaticMesh()) : FString();
		const bool bTree = Kind.StartsWith(TEXT("SM_Pohon")), bHedge = Kind.StartsWith(TEXT("SM_Semak")), bBush = bHedge || Kind == TEXT("SM_Pot") || Kind.StartsWith(TEXT("SM_GantungDaun")), bSign = Kind == TEXT("SM_Gapura"), bArch = bSign || Kind == TEXT("SM_PagarPintu"), bDoor = Kind == TEXT("SM_PintuKebun");
		const bool bFrame = Kind == TEXT("SM_Pagar") || Kind == TEXT("SM_RangkaAyun") || Kind == TEXT("SM_Sumur");
		// Pohon jeruk milik gudang, dan modelnya juga baru terpasang belakangan.
		const bool bLate = bDoor || Kind == TEXT("SM_PohonJeruk");
		if (bDoors != bLate || (!bDoors && !bTree && !bBush && !bArch && !bFrame))
		{
			continue;
		}
		for (int32 Slot = 0; Slot < Mesh->GetNumMaterials(); ++Slot)
		{
			const FString Name = GetNameSafe(Mesh->GetMaterial(Slot));
			if (bDoor || (bFrame && Name != TEXT("MI_Batu") && Name != TEXT("MI_Kaca")) || Name.StartsWith(TEXT("MI_Daun")) || Name == TEXT("MI_Kulit_Kayu") || (bTree && Name == TEXT("MI_Jeruk")) || (bArch && Name != TEXT("MI_Cat_Putih") && Name != TEXT("MI_Bata") && Name != TEXT("MI_Batu") && Name != TEXT("MI_Kain_Merah")))
			{
				UMaterialInterface* Full = Mesh->GetMaterial(Slot);
				UMaterialInterface* Thin = RdtAsset::Material(*Name.Replace(TEXT("MI_"), bTree ? TEXT("MD_") : bArch ? TEXT("MG_") : bFrame ? TEXT("MF_") : bDoor ? TEXT("MP_") : bHedge ? TEXT("MB_") : TEXT("MS_")));
				if (!Thin)
				{
					// Pohon jeruk pernah menutup seluruh layar Damar karena bahan daunnya belum punya kembaran.
					UE_LOG(LogRdt, Warning, TEXT("RDT_TIPIS %s memakai %s tanpa kembaran yang menipis"), *Kind, *Name);
				}
				LeafKeep.AddUnique(Full);
				LeafKeep.AddUnique(Thin);
				Trees.Add({Mesh, Slot, Full, Thin, false, bTree || bArch ? 600.0 : bFrame ? 460.0 : bDoor ? 340.0 : bHedge ? 400.0 : 220.0});
			}
		}
	}
}

void ARdtGarden::ThinLeaves()
{
	// Daun pintu dan pohon jeruk milik aktor lain, dan modelnya baru terpasang sesudah semua aktor mulai.
	if (!bDoorsKnown)
	{
		bDoorsKnown = true;
		CollectThin(true);
	}
	TArray<FVector, TInlineAllocator<2>> Eyes;
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		if (const APlayerController* Viewer = It->Get(); Viewer && Viewer->PlayerCameraManager)
		{
			Eyes.Add(Viewer->PlayerCameraManager->GetCameraLocation());
		}
	}
	for (FTree& Tree : Trees)
	{
		if (!Tree.Mesh.IsValid() || !Tree.Thin.IsValid() || !Tree.Full.IsValid())
		{
			continue;
		}
		// Ganti bahan jauh sebelum daunnya mulai menipis, jadi pergantiannya tidak terlihat.
		double Gap = 1.0e9;
		for (const FVector& Eye : Eyes)
		{
			Gap = FMath::Min(Gap, FMath::Sqrt(Tree.Mesh->Bounds.GetBox().ComputeSquaredDistanceToPoint(Eye)));
		}
		const bool bThin = Gap < Tree.Near + (Tree.bThin ? 100.0 : 0.0);
		if (bThin != Tree.bThin)
		{
			Tree.bThin = bThin;
			Tree.Mesh->SetMaterial(Tree.Slot, (bThin ? Tree.Thin : Tree.Full).Get());
		}
	}
}

EToy ARdtGarden::FindToy(const FVector& From)
{
	const TPair<EToy, FVector> Toys[] = {{EToy::Swing, RdtGarden::Swing}, {EToy::Well, RdtGarden::Well + FVector(118.0, -50.0, 0.0)}, {EToy::Bike, RdtGarden::Bike}};
	for (const TPair<EToy, FVector>& Toy : Toys)
	{
		if (FVector::Dist2D(From, Toy.Value) < (Toy.Key == EToy::Well ? 100.0 : 175.0))
		{
			return Toy.Key;
		}
	}
	return EToy::None;
}

FTransform ARdtGarden::GetRider(EToy Toy, double Hip) const
{
	// Pinggulnya sedikit terbenam di bantal, supaya tidak tampak melayang.
	const double Up = 96.0 - Hip + 7.0;
	if (Toy == EToy::Swing)
	{
		const FTransform Seat = Swing->GetComponentTransform();
		const FQuat Turn = Seat.GetRotation() * FRotator(0.0, -90.0, 0.0).Quaternion();
		return FTransform(Turn, Seat.TransformPosition(FVector(0.0, 5.0, -174.0 + Up)));
	}
	if (Toy == EToy::Bike)
	{
		const FTransform Space = BikeSpace();
		return FTransform(Space.GetRotation(), Space.TransformPosition(Saddle + FVector(-4.0, 0.0, Up - 2.0)));
	}
	return FTransform(FRotator(0.0, 90.0, 0.0), RdtGarden::Well + FVector(114.0, -52.0, 97.0));
}

TOptional<FVector> ARdtGarden::GetGrip(EToy Toy, bool bRight) const
{
	switch (Toy)
	{
	case EToy::Swing:
		// Damar menghadap Y-, jadi tangan kanannya di sisi X-.
		return Swing->GetComponentTransform().TransformPosition(FVector(bRight ? -40.0 : 40.0, 0.0, -74.0));
	case EToy::Bike:
		return BikeSpace().TransformPosition(FVector(24.7, bRight ? 30.8 : -30.8, 101.0));
	case EToy::Well:
		return bRight ? TOptional<FVector>(Crank->GetComponentTransform().TransformPosition(FVector(20.0, 0.0, -22.0))) : TOptional<FVector>();
	default:
		return {};
	}
}

FVector ARdtGarden::GetPedal(bool bRight) const
{
	return Pedals->GetComponentTransform().TransformPosition(FVector(0.0, bRight ? 11.5 : -11.5, bRight ? -10.0 : 10.0));
}

TPair<FVector, FVector> ARdtGarden::GetCamera(EToy Toy)
{
	switch (Toy)
	{
	case EToy::Swing:
		return {FVector(1355.0 + 250.0, 2230.0 - 450.0, 185.0), FVector(1355.0, 2225.0, 140.0)};
	case EToy::Bike:
		return {RdtGarden::Bike + FVector(150.0, 330.0, 200.0), RdtGarden::Bike + FVector(0.0, 0.0, 130.0)};
	default:
		return {RdtGarden::Well + FVector(330.0, -290.0, 230.0), RdtGarden::Well + FVector(60.0, -20.0, 125.0)};
	}
}

FVector ARdtGarden::GetExit(EToy Toy)
{
	switch (Toy)
	{
	case EToy::Swing: return RdtGarden::Swing + FVector(0.0, -130.0, 98.0);
	case EToy::Bike: return RdtGarden::Bike + FVector(-30.0, 95.0, 98.0);
	default: return RdtGarden::Well + FVector(150.0, -90.0, 98.0);
	}
}

void ARdtGarden::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	Time += DeltaTime;

	UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	FRdtMemories& M = House->Memories;
	const ADamarCharacter* Damar = House->Damar.Get();
	if (!Damar)
	{
		return;
	}
	const FVector2D Here(Damar->GetActorLocation());
	const bool bSwing = M.Toy == EToy::Swing;
	M.Swing.Advance(bSwing ? M.Push : 0.0, bSwing && M.bBrace, DeltaTime);
	M.Well.Advance(M.Toy == EToy::Well && M.bTurn, DeltaTime);
	M.Rail.Advance(M.Toy == EToy::Bike ? M.Pedal : 0.0, M.Toy == EToy::Bike && M.bBell, DeltaTime);
	M.Music.Advance(DeltaTime);
	M.Herd.Advance(Here, M.Music.IsPlaying(), DeltaTime);
	if (M.Oyen.bRoused && !House->bScene)
	{
		FOyenInput Input;
		Input.Damar = Here;
		Input.Kirana = House->GetKiranaFeet();
		Input.bPoke = M.bPoke;
		Input.bPet = M.bPet;
		Input.bMusic = M.Music.IsPlaying();
		Input.Tilt = House->Tilt;
		Input.Steer = M.Steer;
		Input.bUp = Damar->GetOut() == EOut::None;
		M.Oyen.Advance(Input, DeltaTime);
	}
	M.bPoke = M.bPet = false;

	MoveToys(DeltaTime);
	MoveHens(DeltaTime);
	MoveCat(DeltaTime);
	PourWell(DeltaTime);
	ThinLeaves();
}

void ARdtGarden::MoveToys(float DeltaTime)
{
	const FRdtMemories& M = GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Memories;
	Swing->SetRelativeLocationAndRotation(SwingPivot, AboutX(M.Swing.Angle));

	const double Lift = FMath::SmoothStep(0.0, 0.86, M.Well.GetLift()) * (1.0 - FMath::SmoothStep(0.9, 1.0, M.Well.GetLift()));
	Crank->SetRelativeLocationAndRotation(RdtGarden::Well + CrankMount, AboutX(M.Well.Turns * 360.0));
	Bucket->SetRelativeLocation(RdtGarden::Well + FVector(14.0, 5.0, FMath::Lerp(20.0, 111.0, Lift) + (M.Well.Spin > 0.1 ? 1.5 * FMath::Sin(Time * 9.0) : 0.0)));

	const double Turn = M.Rail.Power * 520.0 * DeltaTime;
	BikeTurn += FMath::DegreesToRadians(Turn);
	const FTransform Bike = BikeSpace();
	for (int32 Index = 0; Index < 2; ++Index)
	{
		// Sepedanya berdiri di standar, jadi hanya roda belakang yang berputar.
		Wheels[Index]->SetRelativeTransform(FTransform(Index ? FQuat::Identity : AboutY(-FMath::RadiansToDegrees(BikeTurn) * 1.8), FVector(Index ? 56.0 : -56.0, 0.0, 36.0)) * Bike);
	}
	Pedals->SetRelativeTransform(FTransform(AboutY(-FMath::RadiansToDegrees(BikeTurn)), FVector(-8.0, 0.0, PedalHeight)) * Bike);

	GateTurn = RdtMath::Ease(GateTurn, bGateOpen ? 1.0 : 0.0, DeltaTime, 5.0);
	Gate->SetRelativeRotation(FRotator(0.0, 90.0 - 104.0 * GateTurn, 0.0));

	for (int32 Index = 0; Index < Beads; ++Index)
	{
		Pearls[Index]->SetVisibility((M.Beads & (1u << (Index + 8))) == 0);
		Pearls[Index]->SetRelativeLocationAndRotation(BeadSpots[Index] + FVector(0.0, 0.0, 5.0 * FMath::Sin(Time * 2.2 + Index)), FRotator(0.0, Time * 70.0, 0.0));
	}
}

void ARdtGarden::MoveHens(float DeltaTime)
{
	const FRdtMemories& M = GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Memories;
	for (int32 Index = 0; Index < FHerdSim::Count; ++Index)
	{
		const FHerdSim::FHen& Hen = M.Herd.Hens[Index];
		HenPhase[Index] += (Hen.Pace > 1.0 ? 5.0 + Hen.Pace * 0.055 : 1.4) * DeltaTime;
		const double P = HenPhase[Index] * 2.0;
		const bool bWalks = Hen.Pace > 1.0;
		// Berjalan sambil mengangguk. Diam berarti mematuk tanah, dan kalau ada lagu ikut bergoyang.
		const double Peck = bWalks ? 0.0 : M.Music.IsPlaying() ? 0.0 : FMath::Max(0.0, FMath::Sin(P * 0.9 + Index)) * (FMath::Sin(P * 0.21 + Index * 2.0) > 0.2 ? 46.0 : 0.0);
		const double Rock = bWalks ? 7.0 * FMath::Sin(P) : M.Music.IsPlaying() ? 11.0 * FMath::Sin(Time * 7.0 + Index) : 0.0;
		const double Up = bWalks ? 3.0 * FMath::Abs(FMath::Sin(P)) : 0.0;
		const double Ramp = Hen.Climb >= 0.0 ? 52.0 * Hen.Climb : 0.0;
		const FQuat Turn = FRotator(0.0, Hen.Yaw - 90.0, 0.0).Quaternion() * AboutX(-Peck - (Hen.Climb >= 0.0 && Hen.Climb < 1.0 ? -28.0 : 0.0) + (bWalks ? 5.0 * FMath::Sin(P * 2.0) : 0.0)) * AboutY(Rock);
		Hens[Index]->SetRelativeLocationAndRotation(FVector(Hen.Pos, Ramp + Up), Turn);
		Hens[Index]->SetVisibility(Hen.Climb < 1.0);
	}
}

void ARdtGarden::MoveCat(float DeltaTime)
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FOyenSim& Sim = House->Memories.Oyen;
	const ADamarCharacter* Damar = House->Damar.Get();
	const bool bSleeps = Sim.Mood == EOyen::Asleep;
	const bool bAwake = Sim.bRoused && !bSleeps;
	for (UStaticMeshComponent* Part : TArray<UStaticMeshComponent*>{Trunk, Head, Tail, Legs[0], Legs[1], Legs[2], Legs[3]})
	{
		Part->SetVisibility(bAwake);
	}
	const bool bAngry = bAwake && Sim.IsScary();
	Head->SetVisibility(bAwake && !bAngry);
	Snarl->SetVisibility(bAngry);
	Asleep->SetVisibility(bSleeps);
	Landing->SetVisibility(bAwake && (Sim.Mood == EOyen::Crouching || Sim.Mood == EOyen::Pouncing));
	Asleep->SetRelativeScale3D(FVector(0.105, 0.105, 0.105 * (1.0 + 0.025 * FMath::Sin(Time * 1.4))));
	if (!bAwake || !Damar)
	{
		return;
	}

	const double Size = Sim.Size, Big = FMath::Max(0.0, Size - 1.0);
	// Kalau Damar guling, Oyen turun dan menunggu ia bangun.
	const bool bClings = Damar->GetOut() == EOut::None && House->Beat == EStoryBeat::Bos && Sim.Mood >= EOyen::Aiming && Sim.Mood <= EOyen::Stuck;
	const bool bClose = FVector2D::Distance(Sim.Pos, FVector2D(Damar->GetActorLocation())) < Sim.GetStand() + 45.0;
	// Berdiri dengan kaki belakang di depan Damar: satu cakar mengguncang rumahnya, satu lagi merogoh ke dalam lewat jendela.
	Climb = FMath::FInterpConstantTo(Climb, bClings && bClose ? 1.0 : 0.0, DeltaTime, 2.6);
	const double Up = FMath::SmoothStep(0.0, 1.0, Climb);
	const double Roars = FMath::Clamp(Sim.Roar * 2.5, 0.0, 1.0);
	const bool bLeaps = Sim.Mood == EOyen::Pouncing;
	const double Way = bLeaps ? FMath::Clamp(Sim.Time / 0.6, 0.0, 1.0) : 0.0;
	Hop = bLeaps ? (95.0 + 70.0 * Big) * FMath::Sin(Way * UE_DOUBLE_PI) : RdtMath::Ease(Hop, 0.0, DeltaTime, 14.0);
	FVector Ground(Sim.Pos, Hop);
	if (House->Beat == EStoryBeat::Bos && Vault < 1.0)
	{
		// Melompati pintu kebun.
		Vault = FMath::Min(1.0, FMath::Max(Vault, 0.0) + DeltaTime / 0.75);
		Ground = FVector(RdtGarden::Gate.X, FMath::Lerp(610.0, 960.0, Vault), 215.0 * FMath::Sin(Vault * UE_DOUBLE_PI));
	}
	// Selagi mengguncang, badannya ikut berayun ke sisi yang sedang didorongnya.
	const FVector Goal = Ground + Damar->GetActorRightVector() * 13.0 * Sim.Lean * Up;
	CatSpot = bLeaps || (Vault >= 0.0 && Vault < 1.0) ? Goal : RdtMath::Ease(CatSpot, Goal, DeltaTime, 13.0);
	CatYaw += FRotator::NormalizeAxis(Sim.Yaw - CatYaw) * FMath::Min(1.0f, DeltaTime * 11.0f);
	if (Landing->IsVisible())
	{
		// Melebar selama ia mengincar, lalu berkedip begitu arahnya terkunci: di situ jangan berdiri.
		const bool bLocked = bLeaps || Sim.Time > 0.75;
		Shade = RdtMath::Ease(Shade, bLocked ? 1.0 : 0.72, DeltaTime, 9.0);
		const double Wide = Sim.GetHitReach() * 0.02 * Shade * (bLocked ? 1.0 + 0.05 * FMath::Sin(Time * 26.0) : 1.0);
		Landing->SetRelativeLocation(FVector(Sim.LeapTo, 1.2));
		Landing->SetRelativeScale3D(FVector(Wide, Wide, 0.012));
	}
	else
	{
		Shade = 0.0;
	}

	const bool bSits = Sim.Mood == EOyen::Waiting ? Sim.Pace < 1.0 : Sim.Mood == EOyen::Sulking || Sim.Mood == EOyen::Tangled;
	const bool bCrouches = Sim.Mood == EOyen::Crouching;
	const bool bTickled = Sim.Mood == EOyen::Ticklish || Sim.Mood == EOyen::Tangled;
	const bool bSpies = Sim.Mood == EOyen::Peeking && Sim.Pace < 1.0;
	// Berdirinya diukur dari Climb sendiri, supaya badan naik dan kaki belakangnya tetap di tanah selama gerakannya.
	const double WantedPitch = bClings && bClose ? 63.0 : bSpies ? -9.0 : Roars > 0.0 ? 11.0 * Roars : bSits ? 34.0 : bLeaps ? 34.0 * FMath::Cos(Way * UE_DOUBLE_PI) : bCrouches ? -7.0 : 0.0;
	Pitch = RdtMath::Ease(Pitch, WantedPitch, DeltaTime, bLeaps ? 24.0 : 8.0);
	Low = RdtMath::Ease(Low, bCrouches ? 15.0 : bSpies ? 13.0 : Sim.Mood == EOyen::Stalking && Roars <= 0.0 ? 7.0 : bSits ? 5.0 : 0.0, DeltaTime, 9.0);
	// Kakinya yang panjang melangkah lebih jarang.
	const double Trod = Stride;
	Stride += (Sim.Pace > 1.0 ? (3.5 + Sim.Pace * 0.030) / FMath::Sqrt(Size) : 0.0) * DeltaTime;
	if (Big > 0.4 && Up < 0.5 && !bLeaps && FMath::FloorToInt32(Stride / UE_DOUBLE_HALF_PI) != FMath::FloorToInt32(Trod / UE_DOUBLE_HALF_PI))
	{
		// Tiap tapak terasa di tanah: bunyi, kerikil, dan kamera Damar.
		const double Near = FMath::Clamp(1.15 - FVector2D::Distance(Sim.Pos, FVector2D(Damar->GetActorLocation())) / 1100.0, 0.0, 1.0) * FMath::Min(1.0, Big * 0.6);
		RdtAsset::Play(GetWorld(), TEXT("langkah_raksasa"), float(0.25 + 0.6 * Near), FMath::FRandRange(0.92f, 1.08f) * float(1.25 - 0.12 * Size));
		ARdtPuffs::Dust(GetWorld(), CatSpot + FRotator(0.0, CatYaw, 0.0).Vector() * 22.0 * Size, FVector(14.0 * Size, 14.0 * Size, 4.0), 4, float(7.0 * Size), 70.0f);
		UHouseStateSubsystem* State = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
		State->Quake = FMath::Max(State->Quake, 0.75 * Near);
		State->Jolt += FVector(0.0, 0.0, 1.6 * Near);
		RdtPad::Rumble(Damar, float(0.35 * Near), 0.09f);
	}
	const double Moves = Sim.Pace > 1.0 && Up < 0.5 && !bLeaps ? 1.0 : 0.0;
	const double Laugh = bTickled ? FMath::Sin(Time * 31.0) : 0.0;
	// Pantat bergoyang sebelum menerkam: tanda bahaya yang lucu.
	const double Wiggle = bCrouches ? 9.0 * FMath::Sin(Time * 19.0) * FMath::Clamp(Sim.Time * 1.6, 0.0, 1.0) : 0.0;

	const double Growl = Roars * FMath::Sin(Time * 47.0);
	Cat->SetRelativeLocationAndRotation(CatSpot + FVector(0.0, 0.0, 2.2 * Size * Moves * FMath::Abs(FMath::Sin(Stride * 2.0))), FRotator(0.0, CatYaw + Wiggle * 0.6 + 0.6 * Growl, 2.4 * Laugh + 11.0 * Sim.Lean * Up));
	Cat->SetRelativeScale3D(FVector(Size));
	const double Rise = FMath::Clamp(Pitch / 63.0, 0.0, 1.0) * Up;
	const FTransform Body(FRotator(Pitch, 0.0, 0.0).Quaternion() * AboutX(Wiggle * 0.5), FVector(-6.0 * Rise, Wiggle * 0.4, 40.0 - Low + 18.0 * Rise + 1.2 * Rise * FMath::Sin(Time * 6.0)));
	Trunk->SetRelativeTransform(Body);
	// Kepala mengimbangi miringnya badan, dan selalu melirik ke rumah.
	const FVector Neck = Body.TransformPosition(FVector(38.0, 0.0, 12.0));
	const FVector Look = Cat->GetComponentTransform().InverseTransformVectorNoScale(Damar->GetActorLocation() + FVector(0.0, 0.0, 90.0) - Cat->GetComponentLocation());
	// Dari atas ia menunduk menatap Damar. Waktu mengintip, matanya setinggi jendela.
	const double Nod = Up > 0.5 ? -9.0 + 5.0 * FMath::Sin(Time * 2.1) : bSpies ? -6.0 : bCrouches ? -4.0 : 9.0 - 9.0 * FMath::Min(1.0, Big) + 24.0 * Roars;
	const double Turn = FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(Look.Y, Look.X)), -55.0, 55.0);
	Head->SetRelativeLocationAndRotation(Neck + FVector(0.0, 0.0, 1.2 * Laugh), FRotator(Nod + 5.0 * Laugh + 2.0 * Growl, Turn, 3.0 * FMath::Sin(Time * 1.7) + 8.0 * Laugh));
	Snarl->SetRelativeTransform(Head->GetRelativeTransform());
	CatFace = Head->GetComponentTransform().TransformPosition(FVector(18.0, 0.0, 8.0));
	Tail->SetRelativeLocationAndRotation(Body.TransformPosition(FVector(-40.0, 0.0, 8.0)), FRotator(Pitch * 0.4 + 8.0 * FMath::Sin(Time * 1.9), 24.0 * FMath::Sin(Time * (bCrouches ? 9.0 : 2.6)), 0.0));
	for (int32 Index = 0; Index < 4; ++Index)
	{
		const bool bFront = Index < 2;
		const double Side = Index % 2 ? 1.0 : -1.0;
		const FVector Hip = Body.TransformPosition(FVector(bFront ? 25.0 : -26.0, Side * 12.5, -6.0));
		double Swung = Moves * 34.0 * FMath::Sin(Stride * 2.0 + (bFront == (Index % 2 == 0) ? 0.0 : UE_DOUBLE_PI));
		if (bLeaps)
		{
			Swung = bFront ? 62.0 : -58.0;
		}
		else if (bSits)
		{
			Swung = bFront ? -2.0 : 58.0;
		}
		// Panjang kaki menyesuaikan supaya telapaknya tetap menyentuh tanah.
		double Reach = bLeaps ? 1.0 : FMath::Clamp((Hip.Z + 0.5) / (34.0 * FMath::Max(0.45, FMath::Cos(FMath::DegreesToRadians(Swung)))), 0.35, 1.45);
		FQuat Bent = AboutY(-Swung);
		if (bFront && Up > 0.0 && House->House.IsValid())
		{
			// Telapaknya menekan dinding rumah di kepala Damar. Yang kanan menepuk-nepuk, yang kiri mendorong ke sisi olengnya.
			const FTransform Home = House->House->Tilted->GetComponentTransform();
			const FVector Toward = (Cat->GetComponentLocation() - Home.GetLocation()).GetSafeNormal2D();
			const FVector Across = FVector::UpVector ^ Toward;
			const double Pats = Index % 2 ? FMath::Max(0.0, FMath::Sin(Time * 5.2)) : 0.0;
			const FVector Wall = Home.GetLocation() + Toward * (44.0 + 26.0 * Pats) - Across * Side * 26.0 + FVector(0.0, 0.0, 34.0 + 20.0 * Pats);
			const FVector Arm = Cat->GetComponentTransform().InverseTransformPosition(Wall) - Hip;
			Bent = FQuat::Slerp(Bent, FQuat::FindBetweenNormals(FVector::DownVector, Arm.GetSafeNormal()), Up);
			Reach = FMath::Lerp(Reach, FMath::Clamp(Arm.Size() / 34.0, 0.6, 1.5), Up);
		}
		Legs[Index]->SetRelativeTransform(FTransform(Bent, Hip, FVector(1.0, 1.0, Reach)));
	}
}

void ARdtGarden::PourWell(float DeltaTime)
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const AHouseCarried* Carried = House->House.Get();
	if (House->Memories.Well.Buckets != SeenBuckets)
	{
		SeenBuckets = House->Memories.Well.Buckets;
		PourTime = 0.0;
		RdtAsset::Play(GetWorld(), TEXT("cebur"), 0.5f, FMath::FRandRange(1.05f, 1.2f));
	}
	PourTime += DeltaTime;
	Stream->ClearInstances();
	if (PourTime > 1.0 || !Carried)
	{
		return;
	}
	// Air timba melompat ke cerobong rumah di atas kepala Damar.
	const FVector From = RdtGarden::Well + FVector(16.0, 5.0, 107.0);
	const FVector To = Carried->Tilted->GetComponentTransform().TransformPosition(FVector(420.0, -40.0, 330.0));
	auto Curve = [&](double A) { return FMath::Lerp(From, To, A) + FVector(0.0, 0.0, 85.0 * FMath::Sin(A * UE_DOUBLE_PI)); };
	const double Front = FMath::Min(1.0, PourTime / 0.35), Rear = FMath::Clamp((PourTime - 0.6) / 0.4, 0.0, 1.0);
	constexpr int32 Parts = 10;
	for (int32 Index = 0; Index < Parts; ++Index)
	{
		const double A = double(Index) / Parts, B = (Index + 1.0) / Parts;
		if (B > Rear && A < Front)
		{
			const FVector P = Curve(FMath::Max(A, Rear)), Q = Curve(FMath::Min(B, Front));
			const double Fat = 0.045 * (1.0 + 0.3 * FMath::Sin(Index * 1.7 - Time * 20.0));
			Stream->AddInstance(FTransform(FRotationMatrix::MakeFromZ(Q - P).ToQuat(), (P + Q) * 0.5, FVector(Fat, Fat, FVector::Dist(P, Q) / 100.0 * 1.12)), true);
		}
	}
	if (Front >= 1.0 && FMath::FRand() < DeltaTime * 20.0)
	{
		ARdtPuffs::Splash(GetWorld(), To, 8.0f, 3, 3.5f, 110.0f);
	}
}

UStaticMeshComponent* ARdtGiantRoom::Add(const TCHAR* Mesh, bool bSolid, double Scale)
{
	UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(FName(FString::Printf(TEXT("Bagian%d"), Wanted.Num())));
	Part->SetupAttachment(RootComponent);
	Part->SetCollisionProfileName(bSolid ? TEXT("BlockAllDynamic") : TEXT("NoCollision"));
	Part->SetRelativeScale3D(FVector(Scale));
	Wanted.Add({Part, Mesh});
	return Part;
}

ARdtGiantRoom::ARdtGiantRoom()
{
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	RootComponent->SetMobility(EComponentMobility::Movable);

	Plate = Add(TEXT("SM_PiringGantung"));
	PlateTop = CreateDefaultSubobject<UBoxComponent>(TEXT("PlateTop"));
	PlateTop->SetupAttachment(Plate);
	PlateTop->SetBoxExtent(FVector(14.0, 14.0, 0.8));
	PlateTop->SetRelativeLocation(FVector(0.0, 0.0, -282.0));
	PlateTop->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	Boat = Add(TEXT("SM_PerahuBesar"), true);
	Car = Add(TEXT("SM_Mobil"), true);
	Barrier = Add(TEXT("SM_Palang"));
	for (TObjectPtr<UStaticMeshComponent>& Bar : Bars)
	{
		Bar = Add(TEXT("SM_Bilah"), true);
	}
	for (TObjectPtr<UStaticMeshComponent>& Heart : Hearts)
	{
		Heart = Add(TEXT("SM_KancingHati"));
	}
	for (TObjectPtr<UStaticMeshComponent>& Pearl : Pearls)
	{
		Pearl = Add(TEXT("SM_Manik"), false, 1.0);
	}
	Water = Add(TEXT(""), false, 1.0);
	Fall = Add(TEXT(""), false, 1.0);
	Aim = Add(TEXT(""), false, 1.0);
	Plug = Add(TEXT(""), false, 1.0);
	Ball = Add(TEXT("SM_Benang"));
	Paw = Add(TEXT("SM_KucingCakar"));
	Face = Add(TEXT("SM_KucingGalak"), false, 46.0);
	for (int32 Index = 0; Index < 3; ++Index)
	{
		UPointLightComponent* Light = CreateDefaultSubobject<UPointLightComponent>(FName(FString::Printf(TEXT("Lampu%d"), Index)));
		Light->SetupAttachment(RootComponent);
		Light->SetRelativeLocation(FVector((Index == 0 ? -350.0 : Index == 1 ? 400.0 : 30.0), -40.0, 200.0) * RdtGiant::Scale);
		Light->SetLightColor(FLinearColor(1.0f, 0.82f, 0.58f));
		// Sepuluh kali lebih jauh berarti seratus kali lebih terang untuk hasil yang sama.
		Light->SetIntensity(Index == 2 ? 300000.0f : 900000.0f);
		Light->SetAttenuationRadius(9000.0f);
		Light->SetSourceRadius(60.0f);
		Light->SetCastShadows(Index != 2);
		Lights[Index] = Light;
	}
}

void ARdtGiantRoom::BeginPlay()
{
	for (const TPair<UStaticMeshComponent*, FString>& Part : Wanted)
	{
		if (!Part.Value.IsEmpty())
		{
			Part.Key->SetStaticMesh(RdtAsset::Mesh(*Part.Value));
		}
	}
	Super::BeginPlay();
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UStaticMesh* Cylinder = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	Water->SetStaticMesh(Cube);
	Water->SetMaterial(0, RdtAsset::Material(TEXT("M_Air")));
	Water->SetCastShadow(false);
	Fall->SetStaticMesh(Cylinder);
	Fall->SetMaterial(0, RdtAsset::Material(TEXT("MI_Percik")));
	Fall->SetCastShadow(false);
	Aim->SetStaticMesh(Cylinder);
	Aim->SetMaterial(0, RdtAsset::Material(TEXT("MI_Penanda")));
	Aim->CreateDynamicMaterialInstance(0)->SetVectorParameterValue(TEXT("Warna"), FLinearColor(0.85f, 0.06f, 0.02f));
	Aim->SetCastShadow(false);
	Plug->SetStaticMesh(Cylinder);
	Plug->SetMaterial(0, RdtAsset::Material(TEXT("MI_Rotan")));

	const TCHAR* Colours[] = {TEXT("MI_Cat_Merah"), TEXT("MI_Meteran"), TEXT("MI_Cat_Hijau"), TEXT("MI_Cat_Biru"), TEXT("MI_Kain_Merah"), TEXT("MI_Cat_Putih")};
	for (int32 Index = 0; Index < RdtGiant::Bars; ++Index)
	{
		Bars[Index]->SetMaterial(0, RdtAsset::Material(Colours[Index]));
		Paints.Add(Bars[Index]->CreateDynamicMaterialInstance(0));
		Paints[Index]->SetVectorParameterValue(TEXT("Warna_Nyala"), FLinearColor(1.0f, 0.74f, 0.32f));
	}
	// Bola benang di model biasa jauh lebih kecil dari yang dibutuhkan, jadi ukurannya dihitung dari modelnya.
	if (Ball->GetStaticMesh())
	{
		Ball->SetRelativeScale3D(FVector(90.0 / FMath::Max(1.0, Ball->GetStaticMesh()->GetBounds().BoxExtent.GetMax())));
	}
	Show(false);
}

void ARdtGiantRoom::Show(bool bShow)
{
	bShown = bShow;
	for (AActor* Actor : TActorRange<AActor>(GetWorld()))
	{
		if (Actor->ActorHasTag(TEXT("Raksasa")))
		{
			Actor->SetActorHiddenInGame(!bShow);
		}
	}
	SetActorHiddenInGame(!bShow);
	for (UPointLightComponent* Light : Lights)
	{
		Light->SetVisibility(bShow);
	}
}

void ARdtGiantRoom::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	if (House->bTiny != bShown)
	{
		Show(House->bTiny);
	}
	if (!bShown)
	{
		return;
	}
	Time += DeltaTime;
	const FRdtMemories& M = House->Memories;
	constexpr double S = RdtGiant::Scale;

	// Bantal pantul: siapa pun yang mendarat di atasnya terlempar lagi, cukup tinggi untuk menyentuh manik di atasnya.
	AKiranaCharacter* Kirana = House->Kirana.Get();
	const FVector Feet = House->GetKiranaFeet();
	if (Kirana && Kirana->IsOnGround() && FVector::Dist2D(Feet, RdtGiant::Cushion) < 24.0 && Feet.Z > 4.0 && Feet.Z < 13.0)
	{
		Kirana->LaunchCharacter(FVector(0.0, 0.0, 930.0), false, true);
		RdtAsset::Play(GetWorld(), TEXT("boing"), 0.7f, FMath::FRandRange(0.92f, 1.12f));
		ARdtPuffs::Dust(GetWorld(), Kirana->GetActorLocation() - FVector(0.0, 0.0, 90.0), FVector(60.0, 60.0, 4.0), 8, 26.0f, 120.0f);
	}

	const FVector Hook((RdtGiant::TowerA.X0 + RdtGiant::TowerB.X1) * 0.5, -175.0, 320.0);
	// Piringnya bergeser ke X+ saat sudutnya positif, jadi putarannya terbalik terhadap sumbu Y.
	Plate->SetRelativeLocationAndRotation(Hook * S, AboutY(-M.Swing.Angle));

	const FVector Float = M.Well.GetBoat();
	const double Wave = M.Well.Level > 3.0 ? 1.0 : 0.0;
	Boat->SetRelativeLocationAndRotation((Float + FVector(0.0, 0.0, 0.5 * Wave * FMath::Sin(Time * 1.6))) * S, FRotator(1.4 * Wave * FMath::Sin(Time * 1.3), 40.0 * FMath::Sin(FMath::Min(1.0, M.Well.Sail) * UE_DOUBLE_PI), 1.8 * Wave * FMath::Sin(Time * 1.1)));
	Water->SetVisibility(M.Well.Level > 0.3);
	Water->SetRelativeLocation(FVector(424.0, 0.0, M.Well.Level * 0.5) * S);
	Water->SetRelativeScale3D(FVector(35.2, 50.0, FMath::Max(0.01, M.Well.Level / 10.0)));
	const bool bPours = M.Well.IsPouring();
	Fall->SetVisibility(bPours);
	if (bPours)
	{
		const double Fat = 1.0 + 0.12 * FMath::Sin(Time * 17.0);
		Fall->SetRelativeLocation(FVector(420.0, -40.0, (320.0 + M.Well.Level) * 0.5) * S);
		Fall->SetRelativeScale3D(FVector(1.5 * Fat, 1.5 * Fat, (320.0 - M.Well.Level) * 0.1));
		if (FMath::FRand() < DeltaTime * 14.0)
		{
			ARdtPuffs::Splash(GetWorld(), GetActorLocation() + FVector(420.0, -40.0, M.Well.Level) * S, 90.0f, 5, 26.0f, 330.0f);
		}
	}
	Plug->SetVisibility(M.Well.bPlugged);
	Plug->SetRelativeLocation((RdtGiant::Drain + FVector(0.0, 0.0, 2.0)) * S);
	Plug->SetRelativeScale3D(FVector(1.1, 1.1, 0.5));

	const FTransform Track = FRailSim::At(M.Rail.Along);
	Car->SetRelativeLocationAndRotation((Track.GetLocation() + FVector(0.0, 0.0, 1.6)) * S, Track.GetRotation());
	const FTransform Post = FRailSim::At(FRailSim::GateAt + 17.0);
	Barrier->SetRelativeLocationAndRotation((Post.GetLocation() + FVector(0.0, 12.0, 9.0)) * S, (FRotator(0.0, -90.0, 0.0) + FRotator(78.0 * M.Rail.GateOpen, 0.0, 0.0)).Quaternion());

	for (int32 Index = 0; Index < int32(EMemory::Count); ++Index)
	{
		const bool bReady = Index != int32(EMemory::Hens) || M.Herd.CountInside() == FHerdSim::Count;
		Hearts[Index]->SetVisibility(bReady && !M.Has(EMemory(Index)));
		Hearts[Index]->SetRelativeLocationAndRotation((RdtGiant::Hearts[Index] + FVector(0.0, 0.0, 7.0 + 0.8 * FMath::Sin(Time * 2.4 + Index))) * S, FRotator(0.0, Time * 80.0, 0.0));
		Hearts[Index]->SetRelativeScale3D(FVector(17.0));
	}
	for (int32 Index = 0; Index < Beads; ++Index)
	{
		Pearls[Index]->SetVisibility((M.Beads & (1u << Index)) == 0);
		Pearls[Index]->SetRelativeLocationAndRotation(BeadSpots[Index] * S + FVector(0.0, 0.0, 5.0 * FMath::Sin(Time * 2.2 + Index)), FRotator(0.0, Time * 70.0, 0.0));
	}

	PlayBars(DeltaTime);

	const FOyenSim& Oyen = M.Oyen;
	const bool bBoss = House->Beat == EStoryBeat::Bos;
	Ball->SetVisibility(bBoss && Oyen.Phase == 1 && Oyen.Mood != EOyen::Tangled);
	const FVector Spot = Oyen.GetBall();
	BallTurn += (Spot.X - LastBall) / 9.0;
	LastBall = Spot.X;
	Ball->SetRelativeLocationAndRotation(Spot * S, AboutY(FMath::RadiansToDegrees(BallTurn)));

	const bool bPaw = bBoss && Oyen.Mood >= EOyen::Aiming && Oyen.Mood <= EOyen::Ticklish;
	Paw->SetVisibility(bPaw);
	Aim->SetVisibility(bBoss && (Oyen.Mood == EOyen::Aiming || Oyen.Mood == EOyen::Slamming));
	if (bPaw)
	{
		const FVector Shoulder(RdtGiant::WindowX[Oyen.Window], RdtGiant::WindowY - 190.0, RdtGiant::WindowZ + 55.0);
		const double Laugh = Oyen.Mood == EOyen::Ticklish ? FMath::Sin(Time * 33.0) : 0.0;
		const double Tug = Oyen.Mood == EOyen::Stuck ? 1.8 * FMath::Abs(FMath::Sin(Time * 9.0)) : 0.0;
		const FVector Tip = Oyen.Paw + FVector(2.2 * Laugh, -Tug, Tug * 0.5 + 1.0);
		Paw->SetRelativeLocationAndRotation(Tip * S, FRotationMatrix::MakeFromXZ(Tip - Shoulder, FVector::UpVector).ToQuat());
		// Bayangan sasaran di lantai, makin kecil makin dekat hantamannya.
		const double Wide = 2.7 + Oyen.Paw.Z * 0.035;
		Aim->SetRelativeLocation(FVector(Oyen.Paw.X, Oyen.Paw.Y, 0.6) * S);
		Aim->SetRelativeScale3D(FVector(Wide, Wide, 0.02));
	}
	const bool bLooks = bBoss && Oyen.Mood == EOyen::Peeking;
	FaceIn = RdtMath::Ease(FaceIn, bLooks ? 1.0 : 0.0, DeltaTime, 5.0f);
	Face->SetVisibility(bBoss && FaceIn > 0.02);
	Face->SetRelativeLocationAndRotation(FVector(RdtGiant::WindowX[Oyen.Window], RdtGiant::WindowY - 82.0 - 260.0 * (1.0 - FaceIn), RdtGiant::WindowZ - 40.0) * S, FRotator(0.0, 90.0 + 4.0 * FMath::Sin(Time * 1.4), 5.0 * FMath::Sin(Time * 1.1)));
}

void ARdtGiantRoom::PlayBars(float DeltaTime)
{
	UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	FMusicSim& Music = House->Memories.Music;
	const AKiranaCharacter* Kirana = House->Kirana.Get();
	const int32 Now = Kirana && Kirana->IsOnGround() ? RdtGiant::BarUnder(House->GetKiranaFeet()) : Under;
	Struck = -1;
	if (Now != Under && Now >= 0)
	{
		Struck = Now;
		bStruckRight = Music.Step(Now);
		Dip[Now] = 1.0;
		static const float Notes[] = {1.0f, 1.125f, 1.25f, 1.5f, 1.667f, 2.0f};
		RdtAsset::Play(GetWorld(), TEXT("gambang"), bStruckRight ? 0.9f : 0.5f, Notes[Now]);
	}
	Under = Now;
	for (int32 Index = 0; Index < RdtGiant::Bars; ++Index)
	{
		Dip[Index] = RdtMath::Ease(Dip[Index], 0.0, DeltaTime, 7.0);
		Bars[Index]->SetRelativeLocation(FVector(RdtGiant::BarX + (Index + 0.5) * RdtGiant::BarWide, (RdtGiant::BarY0 + RdtGiant::BarY1) * 0.5, -0.7 * Dip[Index]) * RdtGiant::Scale);
		// Bernapas, bukan berkedip: bilahnya sebesar tempat tidur bagi Kirana, jadi kedip putih menyilaukan. Padam sesudah Oyen tidur.
		const bool bLit = Index == Music.Next && House->Memories.Oyen.Mood != EOyen::Asleep;
		Paints[Index]->SetScalarParameterValue(TEXT("Nyala"), bLit ? 1.15f + 0.65f * float(FMath::Sin(Time * 5.0)) : 0.0f);
	}
}
