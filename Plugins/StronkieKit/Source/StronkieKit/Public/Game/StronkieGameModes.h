// Stronkie Soft Unreal Kit - the screens of every game, each one a game mode:
//   AStronkieIntroGameMode  the Stronkie Soft intro movie (any key / click / button skips)
//   AStronkieTitleGameMode  title screen: 3D village flyby, menu, hi-scores, medals, options
//   AStronkiePlayGameMode   the game: here the kit test (walk around, collect the coins).
//                           A game makes its own subclass (WoS2: AWoS2GameMode).
// Created By Mark Stronks, Stronkie Soft (c) 2026
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Styling/SlateBrush.h"
#include "StronkieGameModes.generated.h"

class UStronkieSubsystem;
class AStronkieSky;
class AStronkieVillage;
class AStronkieWorldBuilder;
class AStronkieCharacter;
class AStronkiePickup;
class ACameraActor;
class UStronkieIntroPlayer;
class SWidget;

UCLASS(Abstract)
class STRONKIEKIT_API AStronkieGameModeBase : public AGameModeBase
{
	GENERATED_BODY()

public:
	AStronkieGameModeBase();
	virtual void BeginPlay() override;
	virtual void RestartPlayer(AController* NewPlayer) override;

	UStronkieSubsystem* Kit() const;

protected:
	/** Spawns the player(s) that joined before the world was built. Call after building. */
	void SpawnPlayers();
	TArray<TWeakObjectPtr<AController>> WaitingPlayers;
	bool bWorldReady = false;

	/** Spawned for the player (nullptr = no player, e.g. intro / title). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Stronkie") TSubclassOf<AStronkieCharacter> PlayerClass;
	virtual FTransform GetPlayerSpawn() const { return FTransform(FVector(0, 0, 200)); }
	/** Uses the sky / world builder placed in the map, or spawns one. */
	AStronkieSky* FindOrSpawnSky();
	AStronkieWorldBuilder* FindOrSpawnWorld(TSubclassOf<AStronkieWorldBuilder> Class);
	/** Alive System: clouds, birds, leaves, critters (+ ambience and footsteps when bSound). */
	class AStronkieAlive* SpawnAlive(AStronkieWorldBuilder* World, bool bSound);
};

UCLASS()
class STRONKIEKIT_API AStronkieIntroGameMode : public AStronkieGameModeBase
{
	GENERATED_BODY()

public:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	UPROPERTY() TObjectPtr<UStronkieIntroPlayer> Intro;
	bool bDone = false;
};

UCLASS()
class STRONKIEKIT_API AStronkieTitleGameMode : public AStronkieGameModeBase
{
	GENERATED_BODY()

public:
	AStronkieTitleGameMode();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

protected:
	/** The 3D scene behind the title (a game can use its own world builder). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Stronkie") TSubclassOf<AStronkieWorldBuilder> SceneClass;
	virtual void ShowMainMenu();
	void ShowOptions();
	void ShowTitle();

	UPROPERTY() TObjectPtr<ACameraActor> FlyCam;
	UPROPERTY() TObjectPtr<UStronkieIntroPlayer> Intro;
	/** 0 = intro movie, 1 = loading screen, 2 = title menu */
	int32 Phase = 2;
	float PhaseTime = 0.f;
	float Orbit = 0.f;
	int32 MainSelected = 0;
};

UCLASS()
class STRONKIEKIT_API AStronkiePlayGameMode : public AStronkieGameModeBase
{
	GENERATED_BODY()

public:
	AStronkiePlayGameMode();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UFUNCTION(BlueprintCallable, Category = "Stronkie") void AddScore(int32 Points);
	UFUNCTION(BlueprintPure, Category = "Stronkie") int32 GetScore() const { return Score; }
	/** Ends the game: medals, name entry, hi-score table. */
	UFUNCTION(BlueprintCallable, Category = "Stronkie") virtual void FinishGame(bool bWon);

protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Stronkie") TSubclassOf<AStronkieWorldBuilder> WorldClass;
	virtual FTransform GetPlayerSpawn() const override;
	virtual void BuildHud();
	virtual void SpawnPickups();
	virtual void AddCheats();
	void SetMenuPaused(bool bOn);
	void ShowPauseMenu();
	void AfterNameEntry(const FString& Name);
	void ShowEndMenu(int32 Place);

	UFUNCTION() void OnPickup(AStronkiePickup* Pickup);

	UPROPERTY() TObjectPtr<AStronkieWorldBuilder> Scene;
	TArray<TWeakObjectPtr<AStronkiePickup>> Pickups;
	int32 Score = 0;
	int32 Coins = 0, CoinsTotal = 0;
	float PlayTime = 0.f, HintTime = 10.f;
	bool bPaused = false, bFinished = false;
	/** Loading screen stays until the level's shaders are compiled (no first-time stutter). */
	bool bWaitShaders = false;
	float ShaderWait = 0.f;
};
