#include "RdtScene.h"
#include "RdtMath.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "HouseStateSubsystem.h"
#include "OutsideView.h"
#include "RdtCharacters.h"
#include "RdtGameMode.h"
#include "RdtStory.h"

FRdtScene::FRdtScene(ARdtGameMode& InGame, const FString& InName, TArray<FRdtShot>&& InShots, TFunction<void()>&& InDone)
	: Done(MoveTemp(InDone))
	, Game(InGame)
	, Name(InName)
	, Shots(MoveTemp(InShots))
{
	Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>()->bScene = true;
	for (int32 Who = 0; Who < 2; ++Who)
	{
		// Kirana memakai kamera milik tiruan dunia luar, karena hanya dari situ jendelanya berisi pemandangan.
		ACameraActor* Camera = Who ? AOutsideView::FindEye(Game.GetWorld()) : nullptr;
		bLent[Who] = Camera != nullptr;
		if (!Camera)
		{
			Camera = Game.GetWorld()->SpawnActor<ACameraActor>();
		}
		Camera->GetCameraComponent()->SetConstraintAspectRatio(false);
		Cameras[Who] = Camera;
		if (APlayerController* Viewer = Cast<APlayerController>(Game.GetGameInstance()->GetLocalPlayers()[Who]->GetPlayerController(Game.GetWorld())))
		{
			Viewer->SetViewTarget(Camera);
			if (Viewer->PlayerCameraManager)
			{
				Viewer->PlayerCameraManager->StopCameraFade();
			}
		}
	}
	Start();
}

FRdtScene::~FRdtScene()
{
	UHouseStateSubsystem* House = Game.GetWorld() ? Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>() : nullptr;
	if (!House)
	{
		return;
	}
	House->bScene = false;
	ARdtCharacter* People[] = {House->Damar.Get(), House->Kirana.Get()};
	for (int32 Who = 0; Who < 2; ++Who)
	{
		if (People[Who])
		{
			People[Who]->Pose.Reset();
			People[Who]->Watch.Reset();
			if (APlayerController* Viewer = Cast<APlayerController>(People[Who]->GetController()))
			{
				Viewer->SetViewTarget(People[Who]);
			}
		}
		if (ACameraActor* Camera = Cameras[Who].Get(); Camera && !bLent[Who])
		{
			Camera->Destroy();
		}
	}
}

void FRdtScene::Start()
{
	Time = Ending = 0.0;
	const FRdtShot& Shot = Shots[Index];
	Game.SetShare(Shot.Share, Index > 0 && Shot.Share > 0.0 && Shot.Share < 1.0);
	if (Shot.Begin)
	{
		Shot.Begin();
	}
	if (Shot.Lines.Num() > 0 && Game.GetStory())
	{
		Game.GetStory()->Say(Shot.Lines);
	}
}

void FRdtScene::Aim(int32 Who, const FRdtMove& Move) const
{
	ACameraActor* Camera = Cameras[Who].Get();
	if (!Camera)
	{
		return;
	}
	const FRdtShot& Shot = Shots[Index];
	const double Alpha = FMath::SmoothStep(0.0, 1.0, Time / FMath::Max(Shot.Length, 0.01));
	const FVector From = FMath::Lerp(Move.From, Move.To, Alpha), Look = FMath::Lerp(Move.LookFrom, Move.LookTo, Alpha);
	FRotator View = (Look - From).Rotation();
	// Kamera yang dipegang manusia tidak pernah diam sama sekali.
	View.Yaw += 0.22 * FMath::Sin(Age * 0.83 + Who) + Shot.Shake * FMath::Sin(Age * 47.0);
	View.Pitch += 0.17 * FMath::Sin(Age * 1.13) + Shot.Shake * FMath::Sin(Age * 53.0 + 1.0);
	Camera->SetActorLocationAndRotation(From, View);
	Camera->GetCameraComponent()->SetFieldOfView(FMath::Lerp(Move.FovFrom, Move.FovTo, float(Alpha)));
}

bool FRdtScene::Tick(float DeltaTime)
{
	Time += DeltaTime;
	Age += DeltaTime;
	const FRdtShot& Shot = Shots[Index];
	if (Shot.Act)
	{
		Shot.Act(Time);
	}
	if (Shot.Track)
	{
		Shot.Track(Shots[Index].Camera);
	}
	Aim(Shot.Share > 0.0 ? 0 : 1, Shot.Camera);
	if (Shot.Share > 0.0 && Shot.Share < 1.0)
	{
		Aim(1, Shot.Other);
	}
	if (bSkipped)
	{
		// Gambar yang belum sempat main tetap menjalankan akibatnya, supaya dunia sesudahnya sama.
		for (int32 Rest = Index; Rest < Shots.Num(); ++Rest)
		{
			if (Rest > Index && Shots[Rest].Begin)
			{
				Shots[Rest].Begin();
			}
			if (Shots[Rest].Act)
			{
				Shots[Rest].Act(1000.0);
			}
		}
		return false;
	}
	const bool bTalking = Shot.Lines.Num() > 0 && Game.GetStory() && Game.GetStory()->GetLine();
	if (Ending == 0.0 && Time >= Shot.Length - Shot.FadeOut && !bTalking)
	{
		Ending = Time;
	}
	if (Ending > 0.0 && Time >= Ending + Shot.FadeOut)
	{
		if (++Index >= Shots.Num())
		{
			--Index;
			return false;
		}
		Start();
	}
	return true;
}

float FRdtScene::GetDark() const
{
	const FRdtShot& Shot = Shots[Index];
	const float In = Shot.FadeIn > 0.0f ? 1.0f - FMath::Clamp(float(Time) / Shot.FadeIn, 0.0f, 1.0f) : 0.0f;
	const float Out = Shot.FadeOut > 0.0f && Ending > 0.0 ? FMath::Clamp(float(Time - Ending) / Shot.FadeOut, 0.0f, 1.0f) : 0.0f;
	return FMath::Max(In, Out);
}

void FRdtScene::Hold(bool bHeld, float DeltaTime)
{
	Held = bHeld ? Held + DeltaTime : FMath::Max(0.0, Held - 2.0 * DeltaTime);
	if (Held >= HoldLength)
	{
		Skip();
	}
}

bool FRdtScene::Walk(ACharacter* Person, const FVector& Goal, double Effort)
{
	const FVector Way = (Goal - Person->GetActorLocation()) * FVector(1.0, 1.0, 0.0);
	if (Way.Size() < 24.0)
	{
		return true;
	}
	Person->AddMovementInput(Way.GetSafeNormal(), float(FMath::Min(Effort, FMath::Max(0.25, Way.Size() / 90.0))));
	return false;
}

void FRdtScene::Face(ACharacter* Person, const FVector& Target, double Speed)
{
	const FRotator Wanted(0.0, (Target - Person->GetActorLocation()).Rotation().Yaw, 0.0);
	Person->SetActorRotation(RdtMath::Ease(Person->GetActorRotation(), Wanted, Person->GetWorld()->GetDeltaSeconds(), float(Speed)));
}

FVector FRdtScene::Pick(const UWorld* World, const FVector& Target, std::initializer_list<FVector> Spots)
{
	const FCollisionShape Ball = FCollisionShape::MakeSphere(14.0f);
	for (const FVector& Spot : Spots)
	{
		FHitResult Wall;
		if (!World->OverlapBlockingTestByChannel(Spot, FQuat::Identity, ECC_Visibility, Ball) && (!World->SweepSingleByChannel(Wall, Spot, Target, FQuat::Identity, ECC_Visibility, Ball) || Wall.Time > 0.8f))
		{
			return Spot;
		}
	}
	return *Spots.begin();
}

void FRdtScene::Place(ACharacter* Person, const FVector& Spot, double Yaw)
{
	FHitResult Ground;
	FCollisionQueryParams Skip;
	Skip.AddIgnoredActor(Person);
	Person->GetWorld()->LineTraceSingleByChannel(Ground, Spot + FVector(0.0, 0.0, 200.0), Spot - FVector(0.0, 0.0, 500.0), ECC_Visibility, Skip);
	if (ADamarCharacter* Damar = Cast<ADamarCharacter>(Person))
	{
		Damar->EndHop();
	}
	Person->GetCharacterMovement()->StopMovementImmediately();
	Person->SetBase(static_cast<UPrimitiveComponent*>(nullptr));
	Person->SetActorLocationAndRotation((Ground.bBlockingHit ? Ground.ImpactPoint : Spot) + FVector(0.0, 0.0, 98.0), FRotator(0.0, Yaw, 0.0), false, nullptr, ETeleportType::TeleportPhysics);
}
