// Stronkie Soft Unreal Kit - UI manager.
// One layer stack on the game screen that lives through level changes:
//   screen (title, menus) < HUD < messages < DEV menu < fade to black < DEV badge / FPS
// Created By Mark Stronks, Stronkie Soft (c) 2026
#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Widgets/SWidget.h"
#include "Styling/SlateBrush.h"
#include "StronkieUI.generated.h"

class UStronkieSubsystem;
class UGameViewportClient;
class SOverlay;
class SBox;
class SVerticalBox;
class UTexture2D;

UCLASS(BlueprintType)
class STRONKIEKIT_API UStronkieUI : public UObject
{
	GENERATED_BODY()

public:
	void Init(UStronkieSubsystem* InKit);
	void AttachToViewport(UGameViewportClient* Viewport);
	void Detach();
	void Tick(float DeltaTime);

	/** Main screen layer (title, menus, name entry). Focus = the widget that gets the keys. */
	void SetScreen(TSharedPtr<SWidget> Content, TSharedPtr<SWidget> Focus = nullptr, bool bWantsCursor = true);
	UFUNCTION(BlueprintCallable, Category = "Stronkie|UI") void ClearScreen();
	void SetHud(TSharedPtr<SWidget> Content);
	void SetDevLayer(TSharedPtr<SWidget> Content, TSharedPtr<SWidget> Focus);
	bool HasScreen() const { return ScreenFocus.IsValid(); }

	/** True for the one widget that may read the keys right now. */
	bool IsTopWidget(const TSharedRef<SWidget>& Widget) const;
	bool WantsCursor() const;

	/** Message in the middle of the screen ("MEDAL: FIRST COIN"). */
	UFUNCTION(BlueprintCallable, Category = "Stronkie|UI") void ShowMessage(const FString& Text, FLinearColor Color, float Seconds = 2.5f);
	UFUNCTION(BlueprintCallable, Category = "Stronkie|UI") void FadeTo(float Alpha, float Seconds);
	UFUNCTION(BlueprintPure, Category = "Stronkie|UI") float GetFade() const { return Fade; }
	/** Fade to the loading screen picture instead of black (screen changes). */
	void SetLoading(bool bOn) { bLoading = bOn; }

private:
	void Build();

	TWeakObjectPtr<UStronkieSubsystem> Kit;
	TWeakObjectPtr<UGameViewportClient> AttachedTo;
	TSharedPtr<SOverlay> Root;
	TSharedPtr<SBox> ScreenSlot, HudSlot, DevSlot;
	TSharedPtr<SVerticalBox> MessageBox;
	TWeakPtr<SWidget> ScreenFocus, DevFocus;
	bool bScreenWantsCursor = false;

	struct FMessage { TSharedPtr<SWidget> Widget; float Time = 0.f; };
	TArray<FMessage> Messages;
	float Fade = 1.f, FadeTarget = 0.f, FadeSpeed = 2.f;
	bool bLoading = false;
	UPROPERTY() TObjectPtr<UTexture2D> LoadingTexture;
	FSlateBrush LoadingBrush;
};
