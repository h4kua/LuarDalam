#include "RdtLereng.h"
#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "HouseCarried.h"
#include "HouseStateSubsystem.h"
#include "RdtCharacters.h"
#include "RdtMath.h"
#include "RdtPuffs.h"
#include "RdtSound.h"

namespace
{
	const FVector& Zero = UHouseStateSubsystem::LerengOrigin;
	constexpr double Mud = -190.0, LogRadius = 46.0, Thick = 40.0;
	constexpr int32 Links = 10;
	/** Ukuran kait dan talinya di dunia Luar. Sedikit lebih besar dari sebenarnya supaya kelihatan dari layar Damar. */
	constexpr double HookSize = 0.085, RopeSize = 0.26;
}

const FVector ARdtLereng::RopeHand(0.0, 25.0, 98.0);
const FVector ARdtLereng::Seat(-120.0, -18.0, 0.0);
const FVector ARdtLereng::Chimney(340.0, -50.0, 604.0);

ARdtLereng::ARdtLereng()
{
	Origin = Zero;
	// Bongkahnya harus sudah di tempat sebelum yang berdiri di atasnya bergerak.
	PrimaryActorTick.TickGroup = TG_PrePhysics;
}

ARdtLereng* ARdtLereng::Find(const UWorld* World)
{
	for (ARdtLereng* Found : TActorRange<ARdtLereng>(World))
	{
		return Found;
	}
	return nullptr;
}

ARdtLereng* ARdtLereng::Build(UWorld* World)
{
	if (ARdtLereng* Found = Find(World))
	{
		return Found;
	}
	return World->SpawnActor<ARdtLereng>();
}

double ARdtLereng::Hill(double Y)
{
	const double Left = FMath::Max(-Y - 130.0, 0.0), Right = FMath::Max(Y - 130.0, 0.0);
	return Mud + 1500.0 * (1.0 - FMath::Exp(-Left / 1500.0)) + 0.14 * Left - 1500.0 * (1.0 - FMath::Exp(-FMath::Pow(Right / 1300.0, 1.1))) + 0.10 * Right;
}

double ARdtLereng::Whole(double Y)
{
	const double Left = FMath::Max(-Y - 330.0, 0.0), Right = FMath::Max(Y - 330.0, 0.0);
	return 1500.0 * (1.0 - FMath::Exp(-Left / 1500.0)) + 0.14 * Left - 1500.0 * (1.0 - FMath::Exp(-FMath::Pow(Right / 1300.0, 1.2))) + 0.10 * Right;
}

FVector ARdtLereng::At(const FVector& Spot) { return Zero + Spot; }

FVector ARdtLereng::GetHook(int32 Root)
{
	const FRoot& One = FLerengSim::GetRoots()[Root];
	return FVector(One.X, 205.0 * One.Side, One.Side < 0 ? 46.0 : 14.0);
}

FVector ARdtLereng::GetSwingHand(double Swing)
{
	// Lengannya ikut mendorong ayunannya: ke depan waktu kaitnya di depan.
	return FVector(-30.0, 26.0 + 14.0 * Swing, 118.0 + 7.0 * Swing);
}

FVector ARdtLereng::GetTop(int32 Slab) const
{
	const TArray<FSlab>& All = FLerengSim::GetSlabs();
	if (!All.IsValidIndex(Slab))
	{
		return FVector(Slab < 0 ? -150.0 : FLerengSim::GetEnd() + 150.0, 0.0, 0.0);
	}
	const FLerengSim::FMove& Move = GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Lereng.Moves[Slab];
	// Yang merosot sekaligus bergeser ke arah lembah.
	return FVector(All[Slab].GetMid(), All[Slab].Y - 0.30 * Move.Sink, All[Slab].Z + Move.Sink);
}

void ARdtLereng::BeginPlay()
{
	Super::BeginPlay();
	Put(TEXT("SM_TanahLereng"), FTransform(Zero));
	const double End = FLerengSim::GetEnd();
	// Kedua ujung jalannya, dinding di samping, dan dasar lumpurnya. Dasarnya jauh di bawah permukaan, jadi yang jatuh terbenam sampai leher.
	Wall(FVector(-490.0, 0.0, -100.0), FVector(500.0, 420.0, 100.0));
	Wall(FVector(End + 990.0, 0.0, -100.0), FVector(1000.0, 420.0, 100.0));
	Wall(FVector(End * 0.5, 0.0, -430.0), FVector(End * 0.5 + 200.0, 900.0, 100.0));
	Wall(FVector(-430.0, 0.0, 300.0), FVector(20.0, 420.0, 400.0));
	Wall(FVector(End + 1000.0, 0.0, 300.0), FVector(20.0, 420.0, 400.0));
	for (const double Side : {-1.0, 1.0})
	{
		Wall(FVector(-240.0, 300.0 * Side, 300.0), FVector(260.0, 20.0, 400.0));
		Wall(FVector(End + 500.0, 300.0 * Side, 300.0), FVector(520.0, 20.0, 400.0));
		Wall(FVector(End * 0.5, 330.0 * Side, 0.0), FVector(End * 0.5, 20.0, 700.0));
	}
	const FRandomStream Dice(17);
	for (const FSlab& One : FLerengSim::GetSlabs())
	{
		const bool bLog = One.Kind == ESlab::Rolls;
		UStaticMeshComponent* Part = Put(One.Kind == ESlab::Firm ? TEXT("SM_Bongkah_Diam") : One.Kind == ESlab::Slides ? TEXT("SM_Bongkah_Lunak") : bLog ? TEXT("SM_BatangGuling") : TEXT("SM_Bongkah_Retak"), FTransform(Zero), true);
		Part->SetRelativeScale3D(FVector((One.To - One.From) / 200.0, bLog ? 1.0 : Dice.FRandRange(0.94, 1.06), 1.0));
		Slabs.Add(Part);
		UBoxComponent* Box = NewObject<UBoxComponent>(this);
		Box->SetMobility(EComponentMobility::Movable);
		Box->SetBoxExtent(FVector((One.To - One.From) * 0.5 - 4.0, bLog ? 40.0 : 124.0, Thick));
		Box->SetupAttachment(RootComponent);
		Box->SetAbsolute(true, true, true);
		Box->SetCollisionProfileName(TEXT("BlockAllDynamic"));
		Box->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
		Box->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
		Box->RegisterComponent();
		Floors.Add(Box);
	}
	for (int32 Index = 0; Index < FLerengSim::GetRoots().Num(); ++Index)
	{
		const FRoot& One = FLerengSim::GetRoots()[Index];
		Put(One.bDry ? TEXT("SM_AkarKering") : TEXT("SM_AkarHidup"), FTransform(FRotator(0.0, One.Side < 0 ? 180.0 : 0.0, 0.0), At(GetHook(Index)), FVector(1.15, 1.0, One.Side < 0 ? 1.05 : 1.45)));
	}
	// Dua dari cerobong ke tangan Kirana, sisanya dari tangannya ke kait.
	for (int32 Index = 0; Index < Links + 1; ++Index)
	{
		Ropes.Add(Put(TEXT("SM_TaliIkat"), FTransform(Zero), true));
	}
	Hook = Put(TEXT("SM_KaitPayung"), FTransform(Zero), true);
	Stone = Put(TEXT("SM_BatuGelinding"), FTransform(Zero), true);
	Stone->SetVisibility(false);
	Tongue = Put(TEXT("SM_Longsor"), FTransform(Zero), true);
	Tongue->SetVisibility(false);
	Rumble = RdtAsset::Loop(this, TEXT("gelinding"));
	Dress();
	MoveSlabs(0.0f);
}

void ARdtLereng::Dress()
{
	const double End = FLerengSim::GetEnd();
	const FRandomStream Dice(63);
	// Hutan di kedua sisi yang utuh, dan pohon yang miring terbawa tanah di tempat yang longsor.
	struct FKind { const TCHAR* Mesh; int32 Count; double Near, Far, Low, High, Sunk; bool bTree; };
	const FKind Kinds[] = {{TEXT("SM_Pohon_A"), 90, 560.0, 4200.0, 0.9, 1.7, 45.0, true}, {TEXT("SM_Pohon_B"), 90, 560.0, 4200.0, 0.9, 1.7, 45.0, true}, {TEXT("SM_Semak_A"), 90, 420.0, 2200.0, 0.8, 1.6, 20.0, false}, {TEXT("SM_Semak_B"), 90, 420.0, 2200.0, 0.8, 1.6, 20.0, false},
		{TEXT("SM_Ilalang"), 260, 330.0, 1500.0, 0.8, 1.5, 6.0, false}, {TEXT("SM_Pakis"), 160, 330.0, 1300.0, 0.8, 1.5, 6.0, false}, {TEXT("SM_Rumput_A"), 420, 310.0, 1300.0, 0.8, 1.5, 4.0, false}, {TEXT("SM_Batu_A"), 60, 420.0, 2600.0, 0.6, 2.2, 20.0, false}, {TEXT("SM_Batu_B"), 60, 420.0, 2600.0, 0.6, 2.2, 20.0, false}};
	for (const FKind& Kind : Kinds)
	{
		TArray<FTransform> Spots;
		const bool bStone = FCString::Strstr(Kind.Mesh, TEXT("Batu")) != nullptr;
		for (int32 Index = 0; Index < Kind.Count; ++Index)
		{
			const bool bSlid = Index % 3 == 0 || (bStone && Index % 3 == 1);
			const double Side = Dice.FRand() < 0.6 ? -1.0 : 1.0, Y = Side * FMath::Lerp(Kind.Near, Kind.Far, FMath::Pow(Dice.FRand(), 1.6));
			const double X = bSlid ? Dice.FRandRange(300.0, End - 300.0) : Dice.FRand() < 0.4 ? Dice.FRandRange(-4200.0, -60.0) : Dice.FRandRange(End + 60.0, End + 4600.0);
			// Yang terbawa tanah miring ke arah lembah, tiap pohon tidak sama.
			const FRotator Lean(bSlid ? Dice.FRandRange(-16.0, 16.0) : 0.0, Dice.FRandRange(0.0, 360.0), 0.0);
			const FQuat Tilt = bSlid ? FQuat(FVector::XAxisVector, FMath::DegreesToRadians(-Dice.FRandRange(Kind.bTree ? 12.0 : 4.0, Kind.bTree ? 58.0 : 20.0))) : FQuat::Identity;
			Spots.Add(FTransform(Tilt * Lean.Quaternion(), At(FVector(X, Y, (bSlid ? Hill(Y) : Whole(Y)) - Kind.Sunk)), FVector(Dice.FRandRange(Kind.Low, Kind.High))));
		}
		PutMany(Kind.Mesh, Spots, Kind.bTree);
	}
	// Di belakang: angkot Bang Togar yang tidak bisa lewat, dan yang ikut menonton.
	struct FThing { const TCHAR* Mesh; double X, Y, Yaw, Pitch, Roll, Size, Raise; bool bSlid; };
	const FThing Things[] = {
		{TEXT("SM_Angkot"), -760.0, -40.0, 0.0, 0.0, 0.0, 1.0, 0.0, false}, {TEXT("SM_WargaB"), -520.0, 130.0, -10.0, 0.0, 0.0, 1.0, 0.0, false}, {TEXT("SM_WargaE"), -560.0, -210.0, 10.0, 0.0, 0.0, 0.78, 0.0, false}, {TEXT("SM_WargaC"), -600.0, 205.0, -20.0, 0.0, 0.0, 1.0, 0.0, false},
		{TEXT("SM_TiangListrik"), -330.0, 380.0, 90.0, 0.0, 0.0, 1.0, 0.0, false}, {TEXT("SM_Gerobak"), -60.0, -320.0, 14.0, 0.0, 0.0, 1.0, 0.0, false},
		// Yang ikut terbawa tanah. Tiap tempat diam punya sesuatu di sampingnya, jadi pemainnya tahu sudah sejauh mana.
		{TEXT("SM_Sepeda"), 1180.0, 300.0, 40.0, 0.0, -62.0, 1.0, 10.0, true}, {TEXT("SM_PagarJalur"), 1620.0, -330.0, 8.0, 0.0, -28.0, 1.0, 0.0, true}, {TEXT("SM_PagarJalur"), 1900.0, 330.0, -24.0, 9.0, -44.0, 1.0, 0.0, true},
		{TEXT("SM_TiangListrik"), 3280.0, -390.0, 90.0, 0.0, -26.0, 1.0, -40.0, true}, {TEXT("SM_Umbul"), 2500.0, 340.0, 20.0, 14.0, -22.0, 1.0, -20.0, true}, {TEXT("SM_Umbul"), 2900.0, -350.0, -10.0, -8.0, -18.0, 1.0, -20.0, true},
		{TEXT("SM_Warung"), 4500.0, -640.0, 78.0, 0.0, -15.0, 1.0, -70.0, true}, {TEXT("SM_Gerobak"), 4760.0, 390.0, 70.0, 8.0, -38.0, 1.0, 0.0, true}, {TEXT("SM_Jemuran"), 5400.0, -430.0, 12.0, 0.0, -20.0, 1.0, -20.0, true},
		{TEXT("SM_RumahWargaB"), 6950.0, -980.0, 84.0, 0.0, -11.0, 1.0, -120.0, true}, {TEXT("SM_TiangListrik"), 6300.0, 420.0, 80.0, 0.0, -48.0, 1.0, -30.0, true}, {TEXT("SM_Orangan"), 8500.0, 340.0, 200.0, 0.0, -30.0, 1.1, -20.0, true},
		{TEXT("SM_PosRonda"), 8740.0, -560.0, 82.0, 0.0, -18.0, 1.0, -60.0, true}, {TEXT("SM_Kandang"), 10000.0, -520.0, 84.0, 4.0, -14.0, 1.0, -50.0, true}, {TEXT("SM_TiangLampion"), 10380.0, 330.0, 0.0, 0.0, -36.0, 1.0, -20.0, true}, {TEXT("SM_PagarJalur"), 11600.0, 340.0, 12.0, 0.0, -36.0, 1.0, 0.0, true},
		// Di seberang: gapura jalan setapak, dan dua orang yang menunggu sambil melambai.
		{TEXT("SM_Gapura"), End + 560.0, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0, false}, {TEXT("SM_TiangLampion"), End + 420.0, -250.0, 0.0, 0.0, 0.0, 1.0, 0.0, false}, {TEXT("SM_TiangLampion"), End + 420.0, 250.0, 0.0, 0.0, 0.0, 1.0, 0.0, false},
		{TEXT("SM_WargaF"), End + 260.0, -240.0, 200.0, 0.0, 0.0, 1.0, 0.0, false}, {TEXT("SM_WargaE"), End + 330.0, -200.0, 190.0, 0.0, 0.0, 0.74, 0.0, false}, {TEXT("SM_RumahWargaA"), End + 1500.0, -900.0, 100.0, 0.0, 0.0, 1.0, -20.0, false}};
	for (const FThing& One : Things)
	{
		const double Ground = One.bSlid ? Hill(One.Y) : Whole(One.Y);
		Put(One.Mesh, FTransform(FQuat(FVector::XAxisVector, FMath::DegreesToRadians(One.Roll)) * FRotator(One.Pitch, One.Yaw, 0.0).Quaternion(), At(FVector(One.X, One.Y, Ground + One.Raise)), FVector(One.Size)));
	}
	for (const FVector& Hub : {FVector(140.0, -74.0, 40.0), FVector(140.0, 74.0, 40.0), FVector(-140.0, -74.0, 40.0), FVector(-140.0, 74.0, 40.0)})
	{
		Put(TEXT("SM_RodaAngkot"), FTransform(At(FVector(-760.0, -40.0, 0.0) + Hub)));
	}
	// Sawah di lembah sebelah kanan, lalu kampung dan pohon baikan yang sama dengan yang kelihatan dari halaman.
	const TCHAR* const Fields[] = {TEXT("SM_SawahA"), TEXT("SM_SawahB"), TEXT("SM_SawahC")};
	for (int32 Index = 0; Index < 8; ++Index)
	{
		const double Y = 2500.0 + 900.0 * (Index % 2);
		Put(Fields[Index % 3], FTransform(FRotator(0.0, 14.0 * (Index % 3), 0.0), At(FVector(1200.0 + 1650.0 * Index, Y, Hill(Y) + 40.0)), FVector(1.7)));
	}
	const TCHAR* const Homes[] = {TEXT("SM_RumahWargaA"), TEXT("SM_RumahWargaB"), TEXT("SM_RumahWargaC")};
	for (int32 Index = 0; Index < 6; ++Index)
	{
		const double Y = 4300.0 + 500.0 * (Index % 3);
		Put(Homes[Index % 3], FTransform(FRotator(0.0, 70.0 + 35.0 * Index, 0.0), At(FVector(2000.0 + 1900.0 * Index, Y, Hill(Y) + 10.0)), FVector(1.2)));
	}
	FarLights(At(FVector(End * 0.5, 0.0, 294.0)), false);
}

void ARdtLereng::MoveSlabs(float DeltaTime)
{
	const FLerengSim& Sim = GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Lereng;
	const TArray<FSlab>& All = FLerengSim::GetSlabs();
	const double Time = GetWorld()->GetTimeSeconds();
	for (int32 Index = 0; Index < All.Num(); ++Index)
	{
		const FSlab& One = All[Index];
		const FLerengSim::FMove& Move = Sim.Moves[Index];
		FVector Spot = GetTop(Index);
		FRotator Turn(0.0, 180.0 * (Index % 2), 0.0);
		const double Bend = One.Kind == ESlab::Rolls ? -Move.Drift / LogRadius : -0.05 * Move.Sink / 60.0;
		FVector Size = Slabs[Index]->GetRelativeScale3D();
		bool bSeen = true, bSolid = Move.Gone < 0.0;
		if (Move.Load > 0.0 && Move.Gone < 0.0)
		{
			// Bergetar makin keras sebelum lepas.
			const double Hard = Move.Load / FLerengSim::CrackLong;
			Spot += FVector(FMath::Sin(Time * 61.0), FMath::Sin(Time * 53.0 + 1.0), -4.0) * 1.8 * Hard;
			Turn.Pitch += 1.4 * Hard * FMath::Sin(Time * 47.0);
		}
		if (Move.Gone >= 0.0)
		{
			const double Fall = Move.Gone, Back = Move.Gone - (FLerengSim::BackLong - 1.3);
			if (Back > 0.0 && One.To > Sim.FrontX)
			{
				// Bongkah pengganti datang dari lereng atas, meluncur sampai ke tempatnya.
				const double Share = FMath::SmoothStep(0.0, 1.0, FMath::Min(1.0, Back / 1.25));
				Spot += FVector(0.0, -420.0 * (1.0 - Share), 30.0 * (1.0 - Share) - 40.0 * FMath::Sin(Share * UE_DOUBLE_PI));
			}
			else
			{
				Spot += FVector(0.0, 60.0 * Fall, -430.0 * Fall * Fall);
				Turn.Pitch += 26.0 * Fall;
				bSeen = Fall < 1.0;
			}
		}
		if (Ruin >= 0.0)
		{
			// Runtuh berurutan, dari yang paling jauh di belakang.
			const double Fall = FMath::Max(0.0, Ruin - (All.Num() - 1 - Index) * -0.05 - 1.7 + 0.05 * All.Num());
			Spot += FVector(0.0, 90.0 * Fall, -260.0 * Fall * Fall);
			Turn.Pitch += 20.0 * Fall;
			bSeen &= Fall < 1.6;
			bSolid &= Fall <= 0.0;
		}
		const FQuat Lean = FQuat(FVector::XAxisVector, Bend) * Turn.Quaternion();
		Slabs[Index]->SetVisibility(bSeen);
		Slabs[Index]->SetWorldTransform(FTransform(Lean, At(Spot) - FVector(0.0, 0.0, One.Kind == ESlab::Rolls ? LogRadius : 0.0), Size));
		Floors[Index]->SetCollisionEnabled(bSolid ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
		if (bSolid)
		{
			Floors[Index]->SetWorldLocation(At(GetTop(Index)) - FVector(0.0, 0.0, Thick));
		}
	}
}

void ARdtLereng::ShowRope(float DeltaTime)
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FLerengSim& Sim = House->Lereng;
	const AKiranaCharacter* Kirana = House->Kirana.Get();
	const bool bSeen = House->Beat == EStoryBeat::Lereng && !House->bTrail && House->House.IsValid() && Kirana && (!House->bScene || Kirana->IsOnRidge());
	Hook->SetVisibility(bSeen);
	for (UStaticMeshComponent* Link : Ropes)
	{
		Link->SetVisibility(bSeen);
	}
	if (!bSeen)
	{
		return;
	}
	const FTransform Room = House->House->GetTilted();
	const double Swing = Sim.GetSwing(), Time = GetWorld()->GetTimeSeconds();
	const FTransform Body = Kirana->GetMesh()->GetComponentTransform().GetRelativeTransform(House->GetRoomSpace()) * Room;
	const bool bPulls = Sim.Hook == EHook::Bitten;
	const FVector Hand = Body.TransformPosition(bPulls || Sim.Hook == EHook::Reels ? RopeHand : GetSwingHand(Swing));
	// Kait yang diayun: bandul di depan dan di belakang tangannya, searah jalannya.
	const FVector Ahead = FVector::XAxisVector;
	const double Angle = 1.25 * Swing;
	const FVector Hangs = Hand + (Ahead * FMath::Sin(Angle) - FVector::UpVector * FMath::Cos(Angle)) * 5.2;
	FVector Goal = Hangs;
	FQuat Turn = FQuat::FindBetweenNormals(-FVector::UpVector, (Hangs - Hand).GetSafeNormal());
	double Sag = 0.0;
	switch (Sim.Hook)
	{
	case EHook::Swing:
		FlyFrom = Hangs;
		if (Swing > 0.9 && !bWasSwung && !House->bScene && !Kirana->IsDown())
		{
			// Desirnya di puncak depan, jadi iramanya bisa didengar.
			RdtAsset::Play(this, TEXT("wusss"), 0.13f, 1.7f);
		}
		bWasSwung = Swing > 0.9;
		break;
	case EHook::Flies:
	{
		const double Share = FMath::Min(1.0, Sim.HookTime / FLerengSim::FlyLong);
		// Yang meleset jatuh pendek di depan.
		const FVector To = Sim.Root >= 0 ? At(GetHook(Sim.Root)) : FlyFrom + FVector(330.0, 60.0, -150.0);
		Goal = FMath::Lerp(FlyFrom, To, Share) + FVector(0.0, 0.0, 70.0 * FMath::Sin(Share * UE_DOUBLE_PI));
		Turn = FQuat(FVector::YAxisVector, -14.0 * Share);
		Sag = 26.0;
		break;
	}
	case EHook::Bitten:
		Goal = At(GetHook(Sim.Root)) + FVector(0.0, 0.0, 3.0);
		Turn = FQuat::FindBetweenNormals(-FVector::UpVector, (Goal - Hand).GetSafeNormal());
		Tight = RdtMath::Ease(Tight, Sim.bHolding ? 1.0 : 0.0, double(DeltaTime), 12.0);
		// Kendor kalau tidak ditahan. Hampir habis tenaganya, talinya bergetar.
		Sag = FMath::Lerp(FMath::Clamp((Goal - Hand).Size() * 0.16, 10.0, 95.0), 1.5, Tight) + (Sim.bHolding && Sim.Grip < 0.4 ? 3.0 * FMath::Sin(Time * 70.0) : 0.0);
		break;
	case EHook::Reels:
	{
		const double Share = FMath::Min(1.0, Sim.HookTime / FLerengSim::ReelLong);
		Goal = FMath::Lerp(Tip, Hangs, FMath::SmoothStep(0.0, 1.0, FMath::Min(1.0, 0.12 + Share)));
		Sag = 34.0 * (1.0 - Share);
		break;
	}
	}
	if (Sim.Hook != EHook::Bitten)
	{
		Tight = 0.0;
	}
	if (Sim.Hook != EHook::Reels)
	{
		Tip = Goal;
	}
	Hook->SetWorldTransform(FTransform(Turn, Goal, FVector(HookSize)));
	const auto Stretch = [this](int32 Index, const FVector& From, const FVector& To)
	{
		const FVector Way = To - From;
		Ropes[Index]->SetWorldTransform(FTransform(Way.Rotation(), From, FVector(FMath::Max(0.001, Way.Size() / 100.0), RopeSize, RopeSize)));
	};
	Stretch(0, Room.TransformPosition(Chimney), Hand);
	FVector Was = Hand;
	for (int32 Index = 1; Index <= Links; ++Index)
	{
		const double Share = double(Index) / Links;
		const FVector Next = FMath::Lerp(Hand, Goal, Share) - FVector(0.0, 0.0, 4.0 * Sag * Share * (1.0 - Share));
		Stretch(Index, Was, Next);
		Was = Next;
	}
}

void ARdtLereng::ShowStone(float DeltaTime)
{
	const FLerengSim& Sim = GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Lereng;
	const bool bRolls = Sim.StoneTime >= 0.0 && Ruin < 0.0;
	Stone->SetVisibility(bRolls);
	if (!bRolls)
	{
		return;
	}
	const FSlab& Slab = FLerengSim::GetSlabs()[Sim.StoneAt];
	const double Y = Sim.GetStoneY(), Step = FMath::Abs(Y) < 170.0 ? FMath::SmoothStep(170.0, 110.0, FMath::Abs(Y)) : 0.0;
	const double Ground = FMath::Lerp(Hill(Y), GetTop(Sim.StoneAt).Z, Step), Hop = 34.0 * FMath::Abs(FMath::Sin(Y / 150.0));
	const FVector Spot = At(FVector(Slab.GetMid(), Y, Ground + 48.0 + Hop));
	Stone->SetWorldTransform(FTransform(FQuat(FVector::XAxisVector, -Y / 50.0) * FQuat(FVector::ZAxisVector, 0.7), Spot, FVector(1.1)));
	if (DustWait <= 0.0)
	{
		ARdtPuffs::Dust(GetWorld(), Spot - FVector(0.0, 0.0, 46.0), FVector(40.0, 30.0, 10.0), 5, 16.0f, 120.0f);
	}
}

void ARdtLereng::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	FLerengSim& Sim = House->Lereng;
	const bool bPlays = House->Beat == EStoryBeat::Lereng && !House->bTrail && !House->bScene;
	if (bPlays)
	{
		Sim.Advance(DeltaTime, House->LerengNow);
	}
	House->LerengNow.bThrow = House->LerengNow.bClimb = false;
	if (Ruin >= 0.0)
	{
		Ruin += DeltaTime;
	}
	DustWait -= DeltaTime;
	MoveSlabs(DeltaTime);
	ShowRope(DeltaTime);
	ShowStone(DeltaTime);
	// Lidah longsorannya mengejar dari belakang.
	const bool bFront = Sim.FrontX > 0.0 || Ruin >= 0.0;
	Tongue->SetVisibility(bFront);
	const double Edge = Ruin >= 0.0 ? 9500.0 + 1100.0 * Ruin : Sim.FrontX;
	if (bFront)
	{
		const double Time = GetWorld()->GetTimeSeconds();
		Tongue->SetWorldTransform(FTransform(FRotator(0.0, 6.0 * FMath::Sin(Time * 1.7), 0.0), At(FVector(Edge - 260.0, 30.0 * FMath::Sin(Time * 2.3), -150.0 + 12.0 * FMath::Sin(Time * 7.0))), FVector(1.2, 1.1, 1.25)));
		if (DustWait <= 0.0)
		{
			ARdtPuffs::Dust(GetWorld(), At(FVector(Edge - 60.0, FMath::FRandRange(-260.0, 260.0), -60.0)), FVector(90.0, 180.0, 40.0), 9, 34.0f, 190.0f);
		}
		if (bPlays)
		{
			House->Quake = FMath::Max(House->Quake, 0.16);
		}
	}
	if (DustWait <= 0.0)
	{
		DustWait = 0.13;
		// Tanah berguguran dari tepi bongkah yang sedang diinjak.
		if (Sim.On >= 0 && FLerengSim::GetSlabs()[Sim.On].Kind != ESlab::Firm && bPlays)
		{
			const FSlab& One = FLerengSim::GetSlabs()[Sim.On];
			const FVector Top = GetTop(Sim.On);
			ARdtPuffs::Dust(GetWorld(), At(Top + FVector(FMath::FRandRange(-0.5, 0.5) * (One.To - One.From), FMath::RandBool() ? 118.0 : -118.0, -12.0)), FVector(24.0, 8.0, 6.0), 2, 7.0f, 40.0f);
		}
	}
	if (Rumble)
	{
		const double Loud = bFront ? 0.5 : Sim.StoneTime >= 0.0 ? 0.34 * FMath::SmoothStep(0.0, 1.6, Sim.StoneTime) * (1.0 - FMath::SmoothStep(3.0, 4.6, Sim.StoneTime)) : 0.0;
		Shake = RdtMath::Ease(Shake, bPlays || Ruin >= 0.0 ? Loud : 0.0, double(DeltaTime), 5.0);
		Rumble->SetVolumeMultiplier(FMath::Max(0.001f, float(Shake) * RdtAsset::GetRoom()));
		Rumble->SetPitchMultiplier(bFront ? 0.55f : 0.8f);
	}
}
