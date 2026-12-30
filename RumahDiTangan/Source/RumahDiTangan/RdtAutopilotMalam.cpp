// Pemain otomatis untuk malam pembuka: Damar memasang papan dan menambal genteng, Kirana menyeberangi jembatan gantung, lalu keduanya mencari jalan.
#include "HouseCarried.h"
#include "HouseStateSubsystem.h"
#include "RdtAutopilot.h"
#include "RdtCharacters.h"
#include "RdtGameMode.h"
#include "RdtNight.h"
#include "RdtStory.h"
#include "RumahDiTangan.h"

bool FRdtAutopilot::SolveNight(const AKiranaCharacter& Person)
{
	const UHouseStateSubsystem* House = Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FRdtStory* Story = Game.GetStory();
	const ADamarCharacter& Brother = *House->Damar;
	const FVector His = Brother.GetActorLocation() - FVector(0.0, 0.0, 96.0), Hers = Person.GetActorLocation() - FVector(0.0, 0.0, 96.0);
	const double Time = Story->GetBeatTime();
	const bool bTap = FMath::Fmod(Total, 0.6) < 0.1;
	if (FMath::Fmod(Total, 1.0) < FApp::GetDeltaTime())
	{
		UE_LOG(LogRdt, Verbose, TEXT("RDT_LACAK|%.0f malam babak %d Damar %s Kirana %s genteng %d papan %d jatuh %d"), Total, int32(House->Beat), *His.ToCompactString(), *Hers.ToCompactString(),
			House->Night.Roof.Fixed, House->Night.Bridge.On, House->Night.Slips);
	}
	switch (House->Beat)
	{
	case EStoryBeat::Genteng:
	{
		if (Time > 0.8)
		{
			Shot(TEXT("a0_turun_bus"));
		}
		if (Scenario != TEXT("malam_diam"))
		{
			const FRoofSim& Roof = House->Night.Roof;
			const FString Verb = Story->GetNightPrompt(true).Value;
			Damar.bInteract = bTap && !Verb.IsEmpty();
			if (!Story->Knows(TEXT("papan berdiri")))
			{
				WalkDamar(FVector2D(ARdtNight::Board) + FVector2D(-70.0, 40.0));
			}
			else if (Scenario == TEXT("malam_keranjang") && !Story->Knows(TEXT("keranjang gantung")))
			{
				// Lewat selatan rumah, lalu mencoba menarik keranjangnya dari pagar.
				const FVector2D Post(ARdtNight::Basket);
				Shot(TEXT("a6_halaman"));
				if (WalkDamar(His.Y > -670.0 ? FVector2D(480.0, -695.0) : Post + FVector2D(-60.0, 155.0)))
				{
					Shot(TEXT("a6_keranjang"));
				}
			}
			else if (Roof.Work >= 0.0)
			{
				Shot(FString::Printf(TEXT("a2_tambal%d"), Roof.Fixed));
			}
			else if (!Roof.IsDone())
			{
				// Lewat kaki titian, naik lurus, lalu ke genteng yang bocor.
				const FVector2D Foot(ARdtNight::Ramp.X - 90.0, ARdtNight::Ramp.Y), Eave(690.0, ARdtNight::Ramp.Y);
				const bool bUp = His.Z > 340.0;
				if (bUp)
				{
					Shot(TEXT("a1_atap"));
					if (!Roof.CanReach(His))
					{
						WalkDamar(FVector2D(FRoofSim::GetLeak(Roof.Fixed)));
					}
				}
				else if (His.Z > 8.0)
				{
					Shot(TEXT("a1_titian"));
					WalkDamar(Eave);
				}
				else if (RoofStep == 0)
				{
					RoofStep = WalkDamar(Foot + FVector2D(-40.0, 0.0)) ? 1 : 0;
				}
				else
				{
					WalkDamar(Eave);
				}
			}
		}
		const FBridgeSim& Bridge = House->Night.Bridge;
		if (Scenario == TEXT("malam_terperosok") && House->Night.Slips == 0 && Total < 90.0)
		{
			// Jalan terus tanpa lompat: harus jatuh di celah pertama, dan kembali ke papan yang aman.
			WalkTo(Person, Hers, FVector2D(-700.0, 0.0));
			return true;
		}
		if (Scenario == TEXT("malam_keranjang") && !Story->Knows(TEXT("keranjang gantung")))
		{
			return true;
		}
		WalkTo(Person, Hers, FVector2D(-560.0, 0.0));
		if (Bridge.On >= 0)
		{
			// Papan berikutnya di arah jalan, ke timur, nomornya mengecil. Lompat tepat sebelum tepinya.
			const int32 Next = Bridge.On - 1;
			const double Edge = FBridgeSim::GetRest(Bridge.On).X + 0.5 * FBridgeSim::Long;
			Kirana.bJump = Next >= 0 && !Bridge.IsSolid(Next) && Hers.X > Edge - 34.0 && Person.IsOnGround();
			Shot(TEXT("a3_jembatan"));
			if (Bridge.On < 15)
			{
				Shot(TEXT("a4_tengah"));
			}
			if (Bridge.On < 5)
			{
				Shot(TEXT("a5_hampir"));
			}
		}
		return true;
	}
	case EStoryBeat::Bertengkar:
		if (Time > 3.0)
		{
			Shot(TEXT("b0_ribut"));
		}
		if (Time > 9.0)
		{
			Shot(TEXT("b1_ribut"));
		}
		return true;
	case EStoryBeat::Menyusut:
	case EStoryBeat::Angkat:
		SolveIntro();
		return true;
	case EStoryBeat::Intip:
		if (Story->Knows(TEXT("cari kunci")))
		{
			Seek();
			if (!Story->Knows(TEXT("jembatan putus")))
			{
				WalkDamar(FVector2D(-720.0, 0.0));
			}
			Shot(TEXT("c0_mencari"));
			return true;
		}
		SolveIntro();
		return true;
	case EStoryBeat::Talang:
		if (Scenario.StartsWith(TEXT("malam")))
		{
			Shot(TEXT("d0_tebing"));
			StepTime += FApp::GetDeltaTime();
			if (Total - LastNight > 3.0)
			{
				Finish(true, FString::Printf(TEXT("sampai tepi tebing dalam %.0f detik, genteng %d, terperosok %d, jatuh %d"), Total, House->Night.Roof.Fixed, House->Night.Slips, Game.GetFallCount()));
			}
			return true;
		}
		return false;
	default:
		LastNight = Total;
		return false;
	}
}
