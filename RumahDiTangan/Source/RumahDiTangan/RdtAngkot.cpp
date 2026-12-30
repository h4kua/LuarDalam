#include "RdtAngkot.h"
#include "Components/AudioComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "HouseCarried.h"
#include "HouseStateSubsystem.h"
#include "RdtCharacters.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "OutsideView.h"
#include "RdtMath.h"
#include "RdtPuffs.h"
#include "RdtSound.h"

namespace
{
	const FVector& Zero = UHouseStateSubsystem::AngkotOrigin;
	constexpr double Bend = 4000.0;
	constexpr int32 BendCount = 5;
	const FVector Hubs[] = {FVector(140.0, -74.0, 40.0), FVector(140.0, 74.0, 40.0), FVector(-140.0, -74.0, 40.0), FVector(-140.0, 74.0, 40.0)};
	/** Tengah rumah di atapnya. */
	constexpr double HouseX = -18.0;
}

ARdtAngkot* ARdtAngkot::Find(const UWorld* World)
{
	for (ARdtAngkot* Found : TActorRange<ARdtAngkot>(World))
	{
		return Found;
	}
	return nullptr;
}

ARdtAngkot* ARdtAngkot::Build(UWorld* World)
{
	if (ARdtAngkot* Found = Find(World))
	{
		return Found;
	}
	ARdtAngkot* Made = World->SpawnActor<ARdtAngkot>();
	AOutsideView::Join(*Made);
	return Made;
}

ARdtAngkot::ARdtAngkot()
{
	Origin = Zero;
	Ride = Road = FTransform(Zero);
	// Badannya harus sudah di tempat sebelum penumpangnya diletakkan.
	PrimaryActorTick.TickGroup = TG_PrePhysics;
}

FVector ARdtAngkot::GetKnot(int32 Rope)
{
	return Rope == 0 ? FVector(HouseX, -38.0, Roof + 4.0) : Rope == 2 ? FVector(HouseX, 38.0, Roof + 4.0) : FVector(HouseX - 42.0, 0.0, Roof + 4.0);
}

FTransform ARdtAngkot::GetSeat() const
{
	const FAngkotSim& Sim = GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Angkot;
	const FVector2D Off = Sim.Stage == EAngkotStage::Ropes ? Sim.GetShift() : FVector2D::ZeroVector;
	// Jendela depannya menghadap ke arah jalan.
	return FTransform(FRotator(-9.0 * Off.Y, -90.0, 0.0).Quaternion(), FVector(HouseX - 13.0 * Off.Y, 17.0 * Off.X, Roof + 1.0 - AHouseCarried::Foundation * UHouseStateSubsystem::HouseScale))
		* FTransform(FQuat(FVector::XAxisVector, FMath::DegreesToRadians(-9.0 * Off.X))) * Ride;
}

UStaticMeshComponent* ARdtAngkot::Loose(const TCHAR* Mesh) { return Put(Mesh, FTransform(Zero), true); }

void ARdtAngkot::BeginPlay()
{
	Super::BeginPlay();
	Car = Loose(TEXT("SM_Angkot"));
	Car->ComponentTags.Add(TEXT("Jendela"));
	for (int32 Index = 0; Index < 4; ++Index)
	{
		Wheels.Add(Loose(TEXT("SM_RodaAngkot")));
	}
	FRandomStream Dice(41);
	const TCHAR* const Kinds[] = {TEXT("SM_Pohon_A"), TEXT("SM_Pohon_B"), TEXT("SM_Semak_A"), TEXT("SM_Semak_B"), TEXT("SM_Ilalang"), TEXT("SM_Pakis"), TEXT("SM_Rumput_A")};
	const int32 Grass = UE_ARRAY_COUNT(Kinds) - 1;
	for (int32 Index = 0; Index < BendCount; ++Index)
	{
		UStaticMeshComponent* Ground = Loose(TEXT("SM_JalanAtas"));
		Pieces.Add(Ground);
		USceneComponent* Root = NewObject<USceneComponent>(this);
		Root->SetMobility(EComponentMobility::Movable);
		Root->SetupAttachment(RootComponent);
		Root->SetAbsolute(true, true, true);
		Root->RegisterComponent();
		Bends.Add(Root);
		for (int32 Kind = 0; Kind <= Grass; ++Kind)
		{
			TArray<FTransform> Spots;
			const int32 Count = Kind < 2 ? 14 : Kind < 4 ? 22 : Kind < Grass ? 46 : 150;
			for (int32 Plant = 0; Plant < Count; ++Plant)
			{
				const bool bLeft = Dice.FRand() < 0.55;
				const double Off = Kind < 2 ? Dice.FRandRange(560.0, 2600.0) : Kind < 4 ? Dice.FRandRange(420.0, 1500.0) : Kind < Grass ? Dice.FRandRange(330.0, 760.0) : Dice.FRandRange(310.0, 900.0), Y = bLeft ? -Off : Off;
				const double Out = FMath::Max(0.0, Off - 420.0);
				// Sama dengan rumus lereng di jalan(), Tools/buat_balai.py, tanpa gelombang kecilnya.
				const double Z = bLeft ? 900.0 * (1.0 - FMath::Exp(-Out / 900.0)) + 0.16 * Out : -1500.0 * (1.0 - FMath::Exp(-FMath::Pow(Out / 1300.0, 1.2))) + 0.10 * Out;
				Spots.Add(FTransform(FRotator(0.0, Dice.FRandRange(0.0, 360.0), 0.0), FVector(Dice.FRandRange(0.0, Bend), Y, Z - (Kind < 2 ? 40.0 : Kind < 4 ? 22.0 : 4.0)), FVector(Dice.FRandRange(0.8, 1.5))));
			}
			UInstancedStaticMeshComponent* Plants = NewObject<UInstancedStaticMeshComponent>(this);
			Plants->SetMobility(EComponentMobility::Movable);
			Plants->SetStaticMesh(RdtAsset::Mesh(Kinds[Kind]));
			Plants->SetCollisionProfileName(TEXT("NoCollision"));
			Plants->SetCastShadow(Kind < 2);
			Plants->SetupAttachment(Root);
			if (Kind < 2)
			{
				Plants->ComponentTags.Add(TEXT("Jendela"));
			}
			Plants->RegisterComponent();
			Plants->AddInstances(Spots, false);
		}
		// Tiap tikungan punya cerita sendiri di pinggirnya: warung yang baru buka, orang berangkat ke sawah, pos ronda, umbul-umbul pesta.
		struct FSide { const TCHAR* Mesh; double X, Y, Yaw, Size; };
		static const TArray<FSide> Sides[BendCount] = {
			{{TEXT("SM_Warung"), 900.0, -500.0, 90.0, 1.0}, {TEXT("SM_WargaA"), 1130.0, -400.0, 60.0, 1.0}, {TEXT("SM_Sepeda"), 690.0, -390.0, 10.0, 1.0}, {TEXT("SM_Umbul"), 2100.0, 385.0, 0.0, 1.0}, {TEXT("SM_Umbul"), 2500.0, 385.0, 0.0, 1.0}, {TEXT("SM_Umbul"), 2900.0, 385.0, 0.0, 1.0}, {TEXT("SM_RumahWargaA"), 3300.0, -760.0, 90.0, 1.0}},
			{{TEXT("SM_SawahA"), 900.0, -1050.0, 0.0, 1.0}, {TEXT("SM_SawahB"), 1800.0, -1120.0, 0.0, 1.0}, {TEXT("SM_Orangan"), 1300.0, -640.0, 90.0, 1.1}, {TEXT("SM_Kerbau"), 620.0, -560.0, 200.0, 1.0}, {TEXT("SM_KerbauKepala"), 620.0, -560.0, 200.0, 1.0}, {TEXT("SM_WargaC"), 2150.0, -400.0, 80.0, 1.0}, {TEXT("SM_Gerobak"), 2420.0, -430.0, 8.0, 1.0}, {TEXT("SM_TiangListrik"), 3200.0, 400.0, 90.0, 1.0}},
			{{TEXT("SM_PosRonda"), 700.0, 500.0, -90.0, 1.0}, {TEXT("SM_WargaB"), 930.0, 400.0, -110.0, 1.0}, {TEXT("SM_TiangLampion"), 1500.0, -390.0, 0.0, 1.0}, {TEXT("SM_TiangLampion"), 2000.0, 390.0, 0.0, 1.0}, {TEXT("SM_TiangLampion"), 2500.0, -390.0, 0.0, 1.0}, {TEXT("SM_RumahWargaC"), 3200.0, -760.0, 90.0, 1.0}, {TEXT("SM_Jemuran"), 3620.0, -540.0, 0.0, 1.0}},
			{{TEXT("SM_RumahWargaB"), 700.0, -780.0, 90.0, 1.0}, {TEXT("SM_Kandang"), 1200.0, -520.0, 90.0, 1.0}, {TEXT("SM_WargaA"), 1420.0, -395.0, 100.0, 0.78}, {TEXT("SM_WargaC"), 1490.0, -400.0, 80.0, 0.74}, {TEXT("SM_SawahC"), 2500.0, -1080.0, 0.0, 1.0}, {TEXT("SM_Orangan"), 2700.0, -640.0, 70.0, 1.1}, {TEXT("SM_TiangListrik"), 3500.0, 400.0, 90.0, 1.0}},
			{{TEXT("SM_Umbul"), 500.0, -385.0, 180.0, 1.0}, {TEXT("SM_Umbul"), 900.0, -385.0, 180.0, 1.0}, {TEXT("SM_Umbul"), 1300.0, -385.0, 180.0, 1.0}, {TEXT("SM_Gapura"), 2000.0, 0.0, 0.0, 1.0}, {TEXT("SM_WargaB"), 2150.0, -400.0, 120.0, 1.0}, {TEXT("SM_Gerobak"), 2600.0, 440.0, 190.0, 1.0}, {TEXT("SM_RumahWargaA"), 3300.0, -780.0, 90.0, 1.0}}};
		for (const FSide& One : Sides[Index])
		{
			const double Out = FMath::Max(0.0, FMath::Abs(One.Y) - 420.0);
			const double Z = One.Y < 0.0 ? 900.0 * (1.0 - FMath::Exp(-Out / 900.0)) + 0.16 * Out : -1500.0 * (1.0 - FMath::Exp(-FMath::Pow(Out / 1300.0, 1.2))) + 0.10 * Out;
			UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(this);
			Part->SetMobility(EComponentMobility::Movable);
			Part->SetStaticMesh(RdtAsset::Mesh(One.Mesh));
			Part->SetCollisionProfileName(TEXT("NoCollision"));
			Part->SetupAttachment(Root);
			Part->SetRelativeTransform(FTransform(FRotator(0.0, One.Yaw, 0.0), FVector(One.X, One.Y, Z - 6.0), FVector(One.Size)));
			Part->ComponentTags.Add(TEXT("Jendela"));
			Part->RegisterComponent();
		}
	}
	for (const FAngkotSnag& One : FAngkotSim::GetSnags())
	{
		UStaticMeshComponent* Part = Loose(One.Kind == ESnag::Cable ? TEXT("SM_KabelRendah") : TEXT("SM_DahanJalan"));
		Part->SetVisibility(false);
		Snags.Add(Part);
	}
	for (int32 Index = 0; Index < 6; ++Index)
	{
		Ropes.Add(Loose(TEXT("SM_TaliIkat")));
	}
	for (int32 Index = 0; Index < FAngkotSim::Chocks; ++Index)
	{
		Chocks.Add(Loose(TEXT("SM_Ganjal")));
	}
	// Muatan pesta: layangan besar, lampion, dan karung yang kadang bergerak sendiri. Bang Togar di belakang setirnya.
	const TPair<const TCHAR*, FTransform> Loads[] = {{TEXT("SM_LayanganA"), FTransform(FRotator(-82.0, 0.0, 0.0), FVector(66.0, 0.0, Roof + 12.0), FVector(0.55))},
		{TEXT("SM_KarungJagung"), FTransform(FRotator(0.0, 80.0, 0.0), FVector(-168.0, -48.0, Roof), FVector(0.8))},
		{TEXT("SM_WargaB"), FTransform(FRotator(0.0, 0.0, 0.0), FVector(74.0, 40.0, 40.0), FVector(0.86))},
		{TEXT("SM_WargaA"), FTransform(FRotator(0.0, 90.0, 0.0), FVector(-60.0, -44.0, 34.0), FVector(0.74))},
		{TEXT("SM_WargaC"), FTransform(FRotator(0.0, -90.0, 0.0), FVector(-140.0, 44.0, 34.0), FVector(0.74))}};
	for (const TPair<const TCHAR*, FTransform>& One : Loads)
	{
		UStaticMeshComponent* Part = Loose(One.Key);
		// Letaknya di ruang angkot disimpan sebagai letak nisbi, lalu dikalikan badannya tiap gambar.
		Part->SetWorldTransform(One.Value);
		Parts.Add(Part);
	}
	Sack = Loose(TEXT("SM_KarungJagung"));
	Slide = Loose(TEXT("SM_Longsor"));
	Slide->SetVisibility(false);

	Lamp = NewObject<USpotLightComponent>(this);
	Lamp->SetMobility(EComponentMobility::Movable);
	Lamp->SetupAttachment(RootComponent);
	Lamp->SetAbsolute(true, true, true);
	Lamp->SetCastShadows(false);
	Lamp->bUseInverseSquaredFalloff = false;
	Lamp->LightFalloffExponent = 0.8f;
	Lamp->SetAttenuationRadius(4200.0f);
	Lamp->SetInnerConeAngle(5.0f);
	Lamp->SetOuterConeAngle(9.0f);
	Lamp->SetLightColor(FLinearColor(1.0f, 0.80f, 0.48f));
	Lamp->RegisterComponent();
	Beam = Loose(TEXT("SM_Sinar"));
	Beam->SetCastShadow(false);
	Beam->CreateDynamicMaterialInstance(0)->SetVectorParameterValue(TEXT("Warna"), FLinearColor(0.75f, 0.60f, 0.38f));
	Engine = RdtAsset::Loop(this, TEXT("mesin_angkot"));
}

void ARdtAngkot::Block(double Gap)
{
	Slide->SetVisibility(true);
	Lies = {FVector(Moved + Gap, 0.0, 0.0)};
}

void ARdtAngkot::PutRope(int32 Index, const FVector& From, const FVector& To, double Slack)
{
	const double Time = GetWorld()->GetTimeSeconds();
	const FVector Way = To - From;
	FRotator Turn = Way.Rotation();
	Turn.Pitch -= 16.0 * Slack + 9.0 * Slack * FMath::Sin(Time * 21.0 + Index);
	Turn.Yaw += 7.0 * Slack * FMath::Sin(Time * 17.0 + Index * 2.0);
	Ropes[Index]->SetWorldTransform(FTransform(Turn, From, FVector(Way.Size() / 100.0, 1.0, 1.0)) * Ride);
}

void ARdtAngkot::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	FAngkotSim& Sim = House->Angkot;
	const bool bPlays = House->Beat == EStoryBeat::Angkot && !House->bScene && House->bSwapped;
	const EAngkotStage Was = Sim.Stage;
	if (bPlays)
	{
		House->AngkotNow.bWaits = House->Kirana.IsValid() && House->Kirana->IsDown();
		Sim.Advance(DeltaTime, House->AngkotNow);
	}
	const double Time = GetWorld()->GetTimeSeconds(), V = Speed.Get(bPlays ? Sim.V : 0.0);
	// Jalannya maju terus walaupun hitungan tiap tahapnya mulai lagi dari nol.
	Moved += V * DeltaTime;
	Spin += V * DeltaTime / 38.0;
	const bool bClimbs = Sim.Stage == EAngkotStage::Climb && House->Beat == EStoryBeat::Angkot;
	Slope = RdtMath::Ease(Slope, bClimbs ? 13.0 : Sim.Stage == EAngkotStage::Done ? 0.0 : 2.0, double(DeltaTime), 0.9);
	const double Fast = FMath::Clamp(FMath::Abs(V) / 620.0, 0.0, 1.0);
	const double Bumps = Fast * (1.7 * FMath::Sin(Moved * 0.021) + 1.1 * FMath::Sin(Moved * 0.047 + 1.0)) + 0.25 * FMath::Sin(Time * 58.0);
	// Damar menindih satu sisi, angkotnya amblas ke situ.
	Heave = RdtMath::Ease(Heave, bPlays ? House->AngkotNow.Damar * (bClimbs ? 3.2 : 0.8) : 0.0, double(DeltaTime), 4.0);
	Lurch = RdtMath::Ease(Lurch, Sim.Struck >= 0.0 && Sim.Struck < 0.6 ? -4.5 : 0.0, double(DeltaTime), 7.0);
	const double Curve = Fast * FMath::Sin(Moved * 0.0009) * (Sim.Stage == EAngkotStage::Ropes ? 3.2 : 1.6);
	Road = FTransform(FRotator(Slope, 0.0, 0.0), Zero);
	Ride = FTransform(FRotator(Lurch + 0.5 * Bumps, 0.35 * Curve, Heave + Curve), FVector(0.0, 0.0, 1.2 * Bumps)) * Road;
	Car->SetWorldTransform(Ride);
	const bool bSlips = bClimbs && Sim.Side != 0 && bPlays;
	for (int32 Index = 0; Index < 4; ++Index)
	{
		// Roda belakang yang selip berputar maju kencang selagi angkotnya mundur.
		const bool bThis = bSlips && Index >= 2 && (Index == 2) == (Sim.Side < 0);
		const double Turn = FMath::RadiansToDegrees(Spin) + (bThis ? Time * 900.0 : 0.0);
		Wheels[Index]->SetWorldTransform(FTransform(FQuat(FVector::YAxisVector, FMath::DegreesToRadians(FMath::Fmod(Turn, 360.0))), Hubs[Index] + FVector(0.0, 0.0, bThis ? 3.0 * FMath::Abs(FMath::Sin(Time * 31.0)) : 0.0)) * Road);
	}
	DustWait -= DeltaTime;
	if (bSlips && DustWait <= 0.0)
	{
		DustWait = 0.11;
		ARdtPuffs::Dust(GetWorld(), Road.TransformPosition(FVector(-186.0, 74.0 * Sim.Side, 14.0)), FVector(16.0, 14.0, 8.0), 5, 16.0f, 210.0f);
	}
	for (int32 Index = 0; Index < BendCount; ++Index)
	{
		const double At = Index * Bend - Bend - FMath::Fmod(Moved, Bend);
		// Tanaman tiap ruas tetap miliknya sendiri sampai ruas itu hilang di belakang.
		const int32 Which = ((Index + FMath::FloorToInt32(Moved / Bend)) % BendCount + BendCount) % BendCount;
		const FTransform Here = FTransform(FVector(At, 0.0, 0.0)) * Road;
		Pieces[Index]->SetWorldTransform(Here);
		Bends[Which]->SetWorldTransform(Here);
	}

	for (int32 Index = 0; Index < Parts.Num(); ++Index)
	{
		UStaticMeshComponent* Part = Parts[Index];
		// Letak nisbinya dibaca sekali dari letak awalnya.
		if (!Part->ComponentTags.IsValidIndex(0))
		{
			const FTransform First = Part->GetComponentTransform();
			Part->ComponentTags.Add(TEXT("Siap"));
			Part->SetRelativeScale3D(First.GetScale3D());
			Homes.Add(First);
		}
		FTransform Mine = Homes[Index];
		if (Index == 1 && Sim.Stage == EAngkotStage::Ropes && FMath::Fmod(Time, 7.0) < 1.1)
		{
			// Karungnya bergerak sendiri.
			const double Stir = FMath::Sin(FMath::Fmod(Time, 7.0) / 1.1 * UE_DOUBLE_PI);
			Mine = FTransform(FRotator(5.0 * Stir * FMath::Sin(Time * 23.0), 7.0 * Stir * FMath::Sin(Time * 15.0), 0.0), FVector(0.0, 0.0, 4.0 * Stir * FMath::Abs(FMath::Sin(Time * 12.0))), FVector::OneVector) * Mine;
		}
		else if (Index >= 2)
		{
			Mine.AddToTranslation(FVector(0.0, 0.0, 1.5 * Bumps));
		}
		Part->SetWorldTransform(Mine * Ride);
	}
	Sack->SetWorldTransform(FTransform(FRotator(0.0, 100.0, 0.0), FVector(-168.0, 46.0, Roof), FVector(0.78)) * Ride);

	const FTransform Seat = GetSeat();
	if (House->Beat == EStoryBeat::Angkot && House->bSwapped && House->House.IsValid())
	{
		House->House->Hang(Seat, FQuat::Identity);
	}
	const auto Eave = [&](double X, double Y, double Z) { return Ride.InverseTransformPosition(Seat.TransformPosition(FVector(X, Y, Z) * UHouseStateSubsystem::HouseScale)); };
	const auto Flap = [&Sim](int32 Rope) { return FMath::Clamp((Sim.Slack[Rope] - 0.35) / 0.65, 0.0, 1.0); };
	// Sisi X negatif rumah menghadap ke kanan jalan.
	PutRope(0, Eave(560.0, 160.0, 300.0), FVector(HouseX + 20.0, -79.0, Roof + 13.0), Flap(0));
	PutRope(1, Eave(560.0, -160.0, 300.0), FVector(HouseX - 26.0, -79.0, Roof + 13.0), Flap(0));
	PutRope(2, Eave(-560.0, 160.0, 300.0), FVector(HouseX + 20.0, 79.0, Roof + 13.0), Flap(2));
	PutRope(3, Eave(-560.0, -160.0, 300.0), FVector(HouseX - 26.0, 79.0, Roof + 13.0), Flap(2));
	PutRope(4, Eave(240.0, -230.0, 330.0), FVector(-122.0, -26.0, Roof + 3.0), Flap(1));
	PutRope(5, Eave(-240.0, -230.0, 330.0), FVector(-122.0, 26.0, Roof + 3.0), Flap(1));

	// Halangan di kabut: baru kelihatan sesudah disorot, atau kalau sudah di depan muka.
	const bool bFog = Sim.Stage == EAngkotStage::Fog && House->Beat == EStoryBeat::Angkot;
	const TConstArrayView<FAngkotSnag> List = FAngkotSim::GetSnags();
	for (int32 Index = 0; Index < Snags.Num(); ++Index)
	{
		const double Gap = List[Index].At - Sim.S;
		const bool bShow = bFog && Gap > -1500.0 && Gap < FAngkotSim::Far + 400.0 && (Index < Sim.Snag || Gap < 420.0 || (Index == Sim.Snag && (Sim.bSeen || Sim.Shone > 0.0)));
		Snags[Index]->SetVisibility(bShow);
		if (bShow)
		{
			const bool bRight = List[Index].Kind == ESnag::Right;
			Snags[Index]->SetWorldTransform(FTransform(FRotator(0.0, bRight ? 180.0 : 0.0, 1.5 * FMath::Sin(Time * 1.7 + Index)), FVector(Gap + HouseX - 60.0, 0.0, 0.0)) * Road);
		}
	}
	Shine = RdtMath::Ease(Shine, bFog && !House->bScene ? 1.0 : 0.0, double(DeltaTime), 3.0);
	const FVector Eye = Ride.TransformPosition(FVector(HouseX + 26.0, 0.0, Roof + 14.0));
	const FQuat Way = Road.GetRotation() * FRotator(1.4, 17.0 * House->AngkotNow.Aim, 0.0).Quaternion();
	Lamp->SetIntensity(float(60.0 * Shine));
	Lamp->SetWorldLocationAndRotation(Eye, Way);
	Beam->SetVisibility(Shine > 0.02);
	Beam->SetWorldTransform(FTransform(Way, Eye, FVector(26.0, 5.6 * Shine, 5.6 * Shine)));

	for (int32 Index = 0; Index < Chocks.Num(); ++Index)
	{
		const int32 Flying = Sim.Bitten;
		FTransform Mine = FTransform(FRotator(0.0, 90.0 + 12.0 * Index, 0.0), FVector(-172.0 + 4.0 * (Index % 2), -12.0 + 25.0 * (Index % 2), Roof + 22.0 * (Index / 2))) * Ride;
		if (bClimbs && Index == Flying && Sim.Fly >= 0.0)
		{
			const double U = Sim.Fly;
			const FVector From = Ride.TransformPosition(FVector(-196.0, 34.0 * Sim.FlySide, Roof + 60.0)), To = Road.TransformPosition(FVector(-196.0, 74.0 * Sim.FlySide, 2.0));
			Mine = FTransform(FRotator(-420.0 * U, 0.0, 0.0), FMath::Lerp(From, To, U) + FVector(-70.0 * FMath::Sin(U * UE_DOUBLE_PI), 0.0, 44.0 * FMath::Sin(U * UE_DOUBLE_PI)));
		}
		else if (bClimbs && Index < Sim.Bitten)
		{
			if (!Bites.IsValidIndex(Index))
			{
				Bites.Add(FVector(Moved - 194.0, 74.0 * Sim.FlySide, 0.0));
			}
			Mine = FTransform(Bites[Index] - FVector(Moved, 0.0, 0.0)) * Road;
		}
		else if (Sim.Stage == EAngkotStage::Done && Bites.IsValidIndex(Index))
		{
			Mine = FTransform(Bites[Index] - FVector(Moved, 0.0, 0.0)) * Road;
		}
		Chocks[Index]->SetWorldTransform(Mine);
	}
	if (Lies.Num() > 0)
	{
		Slide->SetWorldTransform(FTransform(Lies[0] - FVector(Moved, 0.0, 0.0)) * Road);
	}
	if (Engine)
	{
		const bool bOn = House->Beat == EStoryBeat::Angkot;
		Engine->SetVolumeMultiplier(FMath::Max(0.001f, (bOn ? float(0.16 + 0.12 * Fast + (bSlips ? 0.14 : 0.0)) : 0.0f) * RdtAsset::GetRoom()));
		Engine->SetPitchMultiplier(float(0.8 + 0.45 * Fast + (bSlips ? 0.5 : 0.0)));
	}
	if (Was != Sim.Stage && Sim.Stage == EAngkotStage::Climb)
	{
		Bites.Reset();
	}
}
