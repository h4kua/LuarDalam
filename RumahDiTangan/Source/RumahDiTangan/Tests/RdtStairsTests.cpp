#include "Misc/AutomationTest.h"
#include "RdtEffort.h"
#include "RdtStairsRules.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	constexpr EAutomationTestFlags StairFlags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	constexpr double Gravity = 980.0;

	void RunStairs(FStairSim& Sim, const FStairInput& Input, double Seconds, double Fps = 60.0)
	{
		for (double Time = 0.0; Time < Seconds; Time += 1.0 / Fps)
		{
			Sim.Advance(1.0 / Fps, Input);
		}
	}

	double Rise(double Speed) { return Speed * Speed / (2.0 * Gravity); }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtStairLiftTest, "Rdt.Tangga.LompatBareng", StairFlags)
bool FRdtStairLiftTest::RunTest(const FString&)
{
	FStairSim Sim;
	TestEqual(TEXT("sendirian: lompatan biasa"), Sim.GetLift(), FStairSim::Plain);
	FStairInput Hop;
	Hop.bHop = true;
	RunStairs(Sim, Hop, 0.3);
	TestEqual(TEXT("dibarengi: lompatan tinggi"), Sim.GetLift(), FStairSim::Shared);
	RunStairs(Sim, FStairInput(), 0.2);
	TestEqual(TEXT("terlambat sedikit masih boleh"), Sim.GetLift(), FStairSim::Shared);
	RunStairs(Sim, FStairInput(), 0.2);
	TestEqual(TEXT("terlalu terlambat tidak"), Sim.GetLift(), FStairSim::Plain);
	FStairInput Bounce;
	Bounce.bBounce = true;
	RunStairs(Sim, Bounce, 0.1);
	TestEqual(TEXT("dari kasur: paling tinggi"), Sim.GetLift(), FStairSim::Mega);
	TestEqual(TEXT("yang lompat duluan disusulkan"), FStairSim::CatchUp(100.0, 0.2, FStairSim::Shared), 280.0);
	TestEqual(TEXT("terlalu duluan tidak"), FStairSim::CatchUp(100.0, 0.4, FStairSim::Shared), 100.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtBedBounceTest, "Rdt.Tangga.PantulanKasur", StairFlags)
bool FRdtBedBounceTest::RunTest(const FString&)
{
	TestEqual(TEXT("injakan pertama: penuh"), FStairSim::GetBounce(250.0, true, 10.0), FStairSim::BedJump);
	TestEqual(TEXT("menolak tepat waktu: penuh"), FStairSim::GetBounce(330.0, false, 0.1), FStairSim::BedJump);
	TestEqual(TEXT("melangkah naik pelan: tidak memantul"), FStairSim::GetBounce(60.0, true, 10.0), 0.0);
	// Didiamkan, pantulannya harus berhenti sendiri dalam beberapa kali.
	int32 Count = 0;
	for (double Speed = FStairSim::BedJump; Speed > 0.0 && Count < 20; ++Count)
	{
		Speed = FStairSim::GetBounce(Speed, false, 10.0);
	}
	TestTrue(TEXT("berhenti sendiri"), Count <= 4);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtStairHeightsTest, "Rdt.Tangga.TinggiPijakan", StairFlags)
bool FRdtStairHeightsTest::RunTest(const FString&)
{
	using namespace RdtStairs;
	// Yang harus bisa sendirian: paling tinggi 80 persen dari lompatan biasa. Yang butuh berdua: kurangnya paling sedikit 15 cm kalau sendirian.
	auto Alone = [this](const TCHAR* What, double Up) { TestTrue(What, Up < Rise(FStairSim::Plain) * 0.8); };
	auto Together = [this](const TCHAR* What, double Up, double Speed, double Below) { TestTrue(What, Up > Rise(Below) + 15.0 && Up < Rise(Speed) - 20.0); };
	Alone(TEXT("anak tangga ke potongan 1"), Pieces[0].Y - 90.0);
	Alone(TEXT("potongan 1 ke 2"), Pieces[1].Y - Pieces[0].Y - StepRise);
	Alone(TEXT("potongan 2 ke 3"), Pieces[2].Y - Pieces[1].Y - StepRise);
	Together(TEXT("ke bordes pertama"), Landings[0].Top - Pieces[2].Y - StepRise, FStairSim::Shared, FStairSim::Plain);
	Together(TEXT("keranjang ke rak"), Shelf.Max.Z - BasketTop, FStairSim::Shared, FStairSim::Plain);
	Together(TEXT("rak ke bordes kedua"), Landings[1].Top - Shelf.Max.Z, FStairSim::Shared, FStairSim::Plain);
	Together(TEXT("bordes kedua ke lampu"), Lamp.Z - Landings[1].Top, FStairSim::Mega, FStairSim::Shared);
	Alone(TEXT("lampu ke potongan 4"), Pieces[3].Y - Lamp.Z);
	Alone(TEXT("potongan 4 ke 5"), Pieces[4].Y - Pieces[3].Y - StepRise);
	Together(TEXT("ke bordes atas"), Landings[2].Top - Pieces[4].Y - StepRise, FStairSim::Shared, FStairSim::Plain);
	// Damar menggendong rumah.
	Alone(TEXT("tanah ke peti"), Crate.Max.Z);
	Alone(TEXT("peti ke meja"), Table.Max.Z - Crate.Max.Z);
	Alone(TEXT("laci ke kasur"), Bed.Max.Z - Drawers.Max.Z);
	TestTrue(TEXT("tanah langsung ke meja tidak bisa"), Table.Max.Z > Rise(FStairSim::Plain) + 15.0);
	TestTrue(TEXT("bibir kasur tidak bisa dari tanah"), Ledge.Max.Z > Rise(FStairSim::Plain) + 10.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtStairBasketTest, "Rdt.Tangga.KeranjangDanLampu", StairFlags)
bool FRdtStairBasketTest::RunTest(const FString&)
{
	double Ends[2] = {};
	for (int32 Index = 0; Index < 2; ++Index)
	{
		FStairSim Sim;
		FStairInput Leaning;
		Leaning.Tilt = -3.0;
		RunStairs(Sim, Leaning, 2.0, Index ? 24.0 : 144.0);
		TestEqual(TEXT("goyangan kecil tidak menggeser keranjang"), Sim.Basket, RdtStairs::BasketFrom);
		Leaning.Tilt = -14.0;
		RunStairs(Sim, Leaning, 1.0, Index ? 24.0 : 144.0);
		const double Alone = RdtStairs::BasketFrom - Sim.Basket;
		TestTrue(TEXT("tanpa ditarik cuma merayap"), Alone > 20.0 && Alone < 62.0);
		for (int32 Tug = 0; Tug < 4; ++Tug)
		{
			Sim.Pull();
			RunStairs(Sim, Leaning, 0.5, Index ? 24.0 : 144.0);
		}
		Ends[Index] = Sim.Basket;
		TestTrue(TEXT("ditarik bareng jauh lebih cepat"), RdtStairs::BasketFrom - Sim.Basket - Alone > 190.0);
		RunStairs(Sim, Leaning, 9.0, Index ? 24.0 : 144.0);
		TestEqual(TEXT("berhenti di ujung kawat"), Sim.Basket, RdtStairs::BasketTo);
		FStairInput Move;
		Move.bMoving = true;
		RunStairs(Sim, Move, 2.0);
		TestTrue(TEXT("Damar bergerak, lampunya berayun"), Sim.Sway > 0.95);
		RunStairs(Sim, FStairInput(), 2.2);
		TestTrue(TEXT("Damar diam, lampunya reda"), Sim.Sway < 0.05);
	}
	TestTrue(TEXT("sama cepat di fps berapa pun"), FMath::Abs(Ends[0] - Ends[1]) < 18.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtStairHenTest, "Rdt.Tangga.GiringMbokJum", StairFlags)
bool FRdtStairHenTest::RunTest(const FString&)
{
	using EMood = FHenLure::EMood;
	auto Wait = [](FHenLure& Hen, double Seconds) { for (double Time = 0.0; Time < Seconds; Time += 1.0 / 60.0) { Hen.Advance(1.0 / 60.0); } };
	FHenLure Hen;
	Hen.Drop(Hen.Nest + FVector2D(-FHenLure::Sees - 20.0, 0.0));
	Wait(Hen, 2.0);
	TestTrue(TEXT("jagung yang jauh tidak membangunkannya"), Hen.Mood == EMood::Asleep);
	Hen = FHenLure();
	Hen.Drop(Hen.Nest + FVector2D(-70.0, 0.0));
	Wait(Hen, 0.8);
	TestTrue(TEXT("yang dekat iya"), Hen.Mood == EMood::Chasing);
	Wait(Hen, 6.0);
	TestTrue(TEXT("jejaknya habis, ia pulang tidur"), Hen.Lost > 0 && (Hen.Mood == EMood::Going || Hen.Mood == EMood::Asleep));
	Wait(Hen, 4.0);
	TestTrue(TEXT("sampai di batang lagi"), Hen.Mood == EMood::Asleep && Hen.GetAway() < 1.0);
	Hen.Drop(Hen.Nest + FVector2D(0.0, FHenLure::Sees + 40.0));
	Wait(Hen, FHenLure::Stale + 0.5);
	TestEqual(TEXT("jagung yang ditinggal diambil burung gereja"), Hen.Crumbs.Num(), 0);
	int32 Dropped = 0;
	for (double Time = 0.0; Time < 14.0 && Hen.Mood != EMood::Free; Time += 0.6)
	{
		// Damar selangkah di depan paruhnya, Kirana menjatuhkan satu biji tiap 0,6 detik.
		Hen.Drop(Hen.Spot + FVector2D(-80.0, 0.0));
		++Dropped;
		Wait(Hen, 0.6);
	}
	TestTrue(TEXT("jejak yang rapat membawanya pergi"), Hen.Mood == EMood::Free);
	TestTrue(TEXT("butuh beberapa dorongan, bukan satu"), Dropped >= 5);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtEffortTest, "Rdt.Porsi.SamaRepot", StairFlags)
bool FRdtEffortTest::RunTest(const FString&)
{
	FRdtEffort Effort;
	FRdtInput Walk, Rest, Hold;
	Walk.Move = FVector2D(1.0, 0.0);
	Hold.bGrip = true;
	for (int32 Frame = 0; Frame < 600; ++Frame)
	{
		Effort.Note(0, Walk, 0.01);
		Effort.Note(1, Frame < 300 ? Walk : Frame < 400 ? Hold : Rest, 0.01);
	}
	TestTrue(TEXT("Kirana setengah sibuk Damar"), FMath::IsNearlyEqual(Effort.GetBalance(), 0.5, 0.01));
	TestTrue(TEXT("menganggur dua detik"), FMath::IsNearlyEqual(Effort.Shares[1].LongestIdle, 2.0, 0.05));
	TestTrue(TEXT("berpegangan dihitung terpisah"), FMath::IsNearlyEqual(Effort.Shares[1].Holding, 1.0, 0.05));
	// Mengetuk tiap 0,4 detik sama repotnya dengan berjalan terus.
	FRdtEffort Tapping;
	FRdtInput Tap;
	Tap.bInteract = true;
	for (int32 Frame = 0; Frame < 600; ++Frame)
	{
		Tapping.Note(0, Walk, 0.01);
		Tapping.Note(1, Frame % 40 < 8 ? Tap : Rest, 0.01);
	}
	TestTrue(TEXT("mengetuk juga kerja"), Tapping.GetBalance() > 0.97);
	return true;
}

#endif
