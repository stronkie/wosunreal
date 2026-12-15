// Stronkie Soft Unreal Kit - Player controller: reads the input early in every frame
// (so the camera never lags a frame behind) and shows / hides the mouse pointer for menus.
// Created By Mark Stronks, Stronkie Soft (c) 2026
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "StronkiePlayerController.generated.h"

UCLASS(Blueprintable)
class STRONKIEKIT_API AStronkiePlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	AStronkiePlayerController();
	virtual void PlayerTick(float DeltaTime) override;
	virtual void BeginPlay() override;

private:
	void ApplyCursor(bool bShow);
	int32 CursorState = -1;
};
