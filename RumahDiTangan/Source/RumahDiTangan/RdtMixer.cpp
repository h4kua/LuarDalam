#include "RdtMixer.h"

ENoise FRdtMixer::KindOf(const FString& Name)
{
	static const TCHAR* const Free[] = {TEXT("ui_"), TEXT("bunyi_"), TEXT("suara_"), TEXT("gambang")};
	static const TCHAR* const Tiny[] = {TEXT("langkah_"), TEXT("derit_halus"), TEXT("alam_"), TEXT("bentur_"), TEXT("kibas"), TEXT("gelinding"), TEXT("kotek"), TEXT("daun_gugur"), TEXT("lompat_"), TEXT("mendarat"),
		TEXT("gumam_"), TEXT("patuk"), TEXT("kayuh"), TEXT("tepuk"), TEXT("tawa_"), TEXT("wusss")};
	static const TCHAR* const Key[] = {TEXT("langkah_raksasa"), TEXT("dapat"), TEXT("tuntas"), TEXT("salah"), TEXT("brak"), TEXT("gerbang"), TEXT("saklar"), TEXT("kentongan"), TEXT("lonceng_makan"), TEXT("meong"),
		TEXT("raung"), TEXT("geram"), TEXT("cakar"), TEXT("jantung"), TEXT("bel"), TEXT("hitung"), TEXT("jepret"), TEXT("menyusut"), TEXT("runtuh"), TEXT("kokok"), TEXT("ketapel")};
	auto Has = [&Name](TConstArrayView<const TCHAR*> List)
	{
		return List.ContainsByPredicate([&Name](const TCHAR* Head) { return Name.StartsWith(Head); });
	};
	return Has(Free) ? ENoise::Free : Has(Key) ? ENoise::Key : Has(Tiny) ? ENoise::Tiny : ENoise::Plain;
}

float FRdtMixer::Ask(const FString& Name, int32 Side, double Now, double Long)
{
	const ENoise Kind = KindOf(Name);
	if (Kind == ENoise::Free)
	{
		// Gambang dipukul pemain kapan saja, jadi tidak pernah dibuang, tetapi tetap mengalah pada dialog.
		return bTalking && Name.StartsWith(TEXT("gambang")) ? 0.45f : 1.0f;
	}
	if (Now < LastTime)
	{
		// Waktu dunia kembali ke nol setelah level dimuat ulang.
		Voices.Reset();
		Habits.Reset();
	}
	LastTime = Now;
	Voices.RemoveAll([Now](const FVoice& Voice) { return Voice.End <= Now; });

	int32 Small = 0, Crowd = 0;
	bool bCovered = false;
	for (const FVoice& Voice : Voices)
	{
		const bool bNear = Voice.Side == Side || Voice.Side == 0 || Side == 0;
		Small += Voice.Kind == ENoise::Tiny && bNear;
		Crowd += Voice.Kind >= Kind && bNear;
		// Tepat sesudah kabar penting, yang kecil diam sebentar.
		bCovered |= Voice.Kind == ENoise::Key && Now - Voice.Start < 0.35;
	}
	// Langkah kaki tetap terdengar walau ramai, tetapi pelan: tanpa langkah, tokohnya seperti melayang.
	const bool bStep = Name.StartsWith(TEXT("langkah_"));
	if (Kind == ENoise::Tiny && !bStep && (Small >= MaxTiny || Voices.Num() >= MaxAll || bCovered))
	{
		return 0.0f;
	}
	if (Kind == ENoise::Plain && Voices.Num() >= MaxAll + 1)
	{
		return 0.0f;
	}
	// Erangan dan gumaman tidak menyela orang yang sedang bicara.
	if (bTalking && (Name.StartsWith(TEXT("gumam_")) || Name.StartsWith(TEXT("lompat_")) || Name.StartsWith(TEXT("tawa_"))))
	{
		return 0.0f;
	}

	float Gain = 1.0f / (1.0f + (Kind == ENoise::Key ? 0.12f : 0.3f) * Crowd);
	// Bunyi yang itu-itu saja makin lama makin pelan, lalu pulih setelah beberapa detik tidak terdengar.
	FString Base = Name;
	while (Base.Len() > 1 && FChar::IsDigit(Base[Base.Len() - 1]))
	{
		Base.LeftChopInline(1);
	}
	if (Side != 0)
	{
		Base += Side < 0 ? TEXT("<") : TEXT(">");
	}
	FHabit& Habit = Habits.FindOrAdd(Base);
	Habit.Heat = FMath::Max(0.0, Habit.Heat - (Now - Habit.Time) / 1.6);
	if (Kind != ENoise::Key)
	{
		Gain *= FMath::Max(0.5f, 1.0f - 0.09f * float(Habit.Heat));
	}
	Habit.Heat = FMath::Min(8.0, Habit.Heat + 1.0);
	Habit.Time = Now;

	if (bTalking)
	{
		// Detak jantung, langkah Oyen, dan pekik yang berulang juga mundur, karena ketiganya terus berbunyi sepanjang orang bicara.
		const bool bKeeps = Name.StartsWith(TEXT("jantung")) || Name.StartsWith(TEXT("langkah_raksasa")) || Name.StartsWith(TEXT("kaget_"));
		const bool bBeast = Name.StartsWith(TEXT("geram")) || Name.StartsWith(TEXT("cakar")) || Name.StartsWith(TEXT("dengkur"));
		Gain *= Kind == ENoise::Tiny || bKeeps ? 0.35f : Kind == ENoise::Plain || bBeast ? 0.5f : 0.72f;
	}
	// Ekornya sudah pelan, jadi yang dihitung menempati ruang hanya bagian depannya.
	Voices.Add({Now, Now + FMath::Clamp(Long, 0.08, 1.2), Side, Kind});
	return Gain;
}
