#pragma once

#include "CoreMinimal.h"

class UAudioComponent;
class UStaticMesh;
class UTexture2D;
class UMaterialInterface;

/** Jalan pintas ke aset buatan skrip di folder Tools. */
namespace RdtAsset
{
	/** Kerasnya musik dari pengaturan, 0 sampai 1. */
	extern float MusicVolume;

	UStaticMesh* Mesh(const TCHAR* Name);
	UMaterialInterface* Material(const TCHAR* Name);
	UTexture2D* Picture(const TCHAR* Name);
	UObject* Letters(const TCHAR* Name);

	/** Suara dipisah seperti layarnya: milik Damar agak ke kiri, milik Kirana agak ke kanan.
	 *  Pemiliknya dikenali dari World: kalau yang diberikan tokohnya sendiri, bunyinya di sisi tokoh itu. Selain itu di tengah. */
	void Play(const UObject* World, const FString& Name, float Volume = 1.0f, float Pitch = 1.0f);

	/** Salah satu dari beberapa rekaman Name0, Name1, dan seterusnya, tidak pernah sama dua kali berturut-turut.
	 *  Gap = jarak detik terkecil antara dua bunyi bernama sama. */
	void Vary(const UObject* World, const TCHAR* Name, int32 Count, float Volume, float Gap = 0.05f, float Pitch = 1.0f);

	/** Memuat semua suara di awal, supaya bunyi pertama tidak membuat game tersendat. */
	void Warm(TArray<TObjectPtr<UObject>>& Keep);

	/** Diberi tahu setiap saat apakah ada yang sedang bicara, supaya bunyi lain mundur. */
	void SetTalking(bool bTalking);
	/** Pengali untuk bunyi berulang: 1 biasanya, lebih kecil selama ada yang bicara. */
	float GetRoom();

	/** Rekaman pengisi suara untuk satu kalimat naskah. Kosong kalau kalimat itu belum direkam. */
	UAudioComponent* Speak(const UObject* World, const FString& Line, float Volume);

	/** Suara berulang, dimulai dengan volume nol. */
	UAudioComponent* Loop(const UObject* World, const FString& Name);

	/** Gema di tempat Kirana berada: 0 di ruang biasa, makin besar makin lapang dan keras dindingnya. Hanya mengenai bunyi miliknya. */
	void SetEcho(const UWorld& World, float Amount);

	/** Telinga kedua pemain diletakkan di satu titik yang sama, supaya arah kiri dan kanan tidak ikut kamera. */
	void Listen(const UWorld& World);
}
