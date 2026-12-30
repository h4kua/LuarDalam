// Uji pemisahan keyboard tuan rumah dan teman di Parsec.
#include "Misc/AutomationTest.h"
#include "RdtPad.h"
#include "RdtTeman.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtTemanTest, "Rdt.Teman.Main", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FRdtTemanTest::RunTest(const FString&)
{
	const int32 Was = RdtTeman::Choice;
	RdtTeman::Forget();
	RdtTeman::Choice = 0;
	RdtKeys::Note(true, false);
	RdtKeys::Note(false, false);
	RdtTeman::Feed(false, EKeys::W, true);
	TestFalse(TEXT("sendirian: tidak dipisah"), RdtTeman::IsSplit());
	TestFalse(TEXT("sendirian: Damar tidak meminjam sisi Kirana"), RdtKeys::HasWholeKeyboard(true));
	RdtTeman::Feed(true, EKeys::A, true);
	TestTrue(TEXT("teman menekan: dipisah"), RdtTeman::IsSplit());
	TestTrue(TEXT("dua-duanya punya keyboard utuh"), RdtKeys::HasWholeKeyboard(true) && RdtKeys::HasWholeKeyboard(false));
	TestTrue(TEXT("dua-duanya punya mouse"), RdtKeys::HasMouse(true) && RdtKeys::HasMouse(false));
	TestTrue(TEXT("W tuan rumah milik Damar"), RdtTeman::IsDown(true, EKeys::W) && !RdtTeman::IsDown(false, EKeys::W));
	TestTrue(TEXT("A teman milik Kirana"), RdtTeman::IsDown(false, EKeys::A) && !RdtTeman::IsDown(true, EKeys::A));
	TestTrue(TEXT("dua-duanya melihat WASD di petunjuk"), RdtKeys::Say(TEXT("{Jalan}"), true) == TEXT("WASD"));
	TestTrue(TEXT("baru ditekan"), RdtTeman::WasPressed(false, EKeys::A));
	RdtTeman::Feed(true, EKeys::W, true);
	RdtTeman::Feed(true, EKeys::W, false);
	TestTrue(TEXT("teman melepas W, tuan rumah masih menahan"), RdtTeman::IsDown(true, EKeys::W) && !RdtTeman::IsDown(false, EKeys::W));
	RdtTeman::FeedMouse(true, FVector2D(100.0, 0.0));
	TestTrue(TEXT("mouse teman cuma memutar kameranya sendiri"), RdtTeman::GetMouse(false).X > 1.0 && RdtTeman::GetMouse(true).IsNearlyZero());
	RdtTeman::Choice = 1;
	TestTrue(TEXT("ditukar: teman jadi Damar"), RdtTeman::IsDown(true, EKeys::A) && RdtTeman::IsDown(false, EKeys::W));
	RdtTeman::Release();
	TestFalse(TEXT("jendela ditinggal: semua terlepas"), RdtTeman::IsDown(true, EKeys::A) || RdtTeman::IsDown(false, EKeys::W));
	RdtTeman::Choice = 3;
	TestFalse(TEXT("dimatikan"), RdtTeman::IsSplit() || RdtKeys::HasWholeKeyboard(true));
	RdtTeman::Forget();
	RdtTeman::Choice = Was;
	return true;
}

#endif
