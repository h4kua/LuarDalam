#include "RdtStory.h"
#include "RumahDiTangan.h"
#include "RdtPad.h"
#include "RdtChapters.h"
#include "Components/AudioComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "EngineUtils.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "HouseCarried.h"
#include "RdtCharacters.h"
#include "RdtAmbience.h"
#include "RdtGameMode.h"
#include "RdtHill.h"
#include "RdtMath.h"
#include "RdtPlaces.h"
#include "RdtPuffs.h"
#include "RdtLips.h"
#include "RdtSound.h"
#include "RdtTitip.h"
#include "RdtWords.h"
#include "SlidingCabinet.h"
#include "WaterGate.h"

namespace
{
	constexpr double LettersPerSecond = 34.0;
	constexpr double WashLength = 3.7;
	/** Di atas meja dapur, tempat Kirana mendarat setelah hanyut. */
	const FVector TableTop(465.0, 190.0, 180.0);

	/** Marah berarti lebih rendah dan menekan, kaget melengking. */
	float SpeechPitch(ERdtMood Mood)
	{
		return Mood == ERdtMood::Angry ? 0.93f : Mood == ERdtMood::Surprised ? 1.16f : Mood == ERdtMood::Happy ? 1.06f : Mood == ERdtMood::Sad ? 0.95f : 1.0f;
	}
}

FRdtStory::FRdtStory(ARdtGameMode& InGame, EStoryBeat InStart)
	: Game(InGame)
	, House(*InGame.GetWorld()->GetSubsystem<UHouseStateSubsystem>())
	, Start(InStart)
{
}

double FRdtStory::ShrinkSize(double Time)
{
	const double Alpha = FMath::Clamp((Time - ShrinkStart) / (ShrinkEnd - ShrinkStart), 0.0, 1.0);
	// Menyusut bertahap seperti balon yang kempis: tiga hentakan, masing-masing melambat di ujungnya.
	const double Steps = Alpha * 3.0, Whole = FMath::Min(FMath::FloorToDouble(Steps), 2.0);
	const double Eased = (Whole + FMath::InterpEaseOut(0.0, 1.0, Steps - Whole, 2.5)) / 3.0;
	return FMath::Pow(UHouseStateSubsystem::HouseScale, Eased);
}

bool FRdtStory::Once(const TCHAR* Name)
{
	bool bKnown = false;
	Done.Add(Name, &bKnown);
	return !bKnown;
}

bool FRdtStory::IsAnyDown() const
{
	return (House.Damar.IsValid() && House.Damar->IsDown()) || (House.Kirana.IsValid() && House.Kirana->IsDown());
}

void FRdtStory::Say(const TArray<const TCHAR*>& Texts)
{
	if (!bUrgent && !bStaging && !Game.GetScene() && Texts.Num() > 0 && Texts[0][1] != TEXT('!') && IsAnyDown())
	{
		Later.Append(Texts);
		return;
	}
	TArray<const TCHAR*> Said;
	for (const TCHAR* Text : Texts)
	{
		House.bNight ? Said.Append(Tonight(Text)) : (void)Said.Add(Text);
	}
	for (const TCHAR* Text : Said)
	{
		const ERdtMood Mood = Text[1] == TEXT('!') ? ERdtMood::Angry : Text[1] == TEXT('?') ? ERdtMood::Surprised : Text[1] == TEXT('+') ? ERdtMood::Happy : Text[1] == TEXT('~') ? ERdtMood::Sad : ERdtMood::Calm;
		Lines.Add({Text[0] == TEXT('D'), Text[0] == TEXT('N'), Text[0] == TEXT('J'), Mood, RdtKeys::Marks(RdtWords::Line(Text)), FString(Text), Text[0]});
	}
}

void FRdtStory::StartLine()
{
	Letters = LineHold = Breath = BlipWait = VoiceLong = 0.0;
	Blips = 0;
	bVoiced = false;
	Lips = nullptr;
	if (UAudioComponent* Old = Voice.Get())
	{
		Old->FadeOut(0.14f, 0.0f);
	}
	Voice.Reset();
	++LineNumber;
	if (Lines.Num() > 0)
	{
		// Bahasanya bisa diganti selagi kalimat ini masih mengantre.
		Lines[0].Text = RdtKeys::Marks(RdtWords::Line(Lines[0].Raw));
	}
}

void FRdtStory::Hush(bool bNow)
{
	const bool bMid = !bNow && IsMidWord();
	const int32 First = bMid ? 1 : 0;
	for (int32 Index = Lines.Num() - 1; Index >= First; --Index)
	{
		// Adegan yang dilewati tidak ikut menghapus percakapan cerita yang masih mengantre.
		if (!Lines[Index].bKeep || (Index == 0 && bVoiced))
		{
			Lines.RemoveAt(Index);
		}
	}
	if (!bMid)
	{
		StartLine();
	}
}

/** Jeritan orang jatuh: tidak bisa ditunda. */
static bool IsScream(const TCHAR* Text)
{
	return FCString::Strncmp(Text + 2, TEXT("AAA"), 3) == 0 || FCString::Strncmp(Text + 2, TEXT("Waaa"), 4) == 0 || FCString::Strncmp(Text + 2, TEXT("Dingin!"), 7) == 0;
}

/** Teriakan boleh memotong orang yang bicara biasa. Yang lain menunggu kalimatnya selesai. */
static bool IsShout(const TCHAR* Text)
{
	return Text[1] == TEXT('!') || IsScream(Text);
}

void FRdtStory::CallOut(bool bDamar)
{
	const double Now = Game.GetWorld()->GetTimeSeconds();
	if (Now - CalledAt < 10.0)
	{
		return;
	}
	CalledAt = Now;
	if (bDamar)
	{
		Interrupt({TEXT("K!Dam! Damar! Bangun, Dam!")});
	}
	else
	{
		Interrupt({TEXT("D!Kir! Kirana! Bangun, Kir!")});
	}
}

void FRdtStory::Interrupt(const TArray<const TCHAR*>& Texts)
{
	const TGuardValue<bool> Now(bUrgent, true);
	// Dua teriakan tidak saling memotong, dan kalimat yang tinggal ujungnya dihabiskan dulu. Tanpa ini keduanya tidak terdengar utuh.
	const bool bMid = IsMidWord();
	if (!bMid || Texts.Num() == 0 || IsScream(Texts[0]) || (IsShout(Texts[0]) && !IsShout(*Lines[0].Raw) && !Lines[0].bKeep && VoiceLong - LineHold > 1.2))
	{
		TArray<FRdtLine> Kept;
		for (int32 Index = 0; Index < Lines.Num(); ++Index)
		{
			// Kalimat pertama yang sudah selesai diucapkan tidak perlu diulang.
			const bool bSaid = Index == 0 && bVoiced && !bMid;
			if (Lines[Index].bKeep && !bSaid)
			{
				Kept.Add(Lines[Index]);
			}
			else if (!bSaid)
			{
				UE_LOG(LogRdt, Verbose, TEXT("RDT_HILANG|%.1f|%s|%s"), Index == 0 ? LineHold : -1.0, *Lines[Index].Raw, Texts.Num() > 0 ? Texts[0] : TEXT(""));
			}
		}
		Lines.Reset();
		StartLine();
		Say(Texts);
		Lines.Append(Kept);
		return;
	}
	// Surat Nenek dibaca sampai habis: sisanya disambung sesudah celetukan ini.
	TArray<FRdtLine> Rest(Lines);
	const int32 Page = Rest.IndexOfByPredicate([](const FRdtLine& Line) { return Line.bNenek || Line.Who == TEXT('C'); });
	Lines.SetNum(1);
	Say(Texts);
	for (int32 Index = 1; Index < Rest.Num(); ++Index)
	{
		if (Rest[Index].bKeep || (Page != INDEX_NONE && Index >= Page))
		{
			Lines.Add(Rest[Index]);
		}
		else
		{
			UE_LOG(LogRdt, Verbose, TEXT("RDT_HILANG|-1.0|%s|%s"), *Rest[Index].Raw, Texts[0]);
		}
	}
}

void FRdtStory::MarkKept(const TArray<const TCHAR*>& Old, int32 Count)
{
	TArray<const TCHAR*> Texts;
	for (int32 Index = 0; Index < Old.Num() && (Count <= 0 || Index < Count); ++Index)
	{
		House.bNight ? Texts.Append(Tonight(Old[Index])) : (void)Texts.Add(Old[Index]);
	}
	Count = 0;
	for (int32 Index = 0; Index < Texts.Num() && (Count <= 0 || Index < Count); ++Index)
	{
		if (FRdtLine* Line = Lines.FindByPredicate([Text = Texts[Index]](const FRdtLine& One) { return One.Raw == Text; }))
		{
			Line->bKeep = true;
		}
	}
}

void FRdtStory::InterruptKeep(const TArray<const TCHAR*>& Texts, int32 Count)
{
	if (HasKept())
	{
		// Dua percakapan cerita tidak diselang-seling: yang lama dihabiskan dulu, celetukan di antaranya dibuang.
		for (int32 Index = Lines.Num() - 1; Index > 0; --Index)
		{
			if (!Lines[Index].bKeep)
			{
				Lines.RemoveAt(Index);
			}
		}
		Say(Texts);
	}
	else
	{
		Interrupt(Texts);
	}
	MarkKept(Texts, Count);
}

void FRdtStory::SayKeep(const TArray<const TCHAR*>& Texts, int32 Count)
{
	Say(Texts);
	MarkKept(Texts, Count);
}

void FRdtStory::ReleaseKept()
{
	for (FRdtLine& Line : Lines)
	{
		Line.bKeep = false;
	}
}

void FRdtStory::SkipLine(bool bPlayer)
{
	if (Lines.Num() == 0)
	{
		return;
	}
	if (bPlayer)
	{
		RdtAsset::Play(Game.GetWorld(), TEXT("ui_lanjut"), 0.4f);
	}
	if (Letters < Lines[0].Text.Len())
	{
		Letters = Lines[0].Text.Len();
		return;
	}
	const TCHAR Said = Lines[0].Who;
	Lines.RemoveAt(0);
	StartLine();
	if (Lines.Num() > 0 && Said != Lines[0].Who)
	{
		// Yang kaget atau marah langsung menyambar, yang tenang berpikir sebentar.
		Breath = Lines[0].Mood == ERdtMood::Sad ? 0.45 : Lines[0].Mood == ERdtMood::Calm ? 0.3 : 0.12;
	}
}

const UObject* FRdtStory::Mouth(const FRdtLine& Line) const
{
	const UObject* Who = !Line.bDamar && !Line.IsKirana() ? nullptr : Line.bDamar ? static_cast<const UObject*>(House.Damar.Get()) : House.Kirana.Get();
	return Who ? Who : Game.GetWorld();
}

void FRdtStory::Mumble(const FRdtLine& Line, int32 At)
{
	const TCHAR Letter = FChar::ToLower(Line.Text[At]);
	const int32 Vowel = FString(TEXT("aiueo")).Find(FString(1, &Letter));
	if (Vowel == INDEX_NONE || BlipWait > 0.0)
	{
		return;
	}
	const TCHAR* Who = Line.bNenek || Line.Who == TEXT('C') || Line.Who == TEXT('M') ? TEXT("nenek") : Line.bJago ? TEXT("jago") : Line.bDamar || Line.Who == TEXT('H') || Line.Who == TEXT('R') ? TEXT("damar") : TEXT("kirana");
	// Damar bicaranya diseret, Kirana menyerocos.
	BlipWait = Line.bNenek ? 0.19 : Line.bJago ? 0.125 : Line.bDamar ? 0.155 : 0.1;
	const TCHAR Before = At > 0 ? FChar::ToLower(Line.Text[At - 1]) : TEXT(' ');
	const bool bHard = FString(TEXT("ptkbdgcj")).Contains(FString(1, &Before));
	const bool bLoud = FChar::IsUpper(Line.Text[At]) && At > 0 && FChar::IsUpper(Line.Text[At - 1]);
	// Lagu kalimat: pernyataan turun pelan-pelan, pertanyaan naik di ujungnya.
	const double Way = double(At) / FMath::Max(1, Line.Text.Len());
	const double Tune = Line.Text.EndsWith(TEXT("?")) ? 1.0 + 0.24 * FMath::Max(0.0, Way - 0.7) / 0.3 : 1.05 - 0.13 * Way;
	RdtAsset::Play(Mouth(Line), FString::Printf(TEXT("bunyi_%s_%c%d"), Who, Letter, bHard ? 0 : 1), (Line.bNenek ? 0.32f : 0.4f) * (bLoud ? 1.3f : 1.0f) * Game.GetProgress()->Voice / 7.0f, SpeechPitch(Line.Mood) * Tune * (bLoud ? 1.1f : 1.0f) * FMath::FRandRange(0.97f, 1.04f));
}

TOptional<bool> FRdtStory::GetLips() const
{
	if (!Lips || VoiceLong <= 0.0)
	{
		return {};
	}
	const int32 At = FMath::FloorToInt32(LineHold / RdtLips::Step);
	return At < FCStringAnsi::Strlen(Lips) && Lips[At] == '1';
}

void FRdtStory::Speak(float DeltaTime)
{
	if (Lines.Num() == 0)
	{
		return;
	}
	const FRdtLine& Line = Lines[0];
	BlipWait -= DeltaTime;
	if (!bVoiced && Breath <= 0.0)
	{
		bVoiced = true;
		Voice = RdtAsset::Speak(Mouth(Line), Line.Raw, 1.35f * Game.GetProgress()->Voice / 7.0f);
		VoiceLong = Voice.IsValid() && Voice->Sound ? FMath::Max(0.4, double(Voice->Sound->GetDuration())) : 0.0;
		Lips = VoiceLong > 0.0 ? RdtLips::Find(FCrc::StrCrc32(*Line.Raw)) : nullptr;
		// Rekaman kalimatnya sudah berisi kokoknya sendiri.
		if (VoiceLong <= 0.0 && Line.bJago && Line.Raw.StartsWith(TEXT("J+KUKU")))
		{
			RdtAsset::Play(Game.GetWorld(), TEXT("kokok"), 0.8f);
		}
	}
	if (VoiceLong > 0.0)
	{
		// Tulisannya mengikuti rekaman, dan kalimat berikutnya menunggu rekamannya selesai.
		Letters = FMath::Min(double(Line.Text.Len()), Letters + Line.Text.Len() / (VoiceLong * 0.94) * DeltaTime);
		LineHold += DeltaTime;
		if (LineHold > VoiceLong + 0.3)
		{
			SkipLine(false);
		}
		return;
	}
	if (Letters < Line.Text.Len())
	{
		Breath -= DeltaTime;
		if (Breath > 0.0)
		{
			return;
		}
		const int32 Before = FMath::FloorToInt32(Letters);
		Letters += LettersPerSecond * (0.6 + 0.4 * Game.GetProgress()->TextSpeed) * DeltaTime;
		if (const int32 Now = FMath::FloorToInt32(Letters); Now > Before && Now < Line.Text.Len() - 1 && Line.Text[Now] == TEXT(' '))
		{
			const TCHAR Mark = Line.Text[Now - 1];
			Breath = Mark == TEXT(',') ? 0.12 : Mark == TEXT('.') || Mark == TEXT('?') || Mark == TEXT('!') ? 0.26 : 0.0;
		}
		for (; Blips < FMath::Min(FMath::FloorToInt32(Letters) + 1, Line.Text.Len()); ++Blips)
		{
			Mumble(Line, Blips);
		}
		if (Letters >= Line.Text.Len() && Line.Mood == ERdtMood::Happy && (Line.bDamar || Line.bJago || Line.IsKirana()) && (Line.bJago || LineNumber % 3 == 0))
		{
			// Ciri khas di ujung kalimat senang: Damar terkekeh, Kirana cekikikan, Pak Jago berkotek.
			RdtAsset::Play(Mouth(Line), Line.bJago ? TEXT("tawa_jago") : Line.bDamar ? TEXT("tawa_damar") : TEXT("tawa_kirana"), 0.45f * Game.GetProgress()->Voice / 7.0f);
		}
		return;
	}
	LineHold += DeltaTime;
	if (LineHold > 0.9 + 0.022 * Line.Text.Len())
	{
		SkipLine(false);
	}
}

bool FRdtStory::Prepare()
{
	if (bReady)
	{
		return true;
	}
	ADamarCharacter* Damar = House.Damar.Get();
	AHouseCarried* Carried = House.House.Get();
	if (!Damar || !Carried || !House.Kirana.IsValid() || !House.Cabinet.IsValid())
	{
		return false;
	}
	for (AWaterGate* Found : TActorRange<AWaterGate>(Game.GetWorld()))
	{
		Gate = Found;
	}
	Song = RdtAsset::Loop(Game.GetWorld(), TEXT("lagu"));
	TapSound = RdtAsset::Loop(Game.GetWorld(), TEXT("air"));
	PourSound = RdtAsset::Loop(Game.GetWorld(), TEXT("tumpah"));
	SlideSound = RdtAsset::Loop(Game.GetWorld(), TEXT("geser"));
	WheelSound = RdtAsset::Loop(Game.GetWorld(), TEXT("kincir"));
	BoilSound = RdtAsset::Loop(Game.GetWorld(), TEXT("mendidih"));
	FlySound = RdtAsset::Loop(Game.GetWorld(), TEXT("terbang"));

	Ambience = MakeShared<FRdtAmbience>(Game, House);

	bReady = true;
	if (House.bNight && Start <= EStoryBeat::Tangga)
	{
		PrepareNight(Start);
	}
	if (Start == EStoryBeat::Genteng)
	{
		Enter(Start);
	}
	else if (Start >= EStoryBeat::Jembatan)
	{
		House.HouseSize = UHouseStateSubsystem::HouseScale;
		Carried->AttachToCarrier(Damar, true);
		SkipTo(Start);
		Lessons.SkipBasics();
		Enter(Start);
	}
	else
	{
		Enter(EStoryBeat::Bertengkar);
	}
	return true;
}

void FRdtStory::Enter(EStoryBeat Beat)
{
	Later.Reset();
	if (BeatTime > 3.0 && House.Beat >= EStoryBeat::Jembatan && Beat != EStoryBeat::Bos)
	{
		// Satu bagian terpecahkan: ujung lagu Nenek, bukan sekadar bunyi dapat barang.
		RdtAsset::Play(Game.GetWorld(), TEXT("tuntas"), 0.25f + 0.55f * RdtAsset::MusicVolume);
	}
	ReleaseKept();
	House.Beat = Beat;
	BeatTime = 0.0;
	Game.ReachPart(Beat);
	LightHill();
	if (House.bNight && bClock)
	{
		ApplySky();
	}
	switch (Beat)
	{
	case EStoryBeat::Genteng:
		break;
	case EStoryBeat::Bertengkar:
		House.bNight ? EnterQuarrel() : PlayOpening();
		break;
	case EStoryBeat::Menyusut:
		Lines.Reset();
		StartLine();
		House.bAngry = true;
		RdtAsset::Play(Game.GetWorld(), TEXT("derit_marah"), 0.9f);
		break;
	case EStoryBeat::Angkat:
		House.bAngry = false;
		PlayJago();
		break;
	case EStoryBeat::Intip:
		if (House.bNight)
		{
			EnterNightPeek();
			break;
		}
		RdtAsset::Play(Game.GetWorld(), TEXT("derit"), 0.7f);
		Say({TEXT("K?Eh, eh, eh! Pelan-pelan dong, Dam!"),
			TEXT("D Keluar dulu deh, Kir. Buka pintunya."),
			TEXT("K!Nggak bisa. Kuncinya patah di dalam."), TEXT("K!Dan jangan tanya. Belum kuputar, sumpah."),
			TEXT("D Siapa juga yang nanya. Bentar, kuintip. Agak miring, ya."), TEXT("K?Bentar, bentar! Aku pegangan dulu!")});
		break;
	case EStoryBeat::Jembatan:
		if (House.bNight)
		{
			// Daftar tugas Nenek dan kartu tujuan bab milik Bab 1.
			GoalAge = GoalLong;
			ListAge = ListLong;
			SayKeep({TEXT("K+Nemu panci Nenek. Muat di kepalaku, dong."), TEXT("K?Dapur sebelah sana? Pak, ini lantainya bolong."), TEXT("D?Bisa dilompatin nggak?"), TEXT("K Tiga meter, Dam. Sini, kamu aja yang lompat.")}, 2);
			break;
		}
		Game.ReachChapter(1);
		GoalAge = 0.0;
		SayKeep({TEXT("K+Nemu panci Nenek. Muat di kepalaku, dong."),
			TEXT("D Nomor satu tadi yang rusak dulu, kan? Ya kincir. Gerbang kita kebukanya pakai itu."),
			TEXT("J Perkakas Kakek di loteng. Naiknya lewat dapur."),
			TEXT("K?Dapur sebelah sana? Pak, ini lantainya bolong."),
			TEXT("D?Bisa dilompatin nggak?"),
			TEXT("K Tiga meter, Dam. Sini, kamu aja yang lompat.")}, 3);
		break;
	case EStoryBeat::Tangga:
		EnterStairs();
		break;
	case EStoryBeat::Talang:
		EnterGutter();
		break;
	case EStoryBeat::Tempuran:
		EnterConfluence();
		break;
	case EStoryBeat::Bak:
		EnterBak();
		break;
	case EStoryBeat::Gorong:
		EnterPipe();
		break;
	case EStoryBeat::Balai:
		EnterHall();
		break;
	case EStoryBeat::Angkot:
		EnterRide();
		break;
	case EStoryBeat::Lereng:
		EnterSlope();
		break;
	case EStoryBeat::Kincir:
		EnterMend();
		break;
	case EStoryBeat::Sumber:
		EnterSpring();
		break;
	case EStoryBeat::Air:
		House.bTinSeen = false;
		SayKeep({TEXT("K+Dapurnya ada airnya lagi! Tangkinya ikut penuh!"),
			TEXT("D Kincirnya tetap diam, tapi. Talangnya jebol, kita terjang barusan."),
			TEXT("K Ya udah, pakai air dapur. ...Dam, gagang kerannya mana?"),
			TEXT("D Kucopot. Netes mulu tiap malam, siapa yang bisa tidur."),
			TEXT("K?Terus ditaruh di mana?"),
			TEXT("D Di... dapur. Kayaknya.")});
		break;
	case EStoryBeat::Titipan:
		EnterTitip();
		break;
	case EStoryBeat::Sup:
		EnterSoup();
		break;
	case EStoryBeat::Balon:
		EnterBalloon();
		break;
	case EStoryBeat::Kecil:
	{
		// Keran ditutup, supaya dapurnya kering saat Kirana kembali nanti.
		const double Wheel = House.Water.Wheel;
		House.Water = FWaterSim();
		House.Water.Wheel = Wheel;
		if (AWaterGate* Found = Gate.Get())
		{
			Found->bCatAwake = true;
		}
		RdtAsset::Play(Game.GetWorld(), TEXT("meong"), 0.9f);
		InterruptKeep({TEXT("D+Yen! Oyeeen! Sini, ikut. Kita mau naik."),
			TEXT("K?Bangun, tuh. ...Dam, kok mukanya gitu?"),
			TEXT("D~Anu. Kardus yang biasa dia tidurin, kemarin kubuang."),
			TEXT("K!Dibuang?! Terus barusan kita tinggal, pula!"),
			TEXT("J!Nanti dulu berantemnya! Lari ke kebun, Dam!")});
		break;
	}
	case EStoryBeat::Bos:
		House.Damar->Mount(EToy::None, true);
		House.Memories.Oyen.Begin();
		Hush();
		PlayCatName();
		break;
	case EStoryBeat::Selesai:
		ListAge = 0.0;
		Interrupt({TEXT("D+Kir! Udah gede lagi kamu!"),
			TEXT("K+Iya! Untung bajunya ikut."),
			TEXT("K Eh, kancing yang terakhir ada tulisannya. Kecil banget."), TEXT("C Tanya kakakmu soal rumah sakit."),
			TEXT("K?Rumah sakit apa, Dam?"),
			TEXT("D~...Nanti ya, sambil jalan. Udah mau hujan."),
			TEXT("K+Yen, bangun! Kali ini ikut. Nomor empat, kan?")});
		break;
	}
}

void FRdtStory::Tick(float DeltaTime)
{
	if (!Prepare())
	{
		return;
	}
	if (Game.GetScene())
	{
		// Selama adegan, ceritanya diam. Hanya ucapan dan suaranya yang berjalan.
		TickLoops(DeltaTime);
		Speak(DeltaTime);
		return;
	}
	BeatTime += DeltaTime;
	if (Later.Num() > 0 && Lines.Num() == 0 && !IsAnyDown())
	{
		const TArray<const TCHAR*> Kept = MoveTemp(Later);
		Later.Reset();
		Say(Kept);
	}
	TickSky(DeltaTime);
	PlayTime += DeltaTime;
	// Kartu tujuan menunggu nama tokoh dan obrolannya selesai, supaya tidak ada dua hal yang harus dibaca bersamaan.
	const bool bGoalFree = PlayTime > NameLong + 0.6 && (Lines.Num() == 0 || BeatTime > 40.0 || GoalAge > 0.0);
	GoalAge += GoalAge >= 0.0 && GoalAge < GoalLong && bGoalFree ? DeltaTime : 0.0f;
	if (GoalAge >= GoalLong && ListAge < 0.0)
	{
		// Sesudah tujuan babnya, daftar Nenek yang baru mereka baca. Dari situ semua tugas berikutnya datang.
		ListAge = 0.0;
	}
	ListAge += ListAge >= 0.0 && ListAge < ListLong ? DeltaTime : 0.0f;
	TickBeat(DeltaTime);
	TickSearch(DeltaTime);
	TickReactions();
	TickLoops(DeltaTime);
	Speak(DeltaTime);
	TickNoises(DeltaTime);
	TickGuide(DeltaTime);
	TickTalk(DeltaTime);
	TickLook(DeltaTime);
}

bool FRdtStory::ChatGreeting(bool bFromDamar)
{
	if (Lines.Num() > 0 || bStaging)
	{
		return false;
	}
	static const TArray<const TCHAR*> His[] = {{TEXT("K?Apa?"), TEXT("D Ngetes doang. Masih di situ, kan?")}, {TEXT("K!Dam, lampunya goyang semua!"), TEXT("D+Biar kamu nggak ketiduran.")}, {TEXT("K Nggak ada orang di rumah."), TEXT("D Yang jawab siapa?")},
		{TEXT("D Pegel. Ngobrol, dong."), TEXT("K Kamu masih suka tidur sambil ngorok, nggak?"), TEXT("D Nggak jadi ngobrol.")}};
	static const TArray<const TCHAR*> Hers[] = {{TEXT("K Dok dok dok."), TEXT("D Iya, Bu RT?")}, {TEXT("D?Kenapa, Kir?"), TEXT("K Mau tahu aja kamu di mana."), TEXT("D Ya di bawah kamu.")}, {TEXT("D!Jangan loncat-loncat. Kepalaku, nih."), TEXT("K+Itu bukan loncat. Itu nyapa.")},
		{TEXT("K?Berat, ya?"), TEXT("D Rumahnya nggak."), TEXT("K!Heh, maksudnya apa?")}};
	const int32 Which = bFromDamar ? 0 : 1;
	const TArray<const TCHAR*>* Bank = bFromDamar ? His : Hers;
	if (Greeted[Which] >= UE_ARRAY_COUNT(His))
	{
		return false;
	}
	Say(Bank[Greeted[Which]++]);
	return true;
}

bool FRdtStory::IsQuiet() const
{
	const bool bGoal = (GoalAge > 0.0 && GoalAge < GoalLong) || (ListAge >= 0.0 && ListAge < ListLong);
	// Di awal, obrolannya didengar dulu sampai habis. Yang sudah lama di sana atau sudah mulai mendorong lemarinya tidak perlu menunggu.
	const bool bOpening = House.Beat <= EStoryBeat::Jembatan && Lines.Num() > 0 && BeatTime < 30.0 && House.Cabinet.IsValid() && House.Cabinet->GetSim().Phase != ESlidePhase::Sliding;
	return PlayTime < NameLong || bGoal || bOpening;
}

bool FRdtStory::TeachesLow() const
{
	return House.Beat >= EStoryBeat::Sumber;
}

bool FRdtStory::CanTeach() const
{
	return !IsQuiet() && !(TeachesLow() && GetLine());
}

void FRdtStory::LightHill()
{
	if (ARdtHill* Hill = ARdtHill::Find(Game.GetWorld()))
	{
		const int32 Chapters = House.Beat >= EStoryBeat::Selesai ? 2 : House.Beat >= EStoryBeat::Titipan ? 1 : 0;
		Hill->SetLit(Chapters * ARdtHill::PerChapter);
	}
}

bool FRdtStory::LiftHouse()
{
	ADamarCharacter* Damar = House.Damar.Get();
	AHouseCarried* Carried = House.House.Get();
	if (House.Beat != EStoryBeat::Angkat || BeatTime < 0.5 || House.bScene || !Damar->IsOnGround() || FVector::Dist2D(Damar->GetActorLocation(), Carried->GetActorLocation()) > UHouseStateSubsystem::LiftReach)
	{
		return false;
	}
	Lines.Reset();
	StartLine();
	Carried->AttachToCarrier(Damar, false);
	Enter(EStoryBeat::Intip);
	return true;
}

void FRdtStory::TickBeat(float DeltaTime)
{
	const UWorld* World = Game.GetWorld();
	ADamarCharacter* Damar = House.Damar.Get();
	AHouseCarried* Carried = House.House.Get();
	const AKiranaCharacter* Kirana = House.Kirana.Get();
	const FVector Inside = Kirana->GetActorLocation() - UHouseStateSubsystem::InteriorOrigin;

	if (House.bTrail)
	{
		TickTrail(DeltaTime);
		return;
	}
	HoldVillage();
	switch (House.Beat)
	{
	case EStoryBeat::Genteng:
		TickRoof(DeltaTime);
		break;

	case EStoryBeat::Bertengkar:
		// Di Bab 1 seluruhnya adegan, lihat PlayOpening.
		if (House.bNight)
		{
			TickQuarrel(DeltaTime);
		}
		break;

	case EStoryBeat::Menyusut:
	{
		House.HouseSize = ShrinkSize(BeatTime);
		if (BeatTime > ShrinkStart && Once(TEXT("menyusut")))
		{
			RdtAsset::Play(World, TEXT("menyusut"), 0.8f);
			RdtAsset::Play(World, TEXT("runtuh"), 0.9f);
			ARdtPuffs::Dust(World, UHouseStateSubsystem::InteriorOrigin + FVector(50.0, 0.0, 20.0), FVector(150.0, 220.0, 60.0), 26, 55.0f, 110.0f);
			Say({TEXT("K?DAMAAAR!")});
		}
		// Debu menyembur dari kaki rumah setiap kali ukurannya menyentak turun.
		if (House.HouseSize < LastHouseSize * 0.72)
		{
			LastHouseSize = House.HouseSize;
			const double Wide = House.HouseSize;
			ARdtPuffs::Dust(World, Carried->GetActorLocation(), FVector(300.0, 650.0, 90.0) * Wide, 16, FMath::Max(16.0, 150.0 * Wide), 260.0 * Wide + 50.0);
		}
		if (BeatTime > ShrinkEnd + 0.8)
		{
			House.HouseSize = UHouseStateSubsystem::HouseScale;
			Enter(EStoryBeat::Angkat);
		}
		break;
	}

	case EStoryBeat::Angkat:
		// Tutorialnya lewat obrolan: Damar cuma mau memastikan adiknya baik-baik saja. Diangkatnya oleh pemain sendiri, lihat LiftHouse.
		if (BeatTime > 0.8 && Once(TEXT("masih di situ")))
		{
			House.AskAge = 0.0;
			Say({TEXT("D?Kir, kamu nggak kenapa-kenapa? Coba loncat."), TEXT("K?Buat apa?"), TEXT("D Biar aku tahu kamu masih di situ.")});
		}
		if (House.ThumpAge < 0.3 && Knows(TEXT("masih di situ")) && Once(TEXT("loncat terasa")))
		{
			Interrupt({TEXT("D?Eh! Rumahnya ikut loncat!"), TEXT("K?Lho, kerasa sampai luar?"),
				TEXT("J Ya kerasa. Di dalam goyang, di luar kena. Kebalikannya juga."), TEXT("D Oke. Kuangkat, ya. Jangan loncat dulu.")});
		}
		break;

	case EStoryBeat::Intip:
		if (House.bNight)
		{
			TickNightPeek(DeltaTime);
			break;
		}
		if (House.bPeeking && Lines.Num() <= 1 && Once(TEXT("mata raksasa")))
		{
			InterruptKeep({TEXT("K?AAAA! Ada muka! Gede banget!"),
			TEXT("D Ini aku."),
			TEXT("K!Iya, tahu! Mundur dikit, lubang hidungmu kelihatan!"),
			TEXT("D?Eh, kunci cadangan! Kan ada, di bawah pot."),
			TEXT("K?Pot yang mana? Potnya lima."),
			TEXT("D Ya kuangkatin semua."),
			TEXT("K Nenek kan apa-apa dicatat. Aku cari di sini, ya.")});
		}
		if (Done.Contains(TEXT("mata raksasa")) && Lines.Num() <= 1)
		{
			Done.Add(TEXT("cari kunci"));
		}
		if (Done.Contains(TEXT("kertas kunci")) && TipAge > 0.45 && Once(TEXT("pohon baikan")))
		{
			PlayTree();
		}
		break;

	case EStoryBeat::Jembatan:
		if (BeatTime > 0.3 && Once(TEXT("panci")))
		{
			House.Kirana->WearGear();
		}
		// Jalan keluarnya mereka temukan sendiri, begitu lemarinya pertama kali ikut meluncur.
		if (const FSlideSim& Slide = House.Cabinet->GetSim(); Slide.Phase == ESlidePhase::Sliding && FMath::Abs(Slide.X - Slide.StartX) > 22.0 && Once(TEXT("lemari geser")))
		{
			Interrupt({TEXT("K?Dam! Lemarinya jalan!"),
				TEXT("D Oh. Itu aku, kayaknya. Rumahnya agak kumiringin tadi."),
				TEXT("K?Jadi barang di sini bisa kamu geser dari luar?"), TEXT("D Bisa kali. Nggak pernah nenteng rumah juga.")});
		}
		if (Inside.X > 240.0 && Inside.Z > 60.0 && House.Cabinet->GetSim().Phase == ESlidePhase::Bridged)
		{
			Enter(EStoryBeat::Tangga);
		}
		break;

	case EStoryBeat::Tangga:
		TickStairs(DeltaTime);
		break;

	case EStoryBeat::Talang:
		TickGutter(DeltaTime);
		break;

	case EStoryBeat::Tempuran:
		TickConfluence(DeltaTime);
		break;

	case EStoryBeat::Bak:
		TickBak(DeltaTime);
		break;

	case EStoryBeat::Gorong:
		TickPipe(DeltaTime);
		break;

	case EStoryBeat::Balai:
		TickHall(DeltaTime);
		break;

	case EStoryBeat::Angkot:
		TickRide(DeltaTime);
		break;

	case EStoryBeat::Lereng:
		TickSlope(DeltaTime);
		break;

	case EStoryBeat::Kincir:
		TickMend(DeltaTime);
		break;

	case EStoryBeat::Sumber:
		TickSpring(DeltaTime);
		break;

	case EStoryBeat::Air:
		TickKitchen(DeltaTime);
		TickWash(DeltaTime);
		if (House.Water.Wheel >= 1.0)
		{
			if (Once(TEXT("gerbang terbuka")))
			{
				RdtAsset::Play(World, TEXT("gerbang"), 0.9f);
				Hush();
				PlayGate();
			}
			if (Gate.IsValid() && Damar->GetActorLocation().X > RdtTitip::Leash - 10.0 && !House.IsWashedOut())
			{
				Enter(EStoryBeat::Titipan);
			}
		}
		break;

	case EStoryBeat::Titipan:
		TickTitip(DeltaTime);
		break;

	case EStoryBeat::Sup:
		TickSoup(DeltaTime);
		break;

	case EStoryBeat::Balon:
		TickBalloon(DeltaTime);
		break;

	case EStoryBeat::Kecil:
		TickTiny(DeltaTime);
		break;

	case EStoryBeat::Bos:
		TickBoss();
		break;

	case EStoryBeat::Selesai:
		if (Lines.Num() == 0 && Once(TEXT("penutup")))
		{
			House.bNight ? PlayHome() : PlayEnding();
		}
		break;
	}
}

void FRdtStory::TickKitchen(float DeltaTime)
{
	const UWorld* World = Game.GetWorld();
	const EHandlePhase Phase = House.Handle.Phase;
	if (Phase != LastHandle)
	{
		LastHandle = Phase;
		if (Phase == EHandlePhase::Floor)
		{
			RdtAsset::Play(World, TEXT("kaleng"), 0.8f);
		}
		else if (Phase == EHandlePhase::Held)
		{
			RdtAsset::Play(World, TEXT("dapat"), 0.7f);
			ReleaseKept();
			InterruptKeep({TEXT("K+Ketemu gagangnya! Eh, ada kertas dilipat. Buat kita."),
				TEXT("C Dam, Kir. Kalian habis ribut, ya? Nggak usah ngeles, Nenek hafal."),
				TEXT("D?Lho, kok tahu."),
				TEXT("C Kuncinya sengaja kutaruh jauh. Naiknya santai saja, di jalan ada cabai rawit. Petik, sayang kalau busuk."),
				TEXT("C Aku sama Kakekmu sudah bolak-balik ke sana seratus dua belas kali."),
				TEXT("D?Seratus dua belas kali ribut?!"), TEXT("K+Itu yang dihitung, Dam.")});
		}
	}
	if (House.Handle.LostCount != LastLost)
	{
		LastLost = House.Handle.LostCount;
		Interrupt({TEXT("K Yah. Kalengnya nyemplung ke lubang."),
			TEXT("D?Lho, itu ada lagi di rak. Kok bisa?"),
			TEXT("K+Nggak tahu. Makasih ya, rumah.")});
	}

	// Gelombang pertama yang menyentuh lantai adalah peringatan, sebelum airnya setinggi lutut.
	if (House.Water.Level > 0.0 && Once(TEXT("air naik")))
	{
		Interrupt({TEXT("K?Dam, airnya naik! Udah semata kaki!"), TEXT("D?Airnya di tempatmu, kincirnya di tempatku. Hmm.")});
	}

	const AHouseCarried* Carried = House.House.Get();
	const bool bHits = Gate.IsValid() && Gate->Catches(Carried->GetPourPoint());
	if (House.Water.IsPouring())
	{
		if (bHits && Once(TEXT("kincir muter")))
		{
			Say({TEXT("K+Muter! Dam, kincirnya muter!")});
		}
		MissTime = bHits ? 0.0 : MissTime + DeltaTime;
		if (MissTime > 1.5 && Lines.Num() == 0)
		{
			MissTime = -10.0;
			Say({TEXT("D!Yah. Malah masuk sepatuku.")});
		}
	}
}

void FRdtStory::TickWash(float DeltaTime)
{
	AKiranaCharacter* Kirana = House.Kirana.Get();
	const UWorld* World = Game.GetWorld();
	if (!House.IsWashedOut())
	{
		// Kaki masih terendam saat air tumpah: ikut hanyut lewat jendela.
		const double Feet = Kirana->GetActorLocation().Z - 96.0 - UHouseStateSubsystem::InteriorOrigin.Z;
		const bool bWet = House.Water.bTapOpen && House.Water.PourRate > 4.0 && Feet < House.Water.Level - 6.0 && Feet > -50.0;
		WetTime = bWet ? WetTime + DeltaTime : 0.0;
		if (WetTime > 0.45)
		{
			WetTime = 0.0;
			++WashCount;
			House.WashTime = 0.0;
			Kirana->SetWashed(true);
			RdtAsset::Play(World, TEXT("cebur"), 0.9f);
			Interrupt({TEXT("K?AAAAAAA!")});
			if (WashCount == 1)
			{
				Say({TEXT("D+Hap! Dapat, masuk saku."), TEXT("K!Ih, sakumu isinya bungkus permen semua!")});
			}
			else
			{
				Say({TEXT("D Lagi? Betah amat di sakuku."), TEXT("K!Diem. Masukin aku lagi.")});
			}
		}
		return;
	}

	House.WashTime += DeltaTime;
	if (House.WashTime > 3.1 && Once(*FString::Printf(TEXT("ptuih%d"), WashCount)))
	{
		RdtAsset::Play(World, TEXT("ptuih"), 0.8f);
	}
	if (House.WashTime > WashLength)
	{
		House.WashTime = -1.0;
		Kirana->SetActorLocation(UHouseStateSubsystem::InteriorOrigin + TableTop, false, nullptr, ETeleportType::TeleportPhysics);
		Kirana->SetWashed(false);
	}
}

void FRdtStory::TickReactions()
{
	const UWorld* World = Game.GetWorld();
	const int32 Crash = Game.GetCrashCount();
	if (Crash != LastCrash)
	{
		LastCrash = Crash;
		RdtAsset::Play(World, TEXT("brak"), 1.0f);
		Game.Freeze(0.11);
		const FVector Corner = UHouseStateSubsystem::InteriorOrigin + House.Cabinet->GetBaseLocation();
		ARdtPuffs::Dust(World, Corner, FVector(150.0, 80.0, 60.0), 14, 40.0f, 120.0f);
		if (Once(TEXT("tabrak pertama")))
		{
			Interrupt({TEXT("K!Damar! Itu lemari kesayangan Nenek!"), TEXT("D Maaf, Nek. Penyok dikit."), TEXT("M?Dam! Itu bunyi apa, kok gubrak?"), TEXT("D?Kucing, Bu!"), TEXT("M Kucingmu berapa kilo?!"),
				TEXT("K Itu Bu Minah? Masih jualan dia?"), TEXT("D Masih. Kupingnya juga masih tajam.")});
		}
		else if (Crash == 3)
		{
			Interrupt({TEXT("K!Kebanyakan, Dam! Lemarinya nyemplung!")});
		}
	}

	const int32 Fall = Game.GetFallCount();
	if (Fall != LastFall)
	{
		LastFall = Fall;
		if (House.Beat >= EStoryBeat::Jembatan && Once(TEXT("jatuh pertama")))
		{
			Interrupt({TEXT("K Nggak apa-apa! Nggak ada yang lihat, kan?")});
		}
		else if (Fall == 3)
		{
			Interrupt({TEXT("D?Lho, kamu ikut ngglosor?")});
		}
	}

	if (House.Cabinet->GetSim().Phase == ESlidePhase::Bridged && Once(TEXT("jembatan jadi")))
	{
		RdtAsset::Play(World, TEXT("brak"), 0.7f, 0.8f);
		Game.Freeze(0.09);
		ARdtPuffs::Dust(World, UHouseStateSubsystem::InteriorOrigin + FVector(50.0, 0.0, 0.0), FVector(170.0, 90.0, 20.0), 18, 45.0f, 130.0f);
		if (House.Beat == EStoryBeat::Jembatan)
		{
			Interrupt({TEXT("K+Stop, stop! Pas! Jadi jembatan!"), TEXT("D Buruan lewat, Kir. Tanganku pegal.")});
		}
	}
	if (House.bLightsOn && Once(TEXT("lampu nyala")))
	{
		RdtAsset::Play(World, TEXT("saklar"), 0.8f);
		RdtAsset::Play(World, TEXT("dapat"), 0.4f, 0.75f);
	}
	if (House.Water.bTapOpen && Once(TEXT("keran terbuka")))
	{
		RdtAsset::Play(World, TEXT("derit"), 0.5f, 1.5f);
	}
}

void FRdtStory::TickLoops(float DeltaTime)
{
	auto Fade = [DeltaTime](const TWeakObjectPtr<UAudioComponent>& Sound, float Volume, float Speed = 2.5f)
	{
		if (Sound.IsValid())
		{
			// Volume nol persis akan menghentikan suaranya.
			Sound->SetVolumeMultiplier(FMath::Max(0.001f, RdtMath::Ease(Sound->VolumeMultiplier, Volume, DeltaTime, Speed)));
		}
	};
	// Lagu Nenek hanya untuk adegan. Di luar itu, musiknya ikut bagian cerita, lihat RdtAmbience.
	Fade(Song, (Game.GetScene() ? SceneSong : 0.0f) * (Lines.Num() > 0 ? 0.6f : 1.4f) * RdtAsset::MusicVolume);
	Ambience->Tick(DeltaTime, Lines.Num() > 0);
	const float Room = RdtAsset::GetRoom();
	Fade(TapSound, Room * (House.Water.bTapOpen ? 0.3f : 0.0f));
	Fade(PourSound, 0.6f * Room * House.Water.PourRate / 30.0f);
	// Lemari yang berhenti mendadak juga harus berhenti berbunyi mendadak.
	const FSlideSim& Cabinet = House.Cabinet->GetSim();
	const float Slide = Cabinet.Phase == ESlidePhase::Sliding ? FMath::Min(1.0f, float(FMath::Abs(Cabinet.V)) / 320.0f) : 0.0f;
	Fade(SlideSound, 0.7f * Room * Slide, 18.0f);
	if (SlideSound.IsValid())
	{
		SlideSound->SetPitchMultiplier(0.75f + 0.5f * Slide);
	}
	const float Turning = Gate.IsValid() ? FMath::Min(1.0f, float(Gate->GetSpeed()) / 200.0f) : 0.0f;
	Fade(WheelSound, 0.4f * Room * Turning, 5.0f);
	if (WheelSound.IsValid())
	{
		WheelSound->SetPitchMultiplier(0.7f + 0.5f * Turning);
	}
	const bool bFlying = House.Beat == EStoryBeat::Balon && House.Balloon.bFlying;
	Fade(BoilSound, Room * (House.Soup.IsCooking() ? 0.2f + 0.4f * float(House.Soup.Heat) : bFlying ? 0.2f : 0.0f));
	Fade(FlySound, bFlying ? 0.42f * Room : 0.0f, 1.5f);
}

void FRdtStory::TickNoises(float DeltaTime)
{
	const UWorld* World = Game.GetWorld();
	CreakWait -= DeltaTime;
	const double Rate = (House.Tilt - LastTilt).Size() / FMath::Max(DeltaTime, 0.004f);
	LastTilt = House.Tilt;
	if (Rate > 18.0 && CreakWait < 0.0)
	{
		CreakWait = FMath::FRandRange(0.55, 1.1);
		RdtAsset::Vary(World, TEXT("derit_halus"), 3, FMath::Clamp(float(Rate) / 110.0f, 0.2f, 0.7f), 0.1f);
	}

	// Tugas baru cukup diperiksa beberapa kali per detik.
	TaskWait -= DeltaTime;
	if (TaskWait < 0.0 && !IsQuiet())
	{
		TaskWait = 0.25;
		const FString Tasks = GetObjective(true) + TEXT("|") + GetObjective(false);
		const uint32 Task = Tasks.Len() > 1 ? GetTypeHash(Tasks) : 0;
		if (Task != LastTask && Task != 0)
		{
			RdtAsset::Play(World, TEXT("ui_tugas"), 0.4f);
		}
		if (Task != LastTask)
		{
			StillTime = 0.0;
			HintStep = 0;
		}
		LastTask = Task;
	}
}

void FRdtStory::SkipTo(EStoryBeat Beat)
{
	if (Beat <= EStoryBeat::Jembatan)
	{
		return;
	}
	SkipTalks(Beat);
	House.Cabinet->Bridge();
	Done.Add(TEXT("lemari geser"));
	ListAge = ListLong;
	if (Beat == EStoryBeat::Tangga)
	{
		House.Kirana->WearGear();
		Done.Append({TEXT("panci"), TEXT("jembatan jadi")});
		House.Damar->SetActorLocation(FVector(700.0, 0.0, 98.0), false, nullptr, ETeleportType::TeleportPhysics);
		House.Kirana->SetActorLocation(UHouseStateSubsystem::InteriorOrigin + FVector(270.0, 60.0, 100.0), false, nullptr, ETeleportType::TeleportPhysics);
		return;
	}
	House.Stairs.Finish();
	House.Upper.bDone = true;
	if (House.bNight && Beat >= EStoryBeat::Sumber)
	{
		PrepareLate(Beat);
		if (Beat == EStoryBeat::Gorong)
		{
			PreparePipe(Game.GetRestAsked());
		}
		else if (Beat == EStoryBeat::Balai)
		{
			PrepareHall(Game.GetRestAsked());
		}
		else if (Beat == EStoryBeat::Angkot)
		{
			PrepareRide(Game.GetRestAsked());
		}
		else if (Beat == EStoryBeat::Lereng)
		{
			PrepareSlope(Game.GetRestAsked());
		}
		if (Beat <= EStoryBeat::Sup)
		{
			return;
		}
	}
	if (Beat == EStoryBeat::Talang)
	{
		PrepareGutter();
		return;
	}
	if (Beat == EStoryBeat::Tempuran)
	{
		PrepareConfluence(Game.GetRestAsked());
		return;
	}
	if (Beat == EStoryBeat::Bak)
	{
		PrepareBak(Game.GetRestAsked());
		return;
	}
	if (Beat == EStoryBeat::Kincir)
	{
		// Rumahnya sudah di batang pohon, dan Kirana baru saja membuka pintu loteng.
		House.Kirana->WearGear();
		Done.Append({TEXT("panci"), TEXT("jembatan jadi")});
		House.Damar->SetActorLocation(RdtMend::Stump * FVector(1.0, 1.0, 0.0) + FVector(40.0, 120.0, 98.0), false, nullptr, ETeleportType::TeleportPhysics);
		Game.ParkHouse();
		Game.MoveToAttic(true);
		return;
	}
	House.Mend.bInstalled = House.Mend.bSling = true;
	House.Mend.Blades = House.Mend.Pegs = FMendSim::All;
	House.Mend.RopeTime = House.Mend.VaneTime = 100.0;
	if (Beat == EStoryBeat::Sumber)
	{
		// Kincirnya baru dipasang, dan Damar masih berdiri di sampingnya.
		House.Kirana->WearGear();
		Done.Append({TEXT("panci"), TEXT("jembatan jadi")});
		House.Damar->SetActorLocationAndRotation(FVector(2230.0, 60.0, 98.0), FRotator(0.0, 180.0, 0.0), false, nullptr, ETeleportType::TeleportPhysics);
		House.Kirana->SetActorLocation(UHouseStateSubsystem::InteriorOrigin + FVector(270.0, 60.0, 100.0), false, nullptr, ETeleportType::TeleportPhysics);
		return;
	}
	House.Spring.Finish();
	House.bLightsOn = true;
	Done.Append({TEXT("lampu nyala"), TEXT("lampu gua"), TEXT("turun ke gua")});
	if (Beat == EStoryBeat::Air)
	{
		// Baru keluar dari sumur: lampunya menyala, dan gagang kerannya masih di rak.
		House.Kirana->WearGear();
		Done.Append({TEXT("panci"), TEXT("jembatan jadi")});
		House.Damar->SetActorLocation(FVector(1700.0, 60.0, 98.0), false, nullptr, ETeleportType::TeleportPhysics);
		House.Kirana->SetActorLocation(UHouseStateSubsystem::InteriorOrigin + FVector(270.0, 60.0, 100.0), false, nullptr, ETeleportType::TeleportPhysics);
		return;
	}
	House.bLightsOn = true;
	House.Handle.Phase = LastHandle = EHandlePhase::Installed;
	House.Water.Wheel = 1.0;
	House.Kirana->WearGear();
	for (const TCHAR* Known : {TEXT("panci"), TEXT("lampu nyala"), TEXT("keran terbuka"), TEXT("gerbang terbuka"), TEXT("jembatan jadi")})
	{
		Done.Add(Known);
	}
	ADamarCharacter* Damar = House.Damar.Get();
	if (Beat == EStoryBeat::Titipan)
	{
		Damar->SetActorLocation(FVector(2150.0, 0.0, 98.0), false, nullptr, ETeleportType::TeleportPhysics);
		House.Kirana->SetActorLocation(UHouseStateSubsystem::InteriorOrigin + FVector(300.0, 60.0, 100.0), false, nullptr, ETeleportType::TeleportPhysics);
		return;
	}
	House.Titip.Finish();
	Done.Append({TEXT("rak titipan"), TEXT("pamit")});
	if (Beat == EStoryBeat::Sup || Beat == EStoryBeat::Balon)
	{
		Damar->SetActorLocation(FVector(Beat == EStoryBeat::Sup ? 2230.0 : 1750.0, 0.0, 98.0), false, nullptr, ETeleportType::TeleportPhysics);
		House.Kirana->SetActorLocation(UHouseStateSubsystem::InteriorOrigin + FVector(300.0, 60.0, 100.0), false, nullptr, ETeleportType::TeleportPhysics);
	}
	if (Beat == EStoryBeat::Sup)
	{
		return;
	}
	Done.Append({TEXT("masuk kabut"), TEXT("masak aja"), TEXT("resep")});
	House.Soup.bHatch = House.Soup.bUmbrella = House.Soup.bSalt = House.Soup.bGrass = House.Soup.bCooked = true;
	House.Soup.Round = RdtCellar::Rounds;
	House.Soup.Leaves = FSoupSim::LeavesNeeded;
	House.Soup.Added = 3;
	if (Beat == EStoryBeat::Balon)
	{
		return;
	}
	House.Balloon.bLanded = true;
	if (Beat == EStoryBeat::Kecil)
	{
		Damar->SetActorLocation(FVector(1250.0, 130.0, 98.0), false, nullptr, ETeleportType::TeleportPhysics);
		House.Kirana->SetActorLocation(UHouseStateSubsystem::InteriorOrigin + FVector(300.0, 60.0, 100.0), false, nullptr, ETeleportType::TeleportPhysics);
		return;
	}
	if (AWaterGate* Found = Gate.Get())
	{
		Found->bCatGone = true;
	}
	Damar->SetActorLocation(RdtGarden::Gate + FVector(0.0, 640.0, 98.0), false, nullptr, ETeleportType::TeleportPhysics);
	House.Memories.Found = FRdtMemories::AllFound;
	House.Memories.Oyen.bRoused = true;
	Resize(true);
}

void FRdtStory::Resize(bool bTiny)
{
	AKiranaCharacter* Kirana = House.Kirana.Get();
	House.bTiny = bTiny;
	Kirana->GetCharacterMovement()->StopMovementImmediately();
	Kirana->SetTiny(bTiny);
	const FVector Spot = bTiny ? House.GetRoomSpace().TransformPosition(RdtGiant::Start) + FVector(0.0, 0.0, 100.0) : UHouseStateSubsystem::InteriorOrigin + FVector(-330.0, 108.0, 100.0);
	Kirana->SetActorLocation(Spot, false, nullptr, ETeleportType::TeleportPhysics);
	if (APlayerController* Player = Cast<APlayerController>(Kirana->GetController()); Player && Player->PlayerCameraManager)
	{
		Player->PlayerCameraManager->StartCameraFade(1.0f, 0.0f, 1.1f, bTiny ? FLinearColor(0.03f, 0.015f, 0.01f) : FLinearColor(1.0f, 0.93f, 0.78f));
	}
}

void FRdtStory::TickTiny(float DeltaTime)
{
	const UWorld* World = Game.GetWorld();
	ADamarCharacter* Damar = House.Damar.Get();
	AKiranaCharacter* Kirana = House.Kirana.Get();
	ARdtGarden* Garden = ARdtGarden::Find(World);
	FOyenSim& Oyen = House.Memories.Oyen;
	if (!Garden)
	{
		return;
	}

	// 1. Oyen mengejar, Damar lari ke kebun samping.
	if (!Oyen.bRoused && Lines.Num() <= 1)
	{
		RdtAsset::Play(World, TEXT("meong"), 0.9f, 0.8f);
		Oyen.Pos = Gate.IsValid() ? FVector2D(Gate->GetActorLocation()) + FVector2D(330.0, 0.0) : FVector2D(2730.0, 0.0);
		Oyen.Prowl();
		if (AWaterGate* Found = Gate.Get())
		{
			Found->bCatGone = true;
		}
	}
	if (Oyen.bRoused && !bStaging && !House.bTiny && Oyen.Size > 1.3 && Lines.Num() == 0 && Once(TEXT("oyen membesar")))
	{
		// Aturan bab ini, terlihat dulu pada Oyen sebelum menimpa Kirana: perasaan yang besar jadi badan yang besar.
		RdtAsset::Play(World, TEXT("raung"), 0.8f, 1.15f);
		House.Quake = 1.4;
		InterruptKeep({TEXT("D?Kok dia makin gede?!"), TEXT("J!Itu marahnya! Badannya ikut besar! Lari, Dam!"),
			TEXT("D!Pintu kebunnya dikunci, Kir! Kuncinya di mana?!"), TEXT("K!Di dapur kayaknya! Kucari! Kamu lari dulu, jangan berhenti!")});
		House.Memories.Escape.bOn = true;
	}
	if (!House.bTiny && !bStaging)
	{
		TickEscape(DeltaTime);
	}
	if (Garden->bGateOpen && Damar->GetActorLocation().Y > RdtGarden::Gate.Y + 150.0)
	{
		Garden->bGateOpen = false;
		bStaging = true;
		House.Memories.Escape.bOn = false;
		// Pintunya menutup tepat di depan hidungnya.
		Oyen.Calm();
		Oyen.Pos = FVector2D(RdtGarden::Gate.X, 610.0);
		House.Quake = 1.8;
		RdtAsset::Play(World, TEXT("bentur_kayu0"), 0.9f, 0.8f);
		// Damar berhenti mendadak: Kirana terlempar ke ruang tamu, tempat ia nanti mengecil. Jadi ruangannya tetap sama.
		House.Jolt += FVector(9.0, 5.0, 0.0);
		RdtAsset::Play(World, TEXT("bentur_lunak0"), 0.9f, 0.8f);
		Kirana->GetCharacterMovement()->StopMovementImmediately();
		Kirana->SetActorLocation(UHouseStateSubsystem::InteriorOrigin + RdtGiant::Start + FVector(0.0, 0.0, 100.0), false, nullptr, ETeleportType::TeleportPhysics);
		Kirana->GoOut(EOut::Dizzy);
		if (APlayerController* Player = Cast<APlayerController>(Kirana->GetController()); Player && Player->PlayerCameraManager)
		{
			Player->PlayerCameraManager->StartCameraFade(1.0f, 0.0f, 0.7f, FLinearColor(0.03f, 0.015f, 0.01f));
		}
		InterruptKeep({TEXT("D Hah... hah... Aman. Nggak muat dia lewat sini."),
			TEXT("K!Aku kelempar sampai ruang tamu, tahu nggak!"),
			TEXT("K!Kebiasaan! Kardus dibuang, rumah dijual, aku tahunya belakangan terus!"),
			TEXT("D!Ngabarin ke mana? Telepon aja nggak pernah kamu angkat!"),
			TEXT("D!Tiga tahun, Kir! Lama-lama aku lupa punya adik!"),
			TEXT("K~...Oh."), TEXT("J?Dam. Rumahnya dengar, lho."),
			TEXT("K~Nggak apa-apa. Bener juga, sih.")});
	}

	// 2. Rumahnya menganggap kecil hati itu harfiah.
	if (bStaging && Lines.Num() == 0 && Once(TEXT("kecil hati")))
	{
		StageTime = 0.0;
		House.bAngry = true;
		RdtAsset::Play(World, TEXT("derit_marah"), 0.8f, 1.1f);
		RdtAsset::Play(World, TEXT("menyusut"), 0.9f, 1.25f);
		if (APlayerController* Player = Cast<APlayerController>(Kirana->GetController()); Player && Player->PlayerCameraManager)
		{
			Player->PlayerCameraManager->StartCameraFade(0.0f, 0.25f, 0.6f, FLinearColor(0.03f, 0.015f, 0.01f), false, true);
		}
	}
	if (Done.Contains(TEXT("kecil hati")) && !House.bTiny)
	{
		const double Before = StageTime;
		StageTime += DeltaTime;
		// Mengecil di depan mata pemain, menyentak tiga kali seperti rumahnya dulu, sebelum layarnya menutup.
		constexpr double Beats[] = {0.7, 1.5, 2.3};
		double Size = 1.0;
		for (const double Beat : Beats)
		{
			Size *= FMath::Lerp(1.0, 0.5, FMath::SmoothStep(Beat, Beat + 0.25, StageTime));
			if (Before < Beat && StageTime >= Beat)
			{
				RdtAsset::Play(World, TEXT("menyusut"), 0.6f, 1.1f + 0.2f * float(Beat));
				ARdtPuffs::Dust(World, Kirana->GetActorLocation() - FVector(0.0, 0.0, 80.0), FVector(30.0, 30.0, 6.0), 10, 14.0f, 90.0f);
				RdtPad::Rumble(Kirana, 0.4f, 0.15f);
			}
		}
		Kirana->SetActorScale3D(FVector(Size));
		if (StageTime > 0.8 && Once(TEXT("makin tinggi")))
		{
			Say({TEXT("K?D-Dam? Mejanya kok makin tinggi?")});
		}
		if (StageTime > 2.1 && Once(TEXT("gelap")))
		{
			if (APlayerController* Player = Cast<APlayerController>(Kirana->GetController()); Player && Player->PlayerCameraManager)
			{
				Player->PlayerCameraManager->StartCameraFade(0.25f, 1.0f, 0.9f, FLinearColor(0.03f, 0.015f, 0.01f), false, true);
			}
		}
		if (StageTime > 3.2)
		{
			Kirana->SetActorScale3D(FVector::OneVector);
			House.bAngry = false;
			Resize(true);
			bStaging = false;
			InterruptKeep({TEXT("D?Kir? Kir! Kamu ke mana?"),
				TEXT("K?Di sini! Di lantai! Aku tinggal segede kancing!"),
				TEXT("J Itu kecil hati namanya. Di rumah ini, kena hatinya, ciut badannya."),
				TEXT("D~Kir. Yang tadi itu aku cuma..."),
				TEXT("K Nanti aja. Dam, kancing! Kancing hati, inget nggak?"),
				TEXT("D Yang dijahit Nenek tiap ada yang nangis? Biar hatinya nggak copot."),
				TEXT("K+Nah! Terus kita umpetin. Tiga di ruang tamu, satu kamu kalungin ke ayam!"),
				TEXT("D+Ayamnya masih di sini, tuh. Yang tiga kamu ambil."),
				TEXT("K!Aku segede kancing, Dam! Itu semua ketinggian!"),
				TEXT("D?Ya udah. Rumahnya mau kuapain biar kamu nyampe?")});
		}
	}
	if (!House.bTiny)
	{
		return;
	}

	// 3. Empat kenangan, urutannya bebas.
	TickFinds();
	TickHints(DeltaTime);
	if (House.Memories.Found == FRdtMemories::AllFound && Lines.Num() == 0)
	{
		if (Once(TEXT("semua kancing")))
		{
			SayKeep({TEXT("K Dam. Dari tadi isinya kita berdua mulu, ya."),
				TEXT("D Iya. Kirain kamu udah lupa."),
				TEXT("K Enak aja."),
				TEXT("D?Kir... Oyen naik ke pagar.")});
		}
		else
		{
			Enter(EStoryBeat::Bos);
		}
	}
}

void FRdtStory::Collect(EMemory Which)
{
	const UWorld* World = Game.GetWorld();
	FRdtMemories& M = House.Memories;
	M.Found |= 1 << int32(Which);
	RdtAsset::Play(World, TEXT("dapat"), 0.9f);
	RdtAsset::Play(World, TEXT("gambang"), 0.6f, 2.0f);
	ARdtPuffs::Splash(World, House.Kirana->GetActorLocation() + FVector(0.0, 0.0, 60.0), 40.0f, 14, 5.0f, 240.0f);
	switch (Which)
	{
	case EMemory::Swing:
		InterruptKeep({TEXT("K+Kancing ayunan! Kamu dorong aku sampai nyangkut di pohon."),
			TEXT("D Seingatku kamu jatuh, aku yang dijewer."),
			TEXT("K Aku udah ngomong ke Nenek kamu nggak sengaja, kok."),
			TEXT("D?Hah? Terus kenapa tetap dijewer?")});
		break;
	case EMemory::Well:
		M.Well.bDone = true;
		InterruptKeep({TEXT("K+Kancing sumur! Ini perahunya dari rapor jelekku, kan?"),
			TEXT("D Raporku itu. Merah tiga. Kamu yang ngajak bikin perahu."),
			TEXT("K?Masa? Bukannya kamu yang ngajarin ngelipatnya?"),
			TEXT("D Nggak tahu, deh. Yang jelas tenggelam.")});
		break;
	case EMemory::Bike:
		InterruptKeep({TEXT("K+Kancing sepeda! Ih, helm kuningku masih ada."),
			TEXT("D Aku yang gowes, kamu yang nyanyi. Sumbang."),
			TEXT("K Kok terus nggak pernah lagi, ya?"),
			TEXT("D Kamu kuliah, Kir. Masa kugowes sampai kota.")});
		break;
	default:
		InterruptKeep({TEXT("K+Celengannya kebuka! Ada kancing, ada... surat utang?"),
			TEXT("K!Damar pinjam lima ribu. Dam! Ini tabunganku!"),
			TEXT("D Buat makan ayam! Kamu sendiri yang nangis minta ayamnya jangan dijual."),
			TEXT("K Oh iya. ...Tetap utang, ya. Lima ribu.")});
		break;
	}
}

void FRdtStory::TickFinds()
{
	const UWorld* World = Game.GetWorld();
	FRdtMemories& M = House.Memories;
	const FVector Feet = House.GetKiranaFeet();
	for (int32 Index = 0; Index < int32(EMemory::Count); ++Index)
	{
		const bool bShown = Index != int32(EMemory::Hens) || M.HasLanded();
		if (bShown && !M.Has(EMemory(Index)) && FVector::Dist2D(Feet, RdtGiant::Hearts[Index]) < 11.0 && FMath::Abs(Feet.Z - RdtGiant::Hearts[Index].Z) < 12.0)
		{
			Collect(EMemory(Index));
		}
	}
	// Manik kenangan: bit 0-7 di ruang raksasa, 8 ke atas di kebun.
	const FVector Brother = House.Damar->GetActorLocation() - FVector(0.0, 0.0, 60.0);
	for (int32 Index = 0; Index < ARdtGiantRoom::Beads + ARdtGarden::Beads; ++Index)
	{
		const bool bInside = Index < ARdtGiantRoom::Beads;
		const uint32 Bit = 1u << (bInside ? Index : Index - ARdtGiantRoom::Beads + 8);
		const bool bTouched = bInside ? FVector::Dist(Feet, ARdtGiantRoom::BeadSpots[Index] - FVector(0.0, 0.0, 4.0)) < 10.0
			: FVector::Dist2D(Brother, ARdtGarden::BeadSpots[Index - ARdtGiantRoom::Beads]) < 62.0;
		if (bTouched && !(M.Beads & Bit))
		{
			M.Beads |= Bit;
			RdtAsset::Play(World, TEXT("dapat"), 0.5f, 1.5f);
			if (Lines.Num() == 0 && Once(TEXT("manik pertama")))
			{
				Say({bInside ? TEXT("K+Ini manik gelang Nenek! Yang putus waktu lebaran itu!") : TEXT("D+Manik gelang Nenek. Oalah, jatuhnya di sini.")});
			}
		}
	}
}

void FRdtStory::TickHints(float DeltaTime)
{
	const UWorld* World = Game.GetWorld();
	FRdtMemories& M = House.Memories;
	const EToy Toy = M.Toy;

	// Bunyi mainan.
	if (Toy == EToy::Swing && LastSwing * M.Swing.Speed < 0.0 && FMath::Abs(M.Swing.Angle) > 4.0)
	{
		RdtAsset::Vary(World, TEXT("derit_halus"), 3, 0.35f, 0.3f, 0.8f);
	}
	LastSwing = M.Swing.Speed;
	if (M.Well.Buckets != LastBuckets)
	{
		LastBuckets = M.Well.Buckets;
		if (Once(TEXT("timba pertama")) && Lines.Num() == 0)
		{
			Say({TEXT("K?Eh, ada air dari cerobong! ...Yah, surut lagi.")});
		}
	}
	if (M.bBell && !bHeardBell)
	{
		RdtAsset::Play(World, TEXT("bel"), 0.8f, FMath::FRandRange(0.97f, 1.03f));
	}
	bHeardBell = M.bBell;
	PedalNoise -= DeltaTime * M.Rail.Power;
	if (Toy == EToy::Bike && PedalNoise < 0.0)
	{
		PedalNoise = 0.22;
		RdtAsset::Play(World, TEXT("kayuh"), 0.35f, 0.85f + 0.4f * float(M.Rail.Power));
	}
	if (M.Herd.CountInside() != LastInside)
	{
		LastInside = M.Herd.CountInside();
		RdtAsset::Play(World, TEXT("petok"), 0.9f);
		if (LastInside == FHerdSim::Count)
		{
			RdtAsset::Play(World, TEXT("kaleng"), 0.8f, 1.2f);
			Interrupt({TEXT("D+Masuk semua. Tutup, tutup!")});
		}
	}
	if (M.Toss >= 0.0 && Once(TEXT("lempar kancing")))
	{
		Interrupt({TEXT("D+Dapat! Kulempar lewat cerobong, ya."), TEXT("K?Aduh! Kena celengan!")});
	}
	if (M.HasLanded() && Once(TEXT("kancing jatuh")))
	{
		RdtAsset::Play(World, TEXT("kaleng"), 0.9f, 0.8f);
		ARdtPuffs::Dust(World, House.GetRoomSpace().TransformPosition(RdtGiant::Hearts[int32(EMemory::Hens)]), FVector(80.0, 80.0, 10.0), 10, 30.0f, 160.0f);
	}

	if (Lines.Num() > 0)
	{
		return;
	}
	if (Toy == EToy::Swing && !M.Has(EMemory::Swing) && Once(TEXT("naik ayunan")))
	{
		Say({TEXT("D Kamu duduk di ayunan lagi, ya. Aku yang dorong."), TEXT("K+Ih, lampu gantungnya ikut goyang!")});
	}
	else if (Toy == EToy::Bike && !M.Has(EMemory::Bike) && Once(TEXT("naik sepeda")))
	{
		Say({TEXT("D+Sepeda Kakek! Kakiku udah nyampe pedalnya sekarang."), TEXT("D Kamu kubonceng. Kabel lampunya kucolok ke rumah, ya."), TEXT("K?Dam, mobil-mobilannya jalan sendiri!")});
	}
	else if (Toy == EToy::Well && !M.Has(EMemory::Well) && Once(TEXT("pegang engkol")))
	{
		Say({TEXT("D Sumurnya masih ada airnya, nih."),
			TEXT("K Di sini perahu kertasnya kandas. Kering."),
			TEXT("D Kutuangin, ya. Awas kepala.")});
	}
	else if (M.Music.IsPlaying() && Once(TEXT("lagu pertama")))
	{
		Say({TEXT("K+Piano kayu Nenek! Masih bunyi!"), TEXT("D?Kir, kok ayamnya pada nengok ke aku?"), TEXT("K+Itu kan lagu Nenek kalau manggil ayam pulang!")});
	}
	else if (Toy == EToy::None && !M.Has(EMemory::Hens) && !M.Music.IsPlaying() && M.Herd.Hens[FHerdSim::Collared].Climb < 0.0
		&& FVector2D::Distance(M.Herd.Hens[FHerdSim::Collared].Pos, FVector2D(House.Damar->GetActorLocation())) < 200.0 && Once(TEXT("ayam kabur")))
	{
		Say({TEXT("D Sini, Yam. Kancingnya dulu. ...Yah, kabur.")});
	}
	BlockedTime = M.Rail.bBlocked ? BlockedTime + DeltaTime : 0.0;
	if (BlockedTime > 1.6 && Once(TEXT("palang")))
	{
		Say({TEXT("K!Yah, ada palang. Nggak bisa lewat."), TEXT("D?Kakek dulu kalau ada palang ngapain, ya...")});
	}
}

void FRdtStory::TickBoss()
{
	const UWorld* World = Game.GetWorld();
	FOyenSim& Oyen = House.Memories.Oyen;
	const TArray<EOyenEvent> Events = MoveTemp(Oyen.Events);
	Oyen.Events.Reset();
	const FVector PawSpot = House.GetRoomSpace().TransformPosition(Oyen.Paw);
	const FVector CatSpot(Oyen.Pos, 60.0);
	if (Oyen.Phase == FOyenSim::Cling && Oyen.Hits > 0 && Lines.Num() == 0 && Once(TEXT("penonton bos")))
	{
		Say({TEXT("U!Itu mereka! Yang tadi terbang!"), TEXT("M!Waduh, kucingnya segede truk!")});
	}
	SetStorm(FMath::FInterpConstantTo(StormNow, Oyen.Phase == FOyenSim::Hunt ? 1.0 : Oyen.Phase == FOyenSim::Home ? 0.0 : 0.75, double(Game.GetWorld()->GetDeltaSeconds()), 0.35));
	for (const EOyenEvent Event : Events)
	{
		switch (Event)
		{
		case EOyenEvent::Slam:
			House.Quake = FMath::Max(House.Quake, 1.2);
			RdtAsset::Play(World, TEXT("cakar"), 1.0f, FMath::FRandRange(0.92f, 1.05f));
			ARdtPuffs::Dust(World, PawSpot, FVector(170.0, 170.0, 20.0), 20, 55.0f, 240.0f);
			House.Jolt += FVector(0.0, 0.0, 9.0);
			Game.Freeze(0.05);
			break;
		case EOyenEvent::Swat:
			RdtAsset::Play(World, TEXT("geram"), 0.8f, 0.9f);
			if (Oyen.Phase == FOyenSim::Cling ? Once(TEXT("pukul dua kali")) : Once(TEXT("terkam dua kali")))
			{
				Interrupt(Oyen.Phase == FOyenSim::Cling ? TArray<const TCHAR*>{TEXT("K?Itu bohongan! Awas yang satunya!"), TEXT("D!Kir, dia ngincar kamu!")}
					: TArray<const TCHAR*>{TEXT("D?Lompat lagi?!"), TEXT("K!Lari terus, Dam, jangan nengok!")});
			}
			break;
		case EOyenEvent::Topple:
			House.Damar->KnockBack(CatSpot);
			RdtAsset::Play(World, TEXT("brak"), 0.7f, 1.1f);
			RdtAsset::Play(World, TEXT("raung"), 0.7f, 1.2f);
			House.Quake = 2.0;
			Game.Freeze(0.08);
			if (Once(TEXT("oleng jatuh")))
			{
				Interrupt({TEXT("D!Aduduh! Kencang banget ngguncangnya!"), TEXT("J!Tahan, Dam! Jangan mau diseret!")});
			}
			break;
		case EOyenEvent::HitKirana:
			House.Kirana->Flatten(PawSpot);
			House.Jolt += FVector(0.0, 0.0, 5.0);
			Game.Freeze(0.14);
			if (Once(TEXT("kena cakar")))
			{
				Interrupt({TEXT("K!Aduh! Aku bukan mainan, Yen!"), TEXT("D Ya gimana, kamunya segede mainan.")});
			}
			break;
		case EOyenEvent::Tickled:
			RdtAsset::Play(World, TEXT("meong"), 0.9f, 0.8f);
			if (Once(TEXT("kelitik")))
			{
				Interrupt({TEXT("K+Dia geli, Dam! Tuh, lupa marahnya!"), TEXT("K!Elus! Mumpung masih kukelitikin!")});
			}
			break;
		case EOyenEvent::Petted:
			RdtAsset::Play(World, TEXT("dengkur"), 0.9f);
			RdtAsset::Play(World, TEXT("menyusut"), 0.5f, 1.4f);
			ARdtPuffs::Splash(World, CatSpot, 20.0f, 8, 3.0f, 90.0f);
			House.Damar->Nudge(CatSpot);
			if (Once(TEXT("elus")))
			{
				Interrupt({TEXT("D?Eh, eh. Dia ngecil dikit!"), TEXT("K+Elus lagi, elus lagi!")});
			}
			else if (Oyen.Hits == 2 && Once(TEXT("masih takut")))
			{
				Interrupt({TEXT("D~Tanganku gemetaran, Kir."), TEXT("K Nggak apa-apa. Sekali lagi, ya?")});
			}
			break;
		case EOyenEvent::Leap:
			RdtAsset::Play(World, TEXT("raung"), 0.7f, 1.25f);
			break;
		case EOyenEvent::Land:
		{
			// Mendarat sebesar itu: tanahnya berdentum dan debunya menyebar melingkar.
			const double Near = FMath::Clamp(1.3 - FVector2D::Distance(Oyen.Pos, FVector2D(House.Damar->GetActorLocation())) / 700.0, 0.2, 1.0);
			RdtAsset::Play(World, TEXT("langkah_raksasa"), 1.0f, 0.75f);
			RdtAsset::Play(World, TEXT("brak"), 0.45f, 0.7f);
			for (int32 Index = 0; Index < 10; ++Index)
			{
				const double Angle = UE_DOUBLE_TWO_PI * Index / 10.0;
				ARdtPuffs::Dust(World, FVector(Oyen.Pos, 6.0) + FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.0) * 34.0 * Oyen.Size, FVector(16.0, 16.0, 6.0), 3, 24.0f, 190.0f);
			}
			House.Quake = FMath::Max(House.Quake, 2.8 * Near);
			House.Jolt += FVector(0.0, 0.0, 6.0 * Near);
			RdtPad::Rumble(House.Damar.Get(), float(0.8 * Near), 0.25f);
			RdtPad::Rumble(House.Kirana.Get(), float(0.4 * Near), 0.2f);
			break;
		}
		case EOyenEvent::HitDamar:
			House.Damar->KnockBack(CatSpot);
			Game.Freeze(0.12);
			RdtAsset::Play(World, TEXT("bentur_lunak0"), 0.9f, 0.7f);
			if (Once(TEXT("diterkam")))
			{
				Interrupt({TEXT("D!Hampir, Kir! Hampir aku ditelan!"), TEXT("K!Dia dari atas, Dam! Lihat atas!")});
			}
			break;
		case EOyenEvent::Bonk:
			RdtAsset::Play(World, TEXT("boing"), 0.8f);
			RdtAsset::Play(World, TEXT("meong"), 0.8f, 0.8f);
			Game.Freeze(0.10);
			break;
		case EOyenEvent::Slash:
			PlaySlash();
			break;
		case EOyenEvent::Skid:
			PlaySkid();
			break;
		case EOyenEvent::Hook:
			// Cakarnya menembus jendela: rumah di tangan Damar tersentak ke belakang, dan di dalam lantainya disapu.
			RdtAsset::Play(World, TEXT("brak"), 0.6f, 1.2f);
			House.Jolt += FVector(10.0, 0.0, 3.0);
			RdtPad::Rumble(House.Damar.Get(), 0.7f, 0.25f);
			RdtPad::Rumble(House.Kirana.Get(), 0.5f, 0.2f);
			if (Once(TEXT("cakar masuk")))
			{
				Interrupt({TEXT("K!Dam, cakarnya masuk jendela! Nyangkut di papan!"), TEXT("D!Kuseret! Kamu cubit, Kir, cubit!")});
			}
			break;
		case EOyenEvent::Pinched:
			RdtAsset::Play(World, TEXT("meong"), 1.0f, 1.2f);
			RdtAsset::Play(World, TEXT("ptuih"), 0.6f, 1.2f);
			ARdtPuffs::Dust(World, PawSpot, FVector(90.0, 90.0, 20.0), 12, 40.0f, 200.0f);
			House.Jolt += FVector(-7.0, 0.0, 2.0);
			Game.Freeze(0.07);
			if (Once(TEXT("cubit")))
			{
				Interrupt({TEXT("K+Rasain! Kucubit kelingkingnya!"), TEXT("D!Dia balik lagi! Lari!")});
			}
			break;
		case EOyenEvent::Freed:
			RdtAsset::Play(World, TEXT("geram"), 0.8f, 1.05f);
			if (Once(TEXT("cakar lepas")))
			{
				Interrupt({TEXT("K!Yah, lepas! Kurang cepat!")});
			}
			break;
		case EOyenEvent::Crash:
			for (const FOyenSim::FDrop& Item : Oyen.Drops)
			{
				if (Item.Left <= 0.0 && Item.Left > -0.12)
				{
					ARdtPuffs::Dust(World, House.GetRoomSpace().TransformPosition(FVector(Item.Spot, 2.0)), FVector(90.0, 90.0, 12.0), 10, 40.0f, 210.0f);
				}
			}
			RdtAsset::Vary(World, TEXT("bentur_keramik"), 3, 0.7f, 0.12f);
			RdtPad::Rumble(House.Kirana.Get(), 0.4f, 0.1f);
			if (Once(TEXT("barang jatuh")))
			{
				Interrupt({TEXT("K!Rak Nenek rontok semua! Awas kepalaku!"), TEXT("D!Dia lompatnya kenceng banget, Kir!")});
			}
			break;
		case EOyenEvent::Downed:
			Oyen.Pos = RdtGarden::KeepClear(FVector2D(House.Damar->GetActorLocation()) + FVector2D(House.Damar->GetActorLocation().X > 1355.0 ? -700.0 : 700.0, 120.0), 60.0);
			ShowDowned();
			break;
		case EOyenEvent::PhaseCling:
			RdtAsset::Play(World, TEXT("raung"), 0.9f, 1.0f);
			House.Quake = 2.4;
			Interrupt({TEXT("D!Dia mau nemplok ke rumahnya! Berat, Kir, berat!"), TEXT("K!Tahan, Dam! Cakarnya biar aku yang urus!")});
			break;
		case EOyenEvent::PhaseHunt:
			RdtAsset::Play(World, TEXT("raung"), 1.0f, 0.85f);
			ARdtPuffs::Dust(World, FVector(Oyen.Pos, 10.0), FVector(120.0, 120.0, 10.0), 26, 34.0f, 260.0f);
			House.Quake = 3.2;
			RdtPad::Rumble(House.Damar.Get(), 0.9f, 0.8f);
			Interrupt({TEXT("D!Lho, malah makin gede! Dia mau nerkam!"),
				TEXT("K?Dam, matanya ngikutin bola benang di sini, lho.")});
			break;
		case EOyenEvent::PhaseHome:
			RdtAsset::Play(World, TEXT("menyusut"), 0.9f, 0.8f);
			InterruptKeep({TEXT("D?Ngecil dia. ...Kok mukanya gitu."),
				TEXT("K Capek, kali. Dari tadi nggak ada tempat tidur."),
				TEXT("D Ada satu kardus lagi di kebun. Isinya baju Nenek. Belum berani kubuang."),
				TEXT("K Kalau Nenek nyanyi, dia pasti ngantuk. Kucoba, ya.")});
			break;
		case EOyenEvent::Sleep:
			RdtAsset::Play(World, TEXT("dengkur"), 1.0f, 0.9f);
			bStaging = true;
			StageTime = 0.0;
			InterruptKeep({TEXT("K Tidur dia. ...Dam, yang dipeluk itu daster Nenek."),
				TEXT("D~Yang kubuang kemarin selimutnya Nenek. Nggak kulihat dulu isinya."),
				TEXT("K~Dia nyari Nenek, Dam."),
				TEXT("D~Tiap sore dia duduk di pintu. Kukira minta makan."),
				TEXT("D~Maaf ya, Yen."),
				TEXT("K~Kamu juga capek, ya?"),
				TEXT("D~...Capek, Kir. Makanya rumahnya mau kujual. Nggak sanggup lagi aku, sendirian."),
				TEXT("K~Maaf. Aku kelamaan nggak pulangnya."),
				TEXT("K?Eh... Dam? Lantainya kok makin jauh?")});
			break;
		}
	}
	// Gambangnya juga berbunyi di babak terakhir, jadi manik masih bisa dipungut.
	TickFinds();

	if (!bStaging || Lines.Num() > 0)
	{
		return;
	}
	StageTime += Game.GetWorld()->GetDeltaSeconds();
	if (Once(TEXT("berbesar hati")))
	{
		StageTime = 0.0;
		RdtAsset::Play(World, TEXT("menyusut"), 0.9f, 0.7f);
		RdtAsset::Play(World, TEXT("dapat"), 0.8f, 0.8f);
		if (APlayerController* Player = Cast<APlayerController>(House.Kirana->GetController()); Player && Player->PlayerCameraManager)
		{
			Player->PlayerCameraManager->StartCameraFade(0.0f, 1.0f, 1.2f, FLinearColor(1.0f, 0.93f, 0.78f), false, true);
		}
	}
	House.Kirana->SetActorScale3D(FVector(1.0 + 2.2 * FMath::Square(FMath::Clamp(StageTime / 1.3, 0.0, 1.0))));
	if (StageTime > 1.3)
	{
		House.Kirana->SetActorScale3D(FVector::OneVector);
		bStaging = false;
		Resize(false);
		Enter(EStoryBeat::Selesai);
	}
}

FString FRdtStory::GetTinyObjective(bool bDamar) const
{
	const FRdtMemories& M = House.Memories;
	if (!House.bTiny)
	{
		const ARdtGarden* Garden = ARdtGarden::Find(Game.GetWorld());
		return bDamar && Garden && Garden->bGateOpen ? FString(TEXT("Masuk ke kebun!")) : GetEscapeObjective(bDamar);
	}
	if (M.Found == FRdtMemories::AllFound)
	{
		return FString();
	}
	const FString Count = FString::Printf(TEXT(" (%d/4)"), M.CountFound());
	switch (M.Toy)
	{
	case EToy::Swing:
		if (!M.Has(EMemory::Swing))
		{
			return bDamar ? TEXT("Dorong {Panah} kiri kanan. Tahan {Enter} biar diam") : TEXT("Ambil kancing hatinya");
		}
		break;
	case EToy::Well:
		if (!M.Has(EMemory::Well))
		{
			return bDamar ? TEXT("Tahan {Atas} buat menimba air") : M.Well.bPlugged ? TEXT("Ambil kancing hatinya") : TEXT("Bikin airnya nggak surut");
		}
		break;
	case EToy::Bike:
		if (!M.Has(EMemory::Bike))
		{
			return bDamar ? TEXT("Tahan {Atas} buat gowes. Tahan {Enter} buat bel") : TEXT("Ambil kancing hatinya");
		}
		break;
	default:
		if (M.Music.IsPlaying() && !M.Has(EMemory::Hens) && M.Herd.CountInside() < FHerdSim::Count)
		{
			return bDamar ? TEXT("Masukkan ayamnya ke kandang") : TEXT("Jaga lagunya jangan putus");
		}
		if (M.CanTakeCollar())
		{
			return bDamar ? TEXT("Ambil kancing di leher ayam") : TEXT("Cari kancing hati") + Count;
		}
		if (!M.Has(EMemory::Hens) && M.Toss >= 0.0 && !bDamar)
		{
			return TEXT("Ambil kancing yang jatuh");
		}
		if (bDamar)
		{
			// Yang tersisa cuma yang di ayam, atau masih ada yang ketinggian di dalam.
			return (M.CountFound() == 3 && !M.Has(EMemory::Hens) ? TEXT("Tangkap ayam yang pakai kancing") : TEXT("Bantu Kirana sampai ke kancingnya")) + Count;
		}
		return TEXT("Cari kancing hati") + Count;
	}
	return bDamar ? TEXT("Angkat rumahnya ({P}), cari kancing berikutnya") + Count : TEXT("Cari kancing hati berikutnya") + Count;
}

FString FRdtStory::GetBossObjective(bool bDamar) const
{
	const FOyenSim& Oyen = House.Memories.Oyen;
	if (bStaging)
	{
		return FString();
	}
	const auto IsUnderFall = [&Oyen]
	{
		for (const FOyenSim::FDrop& Item : Oyen.Drops)
		{
			if (Item.Left > 0.0)
			{
				return true;
			}
		}
		return false;
	};
	switch (Oyen.Phase)
	{
	case FOyenSim::Run:
		if (Oyen.Mood == EOyen::Hooked && Oyen.Time > FOyenSim::RakeTime)
		{
			return bDamar ? TEXT("Terus lari! Cakarnya nyangkut!") : TEXT("CUBIT cakarnya!");
		}
		if (Oyen.IsRaking())
		{
			return bDamar ? TEXT("BELOK!") : TEXT("LOMPATI cakarnya!");
		}
		return bDamar ? TEXT("Lari! Jangan sampai kena cakar") : TEXT("Siap-siap, cakarnya mau masuk");
	case FOyenSim::Cling:
		if (Oyen.Mood == EOyen::Ticklish)
		{
			return bDamar ? TEXT("Dia lagi geli! Maju, elus!") : TEXT("Terus kelitiki, jangan berhenti!");
		}
		if (Oyen.Mood == EOyen::Stuck)
		{
			return bDamar ? TEXT("Kakinya nyangkut! Tahan!") : TEXT("Kakinya NYANGKUT!");
		}
		return !bDamar ? TEXT("Hindari cakarnya! Cari kelemahan Oyen") : Oyen.IsClinging() ? TEXT("Jangan sampai jatuh!") : TEXT("Oyen mau nemplok!");
	case FOyenSim::Hunt:
		if (!bDamar && IsUnderFall())
		{
			return TEXT("Awas kejatuhan barang!");
		}
		if (Oyen.Mood == EOyen::Peeking)
		{
			if (!bDamar)
			{
				return Oyen.IsBallAimed() ? TEXT("SEKARANG!") : TEXT("Oyen ngintip!");
			}
			return Oyen.IsBallAimed() ? TEXT("Tahan di situ!") : TEXT("Oyen ngintip!");
		}
		return bDamar ? (Oyen.IsLocked() ? TEXT("MINGGIR!") : TEXT("Lari dari Oyen!")) : TEXT("Jaga benangnya, Oyen suka lihat itu");
	default:
		return TEXT("Bikin Oyen tenang");
	}
}

FString FRdtStory::GetObjective(bool bDamar) const
{
	const FWaterSim& Water = House.Water;
	if (House.bTrail)
	{
		return GetTrailObjective(bDamar);
	}
	if (House.bNight && House.Beat <= EStoryBeat::Intip && House.Beat != EStoryBeat::Angkat)
	{
		return GetNightObjective(bDamar);
	}
	switch (House.Beat)
	{
	case EStoryBeat::Angkat:
		return bDamar ? TEXT("Angkat rumahnya") : FString();
	case EStoryBeat::Intip:
		if (IsHunting(0, true))
		{
			const bool bKnown = Done.Contains(TEXT("catatan pot"));
			return bDamar ? (bKnown ? TEXT("Cari pot yang ditulis Nenek") : TEXT("Cari kunci di bawah pot halaman")) : bKnown ? TEXT("Tunggu Damar ambil kuncinya") : TEXT("Cari catatan Nenek di ruang tamu");
		}
		return bDamar && !Done.Contains(TEXT("mata raksasa")) ? TEXT("Tahan {IJKL} buat ngintip") : FString();
	case EStoryBeat::Jembatan:
		if (House.Cabinet->GetSim().Phase == ESlidePhase::Bridged)
		{
			return bDamar ? TEXT("Kirana lagi nyeberang") : TEXT("Nyeberang ke dapur");
		}
		if (!Done.Contains(TEXT("lemari geser")))
		{
			return bDamar ? TEXT("Bantu Kirana nyeberang ke dapur") : TEXT("Cari cara nyeberang ke dapur");
		}
		return bDamar ? TEXT("Bantu Kirana nyeberang ke dapur") : TEXT("Cari cara nyeberang ke dapur");
	case EStoryBeat::Tangga:
		return GetStairsObjective(bDamar);
	case EStoryBeat::Talang:
		return GetGutterObjective(bDamar);
	case EStoryBeat::Tempuran:
		return GetConfluenceObjective(bDamar);
	case EStoryBeat::Bak:
		return GetBakObjective(bDamar);
	case EStoryBeat::Gorong:
		return GetPipeObjective(bDamar);
	case EStoryBeat::Balai:
		return GetHallObjective(bDamar);
	case EStoryBeat::Angkot:
		return GetRideObjective(bDamar);
	case EStoryBeat::Lereng:
		return GetSlopeObjective(bDamar);
	case EStoryBeat::Kincir:
		return GetMendObjective(bDamar);
	case EStoryBeat::Sumber:
		return GetSpringObjective(bDamar);
	case EStoryBeat::Air:
		if (!House.bTinSeen)
		{
			return bDamar ? TEXT("Bantu Kirana cari gagang keran") : TEXT("Cari gagang keran di dapur");
		}
		if (House.Handle.Phase == EHandlePhase::Shelf)
		{
			return bDamar ? TEXT("Turunkan kaleng dari atas rak") : TEXT("Ambil kaleng di atas rak");
		}
		if (House.Handle.Phase < EHandlePhase::Held)
		{
			return bDamar ? TEXT("Bantu Kirana ambil kalengnya") : TEXT("Ambil gagang keran");
		}
		if (!Water.bTapOpen && Water.Wheel < 1.0)
		{
			return bDamar ? TEXT("Cari cara muterin kincir") : TEXT("Alirkan air di dapur");
		}
		if (Water.Wheel < 1.0)
		{
			return bDamar ? TEXT("Bawa air dapur ke kincir") : TEXT("Airnya naik! Jangan sampai hanyut");
		}
		return bDamar ? TEXT("Lewat gerbang") : FString();
	case EStoryBeat::Titipan:
		return GetTitipObjective(bDamar);
	case EStoryBeat::Sup:
		return GetSoupObjective(bDamar);
	case EStoryBeat::Balon:
		return GetBalloonObjective(bDamar);
	case EStoryBeat::Kecil:
		return GetTinyObjective(bDamar);
	case EStoryBeat::Bos:
		return GetBossObjective(bDamar);
	default:
		return FString();
	}
}
