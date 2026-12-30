#include "Misc/AutomationTest.h"

#include "../RdtChapters.h"
#include "../RdtPad.h"
#include "../RdtWords.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtWordsTest, "Rdt.Bahasa.Inggris", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)
bool FRdtWordsTest::RunTest(const FString&)
{
	const bool bBefore = RdtWords::IsEnglish();
	RdtWords::SetEnglish(false);
	TestEqual(TEXT("Bahasa Indonesia tidak diubah"), RdtWords::Say(TEXT("Pengaturan")), FString(TEXT("Pengaturan")));
	TestEqual(TEXT("Dialog Indonesia tanpa dua huruf depannya"), RdtWords::Line(TEXT("D+Papannya naik! Terus, terus, tahan!")), FString(TEXT("Papannya naik! Terus, terus, tahan!")));

	RdtWords::SetEnglish(true);
	struct FCase
	{
		const TCHAR* Left;
		const TCHAR* Right;
	};
	const FCase Cases[] = {
		{TEXT("Pengaturan"), TEXT("Settings")},
		// Huruf besar dan kecil dibedakan: judul baris dan nama tombol.
		{TEXT("Kiri"), TEXT("Left")}, {TEXT("Kembali"), TEXT("Back")}, {TEXT("kembali"), TEXT("back")},
		// Isian angka dan nama, termasuk yang diawali atau diakhiri isian.
		{TEXT("Cari paku kayu di loteng (2/3)"), TEXT("Find the pegs in the attic (2/3)")}, {TEXT("Ambil kancing hatinya (1/4)"), TEXT("Get the heart button (1/4)")},
		{TEXT("Shift kanan + panah"), TEXT("Right Shift + the arrow keys")}, {TEXT("koma dan titik"), TEXT("comma and period")}, {TEXT("2. Balikin yang dipinjam"), TEXT("2. Return what was borrowed")},
		{TEXT("Sip. Damar ke kiri sekarang pakai panah kiri."), TEXT("Done. Damar left is now on the left arrow.")}, {TEXT("harusnya Damar dua jari, Kirana sok keren"), TEXT("should be Damar peace sign, Kirana act cool")},
		// Yang tidak dikenal dibiarkan.
		{TEXT("WASD"), TEXT("WASD")}, {TEXT("12"), TEXT("12")}};
	for (const FCase& Case : Cases)
	{
		const FString Once = RdtWords::Say(Case.Left);
		TestEqual(Case.Left, Once, FString(Case.Right));
		TestEqual(TEXT("Dua kali tetap sama"), RdtWords::Say(Once), Once);
	}
	TestEqual(TEXT("Dialog Inggris"), RdtWords::Line(TEXT("K+Nah. Kelihatan nggak dari luar?")), FString(TEXT("There. Can you see it from outside?")));
	TestFalse(TEXT("Tanda tombol terisi"), RdtKeys::Fill(TEXT("Tahan {IJKL} buat ngintip")).Contains(TEXT("{")));
	TestTrue(TEXT("Tugasnya berbahasa Inggris"), RdtKeys::Fill(TEXT("Tahan {IJKL} buat ngintip")).StartsWith(TEXT("Hold ")));
	for (const FRdtChapter& Chapter : FRdtChapter::All())
	{
		TestNotEqual(TEXT("Judul bab diterjemahkan"), RdtWords::Say(Chapter.Title), FString(Chapter.Title));
		TestNotEqual(TEXT("Tujuan bab diterjemahkan"), RdtWords::Say(Chapter.Goal), FString(Chapter.Goal));
	}
	for (const FRdtPart& Part : FRdtPart::All())
	{
		// Tempuran nama tempat, jadi sama di kedua bahasa.
		if (FString(Part.Title) != TEXT("Tempuran"))
		{
			TestNotEqual(TEXT("Judul bagian diterjemahkan"), RdtWords::Say(Part.Title), FString(Part.Title));
		}
	}
	RdtWords::SetEnglish(bBefore);
	return true;
}

#endif
