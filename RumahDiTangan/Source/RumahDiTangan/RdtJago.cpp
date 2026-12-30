#include "RdtJago.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "HouseCarried.h"
#include "HouseStateSubsystem.h"
#include "RdtMath.h"
#include "RdtPuffs.h"
#include "RdtSound.h"

namespace
{
	// Letak sendi di model, cm, telapak kaki di z = 0.
	const FVector Hip(0.0, 0.0, 36.0), Neck(11.0, 0.0, 60.0), Rump(-19.0, 0.0, 58.0), Shoulder(7.0, 19.5, 58.0), Thigh(0.0, 9.0, 36.0), Chin(26.0, 0.0, 81.0);
	/** Tingginya 1 meter lebih sedikit, sepinggang temannya. */
	constexpr double Beside = 0.95;
	/** Bertahan sekian detik sesudah bicara, supaya tidak keluar masuk di antara dua obrolan. */
	constexpr double Linger = 7.0;
	/** Dilihat dari kamera: ke depan, ke samping. Yang disukai lebih dulu. */
	const FVector2D Places[] = {{210.0, 150.0}, {210.0, -150.0}, {130.0, 180.0}, {130.0, -180.0}, {290.0, 110.0}, {290.0, -110.0}, {40.0, 190.0}, {40.0, -190.0}, {250.0, 230.0}, {250.0, -230.0}, {-40.0, 170.0}, {-40.0, -170.0}, {360.0, 0.0}};
}

UStaticMeshComponent* ARdtJago::Add(const TCHAR* Name, const TCHAR* Mesh, USceneComponent* Parent, const FVector& At)
{
	UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
	Part->SetupAttachment(Parent);
	Part->SetRelativeLocation(At);
	Part->SetCollisionProfileName(TEXT("NoCollision"));
	Wanted.Add({Part, Mesh});
	return Part;
}

ARdtJago::ARdtJago()
{
	PrimaryActorTick.bCanEverTick = false;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	RootComponent->SetMobility(EComponentMobility::Movable);
	Body = Add(TEXT("Badan"), TEXT("SM_JagoBadan"), RootComponent, Hip);
	Tail = Add(TEXT("Ekor"), TEXT("SM_JagoEkor"), Body, Rump - Hip);
	Head = Add(TEXT("Kepala"), TEXT("SM_JagoKepala"), Body, Neck - Hip);
	Lids = Add(TEXT("Kelopak"), TEXT("SM_JagoKelopak"), Head, FVector::ZeroVector);
	Jaw = Add(TEXT("Paruh"), TEXT("SM_JagoParuh"), Head, Chin - Neck);
	for (int32 Side = 0; Side < 2; ++Side)
	{
		const FVector Turn(1.0, Side ? -1.0 : 1.0, 1.0);
		Wings[Side] = Add(Side ? TEXT("SayapKiri") : TEXT("SayapKanan"), TEXT("SM_JagoSayap"), Body, (Shoulder - Hip) * Turn);
		Legs[Side] = Add(Side ? TEXT("KakiKiri") : TEXT("KakiKanan"), TEXT("SM_JagoKaki"), RootComponent, Thigh * Turn);
		Wings[Side]->SetRelativeScale3D(Turn);
		Legs[Side]->SetRelativeScale3D(Turn);
	}
}

void ARdtJago::BeginPlay()
{
	for (const TPair<UStaticMeshComponent*, FString>& Part : Wanted)
	{
		Part.Key->SetStaticMesh(RdtAsset::Mesh(*Part.Value));
	}
	Super::BeginPlay();
	SetActorHiddenInGame(true);
}

FVector ARdtJago::GetHead() const
{
	return Head->GetComponentTransform().TransformPosition(FVector(6.0, 0.0, 24.0));
}

bool ARdtJago::FindSpot(const FWish& Wish, FVector& Found) const
{
	const UWorld* World = GetWorld();
	const double Half = 96.0;
	const FVector Feet = Wish.Person->GetActorLocation() - FVector(0.0, 0.0, Half);
	const FRotator Flat(0.0, Wish.View.Yaw, 0.0);
	FCollisionQueryParams Query(NAME_None, false, Wish.Person);
	if (const UHouseStateSubsystem* House = World->GetSubsystem<UHouseStateSubsystem>())
	{
		Query.AddIgnoredActor(House->House.Get());
	}
	double Best = -1e9;
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(Places); ++Index)
	{
		const FVector Flank = Feet + Flat.RotateVector(FVector(Places[Index].X, Places[Index].Y, 0.0));
		const FVector High = Flank + FVector(0.0, 0.0, FMath::Min(190.0, Wish.Ceiling - 40.0));
		FHitResult Hit;
		if (!World->SweepSingleByChannel(Hit, High, Flank - FVector(0.0, 0.0, 110.0), FQuat::Identity, ECC_Pawn, FCollisionShape::MakeSphere(20.0f), Query) || Hit.bStartPenetrating || Hit.ImpactNormal.Z < 0.82)
		{
			continue;
		}
		const FVector Ground(High.X, High.Y, Hit.ImpactPoint.Z);
		const double Rise = Ground.Z - Feet.Z;
		// Badannya muat, dan tidak ada dinding di antara keduanya.
		if (Rise + 115.0 > Wish.Ceiling || World->OverlapAnyTestByChannel(Ground + FVector(0.0, 0.0, 66.0), FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(24.0f, 48.0f), Query)
			|| World->LineTraceTestByChannel(Feet + FVector(0.0, 0.0, 150.0), Ground + FVector(0.0, 0.0, 90.0), ECC_Pawn, Query))
		{
			continue;
		}
		// Kepalanya harus terlihat kamera, tidak di belakang perabot atau pohon.
		const FVector Face = Ground + FVector(0.0, 0.0, 80.0);
		const FVector Way = Wish.View.UnrotateVector(Face - Wish.Eye);
		const bool bSeen = Way.X > 60.0 && FMath::Abs(Way.Y) < 0.42 * Way.X && FMath::Abs(Way.Z) < 0.5 * Way.X && !World->LineTraceTestByChannel(Wish.Eye, Face, ECC_Visibility, Query);
		// Tempat yang sama dipertahankan selama masih bagus, supaya tidak mondar-mandir.
		const double Score = (bSeen ? 0.0 : -20.0) - Index * 0.6 - FMath::Abs(Rise) * 0.02 - (State == EState::Home ? 0.0 : FVector::Dist(Ground, Spot) * 0.004);
		if (Score > Best)
		{
			Best = Score;
			Found = Ground;
		}
	}
	return Best > -19.0;
}

void ARdtJago::LeapTo(const FVector& Goal, double SizeAfter, bool bHome, bool bGround)
{
	State = EState::Leap;
	From = Spot;
	To = Goal;
	SizeFrom = Size;
	SizeTo = SizeAfter;
	LeapTime = 0.0;
	const double Far = FVector::Dist(From, To);
	LeapLong = FMath::Clamp(0.34 + Far / 900.0, 0.42, 0.95);
	LeapHigh = FMath::Clamp(40.0 + Far * 0.16, 45.0, 120.0);
	bGoesHome = bHome;
	bLandsHard = bGround;
	SquashSpeed += 3.0;
}

void ARdtJago::Move(const FWish& Wish, double Dt)
{
	Dt = FMath::Min(Dt, 0.1);
	Clock += Dt;
	Talk = RdtMath::Ease(Talk, Wish.bTalks ? 1.0 : 0.0, Dt, 11.0);
	Stay = Wish.bTalks ? Linger : Stay - Dt;
	Rest -= Dt;
	const bool bWants = Wish.Person && Wish.bFree && Stay > 0.0;

	if (Wish.Window.IsSet())
	{
		// Kepala raksasa di luar jendela: naik dan turun saja.
		State = EState::Home;
		Drift.X = RdtMath::Ease(Drift.X, bWants ? 1.0 : 0.0, Dt, 6.0);
		Spot = Wish.Window->GetLocation() - FVector(0.0, 0.0, 190.0 * (1.0 - Drift.X)) * Wish.Window->GetScale3D().Z;
		Size = Wish.Window->GetScale3D().X;
		Yaw = Wish.Window->Rotator().Yaw;
		SetActorHiddenInGame(Drift.X < 0.02);
		Pose(Wish, Dt);
		return;
	}
	const bool bNested = Wish.Nest.IsSet();
	if (State == EState::Home)
	{
		if (bNested)
		{
			Spot = Wish.Nest->GetLocation();
			Size = Wish.Nest->GetScale3D().X;
			Yaw = Wish.Nest->Rotator().Yaw;
		}
		// Atapnya sedang dibuka untuk diintip: tidak ada bubungan untuk dihinggapi.
		SetActorHiddenInGame(!bNested || Wish.bRoofless);
		FVector Goal;
		// Hanya datang saat memang mau bicara, bukan menyusul sesudah selesai.
		if (bWants && Wish.bTalks)
		{
			const bool bGround = FindSpot(Wish, Goal);
			if (!bGround)
			{
				Goal = Wish.Person->GetActorLocation() + FRotator(0.0, Wish.View.Yaw, 0.0).RotateVector(FVector(230.0, 165.0, FMath::Min(20.0, Wish.Ceiling - 230.0)));
			}
			if (!bNested)
			{
				Spot = Goal + FVector(0.0, 0.0, FMath::Clamp(Wish.Ceiling - (Goal.Z - Wish.Person->GetActorLocation().Z + 96.0) - 100.0, 30.0, 150.0));
				Size = 0.25;
				Yaw = FMath::RadiansToDegrees(FMath::Atan2(Wish.Eye.Y - Goal.Y, Wish.Eye.X - Goal.X));
				ARdtPuffs::Dust(GetWorld(), Spot + FVector(0.0, 0.0, 40.0), FVector(16.0), 7, 9.0f, 90.0f);
				SetActorHiddenInGame(false);
			}
			RdtAsset::Play(Wish.Person, TEXT("kibas"), 0.35f, 0.9f);
			LeapTo(Goal, Beside, false, bGround);
		}
	}
	else if (State == EState::Leap)
	{
		LeapTime += Dt;
		if (bGoesHome && bNested)
		{
			// Atapnya ikut berjalan bersama Damar.
			To = Wish.Nest->GetLocation();
			SizeTo = Wish.Nest->GetScale3D().X;
		}
		const double T = FMath::Clamp(LeapTime / LeapLong, 0.0, 1.0), S = T * T * (3.0 - 2.0 * T);
		Spot = FMath::Lerp(From, To, S) + FVector(0.0, 0.0, LeapHigh * 4.0 * T * (1.0 - T));
		Size = FMath::Lerp(SizeFrom, SizeTo, bGoesHome ? S * S : FMath::Sqrt(S));
		// Lintasannya memutar di pinggir layar. Kalau lewat tepat di depan kamera, ekornya menutupi Damar.
		const FVector Seen = Wish.View.UnrotateVector(Spot + FVector(0.0, 0.0, 70.0 * Size) - Wish.Eye);
		const double Side = Wish.View.UnrotateVector(To - Wish.Eye).Y < 0.0 ? -1.0 : 1.0;
		const double Close = (1.0 - FMath::SmoothStep(190.0, 340.0, Seen.X)) * FMath::SmoothStep(-170.0, -50.0, Seen.X) * FMath::Min(1.0, 7.0 * T * (1.0 - T));
		Spot += FRotator(0.0, Wish.View.Yaw, 0.0).RotateVector(FVector(0.0, Side * FMath::Max(0.0, 0.75 * FMath::Max(Seen.X, 0.0) + 85.0 * Size - Side * Seen.Y) * Close, 0.0));
		if (const FVector Way = To - From; Way.Size2D() > 60.0 && T < 0.7)
		{
			Yaw += FMath::FindDeltaAngleDegrees(Yaw, FMath::RadiansToDegrees(FMath::Atan2(Way.Y, Way.X))) * RdtMath::Share(Dt, 12.0);
		}
		if (T >= 1.0)
		{
			if (bGoesHome)
			{
				State = EState::Home;
				if (!bNested)
				{
					ARdtPuffs::Dust(GetWorld(), Spot + FVector(0.0, 0.0, 30.0), FVector(14.0), 6, 8.0f, 80.0f);
				}
				SetActorHiddenInGame(!bNested);
			}
			else
			{
				State = bLandsHard ? EState::Stand : EState::Hover;
				Drift = FVector::ZeroVector;
				Rest = 0.7;
				Lost = 0.0;
				if (bLandsHard)
				{
					SquashSpeed -= 5.5;
					ARdtPuffs::Dust(GetWorld(), Spot, FVector(14.0, 14.0, 3.0), 4, 6.0f, 60.0f);
					RdtAsset::Vary(Wish.Person ? static_cast<const UObject*>(Wish.Person) : GetWorld(), TEXT("bentur_logam"), 3, 0.14f, 0.1f, 1.7f);
				}
			}
		}
	}
	else
	{
		const FVector Way = Wish.Person ? Wish.Person->GetActorLocation() - Spot : FVector::ZeroVector;
		const double Far = Way.Size2D();
		if (!bWants || Far > 1500.0)
		{
			LeapTo(bNested ? Wish.Nest->GetLocation() : Spot + FVector(0.0, 0.0, 130.0), bNested ? Wish.Nest->GetScale3D().X : 0.2, true, false);
			RdtAsset::Play(Wish.Person ? static_cast<const UObject*>(Wish.Person) : GetWorld(), TEXT("kibas"), 0.3f, 1.0f);
		}
		else
		{
			const FVector Seen = Wish.View.UnrotateVector(Spot + FVector(0.0, 0.0, 70.0) - Wish.Eye);
			const bool bOut = Seen.X < 90.0 || FMath::Abs(Seen.Y) > 0.5 * Seen.X;
			Lost = bOut ? Lost + Dt : 0.0;
			FVector Goal;
			const bool bMoves = Far > 470.0 || Far < 88.0 || (Wish.bTalks && Lost > 0.7);
			if (State == EState::Hover)
			{
				Goal = Wish.Person->GetActorLocation() + FRotator(0.0, Wish.View.Yaw, 0.0).RotateVector(FVector(230.0, 165.0, FMath::Min(20.0 + 9.0 * FMath::Sin(Clock * 3.1), Wish.Ceiling - 230.0)));
				RdtMath::Spring(Spot, Drift, Goal, 14.0, 7.0, Dt);
				if (Rest < 0.0)
				{
					Rest = 0.6;
					if (FindSpot(Wish, Goal))
					{
						LeapTo(Goal, Beside, false, true);
					}
				}
			}
			else if (bMoves && Rest < 0.0)
			{
				Rest = 0.5;
				const bool bGround = FindSpot(Wish, Goal);
				if (bGround ? FVector::Dist(Goal, Spot) > 40.0 : Far > 470.0)
				{
					LeapTo(bGround ? Goal : Wish.Person->GetActorLocation() + FRotator(0.0, Wish.View.Yaw, 0.0).RotateVector(FVector(230.0, 165.0, 0.0)), Beside, false, bGround);
					RdtAsset::Play(Wish.Person, TEXT("kibas"), 0.22f, 1.1f);
				}
			}
		}
	}
	Pose(Wish, Dt);
}

void ARdtJago::Pose(const FWish& Wish, double Dt)
{
	const bool bAir = State == EState::Leap || State == EState::Hover;
	const bool bStart = Wish.bTalks && (!bTalked || Wish.Mood != LastMood);
	bTalked = Wish.bTalks;
	LastMood = Wish.Mood;
	if (bStart && Wish.Mood == TEXT('?'))
	{
		SquashSpeed += 6.0;
		SpreadSpeed += 1500.0;
	}
	else if (bStart)
	{
		SquashSpeed += 2.5;
	}

	// Menoleh patah-patah seperti ayam: kepalanya diam, lalu pindah sekaligus.
	const FVector Aim = Wish.Person && (State != EState::Home || Wish.Window.IsSet()) ? Wish.Person->GetActorLocation() + FVector(0.0, 0.0, 40.0) : Wish.Eye;
	const FVector Way = Aim - (Spot + FVector(0.0, 0.0, 80.0 * Size));
	const double Toward = FMath::RadiansToDegrees(FMath::Atan2(Way.Y, Way.X));
	const bool bPerched = State == EState::Home && !Wish.Window.IsSet();
	if (State == EState::Stand || State == EState::Hover)
	{
		const double Off = FMath::FindDeltaAngleDegrees(Yaw, Toward);
		if (FMath::Abs(Off) > 38.0 || Step < 1.0)
		{
			// Berputar sambil melangkah di tempat.
			Step = FMath::Abs(Off) > 38.0 && Step >= 1.0 ? 0.0 : FMath::Min(1.0, Step + Dt * 2.4);
			Yaw += Off * RdtMath::Share(Dt, 7.0);
		}
	}
	else
	{
		Step = 1.0;
	}
	LookWait -= Dt;
	if (LookWait < 0.0)
	{
		LookWait = Talk > 0.5 ? FMath::FRandRange(0.22, 0.55) : FMath::FRandRange(0.5, 1.7);
		const double Loose = Talk > 0.5 ? 9.0 : 34.0;
		AimYaw = FMath::Clamp((bPerched && Talk < 0.5 ? 0.0 : FMath::FindDeltaAngleDegrees(Yaw, Toward)) + FMath::FRandRange(-Loose, Loose), -75.0, 75.0);
		AimPitch = FMath::Clamp((bPerched ? 0.0 : FMath::RadiansToDegrees(FMath::Atan2(Way.Z, Way.Size2D()))) * 0.7 + FMath::FRandRange(-7.0, 7.0), -30.0, 32.0);
	}
	LookYaw = RdtMath::Ease(LookYaw, AimYaw, Dt, 20.0);
	LookPitch = RdtMath::Ease(LookPitch, AimPitch, Dt, 20.0);

	// Mematuk tanah selagi menunggu.
	PeckWait = State == EState::Stand && Talk < 0.1 ? PeckWait - Dt : FMath::FRandRange(1.4, 3.2);
	if (PeckWait < 0.0 && Peck < 0.0)
	{
		Peck = 0.0;
		PeckWait = FMath::FRandRange(1.6, 4.0);
	}
	double Dip = 0.0;
	if (Peck >= 0.0)
	{
		Peck += Dt;
		// Dua patukan cepat.
		const double Down = FMath::Clamp(FMath::Min(Peck / 0.22, (1.15 - Peck) / 0.25), 0.0, 1.0);
		Dip = Down * Down * (3.0 - 2.0 * Down) * (0.82 + 0.18 * FMath::Cos(Peck * 17.0));
		Peck = Peck > 1.15 || Talk > 0.3 || State != EState::Stand ? -1.0 : Peck;
	}

	Tuck = RdtMath::Ease(Tuck, bAir ? 1.0 : 0.0, Dt, bAir ? 9.0 : 22.0);
	RdtMath::Spring(Squash, SquashSpeed, 0.0, 420.0, 17.0, Dt);
	const double Stretch = FMath::Clamp(Squash, -0.22, 0.22);

	// Sayap: mengepak di udara, menunjuk-nunjuk saat bicara, terlipat selebihnya.
	Gesture += Dt * (Wish.Mood == TEXT('!') ? 9.0 : Wish.Mood == TEXT('+') ? 11.0 : 5.5);
	const double Rate = State == EState::Hover ? 26.0 : 34.0;
	Flap += Dt * Rate;
	const double Swing = bAir ? 62.0 + 48.0 * FMath::Sin(Flap) : Talk * (Wish.Mood == TEXT('!') ? 34.0 : Wish.Mood == TEXT('+') ? 26.0 : 13.0) + Talk * 11.0 * FMath::Sin(Gesture);
	if (bAir)
	{
		Spread = Swing;
		SpreadSpeed = 0.0;
	}
	else
	{
		RdtMath::Spring(Spread, SpreadSpeed, Swing, 260.0, 22.0, Dt);
	}
	FlapSound -= Dt;
	if (State == EState::Hover && FlapSound < 0.0)
	{
		FlapSound = 0.5;
		RdtAsset::Play(Wish.Person ? static_cast<const UObject*>(Wish.Person) : GetWorld(), TEXT("kibas"), 0.07f, 1.25f);
	}

	const double Bounce = Talk * (0.5 + 0.5 * FMath::Sin(Clock * 12.5)), Breath = FMath::Sin(Clock * 2.3);
	const double Shift = State == EState::Stand ? FMath::Sin(Clock * 0.9) : 0.0;
	SetActorTransform(FTransform(FRotator(0.0, Yaw, 0.0), Spot, FVector(Size * (1.0 - 0.5 * Stretch), Size * (1.0 - 0.5 * Stretch), Size * (1.0 + Stretch))));
	const double Lean = -34.0 * Dip - (Wish.Mood == TEXT('!') ? 9.0 * Talk : 0.0) + (bAir ? 14.0 : 0.0) * Tuck + 1.4 * Breath + 3.0 * Bounce;
	Body->SetRelativeLocationAndRotation(Hip + FVector(0.0, Shift * 1.6, Breath * 0.35 + Bounce * 1.8 - Dip * 3.0), FRotator(Lean, 0.0, Shift * 2.4));
	// Kepalanya mengimbangi badan, seperti ayam sungguhan yang kepalanya tetap di tempat.
	Head->SetRelativeRotation(FRotator(LookPitch - Lean * 0.8 - 74.0 * Dip + 5.0 * Talk * FMath::Sin(Clock * 12.5), LookYaw * (1.0 - Dip), -LookYaw * 0.10 - Shift * 2.4));
	Tail->SetRelativeRotation(FRotator(-4.0 * Breath - 9.0 * Bounce + Stretch * 60.0 - 16.0 * Tuck, 7.0 * FMath::Sin(Clock * 1.7) + Talk * 6.0 * FMath::Sin(Clock * 6.0), 0.0));
	// Paruhnya mengikuti suaranya sendiri, dan mengatup lebih cepat daripada membuka.
	Gape = RdtMath::Ease(Gape, Wish.bTalks && Wish.bOpen.Get(FMath::Abs(FMath::Sin(Clock * 14.0) * FMath::Sin(Clock * 5.3 + 1.0)) > 0.3) ? 1.0 : 0.0, Dt, 30.0);
	Jaw->SetRelativeRotation(FRotator(-3.0 * Talk - 21.0 * Gape, 0.0, 0.0));
	for (int32 Side = 0; Side < 2; ++Side)
	{
		const double Sign = Side ? 1.0 : -1.0;
		// Saat bicara tenang hanya sayap sebelah yang menunjuk.
		const double Open = Spread * (bAir || Wish.Mood != TEXT(' ') || Side == 0 ? 1.0 : 0.25) + 1.5 * Breath + 1.5;
		Wings[Side]->SetRelativeRotation(FRotator(0.0, Sign * -0.15 * Open, Sign * Open));
		const double Lift = Step < 1.0 ? FMath::Max(0.0, FMath::Sin((Step * 2.0 - Side) * UE_DOUBLE_PI)) * (Step * 2.0 >= Side && Step * 2.0 <= Side + 1.0 ? 1.0 : 0.0) : 0.0;
		Legs[Side]->SetRelativeLocationAndRotation(Thigh * FVector(1.0, Side ? -1.0 : 1.0, 1.0) + FVector(0.0, 0.0, 9.0 * Lift), FRotator(-52.0 * Tuck - 16.0 * Lift + (State == EState::Hover ? 10.0 * FMath::Sin(Clock * 8.0 + Side * UE_DOUBLE_PI) : 0.0), 0.0, 0.0));
	}
	Blink -= Dt;
	Blink = Blink < -0.12 ? FMath::FRandRange(1.6, 4.6) : Blink;
	Lids->SetVisibility(Blink < 0.0);
}
