// Pemain otomatis untuk gorong-gorong. gorong_iseng menekan sembarang dulu, gorong_sendiri: Kirana diam saja.
#include "HouseStateSubsystem.h"
#include "RdtAutopilot.h"
#include "RdtCharacters.h"
#include "RdtGameMode.h"
#include "RdtPipe.h"
#include "RumahDiTangan.h"

void FRdtAutopilot::SolvePipe(const AKiranaCharacter& Person)
{
	const UHouseStateSubsystem* House = Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FPipeSim& Sim = House->Pipe;
	const bool bTap = FMath::Fmod(Total, 0.4) < FApp::GetDeltaTime(), bAlone = Scenario == TEXT("gorong_sendiri");
	FPipeInput Wish = Sim.GetWish();
	if (Scenario == TEXT("gorong_iseng") && FMath::Fmod(Total, 18.0) < 6.0)
	{
		Wish.Walk = FVector2D(FMath::Sin(Total * 1.7), FMath::Cos(Total * 1.1)) * 1.4;
		Wish.Roll = FMath::Sin(Total * 0.9) > 0.0 ? 1.0 : -1.0;
		Wish.bJump = Wish.bUse = true;
	}
	Kirana.Move = bAlone ? FVector2D::ZeroVector : Wish.Walk;
	Kirana.bJump = Wish.bJump && !bAlone && bTap;
	Kirana.bInteract = Wish.bUse && !bAlone && bTap;
	Damar.Move = FVector2D(Wish.Roll, FMath::Abs(Wish.Roll) > 0.5 ? 0.0 : Wish.Push);
	if (FMath::Fmod(Total, 1.0) < FApp::GetDeltaTime())
	{
		UE_LOG(LogRdt, Verbose, TEXT("RDT_LACAK|%.0f pipa X %.0f celah %d putaran %d palang %d air %.2f simpul %d tarik %.2f Kirana %s"), Total, Sim.X, Sim.Gate, Sim.Turn, Sim.Bar, Sim.Water, Sim.Knot, Sim.Pull, *Sim.Self.ToCompactString());
		const ADamarCharacter* Brother = House->Damar.Get();
		const FVector Zero = ARdtPipe::At(FVector(Sim.X, 0.0, 0.0));
		const auto Bone = [&](const TCHAR* Name) { return (Brother->GetMesh()->GetSocketLocation(Name) - Zero).ToCompactString(); };
		UE_LOG(LogRdt, Verbose, TEXT("RDT_LACAK|badan Damar kepala %s bahu %s tangan %s | %s mau %s kaki %s"), *Bone(TEXT("head")), *Bone(TEXT("upperarm_l")), *Bone(TEXT("hand_l")), *Bone(TEXT("hand_r")), *(ARdtPipe::Find(Game.GetWorld())->GetHold(0) - Zero).ToCompactString(), *Bone(TEXT("foot_l")));
	}
	if (bAlone && Total > 60.0)
	{
		Finish(Sim.Gate == 0, FString::Printf(TEXT("Kirana diam: celah %d"), Sim.Gate));
		return;
	}
	const FString Tag = Sim.Stage == EPipeStage::Plug ? FString::Printf(TEXT("sumbat%d"), Sim.Knot) : FString::Printf(TEXT("celah%d"), Sim.Gate);
	if (Sim.bSunk && Sim.Loosen < 0.1)
	{
		SunkFor += FApp::GetDeltaTime();
	}
	if (Sim.bSunk && SunkFor > 0.6)
	{
		SunkFor = 0.0;
		Shot(FString::Printf(TEXT("p5_amblas%d"), Sim.Mud));
	}
	if (Sim.Rolling != 0 && Sim.RollAge > 0.7)
	{
		Shot(FString::Printf(TEXT("p2_guling%d"), Sim.Rolls));
	}
	else if (Sim.bPulls && Sim.Pull > 0.4)
	{
		Shot(TEXT("p4_tarik_") + Tag);
	}
	else if (Sim.Bar < 0)
	{
		Shot(TEXT("p3_palang_") + Tag);
	}
	else if (Sim.bStuck || Sim.Stage == EPipeStage::Plug)
	{
		Shot(TEXT("p1_mentok_") + Tag);
	}
	else if (Sim.X > FPipeSim::Start + 60.0)
	{
		Shot(TEXT("p0_jalan_") + Tag);
	}
}
