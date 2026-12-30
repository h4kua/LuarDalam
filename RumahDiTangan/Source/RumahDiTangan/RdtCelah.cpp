#include "RdtCelah.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/TextureRenderTarget2D.h"
#include "GameFramework/PlayerController.h"
#include "HouseStateSubsystem.h"
#include "Kismet/KismetRenderingLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "RdtCharacters.h"
#include "RdtMath.h"
#include "RdtSound.h"

ARdtCelah::ARdtCelah()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostUpdateWork;
	Pane = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Pane"));
	RootComponent = Pane;
	Pane->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Pane->SetCastShadow(false);
	Leaf = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Leaf"));
	Leaf->SetupAttachment(Pane);
	Leaf->SetUsingAbsoluteLocation(true);
	Leaf->SetUsingAbsoluteRotation(true);
	Leaf->SetUsingAbsoluteScale(true);
	Leaf->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Eye = CreateDefaultSubobject<USceneCaptureComponent2D>(TEXT("Eye"));
	Eye->SetupAttachment(Pane);
	Eye->SetUsingAbsoluteLocation(true);
	Eye->SetUsingAbsoluteRotation(true);
	Eye->SetUsingAbsoluteScale(true);
	Eye->bCaptureEveryFrame = false;
	Eye->bCaptureOnMovement = false;
	Eye->bUseCustomProjectionMatrix = true;
	// Warna sebelum disesuaikan terang gelapnya, karena layarnya sendiri nanti disesuaikan bersama ruangannya.
	Eye->CaptureSource = SCS_SceneColorHDR;
}

ARdtCelah* ARdtCelah::Open(UWorld* World, const FVector& Here, const FRotator& Turn, const FVector2D& Size, const FVector& There, TFunction<bool()> bUse)
{
	ARdtCelah* Made = World->SpawnActor<ARdtCelah>();
	Made->From = Here;
	Made->Shift = There - Here;
	Made->Way = Turn;
	Made->Span = Size;
	Made->InUse = MoveTemp(bUse);
	UTextureRenderTarget2D* Picture = UKismetRenderingLibrary::CreateRenderTarget2D(Made, 320, FMath::RoundToInt32(320.0 * Size.Y / Size.X), RTF_RGBA16f);
	Made->Eye->TextureTarget = Picture;
	Made->Pane->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane")));
	UMaterialInstanceDynamic* Look = UMaterialInstanceDynamic::Create(LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Material/M_Celah.M_Celah")), Made);
	Look->SetTextureParameterValue(TEXT("Gambar"), Picture);
	Made->Pane->SetMaterial(0, Look);
	// Bidangnya: X ke kanan yang masuk, Y ke bawah, mukanya ke yang datang.
	const FVector Ahead = Turn.Vector(), Right = FRotationMatrix(Turn).GetUnitAxis(EAxis::Y), Up = FRotationMatrix(Turn).GetUnitAxis(EAxis::Z);
	Made->SetActorTransform(FTransform(FQuat(FMatrix(Right, -Up, -Ahead, FVector::ZeroVector)), Here + Up * Size.Y * 0.5, FVector(Size.X / 100.0, Size.Y / 100.0, 1.0)));
	return Made;
}

void ARdtCelah::Hang(const FVector& Hinge, double Shut, double Wide)
{
	Leaf->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Model/SM_PintuTangga.SM_PintuTangga")));
	Leaf->SetWorldLocationAndRotation(Hinge, FRotator(0.0, Shut, 0.0));
	LeafShut = Shut;
	LeafWide = Wide;
}

void ARdtCelah::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const APawn* Person = bDamar ? static_cast<const APawn*>(House->Damar.Get()) : static_cast<const APawn*>(House->Kirana.Get());
	const APlayerController* Player = Person ? Cast<APlayerController>(Person->GetController()) : nullptr;
	if (!Player || !Player->PlayerCameraManager || !InUse())
	{
		return;
	}
	FVector Look;
	FRotator Turned;
	Player->PlayerCameraManager->GetCameraViewPoint(Look, Turned);
	const FRotationMatrix Axes(Way);
	const FVector To = From - Look;
	const double Near = To | Axes.GetUnitAxis(EAxis::X), Side = To | Axes.GetUnitAxis(EAxis::Y), Low = To | Axes.GetUnitAxis(EAxis::Z);
	// Dari sisi baliknya tidak ada apa-apa yang perlu dilihat.
	Pane->SetVisibility(Near > 0.0);
	const double Far = FVector::Dist(Person->GetActorLocation(), From);
	if (Leaf->GetStaticMesh())
	{
		const double Was = Swung;
		Swung = FMath::FInterpConstantTo(Swung, Swung > 0.0 || Far < 330.0 ? 1.0 : 0.0, double(DeltaTime), 1.0);
		if (Was == 0.0 && Swung > 0.0)
		{
			RdtAsset::Play(this, TEXT("derit"), 0.7f, 1.05f);
		}
		Leaf->SetWorldRotation(FRotator(0.0, FMath::Lerp(LeafShut, LeafWide, FMath::InterpEaseInOut(0.0, 1.0, Swung, 2.0)), 0.0));
		if (Swung <= 0.0)
		{
			return;
		}
	}
	bSkip = !bSkip;
	if (Far > 900.0 || bSkip || !Pane->WasRecentlyRendered(0.3f))
	{
		return;
	}
	if (Next)
	{
		Shift = Next() - From;
	}
	if (Near < 8.0)
	{
		return;
	}
	// Kerucut pandangnya dipaskan ke ambangnya: tepi gambar jatuh tepat di tepi pintu, dan yang di depannya terpotong.
	const double Left = Side - Span.X * 0.5, Rightmost = Side + Span.X * 0.5, High = Low + Span.Y;
	FMatrix Lens(ForceInit);
	Lens.M[0][0] = 2.0 * Near / (Rightmost - Left);
	Lens.M[1][1] = 2.0 * Near / (High - Low);
	Lens.M[2][0] = -(Rightmost + Left) / (Rightmost - Left);
	Lens.M[2][1] = -(High + Low) / (High - Low);
	Lens.M[2][3] = 1.0;
	Lens.M[3][2] = Near;
	Eye->CustomProjectionMatrix = Lens;
	Eye->SetWorldLocationAndRotation(Look + Shift, FQuat(Axes));
	Eye->CaptureScene();
}
