// Stronkie Soft Unreal Kit - Input. See StronkieInput.h
#include "Input/StronkieInput.h"
#include "GameFramework/PlayerController.h"

#if PLATFORM_WINDOWS
#include "Windows/AllowWindowsPlatformTypes.h"
#include <windows.h>
#include <mmsystem.h>
#include "Windows/HideWindowsPlatformTypes.h"
#endif

namespace
{
	const float StickDead = 0.22f;

	float DeadZone(float V)
	{
		const float A = FMath::Abs(V);
		if (A < StickDead) return 0.f;
		return FMath::Sign(V) * FMath::Min(1.f, (A - StickDead) / (1.f - StickDead));
	}
}

bool UStronkieInput::IsDown(const FKey& Key) const
{
	if (DownNow.Contains(Key)) return true;
	const APlayerController* PC = PCWeak.Get();
	return PC && PC->IsInputKeyDown(Key);
}

bool UStronkieInput::WasPressed(const FKey& Key) const
{
	if (bConsumed) return false;
	return DownNow.Contains(Key) && !DownBefore.Contains(Key);
}

FString UStronkieInput::TypedChar() const
{
	if (bConsumed) return FString();
	static const TCHAR* Letters = TEXT("ABCDEFGHIJKLMNOPQRSTUVWXYZ");
	for (int32 i = 0; i < 26; ++i)
	{
		const FKey K(FName(*FString::Chr(Letters[i])));
		if (WasPressed(K)) return FString::Chr(Letters[i]);
	}
	static const FKey Digits[10] = { EKeys::Zero, EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four,
		EKeys::Five, EKeys::Six, EKeys::Seven, EKeys::Eight, EKeys::Nine };
	static const FKey Pad[10] = { EKeys::NumPadZero, EKeys::NumPadOne, EKeys::NumPadTwo, EKeys::NumPadThree, EKeys::NumPadFour,
		EKeys::NumPadFive, EKeys::NumPadSix, EKeys::NumPadSeven, EKeys::NumPadEight, EKeys::NumPadNine };
	for (int32 i = 0; i < 10; ++i)
		if (WasPressed(Digits[i]) || WasPressed(Pad[i])) return FString::FromInt(i);
	return FString();
}

void UStronkieInput::Consume()
{
	bConsumed = true;
	State.bJump = State.bAction = State.bFire = State.bPause = State.bCamera = false;
	State.bConfirm = State.bBack = State.bAny = false;
	State.bMenuUp = State.bMenuDown = State.bMenuLeft = State.bMenuRight = false;
}

void UStronkieInput::PollJoystick(float DeltaTime)
{
#if PLATFORM_WINDOWS
	JoyButtonsBefore = JoyButtons;
	JoyScanTimer -= DeltaTime;
	if (JoyId < 0 && JoyScanTimer <= 0.f)
	{
		JoyScanTimer = 2.f; // look for a stick every 2 seconds (scanning is slow)
		const UINT Num = FMath::Min<UINT>(joyGetNumDevs(), 16);
		for (UINT i = 0; i < Num; ++i)
		{
			JOYINFOEX Info = {};
			Info.dwSize = sizeof(Info);
			Info.dwFlags = JOY_RETURNALL;
			if (joyGetPosEx(i, &Info) == JOYERR_NOERROR)
			{
				JOYCAPS Caps = {};
				if (joyGetDevCaps(i, &Caps, sizeof(Caps)) == JOYERR_NOERROR)
				{
					JoyRange[0] = Caps.wXmin; JoyRange[1] = Caps.wXmax;
					JoyRange[2] = Caps.wYmin; JoyRange[3] = Caps.wYmax;
				}
				JoyId = (int32)i;
				break;
			}
		}
	}
	if (JoyId >= 0)
	{
		JOYINFOEX Info = {};
		Info.dwSize = sizeof(Info);
		Info.dwFlags = JOY_RETURNALL;
		if (joyGetPosEx((UINT)JoyId, &Info) != JOYERR_NOERROR)
		{
			JoyId = -1; JoyAxis = FVector2D::ZeroVector; JoyButtons = 0;
			return;
		}
		auto Norm = [](int32 V, int32 Lo, int32 Hi)
		{
			if (Hi <= Lo) return 0.f;
			return ((float)(V - Lo) / (float)(Hi - Lo)) * 2.f - 1.f;
		};
		JoyAxis.X = DeadZone(Norm((int32)Info.dwXpos, JoyRange[0], JoyRange[1]));
		JoyAxis.Y = -DeadZone(Norm((int32)Info.dwYpos, JoyRange[2], JoyRange[3]));  // up = forward
		JoyButtons = (uint32)Info.dwButtons;
	}
#else
	JoyButtonsBefore = JoyButtons;
#endif
}

void UStronkieInput::Update(APlayerController* PC, float DeltaTime)
{
	PCWeak = PC;
	bConsumed = false;
	State = FStronkieInputState();

	if (Watched.Num() == 0)
	{
		Watched = {
			EKeys::W, EKeys::A, EKeys::S, EKeys::D, EKeys::Up, EKeys::Down, EKeys::Left, EKeys::Right,
			EKeys::SpaceBar, EKeys::Enter, EKeys::Escape, EKeys::BackSpace, EKeys::E, EKeys::P, EKeys::V, EKeys::C,
			EKeys::LeftShift, EKeys::RightShift, EKeys::LeftControl, EKeys::RightControl, EKeys::LeftAlt, EKeys::RightAlt,
			EKeys::F11, EKeys::F12, EKeys::Tab,
			EKeys::LeftMouseButton, EKeys::RightMouseButton, EKeys::MiddleMouseButton,
			EKeys::Gamepad_FaceButton_Bottom, EKeys::Gamepad_FaceButton_Right, EKeys::Gamepad_FaceButton_Left,
			EKeys::Gamepad_FaceButton_Top, EKeys::Gamepad_Special_Right, EKeys::Gamepad_Special_Left,
			EKeys::Gamepad_DPad_Up, EKeys::Gamepad_DPad_Down, EKeys::Gamepad_DPad_Left, EKeys::Gamepad_DPad_Right,
			EKeys::Gamepad_LeftShoulder, EKeys::Gamepad_RightShoulder, EKeys::Gamepad_LeftThumbstick,
			EKeys::Gamepad_RightThumbstick, EKeys::Gamepad_RightTrigger, EKeys::Gamepad_LeftTrigger,
			EKeys::Zero, EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five, EKeys::Six,
			EKeys::Seven, EKeys::Eight, EKeys::Nine };
		static const TCHAR* Letters = TEXT("ABCDEFGHIJKLMNOPQRSTUVWXYZ");
		for (int32 i = 0; i < 26; ++i) Watched.AddUnique(FKey(FName(*FString::Chr(Letters[i]))));
		Watched.Append({ EKeys::NumPadZero, EKeys::NumPadOne, EKeys::NumPadTwo, EKeys::NumPadThree, EKeys::NumPadFour,
			EKeys::NumPadFive, EKeys::NumPadSix, EKeys::NumPadSeven, EKeys::NumPadEight, EKeys::NumPadNine });
	}

	DownBefore = DownNow;
	DownNow.Reset();
	if (PC)
	{
		for (const FKey& K : Watched)
			if (PC->IsInputKeyDown(K)) DownNow.Add(K);
	}
	PollJoystick(DeltaTime);

	auto Pressed = [this](const FKey& K) { return DownNow.Contains(K) && !DownBefore.Contains(K); };
	auto Held = [this](const FKey& K) { return DownNow.Contains(K); };
	auto JoyPressed = [this](uint32 Mask) { return (JoyButtons & Mask) && !(JoyButtonsBefore & Mask); };

	// ---- move
	FVector2D Keys(0, 0);
	if (Held(EKeys::W) || Held(EKeys::Up)) Keys.Y += 1;
	if (Held(EKeys::S) || Held(EKeys::Down)) Keys.Y -= 1;
	if (Held(EKeys::D) || Held(EKeys::Right)) Keys.X += 1;
	if (Held(EKeys::A) || Held(EKeys::Left)) Keys.X -= 1;
	FVector2D Pad(0, 0);
	if (PC)
	{
		Pad.X = DeadZone(PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftX));
		Pad.Y = DeadZone(PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftY));
	}
	if (Held(EKeys::Gamepad_DPad_Up)) Pad.Y = 1;
	if (Held(EKeys::Gamepad_DPad_Down)) Pad.Y = -1;
	if (Held(EKeys::Gamepad_DPad_Right)) Pad.X = 1;
	if (Held(EKeys::Gamepad_DPad_Left)) Pad.X = -1;
	FVector2D M = Keys + Pad + JoyAxis;
	if (M.SizeSquared() > 1.f) M.Normalize();
	State.Move = M;

	// ---- look
	float MX = 0.f, MY = 0.f;
	if (bUseScreenMouse) { MX = ScreenMouseDelta.X * 0.8f; MY = -ScreenMouseDelta.Y * 0.8f; }   // screen Y goes down
	else if (PC) PC->GetInputMouseDelta(MX, MY);
	FVector2D L(MX * 0.15f * MouseSensitivity, MY * 0.15f * MouseSensitivity);
	State.bLookFromMouse = !FMath::IsNearlyZero(MX) || !FMath::IsNearlyZero(MY);
	if (PC)
	{
		const float RX = DeadZone(PC->GetInputAnalogKeyState(EKeys::Gamepad_RightX));
		const float RY = DeadZone(PC->GetInputAnalogKeyState(EKeys::Gamepad_RightY));
		L.X += RX * FMath::Abs(RX) * 170.f * DeltaTime;   // curved: fine aiming, fast turns
		L.Y += RY * FMath::Abs(RY) * 120.f * DeltaTime;
	}
	if (bInvertY) L.Y = -L.Y;
	State.Look = L;

	// ---- buttons (joystick: button 1 = fire, button 2 = second fire)
	State.bJumpHeld = Held(EKeys::SpaceBar) || Held(EKeys::Gamepad_FaceButton_Bottom) || (JoyButtons & 1u) != 0;
	State.bRunHeld = Held(EKeys::LeftShift) || Held(EKeys::RightShift) || Held(EKeys::Gamepad_LeftThumbstick)
		|| Held(EKeys::Gamepad_LeftTrigger) || (JoyButtons & 4u) != 0;
	State.bDownHeld = Held(EKeys::C) || Held(EKeys::Gamepad_FaceButton_Right);

	State.bJump = Pressed(EKeys::SpaceBar) || Pressed(EKeys::Gamepad_FaceButton_Bottom) || JoyPressed(1);
	State.bAction = Pressed(EKeys::RightMouseButton) || Pressed(EKeys::E) || Pressed(EKeys::Gamepad_FaceButton_Left) || JoyPressed(2);
	State.bFire = Pressed(EKeys::LeftMouseButton) || Pressed(EKeys::Gamepad_RightTrigger);
	State.bPause = Pressed(EKeys::Escape) || Pressed(EKeys::P) || Pressed(EKeys::Gamepad_Special_Right) || JoyPressed(8);
	State.bCamera = Pressed(EKeys::V) || Pressed(EKeys::Gamepad_RightThumbstick);
	State.bConfirm = Pressed(EKeys::Enter) || Pressed(EKeys::SpaceBar) || Pressed(EKeys::Gamepad_FaceButton_Bottom) || JoyPressed(1);
	State.bBack = Pressed(EKeys::Escape) || Pressed(EKeys::BackSpace) || Pressed(EKeys::Gamepad_FaceButton_Right) || JoyPressed(2);

	State.bAny = State.bConfirm || State.bBack || State.bAction || State.bFire || JoyPressed(0xFFFFFFFFu);
	for (const FKey& K : Watched) if (!State.bAny && Pressed(K)) State.bAny = true;

	// last used device (for on-screen hints)
	if (!Keys.IsZero() || State.bLookFromMouse || Held(EKeys::SpaceBar) || Held(EKeys::Enter)) LastDevice = 0;
	if (!Pad.IsZero() || Held(EKeys::Gamepad_FaceButton_Bottom)) LastDevice = 1;
	if (!JoyAxis.IsZero() || JoyButtons) LastDevice = 2;
	State.LastDevice = LastDevice;

	// ---- menu steps with repeat (first step at once, then after 0.4 s every 0.12 s)
	FIntPoint Dir(0, 0);
	if (M.Y > 0.5f) Dir.Y = -1; else if (M.Y < -0.5f) Dir.Y = 1;
	if (M.X > 0.5f) Dir.X = 1; else if (M.X < -0.5f) Dir.X = -1;
	bool bStep = false;
	if (Dir != MenuDir) { MenuDir = Dir; MenuRepeat = 0.4f; bStep = Dir != FIntPoint::ZeroValue; }
	else if (Dir != FIntPoint::ZeroValue)
	{
		MenuRepeat -= DeltaTime;
		if (MenuRepeat <= 0.f) { MenuRepeat = 0.12f; bStep = true; }
	}
	if (bStep)
	{
		State.bMenuUp = Dir.Y < 0; State.bMenuDown = Dir.Y > 0;
		State.bMenuLeft = Dir.X < 0; State.bMenuRight = Dir.X > 0;
	}
}
