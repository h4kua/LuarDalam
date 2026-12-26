#include "Misc/AutomationTest.h"
#include "RdtMixer.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtMixerTest, "Rdt.Suara.TidakMenumpuk", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FRdtMixerTest::RunTest(const FString&)
{
	{
		FRdtMixer Mixer;
		int32 Heard = 0;
		for (int32 Index = 0; Index < 6; ++Index)
		{
			Heard += Mixer.Ask(TEXT("bentur_kayu1"), 1, 0.01 * Index, 0.4) > 0.0f;
		}
		TestEqual(TEXT("benturan yang menumpuk dibatasi"), Heard, FRdtMixer::MaxTiny);
		TestTrue(TEXT("sisi satunya tetap punya tempat"), Mixer.Ask(TEXT("bentur_kayu1"), -1, 0.07, 0.4) > 0.0f);
		TestTrue(TEXT("kabar penting selalu terdengar"), Mixer.Ask(TEXT("dapat"), 0, 0.08, 0.5) > 0.6f);
		TestEqual(TEXT("yang kecil diam tepat sesudah kabar penting"), Mixer.Ask(TEXT("derit_halus0"), -1, 0.1, 0.6), 0.0f);
		TestTrue(TEXT("langkah tidak pernah hilang"), Mixer.Ask(TEXT("langkah_kayu2"), 1, 0.11, 0.2) > 0.0f);
		TestTrue(TEXT("setelah sepi, terdengar lagi"), Mixer.Ask(TEXT("bentur_kayu1"), 1, 3.0, 0.4) > 0.0f);
	}
	{
		FRdtMixer Mixer;
		const float First = Mixer.Ask(TEXT("langkah_rumput0"), -1, 0.0, 0.2);
		float Last = First;
		for (int32 Index = 1; Index < 20; ++Index)
		{
			Last = Mixer.Ask(TEXT("langkah_rumput1"), -1, 0.35 * Index, 0.2);
		}
		TestTrue(TEXT("yang berulang terus makin pelan, tidak sampai hilang"), Last < First * 0.7f && Last > 0.4f);
		TestTrue(TEXT("pulih setelah jeda"), Mixer.Ask(TEXT("langkah_rumput1"), -1, 40.0, 0.2) > 0.99f);
	}
	{
		FRdtMixer Mixer;
		Mixer.bTalking = true;
		const float Step = Mixer.Ask(TEXT("langkah_kayu0"), 1, 0.0, 0.2), Bad = Mixer.Ask(TEXT("salah"), 0, 5.0, 0.7);
		TestTrue(TEXT("langkah mundur saat ada yang bicara"), Step < 0.4f);
		TestTrue(TEXT("kabar penting tidak mundur jauh"), Bad > 0.7f);
		TestEqual(TEXT("gumaman tidak menyela"), Mixer.Ask(TEXT("gumam_damar"), -1, 9.0, 0.5), 0.0f);
		TestTrue(TEXT("detak jantung dan gambang mengalah pada dialog"), Mixer.Ask(TEXT("jantung"), -1, 20.0, 0.3) < 0.4f && Mixer.Ask(TEXT("gambang"), 0, 30.0, 0.5) < 0.5f);
		TestEqual(TEXT("tombol menu tidak diatur"), Mixer.Ask(TEXT("ui_buka"), 0, 9.1, 0.2), 1.0f);
	}
	return true;
}

#endif
