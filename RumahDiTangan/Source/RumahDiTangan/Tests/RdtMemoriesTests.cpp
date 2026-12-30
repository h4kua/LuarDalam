#include "Misc/AutomationTest.h"
#include "RdtMemories.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	constexpr EAutomationTestFlags MemoryFlags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	/** Mengayun searah gerak selama sekian detik. */
	FSwingSim Swing(double Seconds, double Fps)
	{
		FSwingSim Sim;
		for (double Time = 0.0; Time < Seconds; Time += 1.0 / Fps)
		{
			Sim.Advance(Sim.Speed >= 0.0 ? 1.0 : -1.0, false, 1.0 / Fps);
		}
		return Sim;
	}

	/** Berjalan menuju tujuan dengan kecepatan tertentu. */
	template <typename T>
	void Approach(T& Pos, const T& Goal, double Speed, double Dt)
	{
		const T Way = Goal - Pos;
		const double Far = Way.Size();
		Pos = Far <= Speed * Dt ? Goal : Pos + Way * (Speed * Dt / Far);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtSwingTest, "Rdt.Kenangan.Ayunan", MemoryFlags)
bool FRdtSwingTest::RunTest(const FString&)
{
	double Highest = 0.0, Reached = -1.0;
	FSwingSim Sim;
	for (double Time = 0.0; Time < 30.0; Time += 1.0 / 60.0)
	{
		Sim.Advance(Sim.Speed >= 0.0 ? 1.0 : -1.0, false, 1.0 / 60.0);
		Highest = FMath::Max(Highest, FMath::Abs(Sim.Angle));
		if (Reached < 0.0 && Sim.Angle > FSwingSim::ReachAngle)
		{
			Reached = Time;
		}
	}
	TestTrue(FString::Printf(TEXT("sampai ke menara dalam 25 detik (%.1f)"), Reached), Reached > 2.0 && Reached < 25.0);
	TestTrue(TEXT("tidak melewati batas"), Highest <= FSwingSim::MaxAngle + 0.01);
	const double Held = Sim.Angle;
	for (int32 Step = 0; Step < 300; ++Step)
	{
		Sim.Advance(1.0, true, 1.0 / 60.0);
	}
	TestEqual(TEXT("ditahan berarti berhenti di situ juga"), Sim.Angle, Held, 1.6);
	const double Still = Sim.Angle;
	Sim.Advance(1.0, true, 1.0);
	TestEqual(TEXT("dan tetap diam"), Sim.Angle, Still, 1e-6);
	// Pemain yang iramanya meleset tetap sampai, hanya lebih lama.
	for (const double Half : {0.8, 2.0, 1000.0})
	{
		FSwingSim Off;
		double When = 0.0;
		while (Off.Angle < FSwingSim::ReachAngle && When < 60.0)
		{
			Off.Advance(FMath::Fmod(When, Half * 2.0) < Half ? 1.0 : -1.0, false, 1.0 / 60.0);
			When += 1.0 / 60.0;
		}
		TestTrue(FString::Printf(TEXT("balik tiap %.1f detik tetap sampai (%.0f)"), Half, When), When < 45.0);
	}
	TestTrue(TEXT("sama di 30 dan 144 fps"), FMath::Abs(Swing(12.0, 30.0).Angle - Swing(12.0, 144.0).Angle) < 2.5);
	TestTrue(TEXT("piring naik di kedua ujung"), FSwingSim::PlateAt(17.0).Z > FSwingSim::PlateAt(0.0).Z + 5.0);
	TestTrue(TEXT("piring ke X+ saat sudutnya positif"), FSwingSim::PlateAt(10.0).X > FSwingSim::PlateAt(0.0).X);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtWellTest, "Rdt.Kenangan.Sumur", MemoryFlags)
bool FRdtWellTest::RunTest(const FString&)
{
	FWellSim Open;
	double Highest = 0.0;
	for (double Time = 0.0; Time < 90.0; Time += 1.0 / 60.0)
	{
		Open.Advance(true, 1.0 / 60.0);
		Highest = FMath::Max(Highest, Open.Level);
	}
	TestTrue(FString::Printf(TEXT("tanpa sumbat tidak pernah penuh (%.0f)"), Highest), Highest < 45.0 && Open.Sail < 0.01);

	FWellSim Sim;
	Sim.bPlugged = true;
	double Time = 0.0;
	while (Sim.Sail < 1.0 && Time < 120.0)
	{
		Sim.Advance(true, 1.0 / 60.0);
		Time += 1.0 / 60.0;
	}
	TestTrue(FString::Printf(TEXT("perahu merapat dalam 60 detik (%.1f)"), Time), Time < 60.0);
	TestTrue(TEXT("air tidak melewati bendungan"), Sim.Level <= RdtGiant::Dam.Top);
	TestTrue(TEXT("perahu setinggi air"), FMath::Abs(Sim.GetBoat().Z - Sim.Level) < 6.0);
	const double Before = Sim.Level;
	for (int32 Step = 0; Step < 600; ++Step)
	{
		Sim.Advance(false, 1.0 / 60.0);
	}
	TestTrue(TEXT("merembes pelan, jadi Kirana sempat turun"), Sim.Level < Before && Sim.Level > 50.0 && Sim.Sail > 0.99);
	Sim.bDone = true;
	for (int32 Step = 0; Step < 900; ++Step)
	{
		Sim.Advance(false, 1.0 / 60.0);
	}
	TestTrue(TEXT("sesudah selesai airnya surut"), Sim.Level < 1.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtRailTest, "Rdt.Kenangan.Sepeda", MemoryFlags)
bool FRdtRailTest::RunTest(const FString&)
{
	FRailSim Sim;
	for (int32 Step = 0; Step < 60 * 40; ++Step)
	{
		Sim.Advance(1.0, false, 1.0 / 60.0);
	}
	TestTrue(FString::Printf(TEXT("tanpa bel tertahan di palang (%.0f)"), Sim.Along), Sim.bBlocked && FMath::Abs(Sim.Along - FRailSim::GateAt) < 25.0);
	double Time = 0.0;
	while (Sim.Along < FRailSim::GetLength() - 0.5 && Time < 60.0)
	{
		Sim.Advance(1.0, Sim.Along < FRailSim::GateAt + 30.0, 1.0 / 60.0);
		Time += 1.0 / 60.0;
	}
	TestTrue(FString::Printf(TEXT("dengan bel sampai ke rak (%.1f detik)"), Time), Time < 40.0);
	FRailSim Empty = Sim;
	double Back = 0.0;
	while (Empty.Along > 0.0 && Back < 60.0)
	{
		Empty.Advance(0.0, false, 1.0 / 60.0, true);
		Back += 1.0 / 60.0;
	}
	TestTrue(FString::Printf(TEXT("mobil kosong pulang dalam %.1f detik"), Back), Back < 14.0);
	const FVector End = FRailSim::At(FRailSim::GetLength()).GetLocation();
	TestTrue(TEXT("ujung rel setinggi rak"), FMath::Abs(End.Z - RdtGiant::Shelf.Top) < 6.0);
	double Jump = 0.0;
	for (double Along = 1.0; Along < FRailSim::GetLength(); Along += 1.0)
	{
		Jump = FMath::Max(Jump, FVector::Dist(FRailSim::At(Along).GetLocation(), FRailSim::At(Along - 1.0).GetLocation()));
	}
	TestTrue(FString::Printf(TEXT("relnya tidak putus (%.2f)"), Jump), Jump < 1.3);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtHerdTest, "Rdt.Kenangan.Ayam", MemoryFlags)
bool FRdtHerdTest::RunTest(const FString&)
{
	FMusicSim Music;
	for (int32 Step = 0; Step < 200; ++Step)
	{
		TestTrue(TEXT("bilah menyala selalu ada"), Music.Next >= 0 && Music.Next < RdtGiant::Bars);
		const int32 Was = Music.Next;
		if (!Music.Step(Was) || Music.Next == Was)
		{
			AddError(TEXT("bilah yang benar tidak diterima, atau tidak berpindah"));
			break;
		}
	}
	TestTrue(TEXT("lagu ada batasnya"), Music.Left <= FMusicSim::LongestSong);
	TestFalse(TEXT("bilah yang salah"), Music.Step((Music.Next + 1) % RdtGiant::Bars));

	FHerdSim Quiet;
	for (int32 Step = 0; Step < 60 * 40; ++Step)
	{
		Quiet.Advance(Quiet.Hens[0].Pos, false, 1.0 / 60.0);
	}
	TestEqual(TEXT("tanpa lagu tidak ada yang masuk"), Quiet.CountInside(), 0);

	FHerdSim Sim;
	FVector2D Leader(1355.0, 1050.0);
	double Time = 0.0;
	while (Sim.CountInside() < FHerdSim::Count && Time < 150.0)
	{
		const FHerdSim::FHen* Lost = nullptr;
		for (const FHerdSim::FHen& Hen : Sim.Hens)
		{
			if (Hen.Climb < 0.0 && FVector2D::Distance(Hen.Pos, Leader) > 420.0)
			{
				Lost = &Hen;
			}
		}
		Approach(Leader, Lost ? Lost->Pos : FVector2D(1890.0, 1650.0), 350.0, 1.0 / 60.0);
		Sim.Advance(Leader, true, 1.0 / 60.0);
		Time += 1.0 / 60.0;
	}
	TestTrue(FString::Printf(TEXT("tiga ayam masuk kandang (%.0f detik)"), Time), Time < 90.0);
	return true;
}

namespace
{
	/** Dua pemain yang cukup becus: bereaksi sesudah seperempat detik, dan memakai kecepatan jalan sebenarnya. */
	struct FBossPlayers
	{
		bool bDamar = true, bKirana = true;
		double Dodge = 1.0;
		double DamarBusy = 0.0, KiranaBusy = 0.0;

		void Play(const FOyenSim& Sim, FOyenInput& Input, double Dt)
		{
			const FVector2D Before = Input.Damar;
			const FVector Feet = Input.Kirana;
			Input.bPoke = Input.bPet = false;
			Input.bMusic = bKirana && Sim.Phase == FOyenSim::Home;
			Input.Tilt = FVector2D::ZeroVector;
			Input.Steer = bDamar ? FMath::Clamp(-1.6 * (Sim.Lean + 0.45 * Sim.LeanSpeed), -1.0, 1.0) : 0.0;
			if (bDamar)
			{
				MoveDamar(Sim, Input, Dt);
			}
			if (bKirana)
			{
				MoveKirana(Sim, Input, Dt);
			}
			DamarBusy += (FVector2D::Distance(Before, Input.Damar) > 0.01 || FMath::Abs(Input.Steer) > 0.1 || !Input.Tilt.IsNearlyZero() || Input.bPet) ? Dt : 0.0;
			KiranaBusy += (FVector::Dist(Feet, Input.Kirana) > 0.001 || Input.bPoke || Input.bMusic) ? Dt : 0.0;
		}

		void MoveDamar(const FOyenSim& Sim, FOyenInput& Input, double Dt)
		{
			switch (Sim.Mood)
			{
			case EOyen::Chasing:
			case EOyen::Swiping:
			case EOyen::Hooked:
			{
				// Berlari mengelilingi kebun. Begitu sasarannya terkunci, berbelok ke samping.
				const FVector2D Center(1500.0, 1650.0), Out = (Input.Damar - Center).GetSafeNormal();
				FVector2D Way = Out.GetRotated(90.0) + Out * FMath::Clamp((480.0 - FVector2D::Distance(Input.Damar, Center)) / 200.0, -1.0, 1.0);
				if (Sim.Mood == EOyen::Swiping && Sim.Time > FOyenSim::SwipeLock + 0.25)
				{
					Dodge = Sim.Time < FOyenSim::SwipeLock + 0.25 + Dt ? -Dodge : Dodge;
					Way = Way.GetRotated(80.0 * Dodge);
				}
				Input.Damar = RdtGarden::KeepClear(Input.Damar + Way.GetSafeNormal() * FOyenSim::Flee * Dt, 30.0);
				break;
			}
			case EOyen::Ticklish:
				Approach(Input.Damar, Sim.Pos, FVector2D::Distance(Input.Damar, Sim.Pos) > Sim.GetPetReach() - 10.0 ? 350.0 : 0.0, Dt);
				Input.bPet = Sim.CanPet(Input.Damar) && Sim.IsPetReady();
				break;
			case EOyen::Crouching:
			case EOyen::Pouncing:
				if (Sim.IsLocked())
				{
					Input.Damar = RdtGarden::KeepClear(Input.Damar + (Sim.LeapTo - Sim.LeapFrom).GetSafeNormal().GetRotated(90.0) * FOyenSim::Flee * Dt, 30.0);
				}
				break;
			case EOyen::Stalking:
				Approach(Input.Damar, FVector2D(1400.0, 1620.0), FOyenSim::Flee, Dt);
				break;
			case EOyen::Peeking:
				Input.Tilt.X = Sim.Kick >= 0.0 ? 0.0 : FMath::Clamp((FMath::Clamp(RdtGiant::WindowX[Sim.Window], FOyenSim::BallMin, FOyenSim::BallMax) - Sim.Ball) * 0.28 - Sim.BallSpeed * 0.35, -20.0, 20.0);
				break;
			case EOyen::Following:
			case EOyen::Sulking:
				Approach(Input.Damar, FVector2D::Distance(Sim.Pos, Input.Damar) > 150.0 ? Sim.Pos : FVector2D(RdtGarden::Box), 220.0, Dt);
				break;
			default:
				break;
			}
		}

		void MoveKirana(const FOyenSim& Sim, FOyenInput& Input, double Dt)
		{
			Input.Kirana.Z = 0.0;
			for (const FOyenSim::FDrop& Item : Sim.Drops)
			{
				if (Item.Left > 0.0 && Item.Left < FOyenSim::DropFall - 0.25 && FVector2D::Distance(FVector2D(Input.Kirana), Item.Spot) < 13.5)
				{
					const FVector Away = (Input.Kirana - FVector(Item.Spot, Input.Kirana.Z)).GetSafeNormal(1.0e-8, FVector::RightVector);
					Approach(Input.Kirana, FVector(Item.Spot, 0.0) + Away * 14.0, 43.0, Dt);
					return;
				}
			}
			switch (Sim.Mood)
			{
			case EOyen::Swiping:
				// Menyingkir dari jalur sapuannya.
				Approach(Input.Kirana, FVector(Input.Kirana.X, Input.Kirana.Y > 20.0 ? -30.0 : 85.0, 0.0), 43.0, Dt);
				break;
			case EOyen::Hooked:
				Input.Kirana.Z = Sim.Time < FOyenSim::RakeTime ? 8.0 : 0.0;
				Approach(Input.Kirana, FVector(Sim.Paw.X, Sim.Paw.Y, 0.0), Sim.Time < FOyenSim::RakeTime ? 0.0 : 43.0, Dt);
				Input.bPoke = Sim.CanPoke(Input.Kirana);
				break;
			case EOyen::Aiming:
				Approach(Input.Kirana, Sim.Time < 1.4 ? FVector(-330.0, 70.0, 0.0) : FVector(-210.0, 75.0, 0.0), 43.0, Dt);
				break;
			case EOyen::Stuck:
			case EOyen::Ticklish:
				Approach(Input.Kirana, FVector(Sim.Paw.X, Sim.Paw.Y, 0.0), 43.0, Dt);
				Input.bPoke = Sim.CanPoke(Input.Kirana) && FMath::Fmod(Sim.Time, 0.25) < Dt;
				break;
			case EOyen::Peeking:
				Approach(Input.Kirana, FVector(Sim.Ball, FOyenSim::BallY + 13.0, 0.0), 43.0, Dt);
				Input.bPoke = Sim.CanKick(Input.Kirana) && Sim.IsBallAimed();
				break;
			default:
				break;
			}
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtOyenTest, "Rdt.Bos.OyenBisaDitenangkan", MemoryFlags)
bool FRdtOyenTest::RunTest(const FString&)
{
	constexpr double Dt = 1.0 / 60.0;
	FOyenSim Sim;
	Sim.Begin();
	FOyenInput Input;
	Input.Damar = FVector2D(1355.0, 1400.0);
	Input.Kirana = FVector(-300.0, 60.0, 0.0);
	FBossPlayers Pair;
	int32 Seen[40] = {};
	double Time = 0.0;
	while (Sim.Mood != EOyen::Asleep && Time < 420.0)
	{
		Pair.Play(Sim, Input, Dt);
		Sim.Advance(Input, Dt);
		Time += Dt;
		for (const EOyenEvent Event : Sim.Events)
		{
			++Seen[int32(Event)];
			if (Event == EOyenEvent::PhaseCling || Event == EOyenEvent::PhaseHunt || Event == EOyenEvent::PhaseHome)
			{
				AddInfo(FString::Printf(TEXT("babak %d mulai di detik %.0f"), Sim.Phase + 1, Time));
			}
		}
		Sim.Events.Reset();
	}
	const auto Of = [&Seen](EOyenEvent Event) { return Seen[int32(Event)]; };
	AddInfo(FString::Printf(TEXT("Oyen tidur sesudah %.0f detik: cubit %d dari %d sangkutan, elus %d, benang %d, kena Damar %d, kena Kirana %d, guling %d, direbut %d"), Time, Of(EOyenEvent::Pinched), Of(EOyenEvent::Hook),
		Of(EOyenEvent::Petted), Of(EOyenEvent::Bonk), Of(EOyenEvent::HitDamar), Of(EOyenEvent::HitKirana), Of(EOyenEvent::Topple), Of(EOyenEvent::Downed)));
	AddInfo(FString::Printf(TEXT("sibuk: Damar %.0f persen, Kirana %.0f persen"), 100.0 * Pair.DamarBusy / Time, 100.0 * Pair.KiranaBusy / Time));
	TestTrue(FString::Printf(TEXT("selesai dalam 7 menit, babak %d"), Sim.Phase), Sim.Mood == EOyen::Asleep);
	TestTrue(TEXT("cubitan cukup"), Of(EOyenEvent::Pinched) >= FOyenSim::HitsPerPhase);
	TestTrue(TEXT("elusan cukup"), Of(EOyenEvent::Petted) >= FOyenSim::HitsPerPhase * FOyenSim::StrokesNeeded);
	TestTrue(TEXT("benang cukup"), Of(EOyenEvent::Bonk) >= FOyenSim::HitsPerPhase);
	// Aturan pemilik: bosnya membuat keduanya sibuk, dan porsinya mirip.
	TestTrue(TEXT("Damar sibuk"), Pair.DamarBusy > 0.6 * Time);
	TestTrue(TEXT("Kirana sibuk"), Pair.KiranaBusy > 0.45 * Time);

	// Satu orang saja tidak cukup, di babak mana pun.
	for (const int32 Phase : {FOyenSim::Run, FOyenSim::Cling, FOyenSim::Hunt})
	{
		for (const bool bDamar : {true, false})
		{
			FOyenSim Alone;
			Alone.Begin();
			Alone.Phase = Phase;
			Alone.Mood = Phase == FOyenSim::Run ? EOyen::Chasing : Phase == FOyenSim::Cling ? EOyen::Aiming : EOyen::Stalking;
			FOyenInput One;
			One.Damar = FVector2D(1355.0, 1600.0);
			One.Kirana = FVector(-300.0, 60.0, 0.0);
			FBossPlayers Single;
			Single.bDamar = bDamar;
			Single.bKirana = !bDamar;
			int32 Downs = 0;
			for (double Clock = 0.0; Clock < 90.0; Clock += Dt)
			{
				Single.Play(Alone, One, Dt);
				Alone.Advance(One, Dt);
				Downs += Alone.Events.Contains(EOyenEvent::Downed);
				Alone.Events.Reset();
			}
			AddInfo(FString::Printf(TEXT("babak %d hanya %s: kemajuan %d, direbut %d kali"), Phase + 1, bDamar ? TEXT("Damar") : TEXT("Kirana"), (Alone.Phase - Phase) * FOyenSim::HitsPerPhase + Alone.Hits, Downs));
			TestEqual(TEXT("sendirian babaknya tidak selesai"), Alone.Phase, Phase);
			TestTrue(TEXT("yang ditinggal diam jadi celaka"), Downs > 0 || bDamar);
		}
	}

	// Oyen nemplok: yang tidak menahan guling, yang menahan dengan jeda manusia tidak pernah guling, tetapi tetap harus bekerja.
	for (const double Frame : {1.0 / 30.0, 1.0 / 60.0, 1.0 / 144.0})
	{
		for (const bool bSteers : {false, true})
		{
			FOyenSim Cat;
			Cat.Begin();
			Cat.Phase = FOyenSim::Cling;
			Cat.Mood = EOyen::Aiming;
			Cat.Roar = 0.0;
			FOyenInput Lone;
			TArray<double> Seen2;
			double Fell = -1.0, Worst = 0.0, Climbed = -1.0;
			for (double Clock = 0.0; Clock < 90.0 && Fell < 0.0; Clock += Frame)
			{
				Lone.Damar = Cat.Pos + FVector2D(60.0, 0.0);
				Seen2.Add(Cat.Lean + 0.2 * Cat.LeanSpeed);
				// Tombol, bukan stik: penuh atau lepas, dan mata pemain tertinggal seperempat detik.
				const double Late = Seen2[FMath::Max(0, Seen2.Num() - 1 - FMath::RoundToInt32(0.25 / Frame))];
				Lone.Steer = bSteers && FMath::Abs(Late) > 0.15 ? -FMath::Sign(Late) : 0.0;
				Climbed = Climbed < 0.0 && Cat.IsClinging() ? Clock : Climbed;
				Cat.Advance(Lone, Frame);
				Worst = FMath::Max(Worst, FMath::Abs(Cat.Lean));
				Fell = Cat.Events.Contains(EOyenEvent::Topple) ? Clock - Climbed : Fell;
				Cat.Events.Reset();
			}
			AddInfo(FString::Printf(TEXT("%.0f fps menahan %d: guling sesudah %.1f detik, oleng terjauh %.2f"), 1.0 / Frame, bSteers, Fell, Worst));
			if (bSteers)
			{
				TestTrue(TEXT("yang menahan tidak guling"), Fell < 0.0);
				TestTrue(TEXT("tetapi olengnya terasa"), Worst > 0.25);
			}
			else
			{
				TestTrue(TEXT("yang diam guling, dan sempat sadar dulu"), Fell > 0.9 && Fell < 6.0);
			}
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtReachTest, "Rdt.Bos.OyenTidakTersangkut", MemoryFlags)
bool FRdtReachTest::RunTest(const FString&)
{
	// Titik yang sudah dibebaskan harus benar-benar bebas. Dulu titik di antara bedeng didorong bolak-balik dan tetap di dalam.
	for (const double Radius : {18.0, 30.0, 60.0})
	{
		int32 Inside = 0;
		for (double X = 200.0; X <= 2510.0; X += 15.0)
		{
			for (double Y = 830.0; Y <= 2510.0; Y += 15.0)
			{
				const FVector2D Free = RdtGarden::KeepClear(FVector2D(X, Y), Radius);
				Inside += FVector2D::Distance(Free, RdtGarden::KeepClear(Free, Radius)) > 0.5;
			}
		}
		TestEqual(FString::Printf(TEXT("tidak ada kantong untuk badan %.0f"), Radius), Inside, 0);
	}
	// Dari mana pun Oyen mulai dan di mana pun Damar berdiri, cakarnya akhirnya menghantam. Kalau tidak, babaknya berhenti selamanya.
	for (int32 Hits = 0; Hits < 3; ++Hits)
	{
		int32 Tries = 0, Stalls = 0;
		double Longest = 0.0;
		for (double FromX = 300.0; FromX <= 2400.0; FromX += 230.0)
		{
			for (double FromY = 900.0; FromY <= 2450.0; FromY += 190.0)
			{
				for (double X = 230.0; X <= 2480.0; X += 150.0)
				{
					for (double Y = 860.0; Y <= 2480.0; Y += 135.0)
					{
						FOyenSim Sim;
						Sim.Begin();
						Sim.Phase = FOyenSim::Cling;
						Sim.Mood = EOyen::Aiming;
						Sim.Roar = 0.0;
						Sim.Hits = Hits;
						Sim.Pos = RdtGarden::KeepClear(FVector2D(FromX, FromY), 60.0);
						FOyenInput Input;
						Input.Damar = FVector2D(X, Y);
						double Clock = 0.0;
						for (; Clock < 25.0 && Sim.Mood == EOyen::Aiming; Clock += 1.0 / 20.0)
						{
							Input.Steer = FMath::Clamp(-1.6 * (Sim.Lean + 0.45 * Sim.LeanSpeed), -1.0, 1.0);
							Sim.Advance(Input, 1.0 / 20.0);
						}
						++Tries;
						Longest = FMath::Max(Longest, Clock);
						if (Sim.Mood == EOyen::Aiming && ++Stalls <= 5)
						{
							AddInfo(FString::Printf(TEXT("macet: Oyen dari (%.0f, %.0f) berhenti di (%.0f, %.0f), Damar (%.0f, %.0f)"), FromX, FromY, Sim.Pos.X, Sim.Pos.Y, X, Y));
						}
					}
				}
			}
		}
		AddInfo(FString::Printf(TEXT("kena %d: %d percobaan, macet %d, terlama %.1f detik"), Hits, Tries, Stalls, Longest));
		TestEqual(TEXT("tidak pernah macet"), Stalls, 0);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtPawTest, "Rdt.Bos.CakarMendaratTerjangkau", MemoryFlags)
bool FRdtPawTest::RunTest(const FString&)
{
	// Di mana pun Kirana berdiri, cakarnya tidak boleh mendarat di dalam menara ayunan, tangganya, atau lubang lantai.
	int32 Landed = 0;
	for (double X = -560.0; X <= 200.0; X += 20.0)
	{
		for (double Y = -190.0; Y <= 90.0; Y += 20.0)
		{
			FOyenSim Sim;
			Sim.Begin();
			Sim.Phase = FOyenSim::Cling;
			Sim.Mood = EOyen::Aiming;
			FOyenInput Input;
			Input.Damar = Sim.Pos + FVector2D(150.0, 0.0);
			Input.Kirana = FVector(X, Y, 0.0);
			for (double Clock = 0.0; Clock < 4.0 && Sim.Mood != EOyen::Stuck; Clock += 1.0 / 30.0)
			{
				Input.Steer = FMath::Clamp(-1.6 * (Sim.Lean + 0.45 * Sim.LeanSpeed), -1.0, 1.0);
				Sim.Advance(Input, 1.0 / 30.0);
			}
			Landed += Sim.Mood == EOyen::Stuck;
			for (const RdtGiant::FSpan& Solid : RdtGiant::Blocked)
			{
				if (Sim.Paw.X > Solid.X0 && Sim.Paw.X < Solid.X1 && Sim.Paw.Y > Solid.Y0 && Sim.Paw.Y < Solid.Y1)
				{
					AddError(FString::Printf(TEXT("Kirana (%.0f, %.0f): cakar di tempat yang tak terjangkau (%.0f, %.0f)"), X, Y, Sim.Paw.X, Sim.Paw.Y));
				}
			}
		}
	}
	TestEqual(TEXT("selalu mendarat"), Landed, 39 * 15);
	return true;
}

#endif

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtEscapeTest, "Rdt.Bos.DikejarDiHalaman", MemoryFlags)
bool FRdtEscapeTest::RunTest(const FString&)
{
	// Damar yang diam saja celaka, yang lari lurus kena sabetan, yang berbelok selamat. Panci memberi waktu untuk membuka gembok.
	for (const int32 Style : {0, 1, 2})
	{
		FOyenSim Cat;
		Cat.Pos = FVector2D(2600.0, 0.0);
		Cat.Prowl();
		FOyenInput Input;
		Input.Damar = FVector2D(1250.0, 130.0);
		int32 Struck = 0, Downs = 0;
		double Turned = 1.0, Caught = -1.0;
		FVector2D Way(-1.0, 0.0);
		for (double Clock = 0.0; Clock < 40.0; Clock += 1.0 / 60.0)
		{
			if (Style > 0)
			{
				if (Input.Damar.X < 100.0 || Input.Damar.X > 2500.0)
				{
					Way.X = Input.Damar.X < 100.0 ? 1.0 : -1.0;
				}
				FVector2D Now = Way;
				if (Style == 2 && Cat.Mood == EOyen::Swiping && Cat.Time > FOyenSim::SwipeLock + 0.25)
				{
					Now = FVector2D(Way.X * 0.2, Input.Damar.Y > 0.0 ? -1.0 : 1.0).GetSafeNormal();
				}
				Input.Damar += Now * FOyenSim::Flee / 60.0;
			}
			Cat.Advance(Input, 1.0 / 60.0);
			Struck += Cat.Events.Contains(EOyenEvent::HitDamar);
			Downs += Cat.Events.Contains(EOyenEvent::Downed);
			Caught = Caught < 0.0 && Struck > 0 ? Clock : Caught;
			Cat.Events.Reset();
		}
		AddInfo(FString::Printf(TEXT("cara %d: kena %d kali, direbut %d, pertama kena di detik %.1f"), Style, Struck, Downs, Caught));
		TestTrue(TEXT("yang berbelok lebih selamat"), Style == 2 ? Downs == 0 : Struck > 0);
	}

	FOyenSim Cat;
	Cat.Pos = FVector2D(1355.0, 300.0);
	Cat.Prowl();
	FEscapeSim Escape;
	Escape.bOn = true;
	Escape.Key = FEscapeSim::EKey::Held;
	Escape.ThrowPot(FVector::ZeroVector);
	FOyenInput Input;
	Input.Damar = FVector2D(1355.0, 660.0);
	bool bOpened = false, bStruck = false;
	for (double Clock = 0.0; Clock < 3.0 && !bOpened; Clock += 1.0 / 60.0)
	{
		Escape.bTurning = Clock > 0.5;
		bOpened = Escape.Advance(FVector(Input.Damar, 0.0), true, Cat, 1.0 / 60.0);
		Cat.Advance(Input, 1.0 / 60.0);
		bStruck |= Cat.Events.Contains(EOyenEvent::HitDamar);
		Cat.Events.Reset();
	}
	TestTrue(TEXT("satu panci cukup untuk satu gembok"), bOpened && !bStruck);
	return true;
}
