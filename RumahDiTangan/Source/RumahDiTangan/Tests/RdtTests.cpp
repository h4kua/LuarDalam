#include "Misc/AutomationTest.h"
#include "RdtSlide.h"
#include "RdtStory.h"
#include "RdtBind.h"
#include "RdtPad.h"
#include "RdtTilt.h"
#include "RdtWater.h"
#include "Kismet/GameplayStatics.h"
#include "RdtChapters.h"
#include "RdtMath.h"
#include "RdtView.h"
#include "RdtQuality.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	/** Pemain yang memiringkan penuh lalu menegakkan rumah saat bufet melewati ReleaseX. */
	FSlideSim PlayOnce(double ReleaseX, double Fps = 60.0, double Seconds = 8.0)
	{
		FSlideSim Sim;
		FVector2D Tilt = FVector2D::ZeroVector;
		bool bReleased = false;
		for (double Time = 0.0; Time < Seconds; Time += 1.0 / Fps)
		{
			bReleased |= Sim.X >= ReleaseX;
			Tilt = RdtTilt::StepTilt(Tilt, bReleased ? FVector2D::ZeroVector : FVector2D(35.0, 0.0), 1.0 / Fps);
			Sim.Advance(Tilt, 1.0 / Fps);
		}
		return Sim;
	}

	void Hold(FSlideSim& Sim, FVector2D Tilt, double Seconds, double Fps = 60.0)
	{
		for (double Time = 0.0; Time < Seconds; Time += 1.0 / Fps)
		{
			Sim.Advance(Tilt, 1.0 / Fps);
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtPadParse, "Rdt.Stik.LaporanPlayStation", Flags)
bool FRdtPadParse::RunTest(const FString&)
{
	using namespace RdtPad;
	TestTrue(TEXT("DualSense dikenal"), FindModel(0x054C, 0x0CE6) == EModel::DualSense);
	TestTrue(TEXT("DualShock 4 dikenal"), FindModel(0x054C, 0x09CC) == EModel::DualShock4);
	TestTrue(TEXT("stik lain dibiarkan"), FindModel(0x045E, 0x02EA) == EModel::None);

	FRdtPadState State;
	// DualSense dengan kabel: stik kiri penuh ke kanan atas, pelatuk kiri setengah, panah kanan bawah, silang, dan Options.
	uint8 Wired[64] = {0x01, 255, 0, 128, 128, 128, 0, 0, 0x20 | 3, 0x20};
	TestTrue(TEXT("laporan kabel terbaca"), Parse(EModel::DualSense, false, Wired, 64, State));
	TestTrue(TEXT("stik kanan atas"), State.LeftStick.Equals(FVector2D(1.0, 1.0), 0.01));
	TestTrue(TEXT("stik diam hampir nol"), State.RightStick.Size() < 0.02);
	TestTrue(TEXT("pelatuk setengah"), FMath::IsNearlyEqual(State.LeftTrigger, 0.5, 0.01) && State.RightTrigger == 0.0);
	TestEqual(TEXT("tombol kabel"), State.Buttons, uint32(FRdtPadState::Cross | FRdtPadState::Options | FRdtPadState::Right | FRdtPadState::Down));

	// DualSense tanpa kabel memakai susunan pendek yang sama dengan DualShock 4.
	uint8 Simple[78] = {0x01, 128, 128, 0, 255, 0x80 | 8, 0x01, 0, 0, 255};
	TestTrue(TEXT("laporan pendek terbaca"), Parse(EModel::DualSense, true, Simple, 78, State));
	TestTrue(TEXT("stik kanan kiri bawah"), State.RightStick.Equals(FVector2D(-1.0, -1.0), 0.01));
	TestEqual(TEXT("tombol pendek"), State.Buttons, uint32(FRdtPadState::Triangle | FRdtPadState::L1));
	TestTrue(TEXT("pelatuk kanan penuh"), State.RightTrigger == 1.0);

	// Laporan panjang lewat Bluetooth: kepalanya lebih panjang.
	uint8 Long5[78] = {0x31, 0, 128, 128, 128, 128, 255, 0, 0, 0x40 | 8, 0};
	TestTrue(TEXT("laporan panjang PS5"), Parse(EModel::DualSense, true, Long5, 78, State) && State.Buttons == FRdtPadState::Circle && State.LeftTrigger == 1.0);
	uint8 Long4[78] = {0x11, 0, 0, 128, 128, 128, 128, 0x10 | 0, 0, 0, 0, 0};
	TestTrue(TEXT("laporan panjang PS4"), Parse(EModel::DualShock4, true, Long4, 78, State) && State.Buttons == (FRdtPadState::Square | FRdtPadState::Up));
	uint8 Other[64] = {0x05};
	TestFalse(TEXT("laporan lain diabaikan"), Parse(EModel::DualSense, false, Other, 64, State));
	TestFalse(TEXT("laporan terpotong diabaikan"), Parse(EModel::DualSense, false, Wired, 6, State));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtTiltClamp, "Rdt.Tilt.Batas35Derajat", Flags)
bool FRdtTiltClamp::RunTest(const FString&)
{
	TestTrue(TEXT("60 jadi 35"), RdtTilt::ClampTilt({60.0, 0.0}).Equals({35.0, 0.0}, 1e-6));
	TestEqual(TEXT("miring serong tetap 35"), RdtTilt::ClampTilt({35.0, 35.0}).Size(), 35.0, 1e-6);
	TestTrue(TEXT("miring kecil tidak diubah"), RdtTilt::ClampTilt({10.0, -5.0}).Equals({10.0, -5.0}, 1e-9));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtTiltDown, "Rdt.Tilt.ArahGravitasi", Flags)
bool FRdtTiltDown::RunTest(const FString&)
{
	TestTrue(TEXT("tegak"), RdtTilt::LocalDown(FVector2D::ZeroVector).Equals(FVector::DownVector, 1e-9));
	TestTrue(TEXT("kanan 30"), RdtTilt::LocalDown({30.0, 0.0}).Equals(FVector(0.5, 0.0, -0.8660254), 1e-6));
	TestTrue(TEXT("depan 30 menuju -Y"), RdtTilt::LocalDown({0.0, 30.0}).Equals(FVector(0.0, -0.5, -0.8660254), 1e-6));
	for (const FVector2D Tilt : {FVector2D(30, 0), FVector2D(-20, 10), FVector2D(5, -34)})
	{
		TestTrue(TEXT("sama dengan rumus rancangan 12.3"),
			RdtTilt::HouseRotation(Tilt).UnrotateVector(FVector::DownVector).Equals(RdtTilt::LocalDown(Tilt), 1e-6));
	}
	TestTrue(TEXT("miring kanan menurunkan sisi +X"), RdtTilt::HouseRotation({30.0, 0.0}).RotateVector(FVector::XAxisVector).Z < -0.49);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtTiltStep, "Rdt.Tilt.GerakMulus", Flags)
bool FRdtTiltStep::RunTest(const FString&)
{
	TestEqual(TEXT("0,1 detik bergerak 7 derajat"), RdtTilt::StepTilt({0, 0}, {35, 0}, 0.1).X, 7.0, 1e-6);
	TestEqual(TEXT("kembali 10 derajat"), RdtTilt::StepTilt({35, 0}, {0, 0}, 0.1).X, 25.0, 1e-6);
	TestTrue(TEXT("tidak melewati sasaran"), RdtTilt::StepTilt({34.9, 0}, {90, 0}, 1.0).Equals({35, 0}, 1e-6));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtTiltDrift, "Rdt.Tilt.DoronganKirana", Flags)
bool FRdtTiltDrift::RunTest(const FString&)
{
	TestTrue(TEXT("nol di 8 derajat"), RdtTilt::DriftVelocity({8.0, 0.0}).IsNearlyZero());
	TestTrue(TEXT("300 di 35 derajat"), RdtTilt::DriftVelocity({35.0, 0.0}).Equals({300.0, 0.0}, 1e-3));
	const FVector2D Drift = RdtTilt::DriftVelocity({-10.0, 20.0});
	const FVector Down = RdtTilt::LocalDown({-10.0, 20.0});
	TestTrue(TEXT("searah gravitasi"), FVector2D(Down.X, Down.Y).GetSafeNormal().Equals(Drift.GetSafeNormal(), 1e-6));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtTiltCamera, "Rdt.Tilt.Kamera30Persen", Flags)
bool FRdtTiltCamera::RunTest(const FString&)
{
	const FQuat Base = FRotator(0.0, -90.0, 0.0).Quaternion();
	TestTrue(TEXT("0 persen tidak mengubah kamera"), RdtTilt::CameraOffset({30.0, 0.0}, 0.0).Equals(FQuat::Identity, 1e-9));
	const FVector SideAxis = (RdtTilt::CameraOffset({30.0, 0.0}, 0.3) * Base).GetRightVector();
	TestEqual(TEXT("gulung 9 derajat dan sisi kanan layar tampak turun"), FMath::RadiansToDegrees(FMath::Asin(SideAxis.Z)), 9.0, 1e-3);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtSlideFriction, "Rdt.Slide.MulaiDi28Derajat", Flags)
bool FRdtSlideFriction::RunTest(const FString&)
{
	FSlideSim Still, Moving;
	Hold(Still, {27.0, 0.0}, 3.0);
	Hold(Moving, {29.0, 0.0}, 1.0);
	TestEqual(TEXT("diam di 27"), Still.X, Still.StartX);
	TestTrue(TEXT("bergerak di 29"), Moving.X > Moving.StartX);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtSlideCrash, "Rdt.Slide.TerlaluCepatMenabrak", Flags)
bool FRdtSlideCrash::RunTest(const FString&)
{
	FSlideSim Sim;
	Hold(Sim, {35.0, 0.0}, 10.0);
	TestEqual(TEXT("menabrak sekali"), Sim.CrashCount, 1);
	TestTrue(TEXT("tidak menembus dinding"), Sim.X <= Sim.LimitX);
	TestTrue(TEXT("belum jadi jembatan"), Sim.Phase == ESlidePhase::Sliding);

	Hold(Sim, {-35.0, 0.0}, 1.5);
	TestTrue(TEXT("bisa dikembalikan"), Sim.X < Sim.LimitX - 50.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtSlideBridge, "Rdt.Slide.BisaJadiJembatan", Flags)
bool FRdtSlideBridge::RunTest(const FString&)
{
	int32 Success = 0;
	for (double ReleaseX = -425.0; ReleaseX < 65.0; ReleaseX += 5.0)
	{
		Success += PlayOnce(ReleaseX).Phase == ESlidePhase::Bridged;
	}
	TestTrue(TEXT("ada waktu lepas yang berhasil"), Success >= 5);

	FSlideSim Second = PlayOnce(-200.0);
	TestTrue(TEXT("berhenti sebelum lubang"), Second.Phase == ESlidePhase::Sliding && Second.V == 0.0 && Second.X < -20.0);
	Hold(Second, {35.0, 0.0}, 4.0);
	TestTrue(TEXT("dorongan kedua selalu berhasil"), Second.Phase == ESlidePhase::Bridged);
	TestEqual(TEXT("atas bufet rata dengan lantai"), Second.Drop, 90.0);
	TestEqual(TEXT("tepat di tengah lubang"), Second.X, 50.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtSlideFps, "Rdt.Slide.SamaDiSemuaFps", Flags)
bool FRdtSlideFps::RunTest(const FString&)
{
	FSlideSim Slow, Fast;
	Hold(Slow, {33.0, 0.0}, 2.0, 30.0);
	Hold(Fast, {33.0, 0.0}, 2.0, 144.0);
	TestEqual(TEXT("30 dan 144 fps"), Slow.X, Fast.X, 3.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtWaterFill, "Rdt.Air.MengisiLaluTumpah", Flags)
bool FRdtWaterFill::RunTest(const FString&)
{
	auto Run = [](FWaterSim& Sim, FVector2D Tilt, bool bHits, double Seconds)
	{
		for (double Time = 0.0; Time < Seconds; Time += 1.0 / 60.0)
		{
			Sim.Advance(Tilt, bHits, 1.0 / 60.0);
		}
	};
	FWaterSim Sim;
	Run(Sim, FVector2D::ZeroVector, true, 5.0);
	TestEqual(TEXT("keran tertutup: tetap kering"), Sim.Level, -300.0);

	Sim.bTapOpen = true;
	Run(Sim, FVector2D::ZeroVector, true, 3.0);
	TestTrue(TEXT("lubang terisi lebih dulu"), Sim.Level < 0.0);
	Run(Sim, FVector2D::ZeroVector, true, 20.0);
	TestEqual(TEXT("berhenti di batas penuh, di bawah meja 80 cm"), Sim.Level, Sim.FullLevel, 0.5);

	Run(Sim, FVector2D(-35.0, 0.0), true, 2.0);
	TestFalse(TEXT("miring ke kiri tidak menumpahkan"), Sim.IsPouring());
	Run(Sim, FVector2D(35.0, 0.0), false, 1.0);
	TestTrue(TEXT("miring ke kanan menumpahkan"), Sim.IsPouring());
	TestEqual(TEXT("meleset tidak memutar kincir"), Sim.Wheel, 0.0);
	Run(Sim, FVector2D(35.0, 0.0), true, 15.0);
	TestEqual(TEXT("kena kincir membuka gerbang"), Sim.Wheel, 1.0);
	TestTrue(TEXT("air tidak pernah minus saat menuang"), Sim.Level > -5.0);

	Run(Sim, FVector2D::ZeroVector, true, 20.0);
	Sim.bTapOpen = false;
	Run(Sim, FVector2D::ZeroVector, false, 3.5);
	TestTrue(TEXT("keran ditutup: lantainya kering dalam beberapa detik"), Sim.Level < 0.0);
	Run(Sim, FVector2D::ZeroVector, false, 5.0);
	TestFalse(TEXT("lalu airnya habis"), Sim.IsWet());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtHandlePath, "Rdt.Air.GagangJatuhDanKembali", Flags)
bool FRdtHandlePath::RunTest(const FString&)
{
	const FVector Far(-500.0, 0.0, 0.0);
	auto Run = [](FHandleSim& Sim, FVector2D Tilt, const FVector& Feet, double Seconds)
	{
		for (double Time = 0.0; Time < Seconds; Time += 1.0 / 60.0)
		{
			Sim.Advance(Tilt, Feet, 1.0 / 60.0);
		}
	};
	FHandleSim Sim;
	Run(Sim, FVector2D(35.0, 0.0), Far, 3.0);
	TestTrue(TEXT("miring ke kanan ditahan buku"), Sim.Phase == EHandlePhase::Shelf && Sim.Pos.X == FHandleSim::Start.X);
	Run(Sim, FVector2D(-20.0, 0.0), Far, 1.6);
	TestTrue(TEXT("miring ke kiri menjatuhkan"), Sim.Phase > EHandlePhase::Shelf);

	Run(Sim, FVector2D(-35.0, 0.0), Far, 6.0);
	TestTrue(TEXT("miring terus membuatnya masuk lubang"), Sim.LostCount > 0);

	FHandleSim Second;
	while (Second.Phase == EHandlePhase::Shelf)
	{
		Second.Advance(FVector2D(-20.0, 0.0), Far, 1.0 / 60.0);
	}
	Run(Second, FVector2D::ZeroVector, Far, 2.0);
	TestTrue(TEXT("berhenti di lantai kanan kalau ditegakkan"), Second.Phase == EHandlePhase::Floor && Second.Pos.X > 200.0);
	Second.Advance(FVector2D::ZeroVector, Second.Pos + FVector(60.0, 0.0, 0.0), 1.0 / 60.0);
	TestTrue(TEXT("diambil dengan menyentuhnya"), Second.Phase == EHandlePhase::Held);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtShrink, "Rdt.Cerita.RumahMenyusut", Flags)
bool FRdtShrink::RunTest(const FString&)
{
	TestEqual(TEXT("awal sebesar rumah"), FRdtStory::ShrinkSize(0.0), 1.0);
	TestEqual(TEXT("akhir sebesar koper"), FRdtStory::ShrinkSize(99.0), UHouseStateSubsystem::HouseScale, 1e-6);
	double Last = 1.0;
	for (double Time = 0.0; Time < 6.0; Time += 0.02)
	{
		const double Size = FRdtStory::ShrinkSize(Time);
		TestTrue(TEXT("tidak pernah membesar"), Size <= Last + 1e-9);
		Last = Size;
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtProgressTest, "Rdt.Bab.Kemajuan", Flags)
bool FRdtProgressTest::RunTest(const FString&)
{
	const TArray<FRdtChapter>& Pages = FRdtChapter::All();
	TestTrue(TEXT("banyak bab"), Pages.Num() >= 7);
	for (int32 A = 0; A < Pages.Num(); ++A)
	{
		for (int32 B = A + 1; B < Pages.Num(); ++B)
		{
			TestNotEqual(TEXT("cara mainnya tidak ada yang sama"), FString(Pages[A].Toy), FString(Pages[B].Toy));
			TestNotEqual(TEXT("dunianya tidak ada yang sama"), FString(Pages[A].World), FString(Pages[B].World));
		}
	}

	URdtProgress* Progress = NewObject<URdtProgress>();
	TestTrue(TEXT("pembuka selalu terbuka"), Progress->CanPlay(0));
	TestFalse(TEXT("bab 1 terkunci"), Progress->CanPlay(1));
	TestTrue(TEXT("menyelesaikan pembuka"), Progress->Finish(0, 50.0f));
	TestTrue(TEXT("bab 1 terbuka"), Progress->CanPlay(1));
	TestFalse(TEXT("waktu lebih lambat tidak dicatat"), Progress->Finish(0, 70.0f));
	TestEqual(TEXT("waktu terbaik tetap"), Progress->GetBest(0), 50.0f);
	Progress->Finish(1, 60.0f);
	TestFalse(TEXT("bab yang belum jadi tidak bisa dimainkan"), Progress->CanPlay(2));
	TestFalse(TEXT("nomor di luar album"), Progress->Finish(Pages.Num(), 1.0f) || Progress->CanPlay(-1));

	const TCHAR* Slot = TEXT("RumahDiTanganUnit");
	Progress->Slot = Slot;
	Progress->Store();
	const URdtProgress* Again = URdtProgress::Load(Slot);
	TestTrue(TEXT("tersimpan dan terbaca lagi"), Again->Open == Progress->Open && Again->Best == Progress->Best);
	UGameplayStatics::DeleteGameInSlot(Slot, 0);
	TestEqual(TEXT("tanpa berkas mulai dari awal"), URdtProgress::Load(Slot)->Open, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtQualityTest, "Rdt.Mutu.TurunSeperlunya", Flags)
bool FRdtQualityTest::RunTest(const FString&)
{
	auto Drops = [](double GpuMs, double Seconds)
	{
		FRdtQuality Quality;
		int32 Count = 0;
		for (double Time = 0.0; Time < Seconds; Time += 1.0 / 60.0)
		{
			Count += Quality.Judge(GpuMs, 1.0f / 60.0f) ? 1 : 0;
		}
		return Count;
	};
	TestEqual(TEXT("60 fps tidak menurunkan mutu"), Drops(15.5, 60.0), 0);
	TestEqual(TEXT("pemuatan di awal tidak dihitung"), Drops(40.0, 5.5), 0);
	TestEqual(TEXT("kewalahan menurunkan setingkat"), Drops(25.0, 10.0), 1);
	TestTrue(TEXT("tetap kewalahan turun lagi"), Drops(25.0, 30.0) >= 2);
	TestEqual(TEXT("laptop tidur tidak dihitung"), Drops(5000.0, 30.0), 0);

	FRdtQuality Spiky;
	int32 Count = 0;
	for (int32 Frame = 0; Frame < 3600; ++Frame)
	{
		// Tersendat sepersepuluh detik setiap tiga detik.
		Count += Spiky.Judge(Frame % 180 < 6 ? 45.0 : 14.0, 1.0f / 60.0f) ? 1 : 0;
	}
	TestEqual(TEXT("sendatan sesaat tidak menurunkan mutu"), Count, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtBindTest, "Rdt.Tombol.GantiDanTukar", Flags)
bool FRdtBindTest::RunTest(const FString&)
{
	using namespace RdtBind;
	const TMap<FString, FString> Before = Store();
	Load({});
	FString Why;
	for (int32 Index = 0; Index < int32(EAct::Count); ++Index)
	{
		TestTrue(FString::Printf(TEXT("bawaan %s boleh dipakai"), Info(EAct(Index)).Id), IsAllowed(Info(EAct(Index)).Default, Info(EAct(Index)).bPad, Why));
	}
	TestTrue(TEXT("E diminta Damar, Kirana dapat P"), Set(EAct::HisUse, EKeys::E) == EAct::HerUse && Get(EAct::HerUse) == EKeys::P);
	TestTrue(TEXT("stik tiap pemain terpisah"), Set(EAct::HisPadJump, EKeys::Gamepad_FaceButton_Top) == EAct::HisPadUse && Get(EAct::HerPadUse) == EKeys::Gamepad_FaceButton_Top);
	TestTrue(TEXT("tombol yang sama tidak bertukar"), Set(EAct::HisUse, EKeys::E) == EAct::Count);
	TestEqual(TEXT("kalimat ikut berganti"), RdtKeys::Fill(TEXT("{P} {E} {AtasBawah} {IJKL}")), FString(TEXT("E P panah atas bawah Shift kanan + panah")));
	const TMap<FString, FString> Mine = Store();
	TestEqual(TEXT("hanya yang berubah disimpan"), Mine.Num(), 4);
	Load({});
	Load(Mine);
	TestTrue(TEXT("simpanan memulihkan"), Get(EAct::HisUse) == EKeys::E && Get(EAct::HisPadUse) == EKeys::Gamepad_FaceButton_Bottom);
	TestTrue(TEXT("kembaran pulang pergi"), Twin(EAct::HisTilt) == EAct::HerGrip && Twin(EAct::HerSkip) == EAct::HisSkip && Twin(EAct::HisPadUse) == EAct::HisPadUse);
	Reset(true, false);
	SwapSides();
	TestTrue(TEXT("tukar sisi"), Get(EAct::HisUp) == EKeys::W && Get(EAct::HerUp) == EKeys::Up && Get(EAct::HisTilt) == EKeys::LeftShift && Get(EAct::HerGrip) == EKeys::RightShift);
	{
		const TMap<FString, FString> Sides = Store();
		Load({});
		Load(Sides);
		TestTrue(TEXT("tukar sisi tersimpan"), Get(EAct::HisJump) == EKeys::SpaceBar && Get(EAct::HerSkip) == EKeys::BackSpace);
	}
	SwapSides();
	// Simpanan dari versi lama menyebut tugas yang sudah tidak ada. Sisanya tetap dipakai.
	{
		const TMap<FString, FString> Kept = Store();
		Load({{TEXT("D_MiringAtas"), TEXT("T")}, {TEXT("D_Lompat"), TEXT("RightControl")}});
		TestTrue(TEXT("simpanan lama terbaca"), Get(EAct::HisJump) == EKeys::RightControl && Get(EAct::HisTilt) == EKeys::RightShift);
		Load(Kept);
	}
	TestTrue(TEXT("kembali ke bawaan"), IsDefault(true, false) && IsDefault(false, false) && !IsDefault(true, true));
	for (const FKey& Key : {EKeys::H, EKeys::F, EKeys::Escape, EKeys::MouseX, EKeys::Gamepad_FaceButton_Top, EKeys::LeftAlt})
	{
		TestTrue(FString::Printf(TEXT("%s ditolak dengan alasan"), *Key.ToString()), !IsAllowed(Key, false, Why) && !Why.IsEmpty());
	}
	// Simpanan yang bentrok atau berisi tombol aneh tidak boleh membuat pemain terkunci.
	Load({{TEXT("D_Pakai"), TEXT("W")}});
	TestTrue(TEXT("bentrok diabaikan"), Get(EAct::HisUse) == EKeys::P);
	Load({{TEXT("D_Pakai"), TEXT("TombolNgawur")}});
	TestTrue(TEXT("tombol ngawur diabaikan"), Get(EAct::HisUse) == EKeys::P);
	// Klik dua kali di menu pernah terekam sebagai pemutar kamera. Yang telanjur tersimpan dibetulkan, dan tombol lainnya tetap.
	Load({{TEXT("K_KameraKanan"), TEXT("LeftMouseButton")}, {TEXT("D_Lompat"), TEXT("RightControl")}});
	TestTrue(TEXT("klik bukan pemutar kamera"), Get(EAct::HerTurnRight) == EKeys::C && Get(EAct::HisJump) == EKeys::RightControl);
	Load(Scramble());
	for (int32 Index = 0; Index < int32(EAct::Count); ++Index)
	{
		TestTrue(FString::Printf(TEXT("acakan mengganti %s"), Info(EAct(Index)).Id), Get(EAct(Index)) != Info(EAct(Index)).Default);
	}
	for (const bool bDamar : {true, false})
	{
		Reset(bDamar, false);
		Reset(bDamar, true);
	}
	TestEqual(TEXT("semua kembali"), Store().Num(), 0);
	Load(Before);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtMathTest, "Rdt.Gerak.SamaDiSemuaFps", Flags)

bool FRdtMathTest::RunTest(const FString&)
{
	// Rambut, badan yang membal, lampu gantung, dan penunjuk angin: kekakuan dan peredam yang dipakai permainan.
	const double Kinds[][2] = {{170.0, 7.5}, {260.0, 13.0}, {110.0, 6.5}, {150.0, 26.0}, {26.0, 5.0}, {33.0, 2.2}, {64.0, 16.0}};
	for (const auto& Kind : Kinds)
	{
		auto At = [&Kind](int32 Fps, double Seconds)
		{
			double Now = 0.0, Speed = 3.0;
			for (int32 Frame = 0; Frame < FMath::RoundToInt32(Fps * Seconds); ++Frame)
			{
				RdtMath::Spring(Now, Speed, 1.0, Kind[0], Kind[1], 1.0 / Fps);
			}
			return Now;
		};
		// Pembanding: hitungan yang dicicil sangat halus, 20.000 langkah per detik.
		double Now = 0.0, Speed = 3.0;
		for (int32 Step = 0; Step < 8000; ++Step)
		{
			Speed += ((1.0 - Now) * Kind[0] - Speed * Kind[1]) / 20000.0;
			Now += Speed / 20000.0;
		}
		TestNearlyEqual(TEXT("sama dengan hitungan halus"), At(60, 0.4), Now, 0.002);
		TestNearlyEqual(TEXT("10 sama dengan 240 fps"), At(10, 0.4), At(240, 0.4), 1e-6);
		TestNearlyEqual(TEXT("akhirnya diam di tujuan"), At(30, 12.0), 1.0, 1e-3);
	}
	auto Follow = [](int32 Fps)
	{
		double Now = 0.0;
		for (int32 Frame = 0; Frame < Fps / 2; ++Frame)
		{
			Now = RdtMath::Ease(Now, 100.0, 1.0 / Fps, 5.0);
		}
		return Now;
	};
	TestNearlyEqual(TEXT("mengikuti: 30 sama dengan 120 fps"), Follow(30), Follow(120), 1e-6);
	TestNearlyEqual(TEXT("60 fps sama dengan FInterpTo"), RdtMath::Ease(0.0, 100.0, 1.0 / 60.0, 5.0), FMath::FInterpTo(0.0, 100.0, 1.0 / 60.0, 5.0), 1e-6);
	TestNearlyEqual(TEXT("putaran lewat jalan terpendek"), RdtMath::Ease(FRotator(0.0, 170.0, 0.0), FRotator(0.0, -170.0, 0.0), 1.0, 5.0).Yaw, -170.0, 0.2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRdtViewTest, "Rdt.Kamera.TetapDiDalamRuangan", Flags)
bool FRdtViewTest::RunTest(const FString&)
{
	RdtView::FRoom House, Attic;
	House.Walls = FBox(FVector(-562.0, -204.0, -1e5), FVector(562.0, 226.0, 1e5));
	House.bFront = true;
	Attic = {FBox(FVector(-960.0, -495.0, -1e5), FVector(960.0, 495.0, 372.0)), false, 400.0 / 550.0, 502.0};
	for (const RdtView::FRoom& Room : {House, Attic})
	{
		const TCHAR* Name = Room.bFront ? TEXT("kamar") : TEXT("loteng");
		bool bInside = true, bBelow = true;
		double Leap = 0.0, Twist = 0.0;
		const double SideX = Room.Walls.Max.X - 4.0, SideY = Room.bFront ? 200.0 : 482.0;
		for (double X = -SideX; X <= SideX; X += SideX / 8.0)
		{
			for (double Y = -SideY; Y <= SideY; Y += SideY / 5.0)
			{
				const FVector Neck(X, Y, 141.0);
				RdtView::FShot Last;
				for (int32 Turn = 0; Turn <= 360; ++Turn)
				{
					const RdtView::FShot Shot = RdtView::StayInside(Neck, FRotator(-14.0, Turn, 0.0).Quaternion(), 430.0, Room);
					bInside &= FMath::Abs(Shot.Location.X) < Room.Walls.Max.X + 0.5 && Shot.Location.Y > Room.Walls.Min.Y - 0.5 && (Shot.Open > 0.0 || Shot.Location.Y < Room.Walls.Max.Y + 0.5);
					bBelow &= Shot.Location.Z < Room.GetCeiling(Shot.Location.Y) + 0.5;
					Leap = Turn == 0 ? Leap : FMath::Max(Leap, (Shot.Location - Last.Location).Size());
					Twist = Turn == 0 ? Twist : FMath::Max(Twist, FMath::RadiansToDegrees(Shot.Rotation.AngularDistance(Last.Rotation)));
					Last = Shot;
				}
			}
		}
		TestTrue(FString::Printf(TEXT("%s: tidak pernah menembus dinding"), Name), bInside);
		TestTrue(FString::Printf(TEXT("%s: tidak pernah menembus atap"), Name), bBelow);
		TestTrue(FString::Printf(TEXT("%s: diputar satu derajat, kamera bergeser %.0f cm dan menoleh %.1f derajat"), Name, Leap, Twist), Leap < 60.0 && Twist < 12.0);
	}
	const RdtView::FShot Open = RdtView::StayInside(FVector(0.0, 0.0, 145.0), FRotator(-14.0, -90.0, 0.0).Quaternion(), 430.0, House);
	TestTrue(TEXT("sisi depan terbuka: jaraknya penuh"), FMath::IsNearlyEqual((Open.Location - FVector(0.0, 0.0, 145.0)).Size(), 430.0, 0.1));
	return true;
}

#endif
