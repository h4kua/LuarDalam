#include "RdtLantai.h"
#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HouseStateSubsystem.h"
#include "RdtCelah.h"
#include "RdtCharacters.h"
#include "RdtStairsRules.h"
#include "RdtGameMode.h"
#include "RdtMath.h"
#include "RdtPad.h"
#include "RdtPuffs.h"
#include "RdtSound.h"

namespace
{
	const TCHAR* const Names[RdtLantai::Count] = {TEXT("SM_PetiRoda"), TEXT("SM_PetiBerat"), TEXT("SM_GerobakKayu"), TEXT("SM_KasurRoda")};
	const FVector Hooks[] = {FVector(-430.0, 120.0, 300.0), FVector(-90.0, 60.0, 312.0), FVector(350.0, -30.0, 316.0)};
}

ARdtLantai::ARdtLantai()
{
	Origin = UHouseStateSubsystem::UpperOrigin;
	// Perabotnya harus sudah di tempat sebelum yang berdiri di atasnya bergerak.
	PrimaryActorTick.TickGroup = TG_PrePhysics;
}

FVector ARdtLantai::At(const FVector& Spot) { return UHouseStateSubsystem::UpperOrigin + Spot; }

ARdtLantai* ARdtLantai::Find(const UWorld* World)
{
	for (ARdtLantai* Found : TActorRange<ARdtLantai>(World))
	{
		return Found;
	}
	return nullptr;
}

ARdtLantai* ARdtLantai::Build(UWorld* World)
{
	ARdtLantai* Found = Find(World);
	return Found ? Found : World->SpawnActor<ARdtLantai>();
}

bool ARdtLantai::IsAtDoor(const FVector& Feet)
{
	return FMath::Abs(Feet.Z - RdtLantai::Door.Z) < 30.0 && FVector::Dist2D(Feet, RdtLantai::Door) < 110.0;
}

TArray<UStaticMeshComponent*> ARdtLantai::GetShown() const
{
	TArray<UStaticMeshComponent*> Shown = {Room};
	for (UStaticMeshComponent* Shape : Shapes)
	{
		Shown.Add(Shape);
	}
	return Shown;
}

void ARdtLantai::BeginPlay()
{
	Super::BeginPlay();
	using namespace RdtLantai;
	Room = Put(TEXT("SM_LantaiAtas"), FTransform(At(FVector::ZeroVector)));
	Put(TEXT("SM_KulitLantaiAtas"), FTransform(At(FVector::ZeroVector)));
	// Ruang tangga kelihatan dari ambang pintunya, dan Kirana melangkah ke sana tanpa layarnya gelap.
	const UHouseStateSubsystem* Inside = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	ARdtCelah* Passage = ARdtCelah::Open(GetWorld(), At(Door + FVector(0.0, 1.5, 0.0)), FRotator(0.0, -90.0, 0.0), FVector2D(96.0, 200.0),
		UHouseStateSubsystem::StairsOrigin + RdtStairs::Arrive + FVector(0.0, 46.0, 0.0), [Inside]() { return Inside->bUpper; });
	Passage->Hang(At(Door + FVector(48.0, 5.0, 0.0)), 90.0, -12.0);
	for (const FBoard& One : Slabs)
	{
		Wall(FVector(0.5 * (One.From + One.To), LaneY[One.Lane], LaneZ[One.Lane] - 15.0), FVector(0.5 * (One.To - One.From), 84.0, 15.0), FRotator::ZeroRotator, true);
	}
	// Dinding rangka antar lorong. Terbuka cuma di ujung tempat lorongnya menyambung.
	for (int32 Side = 0; Side < 2; ++Side)
	{
		const double Y = Side ? -83.0 : 83.0, From = Side ? -510.0 : -LX, To = Side ? LX : 450.0;
		Wall(FVector(0.5 * (From + To), Y, 165.0), FVector(0.5 * (To - From), 3.0, 220.0));
	}
	Wall(FVector(0.0, -LY - 8.0, 200.0), FVector(LX, 10.0, 260.0));
	Wall(FVector(0.0, LY + 8.0, 200.0), FVector(LX, 10.0, 260.0));
	for (const double Way : {-1.0, 1.0})
	{
		Wall(FVector(Way * (LX + 8.0), 0.0, 200.0), FVector(10.0, LY, 260.0));
	}
	for (const double X : Beams)
	{
		Wall(FVector(X, LaneY[2], LaneZ[2] + 0.5 * (BeamLow + BeamTop)), FVector(BeamHalf, 84.0, 0.5 * (BeamTop - BeamLow)));
	}
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const FThing& One = Things[Index];
		UBoxComponent* Body = NewObject<UBoxComponent>(this);
		Body->SetMobility(EComponentMobility::Movable);
		Body->SetBoxExtent(FVector(One.HalfX, One.HalfY, 0.5 * One.Top));
		Body->SetupAttachment(RootComponent);
		Body->SetAbsolute(true, true, true);
		Body->SetWorldLocation(At(FVector(One.Start, LaneY[One.Lane], LaneZ[One.Lane] + 0.5 * One.Top)));
		Body->SetCollisionProfileName(TEXT("BlockAllDynamic"));
		Body->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
		Body->RegisterComponent();
		Bodies.Add(Body);
		Shapes.Add(Put(Names[Index], FTransform(At(FVector(One.Start, LaneY[One.Lane], LaneZ[One.Lane]))), true));
	}
	Dress();
	Wheels = RdtAsset::Loop(this, TEXT("gelinding"));
}

void ARdtLantai::Dress()
{
	const TCHAR* const Hung[] = {TEXT("SM_LampuBadai"), TEXT("SM_GantungDaunB"), TEXT("SM_LampuBadai")};
	for (int32 Index = 0; Index < 3; ++Index)
	{
		Swings.Add(Put(Hung[Index], FTransform(At(Hooks[Index])), true));
	}
	// Lampu badai Nenek di dua ujung, cahaya dapur dari lubang-lubang lantainya, dan malam dari genteng yang bolong.
	Glow(At(Hooks[0] + FVector(0.0, 20.0, -60.0)), Candle, 5.2f, 620.0f);
	Glow(At(Hooks[2] + FVector(0.0, 20.0, -60.0)), Candle, 5.2f, 640.0f);
	Glow(At(FVector(-40.0, 150.0, -190.0)), FLinearColor(1.0f, 0.66f, 0.36f), 4.6f, 560.0f);
	Glow(At(FVector(160.0, -60.0, -190.0)), FLinearColor(1.0f, 0.66f, 0.36f), 4.0f, 520.0f);
	Glow(At(FVector(-60.0, -120.0, 292.0)), FLinearColor(0.42f, 0.58f, 1.0f), 3.4f, 480.0f);
	Glow(At(FVector(30.0, 215.0, 200.0)), FLinearColor(0.50f, 0.64f, 1.0f), 1.6f, 620.0f);
}

void ARdtLantai::Knock(int32 Thing)
{
	UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	FLantaiSim& Sim = House->Upper;
	const double Hard = Sim.Hit[Thing];
	AKiranaCharacter* Kirana = House->Kirana.Get();
	const float Loud = float(FMath::Clamp(Hard / 320.0, 0.15, 1.0));
	RdtAsset::Vary(GetWorld(), TEXT("bentur_kayu"), 3, 0.75f * Loud, 0.0f, Thing == 1 ? 0.6f : 0.85f);
	House->ThumpAge = 0.0;
	House->ThumpHard = 1.0 + 1.8 * Loud;
	const int32 Lane = RdtLantai::LaneOf(House->GetKiranaFeet());
	// Perabot di lorong yang sudah lewat cukup berdentum. Yang sedang dipakai Kirana mengguncang kasaunya.
	if (!House->bUpper || RdtLantai::Things[Thing].Lane != Lane || Hard < FLantaiSim::CrashSpeed)
	{
		return;
	}
	++Sim.Crashes;
	House->Quake = FMath::Max(House->Quake, 0.7);
	RdtPad::Rumble(House->Damar.Get(), 0.7f, 0.25f);
	RdtPad::Rumble(Kirana, 0.8f, 0.3f);
	const FVector Head = Kirana->GetActorLocation();
	ARdtPuffs::Dust(GetWorld(), FVector(Head.X, Head.Y, Origin.Z + 300.0), FVector(70.0, 40.0, 6.0), 14, 9.0f, 40.0f);
	ARdtPuffs::Stones(GetWorld(), FVector(Head.X, Head.Y, Head.Z), Origin.Z + 300.0, Origin.Z + RdtLantai::LaneZ[Lane] + 3.0, 8);
	ShardWait = 0.42;
}

void ARdtLantai::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	AKiranaCharacter* Kirana = House->Kirana.Get();
	if (House->Beat != EStoryBeat::Tangga || House->Upper.bDone || !Kirana)
	{
		if (Wheels)
		{
			Wheels->SetVolumeMultiplier(0.0f);
		}
		return;
	}
	using namespace RdtLantai;
	const double Dt = FMath::Min(double(DeltaTime), 0.05), Time = GetWorld()->GetTimeSeconds();
	FLantaiSim& Sim = House->Upper;
	if (!House->bScene)
	{
		Sim.Advance(Dt, House->Tilt);
	}
	Sim.Stand = -1;
	double Fast = 0.0;
	const UPrimitiveComponent* Base = Kirana->IsOnGround() ? Cast<UPrimitiveComponent>(Kirana->GetMovementBaseObject()) : nullptr;
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const FThing& One = Things[Index];
		const FVector Foot(Sim.X[Index], LaneY[One.Lane], LaneZ[One.Lane]);
		Bodies[Index]->SetWorldLocation(At(Foot + FVector(0.0, 0.0, 0.5 * One.Top)));
		Bodies[Index]->ComponentVelocity = FVector(Sim.V[Index], 0.0, 0.0);
		// Rodanya melewati sambungan balok, jadi badannya sedikit bergetar menurut lajunya.
		const double Speed = FMath::Abs(Sim.V[Index]), Jiggle = One.bWheels ? FMath::Min(0.9, Speed * 0.006) * FMath::Sin(Sim.X[Index] * 0.31) : 0.0;
		const double Sag = One.bSpring ? Bounce : 0.0;
		Shapes[Index]->SetWorldTransform(FTransform(FQuat(FVector::YAxisVector, 0.006 * Jiggle), At(Foot + FVector(0.0, 0.0, Jiggle)), FVector(1.0, 1.0, 1.0 - Sag)));
		Sim.Stand = Base == Bodies[Index] ? Index : Sim.Stand;
		Fast = FMath::Max(Fast, Speed * (One.Lane == LaneOf(House->GetKiranaFeet()) ? 1.0 : 0.4));
		if (Sim.Hit[Index] > 45.0)
		{
			Knock(Index);
		}
	}
	// Kasurnya melesak waktu diinjak, lalu membal.
	if (Sim.Stand == 3 && WasStand != 3)
	{
		BounceSpeed += 2.6;
		RdtAsset::Vary(Kirana, TEXT("bentur_lunak"), 3, 0.5f, 0.0f, 1.2f);
	}
	else if (WasStand == 3 && Sim.Stand != 3)
	{
		RdtAsset::Play(Kirana, TEXT("boing"), 0.35f, 1.3f);
	}
	WasStand = Sim.Stand;
	RdtMath::Spring(Bounce, BounceSpeed, Sim.Stand == 3 ? 0.10 : 0.0, 120.0, 7.0, Dt);
	if (Wheels)
	{
		Wheels->SetVolumeMultiplier(House->bUpper ? float(FMath::Clamp(Fast / 260.0, 0.0, 0.8)) : 0.0f);
		Wheels->SetPitchMultiplier(float(0.75 + 0.5 * FMath::Clamp(Fast / 300.0, 0.0, 1.0)));
	}
	if (!House->bUpper)
	{
		return;
	}
	if (Kirana->IsOnGround() && Sim.Stand < 0)
	{
		if (const int32 Slab = SlabAt(House->GetKiranaFeet()); Slab >= 0)
		{
			Sim.Rest = Slab;
		}
	}
	const FVector Down = House->GetInteriorGravity().GetSafeNormal();
	const FVector2D Want(FMath::Atan2(Down.X, -Down.Z), FMath::Atan2(Down.Y, -Down.Z));
	SwingSpeed += ((Want - Swing) * 34.0 - SwingSpeed * 1.8) * Dt;
	Swing += SwingSpeed * Dt;
	for (int32 Index = 0; Index < Swings.Num(); ++Index)
	{
		const double Loose = 1.0 + 0.15 * Index;
		Swings[Index]->SetWorldRotation(FQuat(FVector::YAxisVector, -Swing.X * Loose) * FQuat(FVector::XAxisVector, Swing.Y * Loose));
	}
	if (ShardWait > 0.0)
	{
		ShardWait -= Dt;
		if (ShardWait <= 0.0 && Kirana->GetOut() == EOut::None)
		{
			// Panci Nenek yang kena, bukan kepalanya. Tetapi panci juga ada batasnya.
			++Sim.Knocks;
			RdtAsset::Vary(Kirana, TEXT("bentur_logam"), 3, 0.95f, 0.0f, 1.0f + 0.06f * Sim.Knocks);
			if (Sim.Knocks > FLantaiSim::Dents)
			{
				Sim.Knocks = 0;
				GetWorld()->GetAuthGameMode<ARdtGameMode>()->Harm(false, EHurt::Blow);
			}
			else
			{
				Kirana->GoOut(EOut::Dizzy, EHurt::Blow);
			}
		}
	}
	DripWait -= Dt;
	if (DripWait < 0.0)
	{
		// Hujan masih masuk lewat genteng yang bolong. Itulah yang membuat lantainya lapuk.
		DripWait = 0.12;
		const FVector2D Leaks[] = {FVector2D(-60.0, -150.0), FVector2D(-350.0, 8.0), FVector2D(210.0, 170.0)};
		const FVector2D& Leak = Leaks[FMath::RandRange(0, 2)];
		ARdtPuffs::Splash(GetWorld(), At(FVector(Leak.X + FMath::FRandRange(-16.0, 16.0), Leak.Y + FMath::FRandRange(-9.0, 9.0), 290.0)), 1.6f, 1, 1.5f, 10.0f);
		if (FMath::Fmod(Time, 1.6) < 0.12)
		{
			RdtAsset::Vary(Kirana, TEXT("alam_tetes"), 3, 0.16f);
		}
	}
}
