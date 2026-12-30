#include "RdtBind.h"

namespace
{
	constexpr int32 Total = int32(EAct::Count);

	const RdtBind::FInfo* Table()
	{
		static const RdtBind::FInfo Rows[] = {
			{TEXT("D_Atas"), TEXT("maju"), true, false, EKeys::Up}, {TEXT("D_Kiri"), TEXT("ke kiri"), true, false, EKeys::Left},
			{TEXT("D_Bawah"), TEXT("mundur"), true, false, EKeys::Down}, {TEXT("D_Kanan"), TEXT("ke kanan"), true, false, EKeys::Right},
			{TEXT("D_Lompat"), TEXT("lompat"), true, false, EKeys::Enter}, {TEXT("D_Pakai"), TEXT("pakai, tembak"), true, false, EKeys::P},
			{TEXT("D_Miring"), TEXT("tahan buat memiringkan"), true, false, EKeys::RightShift},
			{TEXT("D_KameraKiri"), TEXT("kamera ke kiri"), true, false, EKeys::Comma}, {TEXT("D_KameraKanan"), TEXT("kamera ke kanan"), true, false, EKeys::Period},
			{TEXT("D_Lewati"), TEXT("lewati obrolan"), true, false, EKeys::BackSpace},
			{TEXT("K_Atas"), TEXT("maju"), false, false, EKeys::W}, {TEXT("K_Kiri"), TEXT("ke kiri"), false, false, EKeys::A},
			{TEXT("K_Bawah"), TEXT("mundur"), false, false, EKeys::S}, {TEXT("K_Kanan"), TEXT("ke kanan"), false, false, EKeys::D},
			{TEXT("K_Lompat"), TEXT("lompat"), false, false, EKeys::SpaceBar}, {TEXT("K_Pakai"), TEXT("pakai"), false, false, EKeys::E},
			{TEXT("K_Pegang"), TEXT("pegangan"), false, false, EKeys::LeftShift},
			{TEXT("K_KameraKiri"), TEXT("kamera ke kiri"), false, false, EKeys::Z}, {TEXT("K_KameraKanan"), TEXT("kamera ke kanan"), false, false, EKeys::C},
			{TEXT("K_Lewati"), TEXT("lewati obrolan"), false, false, EKeys::Q},
			{TEXT("DS_Lompat"), TEXT("lompat"), true, true, EKeys::Gamepad_FaceButton_Bottom}, {TEXT("DS_Pakai"), TEXT("pakai"), true, true, EKeys::Gamepad_FaceButton_Top},
			{TEXT("DS_Tembak"), TEXT("tembak, lempar"), true, true, EKeys::Gamepad_RightTrigger},
			{TEXT("DS_Miring"), TEXT("tahan buat memiringkan"), true, true, EKeys::Gamepad_LeftTrigger}, {TEXT("DS_Lewati"), TEXT("lewati obrolan"), true, true, EKeys::Gamepad_FaceButton_Right},
			{TEXT("KS_Lompat"), TEXT("lompat"), false, true, EKeys::Gamepad_FaceButton_Bottom}, {TEXT("KS_Pakai"), TEXT("pakai"), false, true, EKeys::Gamepad_FaceButton_Top},
			{TEXT("KS_Pegang"), TEXT("pegangan"), false, true, EKeys::Gamepad_RightTrigger}, {TEXT("KS_Lewati"), TEXT("lewati obrolan"), false, true, EKeys::Gamepad_FaceButton_Right}};
		static_assert(UE_ARRAY_COUNT(Rows) == Total);
		return Rows;
	}

	TArray<FKey>& Keys()
	{
		static TArray<FKey> Now;
		if (Now.Num() == 0)
		{
			for (int32 Index = 0; Index < Total; ++Index)
			{
				Now.Add(Table()[Index].Default);
			}
		}
		return Now;
	}

	/** Benar kalau kedua tugas berebut alat yang sama. */
	bool Shares(int32 One, int32 Two)
	{
		const RdtBind::FInfo &A = Table()[One], &B = Table()[Two];
		return A.bPad == B.bPad && (!A.bPad || A.bDamar == B.bDamar);
	}

	struct FNamed
	{
		FKey Key;
		const TCHAR* Short;
		const TCHAR* Long;
	};

	const TArray<FNamed>& Names()
	{
		static const TArray<FNamed> Known = {
			{EKeys::Up, TEXT("Atas"), TEXT("panah atas")}, {EKeys::Down, TEXT("Bawah"), TEXT("panah bawah")}, {EKeys::Left, TEXT("Kiri"), TEXT("panah kiri")}, {EKeys::Right, TEXT("Kanan"), TEXT("panah kanan")},
			{EKeys::SpaceBar, TEXT("Spasi"), TEXT("spasi")}, {EKeys::Enter, TEXT("Enter"), TEXT("Enter")}, {EKeys::BackSpace, TEXT("Backspace"), TEXT("Backspace")},
			{EKeys::LeftShift, TEXT("Shift"), TEXT("Shift")}, {EKeys::RightShift, TEXT("Shift kanan"), TEXT("Shift kanan")},
			{EKeys::LeftControl, TEXT("Ctrl"), TEXT("Ctrl")}, {EKeys::RightControl, TEXT("Ctrl kanan"), TEXT("Ctrl kanan")},
			{EKeys::LeftMouseButton, TEXT("Klik kiri"), TEXT("klik kiri")}, {EKeys::RightMouseButton, TEXT("Klik kanan"), TEXT("klik kanan")}, {EKeys::MiddleMouseButton, TEXT("Klik tengah"), TEXT("klik tengah")},
			{EKeys::Comma, TEXT("Koma"), TEXT("koma")}, {EKeys::Period, TEXT("Titik"), TEXT("titik")},
			// Huruf permainan ini tidak punya gambar untuk kurung siku dan garis miring terbalik.
			{EKeys::LeftBracket, TEXT("Siku buka"), TEXT("kurung siku buka")}, {EKeys::RightBracket, TEXT("Siku tutup"), TEXT("kurung siku tutup")}, {EKeys::Backslash, TEXT("Backslash"), TEXT("Backslash")},
			{EKeys::ThumbMouseButton, TEXT("Mouse 4"), TEXT("Mouse 4")}, {EKeys::ThumbMouseButton2, TEXT("Mouse 5"), TEXT("Mouse 5")},
			{EKeys::CapsLock, TEXT("Caps"), TEXT("Caps Lock")}, {EKeys::PageUp, TEXT("PgUp"), TEXT("Page Up")}, {EKeys::PageDown, TEXT("PgDn"), TEXT("Page Down")},
			{EKeys::Insert, TEXT("Ins"), TEXT("Insert")}, {EKeys::Delete, TEXT("Del"), TEXT("Delete")}, {EKeys::Tab, TEXT("Tab"), TEXT("Tab")},
			{EKeys::Zero, TEXT("0"), TEXT("0")}, {EKeys::One, TEXT("1"), TEXT("1")}, {EKeys::Two, TEXT("2"), TEXT("2")}, {EKeys::Three, TEXT("3"), TEXT("3")}, {EKeys::Four, TEXT("4"), TEXT("4")},
			{EKeys::Five, TEXT("5"), TEXT("5")}, {EKeys::Six, TEXT("6"), TEXT("6")}, {EKeys::Seven, TEXT("7"), TEXT("7")}, {EKeys::Eight, TEXT("8"), TEXT("8")}, {EKeys::Nine, TEXT("9"), TEXT("9")}};
		return Known;
	}
}

const RdtBind::FInfo& RdtBind::Info(EAct Act)
{
	check(Act < EAct::Count);
	return Table()[int32(Act)];
}

FKey RdtBind::Get(EAct Act)
{
	return Keys()[int32(Act)];
}

bool RdtBind::IsAllowed(const FKey& Key, bool bPad, FString& Why)
{
	Why.Reset();
	if (!Key.IsValid() || Key.IsGamepadKey() != bPad)
	{
		Why = bPad ? TEXT("Tekan tombol di stiknya, ya.") : TEXT("Tekan tombol di keyboard, ya.");
		return false;
	}
	if (bPad)
	{
		static const TSet<FKey> Fine = {EKeys::Gamepad_FaceButton_Bottom, EKeys::Gamepad_FaceButton_Right, EKeys::Gamepad_FaceButton_Left, EKeys::Gamepad_FaceButton_Top,
			EKeys::Gamepad_LeftShoulder, EKeys::Gamepad_RightShoulder, EKeys::Gamepad_LeftTrigger, EKeys::Gamepad_RightTrigger, EKeys::Gamepad_LeftThumbstick, EKeys::Gamepad_RightThumbstick};
		if (!Fine.Contains(Key))
		{
			Why = Key == EKeys::Gamepad_DPad_Down ? TEXT("Itu buat tanya Pak Jago. Pilih yang lain, ya.") : Key == EKeys::Gamepad_DPad_Up ? TEXT("Itu buat foto berdua. Pilih yang lain, ya.") : TEXT("Tombol itu tidak bisa dipakai. Pilih yang lain, ya.");
		}
		return Why.IsEmpty();
	}
	if (Key == EKeys::H)
	{
		Why = TEXT("H buat tanya Pak Jago. Pilih yang lain, ya.");
	}
	else if (Key == EKeys::F)
	{
		Why = TEXT("F buat foto berdua. Pilih yang lain, ya.");
	}
	else if (Key == EKeys::F11)
	{
		Why = TEXT("F11 buat layar penuh. Pilih yang lain, ya.");
	}
	else if (Key.IsAxis1D() || Key.IsAxis2D() || Key.IsAxis3D() || Key.IsTouch() || Key == EKeys::Escape || Key == EKeys::Tilde || Key == EKeys::LeftAlt || Key == EKeys::RightAlt || Key == EKeys::LeftCommand ||
		Key == EKeys::RightCommand || Key == EKeys::MouseScrollUp || Key == EKeys::MouseScrollDown || Key == EKeys::AnyKey)
	{
		Why = TEXT("Tombol itu tidak bisa dipakai. Pilih yang lain, ya.");
	}
	return Why.IsEmpty();
}

bool RdtBind::IsSlip(EAct Act, const FKey& Key)
{
	return Key.IsMouseButton() && (Act == EAct::HisTurnLeft || Act == EAct::HisTurnRight || Act == EAct::HerTurnLeft || Act == EAct::HerTurnRight);
}

EAct RdtBind::Set(EAct Act, const FKey& Key)
{
	const int32 Mine = int32(Act);
	EAct Swapped = EAct::Count;
	for (int32 Index = 0; Index < Total; ++Index)
	{
		if (Index != Mine && Shares(Index, Mine) && Keys()[Index] == Key)
		{
			Keys()[Index] = Keys()[Mine];
			Swapped = EAct(Index);
		}
	}
	Keys()[Mine] = Key;
	return Swapped;
}

EAct RdtBind::Twin(EAct Act)
{
	constexpr int32 Side = int32(EAct::HerUp);
	const int32 Index = int32(Act);
	static_assert(int32(EAct::HisPadJump) == Side * 2, "Kedua sisi keyboard harus sama banyak dan sama urutannya");
	return Index < Side ? EAct(Index + Side) : Index < Side * 2 ? EAct(Index - Side) : Act;
}

void RdtBind::SwapSides()
{
	for (int32 Index = 0; Index < int32(EAct::HerUp); ++Index)
	{
		Swap(Keys()[Index], Keys()[int32(Twin(EAct(Index)))]);
	}
}

void RdtBind::Reset(bool bDamar, bool bPad)
{
	for (int32 Index = 0; Index < Total; ++Index)
	{
		const FInfo& Row = Table()[Index];
		if (Row.bDamar == bDamar && Row.bPad == bPad)
		{
			Set(EAct(Index), Row.Default);
		}
	}
}

bool RdtBind::IsDefault(bool bDamar, bool bPad)
{
	for (int32 Index = 0; Index < Total; ++Index)
	{
		const FInfo& Row = Table()[Index];
		if (Row.bDamar == bDamar && Row.bPad == bPad && Keys()[Index] != Row.Default)
		{
			return false;
		}
	}
	return true;
}

void RdtBind::Load(const TMap<FString, FString>& Saved)
{
	TArray<FKey> Fresh;
	bool bGood = true;
	for (int32 Index = 0; Index < Total; ++Index)
	{
		const FInfo& Row = Table()[Index];
		const FString* Found = Saved.Find(Row.Id);
		const FKey Asked = Found ? FKey(**Found) : Row.Default;
		const FKey Key = IsSlip(EAct(Index), Asked) ? Row.Default : Asked;
		FString Why;
		bGood &= IsAllowed(Key, Row.bPad, Why);
		for (int32 Before = 0; Before < Index; ++Before)
		{
			bGood &= !Shares(Before, Index) || Fresh[Before] != Key;
		}
		Fresh.Add(Key);
	}
	if (!bGood)
	{
		Fresh.Reset();
		for (int32 Index = 0; Index < Total; ++Index)
		{
			Fresh.Add(Table()[Index].Default);
		}
	}
	Keys() = Fresh;
}

TMap<FString, FString> RdtBind::Store()
{
	TMap<FString, FString> Out;
	for (int32 Index = 0; Index < Total; ++Index)
	{
		if (Keys()[Index] != Table()[Index].Default)
		{
			Out.Add(Table()[Index].Id, Keys()[Index].ToString());
		}
	}
	return Out;
}

TMap<FString, FString> RdtBind::Scramble()
{
	TMap<FString, FString> Out;
	for (int32 Index = 0; Index < Total; ++Index)
	{
		// Tiap tugas meminjam tombol bawaan tugas berikutnya di alat yang sama.
		int32 Next = Index;
		do
		{
			Next = (Next + 1) % Total;
		}
		while (!Shares(Index, Next));
		Out.Add(Table()[Index].Id, Table()[Next].Default.ToString());
	}
	return Out;
}

FString RdtBind::Name(const FKey& Key)
{
	const FNamed* Found = Names().FindByPredicate([&Key](const FNamed& One) { return One.Key == Key; });
	return Found ? FString(Found->Short) : Key.GetDisplayName(false).ToString();
}

FString RdtBind::Spoken(const FKey& Key, bool bSony)
{
	struct FPadName
	{
		FKey Key;
		const TCHAR* Xbox;
		const TCHAR* Sony;
	};
	static const FPadName Pads[] = {{EKeys::Gamepad_FaceButton_Bottom, TEXT("A"), TEXT("silang")}, {EKeys::Gamepad_FaceButton_Right, TEXT("B"), TEXT("bulat")}, {EKeys::Gamepad_FaceButton_Left, TEXT("X"), TEXT("kotak")},
		{EKeys::Gamepad_FaceButton_Top, TEXT("Y"), TEXT("segitiga")}, {EKeys::Gamepad_LeftShoulder, TEXT("LB"), TEXT("L1")}, {EKeys::Gamepad_RightShoulder, TEXT("RB"), TEXT("R1")},
		{EKeys::Gamepad_LeftTrigger, TEXT("LT"), TEXT("L2")}, {EKeys::Gamepad_RightTrigger, TEXT("RT"), TEXT("R2")}, {EKeys::Gamepad_LeftThumbstick, TEXT("LS"), TEXT("L3")}, {EKeys::Gamepad_RightThumbstick, TEXT("RS"), TEXT("R3")}};
	for (const FPadName& Pad : Pads)
	{
		if (Pad.Key == Key)
		{
			return bSony ? Pad.Sony : Pad.Xbox;
		}
	}
	const FNamed* Found = Names().FindByPredicate([&Key](const FNamed& One) { return One.Key == Key; });
	return Found ? FString(Found->Long) : Name(Key);
}

TArray<EAct> RdtBind::Group(const FString& Mark, bool bPad)
{
	struct FGroup
	{
		const TCHAR* Mark;
		TArray<EAct> Keyboard, Pad;
	};
	static const TArray<FGroup> Known = {
		{TEXT("{P}"), {EAct::HisUse}, {EAct::HisPadUse}}, {TEXT("{Enter}"), {EAct::HisJump}, {EAct::HisPadJump}}, {TEXT("{Lewati}"), {EAct::HisSkip}, {EAct::HisPadSkip}},
		{TEXT("{Jalan}"), {EAct::HisUp, EAct::HisLeft, EAct::HisDown, EAct::HisRight}, {}}, {TEXT("{IJKL}"), {EAct::HisTilt}, {EAct::HisPadTilt}}, {TEXT("{Tembak}"), {EAct::HisUse}, {EAct::HisPadFire}},
		{TEXT("{Atas}"), {EAct::HisUp}, {}}, {TEXT("{AtasBawah}"), {EAct::HisUp, EAct::HisDown}, {}}, {TEXT("{Panah}"), {EAct::HisLeft, EAct::HisRight}, {}}, {TEXT("{Kamera}"), {EAct::HisTurnLeft, EAct::HisTurnRight}, {}}, {TEXT("{KameraK}"), {EAct::HerTurnLeft, EAct::HerTurnRight}, {}},
		{TEXT("{LewatiK}"), {EAct::HerSkip}, {EAct::HerPadSkip}},
		{TEXT("{E}"), {EAct::HerUse}, {EAct::HerPadUse}}, {TEXT("{Spasi}"), {EAct::HerJump}, {EAct::HerPadJump}}, {TEXT("{Shift}"), {EAct::HerGrip}, {EAct::HerPadGrip}},
		{TEXT("{WASD}"), {EAct::HerUp, EAct::HerLeft, EAct::HerDown, EAct::HerRight}, {}},
		{TEXT("{AD}"), {EAct::HerLeft, EAct::HerRight}, {}}};
	const FGroup* Found = Known.FindByPredicate([&Mark](const FGroup& One) { return Mark == One.Mark; });
	return Found ? (bPad ? Found->Pad : Found->Keyboard) : TArray<EAct>();
}
