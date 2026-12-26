// Bagian pemain otomatis untuk Kincir: Damar di lembah dan Kirana di loteng, berjalan bersamaan seperti dua orang.
#include "GameFramework/CharacterMovementComponent.h"
#include "HouseCarried.h"
#include "HouseStateSubsystem.h"
#include "RdtAutopilot.h"
#include "RdtCharacters.h"
#include "RdtGameMode.h"
#include "RdtMend.h"
#include "RdtValley.h"
#include "RumahDiTangan.h"
#include "WaterGate.h"
#include "EngineUtils.h"

namespace
{
	const FVector2D North(1870.0, -1730.0), South(1870.0, -2270.0);
}

bool FRdtAutopilot::AimDamar(const FVector& Spot)
{
	const ADamarCharacter* Brother = Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Damar.Get();
	const TPair<FVector, FVector> Aim = Brother->GetAim();
	const FRotator Want = (Spot - Aim.Key).Rotation(), Have = Aim.Value.Rotation();
	const FVector2D Off(FRotator::NormalizeAxis(Want.Yaw - Have.Yaw), FRotator::NormalizeAxis(Want.Pitch - Have.Pitch));
	const bool bClose = Off.Size() < 3.0;
	Damar.bPeek = true;
	auto Push = [this](double Value) { return FMath::Abs(Value) < 1.5 ? 0.0 : PressesKeys() ? FMath::Sign(Value) : FMath::Clamp(Value / 12.0, -1.0, 1.0); };
	Damar.Tilt = bClose ? FVector2D::ZeroVector : FVector2D(Push(Off.X), Push(Off.Y));
	if (bClose && !Brother->IsAiming() && FMath::Fmod(Total, 0.6) < 0.1)
	{
		// Bidikannya sudah turun: sentuh lagi sebentar.
		Damar.Tilt = FVector2D(Off.X < 0.0 ? -1.0 : 1.0, 0.0);
	}
	return bClose && Brother->IsAiming();
}

void FRdtAutopilot::AimLight(const FVector2D& Spot, double Height)
{
	const FMendSim& M = Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Mend;
	const FRotator Want = (FVector(Spot, Height) - RdtMend::Eye).Rotation();
	const FVector2D Off(FRotator::NormalizeAxis(Want.Yaw + 90.0 - M.View.X), FRotator::NormalizeAxis(Want.Pitch - M.View.Y));
	auto Push = [this](double Value) { return FMath::Abs(Value) < 0.6 ? 0.0 : PressesKeys() ? FMath::Sign(Value) : FMath::Clamp(Value / 6.0, -1.0, 1.0); };
	Kirana.Move = FVector2D(Push(Off.X), Push(Off.Y));
}

bool FRdtAutopilot::HopDamar(const FVector2D& Goal, double Edge)
{
	const ADamarCharacter* Brother = Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Damar.Get();
	const bool bThere = WalkDamar(Goal);
	const bool bGround = Brother->IsOnGround();
	Damar.bJump = !bThere && bGround && FVector2D::Distance(FVector2D(Brother->GetActorLocation()), Goal) < Edge && Brother->GetVelocity().Size2D() > 250.0;
	return bThere && bGround;
}

void FRdtAutopilot::BreakOut()
{
	UHouseStateSubsystem* House = Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	FMendSim& M = House->Mend;
	ADamarCharacter* Brother = House->Damar.Get();
	if (!M.bParked)
	{
		SolveMendDamar();
		StepTime = 0.0;
		return;
	}
	struct FTry
	{
		FVector2D From, To;
		/** Melompat sesudah sejauh ini dari garis tengah sungai. Negatif berarti hanya berjalan sambil melompat-lompat. */
		double Edge;
		bool bLog = false;
	};
	static const TArray<FTry> Tries = []
	{
		TArray<FTry> List;
		for (const double X : {1250.0, 1600.0, 2050.0, 2300.0})
		{
			for (const double Edge : {262.0, 245.0, 230.0, 215.0})
			{
				List.Add({FVector2D(X, -1640.0), FVector2D(X, -2500.0), Edge});
			}
		}
		for (const double To : {1330.0, 1500.0, 1700.0})
		{
			List.Add({FVector2D(1400.0, RdtMend::LogY), FVector2D(To, -2420.0), 10.0, true});
			List.Add({FVector2D(1400.0, RdtMend::LogY), FVector2D(To, -2420.0), -10.0, true});
		}
		for (const double X : {2540.0, 2580.0, 2610.0, 245.0, 275.0, 310.0})
		{
			List.Add({FVector2D(X, -1600.0), FVector2D(X, -2500.0), -1.0});
		}
		List.Add({FVector2D(860.0, RdtMend::LogY), FVector2D(1200.0, -2300.0), 40.0});
		return List;
	}();
	const FVector Here = Brother->GetActorLocation();
	const bool bOver = Here.Y < -2225.0 && Here.Z - 96.0 > RdtMend::Base - 45.0 && Brother->IsOnGround() && Brother->GetOut() == EOut::None;
	if (bOver)
	{
		UE_LOG(LogRdt, Display, TEXT("RDT_JATUH|terobos|lolos percobaan %d di %s"), Leg, *Here.ToCompactString());
		++Hunt;
	}
	if (Leg >= Tries.Num())
	{
		Finish(Hunt < 0, FString::Printf(TEXT("%d percobaan, lolos %d"), Tries.Num(), Hunt + 1));
		return;
	}
	const FTry& Try = Tries[Leg];
	if (!bAboard)
	{
		if (Brother->GetOut() != EOut::None)
		{
			return;
		}
		M.LogTime = 0.0;
		const double Ground = Try.bLog ? RdtMend::Water + 60.0 : FMath::Abs(Try.From.X - 860.0) < 1.0 ? RdtMend::Base + 200.0 : -60.0;
		Brother->SetActorLocation(FVector(Try.From, Ground + 100.0), false, nullptr, ETeleportType::TeleportPhysics);
		bAboard = true;
		ToyWait = 0.0;
		return;
	}
	ToyWait += Game.GetWorld()->GetDeltaSeconds();
	if (ToyWait > 1.0)
	{
		WalkDamar(Try.To);
		const double Across = RdtMend::LogY - Here.Y;
		Damar.bJump = Try.Edge == -1.0 ? FMath::Fmod(ToyWait, 0.7) < 0.1 : Across > (Try.Edge > 100.0 ? -Try.Edge : Try.Edge) && (Brother->IsOnGround() || Across > -Try.Edge) && Brother->GetVelocity().Z < 60.0;
	}
	if (bOver || (Brother->GetOut() != EOut::None && ToyWait > 1.0) || ToyWait > (Try.Edge == -1.0 ? 5.5 : 4.0))
	{
		bAboard = false;
		++Leg;
	}
}

void FRdtAutopilot::SolveMendDamar()
{
	UHouseStateSubsystem* House = Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FMendSim& M = House->Mend;
	const ADamarCharacter* Brother = House->Damar.Get();
	const FVector Here = Brother->GetActorLocation();
	const double Feet = Here.Z - 96.0;
	const bool bTap = FMath::Fmod(Total, 0.5) < 0.1;
	const EMendAct Act = Game.FindMendAct(true);
	auto NextLeg = [this]() { ++BrotherLeg; };

	if (!M.bParked)
	{
		BrotherLeg = 0;
		if (!M.IsComplete())
		{
			if (WalkDamar(FVector2D(1000.0, -560.0)) || Act == EMendAct::Park)
			{
				Damar.Move = FVector2D::ZeroVector;
				Damar.bInteract = bTap && Act == EMendAct::Park && House->House->Tilted->GetComponentLocation().Z > 150.0;
			}
			return;
		}
		if (Act == EMendAct::Install)
		{
			Damar.bInteract = bTap;
		}
		else
		{
			const AWaterGate* Gate = *TActorIterator<AWaterGate>(Game.GetWorld());
			WalkDamar(FVector2D(Gate->GetWheelLocation()) - FVector2D(110.0, 60.0));
		}
		return;
	}
	if (!M.bSling)
	{
		Damar.bInteract = bTap && Act == EMendAct::TakeSling;
		WalkDamar(FVector2D(1390.0, -380.0));
		return;
	}
	if (M.VaneTime < 0.0)
	{
		if (!House->bAttic || Game.GetStory()->GetLine())
		{
			return;
		}
		if (WalkDamar(FVector2D(1180.0, -420.0)))
		{
			const bool bReady = AimDamar(ARdtValley::GetVane(*House));
			Damar.bInteract = bReady && bTap;
			if (bReady)
			{
				Shot(TEXT("b_bidik_ayam"));
			}
		}
		return;
	}
	if (!(M.Blades & 1))
	{
		if (M.HasBladeLanded())
		{
			WalkDamar(FVector2D(RdtMend::BladeSpots[0]));
			return;
		}
		// Sengaja menembak sekali selagi gagaknya masih menjaga, seperti pemain yang baru pertama kali.
		if (WalkDamarPath({FVector2D(1355.0, -640.0), FVector2D(1345.0, -900.0), FVector2D(1345.0, -1540.0), FVector2D(1640.0, -1640.0)}) && Scenario != TEXT("kincir_sinar"))
		{
			const bool bReady = AimDamar(RdtMend::BladeSpots[0] + FVector(0.0, 0.0, 6.0));
			Damar.bInteract = bReady && bTap && (!M.IsGuarding() || M.CatchTime > 9.0);
			if (M.CatchTime < 0.4)
			{
				Shot(TEXT("c_gagak_tangkap"));
			}
			if (bReady && !M.IsGuarding())
			{
				Shot(TEXT("e_bidik_tali"));
				BrotherLeg = 10;
			}
		}
		if (BrotherLeg == 10)
		{
			Damar.bInteract = AimDamar(RdtMend::BladeSpots[0] + FVector(0.0, 0.0, 6.0)) && bTap && !M.IsGuarding();
		}
		return;
	}
	if (!(M.Blades & 2))
	{
		if (Brother->IsHanging())
		{
			Damar.Move = FVector2D(0.0, 1.0);
			Shot(TEXT("h_panjat"));
			return;
		}
		if (Feet > RdtMend::Base + 380.0)
		{
			// Di atas tebing: melompati dua celah ke barat.
			if (Here.X > 1590.0)
			{
				HopDamar(FVector2D(1450.0, -2900.0), 215.0);
			}
			else if (Here.X > 1385.0)
			{
				HopDamar(FVector2D(1200.0, -2900.0), 215.0);
			}
			else
			{
				WalkDamar(FVector2D(RdtMend::BladeSpots[1]));
			}
			Shot(TEXT("i_atas_tebing"));
			return;
		}
		if (Here.Y > -2230.0)
		{
			const auto& B = RdtMend::BudSpots;
			const bool bAll = M.Buds[0].bOpen && M.Buds[1].bOpen && M.Buds[2].bOpen && FMath::Min3(M.Buds[0].Left, M.Buds[1].Left, M.Buds[2].Left) > 3.2;
			if (Here.Y > -1790.0)
			{
				if (WalkDamar(North) && bAll && Brother->IsOnGround())
				{
					BrotherLeg = 20;
				}
				if (BrotherLeg == 20)
				{
					HopDamar(B[0], 128.0);
				}
			}
			else
			{
				Shot(TEXT("g_teratai"));
				BrotherLeg = 0;
				HopDamar(Here.Y > -1935.0 ? B[1] : Here.Y > -2070.0 ? B[2] : South, Here.Y > -2070.0 ? 118.0 : 170.0);
			}
			return;
		}
		if (FVector2D::Distance(FVector2D(Here), FVector2D(RdtMend::Mushroom)) > 100.0 && Brother->IsOnGround())
		{
			HopDamar(FVector2D(RdtMend::Mushroom), 165.0);
			return;
		}
		WalkDamar(FVector2D(1700.0, -2770.0));
		return;
	}
	if (!(M.Blades & 4))
	{
		// Sengaja jatuh dari tebing ke sungai, sekali saja.
		if (Scenario == TEXT("kincir_tergelincir") && Game.GetRiverCount() == 0 && Here.X < 1385.0)
		{
			WalkDamar(FVector2D(1130.0, -2050.0));
			return;
		}
		// Terpeleset dari tebing atau tali luncur, lalu terdampar di tepi selatan: naik lagi lewat jamur dan tebing.
		if (Brother->IsHanging() && Here.X > 1500.0 && Here.Y < -2700.0)
		{
			Damar.Move = FVector2D(0.0, 1.0);
			return;
		}
		if (Feet > RdtMend::Base + 380.0 && Here.X > 1385.0)
		{
			HopDamar(FVector2D(Here.X > 1590.0 ? 1450.0 : 1200.0, -2900.0), 215.0);
			return;
		}
		if (!Brother->IsHanging() && Here.Y < -2200.0 && Feet < RdtMend::Base + 380.0)
		{
			if (Here.X < 1500.0 && Here.Y < -2520.0)
			{
				WalkDamar(FVector2D(1560.0, -2420.0));
			}
			else if (FVector2D::Distance(FVector2D(Here), FVector2D(RdtMend::Mushroom)) > 100.0 && Brother->IsOnGround())
			{
				HopDamar(FVector2D(RdtMend::Mushroom), 165.0);
			}
			else
			{
				WalkDamar(FVector2D(1700.0, -2770.0));
			}
			return;
		}
		if (Feet > RdtMend::Base + 380.0)
		{
			Damar.bInteract = Act == EMendAct::Zip && bTap;
			WalkDamar(FVector2D(1150.0, -2880.0));
			return;
		}
		if (Brother->IsHanging())
		{
			BrotherLeg = 0;
			Shot(TEXT("j_luncur"));
			return;
		}
		const double LogX = M.GetLogX();
		const double FromLog = FMath::Abs(Here.Y - RdtMend::LogY);
		if (Here.X < 850.0 && FromLog < 130.0)
		{
			WalkDamar(FVector2D(RdtMend::BladeSpots[2]));
			Damar.bJump = Brother->IsOnGround();
			return;
		}
		if (FromLog < 90.0)
		{
			// Di atas batang: diam di tengah, lalu melompat begitu dekat pulau. Yang mendarat di pinggir melompat ke tengah.
			Damar.bJump = Brother->IsOnGround() && FromLog > 45.0;
			Shot(TEXT("k_batang"));
			if (LogX < 960.0)
			{
				WalkDamar(FVector2D(800.0, RdtMend::LogY));
				Damar.bJump = Brother->IsOnGround();
			}
			else
			{
				WalkDamar(FVector2D(LogX - 40.0, RdtMend::LogY));
			}
			return;
		}
		if (SeenRiver != Game.GetRiverCount())
		{
			// Tercebur: mundur dulu untuk ancang-ancang, seperti pemain sungguhan.
			SeenRiver = Game.GetRiverCount();
			BrotherLeg = 1;
		}
		if (BrotherLeg == 30 || (WalkDamarPath({FVector2D(900.0, -1420.0), FVector2D(1400.0, -1560.0), FVector2D(1400.0, -1735.0)}) && LogX > 1395.0 && Brother->IsOnGround()))
		{
			BrotherLeg = 30;
			HopDamar(FVector2D(LogX, RdtMend::LogY), 262.0);
		}
		return;
	}
	if (Here.X < 850.0 && FMath::Abs(Here.Y - RdtMend::LogY) < 130.0)
	{
		// Pulang dari pulau: batangnya lagi, lalu tepi utara.
		if (M.GetLogX() < 960.0)
		{
			HopDamar(FVector2D(M.GetLogX(), RdtMend::LogY), Feet > RdtMend::Base + 90.0 ? 400.0 : 190.0);
		}
		BrotherLeg = 0;
		return;
	}
	if (Feet < RdtMend::Water + 60.0 && FMath::Abs(Here.Y - RdtMend::LogY) < 90.0)
	{
		if (M.GetLogX() > 1380.0)
		{
			HopDamar(FVector2D(1400.0, -1735.0), 300.0);
		}
		else
		{
			WalkDamar(FVector2D(M.GetLogX(), RdtMend::LogY));
		}
		return;
	}
	if (WalkDamarPath({FVector2D(1345.0, -1540.0), FVector2D(1345.0, -900.0), FVector2D(1345.0, -640.0), FVector2D(1150.0, -560.0)}))
	{
		Damar.bInteract = Act == EMendAct::PickUp && bTap;
	}
}

void FRdtAutopilot::SolveMendKirana(const AKiranaCharacter& Person)
{
	UHouseStateSubsystem* House = Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FMendSim& M = House->Mend;
	const FVector Feet = House->GetKiranaFeet();
	const bool bTap = FMath::Fmod(Total, 0.5) < 0.1;
	const EMendAct Act = Game.FindMendAct(false);
	if (!M.bParked)
	{
		Kirana.bGrip = !M.IsComplete();
		return;
	}
	if (!House->bAttic)
	{
		if (!M.IsComplete())
		{
			Kirana.bInteract = Act == EMendAct::ClimbUp && bTap;
			WalkTo(Person, Feet, FVector2D(RdtMend::Ladder));
			Leg = 0;
		}
		return;
	}
	if (!M.bHasLens)
	{
		Shot(TEXT("a_loteng"));
		if (WalkTo(Person, Feet, FVector2D(-20.0, 250.0)) && M.HasChestLanded())
		{
			Shot(TEXT("b2_peti"));
			Kirana.bInteract = Act == EMendAct::OpenChest && bTap;
		}
		return;
	}
	// Pasak pertama di bak cuci, lalu tumpukan kardus, lalu titian papan.
	const bool bNeedsLight = M.Blades != FMendSim::All;
	// Pemeriksaan gambar: Damar berdiri di sungai dan menoleh ke jendela bulat, dengan cahaya di dekat dan di jauhnya.
	if (M.bScope && Scenario == TEXT("kincir_sinar"))
	{
		const FVector2D Aims[] = {{1500.0, -1500.0}, {1750.0, -1800.0}, {2100.0, -1450.0}};
		const int32 At = FMath::Min(int32(FMath::Fmod(Total, 9.0) / 3.0), 2);
		AimLight(Aims[At], RdtMend::Base);
		ADamarCharacter* Brother = Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Damar.Get();
		Brother->GetController()->SetControlRotation((RdtMend::Stump + FVector(0.0, 0.0, 30.0) - Brother->GetActorLocation()).Rotation() + FRotator(-6.0, 14.0, 0.0));
		if (FMath::Fmod(Total, 3.0) > 2.4)
		{
			Shot(FString::Printf(TEXT("sinar_%d"), At));
		}
		return;
	}
	if (M.bScope)
	{
		if (!bNeedsLight)
		{
			Kirana.bInteract = bTap;
			return;
		}
		if (!(M.Blades & 1))
		{
			// Menunggu Damar mengeluh dulu, lalu memancing gagak menjauh ke timur laut.
			if (M.CatchTime < 9.0 || M.RopeHits > 0 || M.RopeTime >= 0.0 || M.Crow != FMendSim::ECrow::Nest)
			{
				AimLight(M.Crow == FMendSim::ECrow::Chase ? FVector2D(2480.0, -1380.0) : FVector2D(2150.0, -1430.0), RdtMend::Base);
				Shot(TEXT("d_cahaya_gagak"));
			}
			return;
		}
		if (M.Blades & 2)
		{
			// Kuncup di pulau, begitu Damar sudah di atas batang.
			AimLight(FVector2D(RdtMend::Cradle), RdtMend::Cradle.Z);
			Shot(TEXT("f2_cahaya_pulau"));
			return;
		}
		// Teratai yang paling cepat menutup diterangi lebih dulu.
		int32 Worst = 0;
		double Least = 1.0e6;
		for (int32 Index = 0; Index < RdtMend::Buds; ++Index)
		{
			const double Left = M.Buds[Index].bOpen ? M.Buds[Index].Left : -1.0;
			if (Left < Least)
			{
				Least = Left;
				Worst = Index;
			}
		}
		AimLight(RdtMend::BudSpots[Worst], RdtMend::Water);
		Shot(TEXT("f_cahaya_teratai"));
		return;
	}
	if (bNeedsLight)
	{
		if (Feet.X > 845.0 || WalkPath(Person, Feet, {FVector2D(500.0, 130.0), FVector2D(850.0, 130.0), FVector2D(850.0, 0.0)}))
		{
			Kirana.bInteract = Act == EMendAct::Scope && bTap;
			WalkTo(Person, Feet, FVector2D(900.0, 0.0));
			Kirana.bJump = Act != EMendAct::Scope && Person.IsOnGround();
			Leg = 0;
		}
		return;
	}
	if (!(M.Pegs & 1))
	{
		const FVector Path[] = {FVector(855.0, 0.0, 0.0), FVector(855.0, -250.0, 0.0), FVector(610.0, -330.0, 0.0), FVector(608.0, -436.0, 45.0), FVector(710.0, -446.0, 90.0), FVector(818.0, -450.0, 135.0)};
		ClimbPath(Person, Feet, Path);
		return;
	}
	if (!(M.Pegs & 4))
	{
		const FVector Path[] = {FVector(720.0, -300.0, 0.0), FVector(120.0, -300.0, 0.0), FVector(-20.0, -330.0, 0.0), FVector(-20.0, -425.0, 38.0)};
		PegLeg == 2 ? ClimbPath(Person, Feet, Path) : (void)(PegLeg = 2, Leg = 0);
		return;
	}
	if (!(M.Pegs & 2))
	{
		// Jatuh ke sisi seberang tumpukan kardus: memutar lewat sana, bukan menembusnya.
		if (Leg == 0)
		{
			bFarSide = Feet.Y > 20.0;
		}
		const FVector Path[] = {bFarSide ? FVector(FMath::Clamp(Feet.X, 240.0, 520.0), 135.0, 0.0) : FVector(375.0, -250.0, 0.0), bFarSide ? FVector(250.0, 95.0, 0.0) : FVector(372.0, -80.0, 0.0), FVector(350.0, 34.0, 45.0), FVector(474.0, 6.0, 90.0), FVector(606.0, 0.0, 135.0), FVector(735.0, -50.0, 180.0),
			FVector(640.0, -75.0, 180.0), FVector(450.0, -75.0, 180.0), FVector(300.0, -75.0, 180.0), FVector(98.0, -75.0, 180.0), FVector(-40.0, -75.0, 180.0), FVector(-178.0, -75.0, 180.0), FVector(-330.0, -75.0, 180.0)};
		PegLeg == 3 ? ClimbPath(Person, Feet, Path) : (void)(PegLeg = 3, Leg = 0);
		if (Leg >= 8)
		{
			Shot(TEXT("l_titian"));
		}
	}
}

void FRdtAutopilot::ClimbPath(const AKiranaCharacter& Person, const FVector& Feet, TConstArrayView<FVector> Path)
{
	if (Leg >= Path.Num())
	{
		return;
	}
	const FVector Goal = Path[Leg];
	// Jatuh dari jalur panjat: mulai lagi dari bawah.
	if (Leg > 0 && Path[Leg - 1].Z > 30.0 && Feet.Z < Path[Leg - 1].Z - 40.0 && Person.IsOnGround())
	{
		Leg = 0;
		return;
	}
	const double Far = FVector::Dist2D(Goal, Feet);
	const bool bArrived = Far < 27.0;
	if (!bArrived)
	{
		WalkTo(Person, Feet, FVector2D(Goal));
	}
	const bool bGap = Leg > 0 && Path[Leg - 1].Z > 170.0 && Goal.Z > 170.0 && Goal.X < 90.0 && Goal.X > -200.0;
	if (Person.IsOnGround() && (Goal.Z > Feet.Z + 15.0 ? Far < 118.0 : bGap && Far > 40.0 && Far < 128.0))
	{
		Kirana.bJump = !PressesKeys() || FMath::Fmod(Total, 0.24) < 0.1;
	}
	if (bArrived && Person.IsOnGround() && Feet.Z > Goal.Z - 14.0)
	{
		++Leg;
	}
}

void FRdtAutopilot::SolveMend(const AKiranaCharacter& Person)
{
	const UHouseStateSubsystem* House = Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	SolveMendDamar();
	SolveMendKirana(Person);
	if (PlaysRandom() && !House->bAttic)
	{
		// Sesudah menekan sembarangan ia bisa berada di balik perabot mana pun.
		WalkRound(1, Kirana, Person.GetVelocity().Size2D());
	}
	if (FMath::Fmod(Total, 2.0) < 0.017)
	{
		const FMendSim& M = House->Mend;
		UE_LOG(LogRdt, Verbose, TEXT("RDT_LACAK|%.0f bilah %d pasak %d jalur %d/%d kaki %s Damar %s gagak %d %s kuncup %d%d%d pulau %d batang %.0f sungai %d cahaya %s arah %s"), Total, M.Blades, M.Pegs, Leg, BrotherLeg,
			*House->GetKiranaFeet().ToCompactString(), *House->Damar->GetActorLocation().ToCompactString(), int32(M.Crow), *M.CrowPos.ToCompactString(), M.Buds[0].bOpen, M.Buds[1].bOpen, M.Buds[2].bOpen, M.Cradle.bOpen, M.GetLogX(), Game.GetRiverCount(), M.Light.IsSet() ? *M.Light->ToCompactString() : TEXT("-"), *M.View.ToString());
	}
}
