#pragma once

#include "CoreMinimal.h"
#include "RdtBind.h"
#include "Fonts/SlateFontInfo.h"
#include "GameFramework/HUD.h"
#include "RdtHUD.generated.h"

class UFont;
class UTexture2D;
struct FRdtLine;

/**
 * Tampilan layar dari kain perca Nenek. Tiap pemain punya HUD sendiri di separuh layarnya.
 *
 * Semua ukuran memakai piksel pada layar setinggi 1080. Gambarnya dari Tools/buat_ui.py, hurufnya dari Tools/buat_huruf.py.
 */
UCLASS()
class RUMAHDITANGAN_API ARdtHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void BeginPlay() override;
	virtual void DrawHUD() override;
	void DrawAll();

private:
	/** Satu kata di kotak dialog. */
	struct FWord
	{
		FString Text;
		/** Letak huruf pertamanya di kalimat utuh. */
		int32 First = 0;
		float X = 0.0f, Width = 0.0f;
		int32 Row = 0;
		/** Ditulis besar semua: diucapkan sambil berteriak. */
		bool bLoud = false;
	};

	UPROPERTY()
	TObjectPtr<UFont> Letters;
	UPROPERTY()
	TMap<FName, TObjectPtr<UTexture2D>> Pictures;

	/** Piksel layar per piksel rancangan, dan lebar layar pemain dalam piksel rancangan. */
	float Unit = 1.0f;
	float Wide = 960.0f;
	/** Tinggi layar dalam satuan yang sama, paling sedikit 1080. */
	float Tall = 1080.0f;
	/** Satu gambar memenuhi seluruh layar, bukan setengahnya. */
	bool bWhole = false;
	double Now = 0.0;

	// Dipakai bersama oleh kedua layar: waktu tugas menggambarnya berpindah, kotaknya tidak muncul ulang.
	inline static int32 SeenLine = -1;
	inline static int32 SeenWho = -1;
	inline static bool bSeenDialog = false;
	inline static double BoxStart = 0.0;
	inline static double LineStart = 0.0;
	FString SeenObjective;
	double ObjectiveStart = 0.0;
	/** Petunjuk mekanik hanya tampil di awal: sesudah terlihat selama Long detik, ia memudar dan tidak kembali sampai pemainnya bertanya ke Pak Jago. */
	float Teach(const FString& Id, double Long = 9.0);
	TMap<FString, double> Taught;
	double TaughtAt = 0.0;
	int32 SeenAsks = 0;
	FString SeenHow;
	double HowStart = 0.0;
	double FinishStart = -1.0;

	FSlateFontInfo MakeFont(const TCHAR* Style, float Size) const;
	/** Measure dan Write menerjemahkan dulu. Yang berakhiran Raw memakai tulisannya apa adanya, untuk potongan kata dan huruf. */
	float Measure(const FString& Text, const TCHAR* Style, float Size) const;
	float MeasureRaw(const FString& Text, const TCHAR* Style, float Size) const;
	void WriteRaw(const FString& Text, float X, float Top, const TCHAR* Style, float Size, const FLinearColor& Color);
	void Write(const FString& Text, float X, float Top, const TCHAR* Style, float Size, const FLinearColor& Color);

	/** Potongan gambar: Source dalam piksel gambar. */
	void Picture(const TCHAR* Name, const FBox2D& Target, const FBox2D& Source, const FLinearColor& Color = FLinearColor::White);
	void Picture(const TCHAR* Name, const FBox2D& Target, const FLinearColor& Color = FLinearColor::White);

	/** Pita sepanjang apa pun: kedua ujungnya utuh, tengahnya dipotong atau ditarik. */
	void Ribbon(const TCHAR* Name, float Left, float Top, float Width, float Height, float CapLeft, float CapRight, const FLinearColor& Color = FLinearColor::White);

	/** Kain sebesar apa pun yang keempat pojoknya utuh. */
	void Quilt(const TCHAR* Name, float Left, float Top, float Width, float Height, float Scale);

	/** Tulisan flanel berjahit untuk judul. Age menghitung sejak muncul, dan hurufnya jatuh satu per satu. */
	void Felt(const FString& Text, float CenterX, float CenterY, float Size, const FLinearColor& Color, double Age, float Alpha = 1.0f);

	void Label(const FString& Text, float CenterX, float CenterY, float Size, const FLinearColor& Color, float Alpha = 1.0f);
	/** Satu gambar tombol: kancing bertulisan, atau bagian stik. */
	struct FGlyph
	{
		enum EShape : uint8 { Text, Face, Stick, Pad };
		EShape Shape = Text;
		FString Name;
		/** Face: 0 bawah, 1 kanan, 2 kiri, 3 atas. Stick: 0 kiri, 1 kanan. Pad: 0 atas, 2 bawah. */
		int32 Which = 0;
	};
	/** Benar kalau tombol di layar ini harus digambar sebagai stik. */
	bool ShowsPad() const;
	/** Gambar satu tombol sungguhan, sesudah pemain menggantinya. */
	FGlyph GetGlyph(const FKey& Key, bool bSony) const;
	/** Gambar untuk beberapa tugas sekaligus. Empat panah cukup satu kancing. */
	TArray<FGlyph> GetGlyphs(const TArray<EAct>& Acts, bool bSony) const;
	/** Nama tombol papan ketik diterjemahkan ke tombol stik kalau pemainnya sedang memegang stik. */
	TArray<FGlyph> GetGlyphs(const FString& Key, bool bPad) const;
	/** Gambar satu tanda, misalnya {IJKL}, untuk satu tokoh dengan alat yang sedang ia pegang. */
	TArray<FGlyph> GetMark(const FString& Mark, bool bDamar, bool bPad) const;
	float GlyphWidth(const TArray<FGlyph>& Row, float Height) const;
	void DrawGlyphs(const TArray<FGlyph>& Row, float Left, float CenterY, float Height, float Alpha);
	/** Kancing dengan nama tombolnya. Hasilnya lebar kancing. */
	float Button(const FString& Key, float Left, float CenterY, float Height, float Alpha = 1.0f);
	/** Panah melengkung. Sudutnya radian, Sweep positif = berlawanan jarum jam di layar. */
	void CurveArrow(const FVector2D& Center, double Radius, double From, double Sweep, double Width, const FLinearColor& Color);
	/** Bintang lima gemuk, untuk orang yang pusing. */
	void Star(const FVector2D& Center, double Radius, double Turn, const FLinearColor& Color);
	/** Garis lurus setebal Thick dalam piksel rancangan. */
	void Line(const FVector2D& From, const FVector2D& To, double Thick, const FLinearColor& Color);
	/** Jarum yang menjahit garis dari From ke To. Age menghitung sejak mulai dijahit. Hanya ini penanda pilihan di semua halaman menu. */
	void Thread(double From, double To, double Y, double Age, const FLinearColor& Color, float Alpha = 1.0f);
	/** Lembar polos tempat pengaturan dan ganti tombol. */
	void Sheet(const FBox2D& Area, double Age);
	/** Barisan pilihan di atas lembar. bLive berarti barisan inilah yang sedang diatur. */
	void DrawRows(class FRdtMenu& Menu, const TArray<struct FRdtMenuItem>& Items, float From, float To, float Top, float Row, float Size, bool bLive, bool bSony);
	void DrawSettings(class FRdtMenu& Menu);
	/** Siapa memegang apa, sebelum permainan baru dimulai. */
	void DrawReady(class FRdtMenu& Menu);
	void DrawBinds(class FRdtMenu& Menu, bool bKirana);
	/** Separuh layar yang tidak dipakai menu jeda: sedang di mana, mau ke mana, dan tugas berdua. */
	void DrawPlace();
	/** Paragraf rata kiri. Hasilnya Y sesudah baris terakhir. */
	float Flow(const FString& Text, float X, float Y, float Width, const TCHAR* Style, float Size, const FLinearColor& Color);
	/** Petunjuk tombol rata kiri. Yang terakhir selalu Kembali, dan bisa diklik. */
	FBox2D Hints(const TArray<TPair<FString, FString>>& Keys, float Left, float CenterY, float Alpha = 1.0f);
	/** Letak layar pemain ini di jendela, dalam piksel. Tetikus dihitung dari pojok jendela. */
	FVector2D GetCorner() const;

	TArray<FWord> Wrap(const FString& Text, float Width, int32& Rows) const;
	void DrawWord(const FWord& Word, float X, float Top, double Spoken);
	/**
	 * Selama hidup, gambarnya memakai seluruh jendela, bukan separuhnya. Dipakai untuk yang dibaca berdua, seperti percakapan.
	 * Hanya layar Kirana yang boleh memakainya, karena layarnya digambar terakhir dan menimpa layar Damar.
	 * Ukurannya dihitung dari jendela, jadi tetap benar walau kedua layar tidak sama lebar.
	 */
	struct FSpan
	{
		ARdtHUD& Hud;
		float OldUnit, OldWide, OldTall;
		explicit FSpan(ARdtHUD& InHud);
		~FSpan();
	};
	/** Benar kalau layar inilah yang bertugas menggambar yang dibaca berdua. Selalu tepat satu layar. */
	bool DrawsShared() const;
	/** Kotak percakapan dan cerita Nenek: satu untuk seluruh jendela, juga selama adegan yang layarnya terbelah. */
	void DrawTalk();
	/** Lebar seluruh jendela dalam piksel. */
	float ScreenWide = 0.0f;
	void DrawDialog();
	void DrawObjective(const FString& Text);
	/** Baris kedua tugas: tombol yang berguna sekarang, per layar. */
	void DrawHow(const TPair<FString, FString>& How);
	float GetTextScale() const;
	void DrawPrompt(const FString& Key, const FString& Text);
	void DrawControls(bool bKirana);
	/** Kartu tutorial: tombolnya, namanya, gunanya, dan benang yang memanjang selagi dicoba. Hasilnya false kalau tidak ada kartu. */
	bool DrawLesson(const class FRdtStory& Story, bool bDamar);
	/** Sebaris kancing dengan kegunaannya, di tengah layar. */
	void DrawKeys(const TArray<TPair<FString, FString>>& Hints, float CenterY, float Knob, float Alpha);
	void DrawEnding();
	/** Kartu tujuan: muncul sekali saat babnya mulai. */
	void DrawGoal(double Age);
	/** Daftar Nenek di secarik kertas. Yang baru beres dicentang selagi dilihat. */
	float ListWidth(float Size = 29.0f) const;
	void DrawList(float CenterX, float Top, int32 Ticked, double Age, float Alpha);
	/** Jalan dari halaman Nenek sampai pohon oranye: satu kancing tiap bab, yang sudah lewat terjahit. */
	void DrawRoute(float CenterY, int32 Here, float Alpha);
	/** Tulisan krem berbayang yang terbaca di atas gambar apa pun. */
	void Shade(const FString& Text, float X, float CenterY, const TCHAR* Style, float Size, const FLinearColor& Color);
	/** Menu awal di kiri layar, atau menu jeda di atas permainan yang diam. */
	void DrawMenu(class FRdtMenu& Menu, bool bTitle);
	/** Potret kecil dengan alat yang dipegang tiap pemain, di menu awal. */
	void DrawPlayers(float Right, float Top, float Alpha);
	/** Merek stik untuk gambar tombol di kartu itu. */
	bool IsSony(bool bDamar) const;
	/** Pita hitam, cerita Nenek, dan kartu nama selama adegan. */
	void DrawScene(const class FRdtScene& Scene);
	/** Detik dunia saat permainan pertama kali digambar, untuk nama pemain di awal. */
	double PlayStart = -1.0;
	/** Album Nenek: judul, halaman bab yang sedang dibuka, dan barisan kancing bab. */
	void DrawAlbum();
	/** Empat kancing hati dan jumlah manik, atau seberapa luluh Oyen. */
	void DrawHearts(const class UHouseStateSubsystem& House, bool bDamar);
	/** Bekas cakar di tepi layar tiap kali kena, dan gembok yang sedang diputar. */
	void DrawPeril(const UHouseStateSubsystem& House, bool bDamar);
	/** Kirana mungil hampir tidak terlihat dari Luar, jadi letaknya ditandai di layar Damar. */
	void DrawFinder(const UHouseStateSubsystem& House);
	/** Bagian Sup dan Balon: irisan, api, dan adukan. */
	void DrawSoup(const UHouseStateSubsystem& House, bool bDamar);
	/** Gua Mata Air Kakek: denah rel, kencangnya akar, putaran roda, dan balok di sumur. */
	void DrawSpring(const UHouseStateSubsystem& House, bool bDamar);
	/** Titipan Tetangga: kapan barangnya dilepas, dan imbang serta tegangnya layangan. */
	void DrawTitip(const UHouseStateSubsystem& House, bool bDamar);
	void DrawMeter(double CenterX, double Y, double Width, double Value, double GoodFrom, double GoodTo, const FLinearColor& Color);
	/** Panah kuning ke tujuan berikutnya: melayang di atasnya, atau di tepi layar kalau tempatnya tidak kelihatan. */
	void DrawGuide(const FVector& Goal);
	/** Lama kancing petunjuk di bawah layar sudah tampil, supaya bisa memudar. */
	double IdleStart = 0.0;
	double KeysStart = -1.0;
	int32 KeysKind = -1;
	/** Kain yang menutup layar pemain yang celaka, dan hati yang diisinya dengan memencet tombol. */
	void DrawOut(const class ARdtCharacter& Person, const class ARdtCharacter& Other);
	void DrawPhoto(class FRdtPhoto& Photo);
	/** Jemput dan adu kompak: tugas, hati, dan tombol tiap pemain. */
	void DrawPhotoGame(const class FRdtPhoto& Photo);
	void PhotoName(int32 Who, const FString& Does, float X, float CenterY, const FLinearColor& Color);
	/** Tulisan tebal berbayang, rata tengah. */
	void Center(const FString& Text, float X, float CenterY, float Size, const FLinearColor& Color);
	/** Tombol milik satu pemain, di tengah X. Layar foto dilihat berdua, jadi alatnya bisa berbeda. */
	void PhotoKeys(int32 Who, std::initializer_list<const TCHAR*> Marks, float X, float Y, float Knob, float Alpha = 1.0f);
	/** Ajakan foto di separuh layar tiap pemain. */
	void DrawInvite(bool bDamar);
	/** Cincin pipih dalam piksel rancangan. */
	void Ring(const FVector2D& Center, double Inner, double Outer, const FLinearColor& Color, int32 Sides = 48);
	/** Bidikan ketapel di layar Damar, bingkai kaca pembesar di layar Kirana. */
	void DrawAim(const class UHouseStateSubsystem& House);
	void DrawScope(const class UHouseStateSubsystem& House);
	void DrawPeer(const class UHouseStateSubsystem& House);
	/** Bingkai kaca pembesar atau bukaan keran Kirana di Tempuran. */
	void DrawLamp(const class UHouseStateSubsystem& House);
	/** Kertas foto polos. */
	/** Bayangan lembut dari kiri, atau dari bawah. */
	void Shadow(const FBox2D& Area, const FLinearColor& Color, float Strength, bool bBottom);
	void Paper(const FBox2D& Area, const FLinearColor& Color);
	float GetHouseLean() const;
	float Fade(double Start, double Length) const;
};
