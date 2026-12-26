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

/** Celaka yang membuat tokoh tidak bisa dikendalikan sebentar: jatuh ke lubang, tercebur, gepeng, pusing. Aturannya di RdtOut.cpp. */
enum class EOut : uint8 { None, Pit, River, Squash, Dizzy };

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

	void GoOut(EOut Kind);
	EOut GetOut() const { return Out; }
	/** Satu tekanan tombol lompat saat celaka: hatinya terisi lebih cepat. */
	void Mash();
	bool IsHealed() const { return Heal >= 1.0; }
	double GetHeal() const { return FMath::Clamp(Heal, 0.0, 1.0); }
	double GetOutTime() const { return OutTime; }
	double GetMashTime() const { return MashTime; }
	/** Seberapa rapat kain menutup layar pemain ini, 0 sampai 1. */
	double GetShut() const;
	/** Benar selama bintang berputar di atas kepalanya. */
	bool SeesStars() const { return Out == EOut::Dizzy || (Out == EOut::Squash && OutTime > 0.4) || (Out == EOut::Pit && LandTime > 0.1); }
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
	double EdgeTime = 0.0;
	double JumpWish = 0.0;
	virtual void Landed(const FHitResult& Hit) override;
	/** Titik di ruang badan dari tengah kepala, sudah termasuk ukuran tokoh. */
	FVector NearHead(const FVector& Offset) const;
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
	/** Lompatan turunnya dianggap selesai, karena adegan akan menaruhnya di tempat lain. */
	void EndHop() { if (bHopsOff) { StandDown(); } }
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
	float BossView = 0.0f;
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
	/** Lompatan kecil naik ke mainan dan turun lagi, 0 sampai 1. */
	void HopOff(float DeltaTime);
	void StandDown();
	FTransform HopFrom;
	/** Letak kedua tangan saat mulai melompat, di ruang badan. */
	FVector HopHands[2] = {FVector::ZeroVector, FVector::ZeroVector};
	FVector HopTo = FVector::ZeroVector;
	double Hop = 1.0;
	bool bHopsOff = false;

	/** 0 = kamera jalan biasa, 1 = kamera mengintip ke dalam rumah. */
	float PeekAlpha = 0.0f;
	float PeekHold = 0.0f;
	/** 1 = kamera menuang air. */
	float PourView = 0.0f;
};

/** Adik di Dalam: ikut terdorong saat rumah miring, dan bisa berpegangan. */
UCLASS()
class RUMAHDITANGAN_API AKiranaCharacter : public ARdtCharacter
{
	GENERATED_BODY()

public:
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
	/** Satu irisan. Salah kalau pisaunya belum sempat naik lagi. */
	bool Cut();
	/** Detik sejak irisan terakhir, atau -1 kalau pisaunya sudah diletakkan. */
	double GetCut() const { return CutTime < 0.7 ? CutTime : -1.0; }

	/** Mengapung di air sumur di ruang raksasa. */
	bool IsAfloat() const { return bAfloat; }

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
	double JumpLift = 330.0, JumpAge = 10.0;
	/** Berdiri di atas benda yang berayun: badannya mencari tegak. */
	void Balance(struct FRdtActing& Acting);
	bool bGripping = false;
	/** Bagian Titipan Tetangga, di RdtTitipPeople.cpp. */
	bool WorkTitip(const FRdtInput& Input, float DeltaTime);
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
