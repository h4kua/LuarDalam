#include "RdtHUD.h"
#include "RdtWords.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/Texture2D.h"
#include "HouseStateSubsystem.h"
#include "RdtChapters.h"
#include "RdtCharacters.h"
#include "RdtGameMode.h"
#include "RdtHudStyle.h"
#include "RdtMenu.h"
#include "RdtPad.h"
#include "RdtTeman.h"
#include "RdtStory.h"

using namespace RdtStyle;

// Semua halaman menu memakai aturan yang sama: rata kiri, satu lembar polos, dan satu penanda pilihan, yaitu jarum yang menjahit garis di bawahnya.

FVector2D ARdtHUD::GetCorner() const
{
	const APlayerController* Holder = GetOwningPlayerController();
	const ULocalPlayer* Player = Holder ? Holder->GetLocalPlayer() : nullptr;
	if (bWhole || !Player || !Player->ViewportClient)
	{
		return FVector2D::ZeroVector;
	}
	FVector2D Screen;
	Player->ViewportClient->GetViewportSize(Screen);
	return FVector2D(Player->Origin) * Screen;
}

void ARdtHUD::Thread(double From, double To, double Y, double Age, const FLinearColor& Color, float Alpha)
{
	// Cepat di awal, melambat di ujung, seperti benang yang ditarik sampai kencang.
	const double Part = 1.0 - FMath::Cube(1.0 - FMath::Clamp(Age / 0.32, 0.0, 1.0)), Tip = From + (To - From) * Part;
	constexpr double Step = 30.0, Long = 19.0, Thick = 5.0;
	for (int32 Index = 0; From + Index * Step < Tip - 4.0; ++Index)
	{
		const double A = From + Index * Step, B = FMath::Min(A + Long, Tip), Wave = 1.0 * FMath::Sin(Index * 2.3);
		Line(FVector2D(A, Y + Wave + 2.2), FVector2D(B, Y - Wave + 2.2), Thick, FLinearColor(0.03f, 0.015f, 0.01f, 0.35f * Alpha));
		Line(FVector2D(A, Y + Wave), FVector2D(B, Y - Wave), Thick, Faded(Color, Alpha));
	}
	// Selama menjahit jarumnya naik turun. Sesudah sampai ia beristirahat dan bergoyang pelan.
	const double Dip = Part < 0.999 ? 15.0 * FMath::Sin(Tip * 0.105) : -9.0 + 2.5 * FMath::Sin(Now * 2.4);
	const FVector2D Way = FVector2D(1.0, 0.0).GetRotated(Dip), Eye(Tip + 5.0, Y);
	Line(Eye + FVector2D(1.0, 3.0), Eye + Way * 46.0 + FVector2D(1.0, 3.0), 5.0, FLinearColor(0.03f, 0.015f, 0.01f, 0.35f * Alpha));
	Line(Eye, Eye + Way * 34.0, 6.0, Faded(FLinearColor(FColor(122, 128, 138)), Alpha));
	Line(Eye + Way * 30.0, Eye + Way * 47.0, 3.2, Faded(FLinearColor(FColor(150, 156, 166)), Alpha));
	Line(Eye + FVector2D(1.0, -1.0), Eye + Way * 42.0 + FVector2D(0.0, -1.0), 2.2, Faded(FLinearColor(FColor(236, 240, 246)), Alpha));
	Line(Eye + Way * 4.0, Eye + Way * 10.0, 2.0, Faded(Ink, Alpha));
}

void ARdtHUD::Sheet(const FBox2D& Area, double Age)
{
	const float Open = Spring(Age, 15.0);
	const FTwist Whole(Canvas, Area.GetCenter() * Unit, 0.0f, 0.97f + 0.03f * Open);
	const FVector2D Size = Area.GetSize();
	Quilt(TEXT("Lembar"), Area.Min.X, Area.Min.Y, Size.X, Size.Y, 1.0f);
}

float ARdtHUD::Flow(const FString& Text, float X, float Y, float Width, const TCHAR* Style, float Size, const FLinearColor& Color)
{
	TArray<FString> Words;
	RdtWords::Say(Text).ParseIntoArray(Words, TEXT(" "));
	FString Row;
	auto Put = [&]
	{
		WriteRaw(Row, X, Y - Size * 0.68f, Style, Size, Color);
		Y += Size * 1.34f;
	};
	for (const FString& Word : Words)
	{
		const FString Longer = Row.IsEmpty() ? Word : Row + TEXT(" ") + Word;
		if (!Row.IsEmpty() && MeasureRaw(Longer, Style, Size) > Width)
		{
			Put();
			Row = Word;
		}
		else
		{
			Row = Longer;
		}
	}
	Put();
	return Y;
}

FBox2D ARdtHUD::Hints(const TArray<TPair<FString, FString>>& Keys, float Left, float CenterY, float Alpha)
{
	constexpr float Knob = 34.0f, Size = 23.0f, Gap = 34.0f;
	FBox2D Last(ForceInit);
	for (const TPair<FString, FString>& Hint : Keys)
	{
		const float From = Left;
		Left += Button(Hint.Key, Left, CenterY, Knob, 0.95f * Alpha) + 11.0f;
		Shade(Hint.Value, Left, CenterY, Bold, Size, Faded(Cream, 0.92f * Alpha));
		Left += Measure(Hint.Value, Bold, Size) + Gap;
		Last = FBox2D(FVector2D(From, CenterY - 30.0f), FVector2D(Left - Gap, CenterY + 30.0f));
	}
	return Last;
}

void ARdtHUD::DrawRows(FRdtMenu& Menu, const TArray<FRdtMenuItem>& Items, float From, float To, float Top, float Row, float Size, bool bLive, bool bSony)
{
	const float RowWide = To - From, Dim = bLive ? 1.0f : 0.78f;
	const FVector2D Corner = GetCorner();
	// Pilihan terakhir selalu Kembali. Ia digambar sebagai petunjuk di bawah lembar.
	for (int32 Index = 0; Index < Items.Num() - 1; ++Index)
	{
		const FRdtMenuItem& Item = Items[Index];
		const bool bHere = bLive && Index == Menu.GetChoice();
		const float Y = Top + Index * Row;
		if (bLive)
		{
			Menu.Boxes[Index] = FBox2D(Corner + FVector2D(From, Y - Row * 0.5f) * Unit, Corner + FVector2D(To, Y + Row * 0.5f) * Unit);
		}
		if (bHere && Menu.GetPage() == EMenu::Keys)
		{
			// Sebaris penuh diberi warna: yang akan diganti kelihatan sekali lirik.
			Paper(FBox2D(FVector2D(From - 18.0f, Y - Row * 0.5f + 2.0f), FVector2D(To + 14.0f, Y + Row * 0.5f - 2.0f)), Mustard.CopyWithNewOpacity(0.30f));
		}
		else if (bHere)
		{
			Thread(From, To - 48.0f, Y + Row * 0.5f - 9.0f, Menu.GetMoveAge(), Brick);
		}
		const FLinearColor Color = Faded(bHere ? Brick : Ink, Dim * (Item.bEnabled ? 1.0f : 0.38f));
		Write(Item.Text, From, Y - Size * 0.68f, Bold, Size, Color);
		if (Item.Acts.Num() && bHere && Menu.IsListening())
		{
			// Barisnya berkedip menunggu, dan menyebut tombol mana yang sedang ditunggu.
			const FString Ask = Item.Acts.Num() > 1 ? FString::Printf(TEXT("%s?"), RdtBind::Info(Menu.GetWanted()).Text) : FString(TEXT("tekan tombol..."));
			Write(Ask, To - Measure(Ask, Bold, Size), Y - Size * 0.68f, Bold, Size, Brick.CopyWithNewOpacity(0.65f + 0.35f * FMath::Sin(Now * 7.0)));
		}
		else if (Item.Acts.Num())
		{
			const TArray<FGlyph> Caps = GetGlyphs(Item.Acts, bSony);
			const float Knob = 42.0f * FMath::Min(1.0f, RowWide * 0.5f / GlyphWidth(Caps, 42.0f));
			DrawGlyphs(Caps, To - GlyphWidth(Caps, Knob), Y, Knob, Dim);
		}
		else if (Item.Lit >= 0)
		{
			// Sakelar: kancingnya bergeser di lubangnya.
			constexpr float Long = 74.0f, High = 34.0f;
			const float Slide = bHere ? FMath::Clamp(float(Menu.GetMoveAge()) / 0.14f, 0.0f, 1.0f) : 1.0f, Way = Item.Lit ? Slide : 1.0f - Slide;
			const FVector2D A(To - Long + High * 0.5f, Y), B(To - High * 0.5f, Y);
			const FLinearColor Slot = Faded(FMath::Lerp(FLinearColor(FColor(176, 160, 138)), Leaf, Way), Dim);
			Ring(A, 0.0, High * 0.5f, Slot, 24);
			Ring(B, 0.0, High * 0.5f, Slot, 24);
			Paper(FBox2D(FVector2D(A.X, Y - High * 0.5f), FVector2D(B.X, Y + High * 0.5f)), Slot);
			const float X = FMath::Lerp(float(A.X), float(B.X), Way), Knob = 44.0f;
			Picture(TEXT("Kancing"), FBox2D(FVector2D(X - Knob * 0.5f, Y - Knob * 0.5f), FVector2D(X + Knob * 0.5f, Y + Knob * 0.5f)), Faded(FLinearColor::White, Dim));
			Write(Item.Value, To - Long - 18.0f - Measure(Item.Value, Plain, Size * 0.86f), Y - Size * 0.86f * 0.68f, Plain, Size * 0.86f, Faded(Ink, 0.75f * Dim));
		}
		else if (Item.Level >= 0)
		{
			const float Start = From + RowWide * float(1.0 - FRdtMenu::PipPart), End = To - 20.0f, X = FMath::Lerp(Start, End, Item.Level / 10.0f), Knob = bHere ? 44.0f : 38.0f;
			Line(FVector2D(Start, Y), FVector2D(End, Y), 6.0, Faded(Ink, 0.2f * Dim));
			if (Item.Level > 0)
			{
				Line(FVector2D(Start, Y), FVector2D(X, Y), 8.0, Faded(Leaf, Dim));
			}
			DrawGlyphs({{FGlyph::Text, FString::FromInt(Item.Level)}}, X - Knob * 0.5f, Y, Knob, Dim);
		}
		else
		{
			// Panah kecil: dua untuk nilai yang bisa digeser, satu untuk halaman yang bisa dibuka.
			auto Arrow = [&](float X, float Way)
			{
				const FLinearColor Shaft = Faded(bHere ? Brick : Ink, Dim * (bHere ? 1.0f : 0.4f));
				const FVector2D Tip(X + (bHere ? Way * 2.5f * FMath::Sin(Now * 6.0) : 0.0), Y);
				Line(Tip, Tip + FVector2D(-Way * 9.0, -9.0), 4.5, Shaft);
				Line(Tip, Tip + FVector2D(-Way * 9.0, 9.0), 4.5, Shaft);
			};
			if (Item.Change)
			{
				const float Wider = Measure(Item.Value, Bold, Size * 0.92f), Room = FMath::Max(196.0f, Wider + 60.0f);
				Arrow(To - 6.0f, 1.0f);
				Arrow(To - Room - 6.0f, -1.0f);
				Write(Item.Value, To - 6.0f - (Room + Wider) * 0.5f, Y - Size * 0.92f * 0.68f, Bold, Size * 0.92f, Color);
			}
			else if (Item.bEnabled && Item.Press && Menu.GetPage() != EMenu::Keys)
			{
				Arrow(To - 6.0f, 1.0f);
			}
		}
	}
}

void ARdtHUD::DrawSettings(FRdtMenu& Menu)
{
	const TArray<FRdtMenuItem> Items = Menu.GetItems();
	const TArray<FString> Tabs = Menu.GetTabs();
	const float Left = bWhole ? 110.0f : 26.0f, Width = bWhole ? 1060.0f : Wide - 52.0f, Height = 850.0f, Top = 70.0f + (Tall - 1080.0f) * 0.5f;
	const float Side = bWhole ? 104.0f : 88.0f, From = Left + Side, To = Left + Width - Side, Size = bWhole ? 32.0f : 28.0f;
	const FVector2D Corner = GetCorner();
	Sheet(FBox2D(FVector2D(Left, Top), FVector2D(Left + Width, Top + Height)), Menu.GetAge());
	Write(Menu.GetTitle(), From, Top + 128.0f - 62.0f * 0.68f, Bold, 62.0f, Ink);
	// Nama lembarnya label kain. Yang terbuka berwarna, yang lain tulisan biasa.
	Menu.TabBoxes.SetNum(Tabs.Num());
	float X = From + 30.0f;
	for (int32 Index = 0; Index < Tabs.Num(); ++Index)
	{
		const bool bHere = Index == Menu.GetTab();
		const float Long = Measure(Tabs[Index], Bold, Size), Y = Top + 214.0f;
		if (bHere)
		{
			Label(Tabs[Index], X + Long * 0.5f, Y, Size, Denim);
		}
		else
		{
			Write(Tabs[Index], X, Y - Size * 0.68f, Bold, Size, Faded(Ink, 0.55f));
		}
		Menu.TabBoxes[Index] = FBox2D(Corner + FVector2D(X - 20.0f, Y - 34.0f) * Unit, Corner + FVector2D(X + Long + 20.0f, Y + 38.0f) * Unit);
		X += Long + (bWhole ? 72.0f : 50.0f);
	}
	Menu.Boxes.SetNum(Items.Num());
	DrawRows(Menu, Items, From, To, Top + 310.0f, FMath::Min(80.0f, 340.0f / FMath::Max(1, Items.Num() - 2)), Size, true, false);
	if (Menu.GetChoice() < Items.Num() - 1)
	{
		Flow(Items[Menu.GetChoice()].Note, From, Top + Height - 116.0f, To - From, Plain, 27.0f, Faded(Ink, 0.78f));
	}
	const FBox2D Away = Hints({{TEXT("Q E"), TEXT("ganti lembar")}, {TEXT("Kiri Kanan"), TEXT("ubah")}, {TEXT("Balik"), TEXT("kembali")}}, Left + 8.0f, Top + Height + 52.0f);
	Menu.Boxes.Last() = FBox2D(Corner + Away.Min * Unit, Corner + Away.Max * Unit);
	if (Menu.GetChoice() == Items.Num() - 1)
	{
		Thread(Away.Min.X, Away.Max.X, Away.Max.Y + 2.0, Menu.GetMoveAge(), Mustard);
	}
}

void ARdtHUD::DrawBinds(FRdtMenu& Menu, bool bKirana)
{
	const int32 Which = bKirana ? 1 : 0;
	const bool bLive = Menu.GetTab() == Which;
	const TArray<FRdtMenuItem> Live = Menu.GetItems(), Items = bLive ? Live : Menu.GetItems(Which, RdtKeys::UsesPad(!bKirana));
	const float Width = bWhole ? FMath::Min(1520.0f, Wide - 120.0f) : Wide - 60.0f, Left = (Wide - Width) * 0.5f, Height = 900.0f, Top = 44.0f + (Tall - 1080.0f) * 0.5f;
	const float Side = bWhole ? 104.0f : 88.0f, Middle = Left + Width * 0.5f;
	const float From = bWhole && bKirana ? Middle + 48.0f : Left + Side, To = bWhole && !bKirana ? Middle - 48.0f : Left + Width - Side;
	const FVector2D Corner = GetCorner();
	if (!bWhole || !bKirana)
	{
		Sheet(FBox2D(FVector2D(Left, Top), FVector2D(Left + Width, Top + Height)), Menu.GetAge());
	}
	if (bWhole && !bKirana)
	{
		// Satu garis tipis di antara dua pemain.
		Paper(FBox2D(FVector2D(Middle - 1.0f, Top + 100.0f), FVector2D(Middle + 1.0f, Top + Height - 160.0f)), Ink.CopyWithNewOpacity(0.16f));
	}
	const float Head = Top + 132.0f, Dim = bLive ? 1.0f : 0.8f;
	const TCHAR* const Face = bKirana ? TEXT("PotretKirana") : TEXT("PotretDamar");
	if (Pictures.FindRef(Face))
	{
		// Kotak pertama di lembarnya adalah wajah tenang.
		Picture(Face, FBox2D(FVector2D(From - 10.0f, Head - 52.0f), FVector2D(From + 94.0f, Head + 52.0f)), FBox2D(FVector2D(1.0, 1.0), FVector2D(319.0, 319.0)), Faded(FLinearColor::White, Dim));
	}
	Write(bKirana ? TEXT("Kirana") : TEXT("Damar"), From + 112.0f, Head - 48.0f * 0.68f, Bold, 48.0f, Faded(Ink, Dim));
	const float Rows = Head + 96.0f, Row = 57.0f;
	Menu.TabBoxes.SetNum(2);
	Menu.TabBoxes[Which] = FBox2D(Corner + FVector2D(From, Head - 56.0f) * Unit, Corner + FVector2D(To, bLive ? Head + 56.0f : Rows + Row * Items.Num()) * Unit);
	Menu.Boxes.SetNum(Live.Num());
	DrawRows(Menu, Items, From, To, Rows, Row, 28.0f, bLive, IsSony(!bKirana));
	if (bLive && !Menu.IsListening())
	{
		const FString News = Menu.GetNews();
		const FString Note = !News.IsEmpty() ? News : Menu.IsListening() ? FString::Printf(TEXT("Esc buat batal. Batal sendiri dalam %d detik."), FMath::Max(1, FMath::CeilToInt32(Menu.GetPatience()))) : Live[Menu.GetChoice()].Note;
		Flow(Note, bWhole ? Left + Side : From, Top + Height - 104.0f, bWhole ? Width - Side * 2.0f : To - From, News.IsEmpty() ? Plain : Bold, 25.0f, News.IsEmpty() ? Faded(Ink, 0.78f) : Brick);
	}
	if (!bKirana)
	{
		const FBox2D Away = Hints({{TEXT("Kiri Kanan"), TEXT("Damar atau Kirana")}, {TEXT("Enter"), TEXT("ganti tombol")}, {TEXT("Balik"), Menu.IsListening() ? TEXT("tidak jadi") : TEXT("kembali")}}, Left + 8.0f, Top + Height + 50.0f);
		Menu.Boxes.Last() = FBox2D(Corner + Away.Min * Unit, Corner + Away.Max * Unit);
		if (Menu.GetChoice() == Live.Num() - 1)
		{
			Thread(Away.Min.X, Away.Max.X, Away.Max.Y + 2.0, Menu.GetMoveAge(), Mustard);
		}
	}
	// Digambar paling akhir, sesudah kedua kolomnya, supaya tidak ada tulisan yang menimpanya.
	if (Menu.IsListening() && (bWhole ? bKirana : bLive))
	{
		const FString Whom = Menu.GetTab() ? TEXT("Kirana") : TEXT("Damar"), What = RdtBind::Info(Menu.GetWanted()).Text, News = Menu.GetNews(), Foot = !News.IsEmpty() ? News : FString(TEXT("Esc buat batal"));
		const float Half = FMath::Min(340.0f, (Wide - 60.0f) * 0.5f), X = bWhole ? Middle : Wide * 0.5f, Y = Top + Height * 0.5f;
		Paper(FBox2D(FVector2D(Left + 40.0f, Top + 40.0f), FVector2D(Left + Width - 40.0f, Top + Height - 40.0f)), FLinearColor(0.05f, 0.025f, 0.015f, 0.45f));
		Sheet(FBox2D(FVector2D(X - Half, Y - 190.0f), FVector2D(X + Half, Y + 190.0f)), 10.0);
		auto Centre = [&](const FString& Text, float At, const TCHAR* Font, float Size, const FLinearColor& Color) { Write(Text, X - Measure(Text, Font, Size) * 0.5f, At - Size * 0.68f, Font, Size, Color); };
		Centre(Whom, Y - 88.0f, Bold, 28.0f, Faded(Ink, 0.7f));
		Centre(What.Left(1).ToUpper() + What.Mid(1), Y - 34.0f, Bold, 50.0f, Ink);
		Centre(TEXT("Tekan tombol barunya"), Y + 34.0f, Bold, 30.0f, Brick.CopyWithNewOpacity(0.7f + 0.3f * FMath::Sin(Now * 6.0)));
		if (News.IsEmpty())
		{
			Centre(Foot, Y + 92.0f, Plain, 24.0f, Faded(Ink, 0.75f));
		}
		else
		{
			Flow(Foot, X - Half + 70.0f, Y + 74.0f, Half * 2.0f - 140.0f, Bold, 24.0f, Brick);
		}
	}
}

void ARdtHUD::DrawReady(FRdtMenu& Menu)
{
	const TArray<FRdtMenuItem> Items = Menu.GetItems();
	const float Width = FMath::Min(1520.0f, Wide - 80.0f), Left = (Wide - Width) * 0.5f, Height = 940.0f, Top = 22.0f + (Tall - 1080.0f) * 0.5f, Middle = Left + Width * 0.5f;
	const FVector2D Corner = GetCorner();
	Menu.TabBoxes.Reset();
	Sheet(FBox2D(FVector2D(Left, Top), FVector2D(Left + Width, Top + Height)), Menu.GetAge());
	Write(Menu.GetTitle(), Middle - Measure(Menu.GetTitle(), Bold, 54.0f) * 0.5f, Top + 112.0f - 54.0f * 0.68f, Bold, 54.0f, Ink);
	Paper(FBox2D(FVector2D(Middle - 1.0f, Top + 184.0f), FVector2D(Middle + 1.0f, Top + 744.0f)), Ink.CopyWithNewOpacity(0.16f));
	for (const bool bDamar : {true, false})
	{
		const bool bPad = RdtKeys::UsesPad(bDamar);
		const float From = bDamar ? Left + 104.0f : Middle + 52.0f, To = bDamar ? Middle - 52.0f : Left + Width - 104.0f, Head = Top + 220.0f;
		const TCHAR* const Face = bDamar ? TEXT("PotretDamar") : TEXT("PotretKirana");
		if (Pictures.FindRef(Face))
		{
			Picture(Face, FBox2D(FVector2D(From - 10.0f, Head - 54.0f), FVector2D(From + 98.0f, Head + 54.0f)), FBox2D(FVector2D(1.0, 1.0), FVector2D(319.0, 319.0)));
		}
		Write(bDamar ? TEXT("Damar") : TEXT("Kirana"), From + 116.0f, Head - 20.0f - 42.0f * 0.68f, Bold, 42.0f, Ink);
		const FString Tool = bPad ? (IsSony(bDamar) ? TEXT("stik PlayStation") : TEXT("stik Xbox")) : RdtTeman::IsSplit() && RdtTeman::IsFriend(bDamar) ? TEXT("keyboard teman di Parsec") : RdtKeys::HasWholeKeyboard(bDamar) ? TEXT("keyboard dan mouse")
			: RdtKeys::HasMouse(bDamar) ? TEXT("keyboard, plus mouse") : TEXT("keyboard");
		Write(Tool, From + 116.0f, Head + 26.0f - 26.0f * 0.68f, Plain, 26.0f, Faded(Ink, 0.75f));
		TArray<TPair<const TCHAR*, const TCHAR*>> Rows;
		if (bDamar)
		{
			Rows = {{TEXT("Jalan"), TEXT("{Jalan}")}, {TEXT("Lompat"), TEXT("{Enter}")}, {TEXT("Pakai"), TEXT("{P}")}, {TEXT("Tembak, lempar"), TEXT("{Tembak}")}, {TEXT("Miringkan rumah"), TEXT("{IJKL}")}, {TEXT("Lihat sekeliling"), TEXT("{Kamera}")}, {TEXT("Lewati obrolan"), TEXT("{Lewati}")}};
		}
		else
		{
			Rows = {{TEXT("Jalan"), TEXT("{WASD}")}, {TEXT("Lompat"), TEXT("{Spasi}")}, {TEXT("Pakai"), TEXT("{E}")}, {TEXT("Pegangan"), TEXT("{Shift}")}, {TEXT("Lihat sekeliling"), TEXT("{KameraK}")}, {TEXT("Lewati obrolan"), TEXT("{LewatiK}")}};
		}
		float Y = Head + 98.0f;
		for (const TPair<const TCHAR*, const TCHAR*>& Row : Rows)
		{
			Write(Row.Key, From, Y - 28.0f * 0.68f, Plain, 28.0f, Ink);
			const TArray<FGlyph> Caps = GetMark(Row.Value, bDamar, bPad);
			const float Knob = 42.0f;
			DrawGlyphs(Caps, To - GlyphWidth(Caps, Knob), Y, Knob, 1.0f);
			Y += 60.0f;
		}
	}
	// Pilihannya berjajar di bawah kedua kolom. Kembali digambar sebagai petunjuk.
	Menu.Boxes.SetNum(Items.Num());
	constexpr float Size = 38.0f;
	float Total = 0.0f;
	for (int32 Index = 0; Index < Items.Num() - 1; ++Index)
	{
		Total += Measure(Items[Index].Text, Bold, Size) + (Index ? 110.0f : 0.0f);
	}
	float X = Middle - Total * 0.5f;
	const float Y = Top + Height - 124.0f;
	for (int32 Index = 0; Index < Items.Num() - 1; ++Index)
	{
		const bool bHere = Index == Menu.GetChoice();
		const float Long = Measure(Items[Index].Text, Bold, Size);
		Write(Items[Index].Text, X, Y - Size * 0.68f, Bold, Size, bHere ? Brick : Faded(Ink, 0.8f));
		if (bHere)
		{
			Thread(X, X + Long, Y + 32.0f, Menu.GetMoveAge(), Brick);
		}
		Menu.Boxes[Index] = FBox2D(Corner + FVector2D(X - 30.0f, Y - 44.0f) * Unit, Corner + FVector2D(X + Long + 30.0f, Y + 44.0f) * Unit);
		X += Long + 110.0f;
	}
	const FBox2D Away = Hints({{TEXT("Enter"), TEXT("pilih")}, {TEXT("H"), TEXT("tanya Pak Jago")}, {TEXT("F"), TEXT("foto berdua")}, {TEXT("Balik"), TEXT("kembali")}}, Left + 8.0f, Top + Height + 52.0f);
	Menu.Boxes.Last() = FBox2D(Corner + Away.Min * Unit, Corner + Away.Max * Unit);
	if (Menu.GetChoice() == Items.Num() - 1)
	{
		Thread(Away.Min.X, Away.Max.X, Away.Max.Y + 2.0, Menu.GetMoveAge(), Mustard);
	}
}

namespace
{
	/** Ke mana mereka sekarang, dan kenapa. Dibaca waktu dijeda. */
	const TCHAR* NightGoal(EStoryBeat Beat)
	{
		switch (Beat)
		{
		case EStoryBeat::Tempuran:
		case EStoryBeat::Kincir:
			return TEXT("Nyalakan kincir Kakek lagi, biar embernya penuh dan jembatannya bisa dilewati.");
		case EStoryBeat::Titipan: return TEXT("Pohon baikan ada di seberang kampung. Sambil lewat, pulangkan barang tetangga yang masih di rumah.");
		case EStoryBeat::Sumber:
		case EStoryBeat::Air: return TEXT("Kampungnya kebanjiran gara-gara kincir kita. Buka pintu airnya di bawah tanah.");
		case EStoryBeat::Bak: return TEXT("Naikkan rumahnya lewat tangga air Kakek, sampai ke jalan kampung.");
		case EStoryBeat::Gorong: return TEXT("Airnya mampet di gorong-gorong. Tembus sampai ke belakang balai.");
		case EStoryBeat::Balai: return TEXT("Anak-anak masih di bawah tratag yang mau ambruk. Bawa mereka keluar.");
		case EStoryBeat::Angkot: return TEXT("Bang Togar mau lewat dekat pohon baikan. Numpang sampai sana.");
		case EStoryBeat::Lereng: return TEXT("Jalan pulangnya kelihatan di seberang longsoran. Lompati bongkahnya sebelum semuanya turun.");
		case EStoryBeat::Sup: return TEXT("Jalannya longsor, tinggal lewat atas. Masak sup Nenek, uapnya buat ngangkat rumah.");
		case EStoryBeat::Balon: return TEXT("Terbang melewati longsoran, sampai ke kebun di bawah pohon baikan.");
		default: return TEXT("Pohon baikannya sudah dekat. Kuncinya ada di sana.");
		}
	}
}

void ARdtHUD::DrawPlace()
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FRdtStory* Story = GetWorld()->GetAuthGameMode<ARdtGameMode>()->GetStory();
	const int32 Chapter = House->Beat >= EStoryBeat::Jembatan ? 1 : 0;
	const FRdtPart* Part = FRdtPart::At(House->Beat);
	const bool bNight = House->bNight;
	const float Left = bNight ? 132.0f : 96.0f, Width = Wide - Left * 2.0f;
	// Cerita malam ditulis di lembar yang sama dengan pilihannya. Bab lama masih punya daftar dan peta di bawahnya.
	const FLinearColor Quiet = Faded(bNight ? Ink : Cream, 0.72f), Loud = bNight ? Ink : Cream, Name = bNight ? Brick : Mustard;
	float Y = bNight ? 226.0f : 262.0f;
	if (bNight)
	{
		Sheet(FBox2D(FVector2D(30.0, 130.0 + (Tall - 1080.0) * 0.5), FVector2D(Wide - 30.0, 890.0 + (Tall - 1080.0) * 0.5)), GetWorld()->GetAuthGameMode<ARdtGameMode>()->GetMenu().GetAge());
		Y += (Tall - 1080.0f) * 0.5f;
	}
	if (!bNight)
	{
		Write(Chapter ? TEXT("Bab 1") : TEXT("Pembuka"), Left, Y - 26.0f * 0.68f, Bold, 26.0f, Mustard);
	}
	Y = Flow(Part && (!bNight || House->Beat != EStoryBeat::Bertengkar) ? Part->Title : bNight ? TEXT("Rumah yang Ngambek") : FRdtChapter::All()[Chapter].Title, Left, Y + 56.0f, Width, Bold, 56.0f, Loud);
	Y = Flow(bNight ? (House->Beat < EStoryBeat::Angkat ? TEXT("Jam tiga pagi. Kirana pulang, Damar masih nambal genteng.") : House->Beat < EStoryBeat::Talang ? TEXT("Kuncinya patah, jembatannya putus. Kunci cadangannya di pohon baikan.") : House->Beat < EStoryBeat::Tempuran ? TEXT("Jembatannya putus. Turun ke lembah, lalu cari jalan memutar ke pohon baikan.") : NightGoal(House->Beat)) : FRdtChapter::All()[Chapter].Goal, Left, Y + 6.0f, Width, Plain, 30.0f, Quiet) + 44.0f;
	for (const bool bDamar : {true, false})
	{
		if (const FString Task = Story ? RdtKeys::Fill(Story->GetObjective(bDamar)) : FString(); !Task.IsEmpty())
		{
			Write(bDamar ? TEXT("Damar") : TEXT("Kirana"), Left, Y - 30.0f * 0.68f, Bold, 30.0f, Name);
			Y = Flow(Task, Left, Y + 44.0f, Width, Plain, 32.0f, Loud) + 26.0f;
		}
	}
	if (bNight)
	{
		return;
	}
	if (Story && House->Beat >= EStoryBeat::Jembatan && Y + 220.0f < Tall - 190.0f)
	{
		DrawList(Left + 0.5f * ListWidth(), Y + 4.0f, Story->GetListDone(), 10.0, 1.0f);
	}
	DrawRoute(Tall - 150.0f, Chapter, 1.0f);
}

void ARdtHUD::DrawPlayers(float Right, float Top, float Alpha)
{
	if (Alpha <= 0.0f)
	{
		return;
	}
	float Y = Top;
	for (const bool bDamar : {true, false})
	{
		const bool bPad = RdtPad::IsConnected(RdtPad::PlayerFor(bDamar));
		const FString Tool = !bPad ? TEXT("keyboard") : IsSony(bDamar) ? TEXT("stik PlayStation") : TEXT("stik Xbox");
		const TCHAR* const Face = bDamar ? TEXT("PotretDamar") : TEXT("PotretKirana");
		if (Pictures.FindRef(Face))
		{
			Picture(Face, FBox2D(FVector2D(Right - 84.0, Y - 42.0), FVector2D(Right, Y + 42.0)), FBox2D(FVector2D(1.0, 1.0), FVector2D(319.0, 319.0)), Faded(FLinearColor::White, Alpha));
		}
		Shade(Tool, Right - 100.0f - Measure(Tool, Bold, 23.0f), Y, Bold, 23.0f, Faded(Cream, Alpha));
		Y += 88.0f;
	}
}

void ARdtHUD::Shadow(const FBox2D& Area, const FLinearColor& Color, float Strength, bool bBottom)
{
	// Paling pekat di kiri, atau di bawah, lalu menghilang tanpa garis tepi.
	constexpr int32 Strips = 110;
	const FVector2D Size = Area.GetSize();
	for (int32 Index = 0; Index < Strips; ++Index)
	{
		const double From = double(Index) / Strips, To = double(Index + 1) / Strips, Way = 1.0 - (From + To) * 0.5;
		const FBox2D Strip = bBottom ? FBox2D(FVector2D(Area.Min.X, Area.Max.Y - Size.Y * To), FVector2D(Area.Max.X, Area.Max.Y - Size.Y * From))
			: FBox2D(FVector2D(Area.Min.X + Size.X * From, Area.Min.Y), FVector2D(Area.Min.X + Size.X * To, Area.Max.Y));
		Paper(Strip, Color.CopyWithNewOpacity(Strength * float(Way * Way * (3.0 - 2.0 * Way))));
	}
}

void ARdtHUD::DrawMenu(FRdtMenu& Menu, bool bTitle)
{
	// Saat permainan dijeda, hanya waktu sungguhan yang berjalan.
	Now = GetWorld()->GetRealTimeSeconds();
	const bool bKirana = GetOwningPawn()->IsA<AKiranaCharacter>();
	const EMenu Page = Menu.GetPage();
	const ARdtGameMode& Game = *GetWorld()->GetAuthGameMode<ARdtGameMode>();
	const FLinearColor Dark(0.02f, 0.01f, 0.008f);
	const FBox2D All(FVector2D(0.0, 0.0), FVector2D(Wide, double(Tall)));
	if (bTitle)
	{
		// Bayangan sewarna langit petang di kiri supaya tulisannya terbaca, makin tipis ke kanan.
		const FLinearColor Evening(0.012f, 0.010f, 0.028f);
		if (Page == EMenu::Title || Page == EMenu::Fresh)
		{
			Shadow(FBox2D(FVector2D(0.0, 0.0), FVector2D(Wide * 0.5, double(Tall))), Evening, 0.5f, false);
		}
		else if (Page == EMenu::Ready)
		{
			Paper(All, Evening.CopyWithNewOpacity(0.5f));
		}
		else
		{
			Shadow(FBox2D(FVector2D(0.0, Tall * 0.72), FVector2D(Wide, double(Tall))), Dark, 0.6f, true);
		}
		if (const float Black = Game.GetDiveShade(); Black > 0.0f)
		{
			Paper(All, Dark.CopyWithNewOpacity(Black));
		}
	}
	else if (!(Page == EMenu::Settings && bKirana))
	{
		// Selama mengatur gambar dan suara, layar Kirana dibiarkan terang supaya perubahannya langsung kelihatan.
		Paper(All, FLinearColor(0.010f, 0.012f, 0.030f).CopyWithNewOpacity(0.34f));
	}
	if (Page == EMenu::Ready)
	{
		if (bWhole || !bKirana)
		{
			DrawReady(Menu);
		}
		return;
	}
	if (Page == EMenu::Keys)
	{
		if (bWhole || !bKirana)
		{
			DrawBinds(Menu, false);
		}
		if (bWhole || bKirana)
		{
			DrawBinds(Menu, true);
		}
		return;
	}
	if (bKirana)
	{
		if (Page != EMenu::Settings)
		{
			DrawPlace();
		}
		return;
	}
	if (Page == EMenu::Settings)
	{
		DrawSettings(Menu);
		return;
	}

	Menu.TabBoxes.Reset();
	const TArray<FRdtMenuItem> Items = Menu.GetItems();
	const bool bSheet = Page == EMenu::Pause || Page == EMenu::Fresh;
	const float Left = bTitle ? bSheet ? 214.0f : 130.0f : 132.0f;
	const FLinearColor Quiet = bSheet ? Ink : Cream, Thick = bSheet ? Brick : Mustard;
	float Row = Items.Num() > 5 ? 80.0f : 88.0f;
	const float Show = Page == EMenu::Title ? FMath::Clamp(float(Game.GetAlbumTime() - 2.4) * 2.0f, 0.0f, 1.0f) : 1.0f;
	float Y = 480.0f;
	if (Page == EMenu::Title)
	{
		// Rata kiri, supaya ekor huruf g di ujung baris atas jatuh di samping baris bawahnya, bukan menimpanya.
		const float Big = 166.0f;
		Felt(TEXT("Gendong"), Left + Measure(TEXT("Gendong"), Bold, Big) * 0.5f, 150.0f, Big, Denim, Game.GetAlbumTime() - 1.2);
		Felt(TEXT("Rumah"), Left + Measure(TEXT("Rumah"), Bold, Big) * 0.5f, 306.0f, Big, Mustard, Game.GetAlbumTime() - 1.6);
		// Barisnya merapat kalau pilihannya banyak, supaya keterangannya tidak menimpa petunjuk tombol di bawah.
		int32 Count = 0;
		for (const FRdtMenuItem& Item : Items)
		{
			Count += Item.bEnabled ? 1 : 0;
		}
		Y = 456.0f;
		Row = FMath::Min(Row, (Tall - 124.0f - Y) / FMath::Max(1, Count));
	}
	else
	{
		const float Size = Page == EMenu::Pause ? 92.0f : 58.0f, Deep = FMath::Max(560.0f, 330.0f + Row * Items.Num());
		const float High = (Tall - Deep) * 0.5f - 30.0f;
		Sheet(FBox2D(FVector2D(bTitle ? 110.0 : 30.0, High), FVector2D(bTitle ? 1010.0 : Wide - 30.0, High + Deep)), Menu.GetAge());
		if (Page == EMenu::Pause)
		{
			Felt(Menu.GetTitle(), Left + Measure(Menu.GetTitle(), Bold, Size) * 0.5f, High + 128.0f, Size, Brick, Menu.GetAge() + 0.4);
		}
		else
		{
			Write(Menu.GetTitle(), Left, High + 128.0f - Size * 0.68f, Bold, Size, Ink);
		}
		Y = High + 238.0f;
	}
	const FVector2D Corner = GetCorner();
	Menu.Boxes.SetNum(Items.Num());
	for (int32 Index = 0; Index < Items.Num(); ++Index)
	{
		const FRdtMenuItem& Item = Items[Index];
		if (Page == EMenu::Title && !Item.bEnabled)
		{
			// Di judul, pilihan yang belum bisa dipakai tidak perlu ikut meramaikan.
			Menu.Boxes[Index] = FBox2D(FVector2D(-10.0, -10.0), FVector2D(-9.0, -9.0));
			continue;
		}
		const bool bHere = Index == Menu.GetChoice();
		const float Slide = 40.0f * (1.0f - Spring(Menu.GetAge() - 0.04 * Index, 13.0)), Grow = bHere ? FMath::Min(1.0f, float(Menu.GetMoveAge()) * 9.0f) : 0.0f, Size = 46.0f + 6.0f * Grow;
		const FLinearColor Tone = Faded(bSheet && bHere ? Brick : Quiet, Show * (Item.bEnabled ? 0.78f + 0.22f * Grow : 0.38f));
		if (bSheet)
		{
			Write(Item.Text, Left - Slide, Y - Size * 0.68f, Bold, Size, Tone);
		}
		else
		{
			Shade(Item.Text, Left - Slide, Y, Bold, Size, Tone);
		}
		Menu.Boxes[Index] = FBox2D(Corner + FVector2D(Left - 20.0f, Y - Row * 0.48f) * Unit, Corner + FVector2D(Left + 560.0f, Y + Row * 0.48f) * Unit);
		if (bHere)
		{
			Thread(Left, Left + Measure(Item.Text, Bold, 52.0f), Y + FMath::Min(37.0f, Row * 0.5f), Menu.GetMoveAge(), Thick, Show);
		}
		Y += Row;
	}
	if (Items.IsValidIndex(Menu.GetChoice()))
	{
		const FLinearColor Tone = Faded(Quiet, 0.82f * Show * FMath::Clamp(float(Menu.GetMoveAge()) * 5.0f, 0.0f, 1.0f));
		if (bSheet)
		{
			Write(Items[Menu.GetChoice()].Note, Left, Y + 4.0f - 28.0f * 0.68f, Plain, 28.0f, Tone);
		}
		else
		{
			Shade(Items[Menu.GetChoice()].Note, Left, Y + 14.0f, Plain, 28.0f, Tone);
		}
	}
	if (Page == EMenu::Title && (RdtPad::IsConnected(0) || RdtPad::IsConnected(1)))
	{
		DrawPlayers(Wide - 44.0f, 80.0f, Show);
	}
	TArray<TPair<FString, FString>> Keys = {{TEXT("Enter"), TEXT("pilih")}};
	if (Page != EMenu::Title)
	{
		Keys.Add({TEXT("Balik"), Page == EMenu::Pause ? TEXT("lanjut main") : TEXT("kembali")});
	}
	Hints(Keys, bSheet ? bTitle ? 118.0f : 40.0f : Left, Tall - 64.0f, Show);
}

void ARdtHUD::DrawAlbum()
{
	const ARdtGameMode* Game = GetWorld()->GetAuthGameMode<ARdtGameMode>();
	const URdtProgress* Progress = Game->GetProgress();
	const int32 Page = Game->GetPage(), Count = FRdtChapter::All().Num();
	const FRdtChapter& Chapter = FRdtChapter::All()[Page];
	const bool bPlayable = Progress->CanPlay(Page);
	const float Middle = Wide * 0.5f, Width = 980.0f, Height = 330.0f, Left = Middle - Width * 0.5f, Top = Tall - 530.0f;

	const FLinearColor Dark(0.02f, 0.01f, 0.008f);
	Shadow(FBox2D(FVector2D(0.0, Tall * 0.56), FVector2D(Wide, double(Tall))), Dark, 0.72f, true);
	if (const float Black = Game->GetDiveShade(); Black > 0.0f)
	{
		Paper(FBox2D(FVector2D(0.0, 0.0), FVector2D(Wide, double(Tall))), Dark.CopyWithNewOpacity(Black));
	}
	Felt(TEXT("Album Nenek"), Middle, 128.0f, 104.0f, Denim, 9.0);
	{
		// Halaman baru meluncur masuk dari samping, lalu diam rata.
		const float Open = Spring(Game->GetPageTime(), 12.0);
		const FTwist Whole(Canvas, FVector2D(Middle, Top + Height * 0.5f) * Unit, 3.0f * (1.0f - Open), 0.9f + 0.1f * Open);
		Quilt(TEXT("Lembar"), Left, Top, Width, Height, 1.0f);
		const float From = Left + 76.0f, Room = Width - 152.0f;
		Write(Page == 0 ? FString(TEXT("Pembuka")) : FString::Printf(TEXT("Bab %d"), Page), From, Top + 70.0f - 28.0f * 0.68f, Bold, 28.0f, Brick);
		const FString State = !bPlayable ? TEXT("tamatkan pembukanya dulu") : Progress->GetBest(Page) > 0.0f ? FString::Printf(TEXT("waktu terbaik %.0f menit"), FMath::Max(1.0f, Progress->GetBest(Page) / 60.0f)) : FString();
		Write(State, From + Room - Measure(State, Plain, 26.0f), Top + 70.0f - 26.0f * 0.68f, Plain, 26.0f, Faded(Ink, 0.7f));
		const float Next = Flow(Chapter.Title, From, Top + 136.0f, Room, Bold, 62.0f, Faded(Ink, bPlayable ? 1.0f : 0.6f));
		Flow(Chapter.Goal, From, Next + 4.0f, Room, Plain, 30.0f, Faded(Ink, bPlayable ? 0.85f : 0.55f));
	}
	// Satu kancing untuk tiap bab, dan jarum di bawah yang sedang dibuka.
	constexpr float Step = 82.0f;
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const bool bHere = Index == Page;
		const float Knob = bHere ? 62.0f : 48.0f, X = Middle + (Index - (Count - 1) * 0.5f) * Step;
		DrawGlyphs({{FGlyph::Text, Index == 0 ? FString(TEXT("P")) : FString::FromInt(Index)}}, X - Knob * 0.5f, Tall - 142.0f, Knob, bHere ? 1.0f : 0.85f);
	}
	TArray<TPair<FString, FString>> Keys = {{TEXT("Kiri Kanan"), TEXT("ganti bab")}};
	if (bPlayable)
	{
		Keys.Add({TEXT("Enter"), TEXT("main")});
	}
	Keys.Add({TEXT("Balik"), TEXT("kembali")});
	Hints(Keys, Left + 8.0f, Tall - 60.0f);
}
