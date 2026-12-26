#pragma once

#include "CoreMinimal.h"
#include "UObject/WeakObjectPtrTemplates.h"

class ARdtGameMode;
class UAudioComponent;
class UHouseStateSubsystem;

/** Suara latar dan musik.
 *
 *  Tiap tempat punya alasnya sendiri yang melebur saat pemainnya berpindah: halaman, lembah, sungai, dan langit untuk Damar; ruangan, loteng, gudang, dan ruang raksasa untuk Kirana.
 *  Di atasnya ada bunyi-bunyi kecil dengan jeda acak: burung, kodok, bambu, tetes air. Musiknya berganti di tiap bagian cerita, dan kadang diam supaya suasananya terdengar. */
class FRdtAmbience
{
public:
	FRdtAmbience(ARdtGameMode& InGame, UHouseStateSubsystem& InHouse);

	void Tick(float DeltaTime, bool bTalking);

private:
	enum EBed { Yard, Valley, River, Sky, Cave, Room, Attic, Cellar, Giant, BedCount };

	struct FBed
	{
		TWeakObjectPtr<UAudioComponent> Sound;
		/** Seberapa penuh pemainnya berada di tempat ini, 0 sampai 1. */
		double Here = 0.0, Volume = 0.0;
		bool bOpen = false;
	};
	struct FCall
	{
		double Wait = 0.0;
	};

	ARdtGameMode& Game;
	UHouseStateSubsystem& House;
	FBed Beds[BedCount];
	TArray<FCall> Calls;
	double GustWait = 9.0;
	/** Jeda sesudah satu bunyi alam, supaya burung, kodok, dan kerbau bergiliran. */
	double Hush = 0.0;

	/** Musik yang sedang dimainkan, sudah berapa lama, dan sisa jeda diamnya. */
	TWeakObjectPtr<UAudioComponent> Tune;
	const TCHAR* TuneName = nullptr;
	double TuneVolume = 0.0, TuneAge = 0.0, Rest = 0.0;

	void TickBeds(double Dt, bool bTalking);
	void TickCalls(double Dt, bool bTalking);
	void TickTune(double Dt, bool bTalking);
	const TCHAR* WantTune() const;
	/** Damar untuk tempat di luar, Kirana untuk tempat di dalam: suaranya terdengar dari sisi layarnya. */
	const UObject* OwnerOf(int32 Bed) const;
	/** Rumah sedang marah atau Oyen sedang mengamuk: alamnya ikut diam. */
	bool IsTense() const;
};
