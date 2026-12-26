// Bagian pemain otomatis untuk Titipan Tetangga: Kirana mengambil dan melepas barangnya, Damar berkeliling kampung, lalu mereka menyeberangi sawah.
#include "Engine/World.h"
#include "Misc/ScopeExit.h"
#include "HouseCarried.h"
#include "HouseStateSubsystem.h"
#include "RdtAutopilot.h"
#include "RdtCharacters.h"
#include "RdtGameMode.h"
#include "RdtTitip.h"
#include "RumahDiTangan.h"

namespace
{
	struct FNode
	{
		FVector2D At;
		/** Titik sebelumnya di pohon jalannya, atau -1. */
		int32 Parent;
	};
	/** Jalan kampung dari halaman, bercabang ke warung, pos ronda, dan sawah. */
	const TArray<FNode> Village = {{{1900.0, 0.0}, -1}, {{0.0, -40.0}, 0}, {{-520.0, -20.0}, 1}, {{-790.0, 0.0}, 2}, {{-1060.0, 10.0}, 3}, {{-1060.0, 690.0}, 4}, {{-925.0, 825.0}, 5}, {{-757.0, 822.0}, 6},
		{{-1300.0, 20.0}, 4}, {{-1468.0, 50.0}, 8}, {{-1462.0, -76.0}, 9}, {{-1310.0, -700.0}, 8}, {{-1885.0, -800.0}, 11}, {{-1915.0, -990.0}, 12}};
	/** Ruang tamu, bufet yang jadi jembatan, lalu dapur. */
	const TArray<FNode> Rooms = {{{-516.0, 74.0}, -1}, {{-430.0, 40.0}, 0}, {{-170.0, 20.0}, 1}, {{240.0, 20.0}, 2}, {{400.0, -25.0}, 3}, {{498.0, -38.0}, 4}};

	/** Titik berikutnya dari tempat ini menuju simpul Goal, tanpa mengingat apa pun, jadi tetap benar sesudah tersasar. */
	FVector2D Route(const TArray<FNode>& Nodes, const FVector2D& Here, int32 Goal)
	{
		// Jalannya berbentuk pohon: naik dari tujuan ke akar, lalu cari ruas terdekat.
		double Best = 1.0e9;
		int32 From = Goal;
		for (int32 Index = 0; Index < Nodes.Num(); ++Index)
		{
			if (Nodes[Index].Parent < 0)
			{
				continue;
			}
			const FVector2D A = Nodes[Nodes[Index].Parent].At, Way = Nodes[Index].At - A;
			const double T = FMath::Clamp(FVector2D::DotProduct(Here - A, Way) / Way.SizeSquared(), 0.0, 1.0);
			if (const double Off = FVector2D::Distance(Here, A + Way * T); Off < Best)
			{
				Best = Off;
				From = Index;
			}
		}
		TArray<int32> Up;
		for (int32 Index = Goal; Index >= 0; Index = Nodes[Index].Parent)
		{
			Up.Add(Index);
		}
		// Ujung ruas yang lebih dekat ke tujuan: kalau tujuannya di bawah ruas ini, teruskan ke anaknya.
		int32 Next = Nodes[From].Parent;
		if (const int32 Found = Up.Find(From); Found != INDEX_NONE)
		{
			Next = From;
			if (FVector2D::Distance(Here, Nodes[From].At) < 24.0 && Found > 0)
			{
				Next = Up[Found - 1];
			}
		}
		else if (FVector2D::Distance(Here, Nodes[Next].At) < 24.0)
		{
			const int32 Joint = Up.Find(Next);
			Next = Joint == INDEX_NONE ? FMath::Max(0, Nodes[Next].Parent) : Joint > 0 ? Up[Joint - 1] : Next;
		}
		return Nodes[Next].At;
	}
}

void FRdtAutopilot::WalkRound(int32 Who, FRdtInput& Input, double Speed)
{
	const double Delta = FApp::GetDeltaTime();
	if (Input.Move.IsNearlyZero())
	{
		Blocked[Who] = Round[Who] = 0.0;
		return;
	}
	Round[Who] -= Delta;
	Blocked[Who] = Speed < 25.0 ? Blocked[Who] + Delta : 0.0;
	if (Blocked[Who] > 0.7)
	{
		// Seperti manusia: coba sisi sebelahnya, dan makin lama memutar kalau yang tadi belum cukup.
		Blocked[Who] = 0.0;
		Round[Who] = 0.6 + 0.35 * (Detours[Who]++ / 2 % 4);
	}
	if (Round[Who] > 0.0)
	{
		Input.Move = Input.Move.GetRotated(Detours[Who] % 2 ? 95.0 : -95.0);
	}
}

void FRdtAutopilot::SolveTitip(const AKiranaCharacter& Person)
{
	const UHouseStateSubsystem* House = Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FTitipSim& Sim = House->Titip;
	const ARdtTitip* Titip = ARdtTitip::Find(Game.GetWorld());
	const FVector Local = Person.GetActorLocation() - UHouseStateSubsystem::InteriorOrigin;
	const FVector2D Flat(Local);
	const bool bTap = FMath::Fmod(Total, 0.5) < 0.1;
	if (!Titip)
	{
		return;
	}
	if (FMath::Fmod(Total, 1.0) < FApp::GetDeltaTime())
	{
		UE_LOG(LogRdt, Verbose, TEXT("RDT_LACAK|%.0f titip %d di %d umur %.1f papan X %.0f V %.0f oleng %.2f miring %.1f bidik %d luncur %d jatuh %s ujung %d|S %.0f tegang %.2f pematang %d tarik %d lumpur %.1f/%d gagal %d|Kirana %s Damar %s hadap %.0f"), Total, Sim.Now, int32(Sim.Where), Sim.Age, Sim.X, Sim.V, Sim.Wobble, House->Tilt.X, Titip->IsAimed(), Titip->WillSlide(),
			*Titip->GetLanding().ToCompactString(), int32(Person.GetPerch() * 100.0), Sim.S, Sim.Power, Titip->LastBank, Titip->Boosts, Sim.Mud, Titip->MudCount, Sim.Misses, *Local.ToCompactString(), *House->Damar->GetActorLocation().ToCompactString(), House->Damar->GetActorRotation().Yaw);
	}
	SolveTitipDamar();
	if (House->Damar->GetActorLocation().Y > -900.0)
	{
		WalkRound(0, Damar, House->Damar->GetVelocity().Size2D());
	}
	ON_SCOPE_EXIT
	{
		if (Sim.Where == ETitip::Rack || Sim.Where == ETitip::Arms)
		{
			WalkRound(1, Kirana, Person.GetVelocity().Size2D());
		}
	};
	if (FMath::Fmod(Total, 1.0) < FApp::GetDeltaTime())
	{
		if (!Damar.Move.IsNearlyZero() && House->Damar->GetVelocity().Size2D() < 20.0)
		{
			// Mau jalan tetapi diam: sebut apa yang menahannya.
			const FVector From = House->Damar->GetActorLocation() + FVector(0.0, 0.0, 6.0);
			for (const double Turn : {0.0, -60.0, 60.0})
			{
				FHitResult Hit;
				FCollisionQueryParams Query(NAME_None, false, House->Damar.Get());
				Query.AddIgnoredActor(House->House.Get());
				if (Game.GetWorld()->SweepSingleByChannel(Hit, From, From + House->Damar->GetActorRotation().RotateVector(FVector(70.0, 0.0, 0.0).RotateAngleAxis(Turn, FVector::UpVector)), FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(34.0f, 90.0f), Query))
				{
					UE_LOG(LogRdt, Display, TEXT("RDT_TERTAHAN|%.0f|%s / %s di %s arah %s"), Turn, *GetNameSafe(Hit.GetActor()), *GetNameSafe(Hit.GetComponent()), *Hit.ImpactPoint.ToCompactString(), *Hit.ImpactNormal.ToCompactString());
				}
			}
		}
	}
	switch (Sim.Where)
	{
	case ETitip::Rack:
		// Sekali, Kirana sendiri yang memanggil Pak Darto dari jendela.
		if (Sim.Now == FTitipSim::Kentongan && !bCalled && (Calling += FApp::GetDeltaTime()) < 90.0)
		{
			const FVector2D Window(-290.0, 185.0);
			if (FVector2D::Distance(Flat, Window) > 40.0)
			{
				WalkTo(Person, Local, FVector2D::Distance(Flat, Window) < 260.0 ? Window : Route(Rooms, Flat, 1));
			}
			else if (Game.GetStory()->GetNookPrompt(false).Value == TEXT("ngobrol"))
			{
				Kirana.bInteract = bTap;
				bAsked = true;
				Shot(TEXT("t0_kirana_ngobrol"));
			}
			else if (bAsked && Game.GetStory()->GetLine())
			{
				bCalled = true;
				UE_LOG(LogRdt, Display, TEXT("RDT_NGOBROL|Kirana|%s"), *Game.GetStory()->GetLine()->Raw);
			}
		}
		else if (FVector2D::Distance(Flat, Rooms[0].At) < 40.0)
		{
			Kirana.bInteract = bTap;
			Shot(FString::Printf(TEXT("t1_rak%d"), Sim.Now));
		}
		else
		{
			WalkTo(Person, Local, Route(Rooms, Flat, 0));
		}
		return;
	case ETitip::Arms:
		if (FVector2D::Distance(Flat, Rooms.Last().At) < 30.0)
		{
			Kirana.bInteract = bTap;
			Shot(FString::Printf(TEXT("t2_jendela%d"), Sim.Now));
		}
		else
		{
			WalkTo(Person, Local, Route(Rooms, Flat, Rooms.Num() - 1));
			if (Local.X > -120.0)
			{
				Shot(FString::Printf(TEXT("t2_bawa%d"), Sim.Now));
			}
		}
		return;
	case ETitip::Plank:
	{
		// Dilepas begitu bidikannya pas dan miringnya sudah tenang.
		SteadyTime = Titip->IsAimed() && House->bPeeking ? SteadyTime + FApp::GetDeltaTime() : 0.0;
		Kirana.bGrip = !Sim.bMoving && SteadyTime < 0.25;
		if (Sim.bMoving)
		{
			Shot(FString::Printf(TEXT("t4_meluncur%d"), Sim.Now));
		}
		else if (SteadyTime > 0.15)
		{
			Shot(FString::Printf(TEXT("t3_bidik%d"), Sim.Now));
		}
		return;
	}
	case ETitip::Sky:
	{
		const double Push = -(Sim.S + 0.75 * Sim.SV) / 9.0;
		Kirana.Move = FVector2D(PressesKeys() ? (FMath::Abs(Push) > 0.35 ? FMath::Sign(Push) : 0.0) : FMath::Clamp(Push, -1.0, 1.0), 0.0);
		Kirana.bInteract = Sim.Mud >= 0.0 ? Sim.Mud > 0.8 && bTap : Titip->LastBank >= 2 && Sim.Power >= FTitipSim::Enough && Sim.JumpAge < 0.25 && !House->Damar->IsOnGround();
		if (Person.GetPerch() > 0.3 && Person.GetPerch() < 0.6)
		{
			Shot(TEXT("t5_memanjat"));
		}
		else if (Person.GetPerch() >= 1.0)
		{
			Shot(FString::Printf(TEXT("t6_layangan%d"), Titip->LastBank));
		}
		return;
	}
	default:
		return;
	}
}

void FRdtAutopilot::SolveTitipDamar()
{
	using namespace RdtTitip;
	const UHouseStateSubsystem* House = Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FTitipSim& Sim = House->Titip;
	const ARdtTitip* Titip = ARdtTitip::Find(Game.GetWorld());
	const ADamarCharacter* Brother = House->Damar.Get();
	const FVector Feet = Brother->GetActorLocation() - FVector(0.0, 0.0, 96.0);
	const FVector2D Flat(Feet);
	const bool bGround = Brother->IsOnGround();
	if (Sim.Mud >= 0.0)
	{
		// Setengah ditolong adiknya, setengah meronta sendiri.
		Damar.bJump = Sim.Mud > 1.1 && FMath::Fmod(Total, 0.3) < 0.1;
		Shot(TEXT("t8_lumpur"));
		return;
	}
	if (Sim.Where == ETitip::Home || Sim.bDone)
	{
		TitipTilt = 9.0;
		return;
	}
	if (Sim.Now < FTitipSim::Layangan)
	{
		const FHome& Home = RdtTitip::Homes[Sim.Now];
		if (const double Off = FVector2D::Distance(Flat, Home.Stand); Off > (House->bPeeking ? 60.0 : 26.0))
		{
			TitipTilt = 9.0;
			WalkDamar(Route(Village, Flat, Sim.Now == FTitipSim::Rantang ? 7 : 10));
			if (Feet.X < -890.0)
			{
				Shot(TEXT("t0_pagar"));
			}
			return;
		}
		// Seperti tamu yang sopan: mengobrol dulu dengan tuan rumahnya, baru bekerja.
		if (!House->bPeeking && Talks < 4 && Game.GetStory()->GetNookPrompt(true).Value == TEXT("ngobrol"))
		{
			if (!Damar.bInteract && FMath::Fmod(Total, 0.6) < 0.1)
			{
				Damar.bInteract = true;
				++Talks;
			}
			return;
		}
		if (!House->bPeeking && Talks < 4 && Game.GetStory()->GetLine())
		{
			return;
		}
		Damar.bPeek = true;
		if (Sim.Where != ETitip::Plank || Sim.Age < 0.8)
		{
			TitipTilt = 9.0;
			return;
		}
		// Miringnya ditambah pelan sampai lingkarannya hijau, lalu ditahan.
		if (!Titip->IsAimed() && !Sim.bMoving)
		{
			TitipTilt = TitipTilt > 31.0 ? 9.0 : TitipTilt + 7.0 * FApp::GetDeltaTime();
		}
		Damar.Tilt = FVector2D(PressesKeys() && !Scenario.EndsWith(TEXT("stik")) ? (House->Tilt.X < TitipTilt ? 1.0 : 0.0) : TitipTilt / 35.0, 0.0);
		return;
	}
	const int32 Bank = BankAt(Feet, 30.0);
	if (Feet.Y > -930.0 && bGround && Bank == INDEX_NONE)
	{
		WalkDamar(Route(Village, Flat, 13));
		return;
	}
	// Di udara ia tetap menuju pematang sesudah yang terakhir diinjak.
	const int32 On = Bank == INDEX_NONE ? FMath::Max(Titip->LastBank, 0) : Bank;
	if (bGround && Bank == INDEX_NONE)
	{
		WalkDamar(FVector2D(-1860.0, BankY));
		return;
	}
	if (Sim.Where != ETitip::Sky && On >= 1)
	{
		// Menunggu layangannya naik di pematang kedua.
		WalkDamar(FVector2D((BankSpots[1].X0 + BankSpots[1].X1) * 0.5, BankY));
		return;
	}
	const FBank& Here = BankSpots[FMath::Min(On, Banks - 1)];
	if (On >= 2 && On < Banks - 1 && bGround && (Sim.Power < 0.72 || Sim.Stall > 0.0) && Feet.X < Here.X1 - 95.0)
	{
		WalkDamar(FVector2D(Here.X0 + 40.0, BankY));
		return;
	}
	const FBank& Next = BankSpots[FMath::Min(On + 1, Banks - 1)];
	WalkDamar(FVector2D((Next.X0 + Next.X1) * 0.5 - 20.0, BankY));
	Damar.bJump = bGround && On < Banks - 1 && Feet.X > Here.X1 - 26.0;
	if (Titip->BoostAge > 0.2 && Titip->BoostAge < 0.6)
	{
		Shot(FString::Printf(TEXT("t7_ditarik%d"), On));
	}
	else if (!bGround)
	{
		Shot(TEXT("t7_lompat"));
	}
}
