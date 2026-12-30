#include "RdtProto.h"
#include "RumahDiTangan.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Canvas.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/LocalPlayer.h"
#include "Engine/SkyLight.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "RdtMath.h"
#include "RdtSound.h"
#include "UnrealClient.h"

namespace RdtProto
{
	// Dalam cm. X ke timur, Y ke selatan, nol di Tempuran. Angkanya dari docs/rancangan-dunia-dan-traversal.md bagian C.
	const FVector Home(0.0, 0.0, 4500.0), Tree(22000.0, 2500.0, 12000.0);
	/** Jalur turun dari halaman ke Tempuran, sekitar 195 meter. */
	const FVector Path[] = {{0.0, 900.0, 4500.0}, {0.0, 1900.0, 4500.0}, {-1200.0, 3600.0, 4100.0}, {800.0, 4800.0, 3700.0}, {2200.0, 4300.0, 3300.0}, {2600.0, 6200.0, 2800.0},
		{600.0, 7000.0, 2400.0}, {-1400.0, 6500.0, 2000.0}, {-1800.0, 8400.0, 1400.0}, {400.0, 9200.0, 900.0}, {1200.0, 10600.0, 300.0}, {0.0, 11700.0, 0.0}};
	constexpr int32 Points = UE_ARRAY_COUNT(Path);
	/** Tempat bertanya: di halaman, di tengah tebing, dan di Tempuran. */
	const int32 Places[] = {1, 5, 11};
	const TCHAR* PlaceNames[] = {TEXT("halaman"), TEXT("tengah tebing"), TEXT("Tempuran")};
	/** Menunjuk benar kalau melesetnya tidak lebih dari ini. Lebar layar satu pemain sekitar 80 derajat. */
	constexpr double Good = 15.0;
	constexpr double BodyHalf = 74.0;
	/** Lampu tiang di bibir tebing. Tingginya dipilih supaya teras-teras di bawahnya tidak menutupinya dari Tempuran. */
	const FVector HomeLamp(-300.0, 1740.0, 5260.0);

	const FLinearColor Rock(0.11f, 0.115f, 0.13f), Grass(0.07f, 0.12f, 0.055f), Wood(0.20f, 0.125f, 0.07f), Dirt(0.16f, 0.115f, 0.075f), River(0.02f, 0.045f, 0.075f), Wall(0.32f, 0.29f, 0.24f), Roof(0.24f, 0.07f, 0.035f), Leaf(0.42f, 0.13f, 0.02f), Tarp(0.03f, 0.10f, 0.28f);

	UMaterialInstanceDynamic* Paint(UObject* Owner, const FLinearColor& Color)
	{
		UMaterialInstanceDynamic* Made = UMaterialInstanceDynamic::Create(LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")), Owner);
		Made->SetVectorParameterValue(TEXT("Color"), Color);
		return Made;
	}

	UStaticMesh* Shape(const TCHAR* Name)
	{
		return LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Engine/BasicShapes/%s.%s"), Name, Name));
	}

	/** Malamnya dibiarkan gelap: kameranya tidak ikut menerang-nerangkan sendiri. */
	void SetNight(UCameraComponent* Camera)
	{
		FPostProcessSettings& Look = Camera->PostProcessSettings;
		Look.bOverride_AutoExposureMinBrightness = Look.bOverride_AutoExposureMaxBrightness = Look.bOverride_AutoExposureBias = Look.bOverride_VignetteIntensity = Look.bOverride_BloomIntensity = true;
		Look.AutoExposureMinBrightness = Look.AutoExposureMaxBrightness = 1.0f;
		Look.AutoExposureBias = 0.0f;
		Look.VignetteIntensity = 0.25f;
		Look.BloomIntensity = 0.9f;
	}
}

ARdtProtoWalker::ARdtProtoWalker()
{
	using namespace RdtProto;
	GetCapsuleComponent()->InitCapsuleSize(30.0f, BodyHalf);
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->MaxWalkSpeed = 350.0f;
	Movement->JumpZVelocity = 330.0f;
	Movement->AirControl = 0.6f;
	Movement->bOrientRotationToMovement = true;
	Movement->RotationRate = FRotator(0.0, 620.0, 0.0);
	bUseControllerRotationYaw = false;

	auto Part = [this](const TCHAR* Name, const TCHAR* Kind, const FVector& Where, const FVector& Size)
	{
		UStaticMeshComponent* Made = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Made->SetupAttachment(GetCapsuleComponent());
		Made->SetRelativeLocation(Where);
		Made->SetRelativeScale3D(Size / 100.0);
		Made->SetStaticMesh(Shape(Kind));
		Made->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		return Made;
	};
	Part(TEXT("Badan"), TEXT("Cylinder"), FVector(0.0, 0.0, -22.0), FVector(46.0, 46.0, 100.0));
	Part(TEXT("Kepala"), TEXT("Sphere"), FVector(0.0, 0.0, 42.0), FVector(38.0, 38.0, 40.0));
	Part(TEXT("Rumah"), TEXT("Cube"), FVector(0.0, 0.0, 78.0), FVector(30.0, 48.0, 30.0));
	Part(TEXT("Atap"), TEXT("Cone"), FVector(0.0, 0.0, 104.0), FVector(44.0, 62.0, 24.0));
	for (int32 Side = -1; Side <= 1; Side += 2)
	{
		Part(Side < 0 ? TEXT("JendelaA") : TEXT("JendelaB"), TEXT("Cube"), FVector(0.0, Side * 12.0, 79.0), FVector(31.0, 9.0, 10.0));
	}
	Arm = CreateDefaultSubobject<USpringArmComponent>(TEXT("Lengan"));
	Arm->SetupAttachment(GetCapsuleComponent());
	Arm->SetRelativeLocation(FVector(0.0, 0.0, 70.0));
	Arm->TargetArmLength = 420.0f;
	// Agak ke samping, karena rumah di kepalanya menutupi pohon kalau kameranya tepat di belakang.
	Arm->SocketOffset = FVector(0.0, 95.0, 25.0);
	Arm->bUsePawnControlRotation = true;
	Arm->bEnableCameraLag = true;
	Arm->CameraLagSpeed = 12.0f;
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Kamera"));
	Camera->SetupAttachment(Arm);
	Camera->SetFieldOfView(80.0f);
	SetNight(Camera);
	Window = CreateDefaultSubobject<USceneComponent>(TEXT("Jendela"));
	Window->SetupAttachment(GetCapsuleComponent());
	Window->SetRelativeLocation(FVector(0.0, 0.0, 84.0));
	UPointLightComponent* Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("Lampu"));
	Light->SetupAttachment(Window);
	Light->SetLightColor(FLinearColor(1.0f, 0.62f, 0.28f));
	Light->SetIntensity(1.6f);
	Light->SetIntensityUnits(ELightUnits::Candelas);
	Light->SetAttenuationRadius(700.0f);
	Light->SetCastShadows(false);
}

ARdtProtoWindow::ARdtProtoWindow()
{
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Kamera"));
	RootComponent = Camera;
	Camera->bUsePawnControlRotation = true;
	Camera->SetFieldOfView(80.0f);
	RdtProto::SetNight(Camera);
}

void ARdtProtoHUD::DrawHUD()
{
	Super::DrawHUD();
	const ARdtProtoMode* Mode = GetWorld()->GetAuthGameMode<ARdtProtoMode>();
	const ULocalPlayer* Person = PlayerOwner ? PlayerOwner->GetLocalPlayer() : nullptr;
	UFont* Letters = GEngine->GetLargeFont();
	if (!Mode || !Person || !Letters)
	{
		return;
	}
	const int32 Player = GetGameInstance()->GetLocalPlayers().IndexOfByKey(Person);
	const float Unit = Canvas->SizeY / 1080.0f;
	const auto Say = [&](const FString& Text, float Y, float Size, const FLinearColor& Color)
	{
		float Wide = 0.0f, High = 0.0f;
		GetTextSize(Text, Wide, High, Letters, Size * Unit);
		DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.55f), (Canvas->SizeX - Wide) * 0.5f - 14.0f * Unit, Y * Unit - 6.0f * Unit, Wide + 28.0f * Unit, High + 12.0f * Unit);
		DrawText(Text, Color, (Canvas->SizeX - Wide) * 0.5f, Y * Unit, Letters, Size * Unit);
	};
	if (Mode->IsAsking(Player))
	{
		Say(Mode->GetQuestion(Player), 70.0f, 1.5f, FLinearColor(1.0f, 0.86f, 0.5f));
		const float X = Canvas->SizeX * 0.5f, Y = Canvas->SizeY * 0.5f, Reach = 16.0f * Unit;
		DrawLine(X - Reach, Y, X + Reach, Y, FLinearColor::White, 2.0f);
		DrawLine(X, Y - Reach, X, Y + Reach, FLinearColor::White, 2.0f);
	}
	if (!Mode->GetNews(Player).IsEmpty())
	{
		Say(Mode->GetNews(Player), 130.0f, 1.2f, FLinearColor::White);
	}
	Say(Player == 0 ? TEXT("Damar   Panah jalan   Mouse lihat   Enter lompat   P tunjuk") : TEXT("Kirana di jendela   A D W S menoleh   E tunjuk"), 1030.0f, 0.95f, FLinearColor(0.8f, 0.8f, 0.8f));
}

ARdtProtoMode::ARdtProtoMode()
{
	PrimaryActorTick.bCanEverTick = true;
	DefaultPawnClass = nullptr;
	HUDClass = ARdtProtoHUD::StaticClass();
}

UStaticMeshComponent* ARdtProtoMode::Block(const FVector& Center, const FVector& Size, const FRotator& Turn, const FLinearColor& Color, bool bSolid)
{
	UStaticMeshComponent* Made = NewObject<UStaticMeshComponent>(Bricks);
	Made->SetStaticMesh(RdtProto::Shape(TEXT("Cube")));
	Made->SetMaterial(0, RdtProto::Paint(Made, Color));
	Made->SetupAttachment(Bricks->GetRootComponent());
	Made->SetWorldTransform(FTransform(Turn, Center, Size / 100.0));
	Made->SetCollisionProfileName(bSolid ? TEXT("BlockAll") : TEXT("NoCollision"));
	Made->RegisterComponent();
	return Made;
}

UStaticMeshComponent* ARdtProtoMode::Glow(const FVector& Center, double Size, const TCHAR* Material)
{
	UStaticMeshComponent* Made = Block(Center, FVector(Size), FRotator::ZeroRotator, FLinearColor::White, false);
	Made->SetStaticMesh(RdtProto::Shape(TEXT("Sphere")));
	Made->SetMaterial(0, RdtAsset::Material(Material));
	Made->SetCastShadow(false);
	return Made;
}

UPointLightComponent* ARdtProtoMode::Lamp(const FVector& Center, const FLinearColor& Color, float Strength, float Reach, bool bShadows)
{
	UPointLightComponent* Made = NewObject<UPointLightComponent>(Bricks);
	Made->SetupAttachment(Bricks->GetRootComponent());
	Made->SetWorldLocation(Center);
	Made->SetIntensityUnits(ELightUnits::Candelas);
	Made->SetIntensity(Strength);
	Made->SetLightColor(Color);
	Made->SetAttenuationRadius(Reach);
	Made->SetCastShadows(bShadows);
	Made->RegisterComponent();
	return Made;
}

void ARdtProtoMode::Ramp(const FVector& From, const FVector& To, double Wide, const FLinearColor& Color)
{
	const FVector Way = To - From;
	Block((From + To) * 0.5 - FVector(0.0, 0.0, 20.0), FVector(Way.Size() + 50.0, Wide, 40.0), Way.Rotation(), Color);
}

void ARdtProtoMode::BuildSky()
{
	ADirectionalLight* Moon = GetWorld()->SpawnActor<ADirectionalLight>(FVector::ZeroVector, FRotator(-34.0, 128.0, 0.0));
	UDirectionalLightComponent* Light = Cast<UDirectionalLightComponent>(Moon->GetLightComponent());
	Light->SetMobility(EComponentMobility::Movable);
	Light->SetIntensity(4.0f);
	Light->SetLightColor(FLinearColor(0.55f, 0.68f, 1.0f));
	Light->SetAtmosphereSunLight(true);
	Light->DynamicShadowDistanceMovableLight = 16000.0f;
	Light->MarkRenderStateDirty();
	GetWorld()->SpawnActor<ASkyAtmosphere>(FVector::ZeroVector, FRotator::ZeroRotator);
	ASkyLight* Sky = GetWorld()->SpawnActor<ASkyLight>(FVector(0.0, 0.0, 6000.0), FRotator::ZeroRotator);
	USkyLightComponent* Glowing = Sky->GetLightComponent();
	Glowing->SetMobility(EComponentMobility::Movable);
	Glowing->bRealTimeCapture = true;
	Glowing->SetIntensity(3.0f);
	Glowing->MarkRenderStateDirty();
	AExponentialHeightFog* Mist = GetWorld()->SpawnActor<AExponentialHeightFog>(FVector(0.0, 0.0, 0.0), FRotator::ZeroRotator);
	UExponentialHeightFogComponent* Fog = Mist->GetComponent();
	Fog->SetFogDensity(0.012f);
	Fog->SetFogHeightFalloff(0.06f);
	Fog->SetFogInscatteringColor(FLinearColor(0.010f, 0.017f, 0.032f));
	Fog->SetStartDistance(2500.0f);
}

void ARdtProtoMode::BuildCape()
{
	using namespace RdtProto;
	// Tanjung: dataran halaman, lalu teras tebing yang turun ke selatan. Tiap teras sedikit di bawah jalurnya, jadi yang terpeleset mendarat, bukan hilang.
	Block(FVector(0.0, -1500.0, 2200.0), FVector(4400.0, 6800.0, 4600.0), FRotator::ZeroRotator, Grass);
	const double Bands[][3] = {{1800.0, 4000.0, 3750.0}, {4000.0, 5500.0, 2850.0}, {5500.0, 7100.0, 1800.0}, {7100.0, 8800.0, 950.0}, {8800.0, 10000.0, 350.0}};
	for (const auto& Band : Bands)
	{
		Block(FVector(300.0, (Band[0] + Band[1]) * 0.5, Band[2] * 0.5), FVector(5000.0, Band[1] - Band[0] + 40.0, Band[2]), FRotator::ZeroRotator, Rock);
	}
	Block(FVector(0.0, 13500.0, -100.0), FVector(8000.0, 8000.0, 200.0), FRotator::ZeroRotator, Grass);
	// Petak kosong bekas rumah, pagar, dan satu lampu halaman yang tertinggal.
	Block(FVector(0.0, -600.0, 4504.0), FVector(1050.0, 620.0, 8.0), FRotator::ZeroRotator, Dirt);
	for (const double X : {-620.0, 620.0})
	{
		Block(FVector(X, -600.0, 4545.0), FVector(16.0, 900.0, 90.0), FRotator::ZeroRotator, Wall);
	}
	Block(HomeLamp - FVector(0.0, 0.0, 390.0), FVector(16.0, 16.0, 760.0), FRotator::ZeroRotator, Wood);
	HomeLamps.Add(Glow(HomeLamp, 90.0, TEXT("MI_Lampu")));
	HomeLamps.Add(Lamp(HomeLamp - FVector(0.0, 0.0, 60.0), FLinearColor(1.0f, 0.70f, 0.36f), 160.0f, 3600.0f, true));
}

void ARdtProtoMode::BuildPath()
{
	using namespace RdtProto;
	for (int32 Index = 1; Index + 1 < Points; ++Index)
	{
		const FVector From = Path[Index], To = Path[Index + 1];
		switch (Index)
		{
		case 3:
			// Papan yang putus di tengah: satu lompatan.
			Ramp(From, FMath::Lerp(From, To, 0.44), 240.0, Wood);
			Ramp(FMath::Lerp(From, To, 0.56), To, 240.0, Wood);
			break;
		case 4:
		case 5:
			// Talang: sempit, dan airnya di sebelahnya.
			Ramp(From, To, 130.0, Wood);
			Ramp(From + FVector(0.0, 0.0, 18.0), To + FVector(0.0, 0.0, 18.0), 14.0, Rock);
			break;
		case 7:
			// Akar tebing: pijakan pendek yang turun satu-satu. Celahnya sekitar 170 cm, 60 persen dari lompatan yang jatuh setinggi itu.
			for (int32 Step = 0; Step < 6; ++Step)
			{
				Block(FMath::Lerp(From, To, (Step + 0.5) / 6.0) - FVector(0.0, 0.0, 20.0), FVector(155.0, 230.0, 40.0), FRotator(0.0, (To - From).Rotation().Yaw + 9.0 * FMath::Sin(Step * 2.3), 0.0), Wood);
			}
			break;
		default:
			Ramp(From, To, 330.0, Dirt);
			break;
		}
		// Tatakan di tiap belokan, supaya sudutnya tidak berlubang.
		Block(To - FVector(0.0, 0.0, 22.0), FVector(360.0, 360.0, 40.0), FRotator::ZeroRotator, Dirt);
	}
	// Kincir di Tempuran, dengan satu lampu badai putih di tiangnya.
	const FVector Hub(-1500.0, 12700.0, 330.0);
	for (int32 Spoke = 0; Spoke < 8; ++Spoke)
	{
		const FRotator Turn(Spoke * 45.0, 0.0, 0.0);
		Block(Hub + Turn.RotateVector(FVector(190.0, 0.0, 0.0)), FVector(380.0, 40.0, 22.0), Turn, Wood);
		Block(Hub + Turn.RotateVector(FVector(370.0, 0.0, 0.0)), FVector(24.0, 130.0, 150.0), Turn, Wood);
	}
	Block(FVector(-900.0, 12700.0, 350.0), FVector(18.0, 18.0, 700.0), FRotator::ZeroRotator, Wood);
	Glow(FVector(-900.0, 12700.0, 715.0), 46.0, TEXT("MI_Putih"));
	Lamp(FVector(-900.0, 12700.0, 690.0), FLinearColor(0.86f, 0.93f, 1.0f), 70.0f, 2600.0f, true);
}

void ARdtProtoMode::BuildFar()
{
	using namespace RdtProto;
	// Dua kali, tebing buntu di utara, dan lereng seberang yang naik bertingkat sampai pohon.
	Block(FVector(6500.0, 6000.0, -260.0), FVector(5400.0, 60000.0, 40.0), FRotator::ZeroRotator, River, false);
	Block(FVector(-5200.0, 2000.0, -200.0), FVector(3600.0, 26000.0, 40.0), FRotator::ZeroRotator, River, false);
	Block(FVector(0.0, -11500.0, 4200.0), FVector(70000.0, 9000.0, 9400.0), FRotator::ZeroRotator, Rock);
	const double East[][3] = {{9200.0, 12500.0, 1500.0}, {12500.0, 16500.0, 4000.0}, {16500.0, 20000.0, 7600.0}, {20000.0, 34000.0, 12000.0}};
	for (const auto& Step : East)
	{
		Block(FVector((Step[0] + Step[1]) * 0.5, 9000.0, Step[2] * 0.5 - 200.0), FVector(Step[1] - Step[0] + 60.0, 44000.0, Step[2] + 400.0), FRotator::ZeroRotator, Grass);
	}
	const double West[][3] = {{-7000.0, 9500.0, 1200.0}, {-9500.0, 9500.0, 2200.0}, {-12000.0, 9500.0, 3200.0}, {-16500.0, -500.0, 4000.0}};
	for (const auto& Step : West)
	{
		const bool bTown = Step[2] > 3500.0;
		Block(FVector(Step[0] - (bTown ? 0.0 : 1250.0), Step[1], Step[2] * 0.5), FVector(bTown ? 12000.0 : 2560.0, bTown ? 15000.0 : 7000.0, Step[2]), FRotator::ZeroRotator, bTown ? Grass : Dirt);
	}
	// Kampung atas: rumah berjendela kuning, dan pos ronda berbohlam merah.
	for (int32 Index = 0; Index < 7; ++Index)
	{
		const FVector Spot(-11600.0 - 1050.0 * (Index % 3), -5200.0 + 1450.0 * Index, 4000.0);
		Block(Spot + FVector(0.0, 0.0, 190.0), FVector(620.0, 760.0, 380.0), FRotator::ZeroRotator, Wall);
		Block(Spot + FVector(0.0, 0.0, 430.0), FVector(800.0, 940.0, 110.0), FRotator::ZeroRotator, Roof);
		if (Index % 2 == 0)
		{
			Block(Spot + FVector(312.0, 120.0, 200.0), FVector(8.0, 120.0, 120.0), FRotator::ZeroRotator, FLinearColor::White, false)->SetMaterial(0, RdtAsset::Material(TEXT("MI_Lampu")));
		}
	}
	Glow(FVector(-10700.0, 4700.0, 4560.0), 70.0, TEXT("MI_Nyala_Merah"));
	Lamp(FVector(-10700.0, 4700.0, 4540.0), FLinearColor(1.0f, 0.10f, 0.05f), 60.0f, 1500.0f);
	// Balai: terpal, deretan bohlam kuning, dan kedip proyektor.
	Block(FVector(-12000.0, 27000.0, 500.0), FVector(16000.0, 12000.0, 1000.0), FRotator::ZeroRotator, Grass);
	Block(FVector(-9500.0, 23500.0, 1450.0), FVector(1900.0, 1500.0, 30.0), FRotator(0.0, 0.0, 7.0), Tarp);
	for (int32 Bulb = 0; Bulb < 9; ++Bulb)
	{
		Glow(FVector(-10500.0 + 260.0 * Bulb, 22000.0, 1500.0 - 60.0 * FMath::Sin(Bulb * UE_DOUBLE_PI / 8.0)), 44.0, TEXT("MI_Nyala_Kuning"));
	}
	Lamp(FVector(-9500.0, 22300.0, 1380.0), FLinearColor(1.0f, 0.74f, 0.30f), 300.0f, 4200.0f);
	Projector = Lamp(FVector(-8300.0, 22600.0, 1500.0), FLinearColor(0.62f, 0.78f, 1.0f), 300.0f, 3200.0f);

	// Pohon baikan: batangnya condong ke jurang, mahkotanya bertumpuk, dan tujuh lampionnya semua di dahan kanan.
	Block(Tree + FVector(-160.0, 0.0, 900.0), FVector(300.0, 300.0, 1900.0), FRotator(8.0, 0.0, 0.0), Wood);
	Block(Tree + FVector(-450.0, 700.0, 1750.0), FVector(150.0, 1700.0, 150.0), FRotator(0.0, 0.0, -14.0), Wood);
	for (const FVector& Bunch : {FVector(-350.0, 0.0, 2500.0), FVector(-600.0, 800.0, 2250.0), FVector(-250.0, -800.0, 2300.0), FVector(300.0, 200.0, 2350.0), FVector(-380.0, 100.0, 3050.0)})
	{
		Block(Tree + Bunch, FVector(1250.0, 1350.0, 950.0), FRotator(8.0, Bunch.Y * 0.05, 6.0), Leaf, false);
	}
	for (int32 Index = 0; Index < 7; ++Index)
	{
		const FVector Spot = Tree + FVector(-900.0 - 60.0 * (Index % 2), 150.0 + 215.0 * Index, 1560.0 - 130.0 * (Index % 3));
		Glow(Spot, 150.0, TEXT("MI_Lampion_Nyala"));
	}
	Lamp(Tree + FVector(-1100.0, 800.0, 1500.0), FLinearColor(1.0f, 0.42f, 0.10f), 900.0f, 4500.0f);
	Lamp(Tree + FVector(-500.0, 300.0, 1700.0), FLinearColor(1.0f, 0.42f, 0.10f), 500.0f, 3500.0f);
	// Kabel keranjang dari pohon ke tanjung.
	const FVector From = Home + FVector(1500.0, 200.0, 600.0), To = Tree + FVector(-300.0, 0.0, 700.0);
	Block((From + To) * 0.5, FVector((To - From).Size(), 7.0, 7.0), (To - From).Rotation(), Wood, false);
	// Angkot di jalan atas: dua lampu depan.
	for (int32 Side = 0; Side < 2; ++Side)
	{
		CarGlows.Add(Glow(FVector::ZeroVector, 62.0, TEXT("MI_Putih")));
		CarLamps.Add(Lamp(FVector::ZeroVector, FLinearColor(1.0f, 0.93f, 0.74f), 260.0f, 3000.0f));
	}
}

void ARdtProtoMode::StartPlay()
{
	using namespace RdtProto;
	bAuto = FParse::Param(FCommandLine::Get(), TEXT("RdtDunia"));
	bHomeLamp = !FParse::Param(FCommandLine::Get(), TEXT("RdtGelap"));
	Bricks = GetWorld()->SpawnActor<AActor>();
	Bricks->SetRootComponent(NewObject<USceneComponent>(Bricks, TEXT("Akar")));
	Bricks->GetRootComponent()->RegisterComponent();
	BuildSky();
	BuildCape();
	BuildPath();
	BuildFar();
	for (const TObjectPtr<USceneComponent>& Part : HomeLamps)
	{
		Part->SetVisibility(bHomeLamp);
	}
	Super::StartPlay();

	FActorSpawnParameters Always;
	Always.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Walker = GetWorld()->SpawnActor<ARdtProtoWalker>(Path[0] + FVector(0.0, 0.0, BodyHalf + 4.0), FRotator(0.0, 90.0, 0.0), Always);
	Window = GetWorld()->SpawnActor<ARdtProtoWindow>(Path[0], FRotator::ZeroRotator, Always);
	const TPair<const TCHAR*, FLinearColor> Coats[] = {{TEXT("Badan"), FLinearColor(0.10f, 0.22f, 0.42f)}, {TEXT("Kepala"), FLinearColor(0.42f, 0.24f, 0.14f)}, {TEXT("Rumah"), Wall}, {TEXT("Atap"), Roof}};
	for (UStaticMeshComponent* Part : TInlineComponentArray<UStaticMeshComponent*>(Walker))
	{
		Part->SetMaterial(0, RdtAsset::Material(TEXT("MI_Lampu")));
		for (const TPair<const TCHAR*, FLinearColor>& Coat : Coats)
		{
			if (Part->GetName() == Coat.Key)
			{
				Part->SetMaterial(0, Paint(Part, Coat.Value));
			}
		}
	}
	UGameplayStatics::CreatePlayer(this, -1, true);
	const TArray<ULocalPlayer*>& Players = GetGameInstance()->GetLocalPlayers();
	for (int32 Index = 0; Index < Players.Num() && Index < 2; ++Index)
	{
		if (APlayerController* Person = Players[Index]->GetPlayerController(GetWorld()))
		{
			Person->Possess(Index ? static_cast<APawn*>(Window) : static_cast<APawn*>(Walker));
			Person->SetControlRotation(Look);
			Person->SetInputMode(FInputModeGameOnly());
			if (Index)
			{
				// Kirana melihat keluar jendela, jadi rumah dan kepala Damar tidak menutupi matanya.
				for (UPrimitiveComponent* Part : TInlineComponentArray<UPrimitiveComponent*>(Walker))
				{
					Person->HiddenPrimitiveComponents.Add(Part);
				}
			}
		}
	}
	// Di halaman rumahnya kosong dan jelas, jadi yang ditanya di sana cuma pohon.
	Questions = {{0, true}, {1, true}, {1, false}, {2, false}, {2, true}};
	Before = Walker->GetActorLocation();
}

FVector ARdtProtoMode::GetEye(int32 Player) const
{
	return Player ? Window->GetActorLocation() : Walker->Camera->GetComponentLocation();
}

double ARdtProtoMode::Sees(int32 Player, bool bTree) const
{
	using namespace RdtProto;
	TArray<FVector> Dots;
	if (bTree)
	{
		for (int32 Index = 0; Index < 7; ++Index)
		{
			Dots.Add(Tree + FVector(-1080.0, 150.0 + 215.0 * Index, 1500.0));
		}
	}
	else
	{
		// Hanya bolanya. Petak rumahnya sendiri rata dengan tanah, jadi dari bawah tebing memang tidak pernah terlihat.
		for (const double Side : {-40.0, 0.0, 40.0})
		{
			Dots.Add(HomeLamp + FVector(Side, 70.0, 0.0));
		}
	}
	FCollisionQueryParams Query;
	Query.AddIgnoredActor(Walker);
	int32 Clear = 0;
	for (const FVector& Dot : Dots)
	{
		Clear += GetWorld()->LineTraceTestByChannel(GetEye(Player), Dot, ECC_Visibility, Query) ? 0 : 1;
	}
	return double(Clear) / Dots.Num();
}

FString ARdtProtoMode::GetQuestion(int32 Player) const
{
	if (!Questions.IsValidIndex(Asked))
	{
		return FString();
	}
	return FString::Printf(TEXT("%s di sebelah mana? Arahkan tanda tambahnya, lalu tekan %s"), Questions[Asked].bTree ? TEXT("Pohon baikan") : TEXT("Rumah Nenek"), Player ? TEXT("E") : TEXT("P"));
}

void ARdtProtoMode::Point(int32 Player)
{
	using namespace RdtProto;
	const TArray<ULocalPlayer*>& Players = GetGameInstance()->GetLocalPlayers();
	if (!Questions.IsValidIndex(Asked) || bAnswered[Player] || !Players.IsValidIndex(Player))
	{
		return;
	}
	const FQuestion& Question = Questions[Asked];
	const FVector Goal = Question.bTree ? Tree + FVector(-400.0, 300.0, 2000.0) : Home + FVector(0.0, -300.0, 200.0);
	const FRotator Facing = Players[Player]->GetPlayerController(GetWorld())->GetControlRotation();
	const double Miss = FMath::Abs(FRotator::NormalizeAxis((Goal - GetEye(Player)).Rotation().Yaw - Facing.Yaw));
	++Tries[Player];
	const bool bGood = Miss <= Good;
	UE_LOG(LogRdt, Display, TEXT("RDT_TUNJUK|%s|%s|%s|meleset %.0f derajat|percobaan %d|%.1f detik|terlihat %.0f persen"), Player ? TEXT("Kirana") : TEXT("Damar"), PlaceNames[Question.Place],
		Question.bTree ? TEXT("pohon") : TEXT("rumah"), Miss, Tries[Player], Time - AskTime, Sees(Player, Question.bTree) * 100.0);
	if (bGood || Tries[Player] >= 2)
	{
		++Total;
		Right += bGood ? 1 : 0;
		First += bGood && Tries[Player] == 1 ? 1 : 0;
		bAnswered[Player] = true;
		News[Player] = bGood ? FString::Printf(TEXT("Benar. Melesetnya %.0f derajat."), Miss) : FString::Printf(TEXT("Bukan. Melesetnya %.0f derajat. Lanjut saja."), Miss);
	}
	else
	{
		News[Player] = TEXT("Bukan ke situ. Coba sekali lagi.");
	}
	NewsTime = Time;
	if (bAnswered[0] && bAnswered[1])
	{
		++Asked;
		bAnswered[0] = bAnswered[1] = false;
		Tries[0] = Tries[1] = 0;
		AskTime = 0.0;
	}
}

void ARdtProtoMode::Ask()
{
	using namespace RdtProto;
	// Pertanyaannya baru muncul di tempatnya. Sebelum itu kedua pemain hanya berjalan.
	if (!Questions.IsValidIndex(Asked))
	{
		if (!bOver && FVector::Dist2D(Walker->GetActorLocation(), Path[Points - 1]) < 500.0)
		{
			Finish();
		}
		return;
	}
	if (AskTime <= 0.0 && Reached >= Places[Questions[Asked].Place])
	{
		AskTime = Time;
	}
}

void ARdtProtoMode::ReadPlayers(float DeltaTime)
{
	const TArray<ULocalPlayer*>& Players = GetGameInstance()->GetLocalPlayers();
	APlayerController* Keyboard = Players.Num() ? Players[0]->GetPlayerController(GetWorld()) : nullptr;
	APlayerController* Second = Players.Num() > 1 ? Players[1]->GetPlayerController(GetWorld()) : nullptr;
	if (!Keyboard || !Second)
	{
		return;
	}
	const auto Pair = [Keyboard](const FKey& Less, const FKey& More) { return (Keyboard->IsInputKeyDown(More) ? 1.0 : 0.0) - (Keyboard->IsInputKeyDown(Less) ? 1.0 : 0.0); };
	const auto Stick = [](const APlayerController* Person, const FKey& Axis)
	{
		const double Value = Person->GetInputAnalogKeyState(Axis);
		return FMath::Abs(Value) > 0.18 ? Value : 0.0;
	};
	float MouseX = 0.0f, MouseY = 0.0f;
	Keyboard->GetInputMouseDelta(MouseX, MouseY);
	FRotator His = Keyboard->GetControlRotation();
	His.Yaw += MouseX * 1.6 + Stick(Keyboard, EKeys::Gamepad_RightX) * 130.0 * DeltaTime;
	His.Pitch = FMath::Clamp(FRotator::NormalizeAxis(His.Pitch) + MouseY * 1.6 + Stick(Keyboard, EKeys::Gamepad_RightY) * 100.0 * DeltaTime, -65.0, 50.0);
	Keyboard->SetControlRotation(His);
	const FVector Move = FRotator(0.0, His.Yaw, 0.0).RotateVector(FVector(Pair(EKeys::Down, EKeys::Up) + Stick(Keyboard, EKeys::Gamepad_LeftY), Pair(EKeys::Left, EKeys::Right) + Stick(Keyboard, EKeys::Gamepad_LeftX), 0.0));
	Walker->AddMovementInput(Move.GetClampedToMaxSize(1.0));
	if (Keyboard->WasInputKeyJustPressed(EKeys::Enter) || Keyboard->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Bottom))
	{
		Walker->Jump();
	}
	FRotator Hers = Second->GetControlRotation();
	Hers.Yaw += (Pair(EKeys::A, EKeys::D) + Stick(Second, EKeys::Gamepad_RightX) + Stick(Second, EKeys::Gamepad_LeftX)) * 95.0 * DeltaTime;
	Hers.Pitch = FMath::Clamp(FRotator::NormalizeAxis(Hers.Pitch) + (Pair(EKeys::S, EKeys::W) + Stick(Second, EKeys::Gamepad_RightY)) * 70.0 * DeltaTime, -40.0, 45.0);
	Second->SetControlRotation(Hers);
	if (AskTime > 0.0)
	{
		if (Keyboard->WasInputKeyJustPressed(EKeys::P) || Keyboard->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Top))
		{
			Point(0);
		}
		if (Keyboard->WasInputKeyJustPressed(EKeys::E) || Second->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Top))
		{
			Point(1);
		}
	}
	if (Keyboard->WasInputKeyJustPressed(EKeys::L))
	{
		// Membandingkan: lampu halaman yang tertinggal menyala atau tidak.
		bHomeLamp = !bHomeLamp;
		for (const TObjectPtr<USceneComponent>& Part : HomeLamps)
		{
			Part->SetVisibility(bHomeLamp);
		}
	}
	if (Keyboard->WasInputKeyJustPressed(EKeys::Escape))
	{
		Finish();
		FPlatformMisc::RequestExit(false);
	}
}

void ARdtProtoMode::MoveLamps(float DeltaTime)
{
	// Angkot bolak-balik di jalan atas, sekali jalan 45 detik.
	const FVector Road[] = {{12300.0, 25000.0, 4300.0}, {13500.0, 14000.0, 4300.0}, {15800.0, 6500.0, 4500.0}, {16700.0, 1500.0, 7900.0}};
	const double Lap = FMath::Fmod(Time / 45.0, 2.0), Along = (Lap < 1.0 ? Lap : 2.0 - Lap) * 3.0;
	const int32 Leg = FMath::Min(2, FMath::FloorToInt32(Along));
	const FVector Way = (Road[Leg + 1] - Road[Leg]).GetSafeNormal() * (Lap < 1.0 ? 1.0 : -1.0), Spot = FMath::Lerp(Road[Leg], Road[Leg + 1], Along - Leg) + FVector(0.0, 0.0, 90.0);
	for (int32 Side = 0; Side < CarGlows.Num(); ++Side)
	{
		const FVector Where = Spot + Way * 200.0 + (Way ^ FVector::UpVector).GetSafeNormal() * (Side ? 75.0 : -75.0);
		CarGlows[Side]->SetWorldLocation(Where);
		CarLamps[Side]->SetWorldLocation(Where + Way * 120.0);
	}
	Projector->SetIntensity(300.0f * float(0.45 + 0.55 * FMath::Abs(FMath::Sin(Time * 7.0) * FMath::Sin(Time * 11.3 + 1.0))));
}

void ARdtProtoMode::KeepOnPath(float DeltaTime)
{
	using namespace RdtProto;
	const FVector Feet = Walker->GetActorLocation() - FVector(0.0, 0.0, BodyHalf);
	while (Reached + 1 < Points && FVector::Dist2D(Feet, Path[Reached + 1]) < 150.0 && FMath::Abs(Feet.Z - Path[Reached + 1].Z) < 200.0)
	{
		++Reached;
		UE_LOG(LogRdt, Display, TEXT("RDT_LANGKAH|dunia|titik %d di detik %.1f, tinggi %.0f m, sudah berjalan %.0f m|pohon terlihat %.0f persen, rumah %.0f persen"), Reached, Time, Feet.Z / 100.0, Travelled / 100.0, Sees(1, true) * 100.0, Sees(1, false) * 100.0);
	}
	// Terpeleset ke teras di bawah jalurnya: kembali ke belokan terakhir, seperti di permainan.
	const double Floor = FMath::Min(Path[Reached].Z, Path[FMath::Min(Reached + 1, Points - 1)].Z);
	OffPath = Feet.Z < Floor - 130.0 ? OffPath + DeltaTime : 0.0;
	if (OffPath > 1.0)
	{
		OffPath = 0.0;
		UE_LOG(LogRdt, Display, TEXT("RDT_JATUH|dunia|dari titik %d, kaki %s"), Reached, *Feet.ToCompactString());
		Walker->GetCharacterMovement()->StopMovementImmediately();
		Walker->SetActorLocation(Path[Reached] + FVector(0.0, 0.0, BodyHalf + 6.0), false, nullptr, ETeleportType::TeleportPhysics);
	}
	const FVector Now = Walker->GetActorLocation();
	const double Step = FVector::Dist(Now, Before);
	Travelled += Step < 100.0 ? Step : 0.0;
	Before = Now;
}

void ARdtProtoMode::Shoot(const FString& Name)
{
	if (!Shots.Contains(Name))
	{
		Shots.Add(Name);
		FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("UjiMiring/dunia_") + Name + TEXT(".png"), true, false);
	}
}

void ARdtProtoMode::Walk(float DeltaTime)
{
	using namespace RdtProto;
	const TArray<ULocalPlayer*>& Players = GetGameInstance()->GetLocalPlayers();
	APlayerController* His = Players[0]->GetPlayerController(GetWorld());
	APlayerController* Hers = Players.Num() > 1 ? Players[1]->GetPlayerController(GetWorld()) : nullptr;
	const FVector Feet = Walker->GetActorLocation() - FVector(0.0, 0.0, BodyHalf);
	const auto Turn = [DeltaTime](APlayerController* Person, const FRotator& Goal)
	{
		Person->SetControlRotation(FMath::RInterpConstantTo(Person->GetControlRotation().GetNormalized(), Goal.GetNormalized(), DeltaTime, 110.0f));
	};
	if (AskTime > 0.0 && Questions.IsValidIndex(Asked))
	{
		const FQuestion& Question = Questions[Asked];
		const FVector Goal = Question.bTree ? Tree + FVector(-400.0, 300.0, 2000.0) : Home + FVector(0.0, -300.0, 200.0);
		Turn(His, FRotator(FMath::Clamp((Goal - Walker->GetActorLocation()).Rotation().Pitch - 4.0, 4.0, 30.0), (Goal - GetEye(0)).Rotation().Yaw, 0.0));
		Turn(Hers, (Goal - GetEye(1)).Rotation());
		if (Time - AskTime > 3.4)
		{
			Shoot(FString::Printf(TEXT("%d_%s_%s"), Asked + 1, PlaceNames[Question.Place], Question.bTree ? TEXT("pohon") : TEXT("rumah")).Replace(TEXT(" "), TEXT("-")));
		}
		if (Time - AskTime > 4.2)
		{
			Point(0);
			Point(1);
		}
		return;
	}
	const int32 Next = FMath::Min(Reached + 1, Points - 1);
	// Berjalan di tengah jalurnya, bukan memotong sudut.
	const FVector Along = (Path[Next] - Path[Reached]) * FVector(1.0, 1.0, 0.0), From = (Feet - Path[Reached]) * FVector(1.0, 1.0, 0.0);
	const double Done = FMath::Clamp((From | Along.GetSafeNormal()) + 150.0, 0.0, Along.Size());
	const FVector Way = (Path[Reached] + Along.GetSafeNormal() * Done - Feet) * FVector(1.0, 1.0, 0.0);
	Turn(His, FRotator(-14.0, Way.Rotation().Yaw, 0.0));
	Turn(Hers, FRotator(2.0, Way.Rotation().Yaw - 35.0, 0.0));
	Walker->AddMovementInput(Way.GetSafeNormal());
	// Melompat kalau di depannya tidak ada pijakan.
	FHitResult Below;
	FCollisionQueryParams Query;
	Query.AddIgnoredActor(Walker);
	const FVector Ahead = Feet + Way.GetSafeNormal() * 42.0;
	if (Walker->GetCharacterMovement()->IsMovingOnGround() && !GetWorld()->LineTraceSingleByChannel(Below, Ahead + FVector(0.0, 0.0, 50.0), Ahead - FVector(0.0, 0.0, 90.0), ECC_Pawn, Query))
	{
		Walker->Jump();
	}
	else if (Walker->GetCharacterMovement()->IsMovingOnGround())
	{
		Walker->StopJumping();
	}
	ShotWait += DeltaTime;
	if (Reached >= 3 && ShotWait > 2.0)
	{
		Shoot(FString::Printf(TEXT("jalan_%d"), Reached));
		ShotWait = 0.0;
	}
}

void ARdtProtoMode::Finish()
{
	if (bOver)
	{
		return;
	}
	bOver = true;
	Frames.Sort();
	double Sum = 0.0;
	for (const float One : Frames)
	{
		Sum += One;
	}
	const double Mean = Frames.Num() / FMath::Max(Sum, 0.001), Low = Frames.Num() ? 1.0 / FMath::Max(Frames[FMath::FloorToInt32(Frames.Num() * 0.99)], 0.0001f) : 0.0;
	const bool bPassed = Total > 0 && Right == Total && Reached == RdtProto::Points - 1;
	UE_LOG(LogRdt, Display, TEXT("RDT_HASIL|dunia|%s|menunjuk benar %d dari %d, langsung benar %d, berjalan %.0f m dalam %.0f detik, lampu halaman %s|fps=%.0f fps_1persen=%.0f"), bPassed ? TEXT("LULUS") : TEXT("GAGAL"), Right, Total, First,
		Travelled / 100.0, Time, bHomeLamp ? TEXT("menyala") : TEXT("mati"), Mean, Low);
	for (FString& Line : News)
	{
		Line = FString::Printf(TEXT("Selesai. Menunjuk benar %d dari %d. Terima kasih! Esc untuk keluar."), Right, Total);
	}
}

void ARdtProtoMode::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (!Walker || !Window)
	{
		return;
	}
	Time += DeltaTime;
	if (Time > 3.0 && !bOver)
	{
		Frames.Add(FApp::GetDeltaTime());
	}
	if (!bOver && NewsTime > 0.0 && Time - NewsTime > 4.0)
	{
		News[0].Empty();
		News[1].Empty();
		NewsTime = 0.0;
	}
	Window->SetActorLocation(Walker->Window->GetComponentLocation());
	MoveLamps(DeltaTime);
	KeepOnPath(DeltaTime);
	Ask();
	if (bAuto)
	{
		Walk(DeltaTime);
		OverTime += bOver ? DeltaTime : 0.0;
		if (OverTime > 1.5 || Time > 200.0)
		{
			Finish();
			FPlatformMisc::RequestExitWithStatus(false, 0);
		}
	}
	else
	{
		ReadPlayers(DeltaTime);
	}
}
