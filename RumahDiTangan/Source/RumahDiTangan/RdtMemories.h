#pragma once

#include "CoreMinimal.h"

/** Mainan di kebun yang sedang dinaiki Damar. */
enum class EToy : uint8
{
	None,
	Swing,
	Well,
	Bike
};

/** Empat kenangan masa kecil di Bab 1. Tiap kenangan butuh Damar di kebun dan Kirana di ruang raksasa. */
enum class EMemory : uint8
{
	Swing,
	Well,
	Bike,
	Hens,
	Count
};

/** Letak benda di ruang raksasa, dalam cm rumah dari tengah lantai. Samakan dengan Tools/denah.py. */
namespace RdtGiant
{
	/** Satu cm rumah menjadi sekian cm bagi Kirana mungil. */
	inline constexpr double Scale = 10.0;

	struct FSpan
	{
		double X0, X1, Y0, Y1, Top;
		bool Holds(const FVector& Feet, double Margin = 0.0) const
		{
			return Feet.X > X0 - Margin && Feet.X < X1 + Margin && Feet.Y > Y0 - Margin && Feet.Y < Y1 + Margin && FMath::Abs(Feet.Z - Top) < 5.0;
		}
	};
	inline constexpr FSpan TowerA{-186.0, -150.0, -195.0, -155.0, 52.0};
	inline constexpr FSpan TowerB{-435.0, -399.0, -195.0, -155.0, 52.0};
	inline constexpr FSpan Dam{236.0, 248.0, -198.0, 250.0, 72.0};
	/** Lantai yang tertutup menara ayunan dan tangganya, dan lubang di tengah ruangan. Cakar Oyen tidak boleh mendarat di sini, karena Kirana tidak bisa mengejarnya. */
	inline constexpr FSpan Blocked[] = {{-112.0, 212.0, -260.0, 260.0, 0.0}, {-198.0, -138.0, -206.0, -56.0, 0.0}, {-447.0, -387.0, -206.0, -145.0, 0.0}};
	inline constexpr FSpan Station{-204.0, -160.0, 42.0, 68.0, 8.0};
	inline constexpr FSpan Shelf{-598.0, -518.0, -215.0, -156.0, 158.0};
	inline constexpr FSpan Table{400.0, 530.0, 140.0, 240.0, 80.0};

	/** Gambang: kiri, lebar satu bilah, dan rentang Y. */
	inline constexpr double BarX = -381.0, BarWide = 17.0, BarY0 = 147.0, BarY1 = 183.0, BarTop = 6.0;
	inline constexpr int32 Bars = 6;

	/** Tempat Kirana terbangun setelah kecil hati. */
	extern const FVector Start;
	extern const FVector Drain;
	extern const FVector Bank;
	extern const FVector Booth;
	extern const FVector Cushion;
	/** Letak tiap kancing hati. */
	extern const FVector Hearts[int32(EMemory::Count)];
	/** Jendela di dinding belakang, tempat cakar Oyen masuk. */
	inline constexpr double WindowX[] = {-430.0, -150.0, 150.0, 430.0};
	inline constexpr double WindowY = -250.0, WindowZ = 175.0;

	/** Bilah yang diinjak, atau -1. */
	int32 BarUnder(const FVector& Feet);
}

/** Letak mainan di kebun, dalam cm dunia Luar. Samakan dengan Tools/denah.py. */
namespace RdtGarden
{
	extern const FVector Gate;
	extern const FVector Swing;
	extern const FVector Well;
	extern const FVector Bike;
	/** Ujung bawah tangga kandang dan ambang pintunya. */
	extern const FVector RampFoot;
	extern const FVector CoopDoor;
	extern const FVector Coop;
	extern const FVector Camera;
	/** Kardus sungguhan untuk Oyen. */
	extern const FVector Box;

	bool IsInside(const FVector& Point);
	/** Mendorong titik keluar dari sumur, kandang, ayunan, dan bedeng. */
	FVector2D KeepClear(FVector2D Point, double Radius);
	/** Titik yang dituju berikutnya supaya sampai ke To tanpa menabrak bedeng. */
	FVector2D Around(const FVector2D& From, const FVector2D& To, double Radius);
}

/** Ayunan di kebun. Rumah duduk di papannya, jadi sudutnya sama dengan miring rumah dan sudut piring gantung di ruang raksasa. */
struct FSwingSim
{
	static constexpr double MaxAngle = 21.0;
	/** Di sudut ini tepi piring sudah sampai di menara. */
	static constexpr double ReachAngle = 17.0;

	/** Derajat. Positif berarti sisi X+ rumah turun, dan piring mendekati menara A. */
	double Angle = 0.0;
	double Speed = 0.0;
	bool bHeld = false;

	/** Push = -1..1: dorongan Damar, 1 ke arah Y+. bHold = Damar menahan talinya, jadi ayunannya diam di tempat. */
	void Advance(double Push, bool bHold, double Dt);
	/** Rumahnya sudah diangkat: ayunannya ditenangkan sampai tegak lagi. */
	void Rest(double Dt);
	static FVector PlateAt(double Angle);

private:
	double Leftover = 0.0;
};

/** Sumur: engkol menaikkan timba, timba mengisi dapur di balik bendungan, dan air mengangkat perahu kertas. */
struct FWellSim
{
	static constexpr double Full = 71.5;
	static constexpr double TurnsPerBucket = 2.4;
	static constexpr double BucketRise = 15.0;

	double Spin = 0.0;
	double Turns = 0.0;
	double Level = 0.0;
	/** 0 = perahu di dekat bendungan, 1 = merapat ke meja. */
	double Sail = 0.0;
	int32 Buckets = 0;
	bool bPlugged = false;
	/** Setelah kenangannya selesai, air dikeluarkan cepat supaya Kirana bisa pulang. */
	bool bDone = false;

	void Advance(bool bTurn, double Dt);
	/** 0..1: timba dari dasar sampai ke bibir sumur. */
	double GetLift() const { return FMath::Frac(Turns / TurnsPerBucket); }
	/** Permukaan air di bawah perahu. */
	FVector GetBoat() const;
	bool IsPouring() const { return Incoming > 0.01; }

private:
	double Incoming = 0.0;
};

/** Sepeda onthel sebagai dinamo: kayuhannya menjalankan mobil mainan di rel. */
struct FRailSim
{
	static constexpr double GateAt = 296.0;

	double Along = 0.0;
	double Speed = 0.0;
	/** 0..1: tenaga kayuhan terakhir. */
	double Power = 0.0;
	/** 0 = palang menutup rel, 1 = terbuka. Terbuka selama bel ditahan. */
	double GateOpen = 0.0;
	bool bBlocked = false;

	/** bEmpty: Kirana tidak di mobilnya. Mobil kosong meluncur pulang cepat, supaya yang jatuh tidak menunggu setengah menit. */
	void Advance(double Pedal, bool bBell, double Dt, bool bEmpty = false);
	static double GetLength();
	/** Letak dan arah di sepanjang rel. */
	static FTransform At(double Along);

private:
	double Leftover = 0.0;
};

/** Gambang: satu bilah menyala, dan menginjaknya menyambung lagu. */
struct FMusicSim
{
	static constexpr double LongestSong = 6.6;

	double Left = 0.0;
	int32 Next = 2;
	int32 Streak = 0;

	/** Benar kalau bilahnya yang menyala. */
	bool Step(int32 Bar);
	void Advance(double Dt);
	bool IsPlaying() const { return Left > 0.0; }

private:
	uint32 Seed = 7;
};

/** Tiga ayam yang mengikuti Damar selama ada lagu. */
struct FHerdSim
{
	struct FHen
	{
		FVector2D Pos;
		double Yaw = 0.0;
		double Pace = 0.0;
		/** Kurang dari nol = di kebun, 0..1 = menaiki tangga kandang, 1 = sudah masuk. */
		double Climb = -1.0;
		FVector2D Goal;
		double Wait = 0.0;
	};
	static constexpr int32 Count = 3;
	/** Ayam yang dulu dikalungi kancing hati. */
	static constexpr int32 Collared = 1;
	FHen Hens[Count];

	FHerdSim();
	void Advance(const FVector2D& Leader, bool bMusic, double Dt);
	int32 CountInside() const;

private:
	FRandomStream Random{11};
};

/** Suasana hati Oyen saat menjadi bos. */
enum class EOyen : uint8
{
	/** Duduk mengamati dari balik pagar. */
	Waiting,
	/** Babak kejar: lari di belakang Damar, menyabet, lalu cakarnya tersangkut di jendela dan ia terseret. */
	Chasing,
	Swiping,
	Hooked,
	/** Babak nemplok: cakar masuk lewat jendela, mengincar, menghantam, lalu tersangkut. */
	Aiming,
	Slamming,
	Stuck,
	Ticklish,
	/** Babak terkam: mengendap, bersiap, menerkam, lalu melongok ke jendela. */
	Stalking,
	Crouching,
	Pouncing,
	Peeking,
	Tangled,
	/** Babak pulang: merajuk, dan mengikuti lagu ke kardusnya. */
	Sulking,
	Following,
	Asleep
};

enum class EOyenEvent : uint8
{
	Slam,
	/** Hantaman pancingan: cakarnya langsung terangkat lagi. */
	Swat,
	/** Damar guling karena tidak menahan guncangan Oyen. */
	Topple,
	HitKirana,
	Tickled,
	Petted,
	Leap,
	HitDamar,
	/** Mendarat sesudah menerkam, dan tanahnya ikut berguncang. */
	Land,
	Bonk,
	/** Sabetannya menghantam tanah, dan kalau meleset cakarnya masuk ke jendela. */
	Slash,
	Hook,
	/** Kirana mencubit cakar yang tersangkut. */
	Pinched,
	/** Cakarnya lepas sebelum dicubit. */
	Freed,
	/** Berbelok terlalu tajam: ia tergelincir. */
	Skid,
	/** Barang dari rak jatuh ke lantai ruang raksasa. */
	Crash,
	/** Kena tiga kali: rumahnya sempat direbut, dan babaknya mundur satu langkah. */
	Downed,
	PhaseCling,
	PhaseHunt,
	PhaseHome,
	Sleep
};

struct FOyenInput
{
	FVector2D Damar = FVector2D::ZeroVector;
	/** Kaki Kirana dalam cm rumah. */
	FVector Kirana = FVector::ZeroVector;
	/** Kirana memakai benda di dekatnya, dan Damar mengelus. */
	bool bPoke = false;
	bool bPet = false;
	bool bMusic = false;
	/** Miring rumah dalam derajat, menggelindingkan bola benang. */
	FVector2D Tilt = FVector2D::ZeroVector;
	/** Damar menahan badannya: -1 ke kiri, 1 ke kanan. bUp salah selagi ia pusing. */
	double Steer = 0.0;
	bool bUp = true;
	/** Sentakan samping badan Damar yang berbelok mendadak, cm per detik kuadrat. Bola benang ikut terlempar. */
	double Sway = 0.0;
};

/**
 * Oyen si penagih kardus. Ia tidak dikalahkan, tetapi ditenangkan.
 * Di tiap babak kedua pemain bekerja pada saat yang sama, dan kerja yang satu menentukan nasib yang lain:
 * lari Damar menahan cakar yang dicubit Kirana, gelitik Kirana memberi waktu Damar mengelus, dan terkaman yang dihindari Damar menjatuhkan barang di dekat Kirana.
 */
struct FOyenSim
{
	/** Urutan babaknya. */
	static constexpr int32 Run = 0;
	static constexpr int32 Cling = 1;
	static constexpr int32 Hunt = 2;
	static constexpr int32 Home = 3;
	static constexpr int32 HitsPerPhase = 3;
	/** Elusan yang dibutuhkan selama ia kegelian. */
	static constexpr int32 StrokesNeeded = 3;
	/** Lari Damar yang ketakutan, cm per detik. */
	static constexpr double Flee = 455.0;
	/** Sekian kali kena, rumahnya direbut. */
	static constexpr int32 MaxHurt = 3;
	/** Seukuran kucing biasa sampai seukuran truk. */
	static constexpr double Biggest = 3.4;
	static constexpr double PokeReach = 28.0;
	/** Jalur bola benang di lantai. */
	static constexpr double BallY = -25.0, BallMin = -470.0, BallMax = -128.0;

	EOyen Mood = EOyen::Waiting;
	int32 Phase = 0;
	int32 Hits = 0;
	double Time = 0.0;
	FVector2D Pos = FVector2D(1355.0, 640.0);
	double Yaw = 90.0;
	double Pace = 0.0;
	/** Tujuan cakar di lantai dan tingginya, dalam cm rumah. */
	FVector Paw = FVector(-300.0, -60.0, 120.0);
	int32 Window = 1;
	/** Bola benang: letak X dan kecepatannya. Kick berjalan dari 0 sampai 1 saat bola terbang ke jendela. */
	double Ball = -300.0;
	double BallSpeed = 0.0;
	double Kick = -1.0;
	FVector2D LeapFrom = FVector2D::ZeroVector, LeapTo = FVector2D::ZeroVector;
	/**
	 * Besar badannya. Kecil hati membuat Kirana mengecil, jadi marah besar membuat Oyen membesar sungguhan.
	 * Tiap kali ditenangkan ia menyusut sedikit, dan saat marahnya habis ia kembali jadi kucing kecil.
	 */
	double Size = 1.0;
	/** Sisa raungannya dalam detik. Selama meraung ia berdiri di tempat. */
	double Roar = 0.0;
	double GetWantedSize() const;
	/** Jarak badannya dari Damar selagi berdiri mengguncang rumahnya, dan selagi keempat kakinya di tanah. */
	double GetStand() const { return 62.0 + 46.0 * Size; }
	double GetNose() const { return 48.0 + 76.0 * Size; }
	double GetPetReach() const { return GetNose() + 45.0; }
	/** Sejauh ini dari tengah badannya, Damar kena terkam. */
	double GetHitReach() const { return 62.0 + 18.0 * (Size - 1.0); }
	double GetGirth() const { return FMath::Min(34.0 * Size, 60.0); }
	/** Sedang besar dan marah. */
	bool IsScary() const { return Size > 1.25 && Mood != EOyen::Ticklish && Mood != EOyen::Tangled && Mood < EOyen::Sulking; }
	/** Sudah bangun dan meninggalkan tempat tidurnya di balik gerbang. */
	bool bRoused = false;
	/**
	 * Babak pertama Oyen berdiri di depan Damar dan mengguncang rumah di kepalanya. Selama Kirana menghindari cakar, Damar menjaga badannya tetap tegak.
	 * Lean -1 sampai 1 = seberapa oleng, seperti bandul terbalik: makin oleng makin berat ditahan. Shove = dorongan cakar Oyen sekarang.
	 */
	double Lean = 0.0, LeanSpeed = 0.0, Shove = 0.0;
	double ShoveLeft = 0.0, ClingTime = 0.0;
	static constexpr double SteerPush = 3.4;
	bool IsClinging() const { return ClingTime > 0.35; }
	/** Damar bisa mengelus sekarang: jedanya sudah lewat. */
	bool IsPetReady() const { return PetWait <= 0.0; }
	/** Dikejar di halaman, sebelum pintu kebun terbuka. Di sini cakarnya belum bisa masuk ke jendela. */
	bool bYard = false;
	/** Sisa jeda sebelum sabetan berikutnya, dan sisa pusingnya sesudah kena lemparan bantal. */
	double Rest = 0.0, Daze = 0.0;
	/** Sisa detik sebelum cakar yang tersangkut lepas. Cepat habis kalau Damar berhenti lari. */
	double Grip = 0.0;
	/** Jalur sapuan cakar di lantai ruang raksasa. */
	double RakeFrom = 0.0, RakeTo = 0.0;
	/** Sisa tawanya dalam detik, dan berapa kali ia sudah dielus selama kegelian. */
	double Giggle = 0.0;
	int32 Strokes = 0;
	/** Barang yang jatuh dari rak: tempatnya, dan sisa detik sebelum sampai di lantai. Kurang dari nol berarti sudah tergeletak. */
	struct FDrop
	{
		FVector2D Spot = FVector2D::ZeroVector;
		double Left = -100.0;
	};
	static constexpr double DropFall = 1.0;
	FDrop Drops[4];
	/** Berapa kali Damar (0) dan Kirana (1) kena. Pulih satu per satu kalau lama tidak kena. */
	int32 Hurt[2] = {0, 0};
	double Heal[2] = {0.0, 0.0};
	/** Berapa kali rumahnya sudah direbut. Oyen mulai dengan galak, dan mengendur sedikit tiap kali pemainnya kalah. */
	int32 Losses = 0;
	double GetFierce() const { return FMath::Max(0.25, 1.0 - 0.25 * Losses); }
	/** Cakarnya sedang ada di dalam rumah. Dipakai kedua layar, supaya yang masuk di luar sama dengan yang masuk di dalam. */
	bool IsReaching() const { return Roar <= 0.0 && (Mood == EOyen::Hooked || (Mood >= EOyen::Aiming && Mood <= EOyen::Ticklish)); }
	/** Letak dan arah cakarnya di ruang rumah, dalam cm rumah. */
	FTransform GetPawPose(double Clock) const;
	/** Selama sabetan atau sapuan berjalan, cakarnya terlihat di dalam. */
	bool IsRaking() const { return (Mood == EOyen::Swiping && !bYard && Time > SwipeLock) || Mood == EOyen::Hooked; }
	static constexpr double SwipeLock = 0.15, RakeTime = 0.5;
	double GetSwipeTell() const { return bYard ? 0.85 : 0.76 - (0.03 + 0.04 * GetFierce()) * Hits; }
	/** Terkaman susulan ancang-ancangnya lebih singkat. */
	bool bChained = false;
	double GetLock() const { return bChained ? 0.5 : 0.78 - 0.08 * GetFierce(); }
	/** Lama cakarnya mengincar sebelum menghantam. */
	double GetAim() const { return 2.45 - 0.25 * Hits - 0.3 * GetFierce(); }
	/** Sasaran di tanah sudah terkunci: di situ jangan berdiri. */
	bool IsLocked() const { return Mood == EOyen::Pouncing || (Mood == EOyen::Swiping && Time > SwipeLock) || (Mood == EOyen::Crouching && Time > GetLock()); }
	bool ShowsMark() const { return Mood == EOyen::Crouching || Mood == EOyen::Pouncing || Mood == EOyen::Swiping; }
	/** Sedang memburu Damar: ia harus lari. */
	bool IsHunting() const { return Mood == EOyen::Chasing || Mood == EOyen::Swiping || Mood == EOyen::Hooked || Mood == EOyen::Stalking || Mood == EOyen::Crouching || Mood == EOyen::Pouncing; }
	TArray<EOyenEvent> Events;

	void Begin();
	/** Mulai mengejar di halaman. */
	void Prowl();
	/** Damar sudah aman di balik pintu kebun. */
	void Calm();
	void Advance(const FOyenInput& Input, double Dt);
	bool IsWatching() const { return Mood == EOyen::Waiting; }
	bool CanPoke(const FVector& Feet) const;
	bool CanKick(const FVector& Feet) const;
	bool CanPet(const FVector2D& Damar) const;
	/** Bola sudah segaris dengan jendela tempat mata Oyen. */
	bool IsBallAimed() const;
	FVector GetBall() const;
	/** Letak tengah jendela yang sedang dipakai Oyen. */
	FVector GetWindow() const { return FVector(RdtGiant::WindowX[Window], RdtGiant::WindowY, RdtGiant::WindowZ); }

private:
	/** Berapa kali lagi ia memancing sebelum benar-benar tersangkut atau mengintip. */
	int32 Swats = 0;
	void Plan();
	void Turn(EOyen Next);
	void Walk(const FVector2D& Goal, double Speed, double Dt);
	/** Menjaga jarak dari Damar sambil terus menghadapnya: mendekat dengan berjalan, menjauh dengan mundur. */
	void KeepOff(const FVector2D& Damar, double Gap, double Speed, double Dt);
	void Score();
	void Balance(const FOyenInput& Input, double Far, double Dt);
	/** Berlari dengan badan besar: cepat di jalan lurus, melebar di tikungan. */
	void Gallop(const FVector2D& Goal, double Speed, double Dt);
	void Chase(const FOyenInput& Input, double Far, double Dt);
	void AimRake(const FVector& Feet);
	void Tumble(const FOyenInput& Input, double Dt);
	/** Benar kalau rumahnya sampai direbut dan babaknya mundur. */
	bool Hit(int32 Who, EOyenEvent Event);
	FVector2D Clear(const FVector2D& Spot) const { return bYard ? FVector2D(Spot.X, FMath::Min(Spot.Y, 640.0)) : RdtGarden::KeepClear(Spot, GetGirth()); }
	EOyen GetFirst() const { return Phase == Run ? EOyen::Chasing : Phase == Cling ? EOyen::Aiming : EOyen::Stalking; }
	int32 Shoves = 0;
	/** Kecepatan Damar dan Kirana, dihitung dari perpindahannya. */
	FVector2D Flow = FVector2D::ZeroVector, LastDamar = FVector2D::ZeroVector;
	FVector LastKirana = FVector::ZeroVector;
	double KiranaSpeed = 0.0, Touch = 0.0, PokeWait = 0.0, PetWait = 0.0;
	bool bSeen = false, bRaked = false, bSkids = false;
	int32 Rakes = 0;
};

/**
 * Dikejar di halaman, sebelum pintu kebun terbuka. Damar tidak bisa berhenti lari, jadi kuncinya harus dicari Kirana.
 * Panci yang dilempar Kirana dari jendela dapur membuat Oyen pusing sebentar, dan itu waktu Damar memungut kunci dan membuka gembok.
 */
struct FEscapeSim
{
	enum class EKey : uint8 { Lost, Found, Air, Ground, Held };
	static constexpr double KeyFlies = 0.8, PotFlies = 0.42, PotRest = 3.4, DazeLong = 2.3, WorkLong = 1.7;
	/** Tempat Kirana melempar: di depan jendela dapur, cm rumah. */
	static constexpr double WindowX = 430.0, WindowY = -172.0;

	bool bOn = false;
	EKey Key = EKey::Lost;
	double KeyAge = 0.0;
	FVector KeyFrom = FVector::ZeroVector, KeySpot = FVector::ZeroVector;
	/** Sisa jeda sebelum panci berikutnya, dan umur panci yang sedang melayang. Kurang dari nol = tidak ada. */
	double PotWait = 0.0, PotAge = -1.0;
	FVector PotFrom = FVector::ZeroVector;
	int32 Pots = 0;
	/** Gembok yang sedang diputar, 0 sampai 1. */
	bool bTurning = false;
	double Work = 0.0;

	bool IsAtWindow(const FVector& Feet) const { return bOn && FVector2D::Distance(FVector2D(Feet), FVector2D(WindowX, WindowY)) < 85.0; }
	bool CanThrowKey(const FVector& Feet) const { return Key == EKey::Found && IsAtWindow(Feet); }
	bool CanThrowPot(const FVector& Feet) const { return Key != EKey::Found && PotWait <= 0.0 && IsAtWindow(Feet); }
	void ThrowKey(const FVector& From, const FVector& To);
	void ThrowPot(const FVector& From);
	FVector GetKey() const;
	/** Benar tepat saat gemboknya terbuka. bNear = Damar masih di depan pintu dan masih berdiri. */
	bool Advance(const FVector& Damar, bool bNear, FOyenSim& Oyen, double Dt);
};

/** Semua keadaan Bab 1 bagian 3 dan 4 yang dibaca kedua dunia. */
struct FRdtMemories
{
	/** Mainan yang sedang dipakai Damar. */
	EToy Toy = EToy::None;
	/** Mainan tempat rumahnya duduk. Kosong berarti rumahnya di kepala Damar atau sedang dipindahkan. */
	EToy Seat = EToy::None;
	/** Detik sejak kancing dari leher ayam dilempar ke cerobong. Kurang dari nol = belum. */
	double Toss = -1.0;
	/** Lama melayang ke cerobong, lalu lama jatuh di dalam. */
	static constexpr double TossFly = 0.75, TossFall = 0.55;
	bool CanTakeCollar() const { return !Has(EMemory::Hens) && Toss < 0.0 && Herd.CountInside() == FHerdSim::Count; }
	bool HasLanded() const { return Toss > TossFly + TossFall; }

	/** Masukan kedua pemain untuk mainan, dibaca lalu dikosongkan oleh kebun tiap langkah. */
	double Push = 0.0, Pedal = 0.0, Steer = 0.0;
	bool bBrace = false, bTurn = false, bBell = false, bPoke = false, bPet = false;

	FSwingSim Swing;
	FWellSim Well;
	FRailSim Rail;
	FMusicSim Music;
	FHerdSim Herd;
	FOyenSim Oyen;
	FEscapeSim Escape;
	/** Satu bit untuk tiap kancing hati yang sudah ditemukan. */
	uint8 Found = 0;
	/** Manik kenangan yang tersembunyi. */
	uint32 Beads = 0;
	bool Has(EMemory Which) const { return (Found & (1 << int32(Which))) != 0; }
	int32 CountFound() const { return FMath::CountBits(Found); }
	static constexpr uint8 AllFound = (1 << int32(EMemory::Count)) - 1;
};
