#include "RdtRamai.h"
#include "Components/AudioComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "HouseCarried.h"
#include "HouseStateSubsystem.h"
#include "OutsideView.h"
#include "RdtCharacters.h"
#include "RdtGameMode.h"
#include "RdtPuffs.h"
#include "RdtSound.h"
#include "RumahDiTangan.h"

namespace
{
	/** Satu ruas jalan: titik nolnya, batas bawah tanahnya (di bawah itu air atau jurang), dan titik-titik yang dilewati. */
	struct FRoad
	{
		const TCHAR* Name;
		FVector Zero;
		double Lowest;
		TArray<FVector> Way;
		/** Panggung adegan: X, Y, dan jari-jarinya di Z. Tidak ada yang lebih tinggi dari rumput di situ. */
		TArray<FVector> Stages;
	};

	const TArray<FRoad>& Roads()
	{
		static const TArray<FRoad> All = {
#include "RdtJalur.inl"
		};
		return All;
	}

	enum EKind : int32 { GrassA, GrassB, GrassC, Reed, Fern, FlowerA, FlowerB, Mushroom, Pebble, BushA, BushB, Rock, TreeA, TreeB, Palm, Stump, Kinds };
	const TCHAR* const Names[Kinds] = {TEXT("SM_Rumput_A"), TEXT("SM_Rumput_B"), TEXT("SM_Rumput_C"), TEXT("SM_Ilalang"), TEXT("SM_Pakis"), TEXT("SM_Bunga_A"), TEXT("SM_Bunga_C"), TEXT("SM_JamurHutan"),
		TEXT("SM_Batu_B"), TEXT("SM_Semak_A"), TEXT("SM_Semak_B"), TEXT("SM_Batu_A"), TEXT("SM_Pohon_A"), TEXT("SM_Pohon_B"), TEXT("SM_Pisang"), TEXT("SM_Tunggul")};
	/** Yang kecil tidak perlu digambar dari jauh. */
	const int32 Cull[Kinds] = {3000, 3000, 3400, 4200, 3400, 2600, 2600, 2400, 3000, 9000, 9000, 8000, 16000, 16000, 16000, 5000};

	constexpr int32 PerPoint = 36, PerFrame = 90, FrogCount = 7, BirdCount = 9, SparkCount = 34, GeckoCount = 4;
	const FTransform Hidden(FQuat::Identity, FVector(0.0, 0.0, -30000.0), FVector(0.0001));

}

int32 ARdtLahan::Fill(const FVector& Zero, const TArray<FTransform>* Spots)
{
	int32 Count = 0;
	Origin = Zero;
	for (int32 Kind = 0; Kind < Kinds; ++Kind)
	{
		if (Spots[Kind].Num() > 0)
		{
			UInstancedStaticMeshComponent* Part = PutMany(Names[Kind], Spots[Kind], Kind >= TreeA);
			Part->SetCullDistances(Cull[Kind] * 3 / 4, Cull[Kind]);
			if (Kind >= TreeA)
			{
				// Pohonnya bisa didatangi, jadi batangnya padat.
				Part->SetCollisionProfileName(TEXT("BlockAll"));
			}
			Count += Spots[Kind].Num();
		}
	}
	return Count;
}

ARdtRamai* ARdtRamai::Find(const UWorld* World)
{
	for (ARdtRamai* Actor : TActorRange<ARdtRamai>(World))
	{
		return Actor;
	}
	return nullptr;
}

UInstancedStaticMeshComponent* ARdtRamai::Pool(const TCHAR* Mesh, int32 Count, const TCHAR* Material)
{
	UInstancedStaticMeshComponent* Part = NewObject<UInstancedStaticMeshComponent>(this);
	Part->SetStaticMesh(Material ? LoadObject<UStaticMesh>(nullptr, Mesh) : RdtAsset::Mesh(Mesh));
	if (Material)
	{
		Part->SetMaterial(0, RdtAsset::Material(Material));
	}
	Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Part->SetCastShadow(false);
	Part->SetAffectDynamicIndirectLighting(false);
	Part->SetupAttachment(RootComponent);
	Part->RegisterComponent();
	TArray<FTransform> Places;
	Places.Init(Hidden, Count);
	Part->AddInstances(Places, false, true);
	return Part;
}

void ARdtRamai::BeginPlay()
{
	Super::BeginPlay();
	Frogs = Pool(TEXT("SM_Kodok"), FrogCount);
	Birds = Pool(TEXT("SM_Pipit"), BirdCount);
	BirdWings = Pool(TEXT("SM_PipitSayap"), BirdCount * 2);
	Geckos = Pool(TEXT("SM_Cicak"), GeckoCount);
	Sparks = Pool(TEXT("/Engine/BasicShapes/Sphere.Sphere"), SparkCount, TEXT("MI_Nyala_Kuning"));
	Frog.SetNum(FrogCount);
	Bird.SetNum(BirdCount);
	Gecko.SetNum(GeckoCount);
	Spark.Init(FVector(0.0, 0.0, -30000.0), SparkCount);
	SparkSpeed.Init(FVector::ZeroVector, SparkCount);
	for (TArray<FCritter>* Kind : {&Frog, &Bird, &Gecko})
	{
		for (FCritter& One : *Kind)
		{
			One.Seed = FMath::FRand();
			One.Rest = FMath::FRandRange(0.0, 2.0);
		}
	}
}

bool ARdtRamai::Ground(const FVector& Spot, FVector& Point, FVector& Normal) const
{
	FHitResult Hit;
	const FVector Top = Spot + FVector(0.0, 0.0, 1500.0), Bottom = Spot - FVector(0.0, 0.0, 1500.0);
	// Tebing talang cuma padat untuk benda bergerak, jadi garis pertamanya bisa lolos.
	FCollisionQueryParams Rule;
	// Selubung tabrakan tebing lebih besar dari bentuknya dan menutupi jurangnya. Yang dicari permukaan yang kelihatan.
	Rule.bTraceComplex = true;
	const UStaticMeshComponent* Land = nullptr;
	for (int32 Try = 0; Try < 8 && !Land; ++Try)
	{
		if (!GetWorld()->LineTraceSingleByChannel(Hit, Top, Bottom, ECC_Visibility, Rule) && !GetWorld()->LineTraceSingleByChannel(Hit, Top, Bottom, ECC_WorldDynamic, Rule))
		{
			return false;
		}
		// Lantai dan pembatas yang tidak kelihatan bukan tanah: lihat yang di bawahnya.
		// Garis yang berawal di dalam sebuah benda mengenainya seketika di udara. Itu juga dilewati, kalau tidak pohonnya tumbuh di langit.
		Land = Hit.bStartPenetrating ? nullptr : Cast<UStaticMeshComponent>(Hit.GetComponent());
		// Tanah siang yang disembunyikan selama cerita malam tetap padat. Di atasnya tidak boleh ditanami: tumbuhannya kelihatan melayang di atas jurang.
		const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
		const bool bDayLand = House->bNight && House->Beat <= EStoryBeat::Tangga && Land && GetNameSafe(Land->GetStaticMesh()) == TEXT("SM_Tanah");
		if (Land && (bDayLand || !Land->IsVisible() || Land->bHiddenInGame || (Land->GetOwner() && Land->GetOwner()->IsHidden())))
		{
			Land = nullptr;
		}
		Rule.AddIgnoredComponent(Hit.GetComponent());
	}
	const FString Name = Land && Land->GetStaticMesh() ? Land->GetStaticMesh()->GetName() : FString();
	Point = Hit.ImpactPoint;
	Normal = Hit.ImpactNormal;
	return Name.Contains(TEXT("Tanah")) || Name.Contains(TEXT("SM_Tebing"));
}

void ARdtRamai::Strew()
{
	const FRoad& Road = Roads()[Now->Road];
	const int32 Total = Road.Way.Num() * PerPoint;
	for (int32 Count = 0; Count < PerFrame && Now->Done < Total; ++Count, ++Now->Done)
	{
		FRandomStream& Dice = Now->Dice;
		const double Luck = Dice.FRand();
		// Rapat di tepi jalan, tinggi di belakangnya, lalu pohon sebagai latar.
		const int32 Kind = Luck < 0.16 ? GrassA : Luck < 0.30 ? GrassB : Luck < 0.40 ? GrassC : Luck < 0.53 ? Reed : Luck < 0.63 ? Fern : Luck < 0.67 ? FlowerA : Luck < 0.71 ? FlowerB : Luck < 0.74 ? Mushroom
			: Luck < 0.77 ? Pebble : Luck < 0.83 ? BushA : Luck < 0.88 ? BushB : Luck < 0.905 ? Rock : Luck < 0.94 ? TreeA : Luck < 0.975 ? TreeB : Luck < 0.99 ? Palm : Stump;
		const bool bTree = Kind == TreeA || Kind == TreeB || Kind == Palm, bBig = bTree || Kind == BushA || Kind == BushB || Kind == Rock || Kind == Stump;
		const double Least = bTree ? 780.0 : Kind == Rock || Kind == BushA || Kind == BushB || Kind == Stump ? 330.0 : Kind == Reed || Kind == Fern ? 150.0 : 78.0;
		const double Most = bTree ? 3400.0 : bBig ? 1700.0 : Kind == Reed || Kind == Fern ? 1100.0 : 620.0;
		const double Away = FMath::Lerp(Least, Most, FMath::Pow(Dice.FRand(), 1.5)), Way = Dice.FRandRange(0.0, UE_DOUBLE_TWO_PI);
		const FVector& Near = Road.Way[Now->Done / PerPoint];
		const FVector Spot = Near + FVector(FMath::Cos(Way), FMath::Sin(Way), 0.0) * Away;
		bool bFree = true;
		// Semua ruas ikut diperiksa: pohon milik halaman pernah tumbuh di tengah jalan kampung.
		for (const FRoad& Any : Roads())
		{
			const FVector Local = Road.Zero + Spot - Any.Zero;
			for (const FVector& Step : Any.Way)
			{
				bFree &= FVector::DistSquared2D(Step, Local) > FMath::Square(Least);
			}
			for (const FVector& Stage : Any.Stages)
			{
				bFree &= !(bBig || Kind == Reed || Kind == Fern) || FVector::DistSquared2D(Stage, Local) > FMath::Square(Stage.Z + (bTree ? 160.0 : 0.0));
			}
		}
		// Saluran Tangga Air dilewati rakit. Ilalang di dalamnya ditabrak rumahnya, dan dari dalam menembus ruangan sebesar pohon.
		const FVector Canal = Road.Zero + Spot - UHouseStateSubsystem::BakOrigin;
		bFree &= FMath::Abs(Canal.Y) > 200.0 || Canal.X < -450.0 || Canal.X > 3300.0;
		FVector Point, Normal;
		if (!bFree || !Ground(Road.Zero + Spot, Point, Normal) || Point.Z < Road.Zero.Z + Road.Lowest || Normal.Z < (bTree ? 0.72 : 0.62))
		{
			continue;
		}
		if (bBig)
		{
			// Jangan tumbuh menembus pagar, rumah, atau mesin.
			FCollisionQueryParams Rule;
			if (GetWorld()->OverlapAnyTestByChannel(Point + FVector(0.0, 0.0, 190.0), FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(bTree ? 150.0f : 110.0f), Rule))
			{
				continue;
			}
		}
		const double Size = Dice.FRandRange(0.75, 1.3) * (bTree ? 1.15 : 1.0);
		// Yang kecil ikut miring dengan tanahnya, pohon tetap tegak.
		const FQuat Turn = (bBig && Kind != Rock ? FQuat::Identity : FQuat::FindBetweenNormals(FVector::UpVector, FMath::Lerp(FVector::UpVector, Normal, 0.7).GetSafeNormal())) * FQuat(FVector::UpVector, Dice.FRandRange(0.0, UE_DOUBLE_TWO_PI));
		Now->Spots[Kind].Add(FTransform(Turn, Point - FVector(0.0, 0.0, bTree ? 14.0 : bBig ? 7.0 : 2.0), FVector(Size)));
	}
	if (Now->Done < Total)
	{
		return;
	}
	ARdtLahan* Land = GetWorld()->SpawnActor<ARdtLahan>();
	Placed += Land->Fill(Road.Zero, Now->Spots);
	UE_LOG(LogRdt, Display, TEXT("RDT_RAMAI|%s|%d"), Road.Name, Placed);
	Now.Reset();
	AOutsideView::Join(*Land);
}

void ARdtRamai::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	const double Dt = FMath::Min(double(DeltaTime), 0.05);
	Time += Dt;
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	if (!House->Damar.IsValid() || !House->Kirana.IsValid())
	{
		return;
	}
	const FVector Damar = House->Damar->GetActorLocation(), Kirana = House->Kirana->GetActorLocation();
	if (Now)
	{
		Strew();
	}
	else if (House->bNight && Time > 0.4)
	{
		for (int32 Index = 0; Index < Roads().Num(); ++Index)
		{
			const FRoad& Road = Roads()[Index];
			const FVector* Close = Dressed.Contains(Index) ? nullptr : Road.Way.FindByPredicate([&](const FVector& Step) { return FMath::Min(FVector::Dist(Damar, Road.Zero + Step), FVector::Dist(Kirana, Road.Zero + Step)) < 1500.0; });
			if (Close)
			{
				// Tanahnya baru bisa ditembak garis satu dua gambar sesudah dibuat.
				FVector Point, Normal;
				if (Ground(Road.Zero + *Close, Point, Normal) || Time > 12.0)
				{
					Dressed.Add(Index);
					Now.Emplace();
					Now->Road = Index;
					Now->Dice = FRandomStream(431 + Index);
					break;
				}
			}
		}
	}
	const bool bDark = House->IsDark(), bCave = House->Spring.bInside || House->Beat == EStoryBeat::Gorong;
	Still = House->Damar->GetVelocity().Size() < 12.0 ? Still + Dt : 0.0;
	TickFrogs(Damar, bDark && !bCave, Dt);
	TickBirds(Damar, !bDark && !bCave && House->Beat != EStoryBeat::Angkot && House->Beat != EStoryBeat::Lereng && House->Beat != EStoryBeat::Bos && !House->Balloon.bFlying, Dt);
	TickSparks(Damar, bDark && !bCave, Dt);
	TickGeckos(Dt);
	TickLeak(Dt);
	TickRain(*House, bCave, Dt);
}

void ARdtRamai::TickRain(const UHouseStateSubsystem& House, bool bCave, double Dt)
{
	const double Want = bCave ? 0.0 : House.GetRain();
	Wet = FMath::FInterpConstantTo(Wet, Want, Dt, bCave ? 1.5 : 0.25);
	if (Wet <= 0.01 && Veils.Num() == 0)
	{
		return;
	}
	while (Veils.Num() < 8)
	{
		UStaticMeshComponent* Veil = Put(TEXT("SM_Hujan"), FTransform::Identity, true);
		Veil->SetCastShadow(false);
		Veils.Add(Veil);
	}
	if (!Patter.IsValid() && Wet > 0.02)
	{
		Patter = RdtAsset::Loop(House.Damar.Get(), TEXT("alam_hujan"));
	}
	if (Patter.IsValid())
	{
		Patter->SetVolumeMultiplier(FMath::Max(0.001f, float(0.30 * Wet)));
	}
	const FVector Here = House.Damar->GetActorLocation();
	// Empat petak di sekeliling Damar, masing-masing dua lapis yang bergantian turun. Kisinya diam di dunia supaya tidak terseret kamera.
	const FVector Corner(FMath::FloorToDouble(Here.X / 1200.0 - 0.5) * 1200.0 + 600.0, FMath::FloorToDouble(Here.Y / 1200.0 - 0.5) * 1200.0 + 600.0, Here.Z + 550.0);
	for (int32 Layer = 0; Layer < Veils.Num(); ++Layer)
	{
		const int32 Tile = Layer / 2;
		Veils[Layer]->SetVisibility(Wet > (Layer % 2 ? 0.45 : 0.02));
		const double Fall = FMath::Fmod(Time * 1150.0 + 450.0 * (Layer % 2) + 210.0 * Tile, 900.0);
		Veils[Layer]->SetWorldLocation(Corner + FVector(1200.0 * (Tile % 2) + 37.0 * (Layer % 2), 1200.0 * (Tile / 2), -Fall));
	}
	TickSplash(Here, Dt);
}

void ARdtRamai::TickSplash(const FVector& Here, double Dt)
{
	constexpr int32 Most = 44;
	constexpr double Long = 0.24;
	if (Splash.Num() < Most)
	{
		Splash.SetNum(Most);
		for (FVector4d& One : Splash)
		{
			One = FVector4d(0.0, 0.0, -30000.0, -FMath::FRandRange(0.0, 0.5));
		}
	}
	TArray<FTransform> Places;
	const int32 Busy = FMath::RoundToInt(Most * Wet);
	for (int32 Index = 0; Index < Most; ++Index)
	{
		FVector4d& One = Splash[Index];
		One.W += Dt;
		if (One.W > Long && Index < Busy)
		{
			const double Way = FMath::FRandRange(0.0, UE_DOUBLE_TWO_PI), Far = FMath::Sqrt(FMath::FRand()) * 620.0;
			FHitResult Hit;
			const FVector Top = Here + FVector(FMath::Cos(Way) * Far, FMath::Sin(Way) * Far, 420.0);
			const bool bHit = GetWorld()->LineTraceSingleByChannel(Hit, Top, Top - FVector(0.0, 0.0, 900.0), ECC_Visibility);
			One = bHit && Hit.ImpactNormal.Z > 0.6 ? FVector4d(Hit.ImpactPoint.X, Hit.ImpactPoint.Y, Hit.ImpactPoint.Z, 0.0) : FVector4d(0.0, 0.0, -30000.0, 0.0);
		}
		const double Alpha = FMath::Clamp(One.W / Long, 0.0, 1.0), Size = One.W < 0.0 || One.W > Long ? 0.001 : FMath::Sin(Alpha * UE_DOUBLE_PI) * 1.1;
		Places.Add(FTransform(FRotator(0.0, Index * 67.0, 0.0), FVector(One.X, One.Y, One.Z), FVector(0.6 + 0.9 * Alpha, 0.6 + 0.9 * Alpha, 1.0) * FMath::Max(0.001, Size)));
	}
	if (!Splashes)
	{
		Splashes = Pool(TEXT("SM_PercikHujan"), Most);
		Splashes->SetCastShadow(false);
	}
	Splashes->BatchUpdateInstancesTransforms(0, Places, true, true, true);
}

void ARdtRamai::Scare(const FVector& Spot, double Within)
{
	for (TArray<FCritter>* Kind : {&Frog, &Bird, &Gecko})
	{
		for (FCritter& One : *Kind)
		{
			if (One.bOut && One.Left == 0 && FVector::Dist(One.Pos, Spot) < Within)
			{
				One.Rest = -1.0;
			}
		}
	}
}

void ARdtRamai::TickFrogs(const FVector& Damar, bool bNight, double Dt)
{
	TArray<FTransform> Places;
	Croak -= Dt;
	for (FCritter& One : Frog)
	{
		if (!bNight || (One.bOut && FVector::Dist2D(One.Pos, Damar) > 1700.0))
		{
			One.bOut = false;
		}
		if (!One.bOut)
		{
			Places.Add(Hidden);
			One.Rest -= Dt;
			if (bNight && One.Rest < 0.0)
			{
				One.Rest = 0.35;
				const double Way = FMath::FRandRange(0.0, UE_DOUBLE_TWO_PI), Far = FMath::FRandRange(480.0, 1300.0);
				FVector Point, Normal;
				if (Ground(Damar + FVector(FMath::Cos(Way) * Far, FMath::Sin(Way) * Far, 0.0), Point, Normal) && Normal.Z > 0.86 && FMath::Abs(Point.Z - Damar.Z) < 420.0)
				{
					One.Pos = Point;
					One.Normal = Normal;
					One.Yaw = FMath::FRandRange(0.0, 360.0);
					One.bOut = true;
					One.Left = 0;
					One.Rest = FMath::FRandRange(2.0, 9.0);
				}
			}
			continue;
		}
		if (One.Left > 0)
		{
			One.Age += Dt;
			if (One.Age >= One.Long)
			{
				One.Pos = One.To;
				if (--One.Left > 0)
				{
					One.Age = -0.12;
				}
			}
			if (One.Left > 0 && One.Age <= 0.0)
			{
				// Lompatan berikutnya: menjauh dari Damar, sedikit serong.
				const FVector Off = (One.Pos - Damar).GetSafeNormal2D().RotateAngleAxis(FMath::FRandRange(-38.0, 38.0), FVector::UpVector);
				FVector Point, Normal;
				One.From = One.Pos;
				One.To = Ground(One.Pos + Off * FMath::FRandRange(62.0, 104.0), Point, Normal) && FMath::Abs(Point.Z - One.Pos.Z) < 90.0 ? Point : One.Pos;
				One.Normal = Normal;
				One.Yaw = Off.Rotation().Yaw;
				One.Long = 0.40;
				One.High = 34.0;
				One.Age = FMath::Max(One.Age, 0.0) + 0.001;
			}
		}
		else
		{
			One.Rest -= Dt;
			const bool bClose = FVector::Dist(One.Pos, Damar - FVector(0.0, 0.0, 90.0)) < 210.0;
			if (bClose || One.Rest < 0.0)
			{
				One.Left = bClose ? 3 : 1;
				One.Age = 0.0;
				One.Rest = FMath::FRandRange(3.0, 11.0);
				One.From = One.To = One.Pos;
				if (bClose)
				{
					++Scared;
					RdtAsset::Vary(GetWorld(), TEXT("langkah_rumput"), 4, 0.35f, 0.0f, 1.5f);
				}
			}
			else if (Croak < 0.0 && FVector::Dist2D(One.Pos, Damar) < 1100.0)
			{
				Croak = FMath::FRandRange(5.0, 12.0);
				RdtAsset::Vary(GetWorld(), TEXT("alam_kodok"), 3, 0.16f);
			}
		}
		const double Share = One.Left > 0 ? FMath::Clamp(One.Age / One.Long, 0.0, 1.0) : 1.0, Air = 4.0 * Share * (1.0 - Share);
		const FVector Here = (One.Left > 0 ? FMath::Lerp(One.From, One.To, Share) : One.Pos) + FVector(0.0, 0.0, One.High * Air);
		// Tenggorokannya kembang kempis waktu duduk; badannya memanjang waktu melompat.
		const double Breath = 0.03 * FMath::Sin(Time * 7.0 + One.Seed * 20.0), Pitch = One.Left > 0 ? 34.0 * (1.0 - 2.0 * Share) : 0.0;
		Places.Add(FTransform(FRotator(Pitch, One.Yaw, 0.0), Here, FVector(1.0 + 0.28 * Air, 1.0 + Breath - 0.1 * Air, 1.0 - Breath - 0.12 * Air)));
	}
	Frogs->BatchUpdateInstancesTransforms(0, Places, true, true, true);
}

void ARdtRamai::TickBirds(const FVector& Damar, bool bDay, double Dt)
{
	TArray<FTransform> Bodies, Wings;
	const FCritter& Head = Bird[0];
	for (int32 Index = 0; Index < BirdCount; ++Index)
	{
		FCritter& One = Bird[Index];
		if (!bDay || (One.bOut && (FVector::Dist2D(One.Pos, Damar) > 2600.0 || One.Age > 60.0)))
		{
			One.bOut = false;
		}
		if (!One.bOut)
		{
			Bodies.Add(Hidden);
			Wings.Add(Hidden);
			Wings.Add(Hidden);
			One.Rest -= Dt;
			if (bDay && One.Rest < 0.0)
			{
				One.Rest = Index == 0 ? 1.2 : 0.3;
				// Sekawanan: yang pertama memilih tempatnya, sisanya mendarat di sekitarnya.
				const bool bFlock = Index > 0;
				if (bFlock && (!Head.bOut || Head.bGone))
				{
					Bodies.Last() = Hidden;
					continue;
				}
				const double Way = FMath::FRandRange(0.0, UE_DOUBLE_TWO_PI), Far = bFlock ? FMath::FRandRange(40.0, 190.0) : FMath::FRandRange(700.0, 1500.0);
				FVector Point, Normal;
				if (Ground((bFlock ? Head.Pos : Damar) + FVector(FMath::Cos(Way) * Far, FMath::Sin(Way) * Far, 0.0), Point, Normal) && Normal.Z > 0.8 && FMath::Abs(Point.Z - Damar.Z) < 500.0)
				{
					One.Pos = Point;
					One.Yaw = FMath::FRandRange(0.0, 360.0);
					One.bOut = true;
					One.bGone = false;
					One.Age = 0.0;
					One.Rest = FMath::FRandRange(0.3, 1.6);
				}
			}
			continue;
		}
		double Pitch = 0.0, Open = 0.0;
		if (One.bGone)
		{
			// Terbang mendadak: naik curam, lalu melengkung menjauh.
			One.Age += Dt;
			const double Climb = FMath::Clamp(One.Age / 0.9, 0.0, 1.0);
			One.Yaw += 26.0 * (One.Seed - 0.5) * Dt * 4.0;
			One.Pos += (FRotator(0.0, One.Yaw, 0.0).Vector() * FMath::Lerp(180.0, 620.0, Climb) + FVector(0.0, 0.0, FMath::Lerp(420.0, 150.0, Climb))) * Dt;
			Pitch = FMath::Lerp(44.0, 14.0, Climb);
			Open = FMath::Sin(Time * 46.0 + Index * 1.3);
			if (One.Age > 7.0)
			{
				One.bOut = false;
				One.Rest = FMath::FRandRange(9.0, 16.0);
			}
		}
		else
		{
			One.Rest -= Dt;
			const double Close = FVector::Dist(One.Pos, Damar - FVector(0.0, 0.0, 90.0));
			// Satu kaget, yang lain ikut, masing-masing telat sedikit.
			if (Close < 330.0 || (Head.bGone && Head.Age > 0.05 + 0.25 * One.Seed && Head.bOut) || (Index == 0 && One.Left == 0 && One.Rest < -900.0))
			{
				One.bGone = true;
				One.Age = 0.0;
				One.Yaw = (One.Pos - Damar).Rotation().Yaw + FMath::FRandRange(-40.0, 40.0);
				if (Index % 4 == 0)
				{
					++Scared;
					RdtAsset::Vary(GetWorld(), TEXT("alam_pipit"), 3, 0.32f, 0.0f, 1.15f);
				}
			}
			else if (One.Rest < 0.0)
			{
				// Loncat kecil, lalu mematuk.
				One.Rest = FMath::FRandRange(0.5, 1.9);
				One.Yaw += FMath::FRandRange(-70.0, 70.0);
				FVector Point, Normal;
				if (Ground(One.Pos + FRotator(0.0, One.Yaw, 0.0).Vector() * 14.0, Point, Normal) && FMath::Abs(Point.Z - One.Pos.Z) < 12.0)
				{
					One.Pos = Point;
				}
			}
			Pitch = -38.0 * FMath::Square(FMath::Max(0.0, FMath::Sin(Time * 5.0 + One.Seed * 30.0))) * (FMath::Sin(Time * 0.9 + One.Seed * 9.0) > 0.0 ? 1.0 : 0.0);
		}
		const FQuat Turn = FRotator(Pitch, One.Yaw, 0.0).Quaternion();
		Bodies.Add(FTransform(Turn, One.Pos));
		for (const double Side : {1.0, -1.0})
		{
			// Waktu di tanah sayapnya dilipat rapat ke badan.
			const FQuat Lift(FVector::ForwardVector, FMath::DegreesToRadians(One.bGone ? Side * (12.0 + 62.0 * Open) : -Side * 74.0));
			Wings.Add(FTransform(Turn * Lift, One.Pos + Turn.RotateVector(FVector(0.0, Side * 2.2, 7.6)), FVector(1.0, One.bGone ? Side : Side * 0.62, 1.0)));
		}
	}
	Birds->BatchUpdateInstancesTransforms(0, Bodies, true, true, true);
	BirdWings->BatchUpdateInstancesTransforms(0, Wings, true, true, true);
}

void ARdtRamai::TickSparks(const FVector& Damar, bool bNight, double Dt)
{
	TArray<FTransform> Places;
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	// Kalau Damar diam sebentar, sebagian mendekat dan mengitari rumah yang jendelanya menyala.
	const bool bCurious = Still > 2.5 && House->bCarried && House->House.IsValid();
	for (int32 Index = 0; Index < SparkCount; ++Index)
	{
		FVector& Pos = Spark[Index];
		FVector& Speed = SparkSpeed[Index];
		if (!bNight)
		{
			Pos.Z = -30000.0;
			Places.Add(Hidden);
			continue;
		}
		if (FVector::Dist(Pos, Damar) > 1500.0)
		{
			const double Way = FMath::FRandRange(0.0, UE_DOUBLE_TWO_PI), Far = FMath::FRandRange(260.0, 1200.0);
			FVector Point, Normal;
			Pos = Damar + FVector(FMath::Cos(Way) * Far, FMath::Sin(Way) * Far, 0.0);
			Pos.Z = (Ground(Pos, Point, Normal) ? Point.Z : Damar.Z - 90.0) + FMath::FRandRange(30.0, 190.0);
			Speed = FVector::ZeroVector;
		}
		const double Phase = Index * 2.399, Beat = Time * 0.55 + Phase;
		FVector Pull(26.0 * FMath::Sin(Beat * 1.3), 26.0 * FMath::Cos(Beat), 12.0 * FMath::Sin(Beat * 1.9));
		if (bCurious && Index % 3 == 0)
		{
			const FVector Goal = House->House->GetActorLocation() + FVector(FMath::Cos(Beat) * 66.0, FMath::Sin(Beat) * 66.0, 24.0 + 18.0 * FMath::Sin(Beat * 1.7));
			Pull += (Goal - Pos).GetClampedToMaxSize(120.0) * 1.1;
		}
		else if (const FVector Off = Pos - Damar; Off.Size() < 170.0)
		{
			Pull += Off.GetSafeNormal() * 230.0 * (1.0 - Off.Size() / 170.0);
		}
		Speed = FMath::Lerp(Speed, Pull, FMath::Min(1.0, 2.4 * Dt));
		Pos += Speed * Dt;
		// Menyala pelan, lalu gelap, masing-masing dengan iramanya sendiri.
		const double Lit = FMath::Square(FMath::Max(0.0, FMath::Sin(Time * (1.1 + 0.5 * FMath::Frac(Phase)) + Phase * 3.0)));
		Places.Add(FTransform(FQuat::Identity, Pos, FVector(0.004 + 0.022 * Lit)));
	}
	Sparks->BatchUpdateInstancesTransforms(0, Places, true, true, true);
}

void ARdtRamai::TickLeak(double Dt)
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const ARdtGameMode* Game = GetWorld()->GetAuthGameMode<ARdtGameMode>();
	const FVector Home = UHouseStateSubsystem::InteriorOrigin;
	const bool bLeaks = Game && Game->GetScars() >= 4 && !House->bTiny && !House->bAttic && FVector::Dist(House->Kirana->GetActorLocation(), Home) < 1100.0;
	if (!bLeaks)
	{
		return;
	}
	if (!Pot)
	{
		// Panci Nenek di lantai yang kosong. Tempatnya dicari supaya tidak menembus perabot.
		for (const FVector2D& Spot : {FVector2D(-215.0, -165.0), FVector2D(60.0, 150.0), FVector2D(-60.0, -170.0), FVector2D(300.0, -150.0), FVector2D(-330.0, 40.0)})
		{
			const FVector At = Home + FVector(Spot.X, Spot.Y, 0.0);
			if (!GetWorld()->OverlapAnyTestByChannel(At + FVector(0.0, 0.0, 45.0), FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(34.0f)))
			{
				Pot = Put(TEXT("SM_Panci"), FTransform(FRotator(0.0, 40.0, 0.0), At, FVector(0.8)), true);
				break;
			}
		}
		if (!Pot)
		{
			return;
		}
	}
	Drop -= Dt;
	if (Drop < 0.0)
	{
		// Makin sering celaka, makin deras bocornya.
		Drop = FMath::FRandRange(0.8, 1.3) * FMath::GetMappedRangeValueClamped(FVector2D(4.0, 20.0), FVector2D(2.6, 0.5), double(Game->GetScars()));
		ARdtPuffs::Splash(GetWorld(), Pot->GetComponentLocation() + FVector(0.0, 0.0, 26.0), 3.0f, 3, 2.2f, 60.0f);
		RdtAsset::Vary(House->Kirana.Get(), TEXT("alam_tetes"), 3, 0.22f);
	}
}

void ARdtRamai::TickGeckos(double Dt)
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FVector Kirana = House->Kirana->GetActorLocation();
	const bool bRoom = !House->bTiny && !House->bAttic && FVector::Dist(Kirana, UHouseStateSubsystem::InteriorOrigin) < 1100.0;
	TArray<FTransform> Places;
	for (FCritter& One : Gecko)
	{
		if (!bRoom)
		{
			One.bOut = false;
			Places.Add(Hidden);
			continue;
		}
		if (!One.bOut)
		{
			Places.Add(Hidden);
			One.Rest -= Dt;
			if (One.Rest < 0.0)
			{
				One.Rest = 0.5;
				const FVector Heart = UHouseStateSubsystem::InteriorOrigin + FVector(FMath::FRandRange(-420.0, 420.0), 0.0, FMath::FRandRange(205.0, 262.0));
				FHitResult Hit;
				if (GetWorld()->LineTraceSingleByChannel(Hit, Heart, Heart + FVector(FMath::FRandRange(-60.0, 60.0), FMath::RandBool() ? 900.0 : -900.0, 0.0), ECC_Visibility) && FMath::Abs(Hit.ImpactNormal.Y) > 0.98)
				{
					const UStaticMeshComponent* Wall = Cast<UStaticMeshComponent>(Hit.GetComponent());
					if (Wall && Wall->GetStaticMesh() && Wall->GetStaticMesh()->GetName().StartsWith(TEXT("SM_Ruang")))
					{
						One.Pos = Hit.ImpactPoint;
						One.Normal = Hit.ImpactNormal;
						One.Yaw = FMath::FRandRange(0.0, 360.0);
						One.bOut = true;
						One.Left = 0;
					}
				}
			}
			continue;
		}
		double Wiggle = 0.0;
		if (One.Left > 0)
		{
			// Lari cepat menyusur dinding, badannya meliuk, lalu diam membeku.
			One.Age += Dt;
			One.Pos = FMath::Lerp(One.From, One.To, FMath::Min(1.0, One.Age / One.Long));
			Wiggle = 13.0 * FMath::Sin(One.Age * 40.0);
			if (One.Age >= One.Long)
			{
				One.Left = 0;
				One.Rest = FMath::FRandRange(3.0, 12.0);
			}
		}
		else
		{
			const bool bWas = One.Rest < 0.0;
			One.Rest -= Dt;
			if (FVector::Dist(One.Pos, Kirana) < 230.0 || bWas)
			{
				const double Way = FMath::RandBool() ? 1.0 : -1.0;
				const FVector To = One.Pos + FVector(Way * FMath::FRandRange(50.0, 150.0), 0.0, FMath::FRandRange(-24.0, 30.0));
				FHitResult Hit;
				// Hanya ke tempat yang masih dinding, bukan ke jendela.
				if (To.Z < UHouseStateSubsystem::InteriorOrigin.Z + 275.0 && To.Z > UHouseStateSubsystem::InteriorOrigin.Z + 185.0 && GetWorld()->LineTraceSingleByChannel(Hit, To + One.Normal * 60.0, To - One.Normal * 20.0, ECC_Visibility) && FVector::Dist(Hit.ImpactPoint, To) < 4.0)
				{
					One.From = One.Pos;
					One.To = Hit.ImpactPoint;
					One.Long = FVector::Dist(One.From, One.To) / 240.0;
					One.Age = 0.0;
					One.Left = 1;
					const FVector Go = (One.To - One.From).GetSafeNormal();
					One.Yaw = FMath::RadiansToDegrees(FMath::Atan2(Go.Z, Go.X * (One.Normal.Y > 0.0 ? 1.0 : -1.0)));
					Scared += bWas ? 0 : 1;
					if (Time - Clicked > 24.0)
					{
						Clicked = Time;
						RdtAsset::Play(House->Kirana.Get(), TEXT("cicak"), 0.2f, FMath::FRandRange(0.95f, 1.1f));
					}
				}
				One.Rest = FMath::Max(One.Rest, bWas ? 2.0 : 0.25);
			}
		}
		// Sumbu X modelnya kepala, sumbu Z punggungnya. Punggungnya menghadap ke ruangan.
		const FQuat Face = FRotationMatrix::MakeFromZX(One.Normal, FVector(One.Normal.Y > 0.0 ? 1.0 : -1.0, 0.0, 0.0)).ToQuat();
		Places.Add(FTransform(Face * FQuat(FVector::UpVector, FMath::DegreesToRadians((One.Normal.Y > 0.0 ? One.Yaw : -One.Yaw) + Wiggle)), One.Pos));
	}
	Geckos->BatchUpdateInstancesTransforms(0, Places, true, true, true);
}
