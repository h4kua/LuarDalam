#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "RdtProto.generated.h"

class UCameraComponent;
class UPointLightComponent;
class USpringArmComponent;
class UStaticMeshComponent;

/**
 * Prototipe ukuran dunia pada malam hari: tanjung, Tempuran, dan pohon baikan dari kotak polos. Terpisah dari permainannya, dan dibuka dengan Tools/prototipe.sh.
 * Yang diuji cuma satu: sesudah berjalan jauh dan turun 45 meter, apakah kedua pemain masih tahu arah rumah dan arah pohon.
 */

/** Damar dari kotak, dengan rumah yang jendelanya menyala di kepalanya. */
UCLASS()
class ARdtProtoWalker : public ACharacter
{
	GENERATED_BODY()

public:
	ARdtProtoWalker();

	UPROPERTY(VisibleAnywhere, Category = "Prototipe")
	TObjectPtr<USpringArmComponent> Arm;
	UPROPERTY(VisibleAnywhere, Category = "Prototipe")
	TObjectPtr<UCameraComponent> Camera;
	/** Titik jendela rumah di kepalanya. Dari sinilah Kirana melihat. */
	UPROPERTY(VisibleAnywhere, Category = "Prototipe")
	TObjectPtr<USceneComponent> Window;
};

/** Mata Kirana di jendela rumah. Ia ikut ke mana pun rumahnya dibawa, dan hanya bisa menoleh. */
UCLASS()
class ARdtProtoWindow : public APawn
{
	GENERATED_BODY()

public:
	ARdtProtoWindow();

	UPROPERTY(VisibleAnywhere, Category = "Prototipe")
	TObjectPtr<UCameraComponent> Camera;
};

/** Pertanyaan, titik bidik, dan hasilnya. */
UCLASS()
class ARdtProtoHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;
};

UCLASS()
class ARdtProtoMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ARdtProtoMode();
	virtual void StartPlay() override;
	virtual void Tick(float DeltaTime) override;

	/** Kalimat di layar pemain ini. Kosong kalau tidak ada yang ditanyakan. */
	FString GetQuestion(int32 Player) const;
	FString GetNews(int32 Player) const { return News[Player]; }
	bool IsAsking(int32 Player) const { return AskTime > 0.0 && Asked < Questions.Num() && !bAnswered[Player]; }

private:
	struct FQuestion
	{
		int32 Place;
		bool bTree;
	};

	UStaticMeshComponent* Block(const FVector& Center, const FVector& Size, const FRotator& Turn, const FLinearColor& Color, bool bSolid = true);
	UStaticMeshComponent* Glow(const FVector& Center, double Size, const TCHAR* Material);
	UPointLightComponent* Lamp(const FVector& Center, const FLinearColor& Color, float Strength, float Reach, bool bShadows = false);
	void Ramp(const FVector& From, const FVector& To, double Wide, const FLinearColor& Color);
	void BuildSky();
	void BuildCape();
	void BuildPath();
	void BuildFar();
	void MoveLamps(float DeltaTime);
	void ReadPlayers(float DeltaTime);
	void Ask();
	void Point(int32 Player);
	void KeepOnPath(float DeltaTime);
	void Finish();
	/** Pemain otomatis: berjalan di jalurnya, menunjuk, dan memotret. */
	void Walk(float DeltaTime);
	void Shoot(const FString& Name);
	/** Banyaknya titik terang sebuah landmark yang tidak terhalang apa pun dari mata pemain ini, 0 sampai 1. */
	double Sees(int32 Player, bool bTree) const;
	FVector GetEye(int32 Player) const;

	UPROPERTY(Transient)
	TObjectPtr<ARdtProtoWalker> Walker;
	UPROPERTY(Transient)
	TObjectPtr<ARdtProtoWindow> Window;
	UPROPERTY(Transient)
	TObjectPtr<AActor> Bricks;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UPointLightComponent>> CarLamps;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> CarGlows;
	UPROPERTY(Transient)
	TObjectPtr<UPointLightComponent> Projector;
	UPROPERTY(Transient)
	TArray<TObjectPtr<USceneComponent>> HomeLamps;

	TArray<FQuestion> Questions;
	int32 Asked = 0;
	bool bAnswered[2] = {false, false};
	int32 Tries[2] = {0, 0};
	FString News[2];
	FRotator Look = FRotator(-6.0, 90.0, 0.0);
	double Time = 0.0, AskTime = 0.0, NewsTime = 0.0, OffPath = 0.0, Travelled = 0.0;
	FVector Before = FVector::ZeroVector;
	int32 Reached = 0;
	TArray<float> Frames;
	int32 Right = 0, First = 0, Total = 0;
	bool bAuto = false, bOver = false, bHomeLamp = true;
	double ShotWait = 0.0, OverTime = 0.0;
	TSet<FString> Shots;
};
