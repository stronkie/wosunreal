// Stronkie Soft Unreal Kit - Player controller. See StronkiePlayerController.h
#include "Misc/App.h"
#include "Player/StronkiePlayerController.h"
#include "Core/StronkieSubsystem.h"

AStronkiePlayerController::AStronkiePlayerController()
{
	bShowMouseCursor = false;
}

void AStronkiePlayerController::BeginPlay()
{
	Super::BeginPlay();
	CursorState = -1;
}

void AStronkiePlayerController::ApplyCursor(bool bShow)
{
	const int32 Want = bShow ? 1 : 0;
	if (Want == CursorState) return;
	CursorState = Want;
	bShowMouseCursor = bShow;
	if (bShow)
	{
		FInputModeGameAndUI Mode;
		Mode.SetHideCursorDuringCapture(false);
		Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		SetInputMode(Mode);
	}
	else
	{
		SetInputMode(FInputModeGameOnly());
	}
}

void AStronkiePlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);   // Unreal reads the devices here
	if (UStronkieSubsystem* Kit = UStronkieSubsystem::Get(this))
	{
		Kit->UpdateInput(this, FApp::GetDeltaTime());
		ApplyCursor(Kit->WantsCursor());
	}
}
