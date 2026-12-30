#include "RdtPad.h"
#include "RdtBind.h"
#include "RdtTeman.h"
#include "RdtWords.h"
#include "Async/Async.h"
#include "Features/IModularFeatures.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "GenericPlatform/IInputInterface.h"
#include "IInputDevice.h"
#include "IInputDeviceModule.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "RdtCharacters.h"
#include "RumahDiTangan.h"

#if PLATFORM_WINDOWS
#include "Windows/AllowWindowsPlatformTypes.h"
#include <windows.h>
#include <hidsdi.h>
#include <setupapi.h>
#include "Windows/HideWindowsPlatformTypes.h"
#endif

bool RdtPad::bSwapped = false;
bool RdtPad::bRumble = true;

RdtPad::EModel RdtPad::FindModel(int32 Vendor, int32 Product)
{
	if (Vendor != 0x054C)
	{
		return EModel::None;
	}
	switch (Product)
	{
	case 0x05C4:
	case 0x09CC:
	case 0x0BA0: return EModel::DualShock4;
	case 0x0CE6:
	case 0x0DF2: return EModel::DualSense;
	default: return EModel::None;
	}
}

bool RdtPad::Parse(EModel Model, bool bWireless, const uint8* Report, int32 Size, FRdtPadState& Out)
{
	// Letak stik kiri, tombol pertama, dan pelatuk kiri berbeda menurut jenis laporannya.
	int32 Stick = 1, Keys = 5, Trigger = 8;
	if (Size < 10 || Model == EModel::None)
	{
		return false;
	}
	if (Report[0] == 0x01)
	{
		if (Model == EModel::DualSense && !bWireless)
		{
			Keys = 8;
			Trigger = 5;
		}
	}
	else if (Report[0] == 0x31 && Model == EModel::DualSense)
	{
		Stick = 2;
		Keys = 9;
		Trigger = 6;
	}
	else if (Report[0] == 0x11 && Model == EModel::DualShock4)
	{
		Stick = 3;
		Keys = 7;
		Trigger = 10;
	}
	else
	{
		return false;
	}
	if (Size < FMath::Max(Keys + 2, Trigger + 2))
	{
		return false;
	}
	auto Axis = [Report](int32 At) { return FMath::Clamp((Report[At] - 127.5) / 127.5, -1.0, 1.0); };
	Out.LeftStick = FVector2D(Axis(Stick), -Axis(Stick + 1));
	Out.RightStick = FVector2D(Axis(Stick + 2), -Axis(Stick + 3));
	Out.LeftTrigger = Report[Trigger] / 255.0;
	Out.RightTrigger = Report[Trigger + 1] / 255.0;

	const uint8 First = Report[Keys], Second = Report[Keys + 1];
	Out.Buttons = 0;
	auto Set = [&Out](bool bDown, uint32 Button) { Out.Buttons |= bDown ? Button : 0; };
	Set((First & 0x10) != 0, FRdtPadState::Square);
	Set((First & 0x20) != 0, FRdtPadState::Cross);
	Set((First & 0x40) != 0, FRdtPadState::Circle);
	Set((First & 0x80) != 0, FRdtPadState::Triangle);
	// Tombol panah: 0 atas, lalu berputar searah jarum jam tiap 45 derajat. 8 berarti dilepas.
	const int32 Hat = First & 0x0F;
	Set(Hat == 7 || Hat == 0 || Hat == 1, FRdtPadState::Up);
	Set(Hat >= 1 && Hat <= 3, FRdtPadState::Right);
	Set(Hat >= 3 && Hat <= 5, FRdtPadState::Down);
	Set(Hat >= 5 && Hat <= 7, FRdtPadState::Left);
	Set((Second & 0x01) != 0, FRdtPadState::L1);
	Set((Second & 0x02) != 0, FRdtPadState::R1);
	Set((Second & 0x04) != 0, FRdtPadState::L2);
	Set((Second & 0x08) != 0, FRdtPadState::R2);
	Set((Second & 0x10) != 0, FRdtPadState::Share);
	Set((Second & 0x20) != 0, FRdtPadState::Options);
	Set((Second & 0x40) != 0, FRdtPadState::L3);
	Set((Second & 0x80) != 0, FRdtPadState::R3);
	return true;
}

namespace
{
	/** Pemain yang sedang memegang stik PlayStation. */
	bool bSonyFor[2] = {false, false};
	bool bPadFor[2] = {false, false};
	/** Untuk mengambil gambar tampilan stik tanpa stik: -RdtStik=ps atau -RdtStik=xbox. */
	bool bPretend = false;

	int32 PlayerOf(FPlatformUserId User)
	{
		return IPlatformInputDeviceMapper::Get().GetUserIndexForPlatformUser(User);
	}
}

#if PLATFORM_WINDOWS
namespace
{
	/** Stik pemain pertama biru seperti baju Damar, pemain kedua kuning seperti baju Kirana. */
	const FColor Lights[] = {FColor(20, 70, 255), FColor(255, 110, 0)};

	class FSonyDevice : public IInputDevice
	{
	public:
		explicit FSonyDevice(const TSharedRef<FGenericApplicationMessageHandler>& InHandler)
			: Handler(InHandler)
		{
		}

		virtual ~FSonyDevice() override
		{
			if (Search.IsValid())
			{
				Search.Wait();
			}
			for (TUniquePtr<FPad>& Pad : Pads)
			{
				Close(*Pad);
			}
		}

		virtual void Tick(float DeltaTime) override
		{
			// Mencari stik baru dikerjakan di utas lain, karena Windows bisa butuh beberapa milidetik untuk menjawab.
			if (Search.IsValid() && Search.IsReady())
			{
				for (const FString& Path : Search.Get())
				{
					Open(Path);
				}
				Search.Reset();
				Wait = 1.5;
			}
			Wait -= DeltaTime;
			if (Wait < 0.0 && !Search.IsValid())
			{
				Search = Async(EAsyncExecution::ThreadPool, [] { return FindPaths(); });
			}
		}

		virtual void SendControllerEvents() override
		{
			for (int32 Index = Pads.Num() - 1; Index >= 0; --Index)
			{
				if (!Read(*Pads[Index]))
				{
					Drop(Index);
				}
			}
		}

		virtual void SetMessageHandler(const TSharedRef<FGenericApplicationMessageHandler>& InHandler) override { Handler = InHandler; }
		virtual bool Exec(UWorld*, const TCHAR*, FOutputDevice&) override { return false; }
		virtual bool IsGamepadAttached() const override { return Pads.Num() > 0; }

		virtual void SetChannelValue(int32 ControllerId, FForceFeedbackChannelType Channel, float Value) override
		{
			for (TUniquePtr<FPad>& Pad : Pads)
			{
				if (PlayerOf(Pad->User) == ControllerId)
				{
					const bool bLarge = Channel == FForceFeedbackChannelType::LEFT_LARGE || Channel == FForceFeedbackChannelType::RIGHT_LARGE;
					Shake(*Pad, bLarge ? Value : Pad->Large / 255.0f, bLarge ? Pad->Small / 255.0f : Value);
				}
			}
		}

		virtual void SetChannelValues(int32 ControllerId, const FForceFeedbackValues& Values) override
		{
			for (TUniquePtr<FPad>& Pad : Pads)
			{
				if (PlayerOf(Pad->User) == ControllerId)
				{
					Shake(*Pad, FMath::Max(Values.LeftLarge, Values.RightLarge), FMath::Max(Values.LeftSmall, Values.RightSmall));
				}
			}
		}

	private:
		struct FPad
		{
			FString Path;
			HANDLE File = INVALID_HANDLE_VALUE;
			RdtPad::EModel Model = RdtPad::EModel::None;
			bool bWireless = false;
			OVERLAPPED In = {}, Out = {};
			bool bReading = false, bWriting = false;
			TArray<uint8> Report, Order;
			FPlatformUserId User;
			FInputDeviceId Device;
			FRdtPadState Last;
			uint32 LastSticks = 0;
			uint8 Large = 0, Small = 0;
			bool bDirty = true;
		};

		TSharedRef<FGenericApplicationMessageHandler> Handler;
		TArray<TUniquePtr<FPad>> Pads;
		TFuture<TArray<FString>> Search;
		double Wait = 0.0;

		static bool ReadNumber(const FString& Path, std::initializer_list<const TCHAR*> Marks, int32& Out)
		{
			for (const TCHAR* Mark : Marks)
			{
				if (const int32 At = Path.Find(Mark); At != INDEX_NONE)
				{
					// Lewat Bluetooth nomor pembuatnya didahului empat angka jenis sumbernya.
					FString Digits;
					for (int32 Index = At + FCString::Strlen(Mark); Index < Path.Len() && FChar::IsHexDigit(Path[Index]); ++Index)
					{
						Digits += Path[Index];
					}
					Out = FParse::HexNumber(*Digits.Right(4));
					return Digits.Len() >= 4;
				}
			}
			return false;
		}

		static RdtPad::EModel GetModel(const FString& Path)
		{
			int32 Vendor = 0, Product = 0;
			return ReadNumber(Path, {TEXT("vid_"), TEXT("vid&")}, Vendor) && ReadNumber(Path, {TEXT("pid_"), TEXT("pid&")}, Product) ? RdtPad::FindModel(Vendor, Product) : RdtPad::EModel::None;
		}

		static TArray<FString> FindPaths()
		{
			TArray<FString> Paths;
			GUID Class;
			HidD_GetHidGuid(&Class);
			const HDEVINFO List = SetupDiGetClassDevsW(&Class, nullptr, nullptr, DIGCF_PRESENT | DIGCF_DEVICEINTERFACE);
			if (List == INVALID_HANDLE_VALUE)
			{
				return Paths;
			}
			SP_DEVICE_INTERFACE_DATA Item = {};
			Item.cbSize = sizeof(Item);
			TArray<uint8> Room;
			for (DWORD Index = 0; SetupDiEnumDeviceInterfaces(List, nullptr, &Class, Index, &Item); ++Index)
			{
				DWORD Needed = 0;
				SetupDiGetDeviceInterfaceDetailW(List, &Item, nullptr, 0, &Needed, nullptr);
				if (Needed < sizeof(SP_DEVICE_INTERFACE_DETAIL_DATA_W))
				{
					continue;
				}
				Room.SetNumZeroed(Needed);
				SP_DEVICE_INTERFACE_DETAIL_DATA_W* Detail = reinterpret_cast<SP_DEVICE_INTERFACE_DETAIL_DATA_W*>(Room.GetData());
				Detail->cbSize = sizeof(SP_DEVICE_INTERFACE_DETAIL_DATA_W);
				if (SetupDiGetDeviceInterfaceDetailW(List, &Item, Detail, Needed, nullptr, nullptr))
				{
					const FString Path = FString(Detail->DevicePath).ToLower();
					if (GetModel(Path) != RdtPad::EModel::None)
					{
						Paths.Add(Path);
					}
				}
			}
			SetupDiDestroyDeviceInfoList(List);
			return Paths;
		}

		void Open(const FString& Path)
		{
			if (Pads.ContainsByPredicate([&Path](const TUniquePtr<FPad>& Pad) { return Pad->Path == Path; }))
			{
				return;
			}
			// Program lain yang sudah mengubah stiknya menjadi stik Xbox memegangnya sendirian, jadi pembukaan ini gagal dan tidak ada tombol ganda.
			const HANDLE File = CreateFileW(*Path, GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, FILE_FLAG_OVERLAPPED, nullptr);
			if (File == INVALID_HANDLE_VALUE)
			{
				return;
			}
			HIDP_CAPS Caps = {};
			PHIDP_PREPARSED_DATA Data = nullptr;
			const bool bKnown = HidD_GetPreparsedData(File, &Data) && HidP_GetCaps(Data, &Caps) == HIDP_STATUS_SUCCESS;
			if (Data)
			{
				HidD_FreePreparsedData(Data);
			}
			if (!bKnown || Caps.UsagePage != 1 || Caps.Usage != 5 || Caps.InputReportByteLength < 10)
			{
				CloseHandle(File);
				return;
			}
			TUniquePtr<FPad> Pad = MakeUnique<FPad>();
			Pad->Path = Path;
			Pad->File = File;
			Pad->Model = GetModel(Path);
			Pad->bWireless = Caps.InputReportByteLength != 64;
			Pad->Report.SetNumZeroed(Caps.InputReportByteLength);
			Pad->Order.SetNumZeroed(Caps.OutputReportByteLength);
			Pad->In.hEvent = CreateEventW(nullptr, 1, 0, nullptr);
			Pad->Out.hEvent = CreateEventW(nullptr, 1, 0, nullptr);

			IPlatformInputDeviceMapper& Mapper = IPlatformInputDeviceMapper::Get();
			Pad->Device = Mapper.AllocateNewInputDeviceId();
			Pad->User = Mapper.GetPlatformUserForNewlyConnectedDevice();
			Mapper.Internal_MapInputDeviceToUser(Pad->Device, Pad->User, EInputDeviceConnectionState::Connected);
			UE_LOG(LogRdt, Display, TEXT("RDT_STIK|PlayStation %s %s untuk pemain %d"), Pad->Model == RdtPad::EModel::DualSense ? TEXT("5") : TEXT("4"), Pad->bWireless ? TEXT("tanpa kabel") : TEXT("dengan kabel"), PlayerOf(Pad->User) + 1);
			Pads.Add(MoveTemp(Pad));
			NoteKinds();
		}

		void Close(FPad& Pad)
		{
			Shake(Pad, 0.0f, 0.0f);
			CancelIoEx(Pad.File, nullptr);
			DWORD Size = 0;
			if (Pad.bReading)
			{
				GetOverlappedResult(Pad.File, &Pad.In, &Size, 1);
			}
			if (Pad.bWriting)
			{
				GetOverlappedResult(Pad.File, &Pad.Out, &Size, 1);
			}
			CloseHandle(Pad.File);
			CloseHandle(Pad.In.hEvent);
			CloseHandle(Pad.Out.hEvent);
		}

		void Drop(int32 Index)
		{
			FPad& Pad = *Pads[Index];
			// Lepaskan semua yang masih ditekan, supaya tokohnya tidak berlari sendiri.
			Send(Pad, FRdtPadState());
			IPlatformInputDeviceMapper& Mapper = IPlatformInputDeviceMapper::Get();
			Mapper.Internal_MapInputDeviceToUser(Pad.Device, Mapper.GetUserForUnpairedInputDevices(), EInputDeviceConnectionState::Disconnected);
			UE_LOG(LogRdt, Display, TEXT("RDT_STIK|PlayStation lepas"));
			Close(Pad);
			Pads.RemoveAt(Index);
			NoteKinds();
		}

		void NoteKinds() const
		{
			for (int32 Player = 0; Player < 2; ++Player)
			{
				bSonyFor[Player] = Pads.ContainsByPredicate([Player](const TUniquePtr<FPad>& Pad) { return PlayerOf(Pad->User) == Player; });
			}
		}

		bool Read(FPad& Pad)
		{
			bool bNew = false;
			FRdtPadState State;
			// Stiknya mengirim ratusan laporan sedetik. Semuanya diambil, dan yang terakhir dipakai, tetapi tekanan singkat tidak boleh hilang.
			for (int32 Try = 0; Try < 64; ++Try)
			{
				DWORD Size = 0;
				if (!Pad.bReading)
				{
					ResetEvent(Pad.In.hEvent);
					if (!ReadFile(Pad.File, Pad.Report.GetData(), Pad.Report.Num(), nullptr, &Pad.In) && GetLastError() != ERROR_IO_PENDING)
					{
						return false;
					}
					Pad.bReading = true;
				}
				if (!GetOverlappedResult(Pad.File, &Pad.In, &Size, 0))
				{
					if (GetLastError() == ERROR_IO_INCOMPLETE)
					{
						break;
					}
					Pad.bReading = false;
					return false;
				}
				Pad.bReading = false;
				if (FRdtPadState Next; RdtPad::Parse(Pad.Model, Pad.bWireless, Pad.Report.GetData(), int32(Size), Next))
				{
					if (bNew && Next.Buttons != State.Buttons)
					{
						Send(Pad, State);
					}
					State = Next;
					bNew = true;
				}
			}
			if (bNew)
			{
				Send(Pad, State);
			}
			Flush(Pad);
			return true;
		}

		void Send(FPad& Pad, const FRdtPadState& State)
		{
			auto Analog = [this, &Pad](const FName& Key, double Value, double Before)
			{
				if (Value != Before)
				{
					Handler->OnControllerAnalog(Key, Pad.User, Pad.Device, float(Value));
				}
			};
			Analog(FGamepadKeyNames::LeftAnalogX, State.LeftStick.X, Pad.Last.LeftStick.X);
			Analog(FGamepadKeyNames::LeftAnalogY, State.LeftStick.Y, Pad.Last.LeftStick.Y);
			Analog(FGamepadKeyNames::RightAnalogX, State.RightStick.X, Pad.Last.RightStick.X);
			Analog(FGamepadKeyNames::RightAnalogY, State.RightStick.Y, Pad.Last.RightStick.Y);
			Analog(FGamepadKeyNames::LeftTriggerAnalog, State.LeftTrigger, Pad.Last.LeftTrigger);
			Analog(FGamepadKeyNames::RightTriggerAnalog, State.RightTrigger, Pad.Last.RightTrigger);

			static const TPair<uint32, FName> Names[] = {
				{FRdtPadState::Cross, FGamepadKeyNames::FaceButtonBottom}, {FRdtPadState::Circle, FGamepadKeyNames::FaceButtonRight},
				{FRdtPadState::Square, FGamepadKeyNames::FaceButtonLeft}, {FRdtPadState::Triangle, FGamepadKeyNames::FaceButtonTop},
				{FRdtPadState::L1, FGamepadKeyNames::LeftShoulder}, {FRdtPadState::R1, FGamepadKeyNames::RightShoulder},
				{FRdtPadState::L2, FGamepadKeyNames::LeftTriggerThreshold}, {FRdtPadState::R2, FGamepadKeyNames::RightTriggerThreshold},
				{FRdtPadState::Share, FGamepadKeyNames::SpecialLeft}, {FRdtPadState::Options, FGamepadKeyNames::SpecialRight},
				{FRdtPadState::L3, FGamepadKeyNames::LeftThumb}, {FRdtPadState::R3, FGamepadKeyNames::RightThumb},
				{FRdtPadState::Up, FGamepadKeyNames::DPadUp}, {FRdtPadState::Right, FGamepadKeyNames::DPadRight},
				{FRdtPadState::Down, FGamepadKeyNames::DPadDown}, {FRdtPadState::Left, FGamepadKeyNames::DPadLeft}};
			for (const TPair<uint32, FName>& Name : Names)
			{
				Turn(Pad, Name.Value, (State.Buttons & Name.Key) != 0, (Pad.Last.Buttons & Name.Key) != 0);
			}
			// Mendorong stik kiri juga dihitung sebagai tombol, untuk menu.
			constexpr double Push = 0.5;
			const FName Sides[] = {FGamepadKeyNames::LeftStickRight, FGamepadKeyNames::LeftStickLeft, FGamepadKeyNames::LeftStickUp, FGamepadKeyNames::LeftStickDown};
			const double Ways[] = {State.LeftStick.X, -State.LeftStick.X, State.LeftStick.Y, -State.LeftStick.Y};
			uint32 Sticks = 0;
			for (int32 Index = 0; Index < 4; ++Index)
			{
				const uint32 Bit = 1u << Index;
				Sticks |= Ways[Index] > Push ? Bit : 0;
				Turn(Pad, Sides[Index], (Sticks & Bit) != 0, (Pad.LastSticks & Bit) != 0);
			}
			Pad.LastSticks = Sticks;
			Pad.Last = State;
		}

		void Turn(const FPad& Pad, const FName& Key, bool bDown, bool bBefore)
		{
			if (bDown && !bBefore)
			{
				Handler->OnControllerButtonPressed(Key, Pad.User, Pad.Device, false);
			}
			else if (!bDown && bBefore)
			{
				Handler->OnControllerButtonReleased(Key, Pad.User, Pad.Device, false);
			}
		}

		void Shake(FPad& Pad, float Large, float Small)
		{
			const uint8 A = uint8(FMath::Clamp(Large, 0.0f, 1.0f) * 255.0f), B = uint8(FMath::Clamp(Small, 0.0f, 1.0f) * 255.0f);
			Pad.bDirty |= A != Pad.Large || B != Pad.Small;
			Pad.Large = A;
			Pad.Small = B;
			Flush(Pad);
		}

		/** Getar dan warna lampu. Lewat Bluetooth tidak dikirim, karena laporannya lain dan membuat stiknya berganti cara bicara. */
		void Flush(FPad& Pad)
		{
			DWORD Size = 0;
			if (Pad.bWriting && !GetOverlappedResult(Pad.File, &Pad.Out, &Size, 0) && GetLastError() == ERROR_IO_INCOMPLETE)
			{
				return;
			}
			Pad.bWriting = false;
			const bool bFive = Pad.Model == RdtPad::EModel::DualSense;
			if (!Pad.bDirty || Pad.bWireless || Pad.Order.Num() < (bFive ? 48 : 11))
			{
				return;
			}
			const FColor Light = Lights[FMath::Clamp(PlayerOf(Pad.User), 0, 1)];
			uint8* Order = Pad.Order.GetData();
			FMemory::Memzero(Order, Pad.Order.Num());
			Order[0] = bFive ? 0x02 : 0x05;
			Order[1] = 0x03;
			Order[2] = bFive ? 0x04 : 0x00;
			Order[bFive ? 3 : 4] = Pad.Small;
			Order[bFive ? 4 : 5] = Pad.Large;
			const int32 Lamp = bFive ? 45 : 6;
			Order[Lamp] = Light.R;
			Order[Lamp + 1] = Light.G;
			Order[Lamp + 2] = Light.B;
			ResetEvent(Pad.Out.hEvent);
			Pad.bWriting = WriteFile(Pad.File, Order, Pad.Order.Num(), nullptr, &Pad.Out) || GetLastError() == ERROR_IO_PENDING;
			Pad.bDirty = false;
		}
	};

	class FSonyModule : public IInputDeviceModule
	{
	public:
		virtual TSharedPtr<IInputDevice> CreateInputDevice(const TSharedRef<FGenericApplicationMessageHandler>& InHandler) override
		{
			return FApp::IsUnattended() || !FApp::CanEverRender() ? nullptr : TSharedPtr<IInputDevice>(MakeShared<FSonyDevice>(InHandler));
		}
	};

	TUniquePtr<FSonyModule> Sony;
}
#endif

void RdtPad::Register()
{
	if (FString Kind; FParse::Value(FCommandLine::Get(), TEXT("RdtStik="), Kind))
	{
		bPretend = true;
		bSonyFor[0] = bSonyFor[1] = Kind == TEXT("ps");
	}
#if PLATFORM_WINDOWS
	Sony = MakeUnique<FSonyModule>();
	IModularFeatures::Get().RegisterModularFeature(IInputDeviceModule::GetModularFeatureName(), Sony.Get());
#endif
}

void RdtPad::Unregister()
{
#if PLATFORM_WINDOWS
	if (Sony)
	{
		IModularFeatures::Get().UnregisterModularFeature(IInputDeviceModule::GetModularFeatureName(), Sony.Get());
		Sony.Reset();
	}
#endif
}

EPadKind RdtPad::GetKind(int32 Player)
{
	return bSonyFor[FMath::Clamp(Player, 0, 1)] ? EPadKind::PlayStation : EPadKind::Xbox;
}

bool RdtPad::IsConnected(int32 Player)
{
	const IPlatformInputDeviceMapper& Mapper = IPlatformInputDeviceMapper::Get();
	const FPlatformUserId User = IPlatformInputDeviceMapper::Get().GetPlatformUserForUserIndex(Player);
	if (bPretend)
	{
		return true;
	}
	TArray<FInputDeviceId> Devices;
	Mapper.GetAllConnectedInputDevicesForUser(User, Devices);
	// Papan ketik dan mouse adalah alat bawaan pemain pertama.
	Devices.Remove(Mapper.GetDefaultInputDevice());
	return Devices.Num() > 0;
}

void RdtPad::Rumble(const APawn* Person, float Strength, float Seconds)
{
	if (!Person || !bRumble || !Person->GetGameInstance())
	{
		return;
	}
	const bool bDamar = Person->IsA<ADamarCharacter>();
	const TArray<ULocalPlayer*>& Players = Person->GetGameInstance()->GetLocalPlayers();
	const int32 Player = PlayerFor(bDamar);
	if (RdtKeys::UsesPad(bDamar) && Players.IsValidIndex(Player) && Players[Player]->GetPlayerController(Person->GetWorld()))
	{
		Players[Player]->GetPlayerController(Person->GetWorld())->PlayDynamicForceFeedback(Strength, Seconds, Strength > 0.3f, true, Strength > 0.3f, true, EDynamicForceFeedbackAction::Start);
	}
}

void RdtKeys::Note(bool bDamar, bool bPad)
{
	bPadFor[bDamar ? 0 : 1] = bPad;
}

bool RdtKeys::UsesPad(bool bDamar)
{
	return bPretend || bPadFor[bDamar ? 0 : 1];
}

int32 RdtKeys::MouseFor = 0;

bool RdtKeys::HasWholeKeyboard(bool bDamar)
{
	return !UsesPad(bDamar) && (UsesPad(!bDamar) || RdtTeman::IsSplit());
}

bool RdtKeys::HasMouse(bool bDamar)
{
	if (UsesPad(true) != UsesPad(false) || RdtTeman::IsSplit())
	{
		return !UsesPad(bDamar);
	}
	// Berdua di satu keyboard: mouse ada di kanan, di sisi Damar, dan Damar yang paling butuh melihat ke segala arah.
	return bDamar == (MouseFor != 2);
}

TArray<EAct> RdtKeys::Acts(const FString& Mark, bool bDamar, bool bPad)
{
	TArray<EAct> Found = RdtBind::Group(Mark, bPad);
	if (!bPad && bDamar && HasWholeKeyboard(true))
	{
		for (EAct& Act : Found)
		{
			Act = RdtBind::Twin(Act);
		}
	}
	return Found;
}

FString RdtKeys::Fill(const FString& Text)
{
	return Marks(RdtWords::Say(Text));
}

FString RdtKeys::Marks(const FString& Text)
{
	if (!Text.Contains(TEXT("{")))
	{
		return Text;
	}
	static const TCHAR* const His[] = {TEXT("{P}"), TEXT("{Enter}"), TEXT("{IJKL}"), TEXT("{Atas}"), TEXT("{AtasBawah}"), TEXT("{Panah}"), TEXT("{Kamera}"), TEXT("{Lewati}"), TEXT("{Tembak}"), TEXT("{Jalan}")};
	static const TCHAR* const Hers[] = {TEXT("{E}"), TEXT("{Shift}"), TEXT("{Spasi}")};
	FString Out = Text;
	for (const TCHAR* Mark : His)
	{
		Out.ReplaceInline(Mark, *RdtWords::Say(Say(Mark, true)));
	}
	for (const TCHAR* Mark : Hers)
	{
		Out.ReplaceInline(Mark, *RdtWords::Say(Say(Mark, false)));
	}
	RdtWords::Keep(Out);
	return Out;
}

FString RdtKeys::Say(const FString& Mark, bool bDamar)
{
	if (UsesPad(bDamar))
	{
		// Yang memakai batang stik tidak bisa diganti, jadi namanya tetap.
		if (Mark == TEXT("{Atas}"))
		{
			return TEXT("stik kiri ke atas");
		}
		if (Mark == TEXT("{AtasBawah}") || Mark == TEXT("{Panah}") || Mark == TEXT("{Jalan}"))
		{
			return TEXT("stik kiri");
		}
		if (Mark == TEXT("{Kamera}"))
		{
			return TEXT("stik kanan");
		}
		const TArray<EAct> Acts = RdtBind::Group(Mark, true);
		const FString Name = Acts.Num() ? RdtBind::Spoken(RdtBind::Get(Acts[0]), RdtPad::GetKind(RdtPad::PlayerFor(bDamar)) == EPadKind::PlayStation) : FString();
		return Mark == TEXT("{IJKL}") ? Name + TEXT(" + stik kanan") : Name;
	}
	if (Mark == TEXT("{Kamera}") && HasMouse(bDamar))
	{
		return TEXT("mouse");
	}
	if (Mark == TEXT("{IJKL}"))
	{
		return RdtBind::Spoken(RdtBind::Get(Acts(Mark, bDamar, false)[0])) + TEXT(" + ") + Say(TEXT("{Jalan}"), bDamar);
	}
	TArray<FString> Names;
	bool bArrows = true;
	for (const EAct Act : Acts(Mark, bDamar, false))
	{
		Names.Add(RdtBind::Spoken(RdtBind::Get(Act)));
		bArrows &= Names.Last().StartsWith(TEXT("panah "));
	}
	if (Names.Num() < 2)
	{
		return Names.Num() ? Names[0] : FString();
	}
	if (bArrows)
	{
		// "panah kiri kanan", bukan "panah kiri dan panah kanan".
		return Names.Num() == 4 ? FString(TEXT("panah")) : Names[0] + Names[1].RightChop(5);
	}
	// "WASD", bukan "W A S D".
	const bool bLetters = !Names.ContainsByPredicate([](const FString& Name) { return Name.Len() != 1; });
	return Names.Num() == 2 ? Names[0] + TEXT(" dan ") + Names[1] : FString::Join(Names, bLetters ? TEXT("") : TEXT(" "));
}
