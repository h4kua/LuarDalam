// Ambang antar ruangan: gambar ruangan sebelah yang ikut bergeser dengan mata Kirana, supaya isi di balik pintu kelihatan sebelum dimasuki.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RdtCelah.generated.h"

class USceneCaptureComponent2D;
class UStaticMeshComponent;

UCLASS()
class RUMAHDITANGAN_API ARdtCelah : public AActor
{
	GENERATED_BODY()

public:
	ARdtCelah();
	/** Here di tengah bawah ambangnya, Turn ke arah masuk, There titik yang sama di ruangan sebelah. bUse berisi syarat kapan ambangnya dipandang. */
	static ARdtCelah* Open(UWorld* World, const FVector& Here, const FRotator& Turn, const FVector2D& Size, const FVector& There, TFunction<bool()> bUse);
	/** Daun pintunya mengayun ke arah pemain sesudah didekati. Yaw saat tertutup dan terbuka. */
	void Hang(const FVector& Hinge, double Shut, double Wide);
	/** Ruangan di baliknya bisa berganti menurut ceritanya. Isinya titik There yang baru. */
	void Follow(TFunction<FVector()> bNext) { Next = MoveTemp(bNext); }
	/** Yang memandang Damar, bukan Kirana. */
	void WatchDamar() { bDamar = true; }
	virtual void Tick(float DeltaTime) override;

private:
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Pane;
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Leaf;
	UPROPERTY()
	TObjectPtr<USceneCaptureComponent2D> Eye;
	TFunction<bool()> InUse;
	TFunction<FVector()> Next;
	FVector From = FVector::ZeroVector, Shift = FVector::ZeroVector;
	FRotator Way = FRotator::ZeroRotator;
	FVector2D Span = FVector2D::ZeroVector;
	double LeafShut = 0.0, LeafWide = 0.0, Swung = 0.0;
	bool bSkip = false, bDamar = false;
};
