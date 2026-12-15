// Stronkie Soft Unreal Kit - Adventure (point and click), for every story game.
//
// The whole story is DATA: Content/StronkieData/Story/<chapter>.json - items, hotspots, characters,
// dialogue trees, puzzle rules, tributes (easter eggs), areas + music. The game mode below runs it:
//   - click to walk; Walk to / Talk to / Look at / Use (+ item); right click = Look at
//   - inventory bar with item pictures, item + item = combine
//   - dialogue with portraits and choices (mouse, keys, pad, joystick)
//   - story flags, inventory and place are saved at once (SaveGame + JSON); no death, never stuck
//   - TRIBUTE system: optional easter eggs, counted for the "Tribute Hunter" medal
// The world itself (houses, props, spots, groups) is built by the game's AStronkieWorldBuilder.
// Story file format: Tools/KIT_README.md and the WoS2 chapter1.json.
// Created By Mark Stronks, Stronkie Soft (c) 2026
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Game/StronkieGameModes.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "StronkieAdventure.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class UStaticMesh;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class UTexture2D;
class SVerticalBox;
class SHorizontalBox;
struct FSlateBrush;

/** Something you can click on: an object, a door, a character. */
UCLASS(NotPlaceable)
class STRONKIEKIT_API AStronkieHotspot : public AActor
{
	GENERATED_BODY()

public:
	AStronkieHotspot();
	virtual void Tick(float DeltaTime) override;
	void Setup(const FString& InId, const FString& InName, float InRadius, float ClickRadius);
	void SetActive(bool bOn);

	UPROPERTY(VisibleAnywhere, Category = "Stronkie") TObjectPtr<USphereComponent> Click;
	FString Id, DisplayName;
	float Radius = 180.f;
	bool bActive = true;
	bool bHasStand = false;
	FVector StandAt = FVector::ZeroVector;
	/** For characters: the hotspot follows them. */
	TWeakObjectPtr<AActor> Follow;
	float FollowZ = 0.f;
};

/** Look of a plush Stronkie (soft egg-shaped body like the PC version): made of smooth shapes. */
USTRUCT(BlueprintType)
struct FStronkiePlushLook
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plush") float Height = 95.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plush") FLinearColor Body = FLinearColor(0.12f, 0.24f, 0.62f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plush") FLinearColor Belly = FLinearColor(0.42f, 0.58f, 0.86f);
	/** 1 = long twisted Stronkie ears, 2 = bunny ears, 0 = none */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plush") int32 Ears = 1;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plush") FLinearColor EarInner = FLinearColor(0.95f, 0.6f, 0.68f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plush") bool bGoggles = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plush") bool bHat = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plush") FLinearColor HatColor = FLinearColor(0.32f, 0.18f, 0.08f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plush") bool bApron = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plush") FLinearColor ApronColor = FLinearColor(0.4f, 0.22f, 0.1f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plush") bool bScarf = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plush") FLinearColor ScarfColor = FLinearColor(0.95f, 0.45f, 0.08f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plush") bool bStick = false;
	/** Bunny-like head on top of the body (Zooma, the White Rabbit) instead of eyes on the egg. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plush") bool bBunnyHead = false;
	/** Waistcoat patch with a gold button (the White Rabbit). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plush") bool bWaistcoat = false;
	/** Pointy hat + beard (a garden gnome). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plush") bool bGnome = false;
};

/** A plush character (Pip, Bix, Gobbo, Zooma ...): idle bounce, turns to face you, ears can glow. */
UCLASS(Blueprintable)
class STRONKIEKIT_API AStronkiePlush : public AActor
{
	GENERATED_BODY()

public:
	AStronkiePlush();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plush") FStronkiePlushLook Look;
	UFUNCTION(BlueprintCallable, Category = "Plush") void SetGlow(bool bOn);
	void FaceTowards(const FVector& Where) { FaceTarget = Where; bFace = true; }
	void Build();

private:
	UStaticMeshComponent* Part(int32 Shape, const FVector& Loc, const FVector& Size, const FLinearColor& Col, const FRotator& Rot = FRotator::ZeroRotator, bool bEar = false);
	UPROPERTY() TObjectPtr<USceneComponent> Root;
	UPROPERTY() TObjectPtr<USceneComponent> BodyPivot;
	UPROPERTY() TArray<TObjectPtr<UStaticMesh>> Meshes;
	UPROPERTY() TObjectPtr<UMaterialInterface> Mat;
	UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> EarMats;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Parts;
	float T = 0.f;
	bool bFace = false, bGlow = false, bBuilt = false;
	FVector FaceTarget = FVector::ZeroVector;
};

/** The adventure: runs a story file on top of the kit's play mode (pause, options, DEV menu, saves). */
UCLASS()
class STRONKIEKIT_API AStronkieAdventureGameMode : public AStronkiePlayGameMode
{
	GENERATED_BODY()

public:
	AStronkieAdventureGameMode();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	/** Story file in Content/StronkieData/Story/ */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Stronkie") FString StoryFile = TEXT("chapter1.json");

	UFUNCTION(BlueprintPure, Category = "Stronkie|Adventure") bool HasFlag(const FString& Flag) const;
	UFUNCTION(BlueprintCallable, Category = "Stronkie|Adventure") void SetFlag(const FString& Flag, bool bOn = true);
	UFUNCTION(BlueprintPure, Category = "Stronkie|Adventure") bool HasItem(const FString& Item) const;
	UFUNCTION(BlueprintCallable, Category = "Stronkie|Adventure") void GiveItem(const FString& Item);
	UFUNCTION(BlueprintCallable, Category = "Stronkie|Adventure") void TakeItem(const FString& Item);
	/** Runs story actions, e.g. [["say","Pip","Do you have cake?"],["give","tow_rope"]] */
	void RunActions(const TArray<TSharedPtr<FJsonValue>>& Actions);
	int32 TributesFound() const;
	int32 TributesTotal() const { return TributeIds.Num(); }

protected:
	virtual FTransform GetPlayerSpawn() const override;
	virtual void SpawnPickups() override;   // here: load the story, spawn characters + hotspots
	virtual void BuildHud() override;
	virtual void AddCheats() override;

private:
	enum class EVerb : uint8 { Walk, Talk, Look, Use };
	enum class EWait : uint8 { None, Say, Time, Choice, Card, Walk, Dance };
	struct FChoice { FString Text; TSharedPtr<FJsonObject> Obj; FString Dlg; FString Key; };

	bool LoadStory();
	void ResetStory();
	void SpawnStoryActors();
	void RefreshWorld();
	bool CheckConds(const TArray<TSharedPtr<FJsonValue>>* Conds) const;
	bool CheckCond(const FString& C) const;
	bool RunRules(const TSharedPtr<FJsonValue>& Rules, const FString& DefaultSpeaker);
	void Interact(const FString& HotspotId, EVerb Verb, const FString& Item);
	void DoInteraction(const FString& HotspotId, EVerb Verb, const FString& Item);
	void Combine(const FString& A, const FString& B);
	void LookAtItem(const FString& Item);
	void ClickItem(const FString& Item, bool bRight);
	void Enqueue(const TArray<TSharedPtr<FJsonValue>>& Actions, bool bFront = false);
	void StepQueue(float Dt);
	bool Exec(const TArray<TSharedPtr<FJsonValue>>& A);   // true = wait before the next action
	void StartNode(const FString& Dlg, const FString& Node);
	void ShowChoices(const FString& Dlg, const FString& Node);
	void PickChoice(int32 Index);
	void Advance();
	void Travel(const FString& Spot, bool bFade);
	void MarkTribute(const FString& Id, const FString& Name);
	void ApplyNight(bool bNight);
	void Say(const FString& Speaker, const FString& Text);
	bool IsBusy() const;
	FString ItemName(const FString& Item) const;
	FString SpeakerPortrait(const FString& Speaker) const;
	const FSlateBrush* Brush(const FString& ArtFile);
	void RebuildInventory();
	void RebuildChoices();
	FText SentenceText() const;
	class AStronkieHotspot* HotspotFromActor(AActor* A) const;
	class AStronkieCharacter* Player() const;
	AActor* NpcActor(const FString& Id) const;
	void FaceNpc(const FString& NpcId);
	void UpdateArea(float Dt);
	void ScanTributes(const TSharedPtr<FJsonValue>& V);
	void ListTributes();

	mutable TSharedPtr<FJsonObject> Story;
	TMap<FString, TSharedPtr<FJsonObject>> ItemDefs, HotspotDefs, NpcDefs, Dialogues;
	UPROPERTY() TMap<FString, TObjectPtr<AStronkieHotspot>> Hotspots;
	UPROPERTY() TMap<FString, TObjectPtr<AActor>> Npcs;
	TMap<FString, FString> NpcSpotNow;
	UPROPERTY() TMap<FString, TObjectPtr<UTexture2D>> Textures;
	TMap<FString, TSharedPtr<FSlateBrush>> Brushes;
	TMap<FString, FString> TributeIds;   // id -> name

	TArray<TSharedPtr<FJsonValue>> Queue;
	EWait Wait = EWait::None;
	float WaitTime = 0.f, DanceTime = 0.f, DanceAngle = 0.f, LyricTime = 0.f;
	int32 LyricIndex = 0;
	FString SayName, SayText, SayPortrait;
	float SayChars = 0.f, SayAge = 0.f;
	TArray<FChoice> Choices;
	int32 ChoiceSel = 0;
	FString CardText, CardArt;
	bool bCardEndsGame = false;
	bool bNightApplied = false;
	EVerb Verb = EVerb::Walk;
	FString SelectedItem, HoverText;
	FString AreaName; float AreaShow = 0.f, AreaCheck = 0.f;
	FString AreaMusic;
	bool bStartIntro = false;
	TSharedPtr<SHorizontalBox> InvBox;
	TSharedPtr<SVerticalBox> ChoiceBox;
	FString LoadedName;
};
