#include "OutsideView.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "EngineUtils.h"
#include "HouseCarried.h"
#include "HouseStateSubsystem.h"
#include "Engine/SkeletalMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "RdtBody.h"
#include "RdtCharacters.h"
#include "RdtSound.h"

AOutsideView::AOutsideView()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostUpdateWork;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));

	GiantDamar = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("GiantDamar"));
	GiantDamar->SetupAttachment(RootComponent);
}

void AOutsideView::Prepare(UPrimitiveComponent& Part) const
{
	Part.SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Part.SetCastShadow(false);
	Part.SetOnlyOwnerSee(true);
	Part.SetAffectDynamicIndirectLighting(false);
}

void AOutsideView::Copy()
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	AKiranaCharacter* Kirana = House->Kirana.Get();
	const ADamarCharacter* Damar = House->Damar.Get();
	// Tiruannya hanya terlihat oleh pemiliknya. Kamera adegan ikut di rantai itu, supaya jendelanya tidak kosong selama adegan.
	SceneEye = GetWorld()->SpawnActor<ACameraActor>();
	SceneEye->GetCameraComponent()->SetConstraintAspectRatio(false);
	SceneEye->SetOwner(Kirana);
	SetOwner(SceneEye);

	for (AActor* Actor : TActorRange<AActor>(GetWorld()))
	{
		if (!Actor->ActorHasTag(TEXT("Luar")))
		{
			continue;
		}
		TInlineComponentArray<UStaticMeshComponent*> Parts(Actor);
		for (UStaticMeshComponent* Source : Parts)
		{
			if (!Source->GetStaticMesh() || Source->IsA<UInstancedStaticMeshComponent>())
			{
				continue;
			}
			UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(this);
			Part->SetMobility(EComponentMobility::Movable);
			Part->SetStaticMesh(Source->GetStaticMesh());
			for (int32 Index = 0; Index < Source->GetNumMaterials(); ++Index)
			{
				Part->SetMaterial(Index, Source->GetMaterial(Index));
			}
			Prepare(*Part);
			Part->SetupAttachment(RootComponent);
			Part->SetRelativeTransform(Source->GetComponentTransform());
			Part->RegisterComponent();
			Originals.Add(Source);
			Copies.Add(Part);
		}
		Outside.Add(Actor);
	}

	GiantDamar->SetSkeletalMesh(Damar->GetMesh()->GetSkeletalMeshAsset());
	GiantDamar->SetLeaderPoseComponent(Damar->GetMesh());
	for (int32 Index = 0; Index < Damar->GetMesh()->GetNumMaterials(); ++Index)
	{
		// Wajahnya berbagi bahan dengan Damar supaya mulut dan matanya sama. Sisanya memakai bahan MR_ yang memudar di dekat kamera Kirana.
		UMaterialInterface* Material = Damar->GetMesh()->GetMaterial(Index);
		if (Material && Material->GetBlendMode() == BLEND_Opaque)
		{
			Material = RdtAsset::Material(*(TEXT("MR_") + Damar->GetMesh()->GetMaterialSlotNames()[Index].ToString()));
		}
		GiantDamar->SetMaterial(Index, Material);
	}
	GiantHair = Damar->GetBody()->CopyHair(*GiantDamar, TEXT("MR_"));
	Prepare(*GiantDamar);
	bReady = true;
}

const FVector AOutsideView::Windows(-290.0, 262.0, 175.0);

void AOutsideView::PressFace(const ADamarCharacter& Damar)
{
	const USkeletalMeshComponent& Body = *Damar.GetMesh();
	const FTransform Rest(Body.GetSkeletalMeshAsset()->GetComposedRefPoseMatrix(TEXT("head")));
	// Letak wajah sekarang terhadap letaknya dalam pose diam, supaya kepalanya bisa ditegakkan tanpa mengubah posenya.
	const FTransform Moved = Rest.Inverse() * Body.GetSocketTransform(TEXT("head"), RTS_Component);
	// Titik di antara kedua mata, sejajar ujung hidung. Samakan dengan "mata" dan "hidung" Damar di Tools/buat_tokoh.py.
	const FVector Bridge = Rest.GetLocation() + FVector(0.0, 3.0 + 22.0, 12.5 + 1.0);
	const double Time = GetWorld()->GetTimeSeconds();
	const FVector Spot = Windows + FVector(7.0 * FMath::Sin(Time * 1.3), 14.0, 5.0 * FMath::Sin(Time * 1.9));
	FTransform Wanted(FRotator(0.0, 180.0, 0.0), FVector::ZeroVector, FVector(1.0 / UHouseStateSubsystem::HouseScale));
	Wanted.SetLocation(UHouseStateSubsystem::InteriorOrigin + Spot - Wanted.TransformVector(Bridge));
	GiantDamar->SetWorldTransform(Moved.Inverse() * Wanted);
}

FVector AOutsideView::GetFace(const UHouseStateSubsystem& House)
{
	const FTransform Space = House.House->Tilted->GetComponentTransform().Inverse() * House.GetRoomSpace();
	return Space.TransformPosition(URdtBody::GetHeadCentre(*House.Damar->GetMesh()));
}

void AOutsideView::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const ADamarCharacter* Damar = House->Damar.Get();
	const AHouseCarried* Carried = House->House.Get();
	if (!Damar || !Carried || !House->Kirana.IsValid())
	{
		return;
	}
	if (!bReady)
	{
		Copy();
	}

	// Saat hanyut, Kirana benar-benar berada di Luar dan melihat halaman yang asli.
	// Begitu juga saat ia melihat keluar lewat kaca pembesar Kakek.
	const bool bShow = !House->IsWashedOut() && !(House->Mend.bScope && !House->bScene) && !House->bCellar && !House->bStairs;
	if (bShow != bShown)
	{
		bShown = bShow;
		GiantDamar->SetVisibility(bShow);
	}
	// Halaman yang asli disembunyikan dari Kirana selama ia di dalam, supaya tidak terlihat dua kali.
	if (APlayerController* Viewer = Cast<APlayerController>(House->Kirana->GetController()))
	{
		Viewer->HiddenActors = bShow ? Outside : TArray<TObjectPtr<AActor>>();
	}

	FTransform Space = House->GetRoomSpace();
	if (House->bAttic)
	{
		Space.AddToTranslation(FVector(0.0, 0.0, -UHouseStateSubsystem::AtticHeight));
	}
	RootComponent->SetWorldTransform(Carried->Tilted->GetComponentTransform().Inverse() * Space);
	if (House->Kirana->IsStaring() != bClose)
	{
		bClose = House->Kirana->IsStaring();
		GiantDamar->SetScalarParameterValueOnMaterials(TEXT("Pudar"), bClose ? 0.0f : 1.0f);
	}
	if (bClose)
	{
		PressFace(*Damar);
	}
	else
	{
		GiantDamar->SetRelativeTransform(Damar->GetMesh()->GetComponentTransform());
	}
	if (GiantHair)
	{
		Damar->GetBody()->PlaceHair(*GiantHair, *GiantDamar);
	}
	for (int32 Index = 0; Index < Copies.Num(); ++Index)
	{
		Copies[Index]->SetVisibility(bShow && Originals[Index]->IsVisible());
		if (Originals[Index]->Mobility == EComponentMobility::Movable)
		{
			Copies[Index]->SetRelativeTransform(Originals[Index]->GetComponentTransform());
		}
	}
}

ACameraActor* AOutsideView::FindEye(UWorld* World)
{
	for (const AOutsideView* View : TActorRange<AOutsideView>(World))
	{
		return View->SceneEye;
	}
	return nullptr;
}
