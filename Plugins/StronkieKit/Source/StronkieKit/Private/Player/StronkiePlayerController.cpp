// Stronkie Soft Unreal Kit - Player controller. See StronkiePlayerController.h
#include "Player/StronkiePlayerController.h"
#include "Misc/App.h"
#include "Core/StronkieSubsystem.h"
#include "Input/StronkieInput.h"
#include "Engine/LocalPlayer.h"
#include "Engine/GameViewportClient.h"
#include "UnrealClient.h"

AStronkiePlayerController::AStronkiePlayerController()
{
	bShowMouseCursor = false;
}

void AStronkiePlayerController::BeginPlay()
{
	Super::BeginPlay();
	CursorState = -1;
}

void AStronkiePlayerController::ApplyCursor(int32 Want)
{
	if (Want == CursorState) return;
	CursorState = Want;
	bShowMouseCursor = Want == 1;
	if (Want == 1)
	{
		FInputModeGameAndUI Mode;
		Mode.SetHideCursorDuringCapture(false);
		Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		SetInputMode(Mode);
	}
	else if (Want == 2)
	{
		// free look: the (hidden) pointer stays in the middle of the screen, every move of the mouse turns the camera
		FInputModeGameAndUI Mode;
		Mode.SetHideCursorDuringCapture(true);
		Mode.SetLockMouseToViewportBehavior(EMouseLockMode::LockAlways);
		SetInputMode(Mode);
		FreeLookSkip = 2;
	}
	else
	{
		SetInputMode(FInputModeGameOnly());
	}
}

FVector2D AStronkiePlayerController::FreeLookMouse(bool bOn)
{
	if (!bOn) return FVector2D::ZeroVector;
	ULocalPlayer* LP = GetLocalPlayer();
	if (!LP || !LP->ViewportClient || !LP->ViewportClient->Viewport || !LP->ViewportClient->Viewport->HasFocus()) { FreeLookSkip = 2; return FVector2D::ZeroVector; }
	int32 VX = 0, VY = 0;
	GetViewportSize(VX, VY);
	if (VX <= 0 || VY <= 0) return FVector2D::ZeroVector;
	const FVector2D Center(VX / 2, VY / 2);
	float MX = 0.f, MY = 0.f;
	FVector2D D = FVector2D::ZeroVector;
	if (GetMousePosition(MX, MY) && FreeLookSkip <= 0) D = FVector2D(MX, MY) - Center;
	if (FreeLookSkip > 0) --FreeLookSkip;
	SetMouseLocation((int32)Center.X, (int32)Center.Y);
	if (D.Size() > VX * 0.4f) D = FVector2D::ZeroVector;   // a jump (window moved, alt-tab): ignore
	return D;
}

void AStronkiePlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);   // Unreal reads the devices here
	if (UStronkieSubsystem* Kit = UStronkieSubsystem::Get(this))
	{
		const bool bFreeLook = Kit->bAdventureCursor && Kit->bAdventureFreeLook && !Kit->WantsCursor();
		UStronkieInput* In = Kit->GetInput();
		In->bUseScreenMouse = bFreeLook;
		In->ScreenMouseDelta = FreeLookMouse(bFreeLook && CursorState == 2);
		Kit->UpdateInput(this, FApp::GetDeltaTime());
		ApplyCursor(Kit->WantsCursor() ? 1 : (bFreeLook ? 2 : 0));
	}
}
