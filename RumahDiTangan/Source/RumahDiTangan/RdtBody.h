#pragma once

#include "CoreMinimal.h"
#include "Components/SkeletalMeshComponent.h"
#include "RdtBody.generated.h"

class UMaterialInstanceDynamic;
class UMaterialInterface;

/** Satu bahan pada badan atau perlengkapan tokoh, utuh dan versi yang bisa menipis. */
USTRUCT()
struct FRdtPaint
{
	GENERATED_BODY()

	UPROPERTY(Transient)
	TObjectPtr<UMeshComponent> Mesh;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> Full;
	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> Thin;
	int32 Slot = 0;
};

/** Cara satu tangan memegang. Semua arah di ruang badan: X+ kiri tokoh, Y+ depan, Z+ atas. */
struct FRdtGrip
{
	/** Arah jari dari pergelangan, dan arah hadap telapaknya. */
	FVector Fingers = FVector::YAxisVector, Palm = FVector::ZAxisVector;
	/** Arah batang yang digenggam, dan jari-jarinya. Kurang dari nol = menempel di permukaan datar. */
	FVector Bar = FVector::ZeroVector;
	double Radius = -1.0;
	/** Tekukan jari di permukaan datar: 0 lurus, 1 mengepal. */
	double Curl = 0.25;
	/** Telunjuk dan jari tengah lurus membentuk V. */
	bool bVee = false;
};

/** Permintaan gerak dari tokoh untuk satu frame. Badan mengejarnya dengan pegas, jadi nilainya boleh melompat. */
struct FRdtActing
{
	/** Derajat condong badan: X ke depan, Y ke kiri tokoh. */
	FVector2D Lean = FVector2D::ZeroVector;
	/** Pinggul bergeser ke kiri tokoh sekian cm karena tumpuannya pindah kaki. Telapaknya tetap di tempat. */
	float Shift = 0.0f;
	/** 0 = napas tenang, 1 = terengah-engah. */
	float Effort = 0.0f;
	/** Badan turun sekian cm sementara telapak kaki tetap di tempat. */
	float Crouch = 0.0f;
	/** Kaki melebar sekian cm ke tiap sisi. */
	float Straddle = 0.0f;
	/** 0..1: lengan berputar seperti baling-baling. */
	float Flail = 0.0f;
	/** 0..1: kaki menendang udara. */
	float Kick = 0.0f;
	/** 0..1: duduk dengan paha ke depan. */
	float Sit = 0.0f;
	/** Lebar kayuhan 0..1 dan sudut engkolnya dalam radian. Hanya dipakai saat duduk. */
	float Pedal = 0.0f;
	double Crank = 0.0;
	/** Telapak mengikuti tinggi dan kemiringan pijakannya. Hanya saat berdiri di tanah. */
	bool bPlant = false;
	/** Kakinya tidak menapak apa pun: duduk, bergantung, memanjat. Tanpa ini animasi bawaan menarik badannya turun mencari lantai. */
	bool bFloat = false;
	/** Tujuan pergelangan kaki di ruang badan, kiri lalu kanan, misalnya pedal. Hanya dipakai saat duduk. */
	TOptional<FVector> Feet[2];
	/** Titik di dunia yang dilihat. */
	TOptional<FVector> Gaze;
	/** Tujuan tangan di ruang badan, kiri lalu kanan. */
	TOptional<FVector> Hands[2];
	/** Kosong = tangan santai dan tujuan di atas adalah pergelangannya. Terisi = tujuannya titik di benda yang dipegang. */
	TOptional<FRdtGrip> Grips[2];

	/** Menggenggam batang yang porosnya lewat Spot. Tanpa Bar, batangnya tegak lurus jari dan telapak. */
	void Grab(int32 Side, const FVector& Spot, const FVector& Fingers, const FVector& Palm, double Radius, const FVector& Bar = FVector::ZeroVector);
	/** Menempelkan telapak ke permukaan di Spot. */
	void Press(int32 Side, const FVector& Spot, const FVector& Fingers, const FVector& Palm, double Curl = 0.25);
};

/** Bentuk badan berbaju yang tidak boleh dimasuki lengannya sendiri: satu kotak bersudut bulat dan beberapa bola lonjong, di pose diam. */
struct FRdtTorso
{
	FVector Box = FVector::ZeroVector, Half = FVector::ZeroVector;
	double Round = 0.0;
	/** Tengah dan jari-jari tiap bola lonjong. */
	TArray<TPair<FVector, FVector>, TInlineAllocator<2>> Balls;
	/** Tebal lengan atas, lengan bawah, dan tangan. */
	double Upper = 6.0, Fore = 6.0, Hand = 5.0;

	/** Jarak titik ke permukaan baju. Kurang dari nol berarti di dalam badan. */
	double Distance(const FVector& Spot) const;
};

/** Badan tokoh yang tangannya bisa memegang titik tertentu di dunia, ditambahkan di atas animasi biasa. */
UCLASS()
class RUMAHDITANGAN_API URdtBody : public USkeletalMeshComponent
{
	GENERATED_BODY()

public:
	/** Dipanggil Tools/unreal/tokoh.py: arah permukaan kain yang disebut dihitung ulang setelah tulang bergerak, supaya lipatannya tidak menggelap. */
	UFUNCTION(BlueprintCallable, Category = "Rdt")
	static bool PrepareCloth(USkeletalMesh* Shape, const TArray<FName>& Cloth);

	/** 0 = lengan mengikuti animasi, 1 = kedua tangan tepat di sasaran. */
	float HoldAlpha = 0.0f;
	/** Kiri lalu kanan, di ruang badan, supaya tidak tertinggal satu frame saat tokohnya berjalan. */
	FVector HandTargets[2] = {FVector::ZeroVector, FVector::ZeroVector};
	/** Terisi = sasaran di atas adalah batang, misalnya tali ayunan. Kosong = menjunjung rumah. */
	TOptional<FRdtGrip> HoldGrips[2];

	/** Tebal jari dan telapak dibanding ukuran dasarnya, sama dengan hand_size di Tools/buat_tokoh.py. */
	double HandSize = 1.9;
	/** Titik di dunia yang sedang digenggam tangannya, untuk menaruh benda. Radius = jari-jari batangnya. */
	FVector GetGripSpot(int32 Side, double Radius = 0.0) const;
	/** Selisih titik genggam dengan sasarannya di bingkai ini, cm. Kurang dari nol = tidak memegang apa-apa. */
	double GripMiss[2] = {-1.0, -1.0};

	FRdtActing Acting;
	void TickActing(float DeltaTime);

	/** Benar hanya pada frame saat kaki kiri atau kanan menapak. */
	bool bStepped[2] = {false, false};

	/** Ayunan badan saat berjalan, untuk benda yang dibawa: X = derajat miring ke kiri, Y = naik dalam cm. */
	FVector2D Bob = FVector2D::ZeroVector;

	/** Titik di kepala tempat beban dijunjung, di ruang badan: pose diam, lalu letaknya sekarang. */
	FVector CrownRest = FVector::ZeroVector;
	FVector Crown = FVector::ZeroVector;
	/** Letaknya menurut pose bingkai ini juga. Bebannya boleh terlambat turun, tetapi kepala yang naik langsung mendorongnya. */
	FVector GetCrownNow() const;

	/** 1 = kepala ditegakkan karena ada beban di atasnya, seperti orang menyunggi bakul. 0 = kepala bebas menunduk. */
	float Balance = 0.0f;

	/** Mulut bergerak selama benar. */
	bool bTalking = false;
	/** Bukaan mulut menurut suaranya. Kosong = kalimat tanpa suara, mulutnya bergerak sendiri. */
	TOptional<bool> Lipsync;
	/** Raut sekarang, urutannya sama dengan ERdtMood, ditambah Scared di ujungnya. */
	int32 Mood = 0;
	/** Mata membelalak dan mulut bergelombang. Hanya Damar yang punya. */
	static constexpr int32 Scared = 5;
	/** Selama lebih dari nol, rautnya kaget apa pun suasana hatinya. */
	float Startle = 0.0f;

	/** Menyiapkan bagian muka yang bisa muncul dan hilang. Panggil sekali sebelum bahannya disalin ke tiruan. */
	void StartFace();
	void TickFace(float DeltaTime);

	/** Dipakai potret di kotak dialog, supaya sama persis dengan wajah aslinya. */
	bool IsMouthOpen() const { return bMouthOpen; }
	bool AreEyesClosed() const { return bEyesClosed; }

	/** Lengan direntangkan menjauhi badan yang lebar, dalam derajat. */
	float ArmSpread = 0.0f;
	/** Goyang bebek: derajat miring badan untuk tiap cm beda tinggi kedua kaki. */
	float Waddle = 0.0f;
	/** Ujung lengan baju yang kosong terkulai dan mengayun. */
	bool bLooseSleeves = false;
	/** Badan yang harus dihindari lengannya. */
	FRdtTorso Torso;
	/** Sedalam apa lengannya masuk ke badan di bingkai ini, cm. Nol berarti bersih. */
	double Dig = 0.0;
	/** Rambut menegak saat kaget (1) atau layu saat kesal (-1). */
	float Perk = 0.0f;
	/** Rambut condong ke arah ini, di dunia, dalam cm. */
	FVector HairLean = FVector::ZeroVector;

	/** 1 = utuh, 0 = tembus pandang. Dipakai saat kamera pemiliknya terpaksa menempel di dekat dinding. */
	void SetPresence(float Wanted);
	/** Yang ikut memudar bersama badan: helm panci dan ransel bantal. Diisi sebelum bermain. */
	TArray<UMeshComponent*, TInlineAllocator<2>> Worn;

	/** Menghitung ayunan rambut dan lengan baju. */
	void TickLoose(float DeltaTime);

	/** Tengah kepala di dunia tempat badan ini berada. */
	static FVector GetHeadCentre(const USkeletalMeshComponent& Where);

	/** Tiruan badan ini punya letak kepalanya sendiri, jadi bahan rambutnya harus terpisah. */
	UMaterialInstanceDynamic* CopyHair(USkeletalMeshComponent& Copy, const TCHAR* Family = TEXT("MI_")) const;
	void PlaceHair(UMaterialInstanceDynamic& Material, const USkeletalMeshComponent& Where) const;

	virtual void FinalizeBoneTransform() override;

private:
	UPROPERTY()
	TArray<TObjectPtr<UMaterialInstanceDynamic>> Lids;
	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> OpenMouth;
	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> Teeth;
	/** Alis dan garis mulut tertutup, satu untuk tiap raut. */
	UPROPERTY()
	TArray<TObjectPtr<UMaterialInstanceDynamic>> Brows;
	UPROPERTY()
	TArray<TObjectPtr<UMaterialInstanceDynamic>> Lips;
	UPROPERTY()
	TArray<TObjectPtr<UMaterialInstanceDynamic>> Stares;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> Hair;
	/** Kembaran rambut yang bisa menipis. */
	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> ThinHair;
	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> InnerSmile;
	/** Bahan asli tiap bagian badan dan turunannya yang bisa memudar. Bagian muka dan rambut memakai bahan yang sama untuk keduanya. */
	UPROPERTY()
	TArray<FRdtPaint> Paints;
	float Presence = 1.0f;
	/** Ayunan ujung rambut di ruang badan, supaya bisa dipakai tiruan dengan ukuran lain. */
	FVector Sway = FVector::ZeroVector;
	FVector SwaySpeed = FVector::ZeroVector;
	FVector LastHead = FVector::ZeroVector;
	/** Arah pangkal dan ujung lengan baju, kiri lalu kanan, di ruang badan. */
	FVector Sleeve[2][2];
	FVector SleeveSpeed[2][2];
	bool bLooseReady = false;

	FVector2D Lean = FVector2D::ZeroVector, LeanSpeed = FVector2D::ZeroVector;
	float Crouch = 0.0f, CrouchSpeed = 0.0f;
	/** Geseran pinggul, tarikan napas, dan perut yang memantul: semuanya punya bobot, jadi menyusul pelan. */
	float Shift = 0.0f, ShiftSpeed = 0.0f;
	float Effort = 0.0f, Jelly = 0.0f, JellySpeed = 0.0f;
	double BreathPhase = 0.0, TurnRate = 0.0, LastYaw = 0.0, LastFall = 0.0;
	/** -1 habis dihembuskan, 1 penuh. */
	double GetBreath() const;
	void Breathe(TArray<FTransform>& Bones) const;
	float Straddle = 0.0f, Flail = 0.0f, Kick = 0.0f, Sit = 0.0f, Afloat = 0.0f;
	/** Derajat menoleh ke kiri dan mendongak. */
	FVector2D Look = FVector2D::ZeroVector;
	FVector HandGoals[2] = {FVector::ZeroVector, FVector::ZeroVector};
	float HandBlend[2] = {0.0f, 0.0f};
	/** Beda tinggi pijakan tiap kaki dari dasar badan, arah permukaannya, dan turunnya pinggul. Semua di ruang badan. */
	double SoleLift[2] = {0.0, 0.0};
	FVector SoleUp[2] = {FVector::UpVector, FVector::UpVector};
	double Sink = 0.0;
	double ActTime = 0.0;
	double ChestHeight = 0.0;
	double StepHigh[2] = {-1000.0, -1000.0};
	double LastStep = -1.0;

	bool bMouthOpen = false;
	bool bEyesClosed = false;
	double FaceTime = 0.0;
	double NextBlink = 1.5;

	/** Gaya kartun di atas animasi manekin: goyang bebek, lengan merentang, dan lengan baju terkulai. */
	/** Melepas badan dari lantai: pinggul kembali setinggi pose diam dan kakinya lurus. */
	void Unplant(TArray<FTransform>& Bones) const;
	void Clown(TArray<FTransform>& Bones) const;
	/** Condong, menoleh, dan panik. */
	void Act(TArray<FTransform>& Bones) const;
	/** Mencari pijakan tiap kaki. */
	void FeelGround(const TArray<FTransform>& Bones, float Step);
	/** Menurunkan badan dengan telapak kaki tetap menapak, juga di lereng, batu, dan undakan. */
	void Squat(TArray<FTransform>& Bones) const;
	/** Memutar telapak supaya menekan sisi rumah yang dipegang. */
	void Grasp(TArray<FTransform>& Bones, int32 Side, float Alpha) const;
	/** Menghadapkan tangan, dan membagi puntirannya ke lengan. */
	void Aim(TArray<FTransform>& Bones, int32 Side, const FVector& WantFingers, const FVector& WantPalm, float Alpha) const;
	/** Menaruh titik genggam tepat di sasaran, lalu menekuk jarinya sampai menyentuh. */
	void Grip(TArray<FTransform>& Bones, int32 Side, const FVector& Spot, const FRdtGrip& How, float Alpha, float Gripped);
	/** Menekuk jari mengelilingi batang, atau setengah terbuka di permukaan datar. */
	void Fold(TArray<FTransform>& Bones, int32 Side, const FRdtGrip& How, float Alpha) const;
	/** Lengan baju yang kepanjangan: menutupi tangan, atau tersingsing selama memegang. */
	void RollSleeve(TArray<FTransform>& Bones, int32 Side, float Alpha) const;

	/** Bentuk tangan di pose diam, di ruang tulang tangannya. */
	struct FHandRest
	{
		FVector Fingers = FVector::XAxisVector, Palm = FVector::ZAxisVector;
		double Span = 0.0;
		int32 Joints[5][3];
		FTransform Rest[5][3];
	};
	mutable FHandRest HandRest[2];
	const FHandRest* GetHandRest(int32 Side) const;
	FVector GripFromWrist(const FHandRest& Rest, const FRdtGrip& How) const;
	FRdtGrip GripNow[2];
	float GripBlend[2] = {0.0f, 0.0f};
	/** Tangan berputar mengelilingi batangnya sekian derajat supaya pergelangannya tidak patah. */
	double GripSpin[2] = {0.0, 0.0};

	/** Menaruh tulang penengah di antara badan dan lengan, supaya kain di ketiak membulat. */
	void Armpit(TArray<FTransform>& Bones) const;
	/** Uneven = beda tinggi pijakan kanan dan kiri, yang bukan bagian dari langkahnya. */
	double WaddleLean(const TArray<FTransform>& Bones, double Uneven = 0.0) const;
	/** Memutar satu tulang beserta semua anaknya di sekitar pangkalnya. */
	void Turn(TArray<FTransform>& Bones, const FName& Bone, const FQuat& Rotation) const;
	void Reach(TArray<FTransform>& Bones, int32 Side, const FVector& Target, float Alpha);
	/** Dari ruang badan sekarang ke pose diam, tempat Torso diukur. */
	FTransform ToRest(const TArray<FTransform>& Bones) const;
	void MeasureDig(const TArray<FTransform>& Bones);
	/** Langkah terakhir untuk semua gerak lengan, dari animasi maupun dari sasaran: membukanya kalau masih masuk ke badan. */
	void OpenArm(TArray<FTransform>& Bones, int32 Side);
	/** Derajat ke samping dan berputar ke luar. */
	FVector2D Open[2] = {FVector2D::ZeroVector, FVector2D::ZeroVector};
	/** Putaran siku menjauhi badan, derajat, dihaluskan supaya tidak pernah meloncat. */
	double Swivel[2] = {0.0, 0.0};
	float ActStep = 0.016f;
	/** IK dua tulang untuk lengan atau kaki. Semua titik di ruang badan. */
	void Limb(TArray<FTransform>& Bones, int32 A, int32 B, int32 C, const FVector& Goal, const FVector& Pole) const;
};
