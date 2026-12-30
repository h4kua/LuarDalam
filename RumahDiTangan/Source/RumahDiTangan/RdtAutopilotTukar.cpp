// Pemain otomatis untuk balai dan angkot. balai_iseng dan angkot_iseng menekan yang salah dulu, balai_sendiri dan angkot_sendiri: Damar tidak membantu.
#include "HouseStateSubsystem.h"
#include "RdtAngkot.h"
#include "RdtAutopilot.h"
#include "RdtBalai.h"
#include "RdtCharacters.h"
#include "RdtGameMode.h"
#include "RumahDiTangan.h"

void FRdtAutopilot::SolveHall(const AKiranaCharacter& Person)
{
	const UHouseStateSubsystem* House = Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const ADamarCharacter& Brother = *House->Damar;
	const FBalaiSim& Sim = House->Balai;
	const FVector Here = Brother.GetActorLocation() - UHouseStateSubsystem::BalaiOrigin - FVector(0.0, 0.0, 98.0);
	const bool bTap = FMath::Fmod(Total, 0.5) < FApp::GetDeltaTime(), bLazy = Scenario == TEXT("balai_sendiri"), bPranks = Scenario == TEXT("balai_iseng");
	const auto Head = [this](const FVector& Goal) { return WalkDamar(FVector2D(ARdtBalai::At(Goal))); };
	if (FMath::Fmod(Total, 1.0) < FApp::GetDeltaTime())
	{
		UE_LOG(LogRdt, Verbose, TEXT("RDT_LACAK|%.0f balai %d bayangan %.0f besar %.2f tiang %.2f %.2f %.2f pegang %d oleng %.2f lengan %.2f sisa %d Damar %s"), Total, Sim.Round, Sim.Shadow, Sim.Size, Sim.Lift[0], Sim.Lift[1], Sim.Lift[2], House->BalaiNow.Pole, Sim.Sway, Sim.Arm, Sim.GetLeft(), *Here.ToCompactString());
	}
	if (!House->bSeated)
	{
		Shot(TEXT("f0_halaman"));
		Damar.bInteract = Head(ARdtBalai::Table * FVector(1.0, 1.0, 0.0) + FVector(130.0, 60.0, 0.0)) && bTap;
		return;
	}
	const FBalaiInput Wish = Sim.GetWish();
	Kirana.Move = bPranks && FMath::Fmod(Total, 16.0) < 3.0 ? FVector2D(FMath::Sin(Total * 3.0), 1.0) : Wish.Shadow;
	if (bLazy)
	{
		if (Total > 80.0)
		{
			Finish(Sim.Round == 0 && Sim.GetLeft() > 0, FString::Printf(TEXT("Damar diam: rombongan %d, sisa %d"), Sim.Round, Sim.GetLeft()));
		}
		return;
	}
	// Sekali memutuskan pindah tiang, ia jalan sampai ke sana dulu. Terpal yang ditinggal sudah turun sedikit sejak langkah pertama.
	if (Sim.Holding == HallPole || HallPole < 0 || Sim.bSpent)
	{
		HallPole = Wish.Pole;
	}
	const int32 Pole = HallPole;
	const double Across = FRotationMatrix(Brother.GetControlRotation()).GetScaledAxis(EAxis::Y).X > 0.0 ? -1.0 : 1.0;
	Damar.Tilt.X = bPranks && FMath::Fmod(Total, 11.0) < 4.0 ? 0.0 : Wish.Steady * Across;
	if (Pole >= 0 && House->BalaiNow.Pole != Pole)
	{
		const FVector Goal = ARdtBalai::GetPoleStand(Pole);
		Damar.bInteract = (Head(Goal) || FVector::Dist2D(Here, Goal) < 60.0) && bTap;
	}
	Shot(FString::Printf(TEXT("f1_rombongan%d"), Sim.Round));
	if (Sim.GetInside() > 0)
	{
		Shot(FString::Printf(TEXT("f2_lewat%d"), Sim.Round));
	}
	if (Sim.Cat > 1.8)
	{
		Shot(TEXT("f3_kucing"));
	}
	if (Sim.GetLeft() == 1 && Sim.GetInside() > 0)
	{
		Shot(FString::Printf(TEXT("f4_akhir%d"), Sim.Round));
	}
}

void FRdtAutopilot::SolveRide(const AKiranaCharacter& Person)
{
	const UHouseStateSubsystem* House = Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const ADamarCharacter& Brother = *House->Damar;
	const FAngkotSim& Sim = House->Angkot;
	const FVector Here = Brother.GetActorLocation() - UHouseStateSubsystem::InteriorOrigin;
	const bool bTap = FMath::Fmod(Total, 0.5) < FApp::GetDeltaTime(), bLazy = Scenario == TEXT("angkot_sendiri"), bPranks = Scenario == TEXT("angkot_iseng") && FMath::Fmod(Total, 24.0) < 6.0;
	if (FMath::Fmod(Total, 1.0) < FApp::GetDeltaTime())
	{
		UE_LOG(LogRdt, Verbose, TEXT("RDT_LACAK|%.0f angkot %d S %.0f V %.0f kendor %.2f %.2f %.2f tali %d tarik %d Damar %.2f sorot %.2f halangan %d lihat %d merebah %.2f condong %.2f ganjal %d sisi %d mundur %.0f jatuh %d Kirana %s"), Total, int32(Sim.Stage), Sim.S, Sim.V,
			Sim.Slack[0], Sim.Slack[1], Sim.Slack[2], House->AngkotNow.Rope, House->AngkotNow.bPull, House->AngkotNow.Damar, House->AngkotNow.Aim, Sim.Snag, Sim.bSeen, Sim.Duck, Sim.Lean, Sim.Bitten, Sim.Side, Sim.Slide, Sim.Falls, *Person.RideSpot.ToCompactString());
	}
	const FAngkotInput Wish = Sim.GetWish();
	const auto Head = [this, &Here](double Side) { WalkDamar(FVector2D(UHouseStateSubsystem::InteriorOrigin) + FVector2D(-240.0 * Side, 60.0)); };
	switch (Sim.Stage)
	{
	case EAngkotStage::Ropes:
	{
		// Yang sedang ditarik diselesaikan dulu, kecuali tali lain sudah hampir lepas.
		const int32 On = House->AngkotNow.Rope;
		const bool bStay = House->AngkotNow.bPull && On >= 0 && Sim.bLoose[On] && (Wish.Rope < 0 || Sim.Slack[Wish.Rope] < 0.8);
		const int32 Rope = bStay ? On : Wish.Rope;
		if (Rope >= 0 && Rope != On)
		{
			Kirana.Move = Rope == 0 ? FVector2D(-1.0, 0.0) : Rope == 2 ? FVector2D(1.0, 0.0) : FVector2D(0.0, -1.0);
		}
		Kirana.bInteract = Rope >= 0 && Rope == On && !House->AngkotNow.bPull && bTap && !bPranks;
		if (!bLazy)
		{
			Head(bPranks ? -Wish.Damar : Wish.Damar);
			Damar.bInteract = FMath::Fmod(Total, 5.0) < FApp::GetDeltaTime();
		}
		Shot(TEXT("g1_atap"));
		// Foto kedua, sesudah layar pindah tempatnya selesai.
		if (Game.GetStory() && Game.GetStory()->GetBeatTime() > 3.0)
		{
			Shot(TEXT("g1_atap_nanti"));
		}
		if (House->AngkotNow.bPull)
		{
			Shot(FString::Printf(TEXT("g2_tali%d"), On));
		}
		break;
	}
	case EAngkotStage::Fog:
		if (!bLazy)
		{
			Damar.Move = FVector2D(FMath::Clamp((Wish.Aim - House->AngkotNow.Aim) * 5.0, -1.0, 1.0), 0.0);
		}
		Kirana.Move = bPranks ? FVector2D(1.0, 0.0) : FVector2D(Wish.Lean, Wish.bDuck ? -1.0 : 0.0);
		Kirana.bInteract = Wish.bPull && !House->AngkotNow.bPull && bTap && !bPranks;
		if (House->AngkotNow.bPull)
		{
			Shot(TEXT("g3b_tali_kabut"));
		}
		Shot(TEXT("g3_kabut"));
		if (Sim.bSeen)
		{
			Shot(FString::Printf(TEXT("g4_lihat%d"), Sim.Snag));
		}
		if (Sim.Duck > 0.8 || FMath::Abs(Sim.Lean) > 0.8)
		{
			Shot(Sim.Duck > 0.8 ? TEXT("g5_merebah") : TEXT("g5_condong"));
		}
		break;
	default:
		Kirana.Move = Sim.Side != 0 ? FVector2D(bPranks ? -Sim.Side : Sim.Side, 0.0) : FVector2D::ZeroVector;
		Kirana.bInteract = Wish.Throw != 0 && bTap;
		if (!bLazy)
		{
			Head(Wish.Damar);
		}
		Shot(FString::Printf(TEXT("g6_tanjakan%d"), Sim.Bitten));
		if (Sim.Fly > 0.3)
		{
			Shot(TEXT("g7_lempar"));
		}
		break;
	}
	if (bLazy && Total > 90.0)
	{
		Finish(Sim.Stage != EAngkotStage::Done, FString::Printf(TEXT("Damar diam: tahap %d, jatuh %d"), int32(Sim.Stage), Sim.Falls));
	}
}
