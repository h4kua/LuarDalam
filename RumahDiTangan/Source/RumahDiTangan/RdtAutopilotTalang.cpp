// Pemain otomatis untuk talang tebing. talang_landai memilih cabang kiri, talang_lamun: Kirana cuma membantu di dudukan, talang_sendiri: ia tidak membantu sama sekali.
#include "HouseStateSubsystem.h"
#include "RdtAutopilot.h"
#include "RdtCharacters.h"
#include "RdtGameMode.h"
#include "RdtGutter.h"
#include "RdtMath.h"
#include "RumahDiTangan.h"

void FRdtAutopilot::SolveGutter(const AKiranaCharacter& Person)
{
	const UHouseStateSubsystem* House = Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FGutterSim& Sim = House->Gutter;
	const FVector Local = Person.GetActorLocation() - UHouseStateSubsystem::InteriorOrigin;
	if (House->Beat == EStoryBeat::Tempuran)
	{
		StepTime += FApp::GetDeltaTime();
		if (StepTime > 1.5)
		{
			Shot(TEXT("n9_tempuran"));
		}
		if (StepTime > 3.0)
		{
			Shot(TEXT("n9_tempuran2"));
		}
		if (StepTime > 3.6)
		{
			const FVector Eye = Cast<APlayerController>(House->Damar->GetController())->PlayerCameraManager->GetCameraLocation(), Root = UHouseStateSubsystem::ConfluenceOrigin;
			UE_LOG(LogRdt, Display, TEXT("RDT_KAMERA damar %s mata %s arah %s"), *(House->Damar->GetActorLocation() - Root).ToString(), *(Eye - Root).ToString(), *House->Damar->GetControlRotation().ToString());
			Finish(true, FString::Printf(TEXT("sampai lembah dalam %.0f detik, meluncur %.0f detik, tersangkut %d, tergesek %d, bersih %d, cabang %d"), Total, Sim.RideTime, Sim.Falls, Sim.Grazes, Sim.Cleans, Sim.Leg));
		}
		return;
	}
	StepTime = 0.0;
	if (House->bAttic)
	{
		SolveLamps(Person);
		return;
	}
	if (!House->bGutter)
	{
		const FVector Mouth = ARdtGutter::GetMouth();
		Shot(TEXT("n0_halaman"));
		Damar.bInteract = WalkDamarPath({FVector2D(Mouth.X - 60.0, Mouth.Y)}) && FMath::Fmod(Total, 0.3) < 0.1;
		return;
	}
	const bool bRest = Sim.Phase == FGutterSim::EPhase::Rest, bIdle = Scenario == TEXT("talang_sendiri") || (Scenario == TEXT("talang_lamun") && !bRest);
	const double Wish = Sim.Leg == FGutterSim::LastRest ? (Scenario == TEXT("talang_landai") ? -12.0 : 12.0) : Sim.GetWish();
	const double Need = FMath::Clamp((Wish - Sim.GetFling()) / 24.0, -1.0, 1.0);
	Damar.Move = bRest ? FVector2D(0.0, 1.0) : FVector2D(Need, 0.0);
	if (!bIdle)
	{
		const double Goal = Scenario == TEXT("talang_lamun") && Sim.PhaseTime < 1.0 ? FGutterSim::Middle : FGutterSim::Middle + (bRest ? 200.0 * FGutterSim::HookSide(Sim.Rest) : FGutterSim::Reach * Need);
		WalkTo(Person, Local, FVector2D(Goal, 40.0));
	}
	else if (Sim.Falls >= 4 || (bRest && Sim.PhaseTime > 25.0))
	{
		// Sendirian tidak pernah lolos, dan gimnya tetap berjalan.
		Finish(Sim.Leg == 0, FString::Printf(TEXT("Kirana diam: ruas %d, tersangkut %d, kait %.2f"), Sim.Leg, Sim.Falls, Sim.Hook));
		return;
	}
	if (FMath::Fmod(Total, 0.5) < FApp::GetDeltaTime())
	{
		UE_LOG(LogRdt, Verbose, TEXT("RDT_LACAK|%.1f talang ruas %d %.0f laju %.0f miring %.1f ingin %.1f lempar %.1f Kirana %.0f kait %.2f jatuh %d gesek %d"), Total, Sim.Leg, Sim.S, Sim.V, Sim.Roll, Wish, Sim.GetFling(),
			Local.X, Sim.Hook, Sim.Falls, Sim.Grazes);
	}
	const FGutterGate* Next = Sim.NextGate();
	if (Sim.Phase == FGutterSim::EPhase::Ride && Next && Sim.GetEta() < 0.35)
	{
		Shot(FString::Printf(TEXT("n%d_%02d_%s"), Sim.Leg + 1, Sim.Gate, Next->Kind == EGutterGate::Slit ? TEXT("celah") : Next->Kind == EGutterGate::Post ? TEXT("tiang") : TEXT("sambungan")));
	}
	if (bRest && Sim.PhaseTime > 1.0)
	{
		Shot(FString::Printf(TEXT("n%d_dudukan"), Sim.Rest + 1));
	}
	if (Sim.Phase == FGutterSim::EPhase::Fall && Sim.PhaseTime > 0.6)
	{
		Shot(FString::Printf(TEXT("n_jatuh%d_%s"), Sim.Falls, Sim.PhaseTime > 1.2 ? TEXT("b") : TEXT("a")));
	}
}

void FRdtAutopilot::SolveLamps(const AKiranaCharacter& Person)
{
	const UHouseStateSubsystem* House = Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FLampSim& Lamps = House->Lamps;
	const ADamarCharacter& Brother = *House->Damar;
	Shot(TEXT("n0_loteng"));
	if (!Lamps.bPeer)
	{
		if (!Lamps.IsDone() && WalkTo(Person, Person.GetActorLocation() - UHouseStateSubsystem::AtticOrigin, FVector2D(800.0, 20.0)))
		{
			Shot(TEXT("n0_undakan"));
			Kirana.bInteract = FMath::Fmod(Total, 0.5) < 0.1;
		}
		return;
	}
	const FVector Aims[] = {ARdtGutter::Tree + FVector(0.0, 0.0, 1500.0), ARdtGutter::Mill + FVector(260.0, -320.0, 760.0), ARdtGutter::Hall + FVector(0.0, 0.0, 480.0)};
	int32 Lamp = 0;
	while (Lamp < FLampSim::Count && Lamps.bFound[Lamp])
	{
		++Lamp;
	}
	if (Lamp == FLampSim::Count)
	{
		return;
	}
	const FTransform Eye = ARdtGutter::GetEye(*House);
	const FRotator Off = (Aims[Lamp] - Eye.GetLocation()).Rotation() - Eye.Rotator();
	const double Side = FRotator::NormalizeAxis(Off.Yaw), Up = FRotator::NormalizeAxis(Off.Pitch);
	Kirana.Move = FVector2D(FMath::Clamp(Side / 4.0, -1.0, 1.0), FMath::Clamp(Up / 4.0, -1.0, 1.0));
	// Damar baru melangkah kalau Kirana sudah mentok menggeser pandangannya.
	const double Rest = Side + Lamps.View.X;
	if (FMath::Abs(Rest) > 7.0 && Scenario != TEXT("talang_loteng"))
	{
		const FVector Way = FRotator(0.0, Brother.GetActorRotation().Yaw + FMath::Clamp(Rest, -70.0, 70.0), 0.0).Vector();
		const FVector Local = FRotator(0.0, Brother.GetControlRotation().Yaw, 0.0).UnrotateVector(Way);
		Damar.Move = FVector2D(Local.Y, Local.X) * 0.4;
	}
	if (Lamps.Seen >= 0 && Lamps.Hold > 0.7)
	{
		Shot(FString::Printf(TEXT("n0_lampu%d"), Lamp));
	}
	if (FMath::Fmod(Total, 1.0) < FApp::GetDeltaTime())
	{
		UE_LOG(LogRdt, Verbose, TEXT("RDT_LACAK|%.1f lampu %d meleset %.1f %.1f badan %.0f mata %.0f di %s"), Total, Lamp, Side, Up, Brother.GetActorRotation().Yaw, Eye.Rotator().Yaw,
			*(Brother.GetActorLocation() - ARdtGutter::GetYard()).ToCompactString());
	}
	if (Scenario == TEXT("talang_loteng") && Total > 40.0)
	{
		// Damar diam saja: Kirana tidak boleh bisa menyelesaikannya sendirian.
		Finish(!Lamps.IsDone(), FString::Printf(TEXT("Damar diam: ketemu %d dari 3"), Lamps.GetFound()));
	}
}
