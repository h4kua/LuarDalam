#include "Misc/AutomationTest.h"
#include "RdtLips.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtLipsTest, "Rdt.Suara.MulutIkutSuara", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FRdtLipsTest::RunTest(const FString&)
{
	TestTrue(TEXT("semua kalimat punya gerak mulut"), RdtLips::Count() > 800);
	// Kalimat dari RdtStoryMend.cpp: tiga kata berarti mulutnya membuka beberapa kali.
	const char* Cold = RdtLips::Find(FCrc::StrCrc32(TEXT("D?Dingin! Dingin! Dingin!")));
	TestNotNull(TEXT("kalimatnya ditemukan"), Cold);
	int32 Opens = 0;
	for (const char* At = Cold; At && At[0] && At[1]; ++At)
	{
		Opens += At[0] == '0' && At[1] == '1';
	}
	TestTrue(TEXT("mulutnya membuka dan menutup"), Opens >= 3);
	TestNull(TEXT("kalimat yang tidak ada"), RdtLips::Find(1u));
	return true;
}

#endif
