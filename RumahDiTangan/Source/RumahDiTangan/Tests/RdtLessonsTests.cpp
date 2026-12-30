#include "Misc/AutomationTest.h"
#include "RdtLessons.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtLessonsTest, "Rdt.Tutorial.Kartunya", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FRdtLessonsTest::RunTest(const FString&)
{
	int32 Counts[2] = {0, 0};
	TMap<FString, FString> Seen;
	for (const FRdtLesson& One : FRdtLessons::All())
	{
		++Counts[One.bDamar ? 0 : 1];
		// Kartu kembar hanya untuk dua tempat yang mengajarkan tombol yang sama.
		const FString& Key = Seen.FindOrAdd(FString(One.bDamar ? TEXT("D ") : TEXT("K ")) + One.Id, One.Key);
		TestEqual(FString::Printf(TEXT("kartu %s selalu tombol yang sama"), One.Id), Key, FString(One.Key));
		TestTrue(FString::Printf(TEXT("kalimat %s muat satu baris"), One.Id), FCString::Strlen(One.Why) <= 56);
		TestTrue(FString::Printf(TEXT("%s punya guna"), One.Id), FCString::Strlen(One.Why) > 10 && One.When && One.Did);
	}
	TestTrue(TEXT("dua pemain diajari sama banyak"), FMath::Abs(Counts[0] - Counts[1]) <= 2);
	FRdtLessons Lessons;
	Lessons.SkipBasics();
	TestTrue(TEXT("mulai dari tengah: yang dasar dilewati"), Lessons.Knows(TEXT("jalan"), true) && Lessons.Knows(TEXT("pegangan"), false));
	TestFalse(TEXT("mulai dari tengah: alat baru tetap diajarkan"), Lessons.Knows(TEXT("bidik"), true));
	return true;
}

#endif
