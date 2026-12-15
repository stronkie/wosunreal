// Stronkie Soft Unreal Kit - DEV menu. Always CTRL + ALT + D, in every Stronkie Soft Unreal game.
// Turns DEV mode on (red DEV top right; hi-scores and medals are not saved) and opens the cheat
// menu. Games add their own cheats with AddCheat (C++) or Add Cheat Event (Blueprint).
// Created By Mark Stronks, Stronkie Soft (c) 2026
#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "StronkieDevMenu.generated.h"

class UStronkieSubsystem;
class SWidget;

DECLARE_DYNAMIC_DELEGATE(FStronkieCheatEvent);

UCLASS(BlueprintType)
class STRONKIEKIT_API UStronkieDevMenu : public UObject
{
	GENERATED_BODY()

public:
	void Init(UStronkieSubsystem* InKit);

	UFUNCTION(BlueprintCallable, Category = "Stronkie|Dev") void Toggle();
	UFUNCTION(BlueprintCallable, Category = "Stronkie|Dev") void Open();
	UFUNCTION(BlueprintCallable, Category = "Stronkie|Dev") void Close();
	UFUNCTION(BlueprintPure, Category = "Stronkie|Dev") bool IsOpen() const { return bOpen; }

	/** Adds a cheat for this level (cleared when a new level/screen starts). */
	void AddCheat(const FString& Name, TFunction<void()> Run, TFunction<FString()> State = nullptr);
	UFUNCTION(BlueprintCallable, Category = "Stronkie|Dev") void AddCheatEvent(const FString& Name, FStronkieCheatEvent Event);
	void ClearGameCheats();

	// built-in cheats (the player character reads these)
	UPROPERTY(BlueprintReadWrite, Category = "Stronkie|Dev") bool bGodMode = false;
	UPROPERTY(BlueprintReadWrite, Category = "Stronkie|Dev") bool bFlyMode = false;
	UPROPERTY(BlueprintReadWrite, Category = "Stronkie|Dev") bool bSuperSpeed = false;
	UPROPERTY(BlueprintReadWrite, Category = "Stronkie|Dev") bool bShowFps = false;
	UPROPERTY(BlueprintReadWrite, Category = "Stronkie|Dev") float GameSpeed = 1.f;

private:
	void Rebuild();

	struct FCheat
	{
		FString Name;
		TFunction<void()> Run;
		TFunction<FString()> State;
	};
	TArray<FCheat> GameCheats;
	TArray<FStronkieCheatEvent> BlueprintEvents;   // Blueprint cheats (they hold weak references)
	TWeakObjectPtr<UStronkieSubsystem> Kit;
	bool bOpen = false;
	bool bPausedByMe = false;
	int32 LastSelected = 0;
	TSharedPtr<class SStronkieMenu> Menu;
};
