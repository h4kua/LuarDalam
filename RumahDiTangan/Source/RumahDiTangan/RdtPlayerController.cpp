#include "RdtPlayerController.h"
#include "Algo/AnyOf.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "RdtBind.h"
#include "HouseStateSubsystem.h"
#include "RdtCharacters.h"
#include "RdtGameMode.h"
#include "RdtPad.h"
#include "RdtTeman.h"

float ARdtPlayerController::LookScale = 1.0f;
float ARdtPlayerController::LookRise = 1.0f;

namespace
{
	constexpr float StickLookSpeed = 150.0f;
	constexpr float KeyLookSpeed = 110.0f;
	constexpr float MouseLookScale = 2.0f;

	/** Keyboard dan mouse untuk satu tokoh. Lewat Parsec tiap orang punya alatnya sendiri, selain itu dipakai berdua. */
	struct FDesk
	{
		const APlayerController& Keyboard;
		bool bDamar;
		bool IsInputKeyDown(const FKey& Key) const { return RdtTeman::IsSplit() ? RdtTeman::IsDown(bDamar, Key) : Keyboard.IsInputKeyDown(Key); }
		bool WasInputKeyJustPressed(const FKey& Key) const { return RdtTeman::IsSplit() ? RdtTeman::WasPressed(bDamar, Key) : Keyboard.WasInputKeyJustPressed(Key); }
		void GetInputMouseDelta(float& X, float& Y) const
		{
			if (RdtTeman::IsSplit())
			{
				const FVector2D Step = RdtTeman::GetMouse(bDamar);
				X = float(Step.X);
				Y = float(Step.Y);
				return;
			}
			Keyboard.GetInputMouseDelta(X, Y);
		}
	};

	FVector2D ReadKeys(const FDesk& Keyboard, const FKey& Left, const FKey& Right, const FKey& Down, const FKey& Up)
	{
		return FVector2D(
			(Keyboard.IsInputKeyDown(Right) ? 1.0 : 0.0) - (Keyboard.IsInputKeyDown(Left) ? 1.0 : 0.0),
			(Keyboard.IsInputKeyDown(Up) ? 1.0 : 0.0) - (Keyboard.IsInputKeyDown(Down) ? 1.0 : 0.0));
	}
}

void ARdtCameraManager::ApplyCameraModifiers(float DeltaTime, FMinimalViewInfo& InOutPOV)
{
	Super::ApplyCameraModifiers(DeltaTime, InOutPOV);
	FVector2D Size(0.0, 0.0);
	if (const UGameViewportClient* Viewport = GetWorld()->GetGameViewport())
	{
		Viewport->GetViewportSize(Size);
	}
	if (Size.X > 1.0 && Size.Y > 1.0)
	{
		const double Narrow = FMath::Clamp(16.0 / 9.0 * Size.Y / Size.X, 1.0, 1.6);
		InOutPOV.FOV = float(FMath::RadiansToDegrees(2.0 * FMath::Atan(FMath::Tan(FMath::DegreesToRadians(InOutPOV.FOV * 0.5)) * Narrow)));
	}
}

ARdtPlayerController::ARdtPlayerController()
{
	PlayerCameraManagerClass = ARdtCameraManager::StaticClass();
}

void ARdtPlayerController::BeginPlay()
{
	Super::BeginPlay();
	SetInputMode(FInputModeGameOnly());
	// Menu jeda tetap membaca tombol.
	bShouldPerformFullTickWhenPaused = true;
}

void ARdtPlayerController::ShowMouse(bool bShow)
{
	if (bShowMouseCursor == bShow)
	{
		return;
	}
	bShowMouseCursor = bShow;
	if (bShow)
	{
		FInputModeGameAndUI Mode;
		Mode.SetHideCursorDuringCapture(false);
		SetInputMode(Mode);
	}
	else
	{
		SetInputMode(FInputModeGameOnly());
	}
}

void ARdtPlayerController::DriveMenu(ARdtGameMode& Game)
{
	FRdtMenu& Menu = Game.GetMenu();
	if (Menu.GetAge() < 0.12)
	{
		// Tekanan yang membuka halaman ini tidak boleh langsung menutupnya lagi.
		return;
	}
	auto Tapped = [this](std::initializer_list<FKey> Keys)
	{
		return Algo::AnyOf(Keys, [this](const FKey& Key) { return WasInputKeyJustPressed(Key); });
	};
	if (Menu.IsListening())
	{
		const bool bPad = RdtBind::Info(Menu.GetWanted()).bPad;
		if (Menu.GetPatience() <= 0.0 || Tapped({EKeys::Escape, EKeys::Gamepad_Special_Right}))
		{
			Menu.StopListening(false);
			return;
		}
		// Tekanan yang membuka penantian ini belum dilepas, jadi beri jeda sebentar.
		if (Menu.GetPatience() > 8.97)
		{
			return;
		}
		TArray<FKey> Every;
		EKeys::GetAllKeys(Every);
		for (const FKey& Key : Every)
		{
			const bool bButton = Key != EKeys::AnyKey && !Key.IsAxis1D() && !Key.IsAxis2D() && !Key.IsAxis3D() && !Key.IsTouch() && !Key.IsGesture();
			// Arah batang stik dan sentuhan alat yang lain bukan jawaban.
			const bool bStick = Key.IsGamepadKey() && Key.ToString().Contains(TEXT("Stick_"));
			// Klik dua kali di barisnya bukan jawaban.
			const bool bDouble = Key.IsMouseButton() && Menu.GetPatience() > 8.4;
			if (bButton && !bStick && !bDouble && Key.IsGamepadKey() == bPad && WasInputKeyJustPressed(Key))
			{
				Menu.Hear(Key);
				return;
			}
		}
		return;
	}
	Menu.Move((Tapped({EKeys::Down, EKeys::S, EKeys::Gamepad_DPad_Down, EKeys::Gamepad_LeftStick_Down}) ? 1 : 0) -
		(Tapped({EKeys::Up, EKeys::W, EKeys::Gamepad_DPad_Up, EKeys::Gamepad_LeftStick_Up}) ? 1 : 0));
	Menu.Change((Tapped({EKeys::Right, EKeys::D, EKeys::Gamepad_DPad_Right, EKeys::Gamepad_LeftStick_Right}) ? 1 : 0) -
		(Tapped({EKeys::Left, EKeys::A, EKeys::Gamepad_DPad_Left, EKeys::Gamepad_LeftStick_Left}) ? 1 : 0));
	Menu.Turn((Tapped({EKeys::E, EKeys::Tab, EKeys::Gamepad_RightShoulder}) ? 1 : 0) - (Tapped({EKeys::Q, EKeys::Gamepad_LeftShoulder}) ? 1 : 0));
	if (Tapped({EKeys::Enter, EKeys::SpaceBar, EKeys::Gamepad_FaceButton_Bottom}))
	{
		Menu.Press();
		return;
	}
	if (Tapped({EKeys::Escape, EKeys::BackSpace, EKeys::RightMouseButton, EKeys::Gamepad_FaceButton_Right, EKeys::Gamepad_Special_Right}))
	{
		Menu.Back();
		return;
	}
	FVector2D Mouse;
	if (!bShowMouseCursor || !GetMousePosition(Mouse.X, Mouse.Y))
	{
		return;
	}
	const int32 Hover = Menu.Boxes.IndexOfByPredicate([&Mouse](const FBox2D& Box) { return Box.IsInside(Mouse); });
	if (Hover != INDEX_NONE && !Mouse.Equals(LastMouse, 1.5))
	{
		Menu.Point(Hover);
	}
	LastMouse = Mouse;
	const TArray<FRdtMenuItem> Items = Menu.GetItems();
	if (const int32 Tab = Menu.TabBoxes.IndexOfByPredicate([&Mouse](const FBox2D& Box) { return Box.IsInside(Mouse); }); Tab != INDEX_NONE && WasInputKeyJustPressed(EKeys::LeftMouseButton))
	{
		Menu.Turn(Tab - Menu.GetTab());
		return;
	}
	if (!WasInputKeyJustPressed(EKeys::LeftMouseButton) || !Items.IsValidIndex(Hover) || Hover != Menu.GetChoice())
	{
		return;
	}
	if (Items[Hover].Level >= 0)
	{
		// Klik di barisan kancing langsung memilih nilainya.
		const FBox2D& Box = Menu.Boxes[Hover];
		const double Along = (Mouse.X - Box.Min.X) / FMath::Max(1.0, Box.GetSize().X);
		Menu.Change(FMath::Clamp(FMath::CeilToInt32((Along - 1.0 + FRdtMenu::PipPart) / FRdtMenu::PipPart * 10.0), 0, 10) - Items[Hover].Level);
	}
	else
	{
		Menu.Press();
	}
}

FVector2D ARdtPlayerController::ReadStick(const FKey& X, const FKey& Y) const
{
	constexpr double DeadZone = 0.2;
	const FVector2D Raw(GetInputAnalogKeyState(X), GetInputAnalogKeyState(Y));
	const double Size = Raw.Size();
	return Size <= DeadZone ? FVector2D::ZeroVector : Raw / Size * FMath::Min(1.0, (Size - DeadZone) / (1.0 - DeadZone));
}

FRdtInput ARdtPlayerController::ReadDamar(const APlayerController& Shared, const ARdtPlayerController* Pad, float DeltaTime)
{
	const FDesk Keyboard{Shared, true};
	FRdtInput Input;
	using RdtBind::Get;
	FVector2D Look = FVector2D::ZeroVector;
	bool bTilting = false;
	// Kalau temannya memegang stik, sisi kiri keyboard ikut menjadi milik Damar.
	const int32 Sides = RdtKeys::HasWholeKeyboard(true) ? 2 : 1;
	for (int32 Side = 0; Side < Sides; ++Side)
	{
		auto Key = [Side](EAct Act) { return Get(Side ? RdtBind::Twin(Act) : Act); };
		Input.Move += ReadKeys(Keyboard, Key(EAct::HisLeft), Key(EAct::HisRight), Key(EAct::HisDown), Key(EAct::HisUp));
		Look += ReadKeys(Keyboard, Key(EAct::HisTurnLeft), Key(EAct::HisTurnRight), EKeys::Invalid, EKeys::Invalid) * KeyLookSpeed * LookScale * DeltaTime;
		bTilting |= Keyboard.IsInputKeyDown(Key(EAct::HisTilt));
		Input.bJump |= Keyboard.WasInputKeyJustPressed(Key(EAct::HisJump));
		Input.bHold |= Keyboard.IsInputKeyDown(Key(EAct::HisJump));
		Input.bInteract |= Keyboard.WasInputKeyJustPressed(Key(EAct::HisUse));
		Input.bSkip |= Keyboard.WasInputKeyJustPressed(Key(EAct::HisSkip));
	}
	if (bTilting)
	{
		// Tombol jalan yang sama dipakai memiringkan, persis seperti menahan LT di stik.
		Input.bPeek = true;
		Input.Tilt = Input.Move;
		Input.Move = FVector2D::ZeroVector;
	}
	if (RdtKeys::HasMouse(true))
	{
		float MouseX = 0.0f, MouseY = 0.0f;
		Keyboard.GetInputMouseDelta(MouseX, MouseY);
		if (IsFree(EKeys::RightMouseButton) && Keyboard.IsInputKeyDown(EKeys::RightMouseButton))
		{
			constexpr double Pull = 0.045;
			MouseTilt = (MouseTilt + FVector2D(MouseX, MouseY) * Pull * LookScale).GetClampedToMaxSize(1.0);
			Input.bPeek = true;
			Input.Tilt += MouseTilt;
		}
		else
		{
			MouseTilt = FVector2D::ZeroVector;
			Look += FVector2D(MouseX, MouseY * LookRise) * MouseLookScale * LookScale;
		}
		Input.bInteract |= IsFree(EKeys::LeftMouseButton) && Keyboard.WasInputKeyJustPressed(EKeys::LeftMouseButton);
	}
	if (Pad)
	{
		Input.Move += Pad->ReadStick(EKeys::Gamepad_LeftX, EKeys::Gamepad_LeftY);
		Input.bJump |= Pad->WasInputKeyJustPressed(Get(EAct::HisPadJump));
		Input.bHold |= Pad->IsHeld(Get(EAct::HisPadJump));
		Input.bInteract |= Pad->WasInputKeyJustPressed(Get(EAct::HisPadUse)) || Pad->WasInputKeyJustPressed(Get(EAct::HisPadFire)) ||
			(IsSpare(EKeys::Gamepad_FaceButton_Left, true) && Pad->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Left));
		Input.bSkip |= Pad->WasInputKeyJustPressed(Get(EAct::HisPadSkip));
		const FVector2D RightStick = Pad->ReadStick(EKeys::Gamepad_RightX, EKeys::Gamepad_RightY);
		if (Pad->IsHeld(Get(EAct::HisPadTilt)))
		{
			Input.bPeek = true;
			Input.Tilt += RightStick;
		}
		else
		{
			Look += RightStick * FVector2D(1.0, LookRise) * StickLookSpeed * LookScale * DeltaTime;
		}
	}
	Input.Look = Look;
	// Tanpa disentuh, kameranya ikut berbelok pelan ke arah jalan. Yang memegang panah saja jadi tidak perlu memutar kamera terus.
	SinceLook = Look.IsNearlyZero() ? SinceLook + DeltaTime : 0.0;
	if (SinceLook > 1.2 && !Input.bPeek)
	{
		constexpr double FollowSpeed = 42.0;
		Input.Drift = FMath::Clamp(Input.Move.X, -1.0, 1.0) * FollowSpeed * DeltaTime;
	}
	return Input;
}

FRdtInput ARdtPlayerController::ReadKirana(const APlayerController& Shared, const ARdtPlayerController* Pad, float DeltaTime) const
{
	const FDesk Keyboard{Shared, false};
	FRdtInput Input;
	using RdtBind::Get;
	const int32 Sides = RdtKeys::HasWholeKeyboard(false) ? 2 : 1;
	for (int32 Side = 0; Side < Sides; ++Side)
	{
		auto Key = [Side](EAct Act) { return Get(Side ? RdtBind::Twin(Act) : Act); };
		Input.Move += ReadKeys(Keyboard, Key(EAct::HerLeft), Key(EAct::HerRight), Key(EAct::HerDown), Key(EAct::HerUp));
		Input.Look += ReadKeys(Keyboard, Key(EAct::HerTurnLeft), Key(EAct::HerTurnRight), EKeys::Invalid, EKeys::Invalid) * KeyLookSpeed * LookScale * DeltaTime;
		Input.bJump |= Keyboard.WasInputKeyJustPressed(Key(EAct::HerJump));
		Input.bHold |= Keyboard.IsInputKeyDown(Key(EAct::HerJump));
		Input.bGrip |= Keyboard.IsInputKeyDown(Key(EAct::HerGrip));
		Input.bInteract |= Keyboard.WasInputKeyJustPressed(Key(EAct::HerUse));
		Input.bSkip |= Keyboard.WasInputKeyJustPressed(Key(EAct::HerSkip));
	}
	if (RdtKeys::HasMouse(false))
	{
		float MouseX = 0.0f, MouseY = 0.0f;
		Keyboard.GetInputMouseDelta(MouseX, MouseY);
		Input.Look += FVector2D(MouseX, MouseY * LookRise) * MouseLookScale * LookScale;
		Input.bInteract |= IsFree(EKeys::LeftMouseButton) && Keyboard.WasInputKeyJustPressed(EKeys::LeftMouseButton);
		Input.bGrip |= IsFree(EKeys::RightMouseButton) && Keyboard.IsInputKeyDown(EKeys::RightMouseButton);
	}
	if (Pad)
	{
		Input.Move += Pad->ReadStick(EKeys::Gamepad_LeftX, EKeys::Gamepad_LeftY);
		Input.Look += Pad->ReadStick(EKeys::Gamepad_RightX, EKeys::Gamepad_RightY) * FVector2D(1.0, LookRise) * StickLookSpeed * LookScale * DeltaTime;
		Input.bJump |= Pad->WasInputKeyJustPressed(Get(EAct::HerPadJump));
		Input.bHold |= Pad->IsHeld(Get(EAct::HerPadJump));
		Input.bGrip |= Pad->IsHeld(Get(EAct::HerPadGrip));
		// Semua tombol bahu dan pelatuk yang menganggur ikut mencengkeram: apa pun yang diremas pemain, Kirana berpegangan.
		for (const FKey& Spare : {EKeys::Gamepad_LeftTrigger, EKeys::Gamepad_RightTrigger, EKeys::Gamepad_LeftShoulder, EKeys::Gamepad_RightShoulder})
		{
			Input.bGrip |= IsSpare(Spare, false) && Pad->IsHeld(Spare);
		}
		Input.bInteract |= Pad->WasInputKeyJustPressed(Get(EAct::HerPadUse)) || (IsSpare(EKeys::Gamepad_FaceButton_Left, false) && Pad->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Left));
		Input.bSkip |= Pad->WasInputKeyJustPressed(Get(EAct::HerPadSkip));
	}
	return Input;
}

bool ARdtPlayerController::IsFree(const FKey& Key)
{
	for (int32 Index = 0; Index < int32(EAct::Count); ++Index)
	{
		if (RdtBind::Get(EAct(Index)) == Key)
		{
			return false;
		}
	}
	return true;
}

bool ARdtPlayerController::IsHeld(const FKey& Key) const
{
	return IsInputKeyDown(Key) || (Key == EKeys::Gamepad_LeftTrigger && GetInputAnalogKeyState(EKeys::Gamepad_LeftTriggerAxis) > 0.3f) ||
		(Key == EKeys::Gamepad_RightTrigger && GetInputAnalogKeyState(EKeys::Gamepad_RightTriggerAxis) > 0.3f);
}

bool ARdtPlayerController::IsSpare(const FKey& Key, bool bDamar) const
{
	for (int32 Index = 0; Index < int32(EAct::Count); ++Index)
	{
		const RdtBind::FInfo& Info = RdtBind::Info(EAct(Index));
		if (Info.bPad && Info.bDamar == bDamar && RdtBind::Get(EAct(Index)) == Key)
		{
			return false;
		}
	}
	return true;
}

void ARdtPlayerController::NoteDevice(bool bDamar, const APlayerController& Keyboard, const ARdtPlayerController* Pad) const
{
	static const FKey Buttons[] = {EKeys::Gamepad_FaceButton_Bottom, EKeys::Gamepad_FaceButton_Right, EKeys::Gamepad_FaceButton_Top, EKeys::Gamepad_FaceButton_Left, EKeys::Gamepad_LeftTrigger,
		EKeys::Gamepad_RightTrigger, EKeys::Gamepad_LeftShoulder, EKeys::Gamepad_RightShoulder, EKeys::Gamepad_DPad_Up, EKeys::Gamepad_DPad_Down, EKeys::Gamepad_DPad_Left, EKeys::Gamepad_DPad_Right, EKeys::Gamepad_Special_Right};
	if (Pad && (Algo::AnyOf(Buttons, [Pad](const FKey& Key) { return Pad->WasInputKeyJustPressed(Key); }) ||
		!Pad->ReadStick(EKeys::Gamepad_LeftX, EKeys::Gamepad_LeftY).IsNearlyZero() || !Pad->ReadStick(EKeys::Gamepad_RightX, EKeys::Gamepad_RightY).IsNearlyZero()))
	{
		RdtKeys::Note(bDamar, true);
	}
	else if (RdtTeman::IsSplit())
	{
		const FDesk Own{Keyboard, bDamar};
		for (int32 Index = 0; Index < int32(EAct::Count); ++Index)
		{
			if (!RdtBind::Info(EAct(Index)).bPad && Own.WasInputKeyJustPressed(RdtBind::Get(EAct(Index))))
			{
				RdtKeys::Note(bDamar, false);
			}
		}
	}
	else
	{
		// Terakhir kali tiap tokoh menyentuh sisi keyboardnya sendiri, dalam detik sungguhan.
		static double Touched[2] = {-100.0, -100.0};
		const double Now = GetWorld()->GetRealTimeSeconds();
		for (int32 Index = 0; Index < int32(EAct::Count); ++Index)
		{
			const RdtBind::FInfo& Info = RdtBind::Info(EAct(Index));
			if (Info.bPad || Info.bDamar != bDamar || !Keyboard.WasInputKeyJustPressed(RdtBind::Get(EAct(Index))))
			{
				continue;
			}
			// Yang sendirian di keyboard boleh meminjam sisi temannya. Baru dianggap temannya yang menekan kalau yang sendirian itu sedang sibuk di sisinya sendiri.
			const bool bBorrowed = RdtKeys::HasWholeKeyboard(!bDamar) && Now - Touched[bDamar ? 1 : 0] > 10.0;
			if (!bBorrowed)
			{
				Touched[bDamar ? 0 : 1] = Now;
				RdtKeys::Note(bDamar, false);
			}
		}
	}
}

void ARdtPlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);

	ARdtGameMode* Game = GetWorld()->GetAuthGameMode<ARdtGameMode>();
	const APlayerController* Keyboard = GetGameInstance()->GetFirstLocalPlayerController(GetWorld());
	ARdtCharacter* Person = Cast<ARdtCharacter>(GetPawn());
	if (!Game || !Keyboard || !Person)
	{
		return;
	}
	const bool bIsDamar = Person->IsA<ADamarCharacter>();
	const TArray<ULocalPlayer*>& Players = GetGameInstance()->GetLocalPlayers();
	const int32 PadOwner = RdtPad::PlayerFor(bIsDamar);
	const ARdtPlayerController* Pad = Players.IsValidIndex(PadOwner) ? Cast<ARdtPlayerController>(Players[PadOwner]->PlayerController) : nullptr;
	NoteDevice(bIsDamar, *Keyboard, Pad);
	if (Keyboard == this)
	{
		ShowMouse(Game->GetMenu().IsOpen() || Game->IsAlbumOpen());
	}
	if (Game->GetMenu().IsOpen())
	{
		DriveMenu(*Game);
		return;
	}

	auto Tapped = [this](std::initializer_list<FKey> Keys)
	{
		return Algo::AnyOf(Keys, [this](const FKey& Key) { return WasInputKeyJustPressed(Key); });
	};
	if (Game->IsAlbumOpen())
	{
		Game->TurnPage((Tapped({EKeys::Right, EKeys::D, EKeys::Gamepad_DPad_Right, EKeys::Gamepad_LeftStick_Right}) ? 1 : 0) -
			(Tapped({EKeys::Left, EKeys::A, EKeys::Gamepad_DPad_Left, EKeys::Gamepad_LeftStick_Left}) ? 1 : 0));
		Game->TurnPage((Tapped({EKeys::MouseScrollDown}) ? 1 : 0) - (Tapped({EKeys::MouseScrollUp}) ? 1 : 0));
		if (Tapped({EKeys::Enter, EKeys::SpaceBar, EKeys::E, EKeys::LeftMouseButton, EKeys::Gamepad_FaceButton_Bottom}))
		{
			Game->PlayPage();
		}
		else if (Tapped({EKeys::Escape, EKeys::BackSpace, EKeys::RightMouseButton, EKeys::Gamepad_FaceButton_Right}))
		{
			Game->GetMenu().Open(EMenu::Title);
		}
		return;
	}

	if (Game->IsFinished())
	{
		if (Tapped({EKeys::R, EKeys::Gamepad_FaceButton_Top}))
		{
			Game->Restart();
		}
		else if (Tapped({EKeys::Escape, EKeys::Enter, EKeys::Gamepad_FaceButton_Bottom, EKeys::Gamepad_Special_Right}))
		{
			Game->ReturnToAlbum();
		}
		return;
	}
	if (FRdtScene* Scene = Game->GetScene())
	{
		Person->ApplyInput(FRdtInput(), DeltaTime);
		if (Keyboard == this)
		{
			bool bHeld = IsInputKeyDown(RdtBind::Get(EAct::HisSkip)) || IsInputKeyDown(RdtBind::Get(EAct::HerSkip));
			for (const ULocalPlayer* Local : GetGameInstance()->GetLocalPlayers())
			{
				const ARdtPlayerController* Holder = Cast<ARdtPlayerController>(Local->PlayerController);
				const bool bHis = Holder && Holder->GetPawn() && Holder->GetPawn()->IsA<ADamarCharacter>();
				// Stik kedua bisa saja dipegang untuk Damar, jadi tombolnya mengikuti tokohnya, bukan nomor pemainnya.
				bHeld |= Holder && Holder->IsHeld(RdtBind::Get(bHis != RdtPad::bSwapped ? EAct::HisPadSkip : EAct::HerPadSkip));
			}
			Scene->Hold(bHeld, DeltaTime);
		}
		if (Tapped({RdtBind::Get(EAct::HisSkip), RdtBind::Get(EAct::HerSkip), RdtBind::Get(EAct::HisPadSkip), RdtBind::Get(EAct::HerPadSkip), EKeys::BackSpace, EKeys::Enter, EKeys::SpaceBar, EKeys::Gamepad_FaceButton_Right, EKeys::Gamepad_FaceButton_Bottom}))
		{
			Game->GetStory()->SkipLine();
		}
		if (Tapped({EKeys::Escape, EKeys::Gamepad_Special_Right}))
		{
			Game->SetPaused(true);
		}
		return;
	}
	if (FRdtPhoto* Photo = Game->GetPhoto())
	{
		auto Steps = [&Tapped](std::initializer_list<FKey> Less, std::initializer_list<FKey> More) { return (Tapped(More) ? 1 : 0) - (Tapped(Less) ? 1 : 0); };
		const int32 Who = bIsDamar ? 0 : 1;
		const FRdtInput* Scripted = Game->GetScriptedInput(bIsDamar);
		const FRdtInput Input = Scripted ? *Scripted : bIsDamar ? ReadDamar(*Keyboard, Pad, DeltaTime) : ReadKirana(*Keyboard, Pad, DeltaTime);
		// Tombol yang sama dengan waktu bermain, jadi tombol yang sudah diganti pemain ikut berlaku.
		Photo->Read(Who, Input);
		// Tombol arah milik stik yang dipegang, dan stik itu bisa saja sedang ditukar.
		Photo->ChangePose(bIsDamar != RdtPad::bSwapped ? 0 : 1, Steps({EKeys::Gamepad_DPad_Left}, {EKeys::Gamepad_DPad_Right}));
		Photo->ChangeBackdrop(Steps({EKeys::Gamepad_LeftShoulder}, {EKeys::Gamepad_RightShoulder}));
		if (!Input.bJump && Tapped({EKeys::Enter}))
		{
			Photo->Press();
		}
		else if (Tapped({EKeys::F, EKeys::Escape, EKeys::Gamepad_DPad_Up, EKeys::Gamepad_FaceButton_Right}))
		{
			Game->TogglePhoto();
		}
		return;
	}
	if (const FRdtInput* Scripted = Game->GetScriptedInput(bIsDamar))
	{
		FRdtInput Given = *Scripted;
		const UHouseStateSubsystem* Home = GetWorld()->GetSubsystem<UHouseStateSubsystem>();
		if (!bIsDamar && Home->Kirana.IsValid() && Home->Kirana->IsOnLadder())
		{
			// Pemain otomatis cuma tahu harus ke tangga. Di tangganya ia terus naik.
			Given = FRdtInput();
			Given.Move = FVector2D(0.0, 1.0);
		}
		Person->ApplyInput(Given, DeltaTime);
		return;
	}
	const FRdtInput Input = bIsDamar ? ReadDamar(*Keyboard, Pad, DeltaTime) : ReadKirana(*Keyboard, Pad, DeltaTime);
	Person->ApplyInput(Input, DeltaTime);
	if (Input.bSkip && Game->GetStory())
	{
		Game->GetStory()->SkipLine();
	}

	if (Tapped({EKeys::H, EKeys::Gamepad_DPad_Down}) && Game->GetStory())
	{
		Game->GetStory()->AskJago();
	}
	if (Tapped({EKeys::F}))
	{
		Game->AskPhoto(-1);
	}
	if (Tapped({EKeys::Gamepad_DPad_Up}))
	{
		Game->AskPhoto(bIsDamar != RdtPad::bSwapped ? 0 : 1);
	}
	if (Tapped({EKeys::Escape, EKeys::Gamepad_Special_Right}))
	{
		Game->SetPaused(true);
	}
}
