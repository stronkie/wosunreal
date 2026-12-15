// Stronkie Soft Unreal Kit - Save.
// Hi-scores, progress, medals and options in one Unreal SaveGame slot, and the same data
// as readable JSON next to it (Saved/StronkieSave/<Game>.json) - easy to check or back up.
// Created By Mark Stronks, Stronkie Soft (c) 2026
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "StronkieSaveGame.generated.h"

USTRUCT(BlueprintType)
struct FStronkieScore
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Score") FString Name;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Score") int32 Score = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Score") FString Date;
};

USTRUCT(BlueprintType)
struct FStronkieScoreTable
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Score") TArray<FStronkieScore> Scores;
};

USTRUCT(BlueprintType)
struct FStronkieOptions
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Options") float MusicVolume = 0.8f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Options") float SfxVolume = 1.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Options") float MouseSensitivity = 1.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Options") bool bInvertY = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Options") bool bFullscreen = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Options") bool bThirdPerson = true;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Options") FString LastName = TEXT("STRONKIE");
};

USTRUCT(BlueprintType)
struct FStronkieSaveData
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Save") int32 SaveVersion = 1;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Save") FString Game;
	/** Hi-score tables by name ("main", "level2" ...), best first. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Save") TMap<FString, FStronkieScoreTable> HiScores;
	/** Any progress number by name ("chapter", "coins_total", "door_open" ...). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Save") TMap<FString, int32> Progress;
	/** Ids of medals earned, with the date. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Save") TMap<FString, FString> Medals;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Save") FStronkieOptions Options;
	/** Adventure: items the player carries (ids). Story flags/choices are in Progress as "story.<flag>". */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Save") TArray<FString> Inventory;
	/** Adventure: where the player was (spot name) - CONTINUE starts there. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Save") FString StorySpot;
	/** Adventure: the exact place the player was standing (safe ground), for CONTINUE. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Save") bool bHasPlayerPos = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Save") FVector PlayerPos = FVector::ZeroVector;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Save") float PlayerYaw = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Save") int32 PlayerChapter = 0;
};

UCLASS()
class STRONKIEKIT_API UStronkieSaveGame : public USaveGame
{
	GENERATED_BODY()
public:
	UPROPERTY() FStronkieSaveData Data;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FStronkieMedalEvent, const FString&, MedalId);

/** The save manager (one per game, from UStronkieSubsystem::GetSave). */
UCLASS(BlueprintType)
class STRONKIEKIT_API UStronkieSave : public UObject
{
	GENERATED_BODY()

public:
	static constexpr int32 TableSize = 10;

	void Load();
	UFUNCTION(BlueprintCallable, Category = "Stronkie|Save") void Save();
	/** Wipes everything except the options. */
	UFUNCTION(BlueprintCallable, Category = "Stronkie|Save") void ResetAll();

	// --- hi-scores
	UFUNCTION(BlueprintPure, Category = "Stronkie|Save") bool IsHighScore(const FString& Table, int32 Score) const;
	/** Adds a score; returns its place (1-10) or 0 when it did not make the table (or in DEV mode). */
	UFUNCTION(BlueprintCallable, Category = "Stronkie|Save") int32 SubmitScore(const FString& Table, const FString& Name, int32 Score);
	UFUNCTION(BlueprintPure, Category = "Stronkie|Save") TArray<FStronkieScore> GetScores(const FString& Table) const;

	// --- progress
	UFUNCTION(BlueprintCallable, Category = "Stronkie|Save") void SetProgress(const FString& Key, int32 Value, bool bSaveNow = true);
	UFUNCTION(BlueprintPure, Category = "Stronkie|Save") int32 GetProgress(const FString& Key, int32 DefaultValue = 0) const;

	// --- medals
	/** Returns true when it is a new medal (shows "MEDAL!" and saves). Not in DEV mode. */
	UFUNCTION(BlueprintCallable, Category = "Stronkie|Save") bool AwardMedal(const FString& Id);
	UFUNCTION(BlueprintPure, Category = "Stronkie|Save") bool HasMedal(const FString& Id) const;
	UFUNCTION(BlueprintPure, Category = "Stronkie|Save") int32 MedalCount() const { return Data.Medals.Num(); }
	UPROPERTY(BlueprintAssignable, Category = "Stronkie|Save") FStronkieMedalEvent OnMedal;

	UFUNCTION(BlueprintPure, Category = "Stronkie|Save") FString JsonPath() const;

	UPROPERTY(BlueprintReadWrite, Category = "Stronkie|Save") FStronkieSaveData Data;

	/** Set by the kit: records are not saved while DEV mode is on. */
	bool bBlockRecords = false;
	/** Set by the kit for "MEDAL!" pop-ups. */
	TFunction<void(const FString& Text)> OnNotify;

private:
	void SeedTable(const FString& Table);
	FString SlotName() const;
};
