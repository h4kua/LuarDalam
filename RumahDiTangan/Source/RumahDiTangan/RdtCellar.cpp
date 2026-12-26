#include "RdtCellar.h"
#include "RdtMath.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "HouseCarried.h"
#include "HouseStateSubsystem.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "RdtBody.h"
#include "RdtCharacters.h"
#include "RdtGameMode.h"
#include "RdtPuffs.h"
#include "RdtSound.h"

namespace
{
	/** Cerobong bata di atap, cm rumah. */
	const FVector Chimney(340.0, -50.0, 590.0);
	/** Candela lampu matahari di gudang. */
	constexpr float SunGlare = 260.0f;
	/** Balon digantung sekian cm di atas bubungan rumah kecil. */
	const FVector Mouth(120.0, -20.0, 650.0);
	constexpr double TossLong = 0.5;
}

const FVector ARdtCellar::Windows[2] = {FVector(430.0, -236.0, 175.0), FVector(590.0, 0.0, 175.0)};

ARdtCellar* ARdtCellar::Find(const UWorld* World)
{
	for (ARdtCellar* Found : TActorRange<ARdtCellar>(World))
	{
		return Found;
	}
	return nullptr;
}

FVector ARdtCellar::GetChimney(const UHouseStateSubsystem& House)
{
	return House.House.IsValid() ? House.House->Tilted->GetComponentTransform().TransformPosition(Chimney) : FVector::ZeroVector;
}

UStaticMeshComponent* ARdtCellar::Add(const TCHAR* Mesh, bool bSolid)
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

ARdtCellar::ARdtCellar()
{
	PrimaryActorTick.bCanEverTick = true;
	// Setelah kedua tokoh bergerak, supaya payung dan balonnya tidak tertinggal satu gambar.
	PrimaryActorTick.TickGroup = TG_PostPhysics;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	RootComponent->SetMobility(EComponentMobility::Movable);
	for (TObjectPtr<UStaticMeshComponent>& Cap : Caps)
	{
		Cap = Add(TEXT("SM_JamurTopi"));
	}
	const TCHAR* Notes[] = {TEXT("SM_JamurNada_A"), TEXT("SM_JamurNada_B"), TEXT("SM_JamurNada_C")};
	const TCHAR* Drums[] = {TEXT("SM_Kentongan_A"), TEXT("SM_Kentongan_B"), TEXT("SM_Kentongan_C")};
	for (int32 Index = 0; Index < RdtCellar::Tones; ++Index)
	{
		Singers[Index] = Add(Notes[Index]);
		Bells[Index] = Add(Drums[Index], true);
	}
	for (TObjectPtr<UStaticMeshComponent>& Step : Steps)
	{
		Step = Add(TEXT("SM_JamurTangga"));
	}
	Salt = Add(TEXT("SM_ToplesGaram"));
	Grass = Add(TEXT("SM_Sereh"));
	for (TObjectPtr<UStaticMeshComponent>& Rope : Ropes)
	{
		Rope = Add(TEXT("SM_TanggaTali"));
	}
	Beam = Add(TEXT("SM_Sinar"));
	Pool = Add(TEXT("SM_SinarAlas"));
	Lamp = CreateDefaultSubobject<USpotLightComponent>(TEXT("Lampu"));
	Lamp->SetupAttachment(RootComponent);
	Lamp->SetAbsolute(true, true, true);
	Lamp->SetCastShadows(false);
	Lamp->SetVisibility(false);

	Hatch = Add(TEXT("SM_LubangGudang"));
	Lid = Add(TEXT("SM_TutupGudang"));
	LidLock = Add(TEXT("SM_Gembok"));
	Stove = Add(TEXT("SM_TungkuSup"), true);
	Broth = Add(TEXT("SM_KuahSup"));
	Fire = Add(TEXT("SM_Api"));
	Stalk = Add(TEXT("SM_SerehPotong"));
	Slices = Add(TEXT("SM_SerehIris"));
	Knife = Add(TEXT("SM_Pisau"));
	Fan = Add(TEXT("SM_KipasAnyam"));
	LeafIn = Add(TEXT("SM_DaunJeruk"));
	MarkIn = Add(TEXT("SM_SinarAlas"));
	for (TObjectPtr<UStaticMeshComponent>& Puff : Steam)
	{
		Puff = Add(TEXT("SM_KepulWangi"));
	}

	Tree = Add(TEXT("SM_PohonJeruk"), true);
	LeafOut = Add(TEXT("SM_DaunJeruk"));
	MarkOut = Add(TEXT("SM_SinarAlas"));
	UmbrellaOpen = Add(TEXT("SM_Payung"));
	UmbrellaShut = Add(TEXT("SM_PayungTutup"));

	Balloon = Add(TEXT("SM_BalonPerca"));
	for (TObjectPtr<UStaticMeshComponent>& Hoop : Hoops)
	{
		Hoop = Add(TEXT("SM_CincinWangi"));
	}
	Crow = Add(TEXT("SM_Gagak"));
	for (TObjectPtr<UStaticMeshComponent>& Wing : Wings)
	{
		Wing = Add(TEXT("SM_GagakSayap"));
	}
	Orange = Add(TEXT("SM_Kerikil"));
}

void ARdtCellar::BeginPlay()
{
	for (const TPair<UStaticMeshComponent*, FString>& Part : Wanted)
	{
		Part.Key->SetStaticMesh(RdtAsset::Mesh(*Part.Value));
	}
	Super::BeginPlay();
	const FVector Below = UHouseStateSubsystem::CellarOrigin, Kitchen = UHouseStateSubsystem::InteriorOrigin;
	Dice.Initialize(FMath::Rand());
	for (int32 Index = 0; Index < RdtCellar::Tones; ++Index)
	{
		Bells[Index]->SetWorldLocation(RdtCellar::Bells[Index]);
		Singers[Index]->SetWorldLocation(Below + RdtCellar::Singers[Index]);
	}
	Grass->SetWorldLocation(Below + RdtCellar::Grass);
	Hatch->SetWorldLocation(Kitchen + RdtCellar::Hatch);
	Stove->SetWorldLocation(Kitchen + RdtCellar::Stove);
	Tree->SetWorldLocation(RdtCellar::Tree);
	Orange->SetMaterial(0, RdtAsset::Material(TEXT("MI_Jeruk")));
	for (UStaticMeshComponent* Block : Blocks)
	{
		Block->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	}
	for (UStaticMeshComponent* Soft : {Beam.Get(), Pool.Get(), MarkIn.Get(), MarkOut.Get(), Fire.Get()})
	{
		Soft->SetCastShadow(false);
	}
	for (UStaticMeshComponent* Soft : Steam)
	{
		Soft->SetCastShadow(false);
	}
	for (UStaticMeshComponent* Soft : Hoops)
	{
		Soft->SetCastShadow(false);
		Soft->SetVisibility(false);
	}
	Lamp->SetIntensityUnits(ELightUnits::Candelas);
	Lamp->SetLightColor(FLinearColor(1.0f, 0.84f, 0.62f));
	Lamp->SetAttenuationRadius(1500.0f);
	Lamp->SetInnerConeAngle(6.0f);
	Lamp->SetOuterConeAngle(11.0f);
}

void ARdtCellar::Solid(UStaticMeshComponent& Part, bool bSolid)
{
	if (const FName Wants = bSolid ? TEXT("BlockAllDynamic") : TEXT("NoCollision"); Part.GetCollisionProfileName() != Wants)
	{
		Part.SetCollisionProfileName(Wants);
	}
}

void ARdtCellar::Glow(UStaticMeshComponent& Part, float Times)
{
	static const FName Name(TEXT("Nyala"));
	for (int32 Index = 0; Index < Part.GetNumMaterials(); ++Index)
	{
		UMaterialInterface* Shade = Part.GetMaterial(Index);
		UMaterialInstanceDynamic* Own = Cast<UMaterialInstanceDynamic>(Shade);
		if (!Own)
		{
			if (!Shade || !Shade->GetName().Contains(TEXT("Nyala")))
			{
				continue;
			}
			Own = Part.CreateAndSetMaterialInstanceDynamic(Index);
		}
		float Base = 0.0f;
		Own->Parent->GetScalarParameterValue(Name, Base);
		Own->SetScalarParameterValue(Name, Base * Times);
	}
}

void ARdtCellar::Knock(int32 Tone)
{
	Knocked[Tone] = 0.0;
	RdtAsset::Play(GetWorld(), FString::Printf(TEXT("kentongan%d"), Tone), 0.9f, FMath::FRandRange(0.99f, 1.01f));
	ARdtPuffs::Dust(GetWorld(), RdtCellar::Bells[Tone] + FVector(0.0, 24.0, 120.0), FVector(8.0, 4.0, 20.0), 4, 8.0f, 40.0f);
	GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Soup.HitBell(Tone);
}

void ARdtCellar::Toss(const FVector& From)
{
	TossTime = 0.0;
	TossFrom = From;
	RdtAsset::Play(GetWorld(), TEXT("lompat_damar"), 0.5f, 1.1f);
}

void ARdtCellar::RunRules(float DeltaTime)
{
	UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	FSoupSim& Soup = House->Soup;
	const ADamarCharacter* Damar = House->Damar.Get();
	const AKiranaCharacter* Kirana = House->Kirana.Get();
	if (!Damar || !Kirana)
	{
		return;
	}
	if (House->Beat == EStoryBeat::Balon)
	{
		House->Balloon.Advance(DeltaTime, House->Balloon.Steer);
		return;
	}
	if (House->Beat != EStoryBeat::Sup)
	{
		return;
	}
	if (Soup.Notes.Num() == 0 || (Soup.Round < RdtCellar::Rounds && Soup.Notes.Num() != FSoupSim::GetLength(Soup.Round)))
	{
		Soup.Compose(Dice);
	}
	const FVector Feet = House->GetKiranaFeet();
	int32 Standing = -1;
	for (int32 Index = 0; Index < RdtCellar::Caps; ++Index)
	{
		if (Kirana->IsOnGround() && Kirana->GetMovementBaseObject() == Caps[Index])
		{
			Standing = Index;
		}
	}
	// Rumahnya di atas kepala Damar, jadi jendela gudangnya ikut berputar bersamanya.
	Soup.Shine(House->bCellar && House->bCarried ? FSoupSim::LightAt(Damar->GetActorRotation().Yaw) : TOptional<double>(), Standing, DeltaTime);

	const bool bThere = House->bCellar && House->Mend.bParked && Soup.GetStage() == FSoupSim::EStage::Grass;
	const bool bHigh = Soup.Round == 0 ? Feet.X > 760.0 && Feet.Z > 200.0 : Feet.Z > RdtCellar::Steps[FMath::Min(Soup.Round, RdtCellar::Rounds) - 1].Z - 20.0;
	Soup.AdvanceSong(DeltaTime, bThere && bHigh);

	Soup.AdvanceLeaf(DeltaTime, FVector2D(GetChimney(*House)), Feet, !House->IsAway());
	Soup.AdvanceCook(DeltaTime, House->Tilt);
}

void ARdtCellar::ShowCellar(float DeltaTime)
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FSoupSim& Soup = House->Soup;
	const FVector Below = UHouseStateSubsystem::CellarOrigin;
	for (int32 Index = 0; Index < RdtCellar::Caps; ++Index)
	{
		const FSoupSim::FCap& Cap = Soup.Caps[Index];
		Bloom[Index] = RdtMath::Ease(Bloom[Index], Cap.bOpen ? 1.0 : 0.0, double(DeltaTime), 8.0);
		// Bergetar dulu sebelum menguncup, dan menggeliat saat mulai hangat.
		const double Warn = Cap.bOpen && Cap.Left < 2.2 ? 0.05 * FMath::Abs(FMath::Sin(Time * 12.0)) : 0.0;
		const double Warm = 0.10 * FMath::Sin(FMath::Clamp(Cap.Warm / FSoupSim::WarmTime, 0.0, 1.0) * UE_DOUBLE_PI);
		const double Wide = FMath::Lerp(0.36 + Warm, 1.0, Bloom[Index]) - Warn;
		Caps[Index]->SetWorldTransform(FTransform(FRotator(0.0, Index * 47.0, (1.0 - Bloom[Index]) * 5.0 * FMath::Sin(Time * 1.4 + Index)), Below + RdtCellar::CapSpots[Index] - FVector(0.0, 0.0, 10.0 * (1.0 - Bloom[Index])), FVector(Wide, Wide, FMath::Lerp(1.25, 1.0, Bloom[Index]))));
		Glow(*Caps[Index], float(0.5 + 1.9 * Bloom[Index]));
		Solid(*Caps[Index], Cap.bOpen);
	}
	for (int32 Index = 0; Index < RdtCellar::Tones; ++Index)
	{
		Sung[Index] = RdtMath::Ease(Sung[Index], Soup.GetSinger() == Index || Soup.GetSinger() == FSoupSim::Clap ? 1.0 : 0.0, double(DeltaTime), 14.0);
		const double Hum = Sung[Index] * (1.0 + 0.25 * FMath::Sin(Time * 30.0));
		Singers[Index]->SetWorldTransform(FTransform(FRotator(0.0, 0.0, 2.0 * FMath::Sin(Time * 1.6 + Index * 2.0)), Below + RdtCellar::Singers[Index] + FVector(0.0, 10.0 * Hum, 0.0), FVector(1.0 + 0.14 * Hum, 1.0 + 0.35 * Hum, 1.0 + 0.14 * Hum)));
		Glow(*Singers[Index], float(1.0 + 34.0 * Sung[Index]));
	}
	for (int32 Index = 0; Index < RdtCellar::Rounds; ++Index)
	{
		const bool bUp = Soup.Round > Index;
		Grown[Index] = RdtMath::Ease(Grown[Index], bUp ? 1.0 : 0.0, double(DeltaTime), 5.0);
		const double Pop = 1.0 + 0.12 * FMath::Sin(Grown[Index] * UE_DOUBLE_PI);
		// Belum tumbuh pun kuncupnya sudah terlihat di dinding, jadi pemain tahu akan ada tangga.
		const double Size = FMath::Lerp(0.22, 1.0, Grown[Index]) * Pop;
		Steps[Index]->SetWorldTransform(FTransform(FQuat::Identity, Below + RdtCellar::Steps[Index] + FVector(0.0, -78.0 * (1.0 - Size), 0.0), FVector(Size)));
		Solid(*Steps[Index], bUp && Grown[Index] > 0.6);
	}
	Salt->SetVisibility(!Soup.bSalt);
	Salt->SetWorldTransform(FTransform(FRotator(0.0, 12.0 * FMath::Sin(Time * 0.8), 0.0), Below + RdtCellar::Salt + FVector(0.0, 0.0, 2.0 + 2.0 * FMath::Sin(Time * 2.0))));
	Grass->SetVisibility(!Soup.bGrass);
	Grass->SetWorldRotation(FRotator(0.0, 0.0, 2.5 * FMath::Sin(Time * 1.7)));

	const FVector RopeSpots[] = {FVector(RdtCellar::Climb.X, RdtCellar::Climb.Y, 300.0), RdtCellar::Rope, FVector(560.0, -380.0, RdtCellar::Grass.Z)};
	const bool bDown[] = {true, Soup.bSalt, Soup.bGrass};
	for (int32 Index = 0; Index < 3; ++Index)
	{
		RopeDrop[Index] = FMath::FInterpConstantTo(RopeDrop[Index], bDown[Index] ? 1.0 : 0.0, double(DeltaTime), 1.4);
		Ropes[Index]->SetVisibility(RopeDrop[Index] > 0.02);
		const double Long = (RdtCellar::High - 4.0 - RopeSpots[Index].Z) / 318.0 * FMath::InterpEaseOut(0.0, 1.0, RopeDrop[Index], 2.0);
		Ropes[Index]->SetWorldTransform(FTransform(FRotator(0.0, 0.0, 1.8 * FMath::Sin(Time * 1.5 + Index)), Below + FVector(RopeSpots[Index].X, RopeSpots[Index].Y, RdtCellar::High - 4.0), FVector(1.0, 1.0, FMath::Max(0.05, Long))));
	}

	// Matahari sore masuk lewat jendela kecil dan bergeser mengikuti arah hadap Damar.
	const bool bSun = Soup.Light.IsSet() && FMath::Abs(*Soup.Light) < RdtCellar::LX - 60.0;
	if (bSun)
	{
		SunAt = SunShine < 0.05 ? *Soup.Light : RdtMath::Ease(SunAt, *Soup.Light, double(DeltaTime), 20.0);
	}
	SunShine = RdtMath::Ease(SunShine, bSun ? 1.0 : 0.0, double(DeltaTime), 8.0);
	const bool bShow = SunShine > 0.03 && House->bCellar;
	Beam->SetVisibility(bShow);
	Lamp->SetVisibility(bShow);
	Pool->SetVisibility(bShow);
	if (bShow)
	{
		const FVector From = RdtCellar::Window;
		const FVector To(SunAt, 0.0, RdtCellar::CapSpots[0].Z + 4.0);
		const FVector Along = To - From;
		Beam->SetWorldTransform(FTransform(Along.ToOrientationQuat(), Below + From, FVector(Along.Size() / 100.0, 1.5 * SunShine, 1.5 * SunShine)));
		Lamp->SetWorldLocationAndRotation(Below + From + Along.GetSafeNormal() * 30.0, Along.ToOrientationQuat());
		Lamp->SetIntensity(float(SunGlare * SunShine));
		// Tapak cahayanya jatuh di topi jamur kalau tepat, dan di lantai kalau meleset.
		double Ground = 3.0;
		FVector2D Spot = FVector2D(From + Along * ((From.Z - 3.0) / (From.Z - To.Z)));
		for (int32 Index = 0; Index < RdtCellar::Caps; ++Index)
		{
			if (FMath::Abs(SunAt - RdtCellar::CapSpots[Index].X) < FSoupSim::LightReach)
			{
				Ground = RdtCellar::CapSpots[Index].Z + 6.0;
				Spot = FVector2D(SunAt, RdtCellar::CapSpots[Index].Y);
			}
		}
		Pool->SetVisibility(FMath::Abs(Spot.Y) < RdtCellar::LY - 40.0);
		Pool->SetWorldTransform(FTransform(FQuat::Identity, Below + FVector(Spot, Ground), FVector(1.3 * SunShine)));
	}
}

void ARdtCellar::ShowKitchen(float DeltaTime)
{
	UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FSoupSim& Soup = House->Soup;
	const FVector Kitchen = UHouseStateSubsystem::InteriorOrigin;
	{
		// Tutupnya terbuka selama gudangnya masih dibutuhkan, lalu menutup lagi supaya tidak ada lubang yang tertinggal.
		const FSoupSim& Below = House->Soup;
		const bool bWants = House->Beat == EStoryBeat::Sup && Below.bHatch && (!Below.bGrass || House->bCellar);
		const double Before = LidOpen;
		LockTime = LockTime < 0.0 ? (Below.bHatch ? 0.0 : -1.0) : LockTime + DeltaTime;
		LidOpen = FMath::FInterpConstantTo(LidOpen, bWants && LockTime > 0.55 ? 1.0 : 0.0, double(DeltaTime), bWants ? 1.5 : 2.6);
		if (LidOpen != Before && (Before == 0.0 || LidOpen == 0.0 || LidOpen == 1.0))
		{
			RdtAsset::Play(GetWorld(), Before == 0.0 ? TEXT("derit_halus1") : TEXT("bentur_kayu0"), 0.7f, 0.8f);
		}
		Lid->SetWorldTransform(FTransform(FRotator(0.0, 0.0, -104.0 * FMath::InterpEaseInOut(0.0, 1.0, LidOpen, 2.0)), Kitchen + RdtCellar::Hatch + FVector(0.0, -46.0, 6.0)));
		// Gemboknya melompat lepas lalu menggelinding ke samping.
		const double Fly = FMath::Clamp(LockTime / 0.6, 0.0, 1.0);
		LidLock->SetWorldTransform(FTransform(FRotator(90.0, 260.0 * Fly, 0.0), Kitchen + RdtCellar::Hatch + FVector(62.0 * Fly, 34.0 + 30.0 * Fly, FMath::Lerp(17.0, 5.0, Fly) + 46.0 * FMath::Sin(Fly * UE_DOUBLE_PI)), FVector(0.13)));
		LidLock->SetVisibility(LockTime < 2.4);
	}
	{
		// Batang serehnya memendek dari kiri, irisannya menumpuk di sebelahnya, lalu semuanya pindah ke panci.
		const double Done = double(Soup.Slices) / FSoupSim::SlicesNeeded;
		const bool bOnBoard = Soup.bGrass && !House->bCellar && Soup.Added < 2;
		CutShown = RdtMath::Ease(CutShown, Done, double(DeltaTime), 16.0);
		const FVector Board = Kitchen + RdtCellar::Board;
		const double Edge = FMath::Lerp(-8.0, 13.0, CutShown);
		Stalk->SetVisibility(bOnBoard && CutShown < 0.98);
		Stalk->SetWorldTransform(FTransform(FQuat::Identity, Board + FVector(Edge, 0.0, 0.0), FVector(FMath::Max(0.02, 1.0 - CutShown), 1.0, 1.0)));
		Slices->SetVisibility(bOnBoard && Soup.Slices > 0);
		Slices->SetWorldTransform(FTransform(FQuat::Identity, Board + FVector(-13.0, 1.0, 0.0), FVector(0.45 + 0.55 * FMath::Sqrt(CutShown), 0.45 + 0.55 * FMath::Sqrt(CutShown), 0.25 + 0.75 * CutShown)));
		// Pisaunya ikut tangan Kirana: turun cepat, naik pelan. Kalau tidak dipakai ia tergeletak di pinggir talenan.
		const AKiranaCharacter* Cook = House->Kirana.Get();
		const double Cut = Cook ? Cook->GetCut() : -1.0;
		KnifeUp = RdtMath::Ease(KnifeUp, Cut >= 0.0 ? 1.0 : 0.0, double(DeltaTime), 12.0);
		const FTransform Rests(FRotator(0.0, 8.0, 90.0), Board + FVector(-2.0, 6.0, 0.9));
		const FTransform Works(FRotator(-16.0 * RdtCellar::Lift(Cut), -90.0, 0.0), Board + FVector(Edge, 9.0, 0.3 + 5.5 * RdtCellar::Lift(Cut)));
		FTransform Blade;
		Blade.Blend(Rests, Works, KnifeUp);
		Knife->SetWorldTransform(Blade);
		// Kipas anyaman terselip di samping tungku, lalu ikut tangan kanannya selama dipakai mengipasi.
		FanUp = RdtMath::Ease(FanUp, Cook && Cook->GetFanAge() < 0.55 ? 1.0 : 0.0, double(DeltaTime), FanUp > 0.5 ? 12.0 : 26.0);
		const FTransform Hangs(FRotator(82.0, 90.0, 0.0), Kitchen + RdtCellar::Stove + FVector(44.0, 14.0, 34.0));
		FTransform Swats = Hangs;
		if (Cook)
		{
			const double Wave = FMath::Sin(FMath::Min(Cook->GetFanAge(), 0.3) / 0.3 * UE_DOUBLE_TWO_PI);
			Swats = FTransform(FRotator(24.0 * Wave, Cook->GetActorRotation().Yaw, 90.0 * 0.0), Cook->GetBody()->GetGripSpot(1, 1.2));
		}
		FTransform Fanned;
		Fanned.Blend(Hangs, Swats, FanUp);
		Fan->SetWorldTransform(Fanned);
	}
	const FVector Pot = Kitchen + RdtCellar::Stove + FVector(0.0, 0.0, RdtCellar::PotTop);
	const bool bHeating = Soup.IsCooking() || (House->Beat == EStoryBeat::Balon && !House->Balloon.bLanded);
	const double Heat = House->Beat == EStoryBeat::Balon ? House->Balloon.Heat : Soup.Heat;
	Broth->SetVisibility(Soup.Added > 0);
	Broth->SetWorldTransform(FTransform(FRotator(1.5 * FMath::Sin(Time * 3.0), Soup.StirAngle * 57.3 + Time * 8.0, 1.5 * FMath::Cos(Time * 2.6)), Pot - FVector(0.0, 0.0, 22.0 - 5.0 * Soup.Added + 0.8 * FMath::Sin(Time * 5.0) * Heat)));
	Fire->SetVisibility(bHeating);
	const double Lick = (0.45 + 0.8 * Heat) * (1.0 + 0.10 * FMath::Sin(Time * 17.0) + 0.06 * FMath::Sin(Time * 29.0));
	Fire->SetWorldTransform(FTransform(FRotator(0.0, 30.0 * FMath::Sin(Time * 3.0), 0.0), Kitchen + RdtCellar::Stove + FVector(0.0, 0.0, 14.0), FVector(0.85 + 0.25 * Heat, 0.85 + 0.25 * Heat, Lick)));

	// Uap wangi: tiga kepul di atas panci, tiga lagi keluar dari cerobong rumah kecil.
	for (int32 Index = 0; Index < 6; ++Index)
	{
		const bool bOut = Index >= 3;
		const double Phase = FMath::Frac(Time * 0.38 + Index * 0.333);
		const double Thick = bHeating ? FMath::Clamp(Heat * 1.3, 0.0, 1.0) : Soup.bCooked && House->Beat == EStoryBeat::Sup ? 1.0 : 0.0;
		Steam[Index]->SetVisibility(Thick > 0.05 && !(bOut && House->Beat == EStoryBeat::Balon));
		const double Size = FMath::Sin(Phase * UE_DOUBLE_PI) * Thick;
		const FVector Drift(9.0 * FMath::Sin(Time * 1.3 + Index * 2.0), 7.0 * FMath::Cos(Time * 1.1 + Index), 0.0);
		Steam[Index]->SetWorldTransform(FTransform(FRotator(0.0, Time * 30.0 + Index * 80.0, 0.0), bOut ? GetChimney(*House) + Drift * 0.5 + FVector(0.0, 0.0, 58.0 * Phase) : Pot + Drift + FVector(0.0, 0.0, 120.0 * Phase), FVector(FMath::Max(0.01, (bOut ? 0.42 : 0.8) * Size))));
	}

	const bool bLeaf = Soup.Leaf == FSoupSim::ELeaf::Inside;
	LeafIn->SetVisibility(bLeaf);
	MarkIn->SetVisibility(bLeaf);
	if (bLeaf)
	{
		LeafIn->SetWorldTransform(FTransform(FRotator(14.0 * FMath::Sin(Time * 3.4), Time * 46.0, 24.0 * FMath::Sin(Time * 2.9)), Kitchen + Soup.GetLeafInside(), FVector(0.95)));
		MarkIn->SetWorldTransform(FTransform(FQuat::Identity, Kitchen + FVector(Soup.Land, 3.0), FVector(0.9 + 0.08 * FMath::Sin(Time * 6.0))));
	}

	if (House->Beat != EStoryBeat::Balon)
	{
		return;
	}
	// Angin masuk dari jendela yang terbuka.
	for (int32 Index = 0; Index < 2; ++Index)
	{
		WindWait[Index] -= DeltaTime;
		if (House->Balloon.bOpen[Index] && WindWait[Index] < 0.0)
		{
			WindWait[Index] = 0.14;
			const FVector In = Index == 0 ? FVector(0.0, 60.0, 0.0) : FVector(-60.0, 0.0, 0.0);
			ARdtPuffs::Dust(GetWorld(), Kitchen + Windows[Index] + In * FMath::FRandRange(0.2, 1.6), FVector(30.0, 30.0, 26.0), 2, 15.0f, 130.0f);
			House->Jolt += FVector(FMath::FRandRange(-0.6, 0.6), FMath::FRandRange(-0.6, 0.6), 0.0);
		}
	}
}

void ARdtCellar::ShowYard(float DeltaTime)
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FSoupSim& Soup = House->Soup;
	for (int32 Index = 0; Index < RdtCellar::Tones; ++Index)
	{
		Knocked[Index] += DeltaTime;
		const double Swing = 11.0 * FMath::Exp(-3.2 * Knocked[Index]) * FMath::Sin(Knocked[Index] * 19.0);
		Bells[Index]->SetWorldRotation(FRotator(0.0, 0.0, Swing));
		// Yang sudah dipukul benar menyala sampai lagunya selesai.
		Glow(*Bells[Index], float(1.0 + 20.0 * FMath::Exp(-3.0 * Knocked[Index])));
	}
	TreeTime += DeltaTime;
	const double Shake = FMath::Exp(-2.4 * TreeTime);
	Tree->SetWorldTransform(FTransform(FRotator(4.0 * Shake * FMath::Sin(TreeTime * 23.0), 0.0, 5.0 * Shake * FMath::Sin(TreeTime * 19.0)), RdtCellar::Tree, FVector(1.0, 1.0, 1.0 - 0.03 * Shake * FMath::Abs(FMath::Sin(TreeTime * 23.0)))));

	const bool bLeaf = Soup.Leaf == FSoupSim::ELeaf::Outside;
	LeafOut->SetVisibility(bLeaf);
	MarkOut->SetVisibility(bLeaf);
	if (bLeaf)
	{
		// Masuk ke cerobong selebar beberapa senti: daunnya mengecil di ujung jatuhnya.
		const double Near = FMath::Clamp((FSoupSim::OutsideTime - Soup.LeafTime) / 0.5, 0.35, 1.0);
		LeafOut->SetWorldTransform(FTransform(FRotator(16.0 * FMath::Sin(Time * 3.1), Time * 52.0, 28.0 * FMath::Sin(Time * 3.4)), Soup.GetLeafOutside(), FVector(0.46 * Near)));
		const bool bUnder = FVector2D::Distance(Soup.Drop, FVector2D(GetChimney(*House))) < FSoupSim::ChimneyReach;
		MarkOut->SetWorldTransform(FTransform(FQuat::Identity, FVector(Soup.Drop, 5.0), FVector((bUnder ? 1.15 : 0.95) + 0.07 * FMath::Sin(Time * 6.0))));
	}
}

void ARdtCellar::ShowUmbrella(float DeltaTime)
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const AKiranaCharacter* Kirana = House->Kirana.Get();
	const FVector Below = UHouseStateSubsystem::CellarOrigin;
	if (!House->Soup.bUmbrella)
	{
		// Masih di tempat payung, menunggu diambil.
		UmbrellaOpen->SetVisibility(false);
		UmbrellaShut->SetVisibility(House->Beat <= EStoryBeat::Sup);
		UmbrellaShut->SetWorldTransform(FTransform(FRotator(5.0, 30.0, 6.0 + 2.0 * FMath::Sin(Time * 1.6)), Below + RdtCellar::Stand + FVector(0.0, 0.0, 8.0)));
		return;
	}
	const bool bMine = Kirana && House->Beat <= EStoryBeat::Balon && Kirana->GetMesh()->IsVisible() && !House->bTiny;
	const EUmbrella Use = Kirana ? Kirana->GetUmbrella() : EUmbrella::Shut;
	Open = RdtMath::Ease(Open, Use == EUmbrella::Shut ? 0.0 : 1.0, double(DeltaTime), 16.0);
	UmbrellaOpen->SetVisibility(bMine && Open > 0.15);
	UmbrellaShut->SetVisibility(bMine && Open <= 0.15);
	if (!bMine)
	{
		return;
	}
	const FRotator Facing(0.0, Kirana->GetActorRotation().Yaw, 0.0);
	if (Open <= 0.15)
	{
		// Terselip miring di punggung, di samping bantalnya.
		const FVector Spine = Kirana->GetMesh()->GetSocketLocation(TEXT("spine_04"));
		UmbrellaShut->SetWorldTransform(FTransform(FRotator(0.0, 0.0, 28.0), FVector(-30.0, 30.0, -58.0)) * FTransform(Facing, Spine));
		return;
	}
	const FVector Hand = (Kirana->GetBody()->GetGripSpot(0, -1.0) + Kirana->GetBody()->GetGripSpot(1, -1.0)) * 0.5;
	const FVector Flat = Kirana->GetVelocity() * FVector(1.0, 1.0, 0.0);
	const FVector Tip = Facing.UnrotateVector(Flat) / 350.0;
	const double Wide = Open * (1.0 + 0.03 * FMath::Sin(Time * 9.0));
	if (Use == EUmbrella::Bowl || (Use == EUmbrella::Shut && House->Beat == EStoryBeat::Sup && !House->bCellar))
	{
		// Terbalik jadi mangkuk: ujungnya disangga kedua tangan.
		UmbrellaOpen->SetWorldTransform(FTransform(FRotator(180.0 + 5.0 * Tip.X, 0.0, 5.0 * Tip.Y), FVector(0.0, 0.0, 102.0)) * FTransform(Facing, Hand, FVector(Wide, Wide, 1.0)));
		return;
	}
	const FVector Grip = Kirana->GetBody()->GetGripSpot(1, 1.9);
	UmbrellaOpen->SetWorldTransform(FTransform(FRotator(-9.0 * Tip.X, 0.0, 9.0 * Tip.Y + 3.0 * FMath::Sin(Time * 3.0)), FVector::ZeroVector, FVector(Wide, Wide, 1.0)) * FTransform(Facing, Grip));
}

void ARdtCellar::ShowBalloon(float DeltaTime)
{
	UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FBalloonSim& Sky = House->Balloon;
	const AHouseCarried* Carried = House->House.Get();
	const bool bUp = House->Beat == EStoryBeat::Balon && !Sky.bLanded;
	Swell = FMath::FInterpConstantTo(Swell, bUp ? 1.0 : 0.0, double(DeltaTime), bUp ? 0.32 : 0.7);
	Balloon->SetVisibility(Swell > 0.02 && Carried);
	if (Swell > 0.02 && Carried)
	{
		// Mengembang tersentak-sentak, lalu berdenyut mengikuti api di dapur.
		const double Beat = FMath::Clamp(Swell + 0.05 * FMath::Sin(Swell * 22.0) * (1.0 - Swell), 0.02, 1.1);
		const double Fat = Beat * (0.90 + 0.16 * Sky.Heat + 0.012 * FMath::Sin(Time * 6.0)) * 1.25;
		const FTransform Roof = Carried->Tilted->GetComponentTransform();
		Drape = RdtMath::Ease(Drape, -Sky.SideSpeed * 0.05, double(DeltaTime), 3.0);
		const double Yaw = House->Damar.IsValid() ? House->Damar->GetActorRotation().Yaw : 0.0;
		const double Peck = Sky.Crow == FBalloonSim::ECrow::Pecking ? 2.5 * FMath::Sin(Time * 24.0) : 0.0;
		Balloon->SetWorldTransform(FTransform(FRotator(-5.0 + Peck, Yaw, Drape + 2.0 * FMath::Sin(Time * 1.1)), Roof.TransformPosition(Mouth), FVector(Fat, Fat, FMath::Lerp(0.35, 1.0, Beat) * 1.25)));
	}

	for (int32 Index = 0; Index < UE_ARRAY_COUNT(Hoops); ++Index)
	{
		const bool bHas = House->Beat == EStoryBeat::Balon && Sky.Rings.IsValidIndex(Index);
		if (!bHas)
		{
			HoopTime[Index] = 0.0;
			Hoops[Index]->SetVisibility(false);
			continue;
		}
		const FBalloonSim::FRing& Ring = Sky.Rings[Index];
		HoopTime[Index] = Ring.bPassed ? HoopTime[Index] + DeltaTime : 0.0;
		const double Gone = FMath::Clamp(HoopTime[Index] / 0.45, 0.0, 1.0);
		Hoops[Index]->SetVisibility(Gone < 1.0 && Sky.bFlying && Ring.Along < Sky.Along + 4200.0);
		// Yang tertangkap mekar lalu lenyap, yang lewat hanya mengecil.
		const double Size = 1.35 * (Ring.bTaken ? 1.0 + 0.8 * Gone : 1.0 - Gone) * (1.0 + 0.04 * FMath::Sin(Time * 4.0 + Index));
		Hoops[Index]->SetWorldTransform(FTransform(FRotator(0.0, Sky.WayAt(Ring.Along).Rotation().Yaw, Time * 40.0), Sky.GetRing(Ring) + FVector(0.0, 0.0, 60.0), FVector(FMath::Max(0.02, Size))));
	}
	MoveCrow(DeltaTime);
}

void ARdtCellar::MoveCrow(float DeltaTime)
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FBalloonSim& Sky = House->Balloon;
	const bool bShow = House->Beat == EStoryBeat::Balon && Sky.bFlying && Sky.Crow != FBalloonSim::ECrow::Away;
	Crow->SetVisibility(bShow);
	for (UStaticMeshComponent* Wing : Wings)
	{
		Wing->SetVisibility(bShow);
	}
	if (TossTime >= 0.0)
	{
		TossTime += DeltaTime;
	}
	Orange->SetVisibility(TossTime >= 0.0 && bShow);
	if (!bShow)
	{
		TossTime = -1.0;
		return;
	}
	const FVector Way = Sky.WayAt(Sky.Along), Side(-Way.Y, Way.X, 0.0);
	const double Sign = Sky.CrowsDone % 2 ? 1.0 : -1.0;
	// Bertengger di sisi balon yang terlihat dari kamera Damar.
	const FVector Perch = Balloon->GetComponentLocation() + Side * Sign * 62.0 - Way * 46.0 + FVector(0.0, 0.0, 62.0);
	double Flap = 1.0;
	FVector Goal = Perch;
	double Nod = 0.0;
	if (Sky.Crow == FBalloonSim::ECrow::Coming)
	{
		const double T = FMath::SmoothStep(0.0, 1.0, Sky.CrowTime / FBalloonSim::ComeTime);
		Goal = Perch + (Side * Sign * 620.0 + Way * 520.0 + FVector(0.0, 0.0, 260.0)) * (1.0 - T);
	}
	else if (Sky.Crow == FBalloonSim::ECrow::Pecking)
	{
		Flap = 0.25;
		Nod = -30.0 * FMath::Max(0.0, FMath::Sin(Time * 12.0));
	}
	else
	{
		const double T = FMath::Max(0.0, Sky.CrowTime - 0.35) / 1.2;
		Goal = Perch + (Side * Sign * 900.0 + FVector(0.0, 0.0, 420.0)) * T * T;
	}
	const FVector Move = Goal - CrowSpot;
	CrowSpot = Goal;
	const FVector Look = Sky.Crow == FBalloonSim::ECrow::Pecking ? -Side * Sign : Sky.Crow == FBalloonSim::ECrow::Coming ? -Side * Sign - Way * 0.6 : Side * Sign;
	CrowYaw += FMath::Clamp(FRotator::NormalizeAxis(Look.Rotation().Yaw - CrowYaw), -420.0 * DeltaTime, 420.0 * DeltaTime);
	const double Beat = FMath::Sin(Time * 21.0);
	const FTransform Body(FRotator(Nod, CrowYaw, 0.0), Goal + FVector(0.0, 0.0, Flap * 5.0 * FMath::Cos(Time * 21.0)), FVector(1.25));
	Crow->SetWorldTransform(Body);
	for (int32 Index = 0; Index < 2; ++Index)
	{
		const double Hand = Index ? -1.0 : 1.0;
		const FQuat Fold(FVector::ZAxisVector, FMath::DegreesToRadians(Hand * 74.0 * (1.0 - Flap)));
		const FQuat Lift(FVector::XAxisVector, FMath::DegreesToRadians(Hand * (Flap * (12.0 + 48.0 * Beat) - 26.0 * (1.0 - Flap))));
		Wings[Index]->SetWorldTransform(FTransform(Lift * Fold, FVector(4.0, Hand * 11.0, 29.0), FVector(1.0, Hand, 1.0)) * Body);
	}
	if (TossTime >= 0.0)
	{
		// Jeruknya melengkung ke paruh gagak, lalu dibawa pergi.
		const double T = FMath::Min(1.0, TossTime / TossLong);
		const FVector Beak = Body.TransformPosition(FVector(34.0, 0.0, 26.0));
		Orange->SetWorldTransform(FTransform(FRotator(Time * 300.0, 0.0, 0.0), FMath::Lerp(TossFrom, Beak, T) + FVector(0.0, 0.0, 60.0 * FMath::Sin(T * UE_DOUBLE_PI)), FVector(1.5)));
	}
}

void ARdtCellar::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	Time += DeltaTime;
	const ARdtGameMode* Game = GetWorld()->GetAuthGameMode<ARdtGameMode>();
	if (Game && !Game->GetScene() && !Game->GetPhoto())
	{
		RunRules(DeltaTime);
	}
	ShowCellar(DeltaTime);
	ShowKitchen(DeltaTime);
	ShowYard(DeltaTime);
	ShowUmbrella(DeltaTime);
	ShowBalloon(DeltaTime);
}
