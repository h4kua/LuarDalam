#include "RdtHUD.h"
#include "RdtWords.h"
#include "Algo/IndexOf.h"
#include "Engine/Canvas.h"
#include "Engine/Font.h"
#include "Engine/Texture2D.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "HouseCarried.h"
#include "HouseStateSubsystem.h"
#include "Misc/App.h"
#include "RdtBody.h"
#include "RdtCharacters.h"
#include "RdtChapters.h"
#include "RdtGameMode.h"
#include "RdtHudStyle.h"
#include "RdtMenu.h"
#include "RdtPhoto.h"
#include "RdtPlaces.h"
#include "RdtScene.h"
#include "RdtPad.h"
#include "RdtSound.h"
#include "RdtStory.h"
#include "RdtTitip.h"
#include "RdtValley.h"
#include "RdtTilt.h"

using namespace RdtStyle;

namespace
{
	constexpr float DialogSize = 24.0f;
	constexpr float DialogRow = 30.0f;
	/** Lebar kotak paling besar. Kalimat pendek mendapat kotak yang lebih kecil. */
	constexpr float DialogWide = 640.0f;
	/** Skala gambar kotak, dan jarak dari tepi kotak ke tulisannya. */
	constexpr float QuiltScale = 0.5f;
	constexpr float QuiltTop = 32.0f, QuiltBottom = 36.0f, QuiltSide = 38.0f;
	constexpr float PortraitRoom = 126.0f;

	/** Huruf berurutan baru dianggap diam setelah sebanyak ini huruf berikutnya terucap. */
	constexpr double SettleLetters = 5.0;

	bool IsShouted(const FString& Word)
	{
		int32 Capitals = 0;
		for (const TCHAR Letter : Word)
		{
			if (FChar::IsLower(Letter))
			{
				return false;
			}
			Capitals += FChar::IsUpper(Letter) ? 1 : 0;
		}
		return Capitals >= 2;
	}
}

void ARdtHUD::BeginPlay()
{
	Super::BeginPlay();
	for (const TCHAR* Name : {TEXT("KotakDamar"), TEXT("KotakKirana"), TEXT("PotretDamar"), TEXT("PotretKirana"), TEXT("PotretKiranaAlat"), TEXT("KotakJago"), TEXT("Lembar"), TEXT("PotretJago"), TEXT("KotakCatatan"), TEXT("KotakPapan"), TEXT("KotakMinah"), TEXT("KotakUcup"), TEXT("KotakDarto"), TEXT("PotretCatatan"), TEXT("PotretPapan"), TEXT("PotretMinah"), TEXT("PotretUcup"), TEXT("PotretDarto"), TEXT("Label"), TEXT("Kancing"), TEXT("Tugas"), TEXT("Brak"), TEXT("Jarum"), TEXT("Hati")})
	{
		Pictures.Add(Name, RdtAsset::Picture(Name));
	}
	// Kanvas hanya menggambar huruf dari UFont, jadi ketiga berkas huruf dirangkai menjadi satu di sini.
	Letters = NewObject<UFont>(this);
	Letters->FontCacheType = EFontCacheType::Runtime;
	FTypeface& Faces = Letters->GetMutableInternalCompositeFont().DefaultTypeface;
	auto Add = [&Faces](const TCHAR* Style, const TCHAR* File)
	{
		Faces.Fonts.Emplace_GetRef(FName(Style)).Font = FFontData(RdtAsset::Letters(File));
	};
	Add(Plain, TEXT("Perca"));
	Add(Bold, TEXT("PercaTebal"));
	Add(Stitch, TEXT("PercaJahit"));
}

FSlateFontInfo ARdtHUD::MakeFont(const TCHAR* Style, float Size) const
{
	return FSlateFontInfo(Letters, FMath::Max(5.0f, Size * Unit * 0.75f), FName(Style));
}

float ARdtHUD::Measure(const FString& Text, const TCHAR* Style, float Size) const
{
	return MeasureRaw(RdtWords::Say(Text), Style, Size);
}

void ARdtHUD::Write(const FString& Text, float X, float Top, const TCHAR* Style, float Size, const FLinearColor& Color)
{
	WriteRaw(RdtWords::Say(Text), X, Top, Style, Size, Color);
}

float ARdtHUD::MeasureRaw(const FString& Text, const TCHAR* Style, float Size) const
{
	return Text.IsEmpty() ? 0.0f : FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Text, MakeFont(Style, Size)).X / Unit;
}

void ARdtHUD::WriteRaw(const FString& Text, float X, float Top, const TCHAR* Style, float Size, const FLinearColor& Color)
{
	FCanvasTextItem Item(FVector2D(X, Top) * Unit, FText::FromString(Text), MakeFont(Style, Size), Color);
	Canvas->DrawItem(Item);
}

void ARdtHUD::Picture(const TCHAR* Name, const FBox2D& Target, const FBox2D& Source, const FLinearColor& Color)
{
	const TObjectPtr<UTexture2D>* Found = Pictures.Find(Name);
	if (!Found || !*Found || !(*Found)->GetResource())
	{
		return;
	}
	const FVector2D Full((*Found)->GetSizeX(), (*Found)->GetSizeY());
	FCanvasTileItem Tile(Target.Min * Unit, (*Found)->GetResource(), Target.GetSize() * Unit, Source.Min / Full, Source.Max / Full, Color);
	Tile.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(Tile);
}

void ARdtHUD::Picture(const TCHAR* Name, const FBox2D& Target, const FLinearColor& Color)
{
	if (const TObjectPtr<UTexture2D>* Found = Pictures.Find(Name); Found && *Found)
	{
		Picture(Name, Target, FBox2D(FVector2D::ZeroVector, FVector2D((*Found)->GetSizeX(), (*Found)->GetSizeY())), Color);
	}
}

void ARdtHUD::Ribbon(const TCHAR* Name, float Left, float Top, float Width, float Height, float CapLeft, float CapRight, const FLinearColor& Color)
{
	const TObjectPtr<UTexture2D>* Found = Pictures.Find(Name);
	if (!Found || !*Found)
	{
		return;
	}
	const double FullX = (*Found)->GetSizeX(), FullY = (*Found)->GetSizeY(), Scale = Height / FullY;
	const double Middle = FMath::Max(0.0, Width - (CapLeft + CapRight) * Scale);
	const double Source = FMath::Min(Middle / Scale, FullX - CapLeft - CapRight);
	const double A = Left + CapLeft * Scale, B = A + Middle;
	Picture(Name, FBox2D(FVector2D(Left, Top), FVector2D(A, Top + Height)), FBox2D(FVector2D(0.0, 0.0), FVector2D(CapLeft, FullY)), Color);
	Picture(Name, FBox2D(FVector2D(A, Top), FVector2D(B, Top + Height)), FBox2D(FVector2D(CapLeft, 0.0), FVector2D(CapLeft + Source, FullY)), Color);
	Picture(Name, FBox2D(FVector2D(B, Top), FVector2D(B + CapRight * Scale, Top + Height)), FBox2D(FVector2D(FullX - CapRight, 0.0), FVector2D(FullX, FullY)), Color);
}

void ARdtHUD::Quilt(const TCHAR* Name, float Left, float Top, float Width, float Height, float Scale)
{
	const TObjectPtr<UTexture2D>* Found = Pictures.Find(Name);
	if (!Found || !*Found)
	{
		return;
	}
	const FVector2D Full((*Found)->GetSizeX(), (*Found)->GetSizeY());
	if (const double Most = Full.Y * 0.8 * Scale; Height > Most)
	{
		// Lebih tinggi dari gambarnya: bagian tengah kainnya disambung beberapa kali di antara pinggir atas dan bawah.
		const double Edge = Full.Y * 0.4, Band = Full.Y * 0.2, HalfWide = Width * 0.5, Cut = HalfWide / Scale;
		const double Room = Height - Edge * Scale * 2.0;
		const int32 Bands = FMath::Max(1, FMath::RoundToInt32(Room / (Band * Scale)));
		for (const int32 Right : {0, 1})
		{
			const double X = Left + Right * HalfWide, From = Right ? Full.X - Cut : 0.0;
			auto Strip = [&](double Y, double Tall, double Source, double SourceTall)
			{
				Picture(Name, FBox2D(FVector2D(X, Y), FVector2D(X + HalfWide, Y + Tall)), FBox2D(FVector2D(From, Source), FVector2D(From + Cut, Source + SourceTall)));
			};
			Strip(Top, Edge * Scale, 0.0, Edge);
			for (int32 Index = 0; Index < Bands; ++Index)
			{
				Strip(Top + Edge * Scale + Room * Index / Bands, Room / Bands, Edge, Band);
			}
			Strip(Top + Height - Edge * Scale, Edge * Scale, Full.Y - Edge, Edge);
		}
		return;
	}
	const FVector2D Half(Width * 0.5, Height * 0.5), Part = Half / Scale;
	for (const int32 Right : {0, 1})
	{
		for (const int32 Low : {0, 1})
		{
			const FVector2D At(Left + Right * Half.X, Top + Low * Half.Y);
			const FVector2D From(Right ? Full.X - Part.X : 0.0, Low ? Full.Y - Part.Y : 0.0);
			Picture(Name, FBox2D(At, At + Half), FBox2D(From, From + Part));
		}
	}
}

void ARdtHUD::Felt(const FString& Said, float CenterX, float CenterY, float Size, const FLinearColor& Color, double Age, float Alpha)
{
	const FString Text = RdtWords::Say(Said);
	struct FLetter
	{
		FString Text;
		float X, Y;
	};
	TArray<FLetter> Row;
	const float Left = CenterX - MeasureRaw(Text, Bold, Size) * 0.5f;
	for (int32 Index = 0; Index < Text.Len(); ++Index)
	{
		const float Drop = Spring(Age - 0.055 * Index, 8.0);
		if (Drop > 0.0f)
		{
			Row.Add({Text.Mid(Index, 1), Left + MeasureRaw(Text.Left(Index), Bold, Size), CenterY - Size * 0.62f - Size * 1.1f * (1.0f - Drop)});
		}
	}
	// Tepi krem digambar untuk semua huruf dulu, supaya tidak menimpa huruf tetangganya.
	const float Edge = FMath::Max(2.0f, Size * 0.055f);
	for (const FLetter& Letter : Row)
	{
		WriteRaw(Letter.Text, Letter.X + Edge * 0.8f, Letter.Y + Edge * 2.1f, Bold, Size, FLinearColor(0.02f, 0.01f, 0.005f, 0.45f * Alpha));
	}
	for (const FLetter& Letter : Row)
	{
		for (int32 Side = 0; Side < 12; ++Side)
		{
			const float Angle = Side * UE_TWO_PI / 12.0f;
			WriteRaw(Letter.Text, Letter.X + Edge * FMath::Cos(Angle), Letter.Y + Edge * FMath::Sin(Angle), Bold, Size, Faded(Cream, Alpha));
		}
	}
	for (const FLetter& Letter : Row)
	{
		WriteRaw(Letter.Text, Letter.X, Letter.Y, Bold, Size, Faded(Color, Alpha));
		WriteRaw(Letter.Text, Letter.X, Letter.Y, Stitch, Size, Faded(Cream, Alpha));
	}
}

void ARdtHUD::Label(const FString& Text, float CenterX, float CenterY, float Size, const FLinearColor& Color, float Alpha)
{
	const float Width = Measure(Text, Bold, Size), Height = Size * 1.95f, Cap = 48.0f * Height / 80.0f;
	Ribbon(TEXT("Label"), CenterX - Width * 0.5f - Cap, CenterY - Height * 0.5f, Width + Cap * 2.0f, Height, 48.0f, 48.0f, Faded(Color, Alpha));
	Write(Text, CenterX - Width * 0.5f, CenterY - Size * 0.68f, Bold, Size, Faded(Cream, Alpha));
}

bool ARdtHUD::IsSony(bool bDamar) const
{
	return RdtPad::GetKind(RdtPad::PlayerFor(bDamar)) == EPadKind::PlayStation;
}

bool ARdtHUD::ShowsPad() const
{
	// Menu satu layar dilihat berdua, jadi cukup salah satunya memegang stik.
	const bool bDamar = !GetOwningPawn()->IsA<AKiranaCharacter>();
	return RdtKeys::UsesPad(bDamar) || (bWhole && RdtKeys::UsesPad(!bDamar));
}

TArray<ARdtHUD::FGlyph> ARdtHUD::GetMark(const FString& Mark, bool bDamar, bool bPad) const
{
	// Tanda berkurung berarti tugas dalam permainan, yang tombolnya bisa diganti pemain.
	const bool bCamera = Mark == TEXT("{Kamera}") || Mark == TEXT("{KameraK}");
	if (bPad && (Mark == TEXT("{Jalan}") || Mark == TEXT("{WASD}") || Mark == TEXT("{Panah}") || Mark == TEXT("{AD}")))
	{
		return {{FGlyph::Stick, TEXT("L"), 0}};
	}
	if (bPad && bCamera)
	{
		return {{FGlyph::Stick, TEXT("R"), 1}};
	}
	TArray<FGlyph> Found;
	if (bCamera && RdtKeys::HasMouse(bDamar))
	{
		Found.Add({FGlyph::Text, TEXT("Mouse")});
	}
	if (!bCamera || !RdtKeys::HasWholeKeyboard(bDamar))
	{
		Found.Append(GetGlyphs(RdtKeys::Acts(Mark, bDamar, bPad), IsSony(bDamar)));
	}
	if (Mark == TEXT("{IJKL}"))
	{
		// Tahan tombolnya, lalu arahkan dengan stik kanan atau tombol jalan.
		Found.Append(bPad ? TArray<FGlyph>{{FGlyph::Stick, TEXT("R"), 1}} : GetMark(TEXT("{Jalan}"), bDamar, false));
	}
	return Found;
}

TArray<ARdtHUD::FGlyph> ARdtHUD::GetGlyphs(const FString& Key, bool bPad) const
{
	if (Key.StartsWith(TEXT("{")))
	{
		return GetMark(Key, !GetOwningPawn()->IsA<AKiranaCharacter>(), bPad);
	}
	if (!bPad)
	{
		return {{FGlyph::Text, Key == TEXT("Balik") ? FString(TEXT("Esc")) : Key}};
	}
	const bool bSony = IsSony(!GetOwningPawn()->IsA<AKiranaCharacter>());
	const FGlyph Trigger{FGlyph::Text, bSony ? TEXT("L2") : TEXT("LT")};
	static const TMap<FString, TArray<FGlyph>> Known = {
		{TEXT("P"), {{FGlyph::Face, FString(), 3}}}, {TEXT("E"), {{FGlyph::Face, FString(), 3}}}, {TEXT("R"), {{FGlyph::Face, FString(), 3}}},
		{TEXT("Enter"), {{FGlyph::Face, FString(), 0}}}, {TEXT("Spasi"), {{FGlyph::Face, FString(), 0}}},
		{TEXT("Backspace"), {{FGlyph::Face, FString(), 1}}}, {TEXT("Balik"), {{FGlyph::Face, FString(), 1}}},
		{TEXT("Panah"), {{FGlyph::Stick, TEXT("L"), 0}}}, {TEXT("WASD"), {{FGlyph::Stick, TEXT("L"), 0}}},
		{TEXT("Atas Bawah"), {{FGlyph::Stick, TEXT("L"), 0}}}, {TEXT("Kiri Kanan"), {{FGlyph::Stick, TEXT("L"), 0}}},
		{TEXT("Mouse"), {{FGlyph::Stick, TEXT("R"), 1}}},
		{TEXT("F"), {{FGlyph::Pad, FString(), 0}}}, {TEXT("H"), {{FGlyph::Pad, FString(), 2}}}};
	if (Key == TEXT("IJKL"))
	{
		return {Trigger, {FGlyph::Stick, TEXT("R"), 1}};
	}
	if (Key == TEXT("Shift"))
	{
		return {Trigger};
	}
	if (Key == TEXT("Esc"))
	{
		return {{FGlyph::Text, bSony ? TEXT("Options") : TEXT("Menu")}};
	}
	if (Key == TEXT("Q E"))
	{
		return {{FGlyph::Text, bSony ? TEXT("L1") : TEXT("LB")}, {FGlyph::Text, bSony ? TEXT("R1") : TEXT("RB")}};
	}
	const TArray<FGlyph>* Found = Known.Find(Key);
	return Found ? *Found : TArray<FGlyph>{{FGlyph::Text, Key}};
}

ARdtHUD::FGlyph ARdtHUD::GetGlyph(const FKey& Key, bool bSony) const
{
	const FKey Faces[] = {EKeys::Gamepad_FaceButton_Bottom, EKeys::Gamepad_FaceButton_Right, EKeys::Gamepad_FaceButton_Left, EKeys::Gamepad_FaceButton_Top};
	for (int32 Index = 0; Index < 4; ++Index)
	{
		if (Key == Faces[Index])
		{
			return {FGlyph::Face, FString(), Index};
		}
	}
	return {FGlyph::Text, Key.IsGamepadKey() ? RdtBind::Spoken(Key, bSony) : RdtBind::Name(Key)};
}

TArray<ARdtHUD::FGlyph> ARdtHUD::GetGlyphs(const TArray<EAct>& Acts, bool bSony) const
{
	TArray<FGlyph> Row;
	FString Joined;
	bool bLetters = Acts.Num() > 1, bArrows = Acts.Num() > 1;
	for (const EAct Act : Acts)
	{
		const FKey Key = RdtBind::Get(Act);
		Row.Add(GetGlyph(Key, bSony));
		bLetters &= Row.Last().Name.Len() == 1;
		bArrows &= Key == EKeys::Up || Key == EKeys::Down || Key == EKeys::Left || Key == EKeys::Right;
		Joined += (Acts.Num() == 2 && Joined.Len() ? TEXT(" ") : TEXT("")) + Row.Last().Name;
	}
	return bArrows ? TArray<FGlyph>{{FGlyph::Text, TEXT("Panah")}} : bLetters ? TArray<FGlyph>{{FGlyph::Text, Joined}} : Row;
}

float ARdtHUD::GlyphWidth(const TArray<FGlyph>& Row, float Height) const
{
	float Width = 0.0f;
	for (const FGlyph& Glyph : Row)
	{
		Width += (Width > 0.0f ? Height * 0.12f : 0.0f) + (Glyph.Shape == FGlyph::Text ? FMath::Max(Height, Measure(Glyph.Name, Bold, Height * 0.52f) + Height * 0.55f) : Height);
	}
	return Width;
}

void ARdtHUD::DrawGlyphs(const TArray<FGlyph>& Row, float Left, float CenterY, float Height, float Alpha)
{
	const bool bSony = IsSony(!GetOwningPawn()->IsA<AKiranaCharacter>());
	const FLinearColor Shell = Faded(FLinearColor(FColor(44, 38, 40)), Alpha), Rim = Faded(Cream, Alpha);
	for (const FGlyph& Glyph : Row)
	{
		const float Width = GlyphWidth({Glyph}, Height);
		const FVector2D Middle(Left + Width * 0.5f, CenterY);
		const double R = Height * 0.5;
		if (Glyph.Shape == FGlyph::Text)
		{
			const float Size = Height * 0.52f;
			Ribbon(TEXT("Kancing"), Left, CenterY - Height * 0.5f, Width, Height, 63.0f, 63.0f, Faded(FLinearColor::White, Alpha));
			Write(Glyph.Name, Left + (Width - Measure(Glyph.Name, Bold, Size)) * 0.5f, CenterY - Size * 0.68f - Height * 0.02f, Bold, Size, Faded(Ink, Alpha));
		}
		else
		{
			Ring(Middle, 0.0, R, Rim, 28);
			Ring(Middle, 0.0, R * 0.88, Shell, 28);
		}
		if (Glyph.Shape == FGlyph::Face && bSony)
		{
			const double K = R * 0.44, Thick = R * 0.17;
			switch (Glyph.Which)
			{
			case 0:
				Line(Middle + FVector2D(-K, -K), Middle + FVector2D(K, K), Thick, Faded(FLinearColor(FColor(130, 175, 240)), Alpha));
				Line(Middle + FVector2D(-K, K), Middle + FVector2D(K, -K), Thick, Faded(FLinearColor(FColor(130, 175, 240)), Alpha));
				break;
			case 1:
				Ring(Middle, K * 1.0, K * 1.0 + Thick, Faded(FLinearColor(FColor(240, 105, 100)), Alpha), 24);
				break;
			case 2:
			{
				const FLinearColor Pink = Faded(FLinearColor(FColor(235, 140, 205)), Alpha);
				const FVector2D Corners[] = {Middle + FVector2D(-K, -K), Middle + FVector2D(K, -K), Middle + FVector2D(K, K), Middle + FVector2D(-K, K)};
				for (int32 Side = 0; Side < 4; ++Side)
				{
					Line(Corners[Side], Corners[(Side + 1) % 4], Thick, Pink);
				}
				break;
			}
			default:
			{
				const FVector2D Top = Middle + FVector2D(0.0, -K * 1.15), Right = Middle + FVector2D(K * 1.1, K * 0.75), Other = Middle + FVector2D(-K * 1.1, K * 0.75);
				const FLinearColor Green = Faded(FLinearColor(FColor(90, 215, 170)), Alpha);
				Line(Top, Right, Thick, Green);
				Line(Right, Other, Thick, Green);
				Line(Other, Top, Thick, Green);
				break;
			}
			}
		}
		else if (Glyph.Shape == FGlyph::Face)
		{
			const TCHAR* const Letters4[] = {TEXT("A"), TEXT("B"), TEXT("X"), TEXT("Y")};
			const FColor Colors[] = {FColor(120, 215, 80), FColor(240, 90, 75), FColor(85, 160, 245), FColor(255, 200, 50)};
			const float Size = Height * 0.62f;
			Write(Letters4[Glyph.Which], Middle.X - Measure(Letters4[Glyph.Which], Bold, Size) * 0.5f, CenterY - Size * 0.68f, Bold, Size, Faded(FLinearColor(Colors[Glyph.Which]), Alpha));
		}
		else if (Glyph.Shape == FGlyph::Stick)
		{
			Ring(Middle, R * 0.56, R * 0.66, Rim, 24);
			const float Size = Height * 0.42f;
			Write(Glyph.Name, Middle.X - Measure(Glyph.Name, Bold, Size) * 0.5f, CenterY - Size * 0.68f, Bold, Size, Rim);
		}
		else if (Glyph.Shape == FGlyph::Pad)
		{
			const double K = R * 0.62, Thick = R * 0.36;
			const FLinearColor Dim = Faded(FLinearColor(FColor(135, 122, 116)), Alpha);
			Line(Middle + FVector2D(-K, 0.0), Middle + FVector2D(K, 0.0), Thick, Dim);
			Line(Middle + FVector2D(0.0, -K), Middle + FVector2D(0.0, K), Thick, Dim);
			Line(Middle, Middle + FVector2D(0.0, Glyph.Which == 0 ? -K : K), Thick, Rim);
		}
		Left += Width + Height * 0.12f;
	}
}

float ARdtHUD::Button(const FString& Key, float Left, float CenterY, float Height, float Alpha)
{
	const TArray<FGlyph> Row = GetGlyphs(Key, ShowsPad());
	DrawGlyphs(Row, Left, CenterY, Height, Alpha);
	return GlyphWidth(Row, Height);
}

void ARdtHUD::Line(const FVector2D& From, const FVector2D& To, double Thick, const FLinearColor& Color)
{
	const FVector2D Way = (To - From).GetSafeNormal() * Thick * 0.5, Side = Way.GetRotated(90.0);
	FVector2D Corners[] = {From - Way + Side, To + Way + Side, To + Way - Side, From - Way - Side};
	for (FVector2D& Corner : Corners)
	{
		Corner = FVector2D(FMath::Clamp(Corner.X, 0.0, double(Wide)), FMath::Clamp(Corner.Y, 0.0, double(Tall))) * Unit;
	}
	for (const FIntVector& Part : {FIntVector(0, 1, 2), FIntVector(0, 2, 3)})
	{
		FCanvasTriangleItem Item(Corners[Part.X], Corners[Part.Y], Corners[Part.Z], GWhiteTexture);
		Item.SetColor(Color);
		Item.BlendMode = SE_BLEND_Translucent;
		Canvas->DrawItem(Item);
	}
}

TArray<ARdtHUD::FWord> ARdtHUD::Wrap(const FString& Text, float Width, int32& Rows) const
{
	TArray<FString> Parts;
	Text.ParseIntoArray(Parts, TEXT(" "));
	TArray<FWord> Words;
	const float Space = MeasureRaw(TEXT(" "), Plain, DialogSize);
	float X = 0.0f;
	int32 First = 0;
	Rows = 1;
	for (const FString& Part : Parts)
	{
		FWord Word{Part, First};
		Word.bLoud = IsShouted(Part);
		Word.Width = MeasureRaw(Part, Word.bLoud ? Bold : Plain, DialogSize);
		if (X > 0.0f && X + Word.Width > Width)
		{
			X = 0.0f;
			++Rows;
		}
		Word.X = X;
		Word.Row = Rows - 1;
		X += Word.Width + Space;
		First += Part.Len() + 1;
		Words.Add(MoveTemp(Word));
	}
	return Words;
}

void ARdtHUD::DrawWord(const FWord& Word, float X, float Top, double Spoken)
{
	if (Spoken <= Word.First)
	{
		return;
	}
	const TCHAR* Style = Word.bLoud ? Bold : Plain;
	const FLinearColor& Color = Word.bLoud ? Brick : Ink;
	if (!Word.bLoud && Spoken >= Word.First + Word.Text.Len() + SettleLetters)
	{
		WriteRaw(Word.Text, X, Top, Style, DialogSize, Color);
		return;
	}
	for (int32 Index = 0; Index < Word.Text.Len(); ++Index)
	{
		const double Age = Spoken - Word.First - Index;
		if (Age <= 0.0)
		{
			return;
		}
		const float At = X + MeasureRaw(Word.Text.Left(Index), Style, DialogSize);
		// Huruf baru muncul membesar lalu mengempis. Kata yang diteriakkan terus bergetar.
		const float Pop = 1.0f + 0.55f * FMath::Exp(-1.1f * float(Age));
		const float Shake = Word.bLoud ? 1.0f : 0.0f;
		const FVector2D Middle(At + DialogSize * 0.28f, Top + DialogSize * 0.7f + Shake * 1.7f * FMath::Sin(Now * 17.0 + Index * 1.3));
		const FTwist Twist(Canvas, Middle * Unit, Shake * 3.0f * FMath::Sin(Now * 13.0 + Index * 2.1), Pop);
		WriteRaw(Word.Text.Mid(Index, 1), At, Top + Shake * 1.7f * FMath::Sin(Now * 17.0 + Index * 1.3), Style, DialogSize, Color);
	}
}

float ARdtHUD::GetHouseLean() const
{
	// Kejadian di luar terasa di dalam: kain di layar Kirana ikut miring bersama rumahnya, tapi tetap mudah dibaca.
	const APawn* Person = GetOwningPawn();
	if (!Person || !Person->IsA<AKiranaCharacter>())
	{
		return 0.0f;
	}
	const FVector Up = -RdtTilt::LocalDown(GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Tilt);
	const FVector Right = FRotationMatrix(FRotator(0.0, Person->GetControlRotation().Yaw, 0.0)).GetUnitAxis(EAxis::Y);
	const double Lean = FMath::RadiansToDegrees(FMath::Atan2(-(Up | Right), Up.Z));
	return float(FMath::Clamp(Lean * 0.12, -3.5, 3.5));
}

ARdtHUD::FSpan::FSpan(ARdtHUD& InHud)
	: Hud(InHud), OldUnit(InHud.Unit), OldWide(InHud.Wide), OldTall(InHud.Tall)
{
	// Layar Kirana selalu menempel di tepi kanan jendela.
	Hud.Canvas->Canvas->PushRelativeTransform(FTranslationMatrix(FVector(Hud.Canvas->ClipX - Hud.ScreenWide, 0.0, 0.0)));
	Hud.Unit = FMath::Min(Hud.Canvas->ClipY / 1080.0f, Hud.ScreenWide / 1720.0f);
	Hud.Wide = Hud.ScreenWide / Hud.Unit;
	Hud.Tall = Hud.Canvas->ClipY / Hud.Unit;
}

ARdtHUD::FSpan::~FSpan()
{
	Hud.Unit = OldUnit;
	Hud.Wide = OldWide;
	Hud.Tall = OldTall;
	Hud.Canvas->Canvas->PopTransform();
}

bool ARdtHUD::DrawsShared() const
{
	return Canvas->ClipX > ScreenWide * 0.99f || GetOwningPawn()->IsA<AKiranaCharacter>();
}

void ARdtHUD::DrawTalk()
{
	if (!DrawsShared())
	{
		return;
	}
	const FSpan Both(*this);
	const FRdtStory* Story = GetWorld()->GetAuthGameMode<ARdtGameMode>()->GetStory();
	if (const FRdtLine* Line = Story ? Story->GetLine() : nullptr; Line && Line->bNenek)
	{
		// Cerita Nenek ditulis di pita bawah, kata demi kata.
		constexpr float Size = 38.0f;
		const float Whole = Measure(Line->Text, Plain, Size);
		Shade(Story->GetSpoken(), (Wide - Whole) * 0.5f, Tall - 60.0f, Plain, Size, Cream);
	}
	DrawDialog();
}

void ARdtHUD::DrawDialog()
{
	const FRdtStory* Story = GetWorld()->GetAuthGameMode<ARdtGameMode>()->GetStory();
	const FRdtLine* Line = Story ? Story->GetLine() : nullptr;
	if (!Line || Line->bNenek)
	{
		bSeenDialog = false;
		return;
	}
	/** Kain, label, dan potret tiap pembicara. Potret kosong berarti tokohnya yang menentukan. */
	struct FVoice
	{
		TCHAR Who;
		const TCHAR* Name;
		const TCHAR* Box;
		FLinearColor Color;
		const TCHAR* Sheet;
		/** Tulisan yang dibacakan: potretnya satu gambar, tanpa mulut. */
		bool bPage;
	};
	static const FLinearColor Bark(FColor(124, 88, 58));
	static const FVoice Voices[] = {
		{TEXT('D'), TEXT("Damar"), TEXT("KotakDamar"), Denim, nullptr, false}, {TEXT('K'), TEXT("Kirana"), TEXT("KotakKirana"), Mustard, nullptr, false},
		{TEXT('J'), TEXT("Pak Jago"), TEXT("KotakJago"), Leaf, TEXT("PotretJago"), false}, {TEXT('C'), TEXT("Catatan Nenek"), TEXT("KotakCatatan"), Bark, TEXT("PotretCatatan"), true},
		{TEXT('H'), TEXT("Tulisan Kakek"), TEXT("KotakPapan"), Bark, TEXT("PotretPapan"), true}, {TEXT('M'), TEXT("Bu Minah"), TEXT("KotakMinah"), Leaf, TEXT("PotretMinah"), false},
		{TEXT('U'), TEXT("Ucup"), TEXT("KotakUcup"), Brick, TEXT("PotretUcup"), false}, {TEXT('R'), TEXT("Pak Darto"), TEXT("KotakDarto"), Denim, TEXT("PotretDarto"), false}};
	const int32 Who = FMath::Max(0, int32(Algo::IndexOfByPredicate(Voices, [Line](const FVoice& One) { return One.Who == Line->Who; })));
	const FVoice& Said = Voices[Who];
	// Jam dunia kembali ke nol setelah level dimuat ulang.
	if (!bSeenDialog || SeenWho != Who || Now < BoxStart)
	{
		BoxStart = Now;
	}
	if (!bSeenDialog || SeenLine != Story->GetLineNumber() || Now < LineStart)
	{
		LineStart = Now;
	}
	bSeenDialog = true;
	SeenWho = Who;
	SeenLine = Story->GetLineNumber();

	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	// Potret Kirana di kanan, yang lain di kiri: semuanya bicara dengannya dari luar.
	const bool bLeft = !Line->IsKirana();
	int32 Rows = 1;
	const TArray<FWord> Words = Wrap(Line->Text, DialogWide - PortraitRoom - QuiltSide, Rows);
	float TextWide = 190.0f;
	for (const FWord& Word : Words)
	{
		TextWide = FMath::Max(TextWide, Word.X + Word.Width);
	}
	const float Width = TextWide + PortraitRoom + QuiltSide + 14.0f, Left = (Wide - Width) * 0.5f;
	const float TextLeft = Left + (bLeft ? PortraitRoom : QuiltSide);
	const float Height = QuiltTop + QuiltBottom + FMath::Max(Rows, 2) * DialogRow, Bottom = Tall - 54.0f, Top = Bottom - Height;
	const float TextTop = Top + QuiltTop + (Rows == 1 ? DialogRow * 0.5f : 0.0f);
	// Adegan memakai layar penuh dan ditonton dari lebih jauh.
	constexpr float Sizes[] = {1.0f, 1.18f, 1.36f};
	const float Zoom = (GetWorld()->GetAuthGameMode<ARdtGameMode>()->GetScene() ? 1.3f : 1.12f) * Sizes[FMath::Clamp(GetWorld()->GetAuthGameMode<ARdtGameMode>()->GetProgress()->TextSize, 0, 2)];
	const FTwist Closer(Canvas, FVector2D(Wide * 0.5f, Bottom) * Unit, 0.0f, Zoom);

	// Kain dilempar dari sisi pembicaranya.
	const float Open = Spring(Now - BoxStart, 13.0);
	const FVector2D Pivot(bLeft ? Left + 62.0f : Left + Width - 62.0f, Bottom - Height * 0.5f);
	const FTwist Whole(Canvas, Pivot * Unit, (bLeft ? -0.7f : 0.7f) + GetHouseLean() + (bLeft ? 7.0f : -7.0f) * (1.0f - Open), 0.72f + 0.28f * Open);
	Quilt(Said.Box, Left, Top, Width, Height, QuiltScale);

	const FString Name = Said.Name;
	const float NameWide = Measure(Name, Bold, 18.0f) + 42.0f;
	Label(Name, bLeft ? TextLeft + NameWide * 0.5f - 8.0f : TextLeft + TextWide - NameWide * 0.5f + 8.0f, Top + 8.0f, 18.0f, Said.Color);

	const double Spoken = Story->GetLetters();
	for (const FWord& Word : Words)
	{
		DrawWord(Word, TextLeft + Word.X, TextTop + Word.Row * DialogRow, Spoken);
	}
	if (Spoken >= Line->Text.Len())
	{
		const float Bob = 2.0f * FMath::Sin(Now * 6.0);
		const FVector2D At(TextLeft + TextWide - (bLeft ? 14.0f : 30.0f) + Bob, Bottom - 42.0f + Bob);
		Picture(TEXT("Jarum"), FBox2D(At, At + FVector2D(33.0, 22.0)));
	}

	// Potret bergerak bersama wajah aslinya: mulut, kedipan, dan suasana hatinya.
	const ARdtCharacter* Speaker = Said.Sheet ? nullptr : bLeft ? static_cast<const ARdtCharacter*>(House->Damar.Get()) : House->Kirana.Get();
	const URdtBody* Body = Speaker ? Speaker->GetBody() : nullptr;
	const int32 Mood = int32(Line->Mood);
	const bool bOpen = Said.Sheet ? Story->IsSpeaking() && Story->GetLips().Get(FMath::Fmod(Now, 0.19) < 0.105) : Body && Body->IsMouthOpen();
	const bool bShut = Said.Sheet ? FMath::Fmod(Now, 3.1) < 0.13 : Body && Body->AreEyesClosed();
	const bool bScared = Body && Body->Mood == URdtBody::Scared;
	const int32 Frame = Said.bPage ? 0 : bScared ? (bOpen ? 16 : 15) : Line->Mood == ERdtMood::Sad ? 12 + (bOpen ? 1 : bShut ? 2 : 0) : bOpen ? Mood * 2 + 1 : bShut ? 8 + Mood : Mood * 2;
	const TCHAR* Sheet = Said.Sheet ? Said.Sheet : bLeft ? TEXT("PotretDamar") : House->Kirana.IsValid() && House->Kirana->HasGear() ? TEXT("PotretKiranaAlat") : TEXT("PotretKirana");
	const float Hop = FMath::Exp(-7.0f * float(Now - LineStart)) * FMath::Sin(16.0f * float(Now - LineStart));
	const float Shiver = (bScared || Line->Mood == ERdtMood::Angry) && Spoken < Line->Text.Len() ? 1.6f * FMath::Sin(Now * 41.0) : 0.0f;
	const float Side = 142.0f * (1.0f + 0.10f * Hop);
	const FVector2D Corner(Pivot.X - Side * 0.5f + Shiver, Pivot.Y - 4.0f - Side * 0.565f - 7.0f * Hop);
	const FVector2D From((Frame % 4) * 320.0, (Frame / 4) * 320.0);
	Picture(Sheet, FBox2D(Corner, Corner + FVector2D(Side, Side)), FBox2D(From + FVector2D(1.0, 1.0), From + FVector2D(319.0, 319.0)));
}

void ARdtHUD::DrawObjective(const FString& Text)
{
	if (Text != SeenObjective)
	{
		SeenObjective = Text;
		ObjectiveStart = Now;
	}
	if (Text.IsEmpty())
	{
		return;
	}
	const float Size = 23.0f, Height = 56.0f, Front = 56.0f, Back = 28.0f;
	// Tugasnya cukup dibaca sekali, lalu naik keluar layar. Kalau lama tidak selesai, muncul lagi sebentar.
	if (Now - ObjectiveStart > 45.0)
	{
		ObjectiveStart = Now;
	}
	const float Age = float(Now - ObjectiveStart), Gone = FMath::SmoothStep(8.0f, 8.6f, Age);
	if (Gone >= 1.0f)
	{
		return;
	}
	const float Width = Front + Measure(Text, Bold, Size) + Back, Left = (Wide - Width) * 0.5f, Top = 12.0f - 110.0f * Gone;
	// Tugas baru tampil besar dulu supaya terbaca, lalu mengecil ke tempatnya. Aba-aba sekejap tidak perlu.
	const float Fresh = Text.Contains(TEXT("!")) ? 1.0f : 1.0f + 0.3f * (1.0f - FMath::SmoothStep(2.6f, 3.2f, Age));
	const FTwist Closer(Canvas, FVector2D(Wide * 0.5f, 0.0f) * Unit, 0.0f, FMath::Min(GetTextScale() * Fresh, (Wide - 24.0f) / Width));
	// Tergantung di penitinya, jadi berayun setiap kali petunjuknya diganti. Miringnya sedikit saja, supaya tetap enak dibaca.
	const float Swing = 4.0f * FMath::Exp(-3.0f * Age) * FMath::Cos(8.0f * Age) + GetHouseLean() * 0.12f;
	const FTwist Twist(Canvas, FVector2D(Left + 27.0f, Top + 21.0f) * Unit, Swing, 0.9f + 0.1f * Spring(Age, 12.0));
	Ribbon(TEXT("Tugas"), Left, Top, Width, Height, 96.0f, 48.0f);
	Write(Text, Left + Front, Top + Height * 0.49f - Size * 0.68f, Bold, Size, Ink);
}

float ARdtHUD::GetTextScale() const
{
	constexpr float Sizes[] = {1.0f, 1.15f, 1.3f};
	return Sizes[FMath::Clamp(GetWorld()->GetAuthGameMode<ARdtGameMode>()->GetProgress()->TextSize, 0, 2)];
}

float ARdtHUD::Teach(const FString& Id, double Long)
{
	double& Seen = Taught.FindOrAdd(Id);
	const float Alpha = 1.0f - FMath::SmoothStep(float(Long) - 0.8f, float(Long), float(Seen));
	Seen += GetWorld()->GetDeltaSeconds();
	return Alpha;
}

void ARdtHUD::DrawHow(const TPair<FString, FString>& How)
{
	if (How.Value != SeenHow)
	{
		SeenHow = How.Value;
		HowStart = Now;
	}
	if (How.Value.IsEmpty())
	{
		return;
	}
	// Muncul sesudah tugasnya mengecil, tepat di bawahnya.
	const float Shown = FMath::SmoothStep(0.0f, 0.35f, float(FMath::Min(Now - HowStart, Now - ObjectiveStart - 0.5)));
	const float Alpha = Shown > 0.01f ? Shown * Teach(How.Value) : 0.0f;
	if (Alpha <= 0.01f)
	{
		return;
	}
	constexpr float Knob = 34.0f, Size = 19.0f, Near = 10.0f, Side = 16.0f, Height = 42.0f;
	const float Key = How.Key.IsEmpty() ? 0.0f : GlyphWidth(GetGlyphs(How.Key, ShowsPad()), Knob) + Near;
	const float Width = Side + Key + Measure(How.Value, Bold, Size) + Side, Left = (Wide - Width) * 0.5f;
	const float Fresh = 1.0f + 0.3f * (1.0f - FMath::SmoothStep(2.6f, 3.2f, float(Now - ObjectiveStart)));
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	// Di bagian yang punya meteran, barisnya turun ke bawah meterannya.
	const bool bMeter = (House->Beat == EStoryBeat::Sumber && House->Spring.bInside) || House->Beat == EStoryBeat::Titipan || House->Beat == EStoryBeat::Sup || House->Beat == EStoryBeat::Balon;
	const float Top = FMath::Max(bMeter ? (House->Beat == EStoryBeat::Titipan && House->Titip.Where == ETitip::Sky ? 214.0f : 176.0f) : 0.0f, 12.0f + 56.0f * GetTextScale() * Fresh + 12.0f);
	const FTwist Closer(Canvas, FVector2D(Wide * 0.5f, Top) * Unit, 0.0f, FMath::Min(GetTextScale(), (Wide - 24.0f) / Width));
	Paper(FBox2D(FVector2D(Left, Top), FVector2D(Left + Width, Top + Height)), Faded(Ink, 0.72f * Alpha));
	if (Key > 0.0f)
	{
		Button(How.Key, Left + Side, Top + Height * 0.5f, Knob, Alpha);
	}
	Write(How.Value, Left + Side + Key, Top + Height * 0.5f - Size * 0.68f, Bold, Size, Faded(Cream, Alpha));
}

void ARdtHUD::DrawPrompt(const FString& Key, const FString& Text)
{
	const float Size = 20.0f, Knob = 50.0f, Y = (GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Lamps.bPeer || (Cast<AKiranaCharacter>(GetOwningPawn()) && GetWorld()->GetSubsystem<UHouseStateSubsystem>()->IsAtLamp()) ? 840.0f : 700.0f) + 4.0f * FMath::Sin(Now * 4.0);
	const FString Mark = TEXT("{") + Key + TEXT("}");
	const float Room = GlyphWidth(GetGlyphs(Mark, ShowsPad()), Knob);
	// Sesudah beberapa kali terlihat, tombolnya saja sudah cukup.
	const bool bNew = Teach(TEXT("tombol ") + Text, 9.0) > 0.0f;
	const float Width = bNew ? Measure(Text, Bold, Size) : 0.0f, Left = (Wide - Width - Room) * 0.5f;
	if (bNew)
	{
		Label(Text, Left + Room + Width * 0.5f + 11.0f, Y, Size, Mustard);
	}
	const float Press = 1.0f + 0.07f * FMath::Sin(Now * 8.0);
	const FTwist Twist(Canvas, FVector2D(Left + Room * 0.5f, Y) * Unit, 0.0f, Press);
	Button(Mark, Left, Y, Knob);
}

bool ARdtHUD::DrawLesson(const FRdtStory& Story, bool bDamar)
{
	const FRdtLesson* Lesson = Story.Lessons.Get(bDamar);
	if (!Lesson)
	{
		return false;
	}
	// Di awal, bagian atas layarnya kosong dan bagian bawahnya dipakai percakapan. Mulai dari gua, bagian atas dipakai meteran.
	const bool bLow = Story.TeachesLow();
	constexpr float TitleSize = 25.0f, WhySize = 19.0f, Knob = 46.0f, Side = 38.0f, Height = 132.0f;
	const TArray<FGlyph> Caps = GetGlyphs(Lesson->Key, ShowsPad());
	const float Caps2 = GlyphWidth(Caps, Knob), Words = FMath::Max(Measure(Lesson->Title, Bold, TitleSize), Measure(Lesson->Why, Plain, WhySize));
	const float Width = Side + Caps2 + 20.0f + Words + Side, Left = (Wide - Width) * 0.5f, Top = bLow ? Tall - Height - 30.0f : 92.0f;
	const float Age = float(Story.Lessons.GetAge(bDamar)), Done = float(Story.Lessons.GetDoneAge(bDamar));
	const float Leaves = Done < 0.0f ? 0.0f : FMath::SmoothStep(0.6f, 0.9f, Done);
	const float Open = Spring(Age + FMath::Max(Done, 0.0f), 13.0f);
	const FTwist Whole(Canvas, FVector2D(Wide * 0.5f, Top + Height * 0.5f) * Unit, GetHouseLean() * 0.4f, FMath::Max(0.01f, (0.9f + 0.1f * Open) * (1.0f - Leaves)));
	Quilt(TEXT("Lembar"), Left, Top, Width, Height, 0.5f);
	const float Press = Done >= 0.0f ? 1.0f : 1.0f + 0.05f * FMath::Sin(Now * 6.0);
	{
		const FTwist Twist(Canvas, FVector2D(Left + Side + Caps2 * 0.5f, Top + Height * 0.5f) * Unit, 0.0f, Press);
		DrawGlyphs(Caps, Left + Side, Top + Height * 0.5f, Knob, 1.0f);
	}
	const float X = Left + Side + Caps2 + 20.0f;
	Write(Done >= 0.0f ? TEXT("Nah, gitu.") : Lesson->Title, X, Top + 50.0f - TitleSize * 0.68f, Bold, TitleSize, Done >= 0.0f ? Leaf : Ink);
	Write(Lesson->Why, X, Top + 80.0f - WhySize * 0.68f, Plain, WhySize, Faded(Ink, 0.85f));
	// Jahitannya memanjang selagi tombolnya dicoba.
	const double Long = Words * Story.Lessons.GetProgress(bDamar);
	for (double At = 0.0; At + 2.0 < Long; At += 15.0)
	{
		Line(FVector2D(X + At, Top + 98.0), FVector2D(X + FMath::Min(At + 9.0, Long), Top + 98.0), 3.0, Leaf);
	}
	return true;
}

void ARdtHUD::DrawControls(bool bKirana)
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FMendSim& Mend = House->Mend;
	using FHints = TArray<TPair<FString, FString>>;
	// Hanya tombol yang berguna sekarang. Daftar lengkapnya ada di menu jeda.
	const TPair<FString, FString> Ask(TEXT("H"), TEXT("tanya Pak Jago"));
	int32 Kind = 0;
	FHints Hints;
	if (const EToy Toy = House->Memories.Toy; Toy != EToy::None && !bKirana)
	{
		Kind = 20 + int32(Toy);
		Hints = Toy == EToy::Swing ? FHints{{TEXT("{Panah}"), TEXT("dorong kiri kanan")}, {TEXT("{Enter}"), TEXT("tahan: ayunannya diam")}, {TEXT("{P}"), TEXT("angkat rumah")}}
			: Toy == EToy::Bike ? FHints{{TEXT("{Jalan}"), TEXT("gowes")}, {TEXT("{Enter}"), TEXT("tahan: bel")}, {TEXT("{P}"), TEXT("angkat rumah")}}
			: FHints{{TEXT("{Jalan}"), TEXT("putar engkol")}, {TEXT("{P}"), TEXT("angkat rumah")}};
	}
	else if (House->Beat == EStoryBeat::Balon && !bKirana)
	{
		Kind = 1;
		Hints = {{TEXT("{Jalan}"), TEXT("berayun")}, {TEXT("{Tembak}"), TEXT("lempar jeruk")}, {TEXT("{Kamera}"), TEXT("kamera")}};
	}
	else if (House->bCellar && bKirana)
	{
		Kind = 2;
		Hints = {{TEXT("{WASD}"), TEXT("jalan")}, {TEXT("{Spasi}"), TEXT("lompat, tahan: melayang")}, {TEXT("{E}"), TEXT("pakai")}, Ask};
	}
	else if (House->Beat == EStoryBeat::Tangga && (!Mend.bParked || bKirana))
	{
		Kind = 9;
		Hints = bKirana ? FHints{{TEXT("{WASD}"), TEXT("jalan")}, {TEXT("{Spasi}"), TEXT("lompat")}, {TEXT("{Shift}"), TEXT("pegangan")}, {TEXT("{E}"), TEXT("pakai")}, Ask}
			: FHints{{TEXT("{Jalan}"), TEXT("jalan")}, {TEXT("{Enter}"), TEXT("lompat")}, {TEXT("{IJKL}"), TEXT("miringkan")}, {TEXT("{P}"), TEXT("pakai")}, Ask};
	}
	else if (House->Beat == EStoryBeat::Talang)
	{
		Kind = bKirana ? 16 : House->bGutter ? 15 : 17;
		Kind += House->bAttic ? House->Lamps.bPeer ? 40 : 30 : 0;
		Hints = bKirana && House->bAttic ? House->Lamps.bPeer ? FHints{{TEXT("{WASD}"), TEXT("geser pandangan")}, {TEXT("{E}"), TEXT("berhenti mengintip")}, Ask} : FHints{{TEXT("{WASD}"), TEXT("jalan")}, {TEXT("{Spasi}"), TEXT("lompat")}, {TEXT("{E}"), TEXT("pakai")}, Ask}
			: bKirana ? FHints{{TEXT("{AD}"), TEXT("jadi pemberat")}, {TEXT("{Shift}"), TEXT("pegangan")}, Ask}
			: House->bGutter ? FHints{{TEXT("{Jalan}"), TEXT("condong, rem, dorong")}, Ask}
			: FHints{{TEXT("{Jalan}"), TEXT("jalan")}, {TEXT("{IJKL}"), TEXT("miringkan")}, {TEXT("{P}"), TEXT("pakai")}, Ask};
	}
	else if (House->Spring.bInside)
	{
		Kind = bKirana ? 11 : 10;
		Hints = bKirana ? FHints{{TEXT("{AD}"), TEXT("geser rumahnya")}, {TEXT("{E}"), TEXT("tarik tali lampu")}, Ask}
			: FHints{{TEXT("{Jalan}"), TEXT("jalan")}, {TEXT("{Enter}"), TEXT("lompat")}, {TEXT("{P}"), TEXT("tarik, putar")}, {TEXT("{Kamera}"), TEXT("kamera")}, Ask};
	}
	else if (House->Beat == EStoryBeat::Titipan)
	{
		const bool bKite = House->Titip.Where == ETitip::Sky;
		Kind = bKirana ? (bKite ? 14 : 13) : 12;
		Hints = !bKirana ? FHints{{TEXT("{Jalan}"), TEXT("jalan")}, {TEXT("{Enter}"), TEXT("lompat")}, {TEXT("{IJKL}"), TEXT("miringkan")}, Ask}
			: bKite ? FHints{{TEXT("{AD}"), TEXT("jaga di tengah")}, {TEXT("{E}"), TEXT("sentak benang")}, Ask}
			: FHints{{TEXT("{WASD}"), TEXT("jalan")}, {TEXT("{E}"), TEXT("ambil, taruh")}, {TEXT("{Shift}"), TEXT("tahan barang")}, Ask};
	}
	else if (Mend.bParked && Mend.bScope && bKirana)
	{
		Kind = 3;
		Hints = {{TEXT("{WASD}"), TEXT("arahkan cahaya")}, {TEXT("{E}"), TEXT("lepas")}};
	}
	else if (Mend.bParked && !bKirana)
	{
		// Tombolnya sama, gunanya lain: rumahnya sedang tidak di tangan.
		Kind = 4;
		Hints = {{TEXT("{Jalan}"), TEXT("lari, panjat")}, {TEXT("{Enter}"), TEXT("lompat")}, {TEXT("{P}"), TEXT("pakai")}, {TEXT("{IJKL}"), TEXT("bidik")}, {TEXT("{Tembak}"), TEXT("tembak")}, Ask};
	}
	else if (House->Beat == EStoryBeat::Tempuran)
	{
		const FConfluenceSim& Sim = House->Confluence;
		Kind = bKirana ? Sim.bLens ? 50 : Sim.bValve ? 51 : 52 : Sim.bBusy ? 53 : House->bCarried ? 54 : 55;
		Hints = bKirana ? Sim.bLens ? FHints{{TEXT("{WASD}"), TEXT("arahkan lampu")}, {TEXT("{E}"), TEXT("lepas kaca")}, Ask}
				: Sim.bValve ? FHints{{TEXT("{WASD}"), TEXT("buka, tutup")}, {TEXT("{E}"), TEXT("lepas keran")}, Ask} : FHints{{TEXT("{WASD}"), TEXT("jalan")}, {TEXT("{Spasi}"), TEXT("lompat")}, {TEXT("{E}"), TEXT("pakai")}, Ask}
			: Sim.bBusy ? FHints{{TEXT("{Jalan}"), TEXT("gerak")}, {TEXT("{P}"), TEXT("pakai")}, Ask} : FHints{{TEXT("{Jalan}"), TEXT("jalan")}, {TEXT("{Enter}"), TEXT("lompat")}, {TEXT("{P}"), TEXT("pakai")}, Ask};
	}
	else if (House->Beat == EStoryBeat::Bak && !House->bTrail)
	{
		Kind = bKirana ? 70 : House->BakNow.bTow ? 71 : 72;
		Hints = bKirana ? FHints{{TEXT("{WASD}"), TEXT("jalan")}, {TEXT("{Spasi}"), TEXT("lompat")}, {TEXT("{E}"), TEXT("pakai")}, Ask}
			: House->BakNow.bTow ? FHints{{TEXT("{Jalan}"), TEXT("tarik rakit")}, {TEXT("{Enter}"), TEXT("lompat")}, {TEXT("{P}"), TEXT("lepas tali")}, Ask} : FHints{{TEXT("{Jalan}"), TEXT("jalan")}, {TEXT("{Enter}"), TEXT("lompat")}, {TEXT("{P}"), TEXT("pakai")}, Ask};
	}
	else if (House->Beat == EStoryBeat::Gorong)
	{
		Kind = House->Pipe.Stage == EPipeStage::Chase ? 96 + int32(bKirana) : 66 + int32(bKirana) + 2 * int32(House->Pipe.Stage == EPipeStage::Plug);
		Hints = bKirana ? FHints{{TEXT("{WASD}"), TEXT("lari")}, {TEXT("{Spasi}"), TEXT("lompat")}, {TEXT("{E}"), TEXT("pakai")}, Ask} : FHints{{TEXT("{Jalan}"), House->Pipe.Stage == EPipeStage::Chase ? TEXT("lari, geser") : TEXT("dorong, gulingkan")}, Ask};
	}
	else if (House->Beat == EStoryBeat::Balai)
	{
		const bool bHolds = House->BalaiNow.Pole >= 0;
		Kind = bKirana ? House->bSeated ? 56 : 57 : bHolds ? 58 : 59;
		Hints = bKirana ? House->bSeated ? FHints{{TEXT("{WASD}"), TEXT("gerakkan bayangan")}, Ask} : FHints{{TEXT("{WASD}"), TEXT("jalan")}, {TEXT("{Spasi}"), TEXT("lompat")}, Ask}
			: bHolds ? FHints{{TEXT("{IJKL}"), TEXT("tegakkan tiang")}, {TEXT("{Jalan}"), TEXT("lepas tiang")}, Ask} : FHints{{TEXT("{Jalan}"), TEXT("jalan")}, {TEXT("{P}"), TEXT("pakai")}, Ask};
	}
	else if (House->bTrail)
	{
		Hints = bKirana ? FHints{{TEXT("{WASD}"), TEXT("jalan")}, {TEXT("{Shift}"), TEXT("pegangan")}, Ask} : FHints{{TEXT("{Jalan}"), TEXT("jalan")}, {TEXT("{Enter}"), TEXT("lompat")}, Ask};
	}
	else if (House->Beat == EStoryBeat::Lereng)
	{
		const bool bHangs = House->Lereng.Hanging >= 0.0;
		Kind = 90 + int32(bKirana) + 2 * int32(bHangs);
		Hints = bKirana ? FHints{{TEXT("{E}"), TEXT("lempar kait")}, {TEXT("{Shift}"), TEXT("tahan tali")}, {TEXT("{WASD}"), TEXT("pilih sisi")}, Ask}
			: bHangs ? FHints{{TEXT("{Enter}"), TEXT("naik")}, Ask} : FHints{{TEXT("{Jalan}"), TEXT("jalan")}, {TEXT("{Enter}"), TEXT("lompat")}, Ask};
	}
	else if (House->Beat == EStoryBeat::Angkot)
	{
		const EAngkotStage Stage = House->Angkot.Stage;
		Kind = 60 + 2 * int32(Stage) + int32(bKirana);
		Hints = bKirana ? Stage == EAngkotStage::Fog ? FHints{{TEXT("{WASD}"), TEXT("merebah, condong")}, Ask}
				: Stage == EAngkotStage::Ropes ? FHints{{TEXT("{WASD}"), TEXT("pindah sisi")}, {TEXT("{E}"), TEXT("tarik tali")}, Ask} : FHints{{TEXT("{WASD}"), TEXT("pindah sisi")}, {TEXT("{E}"), TEXT("lempar ganjal")}, Ask}
			: Stage == EAngkotStage::Fog ? FHints{{TEXT("{Jalan}"), TEXT("arahkan lampu")}, Ask} : FHints{{TEXT("{Jalan}"), TEXT("jalan")}, {TEXT("{P}"), TEXT("ketuk dinding")}, Ask};
	}
	else if (House->Beat == EStoryBeat::Genteng)
	{
		Kind = 18;
		Hints = bKirana ? FHints{{TEXT("{WASD}"), TEXT("jalan")}, {TEXT("{Spasi}"), TEXT("lompat")}, {TEXT("{KameraK}"), TEXT("kamera")}} : FHints{{TEXT("{Jalan}"), TEXT("jalan")}, {TEXT("{P}"), TEXT("pakai")}, {TEXT("{Kamera}"), TEXT("kamera")}};
	}
	else if (House->Beat <= EStoryBeat::Angkat)
	{
		Kind = 5;
		Hints = bKirana ? FHints{{TEXT("{WASD}"), TEXT("jalan")}, {TEXT("{Spasi}"), TEXT("lompat")}} : FHints{{TEXT("{Jalan}"), TEXT("jalan")}, {TEXT("{Kamera}"), TEXT("kamera")}};
	}
	else if (House->Beat == EStoryBeat::Intip)
	{
		Kind = 6;
		Hints = bKirana ? FHints{{TEXT("{WASD}"), TEXT("jalan")}, {TEXT("{Spasi}"), TEXT("lompat")}, {TEXT("{E}"), TEXT("periksa")}} : FHints{{TEXT("{Jalan}"), TEXT("jalan")}, {TEXT("{IJKL}"), TEXT("miringkan")}, {TEXT("{P}"), TEXT("periksa")}};
	}
	else if (House->Beat == EStoryBeat::Jembatan)
	{
		Kind = 7;
		Hints = bKirana ? FHints{{TEXT("{WASD}"), TEXT("jalan")}, {TEXT("{Spasi}"), TEXT("lompat")}, {TEXT("{Shift}"), TEXT("pegangan")}, Ask} : FHints{{TEXT("{Jalan}"), TEXT("jalan")}, {TEXT("{IJKL}"), TEXT("miringkan")}, Ask};
	}
	else
	{
		Kind = 8;
		Hints = bKirana ? FHints{{TEXT("{WASD}"), TEXT("jalan")}, {TEXT("{Spasi}"), TEXT("lompat")}, {TEXT("{Shift}"), TEXT("pegangan")}, {TEXT("{E}"), TEXT("pakai")}, Ask}
			: FHints{{TEXT("{Jalan}"), TEXT("jalan")}, {TEXT("{IJKL}"), TEXT("miringkan")}, {TEXT("{P}"), TEXT("pakai")}, Ask};
	}
	if (Kind != KeysKind)
	{
		KeysKind = Kind;
		KeysStart = Now;
	}
	// Hilang setelah hafal, dan muncul lagi untuk pemain yang diam lama, karena mungkin ia lupa tombolnya.
	const APawn* Person = GetOwningPawn();
	if (Person->GetVelocity().Size() > 25.0)
	{
		IdleStart = Now;
	}
	// Kartu dan baris caranya sudah mengajarkan tombolnya sekali di awal, jadi barisan ini hanya untuk yang lama diam.
	const float Idle = FMath::SmoothStep(11.0f, 12.0f, float(Now - IdleStart));
	const float Alpha = FMath::SmoothStep(0.0f, 0.4f, float(Now - KeysStart)) * Idle;
	if (Alpha > 0.01f)
	{
		DrawKeys(Hints, Tall - 22.0f, 23.0f, Alpha);
	}
}

void ARdtHUD::DrawRoute(float CenterY, int32 Here, float Alpha)
{
	const int32 Count = FRdtChapter::All().Num();
	const float Step = FMath::Min(104.0f, (Wide - 210.0f) / Count), Left = Wide * 0.5f - Step * Count * 0.5f;
	// Jalannya menanjak pelan ke kanan, ke arah bukitnya.
	auto Spot = [=](double Index) { return FVector2D(Left + Step * Index, CenterY + 20.0 - 40.0 * FMath::Square(Index / Count)); };
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const FVector2D From = Spot(Index), Way = Spot(Index + 1) - From;
		for (int32 Seam = 0; Seam < 3; ++Seam)
		{
			Line(From + Way * (0.30 + 0.17 * Seam), From + Way * (0.40 + 0.17 * Seam), 5.0, Faded(Index < Here ? Mustard : Cream, Alpha * (Index < Here ? 1.0f : 0.5f)));
		}
	}
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const bool bHere = Index == Here;
		const float Side = bHere ? 46.0f + 4.0f * FMath::Sin(Now * 5.0) : 32.0f;
		const FVector2D Middle = Spot(Index);
		Picture(TEXT("Kancing"), FBox2D(Middle - FVector2D(Side, Side) * 0.5, Middle + FVector2D(Side, Side) * 0.5), Faded(FLinearColor::White, Alpha * (Index <= Here ? 1.0f : 0.5f)));
	}
	const FVector2D Tree = Spot(Count);
	Paper(FBox2D(Tree + FVector2D(-4.0, 0.0), Tree + FVector2D(4.0, 26.0)), Faded(Brick, Alpha));
	for (const FVector2D& Bough : {FVector2D(-13.0, -6.0), FVector2D(13.0, -6.0), FVector2D(0.0, -18.0)})
	{
		Ring(Tree + Bough, 0.0, 17.0, Faded(Mustard, Alpha), 20);
	}
}

void ARdtHUD::DrawGoal(double Age)
{
	const float Alpha = FMath::SmoothStep(0.0f, 0.5f, float(Age)) * (1.0f - FMath::SmoothStep(float(FRdtStory::GoalLong) - 0.7f, float(FRdtStory::GoalLong), float(Age)));
	if (Alpha <= 0.0f)
	{
		return;
	}
	const FRdtChapter& Chapter = FRdtChapter::All()[1];
	// Satu kalimat saja. Perjalanan lengkap dan tujuan akhirnya ada di menu jeda.
	Felt(TEXT("Bab 1"), Wide * 0.5f, 116.0f, 62.0f, Mustard, Age, Alpha);
	const FString Aim = Chapter.Goal;
	Center(Aim, Wide * 0.5f, 190.0f, FMath::Min(30.0f, 30.0f * (Wide - 120.0f) / Measure(Aim, Bold, 30.0f)), Faded(Cream, Alpha));
}

float ARdtHUD::ListWidth(float Size) const
{
	// Kertasnya mengikuti kalimat terpanjang, supaya tidak ada yang keluar dari tepinya.
	float Longest = 0.0f;
	for (const TCHAR* Text : FRdtStory::GetList())
	{
		Longest = FMath::Max(Longest, Measure(FString(TEXT("0. ")) + Text, Bold, Size));
	}
	return 74.0f + Longest + 34.0f;
}

void ARdtHUD::DrawList(float CenterX, float Top, int32 Ticked, double Age, float Alpha)
{
	const TArray<const TCHAR*>& Rows = FRdtStory::GetList();
	constexpr float Size = 29.0f, Row = 46.0f;
	const float Width = ListWidth(Size);
	const float Left = CenterX - Width * 0.5f, High = 34.0f + Row * Rows.Num();
	Paper(FBox2D(FVector2D(Left + 5.0, Top + 7.0), FVector2D(Left + Width + 5.0, Top + High + 7.0)), FLinearColor(0.02f, 0.01f, 0.005f, 0.4f * Alpha));
	Paper(FBox2D(FVector2D(Left, Top), FVector2D(Left + Width, Top + High)), Faded(Cream, Alpha));
	for (int32 Index = 0; Index < Rows.Num(); ++Index)
	{
		const float Y = Top + 17.0f + Row * (Index + 0.5f);
		const bool bTicked = Index < Ticked;
		Write(FString::Printf(TEXT("%d. %s"), Index + 1, Rows[Index]), Left + 74.0f, Y - Size * 0.68f, Bold, Size, Faded(Ink, Alpha * (bTicked ? 0.5f : 1.0f)));
		if (bTicked)
		{
			// Yang lama sudah tercentang. Yang baru dicoret pelan, dua tarikan.
			const float Drawn = Index == Ticked - 1 ? FMath::Clamp(float(Age - 0.8) / 0.4f, 0.0f, 1.0f) : 1.0f;
			const FVector2D A(Left + 26.0, Y), B(Left + 37.0, Y + 13.0), C(Left + 58.0, Y - 16.0);
			Line(A, FMath::Lerp(A, B, double(FMath::Min(1.0f, Drawn * 2.5f))), 6.0, Faded(Brick, Alpha * (Drawn > 0.0f ? 1.0f : 0.0f)));
			if (Drawn > 0.4f)
			{
				Line(B, FMath::Lerp(B, C, double(Drawn - 0.4f) / 0.6), 6.0, Faded(Brick, Alpha));
			}
		}
	}
}

void ARdtHUD::DrawEnding()
{
	const ARdtGameMode* Game = GetWorld()->GetAuthGameMode<ARdtGameMode>();
	if (FinishStart < 0.0)
	{
		FinishStart = Now;
	}
	const double Age = Now - FinishStart;
	Felt(TEXT("Tamat"), Wide * 0.5f, 400.0f, 132.0f, Brick, Age);
	const float Rest = FMath::Clamp(float(Age - 0.9) / 0.5f, 0.0f, 1.0f);
	if (Rest > 0.0f)
	{
		Center(FString::Printf(TEXT("%.0f menit, jatuh %d kali"), FMath::Max(1.0, FMath::CeilToDouble(Game->GetElapsed() / 60.0)), Game->GetFallCount()), Wide * 0.5f, 520.0f, 30.0f, Faded(Cream, 0.85f * Rest));
		Center(TEXT("Terima kasih sudah main berdua"), Wide * 0.5f, 700.0f, 32.0f, Faded(Cream, Rest));
		DrawKeys({{TEXT("R"), TEXT("main lagi")}, {TEXT("Esc"), TEXT("menu awal")}}, Tall - 90.0f, 52.0f, Rest);
	}
}

void ARdtHUD::DrawKeys(const TArray<TPair<FString, FString>>& Hints, float CenterY, float Knob, float Alpha)
{
	const float Size = Knob * 0.56f, Gap = Knob * 0.75f, Near = Knob * 0.24f;
	float Total = -Gap;
	for (const TPair<FString, FString>& Hint : Hints)
	{
		Total += GlyphWidth(GetGlyphs(Hint.Key, ShowsPad()), Knob) + Near + Measure(Hint.Value, Bold, Size) + Gap;
	}
	if (Total > Wide - 36.0f)
	{
		// Terlalu lebar untuk separuh layar: kecilkan semuanya sekaligus.
		DrawKeys(Hints, CenterY, Knob * (Wide - 40.0f) / Total, Alpha);
		return;
	}
	float X = (Wide - Total) * 0.5f;
	for (const TPair<FString, FString>& Hint : Hints)
	{
		X += Button(Hint.Key, X, CenterY, Knob, 0.94f * Alpha) + Near;
		Write(Hint.Value, X + 1.4f, CenterY - Size * 0.68f + 1.9f, Bold, Size, FLinearColor(0.02f, 0.01f, 0.005f, 0.75f * Alpha));
		Write(Hint.Value, X, CenterY - Size * 0.68f, Bold, Size, Faded(Cream, Alpha));
		X += Measure(Hint.Value, Bold, Size) + Gap;
	}
}

void ARdtHUD::Paper(const FBox2D& Area, const FLinearColor& Color)
{
	FCanvasTileItem Tile(Area.Min * Unit, Area.GetSize() * Unit, Color);
	Tile.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(Tile);
}

void ARdtHUD::DrawHearts(const UHouseStateSubsystem& House, bool bDamar)
{
	const FRdtMemories& M = House.Memories;
	const bool bBoss = House.Beat == EStoryBeat::Bos;
	const int32 Count = bBoss ? 3 : int32(EMemory::Count);
	constexpr float Side = 34.0f, Step = 37.0f;
	const float Left = Wide - 28.0f - Count * Step, Top = 78.0f;
	for (int32 Index = 0; Index < Count; ++Index)
	{
		// Di bos hatinya nyawa pemain ini: habis tiga, rumahnya sempat direbut dan Oyen marah lagi. Hati terakhir berdenyut.
		const int32 Lives = FOyenSim::MaxHurt - M.Oyen.Hurt[bDamar ? 0 : 1];
		const bool bFilled = bBoss ? Index < Lives : M.Has(EMemory(Index));
		const bool bNow = bBoss && Lives == 1 && Index == 0;
		const float Grow = bNow ? 4.0f * FMath::Abs(FMath::Sin(Now * 4.0)) : 0.0f;
		const FVector2D At(Left + Index * Step, Top);
		const FLinearColor Color = bFilled ? FLinearColor(FColor(226, 62, 58)) : FLinearColor(0.16f, 0.10f, 0.08f, 0.85f);
		// Tepi krem supaya hati yang masih kosong tetap terbaca di depan pohon atau tembok.
		const float Edge = Grow + 3.5f;
		Picture(TEXT("Hati"), FBox2D(At - FVector2D(Edge, Edge), At + FVector2D(Side + Edge, Side + Edge)), FLinearColor(Cream.R * 1.6f, Cream.G * 1.6f, Cream.B * 1.6f, 0.95f));
		Picture(TEXT("Hati"), FBox2D(At - FVector2D(Grow, Grow), At + FVector2D(Side + Grow, Side + Grow)), Color);
	}
	if (bBoss)
	{
		// Waktu pasangannya celaka, tempat ini dipakai peringatannya.
		const bool bWarned = (House.Damar.IsValid() && House.Damar->GetOut() != EOut::None) || (House.Kirana.IsValid() && House.Kirana->GetOut() != EOut::None);
		if (M.Oyen.Phase < FOyenSim::Home && !bWarned)
		{
			// Amarah Oyen: sembilan ruas dalam tiga babak, berkurang satu tiap kali ia ditenangkan.
			constexpr int32 Whole = FOyenSim::Home * FOyenSim::HitsPerPhase;
			const int32 Calmed = M.Oyen.Phase * FOyenSim::HitsPerPhase + M.Oyen.Hits;
			constexpr double Long = 168.0, High = 13.0, Gap = 3.0, Part = 7.0;
			const double X0 = Wide - 28.0 - Long, Y0 = Top + 74.0, Cell = (Long - Part * 2.0 - Gap * (Whole - 1)) / Whole;
			Paper(FBox2D(FVector2D(X0 - 6.0, Y0 - 5.0), FVector2D(X0 + Long + 6.0, Y0 + High + 5.0)), Ink);
			for (int32 Index = 0; Index < Whole; ++Index)
			{
				const double X = X0 + Index * (Cell + Gap) + Part * (Index / FOyenSim::HitsPerPhase);
				// Yang hilang duluan ruas paling kanan, seperti api yang mengecil.
				const bool bLeft = Index < Whole - Calmed;
				Paper(FBox2D(FVector2D(X, Y0), FVector2D(X + Cell, Y0 + High)), bLeft ? FLinearColor(FColor(236, 128, 44)) : FLinearColor(0.10f, 0.07f, 0.06f, 0.9f));
			}
			Label(TEXT("amarah Oyen"), X0 + Long * 0.5, Y0 + High + 24.0, 19.0f, Brick);
		}
		if (bDamar && M.Oyen.IsClinging())
		{
			// Titian: titiknya harus tetap di tengah.
			const double Middle = Wide * 0.5, Y = 214.0, Reach = 150.0, Lean = M.Oyen.Lean;
			Paper(FBox2D(FVector2D(Middle - Reach - 5.0, Y - 8.0), FVector2D(Middle + Reach + 5.0, Y + 8.0)), Ink);
			Paper(FBox2D(FVector2D(Middle - Reach * 0.35, Y - 4.0), FVector2D(Middle + Reach * 0.35, Y + 4.0)), Leaf);
			Ring(FVector2D(Middle + Reach * Lean, Y), 0.0, 15.0, Ink, 24);
			Ring(FVector2D(Middle + Reach * Lean, Y), 0.0, 11.0, FMath::Abs(Lean) > 0.6 ? Brick : Cream, 24);
		}
		return;
	}
	const uint32 Mine = bDamar ? M.Beads >> 8 : M.Beads & 0xFF;
	if (Mine)
	{
		Label(FString::Printf(TEXT("manik %d dari %d"), FMath::CountBits(Mine), bDamar ? ARdtGarden::Beads : ARdtGiantRoom::Beads), Left + Count * Step * 0.5f, Top + 66.0f, 19.0f, Leaf);
	}
}

void ARdtHUD::DrawPeril(const UHouseStateSubsystem& House, bool bDamar)
{
	const FOyenSim& Oyen = House.Memories.Oyen;
	const FEscapeSim& Escape = House.Memories.Escape;
	const int32 Who = bDamar ? 0 : 1, Hurt = Oyen.Hurt[Who];
	TArray<FCanvasUVTri> Pieces;
	const auto Corner = [this](const FVector2D& Spot) { return FVector2D(FMath::Clamp(Spot.X, 0.0, double(Wide)), FMath::Clamp(Spot.Y, 0.0, double(Tall))) * Unit; };
	const auto Piece = [&](const FVector2D& A, const FVector2D& B, const FVector2D& C, const FLinearColor& One, const FLinearColor& Two, const FLinearColor& Three)
	{
		FCanvasUVTri& New = Pieces.AddDefaulted_GetRef();
		New.V0_Pos = Corner(A);
		New.V1_Pos = Corner(B);
		New.V2_Pos = Corner(C);
		New.V0_Color = One;
		New.V1_Color = Two;
		New.V2_Color = Three;
	};
	if (Hurt > 0)
	{
		const double Fresh = FMath::Clamp(1.0 - (9.0 - Oyen.Heal[Who]) / 0.35, 0.0, 1.0), Fade = FMath::Clamp(Oyen.Heal[Who] / 1.5, 0.0, 1.0);
		// Sekali lagi kena berarti direbut: tepi layarnya berdenyut secepat jantung.
		const double Beat = Hurt >= FOyenSim::MaxHurt - 1 ? 0.75 + 0.25 * FMath::Sin(Now * 10.0) : 1.0;
		const FLinearColor Edge(0.32f, 0.015f, 0.01f, float((0.30 * Hurt * Beat + 0.35 * Fresh) * (Hurt > 1 ? 1.0 : Fade))), Clear(0.32f, 0.015f, 0.01f, 0.0f);
		const double Deep = 120.0 + 60.0 * Hurt;
		const FVector2D A(0.0, 0.0), B(Wide, 0.0), C(Wide, Tall), D(0.0, Tall), In(Deep, Deep), Up(Wide - Deep, Deep), Far(Wide - Deep, Tall - Deep), Low(Deep, Tall - Deep);
		for (const TTuple<FVector2D, FVector2D, FVector2D, FVector2D>& Side : {MakeTuple(A, B, Up, In), MakeTuple(B, C, Far, Up), MakeTuple(C, D, Low, Far), MakeTuple(D, A, In, Low)})
		{
			Piece(Side.Get<0>(), Side.Get<1>(), Side.Get<2>(), Edge, Edge, Clear);
			Piece(Side.Get<0>(), Side.Get<2>(), Side.Get<3>(), Edge, Clear, Clear);
		}
		// Tiga goresan tiap kena, di tepi, supaya tidak menutupi tokohnya.
		const FVector2D Places[] = {FVector2D(Wide - 96.0, Tall * 0.40), FVector2D(84.0, Tall * 0.55)};
		for (int32 Index = 0; Index < FMath::Min(Hurt, 2); ++Index)
		{
			const double Grow = Index == Hurt - 1 ? 1.0 + 0.35 * Fresh : 1.0, See = Index == Hurt - 1 ? Fade : 1.0, Lean = Index ? 1.0 : -1.0;
			for (int32 Claw = -1; Claw <= 1; ++Claw)
			{
				const FVector2D Mid = Places[Index] + FVector2D(Claw * 34.0, Claw * 10.0) * Grow, Along = FVector2D(0.34 * Lean, 1.0).GetSafeNormal() * (Claw ? 84.0 : 112.0) * Grow, Wides(9.0 * Grow, -2.0 * Lean);
				for (const TTuple<double, FLinearColor>& Layer : {MakeTuple(1.55, FLinearColor(0.05f, 0.01f, 0.008f, float(0.85 * See))), MakeTuple(0.8, FLinearColor(0.62f, 0.05f, 0.03f, float(See)))})
				{
					const FVector2D Half = Wides * Layer.Get<0>(), Tip = Along * (0.86 + 0.09 * Layer.Get<0>());
					Piece(Mid - Tip, Mid + Half, Mid - Half, Layer.Get<1>(), Layer.Get<1>(), Layer.Get<1>());
					Piece(Mid + Tip, Mid - Half, Mid + Half, Layer.Get<1>(), Layer.Get<1>(), Layer.Get<1>());
				}
			}
		}
	}
	if (Pieces.Num() > 0)
	{
		FCanvasTriangleItem Item(Pieces, GWhiteTexture);
		Item.BlendMode = SE_BLEND_Translucent;
		Canvas->DrawItem(Item);
	}
	if (bDamar && Escape.bOn && Escape.Work > 0.01 && Escape.Work < 1.0)
	{
		const double Middle = Wide * 0.5, Y = Tall * 0.60, Reach = 120.0;
		Paper(FBox2D(FVector2D(Middle - Reach - 5.0, Y - 11.0), FVector2D(Middle + Reach + 5.0, Y + 11.0)), Ink);
		Paper(FBox2D(FVector2D(Middle - Reach, Y - 6.0), FVector2D(Middle - Reach + 2.0 * Reach * Escape.Work, Y + 6.0)), Escape.bTurning ? Leaf : Brick);
	}
}

void ARdtHUD::Ring(const FVector2D& Center, double Inner, double Outer, const FLinearColor& Color, int32 Sides)
{
	TArray<FCanvasUVTri> Pieces;
	Pieces.Reserve(Sides * 2);
	auto At = [&](int32 Index, double Radius)
	{
		const double Angle = UE_DOUBLE_TWO_PI * Index / Sides;
		// Kanvasnya selebar seluruh layar, jadi titik di luar bagian tokoh ini ditarik ke tepinya.
		const FVector2D Spot = Center + FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * Radius;
		return FVector2D(FMath::Clamp(Spot.X, 0.0, double(Wide)), FMath::Clamp(Spot.Y, 0.0, double(Tall))) * Unit;
	};
	for (int32 Index = 0; Index < Sides; ++Index)
	{
		const FVector2D A = At(Index, Inner), B = At(Index + 1, Inner), C = At(Index + 1, Outer), D = At(Index, Outer);
		for (const TTuple<FVector2D, FVector2D, FVector2D>& Corner : {MakeTuple(A, B, C), MakeTuple(A, C, D)})
		{
			FCanvasUVTri& Piece = Pieces.AddDefaulted_GetRef();
			Piece.V0_Pos = Corner.Get<0>();
			Piece.V1_Pos = Corner.Get<1>();
			Piece.V2_Pos = Corner.Get<2>();
			Piece.V0_Color = Piece.V1_Color = Piece.V2_Color = Color;
		}
	}
	FCanvasTriangleItem Item(Pieces, GWhiteTexture);
	Item.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(Item);
}

void ARdtHUD::DrawAim(const UHouseStateSubsystem& House)
{
	const ADamarCharacter* Damar = House.Damar.Get();
	const ARdtValley* Valley = ARdtValley::Find(GetWorld());
	if (!Damar || !Valley || !House.Mend.bParked || !Damar->IsAiming())
	{
		return;
	}
	const TPair<FVector, FVector> Aim = Damar->GetAim();
	const TPair<EShot, FVector> Found = Valley->FindTarget(Aim.Key, Aim.Value);
	FVector2D Middle(Wide * 0.5, Tall * 0.5);
	const bool bLocked = Found.Key != EShot::Nothing;
	if (bLocked)
	{
		// Lingkarannya melompat ke sasaran begitu cukup dekat.
		const FVector Spot = Canvas->Project(Found.Value);
		Middle = FVector2D(Spot.X, Spot.Y) / Unit;
	}
	const double Size = bLocked ? 25.0 + 3.0 * FMath::Sin(Now * 9.0) : 21.0;
	const FLinearColor Color = bLocked ? Mustard : Cream;
	Ring(Middle, Size - 1.5, Size + 6.0, Ink);
	Ring(Middle, Size, Size + 4.5, Color);
	Ring(Middle, 0.0, 5.0, Ink, 16);
	Ring(Middle, 0.0, 3.4, Color, 16);
}

void ARdtHUD::DrawGuide(const FVector& Goal)
{
	const APawn* Person = GetOwningPawn();
	const bool bTiny = Person->IsA<AKiranaCharacter>() && GetWorld()->GetSubsystem<UHouseStateSubsystem>()->bTiny;
	const double Far = FVector::Dist(Person->GetActorLocation(), Goal), Near = bTiny ? 500.0 : 170.0;
	// Memudar begitu sudah sampai, supaya tidak menutupi bendanya.
	const float Alpha = float(FMath::Clamp((Far - Near) / Near, 0.0, 1.0));
	if (Alpha <= 0.01f)
	{
		return;
	}
	FVector EyeSpot;
	FRotator EyeWay;
	GetOwningPlayerController()->GetPlayerViewPoint(EyeSpot, EyeWay);
	const FVector Local = EyeWay.UnrotateVector(Goal + FVector(0.0, 0.0, bTiny ? 180.0 : 34.0) - EyeSpot);
	FVector2D At(Wide * 0.5, Tall * 0.5);
	bool bSeen = false;
	if (Local.X > 1.0)
	{
		const FVector Spot = Canvas->Project(Goal + FVector(0.0, 0.0, bTiny ? 180.0 : 34.0));
		At = FVector2D(Spot.X, Spot.Y) / Unit;
		bSeen = At.X > 46.0 && At.X < Wide - 46.0 && At.Y > 96.0 && At.Y < Tall - 220.0;
	}
	double Turn = 180.0;
	if (bSeen)
	{
		At.Y -= 20.0 + 6.0 * FMath::Abs(FMath::Sin(Now * 3.2));
	}
	else
	{
		// Di luar layar: panah di tepi, mengarah ke tempatnya. Yang di belakang selalu ditunjuk lewat samping.
		FVector2D Way(Local.Y, -Local.Z);
		if (Local.X <= 1.0)
		{
			Way = FVector2D(Local.Y >= 0.0 ? 1.0 : -1.0, 0.25);
		}
		Way = Way.GetSafeNormal();
		const FVector2D Half(Wide * 0.5 - 52.0, Tall * 0.5 - 190.0);
		const double Reach = FMath::Min(Half.X / FMath::Max(0.001, FMath::Abs(Way.X)), Half.Y / FMath::Max(0.001, FMath::Abs(Way.Y)));
		At = FVector2D(Wide * 0.5, Tall * 0.5 - 50.0) + Way * (Reach + 5.0 * FMath::Sin(Now * 5.0));
		Turn = FMath::RadiansToDegrees(FMath::Atan2(Way.X, -Way.Y));
	}
	auto Arrow = [this, &At, Turn](double Size, const FLinearColor& Color)
	{
		const FVector2D Corners[] = {FVector2D(0.0, -1.05), FVector2D(0.92, 0.72), FVector2D(0.0, 0.3), FVector2D(-0.92, 0.72)};
		FVector2D Spots[4];
		for (int32 Index = 0; Index < 4; ++Index)
		{
			const FVector2D Spot = At + Corners[Index].GetRotated(Turn) * Size;
			Spots[Index] = FVector2D(FMath::Clamp(Spot.X, 0.0, double(Wide)), FMath::Clamp(Spot.Y, 0.0, double(Tall))) * Unit;
		}
		for (const FIntVector& Side : {FIntVector(0, 1, 2), FIntVector(0, 2, 3)})
		{
			FCanvasTriangleItem Item(Spots[Side.X], Spots[Side.Y], Spots[Side.Z], GWhiteTexture);
			Item.SetColor(Color);
			Item.BlendMode = SE_BLEND_Translucent;
			Canvas->DrawItem(Item);
		}
	};
	Arrow(23.0, Faded(Ink, Alpha));
	Arrow(16.0, Faded(FLinearColor(FColor(255, 196, 40)), Alpha));
}

void ARdtHUD::DrawScope(const UHouseStateSubsystem& House)
{
	// Bingkai kuningan kaca pembesar Kakek. Di luarnya gelap seperti kayu loteng.
	const FVector2D Middle(Wide * 0.5, Tall * 0.5);
	const double Glass = FMath::Min(Wide * 0.5 - 26.0, 500.0);
	Ring(Middle, Glass + 24.0, 1500.0, FLinearColor(FColor(38, 23, 17)), 144);
	Ring(Middle, Glass - 4.0, Glass + 30.0, FLinearColor(FColor(92, 56, 22)), 72);
	Ring(Middle, Glass, Glass + 24.0, FLinearColor(FColor(196, 140, 58)), 72);
	Ring(Middle, Glass + 5.0, Glass + 11.0, FLinearColor(FColor(240, 200, 116)), 72);
	for (int32 Index = 0; Index < 12; ++Index)
	{
		const double Angle = UE_DOUBLE_TWO_PI * (Index + 0.5) / 12.0;
		Ring(Middle + FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * (Glass + 12.0), 0.0, 5.0, FLinearColor(FColor(92, 56, 22)), 14);
	}
	Ring(Middle, 15.0, 18.0, FLinearColor(1.0f, 0.93f, 0.7f, House.Mend.Light.IsSet() ? 0.75f : 0.25f), 32);
}

void ARdtHUD::DrawPeer(const UHouseStateSubsystem& House)
{
	// Bingkai jendela bundar loteng, dengan palang kayunya.
	const FLampSim& Lamps = House.Lamps;
	const FVector2D Middle(Wide * 0.5, Tall * 0.5);
	const double Glass = FMath::Min(Wide * 0.5 - 22.0, 500.0);
	const FLinearColor Wood(FColor(104, 64, 34)), Shade(FColor(58, 34, 20));
	Ring(Middle, Glass + 24.0, 1500.0, FLinearColor(FColor(30, 19, 15)), 144);
	Ring(Middle, Glass - 3.0, Glass + 30.0, Shade, 72);
	Ring(Middle, Glass + 2.0, Glass + 24.0, Wood, 72);
	// Lingkaran jahitan di tengah merapat selagi lampunya ditahan.
	const double Tight = Lamps.Seen >= 0 ? FMath::Clamp(Lamps.Hold / FLampSim::Long, 0.0, 1.0) : 0.0;
	const double Size = FMath::Lerp(64.0, 30.0, Tight);
	Ring(Middle, Size, Size + 3.0 + 3.0 * Tight, FLinearColor(1.0f, 0.93f, 0.7f, 0.28f + 0.6f * float(Tight)), 48);
	for (int32 Index = 0; Index < FLampSim::Count; ++Index)
	{
		const FVector2D Dot(Middle.X + (Index - 1) * 34.0, Middle.Y + Glass + 12.0);
		Ring(Dot, 0.0, 10.0, Shade, 20);
		Ring(Dot, 0.0, 7.0, Index < Lamps.GetFound() ? FLinearColor(FColor(255, 214, 120)) : FLinearColor(FColor(38, 23, 17)), 20);
	}
}

void ARdtHUD::DrawLamp(const UHouseStateSubsystem& House)
{
	const FConfluenceSim& Sim = House.Confluence;
	const FVector2D Middle(Wide * 0.5, Tall * 0.5);
	const double Glass = FMath::Min(Wide * 0.5 - 26.0, 500.0);
	if (Sim.bValve)
	{
		// Bukaan kerannya, dan isi ember dengan tanda beratnya Damar di jembatan.
		DrawMeter(Middle.X, Tall - 330.0, 300.0, Sim.Want, 0.0, 0.0, FLinearColor(FColor(96, 168, 196)));
		if (Sim.Stage == EConfluence::Scale)
		{
			const double Need = FMath::Clamp(FConfluenceSim::GetNeed(Sim.Across), 0.0, 1.0);
			DrawMeter(Middle.X, Tall - 290.0, 300.0, Sim.Level, FMath::Max(0.0, Need - 0.09), FMath::Min(1.0, Need + 0.09), FMath::Abs(Sim.Level - Need) < 0.09 ? Leaf : Mustard);
		}
		return;
	}
	Ring(Middle, Glass + 24.0, 1500.0, FLinearColor(FColor(24, 16, 14)), 144);
	Ring(Middle, Glass - 4.0, Glass + 30.0, FLinearColor(FColor(92, 56, 22)), 72);
	Ring(Middle, Glass, Glass + 24.0, FLinearColor(FColor(196, 140, 58)), 72);
	Ring(Middle, Glass + 5.0, Glass + 11.0, FLinearColor(FColor(240, 200, 116)), 72);
	if (Sim.Stage == EConfluence::Lighthouse)
	{
		// Lingkaran jahitan merapat selagi kilaunya ditahan. Yang ketemu menyala di bingkainya.
		const double Tight = Sim.Staring >= 0 ? FMath::Clamp(Sim.Stare / 0.8, 0.0, 1.0) : 0.0, Size = FMath::Lerp(64.0, 30.0, Tight);
		Ring(Middle, Size, Size + 3.0 + 3.0 * Tight, FLinearColor(1.0f, 0.93f, 0.7f, 0.25f + 0.6f * float(Tight)), 48);
		for (int32 Index = 0; Index < FConfluenceSim::Blades; ++Index)
		{
			const FVector2D Dot(Middle.X + (Index - 1) * 34.0, Middle.Y + Glass + 12.0);
			Ring(Dot, 0.0, 10.0, FLinearColor(FColor(92, 56, 22)), 20);
			Ring(Dot, 0.0, 7.0, Index < FMath::CountBits(uint64(Sim.Found)) ? FLinearColor(FColor(255, 214, 120)) : FLinearColor(FColor(38, 23, 17)), 20);
		}
	}
}

void ARdtHUD::DrawFinder(const UHouseStateSubsystem& House)
{
	const AHouseCarried* Carried = House.House.Get();
	if (!Carried || House.IsWashedOut())
	{
		return;
	}
	const FVector Spot = Canvas->Project(Carried->GetMiniKiranaLocation());
	if (Spot.Z <= 0.0 || Spot.X < 0.0 || Spot.Y < 0.0 || Spot.X > Canvas->ClipX || Spot.Y > Canvas->ClipY)
	{
		return;
	}
	const FVector2D At(Spot.X / Unit, Spot.Y / Unit - 26.0 - 5.0 * FMath::Abs(FMath::Sin(Now * 3.0)));
	Picture(TEXT("Hati"), FBox2D(At - FVector2D(15.0, 15.0), At + FVector2D(15.0, 15.0)), FLinearColor(FColor(240, 172, 60)));
}

void ARdtHUD::DrawMeter(double CenterX, double Y, double Width, double Value, double GoodFrom, double GoodTo, const FLinearColor& Color)
{
	const double Left = CenterX - Width * 0.5, Half = 9.0;
	auto Bar = [&](double From, double To, double Tall, const FLinearColor& Paint)
	{
		Paper(FBox2D(FVector2D(Left + Width * From, Y - Tall), FVector2D(Left + Width * To, Y + Tall)), Paint);
	};
	Paper(FBox2D(FVector2D(Left - 5.0, Y - Half - 5.0), FVector2D(Left + Width + 5.0, Y + Half + 5.0)), Ink);
	Bar(0.0, 1.0, Half, FLinearColor(0.10f, 0.055f, 0.04f));
	if (GoodTo > GoodFrom)
	{
		Bar(GoodFrom, GoodTo, Half, FLinearColor(Leaf.R * 0.55f, Leaf.G * 0.55f, Leaf.B * 0.55f));
	}
	Bar(0.0, FMath::Clamp(Value, 0.0, 1.0), Half - 3.0, Color);
}

void ARdtHUD::DrawSoup(const UHouseStateSubsystem& House, bool bDamar)
{
	const FSoupSim& Soup = House.Soup;
	const double Middle = Wide * 0.5;
	const bool bSky = House.Beat == EStoryBeat::Balon;
	if (bSky)
	{
		if (House.Balloon.bFlying && !bDamar)
		{
			const double Heat = House.Balloon.Heat;
			Picture(TEXT("Hati"), FBox2D(FVector2D(Middle - 178.0, 92.0), FVector2D(Middle - 148.0, 122.0)), Brick);
			DrawMeter(Middle + 10.0, 107.0, 290.0, Heat, 0.45, 0.85, Heat > 0.85 ? Brick : Mustard);
		}
		return;
	}
	switch (Soup.GetStage())
	{
	case FSoupSim::EStage::Salt:
	case FSoupSim::EStage::Grass:
		// Yang satu tidak bisa melihat tempat yang lain, jadi urusan gudang diselesaikan lewat obrolan mereka sendiri.
		return;
	case FSoupSim::EStage::Leaves:
	case FSoupSim::EStage::Pot:
	{
		if (!Soup.IsCooking())
		{
			if (!bDamar && !Soup.IsSliced() && Soup.Slices > 0)
			{
				Label(TEXT("irisan"), float(Middle - 190.0), 104.0f, 17.0f, Leaf);
				DrawMeter(Middle + 20.0, 104.0, 320.0, double(Soup.Slices) / FSoupSim::SlicesNeeded, 0.0, 0.0, Leaf);
			}
			return;
		}
		Label(TEXT("matang"), float(Middle - 190.0), 104.0f, 17.0f, Leaf);
		DrawMeter(Middle + 20.0, 104.0, 320.0, Soup.Cook, 0.0, 0.0, Leaf);
		if (!bDamar)
		{
			Label(TEXT("api"), float(Middle - 190.0), 140.0f, 17.0f, Mustard);
			DrawMeter(Middle + 20.0, 140.0, 320.0, Soup.Heat, FSoupSim::WarmFrom, FSoupSim::HotFrom, Soup.IsHeatGood() ? Mustard : Brick);
			return;
		}
		// Panci dari atas, dengan panah di sekelilingnya. Bola krem memberi contoh, sendok merahnya persis mengikuti stik.
		constexpr double Big = 76.0;
		const FVector2D At(Middle, 312.0);
		const bool bWrong = Soup.IsStirredWrong();
		Ring(At, 0.0, Big, Ink, 48);
		Ring(At, 0.0, Big - 7.0, FLinearColor(FColor(196, 122, 40)), 48);
		Ring(At, Big - 7.0 - 9.0 * FMath::Clamp(Soup.Stir * 1.6, 0.0, 1.0), Big - 7.0, Leaf, 48);
		const FLinearColor Sign = bWrong ? Brick : Soup.Stir > 0.4 ? Leaf : Cream;
		const double Beat = Soup.FlipAge < 2.4 ? 1.0 + 0.10 * FMath::Sin(Now * 14.0) : 1.0;
		for (const double Side : {0.0, UE_DOUBLE_PI})
		{
			// Selama Damar belum memilih, kedua panahnya menunjuk ke arah yang berlawanan.
			const double Way = Soup.StirWay != 0 ? double(Soup.StirWay) : Side > 0.0 ? -1.0 : 1.0;
			CurveArrow(At, (Big + 18.0) * Beat, Side + Way * (Soup.StirWay != 0 ? Now * 1.6 : 0.0), Way * 1.9, 9.0 * Beat, Sign);
		}
		if (Soup.StirWay != 0)
		{
			// Ekornya memperlihatkan arah putarannya, juga kalau gambarnya sedang diam.
			for (int32 Index = 6; Index >= 0; --Index)
			{
				const double Turn = Now * 3.0 - 0.24 * Index;
				Ring(At + FVector2D(FMath::Cos(Turn), -Soup.StirWay * FMath::Sin(Turn)) * 48.0, 0.0, 9.5 - 1.05 * Index, Faded(Cream, 1.0f - 0.12f * Index), 16);
			}
		}
		if (const float Flip = float(FMath::Clamp(2.4 - Soup.FlipAge, 0.0, 1.0)); Flip > 0.0f)
		{
			Felt(TEXT("Balik arah!"), float(Middle), 448.0f, 54.0f, Brick, Soup.FlipAge, Flip);
		}
		else
		{
			Label(Soup.StirWay == 0 ? TEXT("putar terus, arahnya bebas") : bWrong ? TEXT("kebalik! ikuti panahnya") : Soup.Stir > 0.4 ? TEXT("pas, terus!") : TEXT("ikuti panahnya"), float(Middle), 358.0f, 18.0f, bWrong || Soup.Stir <= 0.4 ? Brick : Leaf);
		}
		const FVector2D Spoon = At + FVector2D(Soup.Spoon.X, -Soup.Spoon.Y) * 48.0;
		Ring(Spoon, 0.0, 14.0, Ink, 20);
		Ring(Spoon, 0.0, 10.5, Brick, 20);
		return;
	}
	default:
		return;
	}
}

void ARdtHUD::DrawSpring(const UHouseStateSubsystem& House, bool bDamar)
{
	const FSpringSim& Sim = House.Spring;
	const double Middle = Wide * 0.5;
	const FLinearColor Stone(FColor(74, 66, 78)), Lit(FColor(250, 200, 96));
	if (Sim.bAfloat)
	{
		// Potongan sumurnya dari samping, sama untuk keduanya: Kirana tidak bisa melihat baloknya, dan Damar tidak bisa melihat Kirana berdiri di mana.
		const double Half = 128.0, Foot = 262.0, Unit3 = Half / RdtSpring::ShaftHalf, Tallest = 176.0;
		Paper(FBox2D(FVector2D(Middle - Half - 8.0, Foot - Tallest - 8.0), FVector2D(Middle + Half + 8.0, Foot + 16.0)), Ink);
		Paper(FBox2D(FVector2D(Middle - Half, Foot - Tallest), FVector2D(Middle + Half, Foot + 8.0)), Stone);
		for (int32 Index = 0; Index < RdtSpring::Beams; ++Index)
		{
			const RdtSpring::FBeam& Beam = RdtSpring::BeamSpots[Index];
			const double High = Foot - 16.0 - (Beam.Z - Sim.Level - 38.0) * Unit3;
			if (High < Foot - Tallest + 6.0 || High > Foot - 8.0)
			{
				continue;
			}
			const double Tip = Middle + Beam.Tip * Unit3, Wall = Middle + Beam.Side * Half;
			Paper(FBox2D(FVector2D(FMath::Min(Tip, Wall), High - 6.0), FVector2D(FMath::Max(Tip, Wall), High + 6.0)), Sim.Stuck >= 0 && Sim.IsUnder(Beam) && FMath::Sin(Sim.StuckTime * (8.0 + 5.0 * Sim.StuckTime)) > 0.0 ? Cream : Sim.IsUnder(Beam) ? Brick : FLinearColor(FColor(150, 104, 62)));
		}
		const double Spot = Middle + Sim.RaftX * Unit3, Wide3 = RdtSpring::RaftHalf * Unit3;
		Paper(FBox2D(FVector2D(Middle - Half, Foot - 2.0), FVector2D(Middle + Half, Foot + 8.0)), FLinearColor(FColor(58, 150, 170)));
		// Rakitnya ikut miring di gambar selama Kirana sendirian menyeimbangkannya.
		const double Tip3 = Sim.SwellTime > 0.0 ? 9.0 * FMath::Clamp((Sim.GetSwell() + Sim.Lean) / FSpringSim::TipMost, -1.5, 1.5) : 0.0;
		Line(FVector2D(Spot - Wide3, Foot - 8.0 - Tip3), FVector2D(Spot + Wide3, Foot - 8.0 + Tip3), 10.0, FMath::Abs(Tip3) > 9.0 ? Brick : Lit);
		// Dua titik di atas rakit: hijau Damar, kuning Kirana. Rakitnya menyala dan berpanah begitu beratnya cukup.
		const double His = FMath::Clamp(Sim.Heave - Sim.Lean, -1.0, 1.0), Reach2 = Wide3 - 9.0;
		for (const bool bHim : {true, false})
		{
			const FVector2D Dot(Spot + Reach2 * (bHim ? His : FMath::Clamp(Sim.Lean, -1.0, 1.0)), Foot - (bHim ? 40.0 : 23.0));
			Ring(Dot, 0.0, 9.0, Ink, 24);
			Ring(Dot, 0.0, 6.5, bHim ? Leaf : Mustard, 24);
		}
		if (FMath::Abs(Sim.Heave) > FSpringSim::HeaveNeed)
		{
			const double Way = FMath::Sign(Sim.Heave), Tip = Spot + Way * (Wide3 + 20.0);
			Line(FVector2D(Tip - Way * 11.0, Foot - 17.0), FVector2D(Tip, Foot - 8.0), 5.0, Cream);
			Line(FVector2D(Tip - Way * 11.0, Foot + 1.0), FVector2D(Tip, Foot - 8.0), 5.0, Cream);
		}
		return;
	}
	if (Sim.bPinned && Sim.Tears < FSpringSim::RootHits)
	{
		// Tarikan Damar dan jarak ancang-ancang Kirana, dilihat keduanya: mereka harus menghitung bersama.
		if (Sim.X > 2100.0 || Sim.Tears > 0 || Sim.Tension > 0.0)
		{
			Label(TEXT("kencang"), float(Middle - 200.0), 108.0f, 17.0f, Leaf);
			DrawMeter(Middle + 20.0, 108.0, 320.0, Sim.Tension, FSpringSim::Taut, 1.0, Sim.Tension > FSpringSim::Taut ? Leaf : Mustard);
		}
		return;
	}
	if (Sim.IsChained())
	{
		Label(TEXT("roda"), float(Middle - 190.0), 108.0f, 17.0f, Mustard);
		DrawMeter(Middle + 20.0, 108.0, 320.0, Sim.GateTurn, 0.0, 0.0, Sim.IsChainTaut() ? Leaf : Brick);
		if (!Sim.IsChainTaut())
		{
			Label(TEXT("rantainya kendur"), float(Middle + 20.0), 140.0f, 17.0f, Brick);
		}
		return;
	}
	if (Sim.bPinned || !House.Damar.IsValid())
	{
		return;
	}
	// Rel dari samping: rumahnya, sejauh mana lampunya, dan Damar. Yang ungu sarang kelelawar.
	const double Y = 116.0, Reach = 235.0, Long = 1640.0;
	auto Spot = [&](double X) { return Middle - Reach + 2.0 * Reach * FMath::Clamp((X + 60.0) / Long, 0.0, 1.0); };
	Paper(FBox2D(FVector2D(Middle - Reach - 14.0, Y - 15.0), FVector2D(Middle + Reach + 14.0, Y + 15.0)), Ink);
	Paper(FBox2D(FVector2D(Middle - Reach - 8.0, Y - 9.0), FVector2D(Middle + Reach + 8.0, Y + 9.0)), FLinearColor(FColor(120, 108, 104)));
	Paper(FBox2D(FVector2D(Spot(Sim.X - Sim.GetReach()), Y - 9.0), FVector2D(Spot(Sim.X + Sim.GetReach()), Y + 9.0)), Sim.IsDark() ? FLinearColor(FColor(84, 74, 88)) : Lit);
	for (const RdtSpring::FRoost& Roost : RdtSpring::RoostSpots)
	{
		// Sarangnya baru tergambar sesudah pernah tersorot.
		if (Roost.From < Sim.Seen && !Sim.bDocked)
		{
			Paper(FBox2D(FVector2D(Spot(Roost.From), Y - 9.0), FVector2D(Spot(Roost.To), Y + 9.0)), FLinearColor(FColor(44, 34, 60)));
			const FVector2D Bat((Spot(Roost.From) + Spot(Roost.To)) * 0.5, Y);
			Line(Bat + FVector2D(-10.0, -3.0), Bat + FVector2D(0.0, 3.0), 3.5, Cream);
			Line(Bat + FVector2D(10.0, -3.0), Bat + FVector2D(0.0, 3.0), 3.5, Cream);
		}
	}
	const FVector2D Home(Spot(Sim.X), Y - 26.0);
	Paper(FBox2D(Home - FVector2D(11.0, 4.0), Home + FVector2D(11.0, 11.0)), Brick);
	Line(Home + FVector2D(-15.0, -3.0), Home + FVector2D(0.0, -14.0), 5.0, Cream);
	Line(Home + FVector2D(15.0, -3.0), Home + FVector2D(0.0, -14.0), 5.0, Cream);
	const FVector2D Him(Spot(House.Damar->GetActorLocation().X - UHouseStateSubsystem::SpringOrigin.X), Y);
	const double Shake = Sim.Fear > 0.05 ? 3.0 * Sim.Fear * FMath::Sin(Now * 38.0) : 0.0;
	Ring(Him + FVector2D(Shake, 0.0), 0.0, 11.0, Ink, 24);
	Ring(Him + FVector2D(Shake, 0.0), 0.0, 8.0, Sim.Fear > 0.05 ? Brick : Leaf, 24);
}

void ARdtHUD::DrawTitip(const UHouseStateSubsystem& House, bool bDamar)
{
	const FTitipSim& Sim = House.Titip;
	const ARdtTitip* Titip = ARdtTitip::Find(GetWorld());
	if (!Titip || Sim.bDone)
	{
		return;
	}
	const double Middle = Wide * 0.5, Y = 108.0;
	const float Beat = 1.0f + 0.06f * FMath::Sin(Now * 14.0);
	if (Sim.Where == ETitip::Plank && House.bPeeking)
	{
		const bool bAim = Titip->IsAimed(), bSlide = Titip->WillSlide();
		if (!Sim.bMoving)
		{
			// Hanya di percobaan awal. Sesudah itu lingkaran di bangkunya sudah cukup bercerita.
			const FString Tip = bAim ? (bDamar ? TEXT("Pas! Tahan di situ") : TEXT("Pas! Lepas barangnya")) : bDamar ? (bSlide ? TEXT("kurangi miringnya") : TEXT("miringkan ke kanan")) : TEXT("tahan dulu");
			if (const float Seen = Teach(Tip, 5.0); Seen > 0.01f)
			{
				Label(Tip, float(Middle), float(Y), bAim ? 26.0f * Beat : 19.0f, bAim ? Leaf : Cream, Seen);
			}
		}
		if (Sim.Now == FTitipSim::Rantang && Sim.Wobble > 0.02)
		{
			Label(TEXT("oleng"), float(Middle - 160.0), float(Y + 44.0), 17.0f, Brick);
			DrawMeter(Middle + 20.0, Y + 44.0, 240.0, Sim.Wobble, 0.0, 0.0, Sim.Wobble > 0.6 ? Brick : Mustard);
		}
		return;
	}
	if (Sim.Where != ETitip::Sky)
	{
		return;
	}
	const bool bReady = Sim.Power >= FTitipSim::Enough;
	const bool bJump = Sim.JumpAge < FTitipSim::Late && House.Damar.IsValid() && !House.Damar->IsOnGround();
	if (bDamar)
	{
		if (Titip->LastBank >= 2 && Sim.Mud < 0.0)
		{
			Label(TEXT("benang"), float(Middle - 178.0), float(Y), 17.0f, bReady ? Leaf : Cream);
			DrawMeter(Middle + 20.0, Y, 280.0, Sim.Power, FTitipSim::Enough, 1.0, bReady ? Leaf : Mustard);
			if (bReady && House.Damar->IsOnGround() && Teach(TEXT("kencang! lompat"), 7.0) > 0.01f)
			{
				Label(TEXT("kencang! lompat"), float(Middle + 20.0), float(Y + 33.0), 19.0f * Beat, Leaf);
			}
		}
		return;
	}
	if (House.Kirana.IsValid() && House.Kirana->GetPerch() < 1.0)
	{
		return;
	}
	// Busur langit: hijau di tengah angin, dan layangannya jarum penunjuknya.
	const double Reach = 190.0, Good = Reach * FTitipSim::Good / FTitipSim::Edge, Spot = Middle + Reach * FMath::Clamp(Sim.S / FTitipSim::Edge, -1.0, 1.0);
	Paper(FBox2D(FVector2D(Middle - Reach - 6.0, Y - 15.0), FVector2D(Middle + Reach + 6.0, Y + 15.0)), Ink);
	Paper(FBox2D(FVector2D(Middle - Reach, Y - 9.0), FVector2D(Middle + Reach, Y + 9.0)), FLinearColor(Brick.R * 0.5f, Brick.G * 0.5f, Brick.B * 0.5f));
	Paper(FBox2D(FVector2D(Middle - Good, Y - 9.0), FVector2D(Middle + Good, Y + 9.0)), Leaf);
	const bool bSafe = FMath::Abs(Sim.S) < FTitipSim::Good;
	const FVector2D Tip(Spot, Y - 1.0);
	for (const TPair<double, FLinearColor>& Layer : {TPair<double, FLinearColor>(17.0, Ink), TPair<double, FLinearColor>(12.0, bSafe ? Cream : Mustard)})
	{
		// Bentuk layangannya: wajik.
		Ring(Tip, 0.0, Layer.Key, Layer.Value, 4);
	}
	DrawMeter(Middle, Y + 36.0, 2.0 * Reach, Sim.Power, FTitipSim::Enough, 1.0, bReady ? Leaf : Mustard);
	if (bJump && bReady && Teach(TEXT("SEKARANG!"), 2.5) > 0.01f)
	{
		Label(TEXT("SEKARANG!"), float(Middle), float(Y + 80.0), 36.0f * Beat, Leaf);
	}
	else if (Sim.Stall > 0.0)
	{
		Label(TEXT("nukik..."), float(Middle), float(Y + 74.0), 19.0f, Brick);
	}
	else if (bReady && Sim.Mud < 0.0 && Titip->LastBank >= 2 && Teach(TEXT("kencang! tunggu Damar lompat"), 7.0) > 0.01f)
	{
		Label(TEXT("kencang! tunggu Damar lompat"), float(Middle), float(Y + 74.0), 19.0f, Leaf);
	}
}

void ARdtHUD::PhotoKeys(int32 Who, std::initializer_list<const TCHAR*> Marks, float X, float Y, float Knob, float Alpha)
{
	const bool bPad = RdtKeys::UsesPad(Who == 0);
	TArray<FGlyph> Row;
	for (const TCHAR* Mark : Marks)
	{
		Row.Append(Mark[0] == TEXT('{') ? GetMark(Mark, Who == 0, bPad) : GetGlyphs(FString(Mark), bPad));
	}
	DrawGlyphs(Row, X - GlyphWidth(Row, Knob) * 0.5f, Y, Knob, Alpha);
}

void ARdtHUD::DrawInvite(bool bDamar)
{
	const ARdtGameMode* Game = GetWorld()->GetAuthGameMode<ARdtGameMode>();
	if (!Game->IsAsking())
	{
		return;
	}
	const int32 Who = bDamar ? 0 : 1;
	const float Middle = Wide * 0.5f, Y = 640.0f;
	const TCHAR* Friend = bDamar ? TEXT("Kirana") : TEXT("Damar");
	const FString Text = Game->HasAgreed(Who) ? FString::Printf(TEXT("nunggu %s mau foto..."), Friend)
		: Game->HasAgreed(1 - Who) ? FString::Printf(TEXT("%s ngajak foto bareng!"), Friend) : FString(TEXT("Foto bareng, yuk!"));
	Label(Text, Middle, Y, 23.0f, Game->HasAgreed(Who) ? Leaf : Brick);
	// Sisa waktunya, supaya jelas ajakan yang didiamkan akan hilang sendiri.
	const double Half = 90.0 * Game->GetAskLeft();
	Paper(FBox2D(FVector2D(Middle - 90.0, Y + 27.0), FVector2D(Middle + 90.0, Y + 32.0)), FLinearColor(0.02f, 0.01f, 0.008f, 0.45f));
	Paper(FBox2D(FVector2D(Middle - Half, Y + 27.0), FVector2D(Middle + Half, Y + 32.0)), Cream);
}

void ARdtHUD::DrawPhotoGame(const FRdtPhoto& Photo)
{
	const FPhotoSim& Sim = Photo.GetSim();
	const float Middle = Wide * 0.5f, Out = FMath::Min(500.0f, Middle - 170.0f), Low = Tall - 174.0f;
	const bool bCatch = Photo.GetStage() == FRdtPhoto::EStage::Catch;
	const ERound Round = ERound(Sim.Round);
	auto Pose = [](EPose One) { return FString(FRdtPhoto::GetPoseName(One)); };

	for (int32 Index = 0; Index < FPhotoSim::Rounds; ++Index)
	{
		// Satu hati untuk tiap ronde yang kompak.
		const bool bDone = !bCatch && (Index < Sim.Round || (Index == Sim.Round && Sim.bSnap)), bGot = bDone && Sim.bMatched[Index];
		const float Pop = bGot && Index == Sim.Round ? 1.0f + 0.7f * FMath::Exp(-5.0f * float(FMath::Max(0.0, Photo.GetCheer()))) : 1.0f;
		const float Half = (Index == Sim.Round && !bCatch && !bDone ? 21.0f + 2.0f * FMath::Sin(Now * 6.0) : 19.0f) * Pop;
		const FVector2D At(Middle + (Index - 1.5f) * 54.0f, 132.0f);
		Picture(TEXT("Hati"), FBox2D(At - FVector2D(Half, Half), At + FVector2D(Half, Half)), bGot ? FLinearColor(FColor(226, 62, 58)) : FLinearColor(0.05f, 0.03f, 0.025f, bDone ? 0.75f : 0.4f));
	}

	if (bCatch)
	{
		Center(TEXT("Kirana lompat, Damar tangkap!"), Middle, 66.0f, 44.0f, Cream);
		if (Photo.GetStageTime() < 6.5)
		{
			Center(TEXT("Kamera Kakek pilih-pilih: makin kompak, makin sama besar fotonya"), Middle, 188.0f, 26.0f, Faded(Cream, 0.9f - 0.9f * FMath::SmoothStep(5.8f, 6.5f, float(Photo.GetStageTime()))));
		}
		PhotoName(0, TEXT("geser tangan"), Middle - Out, Low, Cream);
		PhotoKeys(0, {TEXT("{Panah}")}, Middle - Out, Tall - 112.0f, 46.0f);
		PhotoName(1, TEXT("jalan, lompat"), Middle + Out, Low, Cream);
		PhotoKeys(1, {TEXT("{AD}"), TEXT("{Spasi}")}, Middle + Out, Tall - 112.0f, 46.0f, Sim.Drop < 0.0 ? 1.0f : 0.4f);
		if (Sim.bCaught || Sim.bMissed)
		{
			Felt(Sim.bCaught ? TEXT("HAP!") : TEXT("Ups, meleset!"), Middle, 330.0f, Sim.bCaught ? 130.0f : 84.0f, Sim.bCaught ? Leaf : Brick, Sim.Since);
		}
		return;
	}

	const bool bCheer = Photo.GetCheer() >= 0.0, bJump = Round == ERound::Jump;
	const FString Task = Round == ERound::Same ? TEXT("Gaya kembar: ") + Pose(Sim.Wanted[0]) + TEXT("!") : Round == ERound::Own ? FString(TEXT("Bisikin gayanya ke temanmu!"))
		: Round == ERound::Swap ? FString(TEXT("Tukar! Tiru gaya temanmu di foto tadi")) : FString(TEXT("Lompat bareng pas dihitung!"));
	Center(Task, Middle, 66.0f, 44.0f, Cream);
	for (int32 Who = 0; Who < 2; ++Who)
	{
		const float X = Middle + (Who ? Out : -Out);
		// Di ronde bisikan dan tukar, benar tidaknya baru ketahuan di fotonya. Kalau tidak, tinggal putar sampai hijau.
		const bool bTold = (Round == ERound::Same || bJump) && Sim.IsReady(Who);
		if (Round == ERound::Own && !bCheer)
		{
			// Pesannya sengaja ada di sisi yang salah, jadi keduanya harus bicara.
			Center(FString(Who ? TEXT("suruh Damar: ") : TEXT("suruh Kirana: ")) + Pose(Sim.Wanted[1 - Who]), X, Low - 104.0f, 33.0f, FLinearColor(FColor(255, 222, 138)));
		}
		PhotoName(Who, bJump && !bTold ? FString(TEXT("siap-siap")) : Pose(Sim.Hops[Who] >= 0.0 ? EPose::Lompat : Sim.Poses[Who]), X, Low, bTold ? FLinearColor(FColor(150, 226, 150)) : Cream);
		if (bJump)
		{
			PhotoKeys(Who, {Who ? TEXT("{Spasi}") : TEXT("{Enter}")}, X, Tall - 112.0f, Sim.GetCount() > 0 && !bTold ? 54.0f + 4.0f * FMath::Sin(Now * 14.0) : 46.0f, Sim.GetCount() > 0 && !bTold ? 1.0f : 0.45f);
		}
		else
		{
			PhotoKeys(Who, {Who ? TEXT("{AD}") : TEXT("{Panah}")}, X, Tall - 112.0f, 46.0f, bCheer ? 0.4f : 1.0f);
		}
	}
	if (const int32 Count = Sim.GetCount(); Count > 0)
	{
		const float Beat = FMath::Frac(float(Count - Sim.GetLeft() / 0.7));
		Felt(FString::FromInt(Count), Middle, 262.0f, 150.0f + 50.0f * FMath::Exp(-6.0f * Beat), Brick, 9.0);
	}
	if (Photo.GetCheer() > 0.25)
	{
		const bool bGot = Sim.bMatched[Sim.Round];
		const TCHAR* Missed[] = {TEXT("Yah, nggak kembar!"), TEXT("Lho, kok gitu!"), TEXT("Ketuker lagi!"), TEXT("Nggak bareng!")};
		Felt(bGot ? TEXT("KOMPAK!") : Missed[Sim.Round], Middle, 262.0f, bGot ? 118.0f : 80.0f, bGot ? Leaf : Brick, Photo.GetCheer() - 0.25);
		if (bGot && Sim.Score <= 3)
		{
			Center(Sim.Score == 3 ? TEXT("Sekarang sama besar!") : TEXT("Kirana makin besar!"), Middle, 358.0f, 34.0f, Cream);
		}
		else if (!bGot && (Round == ERound::Own || Round == ERound::Swap))
		{
			Center(TEXT("harusnya Damar ") + Pose(Sim.Wanted[0]) + TEXT(", Kirana ") + Pose(Sim.Wanted[1]), Middle, 346.0f, 31.0f, Cream);
		}
	}
}

void ARdtHUD::DrawPhoto(FRdtPhoto& Photo)
{
	if (Photo.IsCapturing())
	{
		return;
	}
	const ARdtGameMode* Game = GetWorld()->GetAuthGameMode<ARdtGameMode>();
	const float Middle = Wide * 0.5f;
	if (Photo.GetStage() == FRdtPhoto::EStage::Strip)
	{
		Paper(FBox2D(FVector2D(0.0, 0.0), FVector2D(Wide, double(Tall))), FLinearColor(0.02f, 0.01f, 0.008f, 0.72f));
		// Strip photobooth: empat gambar bertumpuk, tulisan, dan tanggal.
		constexpr float PictureWide = 300.0f, PictureHigh = 200.0f, Edge = 16.0f, Foot = 96.0f;
		const float Rise = Spring(Photo.GetStageTime(), 7.0);
		const float Width = PictureWide + Edge * 2.0f, Height = 4.0f * (PictureHigh + Edge) + Edge + Foot;
		const float Left = Middle - Width * 0.5f, Top = 34.0f + (1.0f - Rise) * 900.0f;
		Paper(FBox2D(FVector2D(Left + 9.0, Top + 12.0), FVector2D(Left + Width + 9.0, Top + Height + 12.0)), FLinearColor(0.0f, 0.0f, 0.0f, 0.4f));
		Paper(FBox2D(FVector2D(Left, Top), FVector2D(Left + Width, Top + Height)), Cream);
		for (int32 Index = 0; Index < Game->Photos.Num(); ++Index)
		{
			if (UTexture2D* Taken = Game->Photos[Index]; Taken && Taken->GetResource())
			{
				const FVector2D Corner(Left + Edge, Top + Edge + Index * (PictureHigh + Edge));
				FCanvasTileItem Tile(Corner * Unit, Taken->GetResource(), FVector2D(PictureWide, PictureHigh) * Unit, FLinearColor::White);
				Tile.BlendMode = SE_BLEND_Opaque;
				Canvas->DrawItem(Tile);
			}
		}
		const int32 Score = Photo.GetSim().Score;
		const FString Name = TEXT("Gendong Rumah"), Date = FDateTime::Now().ToString(TEXT("%d.%m.%Y"));
		const float Line = Top + Height - Foot;
		Write(Name, Middle - Measure(Name, Bold, 31.0f) * 0.5f, Line + 8.0f, Bold, 31.0f, Brick);
		Write(Date, Middle - Measure(Date, Plain, 21.0f) * 0.5f, Line + 50.0f, Plain, 21.0f, Ink);
		// Dua hati di tiap sisi tanggal. Setelah permainan, yang merah sebanyak ronde yang kompak.
		for (int32 Index = 0; Index < FPhotoSim::Rounds; ++Index)
		{
			const FVector2D At(Middle + (Index < 2 ? -132.0f + 36.0f * Index : 96.0f + 36.0f * (Index - 2)), Line + 62.0f);
			const bool bRed = !Photo.HasScore() || Index < Score;
			Picture(TEXT("Hati"), FBox2D(At - FVector2D(14.0, 14.0), At + FVector2D(14.0, 14.0)), bRed ? FLinearColor(FColor(226, 62, 58)) : FLinearColor(FColor(196, 178, 150)));
		}
		Photo.StripArea = Rise > 0.995f ? FBox2D(FVector2D(Left, Top) * Unit, FVector2D(Left + Width, Top + Height) * Unit) : FBox2D(ForceInit);
		if (Photo.HasScore())
		{
			const TCHAR* Words[] = {TEXT("Berantakan, tapi lucu"), TEXT("Masih suka maunya sendiri"), TEXT("Lumayan, mulai nyambung"), TEXT("Nyaris sempurna!"), TEXT("Kakak-adik paling kompak sekampung")};
			Felt(FString::Printf(TEXT("KOMPAK %d/%d"), Score, FPhotoSim::Rounds), Middle - 440.0f, 430.0f, 62.0f, Mustard, Photo.GetStageTime() - 0.7);
			if (Photo.GetStageTime() > 1.2)
			{
				Center(Words[FMath::Clamp(Score, 0, 4)], Middle - 440.0f, 512.0f, 28.0f, Cream);
			}
		}
		if (Photo.IsSaved())
		{
			Center(TEXT("tersimpan di Saved/Foto"), Middle + 440.0f, 500.0f, 26.0f, Faded(Cream, 0.75f));
			DrawKeys({{TEXT("Enter"), Photo.HasScore() ? TEXT("main lagi") : TEXT("foto lagi")}, {TEXT("Kiri Kanan"), TEXT("gaya bebas")}, {TEXT("F"), TEXT("selesai")}}, Tall - 36.0f, 40.0f, 1.0f);
		}
	}
	else
	{
		// Bingkai pencari gambar: hanya bagian di dalamnya yang ikut tercetak.
		const float High = Tall, Frame = High * 1.5f, Side = FMath::Max(0.0f, (Wide - Frame) * 0.5f);
		Paper(FBox2D(FVector2D(0.0, 0.0), FVector2D(Side, High)), FLinearColor(0.02f, 0.01f, 0.008f, 0.6f));
		Paper(FBox2D(FVector2D(Wide - Side, 0.0), FVector2D(Wide, High)), FLinearColor(0.02f, 0.01f, 0.008f, 0.6f));
		// Tepi atas dan bawahnya menggelap pelan-pelan, jadi tulisannya terbaca tanpa kotak.
		constexpr int32 Strips = 40;
		for (int32 Index = 0; Index < Strips; ++Index)
		{
			const float Deep = 280.0f / Strips, Dark = 0.62f * FMath::Square(1.0f - float(Index) / Strips);
			Paper(FBox2D(FVector2D(0.0, Index * Deep), FVector2D(Wide, (Index + 1) * Deep)), FLinearColor(0.02f, 0.01f, 0.008f, Dark));
			Paper(FBox2D(FVector2D(0.0, High - (Index + 1) * Deep), FVector2D(Wide, High - Index * Deep)), FLinearColor(0.02f, 0.01f, 0.008f, Dark));
		}
		if (Photo.IsGame())
		{
			DrawPhotoGame(Photo);
		}
		else if (const int32 Count = Photo.GetCount(); Count > 0)
		{
			const float Beat = FMath::Frac(float(Photo.GetStageTime()) / 0.7f);
			Felt(FString::FromInt(Count), Middle, 250.0f, 190.0f + 60.0f * FMath::Exp(-6.0f * Beat), Brick, 9.0);
		}
		if (Photo.GetStage() == FRdtPhoto::EStage::Posing)
		{
			Center(Photo.GetBackdrop().Name, Middle, 66.0f, 44.0f, Cream);
			int32 Open = 0;
			for (int32 Index = 0; Index < FRdtBackdrop::All().Num(); ++Index)
			{
				Open += Photo.IsOpen(Index) ? 1 : 0;
			}
			if (Open < FRdtBackdrop::All().Num())
			{
				Label(FString::Printf(TEXT("tempat foto %d dari %d, sisanya ada di kancing hati"), Open, FRdtBackdrop::All().Num()), Middle, 118.0f, 25.0f, Faded(Cream, 0.8f));
			}
			DrawKeys({{TEXT("Atas Bawah"), TEXT("tempat")}, {TEXT("Enter"), TEXT("jepret 4 kali")}, {TEXT("F"), TEXT("kembali")}}, Tall - 36.0f, 40.0f, 1.0f);
		}
		for (int32 Who = 0; Who < 2 && !Photo.IsGame(); ++Who)
		{
			const float X = Middle + (Who ? 470.0f : -470.0f);
			PhotoName(Who, FRdtPhoto::GetPoseName(Photo.GetPose(Who)), X, Tall - 174.0f, Cream);
			PhotoKeys(Who, {Who ? TEXT("{AD}") : TEXT("{Panah}")}, X, Tall - 114.0f, 46.0f);
		}
		if (!Photo.IsGame() && Photo.GetStage() != FRdtPhoto::EStage::Posing)
		{
			Center(FString::Printf(TEXT("%d dari %d"), Photo.GetTaken(), FRdtPhoto::Shots), Middle, 66.0f, 34.0f, Cream);
		}
	}
	if (Photo.GetFlash() > 0.0f)
	{
		Paper(FBox2D(FVector2D(0.0, 0.0), FVector2D(Wide, double(Tall))), FLinearColor(1.0f, 0.97f, 0.9f, Photo.GetFlash()));
	}
}

void ARdtHUD::Center(const FString& Text, float X, float CenterY, float Size, const FLinearColor& Color)
{
	Shade(Text, X - Measure(Text, Bold, Size) * 0.5f, CenterY, Bold, Size, Color);
}

void ARdtHUD::PhotoName(int32 Who, const FString& Does, float X, float CenterY, const FLinearColor& Color)
{
	// Nama kecil di atas, gayanya besar di bawahnya, lalu tombolnya.
	Center(Who ? TEXT("Kirana") : TEXT("Damar"), X, CenterY - 40.0f, 25.0f, Who ? FLinearColor(FColor(255, 222, 138)) : FLinearColor(FColor(150, 198, 240)));
	Center(Does, X, CenterY, 38.0f, Color);
}

void ARdtHUD::Shade(const FString& Text, float X, float CenterY, const TCHAR* Style, float Size, const FLinearColor& Color)
{
	const float Top = CenterY - Size * 0.68f;
	Write(Text, X + Size * 0.035f, Top + Size * 0.06f, Style, Size, FLinearColor(0.02f, 0.01f, 0.005f, 0.8f * Color.A));
	Write(Text, X, Top, Style, Size, Color);
}

void ARdtHUD::DrawScene(const FRdtScene& Scene)
{
	const FLinearColor Black(0.004f, 0.002f, 0.001f, 1.0f);
	if (const float Dark = Scene.GetDark(); Dark > 0.0f)
	{
		Paper(FBox2D(FVector2D(0.0, 0.0), FVector2D(Wide, double(Tall))), Black.CopyWithNewOpacity(Dark));
	}
	const float Bar = 118.0f * FMath::SmoothStep(0.0f, 0.5f, float(Scene.GetAge()));
	Paper(FBox2D(FVector2D(0.0, 0.0), FVector2D(Wide, Bar)), Black);
	Paper(FBox2D(FVector2D(0.0, Tall - Bar), FVector2D(Wide, Tall)), Black);

	const FRdtShot& Shot = Scene.GetShot();
	if (Shot.Card)
	{
		const double Age = Scene.GetShotTime() - 0.35;
		const float Out = FMath::Clamp(float(Shot.Length - Scene.GetShotTime()) * 4.0f, 0.0f, 1.0f);
		// Kalau orangnya juga bicara, namanya naik ke atas kotak dialog.
		const float Up = Shot.Lines.Num() > 0 ? 142.0f : 0.0f;
		Felt(Shot.Card, Wide * 0.5f, Tall - 320.0f - Up, 190.0f, Mustard, Age, Out);
		Label(Shot.CardNote, Wide * 0.5f, Tall - 184.0f - Up, 40.0f, Brick, Out * FMath::Clamp(float(Age - 0.5) * 3.0f, 0.0f, 1.0f));
	}

	DrawTalk();
	const float Hold = float(Scene.GetHold());
	const float Hint = FMath::Max(Hold > 0.0f ? 1.0f : 0.0f, FMath::Clamp(5.5f - float(Scene.GetAge()), 0.0f, 0.85f));
	if (Hint > 0.0f && !GetOwningPawn()->IsA<AKiranaCharacter>())
	{
		const FString Text = RdtKeys::Fill(TEXT("tahan {Lewati} buat melewati"));
		const float X = Wide - 40.0f - Measure(Text, Plain, 24.0f);
		Shade(Text, X, 58.0f, Plain, 24.0f, Faded(Cream, Hint));
		Paper(FBox2D(FVector2D(X, 82.0), FVector2D(X + (Wide - 40.0f - X) * FMath::Min(1.0f, Hold), 88.0)), Mustard);
	}
}

float ARdtHUD::Fade(double Start, double Length) const
{
	const double Time = Now - Start;
	return FMath::Clamp(FMath::Min(Time, Length - Time) / 0.6, 0.0, 1.0);
}

void ARdtHUD::CurveArrow(const FVector2D& Center, double Radius, double From, double Sweep, double Width, const FLinearColor& Color)
{
	const auto Out = [](double Angle) { return FVector2D(FMath::Cos(Angle), -FMath::Sin(Angle)); };
	const auto Tri = [&](const FVector2D& A, const FVector2D& B, const FVector2D& C)
	{
		// Yang menghadap ke belakang tidak digambar, jadi urutan sudutnya disamakan dulu.
		const bool bTurned = ((B - A) ^ (C - A)) < 0.0;
		FCanvasTriangleItem Item(A * Unit, (bTurned ? C : B) * Unit, (bTurned ? B : C) * Unit, GWhiteTexture);
		Item.SetColor(Color);
		Item.BlendMode = SE_BLEND_Translucent;
		Canvas->DrawItem(Item);
	};
	constexpr int32 Bits = 14;
	const double Inner = Radius - Width * 0.5, Outer = Radius + Width * 0.5;
	for (int32 Bit = 0; Bit < Bits; ++Bit)
	{
		const FVector2D A = Out(From + Sweep * Bit / Bits), B = Out(From + Sweep * (Bit + 1) / Bits);
		Tri(Center + A * Inner, Center + A * Outer, Center + B * Outer);
		Tri(Center + A * Inner, Center + B * Outer, Center + B * Inner);
	}
	const double End = From + Sweep;
	Tri(Center + Out(End) * (Radius - Width * 1.5), Center + Out(End) * (Radius + Width * 1.5), Center + Out(End + FMath::Sign(Sweep) * Width * 2.4 / Radius) * Radius);
}

void ARdtHUD::Star(const FVector2D& Center, double Radius, double Turn, const FLinearColor& Color)
{
	for (int32 Point = 0; Point < 5; ++Point)
	{
		const double Way = Turn + Point * UE_DOUBLE_PI * 0.4;
		FVector2D Corners[3] = {Center + FVector2D(FMath::Cos(Way), FMath::Sin(Way)) * Radius, Center + FVector2D(FMath::Cos(Way + 1.7), FMath::Sin(Way + 1.7)) * Radius * 0.52, Center + FVector2D(FMath::Cos(Way - 1.7), FMath::Sin(Way - 1.7)) * Radius * 0.52};
		FCanvasTriangleItem Item(Corners[0] * Unit, Corners[1] * Unit, Corners[2] * Unit, GWhiteTexture);
		Item.SetColor(Color);
		Item.BlendMode = SE_BLEND_Translucent;
		Canvas->DrawItem(Item);
	}
}

void ARdtHUD::DrawOut(const ARdtCharacter& Person, const ARdtCharacter& Other)
{
	const bool bKirana = Person.IsA<AKiranaCharacter>();
	const FVector2D Middle(Wide * 0.5, 470.0);
	if (const double Shut = Person.GetShut(); Shut > 0.0)
	{
		// Lubang berjahit yang mengecil sampai tertutup, lalu membuka lagi.
		const double Hole = 1150.0 * FMath::Square(1.0 - Shut);
		const FLinearColor Cloth = bKirana ? Brick : Denim;
		Ring(Middle, Hole, 6000.0, Cloth, 96);
		if (Hole > 30.0)
		{
			for (int32 Index = 0; Index < 40; ++Index)
			{
				const FVector2D Way = FVector2D(1.0, 0.0).GetRotated(Index * 9.0);
				const FVector2D From = Middle + Way * (Hole + 20.0);
				Line(From, From + Way.GetRotated(90.0) * Hole * 0.07, 5.0, Cream);
			}
		}
	}
	if (Person.GetOut() == EOut::Dizzy && Person.GetHurtBy() == EHurt::Claw && Person.GetOutTime() < 0.9)
	{
		// Bekas cakar Oyen: tiga goresan yang tertarik cepat, lalu pudar.
		const float Drawn = FMath::SmoothStep(0.0f, 0.12f, float(Person.GetOutTime())), Left = 1.0f - FMath::SmoothStep(0.45f, 0.9f, float(Person.GetOutTime()));
		for (int32 Index = -1; Index <= 1; ++Index)
		{
			const FVector2D From = Middle + FVector2D(150.0 + 74.0 * Index, -190.0 + 24.0 * Index), To = From + FVector2D(-230.0, 330.0) * Drawn;
			Line(From, To, 15.0, FLinearColor(0.12f, 0.02f, 0.01f, 0.8f * Left));
			Line(From, To, 7.0, Brick.CopyWithNewOpacity(Left));
		}
	}
	if (Person.SeesStars() && Person.GetShut() < 0.6)
	{
		// Bintang berputar di atas kepalanya: yang di belakang lebih kecil dan digambar redup.
		const FVector Head = Project(Person.GetActorLocation() + FVector(0.0, 0.0, Person.GetOut() == EOut::Faint ? 48.0 : 78.0));
		if (Head.Z > 0.0)
		{
			const FVector2D Spot = FVector2D(Head) / Unit;
			for (int32 Index = 0; Index < 5; ++Index)
			{
				const double Turn = Now * 4.6 + Index * UE_DOUBLE_PI * 0.4, Near = 0.5 + 0.5 * FMath::Sin(Turn), Half = 9.0 + 7.0 * Near;
				const FVector2D At = Spot + FVector2D(62.0 * FMath::Cos(Turn), 17.0 * FMath::Sin(Turn));
				Star(At, Half, Now * 2.0 + Index, FLinearColor(FColor(255, 205, 70)).CopyWithNewOpacity(0.45f + 0.55f * float(Near)));
			}
		}
	}
	if (Person.GetOut() != EOut::None && (Person.GetShut() >= 1.0 || Person.GetOut() == EOut::Squash || Person.GetOut() == EOut::Dizzy || Person.GetOut() == EOut::Faint))
	{
		// Hatinya terisi dari bawah. Tiap tekanan membuatnya berdetak.
		const bool bCovered = Person.GetShut() >= 1.0;
		const double Beat = 1.0 + 0.22 * FMath::Exp(-9.0 * Person.GetMashTime()) + 0.03 * FMath::Sin(Now * 9.0);
		const double Half = (bCovered ? 82.0 : 40.0) * Beat;
		const FVector2D Spot(Middle.X, bCovered ? 440.0 : 230.0);
		const FVector2D Edge(7.0, 7.0), Size(Half, Half);
		Picture(TEXT("Hati"), FBox2D(Spot - Size - Edge, Spot + Size + Edge), Cream);
		Picture(TEXT("Hati"), FBox2D(Spot - Size, Spot + Size), FLinearColor(0.16f, 0.10f, 0.08f));
		if (const TObjectPtr<UTexture2D>* Found = Pictures.Find(TEXT("Hati")); Found && *Found)
		{
			const FVector2D Full((*Found)->GetSizeX(), (*Found)->GetSizeY());
			const double Empty = 1.0 - Person.GetHeal();
			Picture(TEXT("Hati"), FBox2D(FVector2D(Spot.X - Half, Spot.Y - Half + 2.0 * Half * Empty), Spot + Size), FBox2D(FVector2D(0.0, Full.Y * Empty), Full), FLinearColor(FColor(226, 62, 58)));
		}
		const ARdtGameMode* Mode = GetWorld()->GetAuthGameMode<ARdtGameMode>();
		if (Mode && Mode->GetBothDown() >= 0.0)
		{
			Label(TEXT("Ulang bareng"), Wide * 0.5f, float(Spot.Y + Half + 62.0), 34.0f, Brick);
		}
		else
		{
			// Tombolnya hanya muncul selama pemainnya diam. Sesudah ia memencet, hatinya sendiri yang berbicara.
			if (Person.GetMashTime() > 1.2)
			{
				DrawKeys({{bKirana ? TEXT("{Spasi}") : TEXT("{Enter}"), TEXT("")}}, float(Spot.Y + Half + 46.0), bCovered ? 46.0f : 36.0f, 1.0f);
			}
		}
	}
}

void ARdtHUD::DrawHUD()
{
	Super::DrawHUD();
	DrawAll();
	const ARdtGameMode* Game = GetWorld()->GetAuthGameMode<ARdtGameMode>();
	if (Game && Canvas && Game->GetVeil() > 0.0)
	{
		Unit = FMath::Max(0.01f, float(Unit));
		Paper(FBox2D(FVector2D::ZeroVector, FVector2D(Canvas->ClipX, Canvas->ClipY) / Unit), FLinearColor(Ink.R * 0.4f, Ink.G * 0.4f, Ink.B * 0.4f, Game->GetVeil()));
	}
}

void ARdtHUD::DrawAll()
{

	const ARdtGameMode* Game = GetWorld()->GetAuthGameMode<ARdtGameMode>();
	const APawn* Person = GetOwningPawn();
	if (!Game || !Person || !Canvas || !Letters || !FSlateApplication::IsInitialized() || !FApp::CanEverRender())
	{
		return;
	}
	// Layar tinggi (4:3, 16:10, atau jendela yang ditarik sempit) mengecilkan semuanya, supaya lebarnya selalu cukup.
	// Tall ikut bertambah, dan yang menempel di bawah layar dihitung dari situ.
	FVector2D Screen(Canvas->ClipX, Canvas->ClipY);
	if (GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->GetViewportSize(Screen);
	}
	ScreenWide = FMath::Max(Canvas->ClipX, float(Screen.X));
	bWhole = Canvas->ClipX > Screen.X * 0.75;
	Unit = FMath::Min(Canvas->ClipY / 1080.0f, Canvas->ClipX / (bWhole ? 1720.0f : 860.0f));
	Wide = Canvas->ClipX / Unit;
	Tall = Canvas->ClipY / Unit;
	Now = GetWorld()->GetTimeSeconds();

	if (Game->GetMenu().IsOpen())
	{
		DrawMenu(Game->GetMenu(), Game->IsAlbumOpen());
		return;
	}
	if (Game->IsAlbumOpen())
	{
		DrawAlbum();
		return;
	}
	if (const FRdtScene* Scene = Game->GetScene())
	{
		DrawScene(*Scene);
		return;
	}
	if (FRdtPhoto* Photo = Game->GetPhoto())
	{
		DrawPhoto(*Photo);
		return;
	}
	if (Game->IsFinished())
	{
		DrawEnding();
		return;
	}

	const AKiranaCharacter* Kirana = Cast<AKiranaCharacter>(Person);
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();

	// Judul dan nama pemain hanya muncul di awal.
	PlayStart = PlayStart < 0.0 ? Now : PlayStart;
	const FRdtStory* Story = Game->GetStory();
	const bool bQuiet = Story && Story->IsQuiet();
	const float Opening = Fade(PlayStart + 0.3, FRdtStory::NameLong - 0.3);
	if (Opening > 0.0f)
	{
		Felt(Kirana ? TEXT("Kirana") : TEXT("Damar"), Wide * 0.5f, 120.0f, 80.0f, Kirana ? Mustard : Denim, Now - PlayStart - 0.3, Opening);
	}

	if (Kirana && House->Lamps.bPeer)
	{
		DrawPeer(*House);
	}
	else if (!Kirana && House->Beat == EStoryBeat::Balai && House->bSeated && !House->bScene && House->Balai.Arm < 0.98)
	{
		// Sisa tenaga lengannya. Hilang sendiri kalau sudah pulih.
		DrawMeter(Wide * 0.5, Tall - 330.0, 260.0, House->Balai.Arm, 0.0, 0.0, House->Balai.bSpent ? FLinearColor(FColor(196, 78, 52)) : Mustard);
	}
	else if (Kirana && House->IsAtLamp() && !Kirana->IsDown() && !House->bScene)
	{
		DrawLamp(*House);
	}
	else if (Kirana && House->Mend.bScope)
	{
		DrawScope(*House);
	}
	else if (!Kirana)
	{
		DrawAim(*House);
	}
	if (const TOptional<FVector> Goal = Story && !bQuiet && Game->GetProgress()->bArrow ? Game->GetStory()->GetShownGoal(!Kirana) : TOptional<FVector>())
	{
		DrawGuide(*Goal);
	}
	const bool bHurt = House->Damar.IsValid() && House->Kirana.IsValid() && (House->Damar->GetOut() != EOut::None || House->Kirana->GetOut() != EOut::None);
	if (Game->GetStory() && Game->GetStory()->GetGoalAge() >= 0.0 && !bHurt && DrawsShared())
	{
		const FSpan Both(*this);
		DrawGoal(Game->GetStory()->GetGoalAge());
		if (const double Age = Game->GetStory()->GetListAge(); Age > 0.0 && Age < FRdtStory::ListLong && !Game->GetScene())
		{
			const float Seen = FMath::SmoothStep(0.0f, 0.35f, float(Age)) * (1.0f - FMath::SmoothStep(float(FRdtStory::ListLong) - 0.5f, float(FRdtStory::ListLong), float(Age)));
			DrawList(Wide * 0.5f, 60.0f - 26.0f * (1.0f - Seen), Game->GetStory()->GetListDone(), Age, Seen);
		}
	}
	// Selama ada yang celaka, yang penting cuma hatinya.
	const FString Mine = Story && !bQuiet && !bHurt ? RdtKeys::Fill(Story->GetObjective(!Kirana)) : FString(), Theirs = Story && !bQuiet && !bHurt ? RdtKeys::Fill(Story->GetObjective(Kirana != nullptr)) : FString();
	if (Mine != Theirs || bWhole)
	{
		DrawObjective(Mine);
	}
	else if (DrawsShared())
	{
		// Tugasnya sama untuk berdua, jadi cukup ditulis sekali.
		const FSpan Both(*this);
		DrawObjective(Mine);
	}
	if (Mine != SeenObjective)
	{
		// Layar yang tugasnya digambar bersama tetap perlu tahu kapan tugasnya berganti.
		SeenObjective = Mine;
		ObjectiveStart = Now;
	}
	// Satu petunjuk saja sekaligus: selama kartunya tampil, baris caranya menunggu.
	const bool bLesson = Story && Game->GetProgress()->bLessons && Story->Lessons.Get(!Kirana);
	if (Story && Story->GetAsks() != SeenAsks)
	{
		// Baru bertanya ke Pak Jago: semua petunjuknya boleh tampil sekali lagi.
		SeenAsks = Story->GetAsks();
		Taught.Reset();
		ObjectiveStart = Now;
	}
	if (Story && !bQuiet && !bHurt && Opening <= 0.0f && !bLesson)
	{
		DrawHow(Story->GetHow(!Kirana));
	}
	if (const double Since = Game->GetSecondsSinceCrash(); Since < 0.95 && DrawsShared())
	{
		const FSpan Both(*this);
		const float Size = 1.0f + 0.5f * FMath::Exp(-11.0f * float(Since)) - FMath::Clamp(float(Since - 0.83) / 0.12f, 0.0f, 1.0f);
		const FVector2D Middle(Wide * 0.5f, 360.0f);
		const FTwist Twist(Canvas, Middle * Unit, -8.0f + 5.0f * FMath::Exp(-6.0f * float(Since)) * FMath::Sin(Since * 40.0), FMath::Max(0.01f, Size));
		Picture(TEXT("Brak"), FBox2D(Middle - FVector2D(250.0, 250.0), Middle + FVector2D(250.0, 250.0)));
		Felt(TEXT("BRAK!"), Middle.X, Middle.Y, 104.0f, Ink, 9.0);
	}

	if (Kirana && !House->IsWashedOut())
	{
		if (Kirana->IsGripping() && !(House->Beat == EStoryBeat::Titipan && House->Titip.Where == ETitip::Plank))
		{
			// Di bawah judul bab dan kartu nama, yang memakai tempat ini lebih dulu.
			Label(TEXT("Pegangan"), Wide * 0.5f, 200.0f, 17.0f, Leaf);
		}
	}
	if (const TPair<FString, FString> Prompt = Game->GetPrompt(!Kirana); !Prompt.Key.IsEmpty() && !(Kirana && House->Mend.bScope))
	{
		DrawPrompt(Prompt.Key, Prompt.Value);
	}
	DrawInvite(!Kirana);
	// Kartu nama pemain di awal memakai tempat yang sama dengan meterannya.
	if (Opening <= 0.0f && (House->Beat == EStoryBeat::Sup || House->Beat == EStoryBeat::Balon))
	{
		DrawSoup(*House, !Kirana);
	}
	if (Opening <= 0.0f && House->Beat == EStoryBeat::Sumber && House->Spring.bInside)
	{
		DrawSpring(*House, !Kirana);
	}
	if (Opening <= 0.0f && House->Beat == EStoryBeat::Titipan)
	{
		DrawTitip(*House, !Kirana);
	}
	if (House->Beat == EStoryBeat::Bos || (House->Beat == EStoryBeat::Kecil && !House->bTiny))
	{
		DrawPeril(*House, !Kirana);
	}
	if (House->bTiny)
	{
		DrawHearts(*House, !Kirana);
		if (!Kirana)
		{
			DrawFinder(*House);
		}
	}

	if (bQuiet)
	{
		KeysStart = Now;
	}
	else if (Story && Game->GetProgress()->bLessons && Opening <= 0.0f && Story->CanTeach() && DrawLesson(*Story, !Kirana))
	{
		KeysStart = Now;
	}
	else if (!Story || !Story->GetLine())
	{
		DrawControls(Kirana != nullptr);
	}
	if (House->Damar.IsValid() && House->Kirana.IsValid())
	{
		const ARdtCharacter& Hers = *House->Kirana;
		const ARdtCharacter& His = *House->Damar;
		DrawOut(Kirana ? Hers : His, Kirana ? His : Hers);
	}
	// Percakapannya satu, dibaca berdua, jadi kotaknya juga satu, di tengah kedua layar.
	DrawTalk();
	if (const double Open = Game->GetCurtain(); Kirana && Open < 1.0)
	{
		// Kain ditarik ke kanan, dengan jahitan di tepinya.
		const double Edge = Wide * FMath::SmoothStep(0.0, 1.0, Open);
		Paper(FBox2D(FVector2D(Edge, 0.0), FVector2D(Wide, double(Tall))), FLinearColor(Ink.R * 0.4f, Ink.G * 0.4f, Ink.B * 0.4f));
		for (double Y = 10.0; Y < Tall; Y += 40.0)
		{
			Paper(FBox2D(FVector2D(Edge + 16.0, Y), FVector2D(Edge + 21.0, Y + 24.0)), Cream);
		}
	}
}
