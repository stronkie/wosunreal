// World of Stronkie 2 - the world (Chapter One places). See WoS2ChapterOneWorld.h
// Everything you see comes from the asset packs; the basic shapes are only a fallback when a pack is missing.
#include "WoS2ChapterOneWorld.h"

// asset packs (Fab): FANTASTIC Village Pack, Stylised Dungeon Pack, Frostscape
#define FVP_MESH(Sub, Name) TEXT("/Game/Fantastic_Village_Pack/meshes/" Sub "/" Name)
#define FVP_HOUSE(N) TEXT("/Game/Fantastic_Village_Pack/blueprints/buildings/BP_BLD_house_" N)
#define FVP_TEX(Name) TEXT("/Game/Fantastic_Village_Pack/textures/" Name)
#define DUN(Sub, Name) TEXT("/Game/Stylised_Dungeon_Pack/Meshes/" Sub "/" Name)
#define FROST(Name) TEXT("/Game/Frostscape/Meshes/" Name)
#define FROST_TEX(Name) TEXT("/Game/Frostscape/Textures/" Name)

namespace
{
	const FLinearColor GrassTint(0.9f, 1.f, 0.86f), StoneTint(0.95f, 0.93f, 0.9f), Wood(0.36f, 0.22f, 0.11f), DarkWood(0.22f, 0.13f, 0.06f);
	// plain colours (rooms, and the look when a pack is missing)
	const FLinearColor Grass(0.16f, 0.32f, 0.1f), Cobble(0.5f, 0.48f, 0.47f), Stone(0.55f, 0.54f, 0.55f), Thatch(0.62f, 0.45f, 0.24f), Rocky(0.4f, 0.39f, 0.38f);
	const FLinearColor Warm(1.f, 0.78f, 0.42f);
	const FLinearColor Water(0.16f, 0.42f, 0.8f), Gravel(1.f, 0.95f, 0.88f), Paving(1.f, 0.97f, 0.92f), RockTint(0.85f, 0.85f, 0.85f);
	const FLinearColor White(0.95f, 0.95f, 0.95f);
	const TCHAR* const TexGrass = FVP_TEX("T_ENV_TERRAIN_grass_01_BC");
	const TCHAR* const TexGravel = FVP_TEX("T_ENV_TERRAIN_gravel_02_BC");
	const TCHAR* const TexDirt = FVP_TEX("T_ENV_TERRAIN_gravel_BC");
	const TCHAR* const TexPaving = FVP_TEX("T_ENV_pavingstone_01_BC");
	const TCHAR* const TexStone = FVP_TEX("T_ENV_stone_BC");
	const TCHAR* const TexRock = FROST_TEX("T_Rocks_Basecolor");
	const TCHAR* const TexCliff = FROST_TEX("T_Cliff_02_Basecolor");
	const TCHAR* const TreeMesh = FVP_MESH("environment", "SM_ENV_TREE_village_LOD0");
	const TCHAR* const RockMeshes[6] = { FROST("SM_Rock_A"), FROST("SM_Rock_B"), FROST("SM_Rock_C"), FROST("SM_Rock_D"), FROST("SM_Rock_E"), FROST("SM_Rock_F") };
	const TCHAR* const CliffMeshes[4] = { FROST("SM_Cliff_01"), FROST("SM_Cliff_02"), FROST("SM_Cliff_03"), FROST("SM_Cliff_04") };
	const TCHAR* const PineMeshes[6] = { FROST("SM_Hemlock_A"), FROST("SM_Hemlock_B"), FROST("SM_Hemlock_C"), FROST("SM_Hemlock_D"), FROST("SM_Hemlock_E"), FROST("SM_Hemlock_F") };
	struct FPlant { const TCHAR* Mesh; float Min, Max; int32 Weight; };
	const FPlant GreenPlants[] = {
		{ FVP_MESH("environment", "SM_ENV_PLANT_grass_village"), 40, 80, 30 }, { FVP_MESH("environment", "SM_ENV_PLANT_leaf_village"), 50, 110, 14 },
		{ FROST("SM_Grass_A"), 30, 60, 16 }, { FROST("SM_Grass_B"), 30, 60, 12 }, { FROST("SM_Fern_A"), 50, 110, 6 }, { FROST("SM_Fern_B"), 50, 100, 5 },
		{ FROST("SM_Fern_C"), 40, 90, 4 }, { FROST("SM_Fern_D"), 40, 90, 4 }, { FROST("SM_Bush_A"), 90, 190, 3 }, { FROST("SM_Bush_B"), 90, 170, 3 },
		{ FROST("SM_Bush_C"), 80, 160, 2 }, { FROST("SM_Bush_D"), 80, 150, 2 } };
	const FPlant SnowPlants[] = { { FROST("SM_Bush_A"), 80, 170, 3 }, { FROST("SM_Bush_C"), 70, 150, 3 }, { FROST("SM_Fern_B"), 40, 80, 2 }, { FROST("SM_Grass_B"), 30, 50, 2 } };
	const FPlant& PickPlant(FRandomStream& R, bool bSnow)
	{
		const FPlant* List = bSnow ? SnowPlants : GreenPlants;
		const int32 N = bSnow ? UE_ARRAY_COUNT(SnowPlants) : UE_ARRAY_COUNT(GreenPlants);
		int32 Total = 0;
		for (int32 i = 0; i < N; ++i) Total += List[i].Weight;
		int32 Pick = R.RandRange(0, Total - 1);
		for (int32 i = 0; i < N; ++i) { if (Pick < List[i].Weight) return List[i]; Pick -= List[i].Weight; }
		return List[0];
	}
	float YawTo(const FVector& From, const FVector& To) { return (To - From).Rotation().Yaw; }
	// spawn point used for "signs must face the player"
	const FVector SafeSpawn(-1150, 1650, 0);
}

void AWoS2ChapterOneWorld::Build_Implementation()
{
	FMath::RandInit(Seed);
	Clear.Reset(); PathLines.Reset();
	Ground();
	VillagePaths();
	Square();
	Houses();
	SquareProps();
	Meadow();
	Garden();
	Gorge();
	CrystalCave();
	Library();
	Workshop();
	ChapterTwoVillage();
	Plateau();
	Ledge();
	IceCave();
	Temple();
	Wilderness();   // trees, plants, rocks, hills, mountains: last, so they keep clear of everything above
	PlayerStart = FVector(-9500, 0, 120);
	PlayerStartYaw = 0.f;
}

// ----------------------------------------------------------------- helpers

bool AWoS2ChapterOneWorld::IsClear(const FVector& P, float Pad) const
{
	if (P.X > 9100.f && P.X < 12400.f && P.Y < 45000.f) return false;   // the gorge
	for (const FVector4& C : Clear)
		if (FVector::DistSquared2D(P, FVector(C.X, C.Y, 0)) < FMath::Square(C.Z + Pad)) return false;
	for (const TArray<FVector>& L : PathLines)
		for (int32 i = 0; i + 1 < L.Num(); ++i)
		{
			const FVector A = L[i], B = L[i + 1];
			const FVector2D Q = FMath::ClosestPointOnSegment2D(FVector2D(P), FVector2D(A), FVector2D(B));
			if (FVector2D::DistSquared(FVector2D(P), Q) < FMath::Square(300.f + Pad)) return false;
		}
	return true;
}

void AWoS2ChapterOneWorld::Path(const TArray<FVector>& Points, float Width)
{
	PathLines.Add(Points);
	BeginTexture(TexGravel, 300.f);
	AddPath(Points, Width, Gravel, 0.22f);
	EndTexture();
}

void AWoS2ChapterOneWorld::Mounds(const FVector& C, float Radius, int32 Count, bool bSnow)
{
	// gentle bumps in the ground (walkable), never on paths or under houses
	FRandomStream R((int32)(C.X * 0.13f + C.Y * 0.07f) + Count);
	BeginTexture(bSnow ? FROST_TEX("T_Snow_BaseColor") : TexGrass, bSnow ? 500.f : 600.f);
	for (int32 i = 0, Tries = 0; i < Count && Tries < Count * 8; ++Tries)
	{
		const FVector P = C + FRotator(0, R.FRandRange(0.f, 360.f), 0).RotateVector(FVector(Radius * FMath::Sqrt(R.FRand()), 0, 0));
		const float W = R.FRandRange(700.f, 1800.f), H = R.FRandRange(50.f, 150.f);
		if (!IsClear(P, W * 0.55f)) continue;
		AddShape(EStronkieShape::Sphere, FVector(P.X, P.Y, C.Z), FVector(W, W * R.FRandRange(0.6f, 1.f), H), FRotator(0, R.FRandRange(0.f, 180.f), 0), bSnow ? FLinearColor(1, 1, 1) : GrassTint, true);
		++i;
	}
	EndTexture();
}

void AWoS2ChapterOneWorld::ScatterPlants(const FVector& C, float Radius, int32 Count, int32 PSeed, float Density, bool bSnow)
{
	// clusters of grass, ferns and bushes: random spot, size, turn and tilt - never a grid or a row
	FRandomStream R(PSeed);
	const int32 Clusters = FMath::Max(1, Count / 10);
	int32 Placed = 0;
	for (int32 c = 0; c < Clusters * 4 && Placed < Count; ++c)
	{
		const FVector Cl = C + FRotator(0, R.FRandRange(0.f, 360.f), 0).RotateVector(FVector(Radius * FMath::Sqrt(R.FRand()), 0, 0));
		if (!IsClear(Cl, 60.f)) continue;
		const int32 N = R.RandRange(4, 16);
		const float Spread = R.FRandRange(150.f, 600.f) / FMath::Max(0.3f, Density);
		for (int32 k = 0; k < N && Placed < Count; ++k)
		{
			const FVector P = Cl + FVector(R.FRandRange(-1.f, 1.f), R.FRandRange(-1.f, 1.f), 0) * Spread * R.FRand();
			if (!IsClear(P, 20.f)) continue;
			const FPlant& Pl = PickPlant(R, bSnow);
			AddMeshI(Pl.Mesh, FVector(P.X, P.Y, C.Z - 3.f), FVector(0, 0, R.FRandRange(Pl.Min, Pl.Max)), R.FRandRange(0.f, 360.f), false, EFit::Height, R.FRandRange(-6.f, 6.f), R.FRandRange(-6.f, 6.f));
			++Placed;
		}
	}
}

void AWoS2ChapterOneWorld::ScatterTrees(const FVector& C, float Radius, int32 Clusters, int32 TSeed, bool bSnow)
{
	FRandomStream R(TSeed);
	for (int32 c = 0, Tries = 0; c < Clusters && Tries < Clusters * 10; ++Tries)
	{
		const FVector Cl = C + FRotator(0, R.FRandRange(0.f, 360.f), 0).RotateVector(FVector(Radius * FMath::Sqrt(R.FRand()), 0, 0));
		if (!IsClear(Cl, 350.f)) continue;
		++c;
		const int32 N = R.RandRange(1, 5);
		for (int32 k = 0; k < N; ++k)
		{
			const FVector P = Cl + FVector(R.FRandRange(-1.f, 1.f), R.FRandRange(-1.f, 1.f), 0) * R.FRandRange(150.f, 650.f);
			if (!IsClear(P, 250.f)) continue;
			const bool bPine = bSnow || R.FRand() < 0.12f;
			const TCHAR* M = bPine ? PineMeshes[R.RandRange(0, 5)] : TreeMesh;
			const float H = bPine ? R.FRandRange(800.f, 1500.f) : R.FRandRange(620.f, 1150.f);
			if (!AddMeshI(M, FVector(P.X, P.Y, C.Z - 10.f), FVector(0, 0, H), R.FRandRange(0.f, 360.f), true, EFit::Height, R.FRandRange(-2.f, 2.f), R.FRandRange(-2.f, 2.f)))
			{
				AddCylinder(FVector(P.X, P.Y, C.Z + H * 0.25f), H * 0.06f, H * 0.5f, DarkWood);
				AddSphere(FVector(P.X, P.Y, C.Z + H * 0.65f), FVector(H * 0.5f, H * 0.5f, H * 0.55f), FLinearColor(0.2f, 0.4f, 0.15f), false);
			}
			KeepClear(P, 120.f);
			// a few plants and maybe a fallen branch at its feet
			for (int32 g = 0; g < 3; ++g)
			{
				const FVector Q = P + FRotator(0, R.FRandRange(0.f, 360.f), 0).RotateVector(FVector(R.FRandRange(140.f, 320.f), 0, 0));
				const FPlant& Pl = PickPlant(R, bSnow);
				AddMeshI(Pl.Mesh, FVector(Q.X, Q.Y, C.Z - 3.f), FVector(0, 0, R.FRandRange(Pl.Min, Pl.Max)), R.FRandRange(0.f, 360.f), false, EFit::Height);
			}
		}
	}
}

void AWoS2ChapterOneWorld::ScatterRocks(const FVector& C, float Radius, int32 Count, int32 RSeed, float MinSize, float MaxSize, bool bCollision)
{
	// rocks sit IN the ground (a third buried), every one turned and tilted differently
	FRandomStream R(RSeed);
	for (int32 i = 0, Tries = 0; i < Count && Tries < Count * 10; ++Tries)
	{
		const FVector P = C + FRotator(0, R.FRandRange(0.f, 360.f), 0).RotateVector(FVector(Radius * FMath::Sqrt(R.FRand()), 0, 0));
		const float S = R.FRandRange(MinSize, MaxSize);
		if (!IsClear(P, S * 0.5f)) continue;
		++i;
		if (!AddMeshI(RockMeshes[R.RandRange(0, 5)], FVector(P.X, P.Y, C.Z - S * R.FRandRange(0.25f, 0.4f)), FVector(S, S, S), R.FRandRange(0.f, 360.f), bCollision, EFit::Uniform, R.FRandRange(-12.f, 12.f), R.FRandRange(-12.f, 12.f)))
		{
			BeginTexture(TexRock, 300.f);
			AddSphere(FVector(P.X, P.Y, C.Z), FVector(S, S * 0.8f, S * 0.6f), RockTint, bCollision);
			EndTexture();
		}
		KeepClear(P, S * 0.45f);
	}
}

bool AWoS2ChapterOneWorld::House(const FVector& At, float Size, float DoorYaw, int32 Variant)
{
	static const TCHAR* const Houses[8] = { FVP_HOUSE("14"), FVP_HOUSE("12"), FVP_HOUSE("2"), FVP_HOUSE("4"), FVP_HOUSE("6"), FVP_HOUSE("8"), FVP_HOUSE("10"), FVP_HOUSE("13") };
	KeepClear(At, Size * 0.62f);
	if (AddBlueprint(Houses[Variant % 8], At, FVector(Size, Size, 0.f), DoorYaw)) return true;
	// placeholder (only without the pack): plaster walls + a plank roof
	const FRotator R(0, DoorYaw, 0);
	AddBox(At + FVector(0, 0, 170), FVector(Size * 0.8f, Size * 0.7f, 340), FLinearColor(0.85f, 0.8f, 0.7f), R);
	for (int32 s = -1; s <= 1; s += 2)
		AddBox(At + R.RotateVector(FVector(0, s * Size * 0.2f, 450)), FVector(Size * 0.9f, Size * 0.48f, 20), FLinearColor(0.45f, 0.2f, 0.12f), R + FRotator(0, 0, s * 32.f));
	AddBox(At + R.RotateVector(FVector(Size * 0.41f, 0, 110)), FVector(10, 120, 220), DarkWood, R, false);
	return false;
}

void AWoS2ChapterOneWorld::Lamp(const FVector& At, float Yaw)
{
	if (!AddMesh(FVP_MESH("props/light", "SM_PROP_streetlamp_v01_01"), At, FVector(0, 0, 380), Yaw, true, EFit::Height))
		AddCylinder(At + FVector(0, 0, 170), 14, 340, DarkWood);
	BeginGroup(TEXT("lantern_lights"));
	AddPointLight(At + FVector(0, 0, 345), FLinearColor(1.f, 0.7f, 0.35f), 240.f, 1500.f, 1);   // flickers at night
	EndGroup();
	KeepClear(At, 120.f);
}

void AWoS2ChapterOneWorld::Bunting(const FVector& A, const FVector& B, int32 Flags)
{
	// festival bunting: a rope and little pennants (thin diamonds) that flutter in the wind
	const FLinearColor Cols[6] = { FLinearColor(0.9f, 0.15f, 0.15f), FLinearColor(1.f, 0.75f, 0.1f), FLinearColor(0.15f, 0.65f, 0.25f),
		FLinearColor(0.15f, 0.45f, 0.95f), FLinearColor(0.85f, 0.3f, 0.75f), FLinearColor(0.2f, 0.85f, 0.85f) };
	const FVector D = B - A;
	const FRotator DR = D.Rotation();
	for (int32 i = 0; i < 12; ++i)   // the sagging rope
	{
		const float T0 = i / 12.f, T1 = (i + 1) / 12.f;
		const FVector P0 = A + D * T0 - FVector(0, 0, 70.f * 4.f * T0 * (1 - T0)), P1 = A + D * T1 - FVector(0, 0, 70.f * 4.f * T1 * (1 - T1));
		AddBox((P0 + P1) / 2, FVector((P1 - P0).Size() + 2.f, 2, 2), DarkWood, (P1 - P0).Rotation(), false);
	}
	BeginSway(10.f);
	for (int32 i = 1; i < Flags; ++i)
	{
		const float T = (float)i / Flags;
		const FVector P = A + D * T - FVector(0, 0, 70.f * 4.f * T * (1.f - T) + 22.f);
		AddBox(P, FVector(30, 2, 30), Cols[i % 6], FRotator(0, DR.Yaw, 45.f), false);   // a diamond pennant
	}
	EndSway();
}

void AWoS2ChapterOneWorld::Fountain(const FVector& C, float S, bool bBig)
{
	// a stone fountain with a LOW rim (step over it any time), water, a jet, drops and ripples
	BeginTexture(TexStone, 3.f, false);
	AddCylinder(C + FVector(0, 0, 20), 520 * S, 40, StoneTint);
	if (bBig)
	{
		AddCylinder(C + FVector(0, 0, 140), 60, 220, StoneTint);
		AddCylinder(C + FVector(0, 0, 245), 200, 26, StoneTint);
	}
	else AddCylinder(C + FVector(0, 0, 80), 50 * S, 120, StoneTint);
	EndTexture();
	AddWater(C + FVector(0, 0, 37), 460 * S, Water, 8);
	if (bBig) AddWater(C + FVector(0, 0, 259), 170, Water, 4);
	AddSphere(C + FVector(0, 0, bBig ? 290.f : 150.f), FVector(18, 18, 60), FLinearColor(0.6f, 0.8f, 1.f), false);
	AddFountainJet(C + FVector(0, 0, bBig ? 320.f : 170.f), 230 * S, C.Z + 42, FLinearColor(0.7f, 0.85f, 1.f));
	AddZone(TEXT("nospawn"), C, 330.f * S);
	AddZone(TEXT("water"), C, 1500.f * S);
	KeepClear(C, 400.f * S);
}

// ----------------------------------------------------------------- the land

void AWoS2ChapterOneWorld::Ground()
{
	// one big land to the horizon: west plateau (meadow, village, garden) - the gorge - east plateau (cave)
	// grass on top, rock underneath (that is what you see in the gorge walls)
	BeginTexture(TexGrass, 650.f);
	AddBox(FVector(-17750, 3500, -100), FVector(54500, 67000, 200), GrassTint);          // west: x -45000 .. 9500
	AddBox(FVector(28500, 3500, -100), FVector(33000, 67000, 200), GrassTint);           // east: x 12000 .. 45000
	EndTexture();
	BeginTexture(TexCliff, 900.f);
	AddBox(FVector(8500, 3500, -1000), FVector(2000, 67000, 1600), FLinearColor(0.8f, 0.78f, 0.75f));   // gorge walls (rock)
	AddBox(FVector(13000, 3500, -1000), FVector(2000, 67000, 1600), FLinearColor(0.8f, 0.78f, 0.75f));
	EndTexture();
	BeginTexture(TexDirt, 500.f);
	AddBox(FVector(10750, 3500, -1700), FVector(2500, 67000, 200), FLinearColor(0.75f, 0.7f, 0.62f));  // the canyon floor
	EndTexture();
	// two moons in the sky (they really are moons: far away and huge)
	AddSphere(FVector(-20000, 60000, 26000), FVector(7000, 7000, 7000), FLinearColor(0.9f, 0.9f, 0.88f), false);
	AddSphere(FVector(-3000, 65000, 21000), FVector(4200, 4200, 4200), FLinearColor(0.86f, 0.87f, 0.9f), false);
	// the edge of the world: invisible walls (the land carries on far beyond, so you never see an end)
	const float XMin = -15500, XMax = 19000, YMin = -10500, YMax = 15500;
	AddInvisibleWall(FVector((XMin + XMax) / 2, YMin, 500), FVector(XMax - XMin, 50, 2000), FRotator::ZeroRotator);
	AddInvisibleWall(FVector((XMin + XMax) / 2, YMax, 500), FVector(XMax - XMin, 50, 2000), FRotator::ZeroRotator);
	AddInvisibleWall(FVector(XMin, (YMin + YMax) / 2, 500), FVector(50, YMax - YMin, 2000), FRotator::ZeroRotator);
	AddInvisibleWall(FVector(XMax, (YMin + YMax) / 2, 500), FVector(50, YMax - YMin, 2000), FRotator::ZeroRotator);
}

void AWoS2ChapterOneWorld::VillagePaths()
{
	// curved gravel paths - never a straight line, never a cross
	Path({ FVector(-2150, -150, 0), FVector(-3700, 350, 0), FVector(-5400, -250, 0), FVector(-7100, 300, 0), FVector(-8700, 50, 0), FVector(-9600, -100, 0) }, 430.f);   // meadow
	Path({ FVector(-80, 2250, 0), FVector(200, 3500, 0), FVector(-250, 4800, 0), FVector(120, 5900, 0), FVector(0, 6700, 0) }, 400.f);                                   // garden
	Path({ FVector(2150, 120, 0), FVector(3700, -420, 0), FVector(5300, 250, 0), FVector(7000, -200, 0), FVector(8400, 100, 0), FVector(9150, 0, 0) }, 420.f);           // gorge
	Path({ FVector(-3700, 350, 0), FVector(-4150, 1300, 0), FVector(-4450, 2050, 0) }, 300.f);                                                                             // lookout tower
	Path({ FVector(12250, 0, 0), FVector(13200, 250, 0), FVector(14100, -50, 0), FVector(14500, 0, 0) }, 360.f);                                                           // cave
	Path({ FVector(-1100, -2150, 0), FVector(-1900, -3300, 0), FVector(-1500, -4600, 0) }, 300.f);                                                                         // south lane
}

void AWoS2ChapterOneWorld::Meadow()
{
	// the STARRAVEN (silver rocket, red stripe, round window, three fins)
	const FVector S(-10400, -900, 0);
	const FLinearColor Silver(0.72f, 0.74f, 0.78f), Red(0.75f, 0.06f, 0.05f);
	AddCylinder(S + FVector(0, 0, 900), 520, 1400, Silver);
	AddSphere(S + FVector(0, 0, 1650), FVector(520, 520, 1000), Silver);   // rounded nose
	AddCylinder(S + FVector(0, 0, 1080), 530, 70, Red, false);
	AddSphere(S + FVector(245, 0, 1450), FVector(60, 150, 150), FLinearColor(0.15f, 0.35f, 0.8f), false);
	for (int32 i = 0; i < 3; ++i)
	{
		const FRotator R(0, i * 120.f + 20.f, 0);
		AddBox(S + R.RotateVector(FVector(330, 0, 330)), FVector(320, 24, 520), Silver * 0.9f, R + FRotator(-15, 0, 0));
	}
	AddCylinder(S + FVector(0, 0, 120), 380, 240, FLinearColor(0.2f, 0.2f, 0.22f));   // engine
	KeepClear(S, 650.f);
	// scorched landing ground and a few knocked-over rocks
	BeginTexture(TexDirt, 300.f);
	AddCylinder(S + FVector(0, 0, 1), 1500, 4, FLinearColor(0.45f, 0.4f, 0.35f), false);
	EndTexture();
	Spot(TEXT("starraven"), S.X + 450, S.Y + 150, 100);
	Spot(TEXT("ship_plate"), S.X + 270, S.Y - 120, 300);
	// red mushroom with white spots
	const FVector M(-8400, 1500, 0);
	AddCylinder(M + FVector(0, 0, 90), 70, 180, FLinearColor(0.93f, 0.9f, 0.82f));
	AddSphere(M + FVector(0, 0, 200), FVector(300, 300, 150), FLinearColor(0.82f, 0.08f, 0.05f));
	for (int32 i = 0; i < 7; ++i)
		AddSphere(M + FRotator(0, i * 51.f, 0).RotateVector(FVector(95, 0, 240)), FVector(40, 40, 20), White, false);
	KeepClear(M, 250.f);
	Spot(TEXT("mushroom"), M.X, M.Y, 150);
	// the old purple tree (the big one with the stories)
	if (!AddMesh(TreeMesh, FVector(-11800, 2100, -10), FVector(0, 0, 1500), 35.f, true, EFit::Height))
	{
		AddCylinder(FVector(-11800, 2100, 400), 120, 800, DarkWood);
		AddSphere(FVector(-11800, 2100, 1050), FVector(900, 900, 800), FLinearColor(0.45f, 0.25f, 0.6f), false);
	}
	KeepClear(FVector(-11800, 2100, 0), 400.f);
	Spot(TEXT("purple_tree"), -11800, 2100, 200);
	// a Kickstart disk lost in the grass (tribute)
	BeginGroup(TEXT("kickstart_disk"));
	AddBox(FVector(-8100, -700, 6), FVector(36, 36, 3), FLinearColor(0.15f, 0.2f, 0.75f), FRotator(0, 20, 0), false);
	AddBox(FVector(-8100, -700, 8), FVector(18, 26, 2), FLinearColor(0.8f, 0.8f, 0.8f), FRotator(0, 20, 0), false);
	EndGroup();
	Spot(TEXT("kickstart_disk"), -8100, -700, 40);
	Spot(TEXT("meadow_c"), -9000, 0);
	AddZone(TEXT("leaves"), FVector(-9000, 0, 0), 5200);
	AddZone(TEXT("butterflies"), FVector(-9000, 0, 0), 4200);
	AddZone(TEXT("fireflies"), FVector(-9000, 0, 0), 4400);
	Spot(TEXT("meadow_start"), -9600, 0, 0, 0);
	Spot(TEXT("pip_meadow"), -9300, 420, 0, -90);
	// a little shepherd's corner: fence, hay and a trough on the meadow edge
	const FVector F(-7000, -2600, 0);
	for (int32 i = 0; i < 6; ++i)
		AddMesh(FVP_MESH("props/construction", "SM_PROP_fence_v01_01"), F + FRotator(0, 15.f * i, 0).RotateVector(FVector(0, 380.f * i, 0)) * FVector(0.4f, 1, 1), FVector(400, 0, 0), 90.f + i * 6.f, true, EFit::Uniform);
	AddMesh(FVP_MESH("props/natural", "SM_PROP_hay_01"), F + FVector(500, 300, 0), FVector(0, 0, 140), 25.f, true, EFit::Height);
	AddMesh(FVP_MESH("props/natural", "SM_PROP_hay_03"), F + FVector(700, 620, 0), FVector(0, 0, 120), 70.f, true, EFit::Height);
	AddMesh(FVP_MESH("props/container", "SM_PROP_trough_01"), F + FVector(350, 900, 0), FVector(240, 0, 0), 10.f, true, EFit::Uniform);
	KeepClear(F + FVector(300, 800, 0), 900.f);
}

void AWoS2ChapterOneWorld::Square()
{
	// paving-stone square with the big fountain in the middle
	BeginTexture(TexPaving, 260.f);
	AddCylinder(FVector(0, 0, -3), 4700, 12, Paving);
	EndTexture();
	KeepClear(FVector::ZeroVector, 2400.f);
	Fountain(FVector::ZeroVector, 1.f, true);
	Spot(TEXT("square_safe"), -1150, 1650, 0, -90);             // safe spawn: in front of Elder Zooma's hut
	// the Old Well (corner of the square) with bucket and rope
	const FVector W(-1300, 900, 0);
	if (AddMesh(FVP_MESH("props/deco", "SM_PROP_well"), W, FVector(300, 300, 0), 20.f, true, EFit::Uniform))
	{
		AddMesh(FVP_MESH("props/deco", "SM_PROP_well_handle"), W, FVector(300, 300, 0), 20.f, false, EFit::Uniform);
		AddMesh(FVP_MESH("props/container", "SM_PROP_bucket_01"), W + FVector(190, -60, 0), FVector(0, 0, 45), 40.f, false, EFit::Height);
	}
	else
	{
		BeginTexture(TexStone, 2.f, false);
		AddCylinder(W + FVector(0, 0, 50), 220, 100, StoneTint);
		EndTexture();
		AddWater(W + FVector(0, 0, 96), 170, FLinearColor(0.05f, 0.1f, 0.2f), 12);
		for (int32 s = -1; s <= 1; s += 2) AddBox(W + FVector(0, s * 100, 150), FVector(14, 14, 300), DarkWood);
		AddBox(W + FVector(0, 0, 255), FVector(14, 220, 14), DarkWood, FRotator::ZeroRotator, false);
	}
	Spot(TEXT("well"), W.X, W.Y, 120);
	AddZone(TEXT("water"), W, 700);
	// Gobbo's stall (awning, crates, barrels, NO REFUNDS)
	const FVector G(1300, -1000, 0);
	if (AddMesh(FVP_MESH("props/construction", "SM_PROP_market_v02_01"), G, FVector(420, 300, 0), 90.f, true, EFit::Uniform)
		|| AddMesh(FVP_MESH("props/construction", "SM_PROP_market_v01_01"), G, FVector(420, 300, 0), 90.f, true, EFit::Uniform))
	{
		AddMesh(FVP_MESH("props/container", "SM_PROP_barrel_01"), G + FVector(230, 180, 0), FVector(0, 0, 100), 17.f, true, EFit::Height);
		AddMesh(FVP_MESH("props/food", "SM_PROP_bottle_03"), G + FVector(230, 180, 100), FVector(0, 0, 40), 0.f, false, EFit::Height);   // a bottle of grog (tribute)
		AddMesh(FVP_MESH("props/container", "SM_PROP_barrel_02"), G + FVector(300, 60, 0), FVector(0, 0, 95), 121.f, true, EFit::Height);
		AddMesh(FVP_MESH("props/food", "SM_PROP_sack_02"), G + FVector(-230, 170, 0), FVector(0, 0, 80), 30.f, false, EFit::Height);
		AddMesh(FVP_MESH("props/food", "SM_PROP_sack_01"), G + FVector(-300, 90, 0), FVector(0, 0, 70), 200.f, false, EFit::Height);
		AddMesh(FVP_MESH("props/container", "SM_PROP_crate_01"), G + FVector(-220, -170, 0), FVector(0, 0, 80), 10.f, true, EFit::Height);
		AddMesh(FVP_MESH("props/food", "SM_PROP_crate_02"), G + FVector(-230, -160, 80), FVector(0, 0, 60), 55.f, false, EFit::Height);
		AddMesh(FVP_MESH("props/container", "SM_PROP_basket_01"), G + FVector(-60, 220, 0), FVector(0, 0, 50), 80.f, false, EFit::Height);
	}
	else
	{
		AddBox(G + FVector(0, 0, 55), FVector(320, 110, 110), Wood);
		for (int32 x = -1; x <= 1; x += 2) for (int32 y = -1; y <= 1; y += 2) AddBox(G + FVector(x * 150, y * 60, 140), FVector(12, 12, 280), DarkWood, FRotator::ZeroRotator, false);
		for (int32 i = 0; i < 8; ++i)
			AddBox(G + FVector(-140 + i * 40, 20, 285), FVector(40, 200, 8), (i % 2) ? FLinearColor(0.95f, 0.45f, 0.65f) : FLinearColor(0.25f, 0.8f, 0.78f), FRotator(0, 0, -14), false);
	}
	AddSign(G + FVector(0, 170, 240), FRotator(0, 90, 0), FVector2D(240, 50), TEXT("NO REFUNDS"), FLinearColor(0.95f, 0.1f, 0.1f), FLinearColor(0.95f, 0.9f, 0.75f));
	KeepClear(G, 450.f);
	Spot(TEXT("gobbo_stall"), G.X - 120, G.Y + 90, 150);
	Spot(TEXT("gobbo_spot"), G.X + 40, G.Y - 150, 0, 90);
	Spot(TEXT("monolith_coupon"), G.X + 120, G.Y + 30, 120);
	// the two boards stand south of the fountain, turned to where you start, nothing in front of them
	const FVector P(-650, -2250, 0);
	const float PY = YawTo(P, SafeSpawn);
	const FRotator PR(0, PY, 0);
	if (!AddPanel(FVP_MESH("props/deco", "SM_PROP_board_01"), P, 300, 290, PY))
	{
		AddBox(P + FVector(0, 0, 130), FVector(20, 260, 260), DarkWood, PR);
		for (int32 s = -1; s <= 1; s += 2) AddBox(P + PR.RotateVector(FVector(0, s * 125, 100)), FVector(16, 16, 200), DarkWood, PR, false);
	}
	BeginGroup(TEXT("gtg_soon"));
	AddSign(P + PR.RotateVector(FVector(30, 0, 160)), PR, FVector2D(230, 190), TEXT("GRAND THEFT GLIDER VI\n\nCOMING SOON\n\"Steal the sky.\""), FLinearColor(1.f, 0.85f, 0.2f), FLinearColor(0.15f, 0.05f, 0.25f));
	EndGroup();
	BeginGroup(TEXT("gtg_delayed"));
	AddSign(P + PR.RotateVector(FVector(30, 0, 160)), PR, FVector2D(230, 190), TEXT("GRAND THEFT GLIDER VI\n\n** DELAYED **\n\"Steal the sky... later.\""), FLinearColor(1.f, 0.35f, 0.2f), FLinearColor(0.15f, 0.05f, 0.25f));
	EndGroup();
	KeepClear(P, 300.f);
	Spot(TEXT("gtg_poster"), P.X + PR.Vector().X * 140, P.Y + PR.Vector().Y * 140, 150);
	const FVector N(-2250, -1650, 0);
	const float NY = YawTo(N, SafeSpawn);
	const FRotator NR(0, NY, 0);
	if (!AddPanel(FVP_MESH("props/deco", "SM_PROP_board_02"), N, 280, 260, NY))
		AddBox(N + FVector(0, 0, 130), FVector(20, 240, 200), DarkWood, NR);
	AddSign(N + NR.RotateVector(FVector(30, 0, 140)), NR, FVector2D(220, 160), TEXT("NOTICES\nLOST: 20 Lemmings\nGHOST ZAPPERS\nDarts tonight\nStation Tycoon hiring"), FLinearColor(0.1f, 0.07f, 0.05f), FLinearColor(0.95f, 0.9f, 0.78f));
	KeepClear(N, 300.f);
	Spot(TEXT("notice_board"), N.X + NR.Vector().X * 140, N.Y + NR.Vector().Y * 140, 150);
	// Alive zones: leaves fall, fireflies at night, water sounds, stone steps
	AddZone(TEXT("leaves"), FVector(0, 0, 0), 4600);
	AddZone(TEXT("fireflies"), FVector(0, 0, 0), 4000);
	AddZone(TEXT("butterflies"), FVector(0, 0, 0), 2600);
	AddZone(TEXT("stone"), FVector(0, 0, 0), 2300);
	// the White Rabbit's pocket watch on the stones
	BeginGroup(TEXT("pocket_watch"));
	AddCylinder(FVector(-700, -1450, 6), 30, 6, FLinearColor(0.95f, 0.75f, 0.2f), false);
	EndGroup();
	Spot(TEXT("pocket_watch"), -700, -1450, 40);
	Spot(TEXT("square_c"), 0, 0);
	Spot(TEXT("pip_square"), 450, -400, 0, -120);
	Spot(TEXT("rabbit_square"), -300, -1500, 0, 160);
	Spot(TEXT("dance"), 0, -1100);
	Spot(TEXT("square_dance_start"), 300, -1500, 0, 120);
	Spot(TEXT("lyra_square"), -150, -1250, 0, 0);
}

void AWoS2ChapterOneWorld::Houses()
{
	// 7 houses in a U around the square (open to the south), every front door turned to the fountain
	struct FH { FVector At; float Size; int32 V; };
	const FH List[7] = {
		{ FVector(-1550, 3000, 0), 1150.f, 0 },   // Elder Zooma (the biggest)
		{ FVector(1550, 2950, 0), 980.f, 1 },     // Bix's workshop
		{ FVector(-3650, 1300, 0), 900.f, 2 },
		{ FVector(3700, 1250, 0), 900.f, 3 },
		{ FVector(-3800, -1350, 0), 850.f, 4 },
		{ FVector(3850, -1500, 0), 850.f, 5 },
		{ FVector(-4400, 4000, 0), 820.f, 6 } };
	for (const FH& H : List) House(H.At, H.Size, YawTo(H.At, FVector(0, 0, 0)), H.V);
	Spot(TEXT("elder_door"), -1580, 2190, 120);
	Spot(TEXT("workshop_door"), 1430, 2240, 120);
	Spot(TEXT("square_from_library"), -1550, 1900, 0, -90);
	Spot(TEXT("square_from_workshop"), 1450, 1950, 0, -90);
	// name signs on posts in front of Elder Zooma's and Bix's houses (turned to the square)
	auto NameSign = [this](const FVector& At, const TCHAR* Text, const FLinearColor& Back)
	{
		const float Y = YawTo(At, FVector(0, -800, 0));
		if (!AddMesh(FVP_MESH("props/deco", "SM_PROP_signpost_02"), At, FVector(0, 0, 230), Y + 90.f, true, EFit::Height))
			AddBox(At + FVector(0, 0, 110), FVector(14, 14, 220), DarkWood);
		AddSign(At + FVector(0, 0, 240) + FRotator(0, Y, 0).Vector() * 12.f, FRotator(0, Y, 0), FVector2D(200, 60), Text, FLinearColor(0.98f, 0.92f, 0.7f), Back);
		KeepClear(At, 120.f);
	};
	NameSign(FVector(-2250, 2300, 0), TEXT("ELDER ZOOMA"), FLinearColor(0.25f, 0.12f, 0.35f));
	NameSign(FVector(2250, 2300, 0), TEXT("BIX'S WORKSHOP"), FLinearColor(0.35f, 0.18f, 0.06f));
	// Bix's junk pile out front: crates, a cart wheel, barrels, planks
	const FVector J(2500, 1850, 0);
	AddMesh(FVP_MESH("props/container", "SM_PROP_crate_01"), J, FVector(0, 0, 90), 23.f, true, EFit::Height);
	AddMesh(FVP_MESH("props/food", "SM_PROP_crate_03"), J + FVector(30, 20, 90), FVector(0, 0, 60), 67.f, false, EFit::Height);
	AddMesh(FVP_MESH("props/vehicles", "SM_PROP_cart_wheel_big"), J + FVector(-160, 80, 0), FVector(0, 0, 120), 10.f, false, EFit::Height, 0.f, 75.f);
	AddMesh(FVP_MESH("props/container", "SM_PROP_barrel_03"), J + FVector(150, -140, 0), FVector(0, 0, 100), 200.f, true, EFit::Height);
	AddMesh(FVP_MESH("props/construction", "SM_PROP_planks_01"), J + FVector(-60, -180, 0), FVector(260, 0, 0), 140.f, false, EFit::Uniform);
	AddMesh(FVP_MESH("props/deco", "SM_PROP_ladder"), J + FVector(260, 150, 0), FVector(0, 0, 300), 30.f, false, EFit::Height, 0.f, 18.f);
	KeepClear(J, 350.f);
}


void AWoS2ChapterOneWorld::SquareProps()
{
	FRandomStream R(777);
	// benches around the fountain, turned to it
	const float BenchAng[4] = { 50.f, 130.f, 200.f, 340.f };
	for (float A : BenchAng)
	{
		const FVector B = FRotator(0, A, 0).RotateVector(FVector(1050, 0, 0));
		if (!AddMesh(FVP_MESH("props/furniture", "SM_PROP_bench_01"), B, FVector(260, 0, 0), A + 90.f, true, EFit::Uniform))
			AddBox(B + FVector(0, 0, 25), FVector(70, 240, 50), Wood, FRotator(0, A, 0));
	}
	// street lamps around the square (they light up and flicker at night)
	const float LampAng[8] = { 8.f, 62.f, 118.f, 172.f, 215.f, 262.f, 298.f, 325.f };
	for (float A : LampAng) Lamp(FRotator(0, A, 0).RotateVector(FVector(2250, 0, 0)), A + 180.f);
	// festival bunting HIGH up (6 m) on tall poles, north half only - the boards in the south stay free
	const float PoleAng[6] = { -20.f, 22.f, 62.f, 118.f, 158.f, 200.f };
	FVector Poles[6];
	for (int32 i = 0; i < 6; ++i)
	{
		Poles[i] = FRotator(0, PoleAng[i], 0).RotateVector(FVector(2550, 0, 0));
		if (!AddMesh(FVP_MESH("props/construction", "SM_PROP_wall_wood_post_01"), Poles[i], FVector(0, 0, 680), R.FRandRange(0.f, 360.f), true, EFit::Height))
			AddCylinder(Poles[i] + FVector(0, 0, 340), 24, 680, DarkWood);
		AddMesh(FVP_MESH("props/deco", "SM_PROP_flag_0" "1"), Poles[i] + FVector(0, 0, 660), FVector(0, 0, 160), PoleAng[i], false, EFit::Height);
		KeepClear(Poles[i], 100.f);
	}
	for (int32 i = 0; i < 5; ++i) Bunting(Poles[i] + FVector(0, 0, 640), Poles[i + 1] + FVector(0, 0, 640), 10);
	Bunting(Poles[1] + FVector(0, 0, 640), Poles[4] + FVector(0, 0, 650), 16);   // one string right across the north of the square
	// life between the houses: barrels, crates, sacks, hay, carts, clotheslines, flower pots, a firepit
	auto Prop = [this, &R](const TCHAR* MeshPath, const FVector& At, float H, bool bCol = true)
	{
		AddMesh(MeshPath, At + FVector(R.FRandRange(-40.f, 40.f), R.FRandRange(-40.f, 40.f), 0), FVector(0, 0, H * R.FRandRange(0.85f, 1.2f)), R.FRandRange(0.f, 360.f), bCol, EFit::Height);
		KeepClear(At, H * 0.6f + 40.f);
	};
	Prop(FVP_MESH("props/vehicles", "SM_PROP_cart_01"), FVector(-2750, 2400, 0), 220.f);
	Prop(FVP_MESH("props/vehicles", "SM_PROP_cart_02"), FVector(2900, -2850, 0), 200.f);
	Prop(FVP_MESH("props/natural", "SM_PROP_hay_02"), FVector(-2500, 2850, 0), 150.f);
	Prop(FVP_MESH("props/natural", "SM_PROP_hay_05"), FVector(3050, -2400, 0), 130.f);
	Prop(FVP_MESH("props/container", "SM_PROP_barrel_04"), FVector(-2900, 900, 0), 100.f);
	Prop(FVP_MESH("props/container", "SM_PROP_barrel_05"), FVector(-2850, 1100, 0), 95.f);
	Prop(FVP_MESH("props/container", "SM_PROP_barrel_06"), FVector(2900, 700, 0), 100.f);
	Prop(FVP_MESH("props/food", "SM_PROP_crate_04"), FVector(3050, 900, 0), 80.f);
	Prop(FVP_MESH("props/food", "SM_PROP_sack_05"), FVector(3150, 650, 0), 70.f, false);
	Prop(FVP_MESH("props/container", "SM_PROP_box_03"), FVector(-3100, -700, 0), 70.f);
	Prop(FVP_MESH("props/food", "SM_PROP_crate_05"), FVector(3100, -900, 0), 80.f);
	Prop(FVP_MESH("props/deco", "SM_PROP_firepit"), FVector(-200, 4200, 0), 70.f);
	Prop(FVP_MESH("props/deco", "SM_PROP_firepit_woodpile"), FVector(350, 4350, 0), 90.f);
	Prop(FVP_MESH("props/deco", "SM_PROP_mailbox"), FVector(-900, 2500, 0), 130.f);
	Prop(FVP_MESH("props/deco", "SM_PROP_weathervane"), FVector(4800, 2400, 0), 330.f);
	Prop(FVP_MESH("props/furniture", "SM_PROP_outhouse"), FVector(-5200, -2600, 0), 280.f);
	Prop(FVP_MESH("props/deco", "SM_PROP_horsestation"), FVector(5200, -300, 0), 260.f);
	AddMesh(FVP_MESH("props/deco", "SM_PROP_clothesline_01"), FVector(-3000, 2650, 0), FVector(700, 0, 0), -20.f, false, EFit::Uniform);
	AddMesh(FVP_MESH("props/deco", "SM_PROP_clothesline_02"), FVector(2950, -350, 0), FVector(650, 0, 0), 70.f, false, EFit::Uniform);
	KeepClear(FVector(-3000, 2650, 0), 380.f);
	KeepClear(FVector(2950, -350, 0), 350.f);
	// flower pots by every door
	static const TCHAR* const Pots[6] = { FVP_MESH("props/natural", "SM_PROP_PLANT_pot_v1_01"), FVP_MESH("props/natural", "SM_PROP_PLANT_pot_v1_03"), FVP_MESH("props/natural", "SM_PROP_PLANT_pot_v2_02"),
		FVP_MESH("props/natural", "SM_PROP_PLANT_pot_v3_01"), FVP_MESH("props/natural", "SM_PROP_PLANT_pot_v4_01"), FVP_MESH("props/natural", "SM_PROP_PLANT_pot_v5_01") };
	const FVector PotAt[10] = { FVector(-2050, 2250, 0), FVector(-1000, 2350, 0), FVector(950, 2350, 0), FVector(2000, 2050, 0), FVector(-3050, 800, 0),
		FVector(3100, 1600, 0), FVector(-3200, -750, 0), FVector(3250, -1050, 0), FVector(-2300, 1100, 0), FVector(2350, -400, 0) };
	for (int32 i = 0; i < 10; ++i) AddMesh(Pots[i % 6], PotAt[i], FVector(0, 0, R.FRandRange(60.f, 110.f)), R.FRandRange(0.f, 360.f), false, EFit::Height);
	// signposts where the paths leave the square
	auto Post = [this](const FVector& At, const TCHAR* Text, float Face)
	{
		if (!AddMesh(FVP_MESH("props/deco", "SM_PROP_signpost_01"), At, FVector(0, 0, 260), Face + 90.f, true, EFit::Height))
			AddBox(At + FVector(0, 0, 130), FVector(14, 14, 260), DarkWood);
		AddSign(At + FVector(0, 0, 215) + FRotator(0, Face, 0).Vector() * 10.f, FRotator(0, Face, 0), FVector2D(170, 44), Text, FLinearColor(0.98f, 0.92f, 0.7f), FLinearColor(0.3f, 0.16f, 0.07f));
		KeepClear(At, 120.f);
	};
	Post(FVector(-2650, -700, 0), TEXT("<- LANDING MEADOW"), 0.f);
	Post(FVector(2650, 650, 0), TEXT("THE GORGE ->"), 180.f);
	Post(FVector(550, 2550, 0), TEXT("MOONFLOWER GARDEN"), -90.f);
	Post(FVector(-4000, 1700, 0), TEXT("LOOKOUT TOWER"), -60.f);
	// a ring of fences around the back gardens of the village
	for (int32 i = 0; i < 18; ++i)
	{
		const float A = 70.f + i * 9.f;
		const FVector F = FRotator(0, A, 0).RotateVector(FVector(5600, 0, 0)) + FVector(0, 600, 0);
		if (IsClear(F, 100.f)) AddMesh(FVP_MESH("props/construction", "SM_PROP_fence_v02_01"), F, FVector(460, 0, 0), A + 90.f + R.FRandRange(-4.f, 4.f), true, EFit::Uniform, 0.f, R.FRandRange(-3.f, 3.f));
	}
	// flower patches (little swaying blossoms in loose clumps)
	BeginSway(9.f);
	const FLinearColor Fl[5] = { FLinearColor(0.95f, 0.35f, 0.55f), FLinearColor(1.f, 0.85f, 0.25f), FLinearColor(0.6f, 0.4f, 0.95f), FLinearColor(1.f, 1.f, 1.f), FLinearColor(1.f, 0.5f, 0.2f) };
	for (int32 c = 0; c < 26; ++c)
	{
		const FVector Cl = FRotator(0, R.FRandRange(0.f, 360.f), 0).RotateVector(FVector(R.FRandRange(2500.f, 5200.f), 0, 0));
		if (!IsClear(Cl, 80.f)) continue;
		const int32 N = R.RandRange(5, 14);
		const FLinearColor Col = Fl[R.RandRange(0, 4)];
		for (int32 k = 0; k < N; ++k)
		{
			const FVector P = Cl + FVector(R.FRandRange(-160.f, 160.f), R.FRandRange(-160.f, 160.f), 0);
			const float H = R.FRandRange(25.f, 55.f);
			AddSphere(P + FVector(0, 0, H), FVector(R.FRandRange(14.f, 24.f)), Col, false);
		}
	}
	EndSway();
}

void AWoS2ChapterOneWorld::Garden()
{
	const FVector C(0, 8200, 0);
	BeginTexture(TexGrass, 450.f);
	AddCylinder(C + FVector(0, 0, -2), 4100, 6, FLinearColor(1.f, 1.08f, 0.95f), false);   // lusher lawn inside the wall
	EndTexture();
	// low stone wall with the gate in the south
	for (int32 i = 0; i < 36; ++i)
	{
		const float A = i * 10.f;
		if (A > 255.f && A < 285.f) continue;   // the gate
		const FRotator R(0, A, 0);
		if (AddTiled(FVP_MESH("props/construction", "SM_PROP_wall_stone_small_01"), C + R.RotateVector(FVector(2000, 0, 60)), FVector(70, 360, 120), A, true) == 0)
		{
			BeginTexture(TexStone, 1.f, false);
			AddBox(C + R.RotateVector(FVector(2000, 0, 60)), FVector(70, 360, 120), StoneTint * 0.85f, R);
			EndTexture();
		}
	}
	if (!AddMesh(FVP_MESH("props/construction", "SM_PROP_fence_door_gate"), C + FVector(0, -2000, 0), FVector(520, 0, 260), 0.f, false, EFit::Uniform))
	{
		for (int32 s = -1; s <= 1; s += 2) AddBox(C + FVector(s * 220, -2000, 110), FVector(60, 60, 220), StoneTint * 0.75f);
		AddBox(C + FVector(0, -2000, 210), FVector(500, 40, 30), DarkWood, FRotator::ZeroRotator, false);
	}
	else for (int32 s = -1; s <= 1; s += 2) AddInvisibleWall(C + FVector(s * 280, -2000, 110), FVector(60, 60, 220), FRotator::ZeroRotator);
	Spot(TEXT("garden_gate"), 0, C.Y - 2000, 120);
	// curved garden path from the gate round to the Moonflower
	Path({ C + FVector(0, -1950, 0), C + FVector(250, -1300, 0), C + FVector(-200, -700, 0), C + FVector(0, -300, 0) }, 300.f);
	// flower beds: loose clumps of blossoms on dark soil, plus bushes and pots
	const FLinearColor Fl[4] = { FLinearColor(0.95f, 0.35f, 0.55f), FLinearColor(1.f, 0.9f, 0.3f), FLinearColor(0.6f, 0.4f, 0.95f), FLinearColor(1.f, 1.f, 1.f) };
	FRandomStream R(4242);
	for (int32 b = 0; b < 4; ++b)
	{
		const FVector BC = C + FRotator(0, 45.f + b * 90.f + R.FRandRange(-12.f, 12.f), 0).RotateVector(FVector(R.FRandRange(1000.f, 1250.f), 0, 0));
		BeginTexture(TexDirt, 200.f);
		AddShape(EStronkieShape::Sphere, BC, FVector(R.FRandRange(800.f, 1100.f), R.FRandRange(600.f, 850.f), 40.f), FRotator(0, R.FRandRange(0.f, 180.f), 0), FLinearColor(0.45f, 0.32f, 0.22f), false);
		EndTexture();
		BeginSway(9.f);
		for (int32 i = 0; i < 40; ++i)
		{
			const FVector P = BC + FVector(R.FRandRange(-1.f, 1.f) * 380.f, R.FRandRange(-1.f, 1.f) * 280.f, 0);
			AddSphere(P + FVector(0, 0, R.FRandRange(25.f, 60.f)), FVector(R.FRandRange(18.f, 32.f)), Fl[(i / 7 + b) % 4], false);
		}
		EndSway();
		for (int32 k = 0; k < 6; ++k)
		{
			const FVector P = BC + FVector(R.FRandRange(-450.f, 450.f), R.FRandRange(-330.f, 330.f), 0);
			const FPlant& Pl = PickPlant(R, false);
			AddMeshI(Pl.Mesh, P, FVector(0, 0, R.FRandRange(Pl.Min, Pl.Max)), R.FRandRange(0.f, 360.f), false, EFit::Height);
		}
		AddMesh(FVP_MESH("props/natural", "SM_PROP_PLANT_pot_v2_03"), BC + FVector(0, 480, 0), FVector(0, 0, 100), R.FRandRange(0.f, 360.f), false, EFit::Height);
		KeepClear(BC, 520.f);
	}
	// bushes along the inside of the wall
	for (int32 i = 0; i < 26; ++i)
	{
		const float A = R.FRandRange(0.f, 360.f);
		if (A > 245.f && A < 295.f) continue;
		const FVector P = C + FRotator(0, A, 0).RotateVector(FVector(R.FRandRange(1650.f, 1850.f), 0, 0));
		AddMeshI(FROST("SM_Bush_A"), P, FVector(0, 0, R.FRandRange(120.f, 220.f)), R.FRandRange(0.f, 360.f), false, EFit::Height);
	}
	// the Great Moonflower: closed blue bud ... or blooming and glowing like a little moon
	const FVector M = C + FVector(0, 250, 0);
	BeginTexture(TexStone, 2.f, false);
	AddCylinder(M + FVector(0, 0, 8), 360, 16, StoneTint);
	EndTexture();
	AddCylinder(M + FVector(0, 0, 160), 24, 320, FLinearColor(0.2f, 0.5f, 0.15f));
	for (int32 s = -1; s <= 1; s += 2) AddSphere(M + FVector(0, s * 110, 90), FVector(40, 200, 16), FLinearColor(0.25f, 0.55f, 0.18f), false);
	BeginGroup(TEXT("moonflower_closed"));
	AddSphere(M + FVector(0, 0, 370), FVector(90, 90, 190), FLinearColor(0.2f, 0.35f, 0.85f));
	EndGroup();
	BeginGroup(TEXT("moonflower_open"));
	for (int32 i = 0; i < 8; ++i)
		AddSphere(M + FVector(0, 0, 360) + FRotator(0, i * 45.f, 0).RotateVector(FVector(95, 0, 0)), FVector(150, 60, 30), FLinearColor(0.8f, 0.9f, 1.f), false);
	BeginGlow(3.f, 0.25f);
	AddSphere(M + FVector(0, 0, 370), FVector(80, 80, 60), FLinearColor(1.f, 0.97f, 0.75f), false);
	EndGlow();
	AddPointLight(M + FVector(0, 0, 400), FLinearColor(0.75f, 0.85f, 1.f), 900.f, 2200.f, 2);   // pulses like a little moon
	EndGroup();
	BeginGroup(TEXT("lantern_lights"));
	AddPointLight(M + FVector(-300, -300, 1400), FLinearColor(0.6f, 0.7f, 1.f), 600.f, 2600.f);
	EndGroup();
	KeepClear(M, 450.f);
	AddZone(TEXT("leaves"), C, 3200);
	AddZone(TEXT("butterflies"), C, 2600);
	AddZone(TEXT("fireflies"), C, 2800);
	Spot(TEXT("moonflower"), M.X, M.Y, 300);
	Spot(TEXT("moonflower_stand"), M.X, M.Y - 380, 0, 90);
	// a standing stone, the Sierra sign, a four-leaf clover
	if (!AddMesh(DUN("Columns_And_Pillars", "SM_Stone_Pillar_Damaged"), C + FVector(1300, 600, -20), FVector(0, 0, 340), 20.f, true, EFit::Height, 3.f, 4.f))
	{
		BeginTexture(TexStone, 1.f, false);
		AddBox(C + FVector(1300, 600, 160), FVector(110, 70, 320), StoneTint * 0.7f, FRotator(0, 20, 4));
		EndTexture();
	}
	KeepClear(C + FVector(1300, 600, 0), 200.f);
	Spot(TEXT("standing_stone"), 1300, C.Y + 600, 160);
	if (!AddMesh(FVP_MESH("props/deco", "SM_PROP_sign_03"), C + FVector(-1500, 1100, 0), FVector(0, 0, 230), -90.f, true, EFit::Height))
		AddBox(C + FVector(-1500, 1100, 110), FVector(14, 14, 220), DarkWood);
	AddSign(C + FVector(-1500, 1060, 240), FRotator(0, -90, 0), FVector2D(200, 110), TEXT("THIS IS A SIERRA DEAD END"), FLinearColor(0.95f, 0.15f, 0.1f), FLinearColor(0.98f, 0.95f, 0.85f));
	Spot(TEXT("sierra_sign"), -1500, C.Y + 1000, 180);
	BeginGroup(TEXT("clover"));
	for (int32 i = 0; i < 4; ++i) AddSphere(C + FVector(800, -900, 8) + FRotator(0, i * 90.f, 0).RotateVector(FVector(10, 0, 0)), FVector(14, 14, 4), FLinearColor(0.2f, 0.7f, 0.2f), false);
	EndGroup();
	Spot(TEXT("clover"), 800, C.Y - 900, 30);
	Spot(TEXT("garden_c"), 0, C.Y);
	Spot(TEXT("lyra_garden"), 380, C.Y - 60, 0, -120);
	Spot(TEXT("gnome_spot"), -1000, C.Y - 500, 0, 0);
	// small trees inside the garden
	ScatterTrees(C + FVector(0, 600, 0), 1500, 4, 991);
	ScatterPlants(C, 1900, 260, 992, 1.3f);
}

void AWoS2ChapterOneWorld::Gorge()
{
	// a deep canyon: rock walls (piled cliff rocks standing ON the canyon floor), a river, the zip line across
	FRandomStream R(5150);
	const float FloorZ = -1600.f;
	for (float Y = -16000.f; Y < 22000.f; Y += R.FRandRange(900.f, 1300.f))
		for (int32 s = 0; s < 2; ++s)
		{
			const float X = s == 0 ? 9500.f + R.FRandRange(150.f, 450.f) : 12000.f - R.FRandRange(150.f, 450.f);
			const float Sz = R.FRandRange(1500.f, 2200.f);
			if (!AddMeshI(CliffMeshes[R.RandRange(0, 3)], FVector(X, Y, FloorZ - 150.f), FVector(Sz, Sz, Sz), R.FRandRange(0.f, 360.f), true, EFit::Uniform))
			{
				BeginTexture(TexRock, 400.f);
				AddSphere(FVector(X, Y, FloorZ + 600), FVector(900, 1300, 1800), RockTint, true);
				EndTexture();
			}
			// boulders at the foot of the walls
			if (R.FRand() < 0.6f)
			{
				const float B = R.FRandRange(250.f, 600.f);
				AddMeshI(RockMeshes[R.RandRange(0, 5)], FVector(X + (s == 0 ? 600.f : -600.f), Y + R.FRandRange(-300.f, 300.f), FloorZ - B * 0.3f), FVector(B, B, B), R.FRandRange(0.f, 360.f), true, EFit::Uniform, R.FRandRange(-15.f, 15.f), R.FRandRange(-15.f, 15.f));
			}
		}
	// the river down below
	AddBox(FVector(10750, 3000, FloorZ + 30), FVector(900, 38000, 10), Water, FRotator::ZeroRotator, false);
	AddZoneBox(TEXT("water"), FVector(10750, 0, FloorZ), FVector(1300, 6000, 2500));
	// plants along the rim
	ScatterPlants(FVector(9000, 0, 0), 4000, 200, 5151);
	// you can't fall in: invisible walls at both rims
	AddInvisibleWall(FVector(9500, 3000, 500), FVector(60, 38000, 2000), FRotator::ZeroRotator);
	AddInvisibleWall(FVector(12000, 3000, 500), FVector(60, 38000, 2000), FRotator::ZeroRotator);
	// zip line posts + cable, a warning sign
	if (!AddMesh(FVP_MESH("props/construction", "SM_PROP_wall_wood_post_02"), FVector(9300, 0, 0), FVector(0, 0, 470), 0.f, true, EFit::Height)) AddCylinder(FVector(9300, 0, 230), 40, 460, DarkWood);
	if (!AddMesh(FVP_MESH("props/construction", "SM_PROP_wall_wood_post_02"), FVector(12200, 0, 0), FVector(0, 0, 410), 0.f, true, EFit::Height)) AddCylinder(FVector(12200, 0, 200), 40, 400, DarkWood);
	const FVector A(9300, 0, 440), B(12200, 0, 380);
	AddShape(EStronkieShape::Cylinder, (A + B) / 2, FVector(6, 6, (B - A).Size()), FRotationMatrix::MakeFromZ((B - A).GetSafeNormal()).Rotator(), FLinearColor(0.15f, 0.15f, 0.15f), false);
	AddMesh(FVP_MESH("props/deco", "SM_PROP_sign_01"), FVector(9050, -450, 0), FVector(0, 0, 200), 180.f, true, EFit::Height);
	AddSign(FVector(9020, -450, 175), FRotator(0, 180, 0), FVector2D(160, 60), TEXT("DANGER!\nDEEP GORGE"), FLinearColor(0.95f, 0.15f, 0.1f), FLinearColor(0.98f, 0.95f, 0.85f));
	KeepClear(FVector(9300, 0, 0), 500.f);
	KeepClear(FVector(12200, 0, 0), 500.f);
	Spot(TEXT("gorge_c"), 8800, 0);
	Spot(TEXT("zip_start"), 9250, 0, 150);
	Spot(TEXT("zip_start_stand"), 9100, 0, 0, 0);
	Spot(TEXT("gorge_edge"), 9420, 1000, 60);
	Spot(TEXT("gorge_return"), 8950, 200, 0, 180);
	BeginGroup(TEXT("towel"));
	AddBox(FVector(9300, 50, 300), FVector(8, 70, 110), FLinearColor(0.95f, 0.85f, 0.2f), FRotator::ZeroRotator, false);
	EndGroup();
	Spot(TEXT("towel"), 9300, 60, 260);
	Spot(TEXT("zip_end"), 12250, 0, 150);
	Spot(TEXT("cave_arrive"), 12450, 0, 0, 0);
}

void AWoS2ChapterOneWorld::CrystalCave()
{
	// the Crystal Cave: a hill of piled rocks with a hollow inside, glowing crystals
	const FVector C(15600, 0, 0);
	FRandomStream R(1560);
	KeepClear(C, 2600.f);
	for (int32 Row = 0; Row < 2; ++Row)
		for (int32 i = 0; i < 22; ++i)
		{
			const float Ang = i * (360.f / 22.f) + Row * 8.f;
			if (Ang > 158.f && Ang < 202.f) continue;   // the entrance (west)
			const float S = Row == 0 ? R.FRandRange(1100.f, 1400.f) : R.FRandRange(900.f, 1200.f);
			const FVector P = C + FRotator(0, Ang, 0).RotateVector(FVector(Row == 0 ? 1650.f : 1500.f, 0, 0));
			if (!AddMeshI(RockMeshes[R.RandRange(0, 5)], FVector(P.X, P.Y, Row == 0 ? -250.f : 650.f), FVector(S, S, S), R.FRandRange(0.f, 360.f), true, EFit::Uniform, R.FRandRange(-10.f, 10.f), R.FRandRange(-10.f, 10.f)))
			{
				BeginTexture(TexRock, 400.f);
				AddSphere(P + FVector(0, 0, 400), FVector(S, S * 0.8f, S), RockTint, true);
				EndTexture();
			}
		}
	// entrance arch of two big rocks
	for (int32 s = -1; s <= 1; s += 2)
		AddMeshI(RockMeshes[s > 0 ? 1 : 4], C + FVector(-1750, s * 520.f, -150), FVector(900, 900, 900), s * 60.f, true, EFit::Uniform);
	BeginTexture(TexRock, 500.f);
	AddSphere(C + FVector(0, 0, 900), FVector(3600, 3600, 1000), RockTint * 0.55f);   // roof
	EndTexture();
	// dungeon stones: an old floor and broken pillars of the Old Ones
	BeginTexture(TexDirt, 300.f);
	AddCylinder(C + FVector(0, 0, 1), 3000, 4, FLinearColor(0.35f, 0.32f, 0.35f), false);
	EndTexture();
	AddTiled(DUN("Floors", "SM_Stone_Floor_3x3"), C + FVector(-200, 0, 4), FVector(1800, 1800, 4), 0.f, false);
	AddMesh(DUN("Columns_And_Pillars", "SM_Stone_Pillar_Damaged"), C + FVector(-800, 900, 0), FVector(0, 0, 420), 20.f, true, EFit::Height);
	AddMesh(DUN("Columns_And_Pillars", "SM_Pillar_Destroyed"), C + FVector(-900, -800, 0), FVector(0, 0, 260), 70.f, true, EFit::Height);
	AddMesh(DUN("Columns_And_Pillars", "SM_Stone_Column_Destroyed"), C + FVector(400, 1100, 0), FVector(0, 0, 300), 140.f, true, EFit::Height);
	// crystals: clusters of tilted glowing prisms
	const FLinearColor CrystalCol[4] = { FLinearColor(0.95f, 0.35f, 0.85f), FLinearColor(0.3f, 0.95f, 0.5f), FLinearColor(0.3f, 0.8f, 1.f), FLinearColor(0.75f, 0.5f, 1.f) };
	auto Crystal = [this, &R](const FVector& P, float H, const FLinearColor& Col)
	{
		for (int32 k = 0; k < 3; ++k)
		{
			const float h = H * (k == 0 ? 1.f : R.FRandRange(0.45f, 0.7f));
			AddBox(P + FVector(R.FRandRange(-25.f, 25.f), R.FRandRange(-25.f, 25.f), h * 0.4f), FVector(h * 0.22f, h * 0.22f, h), Col, FRotator(R.FRandRange(-25.f, 25.f), R.FRandRange(0.f, 90.f), R.FRandRange(-25.f, 25.f)), false);
		}
	};
	for (int32 i = 0; i < 9; ++i)
	{
		const FVector P = C + FRotator(0, 40.f * i + 15.f, 0).RotateVector(FVector(1050, 0, 0));
		BeginGlow(1.6f, 0.35f);
		Crystal(P, R.FRandRange(130.f, 200.f), CrystalCol[i % 4]);
		EndGlow();
		AddPointLight(P + FVector(0, 0, 140), CrystalCol[i % 4], 160.f, 900.f, 2);
	}
	BeginGroup(TEXT("crystal_loose"));
	BeginGlow(2.2f, 0.4f);
	AddBox(C + FVector(-200, 500, 40), FVector(26, 26, 90), FLinearColor(0.4f, 0.75f, 1.f), FRotator(30, 20, 60), false);
	EndGlow();
	AddPointLight(C + FVector(-200, 500, 120), FLinearColor(0.4f, 0.75f, 1.f), 250.f, 700.f, 2);
	EndGroup();
	AddZone(TEXT("cave"), C, 3300);
	Spot(TEXT("crystal_loose"), C.X - 200, 500, 80);
	BeginGroup(TEXT("crystal_little"));
	BeginGlow(2.f, 0.4f);
	AddBox(C + FVector(700, -1050, 150), FVector(14, 14, 50), FLinearColor(0.45f, 0.65f, 1.f), FRotator(15, 30, 0), false);
	EndGlow();
	EndGroup();
	Spot(TEXT("crystal_little"), C.X + 700, -1000, 150);
	// a pixel painting on the cave wall (rainbow stripes and a sun)
	const FLinearColor Px[5] = { FLinearColor(0.35f, 0.2f, 0.75f), FLinearColor(0.95f, 0.3f, 0.6f), FLinearColor(0.95f, 0.75f, 0.1f), FLinearColor(0.2f, 0.75f, 0.3f), FLinearColor(0.15f, 0.55f, 0.95f) };
	for (int32 y = 0; y < 5; ++y) for (int32 x = 0; x < 8; ++x)
		AddBox(C + FVector(1150, -260 + x * 40, 160 + (4 - y) * 40), FVector(10, 40, 40), (x >= 3 && x <= 4 && y >= 1 && y <= 2) ? FLinearColor(1.f, 0.9f, 0.2f) : Px[y], FRotator::ZeroRotator, false);
	Spot(TEXT("pixel_painting"), C.X + 1050, -100, 220);
	// a black tunnel (the grue lives here) and a little maze with dots and cherries
	AddSphere(C + FVector(500, 1250, 160), FVector(300, 160, 320), FLinearColor(0.005f, 0.005f, 0.008f), false);
	Spot(TEXT("grue_tunnel"), C.X + 500, 1150, 160);
	for (int32 i = 0; i < 8; ++i) AddSphere(C + FVector(-700 + i * 60, -1250, 140), FVector(14, 14, 14), FLinearColor(1.f, 0.85f, 0.6f), false);
	BeginGroup(TEXT("cherries"));
	for (int32 s = -1; s <= 1; s += 2) AddSphere(C + FVector(-180, -1250 + s * 14, 140), FVector(26, 26, 26), FLinearColor(0.85f, 0.05f, 0.08f), false);
	EndGroup();
	Spot(TEXT("pacman_wall"), C.X - 400, -1150, 140);
	Spot(TEXT("cave_c"), C.X - 600, 0);
}

void AWoS2ChapterOneWorld::Wilderness()
{
	// gentle hills, then trees, plants and rocks everywhere that is not a path, a house or a puzzle spot
	Mounds(FVector(-9000, 0, 0), 5200, 10);
	Mounds(FVector(-2000, 4000, 0), 9000, 14);
	Mounds(FVector(16000, 0, 0), 6000, 8);
	Mounds(FVector(0, 0, 0), 15000, 22);
	// forest edges and tree clusters
	ScatterTrees(FVector(-9000, 0, 0), 5200, 14, 11);
	ScatterTrees(FVector(-2000, 0, 0), 6200, 16, 12);
	ScatterTrees(FVector(0, 8200, 0), 4600, 12, 13);
	ScatterTrees(FVector(4500, 4000, 0), 4500, 10, 14);
	ScatterTrees(FVector(16500, 0, 0), 6000, 14, 15);
	ScatterTrees(FVector(0, 2500, 0), 14000, 60, 16);     // the woods all around (also beyond the walls)
	ScatterTrees(FVector(0, 2500, 0), 24000, 90, 17);
	// grass, ferns and bushes in clusters
	ScatterPlants(FVector(-9000, 0, 0), 5000, 1100, 21);
	ScatterPlants(FVector(0, 0, 0), 5600, 900, 22, 1.4f);
	ScatterPlants(FVector(0, 6000, 0), 6000, 700, 23);
	ScatterPlants(FVector(5500, -500, 0), 3800, 500, 24);
	ScatterPlants(FVector(16000, 0, 0), 5000, 600, 25);
	ScatterPlants(FVector(0, 2500, 0), 16000, 2200, 26, 0.7f);
	// rocks half in the ground, with small stones around them
	ScatterRocks(FVector(-9000, 0, 0), 5200, 22, 31, 120.f, 420.f);
	ScatterRocks(FVector(0, 2500, 0), 14000, 70, 32, 150.f, 600.f);
	ScatterRocks(FVector(16000, 0, 0), 5500, 30, 33, 200.f, 700.f);
	ScatterRocks(FVector(0, 0, 0), 6000, 40, 34, 40.f, 110.f, false);
	// fallen logs
	FRandomStream R(35);
	for (int32 i = 0, T = 0; i < 18 && T < 200; ++T)
	{
		const FVector P = FRotator(0, R.FRandRange(0.f, 360.f), 0).RotateVector(FVector(R.FRandRange(3000.f, 13000.f), 0, 0)) + FVector(0, 2500, 0);
		if (!IsClear(P, 250.f)) continue;
		++i;
		AddMeshI(i % 2 ? FVP_MESH("props/natural", "SM_PROP_treetrunk_01") : FVP_MESH("props/natural", "SM_PROP_treetrunk_03"), P, FVector(0, 0, R.FRandRange(60.f, 110.f)), R.FRandRange(0.f, 360.f), true, EFit::Height);
	}
	// far mountains standing on the land all around (never over the gorge)
	for (int32 i = 0; i < 26; ++i)
	{
		const float A = i * (360.f / 26.f) + R.FRandRange(-4.f, 4.f);
		const FVector P = FRotator(0, A, 0).RotateVector(FVector(R.FRandRange(26000.f, 32000.f), 0, 0)) + FVector(0, 2500, 0);
		if (P.X > 7500.f && P.X < 14000.f) continue;
		if (P.Y > 33000.f) continue;
		const float S = R.FRandRange(9000.f, 15000.f);
		AddMeshI(CliffMeshes[i % 4], FVector(P.X, P.Y, -S * 0.08f), FVector(S, S, S), R.FRandRange(0.f, 360.f), false, EFit::Uniform);
		// pine forest at their feet
		for (int32 k = 0; k < 10; ++k)
		{
			const FVector Q = P + FRotator(0, R.FRandRange(0.f, 360.f), 0).RotateVector(FVector(R.FRandRange(S * 0.45f, S * 0.8f), 0, 0));
			if (Q.X > 8500.f && Q.X < 13000.f) continue;
			AddMeshI(PineMeshes[R.RandRange(0, 5)], FVector(Q.X, Q.Y, -10), FVector(0, 0, R.FRandRange(1200.f, 2200.f)), R.FRandRange(0.f, 360.f), false, EFit::Height);
		}
	}
	AddZone(TEXT("leaves"), FVector(0, 2500, 0), 16000);
}

void AWoS2ChapterOneWorld::Room(const FVector& C, float SX, float SY, float H, const FLinearColor& Wall, const FLinearColor& Floor, bool bStoneFloor)
{
	// floor: dungeon tiles (library, temple) or warm planks; the plain box stays under it as the solid floor
	AddBox(C + FVector(0, 0, -10), FVector(SX, SY, 20), Floor);
	if (bStoneFloor) AddTiled(DUN("Floors", "SM_Tiled_Floor_3x3"), C + FVector(0, 0, 1), FVector(SX, SY, 4), 0.f, false);
	AddBox(C + FVector(0, 0, H + 10), FVector(SX, SY, 20), Wall * 0.7f);
	// walls: dungeon stone walls in front of the solid boxes (the boxes keep the room closed)
	const TCHAR* StoneWall = DUN("Walls", "SM_Stone_Wall_2x1");
	const bool bStone = HasMesh(StoneWall);
	const FLinearColor Back = bStone ? Wall * 0.5f : Wall;
	AddBox(C + FVector(0, SY / 2 + 30, H / 2), FVector(SX + 80, 20, H), Back);
	AddBox(C + FVector(0, -SY / 2 - 30, H / 2), FVector(SX + 80, 20, H), Back);
	AddBox(C + FVector(SX / 2 + 30, 0, H / 2), FVector(20, SY, H), Back);
	AddBox(C + FVector(-SX / 2 - 30, 0, H / 2), FVector(20, SY, H), Back);
	if (bStone)
	{
		AddTiled(StoneWall, C + FVector(0, SY / 2 + 5, H / 2), FVector(SX + 40, 30, H), 0.f, false);
		AddTiled(StoneWall, C + FVector(0, -SY / 2 - 5, H / 2), FVector(SX + 40, 30, H), 0.f, false);
		AddTiled(StoneWall, C + FVector(SX / 2 + 5, 0, H / 2), FVector(30, SY, H), 0.f, false);
		AddTiled(StoneWall, C + FVector(-SX / 2 - 5, 0, H / 2), FVector(30, SY, H), 0.f, false);
	}
	AddPointLight(C + FVector(0, 0, H - 60), FLinearColor(1.f, 0.82f, 0.6f), 400.f, FMath::Max(SX, SY) * 1.4f, 1);   // a candle-warm room light
	AddZoneBox(TEXT("indoor"), C + FVector(0, 0, H / 2), FVector(SX / 2 + 100, SY / 2 + 100, H));
	AddZoneBox(TEXT("wood"), C + FVector(0, 0, H / 2), FVector(SX / 2 + 100, SY / 2 + 100, H));
}


void AWoS2ChapterOneWorld::Library()
{
	// Elder Zooma's hut inside: the library (far away under the world, reached through the door)
	const FVector C(0, -40000, 0);
	Room(C, 1600, 1100, 520, FLinearColor(0.42f, 0.3f, 0.2f), FLinearColor(0.35f, 0.2f, 0.1f));
	const FLinearColor Books[6] = { FLinearColor(0.6f, 0.1f, 0.1f), FLinearColor(0.15f, 0.35f, 0.6f), FLinearColor(0.2f, 0.5f, 0.2f), FLinearColor(0.75f, 0.6f, 0.2f), FLinearColor(0.45f, 0.2f, 0.5f), FLinearColor(0.8f, 0.75f, 0.65f) };
	for (int32 s = 0; s < 4; ++s)
	{
		const float X = -650 + s * 433;
		if (s == 1 || s == 2) continue;   // the painting hangs in the middle
		const FVector SC = C + FVector(X, 500, 0);
		if (AddPanel(s == 0 ? DUN("Furniture", "SM_Bookshelf_A") : DUN("Furniture", "SM_Bookshelf_B"), SC + FVector(0, 20, 0), 300, 420, -90.f)) continue;
		AddBox(SC + FVector(0, 0, 200), FVector(260, 60, 400), DarkWood);
		for (int32 r = 0; r < 4; ++r)
			for (int32 b = 0; b < 9; ++b)
				AddBox(SC + FVector(-110 + b * 27, -30, 60 + r * 95), FVector(22, 10, 70 + (b % 3) * 6), Books[(b + r + s) % 6], FRotator::ZeroRotator, false);
	}
	Spot(TEXT("games_shelf"), C.X - 650, C.Y + 400, 200);
	Spot(TEXT("zork_book"), C.X + 650, C.Y + 400, 200);
	// the painting of the three-headed monkey (from the PC art)
	AddBox(C + FVector(0, 545, 300), FVector(260, 10, 300), FLinearColor(0.75f, 0.58f, 0.2f), FRotator::ZeroRotator, false);
	AddPicture(C + FVector(0, 535, 300), FRotator(0, -90, 0), FVector2D(220, 260), TEXT("WoS2/cards/monkey_painting.png"));
	Spot(TEXT("monkey_painting"), C.X, C.Y + 440, 280);
	// bench with a red cushion, lectern with the Garden Lore book, a green desk lamp
	if (AddMesh(DUN("Furniture", "SM_Table_Large"), C + FVector(-200, 0, 0), FVector(300, 140, 0), 0.f, true, EFit::Uniform))
	{
		AddMesh(DUN("Furniture", "SM_Chair"), C + FVector(-200, -150, 0), FVector(0, 0, 110), 90.f, true, EFit::Height);
		AddMesh(DUN("Props", "SM_Book_Red"), C + FVector(-240, 20, 80), FVector(0, 0, 10), 30.f, false, EFit::Height);
		AddMesh(DUN("Lighting", "SM_Candle_Dish"), C + FVector(-120, 20, 80), FVector(0, 0, 30), 0.f, false, EFit::Height);
	}
	else
	{
		AddBox(C + FVector(-200, 0, 45), FVector(260, 90, 90), DarkWood);
		AddBox(C + FVector(-200, 0, 95), FVector(240, 80, 14), FLinearColor(0.7f, 0.08f, 0.08f), FRotator::ZeroRotator, false);
	}
	if (AddMesh(DUN("Furniture", "SM_Table_Small"), C + FVector(450, 50, 0), FVector(100, 100, 0), 0.f, true, EFit::Uniform))
		AddMesh(DUN("Props", "SM_Book_Green"), C + FVector(450, 50, 90), FVector(0, 0, 14), 0.f, false, EFit::Height);   // Garden Lore
	else
	{
		AddBox(C + FVector(450, 50, 60), FVector(70, 70, 120), DarkWood);
		AddBox(C + FVector(450, 50, 126), FVector(80, 70, 10), FLinearColor(0.55f, 0.35f, 0.15f), FRotator(0, 0, -15), false);
	}
	AddMesh(DUN("Lighting", "SM_Fire_Dish"), C + FVector(650, -380, 0), FVector(0, 0, 120), 0.f, true, EFit::Height);
	AddPointLight(C + FVector(650, -380, 140), FLinearColor(1.f, 0.6f, 0.25f), 160.f, 700.f, 1);
	Spot(TEXT("garden_lore"), C.X + 450, C.Y + 50, 130);
	BeginGroup(TEXT("brass_lamp"));
	AddCylinder(C + FVector(-600, -300, 60), 40, 30, FLinearColor(0.8f, 0.6f, 0.2f), false);
	AddSphere(C + FVector(-600, -300, 90), FVector(30, 30, 40), FLinearColor(0.85f, 0.65f, 0.25f), false);
	EndGroup();
	AddBox(C + FVector(-600, -300, 20), FVector(120, 120, 40), DarkWood);
	Spot(TEXT("brass_lamp"), C.X - 600, C.Y - 300, 80);
	if (!AddPanel(DUN("Doors_And_Doorways", "SM_Door_Arched"), C + FVector(0, -560, 0), 180, 260, 90.f, false))
		AddBox(C + FVector(0, -560, 110), FVector(160, 10, 220), DarkWood, FRotator::ZeroRotator, false);   // the door
	Spot(TEXT("library_exit"), C.X, C.Y - 500, 110);
	Spot(TEXT("library_in"), C.X, C.Y - 380, 0, 90);
	Spot(TEXT("library_c"), C.X, C.Y);
	Spot(TEXT("zooma_spot"), C.X + 250, C.Y + 250, 0, -90);
}

void AWoS2ChapterOneWorld::Workshop()
{
	// Bix's workshop inside (far away under the world)
	const FVector C(6000, -40000, 0);
	Room(C, 1600, 1100, 480, FLinearColor(0.33f, 0.2f, 0.11f), FLinearColor(0.3f, 0.18f, 0.09f), false);
	AddTiled(FVP_MESH("props/construction", "SM_PROP_foundation_wood_01"), C + FVector(0, 0, -2), FVector(1600, 1100, 6), 0.f, false);
	// gears on the wall
	for (int32 i = 0; i < 3; ++i)
	{
		const FVector G = C + FVector(-500 + i * 520, 540, 330 + (i % 2) * 50);
		const float D = 150.f - i * 30.f;
		AddShape(EStronkieShape::Cylinder, G, FVector(D, D, 20), FRotator(0, 0, 90), FLinearColor(0.6f, 0.45f, 0.2f), false);   // facing into the room
		AddShape(EStronkieShape::Cylinder, G - FVector(0, 6, 0), FVector(D * 0.3f, D * 0.3f, 24), FRotator(0, 0, 90), FLinearColor(0.35f, 0.25f, 0.1f), false);
		for (int32 t = 0; t < 8; ++t)   // teeth
			AddBox(G + FRotator(0, 0, 0).RotateVector(FVector(FMath::Cos(t * PI / 4) * D * 0.55f, 0, FMath::Sin(t * PI / 4) * D * 0.55f)), FVector(D * 0.18f, 18, D * 0.18f), FLinearColor(0.55f, 0.4f, 0.18f), FRotator(t * 45.f, 0, 0), false);
	}
	// workbench with coloured blocks + the GURU MEDITATION stone tablet
	AddBox(C + FVector(-200, 250, 90), FVector(700, 160, 20), FLinearColor(0.5f, 0.32f, 0.15f));
	for (int32 s = -1; s <= 1; s += 2) AddBox(C + FVector(-200 + s * 320, 250, 40), FVector(20, 140, 80), DarkWood, FRotator::ZeroRotator, false);
	const FLinearColor Blk[4] = { FLinearColor(0.95f, 0.95f, 0.95f), FLinearColor(1.f, 0.8f, 0.1f), FLinearColor(0.4f, 0.75f, 0.95f), FLinearColor(0.9f, 0.2f, 0.15f) };
	for (int32 i = 0; i < 4; ++i) AddBox(C + FVector(-450 + i * 120, 250, 125), FVector(50, 50, 50), Blk[i], FRotator::ZeroRotator, false);
	AddBox(C + FVector(60, 280, 150), FVector(120, 14, 100), FLinearColor(0.35f, 0.35f, 0.38f), FRotator(0, 0, -10), false);
	AddSign(C + FVector(60, 272, 155), FRotator(0, -90, 0), FVector2D(110, 90), TEXT("GURU MEDITATION\n#00000004"), FLinearColor(0.95f, 0.1f, 0.05f), FLinearColor(0.02f, 0.02f, 0.02f));
	Spot(TEXT("guru_tablet"), C.X + 60, C.Y + 200, 150);
	// crates stacked like falling blocks (Stronkie's Blocks)
	const int32 Shape[7][2] = { {0,0},{1,0},{2,0},{1,1}, {4,0},{4,1},{5,1} };
	const FLinearColor TC[2] = { FLinearColor(0.6f, 0.2f, 0.75f), FLinearColor(0.2f, 0.7f, 0.25f) };
	for (int32 i = 0; i < 7; ++i)
		AddBox(C + FVector(-650 + Shape[i][0] * 62, -300, 31 + Shape[i][1] * 62), FVector(60, 60, 60), TC[i < 4 ? 0 : 1]);
	Spot(TEXT("block_crates"), C.X - 500, C.Y - 300, 80);
	// the junk pile: barrels, buckets, boxes, sacks, a cart wheel ...
	static const TCHAR* const Junk[10] = { FVP_MESH("props/container", "SM_PROP_barrel_03"), FVP_MESH("props/container", "SM_PROP_bucket_02"),
		FVP_MESH("props/container", "SM_PROP_box_03"), FVP_MESH("props/food", "SM_PROP_sack_05"), FVP_MESH("props/vehicles", "SM_PROP_cart_wheel_small"),
		FVP_MESH("props/container", "SM_PROP_basket_02"), FVP_MESH("props/deco", "SM_PROP_pan"), FVP_MESH("props/container", "SM_PROP_crate_01"),
		FVP_MESH("props/deco", "SM_PROP_pitchfork"), FVP_MESH("props/deco", "SM_PROP_ladder") };
	const bool bJunk = HasMesh(Junk[0]);
	for (int32 i = 0; i < 10 && bJunk; ++i)
	{
		const FVector J = C + FVector(500 + FMath::Sin(i * 1.7f) * 170, 300 + FMath::Cos(i * 2.3f) * 120, (i > 6) ? 60.f : 0.f);
		AddMesh(Junk[i], J, FVector(0, 0, i == 9 ? 220.f : (i == 8 ? 170.f : 80.f)), i * 47.f, i < 4, EFit::Height, (i >= 8) ? 65.f : 0.f, (i == 4) ? 80.f : 0.f);
	}
	for (int32 i = 0; i < 16 && !bJunk; ++i)
	{
		const FVector J = C + FVector(500 + FMath::Sin(i * 1.7f) * 160, 300 + FMath::Cos(i * 2.3f) * 120, 30 + (i % 4) * 25);
		if (i % 3 == 0) AddBox(J, FVector(70, 50, 40), FLinearColor(0.5f, 0.5f, 0.55f), FRotator(i * 13, i * 31, 0), false);
		else if (i % 3 == 1) AddCylinder(J, 50, 20, FLinearColor(0.55f, 0.4f, 0.2f), false);
		else AddSphere(J, FVector(50, 40, 30), FLinearColor(0.4f, 0.42f, 0.45f), false);
	}
	Spot(TEXT("junk_pile"), C.X + 500, C.Y + 300, 80);
	// shelf with Kickstart disks, a joystick, an RC car
	AddBox(C + FVector(-700, 100, 150), FVector(60, 300, 14), DarkWood, FRotator::ZeroRotator, false);
	for (int32 i = 0; i < 5; ++i) AddBox(C + FVector(-700, -20 + i * 40, 175), FVector(40, 6, 40), FLinearColor(0.15f, 0.2f, 0.7f), FRotator::ZeroRotator, false);
	Spot(TEXT("kickstart_shelf"), C.X - 650, C.Y + 100, 170);
	BeginGroup(TEXT("competition_pro"));
	AddBox(C + FVector(-120, 220, 112), FVector(50, 50, 12), FLinearColor(0.05f, 0.05f, 0.05f), FRotator::ZeroRotator, false);
	AddCylinder(C + FVector(-120, 220, 135), 10, 40, FLinearColor(0.1f, 0.1f, 0.1f), false);
	AddSphere(C + FVector(-140, 200, 122), FVector(12, 12, 8), FLinearColor(0.9f, 0.1f, 0.1f), false);
	EndGroup();
	Spot(TEXT("competition_pro"), C.X - 120, C.Y + 220, 120);
	AddBox(C + FVector(300, -350, 20), FVector(80, 45, 25), FLinearColor(0.9f, 0.4f, 0.05f), FRotator::ZeroRotator, false);
	for (int32 x = -1; x <= 1; x += 2) for (int32 y = -1; y <= 1; y += 2) AddCylinder(C + FVector(300 + x * 30, -350 + y * 24, 12), 22, 10, FLinearColor(0.05f, 0.05f, 0.05f), false);
	Spot(TEXT("rc_car"), C.X + 300, C.Y - 350, 40);
	AddMesh(FVP_MESH("props/container", "SM_PROP_barrel_05"), C + FVector(-700, -450, 0), FVector(0, 0, 110), 0.f, true, EFit::Height);
	AddMesh(FVP_MESH("props/container", "SM_PROP_box_04"), C + FVector(700, -430, 0), FVector(0, 0, 80), 25.f, true, EFit::Height);
	AddMesh(FVP_MESH("props/furniture", "SM_PROP_stool_01"), C + FVector(-200, 120, 0), FVector(0, 0, 60), 0.f, true, EFit::Height);
	if (!AddPanel(DUN("Doors_And_Doorways", "SM_Door_Standard"), C + FVector(0, -560, 0), 180, 250, 90.f, false))
		AddBox(C + FVector(0, -560, 110), FVector(160, 10, 220), DarkWood, FRotator::ZeroRotator, false);
	Spot(TEXT("workshop_exit"), C.X, C.Y - 500, 110);
	Spot(TEXT("workshop_in"), C.X, C.Y - 380, 0, 90);
	Spot(TEXT("workshop_c"), C.X, C.Y);
	Spot(TEXT("bix_spot"), C.X + 200, C.Y + 80, 0, -90);
}
