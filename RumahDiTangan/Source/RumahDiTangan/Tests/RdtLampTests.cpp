#include "Misc/AutomationTest.h"
#include "RdtLampRules.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtLampTest, "Rdt.Lampu.Mengenali", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FRdtLampTest::RunTest(const FString&)
{
	const FVector Offs[FLampSim::Count] = {FVector(20000.0, 8000.0, -500.0), FVector(-1500.0, 15000.0, -4700.0), FVector(-19000.0, 12500.0, -3000.0)};
	TestEqual(TEXT("menghadap pohon"), FLampSim::Pick(Offs[0], Offs), int32(FLampSim::Tree));
	TestEqual(TEXT("menghadap ke belakang"), FLampSim::Pick(FVector(0.0, -1.0, 0.0), Offs), -1);
	FLampSim Sim;
	TestEqual(TEXT("tidak mengintip"), Sim.Advance(5.0, 0), -1);
	TestEqual(TEXT("belum ada yang ditemukan"), Sim.GetFound(), 0);
	Sim.bPeer = true;
	TestEqual(TEXT("sekilas saja belum cukup"), Sim.Advance(0.8, 0), -1);
	Sim.Advance(0.1, -1);
	TestEqual(TEXT("mulai lagi sesudah lepas"), Sim.Advance(0.8, 0), -1);
	TestEqual(TEXT("ditahan cukup lama"), Sim.Advance(0.5, 0), int32(FLampSim::Tree));
	TestEqual(TEXT("yang sudah dikenali tidak dihitung lagi"), Sim.Advance(5.0, 0), -1);
	for (int32 Step = 0; Step < 400; ++Step)
	{
		Sim.Pan(FVector2D(1.0, 1.0));
	}
	// Dari halaman, jarak terdekat antara dua lampu 52 derajat. Kirana tidak boleh bisa pindah lampu sendirian.
	TestTrue(TEXT("jangkauan Kirana sempit"), 2.0 * FLampSim::PanSide + 2.0 * FLampSim::Near < 52.0 && Sim.View.X <= FLampSim::PanSide);
	Sim.Advance(FLampSim::Long, 1);
	Sim.Advance(FLampSim::Long, 2);
	TestTrue(TEXT("selesai"), Sim.IsDone());
	return true;
}

#endif
