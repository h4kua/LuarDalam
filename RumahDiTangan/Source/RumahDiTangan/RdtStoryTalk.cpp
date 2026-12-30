// Obrolan dengan Pak Jago: siapa dia, kenapa rumahnya bisa ciut, dan apa jadinya kalau tidak balik.
// Muncul di sela permainan saat suasananya tenang, urut dari yang paling ingin ditanyakan. Tidak pernah memberi jawaban teka-teki.
// Beberapa jawabannya janggal dengan sengaja. Alasannya baru ketahuan di akhir bab, di PlayConfession.
#include "HouseStateSubsystem.h"
#include "RdtCharacters.h"
#include "RdtGameMode.h"
#include "RdtStory.h"
#include "RumahDiTangan.h"

namespace
{
	struct FTalk
	{
		/** Bagian paling awal dan paling akhir untuk obrolan ini. */
		EStoryBeat From, To;
		TArray<const TCHAR*> Lines;
	};

	const TArray<FTalk>& Talks()
	{
		static const TArray<FTalk> All = {
			// Yang diobrolkannya dengan Nenek.
			{EStoryBeat::Intip, EStoryBeat::Sumber, {TEXT("K Pak Jago, kalau sama Nenek ngobrolin apa, sih?"), TEXT("J Cuaca. Harga cabai. Kalian."),
				TEXT("D?Kami kenapa?"), TEXT("J Tiap pagi dia nanya, Kirana sudah telepon belum. Kubilang, besok mungkin."), TEXT("K~Aku pernah nelepon, kok. ...Lebaran.")}},
			// Kenapa.
			{EStoryBeat::Jembatan, EStoryBeat::Sumber, {TEXT("K?Kok rumah bisa nurut omongan Kakek, sih?"), TEXT("J Dia ngomongnya sambil masang tiang pertama. Kena kayunya, ya meresap."),
				TEXT("D Itu kan cuma omongan."), TEXT("J!Cuma, katanya! Coba bilang begitu di depan tiangnya!"),
				TEXT("K?Lho, kok kamu yang tersinggung?"), TEXT("J ...Aku kan nempel di atapnya. Ikut ciut juga.")}},
			// Pernah terjadi, dan pernah pulih.
			{EStoryBeat::Tangga, EStoryBeat::Titipan, {TEXT("D?Bisa balik gede nggak, ini?"), TEXT("J Pernah, dulu. Kakek sama Nenek ribut, rumahnya tinggal segede kandang ayam."),
				TEXT("K?Ribut apaan?"), TEXT("J Garam."), TEXT("K+Garam?!"), TEXT("J Yang satu bilang kurang, yang satu bilang pas. Subuh baru baikan, rumahnya gede lagi.")}},
			// Taruhannya.
			{EStoryBeat::Kincir, EStoryBeat::Titipan, {TEXT("K?Kalau besok pagi masih segini, gimana?"), TEXT("J Pembelinya enak. Tinggal dikantongin."),
				TEXT("K!Akunya masih di dalam!"), TEXT("J Ya ikut. Aku juga."), TEXT("D Nggak ada yang ngantongin siapa-siapa. Jalan, jalan.")}},
			// Kakinya dipaku.
			{EStoryBeat::Sumber, EStoryBeat::Titipan, {TEXT("D Pak Jago kenapa nggak turun aja, sih? Bantuin."), TEXT("J Kakiku dipaku ke atap. Jauh sedikit dari rumah, aku lemas."),
				TEXT("K?Pernah nyoba kabur?"), TEXT("J Sekali. Ada ayam betina di atap Bu Minah, cantik sekali. Kudekati, ternyata antena.")}},
			// Cita-citanya.
			{EStoryBeat::Air, EStoryBeat::Sup, {TEXT("K Itu gamelan pesta, ya? Pak Jago nggak ikut?"), TEXT("J Tiap tahun aku latihan jadi pembawa acara. Hadirin yang saya hormati, begitu."),
				TEXT("K+Bagus, kok! Terus?"), TEXT("J Terus nggak ada yang ngundang. Aku kan di atap."), TEXT("D+Tahun ini kuundang. Beneran."), TEXT("J?...Jam berapa? Aku harus siap-siap.")}},
			// Yang tidak mau dijawabnya.
			{EStoryBeat::Sup, EStoryBeat::Balon, {TEXT("K~Pak Jago. Waktu Nenek sakit, kamu tahu?"), TEXT("J Tahu. Tiap malam kudengar batuknya, dari semua dinding."),
				TEXT("D?Dinding? Kamu kan di atap."), TEXT("J?Eh. Iya. Atap. Dari atap maksudku.") , TEXT("K~Aku tahunya pas udah telat."), TEXT("J Soal itu tanya kakakmu. Jangan aku.")}},
			// Kecil hati.
			{EStoryBeat::Kecil, EStoryBeat::Kecil, {TEXT("K?Pak Jago, aku bisa gede lagi nggak, sih?"), TEXT("J Badanmu nggak kenapa-kenapa. Yang ciut itu hatimu."),
				TEXT("K~Kalau nggak balik-balik?"), TEXT("J Makanya cari kancingnya. Jahitan Nenek itu susah lepasnya.")}},
		};
		return All;
	}
}

void FRdtStory::SkipTalks(EStoryBeat Beat)
{
	for (int32 Index = 0; Index < Talks().Num(); ++Index)
	{
		if (Talks()[Index].From < Beat)
		{
			Talked.Add(Index);
		}
	}
}

void FRdtStory::TickTalk(float DeltaTime)
{
	if (TalkNow != INDEX_NONE)
	{
		const TArray<const TCHAR*>& Texts = Talks()[TalkNow].Lines;
		const int32 At = Lines.Num() > 0 ? Texts.IndexOfByPredicate([this](const TCHAR* Text) { return Lines[0].Raw == Text; }) : INDEX_NONE;
		if (At != INDEX_NONE)
		{
			TalkLine = At;
			return;
		}
		UE_LOG(LogRdt, Display, TEXT("RDT_OBROLAN|%d|%d dari %d kalimat|babak %d"), TalkNow + 1, TalkLine + 1, Texts.Num(), int32(House.Beat));
		// Terpotong kejadian sebelum intinya terdengar: diulang nanti, sekali saja.
		if (TalkLine + 2 < Texts.Num() && !TalkCut.Contains(TalkNow))
		{
			TalkCut.Add(TalkNow);
			Talked.Remove(TalkNow);
			TalkWait = 22.0;
		}
		TalkNow = INDEX_NONE;
	}
	TalkWait -= DeltaTime;
	const bool bCalm = (House.Beat == EStoryBeat::Intip && Done.Contains(TEXT("cari kunci"))) || House.Beat == EStoryBeat::Jembatan || House.Beat == EStoryBeat::Tangga || (House.Beat == EStoryBeat::Kincir && !House.Mend.bScope)
		|| (House.Beat == EStoryBeat::Sumber && !House.Spring.bInside) || (House.Beat == EStoryBeat::Air && !House.bTinSeen) || (House.Beat == EStoryBeat::Titipan && House.Titip.Where == ETitip::Rack)
		|| (House.Beat == EStoryBeat::Sup && !House.bCellar && !House.Soup.IsCooking()) || (House.Beat == EStoryBeat::Kecil && House.bTiny && House.Memories.Toy == EToy::None);
	if (!bCalm || Lines.Num() > 0 || bStaging || IsQuiet() || Game.GetPhoto() || BeatTime < 6.0)
	{
		TalkQuiet = 0.0;
		return;
	}
	TalkQuiet += DeltaTime;
	if (TalkQuiet < TalkPause || TalkWait > 0.0)
	{
		return;
	}
	for (int32 Index = 0; Index < Talks().Num(); ++Index)
	{
		const FTalk& One = Talks()[Index];
		if (!House.bNight && !Talked.Contains(Index) && House.Beat >= One.From && House.Beat <= One.To)
		{
			Talked.Add(Index);
			TalkNow = Index;
			TalkLine = 0;
			TalkWait = TalkGap;
			LookWait = FMath::Max(LookWait, 14.0);
			Say(One.Lines);
			return;
		}
	}
}
