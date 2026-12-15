// Stronkie Soft Unreal Kit - the kit itself. One per running game (a Game Instance Subsystem).
// From C++:      UStronkieSubsystem* Kit = UStronkieSubsystem::Get(this);
// From Blueprint: "Get Stronkie Kit" node.
// Gives: Audio, Input, Save, DevMenu, UI + version, credit, screen changes, options.
// Created By Mark Stronks, Stronkie Soft (c) 2026
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Tickable.h"
#include "UI/StronkieWidgets.h"
#include "StronkieSubsystem.generated.h"

class UStronkieAudio;
class UStronkieInput;
class UStronkieSave;
class UStronkieDevMenu;
class UStronkieUI;
class APlayerController;

#define STRONKIE_CREDIT TEXT("Created By Mark Stronks, Stronkie Soft")

UCLASS()
class STRONKIEKIT_API UStronkieSubsystem : public UGameInstanceSubsystem, public FTickableGameObject
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "Stronkie", meta = (WorldContext = "WorldContextObject", DisplayName = "Get Stronkie Kit"))
	static UStronkieSubsystem* Get(const UObject* WorldContextObject);

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	// FTickableGameObject
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UStronkieSubsystem, STATGROUP_Tickables); }
	virtual bool IsTickable() const override { return bReady; }
	virtual ETickableTickType GetTickableTickType() const override { return ETickableTickType::Conditional; }
	virtual bool IsTickableWhenPaused() const override { return true; }
	virtual bool IsTickableInEditor() const override { return false; }

	/** Every kit game mode calls this in BeginPlay: sound, UI and input for the new level. */
	void StartWorld(UWorld* World);
	/** Reads the controllers (the kit player controller calls it early in the frame). */
	void UpdateInput(APlayerController* PC, float DeltaTime);

	UFUNCTION(BlueprintPure, Category = "Stronkie") UStronkieAudio* GetAudio() const { return Audio; }
	UFUNCTION(BlueprintPure, Category = "Stronkie") UStronkieInput* GetInput() const { return Input; }
	UFUNCTION(BlueprintPure, Category = "Stronkie") UStronkieSave* GetSave() const { return SaveData; }
	UFUNCTION(BlueprintPure, Category = "Stronkie") UStronkieDevMenu* GetDevMenu() const { return DevMenu; }
	UFUNCTION(BlueprintPure, Category = "Stronkie") UStronkieUI* GetUI() const { return UI; }

	// ---- info
	UFUNCTION(BlueprintPure, Category = "Stronkie") FString GameTitle() const;
	/** "V0.1" or "V0.1 DEMO" (Project Settings > Description > Project Version). */
	UFUNCTION(BlueprintPure, Category = "Stronkie") FString VersionText() const;
	UFUNCTION(BlueprintPure, Category = "Stronkie") FString CreditText() const { return STRONKIE_CREDIT; }
	/** Demo build: started with -demo, or Content/StronkieData/demo.txt exists. */
	UFUNCTION(BlueprintPure, Category = "Stronkie") bool IsDemo() const;
	UFUNCTION(BlueprintCallable, Category = "Stronkie") void OpenItch() const;
	UFUNCTION(BlueprintCallable, Category = "Stronkie") void OpenDiscord() const;

	// ---- DEV mode
	UFUNCTION(BlueprintPure, Category = "Stronkie|Dev") bool IsDevMode() const { return bDevMode; }
	UFUNCTION(BlueprintCallable, Category = "Stronkie|Dev") void SetDevMode(bool bOn);
	float GetFps() const { return Fps; }
	/** Shaders / PSOs still being compiled in the background (0 = ready, no stutter). */
	UFUNCTION(BlueprintPure, Category = "Stronkie") int32 ShadersCompiling() const;

	// ---- screens
	/** Fades to the loading screen and opens a map ("/Game/Maps/Village") with this game mode
	 *  ("/Script/WoS2.WoS2GameMode"). A missing map = the engine's empty map. */
	UFUNCTION(BlueprintCallable, Category = "Stronkie") void GoToScreen(const FString& MapPath, const FString& GameModePath);
	UFUNCTION(BlueprintCallable, Category = "Stronkie") void GoToTitle();
	UFUNCTION(BlueprintCallable, Category = "Stronkie") void StartGame();
	bool IsTopWidget(const TSharedRef<SWidget>& Widget) const;
	/** Set once the intro movie has played in this session. */
	bool bIntroShown = false;
	/** Story games: true = NEW GAME (story starts again), false = CONTINUE. */
	bool bNewGame = true;
	/** Adventure: the mouse pointer stays on screen while playing (point and click). */
	bool bAdventureCursor = false;
	/** Adventure free look: the mouse turns the camera (no pointer); clicks act on what is in the middle of the screen. */
	bool bAdventureFreeLook = false;
	bool WantsCursor() const;

	// ---- options
	UFUNCTION(BlueprintCallable, Category = "Stronkie") void ApplyOptions();
	UFUNCTION(BlueprintCallable, Category = "Stronkie") void ToggleFullscreen();
	UFUNCTION(BlueprintCallable, Category = "Stronkie") void ToggleCamera();
	/** The OPTIONS menu items (title screen + pause menu use the same list). */
	TArray<FStronkieMenuItem> MakeOptionItems(TFunction<void()> OnBack);
	/** Shows the hi-score table; OnClose when the player presses a key. */
	void ShowHiScores(const FString& Table, int32 Highlight, TFunction<void()> OnClose);
	void ShowMedals(TFunction<void()> OnClose);

private:
	UPROPERTY() TObjectPtr<UStronkieAudio> Audio;
	UPROPERTY() TObjectPtr<UStronkieInput> Input;
	UPROPERTY() TObjectPtr<UStronkieSave> SaveData;
	UPROPERTY() TObjectPtr<UStronkieDevMenu> DevMenu;
	UPROPERTY() TObjectPtr<UStronkieUI> UI;

	bool bReady = false;
	bool bDevMode = false;
	float Fps = 60.f;
	uint64 InputFrame = 0;
	FString PendingTravel, PendingMap;
	bool bTravelling = false;
};
