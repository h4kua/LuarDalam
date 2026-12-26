#pragma once

#include "CoreMinimal.h"

/** Penting tidaknya satu bunyi. Makin ke bawah makin didahulukan. */
enum class ENoise : uint8
{
	/** Langkah, derit, benturan kecil, burung: yang membuat dunianya hidup, tetapi tidak perlu terdengar semuanya. */
	Tiny,
	/** Akibat dari yang baru dilakukan pemain. */
	Plain,
	/** Kabar untuk pemain: berhasil, salah, bahaya. Selalu terdengar. */
	Key,
	/** Tombol, menu, dan huruf yang diucapkan. Tidak ikut diatur. */
	Free,
};

/**
 * Pengatur ramainya bunyi. Tiap bunyi minta izin dulu, lalu diberi pengali kerasnya, atau nol kalau sebaiknya tidak dibunyikan.
 * Tanpa ini, langkah dua orang, derit rumah, burung, dan benturan bisa menumpuk pada saat yang sama dan saling menutupi.
 */
class FRdtMixer
{
public:
	static ENoise KindOf(const FString& Name);
	/** Side: -1 di sisi Damar, 1 di sisi Kirana, 0 di tengah. Long = panjang bunyinya dalam detik. */
	float Ask(const FString& Name, int32 Side, double Now, double Long);
	/** Selama ada yang bicara, bunyi lain mundur supaya kalimatnya jelas. */
	bool bTalking = false;

	/** Bunyi kecil yang boleh terdengar bersamaan di satu sisi, dan bunyi apa pun di kedua sisi. */
	static constexpr int32 MaxTiny = 2;
	static constexpr int32 MaxAll = 5;

private:
	struct FVoice
	{
		double Start = 0.0, End = 0.0;
		int32 Side = 0;
		ENoise Kind = ENoise::Tiny;
	};
	struct FHabit
	{
		double Time = -1000.0;
		/** Seberapa sering bunyi ini baru saja terdengar. */
		double Heat = 0.0;
	};
	TArray<FVoice> Voices;
	TMap<FString, FHabit> Habits;
	double LastTime = 0.0;
};
