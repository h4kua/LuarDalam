// Pencari jebakan: semua tempat yang bisa dimasuki tapi tidak bisa ditinggalkan lagi.
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/OverlapResult.h"
#include "HouseCarried.h"
#include "HouseStateSubsystem.h"
#include "RdtAutopilot.h"
#include "RdtCharacters.h"
#include "RdtGameMode.h"
#include "RdtMend.h"
#include "RdtSpring.h"
#include "RdtStairsRules.h"
#include "RumahDiTangan.h"

int32 FRdtAutopilot::FindTraps(const ACharacter& Person, bool bJumps, double Danger, TConstArrayView<TPair<FVector, FVector>> Links)
{
	constexpr double Cell = 40.0;
	constexpr int32 Most = 30000;
	const UWorld* World = Game.GetWorld();
	const UCapsuleComponent* Body = Person.GetCapsuleComponent();
	const UCharacterMovementComponent* Movement = Person.GetCharacterMovement();
	const FCollisionShape Shape = FCollisionShape::MakeCapsule(Body->GetScaledCapsuleRadius() - 1.0f, Body->GetScaledCapsuleHalfHeight() - 1.0f);
	const ECollisionChannel Channel = Body->GetCollisionObjectType();
	const FCollisionResponseParams Answer(Body->GetCollisionResponseToChannels());
	const double Rise = bJumps ? FMath::Square(double(Movement->JumpZVelocity)) / (2.0 * FMath::Abs(Movement->GetGravityZ())) - 4.0 : 0.0;
	FCollisionQueryParams Query;
	const UHouseStateSubsystem* House = World->GetSubsystem<UHouseStateSubsystem>();
	for (const AActor* Skip : {static_cast<const AActor*>(House->Damar.Get()), static_cast<const AActor*>(House->Kirana.Get()), static_cast<const AActor*>(House->House.Get())})
	{
		if (Skip)
		{
			Query.AddIgnoredActor(Skip);
		}
	}
	auto Sweep = [&](const FVector& From, const FVector& To, FHitResult& Hit) { return World->SweepSingleByChannel(Hit, From, To, FQuat::Identity, Channel, Shape, Query, Answer); };

	struct FNode
	{
		FVector Spot;
		bool bSlope;
		TArray<int32> From;
		TArray<int32> To;
	};
	TArray<FNode> Nodes;
	TMap<FIntVector, int32> Seen;
	int32 Voids = 0;
	auto Add = [&](const FVector& Spot, bool bSlope)
	{
		const FIntVector Key(FMath::RoundToInt32(Spot.X / Cell), FMath::RoundToInt32(Spot.Y / Cell), FMath::RoundToInt32(Spot.Z / 60.0));
		if (const int32* Old = Seen.Find(Key))
		{
			return *Old;
		}
		Seen.Add(Key, Nodes.Num());
		return Nodes.Add({Spot, bSlope});
	};
	FHitResult Hit;
	FVector Start = Person.GetActorLocation() + FVector(0.0, 0.0, 5.0);
	if (Sweep(Start, Start - FVector(0.0, 0.0, 300.0), Hit))
	{
		Start = Hit.Location;
	}
	Add(Start, false);
	// Jalan yang bukan jalan kaki: sulur, tali luncur, teratai, dan batang hanyut. Ujungnya langsung dianggap terjangkau.
	auto Ground = [&](const FVector& Spot)
	{
		return Sweep(Spot + FVector(0.0, 0.0, 60.0), Spot - FVector(0.0, 0.0, 700.0), Hit) ? Hit.Location : Spot;
	};
	TArray<int32> Ends;
	for (const TPair<FVector, FVector>& Link : Links)
	{
		Ends.Add(Add(Ground(Link.Value), false));
	}
	for (int32 Index = 0; Index < Nodes.Num() && Nodes.Num() < Most; ++Index)
	{
		const FVector Spot = Nodes[Index].Spot + FVector(0.0, 0.0, 2.0);
		for (int32 Turn = 0; Turn < 8; ++Turn)
		{
			const FVector Way = FVector(FMath::RoundToDouble(FMath::Cos(Turn * UE_DOUBLE_PI / 4.0)), FMath::RoundToDouble(FMath::Sin(Turn * UE_DOUBLE_PI / 4.0)), 0.0) * Cell;
			for (const double Lift : {double(Movement->MaxStepHeight), Rise})
			{
				if (Lift <= 0.0)
				{
					continue;
				}
				double Up = Lift;
				if (Sweep(Spot, Spot + FVector(0.0, 0.0, Up), Hit))
				{
					Up *= Hit.Time;
				}
				const FVector High = Spot + FVector(0.0, 0.0, Up);
				bool bOpen = false;
				for (int32 Far = 1; Far <= (Lift == Rise ? 3 : 1); ++Far)
				{
					if (Sweep(High, High + Way * Far, Hit))
					{
						break;
					}
					bOpen = true;
					const FVector Over = High + Way * Far;
					if (!Sweep(Over, Over - FVector(0.0, 0.0, 1500.0), Hit))
					{
						++Voids;
						continue;
					}
					if (Hit.bStartPenetrating || Hit.Location.Z - 95.0 < Danger)
					{
						// Air dan lubang: pemain ditolong otomatis.
						continue;
					}
					const bool bSteep = Hit.ImpactNormal.Z < Movement->GetWalkableFloorZ();
					const int32 Next = Add(Hit.Location, bSteep);
					if (Next != Index)
					{
						Nodes[Index].To.AddUnique(Next);
						Nodes[Next].From.AddUnique(Index);
						if (bSteep && Hit.Location.Z >= Spot.Z - 4.0)
						{
							// Dari bibir yang curam pemain merosot kembali ke tempat asalnya.
							Nodes[Next].To.AddUnique(Index);
							Nodes[Index].From.AddUnique(Next);
						}
					}
				}
				if (bOpen && Lift != Rise)
				{
					break;
				}
			}
		}
	}

	for (int32 Index = 0; Index < Nodes.Num(); ++Index)
	{
		for (int32 Each = 0; Each < Links.Num(); ++Each)
		{
			if (FVector::Dist2D(Nodes[Index].Spot, Links[Each].Key) < 130.0 && FMath::Abs(Nodes[Index].Spot.Z - Links[Each].Key.Z) < 170.0)
			{
				Nodes[Index].To.AddUnique(Ends[Each]);
				Nodes[Ends[Each]].From.AddUnique(Index);
			}
		}
	}

	// Mundur dari tempat mulai: yang tidak terjangkau berarti tidak punya jalan pulang.
	TArray<bool> bHome;
	bHome.SetNumZeroed(Nodes.Num());
	TArray<int32> Queue = {0};
	bHome[0] = true;
	for (int32 Index = 0; Index < Queue.Num(); ++Index)
	{
		for (const int32 Before : Nodes[Queue[Index]].From)
		{
			if (!bHome[Before])
			{
				bHome[Before] = true;
				Queue.Add(Before);
			}
		}
	}
	// Celah yang lebih sempit dari badannya: kaki tersangkut di bibir yang curam dan tidak bisa merosot ke mana pun.
	TArray<FVector> Wedges;
	for (const FNode& Node : Nodes)
	{
		if (!Node.bSlope || !Sweep(Node.Spot + FVector(0.0, 0.0, 3.0), Node.Spot - FVector(0.0, 0.0, 12.0), Hit) || Hit.ImpactNormal.Z >= Movement->GetWalkableFloorZ())
		{
			continue;
		}
		const FVector Down = FVector(Hit.ImpactNormal.X, Hit.ImpactNormal.Y, 0.0).GetSafeNormal();
		if (Sweep(Node.Spot + FVector(0.0, 0.0, 3.0), Node.Spot + Down * 30.0 + FVector(0.0, 0.0, 3.0), Hit) && !Wedges.ContainsByPredicate([&](const FVector& Old) { return FVector::Dist(Old, Node.Spot) < 260.0; }))
		{
			Wedges.Add(Node.Spot);
			Suspects.Add({&Person == House->Damar.Get(), Node.Spot});
		}
	}
	int32 Groups = 0;
	for (int32 Index = 0; Index < Nodes.Num(); ++Index)
	{
		if (bHome[Index])
		{
			continue;
		}
		FBox Area(ForceInit);
		TArray<int32> Pool = {Index};
		bHome[Index] = true;
		for (int32 Each = 0; Each < Pool.Num(); ++Each)
		{
			Area += Nodes[Pool[Each]].Spot;
			for (int32 Other = 0; Other < Nodes.Num(); ++Other)
			{
				if (!bHome[Other] && FVector::Dist(Nodes[Other].Spot, Nodes[Pool[Each]].Spot) < 130.0)
				{
					bHome[Other] = true;
					Pool.Add(Other);
				}
			}
		}
		++Groups;
		// Hitungan bisa keliru di tempat sempit, jadi tiap kelompok dicoba sungguhan: awal, tengah, dan ujungnya.
		for (const int32 Each : {0, Pool.Num() / 2, Pool.Num() - 1})
		{
			if (Suspects.Num() < 60)
			{
				Suspects.AddUnique({&Person == House->Damar.Get(), Nodes[Pool[Each]].Spot});
			}
		}
		// Benda di sekitarnya, supaya tahu apa yang menjepit.
		TArray<FOverlapResult> Near;
		World->OverlapMultiByChannel(Near, Nodes[Index].Spot, FQuat::Identity, Channel, FCollisionShape::MakeSphere(130.0f), Query, Answer);
		TSet<FString> Names;
		for (const FOverlapResult& One : Near)
		{
			Names.Add(One.GetActor() ? One.GetActor()->GetName() + TEXT("/") + GetNameSafe(One.GetComponent()) : FString());
		}
		UE_CLOG(Groups <= 25, LogRdt, Display, TEXT("RDT_JEBAKAN|%s|%s|%d kotak|dari %s sampai %s|dekat %s"), *Scenario, *Person.GetName(), Pool.Num(), *Area.Min.ToCompactString(), *Area.Max.ToCompactString(), *FString::Join(Names.Array(), TEXT(", ")).Left(300));
	}
	// Jalan yang dilewati untuk pertama kali keluar dari halaman, kebun, atau lembah.
	for (int32 Index = 0; Index < Nodes.Num(); ++Index)
	{
		const FVector& Spot = Nodes[Index].Spot;
		const bool bYard = Scenario == TEXT("air_jebakan") && (Spot.X > 2430.0 || Spot.X < -930.0 || FMath::Abs(Spot.Y) > 790.0);
		if (&Person == House->Damar.Get() && (bYard || Spot.X > 2900.0 || Spot.X < -1300.0 || Spot.Y > 2750.0 || Spot.Y < -3100.0))
		{
			FString Path;
			for (int32 At = Index, Count = 0; At > 0 && Count < 400; ++Count, At = Nodes[At].From[0])
			{
				Path += Count % 5 == 0 ? FString::Printf(TEXT("(%.0f %.0f %.0f) "), Nodes[At].Spot.X, Nodes[At].Spot.Y, Nodes[At].Spot.Z) : FString();
			}
			UE_LOG(LogRdt, Display, TEXT("RDT_KELUAR|%s|%s"), *Scenario, *Path.Left(1200));
			break;
		}
	}
	FBox All(ForceInit);
	for (const FNode& Node : Nodes)
	{
		All += Node.Spot;
	}
	UE_LOG(LogRdt, Display, TEXT("RDT_PETA|%s|%s|%d kotak terjangkau, %d jebakan, %d kali jatuh keluar dunia|dari %s sampai %s"), *Scenario, *Person.GetName(), Nodes.Num(), Groups, Voids, *All.Min.ToCompactString(), *All.Max.ToCompactString());
	return Groups;
}

void FRdtAutopilot::SurveyTraps()
{
	UHouseStateSubsystem* House = Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	if (bEnding || Total < 4.0 || !House->Damar.IsValid() || !House->Kirana.IsValid())
	{
		return;
	}
	if (Scenario == TEXT("kincir_jebakan") && !House->Mend.bParked)
	{
		// Lembah baru bisa dimasuki setelah rumahnya ditaruh.
		House->House->Park(FTransform(FRotator(0.0, -90.0, 0.0), RdtMend::Stump - FVector(0.0, 0.0, AHouseCarried::Foundation * UHouseStateSubsystem::HouseScale)));
		House->Mend.bParked = true;
		Total = 3.0;
		return;
	}
	const bool bStairs = Scenario == TEXT("tangga_jebakan");
	if (bStairs && !House->bStairs)
	{
		// Semua tangga talinya sudah turun, supaya setiap bordes ikut diperiksa.
		House->Stairs.bOpen = House->Stairs.bBell[0] = House->Stairs.bBell[1] = true;
		Game.PlaceInStairs(RdtStairs::Enter, -90.0);
		Total = 2.0;
		return;
	}
	const bool bCave = Scenario == TEXT("sumber_jebakan");
	if (bCave && !House->Spring.bInside)
	{
		// Papan angkatnya di atas dan akarnya sudah putus, jadi seluruh gua bisa dijalani.
		House->bLightsOn = true;
		Game.EnterSpring();
		House->Spring.bDocked = true;
		House->Spring.X = RdtSpring::HookTo;
		House->Spring.bPinned = true;
		House->Spring.Tears = FSpringSim::RootHits;
		Total = 2.0;
		return;
	}
	TArray<TPair<FVector, FVector>> Links;
	if (House->Mend.bParked)
	{
		constexpr double Up = RdtMend::Base + 100.0;
		const FVector Top(1700.0, -2900.0, RdtMend::Base + 520.0), FarSide(1870.0, -1720.0, Up), NearSide(1870.0, -2290.0, Up), Bank(1480.0, -2000.0, Up), Island(720.0, -2000.0, RdtMend::Base + 290.0);
		Links = {{FarSide, NearSide}, {NearSide, FarSide}, {FVector(1700.0, -2740.0, Up), Top}, {RdtMend::RopeFrom, RdtMend::RopeTo + FVector(60.0, 60.0, -100.0)}, {Island, FVector(1400.0, -1700.0, Up)}, {FVector(1400.0, -1700.0, Up), Island}};
	}
	const double Pit = bStairs ? UHouseStateSubsystem::StairsOrigin.Z - 100.0 : House->bCellar ? UHouseStateSubsystem::CellarOrigin.Z - 100.0 : (House->bTiny ? UHouseStateSubsystem::GiantOrigin.Z - 500.0 : UHouseStateSubsystem::InteriorOrigin.Z - 120.0);
	if (!bSurveyed)
	{
		bSurveyed = true;
		if (Scenario == TEXT("air_jebakan"))
		{
			House->Damar->SetActorLocation(RdtSpring::LidStep, false, nullptr, ETeleportType::TeleportPhysics);
			// Sekeliling sumur dan tutupnya, lalu sudut-sudut halaman.
			for (const FVector& Spot : {RdtSpring::Lid + FVector(0.0, 0.0, 200.0), RdtSpring::Lid + FVector(148.0, -44.0, 200.0), RdtSpring::Lid + FVector(80.0, -20.0, 200.0), RdtSpring::Lid + FVector(0.0, -110.0, 200.0), RdtSpring::Lid + FVector(-110.0, 0.0, 200.0), RdtSpring::Lid + FVector(110.0, 60.0, 200.0),
				FVector(2370.0, -730.0, 100.0), FVector(2370.0, 730.0, 100.0), FVector(-870.0, -730.0, 100.0), FVector(-870.0, 730.0, 100.0), FVector(1355.0, -740.0, 100.0), FVector(-880.0, 0.0, 100.0)})
			{
				Suspects.Add({true, Spot});
			}
		}
		// Jalan kampung dibatasi aturan, bukan dinding, jadi yang dipetakan hanya sisi Kirana.
		Scenario == TEXT("titipan_jebakan") ? 0 : FindTraps(*House->Damar, House->IsLoose() || bStairs, bCave ? UHouseStateSubsystem::SpringOrigin.Z - 14.0 : House->Mend.bParked ? RdtMend::Water - 16.0 : -400.0, Links);
		FindTraps(*House->Kirana, true, Pit, {});
		if (House->Mend.bParked)
		{
			// Tempat yang pernah menjepit pemain: belakang tebing, celah di antara batunya, dan kedua sisinya.
			for (const FVector2D& Spot : {FVector2D(1200.0, -3064.0), FVector2D(1450.0, -3064.0), FVector2D(1800.0, -3064.0), FVector2D(1330.0, -2920.0), FVector2D(1570.0, -2920.0), FVector2D(2092.0, -2920.0), FVector2D(956.0, -2920.0)})
			{
				Suspects.Add({true, FVector(Spot, RdtMend::Base + 540.0)});
			}
		}
		if (bCave)
		{
			// Tepi tiap pijakan, belakang roda, kolong tangga masuk, dan sela di antara rakit dan terasnya.
			for (const FVector& Spot : {FVector(-215.0, -60.0, 160.0), FVector(-215.0, 205.0, 160.0), FVector(105.0, -65.0, 160.0), FVector(1180.0, -50.0, 160.0), FVector(1395.0, 205.0, 160.0), FVector(1600.0, -50.0, 330.0), FVector(1600.0, 215.0, 330.0),
				FVector(2000.0, 215.0, 330.0), FVector(2100.0, 190.0, 260.0), FVector(2300.0, -45.0, 160.0), FVector(2520.0, 215.0, 160.0), FVector(3010.0, 205.0, 160.0), FVector(3010.0, -45.0, 160.0), FVector(2940.0, 150.0, 160.0), FVector(2600.0, 140.0, 140.0)})
			{
				Suspects.Add({true, UHouseStateSubsystem::SpringOrigin + Spot});
			}
		}
		if (Scenario == TEXT("titipan_jebakan"))
		{
			// Tiap ujung dan tikungan jalan kampung, sela warung dan pos ronda, kedua sisi pagar, lalu semua pematang dan lumpurnya.
			for (const FVector& Spot : {FVector(-840.0, 0.0, 100.0), FVector(-930.0, 24.0, 110.0), FVector(-930.0, -24.0, 110.0), FVector(-1130.0, 60.0, 110.0), FVector(-1130.0, 690.0, 110.0), FVector(-990.0, 860.0, 110.0), FVector(-660.0, 830.0, 110.0), FVector(-660.0, 915.0, 110.0),
				FVector(-1800.0, 130.0, 120.0), FVector(-1540.0, -70.0, 130.0), FVector(-1410.0, -90.0, 130.0), FVector(-1390.0, -720.0, 120.0), FVector(-1240.0, -760.0, 120.0), FVector(-1950.0, -800.0, 190.0), FVector(-1960.0, -1000.0, 280.0),
				FVector(-1830.0, -1035.0, 280.0), FVector(-1535.0, -1010.0, 260.0), FVector(-1185.0, -1010.0, 240.0), FVector(-650.0, -1010.0, 210.0), FVector(-650.0, -1055.0, 210.0), FVector(-1700.0, -1010.0, 230.0), FVector(-1360.0, -900.0, 200.0), FVector(-900.0, -1100.0, 180.0), FVector(-350.0, -1010.0, 170.0), FVector(-150.0, -1010.0, 200.0)})
			{
				Suspects.Add({true, Spot});
			}
			for (const FVector& Spot : {FVector(-535.0, 30.0, 100.0), FVector(-535.0, 150.0, 100.0), FVector(-500.0, 100.0, 100.0), FVector(505.0, -60.0, 100.0), FVector(505.0, 10.0, 100.0)})
			{
				Suspects.Add({false, UHouseStateSubsystem::InteriorOrigin + Spot});
			}
		}
		if (bStairs)
		{
			// Celah di antara barang pindahan, lalu pojok, kolong bordes, dan tumpukan jagung di ruang tangga.
			for (const FVector& Spot : {FVector(790.0, -345.0, 100.0), FVector(940.0, -250.0, 100.0), FVector(700.0, -245.0, 100.0), FVector(865.0, -430.0, 100.0), FVector(1025.0, -245.0, 100.0), FVector(790.0, -155.0, 100.0)})
			{
				Suspects.Add({true, Spot});
			}
			for (const FVector& Spot : {FVector(590.0, -350.0, 60.0), FVector(-590.0, -350.0, 60.0), FVector(-420.0, -350.0, 60.0), FVector(590.0, 340.0, 60.0), FVector(-590.0, 340.0, 60.0), FVector(590.0, -350.0, 350.0),
				FVector(-590.0, -350.0, 600.0), FVector(590.0, -345.0, 960.0), FVector(370.0, -345.0, 960.0), FVector(478.0, -345.0, 960.0), FVector(-330.0, -340.0, 490.0), FVector(395.0, -345.0, 60.0)})
			{
				Suspects.Add({false, UHouseStateSubsystem::StairsOrigin + Spot});
			}
		}
		StepTime = 0.0;
		return;
	}

	// Berdiri di tiap tempat yang dicurigai, lalu mendorong dan melompat ke delapan arah seperti pemain yang panik.
	if (!Suspects.IsValidIndex(Suspect))
	{
		Finish(Caught == 0, FString::Printf(TEXT("%d tempat dicoba, %d menjebak, %d dilepas otomatis"), Suspects.Num(), Caught, Freed));
		return;
	}
	const TPair<bool, FVector>& Here = Suspects[Suspect];
	ACharacter* Person = Here.Key ? static_cast<ACharacter*>(House->Damar.Get()) : House->Kirana.Get();
	StepTime += FApp::GetDeltaTime();
	const FVector Now = Person->GetActorLocation();
	auto Settle = [this](const TCHAR* How)
	{
		UE_LOG(LogRdt, Display, TEXT("RDT_COBA|%s|%s|%s|%s|%.1f detik, sampai %s"), *Scenario, Suspects[Suspect].Key ? TEXT("Damar") : TEXT("Kirana"), *Suspects[Suspect].Value.ToCompactString(), How, StepTime, *LastStand.ToCompactString());
		++Suspect;
		StepTime = 0.0;
		bPlaced = false;
	};
	if (!bPlaced)
	{
		Person->GetCharacterMovement()->StopMovementImmediately();
		Person->SetActorLocation(Here.Value + FVector(0.0, 0.0, 4.0), false, nullptr, ETeleportType::TeleportPhysics);
		LastStand = Person->GetActorLocation();
		bPlaced = true;
		StepTime = 0.0;
		return;
	}
	const double Step2D = FVector::Dist2D(Now, LastStand);
	LastStand = Now;
	if (Step2D > 45.0)
	{
		++Freed;
		Settle(TEXT("dilepas otomatis"));
		return;
	}
	const bool bBehind = Here.Key && Here.Value.Y < -3000.0;
	if (bBehind ? Now.Y > -2780.0 : FVector::Dist2D(Now, Here.Value) > 110.0)
	{
		Settle(TEXT("bisa keluar sendiri"));
		return;
	}
	if (StepTime > (bBehind ? 12.0 : 7.0))
	{
		++Caught;
		Settle(TEXT("TERJEBAK"));
		return;
	}
	if (StepTime > 0.9)
	{
		const double Way = FMath::FloorToDouble((StepTime - 0.9) / 0.7) * 0.75 * UE_DOUBLE_PI;
		Person->AddMovementInput(FVector(FMath::Cos(Way), FMath::Sin(Way), 0.0), 1.0f);
		if (FMath::Fmod(StepTime, 0.7) < 0.03 && (!Here.Key || House->IsLoose() || bStairs || Scenario == TEXT("titipan_jebakan")))
		{
			Person->Jump();
		}
	}
}

void FRdtAutopilot::TurnAround(float DeltaTime)
{
	UHouseStateSubsystem* House = Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	if (bEnding || Total < 3.0 || !House->Damar.IsValid() || !House->Kirana.IsValid())
	{
		return;
	}
	if (Scenario.StartsWith(TEXT("kecil")) && !House->bTiny)
	{
		House->bTiny = true;
		House->Kirana->SetTiny(true);
	}
	const bool bValley = Scenario.StartsWith(TEXT("kincir")), bUnder = Scenario.StartsWith(TEXT("sup")), bTiny = Scenario.StartsWith(TEXT("kecil")), bStairs = Scenario.StartsWith(TEXT("tangga")), bCave = Scenario.StartsWith(TEXT("sumber")), bVillage = Scenario.StartsWith(TEXT("titipan")), bCorner = Scenario.Contains(TEXT("pojok"));
	if (bCave && !House->Spring.bInside)
	{
		House->bLightsOn = true;
		Game.EnterSpring();
		House->Spring.bDocked = true;
		House->Spring.X = RdtSpring::RideDock;
	}
	if (bStairs && !House->bStairs)
	{
		House->Stairs.bOpen = House->Stairs.bBell[0] = House->Stairs.bBell[1] = true;
		Game.PlaceInStairs(RdtStairs::Enter, -90.0);
	}
	if (bValley && !House->Mend.bParked)
	{
		House->House->Park(FTransform(FRotator(0.0, -90.0, 0.0), RdtMend::Stump - FVector(0.0, 0.0, AHouseCarried::Foundation * UHouseStateSubsystem::HouseScale)));
		House->Mend.bParked = true;
	}
	// Tempat Damar di dunia Luar, tempat Kirana dalam cm rumah.
	const TArray<TPair<FVector, FVector>> Corners = bValley ? TArray<TPair<FVector, FVector>>{
			{FVector(260.0, -3060.0, -60.0), FVector(-930.0, -470.0, 100.0)}, {FVector(2600.0, -3060.0, -60.0), FVector(930.0, -470.0, 100.0)}, {FVector(2600.0, -880.0, 60.0), FVector(930.0, 470.0, 100.0)},
			{FVector(260.0, -880.0, 60.0), FVector(-930.0, 470.0, 100.0)}, {FVector(1000.0, -2700.0, -100.0), FVector(120.0, -380.0, 100.0)}, {FVector(2090.0, -2700.0, -100.0), FVector(0.0, 0.0, 100.0)}} :
		bTiny ? TArray<TPair<FVector, FVector>>{
			{FVector(330.0, 960.0, 100.0), FVector(-590.0, -240.0, 0.0)}, {FVector(2370.0, 960.0, 100.0), FVector(590.0, -240.0, 0.0)}, {FVector(2370.0, 2440.0, 100.0), FVector(590.0, 240.0, 0.0)},
			{FVector(330.0, 2440.0, 100.0), FVector(-590.0, 240.0, 0.0)}, {FVector(1200.0, 2440.0, 100.0), FVector(-460.0, -200.0, 0.0)}, {FVector(1700.0, 960.0, 100.0), FVector(420.0, -200.0, 0.0)}} :
		bUnder ? TArray<TPair<FVector, FVector>>{
			{FVector(-850.0, 0.0, 100.0), FVector(-1150.0, -200.0, 400.0)}, {FVector(2350.0, 0.0, 100.0), FVector(1150.0, -470.0, 370.0)}, {FVector(0.0, 720.0, 100.0), FVector(1150.0, 470.0, 100.0)},
			{FVector(0.0, -720.0, 100.0), FVector(-1150.0, 470.0, 100.0)}, {FVector(1200.0, 0.0, 100.0), FVector(0.0, 470.0, 100.0)}, {FVector(1700.0, 300.0, 100.0), FVector(200.0, -200.0, 100.0)}} :
		TArray<TPair<FVector, FVector>>{
			{FVector(-850.0, -720.0, 100.0), FVector(-555.0, -205.0, 100.0)}, {FVector(2350.0, -720.0, 100.0), FVector(555.0, -205.0, 100.0)}, {FVector(2350.0, 720.0, 100.0), FVector(555.0, 205.0, 100.0)},
			{FVector(-850.0, 720.0, 100.0), FVector(-555.0, 205.0, 100.0)}, {FVector(600.0, 720.0, 100.0), FVector(-150.0, -205.0, 100.0)}, {FVector(600.0, -720.0, 100.0), FVector(260.0, 205.0, 100.0)}};
	// Damar di sela barang pindahan, Kirana di tiap ketinggian ruang tangga.
	const TArray<TPair<FVector, FVector>> Flight = bCorner ? TArray<TPair<FVector, FVector>>{
			{FVector(790.0, -250.0, 100.0), FVector(585.0, -345.0, 100.0)}, {FVector(940.0, -260.0, 100.0), FVector(-585.0, -345.0, 100.0)}, {FVector(700.0, -245.0, 100.0), FVector(585.0, 345.0, 100.0)},
			{FVector(1170.0, -420.0, 100.0), FVector(-585.0, 345.0, 100.0)}, {FVector(600.0, -720.0, 100.0), FVector(-585.0, -345.0, 640.0)}, {FVector(1200.0, -700.0, 100.0), FVector(590.0, -220.0, 920.0)}} :
		TArray<TPair<FVector, FVector>>{
			{FVector(1035.0, -150.0, 210.0), FVector(0.0, 60.0, 100.0)}, {FVector(865.0, -345.0, 200.0), FVector(500.0, -200.0, 390.0)}, {FVector(700.0, -40.0, 100.0), FVector(-560.0, -200.0, 640.0)},
			{FVector(1060.0, -585.0, 100.0), FVector(-330.0, -320.0, 530.0)}, {FVector(800.0, -600.0, 100.0), FVector(400.0, -120.0, 920.0)}, {FVector(1230.0, -300.0, 100.0), FVector(-330.0, -135.0, 800.0)}};
	// Di gua: tiap pijakan, lalu mepet ke dinding dan ujung-ujungnya.
	const FVector Under = UHouseStateSubsystem::SpringOrigin;
	const TArray<TPair<FVector, FVector>> Hollow = bCorner ? TArray<TPair<FVector, FVector>>{
			{Under + FVector(-220.0, 200.0, 160.0), FVector(-555.0, -205.0, 100.0)}, {Under + FVector(-220.0, -60.0, 160.0), FVector(555.0, -205.0, 100.0)}, {Under + FVector(1400.0, 215.0, 160.0), FVector(555.0, 205.0, 100.0)},
			{Under + FVector(2000.0, 225.0, 330.0), FVector(-555.0, 205.0, 100.0)}, {Under + FVector(3020.0, -45.0, 160.0), FVector(300.0, -100.0, 100.0)}, {Under + FVector(3010.0, 215.0, 160.0), FVector(405.0, 0.0, 100.0)}} :
		TArray<TPair<FVector, FVector>>{
			{Under + FVector(-60.0, 90.0, 160.0), FVector(405.0, 0.0, 100.0)}, {Under + FVector(632.0, 150.0, 160.0), FVector(300.0, 60.0, 100.0)}, {Under + FVector(1290.0, 80.0, 160.0), FVector(500.0, -60.0, 100.0)},
			{Under + FVector(1800.0, 100.0, 330.0), FVector(405.0, -100.0, 100.0)}, {Under + FVector(2385.0, 100.0, 160.0), FVector(-420.0, 60.0, 100.0)}, {Under + FVector(2925.0, 80.0, 160.0), FVector(480.0, 130.0, 100.0)}};
	// Di kampung: jalannya, warung, pos ronda, sawah, lalu tepi dan sudut-sudutnya.
	const TArray<TPair<FVector, FVector>> Hamlet = bCorner ? TArray<TPair<FVector, FVector>>{
			{FVector(-1130.0, 60.0, 110.0), FVector(-535.0, 30.0, 100.0)}, {FVector(-990.0, 860.0, 110.0), FVector(-535.0, 150.0, 100.0)}, {FVector(-1800.0, 130.0, 120.0), FVector(505.0, 10.0, 100.0)},
			{FVector(-1540.0, -70.0, 130.0), FVector(505.0, -60.0, 100.0)}, {FVector(-1960.0, -1000.0, 280.0), FVector(-460.0, 150.0, 100.0)}, {FVector(-1240.0, -760.0, 120.0), FVector(520.0, -165.0, 100.0)}} :
		TArray<TPair<FVector, FVector>>{
			{FVector(-1060.0, 10.0, 110.0), FVector(-440.0, 40.0, 100.0)}, {FVector(-757.0, 822.0, 110.0), FVector(-516.0, 74.0, 100.0)}, {FVector(-1462.0, -76.0, 130.0), FVector(498.0, -38.0, 100.0)},
			{FVector(-1890.0, -900.0, 250.0), FVector(300.0, 60.0, 100.0)}, {FVector(-1180.0, -1010.0, 240.0), FVector(420.0, -60.0, 100.0)}, {FVector(-150.0, -1010.0, 200.0), FVector(-300.0, 60.0, 100.0)}};
	const TArray<TPair<FVector, FVector>> Places = bVillage ? Hamlet : bCave ? Hollow : bStairs ? Flight : bCorner ? Corners : bValley ? TArray<TPair<FVector, FVector>>{
			{FVector(1340.0, -1400.0, -160.0), FVector(300.0, 60.0, 100.0)}, {FVector(1800.0, -1700.0, -150.0), FVector(500.0, -120.0, 100.0)}, {FVector(1700.0, -2620.0, -150.0), FVector(480.0, 60.0, 100.0)},
			{FVector(1330.0, -2880.0, 0.0), FVector(-420.0, 60.0, 100.0)}, {FVector(1160.0, -2900.0, 270.0), FVector(-520.0, -120.0, 100.0)}, {FVector(2500.0, -1300.0, -80.0), FVector(-200.0, 180.0, 100.0)}} :
		bTiny ? TArray<TPair<FVector, FVector>>{
			{FVector(1355.0, 1300.0, 100.0), FVector(-300.0, 100.0, 0.0)}, {FVector(870.0, 1550.0, 100.0), FVector(-150.0, -80.0, 0.0)}, {FVector(1800.0, 1650.0, 100.0), FVector(100.0, 60.0, 0.0)},
			{FVector(400.0, 2300.0, 100.0), FVector(-540.0, 100.0, 0.0)}, {FVector(2350.0, 2300.0, 100.0), FVector(-430.0, -120.0, 0.0)}, {FVector(1355.0, 900.0, 100.0), FVector(200.0, 200.0, 0.0)}} :
		TArray<TPair<FVector, FVector>>{
			{FVector(900.0, 0.0, 100.0), FVector(-420.0, 60.0, 100.0)}, {FVector(-700.0, 500.0, 100.0), FVector(-200.0, -100.0, 100.0)}, {FVector(2200.0, -600.0, 100.0), FVector(300.0, 60.0, 100.0)},
			{FVector(1750.0, -560.0, 100.0), FVector(500.0, -120.0, 100.0)}, {FVector(1250.0, 650.0, 100.0), FVector(480.0, 130.0, 100.0)}, {FVector(2280.0, 0.0, 100.0), FVector(-520.0, 0.0, 100.0)}};
	constexpr int32 Turns = 8;
	StepTime += DeltaTime;
	const int32 Place = Step / Turns, Turn = Step % Turns;
	if (!Places.IsValidIndex(Place))
	{
		Finish(true, TEXT("semua sudut difoto"));
		return;
	}
	ACharacter* People[] = {House->Damar.Get(), House->Kirana.Get()};
	for (int32 Who = 0; Who < 2; ++Who)
	{
		if (!bPlaced)
		{
			// Di pojok lembah, Kirana memutar kameranya di loteng. Di bagian Sup, di gudang bawah.
			House->bAttic = bValley && bCorner;
			House->bCellar = bUnder && bCorner;
			const FVector Spot = Who == 0 ? Places[Place].Key : bStairs ? UHouseStateSubsystem::StairsOrigin + Places[Place].Value : House->bAttic ? UHouseStateSubsystem::AtticOrigin + Places[Place].Value : House->bCellar ? UHouseStateSubsystem::CellarOrigin + Places[Place].Value : bTiny ? UHouseStateSubsystem::GiantOrigin + Places[Place].Value * 10.0 + FVector(0.0, 0.0, 100.0) : UHouseStateSubsystem::InteriorOrigin + Places[Place].Value;
			People[Who]->GetCharacterMovement()->StopMovementImmediately();
			People[Who]->SetActorLocation(Spot, false, nullptr, ETeleportType::TeleportPhysics);
		}
		if (AController* Owning = People[Who]->GetController())
		{
			Owning->SetControlRotation(FRotator(-14.0, Turn * 360.0 / Turns, 0.0));
		}
	}
	bPlaced = true;
	if (StepTime > 0.9)
	{
		Shot(FString::Printf(TEXT("p%d_%03d"), Place, Turn * 360 / Turns));
	}
	if (StepTime > 1.0)
	{
		++Step;
		StepTime = 0.0;
		bPlaced = Step % Turns != 0;
	}
}
