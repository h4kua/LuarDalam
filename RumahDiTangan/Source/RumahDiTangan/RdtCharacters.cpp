#include "RdtCharacters.h"
#include "RdtMath.h"
#include "RdtView.h"
#include "OutsideView.h"
#include "Animation/AnimInstance.h"
#include "Camera/CameraTypes.h"
#include "EngineUtils.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HouseCarried.h"
#include "HouseStateSubsystem.h"
#include "RdtBody.h"
#include "RdtConfluence.h"
#include "RdtGameMode.h"
#include "RdtGutter.h"
#include "RdtPlaces.h"
#include "RdtPuffs.h"
#include "RdtPad.h"
#include "RdtSound.h"
#include "RdtStairs.h"
#include "RdtStory.h"
#include "RdtFolk.h"
#include "RdtMend.h"
#include "RdtTilt.h"
#include "RdtTitip.h"
#include "SlidingCabinet.h"
#include "WaterGate.h"

float AKiranaCharacter::CameraFollow = 0.3f;

namespace
{
	constexpr float WalkSpeed = 350.0f;
	constexpr float PeekWalkSpeed = 150.0f;
	/** Saat mungil ia berlari sedikit lebih cepat, karena ruangannya sepuluh kali lebih luas. */
	constexpr float TinySpeed = 430.0f;
	constexpr float TinyJump = 465.0f;
	/** Lontaran dari air, 21 satuan tinggi: cukup dari sumur yang penuh (telapak di 64) ke atas meja (80). */
	constexpr float WaterJump = 640.0f;
	constexpr double DamarSize = 1.10;
	constexpr double KiranaSize = 1.06;
	constexpr double PotFall = 0.38;
	const TCHAR* GearBones[] = {TEXT("head"), TEXT("spine_04")};
	const TCHAR* GearMeshes[] = {TEXT("SM_Panci"), TEXT("SM_Bantal")};
}

FVector URdtMovement::GetImpartedMovementBaseVelocity() const
{
	constexpr double Most = 260.0, MostUp = 80.0;
	const FVector Base = Super::GetImpartedMovementBaseVelocity();
	return FVector(Base.X, Base.Y, 0.0).GetClampedToMaxSize(Most) + FVector(0.0, 0.0, FMath::Clamp(Base.Z, -MostUp, MostUp));
}

ARdtCharacter::ARdtCharacter(const FObjectInitializer& Initializer)
	: Super(Initializer.SetDefaultSubobjectClass<URdtBody>(ACharacter::MeshComponentName).SetDefaultSubobjectClass<URdtMovement>(ACharacter::CharacterMovementComponentName))
{
	PrimaryActorTick.bCanEverTick = true;
	bUseControllerRotationYaw = false;
	GetCapsuleComponent()->InitCapsuleSize(34.0f, 96.0f);

	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->bOrientRotationToMovement = true;
	Movement->RotationRate = FRotator(0.0, 600.0, 0.0);
	Movement->MaxWalkSpeed = WalkSpeed;
	Movement->BrakingDecelerationWalking = 2000.0f;
	Movement->AirControl = 0.35f;
	// Lompat setinggi 55 cm dan sejauh sekitar 2 meter: tidak cukup untuk lubang 3 meter.
	Movement->JumpZVelocity = 330.0f;
	// Benda yang berguling di bawah kaki tidak boleh ikut memutar kamera pemain.
	Movement->bIgnoreBaseRotation = true;
}

void ARdtCharacter::BeginPlay()
{
	Super::BeginPlay();
	GetBody()->StartFace();
	OnCharacterMovementUpdated.AddDynamic(this, &ARdtCharacter::SoftenStep);
}

void ARdtCharacter::SoftenStep(float DeltaTime, FVector OldLocation, FVector OldVelocity)
{
	const FVector Moved = GetActorLocation() - OldLocation;
	if (GetCharacterMovement()->IsMovingOnGround() && FMath::Abs(Moved.Z) > 2.5 && FMath::Abs(Moved.Z) > 1.15 * Moved.Size2D())
	{
		StepGap = FMath::Clamp(StepGap - Moved.Z, -46.0, 46.0);
	}
	StepGap = FMath::Abs(StepGap) < 0.05 ? 0.0 : RdtMath::Ease(StepGap, 0.0, double(DeltaTime), 11.0);
	PlaceBody();
}

void ARdtCharacter::PlaceBody()
{
	const FQuat Tilt = FRotator(-TipForward, 0.0, TipSide).Quaternion();
	GetMesh()->SetRelativeLocationAndRotation(Tilt.RotateVector(FVector(0.0, 0.0, -96.0 + StepGap)), Tilt * FRotator(0.0, -90.0, 0.0).Quaternion());
}

void ARdtCharacter::Tip(double Forward, double Side)
{
	TipForward = Forward;
	TipSide = Side;
	PlaceBody();
}

void ARdtCharacter::KeepFooting(float DeltaTime)
{
	// Kapsulnya masih tertahan walau badannya sudah di luar tepi, jadi tokohnya tampak berdiri di udara. Kakinya digeser ke atas pijakannya, kecuali pemain memang berjalan keluar.
	constexpr double Overhang = 13.0, Pace = 150.0;
	const UCharacterMovementComponent* Movement = GetCharacterMovement();
	const FHitResult& Floor = Movement->CurrentFloor.HitResult;
	if (!Movement->IsMovingOnGround() || Out != EOut::None || !Movement->CurrentFloor.bBlockingHit || Floor.ImpactNormal.Z < 0.96)
	{
		return;
	}
	const FVector Back = (Floor.ImpactPoint - GetActorLocation()) * FVector(1.0, 1.0, 0.0);
	const double Far = Back.Size();
	if (Far > Overhang && (GetLastMovementInputVector() | Back) > -0.3 * Far)
	{
		AddActorWorldOffset(Back / Far * FMath::Min(Far - Overhang, Pace * FMath::Min(DeltaTime, 0.05f)), true);
	}
}

void ARdtCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	KeepFooting(DeltaTime);

	const ARdtGameMode* Game = GetWorld()->GetAuthGameMode<ARdtGameMode>();
	const FRdtLine* Line = Game && Game->GetStory() ? Game->GetStory()->GetLine() : nullptr;
	const bool bMine = Line && Line->Who == (IsA<ADamarCharacter>() ? TEXT('D') : TEXT('K'));
	URdtBody* Body = GetBody();
	Body->bTalking = bMine && Game->GetStory()->IsSpeaking();
	Body->Lipsync = bMine ? Game->GetStory()->GetLips() : TOptional<bool>();
	// Rautnya mengikuti ucapannya sendiri dan menetap selama lawan bicaranya menjawab. Jatuh selalu membuat kaget.
	if (Line)
	{
		LooseFace = 1.1;
		Body->Mood = bMine ? int32(Line->Mood) : Body->Mood;
	}
	else if ((LooseFace -= DeltaTime) < 0.0)
	{
		Body->Mood = int32(ERdtMood::Calm);
	}
	if (GetFear() > 0.3 && !(bMine && Line->Mood == ERdtMood::Happy))
	{
		// Mukanya tidak bisa bohong, juga selagi orang lain yang bicara.
		Body->Mood = URdtBody::Scared;
	}
	else if (Body->Mood == URdtBody::Scared)
	{
		Body->Mood = int32(ERdtMood::Calm);
	}
	Body->Startle = FallTime > 0.55 || GetCharacterMovement()->Velocity.Z < -420.0 ? 0.35f : Body->Startle - DeltaTime;
	Body->TickFace(DeltaTime);

	// Rambut ikut merasakan ucapannya, dan melonjak kecil di tiap suku kata.
	float Feeling = 0.0f;
	if (Line)
	{
		const float Strength[] = {0.0f, -0.8f, 1.0f, 0.55f, -0.6f};
		Feeling = Strength[int32(Line->Mood)] * (bMine ? 1.0f : Line->Mood == ERdtMood::Surprised ? 0.5f : 0.0f);
	}
	Body->Perk = Feeling + (Body->IsMouthOpen() ? 0.3f : 0.0f);
	if (Body->Balance > 0.0f)
	{
		// Rambut yang tertindih rumah tidak bisa berdiri.
		Body->Perk = FMath::Min(Body->Perk, 1.0f - Body->Balance);
	}
	// Kalau kameranya terpaksa menempel, tokohnya memudar supaya layarnya tidak tertutup helm atau punggung.
	const APlayerController* Viewer = Cast<APlayerController>(GetController());
	const bool bOwnView = Viewer && Viewer->PlayerCameraManager && Viewer->GetViewTarget() == this;
	// Di gorong-gorong Damar melihat dari matanya sendiri: lengannya kelihatan, kepalanya tidak.
	const UHouseStateSubsystem* Now = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const bool bCrawls = Now->Beat == EStoryBeat::Gorong, bEyes = bCrawls && !Now->bScene && Now->Damar.Get() == this;
	if (Body->IsBoneHiddenByName(TEXT("head")) != bEyes)
	{
		bEyes ? Body->HideBoneByName(TEXT("head"), PBO_None) : Body->UnHideBoneByName(TEXT("head"));
	}
	Body->SetPresence(bOwnView && !bCrawls ? float(FMath::SmoothStep(75.0, 135.0, FVector::Dist(Viewer->PlayerCameraManager->GetCameraLocation(), URdtBody::GetHeadCentre(*Body)))) : 1.0f);
	const UCharacterMovementComponent* Movement = GetCharacterMovement();
	// Diukur dari kaki yang menapak: makin kencang larinya, makin tertinggal langkah animasinya. Tools/periksa_gerak.py mengukurnya lagi.
	const double Pace = Movement->Velocity.Size2D();
	Body->GlobalAnimRateScale = Movement->IsMovingOnGround() && Pace > 20.0 ? BodyStride * float(1.0 + 0.0009 * (FMath::Clamp(Pace, 200.0, 460.0) - 350.0)) : 1.0f;
	constexpr double EdgeGrace = 0.14;
	EdgeTime = Movement->IsMovingOnGround() ? EdgeGrace : EdgeTime - DeltaTime;
	JumpWish -= DeltaTime;
	PressAge += DeltaTime;
	if (JumpWish > 0.0 && CanJump())
	{
		Jump();
	}
	TickOut(DeltaTime);
	TickBounce(DeltaTime);
	TickActing(Line, bMine, DeltaTime);
}

FVector ARdtCharacter::NearHead(const FVector& Offset) const
{
	return GetMesh()->GetComponentTransform().InverseTransformPosition(URdtBody::GetHeadCentre(*GetMesh())) + Offset;
}

void ARdtCharacter::HoldChin(FRdtActing& Acting, int32 Hand) const
{
	// Kepalan longgar di bawah dagu, lengan bawahnya tegak di depan dada.
	const double Way = Hand ? -1.0 : 1.0;
	Acting.Press(Hand, NearHead(FVector(Way * 5.0, 20.0, -23.0)), FVector(-Way * 0.42, 0.12, 0.9), FVector(-Way * 0.25, -0.95, 0.0), 0.8);
}

void ARdtCharacter::PressJump()
{
	JumpWish = 0.13;
	PressAge = 0.0;
	if (CanJump())
	{
		Jump();
	}
}

bool ARdtCharacter::CanJumpInternal_Implementation() const
{
	return Super::CanJumpInternal_Implementation() || (EdgeTime > 0.0 && GetCharacterMovement()->IsFalling());
}

void ARdtCharacter::OnJumped_Implementation()
{
	Super::OnJumped_Implementation();
	JumpWish = EdgeTime = 0.0;
	RdtAsset::Play(this, TEXT("lompat_") + Who, 0.55f, FMath::FRandRange(0.94f, 1.08f));
}

void ARdtCharacter::Landed(const FHitResult& Hit)
{
	Super::Landed(Hit);
	const float Hard = FMath::Clamp(float(-GetCharacterMovement()->Velocity.Z) / 500.0f, 0.0f, 1.0f);
	if (Hard > 0.25f)
	{
		RdtAsset::Play(this, TEXT("mendarat"), 0.25f + 0.5f * Hard, FMath::FRandRange(0.92f, 1.08f));
		PlayStep(1.0f);
		RdtPad::Rumble(this, 0.15f + 0.4f * Hard, 0.1f + 0.1f * Hard);
		if (Hard > 0.9f)
		{
			// Jatuh dari tempat tinggi: perutnya memantul.
			RdtAsset::Play(this, TEXT("boing"), 0.45f, Who == TEXT("damar") ? 0.8f : 1.15f);
		}
		ARdtPuffs::Dust(GetWorld(), GetActorLocation() - FVector(0.0, 0.0, 92.0), FVector(26.0, 26.0, 4.0), 5, 12.0f, 45.0f);
		if (UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>(); IsA<AKiranaCharacter>() && !House->bTiny)
		{
			// Yang di dalam mendarat, yang di luar terlonjak.
			House->ThumpAge = 0.0;
			House->ThumpHard = Hard;
		}
	}
}

void ARdtCharacter::TickActing(const FRdtLine* Line, bool bMine, float DeltaTime)
{
	URdtBody* Body = GetBody();
	const UCharacterMovementComponent* Movement = GetCharacterMovement();
	FRdtActing& Acting = Body->Acting;
	Acting = FRdtActing();

	// Badan tertinggal saat mulai berlari dan terdorong saat berhenti. Belok berarti condong ke dalam tikungan.
	const FVector Velocity = Movement->Velocity * FVector(1.0, 1.0, 0.0);
	const FVector Change = (Velocity - LastVelocity) / FMath::Max(DeltaTime, 0.004f);
	LastVelocity = Velocity;
	const FVector Local = GetActorTransform().InverseTransformVectorNoScale(Change).GetClampedToMaxSize(2400.0);
	Push = RdtMath::Ease(Push, FVector2D(Local.X, -Local.Y), DeltaTime, 11.0f);
	const double Pace = Velocity.Size() / WalkSpeed;
	Acting.Lean = FVector2D(3.5 * Pace + Push.X * 0.0052, Push.Y * 0.0060);

	const bool bFalling = Movement->IsFalling();
	Acting.bPlant = Movement->IsMovingOnGround() && Out == EOut::None;
	FallTime = bFalling ? FallTime + DeltaTime : 0.0;
	if (bFalling && (FallTime > 0.55 || Movement->Velocity.Z < -420.0))
	{
		Acting.Flail = 1.0f;
		Acting.Kick = 1.0f;
	}

	// Bicara dengan seluruh badan, dan lawan bicaranya menoleh.
	if (Line)
	{
		const double Beat = Body->IsMouthOpen() ? 1.0 : 0.0;
		const FVector2D Feeling[] = {FVector2D(0.0, 0.0), FVector2D(9.0, 0.0), FVector2D(-8.0, 0.0), FVector2D(-2.0, 3.0), FVector2D(6.0, 0.0)};
		if (bMine)
		{
			Acting.Lean += Feeling[int32(Line->Mood)] + FVector2D(3.0 * Beat, 0.0);
			Acting.Crouch += 1.6f * Beat;
		}
		else if (Line->Mood == ERdtMood::Surprised)
		{
			Acting.Lean.X -= 4.0;
		}
	}

	for (int32 Side = 0; Side < 2; ++Side)
	{
		if (Body->bStepped[Side] && Movement->IsMovingOnGround() && Pace > 0.12)
		{
			PlayStep(FMath::Clamp(float(Pace), 0.35f, 1.0f));
		}
	}

	// Berdiri pun tidak pernah diam: berat badan pindah kaki, napas, dan mata yang melirik ke sana kemari.
	const double Still = bFalling ? 0.0 : FMath::Clamp(1.0 - Pace * 5.0, 0.0, 1.0);
	StillTime += DeltaTime;
	if (StillTime > NextStance)
	{
		// Tumpuannya pindah kaki, lalu betah di situ beberapa detik. Bukan berayun seperti bandul.
		NextStance = StillTime + FMath::FRandRange(2.6, 7.0);
		Stance = (Stance > 0.0 ? -1.0 : 1.0) * FMath::FRandRange(0.45, 1.0);
	}
	const double Drift = FMath::PerlinNoise1D(float(StillTime * 0.55)), Tilt = FMath::PerlinNoise1D(float(StillTime * 0.4 + 40.0));
	Acting.Shift = float(4.2 * Stance * Still);
	Acting.Lean.Y += (1.6 * Drift - 0.5 * Stance) * Still;
	Acting.Lean.X += 1.7 * Tilt * Still;
	Acting.Crouch += float((0.7 + 0.5 * FMath::Abs(Stance)) * Still);
	Acting.Effort = float(FMath::Clamp(Pace * 0.75 + (bFalling ? 0.3 : 0.0) + (Wet > 0.0 ? 0.25 : 0.0), 0.0, 1.0));
	if (StillTime > NextGlance)
	{
		NextGlance = StillTime + FMath::FRandRange(0.9, 2.6);
		Glance = FMath::RandRange(0, 2) == 0 ? FVector2D::ZeroVector : FVector2D(FMath::FRandRange(-34.0, 34.0), FMath::FRandRange(-20.0, 45.0));
	}
	if (Still > 0.5 && !Line)
	{
		Acting.Gaze = GetActorLocation() + GetActorForwardVector().RotateAngleAxis(Glance.X, FVector::UpVector) * 260.0 + FVector(0.0, 0.0, 40.0 + Glance.Y);
	}
	else if (Line && !bMine)
	{
		// Mendengarkan: mengangguk-angguk kecil.
		Acting.Lean.X += 2.2 * FMath::Max(0.0, FMath::Sin(StillTime * 5.2)) * Still;
	}

	Act(Acting, DeltaTime);
	if (Out != EOut::None)
	{
		ActOut(Acting);
		Body->TickActing(DeltaTime);
		return;
	}
	if (Wet > 0.0 && Pace < 0.25)
	{
		// Menggigil kalau berhenti: badannya bergetar halus datang dan pergi, bahunya menguncup.
		const double Cold = FMath::Min(1.0, Wet / 12.0) * FMath::Square(FMath::Sin(Wet * 0.9));
		Acting.Lean += FVector2D(3.0 + 0.9 * FMath::Sin(Wet * 71.0), 0.9 * FMath::Sin(Wet * 83.0)) * Cold;
		Acting.Crouch += float(2.2 * Cold);
	}
	if (Watch.IsSet())
	{
		Acting.Gaze = *Watch;
	}
	if (Pose.IsSet())
	{
		Strike(Acting);
		Body->TickActing(DeltaTime);
		return;
	}

	const bool bBusy = Acting.Sit > 0.0f || Pace > 0.03 || bFalling || Body->bTalking || Acting.Flail > 0.0f || Acting.Crouch > 6.0f;
	IdleTime = bBusy ? 0.0 : IdleTime + DeltaTime;
	if (bBusy)
	{
		FidgetTime = -1.0;
		NextFidget = 2.2;
	}
	else if (FidgetTime < 0.0 && IdleTime > NextFidget)
	{
		FidgetTime = 0.0;
		++FidgetKind;
	}
	if (FidgetTime >= 0.0)
	{
		FidgetTime += DeltaTime;
		Fidget(Acting, FidgetKind, FidgetTime);
		if (FidgetTime > 1.9)
		{
			FidgetTime = -1.0;
			NextFidget = IdleTime + FMath::FRandRange(3.0, 6.5);
		}
	}
	Body->TickActing(DeltaTime);
}

bool ARdtCharacter::IsOnGround() const
{
	return GetCharacterMovement()->IsMovingOnGround();
}

FVector ARdtCharacter::PullIn(const FVector& Focus, const FVector& Wanted, float DeltaTime, bool bOnlyInside)
{
	FHitResult Struck;
	FCollisionQueryParams Query;
	Query.AddIgnoredActor(this);
	if (const AHouseCarried* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>()->House.Get())
	{
		Query.AddIgnoredActor(House);
	}
	// Di tempat lapang, batang pohon yang lewat di antara kamera dan tokohnya dibiarkan. Yang dihindari hanya kamera yang masuk ke dalam benda.
	const bool bFree = bOnlyInside && !GetWorld()->OverlapBlockingTestByChannel(Wanted, FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(20.0f), Query);
	bool bBlocked = !bFree && GetWorld()->SweepSingleByChannel(Struck, Focus, Wanted, FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(16.0f), Query);
	if (bBlocked && Struck.bStartPenetrating && Struck.Component.IsValid() && Struck.Component->ComponentHasTag(TEXT("IsiBangunan")))
	{
		// Tokohnya sendiri naik ke dalam bangunannya, jadi kameranya boleh ikut masuk.
		Query.AddIgnoredComponent(Struck.Component.Get());
		bBlocked = GetWorld()->SweepSingleByChannel(Struck, Focus, Wanted, FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(16.0f), Query);
	}
	// Bangunan bukan batang pohon: dari balik pos ronda, layarnya penuh balok dan tokohnya tidak kelihatan.
	for (int32 Layer = 0; bFree && Layer < 6 && !bBlocked && GetWorld()->SweepSingleByChannel(Struck, Focus, Wanted, FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(16.0f), Query); ++Layer)
	{
		bBlocked = !Struck.bStartPenetrating && Struck.Component.IsValid() && Struck.Component->ComponentHasTag(TEXT("IsiBangunan"));
		Query.AddIgnoredComponent(Struck.Component.Get());
	}
	// Celengan sebesar rumah juga bukan batang pohon. Kalau seluruh badan Kirana tertutup, kameranya maju ke depan benda yang menutupinya.
	BuriedTime = bFree && !bBlocked && Who == TEXT("kirana") && IsBuried(Focus, Wanted) ? BuriedTime + DeltaTime : 0.0;
	if (BuriedTime > 0.12)
	{
		FCollisionQueryParams Plain;
		Plain.AddIgnoredActor(this);
		bBlocked = GetWorld()->SweepSingleByChannel(Struck, Focus, Wanted, FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(16.0f), Plain) && !Struck.bStartPenetrating;
	}
	const double Free = bBlocked ? FMath::Max(0.12, double(Struck.Time)) : 1.0;
	// Mendekat seketika supaya tidak menembus dinding, menjauh pelan supaya tidak berdenyut.
	CameraReach = Free < CameraReach ? Free : RdtMath::Ease(CameraReach, Free, double(DeltaTime), 4.0);
	return FMath::Lerp(Focus, Wanted, CameraReach);
}

bool ARdtCharacter::IsBuried(const FVector& Focus, const FVector& Eye) const
{
	FCollisionQueryParams Query;
	Query.AddIgnoredActor(this);
	const FVector Side = FVector::CrossProduct(FVector::UpVector, Focus - Eye).GetSafeNormal() * 30.0;
	for (const FVector& Spot : {Focus, Focus + Side, Focus - Side, Focus + FVector(0.0, 0.0, 35.0), Focus - FVector(0.0, 0.0, 95.0)})
	{
		if (!GetWorld()->LineTraceTestByChannel(Eye, Spot, ECC_Visibility, Query))
		{
			return false;
		}
	}
	return true;
}

double ARdtCharacter::GetHip() const
{
	return GetMesh()->GetSkeletalMeshAsset()->GetComposedRefPoseMatrix(TEXT("thigh_l")).GetOrigin().Z * BodySize;
}

void ARdtCharacter::Strike(FRdtActing& Acting)
{
	const bool bStage = bPalm && Who == TEXT("damar");
	// Tangan kanan Damar sedang dipakai, jadi gayanya memakai tangan kiri.
	const double Side = bStage ? -1.0 : PartnerSide;
	Acting.Straddle = 2.0f;
	Acting.Gaze.Reset();
	if (bTumbles)
	{
		Acting.Flail = 0.8f;
		Acting.Kick = 0.9f;
		return;
	}
	if (FMath::Abs(Shuffle) > 0.05)
	{
		// Melangkah menyamping di pinggir rumah: kaki membuka dan merapat, tangan menjaga imbang.
		const double Pace = GetWorld()->GetTimeSeconds() * 11.0;
		Acting.Straddle = float(3.0 + 6.0 * FMath::Square(FMath::Sin(Pace)) * FMath::Abs(Shuffle));
		Acting.Crouch = float(3.0 + 3.0 * FMath::Square(FMath::Cos(Pace)));
		Acting.Lean.Y += 9.0 * Shuffle;
		Acting.Hands[0] = FVector(48.0, 6.0, 86.0 + 5.0 * FMath::Sin(Pace));
		Acting.Hands[1] = FVector(-48.0, 6.0, 86.0 - 5.0 * FMath::Sin(Pace));
		return;
	}
	switch (*Pose)
	{
	case EPose::Peace:
		if (Who == TEXT("damar"))
		{
			// Telapak menghadap ke depan di samping pipi, dua jarinya membentuk V.
			const int32 Hand = Side > 0.0 ? 1 : 0;
			Acting.Press(Hand, NearHead(FVector(-Side * 31.0, 17.0, -6.0)), FVector(-Side * 0.22, 0.0, 1.0), FVector(0.0, 1.0, 0.0), 0.92);
			Acting.Grips[Hand]->bVee = true;
		}
		else
		{
			Acting.Hands[Side > 0.0 ? 1 : 0] = NearHead(FVector(Side > 0.0 ? -31.0 : 31.0, 15.0, -3.0));
		}
		Acting.Lean.Y -= 5.0 * Side;
		break;
	case EPose::Rangkul:
		// Lengan di sisi saudaranya melingkar ke bahunya, badan ikut merapat.
		Acting.Hands[Side > 0.0 ? 0 : 1] = FVector(Side * 52.0, 6.0, Who == TEXT("damar") ? 84.0 : 92.0);
		Acting.Lean.Y += 9.0 * Side;
		break;
	case EPose::Lompat:
		Acting.Hands[0] = NearHead(FVector(36.0, 6.0, 24.0));
		Acting.Hands[1] = NearHead(FVector(-36.0, 6.0, 24.0));
		Acting.Kick = IsOnGround() ? 0.0f : 1.0f;
		break;
	case EPose::Ngambek:
		if (Who == TEXT("damar"))
		{
			// Bersedekap dan membuang muka: tangan kanan menempel di lengan atas kiri, tangan kiri terselip di bawah lengan kanan.
			Acting.Press(1, FVector(18.0, 27.0, 85.0), FVector(0.93, -0.36, 0.08), FVector(-0.36, -0.93, 0.0), 0.32);
			Acting.Press(0, FVector(-18.0, 28.0, 70.0), FVector(-0.93, -0.36, 0.12), FVector(0.36, -0.93, 0.0), 0.32);
		}
		else
		{
			// Tangan Kirana terlalu pendek untuk bersedekap di atas sweternya. Ia mengepal lurus ke bawah, dan sesekali mengentak.
			const double Stomp = FMath::Square(FMath::Max(0.0, FMath::Sin(StillTime * 2.6)));
			Acting.Hands[0] = FVector(53.0, -9.0, 47.0 - 3.0 * Stomp);
			Acting.Hands[1] = FVector(-53.0, -9.0, 47.0 - 3.0 * Stomp);
			Acting.Crouch = float(3.5 * Stomp);
		}
		Acting.Lean += FVector2D(-7.0, -7.0 * Side);
		Acting.Gaze = GetActorLocation() + (GetActorForwardVector() - GetActorRightVector() * Side * -1.1) * 200.0 + FVector(0.0, 0.0, 95.0);
		break;
	case EPose::Heboh:
		Acting.Flail = 1.0f;
		Acting.Crouch = 6.0f + 5.0f * float(FMath::Sin(StillTime * 12.0));
		Acting.Lean.X += 8.0;
		break;
	default:
		// Tangan di dagu, badan serong.
		if (Who == TEXT("damar"))
		{
			HoldChin(Acting, Side > 0.0 ? 0 : 1);
		}
		else
		{
			// Lengan sweternya kebesaran, jadi ujungnya disandarkan di bawah pipi supaya mulutnya tetap kelihatan.
			Acting.Hands[Side > 0.0 ? 0 : 1] = NearHead(FVector(Side * 17.0, 25.0, -29.0));
		}
		Acting.Lean += FVector2D(-6.0, 7.0 * Side);
		Acting.Crouch = 3.0f;
		break;
	}
	if (bStage)
	{
		// Telapak kanannya menjadi panggung. Kepalanya tetap menengok ke sana kecuali sedang ngambek.
		if (*Pose == EPose::Keren)
		{
			HoldChin(Acting, 0);
		}
		else if (*Pose == EPose::Ngambek)
		{
			Acting.Grips[0].Reset();
			Acting.Hands[0] = FVector(24.0, 4.0, 70.0);
		}
		const FVector Palm(-34.0 + PalmShift.X, 44.0, 98.0 + PalmShift.Y + 0.8 * FMath::Sin(StillTime * 2.0));
		Acting.Press(1, Palm, FVector(-0.25, 1.0, 0.1), FVector(0.0, 0.0, 1.0), 0.12);
		if (*Pose != EPose::Ngambek)
		{
			Acting.Gaze = GetMesh()->GetComponentTransform().TransformPosition(Palm + FVector(0.0, 0.0, 20.0));
		}
	}
}

void ARdtCharacter::TickBounce(float DeltaTime)
{
	const UCharacterMovementComponent* Movement = GetCharacterMovement();
	const bool bFalling = Movement->IsFalling();
	if (!bFalling && LastFall < -60.0f)
	{
		StretchSpeed += LastFall * 0.009f;
	}
	LastFall = bFalling ? float(Movement->Velocity.Z) : 0.0f;
	const float Aim = bFalling ? FMath::Clamp(FMath::Abs(LastFall) / 3300.0f, 0.0f, 0.10f) : 0.0f;
	RdtMath::Spring(Stretch, StretchSpeed, Aim, 260.0, 13.0, FMath::Clamp(double(DeltaTime), 0.001, 0.1));
	Stretch = FMath::Clamp(Stretch, -0.24f, 0.16f);
	const double Wide = 1.0 / FMath::Sqrt(1.0 + Stretch);
	const double Spread = FMath::Lerp(Wide, 1.6 + 0.05 * FMath::Sin(OutTime * 26.0), Flat);
	GetMesh()->SetRelativeScale3D(FVector(Spread, Spread, FMath::Lerp(1.0 + Stretch, 0.09, Flat)) * BodySize);
}

URdtBody* ARdtCharacter::GetBody() const
{
	return CastChecked<URdtBody>(GetMesh());
}

void ARdtCharacter::UseBody(const TCHAR* MeshPath, double Size, float Stride)
{
	BodyPath = MeshPath;
	BodySize = Size;
	BodyStride = Stride;
	// Kedua tokoh tidak bernapas dan bergoyang seirama.
	StillTime = 4.0 + 40.0 * (Size - 1.0);
	// Titik nol badannya di telapak kaki, jadi kakinya tetap menapak seberapa pun ukurannya.
	GetMesh()->SetRelativeScale3D(FVector(Size));
	// Badan ini ditiru di dunia lain, jadi posenya harus selalu dihitung walau tidak terlihat.
	GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	GetMesh()->SetRelativeLocationAndRotation(FVector(0.0, 0.0, -96.0), FRotator(0.0, -90.0, 0.0));
}

void ARdtCharacter::PostInitializeComponents()
{
	// Dimuat saat tokoh muncul, bukan di konstruktor. Apa pun yang dimuat konstruktor dikunci mesin selama editor hidup,
	// sehingga bahan tokoh tidak bisa lagi dibangun ulang oleh Tools/unreal/bahan.py.
	GetMesh()->SetSkeletalMeshAsset(LoadObject<USkeletalMesh>(nullptr, *BodyPath));
	GetMesh()->SetAnimInstanceClass(LoadClass<UAnimInstance>(nullptr, TEXT("/Game/Characters/Mannequins/Anims/Unarmed/ABP_Unarmed.ABP_Unarmed_C")));
	Super::PostInitializeComponents();
}

void ARdtCharacter::MoveByCamera(FVector2D Move)
{
	const FRotator Yaw(0.0, GetControlRotation().Yaw, 0.0);
	AddMovementInput(Yaw.RotateVector(FVector(Move.Y, Move.X, 0.0)));
}

void ARdtCharacter::Drift(const FRdtInput& Input)
{
	if (AController* Owning = GetController(); Owning && Input.Drift != 0.0 && GetVelocity().Size2D() > 60.0)
	{
		FRotator View = Owning->GetControlRotation();
		View.Yaw += Input.Drift;
		Owning->SetControlRotation(View);
	}
}

void ARdtCharacter::ApplyInput(const FRdtInput& Input, float DeltaTime)
{
	if (ARdtGameMode* Game = GetWorld()->GetAuthGameMode<ARdtGameMode>())
	{
		Game->NoteEffort(*this, Input, DeltaTime);
	}
	if (AController* Owning = GetController())
	{
		FRotator View = Owning->GetControlRotation();
		View.Yaw += Input.Look.X;
		View.Pitch = FMath::Clamp(FRotator::NormalizeAxis(View.Pitch) + Input.Look.Y, -65.0, 5.0);
		Owning->SetControlRotation(View);
	}
}

ADamarCharacter::ADamarCharacter(const FObjectInitializer& Initializer)
	: Super(Initializer)
{
	Who = TEXT("damar");
	UseBody(TEXT("/Game/Tokoh/SK_Damar.SK_Damar"), DamarSize, 1.01f);
	// Atas gelungan batik di ubun-ubun: baris SUNGGI dari Tools/buat_tokoh.py.
	GetBody()->CrownRest = FVector(0.0, 1.3, 157.0);
	GetBody()->ArmSpread = 15.0f;
	// Ukurannya dari fungsi fridge di Tools/buat_tokoh.py, ditambah perut dan jariknya.
	FRdtTorso& Torso = GetBody()->Torso;
	Torso.Box = FVector(0.0, 1.6, 76.0);
	Torso.Half = FVector(28.4, 18.4, 32.0);
	Torso.Round = 13.0;
	Torso.Balls.Add({FVector(0.0, 9.0, 72.0), FVector(22.0, 14.6, 18.0)});
	Torso.Upper = 6.2;
	Torso.Fore = 6.4;
	Torso.Hand = 5.4;
	GetBody()->Waddle = 0.75f;
}

void ADamarCharacter::BeginPlay()
{
	Super::BeginPlay();
	GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Damar = this;
}

void ADamarCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	const UHouseStateSubsystem* State = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	if (const UPrimitiveComponent* Under = GetMovementBase(); Under && State->HouseSize < 0.2 && Under->GetOwner() == State->House.Get())
	{
		// Loncat ke atas rumah adiknya: langsung meloncat turun lagi, ke arah menjauh.
		FVector Away = (GetActorLocation() - Under->GetOwner()->GetActorLocation()).GetSafeNormal2D();
		Away = Away.IsNearlyZero() ? -GetActorForwardVector() : Away;
		LaunchCharacter(Away * 230.0 + FVector(0.0, 0.0, 190.0), true, true);
	}
	Tremble(DeltaTime);
	GetBody()->TickLoose(DeltaTime);
}

void ADamarCharacter::Tremble(float DeltaTime)
{
	UHouseStateSubsystem* State = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	State->Quake = RdtMath::Ease(State->Quake, 0.0, DeltaTime, 5.5);
	const FOyenSim& Cat = State->Memories.Oyen;
	const bool bNear = State->Beat == EStoryBeat::Bos || (State->Beat == EStoryBeat::Kecil && !State->bTiny && Cat.bRoused);
	const double Far = FVector2D::Distance(Cat.Pos, FVector2D(GetActorLocation()));
	const double Wanted = bNear && Cat.IsScary() ? FMath::Clamp(1.25 - Far / 1000.0, 0.35, 1.0) * FMath::Clamp((Cat.Size - 1.0) * 0.9, 0.4, 1.0) : 0.0;
	// Takutnya datang seketika, perginya pelan-pelan.
	Fear = RdtMath::Ease(Fear, Wanted, DeltaTime, Wanted > Fear ? 7.0 : 0.9);
	HeartLeft -= DeltaTime;
	if (Fear > 0.35 && HeartLeft <= 0.0)
	{
		HeartLeft = FMath::Lerp(1.15, 0.52, Fear);
		RdtAsset::Play(this, TEXT("jantung"), float(0.20 + 0.35 * Fear));
		RdtPad::Rumble(this, float(0.10 + 0.10 * Fear), 0.06f);
	}
}

bool ADamarCharacter::IsFleeing() const
{
	const UHouseStateSubsystem* State = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FOyenSim& Cat = State->Memories.Oyen;
	return State->bCarried && !State->bScene && Cat.IsHunting() && (State->Beat == EStoryBeat::Bos || Cat.bYard);
}

void ADamarCharacter::TurnToFlight(const FVector2D& Look, float DeltaTime)
{
	const FOyenSim& Cat = GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Memories.Oyen;
	const FVector Gap = FVector(Cat.Pos, 0.0) - FVector(FVector2D(GetActorLocation()), 0.0);
	const bool bSide = IsFleeing() && Cat.Mood <= EOyen::Hooked && Gap.Size() < 1000.0 && Out == EOut::None && PeekAlpha < 0.2f;
	FlightView = FMath::FInterpConstantTo(FlightView, bSide ? 1.0f : 0.0f, DeltaTime, 1.2f);
	FlightShift = RdtMath::Ease(FlightShift, bSide ? Gap.GetClampedToMaxSize(460.0) * 0.36 : FVector::ZeroVector, DeltaTime, 3.0);
	if (!bSide || !Look.IsNearlyZero() || !Controller || Gap.Size() < 60.0)
	{
		return;
	}
	// Berlari ke samping layar dengan Oyen di belakangnya: jarak dan ancang-ancangnya kelihatan. Sisinya yang terdekat dengan pandangan sekarang, dan putarannya pelan supaya tidak memusingkan.
	FRotator View = Controller->GetControlRotation();
	const double Toward = Gap.Rotation().Yaw;
	const double Left = FRotator::NormalizeAxis(Toward + 112.0 - View.Yaw), Right = FRotator::NormalizeAxis(Toward - 112.0 - View.Yaw);
	const double Miss = FMath::Abs(Left) < FMath::Abs(Right) ? Left : Right;
	const double Far = FMath::Max(0.0, FMath::Abs(Miss) - 18.0);
	View.Yaw += FMath::Sign(Miss) * FMath::Min(Far, FMath::Min(72.0, Far * 2.2) * DeltaTime);
	View.Pitch = RdtMath::Ease(FRotator::NormalizeAxis(View.Pitch), -21.0, DeltaTime, 1.4);
	Controller->SetControlRotation(View);
}

void ADamarCharacter::Act(FRdtActing& Acting, float DeltaTime)
{
	const UHouseStateSubsystem* State = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const AHouseCarried* House = State->House.Get();
	if (!House)
	{
		return;
	}
	const FVector Home = House->Tilted->GetComponentLocation();
	const FRdtMemories& Toys = State->Memories;
	if (Toys.Toy != EToy::None)
	{
		Acting.Crouch = 0.0f;
		Acting.Straddle = 0.0f;
		Acting.Lean = FVector2D::ZeroVector;
		if (ToyAge < SettleDown)
		{
			// Membungkuk sambil menurunkan rumah.
			const double Low = FMath::Clamp((ToyAge - SettleNear) / (SettleDown - SettleNear), 0.0, 1.0);
			Acting.Lean.X = 15.0 * FMath::SmoothStep(0.2, 0.9, Low);
			Acting.Crouch = 9.0f * float(FMath::SmoothStep(0.3, 0.9, Low));
			Acting.Straddle = 4.0f;
			Acting.Gaze = Home;
			LastStand = GetActorLocation();
			return;
		}
		Acting.bFloat = Toys.Toy != EToy::Well;
		if (Toys.Toy == EToy::Swing)
		{
			// Badan condong ke arah dorongan. Menahan berarti menjejak dan menarik ke arah sebaliknya.
			SwingLean = RdtMath::Ease(SwingLean, Toys.bBrace ? -0.8 * Toys.Swing.Angle / FSwingSim::MaxAngle : Toys.Push * 0.7 + Toys.Swing.Speed / 60.0, double(DeltaTime), 8.0);
			Acting.Sit = 1.0f;
			Acting.Pedal = 0.0f;
			Acting.Lean = FVector2D(9.0, -13.0 * SwingLean);
			Acting.Gaze = Home;
			StepAlong(Acting, DeltaTime);
		}
		else if (Toys.Toy == EToy::Bike)
		{
			const ARdtGarden* Garden = ARdtGarden::Find(GetWorld());
			Acting.Sit = 1.0f;
			Acting.Pedal = 1.0f;
			Acting.Crank = Garden ? Garden->GetCrankAngle() : 0.0;
			Acting.Lean = FVector2D(15.0 + 4.0 * Toys.Rail.Power, 3.0 * Toys.Rail.Power * FMath::Sin(Acting.Crank));
			for (int32 Side = 0; Side < 2 && Garden; ++Side)
			{
				// Pedalnya di bawah bantalan jari kaki, jadi pergelangannya sedikit di belakang dan di atasnya.
				Acting.Feet[Side] = GetMesh()->GetComponentTransform().InverseTransformPosition(Garden->GetPedal(Side == 1)) + FVector(Side ? -3.0 : 3.0, -7.0, 9.4);
			}
		}
		else
		{
			// Seluruh badan ikut menarik engkol.
			const double Turn = Toys.Well.Turns * UE_DOUBLE_TWO_PI;
			Acting.Lean.X = 9.0 + 9.0 * FMath::Sin(Turn) * FMath::Min(1.0, Toys.Well.Spin);
			Acting.Crouch = 5.0f - 5.0f * float(FMath::Cos(Turn) * FMath::Min(1.0, Toys.Well.Spin));
			Acting.Straddle = 5.0f;
		}
		return;
	}
	SwatTime += DeltaTime;
	if (SwatTime < 0.42 && !bAirborne)
	{
		// Ayunan pendek: mengangkat, lalu menghantam di tengah gerakan.
		const FVector Local = GetMesh()->GetComponentTransform().InverseTransformPosition(SwatSpot);
		const double Swing = FMath::Sin(FMath::Clamp(SwatTime / 0.42, 0.0, 1.0) * UE_DOUBLE_PI);
		Acting.Press(1, FMath::Lerp(FVector(-34.0, 12.0, 112.0), FVector(Local.X * 0.6, FMath::Min(Local.Y, 70.0), 114.0), Swing), FVector(0.0, 0.25, 1.0), FVector(0.0, 1.0, -0.2), 0.12);
		Acting.Lean.X += 9.0 * Swing;
		if (State->IsLoose())
		{
			return;
		}
	}
	if (bAirborne)
	{
		// Kakinya menendang-nendang udara, badannya tertinggal di belakang ayunan balon.
		const double Time = GetWorld()->GetTimeSeconds();
		Acting.Crouch = 0.0f;
		Acting.Straddle = 2.0f;
		Acting.Flail = 0.0f;
		Acting.bFloat = true;
		Acting.Kick = 0.55f + 0.2f * float(FMath::Sin(Time * 1.7));
		Acting.Lean = FVector2D(-7.0 + 3.0 * FMath::Sin(Time * 1.3), -State->Balloon.SideSpeed * 0.055);
		Acting.Gaze = GetActorLocation() + (GetActorForwardVector() + FVector(0.0, 0.0, State->Balloon.Crow == FBalloonSim::ECrow::Away ? -0.25 : 0.9)) * 300.0;
		return;
	}
	if (ActShove(Acting) || ActSlope(Acting) || ActHaul(Acting) || ActSwapped(Acting, DeltaTime) || ActInConfluence(Acting, DeltaTime) || ActInGutter(Acting, DeltaTime) || ActInCave(Acting, DeltaTime) || ActInTitip(Acting, DeltaTime))
	{
		return;
	}
	if (State->Mend.bParked && ActFree(Acting, DeltaTime))
	{
		return;
	}
	NudgeTime += DeltaTime;
	if (NudgeTime < 1.1 && GetVelocity().Size2D() < 60.0)
	{
		const double In = FMath::SmoothStep(0.0, 0.25, NudgeTime) * (1.0 - FMath::SmoothStep(0.8, 1.1, NudgeTime));
		const FRotator Toward(0.0, (NudgeSpot - GetActorLocation()).Rotation().Yaw, 0.0);
		SetActorRotation(FMath::RInterpConstantTo(GetActorRotation(), Toward, DeltaTime, 420.0f));
		Acting.Crouch += 13.0f * float(In);
		Acting.Straddle += 4.0f * float(In);
		Acting.Lean += FVector2D(13.0, 4.0 * FMath::Sin(NudgeTime * 9.0)) * In;
		Acting.Gaze = NudgeSpot;
	}
	if (State->bCarried)
	{
		if (State->Beat == EStoryBeat::Bos && Toys.Oyen.IsClinging())
		{
			// Oleng karena rumahnya diguncang Oyen: kaki membuka, lutut menekuk, dan badan ditarik ke sisi yang ditahan.
			const double Lean = Toys.Oyen.Lean;
			Acting.Lean.Y -= 17.0 * Lean - 6.0 * Toys.Steer;
			Acting.Lean.X += 7.0;
			Acting.Straddle += 7.0f + 5.0f * float(FMath::Abs(Lean));
			Acting.Crouch += 5.0f + 6.0f * float(FMath::Abs(Lean));
		}
		if (FMath::Abs(Burden) > 0.02)
		{
			// Ditindih berat sebelah: lutut menekuk dalam, pinggul masuk ke bawah sisi yang berat, badan condong ke sisi lain sebagai imbangan, dan seluruhnya gemetar menahan.
			const double Age = GetWorld()->GetTimeSeconds(), Strain = FMath::Max(0.0, Burden);
			const bool bDragged = Toys.Oyen.Mood == EOyen::Hooked;
			Acting.Crouch += float((bDragged ? 11.0 : 17.0) * Burden + 0.8 * Strain * FMath::Sin(Age * 41.0));
			Acting.Lean.X += (bDragged ? 20.0 : 9.0) * Burden;
			Acting.Lean.Y += 11.0 * BurdenSide * Burden + 0.9 * Strain * FMath::Sin(Age * 36.0);
			Acting.Shift = float(-9.0 * BurdenSide * Burden);
			Acting.Straddle += 5.0f * float(Strain);
			Acting.Effort = FMath::Max(Acting.Effort, float(0.95 * FMath::Min(1.0, Strain * 1.6)));
		}
		if (Fear > 0.02)
		{
			// Lutut lemas, badan menciut menjauhi Oyen, gemetar halus, dan matanya tidak berani lepas darinya.
			const double Age = GetWorld()->GetTimeSeconds();
			const double Shivers = Fear * (0.7 + 0.3 * FMath::Sin(Age * 2.7));
			const FVector Away = GetActorTransform().InverseTransformVectorNoScale(FVector(FVector2D(GetActorLocation()) - Toys.Oyen.Pos, 0.0).GetSafeNormal());
			const bool bRuns = GetVelocity().Size2D() > 120.0;
			Acting.Crouch += float((bRuns ? 2.0 : 7.5) * Fear + 1.0 * Shivers * FMath::Sin(Age * 39.0));
			Acting.Straddle += 3.0f * float(Fear);
			Acting.Lean += FVector2D(Away.X, -Away.Y) * (bRuns ? 3.0 : 7.0) * Fear + FVector2D(0.9 * FMath::Sin(Age * 43.0), 1.1 * FMath::Sin(Age * 37.0)) * Shivers;
			if (const ARdtGarden* Garden = ARdtGarden::Find(GetWorld()); Garden && Fear > 0.2)
			{
				Acting.Gaze = Garden->CatFace;
			}
		}
		// Ikut membuang badan ke arah miringnya rumah, seperti orang bermain gim balap.
		Acting.Lean += FVector2D(State->Tilt.Y * 0.16, -State->Tilt.X * 0.22);
		const float Hold = GetBody()->HoldAlpha;
		// Memangku beban di depan dada: badannya condong ke belakang, dagunya ditarik, dan kepalanya tidak masuk ke rumah.
		Acting.Lean.X -= 6.0 * FMath::Clamp(double(PeekAlpha), 0.0, 1.0);
		Acting.Straddle += 3.0f * Hold * FMath::Min(1.0f, float(State->Tilt.Size()) / 15.0f);
		if (PeekAlpha > 0.3f || State->Tilt.Size() > 3.0)
		{
			const ARdtTitip* Titip = ThrowView > 0.3f ? ARdtTitip::Find(GetWorld()) : nullptr;
			Acting.Gaze = Titip && Titip->WillSlide() ? Titip->GetLanding() : Fear > 0.2 && Acting.Gaze.IsSet() ? *Acting.Gaze : Home;
		}
	}
	else if (State->Beat <= EStoryBeat::Angkat)
	{
		// Bicara dengan adiknya di balik jendela, lalu mengikuti rumah yang mengecil.
		Acting.Gaze = Home + FVector(0.0, 0.0, 150.0 * State->HouseSize);
	}
}

void ADamarCharacter::BearCat(double Dt)
{
	UHouseStateSubsystem* State = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FOyenSim& Cat = State->Memories.Oyen;
	const bool bMine = State->Beat == EStoryBeat::Bos && State->bCarried && Out == EOut::None;
	double Want = 0.0;
	if (bMine && Cat.Mood == EOyen::Hooked)
	{
		Want = 0.55;
	}
	else if (bMine && Cat.IsClinging())
	{
		// Tersangkut: sentakannya menarik turun berulang-ulang. Merogoh: bobotnya menggantung di ambang jendela.
		Want = Cat.Mood == EOyen::Stuck ? 0.62 + 0.30 * FMath::Abs(FMath::Sin(GetWorld()->GetTimeSeconds() * 4.5)) : 0.58;
	}
	else if (bMine && Cat.Mood == EOyen::Ticklish)
	{
		Want = 0.25;
	}
	if (bMine && Cat.Mood != BurdenMood && BurdenMood == EOyen::Slamming)
	{
		// Cakarnya menghantam lantai di dalam. Hantaman itu sampai ke lutut Damar.
		BurdenSpeed += 7.0;
		ARdtPuffs::Dust(GetWorld(), GetActorLocation() - FVector(0.0, 0.0, 86.0), FVector(26.0, 26.0, 3.0), 8, 11.0f, 130.0f);
	}
	BurdenMood = Cat.Mood;
	RdtMath::Spring(Burden, BurdenSpeed, Want, 95.0, 10.0, FMath::Clamp(Dt, 0.001, 0.1));
	Burden = FMath::Clamp(Burden, -0.15, 1.35);
	BurdenSide = RdtMath::Ease(BurdenSide, FMath::Clamp(RdtGiant::WindowX[Cat.Window] / 330.0, -1.0, 1.0), Dt, 5.0);
}

void ADamarCharacter::Fidget(FRdtActing& Acting, int32 Kind, double Time)
{
	const double In = FMath::Clamp(FMath::Min(Time, 1.9 - Time) * 4.0, 0.0, 1.0);
	if (GetBody()->HoldAlpha > 0.5f)
	{
		if (Kind % 2)
		{
			// Rumahnya melorot: dijunjung ulang dengan dua hentakan kecil.
			Acting.Crouch += 7.0f * float(FMath::Max(0.0, FMath::Sin(Time * 7.5)) * In);
			if (Time < 0.02)
			{
				RdtAsset::Play(this, TEXT("gumam_") + Who, 0.35f);
			}
		}
		else
		{
			// Melongok ke atas, memastikan rumahnya masih ada.
			Acting.Gaze = GetActorLocation() + GetActorForwardVector() * 70.0 + FVector(0.0, 0.0, 190.0);
			Acting.Lean.Y += 4.0 * In * FMath::Sin(Time * 3.3);
		}
		return;
	}
	if (Kind % 2)
	{
		// Menggaruk perut yang mengintip dari bawah kausnya.
		Acting.Press(1, FVector(-6.0 + 2.5 * FMath::Sin(Time * 24.0), 26.0, 60.0 + 1.6 * FMath::Cos(Time * 24.0)), FVector(0.88, -0.10, -0.40), FVector(0.05, -1.0, 0.0), 0.42);
		Acting.Lean.X -= 5.0 * In;
	}
	else
	{
		Acting.Gaze = GetActorLocation() + GetActorForwardVector().RotateAngleAxis(FMath::Sin(Time * 3.4) * 55.0, FVector::UpVector) * 300.0 + FVector(0.0, 0.0, 40.0);
	}
}

void ADamarCharacter::PlayStep(float Loudness)
{
	// Tengah jalan setapak. Samakan dengan path_y di Tools/unreal/level.py.
	const FVector Here = GetActorLocation();
	const double Middle = 26.0 * FMath::Sin(Here.X * 0.0042 + 0.6);
	const bool bPath = Here.X > -500.0 && Here.X < 2350.0 && FMath::Abs(Here.Y - Middle) < 85.0;
	const UStaticMeshComponent* Ground = Cast<UStaticMeshComponent>(GetMovementBaseObject());
	const FString Kind = Ground ? GetNameSafe(Ground->GetStaticMesh()) : FString();
	const bool bStone = Kind.StartsWith(TEXT("SM_Batu")) || Kind == TEXT("SM_Tebing") || Kind == TEXT("SM_PulauBatu") || Kind == TEXT("SM_Gua") || Kind == TEXT("SM_IsiGua") || Kind == TEXT("SM_DudukanBatu");
	// Di atap, pijakannya kotak tak kelihatan: titiannya papan, sisanya genteng.
	const bool bRoof = !Ground && Cast<UBoxComponent>(GetMovementBaseObject());
	const bool bWood = Kind == TEXT("SM_RakitDrum") || Kind == TEXT("SM_PapanAngkat") || (bRoof && Here.X < 590.0 && Here.Y > 90.0);
	RdtAsset::Vary(this, bRoof && !bWood ? TEXT("langkah_ubin") : bWood ? TEXT("langkah_kayu") : bStone ? TEXT("langkah_batu") : bPath ? TEXT("langkah_tanah") : TEXT("langkah_rumput"), 4, 0.5f * Loudness, 0.08f);
	// Tiap langkah kakaknya terasa di dalam: benda gantung ikut bergoyang sedikit.
	UHouseStateSubsystem* State = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	if (State->bCarried)
	{
		State->Jolt += FVector(FMath::FRandRange(-1.0, 1.0), FMath::FRandRange(-1.0, 1.0), 0.0) * 0.55 * Loudness;
		RdtPad::Rumble(State->Kirana.Get(), 0.10f * Loudness, 0.07f);
	}
}

FVector ADamarCharacter::GetPocket() const
{
	// Saku jahitan di Tools/buat_tokoh.py, dihitung lewat tulang dada supaya ikut membungkuk dan bernapas.
	static const FName Chest(TEXT("spine_04"));
	const FVector FromChest(-13.0, 17.8, 11.4);
	const FTransform Rest(GetMesh()->GetSkeletalMeshAsset()->GetComposedRefPoseMatrix(Chest));
	return GetMesh()->GetSocketTransform(Chest).TransformPosition(Rest.InverseTransformPosition(Rest.GetLocation() + FromChest));
}

void ADamarCharacter::HoldHouse(const AHouseCarried& House) const
{
	URdtBody* Body = GetBody();
	const FTransform& Space = Body->GetComponentTransform();
	Body->HoldGrips[0].Reset();
	Body->HoldGrips[1].Reset();
	Body->HandTargets[0] = Space.InverseTransformPosition(House.GetGrip(false));
	Body->HandTargets[1] = Space.InverseTransformPosition(House.GetGrip(true));
	Body->HoldAlpha = FMath::FInterpConstantTo(Body->HoldAlpha, 1.0f, GetWorld()->GetDeltaSeconds(), 2.5f);
}

void ADamarCharacter::FaceTalker(const FRdtInput& Input, float DeltaTime)
{
	const FRdtStory* Story = GetWorld()->GetAuthGameMode<ARdtGameMode>()->GetStory();
	const FRdtLine* Line = Story ? Story->GetLine() : nullptr;
	const FVector Here = GetActorLocation();
	const ARdtFolk* Folk = Line && FCString::Strchr(TEXT("MUR"), Line->Who) ? ARdtFolk::Find(GetWorld(), Line->Who) : nullptr;
	if (Folk && !Folk->Stage && FVector::Dist2D(Folk->Wish.Spot, Here) < 520.0)
	{
		if (Talker != Folk)
		{
			Talker = Folk;
			bTalkOwn = false;
			// Menyerong dari belakang bahu Damar. Dipilih sisi yang lapang, dan kalau sama-sama lapang, yang putarannya paling sedikit.
			const FVector Neck = Here + FVector(0.0, 0.0, 80.0), Face = Folk->Wish.Spot + FVector(0.0, 0.0, 125.0);
			const double Toward = (Folk->Wish.Spot - Here).Rotation().Yaw, Now = GetControlRotation().Yaw;
			FCollisionQueryParams Skip(SCENE_QUERY_STAT(FaceTalker), false, this);
			Skip.AddIgnoredActor(Folk);
			Skip.AddIgnoredActor(GetWorld()->GetSubsystem<UHouseStateSubsystem>()->House.Get());
			// Sejauh mana kameranya bisa mundur, dengan aturan yang sama seperti PullIn. Untuk garis pandang, tembok pembatas yang tak terlihat dilewati.
			const auto Blocked = [this, &Skip](const FVector& From, const FVector& To, float Thick)
			{
				FCollisionQueryParams Query = Skip;
				Query.bTraceComplex = Thick <= 0.0f;
				const bool bInside = Thick > 0.0f && GetWorld()->OverlapBlockingTestByChannel(To, FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(20.0f), Skip);
				FHitResult Hit;
				for (int32 Layer = 0; Layer < 6; ++Layer)
				{
					// Garis tipis memeriksa bentuk aslinya, karena tirai warung dan atap tidak ikut di kerangka tabrakannya.
					if (!(Thick > 0.0f ? GetWorld()->SweepSingleByChannel(Hit, From, To, FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(Thick), Query) : GetWorld()->LineTraceSingleByChannel(Hit, From, To, ECC_Camera, Query)))
					{
						return 1.0;
					}
					const UPrimitiveComponent* Struck = Hit.GetComponent();
					if (!Struck || (Thick > 0.0f ? !Hit.bStartPenetrating && (bInside || Struck->ComponentHasTag(TEXT("IsiBangunan"))) : Struck->IsVisible() && !Struck->bHiddenInGame && !Struck->GetOwner()->IsHidden()))
					{
						break;
					}
					Query.AddIgnoredComponent(Struck);
				}
				return double(Hit.Time);
			};
			const FVector Aside = FVector::UpVector ^ (Folk->Wish.Spot - Here).GetSafeNormal2D();
			double Best = TNumericLimits<double>::Max();
			// Kurang dari 35 derajat, badan Damar sendiri yang menutupi.
			for (const double Side : {-75.0, -65.0, -55.0, -45.0, -35.0, 35.0, 45.0, 55.0, 65.0, 75.0})
			{
				// Pandangan yang lebih rendah untuk melihat ke bawah tirai atau atap.
				for (const double Tip : {-11.0, -6.0, -1.0, 5.0})
				{
					const FVector Behind = FRotator(Tip, Toward + Side, 0.0).Vector() * -400.0;
					const double Reach = Blocked(Neck, Neck + Behind, 16.0f);
					const FVector From = Neck + Behind * Reach;
					// Yang paling enak sekitar 50 derajat: cukup menyerong supaya Damar tidak menutupi, tidak sampai membelakangi.
					double Cost = 0.4 * FMath::Abs(FMath::FindDeltaAngleDegrees(Now, Toward + Side)) + 1.5 * FMath::Abs(FMath::Abs(Side) - 50.0) + (Tip + 11.0) * 2.0;
					Cost += 200.0 * (1.0 - Reach);
					// Seluruh mukanya harus kelihatan, bukan cuma sela di antara dagangannya.
					for (const FVector2D& Part : {FVector2D(0.0, 0.0), FVector2D(0.0, 20.0), FVector2D(0.0, -20.0), FVector2D(17.0, 0.0), FVector2D(-17.0, 0.0), FVector2D(32.0, 0.0), FVector2D(-32.0, 0.0), FVector2D(0.0, -45.0)})
					{
						Cost += Blocked(From, Face + Aside * Part.X + FVector(0.0, 0.0, Part.Y), 0.0f) < 1.0 ? 110.0 : 0.0;
					}
					// Damar sendiri juga tidak boleh tertutup tiang atau tembok.
					for (const double Height : {70.0, 10.0, -45.0})
					{
						Cost += Blocked(From, Here + FVector(0.0, 0.0, Height), 0.0f) < 1.0 ? 130.0 : 0.0;
					}
					if (Cost < Best)
					{
						Best = Cost;
						TalkYaw = Toward + Side;
						TalkPitch = Tip;
					}
				}
			}
		}
		TalkLeft = 2.5;
	}
	else
	{
		// Giliran Damar atau Kirana menjawab masih bagian dari obrolan yang sama.
		TalkLeft -= Line ? 0.3 * DeltaTime : DeltaTime;
	}
	bTalkOwn |= !Input.Look.IsNearlyZero();
	if (TalkLeft <= 0.0)
	{
		Talker.Reset();
	}
	AController* Owning = GetController();
	const bool bTurns = Owning && Talker.IsValid() && !bTalkOwn && PeekAlpha <= 0.0f && Input.Move.IsNearlyZero() && GetVelocity().Size2D() < 10.0;
	// Mulai dan berhentinya halus supaya tidak menyentak.
	TalkSpeed = FMath::FInterpConstantTo(TalkSpeed, bTurns ? 1.0 : 0.0, DeltaTime, bTurns ? 1.2 : 6.0);
	if (bTurns)
	{
		FRotator View = Owning->GetControlRotation();
		View.Yaw += FMath::Clamp(FMath::FindDeltaAngleDegrees(View.Yaw, TalkYaw) * 1.8, -75.0, 75.0) * TalkSpeed * DeltaTime;
		View.Pitch += (TalkPitch - FRotator::NormalizeAxis(View.Pitch)) * 1.8 * TalkSpeed * DeltaTime;
		Owning->SetControlRotation(View);
	}
	double Turn = 0.0;
	if (bTurns)
	{
		const double Yaw = Owning->GetControlRotation().Yaw;
		const FVector Eye = Here - FRotator(0.0, Yaw, 0.0).Vector() * 400.0 * CameraReach;
		// Lebih dari ini badan Damar sendiri terpotong tepi layarnya.
		Turn = 0.55 * FMath::Clamp(FMath::FindDeltaAngleDegrees(Yaw, (Talker->Wish.Spot - Eye).Rotation().Yaw), -30.0, 30.0) * TalkSpeed;
	}
	TalkTurn = FMath::FInterpTo(TalkTurn, Turn, DeltaTime, bTurns ? 2.0 : 5.0);
}

void ADamarCharacter::ApplyInput(const FRdtInput& Given, float DeltaTime)
{
	Super::ApplyInput(Given, DeltaTime);
	if (Out != EOut::None && Given.bJump)
	{
		Mash();
	}
	const FRdtInput Limp;
	FRdtInput Rested;
	const bool bLeans = Out == EOut::None && Lean(Given, DeltaTime, Rested);
	const FRdtInput& Input = Out != EOut::None ? Limp : bLeans ? Rested : Given;

	UHouseStateSubsystem* State = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	AHouseCarried* House = State->House.Get();
	FaceLeft = Input.Look.IsNearlyZero() ? FMath::Max(0.0, FaceLeft - DeltaTime) : 0.0;
	if (AController* Owning = GetController(); Owning && FaceLeft > 0.0)
	{
		FRotator View = Owning->GetControlRotation();
		View.Yaw = RdtMath::Ease(FRotator(0.0, View.Yaw, 0.0), FRotator(0.0, (FaceSpot - GetActorLocation()).Rotation().Yaw, 0.0), DeltaTime, 5.0f).Yaw;
		Owning->SetControlRotation(View);
	}
	FaceTalker(Input, DeltaTime);
	if (Input.bInteract)
	{
		GetWorld()->GetAuthGameMode<ARdtGameMode>()->DamarInteract();
	}
	if (State->Memories.Toy != EToy::None)
	{
		Ride(Input, DeltaTime);
		return;
	}
	if (bHopsOff)
	{
		HopOff(DeltaTime);
		return;
	}
	if (State->Beat == EStoryBeat::Balon && State->Balloon.bFlying && House)
	{
		Float(Input, DeltaTime);
		return;
	}
	if (State->Beat == EStoryBeat::Tempuran && !State->bTrail && House && Toil(Input, DeltaTime))
	{
		return;
	}
	if (State->bGutter && House)
	{
		Slide(Input, DeltaTime);
		return;
	}
	if (State->bSwapped)
	{
		Ferry(Input, DeltaTime);
		return;
	}
	if (State->Beat == EStoryBeat::Lereng && !State->bTrail && State->bCarried && House)
	{
		Cross(Input, DeltaTime);
		return;
	}
	if (State->Beat == EStoryBeat::Gorong)
	{
		Shove(Input, DeltaTime);
		return;
	}
	if (State->Beat == EStoryBeat::Bak && !State->bTrail && Haul(Input, DeltaTime))
	{
		return;
	}
	if (State->Beat == EStoryBeat::Balai && Brace(Input, DeltaTime))
	{
		return;
	}
	if (bAirborne)
	{
		// Sudah mendarat, atau bagiannya diulang di tengah penerbangan: kakinya kembali berlaku.
		bAirborne = false;
		GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		GetCharacterMovement()->SetMovementMode(MOVE_Falling);
	}
	if (State->IsLoose())
	{
		Roam(Input, DeltaTime);
		return;
	}
	if (Way != EWay::Walk)
	{
		SetWay(EWay::Walk);
	}
	AimAlpha = 0.0f;
	const bool bCarrying = State->bCarried && House;
	// Mengaduk panci cukup dengan goyangan kecil, dan di gudang yang menentukan arah badan Damar. Lebih miring dari ini Kirana ikut meluncur.
	constexpr double StirTilt = 7.0;
	// Rumahnya diguncang Oyen: jalan dan miring sama-sama dipakai untuk menahan badan, dan rumahnya ikut oleng.
	const FOyenSim& Cat = State->Memories.Oyen;
	const bool bClung = bCarrying && State->Beat == EStoryBeat::Bos && Cat.IsClinging();
	State->Memories.Steer = bClung ? FMath::Clamp(Input.Move.X + Input.Tilt.X, -1.0, 1.0) : 0.0;
	if (bCarrying && State->Beat == EStoryBeat::Bos && Input.Look.IsNearlyZero() && (bClung || Cat.Mood == EOyen::Peeking || Cat.Roar > 0.0 || (Cat.Mood == EOyen::Crouching && Cat.Time < 0.75)))
	{
		// Yang dihadapi selalu Oyen, supaya kiri dan kanannya sama dengan kiri dan kanan di layar, dan ancang-ancangnya selalu terlihat.
		FaceSpot = FVector(Cat.Pos, 0.0);
		if (!bClung && Cat.Mood != EOyen::Peeking)
		{
			// Sedikit ke samping, supaya Oyen tidak tepat tertutup punggung Damar dan rumahnya. Sisinya yang paling dekat dengan pandangan sekarang.
			const FVector Gap = FaceSpot - FVector(FVector2D(GetActorLocation()), 0.0), Across = FVector::UpVector ^ Gap;
			const FVector Sight = GetControlRotation().Vector();
			FaceSpot += Across * ((Sight | Across) > 0.0 ? 0.30 : -0.30);
		}
		FaceLeft = FMath::Max(FaceLeft, 0.2);
	}
	TurnToFlight(Input.Look, DeltaTime);
	BearCat(DeltaTime);
	if (bClung)
	{
		if (Cat.Mood == EOyen::Stuck)
		{
			// Ditarik maju tiap Oyen menyentak, lalu Damar menggeser kakinya mundur lagi.
			AddMovementInput((FVector(Cat.Pos, 0.0) - FVector(FVector2D(GetActorLocation()), 0.0)).GetSafeNormal(), 0.5 * FMath::Sin(GetWorld()->GetTimeSeconds() * 4.5));
		}
		// Rumahnya terseret Oyen, dan Damar ikut terhuyung ke sisi olengnya. Menahan berarti benar-benar melangkah melawannya.
		AddMovementInput(GetActorRightVector(), FMath::Clamp(Cat.Lean * 0.9, -0.9, 0.9));
	}
	// Selama layangannya di langit, rumahnya duduk tegak di kepala dan ditarik angin. Di lumpur, kakinya tidak bisa melangkah.
	const bool bKite = State->Beat == EStoryBeat::Titipan && State->Titip.Where == ETitip::Sky, bMired = State->Beat == EStoryBeat::Titipan && State->Titip.Mud >= 0.0;
	// Sisi rumah yang ditindih Oyen turun, dan lantai Kirana ikut miring ke situ.
	const FVector2D Pressed = FVector2D(9.0 * BurdenSide, 5.0) * (bCarrying && State->Beat == EStoryBeat::Bos ? FMath::Max(0.0, Burden) : 0.0);
	const FVector2D Target = bKite || bMired ? FVector2D::ZeroVector : bLeans ? FVector2D(LeanTilt, 0.0) : bClung ? FVector2D(Cat.Lean * 8.5, 0.0) + Pressed : bCarrying && Cat.Mood == EOyen::Hooked && State->Beat == EStoryBeat::Bos ? Pressed : bCarrying ? Input.Tilt.GetClampedToMaxSize(1.0) * (State->Soup.IsCooking() ? StirTilt : State->bStairs ? FStairSim::MaxTilt : RdtTilt::MaxTiltDeg) : FVector2D::ZeroVector;
	State->Tilt = RdtTilt::StepTilt(State->Tilt, Target, DeltaTime);
	State->Soup.Stick = bCarrying && State->Soup.IsCooking() ? Input.Tilt : FVector2D::ZeroVector;

	// Kamera intip bertahan sebentar setelah tombol dilepas, supaya tidak bolak-balik.
	// Dikejar: tidak ada waktu melongok ke jendela.
	const bool bWantsPeek = bCarrying && !bClung && !(IsFleeing() && Cat.Mood <= EOyen::Hooked) && !bKite && !bMired && (Input.bPeek || !Target.IsNearlyZero() || (State->Tilt.Size() > 1.0 && State->Beat != EStoryBeat::Bos) || State->Tilt.Size() > 9.0);
	PeekHold = bWantsPeek ? 0.6f : FMath::Max(0.0f, PeekHold - DeltaTime);
	const bool bPeek = PeekHold > 0.0f;
	PeekAlpha = FMath::FInterpConstantTo(PeekAlpha, bPeek ? 1.0f : 0.0f, DeltaTime, 4.0f);
	State->bPeeking = PeekAlpha > 0.5f;
	GetMesh()->SetOwnerNoSee(State->bPeeking && ThrowView < 0.55f);
	if (bCarrying)
	{
		House->SetHoldAlpha(PeekAlpha);
		HoldHouse(*House);
		GetBody()->Balance = GetBody()->HoldAlpha * (1.0f - 0.35f * PeekAlpha);
	}

	GetCharacterMovement()->JumpZVelocity = 330.0f;
	GetCharacterMovement()->AirControl = 0.35f;
	GetCharacterMovement()->MaxWalkSpeed = bClung ? 170.0f : bMired ? 10.0f : bPeek ? PeekWalkSpeed : IsFleeing() ? float(FOyenSim::Flee) : WalkSpeed * (Wet > 0.0 ? 0.88f : 1.0f);
	GetCharacterMovement()->bOrientRotationToMovement = !bPeek && !bClung;
	if (bPeek)
	{
		if (State->Beat == EStoryBeat::Air && State->Tilt.X > 4.0 && State->Water.Level > 1.0 && Input.Look.IsNearlyZero() && Controller)
		{
			// Menuang di dekat kincir: badannya ikut berputar sampai pancurannya jatuh ke kincir, selama arahnya sudah kira-kira benar.
			for (const AWaterGate* Gate : TActorRange<AWaterGate>(GetWorld()))
			{
				constexpr double PourAngle = 38.0;
				const FVector ToWheel = Gate->GetWheelLocation() - GetActorLocation();
				const double Turn = FRotator::NormalizeAxis(ToWheel.Rotation().Yaw - PourAngle - GetControlRotation().Yaw);
				if (ToWheel.Size2D() < 210.0 && FMath::Abs(Turn) < 80.0)
				{
					FRotator Look = Controller->GetControlRotation();
					Look.Yaw += FMath::Clamp(Turn * 3.0 * DeltaTime, -90.0 * DeltaTime, 90.0 * DeltaTime);
					Controller->SetControlRotation(Look);
				}
			}
		}
		const FRotator Facing(0.0, GetControlRotation().Yaw, 0.0);
		SetActorRotation(FMath::RInterpConstantTo(GetActorRotation(), Facing, DeltaTime, 600.0f));
	}

	if (State->bCellar && bCarrying && !bPeek && Input.Move.IsNearlyZero(0.1))
	{
		// Selagi adiknya di gudang, badan Damar mengikuti kameranya: ke mana ia menghadap, ke situ mataharinya masuk.
		SetActorRotation(FMath::RInterpConstantTo(GetActorRotation(), FRotator(0.0, GetControlRotation().Yaw, 0.0), DeltaTime, 150.0f));
	}
	if (!bPeek && !State->bCellar && !bKite)
	{
		Drift(Input);
	}
	if (bClung)
	{
		SetActorRotation(FMath::RInterpConstantTo(GetActorRotation(), FRotator(0.0, FMath::RadiansToDegrees(FMath::Atan2(Cat.Pos.Y - GetActorLocation().Y, Cat.Pos.X - GetActorLocation().X)), 0.0), DeltaTime, 420.0f));
	}
	if (bLeans)
	{
		// Melangkah ke depan bangkunya, makin pelan begitu sudah dekat.
		const FVector2D Left = RdtTitip::Homes[State->Titip.Now].Stand - FVector2D(GetActorLocation());
		AddMovementInput(FVector(Left.GetSafeNormal(), 0.0), Left.Size() > 5.0 ? FMath::Clamp(Left.Size() / 45.0, 0.25, 1.0) : 0.0);
	}
	MoveByCamera(Input.Move);
	if (Input.bJump && bMired)
	{
		if (ARdtTitip* Titip = ARdtTitip::Find(GetWorld()))
		{
			Titip->Struggle();
		}
	}
	else if (Input.bJump && !bPeek && !bClung)
	{
		PressJump();
	}
}

void ADamarCharacter::Float(const FRdtInput& Input, float DeltaTime)
{
	UHouseStateSubsystem* State = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	FBalloonSim& Sky = State->Balloon;
	AHouseCarried* House = State->House.Get();
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	PeekAlpha = PeekHold = 0.0f;
	GetMesh()->SetOwnerNoSee(false);
	if (!bAirborne)
	{
		bAirborne = true;
		Movement->StopMovementImmediately();
		Movement->SetMovementMode(MOVE_None);
		GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		RdtAsset::Play(this, TEXT("kaget_damar"), 0.8f);
	}
	// Stik miring ikut dipakai: pemain yang terbiasa memiringkan rumah tidak perlu belajar tombol baru.
	Sky.Steer = FMath::Clamp(Input.Move.X + Input.Tilt.X, -1.0, 1.0);
	State->Tilt = RdtTilt::StepTilt(State->Tilt, FVector2D(FMath::Clamp(Sky.SideSpeed * 0.03, -6.0, 6.0), 0.0), DeltaTime);
	State->bPeeking = false;
	House->SetHoldAlpha(0.0f);
	HoldHouse(*House);
	const FRotator Facing(0.0, Sky.WayAt(Sky.Along).Rotation().Yaw, 0.0);
	SetActorLocationAndRotation(Sky.GetSpot(), RdtMath::Ease(GetActorRotation(), Facing, DeltaTime, 3.0f), false, nullptr, ETeleportType::TeleportPhysics);
	if (AController* Owning = GetController(); Owning && Input.Look.IsNearlyZero())
	{
		// Kameranya mengikuti jalur, kecuali pemain sedang melihat-lihat sendiri.
		const FRotator View = Owning->GetControlRotation();
		Owning->SetControlRotation(RdtMath::Ease(View, FRotator(-13.0, Facing.Yaw, 0.0), DeltaTime, 1.6f));
	}
}

void ADamarCharacter::StandDown()
{
	bHopsOff = false;
	Hop = 1.0;
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	GetCharacterMovement()->SetMovementMode(MOVE_Falling);
	UHouseStateSubsystem* State = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	State->Memories.Seat = EToy::None;
	if (AHouseCarried* House = State->House.Get(); House && !State->bCarried)
	{
		House->AttachToCarrier(this, false);
	}
}

FVector ADamarCharacter::GetHouseSide(const AHouseCarried& House, int32 Side) const
{
	// Tepi kiri dan kanan rumah dilihat dari Damar, ke mana pun rumahnya menghadap.
	const FTransform Space = House.GetTilted();
	const FVector Right = GetActorRightVector();
	const double Reach = FMath::Abs(Right | Space.GetUnitAxis(EAxis::X)) * 31.0 + FMath::Abs(Right | Space.GetUnitAxis(EAxis::Y)) * 13.0;
	return Space.GetLocation() + Right * (Side ? Reach : -Reach) - FVector(0.0, 0.0, 9.0);
}

void ADamarCharacter::HopOff(float DeltaTime)
{
	constexpr double HopTime = 0.38;
	Hop = FMath::Min(1.0, Hop + DeltaTime / HopTime);
	const double Gone = FMath::SmoothStep(0.0, 1.0, Hop);
	const FVector Spot = FMath::Lerp(HopFrom.GetLocation(), HopTo.GetLocation(), Gone) + FVector(0.0, 0.0, (LastToy == EToy::Bike ? 30.0 : 9.0) * FMath::Sin(UE_DOUBLE_PI * Hop));
	SetActorLocationAndRotation(Spot, FQuat::Slerp(HopFrom.GetRotation(), HopTo.GetRotation(), Gone), false, nullptr, ETeleportType::TeleportPhysics);
	if (const AHouseCarried* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>()->House.Get())
	{
		// Tangannya sudah menuju rumah sebelum kakinya mendarat.
		URdtBody* Body = GetBody();
		for (int32 Side = 0; Side < 2; ++Side)
		{
			Body->HoldGrips[Side].Reset();
			Body->HandTargets[Side] = FMath::Lerp(HopHands[Side], Body->GetComponentTransform().InverseTransformPosition(GetHouseSide(*House, Side)), Gone);
		}
	}
	if (Hop >= 1.0)
	{
		StandDown();
	}
}

void ADamarCharacter::Mount(EToy Toy, bool bAtOnce)
{
	UHouseStateSubsystem* State = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	FRdtMemories& M = State->Memories;
	if (M.Toy == Toy && !(bAtOnce && bHopsOff))
	{
		return;
	}
	const EToy Before = M.Toy;
	M.Toy = Toy;
	M.Push = M.Pedal = 0.0;
	M.bBrace = M.bTurn = M.bBell = false;
	HopFrom = GetActorTransform();
	Hop = 0.0;
	HopHands[0] = GetBody()->GetSocketTransform(TEXT("hand_l"), RTS_Component).GetLocation();
	HopHands[1] = GetBody()->GetSocketTransform(TEXT("hand_r"), RTS_Component).GetLocation();
	bHopsOff = false;
	PeekAlpha = PeekHold = 0.0f;
	GetMesh()->SetOwnerNoSee(false);
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->StopMovementImmediately();
	if (Toy != EToy::None)
	{
		LastToy = Toy;
		ToyAge = 0.0;
		M.Seat = EToy::None;
		Movement->SetMovementMode(MOVE_None);
		GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	}
	else
	{
		HopTo = Before != EToy::None ? ARdtGarden::GetStand(Before) : HopTo;
		bHopsOff = true;
		if (bAtOnce)
		{
			SetActorLocationAndRotation(HopTo.GetLocation(), HopTo.GetRotation(), false, nullptr, ETeleportType::TeleportPhysics);
			if (AHouseCarried* House = State->House.Get(); House && !State->bCarried)
			{
				House->AttachToCarrier(this, true);
			}
			StandDown();
		}
	}
}

void ADamarCharacter::Ride(const FRdtInput& Input, float DeltaTime)
{
	UHouseStateSubsystem* State = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	FRdtMemories& M = State->Memories;
	const ARdtGarden* Garden = ARdtGarden::Find(GetWorld());
	AHouseCarried* House = State->House.Get();
	if (!Garden || !House)
	{
		return;
	}
	// Mendekat, menaruh rumah di tempat Kirana dulu duduk, lalu mengambil tempatnya sendiri. Sesudah itu baru bisa dimainkan.
	const double Before = ToyAge;
	ToyAge += DeltaTime;
	const bool bReady = ToyAge >= SettleReady;
	M.Push = bReady ? -FMath::Clamp(Input.Move.X, -1.0, 1.0) : 0.0;
	M.bBrace = M.bBell = bReady && Input.bHold;
	M.Pedal = bReady ? FMath::Clamp(Input.Move.Size(), 0.0, 1.0) : 0.0;
	M.bTurn = bReady && Input.Move.Size() > 0.3;
	const double Lowered = FMath::Clamp((ToyAge - SettleNear) / (SettleDown - SettleNear), 0.0, 1.0);
	// Rumahnya duduk di papan ayunan, jadi miringnya sama dengan miring ayunan. Di tempat lain rumahnya tegak.
	State->Tilt = M.Toy == EToy::Swing && M.Seat == EToy::Swing ? FVector2D(M.Swing.Angle, 0.0) : RdtTilt::StepTilt(State->Tilt, FVector2D::ZeroVector, DeltaTime);
	State->bPeeking = true;
	House->SetHoldAlpha(0.0f);

	if (ToyAge >= SettleNear && Before < SettleNear)
	{
		HouseFrom = House->GetTilted();
		HouseFrom.SetScale3D(FVector::OneVector);
	}
	if (ToyAge >= SettleNear && M.Seat == EToy::None)
	{
		// Digeser menjauhi kepala dulu, baru turun ke tempatnya.
		const FTransform Seat = Garden->GetSeat(M.Toy);
		const double Across = FMath::SmoothStep(0.0, 0.62, Lowered), Lower = FMath::SmoothStep(0.36, 1.0, Lowered);
		const FVector From = HouseFrom.GetLocation(), To = Seat.GetLocation();
		const FVector Spot(FMath::Lerp(From.X, To.X, Across), FMath::Lerp(From.Y, To.Y, Across), FMath::Lerp(From.Z, To.Z, Lower) + 7.0 * FMath::Sin(Across * UE_DOUBLE_PI));
		House->Hang(FTransform(FQuat::Slerp(HouseFrom.GetRotation(), Seat.GetRotation(), FMath::SmoothStep(0.0, 1.0, Lowered)), Spot), FQuat::Identity);
		if (Lowered >= 1.0)
		{
			M.Seat = M.Toy;
			State->Jolt += FVector(0.0, 0.0, 4.0);
			RdtAsset::Play(this, TEXT("bentur_kayu0"), 0.6f, 1.1f);
			RdtPad::Rumble(this, 0.25f, 0.1f);
		}
	}

	// Badannya: tempat menaruh, lalu tempat bermain.
	const FTransform Stand = ARdtGarden::GetStand(M.Toy), Seat = Garden->GetRider(M.Toy, GetHip());
	const double Near = FMath::SmoothStep(0.0, SettleNear, ToyAge), Turned = FMath::SmoothStep(SettleDown, SettleReady, ToyAge);
	const double Rise = (M.Toy == EToy::Bike ? 34.0 : 8.0) * FMath::Sin(UE_DOUBLE_PI * FMath::Clamp((ToyAge - SettleDown) / (SettleReady - SettleDown), 0.0, 1.0));
	const FVector Spot = Turned > 0.0 ? FMath::Lerp(Stand.GetLocation(), Seat.GetLocation(), Turned) : FMath::Lerp(HopFrom.GetLocation(), Stand.GetLocation(), Near);
	const FQuat Facing = Turned > 0.0 ? FQuat::Slerp(Stand.GetRotation(), Seat.GetRotation(), Turned) : FQuat::Slerp(HopFrom.GetRotation(), Stand.GetRotation(), Near);
	SetActorLocationAndRotation(Spot + FVector(0.0, 0.0, Rise), Facing, false, nullptr, ETeleportType::TeleportPhysics);

	URdtBody* Body = GetBody();
	if (ToyAge < SettleNear)
	{
		HoldHouse(*House);
		Body->Balance = Body->HoldAlpha;
		return;
	}
	Body->Balance = RdtMath::Ease(Body->Balance, 0.0f, DeltaTime, 6.0f);
	for (int32 Side = 0; Side < 2; ++Side)
	{
		const FVector OnHouse = Body->GetComponentTransform().InverseTransformPosition(GetHouseSide(*House, Side));
		const FVector OnToy = Body->GetComponentTransform().InverseTransformPosition(Garden->GetGrip(M.Toy, Side == 1));
		// Dari tepi rumah ke pegangan mainan. Jarinya baru menutup di ujungnya.
		Body->HandTargets[Side] = FMath::Lerp(OnHouse, OnToy, Turned);
		Body->HoldGrips[Side].Reset();
		if (Turned > 0.75)
		{
			const double In = Side ? 1.0 : -1.0;
			FRdtGrip& How = Body->HoldGrips[Side].Emplace();
			How.Radius = M.Toy == EToy::Bike ? 2.2 : M.Toy == EToy::Well ? 2.9 : 1.5;
			if (M.Toy == EToy::Swing)
			{
				// Cabang tali di depan dadanya.
				How.Bar = Body->GetComponentTransform().InverseTransformVectorNoScale(Garden->GetRope(Side == 1));
				How.Fingers = FVector(0.0, 1.0, 0.25).GetSafeNormal();
				How.Palm = FVector(In, 0.2, 0.0).GetSafeNormal();
			}
			else if (M.Toy == EToy::Well)
			{
				// Batang engkolnya melintang di depan badan.
				How.Bar = FVector(1.0, 0.0, 0.0);
				How.Fingers = FVector(0.0, 1.0, -0.15).GetSafeNormal();
				How.Palm = FVector(0.0, -0.15, -1.0).GetSafeNormal();
			}
			else
			{
				// Setangnya melengkung ke belakang, jadi tangannya ikut serong ke luar.
				How.Bar = FVector(-In * 12.5, -7.5, -2.7).GetSafeNormal();
				How.Fingers = FVector(-In * 0.5, 0.86, -0.1).GetSafeNormal();
				How.Palm = FVector(0.0, 0.15, -1.0).GetSafeNormal();
			}
		}
	}
	Body->HoldAlpha = FMath::FInterpConstantTo(Body->HoldAlpha, 1.0f, DeltaTime, 4.0f);
}

void ADamarCharacter::StepAlong(FRdtActing& Acting, float DeltaTime)
{
	// Melangkah ke samping mengikuti ayunan: satu kaki menapak, yang tertinggal menyusul. Digerakkan sendiri, karena animasi jalannya hanya ke depan.
	constexpr double StepTime = 0.21, Wide = 15.0, Ankle = 9.5;
	const FTransform Space = GetMesh()->GetComponentTransform();
	const FVector Here = GetActorLocation(), Right = GetActorRightVector();
	const FVector Flow = (Here - LastStand) / FMath::Max(0.001, double(DeltaTime));
	LastStand = Here;
	const bool bFresh = ToyAge < SettleReady;
	FVector Wish[2];
	double Late[2];
	for (int32 Side = 0; Side < 2; ++Side)
	{
		// Menapak sedikit di depan arah geraknya, supaya langkahnya tidak selalu terlambat.
		Wish[Side] = Here + Right * ((Side ? Wide : -Wide) + FMath::Clamp((Flow | Right) * 0.11, -11.0, 11.0));
		Wish[Side].Z = Ankle;
		if (bFresh)
		{
			Soles[Side] = Wish[Side];
			SoleAge[Side] = 1.0;
		}
		Late[Side] = FVector::Dist2D(Soles[Side], Wish[Side]);
	}
	if (SoleAge[0] >= 1.0 && SoleAge[1] >= 1.0)
	{
		const int32 Next = Late[1] > Late[0] ? 1 : 0;
		if (Late[Next] > 10.0)
		{
			SoleFrom[Next] = Soles[Next];
			SoleAge[Next] = 0.0;
		}
	}
	for (int32 Side = 0; Side < 2; ++Side)
	{
		FVector Foot = Soles[Side];
		if (SoleAge[Side] < 1.0)
		{
			SoleAge[Side] = FMath::Min(1.0, SoleAge[Side] + DeltaTime / StepTime);
			Soles[Side] = FMath::Lerp(SoleFrom[Side], Wish[Side], FMath::SmoothStep(0.0, 1.0, SoleAge[Side]));
			Foot = Soles[Side] + FVector(0.0, 0.0, 8.0 * FMath::Sin(UE_DOUBLE_PI * SoleAge[Side]));
			if (SoleAge[Side] >= 1.0)
			{
				RdtAsset::Vary(this, TEXT("langkah_rumput"), 4, 0.3f, 0.08f);
			}
		}
		Acting.Feet[Side] = Space.InverseTransformPosition(Foot);
	}
}

void ADamarCharacter::KnockBack(const FVector& From)
{
	const FVector Away = (GetActorLocation() - From).GetSafeNormal2D();
	LaunchCharacter(Away * 420.0 + FVector(0.0, 0.0, 260.0), true, true);
	UHouseStateSubsystem* State = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	State->Jolt += Away * 7.0;
	RdtPad::Rumble(this, 0.8f, 0.3f);
	RdtPad::Rumble(State->Kirana.Get(), 0.55f, 0.3f);
	GoOut(EOut::Dizzy, EHurt::Claw);
}

bool ARdtCharacter::WatchHands(FMinimalViewInfo& View) const
{
	// Untuk memeriksa pegangan: -RdtTangan=1 dari depan kiri, 2 dari depan kanan, 3 dari samping belakang.
	static const int32 From = []
	{
		int32 Value = 0;
		FParse::Value(FCommandLine::Get(), TEXT("RdtTangan="), Value);
		return Value;
	}();
	if (From == 0)
	{
		return false;
	}
	const FVector Middle = (GetBody()->GetGripSpot(0) + GetBody()->GetGripSpot(1)) * 0.5, Side = GetActorRightVector() * (From == 1 ? -1.0 : 1.0);
	View.Location = Middle + GetActorForwardVector() * (From == 3 ? -110.0 : 125.0) + Side * (From == 3 ? 125.0 : 85.0) + FVector(0.0, 0.0, 30.0);
	FHitResult Wall;
	if (GetWorld()->LineTraceSingleByChannel(Wall, Middle, View.Location, ECC_Camera, FCollisionQueryParams(NAME_None, false, this)))
	{
		View.Location = FMath::Lerp(Middle, View.Location, FMath::Max(0.55f, Wall.Time * 0.92f));
	}
	View.Rotation = (Middle - View.Location).Rotation();
	View.FOV = 62.0f;
	return true;
}

void ADamarCharacter::CalcCamera(float DeltaTime, FMinimalViewInfo& OutResult)
{
	// Untuk memeriksa sebuah tempat selama uji: -RdtLihat=X,Y,Z,TX,TY,TZ memaku kamera Damar di situ.
	static const TArray<double> Pinned = []
	{
		FString Text;
		TArray<FString> Parts;
		TArray<double> Values;
		if (FParse::Value(FCommandLine::Get(), TEXT("RdtLihat="), Text, false))
		{
			Text.ParseIntoArray(Parts, TEXT(","));
			for (const FString& Part : Parts)
			{
				Values.Add(FCString::Atod(*Part));
			}
		}
		return Values;
	}();
	if (Pinned.Num() == 6)
	{
		OutResult.Location = FVector(Pinned[0], Pinned[1], Pinned[2]);
		OutResult.Rotation = (FVector(Pinned[3], Pinned[4], Pinned[5]) - OutResult.Location).Rotation();
		return;
	}
	if (WatchHands(OutResult) || ShoveCamera(DeltaTime, OutResult) || FerryCamera(DeltaTime, OutResult))
	{
		return;
	}
	const FRotator View = GetControlRotation();
	const FVector Neck = GetSmoothLocation() + FVector(0.0, 0.0, 80.0);
	// Dikejar: mundur, dan yang di tengah layar titik di antara Damar dan Oyen.
	const double Flight = FMath::SmoothStep(0.0f, 1.0f, FlightView);
	FVector WalkLocation = Neck + FlightShift - View.Vector() * (400.0 + 270.0 * Flight);
	if (!GetWorld()->GetSubsystem<UHouseStateSubsystem>()->IsLoose() && !bAirborne)
	{
		WalkLocation = PullIn(Neck, WalkLocation, DeltaTime, true);
	}

	const FVector HouseLocation = GetActorTransform().TransformPosition(AHouseCarried::ChestOffset);
	// Saat menuang air, kamera mundur sedikit supaya kincir dan penanda di tanah ikut terlihat.
	const FWaterSim& Water = GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Water;
	PourView = RdtMath::Ease(PourView, Water.bTapOpen && Water.Wheel < 1.0 ? 1.0f : 0.0f, DeltaTime, 2.0f);
	const FVector PeekLocation = GetActorLocation() - GetActorForwardVector() * (28.0 + 62.0 * PourView) + FVector(0.0, 0.0, 96.0 + 62.0 * PourView);
	const FRotator PeekView = (HouseLocation + FVector(0.0, 0.0, 6.0) - PeekLocation).Rotation();

	const bool bStairs = GetWorld()->GetSubsystem<UHouseStateSubsystem>()->bStairs;
	const double Alpha = FMath::SmoothStep(0.0f, 1.0f, bStairs ? FMath::Min(1.0f, PeekAlpha * 2.0f) : PeekAlpha);
	OutResult.Location = FMath::Lerp(WalkLocation, PeekLocation, Alpha);
	OutResult.Rotation = FQuat::Slerp((View + FRotator(0.0, TalkTurn, 0.0)).Quaternion(), PeekView.Quaternion(), Alpha).Rotator();
	OutResult.FOV = FMath::Lerp(75.0f, FMath::Lerp(52.0f, 62.0f, PourView), Alpha);
	if (bStairs && PeekAlpha > 0.5f)
	{
		PeekStairs(OutResult, FMath::SmoothStep(0.0, 1.0, PeekAlpha * 2.0 - 1.0));
		return;
	}
	FreeCamera(DeltaTime, OutResult);
	RaftCamera(DeltaTime, OutResult);
	SlideCamera(DeltaTime, OutResult);
	ToilCamera(DeltaTime, OutResult);
	ThrowCamera(DeltaTime, OutResult);
	SkyView = FMath::FInterpConstantTo(SkyView, bAirborne ? 1.0f : 0.0f, DeltaTime, 0.6f);
	if (SkyView > 0.0f)
	{
		// Mundur jauh, supaya balon, gagak, dan pusaran berikutnya terlihat sekaligus.
		const float Blend = FMath::SmoothStep(0.0f, 1.0f, SkyView);
		OutResult.Location = FMath::Lerp(OutResult.Location, GetActorLocation() + FVector(0.0, 0.0, 150.0) - View.Vector() * 640.0, double(Blend));
		OutResult.FOV = FMath::Lerp(OutResult.FOV, 82.0f, Blend);
	}

	BossCamera(DeltaTime, OutResult);

	const EToy Toy = GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Memories.Toy;
	ToyView = FMath::FInterpConstantTo(ToyView, Toy != EToy::None ? 1.0f : 0.0f, DeltaTime, 1.7f);
	if (ToyView > 0.0f)
	{
		const TPair<FVector, FVector> Side = ARdtGarden::GetCamera(LastToy);
		const double Blend = FMath::SmoothStep(0.0f, 1.0f, ToyView);
		OutResult.Location = FMath::Lerp(OutResult.Location, Side.Key, Blend);
		OutResult.Rotation = FQuat::Slerp(OutResult.Rotation.Quaternion(), (Side.Value - Side.Key).Rotation().Quaternion(), Blend).Rotator();
		OutResult.FOV = FMath::Lerp(OutResult.FOV, 62.0f, float(Blend));
	}
}

void ADamarCharacter::BossCamera(float DeltaTime, FMinimalViewInfo& OutResult)
{
	const UHouseStateSubsystem* State = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FOyenSim& Cat = State->Memories.Oyen;
	const bool bLooms = State->Beat == EStoryBeat::Bos && State->bCarried && Cat.IsClinging() && Out == EOut::None;
	BossView = FMath::FInterpConstantTo(BossView, bLooms ? 1.0f : 0.0f, DeltaTime, bLooms ? 1.5f : 1.1f);
	if (BossView > 0.0f)
	{
		// Rendah dan menyerong dari bahu Damar, mendongak: Oyen menjulang di atasnya, dan rumahnya tidak menutupi mukanya.
		const FVector Here = GetSmoothLocation();
		const FVector Toward = (FVector(Cat.Pos, Here.Z) - Here).GetSafeNormal2D();
		const FVector Across = FVector::UpVector ^ Toward;
		// Begitu cakarnya nyangkut, kameranya naik dan merapat: dari atap yang terbuka terlihat cakar itu di dalam, dan Kirana di sebelahnya.
		BossNear = RdtMath::Ease(BossNear, Cat.Mood == EOyen::Stuck ? 1.0f : 0.0f, DeltaTime, 4.0f);
		const FVector Aim = Here + FMath::Lerp(Toward * 85.0 + FVector(0.0, 0.0, 82.0), Toward * 45.0 + FVector(0.0, 0.0, 98.0), BossNear);
		const FVector From = PullIn(Here + FVector(0.0, 0.0, 20.0), Here + FMath::Lerp(Across * 345.0 - Toward * 265.0 + FVector(0.0, 0.0, -30.0), Across * 120.0 - Toward * 215.0 + FVector(0.0, 0.0, 165.0), BossNear), DeltaTime, true);
		const double Blend = FMath::SmoothStep(0.0f, 1.0f, BossView);
		OutResult.Location = FMath::Lerp(OutResult.Location, From, Blend);
		OutResult.Rotation = FQuat::Slerp(OutResult.Rotation.Quaternion(), (Aim - From).Rotation().Quaternion(), Blend).Rotator();
		OutResult.FOV = FMath::Lerp(OutResult.FOV, 76.0f, float(Blend));
	}
	if (State->Quake > 0.01)
	{
		const double Age = GetWorld()->GetTimeSeconds();
		OutResult.Rotation.Pitch += State->Quake * FMath::Sin(Age * 41.0);
		OutResult.Rotation.Yaw += State->Quake * 0.7 * FMath::Sin(Age * 35.0 + 1.0);
	}
}

void ADamarCharacter::PeekStairs(FMinimalViewInfo& OutResult, double Alpha)
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FVector Feet = House->GetKiranaFeet();
	// Rapat ke dinding depan. Kameranya cuma ikut separuh jalan, jadi lompatan adiknya terlihat sebagai lompatan.
	const FVector From(FMath::Clamp(Feet.X * 0.6, -360.0, 360.0), 350.0, FMath::Clamp(Feet.Z + 150.0, 190.0, 930.0));
	const FVector To(FMath::Clamp(Feet.X * 0.8, -480.0, 480.0), -240.0, FMath::Clamp(Feet.Z + 95.0, 120.0, 920.0));
	OutResult.Location = UHouseStateSubsystem::StairsOrigin + From + FVector(0.0, -170.0 * (1.0 - Alpha), 60.0 * (1.0 - Alpha));
	OutResult.Rotation = (RdtTilt::CameraOffset(House->Tilt, 0.35) * (To - From).ToOrientationQuat()).Rotator();
	OutResult.FOV = FMath::Lerp(58.0, 88.0, Alpha);
}

AKiranaCharacter::AKiranaCharacter(const FObjectInitializer& Initializer)
	: Super(Initializer)
{
	Who = TEXT("kirana");
	UseBody(TEXT("/Game/Tokoh/SK_Kirana.SK_Kirana"), KiranaSize, 1.065f);
	GetBody()->ArmSpread = 34.0f;
	// Bola wol BALL di Tools/buat_tokoh.py dan pangkal lehernya. Wolnya empuk, jadi sentuhan sedikit dibiarkan.
	FRdtTorso& Torso = GetBody()->Torso;
	Torso.Balls.Add({FVector(0.0, 2.0, 60.0), FVector(32.5, 28.5, 28.0)});
	Torso.Balls.Add({FVector(0.0, -0.4, 84.0), FVector(17.5, 13.5, 9.0)});
	Torso.Upper = 7.0;
	Torso.Fore = 7.6;
	Torso.Hand = 7.6;
	GetBody()->Waddle = 1.1f;
	GetBody()->bLooseSleeves = true;
	GetBody()->HandSize = 1.5;
	for (const TCHAR* Name : {TEXT("Panci"), TEXT("Bantal")})
	{
		UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Part->SetupAttachment(GetMesh());
		Part->SetCollisionProfileName(TEXT("NoCollision"));
		Part->SetVisibility(false);
		Gear.Add(Part);
	}
}

void AKiranaCharacter::BeginPlay()
{
	Super::BeginPlay();
	GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Kirana = this;
	for (int32 Index = 0; Index < Gear.Num(); ++Index)
	{
		Gear[Index]->SetStaticMesh(RdtAsset::Mesh(GearMeshes[Index]));
		FitGear(*Gear[Index], *GetMesh(), Index);
		GetBody()->Worn.Add(Gear[Index]);
	}
}

void AKiranaCharacter::FitGear(UStaticMeshComponent& Part, USkeletalMeshComponent& Body, int32 Index)
{
	const FName Bone(GearBones[Index]);
	const FTransform Rest(Body.GetSkeletalMeshAsset()->GetComposedRefPoseMatrix(Bone));
	Part.AttachToComponent(&Body, FAttachmentTransformRules::KeepRelativeTransform, Bone);
	Part.SetRelativeTransform(FTransform(Rest.GetLocation()).GetRelativeTransform(Rest));
}

void AKiranaCharacter::WearGear()
{
	GearTime = 0.0;
	for (UStaticMeshComponent* Part : Gear)
	{
		Part->SetVisibility(GetMesh()->IsVisible());
	}
	ARdtPuffs::Dust(GetWorld(), GetActorLocation() - GetActorForwardVector() * 20.0, FVector(15.0, 15.0, 20.0), 8, 16.0f, 30.0f);
}

void AKiranaCharacter::TickGear(float DeltaTime)
{
	if (GearTime < 0.0 || GearTime > PotFall + 1.2)
	{
		return;
	}
	const double Before = GearTime;
	GearTime += DeltaTime;
	if (Before < PotFall && GearTime >= PotFall)
	{
		RdtAsset::Play(this, TEXT("kaleng"), 0.9f, 0.72f);
	}
	// Jatuh dari atas, lalu memantul kecil beberapa kali di atas rambut.
	const double After = GearTime - PotFall;
	const double Height = After < 0.0 ? 150.0 * (1.0 - FMath::Square(GearTime / PotFall)) : 11.0 * FMath::Exp(-4.0 * After) * FMath::Abs(FMath::Sin(After * 13.0));
	FitGear(*Gear[0], *GetMesh(), 0);
	Gear[0]->AddWorldOffset(FVector(0.0, 0.0, Height));
	Gear[0]->AddLocalRotation(FRotator(0.0, 0.0, After < 0.0 ? 0.0 : 9.0 * FMath::Exp(-4.0 * After) * FMath::Sin(After * 21.0)));
}

void AKiranaCharacter::ApplyInput(const FRdtInput& Given, float DeltaTime)
{
	Super::ApplyInput(Given, DeltaTime);
	if (Out != EOut::None && Given.bJump)
	{
		Mash();
	}
	const FRdtInput Limp;
	const FRdtInput& Input = Out != EOut::None ? Limp : Given;

	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	if (House->IsWashedOut())
	{
		return;
	}

	// Mengarungi air lebih lambat.
	const double Wade = House->bTiny || House->IsAway() ? 0.0 : FMath::Clamp((House->Water.Level - (GetActorLocation().Z - 96.0 - UHouseStateSubsystem::InteriorOrigin.Z)) / 60.0, 0.0, 1.0);
	const bool bCarries = House->Beat == EStoryBeat::Titipan && House->Titip.Where == ETitip::Arms;
	GetCharacterMovement()->MaxWalkSpeed = (House->bTiny ? TinySpeed : WalkSpeed) * (1.0 - 0.45 * Wade) * (Wet > 0.0 ? 0.88 : 1.0) * (bCarries ? 0.66 : 1.0);
	if (House->Beat == EStoryBeat::Bak)
	{
		Bail();
	}
	if (ClimbLadder(Input, DeltaTime) || Scurry(Input, DeltaTime) || WorkTitip(Input, DeltaTime) || Guard(Input, DeltaTime) || Ridge(Input, DeltaTime))
	{
		return;
	}

	const bool bGrips = Input.bGrip && !bCarries && GetCharacterMovement()->IsMovingOnGround();
	if (bGrips && !bGripping)
	{
		RdtAsset::Play(this, TEXT("pegang"), 0.4f, FMath::FRandRange(0.92f, 1.08f));
	}
	bGripping = bGrips;
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	if (!House->bTiny)
	{
		Movement->JumpZVelocity = House->bStairs ? House->Stairs.GetLift() : House->bUpper && House->Upper.Stand == 3 ? FLantaiSim::Spring : FStairSim::Plain;
	}
	Movement->AirControl = 0.35f;
	// Laju tampah yang berayun tidak ikut terbawa, supaya jauhnya lompatan selalu sama dan bisa ditebak.
	Movement->bImpartBaseVelocityX = Movement->bImpartBaseVelocityZ = !House->bCellar;
	if (House->Lamps.bPeer)
	{
		// Matanya di jendela bundar loteng. Ia hanya bisa menggeser pandangan sedikit; sisanya urusan Damar.
		GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Lamps.Pan(Input.Look * 0.4 + Input.Move.GetClampedToMaxSize(1.0) * 20.0 * DeltaTime);
		bGripping = false;
		if (Input.bInteract || Input.bJump)
		{
			GetWorld()->GetAuthGameMode<ARdtGameMode>()->TryInteract(GetActorLocation());
		}
		return;
	}
	if (House->IsAtLamp() && !IsDown())
	{
		FConfluenceSim& Sim = GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Confluence;
		if (Sim.bLens)
		{
			Sim.Pan(Input.Look * 0.8 + Input.Move.GetClampedToMaxSize(1.0) * 46.0 * DeltaTime);
		}
		else
		{
			// Kerannya berpegas: yang diputar tetap di situ selama dipegang.
			Sim.Want = FMath::Clamp(Sim.Want + Input.Move.Y * 0.9 * DeltaTime, 0.0, 1.0);
		}
		bGripping = false;
		if (Input.bInteract || Input.bJump)
		{
			GetWorld()->GetAuthGameMode<ARdtGameMode>()->TryInteract(GetActorLocation());
		}
		return;
	}
	if (House->Mend.bScope)
	{
		// Memegang kaca pembesar: semua arah menggerakkan pandangan, badannya diam.
		FVector2D& View = GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Mend.View;
		const FVector2D Turn = Input.Look * 0.8 + Input.Move.GetClampedToMaxSize(1.0) * 46.0 * DeltaTime;
		View = FVector2D(FMath::Clamp(View.X + Turn.X, -100.0, 100.0), FMath::Clamp(View.Y + Turn.Y, -38.0, 26.0));
		bGripping = false;
		if (Input.bInteract || Input.bJump)
		{
			GetWorld()->GetAuthGameMode<ARdtGameMode>()->TryInteract(GetActorLocation());
		}
		return;
	}
	if (bGripping)
	{
		if (House->Beat == EStoryBeat::Titipan && House->Titip.Where == ETitip::Plank && FVector::Dist2D(House->GetKiranaFeet(), RdtTitip::WindowStand) < 130.0)
		{
			// Yang dipegang barang di papan, jadi ia menghadap jendelanya.
			SetActorRotation(FMath::RInterpConstantTo(GetActorRotation(), FRotator::ZeroRotator, DeltaTime, 420.0f));
		}
		return;
	}

	if (GetCut() >= 0.0 && Input.Move.IsNearlyZero(0.1) && !House->IsAway())
	{
		// Mengiris menghadap talenannya.
		SetActorRotation(FMath::RInterpConstantTo(GetActorRotation(), FRotator(0.0, -48.0, 0.0), DeltaTime, 540.0f));
	}
	MoveByCamera(Input.Move);
	if (Input.bJump && bAfloat)
	{
		// Dari air ia melontarkan diri lebih tinggi, supaya yang tercebur dari perahu masih bisa naik ke meja.
		bAfloat = false;
		GetCharacterMovement()->SetMovementMode(MOVE_Falling);
		LaunchCharacter(FVector(0.0, 0.0, WaterJump), false, true);
		OnJumped();
	}
	else if (Input.bJump && !bCarries)
	{
		PressJump();
	}
	if (Input.bInteract)
	{
		if (ARdtGameMode* Game = GetWorld()->GetAuthGameMode<ARdtGameMode>())
		{
			TOptional<FVector> Spot = Game->TryInteract(GetActorLocation());
			if (!Spot && Game->GetPrompt(false).Key.IsEmpty())
			{
				Spot = Game->Greet(false);
			}
			if (Spot)
			{
				TouchTime = 0.0;
				TouchSpot = *Spot;
			}
		}
	}
}

bool AKiranaCharacter::Cut()
{
	if (CutTime < 0.15)
	{
		return false;
	}
	CutTime = 0.0;
	return true;
}

EUmbrella AKiranaCharacter::GetUmbrella() const
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	return House->Soup.bUmbrella && !House->IsAway() && House->Soup.Leaf == FSoupSim::ELeaf::Inside ? EUmbrella::Bowl : EUmbrella::Shut;
}

void AKiranaCharacter::OnJumped_Implementation()
{
	Super::OnJumped_Implementation();
	UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	JumpAge = 0.0;
	JumpLift = House->bStairs ? House->Stairs.GetLift() : FStairSim::Plain;
	if (ARdtStairs* Stairs = JumpLift > FStairSim::Plain ? ARdtStairs::Find(GetWorld()) : nullptr)
	{
		Stairs->Whoosh(JumpLift >= FStairSim::Mega);
	}
}

void AKiranaCharacter::CatchLift(float DeltaTime)
{
	JumpAge += DeltaTime;
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	if (!House->bStairs || !GetCharacterMovement()->IsFalling() || JumpAge >= FStairSim::Early || JumpLift > FStairSim::Plain)
	{
		return;
	}
	// Ia melompat lebih dulu, baru rumahnya terlempar: sisa tenaganya menyusul.
	if (const double Lift = House->Stairs.GetLift(); Lift > FStairSim::Plain)
	{
		GetCharacterMovement()->Velocity.Z = FStairSim::CatchUp(GetCharacterMovement()->Velocity.Z, JumpAge, Lift);
		JumpLift = Lift;
		if (ARdtStairs* Stairs = ARdtStairs::Find(GetWorld()))
		{
			Stairs->Whoosh(Lift >= FStairSim::Mega);
		}
	}
}

void AKiranaCharacter::Balance(FRdtActing& Acting)
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const ARdtStairs* Stairs = ARdtStairs::Find(GetWorld());
	if (!Stairs)
	{
		return;
	}
	const double Time = GetWorld()->GetTimeSeconds();
	const FVector Rise = GetCharacterMovement()->Velocity;
	if (GetCharacterMovement()->IsFalling())
	{
		if (JumpLift > FStairSim::Plain && Rise.Z > -120.0)
		{
			// Terlempar lebih tinggi dari tenaganya sendiri: tangannya ke atas, kakinya mengayuh udara.
			const double Wild = FMath::Clamp((Rise.Z + 120.0) / 420.0, 0.0, 1.0) * (JumpLift >= FStairSim::Mega ? 1.0 : 0.6);
			Acting.Flail = FMath::Max(Acting.Flail, float(0.75 * Wild));
			Acting.Kick = FMath::Max(Acting.Kick, float(0.8 * Wild));
			Acting.Lean.X -= 7.0 * Wild;
		}
		return;
	}
	const FVector Pull = GetActorTransform().InverseTransformVectorNoScale(FVector(Stairs->GetStandPush(), 0.0, 0.0));
	if (Stairs->PushAge < 0.6 && Stairs->GetStand() == ARdtStairs::EStand::Floor)
	{
		// Mendorong biji sebesar bantal: kedua tangan di bijinya, badan condong, kaki depan menahan.
		const double Shove = FMath::SmoothStep(0.0, 0.1, Stairs->PushAge) * (1.0 - FMath::SmoothStep(0.32, 0.6, Stairs->PushAge));
		const FVector Local = GetActorTransform().InverseTransformPosition(Stairs->GetPushed());
		if (Local.X > 0.0)
		{
			Acting.Lean.X += float(26.0 * Shove);
			Acting.Crouch += float(17.0 * Shove);
			Acting.Straddle = 6.0f;
			for (int32 Side = 0; Side < 2; ++Side)
			{
				const double Way = Side ? -1.0 : 1.0;
				Acting.Press(Side, FVector(Way * 14.0, FMath::Lerp(20.0, FMath::Clamp(Local.X - 9.0, 26.0, 62.0), Shove), FMath::Lerp(86.0, 62.0, Shove)), FVector(0.0, 0.3, 1.0), FVector(0.0, 1.0, -0.2), 0.18);
			}
			Acting.Gaze = Stairs->GetPushed();
		}
	}
	else if (Stairs->GetStand() == ARdtStairs::EStand::Basket)
	{
		// Berpegangan ke dua tali di kiri kanannya, condong melawan arah keranjangnya melaju.
		Acting.Lean += FVector2D(-Pull.X, -Pull.Y) * 0.05;
		Acting.Crouch += 5.0f + float(FMath::Min(6.0, FMath::Abs(Stairs->GetStandPush()) * 0.05));
		Acting.Straddle = 5.0f;
		if (Rise.Size2D() - FMath::Abs(House->Stairs.BasketSpeed) < 30.0)
		{
			for (int32 Side = 0; Side < 2; ++Side)
			{
				const double Way = Side ? -1.0 : 1.0;
				const FTransform& Space = GetMesh()->GetComponentTransform();
				FVector Along;
				const FVector Rope = Space.InverseTransformPosition(Stairs->GetBasketRope(Space.TransformPosition(FVector(Way * 34.0, 24.0, 82.0)), Along));
				const bool bNear = FVector::Dist(Rope, FVector(Way * 16.0, 0.0, 80.0)) < 50.0 && Rope.X * Way > 2.0 && Rope.Y > -6.0;
				if (bNear)
				{
					Acting.Grab(Side, Rope, FVector(Way * 0.75, 0.75, 0.1), FVector(-Way * 0.6, 0.6, 0.0), 1.1, Space.InverseTransformVectorNoScale(Along));
				}
				else
				{
					// Talinya tidak terjangkau: tangannya menyeimbangkan badan.
					Acting.Hands[Side] = FVector(Way * 38.0, 13.0 + 2.0 * FMath::Sin(Time * 2.1 + Side), 80.0 + 2.5 * FMath::Sin(Time * 2.7 + Side * 2.0));
				}
				if (Side == Stairs->Pulls % 2 && Stairs->PullAge < 0.5)
				{
					// Menarik tali jemuran bergantian: tangannya meraih jauh ke atas, lalu menghela ke dada.
					const double Heave = FMath::Sin(UE_DOUBLE_PI * FMath::Square(1.0 - Stairs->PullAge / 0.5));
					const FVector From = *Acting.Hands[Side];
					Acting.Grab(Side, FMath::Lerp(From, FVector(Way * 10.0, 20.0, 128.0), Heave), FVector(0.0, 0.5, 1.0), FVector(-Way, 0.3, 0.0), 1.1, FVector::ZAxisVector);
					Acting.Lean.X -= float(9.0 * Heave);
				}
			}
		}
	}
	else if (Stairs->GetStand() == ARdtStairs::EStand::Lamp)
	{
		// Merentangkan tangan seperti di titian, pinggulnya mengejar ayunan lampu.
		const double Fear = FMath::Clamp(FMath::Abs(House->Stairs.Sway), 0.0, 1.0);
		Acting.Lean += FVector2D(-Pull.X, -Pull.Y) * 0.16;
		Acting.Crouch += float(4.0 + 7.0 * Fear + 1.2 * Fear * FMath::Sin(Time * 9.0));
		Acting.Straddle = 6.0f;
		for (int32 Side = 0; Side < 2; ++Side)
		{
			const double Way = Side ? -1.0 : 1.0;
			Acting.Hands[Side] = FVector(Way * 52.0, 8.0, 86.0 + Way * (Pull.Y * 0.22 + (3.0 + 7.0 * Fear) * FMath::Sin(Time * (3.0 + 2.0 * Fear))));
		}
	}
}

void AKiranaCharacter::HoldLeap()
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	const FVector Local = GetActorLocation() - UHouseStateSubsystem::InteriorOrigin;
	if (Movement->IsMovingOnGround())
	{
		LeapFrom = Local.X;
		return;
	}
	if (!Movement->IsFalling() || House->bTiny || House->bCellar || House->IsAway() || !House->Cabinet.IsValid() || House->Cabinet->GetSim().Phase == ESlidePhase::Bridged || House->Beat < EStoryBeat::Angkat)
	{
		return;
	}
	// Lubangnya dari X -100 sampai 200. Lompatan yang nekat selalu jatuh di dalamnya, juga dari atas bufet yang belum terpasang.
	FVector& Velocity = Movement->Velocity;
	const double Height = Local.Z - 96.0, Gravity = -Movement->GetGravityZ();
	if (LeapFrom < 50.0 && Local.X < 200.0)
	{
		Velocity.X = RdtMend::HoldBack(Local.X, Velocity.X, Height, Velocity.Z, Gravity, 110.0);
	}
	else if (LeapFrom > 50.0 && Local.X > -100.0)
	{
		Velocity.X = -RdtMend::HoldBack(-Local.X, -Velocity.X, Height, Velocity.Z, Gravity, 10.0);
	}
}

void AKiranaCharacter::SetTiny(bool bTiny)
{
	GetCharacterMovement()->JumpZVelocity = bTiny ? TinyJump : 330.0f;
	GetCharacterMovement()->MaxFlySpeed = 260.0f;
	GetCharacterMovement()->BrakingDecelerationFlying = 700.0f;
	bGripping = bAfloat = false;
	Drift = FVector2D::ZeroVector;
}

void AKiranaCharacter::KnockBack(const FVector& From)
{
	const FVector Away = (GetActorLocation() - From).GetSafeNormal2D();
	LaunchCharacter((Away.IsNearlyZero() ? -GetActorForwardVector() : Away) * 620.0 + FVector(0.0, 0.0, 420.0), true, true);
	RdtAsset::Play(this, TEXT("kaget_kirana"), 0.9f);
}

void AKiranaCharacter::Flatten(const FVector& From)
{
	GoOut(EOut::Squash);
}

void AKiranaCharacter::Swim(float DeltaTime)
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	const FVector Feet = House->GetKiranaFeet();
	const bool bKitchen = House->bTiny && Feet.X > RdtGiant::Dam.X1 - 1.0;
	// Seberapa dalam telapak kakinya di bawah permukaan, dalam cm Kirana.
	const double Deep = bKitchen ? (House->Memories.Well.Level - Feet.Z) * RdtGiant::Scale : -1000.0;
	constexpr double Floats = 74.0;
	if (!bAfloat && Deep > Floats && Movement->Velocity.Z <= 0.0 && Movement->MovementMode != MOVE_None)
	{
		bAfloat = true;
		Movement->SetMovementMode(MOVE_Flying);
		ARdtPuffs::Splash(GetWorld(), GetActorLocation() - FVector(0.0, 0.0, 20.0), 30.0f, 10, 6.0f, 190.0f);
		RdtAsset::Play(this, TEXT("cebur"), 0.5f, 1.3f);
	}
	else if (bAfloat && (Deep < Floats - 26.0 || Movement->MovementMode != MOVE_Flying))
	{
		bAfloat = false;
		if (Movement->MovementMode == MOVE_Flying)
		{
			Movement->SetMovementMode(MOVE_Falling);
		}
	}
	if (bAfloat)
	{
		Movement->Velocity.Z = FMath::Clamp((Deep - Floats) * 5.0 + 9.0 * FMath::Sin(GetWorld()->GetTimeSeconds() * 2.4), -240.0, 320.0);
	}
}

void AKiranaCharacter::SetWashed(bool bWashed)
{
	bGripping = false;
	Recover();
	GetMesh()->SetVisibility(!bWashed);
	for (UStaticMeshComponent* Part : Gear)
	{
		Part->SetVisibility(!bWashed && HasGear());
	}
	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->SetMovementMode(bWashed ? MOVE_None : MOVE_Falling);
}

void AKiranaCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	const UHouseStateSubsystem* Home = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	bStaring = Home->Beat == EStoryBeat::Intip && Home->bPeeking && StareTime < 4.6;
	StareTime += bStaring ? DeltaTime : 0.0f;
	const FOyenSim& Oyen = Home->Memories.Oyen;
	// Ditahan sebentar sesudah kena, supaya bola yang mengenai mukanya terlihat.
	const bool bAims = Home->Beat == EStoryBeat::Bos && (Oyen.Mood == EOyen::Peeking || (Oyen.Mood == EOyen::Tangled && Oyen.Time < 1.0));
	WindowView = FMath::FInterpConstantTo(WindowView, bAims ? 1.0 : 0.0, double(DeltaTime), 1.6);
	TickGear(DeltaTime);
	Swim(DeltaTime);
	TickPerch(DeltaTime);

	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FVector2D Pull = RdtTilt::DriftVelocity(House->Tilt);
	const ARdtStairs* Stairs = House->bStairs ? ARdtStairs::Find(GetWorld()) : nullptr;
	const bool bHangs = Stairs && Stairs->GetStand() != ARdtStairs::EStand::Floor;
	// Tampah yang digantung selalu tegak lurus arah bawah, jadi di atasnya tidak ada yang terseret. Peti bawangnya bertepi.
	const bool bSwings = House->bCellar && FMath::Abs(House->GetKiranaFeet().X) < 740.0 && House->GetKiranaFeet().Z > 200.0;
	// Yang beroda ikut jalan ke bawah, jadi yang menumpang tidak terseret dari atasnya.
	const bool bRides = House->bUpper && House->Upper.Stand >= 0 && RdtLantai::Things[House->Upper.Stand].bWheels;
	const bool bSlides = !bGripping && !bHangs && !bSwings && !bRides && !House->IsWashedOut() && GetCharacterMovement()->IsMovingOnGround();
	CatchLift(DeltaTime);
	// Terseretnya ditambah dan dikurangi bertahap, supaya melepas pegangan tidak menyentak.
	Drift = RdtMath::Ease(Drift, bSlides ? Pull : FVector2D::ZeroVector, DeltaTime, bSlides ? 9.0f : 16.0f);
	SlideTime = bSlides && Drift.Size() > 40.0 ? SlideTime + DeltaTime : 0.0;
	TouchTime += DeltaTime;

	// Sanggulnya condong ke sisi rumah yang lebih rendah, jadi arah miring terbaca dari kepalanya juga.
	GetBody()->HairLean = FVector(Pull * 0.035, 0.0).GetClampedToMaxSize(8.0);
	GetBody()->TickLoose(DeltaTime);

	HoldLeap();
	if (bSlides && Drift.Size() > 1.0)
	{
		AddActorWorldOffset(FVector(Drift, 0.0) * DeltaTime, true);
		if (Drift.Size() > 60.0)
		{
			RdtAsset::Vary(this, TEXT("derit_halus"), 3, 0.22f, 0.45f, 1.9f);
		}
	}
}

void AKiranaCharacter::Act(FRdtActing& Acting, float DeltaTime)
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	if (House->IsWashedOut() || ActLadder(Acting) || ActScurry(Acting) || ActRidge(Acting) || ActSwapped(Acting, DeltaTime))
	{
		return;
	}
	// Badannya mencari tegak menurut gravitasi, bukan menurut lantai: condong ke sisi yang lebih tinggi.
	if (bAfloat)
	{
		// Mengapung sambil mendayung dengan lengan baju yang kepanjangan.
		Acting.Flail = 0.45f;
		Acting.Kick = 0.7f;
		return;
	}
	const FVector Down = House->GetInteriorGravity().GetSafeNormal();
	const FVector Uphill = GetActorTransform().InverseTransformVectorNoScale(FVector(-Down.X, -Down.Y, 0.0));
	const double Slope = FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(Uphill.Size(), 0.0, 1.0)));
	const FVector2D Way = FVector2D(Uphill.X, -Uphill.Y).GetSafeNormal();
	Acting.Lean += Way * Slope * (bGripping ? 0.35 : 0.62);
	if ((House->bStairs || (House->bUpper && House->Upper.Stand >= 0)) && !bGripping)
	{
		Balance(Acting);
	}
	if (Clasp)
	{
		const FVector Spot = GetMesh()->GetComponentTransform().InverseTransformPosition(*Clasp);
		for (int32 Side = 0; Side < 2; ++Side)
		{
			const double Sign = Side ? -1.0 : 1.0;
			Acting.Press(Side, Spot + FVector(Sign * ClaspWide, 0.0, 0.0), FVector(-Sign * 0.25, 1.0, 0.1), FVector(-Sign, 0.0, 0.0), 0.35);
		}
		Acting.Gaze = *Clasp;
		return;
	}
	if (House->bAttic)
	{
		// Di pinggir loteng atapnya lebih rendah dari helmnya, jadi ia menunduk.
		const FVector Here = GetActorLocation() - UHouseStateSubsystem::AtticOrigin;
		const double Low = Here.Z - GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 200.0 - (RdtMend::RoofTop - RdtMend::RoofSlope * FMath::Abs(Here.Y));
		const double Duck = FMath::Clamp(Low, 0.0, 34.0);
		Acting.Crouch += float(Duck);
		Acting.Lean.X += Duck * 0.4;
	}
	if (ActInTitip(Acting, DeltaTime) || ActBail(Acting))
	{
		return;
	}

	if (bGripping)
	{
		// Jongkok lebar, kedua lengan baju mencengkeram lantai, gemetar kalau miringnya curam.
		const double Shake = FMath::Clamp((Slope - 12.0) / 20.0, 0.0, 1.0) * 1.1;
		const double Time = GetWorld()->GetTimeSeconds();
		Acting.Crouch = 27.0f + float(Shake * FMath::Sin(Time * 41.0));
		Acting.Straddle = 7.0f;
		Acting.Lean.X += 27.0;
		for (int32 Side = 0; Side < 2; ++Side)
		{
			const double Sign = Side ? -1.0 : 1.0;
			Acting.Press(Side, FVector(Sign * 24.0 + Shake * FMath::Sin(Time * 37.0 + Side), 34.0, 1.0), FVector(Sign * 0.2, 1.0, -0.05), FVector(0.0, 0.0, -1.0), 0.42);
		}
		if (Slope > 10.0)
		{
			// Memandang ke arah lawannya: sisi yang turun, tempat lubangnya menganga.
			Acting.Gaze = GetActorLocation() + FVector(Down.X, Down.Y, 0.0).GetSafeNormal() * 300.0;
		}
		return;
	}
	if (House->Handle.Phase == EHandlePhase::Held)
	{
		// Gagang keran seukuran setir dipeluk di depan dada sampai terpasang.
		const double Bob = 1.2 * FMath::Sin(GetWorld()->GetTimeSeconds() * 9.0) * FMath::Clamp(GetVelocity().Size2D() / 200.0, 0.0, 1.0);
		for (int32 Side = 0; Side < 2; ++Side)
		{
			const double Sign = Side ? -1.0 : 1.0;
			Acting.Grab(Side, FVector(Sign * 9.0, 34.0, 78.0 + Bob), FVector(Sign * 0.15, 1.0, 0.0), FVector(0.0, 0.0, 1.0), 2.0, FVector::XAxisVector);
		}
		Acting.Lean.X -= 5.0;
		return;
	}
	FanTime += DeltaTime;
	ClapTime += DeltaTime;
	CutTime += DeltaTime;
	const EUmbrella Umbrella = GetUmbrella();
	if (Umbrella == EUmbrella::Glide)
	{
		// Menggantung di gagang payung dengan satu tangan, kakinya berayun santai.
		const double Time = GetWorld()->GetTimeSeconds();
		Acting.Flail = 0.0f;
		Acting.Kick = 0.3f;
		Acting.Grab(1, NearHead(FVector(-24.0, 15.0, 14.0)), FVector(0.15, 1.0, 0.5), FVector(1.0, 0.0, 0.0), 1.9, FVector::ZAxisVector);
		Acting.Hands[0] = FVector(42.0, 4.0 + 3.0 * FMath::Sin(Time * 4.0), 82.0 + 4.0 * FMath::Sin(Time * 5.0));
		Acting.Lean += FVector2D(5.0, 3.0 * FMath::Sin(Time * 3.0));
		return;
	}
	if (Umbrella == EUmbrella::Bowl)
	{
		for (int32 Side = 0; Side < 2; ++Side)
		{
			// Menyangga tudungnya dari bawah, seperti membawa nampan besar.
			const double Sign = Side ? -1.0 : 1.0;
			Acting.Press(Side, NearHead(FVector(Sign * 21.0, 13.0, 22.0)), FVector(Sign * 0.55, 0.45, 0.55), FVector(-Sign * 0.3, 0.0, 1.0), 0.2);
		}
		Acting.Gaze = House->GetRoomSpace().TransformPosition(House->Soup.GetLeafInside());
		return;
	}
	if (FanTime < 0.3)
	{
		// Mengibas ke bawah ke mulut tungku.
		const double Wave = FMath::Sin(FanTime / 0.3 * UE_DOUBLE_TWO_PI);
		for (int32 Side = 0; Side < 2; ++Side)
		{
			// Tangan kanan memegang kipas, tangan kiri menjauh dari panas.
			if (Side)
			{
				Acting.Grab(1, FVector(-15.0, 34.0, 64.0 + 11.0 * Wave), FVector(0.25, 0.8, -0.6), FVector(1.0, 0.0, 0.1), 1.2, FVector(0.1, 1.0, 0.1 + 0.45 * Wave));
			}
			else
			{
				Acting.Hands[0] = FVector(34.0, 4.0, 62.0 - 4.0 * Wave);
			}
		}
		Acting.Lean.X += 10.0;
		return;
	}
	if (ClapTime < 0.34)
	{
		// Telapaknya bertemu tepat saat bunyinya, lalu membuka lagi.
		const double Open = FMath::SmoothStep(0.07, 0.30, ClapTime);
		for (int32 Side = 0; Side < 2; ++Side)
		{
			const double Sign = Side ? -1.0 : 1.0;
			Acting.Press(Side, FVector(Sign * (0.4 + 17.0 * Open), 33.0, 90.0), FVector(0.0, 0.8, 0.7), FVector(-Sign, 0.0, 0.0), 0.08);
		}
		Acting.Crouch += 4.0f * float(1.0 - Open);
		return;
	}
	if (GetCut() >= 0.0 && !House->IsAway())
	{
		// Tangan kanan di gagang pisau, tangan kiri menahan batang serehnya di belakang mata pisau.
		const FVector Board = UHouseStateSubsystem::InteriorOrigin + RdtCellar::Board;
		const FTransform& Space = GetMesh()->GetComponentTransform();
		const double Edge = House->Soup.GetEdge(), Lift = RdtCellar::Lift(CutTime);
		const FTransform Blade(FRotator(-16.0 * Lift, -90.0, 0.0), Board + FVector(Edge, 9.0, 0.3 + 5.5 * Lift));
		Acting.Grab(1, Space.InverseTransformPosition(Blade.TransformPosition(FVector(-7.0, 0.0, 2.9))), FVector(0.3, 0.7, -0.7), FVector(0.9, 0.0, -0.3), 1.5, Space.InverseTransformVectorNoScale(Blade.GetUnitAxis(EAxis::X)));
		Acting.Press(0, Space.InverseTransformPosition(Board + FVector(Edge + 10.0, 1.0, 4.2)), FVector(-0.35, 1.0, -0.1), FVector(0.0, 0.0, -1.0), 0.5);
		Acting.Gaze = Board + FVector(Edge, 0.0, 0.0);
		Acting.Lean.X += 7.0 + 2.0 * (1.0 - Lift);
		return;
	}
	if (SlideTime > 0.0)
	{
		const float Panic = FMath::Clamp(float(Drift.Size()) / 170.0f, 0.0f, 1.0f);
		Acting.Flail = FMath::Max(Acting.Flail, Panic);
		Acting.Crouch += 5.0f * Panic;
		Acting.Straddle += 4.0f * Panic;
		if (SlideTime > 0.35 && SlideTime - DeltaTime <= 0.35 && Panic > 0.5f)
		{
			RdtAsset::Play(this, TEXT("kaget_kirana"), 0.4f, 1.12f);
		}
	}
	const FVector Near = GetMesh()->GetComponentTransform().InverseTransformPosition(TouchSpot);
	// Yang sudah terlewati atau terlalu jauh tidak dikejar tangannya sampai badannya terpuntir.
	if (TouchTime < 0.5 && Near.Y > 6.0 && FVector::Dist(Near, FVector(0.0, 6.0, 95.0)) < 95.0)
	{
		// Benda setinggi dada disentuh dengan telapak ke depan, yang rendah dari atas.
		const double Low = 1.0 - FMath::SmoothStep(48.0, 74.0, Near.Z);
		Acting.Press(Near.X > 0.0 ? 0 : 1, Near, FMath::Lerp(FVector(0.0, 0.4, 0.9), FVector(0.0, 1.0, -0.1), Low), FMath::Lerp(FVector(0.0, 1.0, 0.0), FVector(0.0, 0.2, -1.0), Low), 0.35);
		Acting.Gaze = TouchSpot;
		Acting.Lean.X += 7.0;
	}
	else if (House->bPeeking && House->Damar.IsValid() && House->Tilt.Size() < 8.0 && GetCharacterMovement()->Velocity.IsNearlyZero(20.0))
	{
		// Ada wajah raksasa di sisi rumah yang terbuka.
		Acting.Gaze = AOutsideView::GetFace(*House);
	}
	if (FallTime > 0.0 && FallTime - DeltaTime <= 0.55 && FallTime > 0.55)
	{
		RdtAsset::Play(this, TEXT("kaget_kirana"), 0.7f);
	}
}

void AKiranaCharacter::Fidget(FRdtActing& Acting, int32 Kind, double Time)
{
	const double In = FMath::Clamp(FMath::Min(Time, 1.9 - Time) * 4.0, 0.0, 1.0);
	switch (Kind % 3)
	{
	case 1:
		// Membetulkan kacamata yang melorot dengan ujung lengan baju.
		Acting.Hands[1] = NearHead(FVector(-13.0, 25.0, 1.0 + 2.5 * FMath::Sin(FMath::Min(Time, 1.2) * 5.0)));
		Acting.Lean.X += 4.0 * In;
		break;
	case 2:
		// Mengepak-ngepakkan lengan baju yang kepanjangan, seperti anak penguin.
		Acting.Flail = 0.55f * float(In);
		Acting.Crouch += 2.5f * float(In * FMath::Abs(FMath::Sin(Time * 9.0)));
		RdtAsset::Vary(this, TEXT("kibas"), 1, 0.35f, 0.26f, 1.1f);
		break;
	default:
		Acting.Gaze = GetActorLocation() + GetActorForwardVector().RotateAngleAxis(FMath::Sin(Time * 3.4) * 58.0, FVector::UpVector) * 300.0 + FVector(0.0, 0.0, 60.0);
		if (Time < 0.02)
		{
			RdtAsset::Play(this, TEXT("gumam_") + Who, 0.3f, 1.05f);
		}
		break;
	}
}

void AKiranaCharacter::PlayStep(float Loudness)
{
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FVector Feet = House->GetKiranaFeet();
	const double Depth = FWaterShape::Surface(House->Water, House->Tilt, Feet.X, Feet.Y) - Feet.Z;
	if (!House->bTiny && House->Water.IsWet() && Depth > 2.0 && Feet.X > 200.0)
	{
		RdtAsset::Vary(this, TEXT("langkah_air"), 4, 0.55f * Loudness, 0.1f);
		ARdtPuffs::Splash(GetWorld(), GetActorLocation() - FVector(0.0, 0.0, 96.0 - FMath::Min(Depth, 60.0)), 10.0f, 4, 5.0f, 120.0f);
		return;
	}
	if (House->bOutside)
	{
		const UStaticMeshComponent* Ground = Cast<UStaticMeshComponent>(GetMovementBaseObject());
		const bool bPlank = Ground && GetNameSafe(Ground->GetStaticMesh()).StartsWith(TEXT("SM_Papan"));
		RdtAsset::Vary(this, bPlank ? TEXT("langkah_kayu") : FMath::Abs(Feet.Y) < 130.0 ? TEXT("langkah_tanah") : TEXT("langkah_rumput"), 4, 0.55f * Loudness, 0.08f, bPlank ? 0.9f : 1.0f);
		return;
	}
	// Letak kedua karpet sama dengan lantai() di Tools/buat_isi.py.
	if (House->bCellar)
	{
		RdtAsset::Vary(this, Feet.Z > 200.0 && Feet.Z < 292.0 && Feet.X > -700.0 && Feet.X < 600.0 ? TEXT("langkah_karpet") : TEXT("langkah_ubin"), 4, 0.5f * Loudness, 0.08f);
		return;
	}
	if (House->bStairs)
	{
		// Cucian empuk di lantai, roda pedati, atau papan tangga yang berongga.
		const ARdtStairs* Stairs = ARdtStairs::Find(GetWorld());
		const bool bCloth = Feet.Z < 14.0 && Feet.X > -300.0 && Feet.X < 370.0 && Feet.Y < 20.0;
		const bool bHangs = Stairs && Stairs->GetStand() != ARdtStairs::EStand::Floor;
		RdtAsset::Vary(this, bCloth ? TEXT("langkah_karpet") : TEXT("langkah_kayu"), 4, 0.55f * Loudness, 0.08f, bHangs ? 1.2f : Feet.Z > 60.0 ? 0.8f : 0.95f);
		if (Feet.Z > 60.0 && FMath::FRand() < 0.35f)
		{
			RdtAsset::Vary(this, TEXT("derit_halus"), 3, 0.2f * Loudness, 0.5f, FMath::FRandRange(1.2f, 1.6f));
		}
		return;
	}
	const bool bRug = Feet.Z < 20.0 && ((Feet.X > -555.0 && Feet.X < -158.0 && Feet.Y > 74.0 && Feet.Y < 232.0) || FVector2D::Distance(FVector2D(Feet), FVector2D(300.0, 10.0)) < 75.0);
	// Di atas lemari bunyinya lebih berongga.
	RdtAsset::Vary(this, bRug ? TEXT("langkah_karpet") : TEXT("langkah_kayu"), 4, 0.5f * Loudness, 0.08f, House->bTiny ? 1.35f : Feet.X > -110.0 && Feet.X < 210.0 ? 0.82f : 1.0f);
}

void AKiranaCharacter::CalcCamera(float DeltaTime, FMinimalViewInfo& OutResult)
{
	if (WatchHands(OutResult) || ScurryCamera(OutResult) || RidgeCamera(DeltaTime, OutResult) || GuardCamera(DeltaTime, OutResult))
	{
		return;
	}
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	if (House->IsWashedOut() && House->House.IsValid() && House->Damar.IsValid())
	{
		// Dari depan saku: Kirana sebesar jempol, dan wajah kakaknya memenuhi langit.
		const AActor* Brother = House->Damar.Get();
		const FVector Focus = Brother->GetActorTransform().TransformPosition(FVector(8.0, 8.0, 20.0));
		OutResult.Location = Brother->GetActorTransform().TransformPosition(FVector(82.0, 20.0, 5.0));
		OutResult.Rotation = (Focus - OutResult.Location).Rotation();
		OutResult.FOV = 72.0f;
		return;
	}

	if (bStaring)
	{
		// Dari dinding belakang: Kirana kecil di antara dua jendela depan, masing-masing berisi satu mata raksasa.
		const FVector Here = GetActorLocation() - UHouseStateSubsystem::InteriorOrigin;
		const FVector Between = AOutsideView::Windows;
		constexpr double Back = -190.0;
		// Tempat berdiri kamera supaya adiknya jatuh tepat di antara kedua jendela.
		const double Reach = (Between.Y - Back) / FMath::Max(60.0, Here.Y - Back);
		const double Side = Reach > 1.05 ? FMath::Clamp((Here.X * Reach - Between.X) / (Reach - 1.0), -520.0, 90.0) : Between.X;
		const FVector From(Side, Back, 205.0);
		OutResult.Location = UHouseStateSubsystem::InteriorOrigin + From;
		OutResult.Rotation = (Between - FVector(0.0, 0.0, 30.0) - From).Rotation();
		OutResult.FOV = 84.0f;
		return;
	}

	if (House->Lamps.bPeer && House->House.IsValid())
	{
		const FTransform Eye = ARdtGutter::GetEye(*House);
		OutResult.Location = Eye.GetLocation();
		OutResult.Rotation = Eye.Rotator();
		OutResult.FOV = 46.0f;
		return;
	}

	// Yang tersiram dilihat dari dalam lotengnya, bukan dari lensa atau dari balik kaca lampunya.
	if (House->IsAtLamp() && IsDown())
	{
		const FVector Chest = GetActorLocation() + FVector(0.0, 0.0, 20.0);
		const FVector Away = (Chest - UHouseStateSubsystem::InteriorOrigin - RdtStairs::Lamp).GetSafeNormal2D(UE_SMALL_NUMBER, FVector(1.0, 0.0, 0.0));
		OutResult.Location = Chest + Away * 230.0 + FVector(0.0, 0.0, 80.0);
		OutResult.Rotation = (Chest - OutResult.Location).Rotation();
		OutResult.FOV = 70.0f;
		return;
	}
	if (House->IsAtLamp() && !IsDown() && House->House.IsValid())
	{
		const FConfluenceSim& Sim = House->Confluence;
		OutResult.Location = ARdtConfluence::At(ARdtConfluence::GetEye(*House));
		FVector Way = Sim.GetWay();
		if (Sim.bValve)
		{
			// Di keran ia mengintip ke yang sedang diairinya, tanpa lampunya.
			const FVector Aim = Sim.Stage == EConfluence::Log ? Sim.GetLog() + FVector(0.0, 0.0, 60.0) : Sim.Stage == EConfluence::Scale ? Sim.GetBridge(FMath::Max(0.35, Sim.Across)) : RdtConfluence::WheelHub + FVector(0.0, 0.0, 180.0);
			Way = ARdtConfluence::At(Aim) - OutResult.Location;
		}
		OutResult.Rotation = Way.Rotation();
		OutResult.FOV = 62.0f;
		return;
	}

	if (House->Mend.bScope)
	{
		OutResult.Location = RdtMend::Eye;
		OutResult.Rotation = House->Mend.GetScopeWay().Rotation();
		OutResult.FOV = 62.0f;
		return;
	}

	if (House->bOutside)
	{
		// Di luar, sebesar biasa: kamera pundak biasa, tanpa kemiringan rumah.
		const FVector Nape = GetSmoothLocation() + FVector(0.0, 0.0, 45.0);
		OutResult.Rotation = GetControlRotation();
		OutResult.Location = PullIn(Nape, Nape - GetControlRotation().Vector() * 430.0, DeltaTime);
		OutResult.FOV = 80.0f;
		return;
	}

	const FQuat Offset = RdtTilt::CameraOffset(House->Tilt, CameraFollow);
	const FQuat View = Offset * GetControlRotation().Quaternion();
	const FVector Neck = GetSmoothLocation() + FVector(0.0, 0.0, 45.0);
	OutResult.Location = Neck - View.GetForwardVector() * 430.0;
	OutResult.Rotation = View.Rotator();
	OutResult.FOV = 80.0f;
	// Semua ruangan hanya punya dinding bagian dalam. Dari luar dindingnya tembus pandang dan ruangannya tampak bolong,
	// jadi kameranya selalu di dalam, kecuali di sisi depan rumah yang memang terbuka seperti rumah boneka.
	const FVector Origin = House->bAttic ? UHouseStateSubsystem::AtticOrigin : House->bCellar ? UHouseStateSubsystem::CellarOrigin : House->bStairs ? UHouseStateSubsystem::StairsOrigin : House->bUpper ? UHouseStateSubsystem::UpperOrigin
		: House->bTiny ? UHouseStateSubsystem::GiantOrigin : UHouseStateSubsystem::InteriorOrigin;
	RdtView::FRoom Room;
	if (House->bAttic)
	{
		Room = {FBox(FVector(-960.0, -495.0, -1.0e5), FVector(960.0, 495.0, 372.0)), false, RdtMend::RoofSlope, RdtMend::RoofTop - 18.0};
	}
	else if (House->bCellar)
	{
		Room.Walls = FBox(FVector(-1140.0, -470.0, -1.0e5), FVector(1140.0, 470.0, 555.0));
	}
	else if (House->bStairs)
	{
		Room.Walls = FBox(FVector(-RdtStairs::LX + 38.0, -RdtStairs::LY + 45.0, -1.0e5), FVector(RdtStairs::LX - 38.0, RdtStairs::LY - 38.0, RdtStairs::High - 40.0));
	}
	else
	{
		const double Size = House->bTiny ? RdtGiant::Scale : 1.0;
		Room.Walls = FBox(FVector(-600.0 * Size + 38.0, -250.0 * Size + 46.0, -1.0e5), FVector(600.0 * Size - 38.0, 250.0 * Size - 24.0, House->bUpper ? 376.0 : 1.0e5));
		Room.bFront = true;
	}
	const RdtView::FShot Shot = RdtView::StayInside(Neck - Origin, View, 430.0, Room);
	OutResult.Location = Origin + Shot.Location;
	OutResult.Rotation = Shot.Rotation.Rotator();
	if (Shot.Open < 0.5)
	{
		// Lemari dan perabot lain juga kosong di dalamnya.
		OutResult.Location = PullIn(Neck, OutResult.Location, DeltaTime, !House->bCellar && !House->bStairs);
	}
	else
	{
		CameraReach = RdtMath::Ease(CameraReach, 1.0, double(DeltaTime), 4.0);
		OutResult.Location = FMath::Lerp(Neck, OutResult.Location, CameraReach);
	}
	if (House->IsAway())
	{
		return;
	}

	if (House->bTiny)
	{
		// Rel mainan melintang tepat di jalur kamera. Kameranya maju sedikit saat mendekati rel.
		const FVector Spot = (OutResult.Location - UHouseStateSubsystem::GiantOrigin) / RdtGiant::Scale;
		if (Spot.X > -540.0 && Spot.X < -170.0)
		{
			const double Track = 155.0 * (-180.0 - Spot.X) / 340.0;
			const double Near = FMath::Clamp(1.5 - FMath::Abs(Spot.Y - 30.0) / 14.0, 0.0, 1.0) * FMath::Clamp(1.5 - FMath::Abs(Spot.Z - Track) / 18.0, 0.0, 1.0);
			OutResult.Location = FMath::Lerp(Neck, OutResult.Location, 1.0 - 0.5 * Near);
		}
	}
	if (WindowView > 0.0 && House->bTiny)
	{
		// Bola benang, Kirana, dan mata Oyen harus terlihat dalam satu gambar, kalau tidak "segaris" tidak ada artinya.
		// Kameranya rendah, supaya kaki Kirana tetap di atas kotak dialog.
		const FVector From = Neck + FVector(0.0, 330.0, -10.0);
		const FVector Window = UHouseStateSubsystem::GiantOrigin + House->Memories.Oyen.GetWindow() * RdtGiant::Scale;
		const FVector Way = 1.7 * (Neck - FVector(0.0, 0.0, 30.0) - From).GetSafeNormal() + (Window - From).GetSafeNormal();
		const FQuat Look = RdtTilt::CameraOffset(FVector2D(House->Tilt.X, 0.0), CameraFollow) * Way.ToOrientationQuat();
		const double Alpha = FMath::SmoothStep(0.0, 1.0, WindowView);
		OutResult.Location = FMath::Lerp(OutResult.Location, From, Alpha);
		OutResult.Rotation = FQuat::Slerp(View, Look, Alpha).Rotator();
		OutResult.FOV = FMath::Lerp(80.0, 92.0, Alpha);
	}

	if (!House->bTiny)
	{
		// Dari belakang, punggung Kirana menutupi talenannya. Selama mengiris ia berdiri di sisi talenan dan kameranya pindah ke seberangnya, melihat muka dan tangannya, dan kembali begitu ia pergi atau daunnya jatuh.
		const bool bChops = CutTime < 1.3 && House->Soup.Leaf != FSoupSim::ELeaf::Inside && FVector::Dist2D(GetActorLocation() - UHouseStateSubsystem::InteriorOrigin, RdtCellar::BoardStand) < 70.0;
		ChopView = FMath::FInterpConstantTo(ChopView, bChops ? 1.0 : 0.0, double(DeltaTime), bChops ? 1.8 : 2.6);
		if (ChopView > 0.0)
		{
			const FVector Board = UHouseStateSubsystem::InteriorOrigin + RdtCellar::Board;
			const FVector From = Board + FVector(56.0, 58.0, 118.0);
			const double Alpha = FMath::SmoothStep(0.0, 1.0, ChopView);
			OutResult.Location = FMath::Lerp(OutResult.Location, From, Alpha);
			OutResult.Rotation = FQuat::Slerp(OutResult.Rotation.Quaternion(), (Board + FVector(-10.0, 16.0, -6.0) - From).ToOrientationQuat(), Alpha).Rotator();
			OutResult.FOV = FMath::Lerp(80.0, 78.0, Alpha);
		}
	}

	if (!House->bTiny)
	{
		// Jatuh ke lubang ditonton dari atas bibirnya. Kamera yang ikut turun hanya akan melihat bagian dalam tanah.
		const bool bDown = GetActorLocation().Z < UHouseStateSubsystem::InteriorOrigin.Z + 60.0;
		PitView = FMath::FInterpConstantTo(PitView, bDown ? 1.0 : 0.0, double(DeltaTime), bDown ? 5.0 : 3.0);
		if (PitView > 0.0)
		{
			FVector From = GetActorLocation() - FRotator(0.0, GetControlRotation().Yaw, 0.0).Vector() * 150.0;
			From.Z = UHouseStateSubsystem::InteriorOrigin.Z + 270.0;
			const double Alpha = FMath::SmoothStep(0.0, 1.0, PitView);
			OutResult.Location = FMath::Lerp(OutResult.Location, From, Alpha);
			OutResult.Rotation = FQuat::Slerp(OutResult.Rotation.Quaternion(), (GetActorLocation() - From).ToOrientationQuat(), Alpha).Rotator();
		}
	}

	// Dari bawah garis atap, genteng membingkai ruangan. Dari atas, genteng akan menutupinya.
	if (!Roof.IsValid())
	{
		for (TActorIterator<AActor> It(GetWorld()); It; ++It)
		{
			if (It->ActorHasTag(TEXT("BingkaiAtap")))
			{
				Roof = *It;
				break;
			}
		}
	}
	if (Roof.IsValid() && !House->bTiny)
	{
		const double Height = OutResult.Location.Z - UHouseStateSubsystem::InteriorOrigin.Z;
		Roof->SetActorHiddenInGame(Perch > 0.0 || Height > (Roof->IsHidden() ? 285.0 : 300.0));
	}
	PerchCamera(OutResult);
}
