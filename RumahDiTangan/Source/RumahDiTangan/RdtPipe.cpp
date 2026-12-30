#include "RdtPipe.h"
#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "HouseCarried.h"
#include "HouseStateSubsystem.h"
#include "OutsideView.h"
#include "RdtBody.h"
#include "RdtCharacters.h"
#include "RdtMath.h"
#include "RdtNightRules.h"
#include "RdtPuffs.h"
#include "RdtSound.h"

namespace
{
	/** Setengah lebar dan setengah tinggi rumahnya di luar, dan tengahnya dalam cm rumah. */
	constexpr double Wide = 14.5, High = 18.0;
	const FVector Core(0.0, 0.0, -39.0);
	constexpr int32 Pieces = 8;
	/** Lubang kontrol di ruas ini. */
	bool HasShaft(int32 Piece) { return Piece == 2 || Piece == 5; }
	double PieceAt(int32 Piece) { return -500.0 + 400.0 * Piece; }
	/** Rumahnya bertumpu di lumpur waktu tegak. */
	constexpr double Bed = ARdtPipe::Mud + High;

	FQuat Spin(double Angle) { return FQuat(FVector::XAxisVector, FMath::DegreesToRadians(-Angle)); }
}

FVector ARdtPipe::At(const FVector& Here) { return UHouseStateSubsystem::PipeOrigin + Here; }
FVector ARdtPipe::Room(const FVector& Here) { return UHouseStateSubsystem::PipeRoomOrigin + Here; }

ARdtPipe* ARdtPipe::Find(const UWorld* World)
{
	for (ARdtPipe* Found : TActorRange<ARdtPipe>(World))
	{
		return Found;
	}
	return nullptr;
}

ARdtPipe* ARdtPipe::Build(UWorld* World)
{
	ARdtPipe* Found = Find(World);
	return Found ? Found : World->SpawnActor<ARdtPipe>();
}

ARdtPipe::ARdtPipe()
{
	Origin = UHouseStateSubsystem::PipeOrigin;
	PrimaryActorTick.TickGroup = TG_PrePhysics;
}

FVector ARdtPipe::GetHold(int32 Side) const
{
	// Telapaknya menumpu di ujung atas dindingnya, di sudut yang sedang ada di atas. Setengah jalan putarannya kedua tangan berpindah sudut.
	const double Left = FMath::Fmod(FMath::Fmod(LastAngle, 90.0) + 135.0, 90.0) - 45.0;
	const bool bLying = FMath::RoundToInt32((LastAngle - Left) / 90.0) % 2 != 0;
	const FVector Corner(-13.0, (bLying ? High : Wide) * (Side ? 1.0 : -1.0), (bLying ? Wide : High) - 7.0);
	return Middle.GetLocation() + Spin(Left).RotateVector(Corner);
}

FVector ARdtPipe::GetPane(int32 Side, FVector& Inward) const
{
	const double A = FMath::DegreesToRadians(-90.0 + 90.0 * Side - LastAngle);
	Inward = -FVector(0.0, FMath::Cos(A), FMath::Sin(A));
	return Room(FVector(FPipeSim::Panes[Side], 0.0, 0.0) - Inward * FPipeSim::Half);
}

FVector ARdtPipe::GetKnot() const { return Knot->GetComponentLocation(); }

void ARdtPipe::BeginPlay()
{
	Super::BeginPlay();
	for (int32 Piece = 0; Piece < Pieces; ++Piece)
	{
		const FTransform Here(At(FVector(PieceAt(Piece), 0.0, 0.0)));
		Put(HasShaft(Piece) ? TEXT("SM_GorongLubang") : TEXT("SM_Gorong"), Here);
		Put(TEXT("SM_AirSungaiGorong"), Here)->SetCastShadow(false);
		if (HasShaft(Piece))
		{
			// Cahaya malam jatuh lewat jeruji jalan di atas, bersama hujannya.
			const FVector Hole = At(FVector(PieceAt(Piece) + 200.0, 0.0, 0.0));
			Glow(Hole + FVector(0.0, 0.0, 40.0), FLinearColor(0.50f, 0.66f, 1.0f), 2.2f, 380.0f);
			Glow(Hole + FVector(0.0, 0.0, 150.0), FLinearColor(0.42f, 0.62f, 1.0f), 5.0f, 130.0f);
			UStaticMeshComponent* Pale = Soft(FLinearColor(0.05f, 0.08f, 0.14f));
			Pale->SetWorldTransform(FTransform(FRotator::ZeroRotator, Hole + FVector(0.0, 0.0, Mud + 5.0), FVector(1.1)));
		}
	}
	for (const FPipeGate& Gate : FPipeSim::GetGates())
	{
		Gates.Add(Put(TEXT("SM_CelahGorong"), FTransform(Spin(90.0 * Gate.Roof), At(FVector(Gate.X, 0.0, Bed))), true));
		Falls.Add(-1.0);
		if (Gate.Stub != 0)
		{
			Stubs.Add(Put(TEXT("SM_PipaMenonjol"), FTransform(FRotator(0.0, Gate.Stub > 0 ? 0.0 : 180.0, 0.0), At(FVector(Gate.X - 62.0, 0.0, Bed)))));
		}
	}
	// Yang hanyut dari kampung dan nyangkut di lumpurnya.
	Put(TEXT("SM_PerahuKertas"), FTransform(FRotator(0.0, 35.0, 8.0), At(FVector(590.0, 33.0, Mud + 3.0)), FVector(0.8)));
	Put(TEXT("SM_Kaleng"), FTransform(FRotator(78.0, 20.0, 0.0), At(FVector(930.0, -41.0, Mud + 5.0)), FVector(0.8)));
	Put(TEXT("SM_Umbul"), FTransform(FRotator(74.0, 80.0, 0.0), At(FVector(1330.0, 46.0, Mud + 4.0)), FVector(0.12)));
	Put(TEXT("SM_PerahuKertas"), FTransform(FRotator(0.0, 200.0, -14.0), At(FVector(1770.0, -34.0, Mud + 3.0)), FVector(0.8)));
	Put(TEXT("SM_Kelapa_A"), FTransform(FRotator(20.0, 0.0, 0.0), At(FVector(2130.0, 44.0, Mud + 2.0)), FVector(0.05)));
	for (const double Where : FPipeSim::Muds)
	{
		// Kubangannya: genangan lumpur yang mengilap, dengan pinggiran yang tidak rata.
		for (int32 Index = 0; Index < 5; ++Index)
		{
			const FVector Off(-34.0 + 19.0 * Index, Index % 2 ? 17.0 : -15.0, Mud - 1.0);
			UStaticMeshComponent* Pat = Put(TEXT("SM_Bekas"), FTransform(FRotator(0.0, Index * 63.0, 0.0), At(FVector(Where + 14.0, 0.0, 0.0) + Off), FVector(0.52 + 0.07 * (Index % 3), 0.46, 0.05)));
			Pat->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere")));
			Pat->SetMaterial(0, RdtAsset::Material(TEXT("MI_Sawah_Air")));
			Pat->SetCastShadow(false);
		}
	}
	Plug = Put(TEXT("SM_SumbatAkar"), FTransform(At(FVector(FPipeSim::End + 4.0, 0.0, 0.0))), true);
	Window = Glow(At(FVector::ZeroVector), FLinearColor(1.0f, 0.72f, 0.42f), 2.4f, 260.0f);

	Hall = Put(TEXT("SM_LorongGuling"), FTransform(Room(FVector::ZeroVector)), true);
	Bar = Put(TEXT("SM_PalangTingkap"), FTransform(Room(FVector::ZeroVector)), true);
	BarOut = Put(TEXT("SM_PalangTingkap"), FTransform(Room(FVector::ZeroVector)), true);
	Knot = Put(TEXT("SM_SimpulBesar"), FTransform(Room(FVector::ZeroVector)), true);
	Pool = Put(TEXT("SM_AirSungaiLorong"), FTransform(Room(FVector::ZeroVector)), true);
	Pool->SetCastShadow(false);
	Lamp = Put(TEXT("SM_Lampion"), FTransform(Room(FVector::ZeroVector)), true);
	Bulbs.Add(Glow(Room(FVector(250.0, 0.0, 60.0)), FLinearColor(1.0f, 0.74f, 0.45f), 3.6f, 620.0f));
	Bulbs.Add(Glow(Room(FVector(-180.0, 0.0, 70.0)), FLinearColor(1.0f, 0.80f, 0.56f), 2.6f, 620.0f));
	const TPair<const TCHAR*, double> Loose[] = {{TEXT("SM_Apel"), 1.0}, {TEXT("SM_Beruang"), 16.0}, {TEXT("SM_Toples"), 13.0}};
	for (int32 Index = 0; Index < 3; ++Index)
	{
		Junk.Add(Put(Loose[Index].Key, FTransform(Room(FVector::ZeroVector)), true));
		JunkAt.Add(FVector(-190.0 + 120.0 * Index + (Index == 2 ? 145.0 : 0.0), -60.0 + 50.0 * Index, Loose[Index].Value));
		JunkSpeed.Add(0.0);
	}
	Rush = RdtAsset::Loop(this, TEXT("deras"));
	Middle = FTransform(At(FVector(FPipeSim::Start, 0.0, Bed)));
}

void ARdtPipe::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	if (House->Beat != EStoryBeat::Gorong)
	{
		return;
	}
	const double Dt = FMath::Min(double(DeltaTime), 0.05);
	if (!House->bScene)
	{
		if (House->Kirana.IsValid() && House->Kirana->GetOut() != EOut::None)
		{
			// Selama ia tenggelam Damar menunggu, karena rumahnya tidak boleh digulingkan.
			House->Pipe.Wait = FMath::Max(House->Pipe.Wait, 0.4);
		}
		House->Pipe.Advance(Dt, House->PipeNow);
	}
	House->PipeNow = FPipeInput();
	ShowPipe(Dt);
	ShowHall(Dt);
}

void ARdtPipe::ShowPipe(double Dt)
{
	UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FPipeSim& Sim = House->Pipe;
	const double Time = GetWorld()->GetTimeSeconds(), Angle = Sim.GetAngle(), A = FMath::DegreesToRadians(Angle);
	// Bertumpu di rusuknya waktu berguling, jadi tengahnya naik lalu turun lagi.
	const double Rest = Wide * FMath::Abs(FMath::Sin(A)) + High * FMath::Abs(FMath::Cos(A));
	const double Socket = FMath::SmoothStep(FPipeSim::End - 70.0, FPipeSim::End - 6.0, Sim.X);
	const double Rolled = Sim.Rolling != 0 ? Sim.Rolling * FMath::Sin(FMath::Clamp(Sim.RollAge / FPipeSim::RollLong, 0.0, 1.0) * UE_DOUBLE_PI) : 0.0;
	Lift = RdtMath::Ease(Lift, Sim.Wait > 0.6 && Sim.Stage == EPipeStage::Crawl && Sim.Floods > 0 ? 1.0 : 0.0, Dt, 6.0);
	Shake = RdtMath::Ease(Shake, Sim.bPulls && Sim.Push > 0.5 ? 1.0 : 0.0, Dt, 7.0);
	// Amblas: hidungnya menukik ke lumpur. Tiap lompatan Kirana di depan mengangkat belakangnya sebentar.
	Sunk = RdtMath::Ease(Sunk, Sim.bSunk ? 1.0 - 0.7 * Sim.Loosen : 0.0, Dt, 5.0);
	Heave = Sim.bSunk && Sim.Loosen > LastLoosen + 0.2 ? 1.0 : FMath::Max(0.0, Heave - 2.6 * Dt);
	LastLoosen = Sim.Loosen;
	Lopsided = RdtMath::Ease(Lopsided, Sim.bSunk ? double(Sim.Deep) : 0.0, Dt, 5.0);
	const double Tremble = Shake * 0.5 * FMath::Sin(Time * 47.0);
	FVector Spot(Sim.X, 9.0 * Rolled * (1.0 - Socket), FMath::Lerp(Mud + Rest, 0.0, Socket) + 17.0 * Lift + Tremble - 5.0 * Sunk + 5.0 * Heave);
	FQuat Turn = Spin(Angle + 8.0 * Lopsided) * FQuat(FVector::YAxisVector, FMath::DegreesToRadians(11.0 * Lift + 5.0 * Sunk + 7.0 * Heave + (Sim.Push > 0.1 ? 0.7 * FMath::Sin(Time * 9.0) : 0.0)));
	if (Drift.IsSet())
	{
		Spot = FVector(FPipeSim::End + *Drift, 6.0 * FMath::Sin(Time * 5.0), 4.0 * FMath::Sin(Time * 7.0));
		Turn = Spin(Angle + 14.0 * FMath::Sin(Time * 4.0)) * FQuat(FVector::YAxisVector, 0.12 * FMath::Sin(Time * 5.3));
	}
	Middle = FTransform(Turn, At(Spot));
	if (House->House.IsValid())
	{
		House->House->Hang(FTransform(Turn, At(Spot) - Turn.RotateVector(Core * UHouseStateSubsystem::HouseScale)), FQuat::Identity);
	}
	Window->SetWorldLocation(At(Spot) + Turn.RotateVector(FVector(8.0, 17.0, 6.0)));
	Window->SetIntensity(float(2.4 + 0.5 * FMath::PerlinNoise1D(Time * 3.0)));
	const bool bPlug = Sim.Stage != EPipeStage::Crawl;
	const double PlugTurn = bPlug ? Angle - 90.0 * FPipeSim::GetGates().Last().Roof : 0.0;
	Plug->SetVisibility(!Drift.IsSet());
	Plug->SetWorldLocationAndRotation(At(FVector(FPipeSim::End + 4.0 + 3.0 * Sim.Knot, Tremble, Tremble)), Spin(PlugTurn));

	for (int32 Index = 0; Index < Gates.Num(); ++Index)
	{
		// Betonnya sudah lapuk: begitu rumahnya lewat, celahnya runtuh dan Damar bisa menyusul.
		if (Falls[Index] < 0.0 && Index < Sim.Gate)
		{
			Falls[Index] = Sim.X > FPipeSim::GetGates()[Index].X + 90.0 ? 1.0 : 0.0;
			if (Falls[Index] == 0.0)
			{
				RdtAsset::Vary(GetWorld(), TEXT("bentur_keramik"), 3, 0.7f, 0.0f, 0.6f);
				ARdtPuffs::Dust(GetWorld(), Gates[Index]->GetComponentLocation(), FVector(14.0, 34.0, 26.0), 22, 12.0f, 60.0f);
			}
		}
		if (Falls[Index] >= 0.0 && Falls[Index] < 1.0)
		{
			Falls[Index] = FMath::Min(1.0, Falls[Index] + Dt / 0.38);
			const double Down = FMath::Square(Falls[Index]);
			const FPipeGate& Gate = FPipeSim::GetGates()[Index];
			Gates[Index]->SetWorldLocationAndRotation(At(FVector(Gate.X + 6.0 * Down, 0.0, Bed - 95.0 * Down)), Spin(90.0 * Gate.Roof + 9.0 * Down));
		}
		Gates[Index]->SetVisibility(Falls[Index] < 1.0);
	}
	DripWait -= Dt;
	if (DripWait < 0.0)
	{
		DripWait = 0.11;
		for (int32 Piece = 0; Piece < Pieces; ++Piece)
		{
			if (HasShaft(Piece) && FMath::Abs(PieceAt(Piece) + 200.0 - Sim.X) < 700.0)
			{
				ARdtPuffs::Splash(GetWorld(), At(FVector(PieceAt(Piece) + 200.0 + FMath::FRandRange(-26.0, 26.0), FMath::FRandRange(-24.0, 24.0), Mud + 1.0)), 3.0f, 2, 1.6f, 34.0f);
			}
		}
		if (bPlug && !Drift.IsSet())
		{
			// Air merembes dari sisi yang mulai longgar.
			const double Side = FMath::DegreesToRadians(FMath::FRandRange(0.0, 360.0));
			ARdtPuffs::Splash(GetWorld(), At(FVector(FPipeSim::End - 4.0, 70.0 * FMath::Cos(Side), 70.0 * FMath::Sin(Side))), 5.0f, 2 + 3 * Sim.Knot, 3.0f, 70.0f + 60.0f * Sim.Knot);
		}
	}
	if (Rush)
	{
		Rush->SetVolumeMultiplier(float(Drift.IsSet() ? 0.9 : bPlug ? 0.14 + 0.12 * Sim.Knot : 0.05 + 0.3 * Sim.Water));
	}
}

void ARdtPipe::ShowHall(double Dt)
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FPipeSim& Sim = House->Pipe;
	const double Time = GetWorld()->GetTimeSeconds(), Angle = Sim.GetAngle(), Speed = Dt > 0.0 ? (Angle - LastAngle) / Dt : 0.0;
	LastAngle = Angle;
	const double Rock = Drift.IsSet() ? 12.0 * FMath::Sin(Time * 4.0) : Shake * 0.5 * FMath::Sin(Time * 43.0);
	const FQuat Turn = Spin(Angle + Rock + 2.2 * Lopsided);
	Hall->SetWorldLocationAndRotation(Room(FVector::ZeroVector), Turn);

	// Palangnya: terpasang di jendelanya, atau di pelukan Kirana.
	const AKiranaCharacter* Kirana = House->Kirana.Get();
	Bar->SetVisibility(Sim.Stage == EPipeStage::Crawl);
	// Sisi 0 lantai, 1 dinding depan, 2 atap, 3 dinding belakang. Yang di lantai tertutup rumahnya sendiri.
	const bool bShown = Sim.Stage == EPipeStage::Crawl && Sim.Bar >= 1 && House->House.IsValid();
	BarOut->SetVisibility(bShown);
	if (bShown)
	{
		const double Side = Sim.Bar == 3 ? -1.0 : 1.0, Slope = (FRoofSim::Ridge - FRoofSim::Eave) / FRoofSim::HalfX;
		const FTransform Fixed = Sim.Bar == 2
			? FTransform(FQuat(FVector::ForwardVector, FMath::Atan(Slope)), FVector(150.0, 150.0, FRoofSim::Ridge - Slope * 150.0 + 14.0), FVector(1.1, 2.0, 1.6))
			: FTransform(FRotationMatrix::MakeFromXZ(FVector::XAxisVector, FVector(0.0, Side, 0.0)).ToQuat(), FVector(Sim.Bar == 1 ? 150.0 : -150.0, Side * 268.0, 175.0), FVector(1.1, 2.0, 1.6));
		BarOut->SetWorldTransform(Fixed * House->House->Tilted->GetComponentTransform());
	}
	if (Sim.Bar >= 0)
	{
		FVector Inward;
		const FVector Pane = GetPane(Sim.Bar, Inward);
		const FTransform Goal(FRotationMatrix::MakeFromXZ(FVector::XAxisVector, Inward).ToQuat(), Pane + Inward * 6.0);
		Bar->SetWorldTransform(Goal);
	}
	else if (Kirana)
	{
		const FTransform& Space = Kirana->GetMesh()->GetComponentTransform();
		Bar->SetWorldTransform(FTransform(FQuat(FVector::XAxisVector, 0.12 * FMath::Sin(Time * 8.0)), FVector(0.0, 38.0, 104.0), FVector(1.0, 0.8, 0.8)) * Space);
	}

	// Simpul akar di luar jendela, di arah dunia yang sama walau rumahnya berputar.
	const bool bKnot = Sim.Stage == EPipeStage::Plug && Sim.Rolling == 0 && Sim.Wait < 0.4;
	KnotIn = RdtMath::Ease(KnotIn, bKnot ? 1.0 : 0.0, Dt, 6.0);
	const int32 World = FPipeSim::KnotAt(Sim.Knot), Side = Sim.SideAt(World);
	const double A = FMath::DegreesToRadians(-90.0 + 90.0 * World);
	const FVector Out(0.0, FMath::Cos(A), FMath::Sin(A));
	Knot->SetVisibility(KnotIn > 0.02 && !Drift.IsSet());
	Knot->SetWorldTransform(FTransform(FRotationMatrix::MakeFromXZ(FVector::XAxisVector, -Out).ToQuat() * FQuat(FVector::ZAxisVector, 0.5 * Sim.Pull + 0.05 * FMath::Sin(Time * 2.1)),
		Room(FVector(FPipeSim::Panes[Side], 0.0, 0.0) + Out * (FPipeSim::Half + 34.0 - 14.0 * KnotIn - 34.0 * Sim.Pull)), FVector(0.9 + 0.02 * FMath::Sin(Time * 3.0))));

	const double Wall = FMath::Abs(FMath::Sin(2.0 * FMath::DegreesToRadians(Angle)));
	const double Deep = FMath::Max(Sim.Water * 74.0, Drift.IsSet() ? 60.0 : 0.0);
	const double Foot = -FPipeSim::Half * (FMath::Abs(FMath::Sin(FMath::DegreesToRadians(Angle))) + FMath::Abs(FMath::Cos(FMath::DegreesToRadians(Angle))));
	Pool->SetVisibility(Deep > 1.0);
	Pool->SetWorldTransform(FTransform(FRotator(0.6 * FMath::Sin(Time * 1.7), 0.0, 1.1 * FMath::Sin(Time * 2.3)), Room(FVector(0.0, 0.0, Foot + Deep + 1.4 * FMath::Sin(Time * 3.1))), FVector(0.985, FMath::Lerp(1.88, 0.012 * Deep + 0.05, Wall), 1.0)));
	SprayWait -= Dt;
	const int32 Under = Sim.SideAt(0);
	if (SprayWait < 0.0 && Sim.Stage == EPipeStage::Crawl && Sim.Bar != Under && Sim.Rolling == 0 && Sim.Water > 0.0)
	{
		SprayWait = 0.09;
		FVector Inward;
		const FVector Pane = GetPane(Under, Inward);
		ARdtPuffs::Splash(GetWorld(), Pane + FVector(FMath::FRandRange(-34.0, 34.0), FMath::FRandRange(-34.0, 34.0), 6.0), 16.0f, 8, 3.0f, 230.0f);
	}

	// Lampionnya digantung di tali yang terentang dari ujung ke ujung, jadi selalu menunjuk ke bawah yang sebenarnya.
	SwingSpeed += (-26.0 * Swing - 1.7 * SwingSpeed - 0.05 * Speed) * Dt;
	Swing += SwingSpeed * Dt;
	Lamp->SetWorldTransform(FTransform(FQuat(FVector::XAxisVector, Swing), Room(FVector(300.0, 0.0, 58.0)), FVector(0.55)));
	const FVector Bulb = Lamp->GetComponentTransform().TransformPosition(FVector(0.0, 0.0, -30.0));
	Bulbs[0]->SetWorldLocation(Bulb - FVector(40.0, 0.0, 0.0));

	for (int32 Index = 0; Index < Junk.Num(); ++Index)
	{
		FVector& Here = JunkAt[Index];
		const double Drop = Sim.FloorAt(Here.X, Here.Y, false) - FPipeSim::Body;
		const double Slope = (Sim.FloorAt(Here.X, Here.Y + 1.0, false) - Sim.FloorAt(Here.X, Here.Y - 1.0, false)) / 2.0;
		double& Fast = JunkSpeed[Index];
		Fast += (-900.0 * FMath::Clamp(Slope, -1.0, 1.0) / (1.0 + Slope * Slope) - Fast * (FMath::Abs(Slope) > 0.1 ? 0.8 : 5.0)) * Dt;
		Here.Y = FMath::Clamp(Here.Y + Fast * Dt, -165.0, 165.0);
		if (FMath::Abs(Here.Y) >= 165.0 && FMath::Abs(Fast) > 60.0)
		{
			RdtAsset::Vary(GetWorld(), TEXT("bentur_lunak"), 3, 0.25f, 0.2f, 1.3f);
			Fast *= -0.25;
		}
		Junk[Index]->SetWorldTransform(FTransform(FRotator(0.0, 50.0 * Index, -Here.Y * 1.6), Room(FVector(Here.X, Here.Y, Drop + Here.Z))));
	}
}
