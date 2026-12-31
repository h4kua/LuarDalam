#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "RdtInput.h"
#include "RdtMemories.h"
#include "RdtPhoto.h"
#include "RdtRiver.h"
#include "RdtCharacters.generated.h"

class AHouseCarried;

/** Payung Nenek: terlipat di punggung, jadi parasut, atau dibalik jadi mangkuk. */
enum class EUmbrella : uint8 { Shut, Glide, Bowl };

/** Celaka yang membuat tokoh tidak bisa dikendalikan sebentar: jatuh ke lubang, tercebur, gepeng, pusing, atau pingsan di tempat. Aturannya di RdtOut.cpp. */
enum class EOut : uint8 { None, Pit, River, Squash, Dizzy, Drown, Faint };
/** Sebab celakanya, supaya badannya bereaksi menurut yang mengenainya: terbentur, kepanasan, terbanting, tersiram, atau dicakar. */
enum class EHurt : uint8 { Blow, Heat, Thrown, Soaked, Claw };

/**
 * Gerak kedua tokoh. Mesinnya menambahkan kecepatan pijakan ke badan yang baru lepas dari pijakan itu. Rakit dan papan di sini dipindahkan langsung,
 * jadi kecepatan yang dihitung mesin fisika bisa ribuan cm per detik dalam satu bingkai, dan tokohnya terlempar keluar peta. Yang dititipkan karena itu dibatasi.
 */
UCLASS()
class RUMAHDITANGAN_API URdtMovement : public UCharacterMovementComponent
{
	GENERATED_BODY()

public:
	virtual FVector GetImpartedMovementBaseVelocity() const override;
};

/** Dasar kedua tokoh: gerak mengikuti arah kamera, dan kamera dihitung sendiri tanpa komponen. */
UCLASS(Abstract)
class RUMAHDITANGAN_API ARdtCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	explicit ARdtCharacter(const FObjectInitializer& Initializer);

	virtual void ApplyInput(const FRdtInput& Input, float DeltaTime);
	virtual void BeginPlay() override;
	virtual void PostInitializeComponents() override;
	virtual void Tick(float DeltaTime) override;
	void KeepFooting(float DeltaTime);

	class URdtBody* GetBody() const;

	bool IsOnGround() const;
	/** Tinggi pangkal paha dari telapak kaki. */
	double GetHip() const;

	/** Gaya berfoto. Kosong berarti sedang bermain biasa. */
	TOptional<EPose> Pose;
	/** Titik yang ditatap selama adegan. */
	TOptional<FVector> Watch;
	/** 1 = saudaranya ada di sebelah kirinya, -1 = di sebelah kanannya. */
	int32 PartnerSide = 1;
	/** Kirana sedang berdiri di telapak tangan kakaknya. */
	bool bPalm = false;
	/** Permainan jemput: telapak tangan Damar digeser ke samping dan ke bawah, cm di ruang badan. */
	FVector2D PalmShift = FVector2D::ZeroVector;
	/** Kirana berjalan menyamping di pinggir rumah, -1 sampai 1. */
	double Shuffle = 0.0;
	/** Kirana sedang di udara menuju telapak tangan kakaknya. */
	bool bTumbles = false;
	/** Yang sedang dipeluk kedua tangannya selama adegan, di dunia, dan setengah lebarnya. */
	TOptional<FVector> Clasp;
	double ClaspWide = 20.0;
	/** Tempatnya di atap angkot, di ruang angkotnya. */
	FVector RideSpot = FVector::ZeroVector;
	/** Tergelincir selama adegan, 0 sampai 1. */
	double Stumble = 0.0;

	void GoOut(EOut Kind, EHurt By = EHurt::Blow);
	EHurt GetHurtBy() const { return HurtBy; }
	EOut GetOut() const { return Out; }
	/** Satu tekanan tombol lompat saat celaka: hatinya terisi lebih cepat. */
	void Mash();
	bool IsHealed() const { return Heal >= 1.0; }
	/** Detik lagi sampai bajunya kering: sesudah tercebur atau tenggelam ia menggigil, menetes, dan larinya berat. */
	double Wet = 0.0;
	/** Celaka yang mematikan, jadi pasangannya tidak boleh ikut celaka. Pusing kena serempet tidak termasuk. */
	/** Celaka sambil tetap menjunjung rumahnya, jadi badannya tidak boleh terduduk atau jungkir balik di bawahnya. */
	virtual bool KeepsHouse() const { return false; }
	bool IsDown() const { return Out != EOut::None && Out != EOut::Dizzy && !IsLeaping(); }
	/** Detik yang tersisa sampai bangkit sendiri. */
	double GetHealLeft() const;
	double GetHeal() const { return FMath::Clamp(Heal, 0.0, 1.0); }
	double GetOutTime() const { return OutTime; }
	double GetMashTime() const { return MashTime; }
	/** Seberapa rapat kain menutup layar pemain ini, 0 sampai 1. */
	double GetShut() const;
	/** Benar selama bintang berputar di atas kepalanya. */
	bool SeesStars() const { return Out == EOut::Dizzy || (Out == EOut::Faint && HurtBy != EHurt::Heat && OutTime > 0.35) || (Out == EOut::Squash && OutTime > 0.4) || (Out == EOut::Pit && LandTime > 0.1); }
	/** Bangkit di tempatnya sekarang, dengan lompatan kecil. */
	void Rise();
	/** Dilempar kembali ke pijakannya lewat lengkung yang terlihat, juga dari layar saudaranya. Delay = bagian awal yang hanya naik. */
	void LeapTo(const FVector& Target, double Delay, double Extra);
	bool IsLeaping() const { return LeapTime >= 0.0; }
	/** Badan rebah ke depan dan oleng ke samping, berporos di tengah badan. Derajat. */
	void Tip(double Forward, double Side);
	const FRiverDrift& GetDrift() const { return Drifting; }
	FRiverDrift Drifting;
	/** Membatalkan celaka tanpa gerakan, misalnya karena adegan dimulai. */
	void Recover();

protected:
	void TickOut(float DeltaTime);
	void ActOut(struct FRdtActing& Acting);
	EOut Out = EOut::None;
	EHurt HurtBy = EHurt::Blow;
	double SteamAt = 0.0;
	/** Detik sejak menyentuh dasar lubang. Negatif berarti masih jatuh. */
	double LandTime = -1.0;
	double OutTime = 0.0, Heal = 0.0, MashTime = 10.0, RiseTime = 10.0;
	double LeapTime = -1.0, LeapSpan = 1.0, LeapDelay = 0.0, LeapExtra = 0.0, LeapTip = 0.0;
	FVector LeapFrom = FVector::ZeroVector, LeapTarget = FVector::ZeroVector;
	double TipForward = 0.0, TipSide = 0.0;
	void PlaceBody();
	bool bCovered = false;
	/** 1 = gepeng seperti kue dadar. */
	double Flat = 0.0;
	void Strike(struct FRdtActing& Acting);
	/** 0..1: kamera menengok ke dalam lubang dari atas bibirnya. */
	double PitView = 0.0;
	/** Menarik kamera mendekat kalau ada dinding atau tanah di antaranya. */
	FVector PullIn(const FVector& Focus, const FVector& Wanted, float DeltaTime, bool bOnlyInside = false);
	/** Kepala, badan, dan kakinya semua tertutup benda lain kalau dilihat dari titik itu. */
	bool IsBuried(const FVector& Focus, const FVector& Eye) const;
	double BuriedTime = 0.0;
	double CameraReach = 1.0;
	/** Gerak khas tiap tokoh di atas gerak dasar: apa yang dilihat, dipegang, dan ditakuti. */
	virtual void Act(struct FRdtActing& Acting, float DeltaTime) {}
	/** Bunyi satu langkah kaki, menurut lantai yang diinjak. */
	virtual void PlayStep(float Loudness) {}
	/** 0 tenang, 1 ketakutan setengah mati. Terlihat di muka, lutut, dan gemetarnya. */
	virtual double GetFear() const { return 0.0; }
	/** Tingkah iseng kalau lama diam. Time = detik sejak tingkah ini mulai. */
	virtual void Fidget(struct FRdtActing& Acting, int32 Kind, double Time) {}
	virtual void OnJumped_Implementation() override;
	virtual bool CanJumpInternal_Implementation() const override;
	/** Melompat, dengan kelonggaran: boleh sedikit terlambat dari tepi, dan boleh ditekan sedikit sebelum mendarat. */
	void PressJump();
	/** Detik sejak tombol lompat terakhir ditekan. Kasur pegas memakainya untuk tahu tolakannya tepat waktu atau tidak. */
public:
	double GetPressAge() const { return PressAge; }
protected:
	double EdgeTime = 0.0;
	double JumpWish = 0.0;
	double PressAge = 10.0;
	virtual void Landed(const FHitResult& Hit) override;
	/** Titik di ruang badan dari tengah kepala, sudah termasuk ukuran tokoh. */
	FVector NearHead(const FVector& Offset) const;
	/** Tangan menyangga dagu. */
	void HoldChin(FRdtActing& Acting, int32 Hand) const;
	/** Kamera dekat ke tangan, hanya kalau diminta lewat -RdtTangan. */
	bool WatchHands(FMinimalViewInfo& View) const;
	FString Who;
	double FallTime = 0.0;
	/** Sisa detik rautnya bertahan sesudah percakapan habis. */
	double LooseFace = 0.0;
	double IdleTime = 0.0;
	void MoveByCamera(FVector2D Move);
	void Drift(const FRdtInput& Input);
	/** Size = ukuran badan. Stride = secepat apa kaki pendeknya harus melangkah supaya tidak meluncur. */
	void UseBody(const TCHAR* MeshPath, double Size, float Stride);
	/** Badan memanjang saat melompat dan gepeng sebentar saat mendarat. */
	void TickBounce(float DeltaTime);
	FString BodyPath;
	double BodySize = 1.0;
	/** Naik atau turun undakan: kapsulnya pindah seketika, badan dan kameranya menyusul dengan mulus. */
	UFUNCTION()
	void SoftenStep(float DeltaTime, FVector OldLocation, FVector OldVelocity);
	double StepGap = 0.0;
	FVector GetSmoothLocation() const { return GetActorLocation() + FVector(0.0, 0.0, StepGap); }
	float BodyStride = 1.0f;

private:
	float Stretch = 0.0f;
	float StretchSpeed = 0.0f;
	float LastFall = 0.0f;

	FVector LastVelocity = FVector::ZeroVector;
	FVector2D Push = FVector2D::ZeroVector;
	double StillTime = 0.0;
	double NextGlance = 0.0;
	/** Kaki yang menumpu saat berdiri: 1 kiri, -1 kanan, dan kapan berganti. */
	double Stance = 0.7, NextStance = 3.0;
	FVector2D Glance = FVector2D::ZeroVector;
	double NextFidget = 2.2;
	double FidgetTime = -1.0;
	int32 FidgetKind = 0;
	bool bWasTalkOpen = false;
	void TickActing(const struct FRdtLine* Line, bool bMine, float DeltaTime);
};

/** Kakak di Luar: membawa dan memiringkan rumah. */
UCLASS()
class RUMAHDITANGAN_API ADamarCharacter : public ARdtCharacter
{
	GENERATED_BODY()

public:
	/** 0 = rumahnya di atas kepala, 1 = di depan dada dan diintip. */
	float GetPeek() const { return PeekAlpha; }
	explicit ADamarCharacter(const FObjectInitializer& Initializer);

	/** Dasar saku dada, tempat Kirana mendarat. */
	FVector GetPocket() const;

	/** Naik atau turun dari mainan di kebun. */
	/** Naik ke mainan, atau turun kalau None. bAtOnce = tanpa lompatan, untuk pergantian adegan. */
	void Mount(EToy Toy, bool bAtOnce = false);
	/** Masuk ke mulut talang di depannya. Salah kalau belum di situ. */
	bool EnterGutter();
	void LeaveGutter(const FVector& Feet, double Yaw);
	/** Tempuran, di RdtDamarTempuran.cpp: geraknya dipegang akar, batang, roda, atau jembatan sampai selesai atau tercebur. */
	void StartToil();
	void EndToil();
	/** Naik dari bergantung di tali ke pijakan ini. */
	void ClimbTo(const FVector& Feet);
	virtual bool KeepsHouse() const override;
	/** Melompat turun ke titik ini, lalu bebas lagi. */
	void HopDown(const FVector& Feet);
	bool IsToiling() const { return bToils; }
	/** Memaku atau menekan tuas terus sampai selesai, atau sampai ia bergerak. */
	void Persist() { bPersists = true; }
	bool IsPersisting() const { return bPersists; }
	/** Tempat berpijaknya kelihatan. Di gelap langkahnya meraba. */
	bool IsLitHere() const;
	bool IsShoving() const { return SlideShove > 0.5; }
	/** Lompatan turunnya dianggap selesai, karena adegan akan menaruhnya di tempat lain. */
	void EndHop() { if (bHopsOff) { StandDown(); } }
	/** Detik sejak mulai memakai mainan di kebun. */
	double GetToyAge() const { return ToyAge; }
	/** Tanpa rumah di kepala, semuanya di RdtDamarFree.cpp. */
	bool IsAiming() const { return AimAlpha > 0.5f; }
	void Shoot();
	void TakeRope();
	/** Kamera berputar halus ke arah ini. Gerakan kamera dari pemain membatalkannya. */
	void LookToward(const FVector& Spot) { FaceSpot = Spot; FaceLeft = 1.0; }
	/** Titik dan arah bidik ketapel. */
	TPair<FVector, FVector> GetAim() const;
	/** Sedang menempel di sulur atau di tali luncur. */
	bool IsHanging() const { return Way != EWay::Walk; }

	/** Tangan kanannya memukul atau meraih benda ini sebentar. */
	void Swat(const FVector& Spot) { SwatSpot = Spot; SwatTime = 0.0; }

	/** Memeriksa sesuatu dengan rumah masih di tangan: menghadap, menekuk lutut, lalu mengungkitnya pakai kaki dan bahu. */
	void Nudge(const FVector& Spot) { NudgeSpot = Spot; NudgeTime = 0.0; }

	/** Diseruduk Oyen. */
	void KnockBack(const FVector& From);
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual void ApplyInput(const FRdtInput& Input, float DeltaTime) override;
	virtual void CalcCamera(float DeltaTime, FMinimalViewInfo& OutResult) override;

protected:
	virtual void Act(struct FRdtActing& Acting, float DeltaTime) override;
	virtual void PlayStep(float Loudness) override;
	virtual void Fidget(struct FRdtActing& Acting, int32 Kind, double Time) override;

private:
	void HoldHouse(const AHouseCarried& House) const;
	/** Mengintip ke ruang tangga: menyelam lewat atap yang terbuka, lalu melihat seluruh dindingnya. */
	void PeekStairs(FMinimalViewInfo& OutResult, double Alpha);
	void Ride(const FRdtInput& Input, float DeltaTime);

	/** Bergelantungan di bawah rumah yang diterbangkan balon. */
	void Float(const FRdtInput& Input, float DeltaTime);
	bool bAirborne = false;
	float SkyView = 0.0f;
	FVector SwatSpot = FVector::ZeroVector;
	double SwatTime = 10.0;
	FVector NudgeSpot = FVector::ZeroVector;
	/** Takutnya pada Oyen raksasa yang dihaluskan, dan hitungan ke detak jantung berikutnya. */
	double Fear = 0.0, HeartLeft = 0.0;
	/** Dikejar Oyen: larinya lebih kencang, dan kameranya dari samping supaya keduanya terlihat. */
	bool IsFleeing() const;
	void TurnToFlight(const FVector2D& Look, float DeltaTime);
	float FlightView = 0.0f;
	FVector FlightShift = FVector::ZeroVector;
	float BossView = 0.0f, BossNear = 0.0f;
	/** Beban Oyen di rumah yang dijunjung: 0 kosong, 1 ditindih penuh. Bergerak seperti pegas, jadi hantaman cakarnya membuat Damar amblas lalu terangkat lagi. */
	double Burden = 0.0, BurdenSpeed = 0.0;
	EOyen BurdenMood = EOyen::Asleep;
	/** Sisi yang tertekan: -1 kiri Damar, 1 kanan. */
	double BurdenSide = 0.0;
	void BearCat(double Dt);
	virtual double GetFear() const override { return Fear; }
	void Tremble(float DeltaTime);
	void BossCamera(float DeltaTime, FMinimalViewInfo& OutResult);
	double NudgeTime = 10.0;

	/** Cara bergerak tanpa rumah. */
	enum class EWay : uint8 { Walk, Climb, Zip };
	EWay Way = EWay::Walk;
	void SetWay(EWay Next);
	void Roam(const FRdtInput& Input, float DeltaTime);
	FVector FaceSpot = FVector::ZeroVector;
	double FaceLeft = 0.0;
	/** Tetangga yang sedang diajak bicara: kameranya berputar pelan sampai keduanya terlihat, kecuali pemain memutarnya sendiri. */
	void FaceTalker(const FRdtInput& Input, float DeltaTime);
	/** Menyandarkan rumah di depan bangku tetangga. Mengisi OutInput dengan masukan yang berlaku selama disandarkan. */
	bool Lean(const FRdtInput& Input, float DeltaTime, FRdtInput& OutInput);
	TWeakObjectPtr<const class ARdtFolk> Talker;
	double TalkLeft = 0.0, TalkYaw = 0.0, TalkPitch = 0.0, TalkSpeed = 0.0;
	/** Kameranya menoleh sebanyak ini dari arah kendali, supaya Damar dan lawan bicaranya sama-sama masuk layar. */
	double TalkTurn = 0.0;
	bool bTalkOwn = false;
	int32 LeftFrom = -1;
	void Climb(const FRdtInput& Input, float DeltaTime);
	void Glide(const FRdtInput& Input, float DeltaTime);
	bool ActFree(struct FRdtActing& Acting, float DeltaTime);
	void FreeCamera(float DeltaTime, FMinimalViewInfo& View);
	/** Gua Mata Air Kakek, di RdtDamarCave.cpp. Benar kalau geraknya sudah diurus di situ. */
	bool WorkInCave(const FRdtInput& Input, float DeltaTime);
	/** Talang tebing, di RdtDamarTalang.cpp. */
	void Slide(const FRdtInput& Input, float DeltaTime);
	bool ActInGutter(struct FRdtActing& Acting, float DeltaTime);
	void SlideCamera(float DeltaTime, FMinimalViewInfo& View);
	bool Toil(const FRdtInput& Input, float DeltaTime);
	bool ActInConfluence(struct FRdtActing& Acting, float DeltaTime);
	void ToilCamera(float DeltaTime, FMinimalViewInfo& View);
	/** Mengangkat tiang tratag, dan menumpang di dalam rumah waktu tertukar. Di RdtTukar.cpp. */
	bool Brace(const FRdtInput& Input, float DeltaTime);
	void Ferry(const FRdtInput& Input, float DeltaTime);
	/** Tangga Air, di RdtHaul.cpp. Benar kalau tangannya sedang di engkol. */
	bool Haul(const FRdtInput& Input, float DeltaTime);
	bool ActHaul(struct FRdtActing& Acting);
	/** Lereng longsor, di RdtSeberang.cpp. */
	void Cross(const FRdtInput& Input, float DeltaTime);
	bool ActSlope(struct FRdtActing& Acting) const;
	/** Detik naiknya dari bergantung, kurang dari nol berarti tidak, dan sisa ayunannya. */
	double SlopeLift = -1.0, SlopeSway = 0.0, SlopeAir = 0.0;
	FVector SlopeFrom = FVector::ZeroVector, SlopeTo = FVector::ZeroVector;
	bool ActSwapped(struct FRdtActing& Acting, float DeltaTime);
	bool FerryCamera(float DeltaTime, FMinimalViewInfo& View);
	/** Gorong-gorong, di RdtGuling.cpp. */
	void Shove(const FRdtInput& Input, float DeltaTime);
	bool ActShove(struct FRdtActing& Acting) const;
	bool ShoveCamera(float DeltaTime, FMinimalViewInfo& View);
	double CrawlEye = 0.0;
	float ChaseView = 0.0f;
	float DownView = 0.0f;
	bool bToils = false, bPersists = false;
	double HopIn = 1.0, ToilStep = 0.0, SwingPush = 0.0, Pace = 1.0;
	FVector HopGoal = FVector::ZeroVector, ToilFrom = FVector::ZeroVector, ToilAim = FVector::ZeroVector;
	FVector2D ToilPush = FVector2D::ZeroVector;
	float ToilView = 0.0f;
	bool bSliding = false;
	FVector StepFrom = FVector::ZeroVector, SlideFrom = FVector::ZeroVector, SlideAim = FVector::ZeroVector;
	double StepIn = 0.0, SlideSit = 0.0, SlideHeel = 0.0, SlideLean = 0.0, SlideShove = 0.0, SlidePull = 3.0;
	float SlideView = 0.0f;
	bool ActInCave(struct FRdtActing& Acting, float DeltaTime);
	/** Di sumur, kameranya di samping: rakit, balok berikutnya, dan rumahnya terlihat sekaligus. */
	void RaftCamera(float DeltaTime, FMinimalViewInfo& View);
	float RaftView = 0.0f;
	/** Bagian Titipan Tetangga, di RdtTitipPeople.cpp. Kameranya dari atas bahu selama barangnya ada di papan jemuran. */
	bool ActInTitip(struct FRdtActing& Acting, float DeltaTime);
	void ThrowCamera(float DeltaTime, FMinimalViewInfo& View);
	float ThrowView = 0.0f;
	double RaftLevel = 0.0;
	/** Tinggi di sulur, atau jarak di tali. */
	double Along = 0.0;
	double WayTime = 0.0, ClimbStep = 0.0, Mantle = -1.0, NoGrab = 0.0, RopeSpeed = 0.0;
	double AimLeft = 0.0, AimPush = 0.0, ShotTime = 10.0;
	float AimAlpha = 0.0f, SpeedView = 0.0f, ValleyView = 0.0f;

	/** Mainan yang baru saja ditinggalkan, untuk melebur kameranya. */
	EToy LastToy = EToy::None;
	float ToyView = 0.0f;
	/** Condong badan saat mendorong ayunan: -1 ke kiri, 1 ke kanan tokoh. */
	double SwingLean = 0.0;
	/** Detik sejak mulai memakai mainan: mendekat, menaruh rumah, lalu siap bermain. */
	double ToyAge = 10.0;
	static constexpr double SettleNear = 0.30;
	static constexpr double SettleDown = 0.95;
	static constexpr double SettleReady = 1.35;
	FTransform HouseFrom;
	/** Tepi rumah di kiri (0) dan kanan (1) Damar, di dunia. */
	FVector GetHouseSide(const AHouseCarried& House, int32 Side) const;
	/** Langkah ke samping: telapak sekarang, asal langkahnya, dan umurnya 0 sampai 1. */
	void StepAlong(FRdtActing& Acting, float DeltaTime);
	FVector Soles[2] = {FVector::ZeroVector, FVector::ZeroVector}, SoleFrom[2] = {FVector::ZeroVector, FVector::ZeroVector};
	double SoleAge[2] = {1.0, 1.0};
	FVector LastStand = FVector::ZeroVector;
	/** Lompatan kecil naik ke mainan dan turun lagi, 0 sampai 1. */
	void HopOff(float DeltaTime);
	void StandDown();
	FTransform HopFrom;
	/** Letak kedua tangan saat mulai melompat, di ruang badan. */
	FVector HopHands[2] = {FVector::ZeroVector, FVector::ZeroVector};
	FTransform HopTo;
	double Hop = 1.0;
	bool bHopsOff = false;

	/** 0 = kamera jalan biasa, 1 = kamera mengintip ke dalam rumah. */
	float PeekAlpha = 0.0f;
	float PeekHold = 0.0f;
	/** Kemiringan rumah yang disandarkan, dan berapa lama stiknya ditarik mundur untuk pergi. */
	double LeanTilt = 0.0, LeanBack = 0.0;
	/** 1 = kamera menuang air. */
	float PourView = 0.0f;
};

/** Adik di Dalam: ikut terdorong saat rumah miring, dan bisa berpegangan. */
UCLASS()
class RUMAHDITANGAN_API AKiranaCharacter : public ARdtCharacter
{
	GENERATED_BODY()

public:
	/** Duduk di bubungan rumahnya, selama menyeberangi longsoran. Dipanggil tiap gambar. */
	void SitOnRidge(bool bSits);
	bool IsOnRidge() const { return bOnRidge; }

	explicit AKiranaCharacter(const FObjectInitializer& Initializer);

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual void ApplyInput(const FRdtInput& Input, float DeltaTime) override;
	virtual void CalcCamera(float DeltaTime, FMinimalViewInfo& OutResult) override;

	bool IsGripping() const { return bGripping; }

	/** Berdiri di ujung papan jemuran sambil memegang benang: 0 di lantai, 1 di ujung papan. Kemudinya -1 sampai 1. */
	double GetPerch() const { return Perch; }
	double GetPerchSteer() const { return PerchSteer; }

	EUmbrella GetUmbrella() const;
	/** Mengipas api tungku dengan ujung lengan bajunya. */
	void Fan() { FanTime = 0.0; }
	double GetFanAge() const { return FanTime; }
	void Clap() { ClapTime = 0.0; }
	/** Tangannya meraih benda di titik ini sebentar, misalnya di dalam adegan. */
	void Fiddle(const FVector& Spot) { TouchTime = 0.0; TouchSpot = Spot; }
	/** Satu irisan. Salah kalau pisaunya belum sempat naik lagi. */
	bool Cut();
	/** Detik sejak irisan terakhir, atau -1 kalau pisaunya sudah diletakkan. */
	double GetCut() const { return CutTime < 0.7 ? CutTime : -1.0; }

	/** Mengapung di air sumur di ruang raksasa. */
	bool IsAfloat() const { return bAfloat; }
	/** Mulai memanjat tangga tali. Semua titiknya di dunia. Then dijalankan waktu badannya sudah lewat lubang di atasnya; tanpa itu ia naik ke Land. */
	void TakeLadder(const FVector& Foot, double Top, const FVector& Land, double Yaw, TFunction<void()> Then = nullptr);
	/** Turun dari ruangan di atasnya: muncul di tangganya setinggi From, lalu merosot sampai ke lantai. */
	void ComeDown(const FVector& Foot, double From, double Yaw);
	bool IsOnLadder() const { return Rungs.bOn; }
	/** Baru sampai di ruangan lain: jangan langsung masuk lagi ke pintu yang sama. */
	void RestDoors(double Seconds) { Rungs.Rest = Seconds; }

	/** Terpental oleh cakar Oyen. */
	void KnockBack(const FVector& From);
	/** Terinjak cakar Oyen: gepeng dulu, lalu mengembang lagi. */
	void Flatten(const FVector& From);

	/** Berganti ukuran: lompatannya sedikit lebih tinggi saat mungil, supaya anak tangga buku terjangkau. */
	void SetTiny(bool bTiny);

	/** Benar selama kamera memandang dua mata raksasa di jendela depan. */
	bool IsStaring() const { return bStaring; }

	/** Saat hanyut, tubuh aslinya disembunyikan dan kameranya mengikuti Kirana mungil di Luar. */
	void SetWashed(bool bWashed);

	/** Panci Nenek jatuh tepat ke kepala, dan bantal kapuk diikat di punggung. */
	void WearGear();
	bool HasGear() const { return GearTime >= 0.0; }

	/** Panci lalu bantal. Rumah di tangan Damar meniru keduanya. */
	const TArray<TObjectPtr<UStaticMeshComponent>>& GetGear() const { return Gear; }

	/** Menempelkan satu perlengkapan ke tulangnya. Modelnya dibuat dalam pose diam, tegak menghadap Y+. */
	static void FitGear(UStaticMeshComponent& Part, USkeletalMeshComponent& Body, int32 Index);

	/** Seberapa besar kamera ikut miring. 0,3 bawaan, 0 untuk pemain yang mudah pusing. */
	static float CameraFollow;

protected:
	virtual void Act(struct FRdtActing& Acting, float DeltaTime) override;
	virtual void PlayStep(float Loudness) override;
	virtual void Fidget(struct FRdtActing& Acting, int32 Kind, double Time) override;

private:
	/** Lompatan bareng di ruang tangga: tenaga lompatan terakhirnya, dan sudah berapa detik. */
	virtual void OnJumped_Implementation() override;
	void CatchLift(float DeltaTime);
	struct FRungs
	{
		FVector Foot = FVector::ZeroVector, Land = FVector::ZeroVector;
		double Top = 0.0, Yaw = 0.0, Along = 0.0, Step = 0.0, Over = -1.0, Rest = 0.0;
		TFunction<void()> Then;
		/** Tangga tali yang sedang dipanjat. Tangan dan kakinya dipasang di anak tangga benda ini. */
		TWeakObjectPtr<class UStaticMeshComponent> Rope;
		bool bOn = false, bDown = false;
	};
	FRungs Rungs;
	bool ClimbLadder(const FRdtInput& Input, float DeltaTime);
	void DropLadder();
	bool ActLadder(struct FRdtActing& Acting) const;
	double JumpLift = 330.0, JumpAge = 10.0;
	/** Berdiri di atas benda yang berayun: badannya mencari tegak. */
	void Balance(struct FRdtActing& Acting);
	bool bGripping = false;
	/** Bagian Titipan Tetangga, di RdtTitipPeople.cpp. */
	bool WorkTitip(const FRdtInput& Input, float DeltaTime);
	/** Jadi bayangan di balai, dan menjaga rumah di atap angkot. Di RdtTukar.cpp. */
	bool Guard(const FRdtInput& Input, float DeltaTime);
	/** Duduk di bubungan dan memegang tali kait. Di RdtSeberang.cpp. */
	bool Ridge(const FRdtInput& Input, float DeltaTime);
	bool ActRidge(struct FRdtActing& Acting) const;
	bool RidgeCamera(float DeltaTime, FMinimalViewInfo& View);
	bool bOnRidge = false;
	double RidgeTurn = 0.0, RidgePull = 0.0;
	FVector RidgeEye = FVector::ZeroVector;
	/** Tangga Air, di RdtHaul.cpp: beratnya untuk rakit, dan gerak menimba serta menarik. */
	void Bail();
	bool ActBail(struct FRdtActing& Acting);
	bool ActSwapped(struct FRdtActing& Acting, float DeltaTime);
	bool GuardCamera(float DeltaTime, FMinimalViewInfo& View);
	/** Lorong yang berguling, di RdtGuling.cpp. */
	bool Scurry(const FRdtInput& Input, float DeltaTime);
	bool ActScurry(struct FRdtActing& Acting) const;
	bool ScurryCamera(FMinimalViewInfo& View) const;
	bool bWasDown = true;
	/** Tali atau ganjal yang sedang dipegangnya di atap angkot. */
	int32 RideSide = 0;
	double RidePull = 0.0, RideThrow = 1.0;
	bool bRidePulls = false;
	bool ActInTitip(struct FRdtActing& Acting, float DeltaTime);
	void TickPerch(float DeltaTime);
	void PerchCamera(FMinimalViewInfo& View) const;
	double Perch = 0.0, PerchSteer = 0.0, PerchYaw = 0.0;
	FVector PerchFrom = FVector::ZeroVector;
	bool bAfloat = false;
	/** Melayang turun dengan payung terbuka. */
	bool bGliding = false;
	double FanTime = 10.0;
	double ClapTime = 10.0;
	double CutTime = 10.0;
	/** 1 saat kameranya pindah ke samping talenan. */
	double ChopView = 0.0;
	void Swim(float DeltaTime);
	/** Detik sejak tangannya mulai meraih benda, dan letak benda itu. */
	double TouchTime = 10.0;
	FVector TouchSpot = FVector::ZeroVector;
	/** Kecepatan terseret karena rumah miring, cm per detik. */
	FVector2D Drift = FVector2D::ZeroVector;
	/** Tempat kakinya terakhir menapak, dan menahan lompatan melewati lubang lantai yang belum berjembatan. */
	double LeapFrom = 0.0;
	void HoldLeap();
	double SlideTime = 0.0;
	/** Lama kamera menatap wajah raksasa saat Damar pertama kali mengintip. */
	double StareTime = 0.0;
	bool bStaring = false;
	/** 0 = kamera biasa, 1 = kamera dari belakang bola benang ke jendela tempat Oyen mengintip. */
	double WindowView = 0.0;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Gear;
	/** Detik sejak panci mulai jatuh. Negatif berarti belum dipakai. */
	double GearTime = -1.0;
	void TickGear(float DeltaTime);

	/** Atap yang membingkai ruangan di mata Kirana. */
	TWeakObjectPtr<AActor> Roof;
};
