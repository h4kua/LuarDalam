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
	TestEqual(TEXT("ditahan berarti diam"), Sim.Angle, Held, 1e-9);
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtOyenTest, "Rdt.Bos.OyenBisaDitenangkan", MemoryFlags)
bool FRdtOyenTest::RunTest(const FString&)
{
	// Kedua pemain memakai kecepatan jalan sebenarnya: Damar 350 cm/detik, Kirana 43 cm rumah/detik.
	FOyenSim Sim;
	Sim.Begin();
	FOyenInput Input;
	Input.Damar = FVector2D(1355.0, 1400.0);
	Input.Kirana = FVector(-300.0, 100.0, 0.0);
	constexpr double Dt = 1.0 / 60.0;
	int32 Seen[16] = {};
	double Time = 0.0;
	while (Sim.Mood != EOyen::Asleep && Time < 300.0)
	{
		Input.bPoke = Input.bPet = false;
		Input.bMusic = Sim.Phase == 2;
		Input.Tilt = FVector2D::ZeroVector;
		Input.Steer = FMath::Clamp(-1.6 * (Sim.Lean + 0.45 * Sim.LeanSpeed), -1.0, 1.0);
		switch (Sim.Mood)
		{
		case EOyen::Aiming:
			Approach(Input.Kirana, Sim.Time < 1.4 ? FVector(-330.0, 70.0, 0.0) : FVector(-210.0, 75.0, 0.0), 43.0, Dt);
			break;
		case EOyen::Stuck:
			Approach(Input.Kirana, FVector(Sim.Paw.X, Sim.Paw.Y, 0.0), 43.0, Dt);
			Input.bPoke = Sim.CanPoke(Input.Kirana);
			break;
		case EOyen::Ticklish:
			Approach(Input.Damar, Sim.Pos, 350.0, Dt);
			Input.bPet = Sim.CanPet(Input.Damar);
			break;
		case EOyen::Crouching:
		case EOyen::Pouncing:
			Approach(Input.Damar, Input.Damar + (Sim.LeapTo - Sim.LeapFrom).GetSafeNormal().GetRotated(90.0) * 100.0, 350.0, Dt);
			break;
		case EOyen::Peeking:
			Approach(Input.Kirana, FVector(Sim.Ball, FOyenSim::BallY + 13.0, 0.0), 43.0, Dt);
			Input.Tilt.X = Sim.Kick >= 0.0 ? 0.0 : FMath::Clamp((FMath::Clamp(RdtGiant::WindowX[Sim.Window], FOyenSim::BallMin, FOyenSim::BallMax) - Sim.Ball) * 0.28 - Sim.BallSpeed * 0.35, -20.0, 20.0);
			Input.bPoke = Sim.CanKick(Input.Kirana) && Sim.IsBallAimed();
			break;
		case EOyen::Following:
		case EOyen::Sulking:
			Approach(Input.Damar, FVector2D::Distance(Sim.Pos, Input.Damar) > 150.0 ? Sim.Pos : FVector2D(RdtGarden::Box), 220.0, Dt);
			break;
		default:
			break;
		}
		Sim.Advance(Input, Dt);
		Time += Dt;
		for (const EOyenEvent Event : Sim.Events)
		{
			++Seen[int32(Event)];
		}
		Sim.Events.Reset();
	}
	AddInfo(FString::Printf(TEXT("Oyen tidur sesudah %.0f detik: hantam %d, kena Kirana %d, kelitik %d, elus %d, terkam %d, kena Damar %d, benang %d"), Time, Seen[int32(EOyenEvent::Slam)],
		Seen[int32(EOyenEvent::HitKirana)], Seen[int32(EOyenEvent::Tickled)], Seen[int32(EOyenEvent::Petted)], Seen[int32(EOyenEvent::Leap)], Seen[int32(EOyenEvent::HitDamar)], Seen[int32(EOyenEvent::Bonk)]));
	TestTrue(FString::Printf(TEXT("selesai dalam 5 menit, babak %d"), Sim.Phase), Sim.Mood == EOyen::Asleep);
	TestEqual(TEXT("elusan cukup"), Seen[int32(EOyenEvent::Petted)], FOyenSim::HitsPerPhase);
	TestEqual(TEXT("benang cukup"), Seen[int32(EOyenEvent::Bonk)], FOyenSim::HitsPerPhase);

	// Satu orang saja tidak cukup: Kirana menggelitik, tetapi Damar tidak pernah mengelus.
	FOyenSim Alone;
	Alone.Begin();
	FOyenInput One;
	One.Damar = FVector2D(400.0, 2400.0);
	One.Kirana = FVector(-300.0, 0.0, 0.0);
	for (double Clock = 0.0; Clock < 120.0; Clock += Dt)
	{
		One.Kirana = FVector(Alone.Paw.X, Alone.Paw.Y, 0.0);
		One.bPoke = Alone.CanPoke(One.Kirana);
		Alone.Advance(One, Dt);
		Alone.Events.Reset();
	}
	TestEqual(TEXT("sendirian tidak ada kemajuan"), Alone.Phase * 10 + Alone.Hits, 0);

	// Oyen nemplok: yang tidak menahan guling, yang menahan dengan jeda manusia tidak pernah guling, tetapi tetap harus bekerja.
	for (const double Frame : {1.0 / 30.0, 1.0 / 60.0, 1.0 / 144.0})
	{
		for (const bool bSteers : {false, true})
		{
			FOyenSim Cat;
			Cat.Begin();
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
