#pragma once

#include "CoreMinimal.h"
#include "HouseStateSubsystem.h"
#include "RdtLessons.h"
#include "RdtTrail.h"
#include "RdtWater.h"
#include "UObject/StrongObjectPtr.h"

class ARdtGameMode;
class ARdtCharacter;
class AWaterGate;
class UAudioComponent;
class UMaterialInstanceDynamic;
class FRdtAmbience;

/** Suasana hati pembicara. Urutannya sama dengan urutan potret di Tools/potret.py. */
enum class ERdtMood : uint8
{
	Calm,
	Angry,
	Surprised,
	Happy,
	/** Ditulis "~" di naskah. Potretnya di baris keempat lembarnya. */
	Sad
};

struct FRdtLine
{
	bool bDamar = true;
	/** Suara Nenek yang bercerita. Ditulis di pita bawah adegan, tanpa potret. */
	bool bNenek = false;
	/** Pak Jago, ayam besi penunjuk arah di atap. */
	bool bJago = false;
	ERdtMood Mood = ERdtMood::Calm;
	FString Text;
	/** Kalimat asli di naskah, penunjuk rekaman pengisi suaranya. */
	FString Raw;
	/** Huruf pembicaranya: D, K, J, N, C catatan Nenek, H papan Kakek, M Bu Minah, U Ucup, R Pak Darto. */
	TCHAR Who = TEXT('K');
	/** Kalimat yang memberi tahu tujuan. Celetukan lain boleh menyela, tetapi tidak menghapusnya. */
	bool bKeep = false;
	bool IsKirana() const { return Who == TEXT('K'); }
};

/** Sutradara: urutan cerita, dialog, dan suara. Aturan mainnya sendiri tetap di aktor masing-masing. */
class FRdtStory
{
public:
	/** Langit pada jam ini, dan jam mulai sebuah bagian. Lihat RdtStoryLangit.cpp. */
	static struct FRdtAir AirAt(double Hour);
	static double StartHour(EStoryBeat Beat);

	/** Berapa kali pemain bertanya ke Pak Jago. */
	int32 GetAsks() const { return JagoAsks; }
	ETrail GetTrail() const { return Trail; }
	/** Tangga Air: rumahnya diangkat lagi dari rakit di ujung saluran. */
	void LiftFromRaft();
	/** Balai: rumahnya ditaruh di meja depan proyektor, dan Kirana jadi bayangan. */
	void SeatHouse();
	FRdtStory(ARdtGameMode& InGame, EStoryBeat InStart);

	void Tick(float DeltaTime);

	/** Huruf pertama menandai pembicaranya: lihat FRdtLine::Who. Huruf kedua suasana hatinya: spasi biasa, ! marah, ? kaget, + senang. */
	void Say(const TArray<const TCHAR*>& Texts);
	/** Membuang semua ucapan yang tersisa. */
	/** Mengosongkan antrean. Kalimat yang sedang terucap diselesaikan dulu, kecuali bNow. */
	void Hush(bool bNow = false);
	/** Kalimat pertamanya sedang diucapkan. Surat Nenek tidak punya rekaman, jadi dihitung dari hurufnya. */
	bool IsMidWord() const { return Lines.Num() > 0 && bVoiced && (VoiceLong > 0.0 ? LineHold < VoiceLong : Letters < Lines[0].Text.Len() || LineHold < 0.6); }

	/** Menyelesaikan kalimat yang sedang diucapkan, atau pindah ke kalimat berikutnya. */
	/** bPlayer = pemain yang menekan tombolnya. Yang lewat sendiri tidak berbunyi, supaya tidak menabrak kalimat berikutnya. */
	void SkipLine(bool bPlayer = true);

	/** Kalimat yang sedang tampil. Kosong kalau tidak ada yang bicara. */
	const FRdtLine* GetLine() const { return Lines.Num() > 0 ? &Lines[0] : nullptr; }
	FString GetSpoken() const { return Lines.Num() > 0 ? Lines[0].Text.Left(FMath::FloorToInt32(Letters)) : FString(); }

	/** Banyaknya huruf yang sudah terucap, termasuk pecahannya, untuk gerak huruf di layar. */
	double GetLetters() const { return Letters; }

	/** Naik satu setiap kali kalimat baru mulai. */
	int32 GetLineNumber() const { return LineNumber; }

	/** Petunjuk singkat untuk satu pemain. */
	FString GetObjective(bool bDamar) const;
	/** Tombol yang berguna untuk tugas itu dan akibatnya. Tombolnya boleh kosong. Di RdtStoryTugas.cpp. */
	TPair<FString, FString> GetHow(bool bDamar) const;

	/** Tempat tujuan berikutnya di dunia, ditunjuk Pak Jago dan penanda di layar. Kosong kalau tugasnya tidak punya tempat. Di RdtStoryGuide.cpp. */
	TOptional<FVector> GetGoal(bool bDamar) const;
	/** Tujuan yang boleh ditunjuk di layar. Selama barangnya masih harus dicari, panahnya menunggu sampai pemainnya buntu. Di RdtStorySearch.cpp. */
	TOptional<FVector> GetShownGoal(bool bDamar) const;
	/** Memeriksa tempat di dekatnya. Kosong kalau tidak ada yang bisa diperiksa. */
	TOptional<FVector> Rummage(bool bDamar);
	/** Kirana mendorong pintu kamar yang digembok. Tidak ada tombolnya. */
	bool TryLock(const FVector2D& Push);
	TPair<FString, FString> GetNookPrompt(bool bDamar) const;
	/** Tempat berikutnya yang diperiksa pemain otomatis, di dalam memakai cm rumah. */
	TOptional<FVector> GetNookSpot(bool bDamar) const;

	/** Daftar Nenek: benang merah bab ini. Yang sudah beres dicentang. */
	static const TArray<const TCHAR*>& GetList();
	int32 GetListDone() const;
	/** Detik sejak daftarnya muncul di layar karena ada yang baru dicentang. */
	double GetListAge() const { return ListAge; }
	/** Kejadian sekali jalan yang sudah lewat. Dipakai pemain otomatis. */
	/** Kartu tutorial kedua pemain. */
	FRdtLessons Lessons;
	/** Damar menekan tombol pakai di samping rumahnya, di awal cerita. */
	bool LiftHouse();
	/** Dikejar di halaman: Damar memutar kunci, Kirana melempar kunci atau panci. Benar kalau ada yang dilakukan. */
	bool DoEscapeAct(bool bDamar);
	/** Malam pembuka: memasang papan, menambal genteng, dan memeriksa halaman. */
	bool DoNightAct(bool bDamar);
	TPair<FString, FString> GetNightPrompt(bool bDamar) const;
	TPair<FString, FString> GetEscapePrompt(bool bDamar) const;
	bool Knows(const TCHAR* Event) const { return Done.Contains(Event); }
	static constexpr double ListLong = 4.6;

	/** Meminta petunjuk Pak Jago. Pertanyaan kedua untuk tugas yang sama dijawab lebih jelas. */
	void AskJago();
	/** Benar selama Pak Jago sedang mengucapkan sesuatu. */
	bool IsJagoTalking() const { return Lines.Num() > 0 && Lines[0].bJago && IsSpeaking(); }
	/** Suaranya masih terdengar, atau tulisannya masih berjalan kalau kalimatnya tidak bersuara. */
	bool IsSpeaking() const { return Lines.Num() > 0 && (VoiceLong > 0.0 ? LineHold < VoiceLong : Letters < Lines[0].Text.Len()); }
	/** Mulutnya terbuka tepat saat suaranya berbunyi. Kosong kalau kalimat ini tidak punya suara. */
	TOptional<bool> GetLips() const;

	/** Sedang ada adegan yang tidak boleh disela, misalnya Kirana mengecil. */
	bool IsStaging() const { return bStaging; }
	/** Memanggil pasangannya yang baru pingsan. */
	void CallOut(bool bDamar);

	/** Detik sejak bagian cerita ini mulai. */
	double GetBeatTime() const { return BeatTime; }

	/** Detik sejak kartu tujuan bab ini muncul. Kurang dari nol berarti belum waktunya. */
	double GetGoalAge() const { return GoalAge; }
	static constexpr double GoalLong = 5.5;

	/** Layarnya sedang dipakai satu hal penting: nama tokoh, tujuan bab, atau obrolan pembuka. Petunjuk lain menunggu giliran. */
	bool IsQuiet() const;
	/** Obrolan pendek waktu yang satu mengetuk rumahnya tanpa ada perlu. Gagal kalau sedang ada yang bicara. */
	bool ChatGreeting(bool bFromDamar);
	int32 Greeted[2] = {0, 0};
	/** Barang titipan yang meleset dari tangan pemiliknya. */
	int32 Dropped = 0;
	/** Mulai dari gua, bagian atas layar dipakai meteran, jadi kartu tutorialnya di bawah dan bergantian dengan percakapan. */
	bool TeachesLow() const;
	/** Kartu tutorialnya boleh tampil sekarang. Yang tidak kelihatan tidak dihitung sudah dibaca. */
	bool CanTeach() const;
	/** Lama nama tokoh tampil di awal bermain. */
	static constexpr double NameLong = 3.8;
	double GetPlayTime() const { return PlayTime; }

	/** Ukuran rumah pada detik tertentu saat menyusut. */
	static double ShrinkSize(double Time);
	static constexpr double ShrinkStart = 2.2;
	static constexpr double ShrinkEnd = 5.8;

private:
	ARdtGameMode& Game;
	UHouseStateSubsystem& House;
	TWeakObjectPtr<AWaterGate> Gate;
	EStoryBeat Start = EStoryBeat::Bertengkar;
	bool bReady = false;

	double BeatTime = 0.0;
	double GoalAge = -1.0;
	/** Detik bermain di luar adegan. */
	double PlayTime = 0.0;
	TArray<FRdtLine> Lines;
	double Letters = 0.0;
	double LineHold = 0.0;
	/** Tarikan napas: di koma, di akhir kalimat, dan sebelum orang lain menjawab. */
	double Breath = 0.0;
	int32 Blips = 0;
	int32 LineNumber = 0;

	/** Hal yang sudah pernah dikatakan atau dibunyikan. */
	TSet<FName> Done;
	int32 LastCrash = 0;
	int32 LastFall = 0;
	int32 LastLost = 0;
	int32 WashCount = 0;
	double WetTime = 0.0;
	double MissTime = 0.0;
	double LastHouseSize = 1.0;
	EHandlePhase LastHandle = EHandlePhase::Shelf;

	/** Rekaman kalimat yang sedang diucapkan, dan panjangnya. Tanpa rekaman, tokohnya bergumam mengikuti huruf hidup. */
	TWeakObjectPtr<UAudioComponent> Voice;
	double VoiceLong = 0.0, BlipWait = 0.0;
	const char* Lips = nullptr;
	bool bVoiced = false;
	/** Pemilik suaranya, supaya terdengar dari sisi layarnya. Pak Jago dan Nenek di tengah. */
	const UObject* Mouth(const FRdtLine& Line) const;
	void Mumble(const FRdtLine& Line, int32 At);
	TWeakObjectPtr<UAudioComponent> Song, TapSound, PourSound, SlideSound, WheelSound, BoilSound, FlySound;
	/** Suara latar tiap tempat dan musik tiap bagian. */
	TSharedPtr<FRdtAmbience> Ambience;
	/** Lampion di jalan bukit yang seharusnya sudah menyala pada bagian cerita ini. */
	void LightHill();
	/** Dalam adegan: menyalakan lampion satu demi satu. */
	void LightLanterns(double Time, int32 From, double Delay, double Gap);
	double ShiverFrom = -1.0;

	/** Bunyi kecil: derit saat dimiringkan, kertas dialog, dan tugas baru. */
	void TickNoises(float DeltaTime);
	FVector2D LastTilt = FVector2D::ZeroVector;
	double CreakWait = 0.0;
	double TaskWait = 0.0;
	uint32 LastTask = 0;

	/** Petunjuk Pak Jago: petunjuk halus lalu yang jelas untuk tugas sekarang. */
	TPair<const TCHAR*, const TCHAR*> GetHint() const;
	void TickGuide(float DeltaTime);
	/** Barang yang mengundang komentar, di RdtStoryLook.cpp. */
	void TickLook(float DeltaTime);
	TSet<int32> Seen;
	int32 LookAt = INDEX_NONE;
	double LookTime = 0.0, LookWait = 6.0;
	/** Yang sedang memandangi barangnya, dan sisa detiknya. */
	TWeakObjectPtr<ARdtCharacter> Looker;
	double LookLeft = 0.0;
	static constexpr double LookLong = 0.8, LookGap = 12.0;
	/** Obrolan dengan Pak Jago di sela permainan, di RdtStoryTalk.cpp. */
	void TickTalk(float DeltaTime);
	void SkipTalks(EStoryBeat Beat);
	TSet<int32> Talked, TalkCut;
	int32 TalkNow = INDEX_NONE, TalkLine = 0;
	double TalkQuiet = 0.0, TalkWait = 0.0;
	/** Hening sebelum obrolan dimulai, dan jarak antarobrolan. */
	static constexpr double TalkPause = 2.8, TalkGap = 48.0;
	int32 CountDone() const;
	/** Detik tanpa tugas baru, dan berapa petunjuk yang sudah diberikan untuk tugas ini. */
	double StillTime = 0.0;
	int32 HintStep = 0;
	/** Pemain yang menjauh dari tujuannya dipanggil balik. */
	struct FStray
	{
		FVector Goal = FVector::ZeroVector;
		double Best = 0.0, Time = 0.0;
	};
	FStray Strays[2];
	double CallWait = 0.0;
	int32 Calls = 0;

	/** Pencarian barang, di RdtStorySearch.cpp. */
	int32 FindNook(bool bDamar) const;
	bool IsHunting(int32 Hunt, bool bDamar) const;
	bool IsSearching(bool bDamar) const;
	TOptional<FVector> GetHuntGoal(bool bDamar) const;
	/** Tujuannya tempat baru yang sudah boleh didatangi, bukan teka-teki. */
	bool IsTravel(bool bDamar) const;
	TPair<const TCHAR*, const TCHAR*> GetHuntHint() const;
	void TickSearch(float DeltaTime);
	/** Pot yang sedang diungkit Damar, dan letaknya semula. */
	void TipPot(const FVector& Spot);
	void LeanPot(double Angle);
	TSet<int32> Checked;
	TWeakObjectPtr<class AStaticMeshActor> Tipped;
	FTransform TipRest;
	double TipAge = 0.0, TinLook = 0.0;
	double ListAge = -1.0;

	bool Prepare();
	void Enter(EStoryBeat Beat);
	void Interrupt(const TArray<const TCHAR*>& Texts);
	double CalledAt = -100.0;
	/** Obrolan santai yang ditunda selama salah satu dari mereka celaka. */
	TArray<const TCHAR*> Later;
	bool bUrgent = false;
	bool IsAnyDown() const;
	/** Percakapan yang membawa cerita: boleh disela, tetapi sisanya disambung lagi. Count = hanya sekian kalimat pertama, 0 = semuanya. */
	void InterruptKeep(const TArray<const TCHAR*>& Texts, int32 Count = 0);
	void SayKeep(const TArray<const TCHAR*>& Texts, int32 Count = 0);
	/** Yang dibicarakan sudah terjawab, jadi sisanya tidak perlu disambung. */
	void ReleaseKept();
	bool HasKept() const { return Lines.ContainsByPredicate([](const FRdtLine& Line) { return Line.bKeep; }); }
	void StartLine();
	bool Once(const TCHAR* Name);
	void Speak(float DeltaTime);
	void TickBeat(float DeltaTime);
	void TickKitchen(float DeltaTime);
	void TickWash(float DeltaTime);
	/** Kebun dan ruang raksasa: mengecil, mencari empat kancing hati, lalu Oyen. */
	void TickTiny(float DeltaTime);
	void TickHints(float DeltaTime);
	void TickFinds();
	void TickBoss();
	/** Dikejar di halaman, di RdtStoryEscape.cpp. */
	void TickEscape(float DeltaTime);
	bool CanTurnKey() const;
	FVector FindKeySpot() const;
	FString GetEscapeObjective(bool bDamar) const;
	/** Sabetan yang menghantam tanah, Oyen yang tergelincir, dan rumah yang hampir direbut. */
	void PlaySlash();
	void PlaySkid();
	void ShowDowned();
	/** Kedua layar gelap sekejap. */
	void Blink(double Seconds) const;
	void Collect(EMemory Which);
	/** Bagian Kincir, di RdtStoryMend.cpp. */
	/** Bagian Tangga Ambruk, di RdtStoryStairs.cpp. */
	void EnterStairs();
	void TickStairs(float DeltaTime);
	FString GetStairsObjective(bool bDamar) const;
	TOptional<FVector> GetStairsGoal(bool bDamar) const;
	TPair<const TCHAR*, const TCHAR*> GetStairsHint() const;
	double StairsWait = 0.0, LastWait = 0.0;
	/** Lantai atas yang lapuk, di RdtStoryLantai.cpp. */
	void TickUpper(float DeltaTime);
	FString GetUpperObjective(bool bDamar) const;
	TPair<const TCHAR*, const TCHAR*> GetUpperHint() const;
	double UpperTime = 0.0;
	/** Bagian talang tebing, di RdtStoryTalang.cpp. */
	/** Malam pembuka, di RdtStoryMalam.cpp. */
	void PrepareNight(EStoryBeat Beat);
	/** Kirana sudah di dalam: atapnya ditutup lagi, dan gerbangnya menahan keduanya. */
	void Settle();
	void TickRoof(float DeltaTime);
	void EnterQuarrel();
	void TickQuarrel(float DeltaTime);
	void EnterNightPeek();
	void TickNightPeek(float DeltaTime);
	void PlayBus();
	void PlayMeeting();
	void PlaySlam();
	void PlayBroken();
	void PlayFarTree();
	void LeaveYard();
	FString GetNightObjective(bool bDamar) const;
	TOptional<FVector> GetNightGoal(bool bDamar) const;
	/** Tempat Kirana di ruang tamu, dipakai sesudah pintunya dibanting. */
	FTransform NightRoom;
	double BoardAge = -1.0, HereWait = 0.0;
	int32 QuarrelLine = -1, QuarrelHits = 0;
	void PrepareGutter();
	void EnterGutter();
	void TickGutter(float DeltaTime);
	void HearGutter(EGutterEvent Event);
	void SetNight();
	/** Dari kampung sampai tamat, di RdtStoryTamat.cpp. */
	TArray<const TCHAR*> Tonight(const TCHAR* Old);
	void MarkKept(const TArray<const TCHAR*>& Old, int32 Count);
	/** Cahaya untuk jam di babak ini. */
	struct FRdtAir GetAir() const;
	/** Jam cerita dan langitnya, lihat RdtStoryLangit.cpp. */
	void ApplySky();
	void TickSky(float DeltaTime);
	bool bClock = false, bUnder = false;
	double SkyWait = 0.0, SkyHour = 0.0;
	void MendFloor();
	void PrepareLate(EStoryBeat Beat);
	void ShowYard(bool bShow);
	void ShowVillage(bool bShow);
	/** Memunculkan lagi kampung yang disembunyikan ShowVillage, tanpa lampu dan banjirnya. */
	void UnveilVillage();
	void Flood(double Amount);
	void HoldVillage();
	void ReachVillage();
	/** Pemain berjalan sendiri ke tempat berikutnya. Then dijalankan sesudah ujungnya dilewati. */
	void TakeTrail(ETrail Way, EStoryBeat Next, TFunction<void()> Then);
	void TickTrail(float DeltaTime);
	FString GetTrailObjective(bool bDamar) const;
	TOptional<FVector> GetTrailGoal(bool bDamar) const;
	ETrail Trail = ETrail(0);
	TFunction<void()> TrailThen;
	int32 JagoAsks = 0;
	double TrailTime = 0.0, TrailFade = -1.0;
	void SkipCooking();
	void PlayArrival();
	void PlayFlood();
	void PlayDawn();
	void PlayHome();
	TArray<TWeakObjectPtr<AActor>> YardThings, VillageLamps, VillageThings;
	TWeakObjectPtr<class AStaticMeshActor> FloodWater;
	void PlayNight();
	void PlayLanding();
	void Dim(float From, float To, float Seconds) const;
	/** Tempuran, di RdtStoryTempuran.cpp. Rest = tahap tempat mulainya. */
	void PrepareConfluence(int32 Rest);
	void EnterConfluence();
	void ReachConfluence(EConfluence Stage);
	void TickConfluence(float DeltaTime);
	void HearConfluence(EConfluenceEvent Event);
	void PlayConfluence();
	void PlayToothless();
	void PlayFive();
	void PlayNest();
	void PlayWheel();
	void PlayCrossing();
	FString GetConfluenceObjective(bool bDamar) const;
	TOptional<FVector> GetConfluenceGoal(bool bDamar) const;
	TPair<FString, FString> GetTrailHow(bool bDamar) const;
	TPair<FString, FString> GetConfluenceHow(bool bDamar) const;
	TPair<const TCHAR*, const TCHAR*> GetConfluenceHint() const;
	double ConfluenceWait = 0.0;
	/** Tangga Air, di RdtStoryBak.cpp. Rest = bak yang sudah dimasuki, 0 berarti dari kolam bawah. */
	void PrepareBak(int32 Rest);
	void EnterBak();
	void TickBak(float DeltaTime);
	void HearBak(EBakEvent Event);
	void PlayBak();
	void PlayBakDone();
	FString GetBakObjective(bool bDamar) const;
	TOptional<FVector> GetBakGoal(bool bDamar) const;
	TPair<FString, FString> GetBakHow(bool bDamar) const;
	TPair<const TCHAR*, const TCHAR*> GetBakHint() const;
	double BakWait = 0.0;
	/** Gorong-gorong, di RdtStoryGorong.cpp. Rest = celah yang sudah lewat. */
	void PreparePipe(int32 Rest);
	void EnterPipe();
	void TickPipe(float DeltaTime);
	void HearPipe(EPipeEvent Event);
	void PlayPipe();
	void PlayBurst();
	FString GetPipeObjective(bool bDamar) const;
	TPair<FString, FString> GetPipeHow(bool bDamar) const;
	TPair<const TCHAR*, const TCHAR*> GetPipeHint() const;
	/** Balai, di RdtStoryBalai.cpp. Rest = rombongan yang mulai. */
	void PrepareHall(int32 Rest);
	void EnterHall();
	void TickHall(float DeltaTime);
	void HearHall(EBalaiEvent Event);
	void PlayHall();
	void PlayGiant();
	void PlaySwap();
	/** Tertukar atau kembali: Damar di dalam dan Kirana di luar, atau sebaliknya. */
	void Trade(bool bSwapped, const FVector& Outside);
	void Flash(float Seconds) const;
	FString GetHallObjective(bool bDamar) const;
	TOptional<FVector> GetHallGoal(bool bDamar) const;
	TPair<FString, FString> GetHallHow(bool bDamar) const;
	TPair<const TCHAR*, const TCHAR*> GetHallHint() const;
	double HallWait = 0.0;
	double PipeWait = 0.0;
	/** Angkot, di RdtStoryAngkot.cpp. Rest = tahap tempat mulainya. */
	void PrepareRide(int32 Rest);
	void EnterRide();
	void TickRide(float DeltaTime);
	void HearRide(EAngkotEvent Event);
	void SitOnRoof(const FVector& Spot, double Yaw) const;
	void PlayRide();
	void PlaySlide();
	FString GetRideObjective(bool bDamar) const;
	TPair<FString, FString> GetRideHow(bool bDamar) const;
	TPair<const TCHAR*, const TCHAR*> GetRideHint() const;
	double RideWait = 0.0, RideMist = 0.04;
	/** Lereng longsor, di RdtStoryLereng.cpp. Rest = bongkah diam tempat mulainya, 0 dari jalannya. */
	void PrepareSlope(int32 Rest);
	void EnterSlope();
	void TickSlope(float DeltaTime);
	void HearSlope(ELerengEvent Event);
	void PlaySlope();
	void PlaySlopeDone();
	FString GetSlopeObjective(bool bDamar) const;
	TPair<FString, FString> GetSlopeHow(bool bDamar) const;
	TOptional<FVector> GetSlopeGoal(bool bDamar) const;
	TPair<const TCHAR*, const TCHAR*> GetSlopeHint() const;
	double SlopeWait = 0.0;
	FString GetGutterObjective(bool bDamar) const;
	TOptional<FVector> GetGutterGoal(bool bDamar) const;
	TPair<const TCHAR*, const TCHAR*> GetGutterHint() const;
	double GutterWait = 0.0;
	void TickLamps(float DeltaTime);
	void PlayFinger();
	bool bGutterDark = false;
	/** Bagian Mata Air Kakek, di RdtStorySpring.cpp. */
	void EnterSpring();
	void TickSpring(float DeltaTime);
	void HearSpring(ESpringEvent Event);
	FString GetSpringObjective(bool bDamar) const;
	TOptional<FVector> GetSpringGoal(bool bDamar) const;
	TPair<const TCHAR*, const TCHAR*> GetSpringHint() const;
	/** Cahaya halaman padam selama mereka di bawah tanah. */
	void SetCave(bool bIn);
	void PlayCave();
	void PlayWell();
	void PlayRaft();
	double CaveWait = 0.0;
	/** Bagian Titipan Tetangga, di RdtStoryTitip.cpp. */
	void EnterTitip();
	void TickTitip(float DeltaTime);
	void HearTitip(ETitipEvent Event);
	/** Pertama kali Damar datang membawa rumah sekecil itu ke depan mereka. */
	void PlayNeighbor();
	void PlayGuard();
	/** Wajah seorang warga mendekat sampai memenuhi jendela ruang tamu. Poke: kalimat yang disertai colekan. */
	struct FRdtShot PeekShot(TCHAR Who, const TArray<const TCHAR*>& Texts, const TCHAR* Poke);
	/** Obrolan yang dimulai pemain dengan warga di dekatnya. Kosong kalau tidak ada yang bisa diajak bicara. */
	const TArray<const TCHAR*>* FindChat(bool bDamar, int32& Index) const;
	TSet<int32> Chatted;
	FString GetTitipObjective(bool bDamar) const;
	TOptional<FVector> GetTitipGoal(bool bDamar) const;
	TPair<const TCHAR*, const TCHAR*> GetTitipHint() const;
	void PlayRack();
	void PlayLetter();
	void PlayRoster();
	void PlayPromise();
	void PlayFarewell();
	/** Berapa lama Damar menatap lumpur yang tidak bisa ia lompati. */
	double TitipWait = 0.0;
	void EnterMend();
	void TickMend(float DeltaTime);
	FString GetMendObjective(bool bDamar) const;
	/** Bagian Sup dan Balon, di RdtStorySoup.cpp. */
	void EnterSoup();
	void TickSoup(float DeltaTime);
	FString GetSoupObjective(bool bDamar) const;
	void EnterBalloon();
	void TickBalloon(float DeltaTime);
	FString GetBalloonObjective(bool bDamar) const;
	/** Tebal kabut, 0 sampai 1. Di dalam rumah hanya jendelanya yang memutih. */
	void SetMist(double Amount);
	double MistNow = -1.0;
	/** Langit yang menggelap selama Oyen mengamuk: 0 sore biasa, 1 paling gelap. */
	double StormNow = 0.0;
	void SetStorm(double Amount);
	TStrongObjectPtr<UMaterialInstanceDynamic> MistShade;
	double LandedTime = 0.0;
	int32 LastRiver = 0;
	double InstalledTime = 0.0;
	/** Adegan-adegan, di RdtStoryScenes.cpp. */
	void PlayOpening();
	void PlayTree();
	/** Perkenalan Pak Jago dan aturan rumahnya. */
	void PlayJago();
	/** Perkenalan Mbok Jum: satu-satunya ayam yang tidak ikut lari. Lalu jagung yang dijanjikan Kirana. */
	void PlayOldHen();
	void PlayCorn();
	/** Loteng Kakek, lembah, dan cahaya pertama dari jendela bulat. */
	void PlayAttic();
	void PlayValley();
	void PlayLens();
	void PlayGate();
	void PlayAroma();
	void PlayCatName();
	/** Pengakuan Pak Jago, lalu perjalanan ke bukit. */
	void PlayEnding();
	/** Mengganti ukuran Kirana dan memindahkannya ke ruangan yang sesuai. */
	void Resize(bool bTiny);
	/** Mengatur keadaan rumah seolah bagian sebelumnya sudah dimainkan. */
	void SkipTo(EStoryBeat Beat);
	FString GetTinyObjective(bool bDamar) const;
	FString GetBossObjective(bool bDamar) const;

	/** Kerasnya musik selama adegan. */
	float SceneSong = 0.0f;
	bool bStaging = false;
	double StageTime = 0.0;
	double BlockedTime = 0.0;
	int32 LastBuckets = 0;
	double LastSwing = 0.0;
	bool bHeardBell = false;
	int32 LastInside = 0;
	double PedalNoise = 0.0;
	void TickReactions();
	void TickLoops(float DeltaTime);
};
