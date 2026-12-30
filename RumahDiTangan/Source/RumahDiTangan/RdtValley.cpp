#include "RdtValley.h"
#include "RdtCelah.h"
#include "RdtLantaiRules.h"
#include "RdtStairsRules.h"
#include "RdtMath.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "HouseCarried.h"
#include "HouseStateSubsystem.h"
#include "RdtCharacters.h"
#include "RdtGameMode.h"
#include "RdtJago.h"
#include "RdtStory.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "RdtBody.h"
#include "RdtPuffs.h"
#include "RdtSound.h"

namespace
{
	/** Terang di tanah, sama di sepanjang sinarnya: rumput yang kebetulan dekat lampu tidak ikut menyala. */
	constexpr double Glare = 7.0;
	/** Jari-jari cahaya di tanah, cm. */
	constexpr double SpotWide = 125.0;
	constexpr double PebbleSpeed = 2600.0;
	/** Bidikan dibantu kalau melesetnya kurang dari ini, derajat. */
	constexpr double AimHelp = 6.0;
	const FVector VaneLocal(180.0, 0.0, 566.0);
	/** Palang tempat Pak Jago hinggap, dari kaki tiangnya. */
	constexpr double VanePerch = 49.4;
	/** Pintunya kembar dengan pintu kebun di seberang halaman. */
	const FVector GateSpot(1355.0, -760.0, 0.0);
}

bool ARdtValley::IsPeeking() const
{
	return HerJago && HisJago && !HerJago->IsHidden() && !HerJago->IsHome() && HerJago->IsBeside();
}

bool ARdtValley::IsBesideDamar() const
{
	return HisJago && HisJago->IsBeside();
}

ARdtValley* ARdtValley::Find(const UWorld* World)
{
	for (ARdtValley* Found : TActorRange<ARdtValley>(World))
	{
		return Found;
	}
	return nullptr;
}

void ARdtValley::MoveJago(const UHouseStateSubsystem& House, const TOptional<FTransform>& Nest, double Dt)
{
	const ARdtGameMode* Mode = GetWorld()->GetAuthGameMode<ARdtGameMode>();
	const FRdtStory* Story = Mode ? Mode->GetStory() : nullptr;
	const FRdtLine* Line = Story ? Story->GetLine() : nullptr;
	const bool bSmall = House.HouseSize < 0.2, bScene = Mode && Mode->GetScene();
	ARdtJago::FWish Wish;
	Wish.bTalks = Story && Story->IsJagoTalking();
	Wish.bOpen = Story ? Story->GetLips() : TOptional<bool>();
	Wish.Mood = !Line || !Line->bJago ? TEXT(' ') : Line->Mood == ERdtMood::Angry ? TEXT('!') : Line->Mood == ERdtMood::Surprised ? TEXT('?') : Line->Mood == ERdtMood::Happy ? TEXT('+') : TEXT(' ');
	auto Watch = [&Wish](const ARdtCharacter* Person)
	{
		Wish.Person = Person;
		const APlayerController* Player = Person ? Cast<APlayerController>(Person->GetController()) : nullptr;
		if (Player && Player->PlayerCameraManager)
		{
			Wish.Eye = Player->PlayerCameraManager->GetCameraLocation();
			Wish.View = Player->PlayerCameraManager->GetCameraRotation();
		}
		return Player != nullptr;
	};
	if (const ADamarCharacter* Damar = House.Damar.Get(); HisJago && Watch(Damar))
	{
		Wish.Nest = Nest;
		Wish.bRoofless = House.IsOpened();
		Wish.bFree = bSmall && !bScene && !House.Balloon.bFlying && !Damar->IsAiming() && !Damar->IsHanging() && Damar->GetOut() == EOut::None;
		HisJago->Move(Wish, Dt);
	}
	if (const AKiranaCharacter* Kirana = House.Kirana.Get(); HerJago && Watch(Kirana))
	{
		const FVector Origin = House.bTiny ? UHouseStateSubsystem::GiantOrigin : House.bAttic ? UHouseStateSubsystem::AtticOrigin : House.bCellar ? UHouseStateSubsystem::CellarOrigin : House.bStairs ? UHouseStateSubsystem::StairsOrigin : House.bUpper ? UHouseStateSubsystem::UpperOrigin : UHouseStateSubsystem::InteriorOrigin;
		const FVector Local = Kirana->GetActorLocation() - Origin;
		Wish.Nest.Reset();
		Wish.bRoofless = false;
		Wish.bFree = bSmall && !bScene && !House.Mend.bScope && Kirana->GetOut() == EOut::None;
		Wish.Ceiling = (House.bAttic ? 470.0 : House.bCellar ? 620.0 : House.bStairs ? RdtStairs::High : 318.0) - (Local.Z - 96.0);
		if (House.bTiny)
		{
			if (HerJago->IsHidden())
			{
				// Jendela terdekat di depan pandangannya, selain yang dipakai Oyen.
				const double Ahead = (Local + FRotator(0.0, Wish.View.Yaw, 0.0).RotateVector(FVector(900.0, 0.0, 0.0))).X / RdtGiant::Scale;
				const int32 Taken = House.Beat == EStoryBeat::Bos ? House.Memories.Oyen.Window : -1;
				GiantWindow = Taken == 0 ? 1 : 0;
				for (int32 Index = 0; Index < 4; ++Index)
				{
					GiantWindow = Taken != Index && FMath::Abs(RdtGiant::WindowX[Index] - Ahead) < FMath::Abs(RdtGiant::WindowX[GiantWindow] - Ahead) ? Index : GiantWindow;
				}
			}
			// Tinggi matanya pas di tengah jendela, paruhnya hampir menyentuh kaca.
			constexpr double Big = 1.45;
			Wish.Window = FTransform(FRotator(0.0, 90.0, 0.0), Origin + FVector(RdtGiant::WindowX[GiantWindow], RdtGiant::WindowY - 92.0, 172.0 - 88.0 * Big) * RdtGiant::Scale, FVector(RdtGiant::Scale * Big));
		}
		HerJago->Move(Wish, Dt);
	}
}

double ARdtValley::VaneSize(const UHouseStateSubsystem& House)
{
	// Rumahnya menyusut lebih banyak daripada ayamnya, supaya ia tetap terbaca dari kamera Damar.
	return FMath::GetMappedRangeValueClamped(FVector2D(UHouseStateSubsystem::HouseScale, 0.7), FVector2D(2.1, 1.15), double(House.HouseSize));
}

UStaticMeshComponent* ARdtValley::Add(const TCHAR* Mesh, bool bInside)
{
	UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(FName(FString::Printf(TEXT("Bagian%d"), Wanted.Num())));
	Part->SetupAttachment(RootComponent);
	Part->SetCollisionProfileName(TEXT("NoCollision"));
	if (bInside)
	{
		Part->SetAbsolute(true, true, true);
	}
	Wanted.Add({Part, Mesh});
	return Part;
}

ARdtValley::ARdtValley()
{
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	RootComponent->SetMobility(EComponentMobility::Movable);
	Slingshot = Add(TEXT("SM_Ketapel"));
	for (TObjectPtr<UStaticMeshComponent>& Band : Bands)
	{
		Band = Add(TEXT("SM_KaretKetapel"));
	}
	PouchPart = Add(TEXT("SM_KantongKetapel"));
	for (TObjectPtr<UStaticMeshComponent>& One : Handles)
	{
		One = Add(TEXT("SM_GagangLuncur"));
	}
	Pebble = Add(TEXT("SM_Kerikil"));
	Gate = Add(TEXT("SM_PintuKebun"));
	Mushroom = Add(TEXT("SM_JamurPantul"));
	Vane = Add(TEXT("SM_AyamAtap"));
	for (TObjectPtr<UStaticMeshComponent>& Blade : Blades)
	{
		Blade = Add(TEXT("SM_BilahKincir"));
	}
	Log = Add(TEXT("SM_BatangHanyut"));
	for (int32 Index = 0; Index < RdtMend::Buds; ++Index)
	{
		Shut[Index] = Add(TEXT("SM_Kuncup"));
		Open[Index] = Add(TEXT("SM_Teratai"));
		Pads[Index] = CreateDefaultSubobject<UBoxComponent>(FName(FString::Printf(TEXT("Alas%d"), Index)));
		Pads[Index]->SetupAttachment(RootComponent);
		Pads[Index]->SetBoxExtent(FVector(56.0, 56.0, 12.0));
		Pads[Index]->SetCollisionProfileName(TEXT("NoCollision"));
	}
	CradleShut = Add(TEXT("SM_Kuncup"));
	CradleOpen = Add(TEXT("SM_Teratai"));
	const FVector BarSpots[] = {FVector(2400.0, 0.0, 250.0), FVector(1355.0, 760.0, 250.0)};
	const FVector BarSizes[] = {FVector(12.0, 260.0, 250.0), FVector(170.0, 12.0, 250.0)};
	for (int32 Index = 0; Index < 2; ++Index)
	{
		Bars[Index] = CreateDefaultSubobject<UBoxComponent>(FName(FString::Printf(TEXT("Palang%d"), Index)));
		Bars[Index]->SetupAttachment(RootComponent);
		Bars[Index]->SetBoxExtent(BarSizes[Index]);
		Bars[Index]->SetRelativeLocation(BarSpots[Index]);
		Bars[Index]->SetCollisionProfileName(TEXT("NoCollision"));
	}
	FishBody = Add(TEXT("SM_IkanMas"));
	FishTail = Add(TEXT("SM_IkanMasEkor"));
	Crow = Add(TEXT("SM_Gagak"));
	for (TObjectPtr<UStaticMeshComponent>& Wing : Wings)
	{
		Wing = Add(TEXT("SM_GagakSayap"));
	}
	Rope = Add(TEXT("SM_TaliLuncur"));
	Beam = Add(TEXT("SM_Sinar"));
	Pool = Add(TEXT("SM_SinarAlas"));
	Glint = Add(TEXT("SM_SinarAlas"));
	Lamp = CreateDefaultSubobject<USpotLightComponent>(TEXT("Lampu"));
	Lamp->SetupAttachment(RootComponent);
	Lamp->SetCastShadows(false);
	Lamp->SetVisibility(false);

	for (TObjectPtr<UStaticMeshComponent>& Peg : Pegs)
	{
		Peg = Add(TEXT("SM_Pasak"), true);
	}
	Chest = Add(TEXT("SM_PetiLensa"), true);
	ChestRope = Add(TEXT("SM_TaliLuncur"), true);
	Lens = Add(TEXT("SM_LensaKakek"), true);
	Board = Add(TEXT("SM_PapanAyun"), true);
	Ladder = Add(TEXT("SM_TanggaTali"), true);
	Trapdoor = Add(TEXT("SM_PintuLoteng"), true);
	TrapLeaf = Add(TEXT("SM_TutupLoteng"), true);
	TrapLock = Add(TEXT("SM_Gembok"), true);
}

void ARdtValley::BeginPlay()
{
	for (const TPair<UStaticMeshComponent*, FString>& Part : Wanted)
	{
		Part.Key->SetStaticMesh(RdtAsset::Mesh(*Part.Value));
	}
	Super::BeginPlay();
	// Lubang loteng dari dua sisinya: ke atas dari dapur, ke bawah dari loteng.
	const UHouseStateSubsystem* Inside = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FVector Ceiling = UHouseStateSubsystem::InteriorOrigin + RdtMend::Ladder + FVector(0.0, 0.0, 317.8);
	ARdtCelah* Above = ARdtCelah::Open(GetWorld(), Ceiling + FVector(32.0, 0.0, 0.0), FRotator(90.0, 0.0, 0.0), FVector2D(64.0, 64.0), UHouseStateSubsystem::AtticOrigin + RdtMend::HatchExit,
		[Inside]() { return !Inside->bTiny && !Inside->bAttic && !Inside->bStairs && !Inside->bUpper && !Inside->bCellar; });
	Above->Follow([Inside]()
	{
		const bool bRoof = Inside->bNight && !Inside->Upper.bDone, bSteps = Inside->Beat <= EStoryBeat::Tangga;
		// Sedikit di atas lantainya. Tepat di lantai, yang terlihat cuma sisi bawah tutup lubangnya.
		return FVector(32.0, 0.0, 7.0) + (bRoof && bSteps ? UHouseStateSubsystem::UpperOrigin + RdtLantai::Enter : bSteps ? UHouseStateSubsystem::StairsOrigin + RdtStairs::Enter : UHouseStateSubsystem::AtticOrigin + RdtMend::HatchExit);
	});
	ARdtCelah::Open(GetWorld(), UHouseStateSubsystem::AtticOrigin + RdtMend::Hatch + FVector(-40.0, 0.0, 1.0), FRotator(-90.0, 0.0, 0.0), FVector2D(80.0, 80.0), Ceiling + FVector(-40.0, 0.0, -8.0),
		[Inside]() { return Inside->bAttic; });
	HisJago = GetWorld()->SpawnActor<ARdtJago>();
	HerJago = GetWorld()->SpawnActor<ARdtJago>();
	Gate->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	Gate->SetRelativeLocation(GateSpot + FVector(58.0, 0.0, 0.0));
	Mushroom->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	Mushroom->SetWorldLocation(RdtMend::Mushroom);
	Log->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	Board->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	for (UStaticMeshComponent* Soft : {Beam.Get(), Pool.Get(), Glint.Get()})
	{
		Soft->SetCastShadow(false);
		Soft->SetVisibility(false);
	}
	// Dilihat dari lembah, latarnya langit dan pagar putih. Kilau dan sinarnya harus lebih kuat supaya terbaca.
	Glint->CreateDynamicMaterialInstance(0)->SetVectorParameterValue(TEXT("Warna"), FLinearColor(3.4f, 2.3f, 1.0f));
	Beam->CreateDynamicMaterialInstance(0)->SetVectorParameterValue(TEXT("Warna"), FLinearColor(1.9f, 1.45f, 0.85f));
	Pebble->SetVisibility(false);
	const FVector Along = RdtMend::RopeTo - RdtMend::RopeFrom;
	Rope->SetWorldTransform(FTransform(Along.ToOrientationQuat(), RdtMend::RopeFrom, FVector(Along.Size() / 100.0, 1.0, 1.0)));
	Lamp->SetIntensityUnits(ELightUnits::Candelas);
	// Hampir putih: cahaya yang kuning pekat membuat rumput hijau menyala seperti lampu neon.
	Lamp->SetLightColor(FLinearColor(1.0f, 0.84f, 0.70f));
	Lamp->SetAttenuationRadius(4200.0f);
	Lamp->SetInnerConeAngle(0.0f);
	Lamp->bUseInverseSquaredFalloff = false;
	Lamp->SetLightFalloffExponent(0.05f);
	Lamp->SetOuterConeAngle(8.0f);
}

FVector ARdtValley::GetVane(const UHouseStateSubsystem& House)
{
	return House.House.IsValid() ? House.House->Tilted->GetComponentTransform().TransformPosition(VaneLocal + FVector(0.0, 0.0, (VanePerch + 52.0) * VaneSize(House))) : FVector::ZeroVector;
}

TPair<EShot, FVector> ARdtValley::FindTarget(const FVector& From, const FVector& Way) const
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FMendSim& M = House->Mend;
	TPair<EShot, FVector> Best(EShot::Nothing, FVector::ZeroVector);
	double Least = AimHelp;
	auto Try = [&](EShot Kind, const FVector& Spot)
	{
		const double Off = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp((Spot - From).GetSafeNormal() | Way, -1.0, 1.0)));
		if (Off < Least && FVector::Dist(Spot, From) < 2400.0)
		{
			Least = Off;
			Best = {Kind, Spot};
		}
	};
	if (M.bParked && M.VaneTime < 0.0)
	{
		Try(EShot::Vane, GetVane(*House));
	}
	if (M.RopeTime < 0.0)
	{
		Try(EShot::Rope, RdtMend::BladeSpots[0] + FVector(0.0, 0.0, 6.0));
	}
	return Best;
}

void ARdtValley::Fling(const FVector& Hand, const FVector& Eye, const FVector& Way)
{
	if (Flight.Time >= 0.0)
	{
		return;
	}
	const TPair<EShot, FVector> Found = FindTarget(Eye, Way);
	Flight.Target = Found.Key;
	Flight.From = Hand;
	Flight.To = Found.Value;
	if (Found.Key == EShot::Nothing)
	{
		FHitResult Struck;
		FCollisionQueryParams Query;
		Query.AddIgnoredActor(GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Damar.Get());
		const FVector End = Eye + Way * 2600.0;
		Flight.To = GetWorld()->LineTraceSingleByChannel(Struck, Eye + Way * 200.0, End, ECC_Visibility, Query) ? Struck.ImpactPoint : End;
	}
	Flight.Time = 0.0;
	Flight.Length = FMath::Max(0.05, FVector::Dist(Flight.From, Flight.To) / PebbleSpeed);
	RdtAsset::Play(GetWorld(), TEXT("ketapel"), 0.8f, FMath::FRandRange(0.94f, 1.06f));
}

void ARdtValley::Hit(EShot Target, const FVector& Spot)
{
	FMendSim& M = GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Mend;
	if (Target == EShot::Vane)
	{
		M.HitVane();
	}
	else if (Target == EShot::Rope)
	{
		M.HitRope();
	}
	else if (Spot.Z < RdtMend::Water)
	{
		ARdtPuffs::Splash(GetWorld(), FVector(Spot.X, Spot.Y, RdtMend::Water), 8.0f, 6, 4.0f, 150.0f);
	}
	else
	{
		ARdtPuffs::Dust(GetWorld(), Spot, FVector(6.0), 4, 9.0f, 50.0f);
		RdtAsset::Play(GetWorld(), TEXT("bentur_kayu0"), 0.35f, 1.7f);
	}
}

void ARdtValley::MoveFish(float DeltaTime)
{
	const ADamarCharacter* Damar = GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Damar.Get();
	const bool bPrey = Damar && Damar->GetOut() == EOut::River && !Damar->IsLeaping() && FMath::Abs(Damar->GetActorLocation().Y + 2000.0) < 420.0 && Damar->GetActorLocation().X > 300.0;
	if (Fish.Pos.IsZero())
	{
		Fish.Pos = FVector(1335.0, -1872.0, RdtMend::Water - 15.0);
	}
	const double High = Fish.Pos.Z;
	Fish.Step(DeltaTime, Time, RdtMend::Water, bPrey ? Damar->GetActorLocation() : TOptional<FVector>());
	if (High > RdtMend::Water && Fish.Pos.Z <= RdtMend::Water)
	{
		ARdtPuffs::Splash(GetWorld(), FVector(Fish.Pos.X, Fish.Pos.Y, RdtMend::Water), 44.0f, 20, 15.0f, 300.0f);
		RdtAsset::Play(GetWorld(), TEXT("cebur"), 0.7f, 0.95f);
	}
	// Badannya meliuk: kepala berlawanan dengan ekornya.
	const double Beat = FMath::Sin(Fish.Wag) * (Fish.IsJumping() ? 1.7 : 1.0);
	const FTransform Body(FRotator(Fish.Pitch, Fish.Yaw - 5.0 * Beat, Fish.IsJumping() ? 16.0 * FMath::Sin(Fish.Jump * 5.0) : 0.0), Fish.Pos);
	FishBody->SetWorldTransform(Body);
	FishTail->SetWorldTransform(FTransform(FRotator(0.0, 24.0 * FMath::Sin(Fish.Wag - 0.8) * (Fish.IsJumping() ? 1.5 : 1.0), 0.0), FVector(-44.0, 0.0, 0.0)) * Body);
}

void ARdtValley::MoveCrow(float DeltaTime)
{
	const FMendSim& M = GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Mend;
	const bool bFlying = M.Crow == FMendSim::ECrow::Back || (M.Crow == FMendSim::ECrow::Chase && FVector::Dist(M.CrowPos, LastCrow) > 60.0 * DeltaTime);
	const FVector Move = (M.CrowPos - LastCrow) / FMath::Max(DeltaTime, 0.004f);
	LastCrow = M.CrowPos;
	const ADamarCharacter* Damar = GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Damar.Get();
	// Di sarang ia mengawasi Damar.
	const FVector Look = Move.Size2D() > 40.0 ? Move : Damar ? Damar->GetActorLocation() - M.CrowPos : FVector::ForwardVector;
	CrowYaw += FMath::Clamp(FRotator::NormalizeAxis(Look.Rotation().Yaw - CrowYaw), -420.0 * DeltaTime, 420.0 * DeltaTime);
	const bool bCatching = M.CatchTime < 0.55;
	Flap = RdtMath::Ease(Flap, bFlying || bCatching ? 1.0 : 0.0, double(DeltaTime), 9.0);
	const double Beat = FMath::Sin(Time * 21.0);
	FVector Spot = M.CrowPos + FVector(0.0, 0.0, Flap * (34.0 + 5.0 * FMath::Cos(Time * 21.0)));
	if (bCatching)
	{
		// Menyambar batunya tepat di depan tali, lalu kembali.
		Spot = FMath::Lerp(Spot, RdtMend::BladeSpots[0] + FVector(0.0, 0.0, 10.0), FMath::Sin(M.CatchTime / 0.55 * UE_DOUBLE_PI));
	}
	// Mematuk-matuk cahaya di tanah.
	const double Peck = M.Crow == FMendSim::ECrow::Chase && Flap < 0.3 ? 28.0 * FMath::Max(0.0, FMath::Sin(Time * 9.0)) : 0.0;
	CrowTilt = RdtMath::Ease(CrowTilt, -Peck + 3.0 * FMath::Sin(Time * 2.3), double(DeltaTime), 14.0);
	const FTransform Body(FRotator(CrowTilt, CrowYaw, 0.0), Spot, FVector(1.25));
	Crow->SetWorldTransform(Body);
	for (int32 Side = 0; Side < 2; ++Side)
	{
		const double Sign = Side ? -1.0 : 1.0;
		// Terlipat rapat di badan saat hinggap, mengepak saat terbang.
		const FQuat Fold = FQuat(FVector::ZAxisVector, FMath::DegreesToRadians(Sign * 74.0 * (1.0 - Flap)));
		const FQuat Lift = FQuat(FVector::XAxisVector, FMath::DegreesToRadians(Sign * (Flap * (12.0 + 48.0 * Beat) - 26.0 * (1.0 - Flap))));
		const FTransform Wing(Lift * Fold, FVector(4.0, Sign * 11.0, 29.0), FVector(1.0, Sign, 1.0));
		Wings[Side]->SetWorldTransform(Wing * Body);
	}
}

void ARdtValley::ShineLight(float DeltaTime)
{
	FMendSim& M = GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Mend;
	M.Light.Reset();
	if (M.bScope)
	{
		const FVector Way = M.GetScopeWay();
		FHitResult Struck;
		FCollisionQueryParams Query;
		Query.AddIgnoredActor(GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Damar.Get());
		if (GetWorld()->LineTraceSingleByChannel(Struck, RdtMend::Eye, RdtMend::Eye + Way * 4200.0, ECC_Visibility, Query))
		{
			FVector Spot = Struck.ImpactPoint;
			if (Spot.Z < RdtMend::Water)
			{
				Spot = RdtMend::Eye + Way * ((RdtMend::Water - RdtMend::Eye.Z) / Way.Z);
			}
			Spot = FMendSim::SettleLight(Spot);
			M.Light = Spot;
			SpotNow = Shine < 0.05 ? Spot : RdtMath::Ease(SpotNow, Spot, DeltaTime, 26.0f);
		}
	}
	Shine = RdtMath::Ease(Shine, M.Light.IsSet() ? 1.0 : 0.0, double(DeltaTime), 8.0);
	const bool bShow = Shine > 0.03;
	Beam->SetVisibility(bShow);
	Pool->SetVisibility(bShow);
	Glint->SetVisibility(bShow);
	Lamp->SetVisibility(bShow);
	if (!bShow)
	{
		return;
	}
	// Tepat di atas ujung pagar, di depan atap rumahnya, supaya Damar melihat asal cahayanya dari bawah.
	const FVector From(RdtMend::Stump.X, RdtMend::Stump.Y - 78.0, RdtMend::Stump.Z + 70.0);
	const FVector Along = SpotNow - From;
	// Kerucutnya sepanjang 100 cm dengan jari-jari ujung 50 cm, dari titik nol ke X+.
	Beam->SetWorldTransform(FTransform(Along.ToOrientationQuat(), From, FVector(Along.Size() / 100.0, 1.9 * Shine, 1.9 * Shine)));
	Pool->SetWorldTransform(FTransform(FQuat::Identity, SpotNow + FVector(0.0, 0.0, 5.0), FVector(2.6 * Shine)));
	// Kilau di jendela bulat, menghadap Damar: dari sisinya terlihat dari mana cahaya itu datang.
	if (const APlayerController* Player = Cast<APlayerController>(GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Damar->GetController()); Player && Player->PlayerCameraManager)
	{
		const FVector Toward = (Player->PlayerCameraManager->GetCameraLocation() - From).GetSafeNormal();
		Glint->SetWorldTransform(FTransform(FQuat::FindBetweenNormals(FVector::UpVector, Toward), From + Toward * 14.0, FVector(1.0 * Shine * (1.0 + 0.05 * FMath::Sin(Time * 7.0) * FMath::Sin(Time * 2.3)))));
	}
	// Lampunya mulai agak jauh, supaya rumput tepat di depan jendela tidak ikut memutih. Kerucutnya dihitung ulang, jadi lebarnya di tanah tetap.
	const double Lead = FMath::Min(520.0, Along.Size() * 0.5), Left = FMath::Max(150.0, Along.Size() - Lead);
	Lamp->SetWorldLocationAndRotation(From + Along.GetSafeNormal() * Lead, Along.ToOrientationQuat());
	Lamp->SetOuterConeAngle(float(FMath::RadiansToDegrees(FMath::Atan2(SpotWide, Left))));
	Lamp->SetIntensity(float(Glare * Shine));
}

void ARdtValley::PickUp()
{
	UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	FMendSim& M = House->Mend;
	const ADamarCharacter* Damar = House->Damar.Get();
	auto Touches = [](const FVector& Feet, const FVector& Spot, double Reach)
	{
		return FVector::Dist2D(Feet, Spot) < Reach && Spot.Z > Feet.Z - 30.0 && Spot.Z < Feet.Z + 175.0;
	};
	for (int32 Index = 0; M.bParked && Damar && Index < RdtMend::Blades; ++Index)
	{
		const FVector Spot = M.GetBlade(Index);
		if (!(M.Blades & (1 << Index)) && (Index == 0 ? M.HasBladeLanded() : Index == 2 ? M.Cradle.bOpen : true) && Touches(Damar->GetActorLocation() - FVector(0.0, 0.0, 96.0), Spot, 78.0))
		{
			M.Blades |= 1 << Index;
			M.Events.Add(EMendEvent::BladeFound);
			ARdtPuffs::Splash(GetWorld(), Spot, 30.0f, 12, 5.0f, 230.0f);
		}
	}
	for (int32 Index = 0; House->bAttic && Index < RdtMend::Pegs; ++Index)
	{
		if (!(M.Pegs & (1 << Index)) && Touches(House->GetKiranaFeet(), RdtMend::PegSpots[Index], 58.0))
		{
			M.Pegs |= 1 << Index;
			M.Events.Add(EMendEvent::PegFound);
			ARdtPuffs::Splash(GetWorld(), UHouseStateSubsystem::AtticOrigin + RdtMend::PegSpots[Index], 24.0f, 10, 4.0f, 200.0f);
		}
	}
}

void ARdtValley::ShowAttic()
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FMendSim& M = House->Mend;
	const FVector Attic = UHouseStateSubsystem::AtticOrigin, Below = UHouseStateSubsystem::InteriorOrigin;
	for (int32 Index = 0; Index < RdtMend::Pegs; ++Index)
	{
		Pegs[Index]->SetVisibility(!(M.Pegs & (1 << Index)));
		Pegs[Index]->SetWorldTransform(FTransform(FRotator(12.0, Time * 70.0, 0.0), Attic + RdtMend::PegSpots[Index] + FVector(0.0, 0.0, 4.0 * FMath::Sin(Time * 2.4 + Index)), FVector(1.5)));
	}
	const double High = M.GetChestHeight();
	const double Sway = M.VaneTime < 0.0 ? 3.0 * FMath::Sin(Time * 1.3) : 0.0;
	const bool bLanded = M.HasChestLanded();
	const double After = M.VaneTime - FMendSim::ChestTime;
	const double Bounce = bLanded ? 16.0 * FMath::Exp(-5.0 * After) * FMath::Abs(FMath::Sin(After * 11.0)) : 0.0;
	Chest->SetWorldTransform(FTransform(FRotator(0.0, 12.0, Sway), Attic + RdtMend::Chest + FVector(0.0, 0.0, High + Bounce)));
	Chest->SetVisibility(!M.bHasLens);
	ChestRope->SetVisibility(M.VaneTime < 0.3);
	ChestRope->SetWorldTransform(FTransform(FRotator(90.0, 0.0, 0.0), Attic + RdtMend::Chest + FVector(0.0, 0.0, High + 34.0), FVector(0.4, 0.8, 0.8)));
	Lens->SetVisibility(M.bLensPlaced && !M.bScope);
	Lens->SetWorldLocation(Attic + RdtMend::Lens);
	Board->SetWorldTransform(FTransform(FRotator(M.GetBoardAngle(), 0.0, 0.0), Attic + RdtMend::Board));
	if (House->Kirana.IsValid())
	{
		// Papannya setinggi helm Kirana. Dari lantai ia lewat di bawahnya; tanpa ini papan yang berayun menindihnya sampai tidak bisa jalan.
		const double Feet = House->Kirana->GetActorLocation().Z - House->Kirana->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
		const ECollisionResponse Solid = Feet > Board->Bounds.GetBox().Min.Z - 1.0 ? ECR_Block : ECR_Ignore;
		if (Board->GetCollisionResponseToChannel(ECC_Pawn) != Solid)
		{
			Board->SetCollisionResponseToChannel(ECC_Pawn, Solid);
		}
	}

	// Tangga talinya terjulur begitu rumahnya diam di tunggul.
	const double Dt = GetWorld()->GetDeltaSeconds();
	const bool bWelcome = (House->Beat == EStoryBeat::Tangga && House->Stairs.bOpen) || (M.bParked && House->Beat == EStoryBeat::Kincir);
	if (Time < 1.0 && House->Beat == EStoryBeat::Kincir)
	{
		// Mulai dari bagian Kincir: gemboknya sudah lama jatuh.
		LockFall = 100.0;
		TrapOpen = Drop = 1.0;
	}
	// Gemboknya jatuh, daunnya mengayun, baru tangganya terjulur. Menutupnya kebalikannya.
	if (bWelcome && LockFall < 0.0)
	{
		LockFall = 0.0;
		RdtAsset::Play(GetWorld(), TEXT("saklar"), 0.8f, 0.7f);
	}
	const double Fell = LockFall;
	LockFall += LockFall >= 0.0 ? Dt : 0.0;
	constexpr double LockLands = 0.75;
	if (Fell >= 0.0 && Fell < LockLands && LockFall >= LockLands)
	{
		RdtAsset::Play(GetWorld(), TEXT("bentur_logam0"), 0.7f, 0.9f);
	}
	Drop = FMath::FInterpConstantTo(Drop, bWelcome && TrapOpen > 0.8 ? 1.0 : 0.0, Dt, 1.4);
	const double WasOpen = TrapOpen;
	TrapOpen = FMath::FInterpConstantTo(TrapOpen, (bWelcome && LockFall > 0.45) || Drop > 0.0 ? 1.0 : 0.0, Dt, 2.2);
	if ((WasOpen == 0.0) != (TrapOpen == 0.0) && Time > 1.0)
	{
		RdtAsset::Play(GetWorld(), TEXT("derit_halus1"), 0.8f, 0.8f);
	}
	Ladder->SetVisibility(Drop > 0.02);
	const double Down = FMath::InterpEaseOut(0.0, 1.0, Drop, 2.0);
	Ladder->SetWorldTransform(FTransform(FRotator(0.0, 0.0, 2.2 * FMath::Sin(Time * 1.7) * Drop), Below + RdtMend::Ladder + FVector(0.0, 0.0, 318.0), FVector(1.0, 1.0, FMath::Max(0.05, Down))));
	Trapdoor->SetWorldLocation(Below + RdtMend::Ladder + FVector(0.0, 0.0, 319.0));
	const FVector Frame = Below + RdtMend::Ladder + FVector(0.0, 0.0, 319.0);
	const double Swing = 100.0 * FMath::InterpEaseOut(0.0, 1.0, TrapOpen, 2.0) + (TrapOpen >= 1.0 ? 3.0 * FMath::Sin(Time * 1.9) : 0.0);
	TrapLeaf->SetWorldTransform(FTransform(FRotator(0.0, 0.0, Swing), Frame + FVector(0.0, -32.0, -5.0)));
	const double Down2 = FMath::Max(0.0, LockFall);
	TrapLock->SetWorldTransform(FTransform(FRotator(0.0, 0.0, 200.0 * Down2), Frame + FVector(0.0, 24.0, -22.0 - 0.5 * 980.0 * FMath::Square(FMath::Min(Down2, LockLands))), FVector(0.13)));
	TrapLock->SetVisibility(LockFall < 1.6 && !House->bTiny && House->Beat <= EStoryBeat::Kincir);
	// Langit-langitnya tembus dari atas. Bingkainya ikut hilang, supaya tidak menghalangi kamera yang sedang menunduk.
	const APlayerController* Eyes = House->Kirana.IsValid() ? Cast<APlayerController>(House->Kirana->GetController()) : nullptr;
	const bool bUnder = !Eyes || !Eyes->PlayerCameraManager || House->bAttic || Eyes->PlayerCameraManager->GetCameraLocation().Z < Frame.Z;
	Trapdoor->SetVisibility(!House->bTiny && bUnder);
	TrapLeaf->SetVisibility(!House->bTiny && bUnder);
}

void ARdtValley::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	FMendSim& M = House->Mend;
	Time += DeltaTime;
	MoveFish(DeltaTime);
	if (House->Beat == EStoryBeat::Kincir)
	{
		ShineLight(DeltaTime);
		M.Advance(DeltaTime);
		PickUp();
	}
	else if (Beam->IsVisible())
	{
		Shine = 0.0;
		ShineLight(0.0f);
	}

	if (Flight.Time >= 0.0)
	{
		Flight.Time += DeltaTime;
		const double Alpha = FMath::Min(1.0, Flight.Time / Flight.Length);
		Pebble->SetWorldLocation(FMath::Lerp(Flight.From, Flight.To, Alpha) + FVector(0.0, 0.0, FMath::Sin(Alpha * UE_DOUBLE_PI) * FMath::Min(40.0, Flight.Length * 60.0)));
		if (Alpha >= 1.0)
		{
			Flight.Time = -1.0;
			Hit(Flight.Target, Flight.To);
		}
	}
	Pebble->SetVisibility(Flight.Time >= 0.0);

	for (UBoxComponent* Bar : Bars)
	{
		// Selama memasak sup, gerbang utamanya terbuka: kabutnya sendiri yang mengembalikan Damar ke halaman.
		if (const FName Wants = (House->Beat == EStoryBeat::Sup ? Bar != Bars[0] : M.bParked) ? TEXT("InvisibleWall") : TEXT("NoCollision"); Bar->GetCollisionProfileName() != Wants)
		{
			Bar->SetCollisionProfileName(Wants);
		}
	}
	GateTurn = RdtMath::Ease(GateTurn, M.bParked && House->Beat == EStoryBeat::Kincir ? 1.0 : 0.0, double(DeltaTime), 5.0);
	Gate->SetRelativeRotation(FRotator(0.0, 90.0 + 104.0 * GateTurn, 0.0));

	Slingshot->SetVisibility(!M.bSling || Held.IsSet());
	Slingshot->SetWorldTransform(Held.Get(FTransform(FRotator(0.0, 40.0 + 20.0 * FMath::Sin(Time), 0.0), RdtMend::Sling + FVector(0.0, 0.0, 6.0 * FMath::Sin(Time * 2.2)), FVector(1.7))));
	{
		// Karetnya terentang dari kedua ujung garpu ke kantongnya, sepanjang apa pun ditarik.
		const FTransform Fork = Slingshot->GetComponentTransform();
		const FVector Middle = Pouch.Get(Fork.TransformPosition(FVector(0.0, -11.0, 15.0)));
		const bool bSeen = Slingshot->IsVisible();
		for (int32 Side = 0; Side < 2; ++Side)
		{
			const FVector Tip = Fork.TransformPosition(FVector(Side ? 8.0 : -8.0, -1.6, 17.0)), Way = Middle - Tip;
			Bands[Side]->SetVisibility(bSeen);
			Bands[Side]->SetWorldTransform(FTransform(Way.ToOrientationQuat(), Tip, FVector(Way.Size() / 10.0, Fork.GetScale3D().X, Fork.GetScale3D().X)));
		}
		PouchPart->SetVisibility(bSeen);
		PouchPart->SetWorldTransform(FTransform(Fork.GetRotation(), Middle, Fork.GetScale3D()));
	}
	ShowHandles(DeltaTime);

	TOptional<FTransform> Nest;
	Vane->SetVisibility(House->House.IsValid() && !House->IsOpened());
	if (const AHouseCarried* Carried = House->House.Get())
	{
		const double Spin = M.VaneTime >= 0.0 ? 1400.0 * (1.0 - FMath::Exp(-1.1 * M.VaneTime)) : 0.0;
		// Panahnya menunjuk tujuan Damar berikutnya. Tanpa tujuan, ia berputar pelan ditiup angin.
		const ARdtGameMode* Mode = GetWorld()->GetAuthGameMode<ARdtGameMode>();
		const FRdtStory* Story = Mode ? Mode->GetStory() : nullptr;
		const FTransform Roof = Carried->Tilted->GetComponentTransform();
		double Aim = 25.0 * FMath::Sin(Time * 0.6);
		if (const TOptional<FVector> Goal = Story ? Story->GetShownGoal(true) : TOptional<FVector>())
		{
			const FVector Way = Roof.InverseTransformVectorNoScale(*Goal - Roof.TransformPosition(VaneLocal));
			Aim = Way.Size2D() > 1.0 ? FMath::RadiansToDegrees(FMath::Atan2(Way.Y, Way.X)) + 4.0 * FMath::Sin(Time * 1.9) : Aim;
		}
		// Berayun melewati arahnya dulu, seperti penunjuk angin sungguhan.
		RdtMath::Spring(VaneYaw, VaneSpeed, VaneYaw + FMath::FindDeltaAngleDegrees(VaneYaw, Aim), 26.0, 5.0, FMath::Min(double(DeltaTime), 0.1));
		VaneYaw = FRotator::NormalizeAxis(VaneYaw);
		const double Big = VaneSize(*House);
		const FTransform Pole = FTransform(FRotator(0.0, VaneYaw + Spin, 0.0), VaneLocal, FVector(Big)) * Roof;
		Vane->SetWorldTransform(Pole);
		Nest = FTransform(Pole.GetRotation(), Pole.TransformPosition(FVector(0.0, 0.0, VanePerch)), Pole.GetScale3D());
	}
	MoveJago(*House, Nest, DeltaTime);
	for (int32 Index = 0; Index < RdtMend::Blades; ++Index)
	{
		if (M.Blades & (1 << Index))
		{
			// Diikat di punggung Damar seperti kipas, sampai terpasang di kincir.
			const ADamarCharacter* Damar = House->Damar.Get();
			Blades[Index]->SetVisibility(!M.bInstalled && Damar);
			if (Damar)
			{
				const FVector Spine = Damar->GetMesh()->GetSocketLocation(TEXT("spine_04"));
				const FTransform Pack(FRotator(0.0, 0.0, (Index - 1) * 34.0), FVector(-33.0 - Index * 2.0, 0.0, -4.0), FVector(0.62));
				Blades[Index]->SetWorldTransform(Pack * FTransform(FRotator(0.0, Damar->GetActorRotation().Yaw, 0.0), Spine));
			}
			continue;
		}
		if (Index == 2 && CradleBloom < 0.98)
		{
			// Digigit kuncupnya: hanya ujungnya yang menyembul, dan ikut bergetar waktu kuncupnya mulai hangat.
			const double Shiver = 5.0 * FMath::Min(1.0, M.Cradle.Warm / FMendSim::WarmTime) * (1.0 - CradleBloom) * FMath::Sin(Time * 38.0);
			Blades[Index]->SetWorldLocationAndRotation(FMath::Lerp(RdtMend::Cradle + FVector(0.0, 0.0, 57.0), M.GetBlade(2), CradleBloom), FRotator((1.0 - CradleBloom) * (64.0 + Shiver), 38.0 + Time * 55.0 * CradleBloom, 0.0));
			continue;
		}
		const bool bHangs = Index == 0 && M.RopeTime < 0.0;
		const double Turn = bHangs ? 14.0 * FMath::Sin(Time * 0.9) : Time * 55.0;
		Blades[Index]->SetWorldLocationAndRotation(M.GetBlade(Index) + FVector(0.0, 0.0, bHangs ? 0.0 : 5.0 * FMath::Sin(Time * 2.0)), FRotator(bHangs ? 4.0 * FMath::Sin(Time * 1.4) : 0.0, Turn, 0.0));
	}
	Squash += DeltaTime;
	const double Press = 0.42 * FMath::Exp(-4.5 * Squash) * FMath::Cos(Squash * 17.0);
	Mushroom->SetWorldScale3D(FVector(1.0 + 0.5 * Press, 1.0 + 0.5 * Press, 1.0 - Press));
	Log->SetWorldTransform(FTransform(FRotator(0.8 * FMath::Sin(Time * 0.9), 0.0, 0.0), FVector(M.GetLogX(), RdtMend::LogY, RdtMend::Water - 8.0 + 2.0 * FMath::Sin(Time * 1.6))));

	for (int32 Index = 0; Index < RdtMend::Buds; ++Index)
	{
		const FMendSim::FBud& Bud = M.Buds[Index];
		Bloom[Index] = RdtMath::Ease(Bloom[Index], Bud.bOpen ? 1.0 : 0.0, double(DeltaTime), 7.0);
		// Menguncup dan bergetar sebelum menutup.
		const double Warn = Bud.bOpen && Bud.Left < 2.2 ? 1.0 : 0.0;
		const double Size = Bloom[Index] * (1.0 - 0.07 * Warn * FMath::Abs(FMath::Sin(Time * 11.0)));
		const FVector Spot(RdtMend::BudSpots[Index], RdtMend::Water + 3.0 + 1.6 * FMath::Sin(Time * 1.5 + Index * 2.0));
		const double Glow = 1.0 + 0.16 * FMath::Sin(Bud.Warm / FMendSim::WarmTime * UE_DOUBLE_PI) + 0.05 * FMath::Sin(Time * 2.0 + Index);
		Shut[Index]->SetVisibility(Bloom[Index] < 0.5);
		Shut[Index]->SetWorldTransform(FTransform(FRotator(0.0, Index * 50.0, 0.0), Spot, FVector((1.0 - Bloom[Index]) * 1.5 * Glow)));
		Open[Index]->SetVisibility(Bloom[Index] >= 0.12);
		Open[Index]->SetWorldTransform(FTransform(FRotator(0.0, Index * 50.0, 0.0), Spot, FVector(FMath::Max(0.05, Size))));
		Pads[Index]->SetWorldLocation(FVector(RdtMend::BudSpots[Index], RdtMend::Water - 5.0));
		const FName Wants = Bud.bOpen ? TEXT("BlockAllDynamic") : TEXT("NoCollision");
		if (Pads[Index]->GetCollisionProfileName() != Wants)
		{
			Pads[Index]->SetCollisionProfileName(Wants);
		}
	}
	{
		const FMendSim::FBud& Bud = M.Cradle;
		CradleBloom = RdtMath::Ease(CradleBloom, Bud.bOpen ? 1.0 : 0.0, double(DeltaTime), 7.0);
		const double Warn = Bud.bOpen && Bud.Left < 2.2 ? 1.0 : 0.0;
		const double Glow = 1.0 + 0.16 * FMath::Sin(Bud.Warm / FMendSim::WarmTime * UE_DOUBLE_PI) + 0.05 * FMath::Sin(Time * 2.0);
		CradleShut->SetVisibility(CradleBloom < 0.5);
		CradleShut->SetWorldTransform(FTransform(FRotator(0.0, 20.0, 0.0), RdtMend::Cradle + FVector(0.0, 0.0, 6.0), FVector((1.0 - CradleBloom) * 1.7 * Glow)));
		CradleOpen->SetVisibility(CradleBloom >= 0.12);
		CradleOpen->SetWorldTransform(FTransform(FRotator(0.0, 20.0, 0.0), RdtMend::Cradle + FVector(0.0, 0.0, 4.0), FVector(FMath::Max(0.05, 0.95 * CradleBloom * (1.0 - 0.07 * Warn * FMath::Abs(FMath::Sin(Time * 11.0)))))));
	}
	MoveCrow(DeltaTime);
	ShowAttic();
}

void ARdtValley::TakeHandle()
{
	++Rides;
	RideTime = 0.0;
	Rider = 0.0;
}

FTransform ARdtValley::GetRideBar(double Along) const
{
	const FVector Line = RdtMend::RopeTo - RdtMend::RopeFrom;
	return FTransform(FRotator(0.0, Line.Rotation().Yaw, 0.0), FVector(0.0, 0.0, -24.0)) * FTransform(RdtMend::RopeFrom + Line.GetSafeNormal() * Along);
}

void ARdtValley::ShowHandles(float DeltaTime)
{
	RideTime += DeltaTime;
	const FVector Line = RdtMend::RopeTo - RdtMend::RopeFrom;
	const float Yaw = Line.Rotation().Yaw;
	// Tiga gagang menggantung di palang tiangnya. Yang dipakai tertinggal di ujung bawah.
	const int32 Spare = FMath::Max(1, 3 - Rides);
	for (int32 Index = 0; Index < 3; ++Index)
	{
		const FVector Hook = RdtMend::RopeFrom + FVector(-22.0 + 22.0 * Index, 6.0, -7.0);
		Handles[Index + 1]->SetVisibility(Index < Spare);
		Handles[Index + 1]->SetWorldTransform(FTransform(FRotator(2.0 * FMath::Sin(Time * 1.3 + Index), 90.0, 0.0), Hook, FVector(0.92)));
	}
	Handles[0]->SetVisibility(Rider.IsSet());
	if (Rider.IsSet())
	{
		const FVector Hook = RdtMend::RopeFrom + FVector(-22.0 + 22.0 * FMath::Clamp(Spare, 0, 2), 6.0, -7.0), On = RdtMend::RopeFrom + Line.GetSafeNormal() * *Rider;
		const bool bEnd = *Rider > Line.Size() * 0.9;
		// Setelah dilepas, gagangnya masih bergoyang sebentar.
		const double Rock = bEnd ? 16.0 * FMath::Exp(-0.8 * RideTime * 0.3) * FMath::Sin(RideTime * 5.0) : 0.0;
		Handles[0]->SetWorldTransform(FTransform(FRotator(Rock, Yaw, 0.0), FMath::Lerp(Hook, On, FMath::SmoothStep(0.0, 0.16, RideTime))));
	}
}
