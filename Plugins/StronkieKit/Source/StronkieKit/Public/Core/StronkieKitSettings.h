// Stronkie Soft Unreal Kit - per-game settings (Project Settings > Game > Stronkie Kit,
// stored in Config/DefaultGame.ini under [/Script/StronkieKit.StronkieKitSettings]).
// Created By Mark Stronks, Stronkie Soft (c) 2026
#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "StronkieKitSettings.generated.h"

/** A medal the player can earn. */
USTRUCT(BlueprintType)
struct FStronkieMedalDef
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Medal") FString Id;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Medal") FString Name;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Medal") FString Description;
};

UCLASS(config = Game, defaultconfig, meta = (DisplayName = "Stronkie Kit"))
class STRONKIEKIT_API UStronkieKitSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	/** Shown on the title screen, manual and box. */
	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Game") FString GameTitle = TEXT("Stronkie Soft Game");
	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Game") FString Subtitle;
	/** The game's own itch page. */
	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Game") FString ItchUrl = TEXT("https://stronkie.itch.io/");
	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Game") FString DiscordUrl = TEXT("https://discord.gg/agn4aWZum");

	/** Map every screen is loaded in (the kit builds the world in code). */
	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Flow") FString GameMap = TEXT("/Engine/Maps/Entry");
	/** Game mode that runs when the player picks START on the title screen. */
	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Flow") FString PlayGameMode = TEXT("/Script/StronkieKit.StronkiePlayGameMode");
	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Flow") FString TitleGameMode = TEXT("/Script/StronkieKit.StronkieTitleGameMode");

	/** Loading screen picture (Content/StronkieData/Art), shown while screens change. Empty = black. */
	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Flow") FString LoadingScreen = TEXT("loading_screen.jpg");

	/** Files in Content/StronkieData/Music (ProTracker .mod). */
	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Music") FString TitleMusic = TEXT("title.mod");
	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Music") FString GameMusic = TEXT("village.mod");

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Records") TArray<FStronkieMedalDef> Medals;
	/** Name of the main hi-score table. */
	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Records") FString MainScoreTable = TEXT("main");

	virtual FName GetCategoryName() const override { return TEXT("Game"); }
};
