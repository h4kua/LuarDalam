#include "RdtWords.h"

#include "RumahDiTangan.h"

namespace
{
	struct FPair
	{
		const TCHAR* Left;
		const TCHAR* Right;
	};
	const FPair Pairs[] = {
#include "RdtEnglish.inl"
	};

	bool bEnglish = false;

	/** FString menyamakan huruf besar dan kecil, padahal "Kembali" dan "kembali" berbeda di sini. Karena itu kuncinya angka. */
	const TMap<uint32, const TCHAR*>& Table()
	{
		static const TMap<uint32, const TCHAR*> Known = []
		{
			TMap<uint32, const TCHAR*> Made;
			Made.Reserve(UE_ARRAY_COUNT(Pairs));
			for (const FPair& Pair : Pairs)
			{
				Made.Add(FCrc::StrCrc32(Pair.Left), Pair.Right);
			}
			return Made;
		}();
		return Known;
	}

	/** Kalimat yang berisi nama atau angka dari permainan: potongan tetapnya, dan jenis isian di antaranya. */
	struct FForm
	{
		TArray<FString> Left, Right;
		TArray<bool> Numbers;
		int32 Weight = 0;
	};

	void Cut(const FString& Text, TArray<FString>& Parts, TArray<bool>* Numbers)
	{
		FString Part;
		for (int32 At = 0; At < Text.Len(); ++At)
		{
			const FString Rest = Text.Mid(At, 4);
			const int32 Long = Rest.StartsWith(TEXT("%.0f")) ? 4 : Rest.StartsWith(TEXT("%s"), ESearchCase::CaseSensitive) || Rest.StartsWith(TEXT("%d"), ESearchCase::CaseSensitive) ? 2 : 0;
			if (Long == 0)
			{
				Part.AppendChar(Text[At]);
				continue;
			}
			Parts.Add(MoveTemp(Part));
			Part.Reset();
			if (Numbers)
			{
				Numbers->Add(Text[At + 1] != TEXT('s'));
			}
			At += Long - 1;
		}
		Parts.Add(Part);
	}

	const TArray<FForm>& Forms()
	{
		static const TArray<FForm> Known = []
		{
			TArray<FForm> Made;
			for (const FPair& Pair : Pairs)
			{
				if (FCString::Strchr(Pair.Left, TEXT('%')))
				{
					FForm Form;
					Cut(Pair.Left, Form.Left, &Form.Numbers);
					Cut(Pair.Right, Form.Right, nullptr);
					for (const FString& Part : Form.Left)
					{
						Form.Weight += Part.Len();
					}
					if (Form.Left.Num() > 1 && Form.Left.Num() == Form.Right.Num())
					{
						Made.Add(MoveTemp(Form));
					}
				}
			}
			// Yang potongan tetapnya paling panjang dicoba dulu, supaya "%s?" tidak merebut kalimat yang lebih jelas.
			Made.StableSort([](const FForm& A, const FForm& B) { return A.Weight > B.Weight; });
			return Made;
		}();
		return Known;
	}

	/** Tulisan yang berisi angka atau nama digambar tiap bingkai, jadi hasilnya diingat. Tulisan Inggrisnya sendiri diingat sebagai dirinya. */
	TMap<uint32, FString>& Seen()
	{
		static TMap<uint32, FString> Known;
		if (Known.IsEmpty() || Known.Num() > 6000)
		{
			Known.Reset();
			for (const FPair& Pair : Pairs)
			{
				Known.Add(FCrc::StrCrc32(Pair.Right), Pair.Right);
			}
		}
		return Known;
	}

	bool Fits(const FForm& Form, const FString& Text, FString& Out)
	{
		// FString menganggap tidak ada tulisan yang berawalan atau berakhiran kosong.
		if (!Form.Left[0].IsEmpty() && !Text.StartsWith(Form.Left[0], ESearchCase::CaseSensitive))
		{
			return false;
		}
		int32 At = Form.Left[0].Len();
		Out = Form.Right[0];
		for (int32 Index = 1; Index < Form.Left.Num(); ++Index)
		{
			const FString& Next = Form.Left[Index];
			const bool bLast = Index == Form.Left.Num() - 1;
			int32 End;
			if (bLast)
			{
				End = Text.Len() - Next.Len();
				if (End < At || (!Next.IsEmpty() && !Text.EndsWith(Next, ESearchCase::CaseSensitive)))
				{
					return false;
				}
			}
			else
			{
				End = Text.Find(Next, ESearchCase::CaseSensitive, ESearchDir::FromStart, At + 1);
				if (End == INDEX_NONE)
				{
					return false;
				}
			}
			const FString Inside = Text.Mid(At, End - At);
			if (Inside.IsEmpty() || (Form.Numbers[Index - 1] && !Inside.IsNumeric()))
			{
				return false;
			}
			Out += (Form.Numbers[Index - 1] ? Inside : RdtWords::Say(Inside)) + Form.Right[Index];
			At = End + Next.Len();
		}
		return true;
	}
}

bool RdtWords::IsEnglish()
{
	return bEnglish;
}

void RdtWords::SetEnglish(bool bOn)
{
	bEnglish = bOn;
}

FString RdtWords::Say(const FString& Text)
{
	if (!bEnglish || Text.Len() < 2)
	{
		return Text;
	}
	if (const TCHAR* const* Found = Table().Find(FCrc::StrCrc32(*Text)))
	{
		return *Found;
	}
	const uint32 Id = FCrc::StrCrc32(*Text);
	if (const FString* Old = Seen().Find(Id))
	{
		return *Old;
	}
	FString Out = Text;
	bool bKnown = false;
	for (const FForm& Form : Forms())
	{
		if (Fits(Form, Text, Out))
		{
			bKnown = true;
			break;
		}
	}
	if (!bKnown)
	{
		Out = Text;
		UE_LOG(LogRdt, Verbose, TEXT("RDT_BELUM|%s"), *Text);
	}
	else
	{
		Keep(Out);
	}
	return Seen().Add(Id, Out);
}

void RdtWords::Keep(const FString& Text)
{
	if (bEnglish)
	{
		Seen().FindOrAdd(FCrc::StrCrc32(*Text), Text);
	}
}

FString RdtWords::Line(const FString& Raw)
{
	if (bEnglish)
	{
		if (const TCHAR* const* Found = Table().Find(FCrc::StrCrc32(*Raw)))
		{
			return *Found;
		}
		UE_LOG(LogRdt, Verbose, TEXT("RDT_BELUM|%s"), *Raw);
	}
	return Raw.RightChop(2);
}
