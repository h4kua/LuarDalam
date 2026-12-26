#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "RdtBind.h"

class ARdtGameMode;

enum class EMenu : uint8
{
	Title,
	/** Memastikan sebelum titik simpan yang lama diganti. */
	Fresh,
	/** Siapa memegang apa dan tombolnya apa saja, tepat sebelum permainan baru dimulai. */
	Ready,
	Settings,
	Keys,
	Pause
};

struct FRdtMenuItem
{
	FString Text;
	/** Keterangan kecil, hanya tampil saat pilihan ini disorot. */
	FString Note;
	/** 0 sampai 10 untuk penggeser. Negatif berarti bukan penggeser. */
	int32 Level = -1;
	/** Nilai untuk pilihan yang bukan penggeser. */
	FString Value;
	bool bEnabled = true;
	TFunction<void()> Press;
	TFunction<void(int32 Step)> Change;
	/** Tugas yang tombolnya digambar di ujung baris, untuk halaman ganti tombol. */
	TArray<EAct> Acts;
	/** 1 menyala, 0 mati. Negatif berarti bukan sakelar. */
	int32 Lit = -1;
};

/** Menu awal, jeda, dan pengaturan. Halaman bertumpuk, jadi Kembali selalu ke halaman yang membukanya. Digambar oleh ARdtHUD. */
class FRdtMenu
{
public:
	explicit FRdtMenu(ARdtGameMode& InGame);

	void Open(EMenu Page);
	void Close();
	bool IsOpen() const { return Stack.Num() > 0; }
	/** Sesudah menu tertutup jawabannya layar judul, jadi bertanya kapan saja aman. */
	EMenu GetPage() const { return Stack.IsEmpty() ? EMenu::Title : Stack.Last().Page; }
	const TCHAR* GetTitle() const;
	TArray<FRdtMenuItem> GetItems() const { return GetItems(Tab, bPadKeys); }
	/** Isi lembar yang lain, untuk kolom pemain yang sedang tidak diatur. */
	TArray<FRdtMenuItem> GetItems(int32 Sheet, bool bStick) const;
	/** Di dalam rumah: pengaturan dan ganti tombol dibuka lewat jendela. */
	bool IsInside() const { return IsOpen() && (GetPage() == EMenu::Settings || GetPage() == EMenu::Keys); }
	int32 GetChoice() const { return Stack.Last().Choice; }

	/** Detik sungguhan sejak halaman ini dibuka, dan sejak sorotannya pindah. Tetap berjalan saat permainan dijeda. */
	double GetAge() const { return Now() - OpenTime; }
	double GetMoveAge() const { return Now() - MoveTime; }

	void Move(int32 Step);
	void Change(int32 Step);
	void Press();
	void Back();
	/** Pindah lembar pengaturan. */
	void Turn(int32 Step);
	int32 GetTab() const { return Tab; }
	/** Judul lembar halaman ini. Kosong kalau halamannya hanya selembar. */
	TArray<FString> GetTabs() const;
	/** Menyorot satu pilihan langsung, untuk tetikus. */
	void Point(int32 Choice);

	/** Sedang menunggu pemain menekan tombol baru. */
	bool IsListening() const { return Wanted.Num() > 0; }
	/** Tugas yang sedang ditunggu tombolnya. */
	EAct GetWanted() const { return Wanted.Num() ? Wanted[0] : EAct::Count; }
	/** Detik sungguhan yang tersisa sebelum batal sendiri. */
	double GetPatience() const { return ListenTime + 9.0 - Now(); }
	/** Tombol yang baru saja ditekan selagi menunggu. */
	void Hear(const FKey& Key);
	void StopListening(bool bKeep);
	/** Kabar terakhir di halaman tombol: apa yang tertukar, atau kenapa tombolnya ditolak. */
	FString GetNews() const { return Now() - NewsTime < 6.0 ? News : FString(); }
	bool ShowsPadKeys() const { return bPadKeys; }

	/** Bagian kanan sebuah baris yang dipakai barisan kancing penggeser. */
	static constexpr double PipPart = 0.42;

	/** Letak tiap pilihan di layar dalam piksel, diisi oleh ARdtHUD. */
	TArray<FBox2D> Boxes, TabBoxes;

private:
	int32 Tab = 0;
	bool bPadKeys = false;
	TArray<EAct> Wanted;
	TMap<FString, FString> Before;
	FString News;
	double ListenTime = 0.0, NewsTime = -100.0;
	/** Damar dan Kirana bertukar stik, atau bertukar sisi keyboard kalau tidak ada stik. */
	void Trade();
	void Listen(const TArray<EAct>& Acts);
	void Tell(const FString& Text);
	struct FLayer
	{
		EMenu Page;
		int32 Choice = 0;
		int32 Tab = 0;
	};
	ARdtGameMode& Game;
	TArray<FLayer> Stack;
	double OpenTime = 0.0, MoveTime = 0.0;
	double Now() const;
	void Sound(const TCHAR* Name, float Volume, float Pitch = 1.0f) const;
};
