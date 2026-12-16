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
class UProceduralMeshComponent;

/** One ground layer of AddTerrain: a texture (tiled in world space every Tile cm) and a tint. */
struct FStronkieTerrainLayer { FString Texture; float Tile = 500.f; FLinearColor Tint = FLinearColor::White; bool bSide = false; /* steep walls: texture from the side */ };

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
	UFUNCTION(BlueprintPure, Category = "Stronkie|World") bool IsNight() const { return bIsNight; }
	/** The sun moves very slowly during the day (moving shadows). Degrees per minute, 0 = still. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stronkie|World") float SunDriftPerMinute = 4.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Stronkie|World") TObjectPtr<UDirectionalLightComponent> Sun;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Stronkie|World") TObjectPtr<USkyLightComponent> SkyLight;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Stronkie|World") TObjectPtr<USkyAtmosphereComponent> Atmosphere;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Stronkie|World") TObjectPtr<UExponentialHeightFogComponent> Fog;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Stronkie|World") TObjectPtr<class UPostProcessComponent> Post;

private:
	int32 CaptureFrames = 0;
	bool bIsNight = false;
	float SunTime = 0.f;
	FRotator DaySun = FRotator(-42.f, 35.f, 0.f);
	// the day light (a dusk sky turns these warm and low: DuskSky in the kit settings)
	float DayPitch = -42.f, DayIntensity = 8.f, DaySkyLight = 1.2f, DayFog = 0.0015f;
	FLinearColor DayColor = FLinearColor(1.f, 0.9f, 0.76f);
};

/** Alive System zone kinds (the world builder marks them, AStronkieAlive uses them). */
namespace StronkieZone
{
	static const TCHAR* const Leaves = TEXT("leaves");          // falling leaves
	static const TCHAR* const Butterflies = TEXT("butterflies");// butterflies by day
	static const TCHAR* const Fireflies = TEXT("fireflies");    // fireflies at night
	static const TCHAR* const Snow = TEXT("snow");              // falling snow + snow wind + snow steps
	static const TCHAR* const Indoor = TEXT("indoor");          // room: quiet, no birds / leaves
	static const TCHAR* const Cave = TEXT("cave");              // cave: drips, no birds
	static const TCHAR* const Water = TEXT("water");            // water sound (louder when close)
	static const TCHAR* const Stone = TEXT("stone");            // stone footsteps
	static const TCHAR* const Wood = TEXT("wood");              // wooden footsteps
}

USTRUCT()
struct FStronkieZone
{
	GENERATED_BODY()
	UPROPERTY() FName Kind;
	UPROPERTY() FVector Center = FVector::ZeroVector;
	UPROPERTY() FVector Extent = FVector::ZeroVector;   // box half size, or (radius, 0, height) for a round zone
	UPROPERTY() bool bBox = false;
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

	/** Lamp, glow, crystal light. Kind: 0 = steady, 1 = flickers (lanterns, fire), 2 = pulses slowly (crystals, magic). */
	class UPointLightComponent* AddPointLight(const FVector& Loc, const FLinearColor& Color, float Intensity, float Radius, int32 Kind = 0);

	// ---- Alive System
	/** Everything added between BeginSway / EndSway moves in the wind (grass, flowers, leaves, bunting) and
	 *  bends away when the player walks through. Degrees = how far it sways. */
	void BeginSway(float Degrees = 4.f) { CurrentSway = Degrees; }
	void EndSway() { CurrentSway = 0.f; }
	/** Everything added between BeginGlow / EndGlow shines by itself (lantern glass, crystals, stars).
	 *  Pulse: 0 = steady, >0 = gently pulses. Needs M_StronkieGlow (OPEN_IN_UNREAL.bat makes it). */
	void BeginGlow(float Strength = 3.f, float Pulse = 0.f) { CurrentGlow = Strength; CurrentPulse = Pulse; }
	void EndGlow() { CurrentGlow = 0.f; CurrentPulse = 0.f; }
	/** A water surface that shimmers (fountain pool, well, bucket, river). */
	void AddWater(const FVector& Loc, float Diameter, const FLinearColor& Color, float Depth = 6.f);
	/** Water jumping out of a fountain spout and rings of ripples in the pool below. */
	void AddFountainJet(const FVector& Spout, float PoolRadius, float PoolZ, const FLinearColor& Color);
	/** Alive zones: where leaves fall, butterflies / fireflies fly, it snows, it sounds like a room or a cave ... */
	void AddZone(FName Kind, const FVector& Center, float Radius, float Height = 3000.f);
	void AddZoneBox(FName Kind, const FVector& Center, const FVector& HalfSize);
	/** 0 = outside the zone, 1 = inside (fades out near a round zone's edge). */
	float ZoneWeight(FName Kind, const FVector& Where) const;
	const TArray<FStronkieZone>& GetZones() const { return Zones; }
	virtual void Tick(float DeltaTime) override;

	// ---- Asset packs (Fab packs in Content/): real meshes and ready-made buildings instead of basic shapes.
	// Every call returns nullptr / 0 when the pack is not there - then build a placeholder.
	/** Fit: Uniform = keep proportions, as big as fits in Size; Stretch = exactly Size; Height = Size.Z tall;
	 *  Native = the mesh's own size times Size.X. Bottom = the point the mesh stands on (centre of its foot). */
	enum class EFit : uint8 { Uniform, Stretch, Height, Native };
	UStaticMeshComponent* AddMesh(const TCHAR* Path, const FVector& Bottom, const FVector& Size, float Yaw, bool bCollision = true, EFit Fit = EFit::Uniform, float Pitch = 0.f, float Roll = 0.f);
	/** A Blueprint actor (a whole house ...) scaled so it fits Size, its front door facing Yaw; only in the game. */
	AActor* AddBlueprint(const TCHAR* ClassPath, const FVector& Bottom, const FVector& Size, float Yaw);
	/** Repeats a modular mesh (wall, floor tile) to fill a box; the thin side follows the box. Returns the count. */
	int32 AddTiled(const TCHAR* Path, const FVector& Center, const FVector& Size, float Yaw, bool bCollision = true);
	/** Is that mesh there (pack installed)? */
	bool HasMesh(const TCHAR* Path);
	/** The mesh's own size in cm (zero when it is not there). */
	FVector MeshSize(const TCHAR* Path);
	/** A flat thing (board, poster, wall piece) facing FaceYaw, whatever way the mesh was modelled. */
	UStaticMeshComponent* AddPanel(const TCHAR* Path, const FVector& Bottom, float Width, float Height, float FaceYaw, bool bCollision = true);
	/** Moves a named spot onto whatever is under it (a tower platform, a hill ...). */
	void SnapSpotToGround(FName Name, float Above = 50.f);
	/** Like AddMesh, but drawn instanced (thousands of trees, plants, rocks for the price of one). */
	bool AddMeshI(const TCHAR* Path, const FVector& Bottom, const FVector& Size, float Yaw, bool bCollision = false, EFit Fit = EFit::Height, float Pitch = 0.f, float Roll = 0.f);
	/** Everything between BeginTexture / EndTexture gets a texture (grass, dirt, paving stones, snow, stone).
	 *  bWorld: tiled in world space every Tile cm (ground, paths); else the shape's own UVs x Tile. */
	void BeginTexture(const TCHAR* TexturePath, float Tile = 400.f, bool bWorld = true) { CurrentTex = TexturePath; CurrentTile = Tile; bCurrentWorldTex = bWorld; }
	void EndTexture() { CurrentTex.Reset(); }
	/** A curved path through the points (smooth, never a straight ruler line), made of overlapping discs. */
	void AddPath(const TArray<FVector>& Points, float Width, const FLinearColor& Color, float Wobble = 0.18f);
	/** Flat picture in the world (painting, poster) from Content/StronkieData/Art/<File>. Size in cm. */
	void AddPicture(const FVector& Loc, const FRotator& Rot, const FVector2D& Size, const FString& File);
	/** Sign with text (shop sign, poster title). */
	void AddSign(const FVector& Loc, const FRotator& Rot, const FVector2D& Size, const FString& Text, const FLinearColor& TextColor, const FLinearColor& Back);

	/** Named places (where the player / characters stand, travel targets). Yaw = facing. */
	void AddSpot(FName Name, const FVector& Loc, float Yaw = 0.f) { Spots.Add(Name, FTransform(FRotator(0, Yaw, 0), Lift(Loc))); }

	// ---- Hills: a world can have real ground (GroundHeight) instead of a flat floor.
	/** Height of the ground at X, Y (override in your world; 0 = flat). */
	virtual float GroundHeight(float X, float Y) const { return 0.f; }
	/** While on, everything added (shapes, meshes, houses, spots, lights, signs ...) stands on the ground:
	 *  its Z is measured from the ground there. */
	bool bFollowGround = false;
	FVector Lift(const FVector& V) const { return bFollowGround ? FVector(V.X, V.Y, V.Z + GroundHeight(V.X, V.Y)) : V; }
	/** Real ground with hills from GroundHeight over a rectangle, Step cm between points, with collision.
	 *  Classify(centre, normal) picks the layer (grass, path, stones, rock ...) of every little ground square. */
	void AddTerrain(const FVector2D& Min, const FVector2D& Max, float Step, const TArray<FStronkieTerrainLayer>& GroundLayers,
		TFunctionRef<int32(const FVector& Center, const FVector& Normal)> Classify);
	/** Moves a story group (a dropped pocket watch ...) so its foot stands at NewBottom. */
	void MoveGroup(FName Group, const FVector& NewBottom);
	/** Places butterflies like to land on (flowers), and homes of the little animals (chickens, rabbits). */
	TArray<FVector> FlowerPoints;
	TArray<FVector> AnimalHomes;
	/** Walking routes of the townspeople (the adventure game spawns one person per route). */
	TArray<TArray<FVector>> TownsfolkRoutes;
	/** Turns a placed mesh for ever (windmill sails, water wheels): round its middle, around its thinnest side. */
	void AddSpin(UStaticMeshComponent* Mesh, float DegPerSec);
	/** White foam and ripples drifting down a stream from A to B (Width wide, at the water height of A/B). */
	void AddStream(const FVector& A, const FVector& B, float Width, int32 Bits, float Speed,
		const FLinearColor& Color = FLinearColor(0.92f, 0.96f, 1.f), const FVector& BitScale = FVector(0.6f, 0.35f, 0.06f));
	/** A smooth road surface that follows the ground (GroundHeight): a ribbon along the points, soft wavy edges. */
	void AddRibbon(const TArray<FVector>& Points, float Width, const FString& Texture, float Tile, const FLinearColor& Tint, float Above = 3.f);
	/** A round paved place that follows the ground (the village square), with a slightly uneven edge. */
	void AddGroundDisc(const FVector& Center, float Radius, const FString& Texture, float Tile, const FLinearColor& Tint, float Above = 2.f);
	/** The middle of a pack mesh's box (unscaled): for meshes whose pivot is not in the middle (lamp arms ...). */
	FVector MeshCenter(const TCHAR* Path);
	/** Puts a material from a pack on a placed mesh (water ...). */
	void SetMeshMaterial(UStaticMeshComponent* Mesh, const TCHAR* MaterialPath);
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
	// Alive System
	float CurrentSway = 0.f, CurrentGlow = 0.f, CurrentPulse = 0.f, AliveTime = 0.f, SwayAccum = 0.f;
	struct FSwayBatch
	{
		TWeakObjectPtr<UInstancedStaticMeshComponent> ISM;
		TArray<FTransform> Base, Now;
		TArray<FVector> Pivot;
		TArray<float> Phase;
		float Degrees = 4.f;
	};
	TArray<FSwayBatch> SwayBatches;
	TMap<FString, int32> SwayOfBatch;
	struct FPulseMat { TWeakObjectPtr<class UMaterialInstanceDynamic> Mat; float Glow = 3.f, Pulse = 0.f, Phase = 0.f; };
	TArray<FPulseMat> PulseMats;
	struct FAliveLight { TWeakObjectPtr<class UPointLightComponent> Light; float Base = 0.f; int32 Kind = 0; float Phase = 0.f; };
	TArray<FAliveLight> AliveLights;
	struct FWater { TWeakObjectPtr<UStaticMeshComponent> Comp; TWeakObjectPtr<class UMaterialInstanceDynamic> Mat; FLinearColor Color; FVector Loc; float Phase = 0.f; };
	TArray<FWater> Waters;
	struct FJet { TWeakObjectPtr<UInstancedStaticMeshComponent> Drops; FVector Spout; float PoolR = 300.f, PoolZ = 0.f; };
	TArray<FJet> Jets;
	TArray<FStronkieZone> Zones;
	UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> AliveComps;
	UPROPERTY(Transient) TObjectPtr<UMaterialInterface> GlowMaterial;
	UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> PackComps;
	UPROPERTY(Transient) TArray<TObjectPtr<AActor>> PackActors;
	TArray<FName> GroupOfActor;   // same index as PackActors
	UPROPERTY(Transient) TMap<FString, TObjectPtr<UStaticMesh>> PackMeshes;
	TSet<FString> MissingPack;
	UStaticMesh* PackMesh(const TCHAR* Path);
	bool FitTransform(UStaticMesh* M, const FVector& Bottom, const FVector& Size, float Yaw, EFit Fit, float Pitch, float Roll, FTransform& Out) const;
	FString CurrentTex;
	float CurrentTile = 400.f;
	bool bCurrentWorldTex = true;
	UPROPERTY(Transient) TObjectPtr<UMaterialInterface> WorldTexMaterial;
	UPROPERTY(Transient) TObjectPtr<UMaterialInterface> UVTexMaterial;
	UPROPERTY(Transient) TMap<FString, TObjectPtr<UInstancedStaticMeshComponent>> PackBatches;
	UPROPERTY(Transient) TArray<TObjectPtr<UProceduralMeshComponent>> Terrains;
	UPROPERTY(Transient) TArray<TObjectPtr<UInstancedStaticMeshComponent>> SolidGround;
	struct FSpin { TWeakObjectPtr<USceneComponent> C; FTransform Base; FVector LocalCenter; FVector Axis; float Speed = 30.f; float Angle = 0.f; };
	TArray<FSpin> Spins;
	struct FStream { TWeakObjectPtr<UInstancedStaticMeshComponent> Foam; FVector A, B; float Width = 200.f, Speed = 300.f; FVector Scale = FVector(0.6f, 0.35f, 0.06f); TArray<FVector> Bits; };
	UProceduralMeshComponent* NewSurface(const TArray<FVector>& V, const TArray<int32>& T, const FString& Texture, float Tile, const FLinearColor& Tint);
	TArray<FStream> Streams;
	void TickSpinsAndStreams(float Dt);
	UMaterialInterface* TexturedMaterial(const FString& TexPath, float Tile, const FLinearColor& Tint, bool bUV = false);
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
