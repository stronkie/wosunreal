// World of Stronkie 2 - the world of all chapters (named after Chapter One). Built in code from the asset packs
// (FANTASTIC Village Pack, Stylised Dungeon Pack, Frostscape) with the kit's world builder:
// Chapter One: Landing Meadow, Village Square, Elder Zooma's library, Bix's workshop, Moonflower Garden, the gorge
// with the zip line and the river, the Crystal Cave. Chapter Two (WoS2ChapterTwoWorld.cpp): Lookout Tower, Crystal
// Mountains, Snowy Ledge, Ice Cave, Sky Temple. Hotspots / story: chapter1.json, chapter2.json (spots by name).
// Created By Mark Stronks, Stronkie Soft (c) 2026
#pragma once

#include "CoreMinimal.h"
#include "World/StronkieWorld.h"
#include "WoS2ChapterOneWorld.generated.h"

UCLASS()
class WOS2_API AWoS2ChapterOneWorld : public AStronkieVillage
{
	GENERATED_BODY()

public:
	virtual void Build_Implementation() override;
	/** Rolling hills (2-4 m), flat terraces for the square and every house, the V-shaped gorge. */
	virtual float GroundHeight(float X, float Y) const override;

private:
	// the land
	void Meadow();
	void Square();
	void Houses();
	void SquareProps();
	void VillagePaths();
	void Garden();
	void Gorge();
	void CrystalCave();
	void Library();
	void Workshop();
	void Wilderness();
	// helpers
	void Room(const FVector& C, float SX, float SY, float H, const FLinearColor& Wall, const FLinearColor& Floor, bool bStoneFloor = true);
	bool House(const FVector& At, float Size, float DoorYaw, int32 Variant);
	void Bunting(const FVector& A, const FVector& B, int32 Flags);
	void Lamp(const FVector& At, float Yaw);
	void Fountain(const FVector& C, float Scale, bool bBig);
	void Path(const TArray<FVector>& Points, float Width = 420.f);
	void Mounds(const FVector& C, float Radius, int32 Count, bool bSnow = false);
	void Terrain();
	void DecoratePaths();
	void ClothesLine(const FVector& A, const FVector& B);
	void LavenderField(const FVector& C, float RX, float RY, float RowYaw, int32 FSeed);
	void PurpleTree(const FVector& At, float Height, int32 TSeed);
	void SpecialDoor(const FVector& Door, float FaceYaw, const FLinearColor& Glow, const TCHAR* Title, bool bWheel);
	void Townsfolk();
	/** How far below the ground at P a rock of size S must start so no side of it floats (slopes!). */
	float Bury(const FVector& P, float S) const;
	void Flower(const FVector& At, const FLinearColor& Petals, float Height, float Size, int32 Kind);
	void FlowerPatch(const FVector& C, float Radius, int32 Count, int32 FSeed);
	void Lavender(const FVector& At, int32 Stems, FRandomStream& R);
	void Pad(const FVector& C, float Radius, float Level, float Blend = 900.f, float TiltY = 0.f) { Pads.Add({ C, Radius, Level, Blend, TiltY }); }
	void Soil(const FVector& C, float RX, float RY) { SoilSpots.Add(FVector4(C.X, C.Y, RX, RY)); }
	UStaticMeshComponent* FlushToWall(UStaticMeshComponent* M, const FVector& Inner, const FVector& IntoWall);
	void ScatterPlants(const FVector& C, float Radius, int32 Count, int32 PSeed, float Density = 1.f, bool bSnow = false);
	void ScatterTrees(const FVector& C, float Radius, int32 Clusters, int32 TSeed, bool bSnow = false);
	void ScatterRocks(const FVector& C, float Radius, int32 Count, int32 RSeed, float MinSize, float MaxSize, bool bCollision = true);
	void KeepClear(const FVector& C, float Radius) { Clear.Add(FVector4(C.X, C.Y, Radius, 0)); }
	bool IsClear(const FVector& P, float Margin = 0.f) const;
	FVector Facing(const FVector& From, const FVector& To) const { return To - From; }
	// Chapter Two (WoS2ChapterTwoWorld.cpp)
	void ChapterTwoVillage();
	void Plateau();
	void Ledge();
	void IceCave();
	void Temple();
	void Footprints(const FVector& From, const FVector& To, float Size, int32 Count, bool bSki = false);
	void Computer(const FVector& At, int32 Kind, float FaceYaw);
	void SnapToFloor(FName Spot, const FVector& XY, float MaxZ);
	void Spot(const TCHAR* Name, float X, float Y, float Z = 0.f, float Yaw = 0.f) { AddSpot(FName(Name), FVector(X, Y, Z), Yaw); KeepClear(FVector(X, Y, 0), 140.f); }

	struct FPad { FVector C; float R, Level, Blend, TiltY; };
	TArray<FPad> Pads;                      // flat terraces (square, houses, garden ...)
	TArray<FVector4> SoilSpots;             // brown soil (flower beds, landing site): x, y, radius x, radius y
	TArray<FVector4> Clear;                 // places nothing may be scattered on (x, y, radius)
	TArray<TArray<FVector>> PathLines;     // the paths, as smooth dense lines (nothing grows on them)
	TArray<float> PathWidths;
	void Layout();
};
