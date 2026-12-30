#include "RdtBalai.h"
#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "HouseCarried.h"
#include "HouseStateSubsystem.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "OutsideView.h"
#include "RdtBody.h"
#include "RdtCharacters.h"
#include "RdtMath.h"
#include "RdtSound.h"

namespace
{
	const FVector& Zero = UHouseStateSubsystem::BalaiOrigin;
	/** Engsel belakang terpal, dan panjangnya ke depan. */
	constexpr double HingeY = 200.0, HingeZ = 236.0, Reach = 400.0, Low = 34.0, High = 264.0;
	constexpr double PoleLong = 268.0;
	/** Layar tancap: muka layarnya, dan tempat telapak bayangan. */
	constexpr double ScreenY = 640.0, ScreenFoot = 206.0;
	/** Batas kainnya, sama dengan SM_LayarBalai. Di luar ini bayangan tidak digambar. */
	constexpr double ScreenX = 410.0, ScreenHalf = 678.0, ScreenLow = 220.0, ScreenTop = 1016.0;
	/** Anak-anak tiap rombongan di dalam daftar semuanya. */
	constexpr int32 First[FBalaiSim::Rounds] = {0, 1, 4};

	FTransform Spot(double X, double Y, double Z = 0.0, double Yaw = 0.0, double Size = 1.0)
	{
		return FTransform(FRotator(0.0, Yaw, 0.0), Zero + FVector(X, Y, Z), FVector(Size));
	}
}

const FVector ARdtBalai::Table(430.0, -640.0, 84.0);

FVector ARdtBalai::At(const FVector& Here) { return Zero + Here; }

FTransform ARdtBalai::GetSeat()
{
	return FTransform(FRotator::ZeroRotator, Zero + Table - FVector(0.0, 0.0, AHouseCarried::Foundation * UHouseStateSubsystem::HouseScale));
}

FVector ARdtBalai::GetPoleStand(int32 Pole) { return FVector(FBalaiSim::PoleAt(Pole) + 32.0, -268.0, 0.0); }

int32 ARdtBalai::GetPoleNear(const FVector& Feet)
{
	const int32 Pole = FMath::Clamp(FMath::FloorToInt32(Feet.X / FBalaiSim::Bay), 0, FBalaiSim::Poles - 1);
	return FVector::Dist2D(Feet, GetPoleStand(Pole)) < 125.0 ? Pole : -1;
}

FTransform ARdtBalai::GetView()
{
	const FVector From = Zero + FVector(430.0, -1230.0, 455.0);
	return FTransform((Zero + FVector(430.0, 300.0, 270.0) - From).Rotation(), From);
}

FVector ARdtBalai::GetShade(const UHouseStateSubsystem& House)
{
	return Zero + FVector(House.Balai.Shadow, ScreenY, ScreenFoot + 0.5 * FMath::Lerp(170.0, 860.0, House.Balai.Size));
}

ARdtBalai* ARdtBalai::Find(const UWorld* World)
{
	for (ARdtBalai* Found : TActorRange<ARdtBalai>(World))
	{
		return Found;
	}
	return nullptr;
}

ARdtBalai* ARdtBalai::Build(UWorld* World)
{
	if (ARdtBalai* Found = Find(World))
	{
		return Found;
	}
	ARdtBalai* Made = World->SpawnActor<ARdtBalai>();
	AOutsideView::Join(*Made);
	return Made;
}

ARdtBalai::ARdtBalai()
{
	Origin = Zero;
}

FVector ARdtBalai::GetEdge(int32 Pole) const
{
	const double Up = FMath::SmoothStep(0.0, 1.0, bRaised ? 1.0 : Shown[Pole]), Z = FMath::Lerp(Low, High, Up);
	return FVector(FBalaiSim::PoleAt(Pole), HingeY - FMath::Sqrt(FMath::Square(Reach) - FMath::Square(HingeZ - Z)), Z);
}

FTransform ARdtBalai::GetPole(int32 Pole) const
{
	// Ujungnya selalu di tepi terpal, kakinya selalu di tanah: makin rendah terpalnya, makin rebah tiangnya.
	FVector Top = GetEdge(Pole);
	// Yang sedang dipegang Damar bisa oleng ke samping. Kakinya tetap di tempat.
	const double Aside = bRaised ? 0.0 : -58.0 * Leaning[Pole];
	const FVector Foot(Top.X, Top.Y - FMath::Sqrt(FMath::Max(0.0, FMath::Square(PoleLong) - FMath::Square(Top.Z) - FMath::Square(Aside))), 0.0);
	Top.X += Aside;
	return FTransform(FQuat::FindBetweenNormals(FVector::UpVector, (Top - Foot).GetSafeNormal()), Zero + Foot, FVector(1.0, 1.0, PoleLong / 236.0));
}

FVector ARdtBalai::GetGrip(int32 Pole, FVector& Bar) const
{
	const FTransform Where = GetPole(Pole);
	Bar = Where.GetRotation().GetUpVector();
	// Dipegang di tempat batangnya paling dekat ke dada.
	const FVector Chest = Zero + GetPoleStand(Pole) + FVector(0.0, 0.0, 112.0);
	return Where.GetLocation() + Bar * FMath::Clamp((Chest - Where.GetLocation()) | Bar, 60.0, 190.0);
}

void ARdtBalai::Raise()
{
	bRaised = true;
	for (UStaticMeshComponent* Kid : Kids)
	{
		Kid->SetVisibility(true);
	}
}

void ARdtBalai::BeginPlay()
{
	Super::BeginPlay();
	const FTransform Here(Zero);
	Put(TEXT("SM_TanahBalai"), Here)->SetCollisionProfileName(TEXT("BlockAll"));
	Put(TEXT("SM_RangkaTratag"), Here);
	for (int32 Pole = 0; Pole < FBalaiSim::Poles; ++Pole)
	{
		Tarps.Add(Put(TEXT("SM_Terpal"), Here, true));
		Poles.Add(Put(TEXT("SM_TiangTratag"), Here, true));
	}
	Put(TEXT("SM_LayarBalai"), Spot(ScreenX, ScreenY + 24.0));
	Put(TEXT("SM_Proyektor"), Spot(430.0, -820.0));
	Put(TEXT("SM_MejaKayu"), Spot(Table.X, Table.Y));
	Lens = Soft(FLinearColor(4.0f, 3.7f, 3.0f));
	Lens->SetWorldTransform(FTransform(FRotator(90.0, 0.0, 0.0), Zero + FVector(430.0, -772.0, 95.0), FVector(0.35)));

	// Damar di sisi depan tratag, sampai ke mejanya. Jalan anak-anak bukan jalannya.
	Wall(FVector(430.0, -186.0, 150.0), FVector(1000.0, 12.0, 260.0));
	Wall(FVector(430.0, -960.0, 150.0), FVector(1000.0, 12.0, 260.0));
	Wall(FVector(-470.0, -560.0, 150.0), FVector(12.0, 420.0, 260.0));
	Wall(FVector(1330.0, -560.0, 150.0), FVector(12.0, 420.0, 260.0));
	Wall(FVector(Table.X, Table.Y, 42.0), FVector(50.0, 54.0, 42.0), FRotator::ZeroRotator, true);
	Wall(FVector(430.0, -820.0, 60.0), FVector(54.0, 36.0, 60.0), FRotator::ZeroRotator, true);

	const TCHAR* const Looks[] = {TEXT("SM_BocahA"), TEXT("SM_BocahB"), TEXT("SM_BocahC")};
	for (int32 Index = 0; Index < 7; ++Index)
	{
		Kids.Add(Put(Looks[(Index * 2) % 3], Spot(-250.0 - 60.0 * Index, 0.0), true));
		Steps.Add(Index * 1.7);
		Yaws.Add(0.0);
		Out.Add(-1.0);
	}
	Shade = NewObject<USkeletalMeshComponent>(this);
	Shade->SetupAttachment(RootComponent);
	Shade->SetAbsolute(true, true, true);
	Shade->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Shade->SetCastShadow(false);
	Shade->SetVisibility(false);
	Shade->bNeverDistanceCull = true;
	Shade->RegisterComponent();
	Cat = Put(TEXT("SM_BayangKucing"), Here, true);
	Cat->SetCastShadow(false);
	Cat->SetVisibility(false);
	Dark = UMaterialInstanceDynamic::Create(RdtAsset::Material(TEXT("M_Bayang")), this);
	Dark->SetVectorParameterValue(TEXT("Kiri_Bawah"), FLinearColor(FVector(Zero.X + ScreenX - ScreenHalf, 0.0, Zero.Z + ScreenLow)));
	Dark->SetVectorParameterValue(TEXT("Kanan_Atas"), FLinearColor(FVector(Zero.X + ScreenX + ScreenHalf, 0.0, Zero.Z + ScreenTop)));
	Cat->SetMaterial(0, Dark);

	Beam = NewObject<USpotLightComponent>(this);
	Beam->SetMobility(EComponentMobility::Movable);
	Beam->SetupAttachment(RootComponent);
	Beam->SetAbsolute(true, true, true);
	Beam->SetRelativeLocationAndRotation(Zero + FVector(430.0, -765.0, 100.0), FRotator(17.0, 90.0, 0.0));
	Beam->SetCastShadows(false);
	Beam->bUseInverseSquaredFalloff = false;
	Beam->LightFalloffExponent = 0.6f;
	Beam->SetAttenuationRadius(2300.0f);
	Beam->SetInnerConeAngle(20.0f);
	Beam->SetOuterConeAngle(27.0f);
	Beam->SetLightColor(FLinearColor(1.0f, 0.93f, 0.78f));
	Beam->RegisterComponent();
	Dress();
}

void ARdtBalai::Dress()
{
	FRandomStream Dice(77);
	Put(TEXT("SM_Balai"), Spot(-980.0, 760.0, 0.0, 28.0));
	Put(TEXT("SM_Gapura"), Spot(1560.0, 40.0));
	Put(TEXT("SM_Warung"), Spot(-760.0, -1210.0, 0.0, 60.0));
	Put(TEXT("SM_KursiGoyang"), Spot(-300.0, -1080.0, 0.0, 70.0));
	// Sumur tua di belakang balai: mulut saluran Kakek.
	Put(TEXT("SM_Sumur"), Spot(1240.0, -860.0));
	Wall(FVector(1240.0, -860.0, 60.0), FVector(62.0, 62.0, 60.0), FRotator::ZeroRotator, true);
	Put(TEXT("SM_BangkuBambu"), Spot(-310.0, -760.0, 0.0, 78.0));
	Put(TEXT("SM_SisaPesta"), Spot(960.0, -480.0));
	Put(TEXT("SM_SisaPesta"), Spot(-150.0, -520.0, 0.0, 130.0));
	Put(TEXT("SM_SisaPesta"), Spot(680.0, -780.0, 0.0, 240.0));
	Put(TEXT("SM_Gerobak"), Spot(1420.0, -900.0, 0.0, 210.0));
	Put(TEXT("SM_KarungJagung"), Spot(1290.0, -820.0, 0.0, 30.0));
	Put(TEXT("SM_KarungJagung"), Spot(1310.0, -870.0, 0.0, -40.0));
	for (int32 Mat = 0; Mat < 4; ++Mat)
	{
		Put(TEXT("SM_TikarRonda"), Spot(-190.0 - 115.0 * Mat, 10.0 + 12.0 * (Mat % 2), 1.0, 4.0 * Mat));
	}
	TArray<FTransform> Flags, Masts, Lanterns, Trees[4], Bushes, Grass;
	for (int32 Index = 0; Index < 6; ++Index)
	{
		const double X = -620.0 + 560.0 * Index;
		Masts.Add(Spot(X, -1060.0));
		Lanterns.Add(Spot(X + 40.0, -1060.0, 226.0));
		Flags.Add(Spot(X + 280.0, -1060.0, 262.0));
		Flags.Add(Spot(-160.0 + 600.0 * Index * 0.5, 420.0, 330.0, 0.0));
	}
	PutMany(TEXT("SM_TiangLampion"), Masts);
	PutMany(TEXT("SM_Lampion"), Lanterns, false);
	PutMany(TEXT("SM_Umbul"), Flags, false);
	const TCHAR* const Kinds[] = {TEXT("SM_Pohon_A"), TEXT("SM_Pohon_B"), TEXT("SM_Kelapa_A"), TEXT("SM_Kelapa_B")};
	const auto Ground = [this](double X, double Y)
	{
		FHitResult Hit;
		return GetWorld()->LineTraceSingleByChannel(Hit, Zero + FVector(X, Y, 4000.0), Zero + FVector(X, Y, -900.0), ECC_WorldStatic) ? Hit.ImpactPoint.Z - Zero.Z : 0.0;
	};
	for (int32 Index = 0; Index < 210; ++Index)
	{
		const double Turn = Dice.FRandRange(0.0, 360.0), Far = FMath::Lerp(1900.0, 7200.0, FMath::Pow(Dice.FRand(), 1.4));
		const FVector2D Off = FVector2D(1.0, 0.0).GetRotated(Turn) * Far * FVector2D(1.15, 1.0) + FVector2D(430.0, 0.0);
		if (Off.X > 900.0 && FMath::Abs(Off.Y) < 420.0)
		{
			continue;
		}
		const FTransform Here = Spot(Off.X, Off.Y, Ground(Off.X, Off.Y) - 8.0, Dice.FRandRange(0.0, 360.0), Dice.FRandRange(0.85, 1.6));
		Index % 3 == 2 ? Bushes.Add(Here) : Trees[Index % 4].Add(Here);
	}
	for (int32 Index = 0; Index < 900; ++Index)
	{
		const FVector2D Off = FVector2D(1.0, 0.0).GetRotated(Dice.FRandRange(0.0, 360.0)) * FMath::Lerp(1100.0, 2900.0, Dice.FRand()) * FVector2D(1.4, 1.0) + FVector2D(430.0, 0.0);
		if (!(Off.X > 600.0 && FMath::Abs(Off.Y) < 260.0))
		{
			Grass.Add(Spot(Off.X, Off.Y, Ground(Off.X, Off.Y) - 2.0, Dice.FRandRange(0.0, 360.0), Dice.FRandRange(0.8, 1.5)));
		}
	}
	for (int32 Kind = 0; Kind < 4; ++Kind)
	{
		PutMany(Kinds[Kind], Trees[Kind]);
	}
	PutMany(TEXT("SM_Semak_A"), Bushes);
	PutMany(TEXT("SM_Rumput_A"), Grass, false);
	const TCHAR* const Homes[] = {TEXT("SM_RumahWargaA"), TEXT("SM_RumahWargaB"), TEXT("SM_RumahWargaC")};
	const FVector2D Yards[] = {FVector2D(-2050.0, -700.0), FVector2D(-1500.0, 1750.0), FVector2D(700.0, 2150.0), FVector2D(2500.0, 1300.0), FVector2D(2450.0, -1500.0), FVector2D(200.0, -2300.0)};
	for (int32 Index = 0; Index < 6; ++Index)
	{
		Put(Homes[Index % 3], Spot(Yards[Index].X, Yards[Index].Y, Ground(Yards[Index].X, Yards[Index].Y) + 6.0, FVector(FVector2D(430.0, 0.0) - Yards[Index], 0.0).Rotation().Yaw + 90.0));
	}
	// Bapak-bapak yang memegangi ujung tali, dan seorang ibu tua di bangku yang bersenandung sendirian.
	const TCHAR* const Folk[] = {TEXT("SM_WargaB"), TEXT("SM_WargaA"), TEXT("SM_WargaB"), TEXT("SM_WargaC")};
	const FVector4 Stands[] = {FVector4(1090.0, 250.0, 0.0, 200.0), FVector4(1180.0, 90.0, 0.0, 180.0), FVector4(-120.0, 330.0, 0.0, -40.0), FVector4(-310.0, -770.0, 16.0, 20.0)};
	for (int32 Index = 0; Index < 4; ++Index)
	{
		People.Add(Put(Folk[Index], Spot(Stands[Index].X, Stands[Index].Y, Stands[Index].Z, Stands[Index].W, Index == 3 ? 0.9 : 1.0), true));
	}
	for (const double Turn : {10.0, 130.0, 250.0})
	{
		Put(TEXT("SM_Pegunungan"), FTransform(FRotator(0.0, Turn, 0.0), Zero + FRotator(0.0, Turn + 40.0, 0.0).RotateVector(FVector(0.0, 62000.0, -2600.0))));
	}
}

void ARdtBalai::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const AKiranaCharacter* Kirana = House->Kirana.Get();
	FBalaiSim& Sim = House->Balai;
	const bool bPlays = House->Beat == EStoryBeat::Balai && House->bSeated;
	if (bPlays && !House->bScene)
	{
		Sim.Advance(DeltaTime, House->BalaiNow);
	}
	const double Time = GetWorld()->GetTimeSeconds();
	for (int32 Pole = 0; Pole < FBalaiSim::Poles; ++Pole)
	{
		Shown[Pole] = RdtMath::Ease(Shown[Pole], bRaised ? 1.0 : Sim.Lift[Pole], double(DeltaTime), 10.0);
		const bool bMine = House->BalaiNow.Pole == Pole && Sim.Holding == Pole;
		const double Was = FMath::Abs(Leaning[Pole]);
		Leaning[Pole] = RdtMath::Ease(Leaning[Pole], bMine ? Sim.Sway * Shown[Pole] : 0.0, double(DeltaTime), 9.0);
		if (bMine && Was < 0.55 && FMath::Abs(Leaning[Pole]) >= 0.55)
		{
			RdtAsset::Vary(GetWorld(), TEXT("derit_halus"), 3, 0.5f, 0.15f, 0.8f);
		}
		const FVector Edge = GetEdge(Pole);
		// Tangan yang mulai lemas membuat terpalnya bergetar.
		const double Shiver = Sim.Lift[Pole] > 0.2 && House->BalaiNow.Pole == Pole ? 1.6 * FMath::Square(1.0 - Sim.Arm) * FMath::Sin(Time * 34.0) : 0.35 * FMath::Sin(Time * 1.4 + Pole);
		const double Drop = FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp((HingeZ - Edge.Z) / Reach, -1.0, 1.0)));
		Tarps[Pole]->SetWorldTransform(FTransform(FQuat(FVector::XAxisVector, FMath::DegreesToRadians(Drop + Shiver)) * FQuat(FVector::YAxisVector, FMath::DegreesToRadians(-2.5 * Leaning[Pole])), Zero + FVector(Edge.X, HingeY, HingeZ)));
		Poles[Pole]->SetWorldTransform(GetPole(Pole));
	}

	// Film yang sudah habis: putih yang berkedip.
	const float Flutter = 1.0f - 0.22f * float(FMath::Abs(FMath::PerlinNoise1D(Time * 9.0))) - (FMath::Fmod(Time, 3.1) < 0.06 ? 0.4f : 0.0f);
	Beam->SetIntensity(26.0f * Flutter);

	const int32 Base = First[Sim.Round];
	for (int32 Index = 0; Index < Kids.Num(); ++Index)
	{
		UStaticMeshComponent* Kid = Kids[Index];
		const int32 Mine = Index - Base;
		FVector Goal(-196.0 - 58.0 * FMath::Max(0, Index - 1), 26.0 * (Index % 2 ? 1.0 : -1.0), 0.0);
		double Pace = 0.0, Yaw = 20.0 * (Index % 3) - 20.0, Lie = 1.0, Squat = 0.0, Joy = 0.0;
		if (bRaised || Mine < 0 || (Sim.Kids.IsValidIndex(Mine) && Sim.Kids[Mine].bOut))
		{
			// Sudah keluar: berkumpul di dekat gapura, melompat-lompat kecil.
			Out[Index] = Out[Index] < 0.0 ? 0.0 : Out[Index] + DeltaTime;
			Goal = FVector(1130.0 + 74.0 * (Index % 4), -60.0 - 82.0 * (Index / 4), 0.0);
			Yaw = -130.0;
			Lie = 0.0;
			Joy = FMath::Max(0.0, 1.0 - 0.12 * Out[Index]) * FMath::Abs(FMath::Sin(Time * 6.0 + Index)) * 13.0;
		}
		else if (Sim.Kids.IsValidIndex(Mine))
		{
			const FBalaiKid& One = Sim.Kids[Mine];
			Goal = FVector(One.X, 34.0 * (Mine % 2 ? 1.0 : -1.0) * (Sim.Kids.Num() > 1 ? 1.0 : 0.0), 0.0);
			Pace = One.V;
			Lie = One.bFollows || One.X > -60.0 || FMath::Abs(One.V) > 6.0 ? 0.0 : Sim.IsSeen() ? 0.35 : 1.0;
			Squat = One.bDucks ? 1.0 : 0.0;
			// Menoleh ke layar kalau diam, dan ke arah jalannya kalau berjalan.
			Yaw = FMath::Abs(One.V) > 8.0 ? (One.V > 0.0 ? 0.0 : 180.0) : 62.0;
			Joy = Sim.Cat >= 0.0 ? 7.0 * FMath::Abs(FMath::Sin(Time * 9.0 + Index)) : One.bScared ? 3.0 * FMath::Abs(FMath::Sin(Time * 20.0)) : 0.0;
		}
		const FVector Was = Kid->GetComponentLocation() - Zero;
		const FVector Now = RdtMath::Ease(FVector(Was.X, Was.Y, 0.0), Goal, DeltaTime, 6.0).GetClampedToMaxSize(1.0e6);
		const FVector Step = (Now - FVector(Was.X, Was.Y, 0.0)).GetClampedToMaxSize(190.0 * DeltaTime + (Kid->IsVisible() ? 0.0 : 1.0e6));
		const double Speed = Step.Size2D() / FMath::Max(DeltaTime, 0.001f);
		Steps[Index] += Speed * 0.085 * DeltaTime;
		Yaws[Index] = RdtMath::Ease(FRotator(0.0, Yaws[Index], 0.0), FRotator(0.0, Speed > 25.0 && Mine < 0 ? Step.Rotation().Yaw : Yaw, 0.0), DeltaTime, 7.0f).Yaw;
		const double Gait = FMath::Min(1.0, Speed / 45.0), Sway = FMath::Sin(Steps[Index] * UE_DOUBLE_TWO_PI * 0.5);
		const double Nap = Lie * (Gait > 0.2 ? 0.0 : 1.0);
		// Terkantuk-kantuk duduk di tikar kalau belum dipanggil, dan jalannya seperti penguin.
		const FRotator Tip(-9.0 * Nap - 7.0 * Nap * FMath::Sin(Time * 0.9 + Index), Yaws[Index], 8.0 * Gait * Sway);
		const double Tall = 1.0 - 0.26 * Nap - 0.34 * Squat;
		Kid->SetWorldTransform(FTransform(Tip, Zero + FVector(Was.X, Was.Y, 0.0) + Step + FVector(0.0, 0.0, Joy + 3.0 * Gait * FMath::Abs(Sway)), FVector(1.0 + 0.10 * (1.0 - Tall), 1.0 + 0.10 * (1.0 - Tall), Tall) * (0.92 + 0.06 * (Index % 3))));
	}
	for (int32 Index = 0; Index < People.Num(); ++Index)
	{
		FRotator Turn = People[Index]->GetComponentRotation();
		Turn.Roll = 2.6 * FMath::Sin(Time * (Index == 3 ? 1.1 : 2.0) + Index);
		People[Index]->SetWorldRotation(Turn);
	}

	const bool bShade = bPlays && House->bShade && Kirana && !House->bSwapped;
	if (Kirana && !Shade->GetSkeletalMeshAsset())
	{
		Shade->SetSkeletalMesh(Kirana->GetMesh()->GetSkeletalMeshAsset());
		Shade->SetLeaderPoseComponent(Kirana->GetMesh());
		for (int32 Index = 0; Index < Shade->GetNumMaterials(); ++Index)
		{
			Shade->SetMaterial(Index, Dark);
		}
		ShadeHat = NewObject<UStaticMeshComponent>(this);
		ShadeHat->SetupAttachment(Shade);
		ShadeHat->SetStaticMesh(Kirana->GetGear()[0]->GetStaticMesh());
		ShadeHat->SetCollisionProfileName(TEXT("NoCollision"));
		ShadeHat->SetCastShadow(false);
		ShadeHat->bNeverDistanceCull = true;
		ShadeHat->RegisterComponent();
		AKiranaCharacter::FitGear(*ShadeHat, *Shade, 0);
		for (int32 Index = 0; Index < ShadeHat->GetNumMaterials(); ++Index)
		{
			ShadeHat->SetMaterial(Index, Dark);
		}
	}
	Shade->SetVisibility(bShade);
	if (ShadeHat)
	{
		ShadeHat->SetVisibility(bShade && Kirana && Kirana->HasGear());
		ShadeHat->SetRelativeTransform(Kirana ? Kirana->GetGear()[0]->GetRelativeTransform() : FTransform::Identity);
	}
	if (bShade)
	{
		// Gepeng di permukaan layar. Makin dekat ke lampu makin besar, dan condong ke arah jalannya.
		const double Size = FMath::Lerp(170.0, 860.0, Sim.Size) / 172.0;
		Shade->SetWorldTransform(FTransform(FRotator(-0.05 * Sim.ShadowSpeed, 180.0, 0.0), Zero + FVector(Sim.Shadow, ScreenY - 3.0, ScreenFoot), FVector(Size, 0.012, Size)));
	}
	Cat->SetVisibility(Sim.Cat >= 0.0);
	if (Sim.Cat >= 0.0)
	{
		const double Way = Sim.Cat / FBalaiSim::CatLong;
		Cat->SetWorldTransform(FTransform(FRotator(2.0 * FMath::Sin(Sim.Cat * 7.0), 0.0, 0.0), Zero + FVector(FMath::Lerp(-420.0, 1330.0, Way), ScreenY - 1.0, ScreenFoot - 14.0 + 8.0 * FMath::Abs(FMath::Sin(Sim.Cat * 7.0))), FVector(3.9, 1.0, 3.9)));
	}
}
