// Stronkie Soft Unreal Kit - World building in code (no editor assets needed):
//  AStronkieSky           sun, sky, ambient light and light fog - cheap and pretty
//  AStronkieWorldBuilder  add boxes / cylinders / spheres / cones in any colour; the same shape +
//                         colour is drawn as ONE instanced mesh, so hundreds of parts stay fast
//  AStronkieVillage       the kit's test village: square with fountain, houses, trees, paths
//  AStronkiePickup        coin / item that spins and is picked up when the player walks into it
// Created By Mark Stronks, Stronkie Soft (c) 2026
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "StronkieWorld.generated.h"

class UInstancedStaticMeshComponent;
class UStaticMesh;
class UMaterialInterface;
class UDirectionalLightComponent;
class USkyLightComponent;
class USkyAtmosphereComponent;
class UExponentialHeightFogComponent;
class UStaticMeshComponent;

UENUM(BlueprintType)
enum class EStronkieShape : uint8
{
	Box, Cylinder, Sphere, Cone
};

UCLASS(Blueprintable)
class STRONKIEKIT_API AStronkieSky : public AActor
{
	GENERATED_BODY()

public:
	AStronkieSky();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	/** Sun direction: pitch (height, negative = above) and yaw. */
	UFUNCTION(BlueprintCallable, Category = "Stronkie|World") void SetSun(float Pitch, float Yaw, float Intensity = 8.f);
	/** Night: low blue moonlight and a dark sky (lanterns are the world's job). */
	UFUNCTION(BlueprintCallable, Category = "Stronkie|World") void SetNight(bool bNight);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Stronkie|World") TObjectPtr<UDirectionalLightComponent> Sun;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Stronkie|World") TObjectPtr<USkyLightComponent> SkyLight;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Stronkie|World") TObjectPtr<USkyAtmosphereComponent> Atmosphere;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Stronkie|World") TObjectPtr<UExponentialHeightFogComponent> Fog;

private:
	int32 CaptureFrames = 0;
};

UCLASS(Blueprintable)
class STRONKIEKIT_API AStronkieWorldBuilder : public AActor
{
	GENERATED_BODY()

public:
	AStronkieWorldBuilder();
	virtual void BeginPlay() override;
	/** In the editor the world is built right away, so you see it in the map. */
	virtual void OnConstruction(const FTransform& Transform) override;
	/** Builds the world now (once). Game modes call it right after spawning, so spots are ready. */
	UFUNCTION(BlueprintCallable, Category = "Stronkie|World") void EnsureBuilt();

	/** Override (C++) or implement (Blueprint) to build the world. */
	UFUNCTION(BlueprintNativeEvent, Category = "Stronkie|World") void Build();
	virtual void Build_Implementation() {}

	/** Size in cm (100 = 1 metre). Location = centre of the shape. */
	UFUNCTION(BlueprintCallable, Category = "Stronkie|World")
	void AddShape(EStronkieShape Shape, FVector Location, FVector Size, FRotator Rotation, FLinearColor Color, bool bCollision = true);
	void AddBox(const FVector& Loc, const FVector& Size, const FLinearColor& Color, const FRotator& Rot = FRotator::ZeroRotator, bool bCollision = true)
	{ AddShape(EStronkieShape::Box, Loc, Size, Rot, Color, bCollision); }
	void AddCylinder(const FVector& Loc, float Diameter, float Height, const FLinearColor& Color, bool bCollision = true)
	{ AddShape(EStronkieShape::Cylinder, Loc, FVector(Diameter, Diameter, Height), FRotator::ZeroRotator, Color, bCollision); }
	void AddSphere(const FVector& Loc, const FVector& Size, const FLinearColor& Color, bool bCollision = true)
	{ AddShape(EStronkieShape::Sphere, Loc, Size, FRotator::ZeroRotator, Color, bCollision); }
	void AddCone(const FVector& Loc, float Diameter, float Height, const FLinearColor& Color, bool bCollision = true)
	{ AddShape(EStronkieShape::Cone, Loc, FVector(Diameter, Diameter, Height), FRotator::ZeroRotator, Color, bCollision); }
	// ---- story groups: everything added between BeginGroup / EndGroup can be shown / hidden later
	// (the adventure turns groups on and off from story flags: "moonflower_open", "lanterns" ...)
	void BeginGroup(FName Group) { CurrentGroup = Group; }
	void EndGroup() { CurrentGroup = NAME_None; }
	UFUNCTION(BlueprintCallable, Category = "Stronkie|World") void SetGroupVisible(FName Group, bool bVisible);
	TArray<FName> GetGroups() const;

	/** Lamp, glow, crystal light. */
	class UPointLightComponent* AddPointLight(const FVector& Loc, const FLinearColor& Color, float Intensity, float Radius);
	/** Flat picture in the world (painting, poster) from Content/StronkieData/Art/<File>. Size in cm. */
	void AddPicture(const FVector& Loc, const FRotator& Rot, const FVector2D& Size, const FString& File);
	/** Sign with text (shop sign, poster title). */
	void AddSign(const FVector& Loc, const FRotator& Rot, const FVector2D& Size, const FString& Text, const FLinearColor& TextColor, const FLinearColor& Back);

	/** Named places (where the player / characters stand, travel targets). Yaw = facing. */
	void AddSpot(FName Name, const FVector& Loc, float Yaw = 0.f) { Spots.Add(Name, FTransform(FRotator(0, Yaw, 0), Loc)); }
	bool FindSpot(FName Name, FTransform& Out) const;
	const TMap<FName, FTransform>& GetSpots() const { return Spots; }

	/** A wall you cannot see but cannot walk through (edge of the world). */
	UFUNCTION(BlueprintCallable, Category = "Stronkie|World") void AddInvisibleWall(FVector Location, FVector Size, FRotator Rotation);
	/** Same, in a local space (a house: build it once, place it anywhere). */
	void AddLocal(const FTransform& Space, EStronkieShape Shape, const FVector& Loc, const FVector& Size, const FLinearColor& Color, const FRotator& Rot = FRotator::ZeroRotator, bool bCollision = true);

	UFUNCTION(BlueprintPure, Category = "Stronkie|World") int32 PartCount() const { return Parts; }

	/** Where the player starts (a game reads this). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stronkie|World") FVector PlayerStart = FVector(0, -1200, 120);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stronkie|World") float PlayerStartYaw = 90.f;

protected:
	/** Called before a rebuild: clear your own lists here. */
	virtual void ResetBuild() {}
	UPROPERTY() TArray<TObjectPtr<UStaticMesh>> Meshes;   // Box, Cylinder, Sphere, Cone
	UPROPERTY() TObjectPtr<UMaterialInterface> BaseMaterial;

private:
	UInstancedStaticMeshComponent* GetBatch(EStronkieShape Shape, const FLinearColor& Color, bool bCollision);
	void ClearBuilt();
	// Transient: built again every time (editor preview and in the game), never saved in the map
	UPROPERTY(Transient) TMap<FString, TObjectPtr<UInstancedStaticMeshComponent>> Batches;
	UPROPERTY(Transient) TObjectPtr<UInstancedStaticMeshComponent> InvisibleWalls;
	UPROPERTY(Transient) TArray<TObjectPtr<USceneComponent>> GroupComps;     // components that belong to a group
	TArray<FName> GroupOfComp;                                                // same index as GroupComps
	UPROPERTY(Transient) TArray<TObjectPtr<UObject>> KeepAlive;              // textures for pictures
	TArray<TSharedPtr<struct FSlateBrush>> Brushes;
	TMap<FName, FTransform> Spots;
	UPROPERTY(Transient) TArray<TObjectPtr<class UPointLightComponent>> Lights;
	UPROPERTY(Transient) TArray<TObjectPtr<class UWidgetComponent>> Widgets;
	FName CurrentGroup = NAME_None;
	void RegisterInGroup(USceneComponent* C);
	int32 Parts = 0;
	bool bBuilt = false;
};

UCLASS(Blueprintable)
class STRONKIEKIT_API AStronkieVillage : public AStronkieWorldBuilder
{
	GENERATED_BODY()

public:
	virtual void Build_Implementation() override;

	/** Good places for pickups (coins), filled by Build. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Stronkie|World") TArray<FVector> PickupSpots;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stronkie|World") int32 Seed = 2026;

protected:
	virtual void ResetBuild() override { PickupSpots.Reset(); }
	void House(const FTransform& T, float W, float D, float H, const FLinearColor& Wall, const FLinearColor& Roof);
	void Tree(const FVector& At, float Scale, bool bPine, const FLinearColor& Leaf);
	void Stall(const FTransform& T, const FLinearColor& Cloth);
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FStronkiePickedUp, class AStronkiePickup*, Pickup);

UCLASS(Blueprintable)
class STRONKIEKIT_API AStronkiePickup : public AActor
{
	GENERATED_BODY()

public:
	AStronkiePickup();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stronkie|Pickup") int32 Value = 100;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stronkie|Pickup") float PickupRadius = 110.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stronkie|Pickup") FString Sound = TEXT("coin");
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stronkie|Pickup") FLinearColor Color = FLinearColor(1.f, 0.72f, 0.05f);
	UPROPERTY(BlueprintAssignable, Category = "Stronkie|Pickup") FStronkiePickedUp OnPickedUp;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Stronkie|Pickup") TObjectPtr<UStaticMeshComponent> Mesh;

private:
	float Time = 0.f;
	FVector Home = FVector::ZeroVector;
	bool bTaken = false;
};
