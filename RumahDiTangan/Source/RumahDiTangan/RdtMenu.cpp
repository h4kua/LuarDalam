#include "RdtMenu.h"
#include "Engine/World.h"
#include "RdtChapters.h"
#include "RdtGameMode.h"
#include "RdtPad.h"
#include "RdtTeman.h"
#include "RdtSound.h"

FRdtMenu::FRdtMenu(ARdtGameMode& InGame)
	: Game(InGame)
{
}

double FRdtMenu::Now() const
{
	return Game.GetWorld()->GetRealTimeSeconds();
}

void FRdtMenu::Sound(const TCHAR* Name, float Volume, float Pitch) const
{
	RdtAsset::Play(Game.GetWorld(), Name, Volume, Pitch);
}

void FRdtMenu::Open(EMenu Page)
{
	if (IsOpen())
	{
		// Kembali nanti harus ke lembar yang sama.
		Stack.Last().Tab = Tab;
	}
	Stack.Add({Page});
	Tab = 0;
	Wanted.Reset();
	News.Reset();
	if (Page == EMenu::Keys)
	{
		bPadKeys = RdtKeys::UsesPad(true);
	}
	if (Page == EMenu::Ready)
	{
		// Stik yang tersambung langsung dianggap dipegang, supaya kartunya benar sebelum ada yang menyentuh apa pun.
		for (const bool bDamar : {true, false})
		{
			RdtKeys::Note(bDamar, RdtPad::IsConnected(RdtPad::PlayerFor(bDamar)));
		}
	}
	OpenTime = MoveTime = Now();
	const TArray<FRdtMenuItem> Items = GetItems();
	while (Items.IsValidIndex(Stack.Last().Choice) && !Items[Stack.Last().Choice].bEnabled)
	{
		++Stack.Last().Choice;
	}
}

void FRdtMenu::Close()
{
	Stack.Reset();
	Wanted.Reset();
	Boxes.Reset();
	TabBoxes.Reset();
}

void FRdtMenu::Back()
{
	if (Stack.Num() > 1)
	{
		Stack.Pop();
		Tab = Stack.Last().Tab;
		OpenTime = MoveTime = Now();
		Sound(TEXT("ui_buka"), 0.5f, 0.85f);
	}
	else if (IsOpen() && GetPage() == EMenu::Pause)
	{
		Game.SetPaused(false);
	}
}

void FRdtMenu::Move(int32 Step)
{
	const TArray<FRdtMenuItem> Items = GetItems();
	if (Step == 0 || Items.Num() == 0)
	{
		return;
	}
	int32 Next = Stack.Last().Choice;
	do
	{
		Next = (Next + Step + Items.Num()) % Items.Num();
	}
	while (!Items[Next].bEnabled && Next != Stack.Last().Choice);
	Point(Next);
}

void FRdtMenu::Point(int32 Choice)
{
	const TArray<FRdtMenuItem> Items = GetItems();
	if (Items.IsValidIndex(Choice) && Items[Choice].bEnabled && Choice != Stack.Last().Choice)
	{
		Stack.Last().Choice = Choice;
		MoveTime = Now();
		Sound(TEXT("ui_lanjut"), 0.4f, 0.96f + 0.05f * (Choice % 4));
	}
}

TArray<FString> FRdtMenu::GetTabs() const
{
	if (!IsOpen())
	{
		return TArray<FString>();
	}
	return GetPage() == EMenu::Settings ? TArray<FString>{TEXT("Suara"), TEXT("Gambar"), TEXT("Tombol"), TEXT("Bantuan")}
		: GetPage() == EMenu::Keys ? TArray<FString>{TEXT("Damar"), TEXT("Kirana")} : TArray<FString>();
}

void FRdtMenu::Turn(int32 Step)
{
	const int32 Count = GetTabs().Num();
	if (Step == 0 || Count == 0)
	{
		return;
	}
	Tab = (Tab + Step + Count) % Count;
	News.Reset();
	if (GetPage() == EMenu::Keys)
	{
		bPadKeys = RdtKeys::UsesPad(Tab == 0);
	}
	Stack.Last().Choice = 0;
	OpenTime = MoveTime = Now() - 0.13;
	Sound(TEXT("ui_buka"), 0.5f, 1.1f);
}

void FRdtMenu::Trade()
{
	URdtProgress* Saved = Game.GetProgress();
	if (RdtPad::IsConnected(0) || RdtPad::IsConnected(1))
	{
		const bool bHis = RdtKeys::UsesPad(true), bHers = RdtKeys::UsesPad(false);
		Saved->bSwapPads = !Saved->bSwapPads;
		RdtKeys::Note(true, bHers);
		RdtKeys::Note(false, bHis);
	}
	else if (RdtTeman::IsSplit())
	{
		Saved->FriendFor = RdtTeman::Choice == 1 ? 2 : 1;
	}
	else
	{
		RdtBind::SwapSides();
		Saved->Keys = RdtBind::Store();
	}
	Game.ApplySettings();
	OpenTime = Now() - 0.13;
}

void FRdtMenu::Change(int32 Step)
{
	if (GetPage() == EMenu::Ready)
	{
		// Pilihannya berjajar ke samping.
		Move(Step);
		return;
	}
	const TArray<FRdtMenuItem> Items = GetItems();
	const int32 Choice = Stack.Last().Choice;
	if (Step != 0 && GetPage() == EMenu::Keys && Items.IsValidIndex(Choice) && !Items[Choice].Change)
	{
		// Kolom kedua pemain bersebelahan, jadi panah ke samping pindah ke kolom sebelahnya di baris yang sama.
		if ((Step > 0) == (Tab == 0))
		{
			Turn(Step);
			Stack.Last().Choice = FMath::Min(Choice, GetItems().Num() - 1);
		}
		return;
	}
	if (Step != 0 && Items.IsValidIndex(Choice) && Items[Choice].Change)
	{
		Items[Choice].Change(Step);
		MoveTime = Now();
		Sound(TEXT("ui_lanjut"), 0.5f, Step > 0 ? 1.12f : 0.9f);
	}
}

void FRdtMenu::Press()
{
	const TArray<FRdtMenuItem> Items = GetItems();
	const int32 Choice = Stack.Last().Choice;
	if (!Items.IsValidIndex(Choice) || !Items[Choice].bEnabled)
	{
		return;
	}
	Sound(TEXT("ui_tugas"), 0.5f);
	// Salinannya dipegang di sini, karena menekan bisa menutup menu ini.
	const FRdtMenuItem Item = Items[Choice];
	if (Item.Press)
	{
		Item.Press();
	}
	else if (Item.Change)
	{
		Item.Change(1);
	}
}

void FRdtMenu::Tell(const FString& Text)
{
	News = Text;
	NewsTime = Now();
}

void FRdtMenu::Listen(const TArray<EAct>& Acts)
{
	Before = RdtBind::Store();
	Wanted = Acts;
	News.Reset();
	ListenTime = Now();
}

void FRdtMenu::StopListening(bool bKeep)
{
	Wanted.Reset();
	ListenTime = Now();
	// Tekanan yang mengakhiri ini tidak boleh ikut menekan barisnya lagi.
	OpenTime = Now() - 0.01;
	if (!bKeep)
	{
		RdtBind::Load(Before);
		Tell(TEXT("Tidak jadi. Tombolnya masih yang lama."));
		Sound(TEXT("ui_buka"), 0.5f, 0.85f);
		return;
	}
	Game.GetProgress()->Keys = RdtBind::Store();
	Game.ApplySettings();
	Sound(TEXT("ui_tugas"), 0.6f, 1.15f);
}

void FRdtMenu::Hear(const FKey& Key)
{
	if (!IsListening())
	{
		return;
	}
	const EAct Act = Wanted[0];
	const RdtBind::FInfo& Info = RdtBind::Info(Act);
	FString Why;
	ListenTime = Now();
	if (RdtBind::IsSlip(Act, Key))
	{
		Why = TEXT("Mouse sudah memutar kamera. Pilih tombol di keyboard, ya.");
	}
	if (!Why.IsEmpty() || !RdtBind::IsAllowed(Key, Info.bPad, Why))
	{
		Tell(Why);
		Sound(TEXT("ui_buka"), 0.5f, 0.7f);
		return;
	}
	const FKey Old = RdtBind::Get(Act);
	const EAct Swapped = RdtBind::Set(Act, Key);
	const bool bSony = RdtPad::GetKind(RdtPad::PlayerFor(Info.bDamar)) == EPadKind::PlayStation;
	if (Swapped != EAct::Count && !Wanted.Contains(Swapped))
	{
		const RdtBind::FInfo& Other = RdtBind::Info(Swapped);
		Tell(FString::Printf(TEXT("Tertukar: %s %s sekarang pakai %s."), Other.bDamar ? TEXT("Damar") : TEXT("Kirana"), Other.Text, *RdtBind::Spoken(Old, bSony)));
	}
	else if (Swapped == EAct::Count)
	{
		Tell(FString::Printf(TEXT("Sip. %s %s sekarang pakai %s."), Info.bDamar ? TEXT("Damar") : TEXT("Kirana"), Info.Text, *RdtBind::Spoken(Key, bSony)));
	}
	MoveTime = Now();
	Wanted.RemoveAt(0);
	if (Wanted.Num() == 0)
	{
		StopListening(true);
	}
	else
	{
		Sound(TEXT("ui_lanjut"), 0.6f, 1.05f);
	}
}

const TCHAR* FRdtMenu::GetTitle() const
{
	switch (GetPage())
	{
	case EMenu::Fresh: return TEXT("Mulai dari awal?");
	case EMenu::Ready: return TEXT("Siapa pegang apa?");
	case EMenu::Settings: return TEXT("Pengaturan");
	case EMenu::Keys: return TEXT("Ganti tombol");
	case EMenu::Pause: return TEXT("Jeda");
	default: return TEXT("Gendong Rumah");
	}
}

TArray<FRdtMenuItem> FRdtMenu::GetItems(int32 Sheet, bool bStick) const
{
	URdtProgress* Saved = Game.GetProgress();
	FRdtMenu* Self = const_cast<FRdtMenu*>(this);
	ARdtGameMode* Mode = &Game;
	const FRdtMenuItem Settings{TEXT("Pengaturan"), TEXT("Suara, gambar, tombol, dan bantuan"), -1, FString(), true, [Self] { Self->Open(EMenu::Settings); }};
	const FRdtMenuItem Keys{TEXT("Ganti tombol"), TEXT("Tombol Damar dan Kirana, keyboard atau stik"), -1, FString(), true, [Self] { Self->Open(EMenu::Keys); }};
	const FRdtMenuItem Return{TEXT("Kembali"), FString(), -1, FString(), true, [Self] { Self->Back(); }};
	switch (GetPage())
	{
	case EMenu::Title:
	{
		// Pemain hanya melihat satu cerita. Bab 1 yang lama tinggal dibuka uji otomatis dan -RdtMulai=.
		const bool bSaved = !Saved->NightPart.IsEmpty();
		return {
			{TEXT("Lanjutkan"), bSaved ? FRdtPart::Find(Saved->NightPart).Title : TEXT("Belum pernah main"), -1, FString(), bSaved, [Mode] { Mode->Continue(); }},
			{TEXT("Main Baru"), TEXT("Mulai dari malam Kirana pulang"), -1, FString(), true, [Self, bSaved] { Self->Open(bSaved ? EMenu::Fresh : EMenu::Ready); }},
			Settings, Keys,
			// Ditulis dalam bahasa tujuannya, supaya yang tidak paham bahasa sekarang tetap menemukannya.
			{Saved->Language == 1 ? TEXT("Bahasa Indonesia") : TEXT("English"), Saved->Language == 1 ? TEXT("Ganti tulisan dan suaranya ke bahasa Indonesia") : TEXT("Switch to English, text and voices"), -1, FString(), true, [Saved, Mode]
			{
				Saved->Language = Saved->Language == 1 ? 0 : 1;
				Mode->ApplySettings();
			}},
			{TEXT("Keluar"), TEXT("Tenang, sudah tersimpan"), -1, FString(), true, [Mode] { Mode->Quit(); }}};
	}
	case EMenu::Fresh:
		return {{TEXT("Tidak jadi"), TEXT("Permainan yang lama aman"), -1, FString(), true, [Self] { Self->Back(); }},
			{TEXT("Ya, dari awal"), TEXT("Permainan yang lama dihapus"), -1, FString(), true, [Self] { Self->Open(EMenu::Ready); }}};
	case EMenu::Ready:
		return {{TEXT("Mulai"), FString(), -1, FString(), true, [Mode] { Mode->StartFresh(); }},
			{TEXT("Tukar"), FString(), -1, FString(), true, [Self] { Self->Trade(); }}, Keys, Return};
	case EMenu::Pause:
		return {{TEXT("Lanjut main"), FString(), -1, FString(), true, [Self] { Self->Back(); }},
			{TEXT("Aku nyangkut"), TEXT("Balik ke tempat aman, tidak ada yang hilang"), -1, FString(), true, [Mode] { Mode->ReturnToSafety(); }},
			{TEXT("Ulang bagian ini"), TEXT("Balik ke awal bagian ini"), -1, FString(), true, [Mode] { Mode->Restart(); }},
			Settings, Keys,
			{TEXT("Menu awal"), TEXT("Tenang, sudah tersimpan"), -1, FString(), true, [Mode] { Mode->ReturnToAlbum(); }}};
	case EMenu::Settings:
	{
		auto Slider = [Saved, Mode](const TCHAR* Text, const TCHAR* Note, int32 URdtProgress::* Field, int32 Least)
		{
			return FRdtMenuItem{Text, Note, Saved->*Field, FString(), true, nullptr, [Saved, Mode, Field, Least](int32 Step)
			{
				Saved->*Field = FMath::Clamp(Saved->*Field + Step, Least, 10);
				Mode->ApplySettings();
			}};
		};
		auto Switch = [Saved, Mode](const TCHAR* Text, const TCHAR* Note, bool URdtProgress::* Field, const TCHAR* On, const TCHAR* Off)
		{
			FRdtMenuItem Item{Text, Note, -1, Saved->*Field ? On : Off, true, nullptr, [Saved, Mode, Field](int32)
			{
				Saved->*Field = !(Saved->*Field);
				Mode->ApplySettings();
			}};
			Item.Lit = Saved->*Field;
			return Item;
		};
		auto Pick = [Saved, Mode](const TCHAR* Text, const TCHAR* Note, int32 URdtProgress::* Field, const TArray<FString>& Names)
		{
			const int32 Count = Names.Num();
			return FRdtMenuItem{Text, Note, -1, Names[FMath::Clamp(Saved->*Field, 0, Count - 1)], true, nullptr, [Saved, Mode, Field, Count](int32 Step)
			{
				Saved->*Field = (Saved->*Field + Step + Count) % Count;
				Mode->ApplySettings();
			}};
		};
		switch (Sheet)
		{
		case 1:
			return {Pick(TEXT("Mutu gambar"), TEXT("Otomatis: turun sendiri kalau komputernya berat"), &URdtProgress::Quality, {TEXT("otomatis"), TEXT("ringan"), TEXT("sedang"), TEXT("bagus")}),
				Pick(TEXT("Batas FPS"), TEXT("Batasi supaya laptop tidak cepat panas"), &URdtProgress::FrameCap, {TEXT("bebas"), TEXT("30"), TEXT("60"), TEXT("120")}),
				Slider(TEXT("Kecerahan"), TEXT("Naikkan kalau gambarnya terlalu gelap"), &URdtProgress::Bright, 0),
				{TEXT("Layar penuh"), TEXT("Bisa juga tekan F11"), -1, Game.IsFullscreen() ? TEXT("ya") : TEXT("tidak"), true, nullptr, [Mode](int32) { Mode->ToggleFullscreen(); }, {}, Game.IsFullscreen() ? 1 : 0},
				Return};
		case 2:
			return {Keys, Slider(TEXT("Kecepatan kamera"), TEXT("Mouse, stik kanan, dan tombol kamera"), &URdtProgress::LookSpeed, 1),
				Pick(TEXT("Mouse dipegang"), TEXT("Dipakai kalau kalian berdua di satu keyboard"), &URdtProgress::MouseFor, {TEXT("otomatis"), TEXT("Damar"), TEXT("Kirana")}),
				Pick(TEXT("Teman online jadi"), TEXT("Lewat Parsec, keyboard kalian dipisah sendiri"), &URdtProgress::FriendFor, {TEXT("otomatis"), TEXT("Damar"), TEXT("Kirana"), TEXT("jangan dipisah")}),
				Switch(TEXT("Balik atas bawah"), TEXT("Dorong ke atas untuk melihat ke bawah"), &URdtProgress::bInvert, TEXT("ya"), TEXT("tidak")),
				Switch(TEXT("Kamera ikut miring"), TEXT("Matikan kalau layar Kirana bikin pusing"), &URdtProgress::bFollow, TEXT("ya"), TEXT("tidak")),
				Switch(TEXT("Getaran stik"), TEXT("Langkah Damar terasa sampai ke stik Kirana"), &URdtProgress::bRumble, TEXT("ya"), TEXT("tidak")),
				Return};
		case 3:
			return {Pick(TEXT("Petunjuk Pak Jago"), TEXT("Tetap bisa ditanya kapan saja"), &URdtProgress::HintRate, {TEXT("kalau ditanya"), TEXT("jarang"), TEXT("sering")}),
				Switch(TEXT("Tutorial"), TEXT("Kartu yang menerangkan tombol waktu pertama kali dipakai"), &URdtProgress::bLessons, TEXT("ya"), TEXT("tidak")),
				Switch(TEXT("Panah penunjuk"), TEXT("Muncul waktu pindah tempat, atau sesudah dua kali tanya"), &URdtProgress::bArrow, TEXT("ya"), TEXT("tidak")),
				Switch(TEXT("Jeda hentakan"), TEXT("Berhenti sekejap saat ada benturan besar"), &URdtProgress::bFreeze, TEXT("ya"), TEXT("tidak")),
				Pick(TEXT("Ukuran tulisan"), TEXT("Tulisan percakapan dan tugas"), &URdtProgress::TextSize, {TEXT("kecil"), TEXT("sedang"), TEXT("besar")}),
				Pick(TEXT("Kecepatan tulisan"), TEXT("Seberapa cepat percakapannya muncul"), &URdtProgress::TextSpeed, {TEXT("pelan"), TEXT("sedang"), TEXT("cepat")}),
				Return};
		default:
			return {Slider(TEXT("Semua suara"), TEXT("Musik, tokoh, dan suara sekitar sekaligus"), &URdtProgress::Volume, 0), Slider(TEXT("Musik"), TEXT("Musiknya saja"), &URdtProgress::Music, 0),
				Slider(TEXT("Suara tokoh"), TEXT("Damar, Kirana, Pak Jago, dan Nenek"), &URdtProgress::Voice, 0),
				Pick(TEXT("Bahasa"), TEXT("Tulisan dan suara tokohnya ikut berganti"), &URdtProgress::Language, {TEXT("Indonesia"), TEXT("English")}), Return};
		}
	}
	case EMenu::Keys:
	{
		const bool bDamar = Sheet == 0, bPad = bStick;
		auto Row = [Self](const TCHAR* Text, const TCHAR* Note, const TArray<EAct>& Acts)
		{
			FRdtMenuItem Item{Text, Note, -1, FString(), true, [Self, Acts] { Self->Listen(Acts); }};
			Item.Acts = Acts;
			return Item;
		};
		TArray<FRdtMenuItem> Items = {{TEXT("Atur tombol"), TEXT("Daftar di bawahnya ikut berganti"), -1, bPad ? TEXT("stik") : TEXT("keyboard"), true, nullptr, [Self](int32)
			{
				Self->bPadKeys = !Self->bPadKeys;
				Self->News.Reset();
			}}};
		const TCHAR* One = TEXT("Tekan Enter, lalu tekan tombol yang kamu mau");
		if (bDamar && !bPad)
		{
			Items.Append({Row(TEXT("Jalan"), TEXT("Tekan empat tombol: maju, kiri, mundur, kanan"), {EAct::HisUp, EAct::HisLeft, EAct::HisDown, EAct::HisRight}), Row(TEXT("Lompat"), One, {EAct::HisJump}), Row(TEXT("Ambil, pakai, tembak"), One, {EAct::HisUse}),
				Row(TEXT("Miringkan rumah, bidik"), TEXT("Tahan tombol ini, lalu arahkan pakai tombol jalan"), {EAct::HisTilt}),
				Row(TEXT("Putar kamera"), TEXT("Tekan dua tombol: kiri, lalu kanan"), {EAct::HisTurnLeft, EAct::HisTurnRight}), Row(TEXT("Lewati obrolan"), One, {EAct::HisSkip})});
		}
		else if (bDamar)
		{
			Items.Append({Row(TEXT("Lompat"), One, {EAct::HisPadJump}), Row(TEXT("Ambil, pakai"), One, {EAct::HisPadUse}), Row(TEXT("Tembak, lempar"), One, {EAct::HisPadFire}), Row(TEXT("Miringkan rumah, bidik"), TEXT("Tahan tombol ini, lalu gerakkan stik kanan"), {EAct::HisPadTilt}), Row(TEXT("Lewati obrolan"), One, {EAct::HisPadSkip})});
		}
		else if (!bPad)
		{
			Items.Append({Row(TEXT("Jalan"), TEXT("Tekan empat tombol: maju, kiri, mundur, kanan"), {EAct::HerUp, EAct::HerLeft, EAct::HerDown, EAct::HerRight}), Row(TEXT("Lompat"), One, {EAct::HerJump}), Row(TEXT("Ambil, pakai"), One, {EAct::HerUse}),
				Row(TEXT("Pegangan"), TEXT("Ditahan selagi rumahnya miring"), {EAct::HerGrip}), Row(TEXT("Putar kamera"), TEXT("Tekan dua tombol: kiri, lalu kanan"), {EAct::HerTurnLeft, EAct::HerTurnRight}), Row(TEXT("Lewati obrolan"), One, {EAct::HerSkip})});
		}
		else
		{
			Items.Append({Row(TEXT("Lompat"), One, {EAct::HerPadJump}), Row(TEXT("Ambil, pakai"), One, {EAct::HerPadUse}), Row(TEXT("Pegangan"), One, {EAct::HerPadGrip}), Row(TEXT("Lewati obrolan"), One, {EAct::HerPadSkip})});
		}
		if (bPad)
		{
			Items.Add({TEXT("Stik pertama untuk"), TEXT("Tukar siapa yang pegang stik pertama"), -1, Saved->bSwapPads ? TEXT("Kirana") : TEXT("Damar"), true, nullptr, [Saved, Mode](int32)
				{
					Saved->bSwapPads = !Saved->bSwapPads;
					Mode->ApplySettings();
				}});
		}
		else
		{
			Items.Add({TEXT("Tukar tombol berdua"), TEXT("Damar jadi pakai tombol Kirana, dan sebaliknya"), -1, FString(), true, [Self, Saved, Mode]
				{
					RdtBind::SwapSides();
					Saved->Keys = RdtBind::Store();
					Mode->ApplySettings();
					Self->Tell(TEXT("Sip. Sisi keyboard kalian sudah bertukar."));
				}});
		}
		const bool bSame = RdtBind::IsDefault(bDamar, bPad);
		Items.Add({TEXT("Pakai tombol bawaan"), bDamar ? TEXT("Cuma tombol Damar yang dibalikkan") : TEXT("Cuma tombol Kirana yang dibalikkan"), -1, FString(), !bSame, [Self, Saved, Mode, bDamar, bPad]
			{
				RdtBind::Reset(bDamar, bPad);
				Saved->Keys = RdtBind::Store();
				Mode->ApplySettings();
				Self->Move(1);
				Self->Tell(bDamar ? TEXT("Tombol Damar sudah seperti semula.") : TEXT("Tombol Kirana sudah seperti semula."));
			}});
		Items.Add(Return);
		return Items;
	}
	default:
		return {Return};
	}
}
