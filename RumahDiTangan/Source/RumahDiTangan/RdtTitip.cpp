#include "RdtTitip.h"
#include "RdtBody.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HouseCarried.h"
#include "HouseStateSubsystem.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "RdtCharacters.h"
#include "RdtGameMode.h"
#include "RdtLife.h"
#include "RdtMath.h"
#include "RdtPad.h"
#include "RdtPuffs.h"
#include "RdtSound.h"
#include "RdtStory.h"
#include "RumahDiTangan.h"

namespace
{
	const TCHAR* const ThingMesh[] = {TEXT("SM_Rantang"), TEXT("SM_Kentongan"), TEXT("SM_LayanganUcup")};
	/** Jari-jari kentongan: ia tergeletak di atas sisinya. */
	constexpr double DrumRound = 7.8;
	constexpr double KiteLong = 640.0;
	double Smooth(double T) { return FMath::SmoothStep(0.0, 1.0, T); }
}

// ---------------------------------------------------------------- di dalam rumah

ARdtTitipRoom::ARdtTitipRoom()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostPhysics;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	RootComponent->SetMobility(EComponentMobility::Movable);
	Rack = Add(TEXT("SM_RakTitipan"));
	Tray = Add(TEXT("SM_PapanAmbang"));
	Leaf = Add(TEXT("SM_PapanJemur"));
	for (int32 Index = 0; Index < FTitipSim::Things; ++Index)
	{
		Things[Index] = Add(ThingMesh[Index]);
	}
}

UStaticMeshComponent* ARdtTitipRoom::Add(const TCHAR* Mesh)
{
	UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(FName(FString::Printf(TEXT("Bagian%d"), Wanted.Num())));
	Part->SetupAttachment(RootComponent);
	Part->SetCollisionProfileName(TEXT("NoCollision"));
	Wanted.Add({Part, Mesh});
	return Part;
}

void ARdtTitipRoom::BeginPlay()
{
	for (const TPair<UStaticMeshComponent*, FString>& Part : Wanted)
	{
		Part.Key->SetStaticMesh(RdtAsset::Mesh(*Part.Value));
	}
	Super::BeginPlay();
	Rack->SetRelativeLocation(FVector(-600.0, RdtTitip::Rack.Y, 0.0));
	Rack->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	Rack->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	Tray->SetRelativeLocation(RdtTitip::Hinge);
	Leaf->SetRelativeLocation(RdtTitip::Hinge);
	Leaf->SetRelativeRotation(FRotator(-90.0, 0.0, 0.0));
	Shown = FTransform(UHouseStateSubsystem::InteriorOrigin + RdtTitip::Shelves[0]);
}

FTransform ARdtTitipRoom::Seat(const UHouseStateSubsystem& House, const AKiranaCharacter& Kirana) const
{
	const FTitipSim& Sim = House.Titip;
	const FTransform Room(UHouseStateSubsystem::InteriorOrigin);
	const bool bKite = Sim.Now == FTitipSim::Layangan;
	if (Sim.Where == ETitip::Arms || Sim.Where == ETitip::Sky)
	{
		// Di depan dada, ikut naik turun bersama badannya.
		const FTransform Body(FRotator(0.0, Kirana.GetActorRotation().Yaw, 0.0), Kirana.GetActorLocation() - FVector(0.0, 0.0, 96.0));
		const double Bob = 1.6 * FMath::Sin(GetWorld()->GetTimeSeconds() * 9.0) * FMath::Clamp(Kirana.GetVelocity().Size2D() / 200.0, 0.0, 1.0);
		const FVector At = Sim.Now == FTitipSim::Rantang ? FVector(37.0, 0.0, 66.0) : bKite ? FVector(39.0, 0.0, 104.0) : FVector(37.0, 0.0, 88.0);
		return FTransform(FRotator(bKite ? -5.0 : 0.0, bKite ? 180.0 : 0.0, 2.5 * Bob), At + FVector(0.0, 0.0, Bob)) * Body;
	}
	if (Sim.Where == ETitip::Plank || Sim.Where == ETitip::Flying || Sim.Where == ETitip::Lost)
	{
		const double X = FMath::Min(Sim.X, RdtTitip::To), Rise = RdtTitip::LipAt(X) + (Sim.Now == FTitipSim::Kentongan ? DrumRound : 0.0);
		const double Time = GetWorld()->GetTimeSeconds(), Shake = Sim.Wobble * (7.0 + 9.0 * Sim.Wobble) * FMath::Sin(Time * 15.0);
		// Rantang condong melawan arah lajunya, kentongan berguling di atas sisinya.
		const FRotator Turn = Sim.Now == FTitipSim::Kentongan ? FRotator(-FMath::RadiansToDegrees(Sim.Roll / DrumRound), 0.0, 0.0)
			: FRotator(Shake + FMath::Clamp(Sim.V * 0.012, -6.0, 6.0), 0.0, 0.4 * Shake);
		return FTransform(Turn, FVector(X, RdtTitip::PlankY, RdtTitip::PlankTop + Rise)) * Room;
	}
	// Di rak: barang yang minta pulang meloncat kecil tiga kali, lalu diam sebentar.
	const double Hop = Knock < 3.0 && Knock >= 0.0 ? FMath::Abs(FMath::Sin(UE_DOUBLE_PI * Knock)) : 0.0;
	return FTransform(FRotator(0.0, bKite ? 180.0 : 0.0, 5.0 * Hop * ((FMath::FloorToInt32(Knock) & 1) ? -1.0 : 1.0)), RdtTitip::Shelves[Sim.Now] + FVector(0.0, 0.0, 3.4 * Hop)) * Room;
}

void ARdtTitipRoom::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const AKiranaCharacter* Kirana = House->Kirana.Get();
	AHouseCarried* Carried = House->House.Get();
	if (!Kirana || !Carried)
	{
		return;
	}
	if (!bCopied)
	{
		bCopied = true;
		for (const TPair<UStaticMeshComponent*, FString>& Part : Wanted)
		{
			Carried->AddTwin(Part.Key);
		}
	}
	const FTitipSim& Sim = House->Titip;
	const double Dt = FMath::Min(double(DeltaTime), 0.1);

	// Papannya berayun naik, membentur penahannya, lalu memantul kecil sampai diam.
	const double Fall = Sim.bPlank ? 90.0 * FMath::Exp(-4.6 * Sim.PlankAge) * FMath::Abs(FMath::Cos(7.5 * Sim.PlankAge)) : 90.0;
	Leaf->SetRelativeRotation(FRotator(-Fall - 0.02 * FMath::Max(0.0, Sim.X - RdtTitip::Hinge.X) * (Sim.Where == ETitip::Plank ? 1.0 : 0.0), 0.0, 0.0));

	const bool bCalls = House->Beat == EStoryBeat::Titipan && Sim.Where == ETitip::Rack;
	Knock = bCalls ? FMath::Fmod(Sim.Age, 2.3) / 0.19 : 10.0;
	if (const int32 Beat = Knock < 3.0 ? FMath::FloorToInt32(Knock) : -1; Beat != Knocked)
	{
		Knocked = Beat;
		if (Beat >= 0)
		{
			RdtAsset::Vary(this, TEXT("alam_ketuk"), 2, 0.55f, 0.0f, 1.5f);
		}
	}
	Rack->SetRelativeRotation(FRotator(0.0, 0.0, Knock < 3.0 ? 0.5 * FMath::Sin(Knock * UE_DOUBLE_TWO_PI) : 0.0));

	if (Sim.Where != Seen || Sim.Now != SeenThing || Sim.Events.Contains(ETitipEvent::Topples))
	{
		if (Move > 0.0)
		{
			From = Sim.Now != SeenThing ? FTransform(UHouseStateSubsystem::InteriorOrigin + RdtTitip::Shelves[Sim.Now]) : Shown;
		}
		Move = Sim.Now != SeenThing || Sim.Where == ETitip::Flying ? 1.0 : 0.0;
		Seen = Sim.Where;
		SeenThing = Sim.Now;
	}
	Move = FMath::Min(1.0, Move + Dt / 0.34);
	const FTransform Goal = Seat(*House, *Kirana);
	const double Alpha = Smooth(Move);
	Shown.SetLocation(FMath::Lerp(From.GetLocation(), Goal.GetLocation(), Alpha) + FVector(0.0, 0.0, 9.0 * FMath::Sin(Alpha * UE_DOUBLE_PI)));
	Shown.SetRotation(FQuat::Slerp(From.GetRotation(), Goal.GetRotation(), Alpha));
	Shown.SetScale3D(FVector::OneVector);
	if (Move >= 1.0)
	{
		Shown = Goal;
	}
	for (int32 Index = 0; Index < FTitipSim::Things; ++Index)
	{
		const bool bGone = Index < Sim.Now || (Index == Sim.Now && (Sim.bDone || Sim.Where == ETitip::Flying || Sim.Where == ETitip::Lost || Sim.Where == ETitip::Sky || Sim.Where == ETitip::Home));
		Things[Index]->SetVisibility(!bGone);
		if (Index == Sim.Now)
		{
			Things[Index]->SetWorldTransform(Shown);
		}
		else
		{
			Things[Index]->SetRelativeLocationAndRotation(RdtTitip::Shelves[Index], FRotator(0.0, Index == FTitipSim::Layangan ? 180.0 : 0.0, 0.0));
		}
	}
}

// ---------------------------------------------------------------- di luar

ARdtTitip* ARdtTitip::Find(const UWorld* World)
{
	for (ARdtTitip* Found : TActorRange<ARdtTitip>(World))
	{
		return Found;
	}
	return nullptr;
}

ARdtTitip::ARdtTitip()
{
	PrimaryActorTick.bCanEverTick = true;
	// Sesudah Damar bergerak dan rumahnya ikut: ujung papannya harus di tempat yang benar-benar terlihat.
	PrimaryActorTick.TickGroup = TG_PostPhysics;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	RootComponent->SetMobility(EComponentMobility::Movable);
	for (int32 Index = 0; Index < FTitipSim::Things; ++Index)
	{
		Things[Index] = Add(ThingMesh[Index]);
	}
	Leaves[0] = Add(TEXT("SM_DaunPagar"));
	Leaves[1] = Add(TEXT("SM_DaunPagar"));
	Bolt = Add(TEXT("SM_Selot"));
	Letter = Add(TEXT("SM_SuratMinah"));
	for (TObjectPtr<UStaticMeshComponent>& Part : Thread)
	{
		Part = Add(TEXT("Cylinder"));
		Part->SetCastShadow(false);
	}
	Marker = Add(TEXT("Cylinder"));
	Marker->SetCastShadow(false);
	Marker->SetVisibility(false);
	Blocker = CreateDefaultSubobject<UBoxComponent>(TEXT("Penahan"));
	Blocker->SetupAttachment(RootComponent);
	Blocker->SetAbsolute(true, true, true);
	Blocker->SetBoxExtent(FVector(14.0, RdtTitip::GateHalf, 450.0));
}

UStaticMeshComponent* ARdtTitip::Add(const TCHAR* Mesh)
{
	UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(FName(FString::Printf(TEXT("Bagian%d"), Wanted.Num())));
	Part->SetupAttachment(RootComponent);
	Part->SetAbsolute(true, true, true);
	Part->SetCollisionProfileName(TEXT("NoCollision"));
	Wanted.Add({Part, Mesh});
	return Part;
}

void ARdtTitip::BeginPlay()
{
	UStaticMesh* Cylinder = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	for (const TPair<UStaticMeshComponent*, FString>& Part : Wanted)
	{
		Part.Key->SetStaticMesh(Part.Value == TEXT("Cylinder") ? Cylinder : RdtAsset::Mesh(*Part.Value));
	}
	Super::BeginPlay();
	for (UStaticMeshComponent* Part : Thread)
	{
		Part->SetMaterial(0, RdtAsset::Material(TEXT("MI_Kain_Putih")));
	}
	Marker->SetMaterial(0, RdtAsset::Material(TEXT("MI_Penanda")));
	MarkerPaint = Marker->CreateAndSetMaterialInstanceDynamic(0);
	Blocker->SetWorldLocation(RdtTitip::Gate + FVector(0.0, 0.0, 200.0));
	Blocker->SetCollisionProfileName(TEXT("InvisibleWall"));
	// Pak Darto berdiri di samping posnya, tepat di sebelah kait kentongan yang kosong. Tanahnya dicari dari bawah cucuran atap, supaya ia tidak berdiri di gentengnya.
	FHitResult Floor;
	GuardZ = GetWorld()->LineTraceSingleByChannel(Floor, RdtTitip::Guard + FVector(0.0, 0.0, 90.0), RdtTitip::Guard - FVector(0.0, 0.0, 200.0), ECC_Visibility) ? Floor.ImpactPoint.Z : RdtTitip::Guard.Z;
	UE_LOG(LogRdt, Display, TEXT("RDT_PIJAK|Pak Darto %.1f di %s"), GuardZ, *GetNameSafe(Floor.GetComponent()));
	Minah = ARdtFolk::Add(GetWorld(), TEXT('M'), {FTransform(FRotator(0.0, RdtTitip::WarungYaw, 0.0), RdtTitip::Warung).TransformPosition(RdtTitip::Minah), RdtTitip::WarungYaw});
	Ucup = ARdtFolk::Add(GetWorld(), TEXT('U'), {RdtTitip::Ucup, 180.0});
	Darto = ARdtFolk::Add(GetWorld(), TEXT('R'), {FVector(RdtTitip::Guard.X, RdtTitip::Guard.Y, GuardZ), 66.0});
	Room = GetWorld()->SpawnActor<ARdtTitipRoom>(ARdtTitipRoom::StaticClass(), FTransform(UHouseStateSubsystem::InteriorOrigin));
	Room->AddTickPrerequisiteActor(this);
	ShowGate();
}

FVector ARdtTitip::GetLip(FVector& OutWay) const
{
	const FTransform& Space = GetWorld()->GetSubsystem<UHouseStateSubsystem>()->House->Tilted->GetComponentTransform();
	OutWay = Space.GetUnitAxis(EAxis::X).GetSafeNormal2D();
	return Space.TransformPosition(FVector(RdtTitip::To, RdtTitip::PlankY, RdtTitip::PlankTop + RdtTitip::LipAt(RdtTitip::To)));
}

FVector ARdtTitip::ToRoom(const UHouseStateSubsystem& House, const FVector& Outside)
{
	return House.GetRoomSpace().TransformPosition(House.House->Tilted->GetComponentTransform().InverseTransformPosition(Outside));
}

FVector ARdtTitip::FromRoom(const UHouseStateSubsystem& House, const FVector& Inside)
{
	return House.House->Tilted->GetComponentTransform().TransformPosition(House.GetRoomSpace().InverseTransformPosition(UHouseStateSubsystem::InteriorOrigin + Inside));
}

FFolkWish ARdtTitip::AtWindow(const UHouseStateSubsystem& House, double Away, double Scale)
{
	// Jendela ruang tamu di dinding +Y ruangan.
	const FVector Window = FromRoom(House, FVector(-290.0, 262.0, 172.0)), Way = (Window - FromRoom(House, FVector(-290.0, 162.0, 172.0))).GetSafeNormal2D();
	FFolkWish Wish;
	Wish.Yaw = (-Way).Rotation().Yaw;
	Wish.Spot = Window + Way * (Away + ARdtFolk::Eyes.X * Scale) - FVector(0.0, 0.0, ARdtFolk::Eyes.Z * Scale);
	Wish.Look = FromRoom(House, FVector(-290.0, 120.0, 150.0));
	return Wish;
}

FVector ARdtTitip::GetHome(int32 Thing) const
{
	if (Thing == FTitipSim::Layangan)
	{
		return RdtTitip::Ucup;
	}
	return Landed[Thing].Get(RdtTitip::Homes[Thing].At);
}

FVector ARdtTitip::GetLetter() const
{
	return GetHome(FTitipSim::Rantang) + FRotator(0.0, RdtTitip::WarungYaw - 22.0, 0.0).Vector() * 17.0;
}

void ARdtTitip::Struggle()
{
	MudFree += 0.34;
	RdtAsset::Vary(this, TEXT("langkah_air"), 4, 0.7f, 0.1f, 0.6f);
	if (const ADamarCharacter* Damar = GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Damar.Get())
	{
		ARdtPuffs::Splash(GetWorld(), Damar->GetActorLocation() - FVector(0.0, 0.0, 60.0), 26.0f, 5, 5.0f, 120.0f);
	}
}

void ARdtTitip::Aim(const UHouseStateSubsystem& House, const AHouseCarried& Carried, FTitipInput& Input)
{
	const FTitipSim& Sim = House.Titip;
	bAimed = bSlides = false;
	if (Sim.Now >= FTitipSim::Layangan || (Sim.Where != ETitip::Plank && Sim.Where != ETitip::Arms))
	{
		return;
	}
	FVector Way;
	const FVector Lip = GetLip(Way);
	const RdtTitip::FHome& Home = RdtTitip::Homes[Sim.Now];
	const double Exit = Sim.GetExit(House.Tilt.X), Drop = FMath::Max(5.0, Lip.Z - Home.At.Z);
	bSlides = Exit > 0.0;
	const FVector Spot = Lip + Way * FTitipSim::GetReach(Exit, Drop);
	const FVector2D Off(Spot - Home.At), Across(-Home.Way.Y, Home.Way.X);
	const double Along = FVector2D::DotProduct(Off, Home.Way), Side = FVector2D::DotProduct(Off, Across);
	if (bSlides && FMath::Abs(Along) < Home.Long + (House.bLeaned ? RdtTitip::LeanLong : -12.0) && FMath::Abs(Side) < Home.Wide + (House.bLeaned ? RdtTitip::LeanWide : -4.0))
	{
		// Digeser ke garis tengahnya, supaya barangnya berdiri pas di atas bangku.
		bAimed = true;
		Landing = Home.At + FVector(Home.Way * FMath::Clamp(Along, -Home.Long + 16.0, Home.Long - 16.0), 0.0);
		Input.Drop = Drop;
	}
	else
	{
		FHitResult Hit;
		FCollisionQueryParams Query(NAME_None, false, House.Damar.Get());
		Query.AddIgnoredActor(&Carried);
		Query.AddIgnoredActor(this);
		Landing = Spot;
		if (GetWorld()->LineTraceSingleByChannel(Hit, FVector(Spot.X, Spot.Y, Lip.Z + 20.0), FVector(Spot.X, Spot.Y, Lip.Z - 420.0), ECC_WorldStatic, Query))
		{
			Landing = Hit.ImpactPoint;
		}
		Input.Drop = FMath::Max(5.0, Lip.Z - Landing.Z);
	}
	Input.bAim = bAimed;
}

void ARdtTitip::RunRules(double Dt)
{
	UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	FTitipSim& Sim = House->Titip;
	ADamarCharacter* Damar = House->Damar.Get();
	const AKiranaCharacter* Kirana = House->Kirana.Get();
	const FVector Here = Damar->GetActorLocation();
	const bool bMine = House->Beat == EStoryBeat::Titipan;

	FTitipInput Input;
	Input.Tilt = House->Tilt.X;
	Input.bHold = House->bScene || (Kirana->IsGripping() && Sim.X < 700.0 && FVector::Dist2D(House->GetKiranaFeet(), RdtTitip::WindowStand) < 130.0);
	if (bMine)
	{
		Aim(*House, *House->House, Input);
		// Selama adegan, dan selama Kirana masih memanjat jendela, layangannya menjaga dirinya sendiri di tengah angin.
		Input.Steer = House->bScene || Kirana->GetPerch() < 1.0 ? FMath::Clamp(-(Sim.S + 0.7 * Sim.SV) / 12.0, -1.0, 1.0) : Kirana->GetPerchSteer();
		Input.bTug = bTug && !House->bScene;
		const bool bGround = Damar->IsOnGround();
		Input.bJumped = bWasGround && !bGround && Damar->GetVelocity().Z > 120.0;
		Input.bAir = !bGround;
		bWasGround = bGround;
		Input.Along = FMath::Clamp((Here.X + 1900.0) / 1700.0, 0.0, 1.0) * (Here.Y < -880.0 ? 1.0 : 0.0);
		if (bTug && Sim.Mud >= 0.0)
		{
			// Yang di lumpur selalu bisa ditarik, sekencang apa pun benangnya.
			MudFree = 1.0;
			Input.bTug = false;
			Sim.TugAge = 0.0;
			Sim.Events.Add(ETitipEvent::Tugs);
		}
		if (!Sim.bGate && !Sim.bDone && Sim.Where != ETitip::Home && FVector::Dist2D(Here, RdtTitip::Gate) < 200.0)
		{
			Sim.bGate = true;
			RdtAsset::Vary(this, TEXT("bentur_kayu"), 3, 0.8f, 0.0f, 0.9f);
			RdtAsset::Play(this, TEXT("gerbang"), 0.5f, 1.25f);
		}
	}
	else
	{
		// Malam banjir: ia masih di sisi kampung waktu disuruh membuka pintu saluran di halaman.
		Sim.bGate = House->bNight && House->Beat == EStoryBeat::Sumber && Here.X < -780.0 && Here.X > -2200.0;
	}
	bTug = false;

	const int32 Old = Sim.Events.Num();
	const int32 Steps = Dt > 0.02 ? 2 : 1;
	for (int32 Index = 0; Index < Steps; ++Index)
	{
		Sim.Advance(Dt / Steps, Input);
		Input.bTug = Input.bJumped = false;
	}
	const TArray<ETitipEvent> News(Sim.Events.GetData() + FMath::Min(Old, Sim.Events.Num()), FMath::Max(0, Sim.Events.Num() - Old));
	for (const ETitipEvent Event : News)
	{
		Tell(Event);
	}
	if (!bMine)
	{
		// Tidak ada yang menceritakannya di bagian lain.
		Sim.Events.Reset();
	}
}

void ARdtTitip::Tell(ETitipEvent Event)
{
	UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	FTitipSim& Sim = House->Titip;
	ADamarCharacter* Damar = House->Damar.Get();
	AKiranaCharacter* Kirana = House->Kirana.Get();
	const TCHAR* const Knocks = Sim.Now == FTitipSim::Rantang ? TEXT("bentur_logam") : TEXT("bentur_kayu");
	switch (Event)
	{
	case ETitipEvent::Slips:
		RdtAsset::Play(this, Sim.Now == FTitipSim::Kentongan ? TEXT("gelinding") : TEXT("derit_halus1"), 0.45f, 1.35f);
		break;
	case ETitipEvent::Topples:
		RdtAsset::Vary(this, TEXT("bentur_logam"), 3, 0.7f, 0.0f, 1.2f);
		RdtAsset::Play(Kirana, TEXT("kaget_kirana"), 0.6f, 1.1f);
		break;
	case ETitipEvent::Leaves:
	{
		FVector Way;
		FlyFrom = GetLip(Way);
		FlyTo = Sim.bHit ? Landing : FlyFrom + Way * FTitipSim::GetReach(Sim.ExitSpeed, FMath::Max(5.0, FlyFrom.Z - Landing.Z));
		FlyTo.Z = Landing.Z;
		RdtAsset::Play(this, TEXT("wusss"), 0.5f, 1.35f);
		break;
	}
	case ETitipEvent::Misses:
		RdtAsset::Vary(this, Knocks, 3, 0.45f, 0.0f, 1.7f);
		ARdtPuffs::Dust(GetWorld(), FlyTo, FVector(6.0, 6.0, 2.0), 5, 5.0f, 40.0f);
		break;
	case ETitipEvent::Returns:
		RdtAsset::Play(this, TEXT("boing"), 0.4f, 1.5f);
		break;
	case ETitipEvent::Lands:
		// Sampai di pemiliknya: membesar seketika, dan debunya meledak ke segala arah.
		Landed[Sim.Now] = FlyTo;
		RdtAsset::Vary(this, Knocks, 3, 1.0f, 0.0f, 0.85f);
		RdtAsset::Play(this, TEXT("mengembang"), 0.6f, 1.2f);
		RdtAsset::Play(this, TEXT("dapat"), 0.6f, 1.0f);
		ARdtPuffs::Dust(GetWorld(), FlyTo + FVector(0.0, 0.0, 8.0), FVector(16.0, 16.0, 6.0), 14, 13.0f, 120.0f);
		House->Jolt += FVector(0.0, 0.0, 3.0);
		RdtPad::Rumble(Damar, 0.4f, 0.18f);
		RdtPad::Rumble(Kirana, 0.4f, 0.18f);
		break;
	case ETitipEvent::PlankOut:
		RdtAsset::Vary(this, TEXT("derit_halus"), 3, 0.7f, 0.0f, 0.9f);
		RdtAsset::Vary(this, TEXT("bentur_kayu"), 3, 0.7f, 0.0f, 1.1f);
		break;
	case ETitipEvent::Placed:
		RdtAsset::Vary(this, Knocks, 3, 0.4f, 0.0f, 1.25f);
		break;
	case ETitipEvent::Taken:
		RdtAsset::Play(Kirana, TEXT("pegang"), 0.6f);
		break;
	case ETitipEvent::KiteUp:
		RdtAsset::Play(this, TEXT("kibas"), 0.9f, 0.8f);
		RdtAsset::Play(this, TEXT("wusss"), 0.6f, 0.9f);
		break;
	case ETitipEvent::Tugs:
		RdtAsset::Play(this, TEXT("kibas"), 0.8f, 1.2f);
		House->Jolt += FVector(4.0, 0.0, 3.0);
		RdtPad::Rumble(Kirana, 0.4f, 0.12f);
		break;
	case ETitipEvent::Weak:
		RdtAsset::Play(this, TEXT("kibas"), 0.35f, 1.5f);
		break;
	case ETitipEvent::Boosts:
		Boost(*Damar);
		break;
	case ETitipEvent::Stalls:
		RdtAsset::Play(this, TEXT("wusss"), 0.7f, 0.7f);
		RdtPad::Rumble(Kirana, 0.5f, 0.2f);
		break;
	case ETitipEvent::KiteHome:
		RdtAsset::Play(this, TEXT("dapat"), 0.7f, 1.12f);
		break;
	default:
		break;
	}
}

void ARdtTitip::Boost(ADamarCharacter& Damar)
{
	UCharacterMovementComponent* Movement = Damar.GetCharacterMovement();
	const FVector Feet = Damar.GetActorLocation() - FVector(0.0, 0.0, 96.0);
	FVector Way = Movement->Velocity.GetSafeNormal2D();
	if (Way.IsNearlyZero())
	{
		Way = Damar.GetActorForwardVector().GetSafeNormal2D();
	}
	double Speed = FMath::Max(Movement->Velocity.Size2D(), 330.0);
	FVector Push = Way * Speed;
	if (Way.X > 0.4 && LastBank < RdtTitip::Banks - 1 && FMath::Abs(Feet.Y - RdtTitip::BankY) < 90.0)
	{
		// Tarikannya diarahkan ke pematang berikutnya, asal lompatannya dimulai cukup dekat dari tepi.
		const RdtTitip::FBank& Next = RdtTitip::BankSpots[LastBank + 1];
		const double Up = FTitipSim::BoostUp, Pull = -GetWorld()->GetGravityZ() * FTitipSim::BoostWeight;
		const double Long = (Up + FMath::Sqrt(FMath::Max(0.0, Up * Up + 2.0 * Pull * (Feet.Z - Next.Top)))) / Pull;
		Speed = FMath::Clamp((Next.X0 + 66.0 - Feet.X) / Long, 180.0, 470.0);
		Push = FVector(Speed, FMath::Clamp((RdtTitip::BankY - Feet.Y) / Long, -90.0, 90.0), 0.0);
	}
	Movement->GravityScale = float(FTitipSim::BoostWeight);
	Damar.LaunchCharacter(Push + FVector(0.0, 0.0, FMath::Max(FTitipSim::BoostUp, Movement->Velocity.Z)), true, true);
	BoostAge = 0.0;
	++Boosts;
	RdtAsset::Play(&Damar, TEXT("lompat_damar"), 1.0f, 1.15f);
	RdtAsset::Play(this, TEXT("wusss"), 0.9f, 1.1f);
	ARdtPuffs::Dust(GetWorld(), Feet, FVector(24.0, 24.0, 4.0), 12, 12.0f, 130.0f);
	GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Jolt += FVector(-5.0, 0.0, 5.0);
	RdtPad::Rumble(&Damar, 0.6f, 0.25f);
}

void ARdtTitip::Hedge(ADamarCharacter& Damar, double Dt)
{
	UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	UCharacterMovementComponent* Movement = Damar.GetCharacterMovement();
	const FVector Here = Damar.GetActorLocation();
	FVector Goal = Here;
	PushWait -= Dt;
	if (!House->Titip.bDone && Here.X > RdtTitip::Leash)
	{
		// Rumahnya mengerem: kakinya melangkah, badannya tidak maju.
		Goal.X = RdtTitip::Leash;
		if (Movement->Velocity.X > 60.0 && PushWait < 0.0)
		{
			PushWait = 0.95;
			House->Jolt += FVector(0.0, -7.0, 0.0);
			RdtAsset::Vary(this, TEXT("derit_halus"), 3, 0.8f, 0.0f, 0.75f);
			RdtPad::Rumble(&Damar, 0.35f, 0.15f);
		}
	}
	else if (const FVector2D Flat(Here); RdtTitip::IsOutside(Flat))
	{
		FVector2D Near;
		if (!RdtTitip::OnLane(Flat, Near))
		{
			Goal.X = Near.X;
			Goal.Y = Near.Y;
		}
		// Di antara dua daun pintunya, dan tidak menabrak Ucup.
		if (Goal.X > -985.0 && FMath::Abs(Goal.Y) < 200.0)
		{
			Goal.Y = FMath::Clamp(Goal.Y, -30.0, 30.0);
		}
		if (Goal.Y < -900.0)
		{
			Goal.X = FMath::Min(Goal.X, RdtTitip::Ucup.X - 74.0);
		}
	}
	const FVector Off = Goal - Here;
	if (Off.IsNearlyZero(0.01))
	{
		return;
	}
	Damar.SetActorLocation(Goal, false, nullptr, ETeleportType::None);
	const FVector Wall = Off.GetSafeNormal2D();
	if (const double Into = -FVector::DotProduct(Movement->Velocity, Wall); Into > 0.0)
	{
		Movement->Velocity += Wall * Into;
	}
}

void ARdtTitip::PullOut(ADamarCharacter& Damar)
{
	UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const RdtTitip::FBank& Bank = RdtTitip::BankSpots[LastBank];
	const FVector From = Damar.GetActorLocation(), To(FMath::Clamp(From.X, Bank.X0 + 60.0, Bank.X1 - 105.0), RdtTitip::BankY, Bank.Top + 100.0);
	constexpr double Long = 0.82;
	Damar.GetCharacterMovement()->GravityScale = 1.0f;
	Damar.LaunchCharacter(FVector((To.X - From.X) / Long, (To.Y - From.Y) / Long, (To.Z - From.Z) / Long - 0.5 * GetWorld()->GetGravityZ() * Long), true, true);
	Haul = FVector2D(To - From) / Long;
	HaulX = To.X;
	House->Titip.Mud = -1.0;
	MudSafe = 0.6;
	RdtAsset::Play(&Damar, TEXT("ptuih"), 0.9f, 0.7f);
	RdtAsset::Play(&Damar, TEXT("boing"), 0.5f, 0.8f);
	ARdtPuffs::Splash(GetWorld(), From - FVector(0.0, 0.0, 56.0), 34.0f, 16, 8.0f, 260.0f);
}

void ARdtTitip::Wade(ADamarCharacter& Damar, double Dt)
{
	FTitipSim& Sim = GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Titip;
	UCharacterMovementComponent* Movement = Damar.GetCharacterMovement();
	const FVector Feet = Damar.GetActorLocation() - FVector(0.0, 0.0, 96.0);
	BoostAge += Dt;
	MudSafe -= Dt;
	const bool bGround = Damar.IsOnGround();
	if (Haul.IsSet())
	{
		// Yang masih menahan maju pernah melayang balik ke lumpur yang sama, berulang tanpa akhir.
		if (bGround && MudSafe < 0.4)
		{
			// Tanpa ini sisa lajunya menyeretnya melewati pematang, lalu tercebur lagi di sisi belakangnya.
			Movement->Velocity.X = Movement->Velocity.Y = 0.0;
			Haul.Reset();
		}
		else
		{
			Movement->Velocity.X = (HaulX - Damar.GetActorLocation().X) * Haul->X > 0.0 ? Haul->X : 0.0;
			Movement->Velocity.Y = Haul->Y;
		}
	}
	if (bGround && Movement->GravityScale < 1.0f && BoostAge > 0.12)
	{
		Movement->GravityScale = 1.0f;
	}
	const int32 Bank = RdtTitip::BankAt(Feet);
	if (bGround && Bank != INDEX_NONE)
	{
		LastBank = Bank;
	}
	const TOptional<double> Mud = RdtTitip::MudAt(Feet);
	if (Sim.Mud < 0.0)
	{
		if (Mud.IsSet() && Bank == INDEX_NONE && Feet.Z < *Mud - 5.0 && Movement->Velocity.Z <= 0.0 && MudSafe < 0.0)
		{
			Sim.Mud = 0.0;
			Haul.Reset();
			MudFree = 0.0;
			++MudCount;
			Movement->GravityScale = 1.0f;
			Movement->Velocity = FVector(Movement->Velocity.X * 0.15, Movement->Velocity.Y * 0.15, -70.0);
			ARdtPuffs::Splash(GetWorld(), FVector(Feet.X, Feet.Y, *Mud), 42.0f, 20, 10.0f, 260.0f);
			RdtAsset::Play(&Damar, TEXT("cebur"), 0.9f, 0.62f);
			RdtAsset::Vary(&Damar, TEXT("bentur_lunak"), 3, 0.9f, 0.0f, 0.7f);
			RdtPad::Rumble(&Damar, 0.6f, 0.25f);
		}
		return;
	}
	// Lumpurnya kental: tenggelam pelan sampai lutut, dan tidak bisa berjalan.
	Sim.Mud += Dt;
	Movement->Velocity = FVector(0.0, 0.0, FMath::Max(Movement->Velocity.Z, -70.0));
	if (Sim.Mud > 0.35 && (MudFree >= 1.0 || Sim.Mud > 2.3 || !Mud.IsSet()))
	{
		PullOut(Damar);
	}
}

void ARdtTitip::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	ADamarCharacter* Damar = House->Damar.Get();
	const AHouseCarried* Carried = House->House.Get();
	if (!Damar || !Carried || !House->Kirana.IsValid())
	{
		return;
	}
	if (!bOrdered)
	{
		bOrdered = true;
		AddTickPrerequisiteActor(House->House.Get());
	}
	const double Dt = FMath::Min(double(DeltaTime), 0.1);
	Time += Dt;
	FTitipSim& Sim = House->Titip;
	const bool bMine = House->Beat == EStoryBeat::Titipan;
	if (bMine && !House->bScene)
	{
		Hedge(*Damar, Dt);
		Wade(*Damar, Dt);
		// Begitu ia mengintip di depan bangku atau tikarnya, badannya dibantu menghadap dengan benar. Sesudah itu terserah pemain.
		if (House->bPeeking && !bWasPeeking && Sim.Now < FTitipSim::Layangan && Sim.Where != ETitip::Home && FVector2D::Distance(FVector2D(Damar->GetActorLocation()), RdtTitip::Homes[Sim.Now].Stand) < 120.0)
		{
			Damar->LookToward(Damar->GetActorLocation() + FRotator(0.0, RdtTitip::Homes[Sim.Now].Yaw, 0.0).Vector() * 500.0);
		}
	}
	else if (Damar->GetCharacterMovement()->GravityScale < 1.0f && Damar->IsOnGround())
	{
		Damar->GetCharacterMovement()->GravityScale = 1.0f;
	}
	if (!bMine && !House->bScene && Sim.bGate)
	{
		Hedge(*Damar, Dt);
	}
	bWasPeeking = House->bPeeking;
	RunRules(Dt);
	if (HangAge >= 0.0)
	{
		HangAge += Dt;
	}
	ShowThings();
	ShowKite(*House, *Carried, Dt);
	ShowGate();
	ShowPeople(*Damar, Dt);

	Marker->SetVisibility(bMine && bSlides && House->bPeeking && Sim.Where == ETitip::Plank && !House->bScene);
	if (Marker->IsVisible())
	{
		const double Beat = 1.0 + (bAimed ? 0.08 * FMath::Sin(Time * 9.0) : 0.0);
		Marker->SetWorldTransform(FTransform(FQuat::Identity, Landing + FVector(0.0, 0.0, 2.2), FVector(0.34 * Beat, 0.34 * Beat, 0.012)));
		MarkerPaint->SetVectorParameterValue(TEXT("Warna"), bAimed ? FLinearColor(0.1f, 0.9f, 0.3f) : FLinearColor(0.9f, 0.6f, 0.1f));
	}
}

void ARdtTitip::ShowThings()
{
	const FTitipSim& Sim = GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Titip;
	for (int32 Index = 0; Index < FTitipSim::Layangan; ++Index)
	{
		const RdtTitip::FHome& Home = RdtTitip::Homes[Index];
		const bool bNow = Sim.Now == Index && !Sim.bDone, bBack = Sim.bDone || Sim.Now > Index || (bNow && Sim.Where == ETitip::Home);
		const bool bAway = bNow && (Sim.Where == ETitip::Flying || Sim.Where == ETitip::Lost);
		Things[Index]->SetVisibility(bBack || bAway);
		if (!bBack && !bAway)
		{
			continue;
		}
		const bool bDrum = Index == FTitipSim::Kentongan;
		const double Size = bBack && !bNow ? 1.0 : Sim.GetGrow();
		const FRotator Rest(0.0, bDrum ? FMath::RadiansToDegrees(FMath::Atan2(Home.Way.Y, Home.Way.X)) - 90.0 : RdtTitip::WarungYaw, 0.0);
		FVector Spot = GetHome(Index);
		FQuat Turn = Rest.Quaternion();
		if (bAway && Sim.Where == ETitip::Flying)
		{
			const double T = FMath::Min(Sim.Age, Sim.FlyLong), Long = Sim.FlyLong;
			const double Up = (FlyTo.Z - FlyFrom.Z + 0.5 * FTitipSim::Gravity * Long * Long) / Long;
			Spot = FMath::Lerp(FlyFrom, FlyTo, T / Long);
			Spot.Z = FlyFrom.Z + Up * T - 0.5 * FTitipSim::Gravity * T * T;
			Turn = Turn * FRotator(bDrum ? -T * 900.0 : 15.0 * FMath::Sin(T * 21.0), 0.0, bDrum ? 0.0 : 9.0 * FMath::Sin(T * 17.0)).Quaternion();
		}
		else if (bAway)
		{
			// Tergeletak sebentar, lalu ditarik pulang dalam satu lengkungan ke ujung papan.
			constexpr double Lie = 0.68;
			const double Back = Smooth(FMath::Clamp((Sim.Age - Lie) / (FTitipSim::LostLong - Lie), 0.0, 1.0));
			FVector Way;
			Spot = FMath::Lerp(FlyTo, GetLip(Way), Back);
			Spot.Z += 46.0 * FMath::Sin(Back * UE_DOUBLE_PI) + 5.0 * FMath::Exp(-7.0 * Sim.Age) * FMath::Abs(FMath::Sin(Sim.Age * 16.0));
			Turn = Turn * FRotator(Back * 360.0, 0.0, bDrum ? 0.0 : 74.0 * (1.0 - Back)).Quaternion();
		}
		if (bDrum)
		{
			Spot.Z += DrumRound * Size;
			if (bBack && (HangAge >= 0.0 || !bNow))
			{
				// Digantung tegak di kaitnya, lalu berayun kecil.
				const double T = HangAge >= 0.0 ? HangAge : 100.0, Alpha = Smooth(FMath::Min(1.0, T / 0.8));
				const double Sway = T > 0.8 ? 13.0 * FMath::Exp(-1.3 * (T - 0.8)) * FMath::Sin((T - 0.8) * 6.0) + 0.8 * FMath::Sin(Time * 1.1) : 0.0;
				Spot = FMath::Lerp(Spot, RdtTitip::Hook, Alpha) + FVector(0.0, 0.0, 18.0 * FMath::Sin(Alpha * UE_DOUBLE_PI));
				Turn = FQuat::Slerp(Turn, FRotator(0.0, 78.0, 90.0 + Sway).Quaternion(), Alpha);
			}
		}
		Things[Index]->SetWorldTransform(FTransform(Turn, Spot, FVector(Size)));
	}
	const bool bLetter = Sim.bDone || Sim.Now > 0 || (Sim.Where == ETitip::Home && Sim.Now == 0 && Sim.Age > 0.5);
	Letter->SetVisibility(bLetter);
	Letter->SetWorldLocationAndRotation(GetLetter(), FRotator(13.0, RdtTitip::WarungYaw - 22.0, 0.0));
}

void ARdtTitip::ShowKite(const UHouseStateSubsystem& House, const AHouseCarried& Carried, double Dt)
{
	const FTitipSim& Sim = House.Titip;
	const bool bHome = Sim.bDone || (Sim.Now == FTitipSim::Layangan && Sim.Where == ETitip::Home), bFlies = bHome || Sim.Where == ETitip::Sky;
	UStaticMeshComponent* Sail = Things[FTitipSim::Layangan];
	Sail->SetVisibility(bFlies);
	for (UStaticMeshComponent* Part : Thread)
	{
		Part->SetVisibility(bFlies);
	}
	if (!bFlies)
	{
		return;
	}
	const FVector Hers = Carried.Tilted->GetComponentTransform().TransformPosition(House.GetRoomSpace().InverseTransformPosition(House.Kirana->GetBody()->GetGripSpot(1, 0.5)));
	const double Given = bHome ? Smooth(FMath::Min(1.0, Sim.Age / 1.1)) : 0.0;
	Hand = FMath::Lerp(Hers, Ucup->GetSpool(), Given);

	const double Wind = ARdtLife::GetWind(GetWorld()), Fresh = bHome ? 1.0 : Smooth(FMath::Min(1.0, Sim.Age / 1.6));
	const double Grow = bHome ? 1.0 : Sim.Grow;
	// Ditarik rendah sebentar supaya tulisan di punggungnya terbaca, lalu dilepas tinggi lagi.
	Low = FMath::FInterpConstantTo(Low, bLow && bHome ? 1.0 : 0.0, Dt, 0.8);
	const double Side = bHome ? (9.0 * FMath::Sin(Time * 0.6) + 3.0 * FMath::Sin(Time * 1.7)) * (1.0 - 0.85 * Low) : Sim.S;
	double Rise = bHome ? FMath::Lerp(44.0 + 5.0 * Wind + 3.0 * FMath::Sin(Time * 0.8), 38.0, Smooth(Low)) : Sim.GetRise() + 2.0 * FMath::Sin(Time * 1.9);
	if (Sim.TugAge < 0.7 && !bHome)
	{
		// Disentak: layangannya tersendat turun, lalu melesat naik lagi.
		Rise += 13.0 * FMath::Sin(Sim.TugAge / 0.7 * UE_DOUBLE_TWO_PI) * -(1.0 - Sim.TugAge / 0.7);
	}
	const FVector Way = FRotator(Rise, FTitipSim::WindYaw + Side, 0.0).Vector();
	const double Long = (20.0 + (KiteLong - 20.0) * FMath::Clamp((Grow - 0.05) / 0.95, 0.0, 1.0)) * (0.25 + 0.75 * Fresh) * (1.0 - 0.80 * Smooth(Low));
	LastKite = Kite;
	Kite = Hand + Way * Long;

	// Miringnya mengikuti lajunya ke samping, dan ekornya selalu di bawah.
	const FVector Right = FVector::CrossProduct(FVector::UpVector, Way).GetSafeNormal();
	const double Slip = Dt > 0.0 ? FVector::DotProduct(Kite - LastKite, Right) / Dt / FMath::Max(20.0, Long) : 0.0;
	Swing = RdtMath::Ease(Swing, FMath::Clamp(Slip * 60.0 + Side * 0.35, -44.0, 44.0) + (Sim.Stall > 0.0 && !bHome ? 150.0 * FMath::Sin(UE_DOUBLE_PI * FMath::Clamp(Sim.Stall / 1.5, 0.0, 1.0)) : 0.0), Dt, 7.0);
	const FQuat Face = FRotationMatrix::MakeFromXZ(Way, FVector::UpVector).ToQuat() * FQuat(FVector::ForwardVector, FMath::DegreesToRadians(Swing + 3.0 * (1.0 - 0.7 * Low) * FMath::Sin(Time * 8.0)));
	Sail->SetWorldTransform(FTransform(Face, Kite, FVector(FMath::Max(0.05, Grow))));

	const double Taut = bHome ? 0.8 : Sim.Power;
	const double Thin = FMath::Lerp(0.055, 0.45, Given), Thick = 0.10 + 0.5 * Grow;
	auto Line = [&](double T) { return FMath::Lerp(Hand, Kite, T) - FVector(0.0, 0.0, Long * 0.24 * (1.0 - 0.75 * Taut) * T * (1.0 - T)); };
	for (int32 Index = 0; Index < Threads; ++Index)
	{
		const double T0 = double(Index) / Threads, T1 = double(Index + 1) / Threads;
		const FVector A = Line(T0), B = Line(T1);
		const double Radius = FMath::Lerp(Thin, Thick, (T0 + T1) * 0.5);
		Thread[Index]->SetWorldTransform(FTransform(FRotationMatrix::MakeFromZ(B - A).ToQuat(), (A + B) * 0.5, FVector(Radius / 50.0, Radius / 50.0, (B - A).Size() / 100.0)));
	}
}

void ARdtTitip::ShowGate()
{
	const FTitipSim& Sim = GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Titip;
	// Palangnya jatuh dulu, baru daunnya berayun ke luar dan berhenti dengan pantulan kecil.
	const double Drop = Sim.bGate ? FMath::Clamp(Sim.GateOpen / 0.3, 0.0, 1.0) : 0.0;
	const double Swung = FMath::Clamp((Sim.GateOpen - 0.18) / 0.82, 0.0, 1.0);
	const double Turn = 112.0 * (Smooth(Swung) + 0.05 * FMath::Sin(Swung * UE_DOUBLE_PI * 3.0) * Swung * (1.0 - Swung) * 4.0);
	Leaves[0]->SetWorldLocationAndRotation(RdtTitip::Gate + FVector(0.0, -60.0, 0.0), FRotator(0.0, Turn, 0.0));
	Leaves[1]->SetWorldLocationAndRotation(RdtTitip::Gate + FVector(0.0, 60.0, 0.0), FRotator(0.0, 180.0 - Turn, 0.0));
	const bool bFell = Sim.GateOpen > 0.02;
	Bolt->SetWorldLocationAndRotation(RdtTitip::Gate + FMath::Lerp(FVector(-5.5, 0.0, 58.0), FVector(-34.0, 47.0, 4.5), bFell ? FMath::Max(Drop, Swung) : 0.0) + FVector(0.0, 0.0, 14.0 * FMath::Sin(Drop * UE_DOUBLE_PI)),
		FRotator(0.0, 64.0 * Drop, 92.0 * Drop));
	const ECollisionEnabled::Type Need = Sim.GateOpen > 0.55 ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryAndPhysics;
	if (Blocker->GetCollisionEnabled() != Need)
	{
		Blocker->SetCollisionEnabled(Need);
	}
}

void ARdtTitip::ShowPeople(const ADamarCharacter& Damar, double Dt)
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FTitipSim& Sim = House->Titip;
	const bool bMine = House->Beat == EStoryBeat::Titipan;
	const FVector Him = Damar.GetActorLocation(), Small = House->House->GetActorLocation();
	Cheer = FMath::Max(0.0, Cheer - Dt / 2.6);
	const double Loud = FMath::Min(1.0, Cheer * 2.0);

	// Yang bicara dilihat. Kalau sedang sepi, matanya bolak-balik antara wajah Damar dan rumah sekecil itu di tangannya.
	const ARdtGameMode* Mode = GetWorld()->GetAuthGameMode<ARdtGameMode>();
	const FRdtStory* Story = Mode ? Mode->GetStory() : nullptr;
	const FRdtLine* Line = Story ? Story->GetLine() : nullptr;
	const FVector Face = Him + FVector(0.0, 0.0, 44.0);
	const FVector Eye = Line && Line->bDamar ? Face : Line && Line->IsKirana() ? Small : FMath::Sin(Time * 1.35) > -0.15 ? Small : Face;
	auto Turn = [](const FVector& From, const FVector& To, double Rest, double Most) { return Rest + FMath::Clamp(FRotator::NormalizeAxis((To - From).Rotation().Yaw - Rest), -Most, Most); };

	// Bu Minah mengaduk kuah di balik mejanya, dan melambai begitu Damar kelihatan.
	FFolkWish Now;
	Now.Spot = bFarewell ? FVector(-1000.0, -46.0, 5.0) : FTransform(FRotator(0.0, RdtTitip::WarungYaw, 0.0), RdtTitip::Warung).TransformPosition(RdtTitip::Minah);
	double Far = FVector::Dist2D(Him, Now.Spot);
	const double Rest = bFarewell ? 0.0 : RdtTitip::WarungYaw;
	const bool bNear = bMine && Far < 900.0;
	Now.Yaw = bNear ? Turn(Now.Spot, Him, Rest, 40.0) : Rest;
	Now.Look = bNear ? Eye : FTransform(FRotator(0.0, RdtTitip::WarungYaw, 0.0), RdtTitip::Warung).TransformPosition(FVector(60.0, 12.0, 90.0));
	Now.Pose = bFarewell || Loud > 0.3 || (bNear && Far > 430.0) ? EFolkPose::Wave : EFolkPose::Stir;
	Now.Hop = bFarewell ? 2.0 : 4.0 * Loud;
	const bool bWaits = bMine && House->bLeaned && Sim.Where >= ETitip::Plank && Sim.Where <= ETitip::Lost;
	if (bWaits && Sim.Now == FTitipSim::Rantang && !bFarewell)
	{
		// Rumahnya sudah disandarkan di bangkunya: ia menunjuk tempat rantangnya, dan matanya mengikuti barangnya.
		Now.Yaw = Turn(Now.Spot, RdtTitip::Homes[0].At, Rest, 40.0);
		Now.Look = Sim.Where == ETitip::Flying ? Things[0]->GetComponentLocation() : RdtTitip::Homes[0].At;
		Now.Pose = EFolkPose::Point;
	}
	Minah->Wish = Now;

	// Pak Darto berjaga sambil tidur, sampai ada yang membangunkannya.
	const bool bAwake = Story && Story->Knows(TEXT("pak darto"));
	Now = FFolkWish();
	Now.Spot = bFarewell ? FVector(-1052.0, 4.0, 5.0) : FVector(RdtTitip::Guard.X, RdtTitip::Guard.Y, GuardZ);
	Far = FVector::Dist2D(Him, Now.Spot);
	Now.Yaw = bFarewell ? 0.0 : bAwake && Far < 1100.0 ? Turn(Now.Spot, Him, 66.0, 70.0) : 66.0;
	Now.Pose = !bAwake ? EFolkPose::Sleep : bFarewell ? EFolkPose::Salute : Loud > 0.3 ? EFolkPose::Wave : EFolkPose::Rest;
	if (bAwake && Far < 1100.0)
	{
		Now.Look = Eye;
	}
	if (bWaits && Sim.Now == FTitipSim::Kentongan && !bFarewell && bAwake)
	{
		Now.Yaw = Turn(Now.Spot, RdtTitip::Homes[1].At, 66.0, 90.0);
		Now.Look = Sim.Where == ETitip::Flying ? Things[1]->GetComponentLocation() : RdtTitip::Homes[1].At;
		Now.Pose = EFolkPose::Point;
	}
	Darto->Wish = Now;

	// Ucup berjingkrak makin tinggi begitu layangannya makin dekat.
	Now = FFolkWish();
	Now.Spot = bFarewell ? FVector(-1012.0, 54.0, 6.0) : RdtTitip::Ucup;
	const bool bSees = bMine && Sim.Now == FTitipSim::Layangan && Him.Y < -700.0, bGot = Sim.Now == FTitipSim::Layangan && Sim.Where == ETitip::Home && !Sim.bDone;
	Now.Yaw = bFarewell ? 0.0 : bSees || (bMine && FVector::Dist2D(Him, Now.Spot) < 1500.0) ? Turn(Now.Spot, Him, 180.0, 70.0) : 180.0 + 24.0 * FMath::Sin(Time * 0.5);
	if (bFarewell || bSees || bGot)
	{
		Now.Look = Line && Line->Who != TEXT('U') ? Eye : bGot || Sim.Where == ETitip::Sky ? (FMath::Sin(Time * 0.9) > 0.0 ? Kite : Eye) : Eye;
	}
	Now.Pose = bGot ? EFolkPose::Spool : bFarewell || bSees || Loud > 0.3 ? EFolkPose::Wave : EFolkPose::Rest;
	Now.Hop = bGot ? 15.0 : bFarewell ? 9.0 : bSees ? 3.0 + 6.0 * Sim.Grow : 9.0 * Loud;
	Ucup->Wish = Now;
	if (House->Beat == EStoryBeat::Balon && House->Balloon.bFlying)
	{
		// Rumah yang terbang lewat di atas kampung: siapa pun pasti menengadah.
		for (ARdtFolk* Person : {Minah.Get(), Darto.Get(), Ucup.Get()})
		{
			if (const double Away = FVector::Dist2D(Him, Person->Wish.Spot); Away < 3800.0)
			{
				Person->Wish.Yaw = (Him - Person->Wish.Spot).Rotation().Yaw;
				Person->Wish.Look = Him;
				Person->Wish.Pose = Person == Darto && Away > 1800.0 ? EFolkPose::Shock : EFolkPose::Wave;
				Person->Wish.Hop = Person == Ucup ? 13.0 : 4.0;
			}
		}
	}
	WatchBoss(*House, Dt);
}

void ARdtTitip::WatchBoss(const UHouseStateSubsystem& House, double Dt)
{
	const FOyenSim& Cat = House.Memories.Oyen;
	if (House.Beat != EStoryBeat::Bos)
	{
		CheerAge = 100.0;
		SeenCalm = 0;
		if (bWatched && !House.bScene)
		{
			// Mereka pulang duluan menyiapkan pestanya.
			bWatched = false;
			for (ARdtFolk* Person : {Minah.Get(), Darto.Get(), Ucup.Get()})
			{
				Person->SetActorHiddenInGame(House.bNight);
			}
		}
		return;
	}
	// Kucing sebesar truk kedengaran sampai kampung. Mereka datang, tapi tidak ada yang berani lewat dari pagar kebun.
	const int32 Calm = Cat.Phase * FOyenSim::HitsPerPhase + Cat.Hits;
	CheerAge = Calm > SeenCalm ? 0.0 : CheerAge + Dt;
	if (Calm > SeenCalm)
	{
		RdtAsset::Play(this, TEXT("tepuk"), 0.3f);
	}
	SeenCalm = Calm;
	const bool bPounces = Cat.Mood == EOyen::Pouncing || Cat.Mood == EOyen::Slamming || Cat.Roar > 0.3, bCheers = CheerAge < 2.6 || Cat.Phase >= FOyenSim::Home;
	const FVector Spots[] = {FVector(2648.0, 1300.0, 0.0), FVector(2652.0, 1452.0, 0.0), FVector(2640.0, 1590.0, 0.0)};
	ARdtFolk* const People[] = {Minah, Darto, Ucup};
	for (int32 Index = 0; Index < 3; ++Index)
	{
		FFolkWish Now;
		Now.Spot = Spots[Index];
		if (WatchZ[Index] < -9000.0)
		{
			FHitResult Ground;
			FCollisionQueryParams Skip(NAME_None, false, People[Index]);
			WatchZ[Index] = GetWorld()->LineTraceSingleByChannel(Ground, Spots[Index] + FVector(0.0, 0.0, 200.0), Spots[Index] - FVector(0.0, 0.0, 300.0), ECC_WorldStatic, Skip) ? Ground.ImpactPoint.Z : 0.0;
		}
		Now.Spot.Z = WatchZ[Index];
		const FVector Beast(Cat.Pos, 70.0 * Cat.Size);
		Now.Yaw = (Beast - Now.Spot).Rotation().Yaw;
		Now.Look = Beast;
		// Masing-masing menurut wataknya: Bu Minah menutup pipi, Pak Darto memberi aba-aba, Ucup tidak bisa diam.
		Now.Pose = bCheers ? EFolkPose::Wave : bPounces ? EFolkPose::Shock : Index == 0 ? EFolkPose::Cheeks : Index == 1 || Cat.Mood == EOyen::Crouching ? EFolkPose::Point : EFolkPose::Rest;
		Now.Hop = bCheers ? (Index == 2 ? 15.0 : 6.0) : Index == 2 ? 3.0 : 0.0;
		Now.Lean = bPounces ? -9.0 : 5.0;
		People[Index]->Wish = Now;
		if (!bWatched)
		{
			// Di cerita malam mereka disembunyikan bersama kampungnya. Sekarang mereka sudah menyusul balon yang lewat tadi.
			People[Index]->SetActorHiddenInGame(false);
		}
	}
	bWatched = true;
}
