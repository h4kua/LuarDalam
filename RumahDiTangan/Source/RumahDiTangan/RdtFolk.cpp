#include "RdtFolk.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "HouseStateSubsystem.h"
#include "RdtGameMode.h"
#include "RdtMath.h"
#include "RdtSound.h"
#include "RdtStory.h"

const FVector ARdtFolk::Eyes(14.2, 0.0, 133.0);

namespace
{
	// Letak sendi, sama dengan Tools/buat_warga.py. Kepala dan isinya dihitung dari leher.
	const FVector Neck(0.0, 0.0, 106.0), Lips(18.84, 0.0, 117.8), Brow(15.16, 8.4, 139.4), Shoulder(0.0, 19.5, 95.0), SpoolAt(10.3, -0.7, -44.5);

	/** Naiknya alis, miringnya, dan terbukanya kelopak untuk tiap suasana hati, urutannya sama dengan ERdtMood. */
	const FVector Faces[] = {FVector(0.0, 0.0, 1.0), FVector(-2.6, -17.0, 0.86), FVector(4.6, 6.0, 1.26), FVector(1.8, 7.0, 0.84), FVector(0.4, 16.0, 0.86)};

	/** Lengan yang menggantung diarahkan ke suatu arah di ruang badan. */
	FQuat Reach(const FVector& Way) { return FQuat::FindBetweenNormals(FVector::DownVector, Way.GetSafeNormal()); }
}

ARdtFolk::ARdtFolk()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostPhysics;
	// Jendela Kirana memperlihatkan semua yang bertanda Luar, jadi dari dalam mereka sebesar gedung.
	Tags.Add(TEXT("Luar"));
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	RootComponent->SetMobility(EComponentMobility::Movable);
	for (int32 Index = 0; Index < Parts; ++Index)
	{
		Part[Index] = CreateDefaultSubobject<UStaticMeshComponent>(FName(FString::Printf(TEXT("Bagian%d"), Index)));
		Part[Index]->SetupAttachment(RootComponent);
		Part[Index]->SetCollisionProfileName(TEXT("NoCollision"));
	}
}

ARdtFolk* ARdtFolk::Find(const UWorld* World, TCHAR Who)
{
	for (ARdtFolk* Found : TActorRange<ARdtFolk>(World))
	{
		if (Found->Who == Who)
		{
			return Found;
		}
	}
	return nullptr;
}

ARdtFolk* ARdtFolk::Add(UWorld* World, TCHAR Who, const FFolkWish& First)
{
	ARdtFolk* Made = World->SpawnActor<ARdtFolk>(ARdtFolk::StaticClass(), FTransform::Identity);
	Made->Who = Who;
	Made->Wish = First;
	Made->Seed = 1.7 * (Who % 7);
	// Ucup masih kelas empat.
	Made->Size = Who == TEXT('U') ? 0.86 : 1.0;
	const FString Name = Who == TEXT('U') ? TEXT("SM_Ucup") : Who == TEXT('R') ? TEXT("SM_Darto") : TEXT("SM_Minah");
	auto Wear = [Made](EPart Index, const FString& Mesh) { Made->Part[Index]->SetStaticMesh(RdtAsset::Mesh(*Mesh)); };
	Wear(Body, Name + TEXT("Badan"));
	Wear(Head, Name + TEXT("Kepala"));
	Wear(EyePair, TEXT("SM_WargaMata"));
	Wear(Lids, TEXT("SM_WargaKelopak"));
	Wear(BrowR, Name + TEXT("Alis"));
	Wear(BrowL, Name + TEXT("Alis"));
	Wear(Smile, Name + TEXT("Mulut"));
	Wear(Open, Name + TEXT("MulutBuka"));
	Wear(ArmR, Name + TEXT("LenganKanan"));
	Wear(ArmL, Name + TEXT("LenganKiri"));
	Made->Tick(0.0f);
	return Made;
}

FVector ARdtFolk::GetFace() const { return Part[EyePair]->GetComponentLocation(); }
FVector ARdtFolk::GetSpool() const { return Part[ArmL]->GetComponentTransform().TransformPosition(SpoolAt); }

void ARdtFolk::Hail(const FVector& From)
{
	Hailed = 2.6;
	HailFrom = From;
}

void ARdtFolk::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	const double Dt = FMath::Min(double(DeltaTime), 0.1);
	Time += Dt;
	const UHouseStateSubsystem* House = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	if (!House->bScene)
	{
		Stage.Reset();
	}
	FFolkWish Now = Stage ? *Stage : Wish;
	Hailed = FMath::Max(0.0, Hailed - Dt);
	if (!Stage && Hailed > 0.0)
	{
		Now.Look = HailFrom;
		Now.Hop = FMath::Max(Now.Hop, Hailed > 2.2 ? 7.0 : 0.0);
		if (Now.Pose == EFolkPose::Rest || Now.Pose == EFolkPose::Stir || Now.Pose == EFolkPose::Write)
		{
			Now.Pose = EFolkPose::Wave;
		}
	}
	const double T = Time + Seed;

	// Sedang bicara: bibirnya dari suaranya sendiri, rautnya dari naskah, dan tetap sebentar sesudahnya.
	const ARdtGameMode* Mode = GetWorld()->GetAuthGameMode<ARdtGameMode>();
	const FRdtStory* Story = Mode ? Mode->GetStory() : nullptr;
	const FRdtLine* Line = Story ? Story->GetLine() : nullptr;
	const bool bMine = Line && Line->Who == Who, bTalks = bMine && Story->IsSpeaking();
	if (bMine)
	{
		if (SeenLine != Story->GetLineNumber())
		{
			SeenLine = Story->GetLineNumber();
			Said = 0.0;
		}
		Feeling = int32(Line->Mood);
		Mood = 1.0;
	}
	Said += Dt;
	const bool bSleeps = Now.Pose == EFolkPose::Sleep, bShocked = Now.Pose == EFolkPose::Shock || Now.Pose == EFolkPose::Cheeks;
	if (!bMine && (Mood -= Dt) < 0.0)
	{
		Feeling = bShocked ? 2 : Now.Hop > 1.0 || Now.Pose == EFolkPose::Wave ? 3 : 0;
	}
	RdtMath::Spring(Face, FaceSpeed, Faces[FMath::Clamp(Feeling, 0, 4)], 260.0, 17.0, Dt);
	const double Wide = bTalks ? (Story->GetLips().Get(FMath::Fmod(T, 0.19) < 0.105) ? 1.0 : 0.0) : bShocked && !bMine ? 0.75 : bSleeps ? 0.22 + 0.2 * FMath::Sin(T * 1.5) : 0.0;
	Mouth = RdtMath::Ease(Mouth, Wide, Dt, 26.0);
	if ((Blink -= Dt) < -0.13)
	{
		Blink = FMath::FRandRange(1.6, 4.4);
	}

	// Dipindahkan jauh oleh adegan berarti sudah menghadap ke sana dari tadi.
	const bool bFar = !bPlaced || FVector::Dist(GetActorLocation(), Now.Spot) > 90.0;
	bPlaced = true;
	Yaw = bFar ? Now.Yaw : RdtMath::Ease(FRotator(0.0, Yaw, 0.0), FRotator(0.0, Now.Yaw, 0.0), Dt, 4.0).Yaw;
	Lean = bFar ? Now.Lean : RdtMath::Ease(Lean, Now.Lean, Dt, 4.0);
	Hop = RdtMath::Ease(Hop, Now.Hop, Dt, 5.0);
	const double Pace = Who == TEXT('U') ? 5.6 : 4.7, Up = FMath::Abs(FMath::Sin(T * Pace)), Glad = FMath::Min(1.0, Hop / 8.0);
	const double Breath = (bSleeps ? 0.022 * FMath::Sin(T * 1.5) : 0.009 * FMath::Sin(T * 2.2)) - 0.06 * Glad * FMath::Square(1.0 - Up) + (bTalks ? 0.008 * FMath::Sin(T * 7.0) : 0.0);
	// Berat badannya berpindah pelan dari kaki ke kaki, jadi tidak pernah berdiri seperti patung.
	const FRotator Tip(-Lean + (bSleeps ? -5.0 - 2.0 * FMath::Sin(T * 1.5) : 0.0), Yaw, 1.6 * FMath::Sin(T * 0.9) + 3.0 * Glad * FMath::Sin(T * Pace) + (bSleeps ? 4.0 * FMath::Sin(T * 0.55) : 0.0));
	SetActorLocation(Now.Spot);
	const FTransform Trunk(Tip, Now.Spot + FVector(0.0, 0.0, Hop * Up), Size * FVector(1.0 - 0.6 * Breath, 1.0 - 0.6 * Breath, 1.0 + Breath));
	Part[Body]->SetWorldTransform(Trunk);

	// Kepala menoleh ke yang dilihatnya, dengan anggukan kecil saat bicara dan dimiringkan saat heran.
	FRotator Want(6.0 * FMath::Sin(T * 0.7), 22.0 * FMath::Sin(T * 0.41), 0.0);
	if (bSleeps)
	{
		Want = FRotator(-27.0 + 5.0 * FMath::Sin(T * 1.5), 6.0, 9.0);
	}
	else if (Now.Look)
	{
		const FVector Off = Trunk.InverseTransformPosition(*Now.Look) - FVector(0.0, 0.0, 132.0);
		Want = FRotator(FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(Off.Z, Off.Size2D())), -34.0, 32.0), FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(Off.Y, Off.X)), -66.0, 66.0), Feeling == 2 ? 9.0 : 3.0 * FMath::Sin(T * 0.8));
	}
	if (bTalks)
	{
		Want += FRotator(3.4 * FMath::Sin(T * 6.3) + (Feeling == 1 ? -5.0 : 0.0), 3.0 * FMath::Sin(T * 2.7), 3.6 * FMath::Sin(T * 3.1));
	}
	Aim = bFar ? Want : RdtMath::Ease(Aim, Want, Dt, bShocked ? 13.0 : 7.0);
	const FTransform Top = FTransform(Aim, Neck) * Trunk;
	Part[Head]->SetWorldTransform(Top);
	auto OnHead = [&Top](const FVector& At, const FRotator& Turn, const FVector& Scale) { return FTransform(Turn, At - Neck, Scale) * Top; };
	Part[EyePair]->SetWorldTransform(OnHead(Eyes, FRotator::ZeroRotator, FVector::OneVector));
	// Kelopaknya berputar turun mengitari bola mata. Waktu berkedip ia turun lalu naik lagi, tidak sekejap hilang.
	const double Shut = bSleeps ? 1.0 : Blink < 0.0 ? FMath::Sin(UE_DOUBLE_PI * FMath::Min(1.0, -Blink / 0.13)) : 0.0;
	Part[Lids]->SetWorldTransform(OnHead(Eyes, FRotator(FMath::Lerp(FMath::Clamp(-38.0 + 76.0 * Face.Z, -20.0, 48.0), -38.0, Shut), 0.0, 0.0), FVector::OneVector));
	Part[BrowR]->SetWorldTransform(OnHead(Brow + FVector(0.0, 0.0, 0.7 * Face.X), FRotator(0.0, 0.0, Face.Y), FVector::OneVector));
	Part[BrowL]->SetWorldTransform(OnHead(Brow * FVector(1.0, -1.0, 1.0) + FVector(0.0, 0.0, 0.7 * Face.X), FRotator(0.0, 0.0, -Face.Y), FVector(1.0, -1.0, 1.0)));
	const bool bOpen = Mouth > 0.16, bFrown = Feeling == 1 || Feeling == 4;
	Part[Smile]->SetVisibility(!bOpen);
	Part[Open]->SetVisibility(bOpen);
	Part[Smile]->SetWorldTransform(OnHead(Lips, FRotator(0.0, 0.0, bFrown ? 180.0 : 0.0), FVector::OneVector));
	Part[Open]->SetWorldTransform(OnHead(Lips, FRotator::ZeroRotator, FVector(1.0, Feeling == 2 ? 0.74 : Feeling == 4 ? 0.78 : 1.0, FMath::Max(0.15, Mouth) * (Feeling == 2 ? 1.2 : 0.92))));

	// Kedua lengan. Yang bicara menggerakkan tangannya seiring kalimat, lebih lebar di awal.
	const double Say = bTalks ? 1.0 : 0.0, Beat = FMath::Sin(T * 4.3) * (0.6 + 0.4 * FMath::Sin(T * 1.9));
	FVector R(0.12 + 0.52 * Say + 0.16 * Say * Beat, 0.20 + 0.10 * Say, -0.95 + 0.62 * Say + 0.30 * Say * Beat), L(0.12 + 0.02 * FMath::Sin(T * 1.6), -0.20, -0.95);
	if (Say > 0.0 && Feeling != 0)
	{
		// Kalau sedang terbawa perasaan, kedua tangannya ikut.
		L = FVector(0.5 - 0.14 * Beat, -0.32, -0.40 - 0.28 * Beat);
	}
	const double Shiver = 0.05 * FMath::Sin(T * 31.0);
	switch (Now.Pose)
	{
	case EFolkPose::Stir:
		R = Say > 0.0 ? R : FVector(0.79 + 0.10 * FMath::Sin(T * 2.6), 0.16 * FMath::Cos(T * 2.6), -0.60);
		break;
	case EFolkPose::Wave:
		R = FVector(0.10, 0.45 + 0.30 * FMath::Sin(T * 9.5), 0.84);
		break;
	case EFolkPose::Point:
		R = Now.Look ? Trunk.InverseTransformPosition(*Now.Look) - Shoulder : FVector::ForwardVector;
		R += FVector(0.0, 0.0, 0.03 * FMath::Sin(T * 7.0)) * R.Size();
		break;
	case EFolkPose::Shock:
		R = FVector(0.38, 0.55 + Shiver, 0.74);
		if (Who == TEXT('R') && Now.Look)
		{
			// Senternya selalu di tangan kanan. Kalau tangannya diangkat, senternya masuk ke kepala, jadi ia menyorot yang mengagetkannya.
			R = (Trunk.InverseTransformPosition(*Now.Look) - Shoulder).GetSafeNormal() + FVector(0.0, Shiver, 0.0);
		}
		L = FVector(0.38, -0.55 + Shiver, 0.74);
		break;
	case EFolkPose::Cheeks:
		// Memegangi kedua sisi kepala. Lengannya tidak menekuk, jadi tangannya lewat di samping muka, tidak menutup mata.
		R = FVector(0.27, 0.20 + Shiver, 0.90);
		L = FVector(0.27, -0.20 + Shiver, 0.90);
		break;
	case EFolkPose::Sleep:
		R = FVector(0.87, -0.40, -0.28);
		L = FVector(0.84, 0.36, -0.40);
		break;
	case EFolkPose::Salute:
		R = FVector(0.52, 0.12, 0.85);
		break;
	case EFolkPose::Write:
		L = FVector(0.88, 0.22, -0.30);
		R = FVector(0.88, -0.24 + 0.07 * FMath::Sin(T * 11.0), -0.22 + 0.04 * FMath::Sin(T * 17.0));
		break;
	case EFolkPose::Spool:
		L = FVector(0.80, -0.05, -0.30 + 0.12 * FMath::Sin(T * 2.3));
		R = Say > 0.0 ? R : FVector(0.72, -0.30 + 0.12 * FMath::Sin(T * 5.0), -0.36 + 0.12 * FMath::Cos(T * 5.0));
		break;
	default:
		break;
	}
	const FQuat Goals[2] = {Reach(R), Reach(L)};
	for (int32 Side = 0; Side < 2; ++Side)
	{
		Arms[Side] = bFar ? Goals[Side] : FQuat::Slerp(Arms[Side], Goals[Side], RdtMath::Share(Dt, bShocked || Now.Pose == EFolkPose::Wave ? 15.0 : 9.0));
		Part[Side == 0 ? ArmR : ArmL]->SetWorldTransform(FTransform(Arms[Side], Shoulder * FVector(1.0, Side == 0 ? 1.0 : -1.0, 1.0)) * Trunk);
	}
}
