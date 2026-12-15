// Stronkie Soft Unreal Kit - Alive System (the moving, sounding part).
// One actor per level that makes the world feel alive around the player:
//   clouds drifting (with moving shadows), stars twinkling at night, birds flying over every 20-40 s,
//   falling leaves, snow, butterflies by day and fireflies at night (where the world builder put zones),
//   ambience loops (birds, wind, crickets, water, cave drips, room, snow wind) and footsteps.
// The world builder does the rest of the Alive System: swaying plants, shimmering water, fountain,
// flickering lanterns and pulsing crystals. NPCs breathe, blink and look at you (Adventure).
// Created By Mark Stronks, Stronkie Soft (c) 2026
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "StronkieAlive.generated.h"

class AStronkieWorldBuilder;
class AStronkieSky;
class UInstancedStaticMeshComponent;
class UStaticMeshComponent;
class UPointLightComponent;
class UMaterialInstanceDynamic;

UCLASS(NotPlaceable)
class STRONKIEKIT_API AStronkieAlive : public AActor
{
	GENERATED_BODY()

public:
	AStronkieAlive();
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void Tick(float DeltaTime) override;

	/** The world (zones). Set by the game mode right after spawning. */
	UPROPERTY(BlueprintReadWrite, Category = "Stronkie|Alive") TObjectPtr<AStronkieWorldBuilder> Scene;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stronkie|Alive") bool bClouds = true;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stronkie|Alive") bool bStars = true;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stronkie|Alive") bool bBirds = true;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stronkie|Alive") bool bCritters = true;   // leaves, snow, butterflies, fireflies
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stronkie|Alive") bool bAmbience = true;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stronkie|Alive") bool bFootsteps = true;

private:
	UInstancedStaticMeshComponent* MakeISM(int32 Shape, const FLinearColor& Color, bool bGlow, float Glow = 3.f, bool bShadow = false);
	UStaticMeshComponent* MakePart(USceneComponent* Parent, int32 Shape, const FVector& Loc, const FVector& Size, const FLinearColor& Color);
	bool IsNight() const;
	float Zone(const TCHAR* Kind, const FVector& Where) const;
	void TickClouds(float T, const FVector& P, bool bNight);
	void TickStars(float T, const FVector& P, bool bShow);
	void TickBirds(float Dt, const FVector& P, bool bShow);
	void TickLeaves(float Dt, const FVector& P, float FeetZ, float LeafW, float SnowW);
	void TickButterflies(float Dt, const FVector& P, float FeetZ, bool bShow);
	void BuildAnimals();
	void TickAnimals(float Dt, const FVector& P);
	bool GroundZ(const FVector& At, float& OutZ) const;
	void TickFireflies(float Dt, const FVector& P, float FeetZ, bool bShow);
	void TickSound(float Dt, const FVector& P, bool bNight);

	UPROPERTY() TArray<TObjectPtr<class UStaticMesh>> Meshes;
	UPROPERTY() TObjectPtr<class UMaterialInterface> BaseMat;
	UPROPERTY() TObjectPtr<class UMaterialInterface> GlowMat;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Clouds;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> CloudMat;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Stars;
	UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> LeafSets;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Snow;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> FireflyDots;
	UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> FireflyLights;
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> Birds;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> BirdWings;      // 2 per bird
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> Flies;               // butterflies
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> FlyWings;            // 2 wing hinges per butterfly
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> AnimalParts;         // chickens, rabbits (roots + moving parts)
	UPROPERTY() TObjectPtr<AStronkieSky> Sky;

	struct FCloud { FVector Base; TArray<FVector> Puffs; };
	TArray<FCloud> CloudData;
	TArray<FVector> StarDirs; TArray<float> StarPhase;
	struct FLeaf { FVector Pos; float Fall = 60.f, Phase = 0.f, Spin = 0.f, Rest = 0.f; bool bLive = false; };
	TArray<FLeaf> Leaves, Flakes;
	struct FBird { FVector Offset; float Phase = 0.f; };
	TArray<FBird> BirdData;
	FVector FlockFrom = FVector::ZeroVector, FlockDir = FVector::ForwardVector;
	float FlockTime = -1.f, FlockDur = 15.f, NextFlock = 6.f;
	int32 FlockSize = 0;
	struct FFly { FVector Pos, Target; float Phase = 0.f, Retarget = 0.f, Sit = 0.f; bool bFlower = false; };
	/** Little animals walking around the houses: 0 = chicken, 1 = rabbit. */
	struct FAnimal
	{
		int32 Kind = 0;
		USceneComponent* Root = nullptr; USceneComponent* Head = nullptr; USceneComponent* LegL = nullptr; USceneComponent* LegR = nullptr;
		FVector Home = FVector::ZeroVector, Pos = FVector::ZeroVector, Target = FVector::ZeroVector;
		float Yaw = 0.f, Wait = 0.f, Phase = 0.f, Peck = 0.f;
		bool bWalking = false;
	};
	TArray<FAnimal> Animals;
	bool bAnimalsBuilt = false;
	TArray<FFly> FlyData, Firefly;
	TMap<FString, int32> Loops;        // ambience name -> voice id
	TMap<FString, float> LoopVol;
	float StepTimer = 0.f, Time = 0.f, Slow = 0.f;
	bool bStarsShown = false, bLeavesShown = true, bFirefliesShown = true;
};
