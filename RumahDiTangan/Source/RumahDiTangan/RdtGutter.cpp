#include "RdtGutter.h"
#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "HouseCarried.h"
#include "HouseStateSubsystem.h"
#include "RumahDiTangan.h"
#include "OutsideView.h"
#include "RdtCharacters.h"
#include "RdtMath.h"
#include "RdtPuffs.h"
#include "RdtSound.h"
#include "RdtGutterPlants.inl"

namespace
{
	const FVector& Zero = UHouseStateSubsystem::GutterOrigin;
	/** Permukaan halaman di tepi tebing. */
	constexpr double YardTop = 4594.0;

	/** Benda yang disusun menurut jalurnya. Side = -1 dicerminkan. */
	FTransform OnTrack(int32 Leg, double S, double Side = 1.0)
	{
		const FVector Way = FGutterSim::Way(Leg, S).GetSafeNormal2D();
		return FTransform(Way.Rotation(), Zero + FGutterSim::At(Leg, S), FVector(1.0, Side, 1.0));
	}
}

namespace
{
	FTransform Lowered(FTransform Spot)
	{
		Spot.AddToTranslation(FVector(0.0, 0.0, -ARdtGutter::Seat));
		return Spot;
	}
}

const FVector ARdtGutter::Tree = FVector(0.0, -400000.0, 0.0) + FVector(20500.0, 8200.0, 4300.0);
const FVector ARdtGutter::Mill = FVector(0.0, -400000.0, 0.0) + FVector(-1500.0, 15000.0, -560.0);
const FVector ARdtGutter::Hall = FVector(0.0, -400000.0, 0.0) + FVector(-19000.0, 12500.0, 1500.0);

FVector ARdtGutter::GetMouth() { return UHouseStateSubsystem::GutterOrigin + FGutterSim::At(0, 0.0); }
FVector ARdtGutter::GetYard() { return UHouseStateSubsystem::GutterOrigin + FVector(-430.0, -60.0, YardTop); }

ARdtGutter* ARdtGutter::Find(const UWorld* World)
{
	for (ARdtGutter* Found : TActorRange<ARdtGutter>(World))
	{
		return Found;
	}
	return nullptr;
}

ARdtGutter* ARdtGutter::Build(UWorld* World)
{
	if (ARdtGutter* Found = Find(World))
	{
		return Found;
	}
	ARdtGutter* Made = World->SpawnActor<ARdtGutter>();
	AOutsideView::Join(*Made);
	return Made;
}

ARdtGutter::ARdtGutter()
{
	Origin = Zero;
}

void ARdtGutter::BeginPlay()
{
	Super::BeginPlay();
	const FTransform Here(Zero);
	Cliff = Put(TEXT("SM_TebingTalang"), Here);
	// Tubuh jatuh mencari tanahnya di tebing ini. Selain itu tidak ada yang menabraknya.
	Cliff->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Cliff->SetCollisionResponseToAllChannels(ECR_Ignore);
	Cliff->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Block);
	for (int32 Leg = 0; Leg < FGutterSim::Legs; ++Leg)
	{
		Put(*FString::Printf(TEXT("SM_Talang_%d"), Leg), Here);
	}
	Put(TEXT("SM_AirTalang"), Here)->SetCastShadow(false);

	TArray<FTransform> Slits, Posts, Drips, Cradles;
	for (int32 Leg = 0; Leg < FGutterSim::Legs; ++Leg)
	{
		const FGutterLeg& Now = FGutterSim::GetLeg(Leg);
		for (int32 Index = 0; Index < Now.GateCount; ++Index)
		{
			const FGutterGate& Gate = Now.Gates[Index];
			(Gate.Kind == EGutterGate::Slit ? Slits : Gate.Kind == EGutterGate::Post ? Posts : Drips).Add(Lowered(OnTrack(Leg, Gate.At, Gate.Side < 0 ? -1.0 : 1.0)));
		}
	}
	for (int32 Rest = 0; Rest < FGutterSim::Rests; ++Rest)
	{
		const FTransform Spot = Lowered(OnTrack(Rest, 0.0));
		Cradles.Add(Spot);
		const double Side = FGutterSim::HookSide(Rest);
		Hooks.Add(Put(TEXT("SM_TalangKait"), FTransform(Spot.GetRotation(), Spot.TransformPosition(FVector(0.0, 58.0 * Side, 134.0)), FVector(1.0, Side, 1.0)), true));
		Glow(Spot.TransformPosition(FVector(0.0, -104.0, 118.0)), Candle, 6.0f, 460.0f);
	}
	PutMany(TEXT("SM_TalangCelah"), Slits);
	PutMany(TEXT("SM_TalangTiang"), Posts);
	PutMany(TEXT("SM_TalangTetes"), Drips, false);
	PutMany(TEXT("SM_TalangDudukan"), Cradles);

	TArray<FTransform> Plants[UE_ARRAY_COUNT(GutterPlantNames)];
	for (const auto& Plant : GutterPlants)
	{
		Plants[Plant.Kind].Add(FTransform(FRotator(0.0, Plant.Yaw, 0.0), Zero + FVector(Plant.X, Plant.Y, Plant.Z), FVector(Plant.Size)));
	}
	for (int32 Kind = 0; Kind < int32(UE_ARRAY_COUNT(GutterPlantNames)); ++Kind)
	{
		PutMany(GutterPlantNames[Kind], Plants[Kind], Kind < 2);
	}

	// Halaman di tepi tebing: lantai, dan batas yang tidak kelihatan di sekelilingnya.
	Wall(FVector(-300.0, 0.0, YardTop - 60.0), FVector(700.0, 700.0, 60.0));
	Wall(FVector(-300.0, 440.0, YardTop + 200.0), FVector(700.0, 20.0, 260.0));
	Wall(FVector(-300.0, -440.0, YardTop + 200.0), FVector(700.0, 20.0, 260.0));
	Wall(FVector(-900.0, 0.0, YardTop + 200.0), FVector(20.0, 460.0, 260.0));
	Wall(FVector(110.0, 0.0, YardTop + 200.0), FVector(20.0, 460.0, 260.0));

	FarLights(Zero + FVector(0.0, 0.0, YardTop));
	for (const int32 Leg : {FGutterSim::SteepLeg, FGutterSim::GentleLeg})
	{
		const FTransform End = OnTrack(Leg, FGutterSim::GetLeg(Leg).Long);
		FVector Spot = End.TransformPosition(FVector(210.0, 0.0, 0.0));
		Spot.Z = GetGround(Spot);
		Put(TEXT("SM_Jerami"), FTransform(End.GetRotation(), Spot - FVector(0.0, 0.0, 6.0), FVector(1.25)));
	}

	Dress();
	Fill = Glow(Zero, FLinearColor(1.0f, 0.76f, 0.52f), 2.6f, 560.0f);
	Bush = Put(TEXT("SM_Semak_A"), FTransform(FRotator::ZeroRotator, Zero - FVector(0.0, 0.0, 9000.0), FVector(1.7)), true);
	Beam = NewObject<USpotLightComponent>(this);
	Beam->SetMobility(EComponentMobility::Movable);
	Beam->SetupAttachment(RootComponent);
	Beam->SetAbsolute(true, true, true);
	Beam->SetCastShadows(false);
	Beam->bUseInverseSquaredFalloff = false;
	Beam->LightFalloffExponent = 1.6f;
	Beam->SetLightColor(Candle);
	Beam->SetIntensity(11.0f);
	Beam->SetAttenuationRadius(2300.0f);
	Beam->SetInnerConeAngle(16.0f);
	Beam->SetOuterConeAngle(42.0f);
	Beam->RegisterComponent();

	SlideSound = RdtAsset::Loop(this, TEXT("luncur"));
	WindSound = RdtAsset::Loop(this, TEXT("terbang"));
}

FTransform ARdtGutter::GetEye(const UHouseStateSubsystem& House)
{
	const FTransform& Outer = House.House->Tilted->GetComponentTransform();
	const FVector Spot = Outer.TransformPosition(FVector(1030.0, 0.0, 215.0 + UHouseStateSubsystem::AtticHeight));
	const FQuat Turn = Outer.GetRotation() * FRotator(House.Lamps.View.Y, House.Lamps.View.X, 0.0).Quaternion();
	return FTransform(Turn, Spot);
}

int32 ARdtGutter::GetLamp(const UHouseStateSubsystem& House)
{
	const FTransform Eye = GetEye(House);
	const FVector Offs[FLampSim::Count] = {Tree + FVector(0.0, 0.0, 1500.0) - Eye.GetLocation(), Mill + FVector(260.0, -320.0, 760.0) - Eye.GetLocation(), Hall + FVector(0.0, 0.0, 480.0) - Eye.GetLocation()};
	return FLampSim::Pick(Eye.GetUnitAxis(EAxis::X), Offs);
}

double ARdtGutter::GetGround(const FVector& Above) const
{
	FHitResult Hit;
	FCollisionQueryParams Query;
	Query.bTraceComplex = true;
	const bool bFound = Cliff && Cliff->LineTraceComponent(Hit, Above + FVector(0.0, 0.0, 900.0), Above - FVector(0.0, 0.0, 2600.0), Query);
	return bFound ? Hit.ImpactPoint.Z : Above.Z;
}

TOptional<FVector> ARdtGutter::FindLedge(int32 Leg, double S, double Side, double Least) const
{
	const FVector Rail = Zero + FGutterSim::At(Leg, S), Way = FGutterSim::Way(Leg, S).GetSafeNormal2D(), Right = FVector::UpVector ^ Way;
	double Best = 260.0;
	TOptional<FVector> Found;
	for (double Off = Least; Off < Least + 420.0; Off += 70.0)
	{
		FVector Spot = Rail + Right * Side * Off;
		Spot.Z = GetGround(Spot);
		const double Steep = FMath::Abs(GetGround(Spot + Right * 70.0) - GetGround(Spot - Right * 70.0)) + FMath::Abs(GetGround(Spot + Way * 70.0) - GetGround(Spot - Way * 70.0));
		const double Cost = Steep + 0.6 * FMath::Abs(Spot.Z - Rail.Z + 60.0) + 0.1 * (Off - Least);
		if (Cost >= Best)
		{
			continue;
		}
		bool bClear = true;
		for (int32 Other = 0; Other < FGutterSim::Legs && bClear; ++Other)
		{
			for (double Along = 0.0; Along < FGutterSim::GetLeg(Other).Long && bClear; Along += 120.0)
			{
				const FVector Near = Zero + FGutterSim::At(Other, Along) - Spot;
				bClear = Near.Size2D() > Least - 20.0 || Near.Z > 900.0 || Near.Z < -300.0;
			}
		}
		if (bClear)
		{
			Best = Cost;
			Found = Spot;
		}
	}
	return Found;
}

void ARdtGutter::Dress()
{
	// Tanjung ini cuma ditinggali keluarga Damar. Jadi yang ada di pinggir jalurnya bekas Kakek merawat talang, dan yang kebetulan sampai ke situ.
	enum class ESight : uint8 { Vane, Wardrobe, Bench, Crow, Kite, Eyes, Fireflies, Bananas };
	struct FSight { int32 Leg; double Share, Side; ESight Kind; };
	// Jendela besar Kirana menghadap ke kanan jalur, jadi kebanyakan ditaruh di kanan.
	static const FSight Sights[] = {
		{0, 0.06, 1.0, ESight::Vane}, {0, 0.17, 1.0, ESight::Fireflies}, {0, 0.24, -1.0, ESight::Vane}, {0, 0.34, 1.0, ESight::Wardrobe}, {0, 0.47, 1.0, ESight::Bananas}, {0, 0.58, -1.0, ESight::Bench}, {0, 0.68, 1.0, ESight::Kite}, {0, 0.86, 1.0, ESight::Bench},
		{1, 0.10, 1.0, ESight::Vane}, {1, 0.24, 1.0, ESight::Fireflies}, {1, 0.34, -1.0, ESight::Bananas}, {1, 0.45, 1.0, ESight::Eyes}, {1, 0.60, 1.0, ESight::Vane}, {1, 0.72, 1.0, ESight::Bananas}, {1, 0.85, 1.0, ESight::Crow},
		{2, 0.08, -1.0, ESight::Bench}, {2, 0.18, 1.0, ESight::Vane}, {2, 0.32, 1.0, ESight::Crow}, {2, 0.46, 1.0, ESight::Bananas}, {2, 0.60, 1.0, ESight::Fireflies}, {2, 0.72, -1.0, ESight::Crow}, {2, 0.84, 1.0, ESight::Vane},
		{4, 0.18, 1.0, ESight::Crow}, {4, 0.45, 1.0, ESight::Vane}, {4, 0.74, 1.0, ESight::Fireflies},
		{5, 0.10, 1.0, ESight::Crow}, {5, 0.28, 1.0, ESight::Bench}, {5, 0.46, -1.0, ESight::Crow}, {5, 0.58, 1.0, ESight::Fireflies}, {5, 0.80, 1.0, ESight::Crow},
	};
	int32 Placed = 0;
	for (const FSight& Sight : Sights)
	{
		const double Long = FGutterSim::GetLeg(Sight.Leg).Long;
		// Dicoba bergeser sedikit maju dulu, baru ke sisi seberang.
		TOptional<FVector> Ledge;
		double S = Sight.Share * Long;
		for (int32 Try = 0; Try < 10 && !Ledge; ++Try)
		{
			S = FMath::Min(Sight.Share * Long + 110.0 * (Try % 5), Long - 150.0);
			Ledge = FindLedge(Sight.Leg, S, Try < 5 ? Sight.Side : -Sight.Side, 200.0);
		}
		if (!Ledge)
		{
			UE_LOG(LogRdt, Display, TEXT("RDT_PINGGIR|ruas %d %.2f tidak dapat tempat"), Sight.Leg, Sight.Share);
			continue;
		}
		++Placed;
		const FVector Spot = *Ledge, Way = FGutterSim::Way(Sight.Leg, S).GetSafeNormal2D();
		// Menghadap ke talang.
		const double Yaw = (Zero + FGutterSim::At(Sight.Leg, S) - Spot).Rotation().Yaw;
		const FTransform Stand(FRotator(0.0, Yaw, 0.0), Spot);
		switch (Sight.Kind)
		{
		case ESight::Vane:
			// Baling-baling buatan Kakek, supaya gagaknya tidak bersarang di talang.
			Put(TEXT("SM_KitiranTiang"), Stand);
			Blades.Add(Put(TEXT("SM_KitiranBaling"), FTransform(Stand.GetRotation(), Stand.TransformPosition(FVector(33.0, 0.0, 352.0))), true));
			break;
		case ESight::Wardrobe:
			// "Dulu Kakek nurunin lemari lewat sini. Utuh, kok." Ternyata tidak.
			Put(TEXT("SM_LemariBaju"), FTransform(FRotator(0.0, Yaw + 24.0, 68.0), Stand.TransformPosition(FVector(0.0, 70.0, 46.0))));
			Put(TEXT("SM_LipatanBaju"), FTransform(FRotator(0.0, Yaw - 30.0, 0.0), Stand.TransformPosition(FVector(80.0, -70.0, 4.0))));
			Glow(Stand.TransformPosition(FVector(120.0, 0.0, 170.0)), Candle, 3.0f, 420.0f);
			break;
		case ESight::Bench:
			// Tempat Kakek duduk kalau capek membersihkan talang. Lampionnya dari pesta tahun lalu.
			Put(TEXT("SM_BangkuKakek"), Stand);
			Put(TEXT("SM_TiangLampion"), FTransform(FRotator(0.0, Yaw + 60.0, 0.0), Stand.TransformPosition(FVector(-20.0, 130.0, 0.0))));
			Put(TEXT("SM_TumpukGenteng"), FTransform(FRotator(0.0, Yaw + 15.0, 0.0), Stand.TransformPosition(FVector(20.0, -120.0, 0.0))));
			Glow(Stand.TransformPosition(FVector(50.0, 130.0, 190.0)), Candle, 5.0f, 620.0f);
			break;
		case ESight::Kite:
			// Layangan Ucup. Orangnya masih mencari sampai pagi.
			Put(TEXT("SM_PohonGagak"), FTransform(FRotator(0.0, Yaw + 40.0, 0.0), Spot));
			Put(TEXT("SM_LayanganUcup"), FTransform(FRotator(12.0, Yaw, 24.0), Stand.TransformPosition(FVector(40.0, 30.0, 300.0)), FVector(1.7)));
			break;
		case ESight::Crow:
			// Makin ke bawah makin banyak gagaknya. Sarangnya nanti dipanjat di Tempuran.
			Put(TEXT("SM_PohonGagak"), FTransform(FRotator(0.0, Yaw + 25.0 * Placed, 0.0), Spot));
			break;
		case ESight::Bananas:
			// Pisang liar, tumbuh dari bonggol yang dulu dibuang Kakek ke tebing.
			Put(TEXT("SM_Pisang"), Stand)->SetCastShadow(false);
			Put(TEXT("SM_Pisang"), FTransform(FRotator(0.0, Yaw + 130.0, 0.0), Stand.TransformPosition(FVector(-70.0, 150.0, 0.0)), FVector(0.75)));
			break;
		case ESight::Eyes:
			// Ada yang ikut turun. Belum boleh ketahuan siapa.
			Put(TEXT("SM_Semak_A"), FTransform(FRotator(0.0, Yaw, 0.0), Spot, FVector(1.25)));
			Watcher = Put(TEXT("SM_OyenMata"), FTransform(FRotator(0.0, Yaw + 90.0, 0.0), Stand.TransformPosition(FVector(70.0, 8.0, 40.0)), FVector(0.22)), true);
			break;
		case ESight::Fireflies:
			Swarms.Add(Spot + FVector(0.0, 0.0, 170.0));
			for (int32 Index = 0; Index < 5; ++Index)
			{
				Flies.Add(Soft(FLinearColor(1.5f, 3.2f, 0.45f)));
			}
			break;
		}
	}
	// Jalan pulang dan jalan yang putus, dua-duanya kelihatan dari tebing.
	const FVector Yard = Zero + FVector(0.0, 0.0, YardTop);
	const FVector Rope = Yard + FVector(-200.0, -1500.0, 330.0);
	Put(TEXT("SM_KabelKeranjang"), FTransform((Rope - Tree - FVector(0.0, 0.0, 700.0)).Rotation(), Rope, FVector(4.8, 3.0, 3.0)));
	Put(TEXT("SM_JembatanPutus"), FTransform(Yard + FVector(-1060.0, 0.0, 0.0)));
	UE_LOG(LogRdt, Display, TEXT("RDT_PINGGIR|%d dari %d tempat terisi"), Placed, int32(UE_ARRAY_COUNT(Sights)));
}

void ARdtGutter::FindLanding()
{
	const FGutterSim& Sim = GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Gutter;
	const FVector Way = Sim.Way(Sim.Leg, Sim.S).GetSafeNormal2D(), Right = FVector::UpVector ^ Way, From = Zero + Sim.GetSpot();
	double Best = 1.0e9;
	for (const double Side : {-420.0, -320.0, -230.0, 230.0, 320.0, 420.0})
	{
		for (const double Along : {120.0, 260.0, 400.0})
		{
			FVector Spot = From + Right * Side + Way * Along;
			Spot.Z = GetGround(Spot);
			const double Steep = FMath::Abs(GetGround(Spot + Right * 60.0) - GetGround(Spot - Right * 60.0)) + FMath::Abs(GetGround(Spot + Way * 60.0) - GetGround(Spot - Way * 60.0));
			// Yang landai lebih penting. Mendarat di atas talangnya sendiri terlihat aneh.
			const double Cost = Steep + 0.25 * FMath::Abs(From.Z - Spot.Z) + (Spot.Z > From.Z - 20.0 ? 220.0 : 0.0);
			if (Cost < Best)
			{
				Best = Cost;
				Landing = Spot;
			}
		}
	}
	Bush->SetWorldLocationAndRotation(Landing - FVector(0.0, 0.0, 14.0), FRotator(0.0, FMath::FRandRange(0.0, 360.0), 0.0));
}

FVector ARdtGutter::GetTumble(double& Turn) const
{
	const FGutterSim& Sim = GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Gutter;
	const FVector From = Zero + Sim.GetSpot();
	const double Alpha = FMath::Clamp(Sim.PhaseTime / 0.95, 0.0, 1.0);
	Turn = FMath::SmoothStep(0.0, 1.0, Alpha);
	const FVector To = (bLands ? Landing : From) + FVector(0.0, 0.0, 22.0);
	FVector Spot = FMath::Lerp(From, To, Alpha);
	Spot.Z = FMath::Lerp(From.Z, To.Z, Alpha * Alpha) + 130.0 * FMath::Sin(Alpha * UE_DOUBLE_PI);
	return Spot;
}

FVector ARdtGutter::GetValley() const
{
	const FGutterSim& Sim = GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Gutter;
	FVector Spot = Zero + Sim.At(Sim.Leg, 1.0e6) + FVector(0.0, 700.0, 0.0);
	Spot.Z = GetGround(Spot);
	return Spot;
}

void ARdtGutter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FGutterSim& Sim = House->Gutter;
	const double Time = GetWorld()->GetTimeSeconds();
	if (const bool bFalls = House->bGutter && Sim.Phase == FGutterSim::EPhase::Fall; bFalls != bLands)
	{
		if (bFalls)
		{
			FindLanding();
		}
		bLands = bFalls;
		bRustled = false;
	}
	if (bLands && !bRustled && Sim.PhaseTime > 0.9)
	{
		bRustled = true;
		RdtAsset::Vary(this, TEXT("bentur_lunak"), 3, 0.8f, 0.0f, 0.8f);
		RdtAsset::Play(this, TEXT("daun_gugur"), 0.8f);
		ARdtPuffs::Dust(GetWorld(), Landing + FVector(0.0, 0.0, 40.0), FVector(60.0, 60.0, 20.0), 12, 12.0f, 150.0f);
	}
	for (int32 Rest = 0; Rest < Hooks.Num(); ++Rest)
	{
		const bool bHere = Sim.Rest == Rest && House->bGutter;
		const double Open = bHere ? (Sim.Phase == FGutterSim::EPhase::Rest ? Sim.Hook : 1.0) : Rest < Sim.Rest ? 1.0 : 0.0;
		const double Side = FGutterSim::HookSide(Rest);
		const double Rattle = Open > 0.02 && Open < 0.98 ? 3.0 * FMath::Sin(Time * 45.0) : 0.0;
		const FQuat Lifted(FVector::XAxisVector, FMath::DegreesToRadians(Side * (70.0 * Open + Rattle)));
		Hooks[Rest]->SetWorldRotation(OnTrack(Rest, 0.0).GetRotation() * Lifted);
	}
	for (int32 Index = 0; Index < Blades.Num(); ++Index)
	{
		Blades[Index]->AddLocalRotation(FRotator(0.0, 0.0, DeltaTime * (70.0 + 40.0 * FMath::Sin(Time * 0.4 + Index))));
	}
	const ADamarCharacter* Damar = House->Damar.Get();
	const AHouseCarried* Carried = House->House.Get();
	if (Watcher && Carried)
	{
		// Mengedip pelan dari jauh, dan hilang sebelum rumahnya terlalu dekat.
		const double Far = FVector::Dist(Carried->GetActorLocation(), Watcher->GetComponentLocation());
		Watcher->SetVisibility(Far > 420.0 && Far < 3200.0 && FMath::Fmod(Time, 2.6) > 0.16);
	}
	for (int32 Index = 0; Index < Flies.Num() && Carried; ++Index)
	{
		const FVector& Middle = Swarms[Index / 5];
		const FVector Off(130.0 * FMath::Sin(Time * 0.5 + Index * 2.1), 130.0 * FMath::Cos(Time * 0.43 + Index * 1.3), 80.0 * FMath::Sin(Time * 0.8 + Index * 0.9));
		const double Blink = FMath::Square(FMath::Max(0.0, FMath::Sin(Time * 1.4 + Index * 1.9)));
		const FVector Toward = (Carried->GetActorLocation() - Middle - Off).GetSafeNormal();
		Flies[Index]->SetWorldTransform(FTransform(FQuat::FindBetweenNormals(FVector::UpVector, Toward), Middle + Off, FVector(0.02 + 0.13 * Blink)));
	}
	if (Damar && Carried)
	{
		const FVector Way = House->bGutter ? Sim.Way(Sim.Leg, Sim.S) : Damar->GetActorForwardVector();
		Beam->SetWorldLocationAndRotation(Carried->GetActorLocation() + Way * 45.0 + FVector(0.0, 0.0, 14.0), (Way - FVector(0.0, 0.0, 0.12)).Rotation());
		Fill->SetWorldLocation(Damar->GetActorLocation() + Way * (House->bScene && !House->bGutter ? 190.0 : -170.0) + FVector(0.0, 0.0, 120.0));
	}
	const bool bRides = House->bGutter && Sim.Phase == FGutterSim::EPhase::Ride;
	const double Fast = bRides ? FMath::Clamp(Sim.V / 800.0, 0.0, 1.2) : 0.0;
	if (SlideSound)
	{
		SlideSound->SetVolumeMultiplier(FMath::Max(0.001f, float(0.55 * Fast) * RdtAsset::GetRoom()));
		SlideSound->SetPitchMultiplier(float(0.75 + 0.35 * Fast));
	}
	if (WindSound)
	{
		WindSound->SetVolumeMultiplier(FMath::Max(0.001f, float(0.30 * Fast * Fast) * RdtAsset::GetRoom()));
	}
	Spray += DeltaTime * (bRides ? 3.0 + 7.0 * Fast + (Sim.bBraking ? 8.0 : 0.0) : 0.0);
	if (Spray > 1.0)
	{
		Spray = 0.0;
		ARdtPuffs::Splash(GetWorld(), Zero + Sim.GetSpot() - Sim.Way(Sim.Leg, Sim.S) * 20.0 + FVector(0.0, 0.0, 8.0), 18.0f, 3, 4.5f, float(70.0 + 90.0 * Fast));
		if (Sim.bBraking)
		{
			ARdtPuffs::Dust(GetWorld(), Zero + Sim.GetSpot() + FVector(0.0, 0.0, 8.0), FVector(12.0, 12.0, 4.0), 1, float(6.0 + 8.0 * Sim.Heat), 40.0f);
		}
	}
}
