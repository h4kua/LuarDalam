#include "OutsideView.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/SpotLightComponent.h"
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

void AOutsideView::Include(AActor& Actor)
{
	TInlineComponentArray<UStaticMeshComponent*> Parts(&Actor);
	for (UStaticMeshComponent* Source : Parts)
	{
		// Tumbuhan tebing digambar sekaligus. Yang seperti itu di halaman terlalu banyak untuk disalin dan tidak kelihatan dari jendela.
		const UInstancedStaticMeshComponent* Many = Cast<UInstancedStaticMeshComponent>(Source);
		if (!Source->GetStaticMesh() || Source->ComponentHasTag(TEXT("BukanJendela")) || (Many && !Source->ComponentHasTag(TEXT("Jendela"))))
		{
			continue;
		}
		UStaticMeshComponent* Part = Many ? NewObject<UInstancedStaticMeshComponent>(this) : NewObject<UStaticMeshComponent>(this);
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
		if (Many)
		{
			TArray<FTransform> Places;
			for (int32 Index = 0; Index < Many->GetInstanceCount(); ++Index)
			{
				Many->GetInstanceTransform(Index, Places.AddDefaulted_GetRef());
			}
			CastChecked<UInstancedStaticMeshComponent>(Part)->AddInstances(Places, false);
		}
		Originals.Add(Source);
		Copies.Add(Part);
	}
	Outside.Add(&Actor);
}

void AOutsideView::Join(AActor& Actor)
{
	for (AOutsideView* View : TActorRange<AOutsideView>(Actor.GetWorld()))
	{
		if (View->bReady)
		{
			View->Include(Actor);
		}
	}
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
		Include(*Actor);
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
	for (const double Side : {-1.0, 1.0})
	{
		USpotLightComponent* Pane = NewObject<USpotLightComponent>(this);
		Pane->SetMobility(EComponentMobility::Movable);
		Pane->SetupAttachment(RootComponent);
		Pane->SetAbsolute(true, true, true);
		Pane->SetWorldLocationAndRotation(UHouseStateSubsystem::InteriorOrigin + FVector(0.0, 330.0 * Side, 190.0), FRotator(4.0, 90.0 * Side, 0.0));
		Pane->SetCastShadows(false);
		Pane->bUseInverseSquaredFalloff = false;
		Pane->LightFalloffExponent = 1.4f;
		Pane->SetLightColor(FLinearColor(1.0f, 0.72f, 0.42f));
		Pane->SetIntensity(5.0f);
		Pane->SetAttenuationRadius(15000.0f);
		Pane->SetInnerConeAngle(40.0f);
		Pane->SetOuterConeAngle(80.0f);
		Pane->SetVisibility(false);
		Pane->RegisterComponent();
		Panes.Add(Pane);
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
	// Tertukar di angkot: yang di dalam sekarang Damar. Di kabut dan tanjakan kameranya ada di luar, jadi tiruannya tidak dipakai.
	const bool bTraded = House->bSwapped && House->Beat == EStoryBeat::Angkot && (House->Angkot.Stage == EAngkotStage::Ropes || House->bScene);
	const bool bShow = bTraded || (!House->IsWashedOut() && !((House->Mend.bScope || House->Lamps.bPeer || (House->IsAtLamp() && !(House->Kirana.IsValid() && House->Kirana->IsDown()))) && !House->bScene) && !House->bCellar && !House->bStairs && !House->bOutside && House->Beat != EStoryBeat::Gorong && !(House->Beat == EStoryBeat::Lereng && !House->bTrail) && !(House->bShade && !House->bScene));
	if (bTraded != bLent)
	{
		bLent = bTraded;
		SceneEye->SetOwner(bTraded ? static_cast<AActor*>(House->Damar.Get()) : House->Kirana.Get());
		MarkComponentsRenderStateDirty();
	}
	for (USpotLightComponent* Pane : Panes)
	{
		// Di Tangga Air rumahnya mengapung rapat di dinding batu. Cahaya sebesar di tebing membuat airnya terang seperti siang.
		Pane->SetIntensity(House->Beat == EStoryBeat::Bak ? 0.7f : 5.0f);
		Pane->SetVisibility(bShow && House->bNight && !House->bAttic && (House->bGutter || House->Beat == EStoryBeat::Tempuran || House->Beat == EStoryBeat::Bak));
	}
	if (bShow != bShown)
	{
		bShown = bShow;
	}
	GiantDamar->SetVisibility(bShow && !bTraded);
	// Halaman yang asli disembunyikan dari Kirana selama ia di dalam, supaya tidak terlihat dua kali.
	if (APlayerController* Viewer = Cast<APlayerController>(House->Kirana->GetController()))
	{
		Viewer->HiddenActors = bShow && !bTraded ? Outside : TArray<TObjectPtr<AActor>>();
	}

	FTransform Space = bTraded ? FTransform(UHouseStateSubsystem::InteriorOrigin) : House->GetRoomSpace();
	if (House->bAttic)
	{
		Space.AddToTranslation(FVector(0.0, 0.0, -UHouseStateSubsystem::AtticHeight));
	}
	// Lantai atas letaknya satu lantai di atas dapur dan sedikit lebih sempit. Tanpa ini jari Damar yang memegang rumahnya dari luar menembus masuk.
	const FTransform Fit = House->bUpper ? FTransform(FQuat::Identity, FVector(0.0, 0.0, -336.0), FVector(1.14)) : FTransform::Identity;
	RootComponent->SetWorldTransform(Carried->Tilted->GetComponentTransform().Inverse() * Fit * Space);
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
		Copies[Index]->SetVisibility(bShow && Originals[Index]->IsVisible() && !Originals[Index]->ComponentHasTag(TEXT("TakTampak")) && !Originals[Index]->GetOwner()->IsHidden());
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
