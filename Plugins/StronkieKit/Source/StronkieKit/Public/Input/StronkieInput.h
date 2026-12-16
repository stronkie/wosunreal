// Stronkie Soft Unreal Kit - Input.
// One place that reads keyboard + mouse, gamepad (XInput) and classic joysticks
// (Competition Pro USB, Speedlink, any DirectInput stick via Windows winmm) and turns
// them into the same simple state for every game: Move, Look, Jump, Action, Run ...
// Created By Mark Stronks, Stronkie Soft (c) 2026
#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "InputCoreTypes.h"
#include "StronkieInput.generated.h"

class APlayerController;

USTRUCT(BlueprintType)
struct FStronkieInputState
{
	GENERATED_BODY()

	/** X = right, Y = forward, -1..1 (WASD / arrows, left stick, joystick). */
	UPROPERTY(BlueprintReadOnly, Category = "Input") FVector2D Move = FVector2D::ZeroVector;
	/** Degrees to turn this frame: X = yaw, Y = pitch (up = positive). Mouse + right stick. */
	UPROPERTY(BlueprintReadOnly, Category = "Input") FVector2D Look = FVector2D::ZeroVector;
	UPROPERTY(BlueprintReadOnly, Category = "Input") bool bLookFromMouse = false;

	// held
	UPROPERTY(BlueprintReadOnly, Category = "Input") bool bJumpHeld = false;
	UPROPERTY(BlueprintReadOnly, Category = "Input") bool bRunHeld = false;
	UPROPERTY(BlueprintReadOnly, Category = "Input") bool bDownHeld = false;   // C / CTRL / B: crouch, fly down

	// pressed this frame
	UPROPERTY(BlueprintReadOnly, Category = "Input") bool bJump = false;      // SPACE, pad A, joystick fire 1
	UPROPERTY(BlueprintReadOnly, Category = "Input") bool bAction = false;    // RIGHT MOUSE, E, pad X, joystick fire 2
	UPROPERTY(BlueprintReadOnly, Category = "Input") bool bFire = false;      // LEFT MOUSE, pad RT
	UPROPERTY(BlueprintReadOnly, Category = "Input") bool bPause = false;     // ESC, P, pad START
	UPROPERTY(BlueprintReadOnly, Category = "Input") bool bCamera = false;    // V, pad right stick click
	UPROPERTY(BlueprintReadOnly, Category = "Input") bool bConfirm = false;   // ENTER, SPACE, pad A, joystick fire
	UPROPERTY(BlueprintReadOnly, Category = "Input") bool bBack = false;      // ESC, BACKSPACE, pad B
	UPROPERTY(BlueprintReadOnly, Category = "Input") bool bAny = false;       // any key / button / click
	// menu steps (with key repeat)
	UPROPERTY(BlueprintReadOnly, Category = "Input") bool bMenuUp = false;
	UPROPERTY(BlueprintReadOnly, Category = "Input") bool bMenuDown = false;
	UPROPERTY(BlueprintReadOnly, Category = "Input") bool bMenuLeft = false;
	UPROPERTY(BlueprintReadOnly, Category = "Input") bool bMenuRight = false;

	/** Which device was used last: 0 keyboard/mouse, 1 gamepad, 2 joystick. */
	UPROPERTY(BlueprintReadOnly, Category = "Input") int32 LastDevice = 0;
};

UCLASS(BlueprintType)
class STRONKIEKIT_API UStronkieInput : public UObject
{
	GENERATED_BODY()

public:
	/** Called once per frame by the kit. */
	void Update(APlayerController* PC, float DeltaTime);

	UFUNCTION(BlueprintPure, Category = "Stronkie|Input") FStronkieInputState GetState() const { return State; }
	/** Key held now (works for any key, also mouse buttons and pad buttons). */
	UFUNCTION(BlueprintPure, Category = "Stronkie|Input") bool IsDown(const FKey& Key) const;
	/** Key went down this frame. */
	UFUNCTION(BlueprintPure, Category = "Stronkie|Input") bool WasPressed(const FKey& Key) const;
	/** Letter / digit typed this frame (A-Z, 0-9, space), for name entry. Empty if none. */
	UFUNCTION(BlueprintPure, Category = "Stronkie|Input") FString TypedChar() const;
	UFUNCTION(BlueprintPure, Category = "Stronkie|Input") bool IsJoystickConnected() const { return JoyId >= 0; }
	/** Clears this frame's presses, so one key press does only one thing. */
	UFUNCTION(BlueprintCallable, Category = "Stronkie|Input") void Consume();

	/** Settings (from the save: Options menu). */
	float MouseSensitivity = 1.f;
	/** Free mouse look measured by the player controller (pointer kept in the middle of the screen, in pixels). */
	bool bUseScreenMouse = false;
	FVector2D ScreenMouseDelta = FVector2D::ZeroVector;
	bool bInvertY = false;

	FStronkieInputState State;

private:
	void PollJoystick(float DeltaTime);

	TWeakObjectPtr<APlayerController> PCWeak;
	TSet<FKey> DownNow, DownBefore;
	TArray<FKey> Watched;
	bool bConsumed = false;

	// classic joystick (winmm)
	int32 JoyId = -1;
	float JoyScanTimer = 0.f;
	FVector2D JoyAxis = FVector2D::ZeroVector;
	uint32 JoyButtons = 0, JoyButtonsBefore = 0;
	int32 JoyRange[4] = { 0, 65535, 0, 65535 };

	int32 LastDevice = 0;

	// menu key repeat
	FIntPoint MenuDir = FIntPoint::ZeroValue;
	float MenuRepeat = 0.f;
};
