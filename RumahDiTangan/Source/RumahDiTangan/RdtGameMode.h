#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "RdtAutopilot.h"
#include "RdtChapters.h"
#include "RdtEffort.h"
#include "RdtInput.h"
#include "RdtMenu.h"
#include "RdtPhoto.h"
#include "RdtQuality.h"
#include "RdtScene.h"
#include "RdtStory.h"
#include "RdtGameMode.generated.h"

/** Hal yang bisa dilakukan satu pemain di bagian Tangga Ambruk. */
enum class EStairAct : uint8
{
	None,
	Park,
	GoUp,
	GoDown,
	/** Dari lantai atas yang lapuk ke ruang tangga. */
	Through,
	RingLow,
	RingHigh,
	RopeLow,
	RopeMiddle,
	RopeHigh,
	Pull,
	Push,
	Leave
};

/** Hal yang bisa dilakukan satu pemain di bagian Kincir, menurut tempatnya berdiri. */
enum class EMendAct : uint8
{
	None,
	Park,
	PickUp,
	TakeSling,
	Shoot,
	Zip,
	Install,
	ClimbUp,
	ClimbDown,
	OpenChest,
	Scope
};

/** Hal yang bisa dilakukan satu pemain di Tempuran. */
enum class EConfluenceAct : uint8
{
	None,
	Lens,
	Valve,
	Hang,
	Seat,
	Lift,
	Hook,
	Board,
	Off,
	Jab,
	Climb,
	Lever,
	Mount,
	Nail,
	Cross
};

/** Hal yang bisa dilakukan satu pemain di gua Mata Air Kakek. */
enum class ESpringAct : uint8
{
	None,
	Down,
	Flash,
	Pin,
	Pull,
	Turn
};

/** Hal yang bisa dilakukan Kirana di bagian Titipan Tetangga. */
enum class ETitipAct : uint8
{
	None,
	Take,
	Push,
	Put,
	Tug
};

/** Hal yang bisa dilakukan satu pemain di bagian Sup dan Balon. */
enum class ESoupAct : uint8
{
	None,
	Park,
	PickUp,
	Knock,
	Shake,
	Toss,
	GoDown,
	GoUp,
	TakeUmbrella,
	TakeSalt,
	Scale,
	TakeGrass,
	Chop,
	Add,
	Fan,
	Shut
};

/** Aturan main: dua pemain, jatuh lalu muncul lagi, dan benda yang bisa dipakai Kirana. Urutan ceritanya di FRdtStory. */
enum class EHurt : uint8;

UCLASS()
class RUMAHDITANGAN_API ARdtGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ARdtGameMode();

	/** Letak relatif terhadap tengah lantai ruangan. */
	static const FVector KiranaStart;
	static const FVector SwitchLocation;

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual UClass* GetDefaultPawnClassForController_Implementation(AController* InController) override;
	virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;
	virtual bool ShouldSpawnAtStartSpot(AController* Player) override { return false; }

	/** Kirana memakai benda di dekatnya. Mengembalikan letak benda yang disentuh. */
	TOptional<FVector> TryInteract(const FVector& From);
	bool IsNearSwitch(const FVector& From) const;
	bool IsNearSink(const FVector& From) const;
	bool IsNearDrain() const;

	/** Damar naik atau turun dari mainan, atau mengelus Oyen. */
	void DamarInteract();
	/** Tombol dan ajakan yang tampil untuk satu pemain. Kosong kalau tidak ada yang bisa dipakai. */
	TPair<FString, FString> GetPrompt(bool bDamar) const;

	/** Bagian Tangga Ambruk, di RdtGameModeStairs.cpp. */
	EStairAct FindStairAct(bool bDamar) const;
	/** Kirana berjalan ke tangga atau pintu: ia langsung memegang tangganya atau masuk. Push arah jalannya di dunia. */
	bool WalkThrough(const FVector2D& Push);
	/** Damar masuk talang dan gua dengan berjalan ke mulutnya. */
	void WalkDamarIn();
	void PlaceInStairs(const FVector& Spot, double Yaw, bool bSeen = false);
	TOptional<FVector> DoStairAct(bool bDamar);
	void MoveToStairs(bool bUp);
	/** Naik dari dapur ke lantai atas yang lapuk, atau kembali ke tempat amannya. */
	void MoveToUpper();
	/** Menaruh rumahnya di batang pohon. */
	void ParkHouse();
	void MoveToAttic(bool bUp, bool bSeen = false);
	/** Bagian Kincir, di RdtGameModeMend.cpp. */
	EMendAct FindMendAct(bool bDamar) const;
	TOptional<FVector> DoMendAct(bool bDamar);
	/** Tempuran, di RdtGameModeTempuran.cpp. */
	/** Tangga Air: menaruh dan mengangkat rumah, mengambil tali, atau memutar engkol. */
	void DoBakAct();
	TPair<FString, FString> GetBakPrompt(bool bDamar) const;
	/** Balai: meja proyektornya terjangkau, dan tiang tratag yang terjangkau atau -1. */
	bool IsNearTable() const;
	int32 GetPoleHere() const;
	EConfluenceAct FindConfluenceAct(bool bDamar) const;
	TOptional<FVector> DoConfluenceAct(bool bDamar);
	TPair<FString, FString> GetConfluencePrompt(bool bDamar) const;
	/** Bagian Mata Air Kakek, di RdtGameModeSpring.cpp. */
	ESpringAct FindSpringAct(bool bDamar) const;
	TOptional<FVector> DoSpringAct(bool bDamar);
	void EnterSpring();
	/** Keluar lewat sumur tua di sebelah kincir, dengan rumahnya kembali di kepala Damar. */
	void LeaveSpring();
	/** Bagian Titipan Tetangga, di RdtGameModeTitip.cpp. */
	ETitipAct FindTitipAct(bool bDamar) const;
	TOptional<FVector> DoTitipAct(bool bDamar);
	/** Bagian Sup dan Balon, di RdtGameModeSoup.cpp. */
	ESoupAct FindSoupAct(bool bDamar) const;
	TOptional<FVector> DoSoupAct(bool bDamar);
	/** Kaki tangga tali gudang yang terdekat dari Kirana. */
	FVector GetCellarRope() const;
	void MoveToCellar(bool bDown);
	/** Berapa kali Damar terseret sungai. */
	int32 GetRiverCount() const { return RiverCount; }
	/** Mencatat seberapa repot tiap pemain di bagian ini. */
	void NoteEffort(const class ARdtCharacter& Person, const FRdtInput& Input, double Dt);
	void TellEffort();

	/** Berfoto berdua. Bisa kapan saja setelah rumahnya di tangan, kecuali saat Oyen mengamuk. */
	bool CanTakePhoto() const;
	void TogglePhoto();
	/** Mengajak foto bareng, atau menerima ajakannya. Baru dibuka setelah keduanya mau. Who kurang dari nol: tombol F yang dipakai bersama. */
	void AskPhoto(int32 Who);
	bool IsAsking() const { return AskLeft > 0.0; }
	bool HasAgreed(int32 Who) const { return bAgreed[Who]; }
	/** Bagian waktu ajakan yang tersisa, 1 sampai 0. */
	double GetAskLeft() const { return AskLeft / AskLong; }
	FRdtPhoto* GetPhoto() const { return Photo.Get(); }
	/** Empat jepretan terakhir. */
	UPROPERTY()
	TArray<TObjectPtr<class UTexture2D>> Photos;

	FRdtStory* GetStory() const { return Story.Get(); }
	void FinishStory();
	/** Mengulang dari titik simpan terakhir. */
	void Restart();
	/** Perjalanan baru di malam hari, dari menu judul. */
	/** Perjalanan malam: dari titik simpannya, atau dari genteng bocor. */
	void StartNight(bool bFresh = false);
	/** Dudukan talang tempat mulai, kalau diminta. Kurang dari nol = dari halaman. */
	int32 GetRestAsked() const { return RestAsked; }

	/** Menu awal, jeda, dan pengaturan. */
	FRdtMenu& GetMenu() const { return *Menu; }
	void SetPaused(bool bPause);
	/** Pilihan "Aku nyangkut" di menu jeda: keduanya kembali ke tempat aman. */
	void ReturnToSafety();
	/** Hentakan: seluruh permainan hampir berhenti sekejap, supaya benturan besar terasa. Scale = kecepatan selama itu. */
	void Freeze(double Seconds, double Scale = 0.04);
	/** Detik sejak keduanya celaka bersamaan, atau kurang dari nol. */
	double GetBothDown() const { return BothDown; }
	/** Dua-duanya celaka: bagiannya dibuka lagi dari awal. */
	void CheckBoth(float DeltaTime);
	bool IsAgain() const { return bAgain; }
	/** Tiap celaka meninggalkan bekas di rumah: tambalan di atap dan kebocoran di ruang tamu, sampai tamat. */
	void NoteScar(int32 Count);
	/** Yang ini pingsan di tempatnya. Kalau ia masih pingsan waktu celaka lagi, pasangannya ikut kena. */
	void Harm(bool bDamar, EHurt By = EHurt(0));
	int32 GetScars() const { return Progress ? Progress->Scars : 0; }
	/** Tidak ada yang bisa dipakai di dekatnya: mengetuk rumahnya, dan yang di seberang dinding membalas. */
	TOptional<FVector> Greet(bool bDamar);
	void TickGreet(float DeltaTime);
	double GreetAge = 100.0, GreetTalk = 100.0;
	int32 Greeter = 0, GreetCount = 0;
	double BothDown = -1.0;
	/** Diulang karena keduanya celaka, jadi adegan pembuka bagiannya tidak diputar lagi. */
	bool bAgain = false;
	/** Meneruskan dari titik simpan. */
	void Continue();
	void StartFresh();
	void Quit();
	/** Menerapkan dan menyimpan pengaturan. */
	void ApplySettings();
	bool IsFullscreen() const;
	void ToggleFullscreen();
	/** Jendela yang lebih besar dari layarnya dikecilkan dan ditengahkan, supaya tidak ada yang terpotong. */
	void FitWindow();
	int32 FitTries = 3;

	/** Memutar adegan. Pemain hanya menonton sampai Done dipanggil. */
	void PlayScene(const TCHAR* Name, TArray<FRdtShot>&& Shots, TFunction<void()>&& Done);
	FRdtScene* GetScene() const { return Scene.Get(); }
	/** Bagian layar untuk dunia Luar: 1 penuh, 0.5 terbelah dua, 0 berarti dunia Dalam yang penuh. */
	void SetShare(double Share, bool bWipe = false);
	double GetShare() const { return ShareNow; }
	/** Kain penutup layar Kirana saat layar baru terbelah: 0 menutup, 1 sudah terbuka. */
	double GetCurtain() const { return Curtain; }
	double GetVeil() const { return FMath::Clamp(Veil / 0.35, 0.0, 1.0); }

	/** Bagian cerita baru dimulai: simpan sebagai titik lanjut. */
	void ReachPart(EStoryBeat Beat);

	/** Benar selama menu awal atau album Nenek terbuka, sebelum ada bab yang dimainkan. */
	bool IsAlbumOpen() const { return bAlbum; }
	int32 GetPage() const { return Page; }
	/** Detik sejak halaman ini dibuka. */
	double GetPageTime() const { return PageTime; }
	/** Kapan terakhir pemain menekan bab yang belum bisa dimainkan. */
	double GetRefuseTime() const { return RefuseTime; }
	URdtProgress* GetProgress() const { return Progress; }
	double GetAlbumTime() const { return AlbumTime; }
	/** Gelapnya layar saat kamera menembus jendela, atau saat tokohnya berganti tempat antara judul dan album. */
	float GetDiveShade() const { return FMath::Max(FMath::Clamp(1.0f - (FMath::Abs(float(Dive) - 0.5f) - 0.06f) / 0.2f, 0.0f, 1.0f), float(Dimmed)); }
	void TurnPage(int32 Step);
	/** Benar kalau babnya sudah jadi dan sudah terbuka. */
	bool PlayPage();
	void ReturnToAlbum();
	/** Cerita sudah masuk ke bab ini tanpa lewat album. */
	void ReachChapter(int32 Index);
	int32 GetChapter() const { return Chapter; }

	const FRdtInput* GetScriptedInput(bool bDamar) const;

	bool IsFinished() const { return bFinished; }
	double GetElapsed() const { return Elapsed; }
	int32 GetFallCount() const { return FallCount; }
	int32 GetCrashCount() const;
	double GetSecondsSinceCrash() const { return SinceCrash; }

private:
	static int32 GetPlayerIndex(const AController* Controller);
	void CheckFall(float DeltaTime);
	/** Mengembalikan tokoh yang celaka ke tempat aman terakhirnya. */
	void Rescue(bool bDamar);
	/** Mengembalikan yang celaka ke pijakannya lewat lemparan yang terlihat, bukan pindah seketika. */
	/** Panggung judulnya sudah dipasang: rumahnya kecil dan digendong. */
	bool bTitleSet = false;
	void ThrowBack(class ARdtCharacter& Person, double Delay, double Extra);
	double RiverPuff = 0.0;
	/** Melepas pemain yang terjepit. Aturannya di RdtGameModeStuck.cpp. */
	void CheckStuck(float DeltaTime);
	/** Jaring terakhir: tokohnya di luar tempat main bagian ini, atau di bawahnya tidak ada tanah sama sekali. */
	bool IsOffMap(bool bDamar, float DeltaTime);
	/** bFarBack = kembali ke tempat masuk bagian ini, bukan ke jejak terdekat. */
	void Release(bool bDamar, bool bFarBack);
	struct FStuck
	{
		/** Sudah sekian detik di luar peta, atau jatuh tanpa tanah di bawahnya. */
		double Void = 0.0;
		TArray<FVector> Trail;
		FVector Anchor = FVector::ZeroVector, Last = FVector::ZeroVector;
		double Held = 0.0, Air = 0.0;
		uint8 Sides = 0;
		int32 Place = -1;
	};
	FStuck Stuck[2];
	double FreezeLeft = 0.0;
	/** Damar yang tercebur ke sungai kembali ke pijakan kering terakhirnya. */
	void CheckRiver(float DeltaTime);
	TOptional<FVector> DamarStand;
	int32 RestAsked = -1;
	double RiverStandTime = 0.0;
	int32 RiverCount = 0;
	TPair<FString, FString> GetMendPrompt(bool bDamar) const;
	TPair<FString, FString> GetStairPrompt(bool bDamar) const;
	TPair<FString, FString> GetSpringPrompt(bool bDamar) const;
	/** Damar di depan bangku yang benar, barangnya sudah di papan, dan rumahnya belum disandarkan. */
	bool CanLean() const;
	TPair<FString, FString> GetTitipPrompt(bool bDamar) const;
	void TakeRopeUp(int32 Landing);
	TPair<FString, FString> GetSoupPrompt(bool bDamar) const;
	void WriteRecord() const;

	void OpenAlbum();
	void TickAlbum(float DeltaTime);
	void StartChapter(int32 Index, EStoryBeat From = EStoryBeat::Jembatan);
	/** Tempat aman terakhir Kirana di ruang raksasa. */
	void RememberStand(const class AKiranaCharacter& Kirana, float DeltaTime);
	FVector SafeStand = FVector::ZeroVector, NextStand = FVector::ZeroVector;
	double StandTime = 0.0;
	void ApplyShare() const;
	double ShareNow = 0.5;
	double Curtain = 1.0;
	/** Kain penutup selagi levelnya baru dimuat: tanpa ini daun dan bunga baru muncul setengah detik sesudah pohonnya. */
	double Veil = 1.2;
	/** Panggung layar awal: Kirana di jendela dan Damar di halaman, keduanya di depan rumah, atau Kirana di ruang tamu. Isinya di RdtGameModeMenu.cpp. */
	enum class EStand : uint8 { None, Title, Album, Room };
	EStand BackNext = EStand::Title, BackNow = EStand::None;
	/** 1 = layar gelap, saatnya memindahkan tokoh. */
	double Dimmed = 0.0;
	void TakeStand(EStand Next);
	void PoseTitle();
	/** Uji "judul": semua tokoh memperagakan gayanya di depan kamera. */
	void ShowPoses(double Time, FVector& Eye, FRotator& View);
	/** Membereskan panggungnya sebelum bab dimulai. */
	void CloseAlbum();
	/** Lampu ruang tamu yang tumpah keluar lewat jendela. Hanya ada di layar awal. */
	UPROPERTY()
	TArray<TObjectPtr<class APointLight>> AlbumLamps;
	/** 0 di halaman, 1 di dalam rumah. Di tengahnya kamera menembus jendela. */
	double Dive = 0.0;
	/** Bagian yang sudah dicatat waktunya di permainan ini. */
	FString LastPart;
	void NotePart(const FString& Name) const;

	bool bAlbum = false;
	int32 Page = 0;
	int32 Chapter = 0;
	double PageTime = 0.0, RefuseTime = -10.0;
	double AlbumTime = 0.0;
	double ChapterStart = 0.0;
	FRdtAir AirNow, AirFrom;
	/** Tempat kedua tokoh sebelum dipinjam untuk berfoto di layar judul. */
	TOptional<FTransform> Homes[2];
	/** Selama dijeda, permainannya kabur dan memudar di belakang menunya. */
	UPROPERTY()
	TObjectPtr<class APostProcessVolume> PauseVeil;
	UPROPERTY()
	TObjectPtr<URdtProgress> Progress;
	UPROPERTY()
	TObjectPtr<class ACameraActor> AlbumCamera;
	TWeakObjectPtr<class UAudioComponent> AlbumSong;

	bool bFinished = false;
	double Elapsed = 0.0;
	int32 Frames = 0;
	int32 FallCount = 0;
	FRdtEffort Effort;
	EStoryBeat EffortBeat = EStoryBeat::Bertengkar;
	bool bWasOut[2] = {false, false};
	int32 LastCrashCount = 0;
	double SinceCrash = 1000.0;

	UPROPERTY()
	TArray<TObjectPtr<UObject>> Sounds;

	FRdtQuality Quality;
	TUniquePtr<FRdtStory> Story;
	TUniquePtr<FRdtAutopilot> Autopilot;
	TUniquePtr<FRdtPhoto> Photo;
	static constexpr double AskLong = 14.0;
	double AskLeft = 0.0;
	bool bAgreed[2] = {false, false};
	TUniquePtr<FRdtMenu> Menu;
	TUniquePtr<FRdtScene> Scene;
};
