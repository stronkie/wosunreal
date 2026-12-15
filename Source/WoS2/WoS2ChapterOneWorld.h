// World of Stronkie 2 - the world of all chapters (named after Chapter One). Chapter One: Landing Meadow, Village Square (festival), Elder Zooma's
// library, Bix's workshop, Moonflower Garden, the gorge with the zip line and the Crystal Cave.
// Built in code with the kit's world builder, after the PC remake art. Hotspots / story: chapter1.json
// (they find their places by the spot names made here).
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

private:
	void Ground();
	void Meadow();
	void Square();
	void Garden();
	void GorgeAndCave();
	void Library();
	void Workshop();
	void Room(const FVector& C, float SX, float SY, float H, const FLinearColor& Wall, const FLinearColor& Floor, bool bStoneFloor = true);
	bool House(const FVector& At, float Radius, float Height, float DoorYaw, int32 Variant);
	void Cliff(const FVector& At, const FVector& Size, float Yaw);
	// Chapter Two (WoS2ChapterTwoWorld.cpp)
	void ChapterTwoVillage();
	void Plateau();
	void Ledge();
	void IceCave();
	void Temple();
	void Footprints(const FVector& From, const FVector& To, float Size, int32 Count, bool bSki = false);
	void Computer(const FVector& At, int32 Kind, float FaceYaw);
	void SnapToFloor(FName Spot, const FVector& XY, float MaxZ);
	void RoundHut(const FVector& At, float Radius, float Height, float DoorYaw, const FLinearColor& Wood, const FLinearColor& Thatch);
	void PurpleTree(const FVector& At, float S);
	void LavenderField(const FVector2D& Min, const FVector2D& Max, float Step, const FVector2D& PathHalf);
	void Lantern(const FVector& At);
	void Bunting(const FVector& A, const FVector& B, int32 Flags);
	void Rock(const FVector& At, const FVector& Size, float Shade = 1.f);
	void Spot(const TCHAR* Name, float X, float Y, float Z = 0.f, float Yaw = 0.f) { AddSpot(FName(Name), FVector(X, Y, Z), Yaw); }
};
