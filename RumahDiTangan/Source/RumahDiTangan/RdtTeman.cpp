#include "RdtTeman.h"
#include "HAL/PlatformProcess.h"
#include "HAL/PlatformTime.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "RumahDiTangan.h"

#if PLATFORM_WINDOWS
#include "Framework/Application/SlateApplication.h"
#include "Windows/WindowsApplication.h"
#include "Windows/AllowWindowsPlatformTypes.h"
#include <windows.h>
#include "Windows/HideWindowsPlatformTypes.h"
#endif

int32 RdtTeman::Choice = 0;

namespace
{
	/** Sama dengan kepekaan MouseX di DefaultInput.ini. */
	constexpr double MouseScale = 0.07;

	struct FHands
	{
		TSet<FKey> Down;
		TMap<FKey, uint64> Pressed;
		FVector2D Mouse = FVector2D::ZeroVector;
		uint64 MouseFrame = 0;
	};
	/** 0 tuan rumah, 1 teman. */
	FHands Hands[2];
	bool bHeard = false;

	const FHands& Of(bool bDamar) { return Hands[RdtTeman::IsFriend(bDamar) ? 1 : 0]; }

	/** Program lain, misalnya pengubah tombol, juga menekan lewat Windows. Jadi yang otomatis baru percaya kalau ada pengirim layarnya. */
	bool IsStreaming()
	{
#if PLATFORM_WINDOWS
		static double Next = 0.0;
		static bool bFound = false;
		const double Now = FPlatformTime::Seconds();
		if (!bFound && Now > Next)
		{
			Next = Now + 5.0;
			bFound = FPlatformProcess::IsApplicationRunning(TEXT("parsecd.exe")) || FPlatformProcess::IsApplicationRunning(TEXT("sunshine.exe"));
		}
		return bFound;
#else
		return false;
#endif
	}
}

bool RdtTeman::IsFriend(bool bDamar) { return bDamar == (Choice == 1); }
bool RdtTeman::IsSplit() { return bHeard && Choice != 3; }
bool RdtTeman::IsDown(bool bDamar, const FKey& Key) { return Of(bDamar).Down.Contains(Key); }

bool RdtTeman::WasPressed(bool bDamar, const FKey& Key)
{
	const uint64* Frame = Of(bDamar).Pressed.Find(Key);
	return Frame && *Frame == GFrameCounter;
}

FVector2D RdtTeman::GetMouse(bool bDamar)
{
	const FHands& One = Of(bDamar);
	return One.MouseFrame == GFrameCounter ? One.Mouse : FVector2D::ZeroVector;
}

void RdtTeman::Feed(bool bFriend, const FKey& Key, bool bDown)
{
	if (!Key.IsValid())
	{
		return;
	}
	if (bFriend && bDown && !bHeard)
	{
		bHeard = true;
		UE_LOG(LogRdt, Display, TEXT("RDT_TEMAN|keyboard teman terdengar, dipisah"));
	}
	FHands& One = Hands[bFriend ? 1 : 0];
	if (!bDown)
	{
		One.Down.Remove(Key);
	}
	else if (!One.Down.Contains(Key))
	{
		// Tombol yang ditahan dikirim berulang-ulang. Cuma yang pertama yang dihitung menekan.
		One.Down.Add(Key);
		One.Pressed.Add(Key, GFrameCounter);
	}
}

void RdtTeman::FeedMouse(bool bFriend, const FVector2D& Step)
{
	FHands& One = Hands[bFriend ? 1 : 0];
	One.Mouse = (One.MouseFrame == GFrameCounter ? One.Mouse : FVector2D::ZeroVector) + Step * MouseScale;
	One.MouseFrame = GFrameCounter;
}

void RdtTeman::Release()
{
	for (FHands& One : Hands)
	{
		One = FHands();
	}
}

void RdtTeman::Forget()
{
	Release();
	bHeard = false;
}

#if PLATFORM_WINDOWS
namespace
{
	class FListener : public IWindowsMessageHandler
	{
	public:
		virtual bool ProcessMessage(HWND, uint32 Message, WPARAM, LPARAM Long, int32&) override
		{
			if (Message == WM_KILLFOCUS)
			{
				RdtTeman::Release();
			}
			else if (Message == WM_INPUT)
			{
				Read(reinterpret_cast<HRAWINPUT>(Long));
			}
			// Mesin tetap menerima semuanya seperti biasa. Menu dan tombol bersama dibaca dari sana.
			return false;
		}

	private:
		TMap<HANDLE, bool> Known;
		FVector2D LastSpot = FVector2D(-1.0, -1.0);

		bool IsFriendly(HANDLE Device)
		{
			if (!Device)
			{
				return true;
			}
			if (const bool* Found = Known.Find(Device))
			{
				return *Found;
			}
			// Alat tiruan yang dipasang program tergantung di ROOT, bukan di colokan sungguhan.
			TCHAR Name[256] = {};
			UINT Size = UE_ARRAY_COUNT(Name) - 1;
			GetRawInputDeviceInfoW(Device, RIDI_DEVICENAME, Name, &Size);
			const FString Path(Name);
			return Known.Add(Device, Path.Contains(TEXT("ROOT#")) || Path.Contains(TEXT("PARSEC")));
		}

		void Read(HRAWINPUT Handle)
		{
			RAWINPUT Raw;
			UINT Size = sizeof(Raw);
			if (RdtTeman::Choice == 3 || GetRawInputData(Handle, RID_INPUT, &Raw, &Size, sizeof(RAWINPUTHEADER)) == UINT(-1))
			{
				return;
			}
			const bool bFriend = IsFriendly(Raw.header.hDevice);
			if (Raw.header.dwType == RIM_TYPEKEYBOARD)
			{
				const RAWKEYBOARD& Board = Raw.data.keyboard;
				const bool bFar = (Board.Flags & RI_KEY_E0) != 0;
				uint32 Code = Board.VKey;
				if (Code == 0 || Code >= 255 || (bFriend && !RdtTeman::IsSplit() && RdtTeman::Choice == 0 && !IsStreaming()))
				{
					return;
				}
				// Windows tidak membedakan kiri dan kanan di sini, padahal permainannya membedakan.
				Code = Code == VK_SHIFT ? (Board.MakeCode == 0x36 ? VK_RSHIFT : VK_LSHIFT) : Code == VK_CONTROL ? (bFar ? VK_RCONTROL : VK_LCONTROL) : Code == VK_MENU ? (bFar ? VK_RMENU : VK_LMENU) : Code;
				RdtTeman::Feed(bFriend, FInputKeyManager::Get().GetKeyFromCodes(Code, MapVirtualKey(Code, MAPVK_VK_TO_CHAR)), !(Board.Flags & RI_KEY_BREAK));
			}
			else if (Raw.header.dwType == RIM_TYPEMOUSE)
			{
				const RAWMOUSE& Mouse = Raw.data.mouse;
				FVector2D Step(Mouse.lLastX, -Mouse.lLastY);
				if (Mouse.usFlags & MOUSE_MOVE_ABSOLUTE)
				{
					// Mouse dari jauh kadang mengirim letaknya, bukan geraknya.
					const FVector2D Spot(Mouse.lLastX / 65535.0 * GetSystemMetrics(SM_CXSCREEN), Mouse.lLastY / 65535.0 * GetSystemMetrics(SM_CYSCREEN));
					Step = LastSpot.X < 0.0 ? FVector2D::ZeroVector : FVector2D(Spot.X - LastSpot.X, LastSpot.Y - Spot.Y);
					LastSpot = Spot;
				}
				if (!Step.IsNearlyZero())
				{
					RdtTeman::FeedMouse(bFriend, Step);
				}
				// Mouse saja belum cukup untuk memisahkan: bantalan sentuh laptop juga tidak punya nama alat.
				if (bFriend && !RdtTeman::IsSplit())
				{
					return;
				}
				const struct { USHORT Down, Up; FKey Key; } Buttons[] = {{RI_MOUSE_LEFT_BUTTON_DOWN, RI_MOUSE_LEFT_BUTTON_UP, EKeys::LeftMouseButton}, {RI_MOUSE_RIGHT_BUTTON_DOWN, RI_MOUSE_RIGHT_BUTTON_UP, EKeys::RightMouseButton}};
				for (const auto& Button : Buttons)
				{
					if (Mouse.usButtonFlags & (Button.Down | Button.Up))
					{
						RdtTeman::Feed(bFriend, Button.Key, (Mouse.usButtonFlags & Button.Down) != 0);
					}
				}
			}
		}
	};
	TUniquePtr<FListener> Listener;

	FWindowsApplication* FindApplication()
	{
		// Tanpa jendela, yang berjalan bukan FWindowsApplication.
		return FSlateApplication::IsInitialized() && !IsRunningCommandlet() && !FParse::Param(FCommandLine::Get(), TEXT("RenderOffScreen"))
			? static_cast<FWindowsApplication*>(FSlateApplication::Get().GetPlatformApplication().Get()) : nullptr;
	}
}
#endif

void RdtTeman::Start()
{
#if PLATFORM_WINDOWS
	FWindowsApplication* Application = Listener ? nullptr : FindApplication();
	if (!Application || GIsEditor)
	{
		return;
	}
	Listener = MakeUnique<FListener>();
	Application->AddMessageHandler(*Listener);
	// Cuma terdengar selama jendela permainannya di depan. Pesan tombol yang biasa tetap datang.
	RAWINPUTDEVICE Board = {0x01, 0x06, 0, nullptr};
	if (!RegisterRawInputDevices(&Board, 1, sizeof(Board)))
	{
		UE_LOG(LogRdt, Warning, TEXT("RDT_TEMAN|keyboard tidak bisa dipisah, kode %u"), uint32(GetLastError()));
	}
#endif
}

void RdtTeman::Stop()
{
#if PLATFORM_WINDOWS
	if (Listener)
	{
		if (FWindowsApplication* Application = FindApplication())
		{
			Application->RemoveMessageHandler(*Listener);
		}
		Listener.Reset();
	}
#endif
}
