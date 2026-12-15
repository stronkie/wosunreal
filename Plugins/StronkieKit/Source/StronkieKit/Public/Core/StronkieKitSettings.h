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

	/** The game's maps (Content/Maps). If a map is missing, the engine's empty map is used and
	 *  the kit builds the world in code, so the game always runs. */
	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Flow") FString IntroMap = TEXT("/Game/Maps/Intro");
	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Flow") FString TitleMap = TEXT("/Game/Maps/Title");
	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Flow") FString PlayMap = TEXT("/Game/Maps/Village");
	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Flow") FString GameMap = TEXT("/Engine/Maps/Entry");
	/** Game mode that runs when the player picks START on the title screen. */
	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Flow") FString PlayGameMode = TEXT("/Script/StronkieKit.StronkiePlayGameMode");
	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Flow") FString TitleGameMode = TEXT("/Script/StronkieKit.StronkieTitleGameMode");

	/** Loading screen picture (Content/StronkieData/Art), shown while screens change. Empty = black. */
	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Flow") FString LoadingScreen = TEXT("loading_screen.jpg");

	/** Files in Content/StronkieData/Music (ProTracker .mod). */
	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Music") FString TitleMusic = TEXT("title.mod");
	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Music") FString GameMusic = TEXT("village.mod");

	/** The player: Unreal's smooth Manny (Third Person template) with walk / run / jump animations.
	 *  OPEN_IN_UNREAL.bat copies him from your Unreal install into Content/Characters. */
	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Player") FString PlayerMesh = TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple");
	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Player") FString PlayerAnim = TEXT("/Game/Characters/Mannequins/Anims/Unarmed/ABP_Unarmed.ABP_Unarmed_C");
	/** Colour per material slot of the player (Manny: 0 = main body, 1 = joints / second part). */
	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Player") TArray<FLinearColor> PlayerColors;

	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Records") TArray<FStronkieMedalDef> Medals;
	/** Dusk instead of midday: low warm sun, purple-pink sky, soft fog. */
	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Flow") bool bDuskSky = false;
	/** World shown behind the title screen (empty = the kit's test village). */
	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Flow") FSoftClassPath TitleWorldClass;
	/** Story game (adventure): title shows NEW GAME + CONTINUE instead of START GAME. */
	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Flow") bool bStoryGame = false;
	/** Show HI-SCORES on the title screen (off for adventures). */
	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Records") bool bHiScores = true;
	/** Name of the main hi-score table. */
	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "Records") FString MainScoreTable = TEXT("main");

	virtual FName GetCategoryName() const override { return TEXT("Game"); }
};
