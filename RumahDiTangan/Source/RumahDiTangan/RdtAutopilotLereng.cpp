// Pemain otomatis untuk lereng longsor. lereng_iseng menekan sembarangan di antaranya, lereng_sendiri: Kirana tidak membantu, jadi tidak boleh sampai.
#include "HouseStateSubsystem.h"
#include "RdtAutopilot.h"
#include "RdtCharacters.h"
#include "RdtGameMode.h"
#include "RdtLereng.h"
#include "RumahDiTangan.h"

void FRdtAutopilot::SolveSlope(const AKiranaCharacter& Person)
{
	const UHouseStateSubsystem* House = Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const ADamarCharacter& Brother = *House->Damar;
	const ARdtLereng* Place = ARdtLereng::Find(Game.GetWorld());
	const FLerengSim& Sim = House->Lereng;
	const FVector Feet = Brother.GetActorLocation() - UHouseStateSubsystem::LerengOrigin - FVector(0.0, 0.0, 96.0);
	const bool bLazy = Scenario == TEXT("lereng_sendiri"), bWild = Scenario == TEXT("lereng_iseng") && FMath::Fmod(Total, 20.0) < 5.0, bGround = Brother.IsOnGround();
	const FLerengSim::FWish Wish = Sim.GetWish(Feet.X, bGround);
	if (FMath::Fmod(Total, 1.0) < FApp::GetDeltaTime())
	{
		UE_LOG(LogRdt, Verbose, TEXT("RDT_LACAK|%.0f lereng kaki %s di %d diam %d kait %d %.2f akar %d tahan %d tenaga %.2f gantung %.2f batu %.2f jatuh %d celaka %d %d"), Total, *Feet.ToCompactString(), Sim.On, Sim.Rest, int32(Sim.Hook), Sim.HookTime, Sim.Root, Sim.bHolding, Sim.Grip, Sim.Hanging, Sim.StoneTime, Sim.Falls, int32(Brother.GetOut()), int32(Person.GetOut()));
	}
	if (!Place)
	{
		return;
	}
	const TArray<FSlab>& Slabs = FLerengSim::GetSlabs();
	int32 Next = 0;
	while (Slabs.IsValidIndex(Next) && Slabs[Next].To - 40.0 < Feet.X)
	{
		++Next;
	}
	const double Side = Slabs.IsValidIndex(Next) ? Place->GetTop(Next).Y : 0.0;
	if (Wish.bGo)
	{
		WalkDamar(FVector2D(ARdtLereng::At(FVector(Feet.X + 150.0, Side, 0.0))));
	}
	else if (FMath::Abs(Side - Feet.Y) > 25.0)
	{
		WalkDamar(FVector2D(ARdtLereng::At(FVector(Feet.X, Side, 0.0))));
	}
	Damar.bJump = Wish.bJump || (Wish.bClimb && FMath::Fmod(Total, 0.2) < FApp::GetDeltaTime());
	if (!bLazy)
	{
		Kirana.Move = FVector2D(bWild ? FMath::Sin(Total * 2.0) : double(Wish.Aim), 0.0);
		Kirana.bInteract = bWild ? FMath::Fmod(Total, 0.7) < FApp::GetDeltaTime() : Wish.bThrow;
		Kirana.bGrip = bWild ? FMath::Fmod(Total, 1.3) < 0.5 : Wish.bHold;
	}
	if (bWild && FMath::Fmod(Total, 2.3) < FApp::GetDeltaTime())
	{
		Damar.bJump = true;
	}
	Shot(FString::Printf(TEXT("r1_diam%d"), Sim.Rest));
	if (Sim.Hook == EHook::Flies && Sim.HookTime > 0.2)
	{
		Shot(FString::Printf(TEXT("r2_lempar%d"), FMath::Min(Sim.Throws, 4)));
	}
	if (Sim.bHolding && !bGround && Sim.Hanging < 0.0)
	{
		Shot(FString::Printf(TEXT("r3_tarik%d"), Sim.Rest));
	}
	if (Sim.Hanging > 0.35)
	{
		Shot(TEXT("r4_gantung"));
	}
	if (Sim.StoneTime > 1.75 && Sim.StoneTime < 2.3)
	{
		Shot(FString::Printf(TEXT("r5_batu%d"), Sim.StoneAt));
	}
	if (Sim.On >= 0 && Slabs[Sim.On].Kind == ESlab::Rolls)
	{
		Shot(TEXT("r6_batang"));
	}
	if (Sim.FrontX > Slabs[FLerengSim::GetLast()].To)
	{
		Shot(FString::Printf(TEXT("r7_ujung%d"), FMath::Clamp((Next - FLerengSim::GetLast()) / 3, 0, 3)));
	}
	if (Brother.GetOut() == EOut::Pit && Brother.GetOutTime() > 1.0)
	{
		Shot(TEXT("r8_terbenam"));
	}
	if (bLazy && Sim.Rest == 3 && Brother.GetOut() == EOut::None)
	{
		// Mencoba menyeberangi celah lebarnya sendirian: ancang-ancang dari jauh, lompat makin mepet ke bibirnya, juga sesudah kakinya lepas.
		const double Edge = Slabs[3].To, Off = -16.0 + 9.0 * (Sim.Falls % 8);
		SlopeRuns = Feet.X < Slabs[3].From + 40.0 ? true : bGround && Feet.X < Slabs[3].To - 60.0 ? SlopeRuns : bGround ? SlopeRuns : true;
		WalkDamar(FVector2D(ARdtLereng::At(FVector(SlopeRuns ? Slabs[4].GetMid() : Slabs[3].From + 20.0, Slabs[3].Y, 0.0))));
		Damar.bJump = SlopeRuns && Feet.X > Edge + Off && Feet.X < Edge + 90.0 && !bSlopeHopped;
		bSlopeHopped = SlopeRuns && Feet.X > Edge + Off;
	}
	if (bLazy && Total > 118.0)
	{
		Finish(!Sim.bDone && Sim.Rest < 4 && Sim.Falls > 5, FString::Printf(TEXT("Kirana diam: sampai bongkah %d, jatuh %d"), Sim.Rest, Sim.Falls));
	}
}
