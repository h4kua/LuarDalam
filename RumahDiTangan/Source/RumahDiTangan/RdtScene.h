#pragma once

#include "CoreMinimal.h"
#include "UObject/WeakObjectPtrTemplates.h"

class ACameraActor;
class ACharacter;
class ARdtCharacter;
class ARdtGameMode;

/** Gerak satu kamera selama satu gambar. */
struct FRdtMove
{
	FVector From = FVector::ZeroVector, To = FVector::ZeroVector;
	FVector LookFrom = FVector::ZeroVector, LookTo = FVector::ZeroVector;
	float FovFrom = 50.0f, FovTo = 50.0f;
};

/** Satu pengambilan gambar di sebuah adegan. */
struct FRdtShot
{
	/** Paling sebentar. Gambar yang berisi ucapan menunggu sampai ucapannya selesai. */
	double Length = 4.0;
	FRdtMove Camera;
	/** Bagian layar untuk dunia Luar: 1 penuh, 0 berarti dunia Dalam yang penuh, 0.5 terbelah dua. */
	double Share = 1.0;
	/** Kamera dunia Dalam kalau layarnya terbelah. */
	FRdtMove Other;
	/** Mengisi ulang kameranya tiap saat, untuk gambar yang menempel pada benda yang ikut bergerak. */
	TFunction<void(FRdtMove& Camera)> Track;
	/** Ucapan dengan tanda yang sama seperti FRdtStory::Say. */
	TArray<const TCHAR*> Lines;
	TFunction<void()> Begin;
	/** Dipanggil tiap bingkai dengan umur gambar ini. */
	TFunction<void(double Time)> Act;
	/** Gelap di awal dan di akhir, dalam detik. */
	float FadeIn = 0.0f, FadeOut = 0.0f;
	/** Kartu nama besar, misalnya untuk bos. */
	const TCHAR* Card = nullptr;
	const TCHAR* CardNote = nullptr;
	/** Goyangan kamera karena rumahnya mengamuk. */
	float Shake = 0.0f;
};

/** Adegan: kamera sendiri, pita hitam di atas dan bawah, dan pemain hanya menonton. Selalu bisa dilewati. */
class FRdtScene
{
public:
	FRdtScene(ARdtGameMode& InGame, const FString& InName, TArray<FRdtShot>&& InShots, TFunction<void()>&& InDone);
	~FRdtScene();

	/** Salah kalau adegannya sudah habis. */
	bool Tick(float DeltaTime);
	void Skip() { bSkipped = true; }
	bool WasSkipped() const { return bSkipped; }
	/** Tombol lewati sedang ditahan. Adegan dilompati setelah cukup lama. */
	void Hold(bool bHeld, float DeltaTime);
	double GetHold() const { return Held / HoldLength; }

	const FString& GetName() const { return Name; }
	int32 GetIndex() const { return Index; }
	const FRdtShot& GetShot() const { return Shots[Index]; }
	double GetShotTime() const { return Time; }
	double GetAge() const { return Age; }
	/** 0 terang, 1 gelap. */
	float GetDark() const;

	TFunction<void()> Done;

	/** Menyuruh tokoh berjalan ke suatu tempat. Benar kalau sudah sampai. */
	static bool Walk(ACharacter* Person, const FVector& Goal, double Effort = 1.0);
	/** Memutar tokoh perlahan ke arah suatu titik. */
	static void Face(ACharacter* Person, const FVector& Target, double Speed = 7.0);
	/** Memindahkan tokoh seketika, berdiri di tanah di bawah titik itu. */
	static void Place(ACharacter* Person, const FVector& Spot, double Yaw);
	/** Yang pertama dari beberapa letak kamera yang pandangannya ke Target tidak terhalang. */
	static FVector Pick(const UWorld* World, const FVector& Target, std::initializer_list<FVector> Spots);

private:
	static constexpr double HoldLength = 0.8;
	ARdtGameMode& Game;
	FString Name;
	TArray<FRdtShot> Shots;
	TWeakObjectPtr<ACameraActor> Cameras[2];
	/** Kamera pinjaman tidak dihapus sesudah adegannya habis. */
	bool bLent[2] = {false, false};
	int32 Index = 0;
	double Time = 0.0, Age = 0.0, Held = 0.0, Ending = 0.0;
	bool bSkipped = false;

	void Start();
	void Aim(int32 Who, const FRdtMove& Move) const;
};
