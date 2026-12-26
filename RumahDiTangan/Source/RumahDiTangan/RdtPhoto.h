#pragma once

#include "CoreMinimal.h"
#include "RdtMemories.h"
#include "RdtPhotoRules.h"

class ACameraActor;
class ARdtCharacter;
class ARdtGameMode;


/** Tempat berfoto. Empat di antaranya terbuka setelah kenangannya ditemukan. */
struct FRdtBackdrop
{
	const TCHAR* Name;
	FVector2D Spot;
	/** Arah hadap kedua tokoh, ke kamera. */
	FVector2D Facing;
	TOptional<EMemory> Needs;
	/** Kirana berdiri di telapak tangan kakaknya. */
	bool bPalm = false;

	static const TArray<FRdtBackdrop>& All();
};

/**
 * Foto bareng sebagai permainan berdua. Aturannya di FPhotoSim: Damar menangkap Kirana di telapak tangannya, lalu empat ronde adu kompak.
 * Tiap ronde yang kompak membuat Kirana lebih besar di fotonya, sampai sama besar dengan kakaknya. Hasilnya satu strip empat gambar.
 * Setelah itu keduanya boleh bergaya bebas di tempat lain. Selama berfoto cerita berhenti, dan sesudahnya kedua tokoh kembali persis ke tempat semula.
 */
class FRdtPhoto
{
public:
	enum class EStage : uint8 { Catch, Round, Posing, Counting, Strip };

	explicit FRdtPhoto(ARdtGameMode& InGame);
	~FRdtPhoto();

	void Tick(float DeltaTime);
	void ChangePose(int32 Who, int32 Step);
	void ChangeBackdrop(int32 Step);
	/** Tombol gerak dan lompat masing-masing: menggeser telapak tangan, berjalan di pinggir rumah, berganti gaya, dan melompat. */
	void Read(int32 Who, const struct FRdtInput& Input);
	/** Mulai menghitung mundur, atau main lagi setelah stripnya jadi. */
	void Press();
	bool IsGame() const { return Stage == EStage::Catch || Stage == EStage::Round; }
	const FPhotoSim& GetSim() const { return Sim; }
	/** Strip ini hasil permainan, bukan gaya bebas. */
	bool HasScore() const { return bScored; }
	/** Detik sejak gambar ronde ini jadi, atau kurang dari nol. */
	double GetCheer() const { return Cheer; }

	static constexpr int32 Shots = 4;
	EStage GetStage() const { return Stage; }
	double GetStageTime() const { return StageTime; }
	/** Angka hitung mundur, atau 0 saat menjepret. */
	int32 GetCount() const;
	int32 GetTaken() const { return Taken; }
	/** 1 tepat saat lampu kilat, lalu memudar. */
	float GetFlash() const { return Flash; }
	/** Layar sedang direkam, jadi tulisan harus hilang dari layar. */
	bool IsCapturing() const { return bCapturing && Stage != EStage::Strip; }
	const FRdtBackdrop& GetBackdrop() const { return FRdtBackdrop::All()[Backdrop]; }
	bool IsOpen(int32 Index) const;
	static const TCHAR* GetPoseName(EPose Pose);
	EPose GetPose(int32 Who) const { return Poses[Who]; }
	/** Kotak strip di layar dalam piksel, diisi HUD saat menggambarnya. */
	FBox2D StripArea = FBox2D(ForceInit);
	bool IsSaved() const { return !SavedFile.IsEmpty(); }
	const FString& GetFile() const { return SavedFile; }

	static FString Folder();
	/** Strip terbaru, atau kosong. */
	static FString Newest();

private:
	ARdtGameMode& Game;
	TWeakObjectPtr<ACameraActor> Camera;
	ARdtCharacter* People[2] = {nullptr, nullptr};
	FTransform Homes[2];
	FRotator Views[2];
	EStage Stage = EStage::Catch;
	FPhotoSim Sim;
	double Ways[2] = {0.0, 0.0};
	/** Arah yang sudah dibaca, supaya satu dorongan stik berarti satu langkah. */
	FIntPoint Pushed[2] = {FIntPoint::ZeroValue, FIntPoint::ZeroValue};
	double Cheer = -1.0;
	bool bScored = false;
	/** Besar Kirana yang sedang terlihat, mengejar besar yang seharusnya sambil memantul. */
	double Size = 1.0, SizeSpeed = 0.0;
	/** Telapak tangan turun saat ditimpa, lalu memantul. */
	double Dip = 0.0, DipSpeed = 0.0;
	/** Lompatan Kirana di atas telapak tangan. */
	double PalmHop = 10.0;
	/** Tinggi tanah di bawah tiap tokoh. */
	double Ground[2] = {0.0, 0.0};
	double StageTime = 0.0;
	int32 Taken = 0;
	int32 Backdrop = 0;
	float Flash = 0.0f;
	bool bCapturing = false;
	bool bJumped = false;
	EPose Poses[2] = {EPose::Peace, EPose::Peace};
	FString SavedFile;
	FDelegateHandle Listener;

	void Arrange();
	void Hop(int32 Who);
	void Replay();
	void TickCatch(float DeltaTime);
	void TickRound(float DeltaTime);
	/** Kirana berdiri di telapak tangan kakaknya. */
	bool IsHeld() const;
	FVector GetPalm() const;
	void Capture();
	void Receive(int32 Width, int32 Height, const TArray<FColor>& Colors);
};
