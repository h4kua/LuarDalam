#pragma once

#include "CoreMinimal.h"
#include "RdtInput.h"
#include "RdtMemories.h"

class AKiranaCharacter;
class ARdtCharacter;
class ARdtGameMode;
class ASlidingCabinet;
enum class ESoupAct : uint8;

/**
 * Pemain otomatis untuk uji dari awal sampai akhir: -RdtAuto=<skenario>
 *   selesai: seluruh babak dari pembuka sampai akhir
 *   hanyut: Kirana sengaja tidak naik ke meja saat air dituang
 *   tabrak, jatuh, lompat, jepit, hiasan, ulang: mulai dari teka-teki lemari
 *   tombol, stik: seluruh babak, menekan tombol papan ketik atau stik lewat jalur masukan Unreal
 *   gerak: studio foto. Kamera mendekat ke kedua tokoh selagi mereka diam, berjalan, melompat, terseret, dan berpegangan
 *   kecil, bos: mulai dari kebun atau dari Oyen, lalu bermain sampai akhir bab
 *   sumber: mulai dari pintu tanah Kakek, berhenti begitu mereka keluar dari sumur. Akhirannya sama dengan tangga
 *   titipan: mulai dari rak titipan yang mengetuk, berhenti begitu kampungnya melepas mereka. Akhirannya sama dengan tangga
 *   tangga: mulai dari ruang tangga yang ambruk, berhenti begitu Kirana masuk loteng. Akhiran _tombol, _stik, _acak, _jebakan, dan _putar juga berlaku
 *   kincir: mulai dari bagian Kincir, berhenti begitu bilahnya terpasang. kincir_tombol, kincir_stik, kecil_tombol, dan kecil_stik lewat jalur masukan sungguhan
 *   kecil_cebur: seperti kecil, tetapi Kirana sengaja tercebur dari perahu
 *   sup, balon: mulai dari kabut atau dari balon, berhenti begitu bagiannya selesai. balon_lanjut: dari balon sampai tamat. sup_adegan: memutar adegan wangi. sup_kabut: Damar nekat menembus kabut. sup_tombol dan balon_stik lewat jalur masukan sungguhan
 *   lompat, terobos: berusaha curang. Kirana melompati lubang lantai, Damar menyeberangi sungai tanpa teratai
 *   Akhiran _iseng berlaku untuk semua bagian: di sela-sela mainnya, kedua pemain berulah sembarangan. -RdtBenih=<angka> mengulang ulah yang sama
 *   air: mulai dari titik simpan Keran, berhenti begitu gerbang terbuka
 *   foto: mengajak, menerima, sekali meleset, sekali salah gaya, lalu gaya bebas, dan memastikan kedua tokoh kembali ke tempatnya. foto_tombol dan foto_stik lewat jalur masukan sungguhan
 *   menu: menu awal, pengaturan, jeda, lalu mengulang bagian, semuanya lewat papan ketik
 *   judul: menonton gaya kedua tokoh di menu awal dari dekat, dari kiri sampai ke belakang
 *   adegan: menonton pembuka sampai habis, satu tangkapan layar untuk tiap gambar
 *   malam: malam pembuka, dari genteng bocor sampai Kirana masuk loteng. malam_terperosok: Kirana sengaja jatuh dari jembatan dulu. malam_diam: Damar tidak mengerjakan apa pun
 *   album: membuka semua halaman bab, memastikan yang terkunci tidak bisa dimainkan, lalu memulai pembuka
 * Setelah itu ia mencatat hasil dan menutup game.
 */
class FRdtAutopilot
{
public:
	FRdtAutopilot(ARdtGameMode& InGame, const FString& InScenario);
	~FRdtAutopilot();
	FRdtAutopilot(const FRdtAutopilot&) = delete;

	void Tick(float DeltaTime);

	/** Benar kalau skenario ini menekan tombol, sehingga pemain harus membaca tombolnya sendiri. */
	bool PressesKeys() const;
	/** Pemain otomatis ini lewat jalur masukan yang sama dengan manusia. */
	bool UsesController() const { return PressesKeys() || Scenario == TEXT("menu") || Scenario == TEXT("ganti"); }
	bool OpensAlbum() const { return Scenario == TEXT("album") || Scenario == TEXT("menu") || Scenario == TEXT("ganti") || Scenario == TEXT("judul"); }
	/** Memotret kedua tokoh di menu awal dari dekat: sudut kameranya dalam derajat, berputar pelan mengelilingi mereka. */
	TOptional<double> GetCloseUp() const { return Scenario == TEXT("judul") ? FMath::Max(0.0, Total - 4.0) : TOptional<double>(); }
	/** Langsung ke album tanpa menu awal. */
	bool SkipsTitle() const { return Scenario == TEXT("album"); }
	/** Hanya dua skenario yang menonton adegannya sampai habis. */
	/** Hanya uji sapaan yang boleh mengetuk rumahnya tanpa perlu. */
	bool Greets() const { return Scenario.EndsWith(TEXT("sapa")); }
	bool SkipsScenes() const { return Scenario != TEXT("selesai") && !Scenario.EndsWith(TEXT("adegan")); }
	bool PlaysIntro() const { return Scenario == TEXT("selesai") || Scenario == TEXT("adegan") || (PressesKeys() && GetStart().IsEmpty() && !Scenario.StartsWith(TEXT("foto"))); }

	/** Bagian bab tempat skenario ini mulai. Kosong berarti dari awal. */
	FString GetStart() const { return Scenario == TEXT("tamat_lereng") ? FString(TEXT("lereng")) : Scenario.StartsWith(TEXT("tamat")) ? FString(TEXT("titipan")) : Scenario.StartsWith(TEXT("utuh")) ? FString(TEXT("genteng")) : Scenario.StartsWith(TEXT("malam")) ? FString(TEXT("genteng")) : Scenario.StartsWith(TEXT("talang")) ? FString(TEXT("talang")) : Scenario.StartsWith(TEXT("bak")) ? FString(TEXT("bak")) : Scenario.StartsWith(TEXT("tempuran")) ? FString(TEXT("tempuran")) : Scenario.StartsWith(TEXT("gorong")) ? FString(TEXT("gorong")) : Scenario.StartsWith(TEXT("balai")) ? FString(TEXT("balai")) : Scenario.StartsWith(TEXT("angkot")) ? FString(TEXT("angkot")) : Scenario.StartsWith(TEXT("lereng")) ? FString(TEXT("lereng")) : Scenario.StartsWith(TEXT("tangga")) ? FString(TEXT("tangga")) : Scenario.StartsWith(TEXT("sumber")) ? FString(TEXT("sumber")) : Scenario.StartsWith(TEXT("titipan")) ? FString(TEXT("titipan")) : Scenario.StartsWith(TEXT("kincir")) || Scenario == TEXT("terobos") ? FString(TEXT("kincir")) : Scenario.StartsWith(TEXT("kecil")) ? FString(TEXT("kecil")) : Scenario.StartsWith(TEXT("sup")) ? FString(TEXT("sup")) : Scenario.StartsWith(TEXT("balon")) ? FString(TEXT("balon")) : Scenario.StartsWith(TEXT("bos")) ? FString(TEXT("bos")) : Scenario == TEXT("air") || Scenario == TEXT("air_iseng") || Scenario.StartsWith(TEXT("air_")) ? FString(TEXT("air")) : FString(); }
	/** Skenario pendek berhenti begitu gerbang kebun terlewati. */
	bool PlaysWholeChapter() const { return PlaysIntro() || Scenario.StartsWith(TEXT("kecil")) || Scenario.StartsWith(TEXT("bos")) || Scenario == TEXT("balon_lanjut") || PlaysNight(); }
	/** Cerita malam sampai tamat: "tamat" dari kampung, "tamat_lereng" dari longsoran, "utuh" dari menit pertama. */
	/** Babak yang jalurnya sedang dipakai. Tiap babak baru mulai dari titik pertama. */
	int32 PathBeat = -1;
	bool PlaysNight() const { return Scenario.StartsWith(TEXT("tamat")) || Scenario.StartsWith(TEXT("utuh")); }

	FRdtInput Damar;
	FRdtInput Kirana;

private:
	ARdtGameMode& Game;
	FString Scenario;
	int32 Step = 0;
	double StepTime = 0.0;
	/** Kartu siapa pegang apa sudah dilewati. */
	bool bReadySeen = false;
	double Total = 0.0;
	double SunkFor = 0.0;
	double SnapTime = 0.0, RecordTime = 0.0;
	double PauseTime = 0.0, IdleTime = 0.0;
	/** Skenario yang berakhiran "acak": tombol ditekan sembarangan dulu, baru bagiannya diselesaikan. */
	bool PlaysRandom() const { return Scenario.EndsWith(TEXT("acak")); }
	void Fiddle(float DeltaTime);
	/** Mengisi masukan kedua pemain dengan tombol sembarangan, dan mencatat kalau ada yang keluar dari dunia. */
	void Scribble(float DeltaTime);
	/** Skenario yang berakhiran "iseng": bagiannya dimainkan seperti biasa, tetapi berkali-kali diselingi ulah yang tidak ada hubungannya dengan tujuan. */
	bool PlaysPranks() const { return Scenario.EndsWith(TEXT("iseng")); }
	bool IsRowdy() const { return PlaysPranks() && Attempts <= 3 && Total < 300.0; }
	/** Berapa kali bagiannya dimulai, termasuk ulangan sesudah celaka berdua. Yang berulah kapok sesudah tiga kali atau lima menit: sesudah itu bagiannya harus tetap bisa ditamatkan. */
	static inline int32 Attempts = 0;
	bool Prank(float DeltaTime);
	double PrankWait = 4.0, PrankLeft = 0.0;
	int32 PrankKind = 0, Pranks = 0;
	static constexpr double FiddleLong = 45.0;
	double FiddleTime = 0.0, FiddleWait = 0.0;
	FRdtInput FiddleDamar, FiddleKirana;
	FString Escaped;
	double FallStart = -1.0;
	double LongestRecovery = 0.0;
	double FarthestGrounded = -1000.0;
	TOptional<double> StartYaw;
	double CameraDrift = 0.0;
	double LadderTime = 0.0;
	/** Memotret tokoh yang diam di udara tanpa apa pun di bawah telapaknya: Damar lalu Kirana. */
	void SpotFloating(float DeltaTime);
	double AirTime[2] = {0.0, 0.0}, AirSeen[2] = {-100.0, -100.0}, AirWas[2] = {0.0, 0.0};
	TMap<int32, int32> AirCount;
	double DoorWait = 0.0;
	double GazeTime = 0.0;
	bool Gaze(float DeltaTime);
	FString DriftBase;
	bool bWasLifted = false;
	/** Pijakan terakhir sebelum jatuh, untuk mencari penyebabnya. */
	FVector LastStand = FVector::ZeroVector;
	int32 SeenFalls = 0;
	FVector LastTrack[2] = {FVector::ZeroVector, FVector::ZeroVector};
	TArray<FVector> Trail;
	bool bWasWashed = false;
	int32 Leg = 0;
	bool bEnding = false;
	TSet<FString> Shots;
	/** Lengan yang paling dalam menembus badan selama uji, Damar lalu Kirana. */
	double WorstDig[2] = {0.0, 0.0};
	/** Berapa detik lengannya masuk lebih dari 4 cm, dipisah menurut keadaannya. */
	TMap<FString, double> DigTime;
	TMap<FString, double> GripMiss;
	FString DigWhen[2];
	void WatchArms();
	/** Seberapa dalam kepala dan rambut Damar masuk ke rumah yang dijunjungnya. */
	void WatchHead();
	FDelegateHandle HeadWatch;
	TArray<FVector> HeadDots;
	TMap<FString, double> HeadTime;
	TMap<FString, FVector> HeadDeep;
	double WorstHead = 0.0;
	FString HeadWhen;
	/** Untuk video promosi: folder tempat tiap gambar disimpan, tanpa tulisan di layar. Dipakai Tools/rekam.sh, bersama -RdtRekam. */
	static const FString& FilmFolder();
	int32 FilmFrame = 0;
	int32 FilmTick = 0;
	/** Rekaman suaranya belum ditulis ke berkas, jadi permainannya jangan ditutup dulu. */
	bool bRecording = false;
	/** Menulis letak kaki, tangan, kepala, dan kamera kedua tokoh setiap bingkai ke -RdtJejak=<berkas>. Dibaca Tools/periksa_gerak.py. */
	void WatchMoves();
	TUniquePtr<FArchive> MoveFile;
	double MoveClock = 0.0;
	bool HidesScreen() const { return Scenario == TEXT("judul"); }
	TArray<float> FrameTimes;
	TArray<double> PropStart;
	TMap<FKey, float> Held[2];

	void Play(float DeltaTime);
	void PressKeys();
	void Press(int32 Player, const FKey& Key, float Value);
	bool CheckProps(FString& OutDetail);

	void Next();
	void Shot(const FString& Name);
	/** -RdtKeliling=9: tiap babak, sesudah sembilan detik, Damar dan Kirana berhenti dan menoleh ke empat arah. Untuk mencari pemandangan yang kosong. */
	bool LookAround(float DeltaTime);
	/** Berjalan di setapak penyambung, melompati parit dan batangnya. */
	void SolveTrail();
	TSet<int32> Looked;
	double LookTime = -1.0, LookYaw[2] = {};
	void Finish(bool bPassed, const FString& Detail);
	void Observe(const AKiranaCharacter& Person, const FVector& Local);
	void NoteFall(const AKiranaCharacter& Person, const FVector& Local, double CabinetX);
	bool WalkTo(const AKiranaCharacter& Person, const FVector& Local, FVector2D Goal);
	/** Melewati beberapa titik berurutan. */
	bool WalkPath(const AKiranaCharacter& Person, const FVector& Local, std::initializer_list<FVector2D> Path);
	bool WalkDamar(FVector2D Goal);
	/** Memeriksa tempat-tempat persembunyian: dua yang salah dulu. Benar selama masih ada yang dicari. */
	bool Seek();
	void SolveIntro();
	void BrowseAlbum();
	/** Menu awal, pengaturan, jeda, dan ulang, semuanya lewat tombol sungguhan. */
	void BrowseMenu();
	/** Mengganti tombol lewat menu dengan tekanan sungguhan. */
	void BrowseKeys();
	/** Menekan satu tombol selama satu langkah. Benar begitu langkahnya selesai. */
	bool Tap(const FKey& Key, double Wait = 0.45);
	void Studio(const AKiranaCharacter& Person, const FVector& Local, float DeltaTime);
	/** Kecepatan telapak yang sedang menapak dibanding kecepatan badan: 0 berarti tidak meluncur. */
	void MeasureFeet(const ARdtCharacter& Person, int32 Who, float DeltaTime);
	TWeakObjectPtr<AActor> Cameras[2];
	FVector LastFoot[2][2];
	double Slip[2] = {0.0, 0.0};
	double Walked[2] = {0.0, 0.0};
	double WorstGrip = 0.0;
	int32 Snaps = 0;
	void SolveWater(const AKiranaCharacter& Person, const FVector& Local);

	// Bagian Kincir, di RdtAutopilotMend.cpp.
	void SolveMend(const AKiranaCharacter& Person);
	void SolveMendDamar();
	// Bagian Tangga Ambruk, di RdtAutopilotStairs.cpp.
	void SolveStairs(const AKiranaCharacter& Person);
	void SolveStairsKirana(const AKiranaCharacter& Person);
	/** Lantai atas yang lapuk. Salah kalau Kirana tidak sedang di sana. */
	bool SolveUpper(const AKiranaCharacter& Person);
	double UpperTime = 0.0, Slam = 1.0;
	void SolveStairsDamar(const AKiranaCharacter& Person);
	/** Menunggu di From, lalu melompat ke To begitu tenaga lompatannya sedikitnya Need. */
	void Leap(const AKiranaCharacter& Person, const FVector& Feet, const FVector2D& From, const FVector2D& To, double Need);
	/** Kirana sudah di tempatnya dan menunggu dilempar. */
	bool bWantsLift = false;
	double StairsBoard = 0.0;
	int32 BedLeg = 0;
	void SolveMendKirana(const AKiranaCharacter& Person);
	// Bagian Mata Air Kakek, di RdtAutopilotSpring.cpp.
	void SolveSpring(const AKiranaCharacter& Person);
	/** Talang tebing, di RdtAutopilotTalang.cpp. */
	/** Malam pembuka, di RdtAutopilotMalam.cpp. Salah kalau bagiannya sudah lewat dan jalur biasa yang meneruskan. */
	bool SolveNight(const AKiranaCharacter& Person);
	int32 RoofStep = 0;
	double LastNight = 0.0;
	void SolveGutter(const AKiranaCharacter& Person);
	/** Tempuran, di RdtAutopilotTempuran.cpp. */
	void SolveConfluence(const AKiranaCharacter& Person);
	/** Memutar sorot ke titik di Tempuran. Benar kalau sudah tepat. */
	bool AimBeam(const FVector& Spot);
	/** Balai dan angkot, di RdtAutopilotTukar.cpp. */
	void SolveHall(const AKiranaCharacter& Person);
	void SolveRide(const AKiranaCharacter& Person);
	/** Lereng longsor, di RdtAutopilotLereng.cpp. */
	void SolveSlope(const AKiranaCharacter& Person);
	bool SlopeRuns = false, bSlopeHopped = false;
	void SolvePipe(const AKiranaCharacter& Person);
	/** Tangga Air, di RdtAutopilotBak.cpp. WalkBak memanjat undakan dan menyeberang lewat atas pintu sendiri. */
	void SolveBak(const AKiranaCharacter& Person);
	bool WalkBak(double GoalX, double GoalY);
	bool bRounds = false;
	int32 HallPole = -1;
	void SolveLamps(const AKiranaCharacter& Person);
	/** Skenario sumber_goyang: rakitnya digoyang keras sampai ke bibir sumur. */
	bool Rocks(const struct FSpringSim& Sim) const;
	/** Skenario sumber_adegan dan sumber_bablas: sesudah keluar sumur, keduanya berlari dan melompat sembarangan selama setengah menit. */
	bool RoamsAfterWell() const { return Scenario == TEXT("sumber_adegan") || Scenario == TEXT("sumber_bablas"); }
	void Roam(float DeltaTime);
	double RoamTime = -1.0;
	int32 Strays = 0;
	void SolveSpringDamar();
	/** Pijakan gua yang terakhir diinjak Damar, dan rumahnya sedang dipakai menabrak akar. */
	int32 CaveSpot = 0;
	bool bCharging = false;
	// Bagian Titipan Tetangga, di RdtAutopilotTitip.cpp.
	void SolveTitip(const AKiranaCharacter& Person);
	void SolveTitipDamar();
	/** Miring yang sedang dicoba Damar, dan sudah berapa lama bidikannya pas. */
	double TitipTilt = 9.0, SteadyTime = 0.0, Calling = 0.0;
	/** Obrolan dengan warga yang sudah dicoba. */
	int32 Talks = 0;
	bool bAsked = false, bCalled = false;
	/** Memutar kalau tertahan barang: berapa detik sudah tertahan, dan sisa detik menyamping. 0 = Damar, 1 = Kirana. */
	double Blocked[2] = {0.0, 0.0}, Round[2] = {0.0, 0.0};
	int32 Detours[2] = {0, 0};
	void WalkRound(int32 Who, FRdtInput& Input, double Speed);
	bool AimDamar(const FVector& Spot);
	void AimLight(const FVector2D& Spot, double Height);
	/** Berlari ke tujuan dan melompat begitu jaraknya kurang dari Edge. */
	bool HopDamar(const FVector2D& Goal, double Edge);
	/** Berjalan dan melompat menaiki benda. Ketinggian tiap titik = tinggi pijakannya. */
	void ClimbPath(const AKiranaCharacter& Person, const FVector& Feet, TConstArrayView<FVector> Path);
	/** Damar mencoba semua jalan pintas di lembah. Tidak satu pun boleh berhasil. */
	void BreakOut();
	/** Skenario yang berakhiran "jebakan": memetakan semua tempat yang bisa dipijak, lalu mencari yang tidak punya jalan pulang. */
	bool FindsTraps() const { return Scenario.EndsWith(TEXT("jebakan")); }
	void SurveyTraps();
	/** Skenario yang berakhiran "putar": kedua tokoh berdiri di banyak tempat sementara kameranya diputar penuh dan difoto. */
	bool TurnsCamera() const { return Scenario.EndsWith(TEXT("putar")); }
	void TurnAround(float DeltaTime);
	int32 FindTraps(const class ACharacter& Person, bool bJumps, double Danger, TConstArrayView<TPair<FVector, FVector>> Links);
	/** Tempat yang dicurigai menjebak (benar = Damar), lalu dicoba satu per satu. */
	TArray<TPair<bool, FVector>> Suspects;
	int32 Suspect = 0, Caught = 0, Freed = 0;
	bool bSurveyed = false, bPlaced = false;
	int32 PegLeg = 0;
	int32 SeenRiver = 0;
	bool bMending = false, bCaving = false, bFarSide = false;

	// Bagian Sup dan Balon, di RdtAutopilotSoup.cpp.
	void SolveSoup(const AKiranaCharacter& Person);
	/** Skenario bos_pagar: Damar mencoba memanjat keluar dari kebun di tengah bos. */
	bool ClimbFence();
	int32 Fence = -1;
	int32 Climbed = 0;
	double FenceTime = 0.0;
	/** Skenario bos_oleng: Damar sudah guling sekali. */
	bool bToppled = false;
	void SliceGrass(const AKiranaCharacter& Person, const FVector& Feet, ESoupAct Hers);
	void SolveBalloon(const AKiranaCharacter& Person);
	void TurnDamar(double Yaw);
	void GlideTo(const AKiranaCharacter& Person, const FVector& Feet, const FVector2D& Goal);
	int32 SoupStage = -1;
	/** Pijakan terakhir Kirana di gudang. */
	int32 SoupFrom = 0;
	bool bWasInMist = false, bWasBehindPlank = false;

	// Kebun dan ruang raksasa, di RdtAutopilotGarden.cpp. Feet dan Goal dalam cm rumah.
	void SolveTiny(const AKiranaCharacter& Person);
	/** Dikejar Oyen di halaman, dan cara lari yang sama di babak pertama bosnya. */
	void Escape(const AKiranaCharacter& Person);
	void Flee(const FVector2D& Center, double Ring);
	double FleeSide = 1.0, StuckBrotherAt = 0.0;
	int32 FleeTurns = 0;
	bool bFleeTurned = false;
	FVector2D StuckBrother = FVector2D::ZeroVector;
	void SolveBoss(const AKiranaCharacter& Person);
	void ShootPhotos();
	void HuntHens(const AKiranaCharacter& Person, const FVector& Feet);
	void HuntBike(const AKiranaCharacter& Person, const FVector& Feet);
	void HuntSwing(const AKiranaCharacter& Person, const FVector& Feet);
	void HuntWell(const AKiranaCharacter& Person, const FVector& Feet);
	void PlaySong(const AKiranaCharacter& Person, const FVector& Feet);
	void Hop(const AKiranaCharacter& Person);
	bool WalkTiny(const AKiranaCharacter& Person, const FVector& Feet, const FVector& Goal, double Near);
	bool WalkTinyPath(const AKiranaCharacter& Person, const FVector& Feet, std::initializer_list<FVector> Path);
	bool WalkDamarPath(std::initializer_list<FVector2D> Path);
	void UseToy(EToy Wanted);
	int32 BrotherLeg = 0;
	int32 Hunt = -1;
	int32 SeenPhase = -1;
	int32 SeenPhotos = 0;
	bool bAboard = false, bBoarding = false;
	double ToyWait = 0.0;
	/** Kirana menekan benda dan tidak bergerak: menyamping sebentar seperti manusia. Papan ketik hanya punya delapan arah. */
	double StuckSince = -1.0, DodgeUntil = -1.0;
	FVector StuckAt = FVector::ZeroVector;
	int32 DodgeSide = 1;
	FVector Homes[2];
	static FVector2D BridgeTilt(const ASlidingCabinet& Cabinet);
	void Prepare(const ASlidingCabinet& Cabinet, const AKiranaCharacter& Person, const FVector& Local);
	void Solve(const ASlidingCabinet& Cabinet, const AKiranaCharacter& Person, const FVector& Local);
};
