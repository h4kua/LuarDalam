// Uji jam cerita: maju terus, dan langitnya tidak pernah berganti sekaligus.
#include "Misc/AutomationTest.h"
#include "RdtChapters.h"
#include "RdtStory.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtSkyTest, "Rdt.Langit.TidakMelompat", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRdtSkyTest::RunTest(const FString& Parameters)
{
	// Urutan bagian yang dijalani pemain: jamnya cuma boleh maju.
	const EStoryBeat Order[] = {EStoryBeat::Genteng, EStoryBeat::Bertengkar, EStoryBeat::Tangga, EStoryBeat::Talang, EStoryBeat::Tempuran, EStoryBeat::Bak, EStoryBeat::Titipan, EStoryBeat::Sumber,
		EStoryBeat::Gorong, EStoryBeat::Balai, EStoryBeat::Angkot, EStoryBeat::Sup, EStoryBeat::Balon, EStoryBeat::Kecil, EStoryBeat::Bos, EStoryBeat::Selesai};
	double Last = 0.0;
	for (const EStoryBeat Beat : Order)
	{
		TestTrue(TEXT("jamnya maju"), FRdtStory::StartHour(Beat) > Last);
		Last = FRdtStory::StartHour(Beat);
	}
	// Terangnya berubah pelan, dan lampu langitnya cuma pindah tempat waktu gelap.
	FRdtAir Before = FRdtStory::AirAt(3.0);
	for (double Hour = 3.01; Hour <= 8.0; Hour += 0.01)
	{
		const FRdtAir Now = FRdtStory::AirAt(Hour);
		TestTrue(TEXT("terangnya tidak melompat"), FMath::Abs(Now.SunPower - Before.SunPower) < 0.4f && FMath::Abs(Now.Bias - Before.Bias) < 0.02f && FMath::Abs(Now.Sky - Before.Sky) < 0.05f);
		if (FMath::Abs(Now.SunTurn - Before.SunTurn) > 1.0)
		{
			TestTrue(TEXT("pindah waktu gelap"), Now.SunPower < 0.3f && Before.SunPower < 0.05f);
		}
		Before = Now;
	}
	return true;
}

#endif
