#include "RdtStairs.h"
#include "RdtCelah.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HouseCarried.h"
#include "HouseStateSubsystem.h"
#include "RdtCharacters.h"
#include "RdtGameMode.h"
#include "RdtMend.h"
#include "RdtPad.h"
#include "RdtPuffs.h"
#include "RdtSound.h"
#include "RdtTilt.h"
#include "RumahDiTangan.h"

namespace
{
	/** Tempat tidur tiap ayam: tiga di papan setrika, dua di kasur, dan Mbok Jum di batang pohon. */
	const FVector Nests[RdtStairs::Hens] = {
		FVector(788.0, -347.0, 92.0), FVector(864.0, -341.0, 92.0), FVector(938.0, -348.0, 92.0),
		FVector(992.0, -152.0, 105.0), FVector(1076.0, -146.0, 105.0),
		FVector(1060.0, -690.0, 89.0)};
	/** Tempat mereka mencari makan sesudah lonceng, di pinggir jalan. */
	const FVector Bowl(776.0, -62.0, 0.0);
	constexpr double HenRun = 210.0;
	/** Lama satu biji menggelinding sampai keluar, dan jeda paling pendek antara dua dorongan. */
	constexpr double RollLong = 0.3, PushGap = 0.45;
	/** Bijinya dibuat sebesar bantal di dalam. Di halaman sengaja sedikit lebih besar dari seperdua puluhnya, supaya kelihatan dari belakang Damar. */
	constexpr double CrumbSize = 0.13;

	/** Tinggi tanah di jalur lari ayam. Barang yang dilewati dilompati, bukan ditembus. */
	double GroundAt(const FVector& Spot)
	{
		for (const FBox& Box : {RdtStairs::Crate, RdtStairs::Table, RdtStairs::Drawers, RdtStairs::Ledge})
		{
			if (Box.ExpandBy(6.0).IsInsideOrOnXY(Spot))
			{
				return Box.Max.Z;
			}
		}
		return 0.0;
	}
}

ARdtStairs* ARdtStairs::Find(const UWorld* World)
{
	for (ARdtStairs* Found : TActorRange<ARdtStairs>(World))
	{
		return Found;
	}
	return nullptr;
}

UStaticMeshComponent* ARdtStairs::Add(const TCHAR* Mesh, bool bSolid)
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

ARdtStairs::ARdtStairs()
{
	PrimaryActorTick.bCanEverTick = true;
	// Sebelum kedua tokoh bergerak: mereka berdiri di atas papan dan keranjang ini.
	PrimaryActorTick.TickGroup = TG_PrePhysics;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	RootComponent->SetMobility(EComponentMobility::Movable);
	Lamp = Add(TEXT("SM_LampuRoda"), true);
	Basket = Add(TEXT("SM_KeranjangKatrol"), true);
	for (int32 Index = 0; Index < 2; ++Index)
	{
		Bells[Index] = Add(TEXT("SM_LoncengMakan"));
		Hooks[Index] = Add(TEXT("SM_SikuLonceng"));
	}
	for (TObjectPtr<UStaticMeshComponent>& Rope : Ropes)
	{
		Rope = Add(TEXT("SM_TanggaTali"));
	}
	Door = Add(TEXT("SM_PintuTangga"));

	const TPair<const TCHAR*, FVector> Still[] = {
		{TEXT("SM_PetiKayu"), RdtStairs::Crate.GetCenter()}, {TEXT("SM_MejaKayu"), RdtStairs::Table.GetCenter()}, {TEXT("SM_LemariLaci"), RdtStairs::Drawers.GetCenter()}, {TEXT("SM_AlasKasur"), RdtStairs::Bed.GetCenter()}};
	for (const TPair<const TCHAR*, FVector>& Item : Still)
	{
		UStaticMeshComponent* Part = Add(Item.Key, true);
		Part->SetRelativeLocation(FVector(Item.Value.X, Item.Value.Y, 0.0));
	}
	Wardrobe = Add(TEXT("SM_LemariBaju"), true);
	Wardrobe->SetRelativeLocation(FVector(RdtStairs::Wardrobe.GetCenter().X, RdtStairs::Wardrobe.GetCenter().Y, 0.0));
	Bed = Add(TEXT("SM_KasurPegas"), true);
	Bed->SetRelativeLocation(FVector(RdtStairs::Bed.GetCenter().X, RdtStairs::Bed.GetCenter().Y, RdtStairs::Bed.Min.Z));
	Plank = Add(TEXT("SM_PapanSetrika"), true);
	Corn = Add(TEXT("SM_JagungTumpah"));
	CatDoor = Add(TEXT("SM_PintuKucing"));
	for (TObjectPtr<UStaticMeshComponent>& Kernel : Kernels)
	{
		Kernel = Add(TEXT("SM_BijiJagung"));
	}
	for (TObjectPtr<UStaticMeshComponent>& Crumb : Crumbs)
	{
		Crumb = Add(TEXT("SM_BijiJagung"));
		Crumb->SetVisibility(false);
	}
	PileBlock = CreateDefaultSubobject<UBoxComponent>(TEXT("Tumpukan"));
	PileBlock->SetupAttachment(RootComponent);
	PileBlock->SetAbsolute(true, true, true);
	PileBlock->SetBoxExtent(FVector(108.0, 42.0, 25.0));
	PileBlock->SetRelativeLocation(UHouseStateSubsystem::StairsOrigin + FVector(478.0, -330.0, 845.0));
	PileBlock->SetCollisionProfileName(TEXT("NoCollision"));
	for (TObjectPtr<UStaticMeshComponent>& Hen : Hens)
	{
		Hen = Add(TEXT("SM_Ayam"));
	}
	const FVector FlockSpots[] = {RdtStairs::Plank + FVector(0.0, 0.0, 44.0), RdtStairs::Bed.GetCenter() + FVector(0.0, 0.0, 62.0)};
	const FVector FlockSizes[] = {FVector(RdtStairs::PlankLong - 6.0, 34.0, 42.0), FVector(88.0, 42.0, 44.0)};
	for (int32 Index = 0; Index < 2; ++Index)
	{
		Flock[Index] = CreateDefaultSubobject<UBoxComponent>(FName(FString::Printf(TEXT("Kawanan%d"), Index)));
		Flock[Index]->SetupAttachment(RootComponent);
		Flock[Index]->SetAbsolute(true, true, true);
		Flock[Index]->SetBoxExtent(FlockSizes[Index]);
		Flock[Index]->SetRelativeLocation(FlockSpots[Index]);
		Flock[Index]->SetCollisionProfileName(TEXT("NoCollision"));
	}
}

void ARdtStairs::BeginPlay()
{
	for (const TPair<UStaticMeshComponent*, FString>& Part : Wanted)
	{
		Part.Key->SetStaticMesh(RdtAsset::Mesh(*Part.Value));
	}
	Super::BeginPlay();
	for (UStaticMeshComponent* Block : Blocks)
	{
		Block->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	}
	const UHouseStateSubsystem* Inside = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	ARdtCelah::Open(GetWorld(), UHouseStateSubsystem::StairsOrigin + RdtStairs::Door + FVector(1.0, 48.0, 0.0), FRotator::ZeroRotator, FVector2D(96.0, 200.0),
		UHouseStateSubsystem::AtticOrigin + RdtMend::HatchExit - FVector(46.0, 0.0, 0.0), [Inside]() { return Inside->bStairs && Inside->GetKiranaFeet().Z > 500.0; });
	// Kamera Kirana tidak perlu maju-mundur setiap kali lampu atau keranjang lewat di belakangnya.
	Basket->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	Lamp->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	const FVector Room = UHouseStateSubsystem::StairsOrigin;
	for (int32 Index = 0; Index < 2; ++Index)
	{
		const FVector Spot = Room + RdtStairs::Landings[Index].Bell;
		Hooks[Index]->SetWorldLocation(FVector(Spot.X, Room.Y - RdtStairs::LY, Spot.Z));
	}
	Door->SetWorldLocation(Room + RdtStairs::Door);
	PileBlock->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	PileBlock->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	FRandomStream Dice(5);
	for (int32 Index = 0; Index < RdtStairs::Pile; ++Index)
	{
		Piled[Index].Pos = RdtStairs::PileSpots[Index];
		Piled[Index].Yaw = Index == 0 ? 0.0 : Dice.FRandRange(-60.0, 60.0);
	}
	for (int32 Index = 0; Index < RdtStairs::Hens; ++Index)
	{
		Flocking[Index].Pos = Nests[Index];
		Flocking[Index].Yaw = Dice.FRandRange(-180.0, 180.0);
		Flocking[Index].Seed = Dice.FRandRange(0.0, 6.0);
	}
	Flocking[RdtStairs::OldHen].Yaw = 60.0;
}

void ARdtStairs::Ring(int32 Bell)
{
	FStairSim& Sim = GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Stairs;
	const bool bFirst = !Sim.bBell[Bell];
	BellTime[Bell] = 0.0;
	Sim.bBell[Bell] = true;
	RdtAsset::Play(GetWorld(), TEXT("lonceng_makan"), 0.9f, FMath::FRandRange(0.99f, 1.01f));
	if (bFirst)
	{
		for (int32 Index = Bell == 0 ? 0 : 3; Index < (Bell == 0 ? 3 : 5); ++Index)
		{
			// Bangunnya tidak serentak: yang satu kaget, yang lain baru mendengar.
			Flocking[Index].Wait = 0.25 + 0.3 * (Index % 3);
		}
	}
}

void ARdtStairs::Spring(double Speed)
{
	ADamarCharacter* Damar = GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Damar.Get();
	const float Strong = float(Speed / FStairSim::BedJump);
	Damar->LaunchCharacter(FVector(0.0, 0.0, Speed), false, true);
	RdtAsset::Play(Damar, TEXT("boing"), 0.85f * Strong, FMath::FRandRange(0.93f, 1.03f) + 0.25f * (1.0f - Strong));
	ARdtPuffs::Dust(GetWorld(), Damar->GetActorLocation() - FVector(0.0, 0.0, 92.0), FVector(34.0, 24.0, 3.0), 2 + int32(5.0f * Strong), 11.0f * Strong, 70.0f * Strong);
	GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Jolt += FVector(0.0, 0.0, 5.0 * Strong);
	SpringAge = 0.0;
	bWeak = Strong < 0.99f;
}

void ARdtStairs::Whoosh(bool bMega)
{
	UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	++(bMega ? House->Stairs.Megas : House->Stairs.Lifts);
	const FVector Feet = House->Kirana->GetActorLocation() - FVector(0.0, 0.0, 92.0);
	RdtAsset::Play(GetWorld(), TEXT("wusss"), bMega ? 0.95f : 0.7f, bMega ? 0.9f : 1.12f);
	ARdtPuffs::Dust(GetWorld(), Feet, FVector(26.0, 26.0, 4.0), bMega ? 14 : 8, 14.0f, bMega ? 150.0f : 95.0f);
	RdtPad::Rumble(House->Kirana.Get(), bMega ? 0.6f : 0.35f, bMega ? 0.2f : 0.12f);
	// Lampunya ikut tersentak: seluruh rumahnya terlempar, bukan cuma Kirana.
	DipSpeed += bMega ? 60.0 : 34.0;
}

void ARdtStairs::PullRope()
{
	GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Stairs.Pull();
	PullAge = 0.0;
	++Pulls;
	RdtAsset::Vary(GetWorld(), TEXT("derit_halus"), 3, 0.55f, 0.0f, FMath::FRandRange(1.1f, 1.3f));
	RdtPad::Rumble(GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Kirana.Get(), 0.15f, 0.06f);
}

void ARdtStairs::PushCorn()
{
	if (RollTime >= 0.0 || PushAge < PushGap || FeastTime >= 0.0)
	{
		return;
	}
	RollTime = PushAge = 0.0;
	RdtAsset::Play(GetWorld(), TEXT("gelinding"), 0.7f, FMath::FRandRange(1.15f, 1.3f));
	RdtPad::Rumble(GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Kirana.Get(), 0.25f, 0.08f);
}

FVector ARdtStairs::GetBasketRope(const FVector& Near, FVector& OutAlong) const
{
	// Empat talinya di SM_KeranjangKatrol: dari bibir keranjang ke dua palang di atasnya.
	const FTransform Space = Basket->GetComponentTransform();
	const FVector Local = Space.InverseTransformPosition(Near);
	const double X = Local.X < 0.0 ? -42.0 : 42.0, Y = Local.Y < 0.0 ? -50.0 : 50.0, T = FMath::Clamp((Local.Z - 8.0) / 248.0, 0.0, 1.0);
	OutAlong = Space.TransformVectorNoScale(FVector(X * -0.65, 0.0, 248.0).GetSafeNormal());
	return Space.TransformPosition(FVector(X * (1.0 - 0.65 * T), Y, FMath::Lerp(8.0, 256.0, T)));
}

FVector ARdtStairs::GetPushed() const
{
	return UHouseStateSubsystem::StairsOrigin + Piled[0].Pos;
}

FVector ARdtStairs::GetSpout(FVector* OutWay) const
{
	// Pintu kucingnya ada di dinding belakang rumah kecil di kepala Damar, di bawah atapnya.
	const FTransform Small = GetWorld()->GetSubsystem<UHouseStateSubsystem>()->House->Tilted->GetComponentTransform();
	if (OutWay)
	{
		*OutWay = (Small.TransformVectorNoScale(FVector(0.0, -1.0, 0.0)) * FVector(1.0, 1.0, 0.0)).GetSafeNormal();
	}
	return Small.TransformPosition(FVector(18.0, -15.0, 17.0));
}

void ARdtStairs::DropOutside()
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	int32 Free = 0;
	for (int32 Index = 0; Index < FHenLure::Most; ++Index)
	{
		if (Fallen[Index].State == 0 || (Fallen[Free].State != 0 && Fallen[Index].Id < Fallen[Free].Id))
		{
			Free = Index;
		}
		if (Fallen[Free].State == 0)
		{
			break;
		}
	}
	FCrumb& One = Fallen[Free];
	FVector Way;
	One = FCrumb();
	One.Pos = GetSpout(&Way);
	One.Vel = Way * FMath::FRandRange(60.0, 85.0) + FVector(FMath::FRandRange(-14.0, 14.0), FMath::FRandRange(-14.0, 14.0), 70.0) + House->Damar->GetVelocity() * FVector(0.3, 0.3, 0.0);
	One.Yaw = FMath::FRandRange(-180.0, 180.0);
	One.State = 1;
	RdtAsset::Play(GetWorld(), TEXT("boing"), 0.16f, 2.2f);
}

void ARdtStairs::ShowCorn(float DeltaTime)
{
	UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	FStairSim& Sim = House->Stairs;
	const FVector Room = UHouseStateSubsystem::StairsOrigin;
	const double Dt = FMath::Min(double(DeltaTime), 0.05);
	const bool bFeast = FeastTime >= 0.0;
	const FVector Exit(RdtStairs::CatDoor.X, RdtStairs::CatDoor.Y - 34.0, RdtStairs::PileSpots[0].Z);
	if (RollTime >= 0.0)
	{
		// Biji terdepan menggelinding ke pintu kucing: pelan dulu karena berat, lalu melaju.
		const double Was = RollTime / RollLong;
		RollTime += Dt;
		const double Part = FMath::Min(1.0, RollTime / RollLong);
		const FVector Before = Piled[0].Pos;
		Piled[0].Pos = FMath::Lerp(RdtStairs::PileSpots[0], Exit, Part * Part * 0.65 + Part * 0.35);
		Piled[0].Turn += FVector::Dist2D(Before, Piled[0].Pos) / 25.0;
		if (Was < 0.45 && Part >= 0.45)
		{
			FlapSpeed += 420.0;
			RdtAsset::Play(GetWorld(), TEXT("derit_halus2"), 0.4f, 1.5f);
		}
		if (Part >= 1.0)
		{
			RollTime = -1.0;
			if (House->bCarried)
			{
				DropOutside();
			}
			for (int32 Index = 0; Index + 1 < RdtStairs::Pile; ++Index)
			{
				Piled[Index] = Piled[Index + 1];
			}
			// Dari lubang di atap, simpanan burung gerejanya masih banyak.
			FKernel& Last = Piled[RdtStairs::Pile - 1];
			Last = FKernel();
			Last.Pos = RdtStairs::PileSpots[RdtStairs::Pile - 1] + FVector(0.0, 0.0, 190.0);
			Last.Yaw = FMath::FRandRange(-60.0, 60.0);
		}
	}
	for (int32 Index = 0; Index < RdtStairs::Pile; ++Index)
	{
		FKernel& One = Piled[Index];
		if (bFeast)
		{
			// Sisanya diborong keluar, satu demi satu.
			if (FeastTime > 0.1 * Index && One.Pos.Y > Exit.Y + 1.0)
			{
				const FVector Before = One.Pos;
				One.Pos = FMath::VInterpConstantTo(One.Pos, One.Pos.Y < RdtStairs::PileSpots[0].Y - 14.0 || FMath::Abs(One.Pos.X - Exit.X) < 12.0 ? Exit : RdtStairs::PileSpots[0], Dt, 430.0);
				One.Turn += FVector::Dist2D(Before, One.Pos) / 25.0;
				if (Before.Y > RdtStairs::CatDoor.Y + 20.0 && One.Pos.Y <= RdtStairs::CatDoor.Y + 20.0)
				{
					FlapSpeed += 300.0;
				}
			}
		}
		else if (Index > 0 || RollTime < 0.0)
		{
			const FVector Goal = RdtStairs::PileSpots[Index];
			const FVector Before = One.Pos;
			One.Pos.X = RdtMath::Ease(One.Pos.X, Goal.X, Dt, 11.0);
			One.Pos.Y = RdtMath::Ease(One.Pos.Y, Goal.Y, Dt, 11.0);
			One.Turn += FVector::Dist2D(Before, One.Pos) / 25.0;
			One.Fall += 980.0 * Dt;
			One.Pos.Z -= One.Fall * Dt;
			if (One.Pos.Z < Goal.Z)
			{
				if (One.Fall > 220.0 && House->bStairs)
				{
					RdtAsset::Play(GetWorld(), TEXT("pegang"), 0.3f, 1.3f);
				}
				One.Pos.Z = Goal.Z;
				One.Fall = One.Fall > 90.0 ? -0.28 * One.Fall : 0.0;
			}
		}
		// Bijinya lonjong: tiap berguling berdiri sebentar, jadi titik tengahnya naik turun.
		Kernels[Index]->SetVisibility(One.Pos.Y > RdtStairs::CatDoor.Y - 8.0);
		Kernels[Index]->SetWorldTransform(FTransform(FQuat(FRotator(0.0, One.Yaw, 0.0)) * FQuat(FVector(1.0, 0.0, 0.0), UE_DOUBLE_HALF_PI + One.Turn), Room + One.Pos + FVector(0.0, 0.0, 4.5 * FMath::Abs(FMath::Sin(One.Turn))), FVector(0.8, 1.0, 1.0)));
	}
	if (bFeast && FeastTime > 0.8 && PileBlock->GetCollisionProfileName() != TEXT("NoCollision"))
	{
		PileBlock->SetCollisionProfileName(TEXT("NoCollision"));
	}
	RdtMath::Spring(Flap, FlapSpeed, 0.0, 70.0, 4.6, Dt);
	CatDoor->SetWorldTransform(FTransform(FRotator(0.0, 0.0, FMath::Clamp(Flap, -14.0, 80.0)), Room + RdtStairs::CatDoor + FVector(0.0, 5.0, RdtStairs::CatDoorHigh - 1.0)));

	for (int32 Index = 0; Index < FHenLure::Most; ++Index)
	{
		FCrumb& One = Fallen[Index];
		if (One.State == 1)
		{
			One.Vel.Z -= 980.0 * Dt;
			One.Pos += One.Vel * Dt;
			One.Turn += Dt * 13.0;
			const double Ground = GroundAt(One.Pos) + 25.0 * CrumbSize;
			if (One.Pos.Z < Ground && One.Vel.Z < 0.0)
			{
				One.Pos.Z = Ground;
				RdtAsset::Play(this, TEXT("pegang"), One.Bounces ? 0.18f : 0.4f, One.Bounces ? 1.7f : 1.45f);
				ARdtPuffs::Dust(GetWorld(), One.Pos, FVector(3.0, 3.0, 1.0), One.Bounces ? 2 : 4, 4.0f, 35.0f);
				if (++One.Bounces > 2)
				{
					One.State = 2;
					One.Id = Sim.Hen.Drop(FVector2D(One.Pos));
					UE_LOG(LogRdt, Verbose, TEXT("RDT_JAGUNG|%s|ayam %s suasana %d|Damar %s"), *One.Pos.ToCompactString(), *Sim.Hen.Spot.ToString(), int32(Sim.Hen.Mood), *House->Damar->GetActorLocation().ToCompactString());
				}
				One.Vel *= FVector(0.45, 0.45, -0.34);
			}
		}
		else if (One.State == 2 && (!Sim.Hen.Has(One.Id) || FeastTime > 6.0))
		{
			One.State = 0;
			ARdtPuffs::Dust(GetWorld(), One.Pos, FVector(3.0, 3.0, 1.0), 3, 3.0f, 45.0f);
		}
		Crumbs[Index]->SetVisibility(One.State > 0);
		if (One.State > 0)
		{
			Crumbs[Index]->SetWorldTransform(FTransform(FQuat(FRotator(0.0, One.Yaw, 0.0)) * FQuat(FVector(1.0, 0.0, 0.0), UE_DOUBLE_HALF_PI + (One.State == 1 ? One.Turn : 0.0)), One.Pos, FVector(0.8, 1.0, 1.0) * CrumbSize));
		}
	}
}

void ARdtStairs::Thump(float Strength)
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	if (!House->bStairs || !House->bCarried)
	{
		return;
	}
	// Debu rontok dari langit-langit dan dari bawah pijakan di dekat Kirana. Loncengnya ikut bergetar.
	Shake = FMath::Max(Shake, double(Strength));
	const FVector Room = UHouseStateSubsystem::StairsOrigin, Feet = House->GetKiranaFeet();
	for (int32 Index = 0; Index < 3; ++Index)
	{
		const FVector Spot(FMath::Clamp(Feet.X + FMath::FRandRange(-260.0, 260.0), -560.0, 560.0), FMath::FRandRange(-340.0, -120.0), FMath::Min(Feet.Z + 330.0, RdtStairs::High - 30.0));
		ARdtPuffs::Dust(GetWorld(), Room + Spot, FVector(24.0, 16.0, 3.0), FMath::RoundToInt32(5.0f * Strength) + 1, 8.0f, 12.0f);
	}
	RdtAsset::Vary(GetWorld(), TEXT("derit_halus"), 3, 0.35f * Strength, 0.5f, FMath::FRandRange(0.85f, 1.05f));
}

void ARdtStairs::RunRules(float DeltaTime)
{
	UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	FStairSim& Sim = House->Stairs;
	ADamarCharacter* Damar = House->Damar.Get();
	const AKiranaCharacter* Kirana = House->Kirana.Get();
	if (!Damar || !Kirana)
	{
		return;
	}
	if (!bSet)
	{
		// Mulai dari bagian sesudahnya: barangnya sudah dipanjat, jagungnya sudah tumpah, ayamnya sedang makan.
		bSet = true;
		if (House->Beat > EStoryBeat::Tangga)
		{
			Sim.Finish();
			WasHen = Sim.Hen.Mood;
			FeastTime = 100.0;
			for (int32 Index = 0; Index < RdtStairs::Hens; ++Index)
			{
				Flocking[Index].Mood = EHen::Pecking;
				Flocking[Index].Pos = Feast + FRotator(0.0, Index * 60.0 + 20.0, 0.0).Vector() * (44.0 + 9.0 * (Index % 3));
			}
			for (double& Drop : RopeDrop)
			{
				Drop = 1.0;
			}
		}
	}

	const UCharacterMovementComponent* Movement = Damar->GetCharacterMovement();
	const UPrimitiveComponent* Base = Movement->IsMovingOnGround() ? Cast<UPrimitiveComponent>(Damar->GetMovementBaseObject()) : nullptr;
	const FVector Here = Damar->GetActorLocation();
	const bool bCanHop = !House->bTiny && Damar->GetOut() == EOut::None;
	SpringAge += DeltaTime;
	if (Movement->IsFalling())
	{
		if (!bAirborne)
		{
			bHopping = Movement->Velocity.Z > 200.0;
			bBouncing = bHopping && bOnBed && Movement->Velocity.Z > 440.0;
			if (bHopping)
			{
				Thump(bBouncing ? 1.0f : 0.55f);
			}
		}
		bAirborne = true;
		FallSpeed = Movement->Velocity.Z;
		if (bWeak && SpringAge < 0.16 && Damar->GetPressAge() < 0.05)
		{
			// Menolak sedikit terlambat masih dihitung.
			Spring(FStairSim::BedJump);
			++Sim.Bounces;
			bHopping = bBouncing = true;
			Thump(1.0f);
		}
	}
	else
	{
		bOnBed = Base == Bed;
		bOnPlank = Base == Plank;
		if (bAirborne && bOnBed)
		{
			Squash = FMath::Max(Squash, 0.02);
			SquashSpeed += FMath::Clamp(-FallSpeed / 90.0, 0.8, 5.0);
			if (const double Speed = bCanHop ? FStairSim::GetBounce(-FallSpeed, !bWasOnBed, Damar->GetPressAge()) : 0.0; Speed > 0.0)
			{
				Spring(Speed);
				Sim.Bounces += Speed >= FStairSim::BedJump;
				RdtPad::Rumble(House->Kirana.Get(), float(0.5 * Speed / FStairSim::BedJump), 0.15f);
			}
		}
		if (bAirborne && !bOnBed && bCanHop && House->bCarried && !House->bScene && House->Beat == EStoryBeat::Tangga && -FallSpeed > FStairSim::HardFall)
		{
			// Rumahnya ikut jatuh, dan menekan kepala Damar begitu kakinya menyentuh tanah. Yang pertama cuma membuatnya terhuyung.
			UE_LOG(LogRdt, Display, TEXT("RDT_CELAKA|Damar ketindihan rumah, jatuh %.0f cm/detik"), -FallSpeed);
			Thump(1.0f);
			House->Jolt += FVector(0.0, 0.0, 14.0);
			ARdtPuffs::Dust(GetWorld(), Here - FVector(0.0, 0.0, 92.0), FVector(40.0, 40.0, 4.0), 14, 14.0f, 140.0f);
			RdtAsset::Play(GetWorld(), TEXT("brak"), 0.8f, 0.8f);
			RdtPad::Rumble(Damar, 0.9f, 0.4f);
			if (++Sim.Crashes > 1)
			{
				GetWorld()->GetAuthGameMode<ARdtGameMode>()->Harm(true, EHurt::Blow);
			}
			else
			{
				Damar->GoOut(EOut::Dizzy, EHurt::Blow);
			}
		}
		if (bHopping)
		{
			Thump(0.7f);
		}
		bWasOnBed = bOnBed;
		bAirborne = bHopping = bBouncing = false;
		FallSpeed = 0.0;
	}

	FStairInput Now;
	Now.Tilt = FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(RdtTilt::LocalDown(House->Tilt).X, -1.0, 1.0)));
	Now.bHop = bHopping && !bBouncing && House->bCarried;
	Now.bBounce = bBouncing && House->bCarried;
	Now.bMoving = House->bCarried && (Movement->IsFalling() || Movement->Velocity.Size2D() > 40.0);
	Sim.Advance(DeltaTime, Now);

	PullAge += DeltaTime;
	PushAge += DeltaTime;
	if (House->bStairs && !Sim.bTop && Kirana->IsOnGround() && House->GetKiranaFeet().Z > RdtStairs::Landings[2].Top - 8.0)
	{
		Sim.bTop = true;
	}

	if (Sim.Hen.Mood != WasHen)
	{
		const FHenLure::EMood Was = WasHen;
		WasHen = Sim.Hen.Mood;
		const FVector Beak = Flocking[RdtStairs::OldHen].Pos + FVector(0.0, 0.0, 30.0);
		if (WasHen == FHenLure::EMood::Chasing && Was == FHenLure::EMood::Asleep)
		{
			RdtAsset::Vary(GetWorld(), TEXT("kotek"), 3, 0.9f, 0.0f, 0.72f);
			ARdtPuffs::Dust(GetWorld(), Beak, FVector(14.0), 6, 8.0f, 80.0f);
		}
		else if (WasHen == FHenLure::EMood::Eating)
		{
			RdtAsset::Play(GetWorld(), TEXT("patuk"), 0.6f, FMath::FRandRange(0.88f, 1.05f));
		}
		else if (WasHen == FHenLure::EMood::Looking)
		{
			RdtAsset::Vary(GetWorld(), TEXT("kotek"), 3, 0.7f, 0.0f, 0.62f);
		}
		else if (WasHen == FHenLure::EMood::Free)
		{
			// Sudah jauh dari batang: sisa simpanannya diborong keluar, dan semua ayam ikut berpesta.
			FVector Out;
			const FVector Under = GetSpout(&Out);
			const FVector2D Far = (Sim.Hen.Spot - Sim.Hen.Nest).GetSafeNormal();
			Feast = Under + Out * 60.0;
			if (FVector2D::Distance(FVector2D(Feast), Sim.Hen.Nest) < FHenLure::Away * 0.85)
			{
				Feast = FVector(Sim.Hen.Spot + Far * 60.0, 0.0);
			}
			Feast = FVector(Feast.X, FMath::Clamp(Feast.Y, -690.0, 640.0), 0.0);
			Feast.Z = GroundAt(Feast);
			FeastTime = 0.0;
			RdtAsset::Play(GetWorld(), TEXT("karung"), 0.85f, 1.15f);
			ARdtPuffs::Dust(GetWorld(), Feast + FVector(0.0, 0.0, 10.0), FVector(50.0, 34.0, 6.0), 14, 14.0f, 110.0f);
			for (int32 Index = 0; Index < RdtStairs::Hens; ++Index)
			{
				Flocking[Index].Wait = Index == RdtStairs::OldHen ? 0.0 : 0.3 + 0.12 * Index;
			}
		}
	}

	// Menabrak ayam yang sedang tidur: dipatuk.
	PeckTime += DeltaTime;
	for (int32 Index = 0; Index < 2; ++Index)
	{
		const bool bThere = !Sim.bBell[Index];
		if (const FName Wants = bThere ? TEXT("BlockAllDynamic") : TEXT("NoCollision"); Flock[Index]->GetCollisionProfileName() != Wants)
		{
			Flock[Index]->SetCollisionProfileName(Wants);
			Flock[Index]->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
		}
		const FBox Near = FBox::BuildAABB(Flock[Index]->GetComponentLocation(), Flock[Index]->GetUnscaledBoxExtent() + FVector(40.0, 40.0, 70.0));
		if (bThere && PeckTime > 1.6 && Movement->IsFalling() && Near.IsInside(Here))
		{
			PeckTime = 0.0;
			const FVector Away = (Here - Flock[Index]->GetComponentLocation()).GetSafeNormal2D();
			Damar->LaunchCharacter(Away * 190.0 + FVector(0.0, 0.0, 120.0), true, true);
			RdtAsset::Vary(GetWorld(), TEXT("kotek"), 3, 0.9f, 0.0f, 1.15f);
			RdtPad::Rumble(Damar, 0.45f, 0.15f);
			ARdtPuffs::Dust(GetWorld(), Here + FVector(0.0, 0.0, -30.0), FVector(20.0), 6, 9.0f, 90.0f);
		}
	}
}

void ARdtStairs::ShowRoom(float DeltaTime)
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FStairSim& Sim = House->Stairs;
	const FVector Room = UHouseStateSubsystem::StairsOrigin;
	const AKiranaCharacter* Kirana = House->Kirana.Get();
	const UObject* Stands = Kirana && House->bStairs && Kirana->IsOnGround() ? Kirana->GetMovementBaseObject() : nullptr;
	const double Dt = FMath::Min(double(DeltaTime), 0.1);
	Shake *= FMath::Exp(-2.6 * Dt);
	Stand = Stands == Lamp ? EStand::Lamp : Stands == Basket ? EStand::Basket : EStand::Floor;
	if (Stand == EStand::Basket)
	{
		// Keranjangnya melengkung ke tengah: yang mendarat di bibirnya merosot masuk, kecuali memang berjalan keluar.
		AKiranaCharacter* Rider = House->Kirana.Get();
		const FVector Off = (Basket->GetComponentLocation() - Rider->GetActorLocation()) * FVector(1.0, 1.0, 0.0);
		const double Far = Off.Size();
		if (Far > 20.0 && (Rider->GetLastMovementInputVector() | Off) > -0.3 * Far)
		{
			Rider->AddActorWorldOffset(Off / Far * FMath::Min(Far - 20.0, 170.0 * FMath::Min(Dt, 0.05)), true);
		}
	}
	const double SwayNow = Sim.GetSway();
	StandPush = Stand == EStand::Basket ? Sim.BasketSpeed : Stand == EStand::Lamp && Dt > 0.0 ? FMath::Clamp((SwayNow - SwayWas) / Dt, -60.0, 60.0) : 0.0;
	SwayWas = SwayNow;
	const double Lean = FMath::Clamp(RdtTilt::LocalDown(House->Tilt).X * 5.0, -2.5, 2.5);
	// Lampunya turun sedikit saat diinjak, dan rantainya condong mengikuti miringnya rumah.
	RdtMath::Spring(Dip, DipSpeed, Stands == Lamp ? -5.0 : 0.0, 120.0, 11.0, Dt);
	const double Chain = RdtStairs::High - RdtStairs::Lamp.Z;
	const double Turn = FMath::RadiansToDegrees(FMath::Atan(Sim.GetSway() / Chain));
	Lamp->SetWorldTransform(FTransform(FRotator(Turn * 0.6 + Lean * 0.4, 0.0, 0.8 * FMath::Sin(Time * 1.1)), Room + Sim.GetLamp() + FVector(0.0, 0.0, Dip)));
	const double Rock = FMath::Clamp(Sim.BasketSpeed * 0.016, -2.4, 2.4) + 0.5 * FMath::Sin(Time * 1.7);
	Basket->SetWorldTransform(FTransform(FRotator(Rock, 0.0, 0.0), Room + Sim.GetBasket()));

	for (int32 Index = 0; Index < 2; ++Index)
	{
		BellTime[Index] += DeltaTime;
		const double Swing = 34.0 * FMath::Exp(-1.5 * BellTime[Index]) * FMath::Sin(BellTime[Index] * 11.0) + 1.5 * FMath::Sin(Time * 1.3 + Index) + 7.0 * Shake * FMath::Sin(Time * 23.0 + Index);
		Bells[Index]->SetWorldTransform(FTransform(FRotator(Swing, 0.0, 0.0), Room + RdtStairs::Landings[Index].Bell));
	}
	const int32 Highest = Sim.GetHighest();
	for (int32 Index = 0; Index < 3; ++Index)
	{
		const double Was = RopeDrop[Index];
		RopeDrop[Index] = FMath::FInterpConstantTo(RopeDrop[Index], Highest >= Index ? 1.0 : 0.0, double(DeltaTime), 1.1);
		if (Was == 0.0 && RopeDrop[Index] > 0.0 && House->bStairs)
		{
			RdtAsset::Play(GetWorld(), TEXT("derit_halus1"), 0.7f, 1.1f);
		}
		Ropes[Index]->SetVisibility(RopeDrop[Index] > 0.02);
		const double Long = (RdtStairs::Landings[Index].Top - 12.0) / 318.0 * FMath::InterpEaseOut(0.0, 1.0, RopeDrop[Index], 2.0);
		Ropes[Index]->SetWorldTransform(FTransform(FRotator(0.0, 0.0, 1.4 * FMath::Sin(Time * 1.5 + Index * 2.0) + 2.5 * Shake * FMath::Sin(Time * 9.0 + Index)), Room + FVector(RdtStairs::Landings[Index].RopeX, RdtStairs::Edge + 13.0, RdtStairs::Landings[Index].Top + 2.0), FVector(1.0, 1.0, FMath::Max(0.05, Long))));
	}

	// Pintu lotengnya baru mau dibuka kalau rumahnya diam.
	const bool bOpen = House->Mend.bParked || House->Beat > EStoryBeat::Tangga;
	const double Was = DoorOpen;
	DoorOpen = FMath::FInterpConstantTo(DoorOpen, bOpen ? 1.0 : 0.0, double(DeltaTime), 0.8);
	if (Was == 0.0 && DoorOpen > 0.0 && House->bStairs)
	{
		RdtAsset::Play(GetWorld(), TEXT("derit"), 0.7f, 1.1f);
	}
	Door->SetWorldRotation(FRotator(0.0, 104.0 * FMath::InterpEaseInOut(0.0, 1.0, DoorOpen, 2.0), 0.0));
}

void ARdtStairs::ShowYard(float DeltaTime)
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FStairSim& Sim = House->Stairs;
	const double Dt = FMath::Min(double(DeltaTime), 0.1);
	// Papan setrikanya melendut selama diinjak, dan berderit sekali saat pertama kena beban.
	RdtMath::Spring(Sag, SagSpeed, bOnPlank ? -3.5 : 0.0, 150.0, 9.0, Dt);
	Plank->SetWorldLocation(RdtStairs::Plank + FVector(0.0, 0.0, FMath::Clamp(Sag, -7.0, 2.0)));
	RdtMath::Spring(Squash, SquashSpeed, bOnBed ? 0.1 : 0.0, 260.0, 13.0, Dt);
	const double Flat = FMath::Clamp(Squash, -0.12, 0.42);
	Bed->SetWorldScale3D(FVector(1.0 + 0.05 * Flat, 1.0 + 0.07 * Flat, 1.0 - Flat));

	FeastTime += FeastTime >= 0.0 ? DeltaTime : 0.0f;
	const double Spill = FeastTime < 0.0 ? 0.0 : FMath::Clamp((FeastTime - 0.25) * 2.2, 0.0, 1.0);
	Corn->SetWorldLocation(Feast + FVector(0.0, 0.0, 0.5));
	Corn->SetVisibility(Spill > 0.02);
	Corn->SetWorldScale3D(FVector(FMath::Max(0.05, FMath::InterpEaseOut(0.0, 1.0, Spill, 2.0)), FMath::Max(0.05, FMath::InterpEaseOut(0.0, 1.0, Spill, 2.0)), 1.0));
}

void ARdtStairs::MoveHens(float DeltaTime)
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FStairSim& Sim = House->Stairs;
	const ADamarCharacter* Damar = House->Damar.Get();
	// Kabut turun, mereka pulang ke kandang.
	const bool bHome = House->Beat >= EStoryBeat::Sup;
	const FVector Me = Damar ? Damar->GetActorLocation() : FVector::ZeroVector;
	const bool bNear = Damar && FVector::Dist2D(Me, RdtStairs::Plank) < 1500.0;
	if (CluckWait -= DeltaTime; CluckWait < 0.0 && !bHome && bNear && House->Beat >= EStoryBeat::Angkat)
	{
		CluckWait = FMath::FRandRange(3.5, 8.0);
		RdtAsset::Vary(GetWorld(), TEXT("kotek"), 3, 0.28f, 0.0f, FMath::FRandRange(0.9f, 1.1f));
	}
	for (int32 Index = 0; Index < RdtStairs::Hens; ++Index)
	{
		FHen& Hen = Flocking[Index];
		// Malam pembuka: Mbok Jum masih tidur di keranjang gantung.
		Hens[Index]->SetVisibility(!bHome && !(House->bNight && Index == RdtStairs::OldHen && !House->Night.Bridge.bBroken));
		if (bHome)
		{
			continue;
		}
		const bool bCalled = Sim.IsStumpFree() || (Index < 3 ? Sim.bBell[0] : Index < 5 ? Sim.bBell[1] : false);
		Hen.Wait -= DeltaTime;
		if (Hen.Mood == EHen::Asleep && bCalled && Hen.Wait <= 0.0)
		{
			Hen.Mood = EHen::Running;
			Hen.Hop = 0.0;
			RdtAsset::Vary(GetWorld(), TEXT("kotek"), 3, Index == RdtStairs::OldHen ? 1.0f : 0.7f, 0.0f, Index == RdtStairs::OldHen ? 0.72f : FMath::FRandRange(0.95f, 1.2f));
			ARdtPuffs::Dust(GetWorld(), Hen.Pos + FVector(0.0, 0.0, 20.0), FVector(12.0), 5, 7.0f, 80.0f);
		}
		double Squat = 0.0, Pitch = 0.0, Roll = 0.0, Lift = 0.0;
		const FHenLure& Lure = Sim.Hen;
		if (Index == RdtStairs::OldHen && Lure.Mood != FHenLure::EMood::Free && Lure.Mood != FHenLure::EMood::Asleep)
		{
			// Mbok Jum mengikuti aturannya sendiri: mengejar biji terdekat, mematuk, celingukan, lalu pulang kalau jejaknya putus.
			const FVector2D Move = Lure.Spot - FVector2D(Hen.Pos);
			Hen.Pos.X = Lure.Spot.X;
			Hen.Pos.Y = Lure.Spot.Y;
			const bool bWalks = Move.Size() > 0.2;
			double Face = Hen.Yaw;
			if (bWalks)
			{
				Face = FMath::RadiansToDegrees(FMath::Atan2(Move.Y, Move.X));
				Hen.Hop += DeltaTime * 11.0;
				Lift = 4.0 * FMath::Abs(FMath::Sin(Hen.Hop));
				Roll = 11.0 * FMath::Sin(Hen.Hop);
				Pitch = -4.0;
			}
			else if (Lure.Mood == FHenLure::EMood::Eating)
			{
				Pitch = -38.0 * FMath::Square(FMath::Sin(Lure.Time / FHenLure::EatLong * 2.0 * UE_DOUBLE_PI));
			}
			else
			{
				// Celingukan: lehernya menoleh patah-patah ke kiri, ke kanan.
				Face = Hen.Yaw + 70.0 * FMath::Sign(FMath::Sin(Lure.Time * 3.4)) * DeltaTime * 6.0;
				Pitch = 6.0;
			}
			Hen.Yaw = RdtMath::Ease(FRotator(0.0, Hen.Yaw, 0.0), FRotator(0.0, Face, 0.0), double(DeltaTime), 9.0).Yaw;
			const double Floor = Lure.GetAway() < 36.0 ? Nests[RdtStairs::OldHen].Z : GroundAt(Hen.Pos);
			const double Above = Hen.Pos.Z - Floor;
			Hen.Pos.Z = Above > 0.5 ? FMath::Max(Floor, Hen.Pos.Z - FMath::Clamp(Above * 2.6, 40.0, 150.0) * DeltaTime) : FMath::FInterpConstantTo(Hen.Pos.Z, Floor, double(DeltaTime), 260.0);
			if (Above > 12.0)
			{
				Roll = 14.0 * FMath::Sin(Time * 34.0);
				Lift = 0.0;
			}
		}
		else if (Hen.Mood == EHen::Asleep)
		{
			// Tidur sambil mengembang-kempis. Mbok Jum mendengkur lebih lambat.
			const double Pace = Index == RdtStairs::OldHen ? 1.3 : 2.1;
			Squat = 0.24 + 0.05 * FMath::Sin(Time * Pace + Hen.Seed);
			Pitch = -8.0;
		}
		else
		{
			const bool bFeast = Lure.Mood == FHenLure::EMood::Free;
			const FVector Meal = bFeast ? Feast : Bowl;
			FVector Goal = Meal + FRotator(0.0, Index * 60.0 + 20.0, 0.0).Vector() * (bFeast ? 44.0 + 9.0 * (Index % 3) : 36.0 + 12.0 * (Index % 2));
			// Menyingkir dari kaki Damar.
			const FVector Off = (Hen.Pos - Me) * FVector(1.0, 1.0, 0.0);
			const bool bShoo = Off.Size() < 85.0 && Me.Z < 190.0;
			if (bShoo)
			{
				Goal = Hen.Pos + Off.GetSafeNormal() * 90.0;
			}
			const FVector Way = (Goal - Hen.Pos) * FVector(1.0, 1.0, 0.0);
			const double Far = Way.Size();
			const bool bRuns = Far > (Hen.Mood == EHen::Running ? 5.0 : 26.0);
			Hen.Mood = bRuns ? EHen::Running : EHen::Pecking;
			if (bRuns)
			{
				const double Run = HenRun * (0.85 + 0.06 * Index) * FMath::Clamp(Far / 40.0, 0.3, 1.0);
				Hen.Pos += Way / Far * FMath::Min(Far, Run * DeltaTime);
				Hen.Yaw = RdtMath::Ease(FRotator(0.0, Hen.Yaw, 0.0), FRotator(0.0, Way.Rotation().Yaw, 0.0), double(DeltaTime), 12.0).Yaw;
				Hen.Hop += DeltaTime * 15.0;
				Lift = 7.0 * FMath::Abs(FMath::Sin(Hen.Hop));
				Roll = 9.0 * FMath::Sin(Hen.Hop);
				Pitch = -6.0;
			}
			else
			{
				// Mematuk dua-tiga kali, lalu menengok sebentar.
				const double Beat = FMath::Fmod(Time * 0.8 + Hen.Seed, 3.0);
				Pitch = Beat < 1.6 ? -34.0 * FMath::Square(FMath::Sin(Beat * 2.0 * UE_DOUBLE_PI)) : 0.0;
				Hen.Yaw = RdtMath::Ease(FRotator(0.0, Hen.Yaw, 0.0), FRotator(0.0, (Meal - Hen.Pos).Rotation().Yaw + (Beat < 1.6 ? 0.0 : 50.0 * FMath::Sin(Time * 1.4 + Hen.Seed)), 0.0), double(DeltaTime), 5.0).Yaw;
			}
			// Turun dari perabot seperti ayam: melayang sambil mengepak, bukan jatuh lurus.
			const double Ground = GroundAt(Hen.Pos);
			const double Drop = Hen.Pos.Z - Ground;
			Hen.Pos.Z = Drop > 0.5 ? FMath::Max(Ground, Hen.Pos.Z - FMath::Clamp(Drop * 2.6, 40.0, 150.0) * DeltaTime) : FMath::FInterpConstantTo(Hen.Pos.Z, Ground, double(DeltaTime), 260.0);
			if (Drop > 12.0)
			{
				Roll = 14.0 * FMath::Sin(Time * 34.0);
				Lift = 0.0;
			}
		}
		// Mbok Jum tidur mendekam: kakinya terlipat di bawah bulunya, dan baru berdiri pelan-pelan waktu bangun.
		Hen.Sink = FMath::FInterpTo(Hen.Sink, Index == RdtStairs::OldHen && Hen.Mood == EHen::Asleep && (Lure.Mood == FHenLure::EMood::Asleep || Lure.Mood == FHenLure::EMood::Free) ? 11.0 : 0.0, double(DeltaTime), 5.0);
		Lift -= Hen.Sink;
		const double Size = Index == RdtStairs::OldHen ? 1.3 : 1.0 + 0.04 * (Index % 3);
		Hens[Index]->SetWorldTransform(FTransform(FRotator(Pitch, Hen.Yaw, Roll), Hen.Pos + FVector(0.0, 0.0, Lift), FVector(1.0 + 0.35 * Squat, 1.0 + 0.35 * Squat, 1.0 - Squat) * Size));
	}
}

void ARdtStairs::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	Time += DeltaTime;
	if (const ARdtGameMode* Game = GetWorld()->GetAuthGameMode<ARdtGameMode>(); Game && !Game->GetScene() && !Game->GetPhoto())
	{
		RunRules(DeltaTime);
	}
	ShowRoom(DeltaTime);
	ShowYard(DeltaTime);
	ShowCorn(DeltaTime);
	MoveHens(DeltaTime);
}
