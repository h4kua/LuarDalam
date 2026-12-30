#include "RdtSpring.h"
#include "RdtCelah.h"
#include "Components/AudioComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HouseCarried.h"
#include "HouseStateSubsystem.h"
#include "RdtCharacters.h"
#include "RdtGameMode.h"
#include "RdtMath.h"
#include "RdtPad.h"
#include "RdtPuffs.h"
#include "RdtSound.h"
#include "RdtTilt.h"
#include "RumahDiTangan.h"

namespace
{
	/** Dari poros gantungan ke lantai rumah. */
	const FVector Hanging(0.0, 0.0, RdtSpring::HouseZ - RdtSpring::RailZ);
	/** Rumah yang diikat di rakit, terhadap titik nol rakitnya. */
	const FVector Tied(0.0, -55.0, 41.0 + 15.0);
	constexpr double Ceiling = 604.0;
	/** Katrol papan angkat di atas rel. */
	const FVector Pulley(1205.0, RdtSpring::RailY, Ceiling);
	/** Kait rantai menunggu di sini, dan ujung satunya di pintu air. */
	const FVector HookRest(RdtSpring::ChainX + 26.0, RdtSpring::RailY, RdtSpring::RailZ + 26.0);
	const FVector Latch = RdtSpring::Gate + FVector(-11.0, 0.0, 140.0);
	constexpr int32 LinkCount = 56, StrandCount = 9, BatCount = 26;
	const FVector WheelHub = RdtSpring::Wheel + FVector(0.0, 17.0, 78.0);

	FVector World3D(const FVector& Local) { return UHouseStateSubsystem::SpringOrigin + Local; }

	/** Tali satu meter yang direntangkan dari A ke B. */
	FTransform Stretch(const FVector& A, const FVector& B, double Thick = 1.0)
	{
		const FVector Way = B - A;
		return FTransform(FRotationMatrix::MakeFromZ(Way).ToQuat(), World3D(A), FVector(Thick, Thick, FMath::Max(Way.Size(), 1.0) / 100.0));
	}
}

ARdtSpring* ARdtSpring::Find(const UWorld* World)
{
	for (ARdtSpring* Found : TActorRange<ARdtSpring>(World))
	{
		return Found;
	}
	return nullptr;
}

UStaticMeshComponent* ARdtSpring::Add(const TCHAR* Mesh, bool bSolid)
{
	UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(FName(FString::Printf(TEXT("Bagian%d"), Wanted.Num())));
	Part->SetupAttachment(RootComponent);
	Part->SetAbsolute(true, true, true);
	Part->SetCollisionProfileName(TEXT("NoCollision"));
	Wanted.Add({Part, Mesh});
	if (bSolid)
	{
		Blocks.Add(Part);
	}
	return Part;
}

UInstancedStaticMeshComponent* ARdtSpring::AddMany(const TCHAR* Mesh, int32 Count)
{
	UInstancedStaticMeshComponent* Part = CreateDefaultSubobject<UInstancedStaticMeshComponent>(FName(FString::Printf(TEXT("Banyak%d"), Wanted.Num())));
	Part->SetupAttachment(RootComponent);
	Part->SetAbsolute(true, true, true);
	Part->SetCollisionProfileName(TEXT("NoCollision"));
	Part->SetCastShadow(false);
	Wanted.Add({Part, Mesh});
	return Part;
}

ARdtSpring::ARdtSpring()
{
	PrimaryActorTick.bCanEverTick = true;
	// Sebelum Damar bergerak: ia berdiri di atas papan angkat dan rakit ini.
	PrimaryActorTick.TickGroup = TG_PrePhysics;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	RootComponent->SetMobility(EComponentMobility::Movable);
	Water = Add(TEXT("SM_AirGua"));
	Trolley = Add(TEXT("SM_LoriKakek"));
	Hanger = Add(TEXT("SM_GantunganRumah"));
	Wedge = Add(TEXT("SM_BajiRel"));
	LiftPlank = Add(TEXT("SM_PapanAngkat"), true);
	for (TObjectPtr<UStaticMeshComponent>& Rope : Ropes)
	{
		Rope = Add(TEXT("SM_TaliGua"));
	}
	RidePlank = Add(TEXT("SM_PapanGantung"), true);
	for (TObjectPtr<UStaticMeshComponent>& Rope : RideRopes)
	{
		Rope = Add(TEXT("SM_TaliGua"));
	}
	const TCHAR* const SpikeNames[] = {TEXT("SM_BatuJuntai_A"), TEXT("SM_BatuJuntai_B")};
	for (int32 Index = 0; Index < RdtSpring::Spikes; ++Index)
	{
		SpikeRocks[Index] = Add(SpikeNames[Index % 2]);
		// Sesudah dilewati, batunya ada di antara kamera dan Damar. Turunan bertopengnya menipis di depan kamera.
		if (UMaterialInterface* Thin = RdtAsset::Material(TEXT("MS_Batu_Gua")))
		{
			SpikeRocks[Index]->SetMaterial(0, Thin);
		}
	}
	LeverBase = Add(TEXT("SM_TuasAlas"));
	LeverArm = Add(TEXT("SM_TuasGagang"));
	const TCHAR* const RootNames[] = {TEXT("SM_AkarGua_A"), TEXT("SM_AkarGua_B"), TEXT("SM_AkarGua_C")};
	for (int32 Index = 0; Index < FSpringSim::RootHits; ++Index)
	{
		Roots[Index] = Add(RootNames[Index]);
	}
	Knot = Add(TEXT("SM_AkarSimpul"));
	GateDoor = Add(TEXT("SM_PintuAir"));
	GateFrame = Add(TEXT("SM_RangkaPintuAir"));
	ValveBase = Add(TEXT("SM_KeranAlas"));
	ValveWheel = Add(TEXT("SM_KeranRoda"));
	Raft = Add(TEXT("SM_RakitDrum"), true);
	for (TObjectPtr<UStaticMeshComponent>& Beam : Beams)
	{
		Beam = Add(TEXT("SM_BalokSumur"));
	}
	for (TObjectPtr<UStaticMeshComponent>& Door : Doors)
	{
		Door = Add(TEXT("SM_DaunPintuTanah"));
	}
	Lock = Add(TEXT("SM_Gembok"));
	Lid = Add(TEXT("SM_TutupSumur"));
	WellWater = Add(TEXT("SM_AirSumur"));
	Cord = Add(TEXT("SM_TaliLampu"));
	Links = AddMany(TEXT("SM_MataRantai"), LinkCount);
	Strand = AddMany(TEXT("SM_AkarUjung"), StrandCount);
	Bodies = AddMany(TEXT("SM_Kelelawar"), BatCount);
	Wings = AddMany(TEXT("SM_KelelawarSayap"), 2 * BatCount);
	Lamp = CreateDefaultSubobject<UPointLightComponent>(TEXT("Lampu"));
	Lamp->SetupAttachment(RootComponent);
	Lamp->SetAbsolute(true, true, true);
	Lamp->SetCastShadows(false);
	Lamp->bUseInverseSquaredFalloff = false;
	Lamp->LightFalloffExponent = 0.9f;
	Lamp->bUseTemperature = true;
	Lamp->Temperature = 4500.0f;
	Lamp->SetVisibility(false);
}

void ARdtSpring::BeginPlay()
{
	for (const TPair<UStaticMeshComponent*, FString>& Part : Wanted)
	{
		Part.Key->SetStaticMesh(RdtAsset::Mesh(*Part.Value));
	}
	Super::BeginPlay();
	// Dasar gua dan anak tangganya kelihatan dari pintu tanah begitu kedua daunnya terbuka.
	const UHouseStateSubsystem* Inside = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	ARdtCelah* Hole = ARdtCelah::Open(GetWorld(), RdtSpring::Door + FVector(0.0, -92.0, 2.0), FRotator(-90.0, 90.0, 0.0), FVector2D(148.0, 184.0), UHouseStateSubsystem::SpringOrigin + RdtSpring::Enter + FVector(0.0, -92.0, 230.0),
		[Inside]() { return Inside->Spring.bOpen && !Inside->Spring.bInside; });
	Hole->WatchDamar();
	for (UStaticMeshComponent* Block : Blocks)
	{
		Block->SetCollisionProfileName(TEXT("BlockAllDynamic"));
		Block->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	}
	Water->SetCastShadow(false);
	WellWater->SetCastShadow(false);
	WellWater->SetVisibility(false);
	LeverBase->SetWorldLocation(World3D(RdtSpring::Pin));
	GateFrame->SetWorldLocation(World3D(RdtSpring::Gate));
	ValveBase->SetWorldLocation(World3D(RdtSpring::Wheel));
	for (int32 Index = 0; Index < RdtSpring::Spikes; ++Index)
	{
		const RdtSpring::FSpike& Spike = RdtSpring::SpikeSpots[Index];
		SpikeRocks[Index]->SetWorldLocationAndRotation(World3D(FVector(Spike.X, RdtSpring::PlankY + 40.0 * Spike.Side, 0.0)), FRotator(0.0, Spike.Side > 0 ? 180.0 : 0.0, 0.0));
	}
	const auto Rope = [this](int32 Index, const FVector& A, const FVector& B) { Ropes[Index]->SetWorldTransform(Stretch(A, B)); };
	Rope(4, Pulley, RdtSpring::Lift + FVector(0.0, 0.0, Ceiling));
	for (int32 Index = 0; Index < RdtSpring::Beams; ++Index)
	{
		const RdtSpring::FBeam& Beam = RdtSpring::BeamSpots[Index];
		Beams[Index]->SetWorldLocationAndRotation(World3D(FVector(RdtSpring::ShaftX + Beam.Tip, Beam.Side < 0 ? 30.0 : 78.0, Beam.Z)), FRotator(0.0, Beam.Side < 0 ? 0.0 : 180.0, 0.0));
	}
	WellWater->SetWorldLocation(RdtSpring::Lid + FVector(0.0, 0.0, 40.0));

	FRandomStream Dice(1945);
	for (int32 Index = 0; Index < BatCount; ++Index)
	{
		FBat& Bat = Bats.AddDefaulted_GetRef();
		// Tidur bergerombol di tiga sarang, tepat di atas relnya.
		const RdtSpring::FRoost& Roost = RdtSpring::RoostSpots[Index % RdtSpring::Roosts];
		Bat.Home = FVector(Dice.FRandRange(Roost.From, Roost.To), Dice.FRandRange(-190.0, 150.0), Dice.FRandRange(548.0, 586.0));
		Bat.Pos = Bat.Home;
		Bat.Seed = Dice.FRandRange(0.0, 10.0);
		Bat.Yaw = Dice.FRandRange(-180.0, 180.0);
		Bodies->AddInstance(FTransform(Bat.Home), true);
		Wings->AddInstance(FTransform(Bat.Home), true);
		Wings->AddInstance(FTransform(Bat.Home), true);
	}
	for (int32 Index = 0; Index < LinkCount; ++Index)
	{
		Links->AddInstance(FTransform(World3D(Latch)), true);
	}
	for (int32 Index = 0; Index < StrandCount; ++Index)
	{
		Strand->AddInstance(FTransform(World3D(RdtSpring::RootEnd)), true);
	}
	RollSound = RdtAsset::Loop(this, TEXT("lori"));
	FloodSound = RdtAsset::Loop(this, TEXT("deras"));
	HouseSpot = FTransform(World3D(FVector(0.0, RdtSpring::RailY, RdtSpring::RailZ) + Hanging));
}

FVector ARdtSpring::GetDeck() const
{
	return Raft->GetComponentTransform().TransformPosition(FVector(0.0, 0.0, 38.0));
}

FVector ARdtSpring::GetKnot(bool bRight) const
{
	return Knot->GetComponentLocation() + FVector(bRight ? 9.0 : -9.0, 6.0, bRight ? 4.0 : -4.0);
}

FVector ARdtSpring::GetLever() const
{
	return LeverArm->GetComponentTransform().TransformPosition(FVector(0.0, 4.0, 78.0));
}

FVector ARdtSpring::GetRim(bool bRight) const
{
	// Kedua tangan berpindah pegangan setiap seperempat putaran, jadi tidak pernah menyilang.
	const double Turn = FMath::Fmod(WheelTurn, UE_DOUBLE_HALF_PI) - UE_DOUBLE_PI * 0.25 + (bRight ? 0.0 : UE_DOUBLE_PI);
	return World3D(WheelHub + FVector(27.0 * FMath::Cos(Turn), 5.0, 27.0 * FMath::Sin(Turn)));
}

FVector ARdtSpring::GetLastStand() const
{
	const RdtSpring::FFoothold& Spot = RdtSpring::Floor[FMath::Max(0, LastFoothold)];
	return World3D(FVector(FMath::Min(Spot.At.X + (LastFoothold == 0 ? 90.0 : 0.0), Spot.At.X + Spot.Half.X - 40.0), Spot.At.Y, Spot.Top));
}

void ARdtSpring::Burst()
{
	BurstAge = 0.0;
	RdtAsset::Play(GetWorld(), TEXT("brak"), 0.9f, 1.2f);
	RdtAsset::Play(GetWorld(), TEXT("cebur"), 1.0f, 0.8f);
}

void ARdtSpring::RunRules(double Dt)
{
	UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	FSpringSim& Sim = House->Spring;
	const ADamarCharacter* Damar = House->Damar.Get();
	FSpringInput Now;
	Now.Kirana = House->GetKiranaFeet().X;
	Now.Damar = Damar->GetActorLocation() - FVector(0.0, 0.0, 96.0) - UHouseStateSubsystem::SpringOrigin;
	Now.bGround = Damar->IsOnGround() && Damar->GetOut() == EOut::None;
	const FVector Deck = GetDeck() - UHouseStateSubsystem::SpringOrigin;
	Now.bOnRaft = FMath::Abs(Now.Damar.X - Deck.X) < RdtSpring::RaftHalf + 20.0 && FMath::Abs(Now.Damar.Y - Deck.Y) < RdtSpring::RaftHalf + 20.0 && Now.Damar.Z > Deck.Z - 16.0 && Now.Damar.Z < Deck.Z + 130.0;
	const FVector OnPlank = RidePlank->GetComponentTransform().InverseTransformPosition(Damar->GetActorLocation() - FVector(0.0, 0.0, 96.0));
	// Melompat kecil di papan masih dihitung naik, supaya lorinya tidak langsung ditinggal.
	Now.bOnPlank = FMath::Abs(OnPlank.X) < RdtSpring::PlankHalf.X + 14.0 && FMath::Abs(OnPlank.Y) < RdtSpring::PlankHalf.Y + 14.0 && OnPlank.Z > -20.0 && OnPlank.Z < 130.0 && Damar->GetOut() == EOut::None;
	Now.bPin = bPin;
	Now.bPull = bPull;
	Now.bTurn = bTurn;
	Now.bFlash = bFlash;
	Now.bDamarDown = Damar->IsDown();
	Now.bKiranaDown = House->Kirana->IsDown();
	Now.bHold = House->Kirana->IsGripping();
	bPin = bPull = bTurn = bFlash = false;

	if (Sim.bInside && Now.bGround)
	{
		for (int32 Index = 0; Index < RdtSpring::Footholds; ++Index)
		{
			const RdtSpring::FFoothold& Spot = RdtSpring::Floor[Index];
			if (FMath::Abs(Now.Damar.X - Spot.At.X) < Spot.Half.X && FMath::Abs(Now.Damar.Y - Spot.At.Y) < Spot.Half.Y && FMath::Abs(Now.Damar.Z - Spot.Top) < 24.0)
			{
				// Kelelawarnya mengembalikan Damar satu batu ke belakang, bukan ke batu yang sama.
				LastFoothold = FMath::Max(0, Index - 1);
			}
		}
	}
	// Lompatan dan pijakan baru membuat rakitnya terangguk.
	if (Now.bOnRaft && Now.bGround && !bWasOnRaft)
	{
		RaftDipSpeed -= 42.0;
		if (Sim.bInside)
		{
			RdtAsset::Vary(House->Damar.Get(), TEXT("bentur_kayu"), 3, 0.35f, 0.2f, 0.8f);
			ARdtPuffs::Splash(GetWorld(), GetDeck() - FVector(0.0, 0.0, 36.0), 100.0f, 7, 4.0f, 90.0f);
		}
	}
	bWasOnRaft = Now.bOnRaft && Now.bGround;

	// Ceritanya membaca daftar yang sama sesudah ini, jadi di sini hanya kejadian yang baru.
	const int32 Old = Sim.Events.Num();
	const double Step = Dt > 0.02 ? Dt * 0.5 : Dt;
	// Selama adegan, lorinya ikut menunggu.
	for (int32 Index = 0; Index < (House->bScene ? 0 : Dt > 0.02 ? 2 : 1); ++Index)
	{
		Sim.Advance(Step, Now);
		Now.bPin = Now.bPull = Now.bTurn = Now.bFlash = false;
	}
	if (Sim.bInside)
	{
		// Miringnya terasa di dalam, sama persis dengan yang terlihat dari luar.
		House->Tilt = FVector2D(Sim.GetTilt(), 0.0);
	}
	for (int32 Index = Old; Index < Sim.Events.Num(); ++Index)
	{
		Tell(Sim.Events[Index]);
	}
}

void ARdtSpring::Tell(ESpringEvent Event)
{
	UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FSpringSim& Sim = House->Spring;
	ADamarCharacter* Damar = House->Damar.Get();
	AKiranaCharacter* Kirana = House->Kirana.Get();
	const UWorld* World = GetWorld();
	const FVector Rail = World3D(FVector(Sim.X, RdtSpring::RailY, RdtSpring::RailZ));
	switch (Event)
	{
	case ESpringEvent::Swarm:
	{
		// Semuanya menyerbu ke jendela yang menyala, dan lorinya terdorong mundur.
		House->Jolt += FVector(-7.0, 0.0, 2.0);
		RideDipSpeed -= 60.0;
		RideRollSpeed += FMath::RandBool() ? 40.0 : -40.0;
		RdtPad::Rumble(Kirana, 0.6f, 0.35f);
		RdtAsset::Play(World, TEXT("derit"), 0.5f, 1.2f);
		RdtAsset::Vary(Damar, TEXT("kelelawar"), 3, 1.0f, 0.0f);
		RdtAsset::Play(Damar, TEXT("kaget_damar"), 0.8f);
		RdtPad::Rumble(Damar, 0.7f, 0.35f);
		break;
	}
	case ESpringEvent::LampOut:
	case ESpringEvent::LampBack:
		RdtAsset::Play(World, TEXT("saklar"), 0.7f, Event == ESpringEvent::LampOut ? 0.85f : 1.2f);
		break;
	case ESpringEvent::Bonk:
		RdtAsset::Vary(World, TEXT("bentur_kayu"), 3, 0.8f, 0.0f, 0.7f);
		RdtAsset::Play(Damar, TEXT("kaget_damar"), 0.7f, 1.1f);
		GetWorld()->GetAuthGameMode<ARdtGameMode>()->Freeze(0.06);
		RideDipSpeed -= 50.0;
		House->Jolt += FVector(-5.0, 0.0, 1.0);
		RdtPad::Rumble(Damar, 0.8f, 0.2f);
		RdtPad::Rumble(Kirana, 0.35f, 0.12f);
		ARdtPuffs::Dust(World, Damar->GetActorLocation() + FVector(20.0, 0.0, 86.0), FVector(16.0, 20.0, 12.0), 10, 8.0f, 90.0f);
		break;
	case ESpringEvent::Docked:
		RdtAsset::Vary(World, TEXT("bentur_kayu"), 3, 0.7f, 0.0f, 0.8f);
		RdtAsset::Play(World, TEXT("jepret"), 0.6f, 0.8f);
		RdtPad::Rumble(Damar, 0.5f, 0.15f);
		break;
	case ESpringEvent::Hooked:
		RdtAsset::Vary(World, TEXT("bentur_logam"), 3, 0.6f, 0.0f, 0.9f);
		RdtAsset::Play(World, TEXT("derit"), 0.4f, 1.3f);
		break;
	case ESpringEvent::Pinned:
		PinAge = 0.0;
		RdtAsset::Play(World, TEXT("saklar"), 0.8f, 0.6f);
		RdtPad::Rumble(Damar, 0.4f, 0.12f);
		break;
	case ESpringEvent::RootTears:
	case ESpringEvent::RootGone:
		RootFall[FMath::Clamp(Sim.Tears - 1, 0, FSpringSim::RootHits - 1)] = 0.0;
		KnotSpeed += 260.0;
		RdtAsset::Play(World, TEXT("akar_putus"), 1.0f, FMath::FRandRange(0.94f, 1.06f));
		RdtAsset::Play(World, TEXT("brak"), 0.45f, 1.1f);
		GetWorld()->GetAuthGameMode<ARdtGameMode>()->Freeze(0.08);
		House->Jolt += FVector(-6.0, 0.0, 2.0);
		RdtPad::Rumble(Damar, 0.7f, 0.22f);
		RdtPad::Rumble(Kirana, 0.8f, 0.25f);
		ARdtPuffs::Dust(World, World3D(FVector(RdtSpring::RootX, RdtSpring::RailY, RdtSpring::RailZ)), FVector(24.0, 18.0, 30.0), 16, 12.0f, 150.0f);
		break;
	case ESpringEvent::RootHolds:
		RdtAsset::Play(World, TEXT("boing"), 0.6f, 0.6f);
		RdtAsset::Vary(World, TEXT("derit_halus"), 3, 0.7f, 0.0f, 0.8f);
		House->Jolt += FVector(-4.0, 0.0, 1.0);
		RdtPad::Rumble(Kirana, 0.5f, 0.18f);
		ARdtPuffs::Dust(World, Rail, FVector(12.0, 12.0, 16.0), 6, 9.0f, 80.0f);
		break;
	case ESpringEvent::Chained:
	case ESpringEvent::ChainTaut:
		RdtAsset::Play(World, TEXT("rantai"), Event == ESpringEvent::Chained ? 0.9f : 0.6f, Event == ESpringEvent::Chained ? 1.0f : 1.2f);
		RdtPad::Rumble(Kirana, 0.3f, 0.1f);
		break;
	case ESpringEvent::GateSpits:
		RdtAsset::Play(World, TEXT("cebur"), 0.9f, 1.25f);
		RdtAsset::Play(World, TEXT("rantai"), 0.8f, 0.85f);
		GateSpeed += 90.0;
		House->Jolt += FVector(6.0, 0.0, 1.0);
		RdtPad::Rumble(Damar, 0.7f, 0.2f);
		RdtPad::Rumble(Kirana, 0.5f, 0.2f);
		break;
	case ESpringEvent::GateOpens:
		RdtAsset::Play(World, TEXT("gerbang"), 0.8f, 0.8f);
		RdtAsset::Play(World, TEXT("runtuh"), 0.8f, 0.9f);
		GetWorld()->GetAuthGameMode<ARdtGameMode>()->Freeze(0.1);
		RdtPad::Rumble(Damar, 0.9f, 0.5f);
		RdtPad::Rumble(Kirana, 0.6f, 0.5f);
		break;
	case ESpringEvent::Afloat:
		RdtAsset::Play(World, TEXT("jepret"), 0.8f, 0.8f);
		RdtAsset::Vary(World, TEXT("bentur_kayu"), 3, 0.6f, 0.0f, 0.7f);
		break;
	case ESpringEvent::Scrape:
		RdtAsset::Vary(World, TEXT("bentur_kayu"), 3, 0.8f, 0.1f, 0.75f);
		RdtAsset::Vary(World, TEXT("derit_halus"), 3, 0.6f, 0.2f, 0.7f);
		RaftDipSpeed -= 38.0;
		RdtPad::Rumble(Damar, 0.5f, 0.15f);
		RdtPad::Rumble(Kirana, 0.35f, 0.15f);
		ARdtPuffs::Dust(World, World3D(FVector(RdtSpring::ShaftX + Sim.RaftX, RdtSpring::RaftY, Sim.Level + RdtSpring::HeadRoom)), FVector(70.0, 40.0, 4.0), 9, 8.0f, 60.0f);
		break;
	case ESpringEvent::Squeeze:
	case ESpringEvent::Topple:
	case ESpringEvent::Slam:
		RdtAsset::Vary(World, TEXT("bentur_kayu"), 3, 1.0f, 0.0f, 0.6f);
		RdtAsset::Play(World, TEXT("cebur"), 0.7f, 0.9f);
		RaftDipSpeed -= 90.0;
		House->Jolt += FVector(Event == ESpringEvent::Topple ? 16.0 * FMath::Sign(Sim.GetSwell()) : 0.08 * Sim.RaftV, 0.0, 9.0);
		RdtPad::Rumble(Damar, 0.8f, 0.35f);
		RdtPad::Rumble(Kirana, 0.8f, 0.35f);
		ARdtPuffs::Splash(World, GetDeck(), 110.0f, 20, 9.0f, 220.0f);
		break;
	default:
		break;
	}
}

void ARdtSpring::PlaceHouse(double Dt)
{
	UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FSpringSim& Sim = House->Spring;
	const FQuat Lean(RdtTilt::HouseRotation(FVector2D(Sim.GetTilt(), 0.0)));
	const FVector Pivot(Sim.X, RdtSpring::RailY, RdtSpring::RailZ);
	const FVector OnRail = Pivot + Lean.RotateVector(Hanging);
	FVector Spot = OnRail;
	HouseLean = Lean;
	if (Sim.bAfloat)
	{
		// Talinya putus, alasnya melayang turun, dan duduk di rakit dengan satu pantulan.
		Moved = FMath::Min(3.0, Moved + Dt / 0.9);
		const double Part = FMath::SmoothStep(0.0, 1.0, Moved), After = FMath::Max(0.0, Moved - 1.0);
		const FTransform Deck = Raft->GetComponentTransform();
		const FVector OnRaft = Deck.TransformPosition(Tied) - UHouseStateSubsystem::SpringOrigin + FVector(0.0, 0.0, After > 0.0 ? 5.0 * FMath::Exp(-4.0 * After) * FMath::Abs(FMath::Sin(9.0 * After)) : 0.0);
		Spot = FMath::Lerp(OnRail, OnRaft, Part) + FVector(0.0, 0.0, 46.0 * FMath::Sin(UE_DOUBLE_PI * Part));
		HouseLean = FQuat::Slerp(Lean, Deck.GetRotation(), Part);
	}
	HouseSpot = FTransform(FQuat::Identity, World3D(Spot));
	if (AHouseCarried* Carried = House->House.Get())
	{
		Carried->Hang(HouseSpot, HouseLean);
	}
	Lamp->SetWorldLocation(World3D(Spot + HouseLean.RotateVector(FVector(0.0, 34.0, 10.0))));
	// Lampu minyak tidak pernah benar-benar diam.
	const double Flicker = 1.0 + 0.05 * FMath::Sin(Time * 11.0) * FMath::Sin(Time * 3.7);
	Lamp->SetAttenuationRadius(float(FSpringSim::Glow * 1.25));
	LampPower = RdtMath::Ease(LampPower, Sim.IsDark() ? 0.0 : Flicker, Dt, Sim.IsDark() ? 20.0 : 9.0);
	// Lebih dari ini, kulit dan baju Damar ikut jadi kuning rata waktu lampunya dekat.
	Lamp->SetIntensity(float(3.6 * LampPower));
}

FVector ARdtSpring::GetRideRope(double Side) const
{
	// Tali di sisi yang diminta, setinggi dada.
	return RidePlank->GetComponentTransform().TransformPosition(FVector(6.0, Side * (RdtSpring::PlankHalf.Y - 6.0), 112.0));
}

void ARdtSpring::ShowRide(double Dt)
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FSpringSim& Sim = House->Spring;
	const ADamarCharacter* Damar = House->Damar.Get();
	const bool bStands = Damar->IsOnGround() && Damar->GetMovementBaseObject() == RidePlank;
	if (bStands && !bWasOnPlank)
	{
		RideDipSpeed -= 46.0;
		RdtAsset::Vary(GetWorld(), TEXT("derit_halus"), 3, 0.5f, 0.1f, 0.9f);
	}
	bWasOnPlank = bStands;
	const double At = Sim.bDocked ? RdtSpring::RideDock : Sim.X;
	const FVector Rest(At, RdtSpring::PlankY, RdtSpring::PlankTop);
	const double Off = bStands ? (Damar->GetActorLocation().Y - World3D(Rest).Y) / RdtSpring::PlankHalf.Y : 0.0;
	RdtMath::Spring(RideDip, RideDipSpeed, bStands ? -4.0 : 0.0, 90.0, 6.0, Dt);
	RdtMath::Spring(RideRoll, RideRollSpeed, -4.5 * Off, 46.0, 4.5, Dt);
	// Sesudah merapat papannya bersandar di batu, jadi ayunannya tinggal sedikit.
	const double Loose = Sim.bDocked ? 0.15 : 1.0;
	const FQuat Tip = FQuat(FVector::YAxisVector, FMath::DegreesToRadians(1.3 * Loose * Sim.Swing)) * FQuat(FVector::XAxisVector, FMath::DegreesToRadians(Loose * (RideRoll + 0.5 * FMath::Sin(Time * 1.4))));
	RidePlank->SetWorldLocationAndRotation(World3D(Rest + FVector(-1.6 * Loose * Sim.Swing, 0.0, RideDip)), Tip);
	// Empat tali bertemu di satu gelang, dan gelangnya tergantung di lengan lori. Di teras, gelangnya berpindah ke kait langit-langit.
	const FVector Hoop = FVector(At, RdtSpring::PlankY, RdtSpring::RailZ + 92.0);
	for (int32 Index = 0; Index < 4; ++Index)
	{
		const FVector Corner((Index & 1 ? 1.0 : -1.0) * (RdtSpring::PlankHalf.X - 6.0), (Index & 2 ? 1.0 : -1.0) * (RdtSpring::PlankHalf.Y - 4.0), 0.0);
		const FVector Foot = RidePlank->GetComponentTransform().TransformPosition(Corner) - UHouseStateSubsystem::SpringOrigin;
		RideRopes[Index]->SetWorldTransform(Stretch(Foot, Hoop, 1.2));
	}
	if (Sim.bDocked)
	{
		RideRopes[4]->SetWorldTransform(Stretch(Hoop, FVector(RdtSpring::RideDock, RdtSpring::PlankY, Ceiling), 1.4));
		RideRopes[5]->SetVisibility(false);
	}
	else
	{
		const FVector Mast(Sim.X, RdtSpring::RailY, RdtSpring::RailZ + 6.0), Top(Sim.X, RdtSpring::RailY + 20.0, RdtSpring::RailZ + 104.0);
		RideRopes[4]->SetWorldTransform(Stretch(Top, Hoop, 3.4));
		RideRopes[5]->SetWorldTransform(Stretch(Mast, Top, 3.4));
	}
}

void ARdtSpring::ShowRail(double Dt)
{
	const FSpringSim& Sim = GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Spring;
	const FQuat Lean(RdtTilt::HouseRotation(FVector2D(Sim.GetTilt(), 0.0)));
	const FVector Pivot(Sim.X, RdtSpring::RailY, RdtSpring::RailZ);
	// Getar halus sambungan rel terasa selama lorinya melaju.
	const double Rattle = 0.5 * FMath::Clamp(FMath::Abs(Sim.V) / 200.0, 0.0, 1.0) * FMath::Sin(Sim.X * 0.33);
	Trolley->SetWorldLocationAndRotation(World3D(Pivot + FVector(0.0, 0.0, Rattle)), FQuat::Slerp(FQuat::Identity, Lean, 0.15));
	Hanger->SetVisibility(!Sim.bAfloat || Moved < 0.35);
	Hanger->SetWorldLocationAndRotation(World3D(Pivot + FVector(0.0, 0.0, Rattle)), Lean);

	PinAge += Dt;
	// Pasaknya jatuh begitu tuasnya ditarik, dan duduk di belakang roda.
	const double Drop = FMath::Max(0.0, 32.0 - 0.5 * 980.0 * FMath::Square(FMath::Min(PinAge, 1.0)));
	Wedge->SetWorldLocation(World3D(FVector(RdtSpring::HookTo - 34.0, RdtSpring::RailY, RdtSpring::RailZ + (Sim.bPinned ? Drop : 32.0))));
	RdtMath::Spring(PinSwing, PinSpeed, Sim.bPinned ? 1.0 : -1.0, 150.0, 13.0, Dt);
	LeverArm->SetWorldLocationAndRotation(World3D(RdtSpring::Pin + FVector(0.0, 0.0, 40.0)), FRotator(-34.0 * PinSwing, 0.0, 0.0));

	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const ADamarCharacter* Damar = House->Damar.Get();
	const bool bStands = Damar->IsOnGround() && Damar->GetMovementBaseObject() == LiftPlank;
	RdtMath::Spring(LiftDip, LiftDipSpeed, bStands ? -5.0 : 0.0, 120.0, 9.0, Dt);
	const FVector Plank = RdtSpring::Lift + FVector(0.0, 0.0, Sim.GetLiftTop() + LiftDip);
	const FVector2D Off = bStands ? FVector2D(Damar->GetActorLocation() - World3D(Plank)) / RdtSpring::LiftHalf : FVector2D::ZeroVector;
	const FQuat Tip = FQuat(FVector::YAxisVector, FMath::DegreesToRadians(1.6 * Off.X)) * FQuat(FVector::XAxisVector, FMath::DegreesToRadians(-1.6 * Off.Y));
	LiftPlank->SetWorldLocationAndRotation(World3D(Plank), FQuat::Slerp(LiftPlank->GetComponentQuat(), Tip, FMath::Min(1.0, Dt * 6.0)));
	for (int32 Index = 0; Index < 4; ++Index)
	{
		const FVector Corner((Index & 1 ? 1.0 : -1.0) * 50.0, (Index & 2 ? 1.0 : -1.0) * 63.0, -3.0);
		Ropes[Index]->SetWorldTransform(Stretch(Plank + LiftPlank->GetComponentQuat().RotateVector(Corner), RdtSpring::Lift + FVector(Corner.X * 0.12, Corner.Y * 0.12, Ceiling)));
	}
	// Ujung talinya menunggu di rel, lalu ikut ditarik lori. Itu sebabnya papannya naik.
	Ropes[5]->SetWorldTransform(Stretch(Pulley, FVector(FMath::Clamp(Sim.X - 16.0, RdtSpring::HookFrom - 16.0, RdtSpring::HookTo - 16.0), RdtSpring::RailY, RdtSpring::RailZ + 12.0)));

	// Akar: bergetar saat ditabrak, dan yang putus jatuh ke air.
	const double Shake = 5.0 * FMath::Exp(-4.0 * Sim.RamAge) * FMath::Sin(24.0 * Sim.RamAge);
	for (int32 Index = 0; Index < FSpringSim::RootHits; ++Index)
	{
		double& Age = RootFall[Index];
		if (Age < 0.0)
		{
			Roots[Index]->SetVisibility(!Sim.bDone);
			Roots[Index]->SetWorldLocationAndRotation(World3D(FVector(RdtSpring::RootX, RdtSpring::RailY, 620.0)), FQuat(FVector::YAxisVector, FMath::DegreesToRadians(-Shake * (0.7 + 0.3 * Index) - 1.2 * Sim.Tension)));
			continue;
		}
		const double Before = -500.0 * Age * Age;
		Age += Dt;
		const double Down = -500.0 * Age * Age;
		if (Before > -200.0 && Down <= -200.0)
		{
			const FVector Spot = World3D(FVector(RdtSpring::RootX, RdtSpring::RailY, Sim.Level));
			ARdtPuffs::Splash(GetWorld(), Spot, 30.0f, 14, 7.0f, 230.0f);
			RdtAsset::Play(GetWorld(), TEXT("cebur"), 0.6f, 1.1f);
		}
		Roots[Index]->SetVisibility(Down > -700.0);
		Roots[Index]->SetWorldLocationAndRotation(World3D(FVector(RdtSpring::RootX, RdtSpring::RailY, 620.0 + Down)), FQuat(FVector::YAxisVector, FMath::DegreesToRadians(26.0 * Age * (Index - 1.2))));
	}

	// Sulurnya kencang selama ditarik, kendur begitu dilepas.
	const bool bGone = Sim.Tears >= FSpringSim::RootHits;
	RdtMath::Spring(KnotPull, KnotSpeed, bGone ? 0.0 : 30.0 * Sim.Tension, 130.0, 12.0, Dt);
	const FVector High(RdtSpring::RootX, RdtSpring::RailY + 14.0, RdtSpring::RailZ - 26.0);
	const FVector Grip = RdtSpring::RootEnd + FVector(-12.0 + 2.0 * FMath::Sin(Time * 1.3), 8.0 + KnotPull, 104.0 - 0.35 * KnotPull);
	Knot->SetVisibility(!bGone);
	Knot->SetWorldLocationAndRotation(World3D(Grip), FRotator(0.0, 90.0, 0.0));
	Strand->SetVisibility(!bGone);
	const double Slack = FMath::Lerp(52.0, 3.0, FMath::Min(1.0, Sim.Tension * 1.6)) + 2.0 * FMath::Sin(Time * 2.1) * (1.0 - Sim.Tension);
	auto Curve = [&](double T) { return FMath::Lerp(High, Grip, T) - FVector(0.0, 0.0, 4.0 * Slack * T * (1.0 - T)); };
	for (int32 Index = 0; Index < StrandCount; ++Index)
	{
		Strand->UpdateInstanceTransform(Index, Stretch(Curve(double(Index) / StrandCount), Curve(double(Index + 1) / StrandCount), 0.8), true, Index == StrandCount - 1, true);
	}
}

void ARdtSpring::ShowGate(double Dt)
{
	const FSpringSim& Sim = GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Spring;
	// Rantainya punya panjang tetap: kencang kalau rumahnya mundur, melengkung ke bawah kalau maju.
	const FVector Hook = Sim.bChained ? FVector(Sim.X + 18.0, RdtSpring::RailY, RdtSpring::RailZ + 4.0) : HookRest;
	const FVector Taut(RdtSpring::ChainPull + 18.0, RdtSpring::RailY, RdtSpring::RailZ + 4.0);
	const FVector DoorLatch = Latch + FVector(0.0, 0.0, GateLift);
	const double Long = FVector::Dist(Taut, Latch), Span = FVector::Dist(Hook, DoorLatch);
	const double Hum = Sim.IsChainTaut() ? 0.8 * FMath::Sin(Time * 47.0) : 0.0;
	const double Drop = FMath::Sqrt(FMath::Max(0.0, 3.0 * Span * (Long - Span) / 8.0)) + Hum;
	Links->SetVisibility(!Sim.bAfloat);
	FVector Last = Hook;
	for (int32 Index = 0; Index < LinkCount; ++Index)
	{
		const double T = double(Index + 1) / LinkCount;
		const FVector Next = FMath::Lerp(Hook, DoorLatch, T) - FVector(0.0, 0.0, 4.0 * Drop * T * (1.0 - T));
		const FQuat Way = FRotationMatrix::MakeFromX(Next - Last).ToQuat() * FQuat(FVector::XAxisVector, Index & 1 ? UE_DOUBLE_HALF_PI : 0.0);
		Links->UpdateInstanceTransform(Index, FTransform(Way, World3D((Last + Next) * 0.5)), true, Index == LinkCount - 1, true);
		Last = Next;
	}

	// Rodanya punya bobot: sekali dorong berputar seperdelapan, lalu melambat.
	RdtMath::Spring(WheelTurn, WheelSpeed, Sim.GateTurn * 18.0 * UE_DOUBLE_PI / 4.0, 90.0, 15.0, Dt);
	ValveWheel->SetWorldLocationAndRotation(World3D(WheelHub), FQuat(FVector::YAxisVector, -WheelTurn));

	const double Aim = Sim.bGateOpen ? 128.0 : 5.0 * FMath::FloorToDouble(Sim.GateTurn * 3.0 + 1.0e-6) + 3.0 * Sim.GateTurn;
	RdtMath::Spring(GateLift, GateSpeed, Aim, Sim.bGateOpen ? 26.0 : 160.0, Sim.bGateOpen ? 7.0 : 10.0, Dt);
	const double Tremble = Sim.IsChainTaut() ? 0.5 * FMath::Sin(Time * 39.0) : 0.0;
	GateDoor->SetWorldLocation(World3D(RdtSpring::Gate + FVector(0.0, Tremble, GateLift)));

	// Air menyembur dari bawah daun pintunya.
	const double Force = Sim.bGateOpen ? (Sim.bAfloat ? 0.4 : 1.0) : FMath::Max(0.0, 1.0 - Sim.SpitAge / 0.8);
	Spray -= Dt;
	if (Force > 0.0 && Spray < 0.0 && Sim.bInside && Sim.Level < 200.0)
	{
		Spray = 0.07;
		for (int32 Index = 0; Index < 2; ++Index)
		{
			ARdtPuffs::Splash(GetWorld(), World3D(RdtSpring::Gate + FVector(-20.0, FMath::FRandRange(-52.0, 52.0), 6.0 + FMath::FRandRange(0.0, GateLift * 0.6))), 14.0f, 4, float(FMath::Lerp(5.0, 11.0, Force)), float(FMath::Lerp(120.0, 300.0, Force)));
		}
	}
	Water->SetWorldLocation(World3D(FVector(0.0, 0.0, Sim.Level + 0.6 * FMath::Sin(Time * 0.9))));
}

void ARdtSpring::ShowRaft(double Dt)
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FSpringSim& Sim = House->Spring;
	const ADamarCharacter* Damar = House->Damar.Get();
	const bool bStands = bWasOnRaft && Sim.bInside;
	const FVector Center(RdtSpring::ShaftX + Sim.RaftX, RdtSpring::RaftY, Sim.Level);
	const FVector Off = bStands ? (Damar->GetActorLocation() - World3D(Center)) / RdtSpring::RaftHalf : FVector::ZeroVector;
	RdtMath::Spring(RaftDip, RaftDipSpeed, bStands ? -4.0 : 0.0, 34.0, 3.4, Dt);
	// Oleng oleh berat Damar, berat Kirana, dan airnya sendiri.
	const double Heel = 4.4 * Off.X + (Sim.bAfloat ? 4.4 * Sim.Lean + 5.0 * Sim.GetSwell() : 0.0) - 0.012 * Sim.RaftV + 0.8 * FMath::Sin(Time * 1.3);
	RdtMath::Spring(RaftRoll, RaftRollSpeed, Heel, 26.0, 4.2, Dt);
	const double Pitch = -2.2 * Off.Y + 0.7 * FMath::Sin(Time * 0.97 + 1.0);
	const FQuat Rock = FQuat(FVector::YAxisVector, FMath::DegreesToRadians(RaftRoll)) * FQuat(FVector::XAxisVector, FMath::DegreesToRadians(Pitch));
	Raft->SetWorldLocationAndRotation(World3D(Center + FVector(0.0, 0.0, RaftDip + 1.2 * FMath::Sin(Time * 1.1))), Rock);

	// Buih di sekeliling rakit selama airnya naik.
	Foam -= Dt;
	if (Sim.bAfloat && !Sim.bDone && Foam < 0.0)
	{
		Foam = FMath::FRandRange(0.25, 0.5);
		const double Angle = FMath::FRandRange(0.0, UE_DOUBLE_TWO_PI);
		ARdtPuffs::Splash(GetWorld(), World3D(Center + FVector(150.0 * FMath::Cos(Angle), 120.0 * FMath::Sin(Angle), 0.0)), 24.0f, 5, 5.0f, 100.0f);
	}
}

void ARdtSpring::ShowBats(double Dt)
{
	UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FSpringSim& Sim = House->Spring;
	const ADamarCharacter* Damar = House->Damar.Get();
	const FVector Head = Damar->GetActorLocation() - UHouseStateSubsystem::SpringOrigin + FVector(0.0, 0.0, 70.0);
	const bool bCarrying = Sim.SwarmAge < 1.3;
	const double Fear = bCarrying ? 1.0 : Sim.Fear;
	for (int32 Index = 0; Index < Bats.Num(); ++Index)
	{
		FBat& Bat = Bats[Index];
		const double Turn = Time * (2.4 + 0.5 * FMath::Sin(Bat.Seed)) + Bat.Seed * 2.1;
		const double Gap = Bat.Home.X - Sim.X;
		const int32 Under = FSpringSim::GetRoost(Sim.X);
		// Yang dekat dengan Damar datang lebih dulu, sisanya menyusul sesuai takutnya.
		const bool bHunts = Fear > 0.04 + 0.5 * double(Index % 7) / 7.0 && (bCarrying ? FMath::Abs(Gap) < 420.0 : Under == Index % RdtSpring::Roosts);
		FVector Aim = Bat.Home;
		double Pull = 30.0, Calm = 9.0;
		if (bCarrying && bHunts)
		{
			// Separuh menubruk jendela yang menyala, separuh mengusir yang berdiri di papan.
			const FVector Target = Index & 1 ? Head : FVector(Sim.X, RdtSpring::RailY + 30.0, RdtSpring::HouseZ + 20.0);
			Aim = Target + FVector(46.0 * FMath::Cos(Turn * 1.9), 46.0 * FMath::Sin(Turn * 1.9), 10.0 + 34.0 * FMath::Frac(Bat.Seed) + 16.0 * FMath::Sin(Turn * 2.6));
			Pull = 150.0;
			Calm = 14.0;
		}
		else if (bHunts)
		{
			const double Far = FMath::Lerp(230.0, 66.0, Fear) + 22.0 * FMath::Sin(Turn * 1.7);
			Aim = Head + FVector(Far * FMath::Cos(Turn), Far * FMath::Sin(Turn), 26.0 + 44.0 * FMath::Sin(Turn * 0.9 + Bat.Seed));
			Pull = 46.0;
			Calm = 8.0;
		}
		RdtMath::Spring(Bat.Pos, Bat.Vel, Aim, Pull, Calm, Dt);
		const bool bAloft = bHunts || FVector::DistSquared(Bat.Pos, Bat.Home) > 90.0;
		Bat.Fly = RdtMath::Ease(Bat.Fly, bAloft ? 1.0 : 0.0, Dt, 7.0);
		if (Bat.Vel.SizeSquared2D() > 400.0)
		{
			Bat.Yaw += FMath::FindDeltaAngleDegrees(Bat.Yaw, FMath::RadiansToDegrees(FMath::Atan2(Bat.Vel.Y, Bat.Vel.X)) - 90.0) * FMath::Min(1.0, Dt * 9.0);
		}
		// Bergelantungan terbalik waktu tidur, dan menggeliat sedikit.
		const double Snooze = (1.0 - Bat.Fly) * (180.0 + 4.0 * FMath::Sin(Time * 0.8 + Bat.Seed * 5.0));
		const FQuat Facing = FRotator(0.0, Bat.Yaw, 0.0).Quaternion() * FQuat(FVector::YAxisVector, FMath::DegreesToRadians(Snooze));
		const double Flap = FMath::Sin(Time * (30.0 + 5.0 * FMath::Sin(Bat.Seed * 3.0)) + Bat.Seed * 9.0);
		const FVector Spot = Bat.Pos + FVector(0.0, 0.0, -2.6 * Flap * Bat.Fly);
		const FTransform Body(Facing, World3D(Spot));
		Bodies->UpdateInstanceTransform(Index, Body, true, Index == Bats.Num() - 1, true);
		for (int32 Side = 0; Side < 2; ++Side)
		{
			// Dilipat menempel ke badan saat tidur, terbentang dan mengepak saat terbang.
			const double Lift = FMath::Lerp(-82.0, 8.0 + 46.0 * Flap, Bat.Fly);
			const FQuat Hinge = (Side ? FQuat(FVector::ZAxisVector, UE_DOUBLE_PI) : FQuat::Identity) * FQuat(FVector::YAxisVector, FMath::DegreesToRadians(-Lift));
			const FTransform Wing(Hinge, FVector(Side ? -5.0 : 5.0, 0.0, 2.0), FVector(FMath::Lerp(0.55, 1.0, Bat.Fly), 1.0, 1.0));
			Wings->UpdateInstanceTransform(Index * 2 + Side, Wing * Body, true, Index == Bats.Num() - 1 && Side == 1, true);
		}
	}
	Squeak -= Dt;
	if (Sim.bInside && Squeak < 0.0 && (Fear > 0.08 || (Sim.IsRiding() && FSpringSim::GetRoost(Sim.X) >= 0)))
	{
		Squeak = FMath::FRandRange(0.25, 0.6) / FMath::Max(0.25, Fear);
		RdtAsset::Vary(Damar, TEXT("kelelawar"), 3, float(FMath::Lerp(0.16, 0.75, Fear)), 0.1f, FMath::FRandRange(0.92f, 1.12f));
		if (Fear > 0.35)
		{
			RdtAsset::Play(Damar, TEXT("kibas"), float(0.5 * Fear), FMath::FRandRange(1.3f, 1.6f));
			RdtPad::Rumble(House->Damar.Get(), float(0.25 * Fear), 0.06f);
		}
	}
}

void ARdtSpring::ShowYard(double Dt)
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FSpringSim& Sim = House->Spring;
	// Daunnya miring mengikuti bingkai. Gemboknya bergetar dulu, jatuh, lalu kedua daunnya terhempas ke samping.
	const FVector Slope = FVector(0.0, 184.0, -36.0).GetSafeNormal(), Up = FVector(0.0, 36.0, 184.0).GetSafeNormal();
	const double Age = Sim.bOpen ? Sim.OpenTime : -1.0;
	const bool bKnocks = House->Beat == EStoryBeat::Sumber && !Sim.bOpen;
	const double Beat = FMath::Fmod(Time, 2.4);
	const double Knock = bKnocks && Beat < 0.9 ? FMath::Abs(FMath::Sin(Beat * 10.5)) * 2.2 : Age >= 0.0 && Age < 0.55 ? 3.0 * FMath::Abs(FMath::Sin(Age * 30.0)) : 0.0;
	const double Swing = Age < 0.8 ? 0.0 : FMath::Min(1.0, FMath::Square((Age - 0.8) / 0.75));
	const double After = FMath::Max(0.0, Age - 1.55);
	const double Open = 158.0 * Swing - (Swing >= 1.0 ? 9.0 * FMath::Exp(-5.0 * After) * FMath::Abs(FMath::Sin(11.0 * After)) : 0.0);
	for (int32 Side = 0; Side < 2; ++Side)
	{
		const double Sign = Side ? -1.0 : 1.0, Angle = FMath::DegreesToRadians(Open + Knock * (Side ? 1.0 : 0.7));
		const FVector Out = FVector(Sign * FMath::Cos(Angle), 0.0, 0.0) + Up * FMath::Sin(Angle);
		Doors[Side]->SetWorldLocationAndRotation(RdtSpring::Door + FVector(-Sign * 73.0, 0.0, 34.5), FRotationMatrix::MakeFromXY(Out, Slope * Sign).ToQuat());
	}
	// Rebah di atas daun: lubang kuncinya menghadap ke atas, lengkungnya ke arah engsel atas. Modelnya setinggi dua meter untuk dunia loteng, jadi dikecilkan.
	FVector At = RdtSpring::Door + FVector(0.0, 30.0, 38.0) + FVector(0.0, 0.0, Knock);
	FQuat Turn = FRotationMatrix::MakeFromXZ(-Up, -Slope).ToQuat();
	if (Age > 0.45)
	{
		// Lepas, memantul sekali di bibir batu, lalu rebah di rumput.
		const double T = FMath::Min(Age - 0.45, 0.62), Hop = FMath::Clamp((Age - 1.07) / 0.3, 0.0, 1.0);
		At += FVector(26.0 * T, 150.0 * T, 90.0 * T - 0.5 * 560.0 * T * T) + FVector(4.0, 16.0, 0.0) * Hop;
		At.Z = FMath::Max(At.Z, 5.5) + 9.0 * FMath::Sin(UE_DOUBLE_PI * Hop) * (Hop < 1.0 ? 1.0 : 0.0);
		const double Roll = FMath::SmoothStep(0.0, 1.0, T / 0.62);
		Turn = FQuat(FVector::UpVector, 0.6 * Roll) * FQuat(FVector::ForwardVector, -UE_DOUBLE_TWO_PI * Roll) * Turn;
	}
	Lock->SetWorldTransform(FTransform(Turn, At, FVector(0.15)));

	if (BurstAge >= 0.0)
	{
		BurstAge += Dt;
		Spray -= Dt;
		if (BurstAge < 5.0 && Spray < 0.0)
		{
			Spray = 0.05;
			const float Power = float(1.0 - FMath::SmoothStep(1.5, 5.0, BurstAge));
			ARdtPuffs::Splash(GetWorld(), RdtSpring::Lid + FVector(0.0, 0.0, 46.0), 46.0f, 5, 6.0f + 7.0f * Power, 140.0f + 420.0f * Power);
		}
	}
	const FVector Rest = RdtSpring::Lid + FVector(148.0, -44.0, 8.0);
	const double Flight = Sim.bDone ? FMath::Clamp((BurstAge < 0.0 ? 100.0 : BurstAge) / 1.15, 0.0, 1.0) : 0.0;
	Lid->SetWorldLocationAndRotation(FMath::Lerp(RdtSpring::Lid + FVector(0.0, 0.0, 52.0), Rest, Flight) + FVector(0.0, 0.0, 330.0 * 4.0 * Flight * (1.0 - Flight)), FRotator(360.0 * Flight + 10.0 * Flight, 60.0 * Flight, 0.0));
	WellWater->SetVisibility(Sim.bDone);

	CordAge += Dt;
	RdtMath::Spring(CordDrop, CordSpeed, CordAge < 0.16 ? -15.0 : 0.0, CordAge < 0.16 ? 900.0 : 210.0, 14.0, Dt);
	const double Dangle = 2.5 * FMath::Exp(-1.4 * FMath::Min(CordAge, 10.0)) * FMath::Sin(CordAge * 5.2);
	Cord->SetWorldLocationAndRotation(UHouseStateSubsystem::InteriorOrigin + RdtSpring::Cord + FVector(0.0, 0.0, CordDrop), FRotator(Dangle - House->Tilt.X, 0.0, 0.0));
}

void ARdtSpring::ShowSounds(double Dt)
{
	const FSpringSim& Sim = GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Spring;
	const double Fast = Sim.bInside && !Sim.bAfloat ? FMath::Clamp(FMath::Abs(Sim.V) / 220.0, 0.0, 1.0) : 0.0;
	if (RollSound)
	{
		RollSound->SetVolumeMultiplier(float(FMath::Max(0.001, 0.75 * RdtAsset::GetRoom() * Fast)));
		RollSound->SetPitchMultiplier(float(0.75 + 0.5 * Fast));
	}
	if (FloodSound)
	{
		const double Loud = !Sim.bInside ? 0.0 : Sim.bGateOpen ? (Sim.bAfloat ? 0.5 : 0.85) : FMath::Max(0.0, 0.6 - 0.6 * Sim.SpitAge);
		FloodSound->SetVolumeMultiplier(float(FMath::Max(0.001, RdtAsset::GetRoom() * Loud)));
	}
}

void ARdtSpring::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	if (!House->Damar.IsValid() || !House->Kirana.IsValid() || !House->House.IsValid())
	{
		return;
	}
	const double Dt = FMath::Min(double(DeltaTime), 0.05);
	Time += Dt;
	RunRules(Dt);
	ShowYard(Dt);
	ShowSounds(Dt);
	Lamp->SetVisibility(House->Spring.bInside);
	if (!House->Spring.bInside && Time > 1.0)
	{
		// Di luar gua tidak ada yang melihatnya, jadi tidak perlu digerakkan.
		return;
	}
	ShowRail(Dt);
	ShowRide(Dt);
	ShowGate(Dt);
	ShowRaft(Dt);
	ShowBats(Dt);
	if (House->Spring.bInside)
	{
		PlaceHouse(Dt);
	}
}
