#pragma once

#include "CoreMinimal.h"

struct FRdtInput;
class UHouseStateSubsystem;

/** Satu kartu tutorial: tombolnya, namanya, dan gunanya dalam kalimat biasa. */
struct FRdtLesson
{
	const TCHAR* Id;
	bool bDamar;
	const TCHAR* Key;
	const TCHAR* Title;
	const TCHAR* Why;
	/** Saat yang pas untuk mengajarkannya: pemainnya sebentar lagi memang butuh tombol ini. */
	bool (*When)(const UHouseStateSubsystem& House);
	/** Tambahan kemajuan pada gambar ini. Kartunya selesai saat jumlahnya 1. */
	double (*Did)(const FRdtInput& Input, const UHouseStateSubsystem& House, double Dt);
	/** Detik sebelum kartunya pamit sendiri, supaya pemain yang sudah bisa tidak terus ditunggui. */
	double Long = 45.0;
};

/**
 * Tutorial yang menempel pada permainannya. Tiap pemain melihat paling banyak satu kartu, hanya saat tombolnya dibutuhkan,
 * dan kartunya selesai karena dicoba, bukan karena dibaca. Tidak ada kartu yang membocorkan jawaban teka-teki.
 */
class FRdtLessons
{
public:
	static TConstArrayView<FRdtLesson> All();

	/** Dipanggil tiap gambar dengan masukan satu pemain, setelah masukannya dipakai. Kartu yang tidak kelihatan tidak menua. */
	void Feed(bool bDamar, const FRdtInput& Input, const UHouseStateSubsystem& House, double Dt, bool bSeen = true);
	/** Kartu yang sedang tampil untuk pemain ini, atau kosong. */
	const FRdtLesson* Get(bool bDamar) const;
	/** 0 sampai 1, lalu detik sejak selesai atau -1 kalau belum. */
	double GetProgress(bool bDamar) const { return Desks[bDamar ? 0 : 1].Progress; }
	double GetDoneAge(bool bDamar) const { return Desks[bDamar ? 0 : 1].DoneAge; }
	double GetAge(bool bDamar) const { return Desks[bDamar ? 0 : 1].Age; }
	bool Knows(const TCHAR* Id, bool bDamar) const;
	/** Mulai dari tengah cerita: yang diajarkan di awal dianggap sudah bisa. */
	void SkipBasics();

private:
	struct FDesk
	{
		int32 Now = INDEX_NONE;
		double Progress = 0.0, Age = 0.0, DoneAge = -1.0, Rest = 0.0;
	};
	FDesk Desks[2];
	TSet<int32> Known;
	void Learn(int32 Index);
	/** Jalan dan melihat sekitar yang sudah dicoba sendiri tidak perlu diajarkan lagi. */
	TMap<int32, double> Tried;
};
