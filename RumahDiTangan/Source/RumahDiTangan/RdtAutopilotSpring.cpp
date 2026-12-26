// Bagian pemain otomatis untuk Mata Air Kakek: Damar melompat di batu, Kirana menggeser rumahnya dengan berat badan.
#include "HouseCarried.h"
#include "HouseStateSubsystem.h"
#include "RdtAutopilot.h"
#include "RdtCharacters.h"
#include "RdtGameMode.h"
#include "RdtSpring.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/GameInstance.h"
#include "GameFramework/PlayerController.h"
#include "RumahDiTangan.h"

bool FRdtAutopilot::Rocks(const FSpringSim& Sim) const
{
	return Scenario == TEXT("sumber_goyang") && Sim.bAfloat && Sim.NextBeam() < 0;
}

void FRdtAutopilot::Roam(float DeltaTime)
{
	const UHouseStateSubsystem* House = Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const double Before = FMath::Max(0.0, RoamTime);
	RoamTime = Before + DeltaTime;
	const FVector Here = House->Damar->GetActorLocation(), Hers = House->Kirana->GetActorLocation() - UHouseStateSubsystem::InteriorOrigin;
	if (FMath::FloorToInt32(Before * 4.0) != FMath::FloorToInt32(RoamTime * 4.0))
	{
		UE_LOG(LogRdt, Display, TEXT("RDT_NGELUYUR|%.2f|babak %d adegan %d|Damar %s laju %s|Kirana %s|kamera %s"), RoamTime, int32(House->Beat), House->bScene, *Here.ToCompactString(), *House->Damar->GetVelocity().ToCompactString(), *Hers.ToCompactString(),
			*Game.GetGameInstance()->GetFirstLocalPlayerController(Game.GetWorld())->PlayerCameraManager->GetCameraLocation().ToCompactString());
	}
	// Halaman dibatasi pagar, dan bagian ini tidak punya jalan keluar.
	// Kirana boleh jatuh ke lubang dapur: di bawahnya ada gudang, dan ia naik lagi sendiri.
	const bool bOut = Here.X < -930.0 || Here.X > 2430.0 || FMath::Abs(Here.Y) > 790.0 || Here.Z < 60.0 || Here.Z > 700.0 || FMath::Abs(Hers.X) > 640.0 || FMath::Abs(Hers.Y) > 290.0 || Hers.Z < -260.0 || Hers.Z > 520.0;
	if (bOut && ++Strays < 6)
	{
		UE_LOG(LogRdt, Display, TEXT("RDT_JATUH|%s|KELUAR MAP detik %.2f: Damar %s, Kirana %s"), *Scenario, RoamTime, *Here.ToCompactString(), *Hers.ToCompactString());
	}
	// Arahnya berganti tiap sebentar, dan lompatnya ditekan terus seperti pemain yang panik.
	const double Way = 2.4 * FMath::FloorToDouble(RoamTime / 1.3), Other = 1.7 * FMath::FloorToDouble(RoamTime / 0.9);
	Damar.Move = FVector2D(FMath::Cos(Way), FMath::Sin(Way));
	Damar.bJump = FMath::Fmod(RoamTime, 0.6) < 0.1;
	Damar.bInteract = FMath::Fmod(RoamTime, 1.7) < 0.1;
	Kirana.Move = FVector2D(FMath::Cos(Other), FMath::Sin(Other));
	Kirana.bJump = FMath::Fmod(RoamTime, 0.8) < 0.1;
	if (RoamTime > 45.0)
	{
		Finish(Strays == 0, FString::Printf(TEXT("ngeluyur 45 detik sesudah sumur, %d kali di luar batas, akhir %s"), Strays, *Here.ToCompactString()));
	}
}

void FRdtAutopilot::SolveSpring(const AKiranaCharacter& Person)
{
	const UHouseStateSubsystem* House = Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FSpringSim& Sim = House->Spring;
	const FVector Local = Person.GetActorLocation() - UHouseStateSubsystem::InteriorOrigin;
	const bool bTap = FMath::Fmod(Total, 0.5) < 0.1;
	if (FMath::Fmod(Total, 2.0) < FApp::GetDeltaTime())
	{
		UE_LOG(LogRdt, Verbose, TEXT("RDT_LACAK|%.0f gua X %.0f V %.0f berat %.2f takut %.2f akar %d kencang %.2f roda %.2f air %.0f rakit %.0f balok %d Kirana %s Damar %s"), Total, Sim.X, Sim.V, Sim.Lean, Sim.Fear, Sim.Tears, Sim.Tension, Sim.GateTurn, Sim.Level, Sim.RaftX,
			Sim.NextBeam(), *Local.ToCompactString(), *(House->Damar->GetActorLocation() - UHouseStateSubsystem::SpringOrigin).ToCompactString());
	}
	SolveSpringDamar();
	if (!Sim.bInside)
	{
		if (!House->bLightsOn)
		{
			Kirana.bInteract = WalkPath(Person, Local, {FVector2D(420.0, -60.0), FVector2D(545.0, -120.0)}) && bTap;
		}
		return;
	}
	// Ke mana rumahnya sebaiknya bergerak, lalu di mana Kirana harus berdiri supaya rumahnya ke sana.
	const double Brother = House->Damar->GetActorLocation().X - UHouseStateSubsystem::SpringOrigin.X;
	double Weight = 0.0;
	auto Steer = [&Sim](double Goal) { return FMath::Clamp((Goal - Sim.X - 0.75 * Sim.V) / 90.0, -1.0, 1.0); };
	if (Sim.bAfloat)
	{
		Weight = Sim.GetWay();
	}
	else if (!Sim.bPinned)
	{
		Weight = Brother < 1420.0 ? Steer(FMath::Min(RdtSpring::Floor[FMath::Min(CaveSpot + 1, 4)].At.X, 1230.0)) : 1.0;
	}
	else if (Sim.Tears < FSpringSim::RootHits)
	{
		// Mundur, menunggu akarnya kencang, lalu menabrak.
		if (Sim.RamAge < 0.4 || Sim.X < 1700.0)
		{
			bCharging = Sim.X < 1700.0;
		}
		bCharging |= Sim.X < 1990.0 && Sim.Tension > 0.75;
		Weight = bCharging ? 1.0 : Steer(1940.0);
	}
	else
	{
		Weight = !Sim.bChained ? 1.0 : Sim.bGateOpen ? 0.0 : Steer(2530.0) - 0.6;
	}
	Weight = FMath::Clamp(Weight, -1.0, 1.0);
	if (Rocks(Sim))
	{
		Weight = FMath::Sin(Total * 2.6) > 0.0 ? 1.0 : -1.0;
	}
	WalkTo(Person, Local, FVector2D(FSpringSim::Middle + FMath::Sign(Weight) * (FMath::Abs(Weight) > 0.06 ? 26.0 + 112.0 * FMath::Abs(Weight) : 0.0), -8.0));
	Kirana.bInteract = Sim.Fear > 0.4 && bTap;
}

void FRdtAutopilot::SolveSpringDamar()
{
	using namespace RdtSpring;
	const UHouseStateSubsystem* House = Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FSpringSim& Sim = House->Spring;
	const ADamarCharacter* Brother = House->Damar.Get();
	const FVector Sole = Brother->GetActorLocation() - FVector(0.0, 0.0, 96.0) - UHouseStateSubsystem::SpringOrigin;
	const FVector2D Origin(UHouseStateSubsystem::SpringOrigin);
	const bool bQuick = FMath::Fmod(Total, 0.2) < 0.08, bGround = Brother->IsOnGround();
	if (Sim.bInside && !Sim.bAfloat && FMath::Fmod(Total, 0.1) < FApp::GetDeltaTime())
	{
		UE_LOG(LogRdt, Verbose, TEXT("RDT_KAKI|%.1f|%d|%s|laju %s|%s"), Total, CaveSpot, *Sole.ToCompactString(), *Brother->GetVelocity().ToCompactString(), bGround ? TEXT("menapak") : TEXT("di udara"));
	}
	if (!Sim.bInside)
	{
		Damar.bInteract = WalkDamarPath({FVector2D(1900.0, 0.0), FVector2D(0.0, -40.0), FVector2D(-520.0, -110.0), FVector2D(-620.0, -190.0)}) && FMath::Fmod(Total, 0.5) < 0.1;
		if (Sim.bOpen)
		{
			Shot(TEXT("g0_pintu_tanah"));
		}
		CaveSpot = 0;
		return;
	}
	if (Sim.SwarmAge < 1.8)
	{
		CaveSpot = 0;
		Shot(TEXT("g2b_digotong"));
		return;
	}
	if (Sim.bAfloat)
	{
		const double Weight = Sim.GetWay();
		const FVector Deck = ARdtSpring::Find(Game.GetWorld())->GetDeck();
		if (Rocks(Sim))
		{
			// Mondar-mandir seperti pemain yang kegirangan melihat langit.
			WalkDamar(FVector2D(Deck.X + (FMath::Sin(Total * 2.6) > 0.0 ? 58.0 : -58.0), Deck.Y + 28.0));
			return;
		}
		WalkDamar(FVector2D(Deck.X + 58.0 * Weight, Deck.Y + 28.0));
		Shot(FString::Printf(TEXT("g9_sumur%d"), FMath::FloorToInt32(Sim.Level / 170.0)));
		return;
	}
	// Tempat berpijak yang terakhir diinjak.
	for (int32 Index = CaveSpot; Index < Footholds; ++Index)
	{
		const FFoothold& One = Floor[Index];
		if (bGround && FMath::Abs(Sole.X - One.At.X) < One.Half.X + 18.0 && FMath::Abs(Sole.Z - One.Top) < 26.0)
		{
			CaveSpot = Index;
		}
	}
	// Berlari ke pijakan berikutnya dan melompat tepat di tepi pijakan ini.
	auto Jump = [&](const FVector2D& Goal, double Edge)
	{
		WalkDamar(Origin + Goal);
		Damar.bJump = bGround && FMath::Abs(Goal.X - Sole.X) < FMath::Abs(Goal.X - Edge) + 14.0 && FMath::Abs(Goal.X - Sole.X) > 60.0;
	};
	if (Sim.bGateOpen)
	{
		Shot(TEXT("g8_banjir"));
		Jump(FVector2D(RaftFrom, RaftY), Floor[9].At.X - Floor[9].Half.X);
		return;
	}
	switch (CaveSpot)
	{
	case 0:
	case 1:
	case 2:
	case 3:
	{
		const FFoothold& Here = Floor[CaveSpot];
		const FFoothold& Next = Floor[CaveSpot + 1];
		const bool bLit = CaveSpot == 0 ? Sim.X > Next.At.X - 120.0 : FMath::Abs(Sim.X - Next.At.X) < 230.0 && Sim.X > Next.At.X - 130.0;
		const FVector2D Goal(FMath::Min(Next.At.X, Next.At.X - Next.Half.X + 62.0), Next.At.Y);
		if (!bGround || bLit)
		{
			Jump(Goal, Here.At.X + Here.Half.X);
			Shot(FString::Printf(TEXT("g1_batu%d"), CaveSpot));
		}
		else
		{
			// Mengambil ancang-ancang di sisi kiri pijakannya selama menunggu cahaya.
			WalkDamar(Origin + FVector2D(CaveSpot == 0 ? 20.0 : Here.At.X - 34.0, FMath::Lerp(Here.At.Y, Next.At.Y, 0.3)));
		}
		return;
	}
	case 4:
		WalkDamar(Origin + FVector2D(Sole.X > 1430.0 && Sim.GetLifted() > 0.9 ? 1690.0 : Lift.X, Sim.GetLifted() > 0.9 ? 40.0 : Lift.Y));
		Shot(Sim.GetLifted() > 0.5 ? TEXT("g3b_naik") : TEXT("g3_papan"));
		return;
	case 5:
		if (!Sim.bPinned)
		{
			Damar.bInteract = WalkDamar(Origin + FVector2D(Pin.X, Pin.Y + 62.0)) && FMath::Fmod(Total, 0.5) < 0.1;
			return;
		}
		Shot(TEXT("g4_tuas"));
		WalkDamar(Origin + FVector2D(2385.0, 90.0));
		return;
	case 6:
	case 7:
		WalkDamar(Origin + FVector2D(2385.0, 90.0));
		return;
	case 8:
		if (Sim.Tears < FSpringSim::RootHits)
		{
			if (Sim.PullAge < 0.7 || WalkDamar(Origin + FVector2D(RootEnd.X - 12.0, RootEnd.Y + 62.0)))
			{
				Damar.Move = FVector2D::ZeroVector;
				Damar.bInteract = bQuick;
				Shot(FString::Printf(TEXT("g5_akar%d"), Sim.Tears));
			}
			return;
		}
		// Rakitnya jadi pijakan di tengah. Dari sana melompat sekali lagi ke teras seberang.
		if (Sole.X < 2560.0)
		{
			Jump(FVector2D(RaftFrom - 20.0, RaftY), Floor[8].At.X + Floor[8].Half.X);
		}
		else
		{
			Jump(FVector2D(Floor[9].At.X - 40.0, Floor[9].At.Y), RaftFrom + RaftHalf);
		}
		Shot(TEXT("g6_rakit"));
		return;
	case 9:
		if (Sim.bChained && (Sim.TurnAge < 0.7 || WalkDamar(Origin + FVector2D(Wheel.X, Wheel.Y + 58.0))))
		{
			Damar.Move = FVector2D::ZeroVector;
			Damar.bInteract = bQuick;
			Shot(FString::Printf(TEXT("g7_roda%d"), FMath::FloorToInt32(Sim.GateTurn * 3.0)));
		}
		return;
	default:
		return;
	}
}
