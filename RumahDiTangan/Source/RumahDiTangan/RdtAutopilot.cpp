#include "RdtAutopilot.h"
#include "Rendering/SkeletalMeshRenderData.h"
#include "AudioMixerBlueprintLibrary.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/HUD.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "HAL/PlatformMisc.h"
#include "HouseCarried.h"
#include "HouseProp.h"
#include "HouseStateSubsystem.h"
#include "InputKeyEventArgs.h"
#include "RdtBind.h"
#include "Misc/App.h"
#include "Misc/Paths.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "RdtBody.h"
#include "RdtCharacters.h"
#include "RdtSound.h"
#include "RdtTitip.h"
#include "RdtChapters.h"
#include "RdtGameMode.h"
#include "RdtValley.h"
#include "RumahDiTangan.h"
#include "SlidingCabinet.h"
#include "UnrealClient.h"
#include "RdtMend.h"
#include "RdtSoup.h"
#include "RdtSpring.h"
#include "WaterGate.h"
#include "Components/CapsuleComponent.h"

namespace
{
	constexpr double TimeLimit = 1500.0;
	/** Langkah 100 ke atas adalah penyelesaian yang dipakai semua skenario. */
	constexpr int32 SolveStep = 100;

	/** Bertahan melewati pemuatan ulang level, khusus skenario "ulang". */
	int32 RestartCount = 0;
}

bool FRdtAutopilot::PressesKeys() const
{
	return Scenario.EndsWith(TEXT("tombol")) || Scenario.EndsWith(TEXT("stik"));
}

void FRdtAutopilot::Press(int32 Player, const FKey& Key, float Value)
{
	float& Last = Held[Player].FindOrAdd(Key, 0.0f);
	UGameViewportClient* Viewport = Game.GetWorld()->GetGameViewport();
	if (!Viewport || (!Key.IsAnalog() && Last == Value))
	{
		return;
	}

	IPlatformInputDeviceMapper& Mapper = IPlatformInputDeviceMapper::Get();
	const FPlatformUserId User = Game.GetGameInstance()->GetLocalPlayers()[Player]->GetPlatformUserId();
	FInputDeviceId Device = Mapper.GetPrimaryInputDeviceForUser(User);
	if (!Device.IsValid())
	{
		Device = Mapper.AllocateNewInputDeviceId();
		Mapper.Internal_MapInputDeviceToUser(Device, User, EInputDeviceConnectionState::Connected);
	}

	if (Key.IsAnalog())
	{
		Viewport->InputAxis(FInputKeyEventArgs(Viewport->Viewport, Device, Key, Value, FApp::GetDeltaTime(), 1, 0));
	}
	else
	{
		Viewport->InputKey(FInputKeyEventArgs(Viewport->Viewport, Device, Key, Value > 0.0f ? IE_Pressed : IE_Released, 0));
	}
	Last = Value;
}

void FRdtAutopilot::PressKeys()
{
	using RdtBind::Get;
	if (Scenario.EndsWith(TEXT("tombol")))
	{
		auto Pair = [this](double Value, const FKey& Negative, const FKey& Positive)
		{
			Press(0, Negative, Value < -0.35 ? 1.0f : 0.0f);
			Press(0, Positive, Value > 0.35 ? 1.0f : 0.0f);
		};
		// Sama seperti jari sungguhan: selagi memiringkan, tombol jalannya tidak bisa dipakai berjalan.
		const bool bTilts = !Damar.Tilt.IsNearlyZero() || (Damar.bPeek && Damar.Move.IsNearlyZero(0.1));
		const FVector2D Arrows = bTilts ? Damar.Tilt : Damar.Move;
		Press(0, Get(EAct::HisTilt), bTilts);
		Pair(Arrows.X, Get(EAct::HisLeft), Get(EAct::HisRight));
		Pair(Arrows.Y, Get(EAct::HisDown), Get(EAct::HisUp));
		Press(0, Get(EAct::HisSkip), Damar.bSkip);
		Press(0, Get(EAct::HisJump), Damar.bHold || Damar.bJump);
		Press(0, Get(EAct::HisUse), Damar.bInteract);
		Press(0, Get(EAct::HerJump), Kirana.bHold || Kirana.bJump);
		Pair(Damar.Look.X, Get(EAct::HisTurnLeft), Get(EAct::HisTurnRight));
		Press(0, Get(EAct::HerSkip), Kirana.bSkip);
		Pair(Kirana.Move.X, Get(EAct::HerLeft), Get(EAct::HerRight));
		Pair(Kirana.Move.Y, Get(EAct::HerDown), Get(EAct::HerUp));
		Press(0, Get(EAct::HerGrip), Kirana.bGrip);
		Press(0, Get(EAct::HerUse), Kirana.bInteract);
	}
	else
	{
		auto Pull = [this](int32 Player, EAct Act, bool bDown)
		{
			// Pelatuk kiri sungguhan mengirim sumbu dan tombol sekaligus, dan itu juga yang dikirim di sini.
			const FKey Key = Get(Act);
			Press(Player, Key, bDown ? 1.0f : 0.0f);
			if (Key == EKeys::Gamepad_LeftTrigger)
			{
				Press(Player, EKeys::Gamepad_LeftTriggerAxis, bDown ? 1.0f : 0.0f);
			}
		};
		Pull(0, EAct::HisPadTilt, !Damar.Tilt.IsNearlyZero() || Damar.bPeek);
		Press(0, EKeys::Gamepad_RightX, Damar.Look.IsNearlyZero() ? Damar.Tilt.X : FMath::Clamp(Damar.Look.X * 0.5, -1.0, 1.0));
		Press(0, EKeys::Gamepad_RightY, Damar.Tilt.Y);
		Press(0, EKeys::Gamepad_LeftX, Damar.Move.X);
		Press(0, EKeys::Gamepad_LeftY, Damar.Move.Y);
		Pull(0, EAct::HisPadSkip, Damar.bSkip);
		Pull(0, EAct::HisPadJump, Damar.bHold || Damar.bJump);
		Pull(0, EAct::HisPadUse, Damar.bInteract);
		Pull(1, EAct::HerPadJump, Kirana.bHold || Kirana.bJump);
		Press(1, EKeys::Gamepad_LeftX, Kirana.Move.X);
		Press(1, EKeys::Gamepad_LeftY, Kirana.Move.Y);
		Pull(1, EAct::HerPadGrip, Kirana.bGrip);
		Pull(1, EAct::HerPadUse, Kirana.bInteract);
	}
}

bool FRdtAutopilot::CheckProps(FString& OutDetail)
{
	// Langkah 1 sesudah miring 14 derajat: hanya yang ringan. Langkah 2 sesudah 25 derajat: yang sedang juga.
	const bool bFirst = Step == 1;
	bool bPassed = true;
	int32 Index = 0;
	for (AHouseProp* Prop : TActorRange<AHouseProp>(Game.GetWorld()))
	{
		if (!Prop->HouseGravity->IsInRoom())
		{
			continue;
		}
		const double Moved = Prop->GetActorLocation().X - PropStart[Index++];
		const bool bLight = Prop->HouseGravity->Weight == EHouseWeight::Ringan;
		const FVector Local = Prop->GetActorLocation() - UHouseStateSubsystem::InteriorOrigin;
		const bool bInside = FMath::Abs(Local.X) < 600.0 && FMath::Abs(Local.Y) < 250.0 && Local.Z > -310.0;
		const bool bOk = bInside && (bLight || !bFirst ? Moved > 50.0 : FMath::Abs(Moved) < 10.0);
		bPassed &= bOk;
		OutDetail += FString::Printf(TEXT("%s%.0f%s "), bLight ? TEXT("ringan:") : TEXT("sedang:"), Moved, bOk ? TEXT("") : TEXT("(!)"));
	}
	return bPassed;
}

FRdtAutopilot::FRdtAutopilot(ARdtGameMode& InGame, const FString& InScenario)
	: Game(InGame)
	, Scenario(InScenario)
{
	// Diukur sesudah semua aktor selesai bergerak, jadi yang dibandingkan persis yang digambar.
	HeadWatch = FWorldDelegates::OnWorldPostActorTick.AddLambda([this](UWorld* World, ELevelTick, float)
	{
		if (World == Game.GetWorld())
		{
			WatchHead();
		}
	});
}

FRdtAutopilot::~FRdtAutopilot()
{
	FWorldDelegates::OnWorldPostActorTick.Remove(HeadWatch);
}

void FRdtAutopilot::Next()
{
	++Step;
	StepTime = 0.0;
}

const FString& FRdtAutopilot::FilmFolder()
{
	static const FString Folder = []
	{
		FString Value;
		FParse::Value(FCommandLine::Get(), TEXT("RdtFilm="), Value);
		return Value;
	}();
	return Folder;
}

void FRdtAutopilot::Shot(const FString& Name)
{
	if (!FilmFolder().IsEmpty())
	{
		return;
	}
	if (!Shots.Contains(Name) && FApp::CanEverRender())
	{
		Shots.Add(Name);
		FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("UjiMiring") / Scenario + TEXT("_") + Name + TEXT(".png"), true, false);
	}
}

void FRdtAutopilot::SpotFloating(float DeltaTime)
{
	const UHouseStateSubsystem* House = Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const ACharacter* Who[] = {House->Damar.Get(), House->Kirana.Get()};
	for (int32 Index = 0; Index < 2; ++Index)
	{
		const ACharacter* Person = Who[Index];
		if (!Person || House->bScene || DeltaTime <= 0.0f)
		{
			AirTime[Index] = 0.0;
			continue;
		}
		const FVector Soles = Person->GetActorLocation() - FVector(0.0, 0.0, Person->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
		const double Rate = FMath::Abs(Soles.Z - AirWas[Index]) / DeltaTime;
		AirWas[Index] = Soles.Z;
		FCollisionQueryParams Skip(TEXT("Melayang"), true, Person);
		FHitResult Hit;
		const bool bFloor = Game.GetWorld()->SweepSingleByChannel(Hit, Soles + FVector(0.0, 0.0, 30.0), Soles - FVector(0.0, 0.0, 22.0), FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(14.0f), Skip)
			|| Game.GetWorld()->SweepSingleByChannel(Hit, Soles + FVector(0.0, 0.0, 30.0), Soles - FVector(0.0, 0.0, 22.0), FQuat::Identity, ECC_Pawn, FCollisionShape::MakeSphere(14.0f), Skip);
		AirTime[Index] = !bFloor && Rate < 90.0 ? AirTime[Index] + DeltaTime : 0.0;
		int32& Count = AirCount.FindOrAdd(int32(House->Beat) * 2 + Index);
		if (AirTime[Index] > 0.6 && Total - AirSeen[Index] > 8.0 && Count < 4)
		{
			AirSeen[Index] = Total;
			const FString Name = FString::Printf(TEXT("melayang_b%02d_%s%d"), int32(House->Beat), Index ? TEXT("K") : TEXT("D"), Count++);
			UE_LOG(LogRdt, Display, TEXT("RDT_MELAYANG|%s|%s|detik %.1f"), *Name, *Soles.ToCompactString(), Total);
			Shot(Name);
		}
	}
}

bool FRdtAutopilot::LookAround(float DeltaTime)
{
	static const double After = []
	{
		float Value = 0.0f;
		FParse::Value(FCommandLine::Get(), TEXT("RdtKeliling="), Value);
		return double(Value);
	}();
	const UHouseStateSubsystem* House = Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const int32 Beat = int32(House->Beat);
	if (After <= 0.0 || House->bScene || Looked.Contains(Beat) || Game.GetStory()->GetBeatTime() < After)
	{
		LookTime = -1.0;
		return false;
	}
	APawn* const Pawns[] = {House->Damar.Get(), House->Kirana.Get()};
	constexpr double Each = 1.1;
	const bool bStarts = LookTime < 0.0;
	LookTime = bStarts ? 0.0 : LookTime + DeltaTime;
	const int32 Side = FMath::FloorToInt32(LookTime / Each);
	for (int32 Index = 0; Index < 2; ++Index)
	{
		if (AController* Owning = Pawns[Index] ? Pawns[Index]->GetController() : nullptr)
		{
			LookYaw[Index] = bStarts ? Owning->GetControlRotation().Yaw : LookYaw[Index];
			Owning->SetControlRotation(FRotator(-4.0, LookYaw[Index] + 90.0 * Side, 0.0));
		}
	}
	if (LookTime - Side * Each > 0.8 && Side < 4)
	{
		Shot(FString::Printf(TEXT("keliling%02d_%d"), Beat, Side));
	}
	if (Side >= 4)
	{
		Looked.Add(Beat);
	}
	return true;
}

void FRdtAutopilot::WatchMoves()
{
	static const FString Path = []
	{
		FString Value;
		FParse::Value(FCommandLine::Get(), TEXT("RdtJejak="), Value);
		return Value;
	}();
	if (Path.IsEmpty())
	{
		return;
	}
	if (!MoveFile)
	{
		MoveFile.Reset(IFileManager::Get().CreateFileWriter(*Path));
		if (!MoveFile)
		{
			return;
		}
	}
	MoveClock += Game.GetWorld()->GetDeltaSeconds();
	const UHouseStateSubsystem* House = Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const ARdtCharacter* People[] = {House->Damar.Get(), House->Kirana.Get()};
	for (int32 Who = 0; Who < 2; ++Who)
	{
		const ARdtCharacter* Person = People[Who];
		if (!Person)
		{
			continue;
		}
		const URdtBody* Body = Person->GetBody();
		// Telapak diukur terhadap pijakannya, supaya lantai yang miring atau rakit yang jalan tidak dikira kaki licin.
		const UPrimitiveComponent* Base = Person->GetMovementBase();
		const FTransform Ground = Base ? Base->GetComponentTransform() : FTransform::Identity;
		FString Row = FString::Printf(TEXT("%.3f,%s,%d,%d,%d,%d,%.2f,%.2f"), MoveClock, Who ? TEXT("K") : TEXT("D"), int32(House->Beat), Game.GetScene() ? 1 : 0, Person->IsOnGround() ? 1 : 0,
			Person->Pose.IsSet() ? int32(*Person->Pose) : -1, Body->HoldAlpha, Body->Acting.Sit);
		const auto Add = [&Row](const FVector& Spot) { Row += FString::Printf(TEXT(",%.1f,%.1f,%.1f"), Spot.X, Spot.Y, Spot.Z); };
		Add(Person->GetActorLocation());
		Add(FVector(Person->GetActorRotation().Yaw, Person->GetVelocity().Size2D(), Person->GetVelocity().Z));
		for (const TCHAR* Bone : {TEXT("foot_l"), TEXT("foot_r")})
		{
			const FVector Spot = Body->GetSocketLocation(Bone);
			Add(FTransform(Ground.GetRotation(), Ground.GetLocation()).InverseTransformPosition(Spot));
		}
		for (const TCHAR* Bone : {TEXT("hand_l"), TEXT("hand_r"), TEXT("head"), TEXT("pelvis")})
		{
			Add(Person->GetActorTransform().InverseTransformPosition(Body->GetSocketLocation(Bone)));
		}
		const APlayerController* Owner = Cast<APlayerController>(Person->GetController());
		const FVector Eye = Owner && Owner->PlayerCameraManager ? Owner->PlayerCameraManager->GetCameraLocation() : FVector::ZeroVector;
		const FRotator Look = Owner && Owner->PlayerCameraManager ? Owner->PlayerCameraManager->GetCameraRotation() : FRotator::ZeroRotator;
		Add(Eye);
		Add(FVector(Look.Pitch, Look.Yaw, Look.Roll));
		Row += FString::Printf(TEXT(",%s\n"), Base ? *Base->GetOwner()->GetClass()->GetName() : TEXT("-"));
		const FTCHARToUTF8 Text(*Row);
		MoveFile->Serialize(const_cast<ANSICHAR*>(reinterpret_cast<const ANSICHAR*>(Text.Get())), Text.Length());
	}
}

void FRdtAutopilot::WatchArms()
{
	const UHouseStateSubsystem* House = Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const ARdtCharacter* People[] = {House->Damar.Get(), House->Kirana.Get()};
	for (int32 Who = 0; Who < 2; ++Who)
	{
		const double Dig = People[Who] ? People[Who]->GetBody()->Dig : 0.0;
		if (Dig > 4.0)
		{
			const FRdtActing& Acting = People[Who]->GetBody()->Acting;
			DigTime.FindOrAdd(FString::Printf(TEXT("%s b%d g%d t%d%d j%d d%d u%d"), Who ? TEXT("K") : TEXT("D"), int32(House->Beat), People[Who]->Pose.IsSet() ? int32(*People[Who]->Pose) : -1,
				Acting.Hands[0].IsSet() ? 1 : 0, Acting.Hands[1].IsSet() ? 1 : 0, People[Who]->GetBody()->HoldAlpha > 0.5f, Acting.Sit > 0.5f, People[Who]->IsOnGround() ? 0 : 1)) += Game.GetWorld()->GetDeltaSeconds();
		}
		for (int32 Side = 0; Side < 2 && People[Who]; ++Side)
		{
			// Titik genggam yang meleset dari bendanya, per keadaan.
			if (const double Miss = People[Who]->GetBody()->GripMiss[Side]; Miss > 2.5)
			{
				double& Worst = GripMiss.FindOrAdd(FString::Printf(TEXT("%s b%d %s"), Who ? TEXT("K") : TEXT("D"), int32(House->Beat), Side ? TEXT("kanan") : TEXT("kiri")));
				if (Miss > Worst + 1.5)
				{
					const FVector Spot = People[Who]->GetBody()->Acting.Hands[Side].Get(FVector::ZeroVector);
					UE_LOG(LogRdt, Display, TEXT("RDT_GENGGAM|%s b%d %s meleset %.1f cm, sasaran %s, detik %.1f, junjung %.1f"), Who ? TEXT("K") : TEXT("D"), int32(House->Beat), Side ? TEXT("kanan") : TEXT("kiri"), Miss, *Spot.ToCompactString(), Total, People[Who]->GetBody()->HoldAlpha);
					Worst = Miss;
				}
			}
		}
		if (Dig > WorstDig[Who] + 0.2)
		{
			WorstDig[Who] = Dig;
			const FRdtActing& Acting = People[Who]->GetBody()->Acting;
			DigWhen[Who] = FString::Printf(TEXT("detik %.1f babak %d gaya %d tangan %d%d junjung %.1f panik %.1f duduk %.1f"), Total, int32(House->Beat), People[Who]->Pose.IsSet() ? int32(*People[Who]->Pose) : -1,
				Acting.Hands[0].IsSet() ? 1 : 0, Acting.Hands[1].IsSet() ? 1 : 0, People[Who]->GetBody()->HoldAlpha, Acting.Flail, Acting.Sit);
		}
	}
}

void FRdtAutopilot::WatchHead()
{
	const UHouseStateSubsystem* House = Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const ADamarCharacter* Bearer = House->Damar.Get();
	const AHouseCarried* Carried = House->House.Get();
	// Rumah yang diletakkan ikut diukur, karena ia lewat di depan muka juga. Rumah yang masih sebesar aslinya tidak.
	if (!Bearer || !Carried || House->HouseSize > 0.2)
	{
		return;
	}
	const USkeletalMeshComponent* Mesh = Bearer->GetMesh();
	const FTransform Rest(Mesh->GetSkeletalMeshAsset()->GetComposedRefPoseMatrix(TEXT("head")));
	if (HeadDots.Num() == 0)
	{
		// Titik kulit kepala dan rambut, disimpan terhadap tulang kepala. Gelungan batik di ubun-ubun memang tempat duduk rumahnya.
		const FPositionVertexBuffer& Dots = Mesh->GetSkeletalMeshAsset()->GetResourceForRendering()->LODRenderData[0].StaticVertexBuffers.PositionVertexBuffer;
		for (uint32 Index = 0; Index < Dots.GetNumVertices(); Index += 5)
		{
			const FVector Dot(Dots.VertexPosition(Index));
			if (Dot.Z > 112.0 && FMath::Abs(Dot.X) < 34.0)
			{
				HeadDots.Add(Rest.InverseTransformPosition(Dot));
			}
		}
	}
	// Badan yang gepeng saat mendarat dipipihkan di ruang badannya, seperti yang digambar. GetSocketTransform memipihkan di sumbu tulangnya dan hasilnya meleset 12 cm.
	const FTransform Head = Mesh->GetSocketTransform(TEXT("head"), RTS_Component), Space = Mesh->GetComponentTransform(), Walls = Carried->GetTilted();
	double Worst = 0.0;
	FVector At;
	for (const FVector& Dot : HeadDots)
	{
		const FVector Local = Walls.InverseTransformPosition(Space.TransformPosition(Head.TransformPosition(Dot)));
		const double Deep = FMath::Min3(622.0 - FMath::Abs(Local.X), 262.0 - FMath::Abs(Local.Y), FMath::Min(Local.Z + 300.0, 380.0 - Local.Z)) * House->HouseSize;
		if (Deep > Worst)
		{
			Worst = Deep;
			At = Rest.TransformPosition(Dot);
		}
	}
	const FString When = FString::Printf(TEXT("b%d intip %.1f miring %.0f gaya %d celaka %d"), int32(House->Beat), Bearer->GetPeek(), FMath::RoundToDouble(House->Tilt.Size() / 5.0) * 5.0, Bearer->Pose.IsSet() ? int32(*Bearer->Pose) : -1, int32(Bearer->GetOut()));
	if (Worst > 1.5)
	{
		HeadTime.FindOrAdd(When) += Game.GetWorld()->GetDeltaSeconds();
		if (Worst > HeadDeep.FindOrAdd(When).X)
		{
			UE_LOG(LogRdt, Verbose, TEXT("RDT_KEPALA_RINCI %.1f cm detik %.2f %s jongkok %.1f tegak %.1f tilik %.1f jalan %.0f turun %.0f sentak %.2f gelung %s rumah %s adegan %d"), Worst, Total, *When, Bearer->GetBody()->Acting.Crouch, Bearer->GetBody()->Balance, Bearer->GetBody()->HoldAlpha,
				Bearer->GetVelocity().Size2D(), Bearer->GetVelocity().Z, House->ThumpAge, *Bearer->GetBody()->Crown.ToCompactString(), *Carried->GetRootComponent()->GetRelativeLocation().ToCompactString(), House->bScene);
			HeadDeep[When] = FVector(Worst, At.Y, At.Z);
		}
	}
	if (Worst > WorstHead + 2.0)
	{
		WorstHead = Worst;
		HeadWhen = FString::Printf(TEXT("detik %.1f %s titik (%.0f %.0f %.0f) jongkok %.1f tegak %.1f tilik %.1f turun %.0f gelung %s rumah %s"), Total, *When, At.X, At.Y, At.Z, Bearer->GetBody()->Acting.Crouch, Bearer->GetBody()->Balance, Bearer->GetBody()->HoldAlpha, Bearer->GetVelocity().Z, *Bearer->GetBody()->Crown.ToCompactString(), *Carried->GetRootComponent()->GetRelativeLocation().ToCompactString());
		UE_LOG(LogRdt, Display, TEXT("RDT_KEPALA %.1f cm %s"), Worst, *HeadWhen);
	}
}

void FRdtAutopilot::Finish(bool bPassed, const FString& Detail)
{
	HeadTime.ValueSort([](double A, double B) { return A > B; });
	FString Heads;
	for (const TPair<FString, double>& Pair : HeadTime)
	{
		if (Heads.Len() < 420)
		{
			Heads += FString::Printf(TEXT("%s=%.2f dtk %.0f cm di (%.0f %.0f); "), *Pair.Key, Pair.Value, HeadDeep[Pair.Key].X, HeadDeep[Pair.Key].Y, HeadDeep[Pair.Key].Z);
		}
	}
	UE_LOG(LogRdt, Display, TEXT("RDT_TEMBUS|%s|kepala ke rumah %.1f cm (%s, %d titik)|di atas 1,5 cm: %s"), *Scenario, WorstHead, *HeadWhen, HeadDots.Num(), *Heads);
	UE_LOG(LogRdt, Display, TEXT("RDT_TEMBUS|%s|Damar %.1f cm (%s)|Kirana %.1f cm (%s)"), *Scenario, WorstDig[0], *DigWhen[0], WorstDig[1], *DigWhen[1]);
	DigTime.ValueSort([](double A, double B) { return A > B; });
	FString Longest;
	for (const TPair<FString, double>& Pair : DigTime)
	{
		if (Longest.Len() < 260 && Pair.Value > 0.05)
		{
			Longest += FString::Printf(TEXT("%s=%.2f dtk; "), *Pair.Key, Pair.Value);
		}
	}
	UE_LOG(LogRdt, Display, TEXT("RDT_TEMBUS|%s|lama di atas 4 cm: %s"), *Scenario, *Longest);
	if (CameraDrift > 0.0)
	{
		bPassed = false;
		UE_LOG(LogRdt, Display, TEXT("RDT_HASIL|%s|kamera berputar sendiri %.0f derajat, pijakan: %s"), *Scenario, CameraDrift, *DriftBase);
	}

	if (FrameTimes.IsEmpty())
	{
		FrameTimes.Add(FApp::GetDeltaTime());
	}
	FrameTimes.Sort();
	float Sum = 0.0f;
	for (const float Time : FrameTimes)
	{
		Sum += Time;
	}
	const float Average = FrameTimes.Num() / FMath::Max(Sum, 0.001f);
	const float Low = 1.0f / FMath::Max(FrameTimes[FMath::FloorToInt32(FrameTimes.Num() * 0.99f)], 0.0001f);

	UE_LOG(LogRdt, Display, TEXT("RDT_HASIL|%s|%s|%s|waktu=%.1f jatuh=%d tabrak=%d pulih=%.2f fps=%.0f fps_1persen=%.0f"),
		*Scenario, bPassed ? TEXT("LULUS") : TEXT("GAGAL"), *Detail, Game.GetElapsed(), Game.GetFallCount(), Game.GetCrashCount(),
		LongestRecovery, Average, Low);
	Game.TellEffort();
	bEnding = true;
	FPlatformMisc::RequestExitWithStatus(false, bPassed ? 0 : 1);
}

bool FRdtAutopilot::Gaze(float DeltaTime)
{
	// Berdiri di depan tiap lubang dan menatap isinya. Hasilnya dinilai dari foto.
	UHouseStateSubsystem* House = Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const int32 Was = int32(GazeTime / 4.0);
	GazeTime += DeltaTime;
	const int32 Spell = int32(GazeTime / 4.0);
	const bool bLate = FMath::Fmod(GazeTime, 4.0) > 2.6;
	const bool bCave = Scenario.StartsWith(TEXT("sumber"));
	if (Spell < 1)
	{
		return true;
	}
	ACharacter* Person = bCave ? static_cast<ACharacter*>(House->Damar.Get()) : static_cast<ACharacter*>(House->Kirana.Get());
	AController* Mind = Person->GetController();
	const auto Stand = [Person, Mind](const FVector& Spot, const FRotator& Gazes)
	{
		Person->GetCharacterMovement()->StopMovementImmediately();
		Person->SetActorLocation(Spot + FVector(0.0, 0.0, 99.0), false, nullptr, ETeleportType::TeleportPhysics);
		Mind->SetControlRotation(Gazes);
	};
	if (bCave)
	{
		House->Spring.bOpen = true;
		if (Spell != Was && Spell == 1)
		{
			Stand(RdtSpring::Door + FVector(0.0, 190.0, 0.0), FRotator(-42.0, -90.0, 0.0));
		}
		if (bLate)
		{
			Shot(TEXT("a_gua"));
		}
		if (Spell == 2)
		{
			Finish(true, TEXT("lihat fotonya"));
		}
		return true;
	}
	House->Soup.bHatch = true;
	if (Spell == 1)
	{
		// Tingkapnya cuma terbuka di bagian tangga dan kincir.
		House->Beat = EStoryBeat::Tangga;
		House->Stairs.bOpen = true;
	}
	else if (Spell == 2)
	{
		House->Beat = EStoryBeat::Sup;
	}
	if (Spell != Was && Spell == 1)
	{
		Stand(UHouseStateSubsystem::InteriorOrigin + RdtMend::Ladder + FVector(-60.0, 190.0, 0.0), FRotator(30.0, -75.0, 0.0));
	}
	else if (Spell != Was && Spell == 2)
	{
		Stand(UHouseStateSubsystem::InteriorOrigin + RdtCellar::Hatch + FVector(-110.0, 60.0, 0.0), FRotator(-42.0, -60.0, 0.0));
	}
	else if (Spell != Was && Spell == 3)
	{
		Game.MoveToAttic(true);
		Stand(UHouseStateSubsystem::AtticOrigin + RdtMend::Hatch + FVector(110.0, 60.0, 0.0), FRotator(-42.0, -120.0, 0.0));
	}
	if (bLate)
	{
		Shot(Spell == 1 ? TEXT("a_langit") : Spell == 2 ? TEXT("a_gudang") : TEXT("a_loteng"));
	}
	if (Spell == 4)
	{
		Finish(true, TEXT("lihat fotonya"));
	}
	return true;
}

void FRdtAutopilot::Observe(const AKiranaCharacter& Person, const FVector& Local)
{
	const bool bGrounded = Person.GetCharacterMovement()->IsMovingOnGround();

	// Pemain otomatis tidak pernah menggerakkan kamera, jadi arahnya tidak boleh berubah.
	const double Yaw = Person.GetControlRotation().Yaw;
	const double Drift = FMath::Abs(FRotator::NormalizeAxis(Yaw - StartYaw.Get(Yaw)));
	StartYaw = StartYaw.Get(Yaw);
	if (Drift > CameraDrift + 0.5 && !PlaysPranks())
	{
		CameraDrift = Drift;
		DriftBase = GetNameSafe(Person.GetMovementBaseActor(&Person));
	}
	// Hanya lantai ruangan yang dihitung, bukan dasar lubang.
	if (bGrounded && Local.Z > 60.0)
	{
		FarthestGrounded = FMath::Max(FarthestGrounded, Local.X);
	}

	// Waktu pulih: dari kaki melewati lantai sampai berdiri lagi.
	if (FallStart < 0.0 && Local.Z < 60.0)
	{
		FallStart = Total;
	}
	else if (FallStart >= 0.0 && bGrounded && Local.Z > 60.0)
	{
		LongestRecovery = FMath::Max(LongestRecovery, Total - FallStart);
		FallStart = -1.0;
	}
}

bool FRdtAutopilot::WalkTo(const AKiranaCharacter& Person, const FVector& Local, FVector2D Goal)
{
	const FVector Delta(Goal.X - Local.X, Goal.Y - Local.Y, 0.0);
	if (Delta.Size() < 25.0)
	{
		return true;
	}
	const FVector Stick = FRotator(0.0, Person.GetControlRotation().Yaw, 0.0).UnrotateVector(Delta.GetSafeNormal());
	Kirana.Move = FVector2D(Stick.Y, Stick.X);
	return false;
}

bool FRdtAutopilot::WalkPath(const AKiranaCharacter& Person, const FVector& Local, std::initializer_list<FVector2D> Path)
{
	if (Leg < int32(Path.size()) && WalkTo(Person, Local, Path.begin()[Leg]))
	{
		++Leg;
	}
	return Leg >= int32(Path.size());
}

bool FRdtAutopilot::WalkDamar(FVector2D Goal)
{
	const ADamarCharacter* Brother = Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Damar.Get();
	const FVector Stood = Brother->GetActorLocation();
	bool bDetour = false;
	if (PlaysPranks() && Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Beat != EStoryBeat::Kincir && (Stood.Y < -770.0) != (Goal.Y < -770.0) && FMath::Abs(Goal.X) < 2600.0 && Stood.X > 0.0)
	{
		// Ulahnya membawanya ke balik pagar lembah: lewat pintunya lagi, bukan menembus pagar.
		constexpr double GateX = 1345.0;
		const bool bLined = FMath::Abs(Stood.X - GateX) < 55.0;
		const double Side = Stood.Y < -770.0 ? FMath::Min(Stood.Y, -880.0) : -640.0;
		Goal = bLined ? FVector2D(GateX, Stood.Y < -770.0 ? -620.0 : -900.0) : FVector2D(GateX, Side);
		bDetour = true;
	}
	const FVector Delta = (FVector(Goal, 0.0) - Stood) * FVector(1.0, 1.0, 0.0);
	if (Delta.Size() < 22.0)
	{
		return !bDetour;
	}
	FVector Way = Delta.GetSafeNormal();
	if (Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Beat == EStoryBeat::Bos)
	{
		// Di kebun ada tripod dan mainan di tengah jalan. Seperti orang, ia memutarinya dari sisi yang kosong.
		FCollisionQueryParams Query;
		Query.AddIgnoredActor(Brother);
		Query.AddIgnoredActor(Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>()->House.Get());
		for (const double Turn : {0.0, 40.0, -40.0, 75.0, -75.0, 105.0, -105.0})
		{
			const FVector Try = Way.RotateAngleAxis(Turn, FVector::UpVector), From = Brother->GetActorLocation();
			FHitResult Struck;
			if (!Game.GetWorld()->SweepSingleByChannel(Struck, From, From + Try * FMath::Min(90.0, Delta.Size()), FQuat::Identity, ECC_Pawn, FCollisionShape::MakeSphere(38.0f), Query))
			{
				Way = Try;
				break;
			}
		}
	}
	const FVector Stick = FRotator(0.0, Brother->GetControlRotation().Yaw, 0.0).UnrotateVector(Way);
	Damar.Move = FVector2D(Stick.Y, Stick.X);
	return false;
}

void FRdtAutopilot::SolveIntro()
{
	const UHouseStateSubsystem* House = Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FRdtStory* Story = Game.GetStory();
	const double Time = Story->GetBeatTime();
	switch (House->Beat)
	{
	case EStoryBeat::Bertengkar:
		if (Time > 1.6)
		{
			Shot(TEXT("0a_bertengkar"));
		}
		// Uji tombol sekaligus menguji tombol lewati dialog.
		Damar.bSkip = PressesKeys() && FMath::Fmod(Time, 0.4) < 0.1;
		break;
	case EStoryBeat::Menyusut:
		if (Time > 2.0)
		{
			Shot(TEXT("0b_menyusut"));
		}
		if (Time > 3.4)
		{
			Shot(TEXT("0c_menyusut"));
		}
		break;
	case EStoryBeat::Angkat:
		if (Time > 1.5)
		{
			Shot(TEXT("0d_sekoper"));
			WalkDamar(FVector2D(House->House->GetActorLocation()));
			// Kirana loncat dulu, lalu Damar mengangkat, seperti yang diajarkan obrolannya.
			Kirana.bJump = Time > 3.0 && Time < 5.0 && FMath::Fmod(Time, 1.0) < 0.1;
			Damar.bInteract = Time > 9.0 && FMath::Fmod(Time, 0.6) < 0.1;
		}
		break;
	case EStoryBeat::Intip:
		if (Seek())
		{
			Shot(TEXT("0h_cari"));
			break;
		}
		if (Time > 1.6)
		{
			Shot(TEXT("0e_angkat"));
			// Miring ke depan saja, supaya lemarinya tidak ikut meluncur.
			Damar.Tilt = FVector2D(0.0, FMath::Fmod(Time, 8.0) < 6.0 ? 0.5 : 0.0);
			Kirana.bGrip = true;
		}
		if (const FRdtLine* Line = Story->GetLine())
		{
			if (Line->Text.StartsWith(TEXT("AAAA")))
			{
				Shot(TEXT("0f_mata_raksasa"));
			}
			else if (Line->Text.StartsWith(TEXT("Ini aku")))
			{
				Shot(TEXT("0g_mata_raksasa"));
			}
		}
		break;
	default:
		break;
	}
}

bool FRdtAutopilot::Seek()
{
	const UHouseStateSubsystem* House = Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const FRdtStory* Story = Game.GetStory();
	bool bBusy = false;
	for (const bool bDamar : {true, false})
	{
		const TOptional<FVector> Spot = Story ? Story->GetNookSpot(bDamar) : TOptional<FVector>();
		if (!Spot)
		{
			continue;
		}
		bBusy = true;
		const bool bHere = !Story->GetNookPrompt(bDamar).Key.IsEmpty();
		if (bDamar)
		{
			Damar.bInteract = bHere && FMath::Fmod(Total, 0.6) < 0.1;
			if (!bHere)
			{
				WalkDamar(FVector2D(*Spot));
			}
		}
		else
		{
			Kirana.bInteract = bHere && FMath::Fmod(Total, 0.6) < 0.1;
			if (!bHere || FVector::Dist2D(House->GetKiranaFeet(), *Spot) > 60.0)
			{
				WalkTo(*House->Kirana, House->GetKiranaFeet(), FVector2D(*Spot));
			}
		}
	}
	return bBusy;
}

FVector2D FRdtAutopilot::BridgeTilt(const ASlidingCabinet& Cabinet)
{
	const FSlideSim& Sim = Cabinet.GetSim();
	if (Sim.Phase != ESlidePhase::Sliding)
	{
		return FVector2D::ZeroVector;
	}
	// Seperti pemain: tegakkan rumah saat bufet diperkirakan berhenti di atas lubang.
	const double Distance = Sim.GapCenterX - Sim.X;
	const double Direction = FMath::Sign(Distance);
	const double Toward = Sim.V * Direction;
	const double StopDistance = Toward > 0.0 ? Toward * Toward / 1040.0 + Toward * 0.15 : 0.0;
	return StopDistance >= FMath::Abs(Distance) ? FVector2D::ZeroVector : FVector2D(Direction, 0.0);
}

void FRdtAutopilot::Prepare(const ASlidingCabinet& Cabinet, const AKiranaCharacter& Person, const FVector& Local)
{
	const FSlideSim& Sim = Cabinet.GetSim();
	const bool bReady = StepTime > 1.0;

	if (Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Beat < EStoryBeat::Jembatan)
	{
		StepTime = 0.0;
		if (Game.GetStory() && PlaysIntro())
		{
			SolveIntro();
		}
	}
	else if (Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Beat >= EStoryBeat::Sup)
	{
		// Dimulai dari titik simpan di tengah bab.
		Step = SolveStep + 11;
	}
	else if (Scenario == TEXT("terobos"))
	{
		BreakOut();
	}
	else if (Scenario.StartsWith(TEXT("tamat")) || Scenario.StartsWith(TEXT("tangga")) || Scenario.StartsWith(TEXT("kincir")) || Scenario.StartsWith(TEXT("sumber")) || Scenario.StartsWith(TEXT("titipan")) || Scenario == TEXT("air") || Scenario == TEXT("air_iseng"))
	{
		Step = SolveStep + 5;
	}
	else if (Scenario.StartsWith(TEXT("foto")))
	{
		ShootPhotos();
	}
	else if (Scenario == TEXT("selesai") || Scenario.StartsWith(TEXT("utuh")) || Scenario.StartsWith(TEXT("malam")) || Scenario == TEXT("ulang") || Scenario == TEXT("hanyut") || PressesKeys() || PlaysRandom())
	{
		Kirana.bGrip = true;
		if (StepTime > 0.6)
		{
			Shot(TEXT("1_awal"));
		}
		if (bReady)
		{
			Step = SolveStep;
		}
	}
	else if (Scenario == TEXT("tabrak"))
	{
		Kirana.bGrip = true;
		Damar.Tilt = bReady ? FVector2D(1.0, 0.0) : FVector2D::ZeroVector;
		if (Sim.CrashCount > 0)
		{
			Shot(TEXT("1_brak"));
			Step = SolveStep;
		}
	}
	else if (Scenario == TEXT("jatuh"))
	{
		Damar.Tilt = bReady && Game.GetFallCount() == 0 ? FVector2D(1.0, 0.0) : FVector2D::ZeroVector;
		if (Local.X > -110.0)
		{
			Shot(TEXT("1_terdorong"));
		}
		if (Game.GetFallCount() > 0 && LongestRecovery > 0.0)
		{
			Step = SolveStep;
		}
	}
	else if (Scenario == TEXT("lompat"))
	{
		// Melompat di banyak titik, juga sesaat setelah kakinya lepas dari tepi, dengan rumah tegak dan miring.
		const double Edges[] = {-104.0, -84.0, -66.0, -52.0, -40.0};
		constexpr int32 Tries = 15;
		if (Leg >= Tries || FarthestGrounded > -60.0)
		{
			Finish(Leg >= Tries, FString::Printf(TEXT("%d lompatan, terjauh berdiri X=%.0f"), Leg, FarthestGrounded));
		}
		else if (!bWasLifted)
		{
			bWasLifted = Person.GetOut() == EOut::None && Person.IsOnGround() && WalkTo(Person, Local, FVector2D(-420.0, 160.0));
		}
		else if (Person.GetOut() == EOut::None)
		{
			Damar.Tilt = FVector2D((Leg / 5) * 0.36, 0.0);
			WalkTo(Person, Local, FVector2D(560.0, 160.0));
			Kirana.bJump = Local.X > Edges[Leg % 5] && Local.X < 0.0;
		}
		else
		{
			bWasLifted = false;
			++Leg;
		}
	}
	else if (Scenario == TEXT("gerak"))
	{
		Studio(Person, Local, Game.GetWorld()->GetDeltaSeconds());
	}
	else if (Scenario == TEXT("hiasan"))
	{
		Kirana.bGrip = true;
		if (Step == 0 && bReady)
		{
			for (AHouseProp* Prop : TActorRange<AHouseProp>(Game.GetWorld()))
			{
				if (Prop->HouseGravity->IsInRoom())
				{
					PropStart.Add(Prop->GetActorLocation().X);
				}
			}
			Next();
		}
		else if (Step > 0)
		{
			Damar.Tilt = FVector2D((Step == 1 ? 14.0 : 25.0) / 35.0, 0.0);
			if (StepTime > 2.5)
			{
				FString Detail;
				if (!CheckProps(Detail) || Step == 2)
				{
					Finish(!Detail.Contains(TEXT("(!)")) && Sim.X == Sim.StartX, FString::Printf(TEXT("langkah %d %s"), Step, *Detail));
				}
				Next();
			}
		}
	}
	else if (Scenario == TEXT("jepit"))
	{
		// Biarkan bufet menabrak kanan, taruh Kirana di kiri, lalu dorong bufet kembali ke arahnya.
		if (Step == 0)
		{
			Kirana.bGrip = true;
			Damar.Tilt = bReady ? FVector2D(1.0, 0.0) : FVector2D::ZeroVector;
			if (Sim.CrashCount > 0)
			{
				Next();
			}
		}
		else if (Step == 1)
		{
			if (StepTime > 0.8 && WalkTo(Person, Local, FVector2D(-430.0, 0.0)))
			{
				Next();
			}
		}
		else
		{
			Kirana.bGrip = true;
			Damar.Tilt = FVector2D(-1.0, 0.0);
			bWasLifted |= Local.Z > 170.0;
			if (Sim.X < -400.0 && StepTime > 1.0)
			{
				Shot(TEXT("1_terjepit"));
			}
			if (StepTime > 6.0)
			{
				if (bWasLifted)
				{
					Step = SolveStep;
				}
				else
				{
					Finish(false, FString::Printf(TEXT("Kirana tidak terangkat, di %s, bufet %.0f"), *Local.ToCompactString(), Sim.X));
				}
			}
		}
	}
	else
	{
		Finish(false, TEXT("skenario tidak dikenal"));
	}

	if (Step == SolveStep)
	{
		StepTime = 0.0;
	}
}

void FRdtAutopilot::MeasureFeet(const ARdtCharacter& Person, int32 Who, float DeltaTime)
{
	const USkeletalMeshComponent* Body = Person.GetMesh();
	const FVector Velocity = Person.GetCharacterMovement()->Velocity * FVector(1.0, 1.0, 0.0);
	const FName Names[] = {TEXT("ball_l"), TEXT("ball_r")};
	const FVector Feet[] = {Body->GetSocketLocation(Names[0]), Body->GetSocketLocation(Names[1])};
	// Kaki yang lebih rendah adalah yang menapak. Dicatat hanya saat lajunya sudah tetap.
	const int32 Down = Feet[0].Z < Feet[1].Z ? 0 : 1;
	if (Velocity.Size() > 300.0 && Person.GetCharacterMovement()->IsMovingOnGround() && FMath::Abs(Feet[0].Z - Feet[1].Z) > 2.0)
	{
		Slip[Who] += ((Feet[Down] - LastFoot[Who][Down]) | Velocity.GetSafeNormal());
		Walked[Who] += Velocity.Size() * DeltaTime;
	}
	LastFoot[Who][0] = Feet[0];
	LastFoot[Who][1] = Feet[1];
}

void FRdtAutopilot::Studio(const AKiranaCharacter& Person, const FVector& Local, float DeltaTime)
{
	const UHouseStateSubsystem* House = Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const ADamarCharacter* Brother = House->Damar.Get();
	const ARdtCharacter* People[] = {Brother, &Person};
	const double T = StepTime;
	for (int32 Who = 0; Who < 2; ++Who)
	{
		if (!Cameras[Who].IsValid())
		{
			ACameraActor* Camera = Game.GetWorld()->SpawnActor<ACameraActor>();
			Camera->GetCameraComponent()->SetConstraintAspectRatio(false);
			Camera->GetCameraComponent()->SetFieldOfView(Who ? 58.0f : 52.0f);
			Cameras[Who] = Camera;
			APlayerController* Viewer = Cast<APlayerController>(People[Who]->GetController());
			Viewer->SetViewTarget(Camera);
			// Tempat yang lega, supaya tidak ada perabot di depan lensa.
			const_cast<ARdtCharacter*>(People[Who])->SetActorLocation(Who ? UHouseStateSubsystem::InteriorOrigin + FVector(260.0, -40.0, 100.0) : FVector(900.0, 0.0, 97.0), false, nullptr, ETeleportType::TeleportPhysics);
		}
		if (AHUD* Screen = Cast<APlayerController>(People[Who]->GetController())->GetHUD())
		{
			Screen->bShowHUD = false;
		}
		// Kamera Kirana memandang dapur dari atas lubang. Kamera Damar di depan samping, ikut berjalan.
		const FVector Focus = People[Who]->GetActorLocation() + FVector(0.0, 0.0, Who ? -18.0 : 22.0);
		const FVector From = Focus + (Who ? FVector(-250.0, -110.0, 35.0) : FVector(250.0, -300.0, 40.0));
		Cameras[Who]->SetActorLocationAndRotation(From, (Focus - From).Rotation());
		MeasureFeet(*People[Who], Who, DeltaTime);
	}

	// Dialog dilewati supaya tingkah iseng saat diam ikut terekam.
	Damar.bSkip = FMath::Fmod(T, 0.4) < 0.1;

	// Adegannya tersusun per detik, sama untuk kedua layar.
	const FVector2D Away[] = {FVector2D(1450.0, 0.0), FVector2D(900.0, 0.0)};
	if (T > 1.0 && T < 2.6)
	{
		WalkDamar(Away[0]);
		WalkTo(Person, Local, FVector2D(490.0, 40.0));
	}
	else if (T >= 2.6 && T < 4.2)
	{
		WalkDamar(Away[1]);
		WalkTo(Person, Local, FVector2D(300.0, -60.0));
	}
	else if (T >= 4.6 && T < 5.4)
	{
		Damar.bJump = Kirana.bJump = T < 4.7;
	}
	else if (T >= 5.8 && T < 7.2)
	{
		Damar.Tilt = FVector2D(-0.55, 0.0);
	}
	else if (T >= 7.2 && T < 8.8)
	{
		Kirana.bGrip = true;
		Damar.Tilt = FVector2D(T < 8.2 ? 0.62 : 0.0, 0.0);
	}
	if (Brother->GetBody()->HoldAlpha > 0.99f)
	{
		const AHouseCarried* Carried = House->House.Get();
		const FName Hands[] = {TEXT("hand_l"), TEXT("hand_r")};
		for (int32 Side = 0; Side < 2; ++Side)
		{
			const double Miss = FVector::Dist(Brother->GetMesh()->GetSocketLocation(Hands[Side]), Carried->GetGrip(Side == 1));
			if (Miss > WorstGrip + 1.0)
			{
				UE_LOG(LogRdt, Display, TEXT("RDT_GERAK|tangan %d meleset %.1f di detik %.2f, miring %s"), Side, Miss, T, *House->Tilt.ToString());
			}
			WorstGrip = FMath::Max(WorstGrip, Miss);
		}
	}
	if (T > Snaps * 0.32)
	{
		Shot(FString::Printf(TEXT("%02d"), Snaps++));
	}
	if (T > 16.0)
	{
		const double Part[] = {Slip[0] / FMath::Max(Walked[0], 1.0), Slip[1] / FMath::Max(Walked[1], 1.0)};
		Finish(FMath::Abs(Part[0]) < 0.12 && FMath::Abs(Part[1]) < 0.12 && WorstGrip < 12.0,
			FString::Printf(TEXT("kaki meluncur Damar %.2f Kirana %.2f, tangan meleset %.1f cm"), Part[0], Part[1], WorstGrip));
	}
}

void FRdtAutopilot::Solve(const ASlidingCabinet& Cabinet, const AKiranaCharacter& Person, const FVector& Local)
{
	switch (Step - SolveStep)
	{
	case 0:
		Kirana.bGrip = true;
		Damar.Tilt = BridgeTilt(Cabinet);
		if (StepTime > 0.55)
		{
			Shot(TEXT("2_miring"));
		}
		if (Cabinet.GetSim().Phase == ESlidePhase::Bridged && StepTime > 0.3)
		{
			Next();
		}
		break;
	case 1:
		Kirana.bGrip = true;
		if (StepTime > 0.6)
		{
			Shot(TEXT("3_jembatan"));
			Next();
		}
		break;
	case 2:
		if (Local.Z > 170.0 || WalkTo(Person, Local, FVector2D(-160.0, 0.0)))
		{
			Next();
		}
		break;
	case 3:
		if (Local.X > 40.0)
		{
			Shot(TEXT("4_menyeberang"));
		}
		if (WalkPath(Person, Local, {FVector2D(300.0, 0.0), FVector2D(520.0, -165.0)}))
		{
			Next();
		}
		break;
	case 4:
		Kirana.bInteract = FMath::Fmod(StepTime, 0.3) < 0.1;
		if (Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>()->bLightsOn)
		{
			Next();
		}
		break;
	case 5:
	case 6:
	case 7:
	case 8:
	case 9:
	case 10:
	case 11:
		SolveWater(Person, Local);
		break;
	default:
		if (StepTime > 0.6)
		{
			Shot(TEXT("9_selesai"));
		}
		if (StepTime > 1.8)
		{
			const EStoryBeat Beat = Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Beat;
			const bool bCrashed = Game.GetCrashCount() > 0;
			const bool bFell = Game.GetFallCount() > 0;
			bool bPassed = (PlaysWholeChapter() ? Game.IsFinished() : Beat >= EStoryBeat::Titipan) && (PlaysRandom() || LongestRecovery <= 5.5);
			// Yang menekan sembarangan boleh jatuh. Yang penting bagiannya tetap bisa selesai.
			bPassed &= !PlaysWholeChapter() || PlaysRandom() || PlaysPranks() || (!bCrashed && !bFell);
			bPassed &= Escaped.IsEmpty();
			if (Scenario == TEXT("ulang") && RestartCount == 0)
			{
				++RestartCount;
				bEnding = true;
				Game.Restart();
				return;
			}
			bPassed &= Game.GetGameInstance()->GetNumLocalPlayers() == 2;
			bPassed &= Scenario != TEXT("tabrak") || bCrashed;
			bPassed &= Scenario != TEXT("jatuh") || bFell;
			bPassed &= PlaysRandom() || PlaysPranks() || bWasWashed == (Scenario == TEXT("hanyut"));
			if (bRecording)
			{
				return;
			}
			Finish(bPassed, PlaysWholeChapter() ? TEXT("bab selesai") : TEXT("gerbang terbuka"));
		}
		break;
	}
}

void FRdtAutopilot::SolveWater(const AKiranaCharacter& Person, const FVector& Local)
{
	const UHouseStateSubsystem* House = Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const AWaterGate* Gate = *TActorIterator<AWaterGate>(Game.GetWorld());
	const FVector Wheel = Gate->GetWheelLocation();
	bWasWashed |= House->IsWashedOut();

	if (House->Beat == EStoryBeat::Air && !House->bTinSeen)
	{
		// Kirana membuka lemari bawah, lalu Damar mengintip dari atas.
		Damar.bPeek = !Seek();
		Shot(TEXT("5a_cari_gagang"));
		Leg = 0;
		return;
	}
	switch (Step - SolveStep)
	{
	case 5:
		// Tunggu di dekat ujung rak.
		if (WalkPath(Person, Local, {FVector2D(420.0, -60.0), FVector2D(290.0, -130.0)}))
		{
			Shot(TEXT("5_rak"));
			Next();
		}
		break;
	case 6:
		if (House->Handle.Phase == EHandlePhase::Shelf)
		{
			Kirana.bGrip = true;
			Damar.Tilt = FVector2D(-1.0, 0.0);
		}
		else if (House->Handle.Phase == EHandlePhase::Falling)
		{
			Kirana.bGrip = true;
		}
		else if (House->Handle.Phase == EHandlePhase::Held)
		{
			Leg = 0;
			Next();
		}
		else if (House->Handle.Phase == EHandlePhase::Floor)
		{
			WalkTo(Person, Local, FVector2D(House->Handle.Pos));
		}
		break;
	case 7:
	{
		const bool bArrived = WalkDamar(FVector2D(Wheel.X - 92.0, Wheel.Y - 81.0));
		if (WalkPath(Person, Local, {FVector2D(420.0, -60.0), FVector2D(480.0, 0.0)}) && bArrived)
		{
			Kirana.bInteract = FMath::Fmod(StepTime, 0.3) < 0.1;
		}
		if (House->Water.bTapOpen)
		{
			Leg = 0;
			Next();
		}
		break;
	}
	case 8:
	{
		const bool bOnTable = Scenario == TEXT("hanyut") || WalkPath(Person, Local, {FVector2D(330.0, 60.0), FVector2D(355.0, 192.0), FVector2D(465.0, 190.0)});
		if (bOnTable && House->Water.Level > 45.0)
		{
			Shot(TEXT("6_air"));
			Next();
		}
		break;
	}
	case 9:
		Kirana.bGrip = true;
		Damar.Tilt = House->IsWashedOut() ? FVector2D::ZeroVector : FVector2D(1.0, 0.0);
		if (StepTime > 0.9)
		{
			Shot(TEXT("7_kincir"));
		}
		if (House->WashTime > 1.6)
		{
			Shot(TEXT("7b_saku"));
		}
		if (House->Water.Wheel >= 1.0 && !House->IsWashedOut())
		{
			Leg = 0;
			Next();
		}
		break;
	case 10:
		if (StepTime > 1.5 && (WalkDamar(FVector2D(Gate->GetActorLocation().X - 140.0, 0.0)) || House->Beat >= EStoryBeat::Titipan))
		{
			Shot(TEXT("8_gerbang"));
			Next();
		}
		break;
	default:
		if (House->Beat < EStoryBeat::Sup)
		{
			WalkDamar(FVector2D(Gate->GetActorLocation().X + 200.0, 0.0));
		}
		else if (House->Beat == EStoryBeat::Sup)
		{
			SolveSoup(Person);
			if (PlaysRandom())
			{
				WalkRound(0, Damar, House->Damar->GetVelocity().Size2D());
				WalkRound(1, Kirana, Person.GetVelocity().Size2D());
			}
		}
		else if (House->Beat == EStoryBeat::Balon)
		{
			SolveBalloon(Person);
		}
		else if (House->Beat == EStoryBeat::Kecil)
		{
			if (Game.GetStory()->GetBeatTime() > 2.0)
			{
				Shot(TEXT("8b_oyen"));
			}
			SolveTiny(Person);
		}
		else if (House->Beat == EStoryBeat::Bos)
		{
			SolveBoss(Person);
		}
		else if (Game.GetStory()->GetBeatTime() > 2.0)
		{
			Shot(TEXT("8c_besar"));
		}
		if (Game.IsFinished() || (!PlaysWholeChapter() && House->Beat >= (Scenario.StartsWith(TEXT("sup")) ? EStoryBeat::Balon : Scenario.StartsWith(TEXT("balon")) ? EStoryBeat::Kecil : EStoryBeat::Titipan)))
		{
			Next();
		}
		break;
	}
}

void FRdtAutopilot::Tick(float DeltaTime)
{
	Damar = Kirana = FRdtInput();
	if (LookAround(DeltaTime))
	{
		return;
	}
	// Untuk memeriksa tampilan: -RdtPotret=2 mengambil gambar tiap dua detik.
	static const double Every = []
	{
		float Value = 0.0f;
		FParse::Value(FCommandLine::Get(), TEXT("RdtPotret="), Value);
		return double(Value);
	}();
	// Untuk memeriksa suaranya tanpa membunyikan pengeras: -DeterministicAudio -RdtRekam=60 menyimpan WAV di Saved/BouncedWavFiles.
	static const double Record = []
	{
		float Value = 0.0f;
		FParse::Value(FCommandLine::Get(), TEXT("RdtRekam="), Value);
		return double(Value);
	}();
	static const double FilmFrom = []
	{
		float Value = 0.0f;
		FParse::Value(FCommandLine::Get(), TEXT("RdtFilmDari="), Value);
		return double(Value);
	}();
	static const bool bNoMusic = FParse::Param(FCommandLine::Get(), TEXT("RdtTanpaMusik"));
	if (Record > 0.0)
	{
		if (bNoMusic)
		{
			RdtAsset::MusicVolume = 0.0f;
		}
		if (RecordTime == 0.0)
		{
			UE_LOG(LogRdt, Verbose, TEXT("RDT_UCAP|%.2f|MULAI"), Game.GetWorld()->GetAudioTimeSeconds());
			UAudioMixerBlueprintLibrary::StartRecordingOutput(Game.GetWorld(), float(Record));
		}
		static const int32 FilmEvery = []
		{
			int32 Value = 1;
			FParse::Value(FCommandLine::Get(), TEXT("RdtFilmTiap="), Value);
			return FMath::Max(Value, 1);
		}();
		if (!FilmFolder().IsEmpty() && RecordTime < Record && RecordTime >= FilmFrom && FilmTick++ % FilmEvery == 0)
		{
			FScreenshotRequest::RequestScreenshot(FilmFolder() / FString::Printf(TEXT("f%05d.bmp"), FilmFrame++), false, false);
		}
		const double Was = RecordTime;
		RecordTime += DeltaTime;
		bRecording = RecordTime < Record + 2.0;
		if (Was < Record && RecordTime >= Record)
		{
			UAudioMixerBlueprintLibrary::StopRecordingOutput(Game.GetWorld(), EAudioRecordingExportType::WavFile, Scenario, TEXT(""));
		}
	}
	if (Every > 0.0 && Game.GetStory() && !Game.GetScene())
	{
		SnapTime += DeltaTime;
		Shot(FString::Printf(TEXT("t%03d"), FMath::FloorToInt32(SnapTime / Every)));
	}
	// Untuk memeriksa menu jeda di tengah bagian mana pun: -RdtJeda=5 membukanya di detik kelima, memotretnya, lalu menutupnya.
	static const double PauseAt = []
	{
		float Value = 0.0f;
		FParse::Value(FCommandLine::Get(), TEXT("RdtJeda="), Value);
		return double(Value);
	}();
	if (PauseAt > 0.0 && PauseTime >= 0.0 && Game.GetStory() && !Game.GetScene())
	{
		PauseTime += FApp::GetDeltaTime();
		if (PauseTime > PauseAt)
		{
			Game.SetPaused(true);
			if (PauseTime > PauseAt + 1.0)
			{
				Shot(TEXT("jeda"));
			}
			if (PauseTime > PauseAt + 1.6)
			{
				Game.SetPaused(false);
				PauseTime = -1.0;
			}
			return;
		}
	}
	WatchArms();
	WatchMoves();
	// Pemeriksaan obrolan: sesudah detik kelima keduanya diam saja, seperti pemain yang sedang berpikir.
	if (Scenario.EndsWith(TEXT("_diam")) && Game.GetStory() && !Game.GetScene())
	{
		IdleTime += DeltaTime;
		if (IdleTime > 5.0)
		{
			if (IdleTime > 150.0)
			{
				Finish(true, TEXT("obrolan selesai didengar"));
			}
			return;
		}
	}
	if (HidesScreen() || (!FilmFolder().IsEmpty() && !FParse::Param(FCommandLine::Get(), TEXT("RdtFilmLayar"))))
	{
		for (const ULocalPlayer* Local : Game.GetGameInstance()->GetLocalPlayers())
		{
			if (Local->PlayerController && Local->PlayerController->GetHUD())
			{
				Local->PlayerController->GetHUD()->bShowHUD = false;
			}
		}
	}
	if (OpensAlbum())
	{
		StepTime += DeltaTime;
		FrameTimes.Add(FApp::GetDeltaTime());
		if (SkipsTitle())
		{
			BrowseAlbum();
		}
		else
		{
			if (Scenario == TEXT("judul"))
			{
				Total += DeltaTime;
				if (Total > 4.0)
				{
					Shot(FString::Printf(TEXT("%02d"), FMath::FloorToInt32(Total)));
				}
				if (Total > 124.0)
				{
					Finish(true, TEXT("semua tokoh sudah memperagakan gayanya"));
				}
				return;
			}
			Scenario == TEXT("ganti") ? BrowseKeys() : BrowseMenu();
		}
		return;
	}
	if (const FRdtScene* Scene = Game.GetScene())
	{
		if (Scene->GetShotTime() > 0.55 * Scene->GetShot().Length)
		{
			Shot(FString::Printf(TEXT("adegan_%s_%d"), *Scene->GetName(), Scene->GetIndex()));
		}
		if (PressesKeys())
		{
			PressKeys();
		}
		return;
	}
	if (Scenario == TEXT("adegan") && Game.GetStory() && Game.GetStory()->GetBeatTime() > 1.0)
	{
		Shot(TEXT("sesudah"));
		if (Game.GetStory()->GetBeatTime() > 1.6 && !bEnding && (Record <= 0.0 || RecordTime > Record + 2.0))
		{
			const UHouseStateSubsystem* House = Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>();
			FrameTimes.Add(FApp::GetDeltaTime());
			const bool bHome = FVector::Dist(House->Kirana->GetActorLocation(), UHouseStateSubsystem::InteriorOrigin) < 600.0;
			Finish(House->Beat == EStoryBeat::Menyusut && bHome, TEXT("pembuka habis"));
		}
		return;
	}
	// Gambar orang yang sedang celaka, di tengah kejadian dan saat hampir pulih.
	for (const ARdtCharacter* Person : {static_cast<const ARdtCharacter*>(Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Damar.Get()), static_cast<const ARdtCharacter*>(Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Kirana.Get())})
	{
		if (Person && Person->GetOut() != EOut::None && Person->GetOutTime() > 0.25)
		{
			Shot(FString::Printf(TEXT("celaka%d%s_%s"), int32(Person->GetOut()), Person->IsA<ADamarCharacter>() ? TEXT("D") : TEXT("K"), Person->GetHeal() > 0.5 ? TEXT("pulih") : Person->GetOutTime() > 0.9 ? TEXT("duduk") : TEXT("kena")));
		}
	}
	if (const ARdtValley* Valley = ARdtValley::Find(Game.GetWorld()); Valley && Valley->IsPeeking() && Valley->IsBesideDamar())
	{
		Shot(FString::Printf(TEXT("nongol%d"), int32(Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>()->Beat)));
	}
	if (TurnsCamera())
	{
		Total += DeltaTime;
		FrameTimes.Add(FApp::GetDeltaTime());
		TurnAround(DeltaTime);
		return;
	}
	if (FindsTraps())
	{
		Total += DeltaTime;
		FrameTimes.Add(FApp::GetDeltaTime());
		SurveyTraps();
		return;
	}
	if (PlaysRandom() && FiddleTime < FiddleLong)
	{
		Fiddle(DeltaTime);
		return;
	}
	if (IsRowdy() && Prank(DeltaTime))
	{
		return;
	}
	if (PlaysPranks() && Game.GetPhoto())
	{
		// Ulahnya membuka mode foto. Pemain sungguhan akan menutupnya.
		Game.TogglePhoto();
	}
	Play(DeltaTime);
	if (const UHouseStateSubsystem* Walker = Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>(); Walker->Damar.IsValid() && Walker->Kirana.IsValid() && !Walker->bScene)
	{
		// Bahan Tools/buat_jalur.py. Kirana cuma dicatat selagi ia di luar rumah.
		for (int32 Index = 0; Index < 2; ++Index)
		{
			const FVector Spot = Index ? Walker->Kirana->GetActorLocation() : Walker->Damar->GetActorLocation();
			if (FVector::Dist(Spot, LastTrack[Index]) > 70.0 && (Index == 0 || FVector::Dist2D(Spot, UHouseStateSubsystem::InteriorOrigin) > 6000.0))
			{
				LastTrack[Index] = Spot;
				UE_LOG(LogRdt, Verbose, TEXT("RDT_JALUR|%.0f|%.0f|%.0f"), Spot.X, Spot.Y, Spot.Z);
			}
		}
	}
	const UHouseStateSubsystem* Lives = Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	if (Scenario.EndsWith(TEXT("sapa")))
	{
		// Saling ketuk: dua kali dari tiap sisi, dan rumahnya memakai bekas celaka.
		Damar = FRdtInput();
		Kirana = FRdtInput();
		const double Beat = FMath::Fmod(Total, 8.0);
		Damar.bInteract = Beat >= 4.0 && Beat - FApp::GetDeltaTime() < 4.0;
		Kirana.bInteract = Beat >= 7.0 && Beat - FApp::GetDeltaTime() < 7.0;
		if (Total > 3.0 && Total - FApp::GetDeltaTime() <= 3.0)
		{
			Game.NoteScar(15);
			Lives->Damar->Wet = 30.0;
		}
		if (Total > 7.0)
		{
			Shot(TEXT("sapa"));
		}
		if (Total > 34.0)
		{
			Finish(Game.GreetCount >= 6 && Lives->House->GetPatches() == 5, FString::Printf(TEXT("sapaan %d, tambalan %d"), Game.GreetCount, Lives->House->GetPatches()));
		}
		return;
	}
	if (Scenario.EndsWith(TEXT("berdua")))
	{
		// Keduanya celaka bersamaan: bagiannya harus dibuka lagi dari awal.
		if (Game.IsAgain())
		{
			if (Total > 4.0)
			{
				Finish(Game.GetBothDown() < 0.0 && Lives->Damar->GetOut() == EOut::None && Lives->Kirana->GetOut() == EOut::None && Game.GetRestAsked() <= 0, FString::Printf(TEXT("diulang dari awal di babak %d"), int32(Lives->Beat)));
			}
			return;
		}
		if (Total > 9.0 && Game.GetBothDown() < 0.0)
		{
			Lives->Damar->GoOut(EOut::River);
			Lives->Kirana->GoOut(EOut::Drown);
		}
		if (Game.GetBothDown() > 2.4)
		{
			Shot(TEXT("berdua"));
		}
		return;
	}
	if (Scenario.EndsWith(TEXT("pingsan")) && !Game.IsAgain())
	{
		// Damar pingsan dulu, lalu Kirana, lalu dua-duanya: yang terakhir harus mengulang bagiannya.
		const auto Hit = [&](double At, bool bDamar)
		{
			if (Total <= At || Total - FApp::GetDeltaTime() > At)
			{
				return;
			}
			// Lewat kejadian aslinya, supaya sebab dan reaksi badannya ikut teruji.
			UHouseStateSubsystem* Real = Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>();
			switch (Real->Beat)
			{
			case EStoryBeat::Balai: Real->Balai.Rehearse(bDamar ? EBalaiEvent::Topple : EBalaiEvent::Burnt); break;
			case EStoryBeat::Angkot: Real->Angkot.Rehearse(bDamar ? EAngkotEvent::Lurch : EAngkotEvent::Struck); break;
			case EStoryBeat::Lereng: Real->Lereng.Rehearse(bDamar ? ELerengEvent::Hit : ELerengEvent::Yank); break;
			case EStoryBeat::Balon: Real->Balloon.Events.Add(bDamar ? FBalloonSim::EEvent::FlockHits : FBalloonSim::EEvent::Boils); break;
			case EStoryBeat::Sumber: Real->Spring.Tell(bDamar ? ESpringEvent::Squeeze : ESpringEvent::Slam); break;
			case EStoryBeat::Gorong:
				if (bDamar)
				{
					// Benturan pertama cuma tanda bahaya.
					Real->Pipe.Rehearse(EPipeEvent::Clang);
					Real->Pipe.Rehearse(EPipeEvent::Clang);
					break;
				}
			default: Game.Harm(bDamar, Real->Beat == EStoryBeat::Tempuran ? EHurt::Soaked : EHurt::Thrown); break;
			}
		};
		Hit(16.0, true);
		Hit(30.0, false);
		Hit(44.0, true);
		Hit(45.2, true);
	}
	else if (Scenario.EndsWith(TEXT("pingsan")) && Total > 5.0)
	{
		Finish(Game.GetBothDown() < 0.0 && Lives->Damar->GetOut() == EOut::None && Lives->Kirana->GetOut() == EOut::None, FString::Printf(TEXT("pingsan berdua, diulang dari awal di babak %d"), int32(Lives->Beat)));
		return;
	}
	// Yang celaka memencet terus, seperti orang yang tidak sabar.
	if (const bool bPress = FMath::Fmod(Total, 0.2) < FApp::GetDeltaTime(); !PressesKeys())
	{
		if (Lives->Damar.IsValid() && Lives->Damar->GetOut() != EOut::None)
		{
			Damar.bJump = bPress;
		}
		if (Lives->Kirana.IsValid() && Lives->Kirana->GetOut() != EOut::None)
		{
			Kirana.bJump = bPress;
		}
	}
	if (PressesKeys() && Game.GetGameInstance()->GetNumLocalPlayers() == 2)
	{
		PressKeys();
	}
}

bool FRdtAutopilot::Prank(float DeltaTime)
{
	if (Pranks == 0 && PrankLeft <= 0.0 && PrankWait == 4.0)
	{
		++Attempts;
		int32 Seed = int32(FPlatformTime::Cycles() % 100000);
		FParse::Value(FCommandLine::Get(), TEXT("RdtBenih="), Seed);
		FMath::RandInit(Seed);
		UE_LOG(LogRdt, Display, TEXT("RDT_ISENG|%s|benih %d"), *Scenario, Seed);
	}
	if (PrankLeft <= 0.0)
	{
		PrankWait -= DeltaTime;
		if (PrankWait > 0.0)
		{
			return false;
		}
		// Langkah yang butuh setengah menit tanpa gangguan, misalnya menyeberang dengan ayunan, tetap harus punya kesempatan.
		PrankWait = FMath::FRandRange(5.0, 15.0) * (StepTime > 60.0 ? 3.0 : 1.0);
		PrankLeft = FMath::FRandRange(1.5, 7.0);
		PrankKind = FMath::RandRange(0, 5);
		FiddleWait = 0.0;
		++Pranks;
		UE_LOG(LogRdt, Verbose, TEXT("RDT_ISENG|%s|ulah %d di detik %.1f"), *Scenario, PrankKind, Total);
	}
	PrankLeft -= DeltaTime;
	Total += DeltaTime;
	FrameTimes.Add(FApp::GetDeltaTime());
	Scribble(DeltaTime);
	switch (PrankKind)
	{
	case 1:
		// Melompat terus di tempat.
		Damar.Move = Kirana.Move = FVector2D::ZeroVector;
		Damar.bJump = Kirana.bJump = FMath::FRand() < 9.0f * DeltaTime;
		break;
	case 2:
		// Menekan tombol pakai berkali-kali, ke mana pun mereka sedang menghadap.
		Damar.bInteract = Kirana.bInteract = FMath::FRand() < 7.0f * DeltaTime;
		Damar.Move *= 0.3;
		Kirana.Move *= 0.3;
		break;
	case 3:
		Damar = FRdtInput();
		break;
	case 4:
		Kirana = FRdtInput();
		break;
	default:
		break;
	}
	return true;
}

void FRdtAutopilot::Fiddle(float DeltaTime)
{
	// Seperti dua anak kecil yang menekan apa saja. Setelah itu bagiannya tetap harus bisa diselesaikan.
	FiddleTime += DeltaTime;
	Scribble(DeltaTime);
	if (FiddleTime >= FiddleLong)
	{
		const UHouseStateSubsystem* House = Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>();
		UE_LOG(LogRdt, Display, TEXT("RDT_ACAK|%s|bagian %d, Damar %s, kaki Kirana %s, jatuh %d"), *Scenario, int32(House->Beat), *House->Damar->GetActorLocation().ToCompactString(), *House->GetKiranaFeet().ToCompactString(), Game.GetFallCount());
	}
}

void FRdtAutopilot::Scribble(float DeltaTime)
{
	FiddleWait -= DeltaTime;
	if (FiddleWait < 0.0)
	{
		FiddleWait = FMath::FRandRange(0.15, 1.6);
		auto Stick = []
		{
			const double Turn = FMath::FRandRange(0.0, 2.0 * UE_DOUBLE_PI);
			return FMath::FRand() < 0.2f ? FVector2D::ZeroVector : FVector2D(FMath::Cos(Turn), FMath::Sin(Turn));
		};
		for (FRdtInput* Input : {&FiddleDamar, &FiddleKirana})
		{
			Input->Move = Stick();
			Input->Tilt = FMath::FRand() < 0.5f ? Stick() : FVector2D::ZeroVector;
			Input->Look = FVector2D(FMath::FRand() < 0.3f ? FMath::FRandRange(-2.0, 2.0) : 0.0, 0.0);
			Input->bHold = FMath::FRand() < 0.4f;
			Input->bGrip = FMath::FRand() < 0.2f;
			Input->bPeek = FMath::FRand() < 0.1f;
		}
	}
	Damar = FiddleDamar;
	Kirana = FiddleKirana;
	for (FRdtInput* Input : {&Damar, &Kirana})
	{
		Input->bJump = FMath::FRand() < 2.0f * DeltaTime;
		Input->bInteract = FMath::FRand() < 1.5f * DeltaTime;
		Input->bSkip = FMath::FRand() < 0.7f * DeltaTime;
	}

	const UHouseStateSubsystem* House = Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	for (const ARdtCharacter* Person : {static_cast<const ARdtCharacter*>(House->Damar.Get()), static_cast<const ARdtCharacter*>(House->Kirana.Get())})
	{
		const FVector Spot = Person ? Person->GetActorLocation() : FVector::ZeroVector;
		const bool bBad = Spot.ContainsNaN() || Spot.GetAbsMax() > 600000.0 || (Person == House->Damar.Get() && Spot.Z < -900.0 && FMath::Abs(Spot.X - UHouseStateSubsystem::InteriorOrigin.X) > 9000.0);
		if (bBad && Escaped.IsEmpty())
		{
			Escaped = FString::Printf(TEXT("%s keluar dari dunia di %s"), Person == House->Damar.Get() ? TEXT("Damar") : TEXT("Kirana"), *Spot.ToCompactString());
			UE_LOG(LogRdt, Display, TEXT("RDT_JATUH|%s|%s"), *Scenario, *Escaped);
		}
	}
}

bool FRdtAutopilot::Tap(const FKey& Key, double Wait)
{
	Press(0, Key, StepTime < 0.12 ? 1.0f : 0.0f);
	if (StepTime < Wait)
	{
		return false;
	}
	Next();
	return true;
}

void FRdtAutopilot::BrowseKeys()
{
	if (bEnding)
	{
		return;
	}
	FRdtMenu& Menu = Game.GetMenu();
	using RdtBind::Get;
	struct FStep
	{
		/** Tombol yang ditekan. Kosong berarti hanya memeriksa. */
		FKey Key;
		TFunction<bool()> Right;
		const TCHAR* What;
		const TCHAR* Picture = nullptr;
	};
	const TArray<FStep> Steps = {
		{EKeys::Invalid, [&Menu] { Menu.Open(EMenu::Keys); return Menu.GetTabs().Num() == 2 && Menu.GetTab() == 0; }, TEXT("halaman tombol tidak terbuka"), TEXT("1_damar")},
		{EKeys::Down, [&Menu] { return Menu.GetChoice() == 1; }, TEXT("baris Jalan tidak tersorot")},
		{EKeys::Down, [&Menu] { return Menu.GetChoice() == 2; }, TEXT("baris Lompat tidak tersorot")},
		{EKeys::Enter, [&Menu] { return Menu.IsListening(); }, TEXT("tidak menunggu tombol"), TEXT("2_menunggu")},
		{EKeys::H, [&Menu] { return Menu.IsListening() && !Menu.GetNews().IsEmpty() && Get(EAct::HisJump) == EKeys::Enter; }, TEXT("H tidak ditolak"), TEXT("3_ditolak")},
		{EKeys::Escape, [&Menu] { return !Menu.IsListening() && Menu.GetPage() == EMenu::Keys && Get(EAct::HisJump) == EKeys::Enter; }, TEXT("Esc tidak membatalkan")},
		{EKeys::Enter, [&Menu] { return Menu.IsListening(); }, TEXT("tidak menunggu lagi")},
		{EKeys::SpaceBar, [&Menu] { return !Menu.IsListening() && Get(EAct::HisJump) == EKeys::SpaceBar && Get(EAct::HerJump) == EKeys::Enter; }, TEXT("spasi tidak bertukar dengan Kirana"), TEXT("4_tertukar")},
		{EKeys::Up, [&Menu] { return Menu.GetChoice() == 1; }, TEXT("tidak naik ke Jalan")},
		{EKeys::Enter, [&Menu] { return Menu.IsListening() && Menu.GetWanted() == EAct::HisUp; }, TEXT("Jalan tidak menunggu maju")},
		{EKeys::W, [&Menu] { return Menu.GetWanted() == EAct::HisLeft; }, TEXT("tidak lanjut ke kiri"), TEXT("5_urutan")},
		{EKeys::A, [&Menu] { return Menu.GetWanted() == EAct::HisDown; }, TEXT("tidak lanjut ke mundur")},
		{EKeys::S, [&Menu] { return Menu.GetWanted() == EAct::HisRight; }, TEXT("tidak lanjut ke kanan")},
		{EKeys::D, [&Menu] { return !Menu.IsListening() && Get(EAct::HisRight) == EKeys::D && Get(EAct::HerUp) == EKeys::Up && Get(EAct::HerRight) == EKeys::Right; }, TEXT("jalan Damar dan Kirana tidak bertukar"), TEXT("6_wasd")},
		{EKeys::Tab, [&Menu] { return Menu.GetTab() == 1; }, TEXT("tidak pindah ke Kirana"), TEXT("7_kirana")},
		{EKeys::Right, [&Menu] { return Menu.ShowsPadKeys(); }, TEXT("tidak pindah ke stik"), TEXT("8_stik")},
		{EKeys::Down, [&Menu] { return Menu.GetChoice() == 1; }, TEXT("baris stik tidak tersorot")},
		{EKeys::Enter, [&Menu] { return Menu.IsListening(); }, TEXT("stik tidak ditunggu")},
		{EKeys::Gamepad_RightShoulder, [&Menu] { return !Menu.IsListening() && Get(EAct::HerPadJump) == EKeys::Gamepad_RightShoulder && Get(EAct::HisPadJump) == EKeys::Gamepad_FaceButton_Bottom; }, TEXT("tombol stik tidak terpasang"), TEXT("9_stik")},
		{EKeys::Invalid, [this, &Menu]
			{
				// Simpanannya harus memulihkan susunan yang sama.
				const URdtProgress* Again = URdtProgress::Load(Game.GetProgress()->Slot);
				RdtBind::Load(TMap<FString, FString>());
				const bool bPlain = Get(EAct::HisJump) == EKeys::Enter;
				RdtBind::Load(Again->Keys);
				return bPlain && Get(EAct::HisJump) == EKeys::SpaceBar && Get(EAct::HisUp) == EKeys::W && Get(EAct::HerPadJump) == EKeys::Gamepad_RightShoulder;
			}, TEXT("susunan tombol tidak tersimpan")},
		{EKeys::Up, [&Menu] { return Menu.GetChoice() == 0; }, TEXT("tidak kembali ke Alat")},
		{EKeys::Up, [&Menu] { return Menu.GetItems()[Menu.GetChoice()].Text == TEXT("Kembali"); }, TEXT("tidak memutar ke Kembali")},
		{EKeys::Up, [&Menu] { return Menu.GetItems()[Menu.GetChoice()].Text == TEXT("Pakai tombol bawaan"); }, TEXT("Balikkan tidak tersorot")},
		{EKeys::Enter, [] { return Get(EAct::HerPadJump) == EKeys::Gamepad_FaceButton_Bottom && Get(EAct::HisJump) == EKeys::SpaceBar; }, TEXT("Balikkan menyentuh tombol yang lain"), TEXT("10_semula")}};
	if (Step >= Steps.Num())
	{
		Finish(true, TEXT("ganti tombol, tukar, tolak, batal, simpan, dan balikkan bekerja"));
		return;
	}
	const FStep& Here = Steps[Step];
	if (Step == 0 && StepTime < 5.0)
	{
		// Menu awal baru menerima tombol setelah judulnya muncul.
		return;
	}
	if (Here.Key.IsValid())
	{
		// Halaman yang baru terbuka mengabaikan tombol sekejap.
		Press(0, Here.Key, StepTime > 0.15 && StepTime < 0.27 ? 1.0f : 0.0f);
	}
	if (StepTime < 0.45)
	{
		return;
	}
	if (Here.Picture && StepTime < (Step == 0 ? 5.3 : 0.7))
	{
		Shot(Here.Picture);
		return;
	}
	if (!Here.Right())
	{
		Finish(false, FString::Printf(TEXT("langkah %d: %s"), Step, Here.What));
		return;
	}
	Next();
}

void FRdtAutopilot::BrowseMenu()
{
	if (bEnding)
	{
		return;
	}
	FRdtMenu& Menu = Game.GetMenu();
	auto Expect = [this](bool bRight, const TCHAR* What)
	{
		if (!bRight)
		{
			Finish(false, FString::Printf(TEXT("langkah %d: %s"), Step, What));
		}
		return bRight;
	};
	if (RestartCount > 0)
	{
		// Level dimuat ulang oleh pilihan Ulang di menu jeda.
		if (StepTime > 1.5)
		{
			Shot(TEXT("8_lanjut"));
		}
		if (StepTime > 2.0)
		{
			Finish(!Game.IsAlbumOpen() && Game.GetStory() && !Game.GetWorld()->IsPaused(), FString::Printf(TEXT("menu, pengaturan, jeda, dan ulang (album %d, cerita %d, jeda %d)"), Game.IsAlbumOpen(), Game.GetStory() != nullptr, Game.GetWorld()->IsPaused()));
		}
		return;
	}
	switch (Step)
	{
	case 0:
		if (StepTime > 5.0)
		{
			Shot(TEXT("1_judul"));
		}
		if (StepTime > 5.5 && Expect(Menu.IsOpen() && Menu.GetPage() == EMenu::Title && Menu.GetChoice() == 1, TEXT("sorotan awal bukan Main Baru")))
		{
			Next();
		}
		break;
	case 1:
	case 2:
		Tap(EKeys::Down);
		break;
	case 3:
		// Pengaturan tepat di bawah Main Baru.
		if (Menu.GetPage() == EMenu::Title && Menu.GetChoice() == 3)
		{
			Menu.Move(-1);
		}
		Tap(EKeys::Enter);
		break;
	case 4:
		if (Expect(Menu.GetPage() == EMenu::Settings, TEXT("pengaturan tidak terbuka")))
		{
			Shot(TEXT("2_menembus"));
			Tap(EKeys::Left);
		}
		break;
	case 5:
		if (Expect(Menu.GetPage() == EMenu::Settings && Game.GetProgress()->Volume == 7, TEXT("penggeser suara tidak bergerak")) && StepTime > 0.4)
		{
			// Semua lembar pengaturan dibuka bergantian, lalu kembali ke lembar pertama.
			const int32 Tab = FMath::Min(4, FMath::FloorToInt32(StepTime / 0.7));
			Menu.Turn((Tab == 4 ? 2 : Tab) - Menu.GetTab());
			if (FMath::Fmod(StepTime, 0.7) > 0.5 && Tab < 4)
			{
				Shot(FString::Printf(TEXT("2_pengaturan%d"), Tab));
			}
			if (Tab == 4)
			{
				Next();
			}
		}
		break;
	case 6:
		// Baris pertama lembar Tombol membuka halaman ganti tombol.
		Tap(EKeys::Enter, 1.0);
		if (StepTime > 0.7)
		{
			Shot(TEXT("3_tombol"));
		}
		break;
	case 7:
		if (StepTime > 1.5 * FApp::GetDeltaTime() || Expect(Menu.GetPage() == EMenu::Keys, TEXT("ganti tombol tidak terbuka")))
		{
			Tap(EKeys::Escape);
		}
		break;
	case 8:
		if (StepTime > 1.5 * FApp::GetDeltaTime() || Expect(Menu.GetPage() == EMenu::Settings && Menu.GetTab() == 2, TEXT("tidak kembali ke lembar Tombol")))
		{
			Tap(EKeys::Escape);
		}
		break;
	case 10:
		Tap(EKeys::Down);
		break;
	case 9:
	case 11:
		Tap(EKeys::Up);
		break;
	case 12:
		if (Expect(Menu.GetPage() == EMenu::Title && Menu.GetChoice() == 1, TEXT("tidak kembali ke Main Baru")))
		{
			Next();
		}
		break;
	case 13:
		Tap(EKeys::Enter, 1.2);
		break;
	case 14:
		// Main Baru: adegan pembuka dilewati, lalu dijeda.
		if (Menu.IsOpen() && Menu.GetPage() == EMenu::Ready)
		{
			// Kartu siapa pegang apa: ditukar sekali, ditukar balik, lalu mulai.
			if (StepTime > 0.6)
			{
				Shot(TEXT("3b_siap"));
			}
			Press(0, EKeys::Enter, StepTime > 1.4 && StepTime < 1.5 ? 1.0f : 0.0f);
			Expect(StepTime < 3.5, TEXT("tombol Mulai tidak jalan"));
			return;
		}
		if (!bReadySeen)
		{
			bReadySeen = true;
			// Dilepas lagi, supaya tekanan berikutnya di menu jeda terbaca sebagai tekanan baru.
			Press(0, EKeys::Enter, 0.0f);
			StepTime = 0.0;
			return;
		}
		if (Expect(!Game.IsAlbumOpen() && Game.GetStory() != nullptr, TEXT("main baru tidak mulai")))
		{
			Tap(EKeys::Escape, 0.9);
			if (StepTime > 0.6)
			{
				Shot(TEXT("4_jeda"));
			}
		}
		break;
	case 15:
		if (StepTime < 1.6 && Menu.IsOpen())
		{
			// Pengaturan dan ganti tombol dari dalam jeda: separuh layar, tiap pemain di layarnya sendiri.
			const bool bLate = StepTime > 0.8;
			if (Menu.GetPage() == EMenu::Pause || (bLate && Menu.GetPage() == EMenu::Settings))
			{
				Menu.Open(bLate ? EMenu::Keys : EMenu::Settings);
			}
			if (FMath::Fmod(StepTime, 0.8) > 0.6)
			{
				Shot(bLate ? TEXT("6_jeda_tombol") : TEXT("5_jeda_atur"));
			}
			return;
		}
		if (Menu.IsOpen() && Menu.GetPage() != EMenu::Pause)
		{
			Menu.Back();
			return;
		}
		if (StepTime < 2.0)
		{
			return;
		}
		// Diperiksa sekali saja: tekanan di langkah ini sendiri yang mengubahnya.
		if (Expect(Game.GetWorld()->IsPaused() && Menu.IsOpen(), TEXT("tidak terjeda")))
		{
			Next();
		}
		break;
	case 16:
		Tap(EKeys::Escape);
		break;
	case 17:
		if (StepTime > 1.5 * FApp::GetDeltaTime() || Expect(!Game.GetWorld()->IsPaused(), TEXT("tidak lanjut lagi")))
		{
			Tap(EKeys::Escape);
		}
		break;
	case 18:
	case 19:
		Tap(EKeys::Down);
		break;
	default:
		// Pemain otomatis berikutnya, di level yang dimuat ulang, memeriksa hasilnya.
		if (!Expect(Menu.IsOpen() && Menu.GetChoice() == 2, TEXT("sorotan jeda bukan Ulang")))
		{
			return;
		}
		Press(0, EKeys::Enter, 1.0f);
		RestartCount = 1;
		break;
	}
}

void FRdtAutopilot::BrowseAlbum()
{
	const int32 Pages = FRdtChapter::All().Num();
	if (bEnding)
	{
		return;
	}
	if (Step < Pages)
	{
		if (StepTime > 1.9)
		{
			Shot(FString::Printf(TEXT("bab%d"), Step));
		}
		if (StepTime < 2.3)
		{
			return;
		}
		// Kemajuannya masih kosong, jadi hanya pembuka yang boleh terbuka.
		if (Game.GetPage() != Step || Game.GetProgress()->CanPlay(Step) != (Step == 0) || (Step > 0 && Game.PlayPage()))
		{
			Finish(false, FString::Printf(TEXT("halaman %d salah"), Step));
			return;
		}
		Game.TurnPage(1);
		Next();
	}
	else if (Step == Pages)
	{
		Game.TurnPage(-Pages);
		const bool bPlayed = Game.GetPage() == 0 && Game.PlayPage();
		if (!bPlayed || Game.IsAlbumOpen() || !Game.GetStory())
		{
			Finish(false, TEXT("pembuka tidak mau mulai"));
			return;
		}
		Next();
	}
	else if (StepTime > 2.5)
	{
		Shot(TEXT("mulai"));
		if (StepTime > 2.9)
		{
			const bool bTalking = Game.GetStory()->GetLine() != nullptr;
			Finish(bTalking, FString::Printf(TEXT("%d halaman, pembuka %s"), Pages, bTalking ? TEXT("mulai") : TEXT("diam")));
		}
	}
}

void FRdtAutopilot::NoteFall(const AKiranaCharacter& Person, const FVector& Local, double CabinetX)
{
	if (Local.Z > 60.0)
	{
		LastStand = Local;
		if (Trail.IsEmpty() || FVector::Dist(Trail.Last(), Local) > 25.0)
		{
			Trail.Add(Local);
		}
	}
	if (SeenFalls == Game.GetFallCount())
	{
		return;
	}
	SeenFalls = Game.GetFallCount();
	const AHouseProp* Nearest = nullptr;
	for (const AHouseProp* Prop : TActorRange<AHouseProp>(Game.GetWorld()))
	{
		const FVector Stand = UHouseStateSubsystem::InteriorOrigin + LastStand;
		if (!Nearest || FVector::DistSquared(Prop->GetActorLocation(), Stand) < FVector::DistSquared(Nearest->GetActorLocation(), Stand))
		{
			Nearest = Prop;
		}
	}
	UE_LOG(LogRdt, Display, TEXT("RDT_JATUH|%s|langkah %d|pijakan %s|bufet %.0f|terdekat %s di %s"), *Scenario, Step, *LastStand.ToCompactString(), CabinetX,
		Nearest ? *Nearest->Mesh->GetStaticMesh()->GetName() : TEXT("-"), Nearest ? *(Nearest->GetActorLocation() - UHouseStateSubsystem::InteriorOrigin).ToCompactString() : TEXT("-"));
	FString Steps;
	for (int32 Index = FMath::Max(0, Trail.Num() - 12); Index < Trail.Num(); ++Index)
	{
		Steps += FString::Printf(TEXT(" (%.0f,%.0f,%.0f)"), Trail[Index].X, Trail[Index].Y, Trail[Index].Z);
	}
	UE_LOG(LogRdt, Display, TEXT("RDT_JATUH|jejak%s"), *Steps);
	// Pemain sungguhan akan berjalan memutar ke bufet lagi setelah jatuh, jadi bot juga.
	if (Step == SolveStep + 3)
	{
		Step = SolveStep + 2;
		StepTime = 0.0;
		Leg = 0;
	}
}

void FRdtAutopilot::Play(float DeltaTime)
{
	const UHouseStateSubsystem* House = Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	const AKiranaCharacter* Person = House->Kirana.Get();
	const ASlidingCabinet* Cabinet = House->Cabinet.Get();
	if (bEnding || !Person || !Cabinet)
	{
		return;
	}

	Total += DeltaTime;
	StepTime += DeltaTime;
	if (Total > 0.5)
	{
		FrameTimes.Add(FApp::GetDeltaTime());
	}

	if (Scenario == TEXT("ulang") && RestartCount > 0 && Total > 6.0)
	{
		Finish(House->Beat == EStoryBeat::Titipan && Game.GetGameInstance()->GetNumLocalPlayers() == 2, TEXT("bagian yang sama dibuka lagi dari awal"));
		return;
	}
	const FVector Local = Person->GetActorLocation() - UHouseStateSubsystem::InteriorOrigin;
	if (House->bTiny)
	{
		// Mengecil juga merendahkan titik tengahnya, dan itu bukan jatuh.
		FallStart = -1.0;
	}
	if (House->bOutside)
	{
		SeenFalls = Game.GetFallCount();
	}
	else if (!House->bTiny && !Game.GetPhoto())
	{
		Observe(*Person, Local);
		NoteFall(*Person, Local, Cabinet->GetSim().X);
	}
	else if (SeenFalls != Game.GetFallCount())
	{
		SeenFalls = Game.GetFallCount();
		UE_LOG(LogRdt, Display, TEXT("RDT_JATUH|%s|ruang raksasa, kancing ke-%d, jalur %d, kaki %s"), *Scenario, Hunt, Leg, *House->GetKiranaFeet().ToCompactString());
	}

	if (PlaysNight() && PathBeat != int32(House->Beat))
	{
		PathBeat = int32(House->Beat);
		Leg = BrotherLeg = 0;
	}
	if (Scenario.EndsWith(TEXT("_ambang")) && Gaze(DeltaTime))
	{
		return;
	}
	const UHouseStateSubsystem* Climbs = Game.GetWorld()->GetSubsystem<UHouseStateSubsystem>();
	if (Climbs->Soup.bHatch && !Climbs->bCellar && !Climbs->bAttic && FVector::Dist2D(Climbs->GetKiranaFeet(), RdtCellar::Hatch) < 190.0)
	{
		Shot(TEXT("ambang_gudang"));
	}
	if (Climbs->Damar.IsValid() && Climbs->Spring.bOpen && Climbs->Spring.OpenTime > 2.2 && !Climbs->Spring.bInside && FVector::Dist2D(Climbs->Damar->GetActorLocation(), RdtSpring::Door) < 260.0)
	{
		Shot(TEXT("ambang_gua"));
	}
	SpotFloating(DeltaTime);
	LadderTime = Climbs->Kirana.IsValid() && Climbs->Kirana->IsOnLadder() ? LadderTime + DeltaTime : 0.0;
	for (int32 Tick = 0; Tick < 5; ++Tick)
	{
		// Beberapa foto dari satu panjatan, supaya kakinya terlihat berpindah.
		if (LadderTime > 0.6 + 0.35 * Tick)
		{
			Shot(FString::Printf(TEXT("panjat%s_%d_babak%d"), Climbs->bStairs ? TEXT("_ruang") : TEXT(""), Tick, int32(Climbs->Beat)));
		}
	}
	if (Total > (Scenario.StartsWith(TEXT("malam")) || Scenario.StartsWith(TEXT("tangga")) || Scenario.StartsWith(TEXT("talang")) || Scenario.StartsWith(TEXT("tempuran")) || Scenario.StartsWith(TEXT("bak")) || (Scenario.StartsWith(TEXT("balai")) || Scenario.StartsWith(TEXT("gorong"))) || Scenario.StartsWith(TEXT("angkot")) || Scenario.StartsWith(TEXT("lereng")) || Scenario.StartsWith(TEXT("sumber")) || Scenario.StartsWith(TEXT("titipan")) || Scenario.StartsWith(TEXT("kincir")) || Scenario.StartsWith(TEXT("sup")) || (Scenario.StartsWith(TEXT("balon")) && !PlaysWholeChapter()) ? (Scenario.StartsWith(TEXT("tempuran")) || Scenario.StartsWith(TEXT("bak")) || (Scenario.StartsWith(TEXT("balai")) || Scenario.StartsWith(TEXT("gorong"))) || Scenario.StartsWith(TEXT("angkot")) || Scenario.StartsWith(TEXT("lereng")) ? 420.0 : 240.0) : Scenario.StartsWith(TEXT("utuh")) ? 2700.0 : TimeLimit) * (PlaysPranks() ? 2.5 : 1.0))
	{
		Finish(false, FString::Printf(TEXT("kehabisan waktu di langkah %d, kancing ke-%d, jalur %d/%d, kaki %s, Damar %s, bufet %.0f"), Step, Hunt, Leg, BrotherLeg, *House->GetKiranaFeet().ToCompactString(), *House->Damar->GetActorLocation().ToCompactString(), Cabinet->GetSim().X));
	}
	else if (House->bNight && SolveNight(*Person))
	{
		return;
	}
	else if (House->bTrail && Scenario.StartsWith(TEXT("bak")))
	{
		Finish(true, FString::Printf(TEXT("sampai jalan kampung dalam %.0f detik, tenggelam %d, timba %d, mentok %d, tercebur %d"), Total, House->Bak.Sinks, House->Bak.Scoops, House->Bak.Bumps, Game.GetRiverCount()));
	}
	else if (House->bTrail)
	{
		SolveTrail();
	}
	else if (House->Beat == EStoryBeat::Talang || (House->Beat == EStoryBeat::Tempuran && Scenario.StartsWith(TEXT("talang"))))
	{
		SolveGutter(*Person);
	}
	else if (House->Beat == EStoryBeat::Gorong && Scenario.StartsWith(TEXT("sumber")))
	{
		// Versi malam keluarnya lewat gorong-gorong, bukan dari mulut sumur.
		Finish(true, FString::Printf(TEXT("sampai gorong-gorong dalam %.0f detik, tercebur %d, jatuh %d"), Total, Game.GetRiverCount(), Game.GetFallCount()));
	}
	else if (House->Beat == EStoryBeat::Gorong)
	{
		SolvePipe(*Person);
	}
	else if (House->Beat == EStoryBeat::Balai && Scenario.StartsWith(TEXT("gorong")))
	{
		Finish(true, FString::Printf(TEXT("keluar gorong-gorong dalam %.0f detik, guling %d, kebanjiran %d, meleset %d"), Total, House->Pipe.Rolls, House->Pipe.Floods, House->Pipe.Gushes));
	}
	else if (House->Beat == EStoryBeat::Balai)
	{
		SolveHall(*Person);
	}
	else if (House->Beat == EStoryBeat::Angkot && Scenario.StartsWith(TEXT("balai")))
	{
		Finish(true, FString::Printf(TEXT("semua anak keluar dalam %.0f detik, takut %d, jongkok %d, lengan habis %d"), Total, House->Balai.Scares, House->Balai.Ducks, House->Balai.Drops));
	}
	else if (House->Beat == EStoryBeat::Angkot)
	{
		SolveRide(*Person);
	}
	else if (House->Beat == EStoryBeat::Lereng && !Scenario.StartsWith(TEXT("angkot")))
	{
		SolveSlope(*Person);
	}
	else if (House->Beat == EStoryBeat::Sup && Scenario.StartsWith(TEXT("lereng")))
	{
		const FLerengSim& Slope = House->Lereng;
		Finish(true, FString::Printf(TEXT("sampai seberang dalam %.0f detik, jatuh %d, bergantung %d, lempar %d, meleset %d, kena batu %d"), Total, Slope.Falls, Slope.Hangs, Slope.Throws, Slope.Misses, Slope.Hits));
	}
	else if (House->Beat == EStoryBeat::Lereng && Scenario.StartsWith(TEXT("angkot")))
	{
		Finish(true, FString::Printf(TEXT("sampai longsoran dalam %.0f detik, jatuh %d, ganjal meleset %d, menghindar %d"), Total, House->Angkot.Falls, House->Angkot.Misses, House->Angkot.Dodges));
	}
	else if (House->Beat == EStoryBeat::Bak && !Scenario.StartsWith(TEXT("tempuran")))
	{
		SolveBak(*Person);
	}
	else if (House->Beat == EStoryBeat::Tempuran || (House->Beat == EStoryBeat::Bak && Scenario.StartsWith(TEXT("tempuran"))))
	{
		SolveConfluence(*Person);
	}
	else if (Step < SolveStep)
	{
		Prepare(*Cabinet, *Person, Local);
	}
	else if (Scenario.StartsWith(TEXT("kincir")) && House->Beat > EStoryBeat::Kincir)
	{
		Shot(TEXT("m_terpasang"));
		Finish(true, FString::Printf(TEXT("kincir terpasang dalam %.0f detik, sungai %d, jatuh %d"), Total, Game.GetRiverCount(), Game.GetFallCount()));
	}
	else if (Scenario.StartsWith(TEXT("tangga")) && House->Beat > EStoryBeat::Tangga)
	{
		Finish(bWasBehindPlank || Scenario != TEXT("tangga_belakang"), FString::Printf(TEXT("sampai loteng dalam %.0f detik, lempar %d, kasur %d, jatuh %d, belakang papan %d"), Total, House->Stairs.Lifts, House->Stairs.Megas, Game.GetFallCount(), bWasBehindPlank));
	}
	else if (RoamsAfterWell() && (RoamTime >= 0.0 || House->Spring.bDone))
	{
		Roam(DeltaTime);
	}
	else if (Scenario.StartsWith(TEXT("sumber")) && House->Beat > EStoryBeat::Sumber)
	{
		Shot(TEXT("g_keluar"));
		// Harus mendarat di halaman, di dekat sumurnya.
		const FVector Landed = House->Damar->GetActorLocation();
		UE_LOG(LogRdt, Display, TEXT("RDT_JATUH|%s|mendarat di %s"), *Scenario, *Landed.ToCompactString());
		Finish(FVector::Dist(Landed, RdtSpring::LidStep) < (House->bNight ? 600.0 : 260.0), FString::Printf(TEXT("keluar dari sumur dalam %.0f detik, tercebur %d, jatuh %d"), Total, Game.GetRiverCount(), Game.GetFallCount()));
	}
	else if (Scenario.StartsWith(TEXT("titipan")) && (House->Beat > EStoryBeat::Titipan || (House->Beat == EStoryBeat::Sumber && House->Titip.bDone)))
	{
		const ARdtTitip* Titip = ARdtTitip::Find(Game.GetWorld());
		Shot(TEXT("t9_pamit"));
		Finish(true, FString::Printf(TEXT("kampung melepas mereka dalam %.0f detik, meleset %d, ditarik %d, kecebur lumpur %d, jatuh %d"), Total, House->Titip.Misses, Titip ? Titip->Boosts : 0, Titip ? Titip->MudCount : 0, Game.GetFallCount()));
	}
	else if (House->Beat == EStoryBeat::Tangga && House->Damar.IsValid())
	{
		bMending = true;
		SolveStairs(*Person);
	}
	else if (House->Beat == EStoryBeat::Kincir && House->Damar.IsValid())
	{
		bMending = true;
		SolveMend(*Person);
	}
	else if (House->Beat == EStoryBeat::Sumber && House->Damar.IsValid())
	{
		if (!bCaving)
		{
			// Babak sebelumnya juga memakai kedua penghitung ini, jadi jalurnya selalu dimulai dari awal.
			bCaving = true;
			Leg = BrotherLeg = 0;
		}
		bMending = true;
		SolveSpring(*Person);
	}
	else if (House->Beat == EStoryBeat::Titipan && House->Damar.IsValid() && (PlaysWholeChapter() || Scenario.StartsWith(TEXT("titipan"))))
	{
		bMending = true;
		SolveTitip(*Person);
	}
	else
	{
		if (bMending)
		{
			// Kembali ke ruang bawah: lanjut ke keran dengan jalur yang bersih.
			bMending = false;
			Leg = BrotherLeg = 0;
			Step = SolveStep + (House->Beat >= EStoryBeat::Sup ? 11 : 5);
			StepTime = 0.0;
		}
		if (FMath::Fmod(Total, 2.0) < DeltaTime)
		{
			UE_LOG(LogRdt, Verbose, TEXT("RDT_LACAK|%.0f langkah %d jalur %d/%d kaki %s Damar %s hadap %.0f air %.0f kincir %.2f tumpah %s"), Total, Step, Leg, BrotherLeg, *Local.ToCompactString(), *House->Damar->GetActorLocation().ToCompactString(), House->Damar->GetActorRotation().Yaw, House->Water.Level, House->Water.Wheel, *House->House->GetPourPoint().ToCompactString());
		}
		Solve(*Cabinet, *Person, Local);
	}
}
