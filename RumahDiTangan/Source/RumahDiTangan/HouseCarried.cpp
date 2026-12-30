#include "HouseCarried.h"
#include "RdtMath.h"
#include "RdtNightRules.h"
#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "HangingLamp.h"
#include "HouseKitchen.h"
#include "HouseProp.h"
#include "HouseStateSubsystem.h"
#include "RdtLantai.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "RdtBody.h"
#include "RdtCharacters.h"
#include "RdtPuffs.h"
#include "RdtSound.h"
#include "RdtTilt.h"
#include "SlidingCabinet.h"
#include "WaterGate.h"

const FVector AHouseCarried::ChestOffset(62.0, 0.0, 12.0);

namespace
{
	constexpr int32 StreamParts = 14;
	constexpr double LiftTime = 0.8;
	/** Ambang jendela dapur, tempat air tumpah. */
	const FVector SillLocal(612.0, 0.0, 113.0);
}

AHouseCarried::AHouseCarried()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostPhysics;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));

	Tilted = CreateDefaultSubobject<USceneComponent>(TEXT("Tilted"));
	Tilted->SetupAttachment(RootComponent);

	auto AddPart = [this](const TCHAR* Name, USceneComponent* Parent)
	{
		UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Part->SetupAttachment(Parent);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		return Part;
	};
	Room = AddPart(TEXT("Room"), Tilted);
	Shell = AddPart(TEXT("Shell"), Tilted);
	Cover = AddPart(TEXT("Cover"), Tilted);
	Windows = AddPart(TEXT("Windows"), Tilted);
	FrontWindows = AddPart(TEXT("FrontWindows"), Tilted);
	Beams = AddPart(TEXT("Beams"), Tilted);
	MiniCabinet = AddPart(TEXT("MiniCabinet"), Tilted);
	MiniKitchen = AddPart(TEXT("MiniKitchen"), Tilted);
	MiniDecor = AddPart(TEXT("MiniDecor"), Tilted);
	MiniTin = AddPart(TEXT("MiniTin"), Tilted);

	MiniKirana = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("MiniKirana"));
	MiniKirana->SetupAttachment(Tilted);
	MiniKirana->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	MiniWater = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("MiniWater"));
	MiniWater->SetupAttachment(Tilted);
	MiniWater->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	MiniWater->SetCastShadow(false);

	Inside = CreateDefaultSubobject<UPointLightComponent>(TEXT("Inside"));
	Inside->SetupAttachment(Tilted);
	Inside->SetRelativeLocation(FVector(-60.0, 40.0, 330.0));
	Inside->SetCastShadows(false);
	Inside->bUseInverseSquaredFalloff = false;
	Inside->SetLightColor(FLinearColor(1.0f, 0.74f, 0.46f));
	Inside->SetAttenuationRadius(34.0f);
	Inside->SetIntensity(6.0f);
	Inside->SetVisibility(false);

	Blocker = CreateDefaultSubobject<UBoxComponent>(TEXT("Blocker"));
	Blocker->SetupAttachment(Tilted);
	Blocker->SetBoxExtent(FVector(615.0, 265.0, 300.0));
	Blocker->SetRelativeLocation(FVector(0.0, 0.0, 200.0));
	Blocker->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	// Rumah sekecil koper setinggi satu langkah. Tanpa ini Damar naik dan berdiri di atap adiknya.
	Blocker->CanCharacterStepUpOn = ECB_No;

	Stream = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Stream"));
	Stream->SetupAttachment(RootComponent);
	Stream->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Stream->SetCastShadow(false);

	Marker = AddPart(TEXT("Marker"), RootComponent);
	Marker->SetCastShadow(false);
	Marker->SetVisibility(false);
}

void AHouseCarried::BeginPlay()
{
	Super::BeginPlay();
	Home = GetActorTransform();
	GetWorld()->GetSubsystem<UHouseStateSubsystem>()->House = this;

	MiniKitchen->SetStaticMesh(RdtAsset::Mesh(TEXT("SM_Dapur")));
	MiniDecor->SetStaticMesh(RdtAsset::Mesh(TEXT("SM_Isi")));
	MiniTin->SetStaticMesh(RdtAsset::Mesh(TEXT("SM_Kaleng")));
	UStaticMesh* Cylinder = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	Stream->SetStaticMesh(Cylinder);
	Stream->SetMaterial(0, RdtAsset::Material(TEXT("MI_Percik")));
	Marker->SetStaticMesh(Cylinder);
	Marker->SetMaterial(0, RdtAsset::Material(TEXT("MI_Penanda")));
	MarkerMaterial = Marker->CreateAndSetMaterialInstanceDynamic(0);

	WindowMaterial = Windows->CreateAndSetMaterialInstanceDynamic(0);
	FrontWindows->SetMaterial(0, WindowMaterial);

	// Semua yang bisa bergerak di ruangan Kirana punya kembaran mungil, supaya Damar melihat akibat gerakannya.
	for (AHouseProp* Prop : TActorRange<AHouseProp>(GetWorld()))
	{
		if (Prop->HouseGravity->IsInRoom())
		{
			AddTwin(Prop->Mesh);
		}
	}
	for (AHangingLamp* Lamp : TActorRange<AHangingLamp>(GetWorld()))
	{
		AddTwin(Lamp->Mesh);
	}
}

void AHouseCarried::ShowUpper()
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	if (House->bUpper && UpperTwins.IsEmpty())
	{
		if (const ARdtLantai* Upper = ARdtLantai::Find(GetWorld()))
		{
			const int32 Was = Twins.Num();
			for (UStaticMeshComponent* Source : Upper->GetShown())
			{
				AddTwin(Source);
			}
			while (Twins.Num() > Was)
			{
				UpperTwins.Add(Twins.Pop());
			}
		}
	}
	if (UpperTwins.IsEmpty())
	{
		return;
	}
	const FTransform Room3D(UHouseStateSubsystem::UpperOrigin - FVector(0.0, 0.0, UpperLift));
	for (const FTwin& Twin : UpperTwins)
	{
		if (const UStaticMeshComponent* Source = Twin.Source.Get())
		{
			Twin.Copy->SetRelativeTransform(Source->GetComponentTransform().GetRelativeTransform(Room3D));
		}
		Twin.Copy->SetVisibility(House->bUpper && House->IsOpened());
	}
	// Isi ruang bawahnya ada di lantai lain, jadi tidak ikut terlihat dari sini.
	for (UStaticMeshComponent* Part : {MiniKitchen.Get(), MiniDecor.Get(), MiniCabinet.Get(), MiniTin.Get()})
	{
		Part->SetVisibility(!House->bUpper);
	}
	if (House->bUpper)
	{
		Beams->SetVisibility(false);
		for (const FTwin& Twin : Twins)
		{
			Twin.Copy->SetVisibility(false);
		}
	}
}

void AHouseCarried::AddTwin(UStaticMeshComponent* Source)
{
	UStaticMeshComponent* Copy = NewObject<UStaticMeshComponent>(this);
	Copy->SetupAttachment(Tilted);
	Copy->SetStaticMesh(Source->GetStaticMesh());
	for (int32 Index = 0; Index < Source->GetNumMaterials(); ++Index)
	{
		Copy->SetMaterial(Index, Source->GetMaterial(Index));
	}
	Copy->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Copy->RegisterComponent();
	Twins.Add({Source, Copy});
}

void AHouseCarried::Release()
{
	if (const ACharacter* Bearer = Cast<ACharacter>(GetAttachParentActor()))
	{
		RemoveTickPrerequisiteComponent(Bearer->GetMesh());
	}
	DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
}

void AHouseCarried::Park(const FTransform& Where)
{
	Release();
	Blocker->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	Rest = Where;
	bHangs = false;
	LiftFrom = GetActorTransform();
	Lift = 0.0f;
	GetWorld()->GetSubsystem<UHouseStateSubsystem>()->bCarried = false;
}

void AHouseCarried::GoHome()
{
	Release();
	Blocker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Rest.Reset();
	bHangs = false;
	SetActorTransform(Home);
	Tilted->SetRelativeRotation(FQuat::Identity);
	GetWorld()->GetSubsystem<UHouseStateSubsystem>()->bCarried = false;
}

void AHouseCarried::Hang(const FTransform& Where, const FQuat& Lean)
{
	UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	if (!bHangs)
	{
		Release();
		Blocker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Rest.Reset();
		bHangs = true;
		House->bCarried = false;
	}
	SetActorTransform(Where);
	Tilted->SetRelativeScale3D(FVector(House->HouseSize));
	Tilted->SetRelativeRotation(Lean);
}

void AHouseCarried::AttachToCarrier(AActor* Carrier, bool bInstant)
{
	bHangs = false;
	Rest.Reset();
	Blocker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (!bInstant)
	{
		// Diangkat dari depan badannya, bukan ditarik menembus punggung.
		Carrier->SetActorRotation(FRotator(0.0, (GetActorLocation() - Carrier->GetActorLocation()).Rotation().Yaw, 0.0));
	}
	AttachToActor(Carrier, FAttachmentTransformRules::KeepWorldTransform);
	// Pose Damar harus selesai dulu. Tanpa ini, rumahnya kadang memakai letak kepala dari gambar sebelumnya dan mengiris rambutnya.
	ACharacter* Bearer = CastChecked<ACharacter>(Carrier);
	if (Bearer->GetMovementBase() && Bearer->GetMovementBase()->GetOwner() == this)
	{
		// Tadi ia berpijak di teras rumah yang sekarang dijunjungnya sendiri.
		Bearer->SetBase(static_cast<UPrimitiveComponent*>(nullptr));
	}
	// Pernah berdiri di teras membuat geraknya menunggu rumah. Dibiarkan, keduanya saling menunggu.
	Bearer->GetCharacterMovement()->RemoveTickPrerequisiteActor(this);
	AddTickPrerequisiteComponent(Bearer->GetMesh());
	LiftFrom = GetRootComponent()->GetRelativeTransform();
	Lift = bInstant ? 1.0f : 0.0f;
	GetWorld()->GetSubsystem<UHouseStateSubsystem>()->bCarried = true;
	Place(0.0f);
}

void AHouseCarried::ShowScars(int32 Count)
{
	// Letak di atap: sepanjang bubungan, jarak dari bubungan, putaran, besar. Bidangnya sama dengan FRoofSim.
	struct FPatch
	{
		int32 From;
		double Along, Off, Turn, Size;
		const TCHAR* Mesh;
	};
	static const FPatch All[] = {{1, 210.0, -165.0, 8.0, 1.0, TEXT("SM_TambalanAtap_A")}, {3, -300.0, -190.0, -14.0, 0.9, TEXT("SM_TambalanAtap_B")}, {6, -60.0, 175.0, 5.0, 1.1, TEXT("SM_TambalanAtap_A")},
		{10, 440.0, 150.0, 17.0, 0.95, TEXT("SM_TambalanAtap_B")}, {15, -480.0, 130.0, -9.0, 1.05, TEXT("SM_TambalanAtap_A")}, {21, 20.0, -120.0, 22.0, 1.15, TEXT("SM_TambalanAtap_B")}};
	for (int32 Index = Patches.Num(); Index < UE_ARRAY_COUNT(All) && Count >= All[Index].From; ++Index)
	{
		const FPatch& One = All[Index];
		const double Slope = (FRoofSim::Ridge - FRoofSim::Eave) / FRoofSim::HalfX, Side = One.Off > 0.0 ? 1.0 : -1.0;
		UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(this);
		Part->SetStaticMesh(RdtAsset::Mesh(One.Mesh));
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetupAttachment(Cover);
		Part->RegisterComponent();
		const FQuat Lie = FQuat(FVector::ForwardVector, FMath::Atan(Slope) * Side) ;
		Part->SetRelativeTransform(FTransform(Lie * FQuat(FVector::UpVector, FMath::DegreesToRadians(One.Turn)), FVector(One.Along, One.Off, FRoofSim::Ridge - Slope * FMath::Abs(One.Off) + 13.0), FVector(One.Size)));
		Part->SetVisibility(Cover->IsVisible());
		Patches.Add(Part);
	}
}

void AHouseCarried::OpenRoof(bool bOpen)
{
	Blocker->SetBoxExtent(FVector(615.0, bOpen ? 255.0 : 265.0, bOpen ? 204.0 : 300.0));
	Blocker->SetRelativeLocation(FVector(0.0, 0.0, bOpen ? 104.0 : 200.0));
}

void AHouseCarried::Place(float DeltaTime)
{
	if (bHangs)
	{
		return;
	}
	const UHouseStateSubsystem* Shaken = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	// Sekali terlonjak, lalu dua kali memantul kecil.
	const double Thump = Shaken->ThumpAge < 0.9 ? Shaken->ThumpHard * FMath::Abs(FMath::Sin(Shaken->ThumpAge * 13.0)) * FMath::Exp(-5.5 * Shaken->ThumpAge) : 0.0;
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const double Size = House->HouseSize;
	Tilted->SetRelativeScale3D(FVector(Size));

	if (Rest.IsSet())
	{
		// Digeser menjauhi kepala dulu, baru turun ke tempatnya, lalu memantul kecil begitu menyentuhnya.
		Lift = FMath::Min(3.0f, Lift + DeltaTime / 0.7f);
		const double Alpha = FMath::SmoothStep(0.0f, 1.0f, Lift);
		const double After = FMath::Max(0.0, Lift - 1.0);
		const double Across = FMath::SmoothStep(0.0, 0.62, double(Lift)), Lower = FMath::SmoothStep(0.36, 1.0, double(Lift));
		const FVector From = LiftFrom.GetLocation(), To = Rest->GetLocation();
		const FVector Arc(0.0, 0.0, 9.0 * FMath::Sin(Across * UE_DOUBLE_PI) + (After > 0.0 ? 3.0 * FMath::Exp(-4.0 * After) * FMath::Abs(FMath::Sin(After * 9.0)) : 0.0));
		SetActorLocationAndRotation(FVector(FMath::Lerp(From.X, To.X, Across), FMath::Lerp(From.Y, To.Y, Across), FMath::Lerp(From.Z, To.Z, Lower)) + Arc, FQuat::Slerp(LiftFrom.GetRotation(), Rest->GetRotation(), Alpha));
		Tilted->SetRelativeRotation(FQuat::Slerp(Tilted->GetRelativeRotation().Quaternion(), FQuat::Identity, FMath::Min(1.0f, DeltaTime * 8.0f)));
		return;
	}
	if (!House->bCarried)
	{
		// Saat besar, kolongnya terkubur. Sambil mengecil, rumah mencabut diri dari tanah.
		const double Time = GetWorld()->GetTimeSeconds();
		const double Shake = House->bAngry ? 1.0 : 0.0;
		// Lantainya 60 cm di atas tanah, setinggi anak tangga di depan pintu.
		SetActorLocation(Home.GetLocation() + FVector(0.0, 0.0, (60.0 - Foundation * (1.0 - Size)) * Size + 9.0 * Thump));
		Tilted->SetRelativeRotation(FRotator(FMath::Sin(Time * 23.0), FMath::Sin(Time * 9.0) * 1.5, FMath::Sin(Time * 19.0)) * Shake);
		return;
	}

	// Sumbu X rumah mengarah ke kanan Damar. Melengkung ke depan dulu baru turun, supaya tidak menembus kepala.
	// Dasar pondasi duduk di gelungan batik di kepalanya, jadi rumah ikut naik turun dan bergoyang mengikuti langkah.
	const ACharacter* Carrier = CastChecked<ACharacter>(GetAttachParentActor());
	const URdtBody* Body = CastChecked<URdtBody>(Carrier->GetMesh());
	const FVector HeadOffset = Body->GetRelativeTransform().TransformPosition(Body->GetCrownNow()) - FVector(0.0, 0.0, Foundation * Size + 0.6);
	// Dari kepala ke dada: digeser ke depan dulu setinggi kepala, baru turun di depan muka. Baliknya sama, jadi tidak pernah lewat di dalam kepala.
	const double Ahead = FMath::SmoothStep(0.0, 0.62, double(HoldAlpha)), Aloft = 1.0 - FMath::SmoothStep(0.48, 1.0, double(HoldAlpha));
	const FVector Hold(FMath::Lerp(HeadOffset.X, ChestOffset.X, Ahead), HeadOffset.Y * Aloft, FMath::Lerp(ChestOffset.Z + 0.6 * Body->Bob.Y, HeadOffset.Z, Aloft));
	const FQuat Sway(FVector::XAxisVector, FMath::DegreesToRadians(0.35 * Body->Bob.X * Aloft));

	Lift = FMath::Min(1.0f, Lift + DeltaTime / LiftTime);
	const double Alpha = FMath::SmoothStep(0.0f, 1.0f, Lift);
	// Mengangkatnya naik dulu di depan badan sampai lewat ubun-ubun, baru digeser ke atas kepala dan diturunkan sedikit ke gelungannya.
	const double Rise = FMath::SmoothStep(0.0, 0.58, double(Lift)), Over = FMath::SmoothStep(0.40, 1.0, double(Lift));
	const FVector Arc(FMath::Sin(Rise * UE_DOUBLE_PI) * 22.0, 0.0, FMath::Sin(Over * UE_DOUBLE_PI) * 9.0);
	// Selama layangan di langit, rumahnya berputar di gelungan batik seperti penunjuk angin: jendela dapurnya selalu ke arah layangan.
	const bool bVane = House->Beat == EStoryBeat::Titipan && House->Titip.Where == ETitip::Sky;
	// Kuku Oyen yang tersangkut di jendela menarik rumahnya berputar sampai jendela itu menghadap Oyen.
	const FOyenSim& Cat = House->Memories.Oyen;
	const bool bHooked = House->Beat == EStoryBeat::Bos && Cat.IsReaching();
	const FVector2D ToCat = Cat.Pos - FVector2D(Carrier->GetActorLocation());
	const float Pull = FRotator::NormalizeAxis(float(FMath::RadiansToDegrees(FMath::Atan2(ToCat.Y, ToCat.X))) - float(Carrier->GetActorRotation().Yaw));
	const float Aim = bVane ? float(FTitipSim::WindYaw) - float(Carrier->GetActorRotation().Yaw) : bHooked ? 90.0f + (Cat.Mood == EOyen::Hooked ? Pull : FMath::Clamp(Pull, -55.0f, 55.0f)) : 90.0f;
	Facing = RdtMath::Ease(Facing, Facing + FRotator::NormalizeAxis(Aim - Facing), DeltaTime, bVane ? 5.0f : bHooked ? 12.0f : 7.0f);
	const FQuat Stand = Sway * FRotator(0.0, Facing, 0.0).Quaternion();
	const FQuat Slant(RdtTilt::HouseRotation(House->Tilt));
	// Di atas kepala, rumah yang miring bertumpu pada gelungannya dan terangkat di sisi yang rendah. Kalau berputar di lantainya, dasarnya mengiris rambut.
	const FVector Down = (Stand * Slant).RotateVector(FVector(0.0, 0.0, Foundation * Size));
	const double Sine = FMath::Min(0.7, Down.Size2D() / -(Foundation * Size));
	const FVector Lean(-Down.X, -Down.Y, Foundation * Size - Down.Z + FMath::Max(13.0 * Sine, 29.0 * Sine - 5.0));
	// Kalau diangkat dari dekat, rumahnya didorong menjauh dulu supaya lewat di depan muka, bukan di dalamnya.
	FVector From = LiftFrom.GetLocation();
	const FVector To = Hold + Lean * Aloft;
	From.X = FMath::Lerp(From.X, FMath::Max(From.X, 84.0), FMath::SmoothStep(0.0, 0.34, double(Lift)));
	SetActorRelativeLocation(FVector(FMath::Lerp(From.X, To.X, Over), FMath::Lerp(From.Y, To.Y, Over), FMath::Lerp(From.Z, To.Z, Rise) + 1.3 * Thump) + Arc);
	SetActorRelativeRotation(FQuat::Slerp(LiftFrom.GetRotation(), Stand, Alpha));
	Tilted->SetRelativeRotation(Slant);
}

FVector AHouseCarried::GetSill() const
{
	return Tilted->GetComponentTransform().TransformPosition(SillLocal);
}

FVector AHouseCarried::GetOutward() const
{
	return Tilted->GetComponentTransform().GetUnitAxis(EAxis::X).GetSafeNormal2D();
}

FVector AHouseCarried::GetPourPoint() const
{
	return GetSill() + GetOutward() * 20.0;
}

FVector AHouseCarried::GetGrip(bool bRight) const
{
	// Titik tepi pondasi di kiri dan kanan Damar, ke mana pun rumahnya sedang menghadap.
	const double Turn = FMath::DegreesToRadians(Facing), Side = bRight ? 1.0 : -1.0;
	const FVector Way(Side * FMath::Sin(Turn), Side * FMath::Cos(Turn), 0.0);
	const double Reach = FMath::Max(330.0, FMath::Min(635.0 / FMath::Max(0.01, FMath::Abs(Way.X)), 265.0 / FMath::Max(0.01, FMath::Abs(Way.Y))));
	const double Square = FMath::Max(0.0, 1.0 - FMath::Abs(FRotator::NormalizeAxis(Facing - 90.0f)) / 25.0);
	return Tilted->GetComponentTransform().TransformPosition(Way * Reach + FVector(0.0, 160.0 * Square, -300.0));
}

FVector AHouseCarried::GetMiniKiranaLocation() const
{
	return MiniKirana->GetComponentTransform().TransformPosition(FVector(0.0, 0.0, 100.0));
}

void AHouseCarried::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	House->ThumpAge += DeltaTime;
	House->AskAge += DeltaTime;
	House->CarryAge += House->bCarried && !House->bScene ? DeltaTime : 0.0;
	Place(DeltaTime);
	Cover->SetVisibility(!House->IsOpened());
	Inside->SetVisibility(House->IsOpened() && !House->bPeeking);
	for (UStaticMeshComponent* Patch : Patches)
	{
		Patch->SetVisibility(!House->IsOpened());
	}
	FrontWindows->SetVisibility(!House->IsOpened() && !bAiring);

	if (const ASlidingCabinet* Cabinet = House->Cabinet.Get())
	{
		MiniCabinet->SetRelativeLocation(Cabinet->GetBaseLocation());
		Beams->SetVisibility(Cabinet->GetSim().Phase == ESlidePhase::Sliding);
	}
	const bool bOnShelf = House->Handle.Phase == EHandlePhase::Shelf || House->Handle.Phase == EHandlePhase::Falling;
	MiniTin->SetRelativeLocation(bOnShelf ? House->Handle.Pos : FVector(FHandleSim::ShelfEndX, -190.0, 0.0));

	const FTransform Room3D(UHouseStateSubsystem::InteriorOrigin);
	for (const FTwin& Twin : Twins)
	{
		if (const UStaticMeshComponent* Source = Twin.Source.Get())
		{
			Twin.Copy->SetRelativeTransform(Source->GetComponentTransform().GetRelativeTransform(Room3D));
			Twin.Copy->SetVisibility(Source->IsVisible());
		}
	}

	ShowUpper();
	ShowKirana();
	ShowWater(DeltaTime);

	const float Wanted = House->bAngry ? 6.0f + 5.0f * FMath::Sin(GetWorld()->GetTimeSeconds() * 10.0f) : House->bLightsOn && !(House->Spring.bInside && House->Spring.IsDark()) ? 12.0f : 0.22f;
	Glow = RdtMath::Ease(Glow, Wanted, DeltaTime, House->Spring.bInside ? 16.0f : 6.0f);
	WindowMaterial->SetScalarParameterValue(TEXT("Nyala"), Glow);
}

void AHouseCarried::ShowKirana()
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const AKiranaCharacter* Kirana = House->Kirana.Get();
	const ADamarCharacter* Damar = House->Damar.Get();
	if (!Kirana || !Damar)
	{
		return;
	}
	USkeletalMeshComponent* Source = Kirana->GetMesh();
	if (!MiniKirana->GetSkeletalMeshAsset())
	{
		MiniKirana->SetSkeletalMesh(Source->GetSkeletalMeshAsset());
		MiniKirana->SetLeaderPoseComponent(Source);
		for (int32 Index = 0; Index < Source->GetNumMaterials(); ++Index)
		{
			MiniKirana->SetMaterial(Index, Source->GetMaterial(Index));
		}
		for (int32 Index = 0; Index < Kirana->GetGear().Num(); ++Index)
		{
			UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(this);
			Part->SetupAttachment(MiniKirana);
			Part->SetStaticMesh(Kirana->GetGear()[Index]->GetStaticMesh());
			Part->SetCollisionProfileName(TEXT("NoCollision"));
			Part->RegisterComponent();
			AKiranaCharacter::FitGear(*Part, *MiniKirana, Index);
			MiniGear.Add(Part);
		}
		MiniHair = Kirana->GetBody()->CopyHair(*MiniKirana);
	}
	if (MiniHair)
	{
		Kirana->GetBody()->PlaceHair(*MiniHair, *MiniKirana);
	}
	for (int32 Index = 0; Index < MiniGear.Num(); ++Index)
	{
		MiniGear[Index]->SetVisibility(Kirana->HasGear());
		MiniGear[Index]->SetRelativeTransform(Kirana->GetGear()[Index]->GetRelativeTransform());
	}

	// Di loteng dan di gudang bawah ia tidak terlihat dari luar.
	const bool bGone = House->IsAway() && !(House->bUpper && House->IsOpened());
	MiniKirana->SetVisibility(!bGone);
	if (MiniKirana->GetSkeletalMeshAsset() && bGone)
	{
		for (UStaticMeshComponent* Part : MiniGear)
		{
			Part->SetVisibility(false);
		}
	}
	if (!House->IsWashedOut())
	{
		const FTransform Room3D = House->bUpper ? FTransform(UHouseStateSubsystem::UpperOrigin - FVector(0.0, 0.0, UpperLift)) : House->GetRoomSpace();
		MiniKirana->SetRelativeTransform(Source->GetComponentTransform().GetRelativeTransform(Room3D));
		return;
	}

	// Hanyut: melengkung dari jendela ke saku dada, duduk sebentar, lalu dilempar pelan kembali ke jendela.
	const double Time = House->WashTime;
	const FVector Pocket = Damar->GetPocket();
	const double Out = FMath::Clamp(Time / 0.7, 0.0, 1.0), Back = FMath::Clamp((Time - 3.1) / 0.6, 0.0, 1.0);
	const double Along = Out - Back;
	const FVector Spot = FMath::Lerp(GetSill(), Pocket, Along) + FVector(0.0, 0.0, FMath::Sin(Along * UE_DOUBLE_PI) * 30.0);
	const double Spin = Along < 1.0 ? Time * 700.0 : 0.0;
	MiniKirana->SetWorldTransform(FTransform(FRotator(Spin, Damar->GetActorRotation().Yaw - 90.0, 0.0), Spot, Source->GetRelativeScale3D() * UHouseStateSubsystem::HouseScale));
}

void AHouseCarried::ShowWater(float DeltaTime)
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FWaterSim& Water = House->Water;
	MiniWater->SetVisibility(Water.IsWet());
	if (Water.IsWet() && House->WaterShape.Points.Num() > 0)
	{
		AHouseKitchen::ShowWater(*MiniWater, House->WaterShape);
	}

	const AWaterGate* Gate = nullptr;
	for (const AWaterGate* Found : TActorRange<AWaterGate>(GetWorld()))
	{
		Gate = Found;
	}
	const bool bHits = Gate && Gate->Catches(GetPourPoint());

	// Penanda di tanah: di sinilah air akan jatuh.
	Marker->SetVisibility(Water.bTapOpen && Water.Wheel < 1.0 && !House->IsWashedOut());
	const FVector Ground(GetPourPoint().X, GetPourPoint().Y, 3.0);
	Marker->SetWorldTransform(FTransform(FQuat::Identity, Ground, FVector(0.5, 0.5, 0.01)));
	MarkerMaterial->SetVectorParameterValue(TEXT("Warna"), bHits ? FLinearColor(0.1f, 0.9f, 0.3f) : FLinearColor(0.9f, 0.6f, 0.1f));

	Stream->ClearInstances();
	if (!Water.IsPouring())
	{
		return;
	}
	const FVector Start = GetSill();
	const FVector End(GetPourPoint().X, GetPourPoint().Y, bHits ? 70.0 : 2.0);
	const double Width = 0.03 + 0.04 * Water.PourRate / 30.0;
	auto Curve = [&](double Alpha)
	{
		const FVector Flat = FMath::Lerp(Start, End, FMath::Sqrt(Alpha));
		return FVector(Flat.X, Flat.Y, FMath::Lerp(Start.Z, End.Z, Alpha));
	};
	for (int32 Index = 0; Index < StreamParts; ++Index)
	{
		const FVector A = Curve(double(Index) / StreamParts), B = Curve((Index + 1.0) / StreamParts);
		const double Wobble = 1.0 + 0.18 * FMath::Sin(Index * 1.9 - GetWorld()->GetTimeSeconds() * 24.0);
		Stream->AddInstance(FTransform(FRotationMatrix::MakeFromZ(B - A).ToQuat(), (A + B) * 0.5, FVector(Width * Wobble, Width * 1.8 * Wobble, FVector::Dist(A, B) / 100.0 * 1.15)), true);
	}
	SplashTime += DeltaTime;
	if (SplashTime > 0.05)
	{
		SplashTime = 0.0;
		ARdtPuffs::Splash(GetWorld(), End, 6.0f, 3, 4.0f, 90.0f);
	}
}
