// World of Stronkie 2 - the world (Chapter One places). See WoS2ChapterOneWorld.h
// Everything you see comes from the asset packs; the basic shapes are only a fallback when a pack is missing.
#include "WoS2ChapterOneWorld.h"
#include "Components/StaticMeshComponent.h"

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
	Clear.Reset(); PathLines.Reset(); PathWidths.Reset(); Pads.Reset(); SoilSpots.Reset();
	bFollowGround = false;
	Layout();           // terraces and soil first: the hills depend on them
	VillagePaths();     // the paths are painted into the ground
	Terrain();          // the hills (with collision)
	bFollowGround = true;   // from here on everything stands on the hills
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
	DecoratePaths(); // lamps, plants and little things along every path
	Townsfolk();
	Wilderness();   // trees, plants, rocks, mountains: last, so they keep clear of everything above
	PlayerStart = Lift(FVector(-9500, 0, 120));
	PlayerStartYaw = 0.f;
	bFollowGround = false;
}

// ----------------------------------------------------------------- the ground: hills, terraces, the gorge

namespace
{
	// the hilly part of the world (outside it the land is flat and far away)
	const float TMinX = -20000.f, TMaxX = 24000.f, TMinY = -16000.f, TMaxY = 20000.f;
	const float GorgeX = 10750.f, GorgeRim = 1300.f, GorgeFloor = 330.f, GorgeBottomZ = -650.f;
	// house places: where, size, terrace height (some higher, some lower)
	struct FHouseSite { FVector At; float Size; int32 Variant; float Level; };
	const FHouseSite HouseSites[10] = {
		{ FVector(-1550, 3000, 0), 1150.f, 0, 170.f },    // Elder Zooma (the biggest)
		{ FVector(1550, 2950, 0), 980.f, 1, 130.f },      // Bix's workshop
		{ FVector(-3650, 1300, 0), 900.f, 2, -110.f },
		{ FVector(3700, 1250, 0), 900.f, 3, 210.f },
		{ FVector(-3800, -1350, 0), 850.f, 4, 90.f },
		{ FVector(3850, -1500, 0), 850.f, 5, -130.f },
		{ FVector(-4400, 4000, 0), 820.f, 6, 260.f },
		{ FVector(2500, -4400, 0), 820.f, 7, 60.f },
		{ FVector(6300, 3000, 0), 860.f, 2, 180.f },
		{ FVector(-2700, -4400, 0), 820.f, 3, -100.f } };
}

void AWoS2ChapterOneWorld::Layout()
{
	// terraces: flat places on the hills (the later ones win where they overlap)
	Pad(FVector(-9500, 0, 0), 1300.f, 0.f, 1400.f);        // landing site
	Pad(FVector(-10400, -900, 0), 1100.f, 0.f, 900.f);     // the STARRAVEN
	Pad(FVector(-8400, 1500, 0), 400.f, 40.f, 600.f);      // mushroom
	Pad(FVector(-11800, 2100, 0), 600.f, 60.f, 800.f);     // purple tree
	Pad(FVector(0, 0, 0), 2400.f, 0.f, 1500.f);            // Village Square
	for (const FHouseSite& H : HouseSites) Pad(H.At, H.Size * 0.72f, H.Level, 900.f);
	Pad(FVector(-4600, 2400, 0), 700.f, 0.f, 800.f);       // Lookout Tower
	Pad(FVector(0, 8200, 0), 2150.f, 150.f, 1200.f, 0.035f);   // Moonflower Garden: a gentle slope
	Pad(FVector(9050, 0, 0), 700.f, 0.f, 900.f);           // zip line start
	Pad(FVector(12400, 0, 0), 600.f, 0.f, 900.f);          // zip line end
	Pad(FVector(15600, 0, 0), 2700.f, 0.f, 1500.f);        // Crystal Cave
	// brown soil
	Soil(FVector(-10400, -900, 0), 900.f, 700.f);   // scorched landing ground
	FRandomStream R(4242);
	for (int32 b = 0; b < 4; ++b)
	{
		const FVector BC = FVector(0, 8200, 0) + FRotator(0, 45.f + b * 90.f + R.FRandRange(-12.f, 12.f), 0).RotateVector(FVector(R.FRandRange(1000.f, 1250.f), 0, 0));
		Soil(BC, R.FRandRange(420.f, 520.f), R.FRandRange(300.f, 380.f));   // flower beds (same numbers as Garden())
	}
}

float AWoS2ChapterOneWorld::GroundHeight(float X, float Y) const
{
	if (X < TMinX || X > TMaxX || Y < TMinY || Y > TMaxY) return 0.f;
	// rolling hills, 2 - 4 m, fading out to the flat far land at the edges
	const float Edge = FMath::Min(FMath::Min(X - TMinX, TMaxX - X), FMath::Min(Y - TMinY, TMaxY - Y));
	float H = 150.f * FMath::Sin(X / 2600.f + 0.7f) * FMath::Cos(Y / 3100.f - 0.4f)
		+ 95.f * FMath::Sin((X + Y) / 1900.f + 1.3f)
		+ 55.f * FMath::Sin((X * 0.6f - Y) / 1300.f)
		+ 25.f * FMath::Sin(X / 610.f) * FMath::Cos(Y / 730.f);
	H *= FMath::SmoothStep(0.f, 3500.f, Edge);
	// terraces
	for (const FPad& P : Pads)
	{
		const float D = FVector::Dist2D(P.C, FVector(X, Y, 0));
		if (D > P.R + P.Blend) continue;
		const float W = 1.f - FMath::SmoothStep(P.R, P.R + P.Blend, D);
		H = FMath::Lerp(H, P.Level + P.TiltY * (Y - P.C.Y), W);
	}
	// the gorge: a deep V with a narrow flat bottom for the stream, closing at both ends
	const float DX = FMath::Abs(X - GorgeX);
	if (DX < GorgeRim)
	{
		const float AlongY = 1.f - FMath::SmoothStep(10000.f, 13000.f, FMath::Abs(Y));
		const float V = FMath::Clamp((GorgeRim - DX) / (GorgeRim - GorgeFloor), 0.f, 1.f);
		const float Rough = 1.f + 0.06f * FMath::Sin(Y / 230.f + X / 170.f);
		H = FMath::Lerp(H, GorgeBottomZ, FMath::Min(1.f, V * Rough) * AlongY);
	}
	return H;
}

void AWoS2ChapterOneWorld::Terrain()
{
	// the hills, painted: grass, gravel paths, the paving-stone square, rock where it is steep, brown soil
	TArray<FStronkieTerrainLayer> L;
	L.Add({ TexGrass, 650.f, GrassTint });                                   // 0 grass
	L.Add({ TexGravel, 300.f, Gravel });                                     // 1 path
	L.Add({ TexPaving, 260.f, Paving });                                     // 2 square
	L.Add({ TexCliff, 650.f, FLinearColor(0.82f, 0.76f, 0.72f), true });      // 3 rock (texture from the side: no stripes)
	L.Add({ TexDirt, 260.f, FLinearColor(0.62f, 0.46f, 0.34f) });            // 4 soil
	// bounding boxes of the paths, for speed
	TArray<FBox2D> PB;
	for (int32 i = 0; i < PathLines.Num(); ++i)
	{
		FBox2D B(ForceInit);
		for (const FVector& V : PathLines[i]) B += FVector2D(V);
		PB.Add(B.ExpandBy(PathWidths[i]));
	}
	AddTerrain(FVector2D(TMinX, TMinY), FVector2D(TMaxX, TMaxY), 150.f, L, [this, &PB](const FVector& C, const FVector& N) -> int32
	{
		if (N.Z < 0.8f) return 3;
		if (FMath::Abs(C.X - GorgeX) < GorgeRim && FMath::Abs(C.Y) < 12000.f) return C.Z < GorgeBottomZ + 60.f ? 4 : 3;
		// (roads and the square have their own smooth surfaces on top: AddRibbon / AddGroundDisc)
		for (const FVector4& S : SoilSpots)
		{
			const float DXs = (C.X - S.X) / S.Z, DYs = (C.Y - S.Y) / S.W;
			if (DXs * DXs + DYs * DYs < 1.f + 0.08f * FMath::Sin(C.X / 90.f)) return 4;
		}
		return 0;
	});
	// the square and every road: smooth surfaces lying on the ground, round edges (no squares)
	AddGroundDisc(FVector::ZeroVector, 2300.f, TexPaving, 260.f, Paving, 2.f);
	for (int32 i = 0; i < PathLines.Num(); ++i) AddRibbon(PathLines[i], PathWidths[i], TexGravel, 300.f, Gravel, 3.f + 0.3f * (i % 6));
	// flat land all around the hills, out to the mountains
	BeginTexture(TexGrass, 650.f);
	AddBox(FVector(-32500, 3500, -100), FVector(25000, 67000, 200), GrassTint);    // west
	AddBox(FVector(34500, 3500, -100), FVector(21000, 67000, 200), GrassTint);     // east
	AddBox(FVector(2000, -23000, -100), FVector(44000, 14000, 200), GrassTint);    // south
	AddBox(FVector(2000, 28500, -100), FVector(44000, 17000, 200), GrassTint);     // north
	EndTexture();
	// two moons in the sky (far away and huge)
	BeginGlow(1.6f, 0.f);
	AddSphere(FVector(-7000, 30000, 16000), FVector(4800, 4800, 4800), FLinearColor(0.95f, 0.94f, 0.88f), false);
	AddSphere(FVector(5500, 33000, 12500), FVector(2800, 2800, 2800), FLinearColor(0.86f, 0.88f, 0.95f), false);
	EndGlow();
	AddSpot(TEXT("moons"), FVector(-1500, 31000, 14000), 0.f);
	// the edge of the world: invisible walls (the land carries on far beyond, so you never see an end)
	const float XMin = -15500, XMax = 19000, YMin = -10500, YMax = 15500;
	AddInvisibleWall(FVector((XMin + XMax) / 2, YMin, 500), FVector(XMax - XMin, 50, 3000), FRotator::ZeroRotator);
	AddInvisibleWall(FVector((XMin + XMax) / 2, YMax, 500), FVector(XMax - XMin, 50, 3000), FRotator::ZeroRotator);
	AddInvisibleWall(FVector(XMin, (YMin + YMax) / 2, 500), FVector(50, YMax - YMin, 3000), FRotator::ZeroRotator);
	AddInvisibleWall(FVector(XMax, (YMin + YMax) / 2, 500), FVector(50, YMax - YMin, 3000), FRotator::ZeroRotator);
}

// ----------------------------------------------------------------- helpers

float AWoS2ChapterOneWorld::Bury(const FVector& P, float S) const
{
	// the ground under the middle minus the lowest ground under the rock's edge
	const float H0 = GroundHeight(P.X, P.Y);
	float Lo = H0;
	for (int32 k = 0; k < 8; ++k)
	{
		const FVector E = P + FRotator(0, k * 45.f, 0).Vector() * S * 0.45f;
		Lo = FMath::Min(Lo, GroundHeight(E.X, E.Y));
	}
	return H0 - Lo;
}

void AWoS2ChapterOneWorld::LavenderField(const FVector& C, float RX, float RY, float RowYaw, int32 FSeed)
{
	// a lavender field: round bushes in loose, slightly wavy rows, purple spikes on a green base
	FRandomStream R(FSeed);
	const FRotator Rot(0, RowYaw, 0);
	for (float Y = -RY; Y <= RY; Y += 130.f)
		for (float X = -RX; X <= RX; X += R.FRandRange(90.f, 125.f))
		{
			if (FMath::Square(X / RX) + FMath::Square(Y / RY) > 1.f + 0.15f * FMath::Sin(X * 0.01f + Y * 0.013f)) continue;
			const FVector P = C + Rot.RotateVector(FVector(X, Y + 30.f * FMath::Sin(X / 300.f), 0)) + FVector(R.FRandRange(-20.f, 20.f), R.FRandRange(-20.f, 20.f), 0);
			if (!IsClear(P, 40.f)) continue;
			// one lavender bush: 9 - 13 thin green stems fanning out, each ending in a long purple flower spike
			const float S = R.FRandRange(55.f, 85.f);
			AddMeshI(FVP_MESH("environment", "SM_ENV_PLANT_grass_village"), P, FVector(0, 0, S * 0.55f), R.FRandRange(0.f, 360.f), false, EFit::Height);
			for (int32 k = 0, N = R.RandRange(9, 13); k < N; ++k)
			{
				const FRotator D(R.FRandRange(-26.f, 26.f), R.FRandRange(0.f, 360.f), 0.f);
				const float Hs = S * R.FRandRange(0.75f, 1.05f);
				const FVector Base = P + FVector(R.FRandRange(-6.f, 6.f), R.FRandRange(-6.f, 6.f), 0);
				const FVector Top = Base + D.RotateVector(FVector(0, 0, Hs));
				AddShape(EStronkieShape::Cylinder, (Base + Top) * 0.5f, FVector(1.4f, 1.4f, Hs), D, FLinearColor(0.3f, 0.45f, 0.28f), false);
				AddShape(EStronkieShape::Sphere, Top + D.RotateVector(FVector(0, 0, 9.f)), FVector(4.f, 4.f, 21.f), D, (k % 3) ? FLinearColor(0.46f, 0.3f, 0.8f) : FLinearColor(0.58f, 0.4f, 0.9f), false);
			}
			if (R.FRand() < 0.08f) Flower(P + FVector(R.FRandRange(-50.f, 50.f), 55.f, 0), FLinearColor(1.f, 1.f, 1.f), R.FRandRange(20.f, 30.f), 9.f, 2);   // a white daisy
			if (R.FRand() < 0.06f) FlowerPoints.Add(Lift(P + FVector(0, 0, S * 0.9f)));
		}
}

void AWoS2ChapterOneWorld::PurpleTree(const FVector& At, float H, int32 TSeed)
{
	// a twisted tree with a purple crown (the trees of Stronkie): the trunk winds up in a few bends
	FRandomStream R(TSeed);
	const FLinearColor Bark(0.26f, 0.15f, 0.24f), Leaf1(0.42f, 0.22f, 0.62f), Leaf2(0.55f, 0.3f, 0.75f), Leaf3(0.34f, 0.18f, 0.52f);
	FVector P = At - FVector(0, 0, 20.f);
	const float Phase = R.FRandRange(0.f, 6.f);
	const int32 Segs = 7;
	FVector Top = P;
	for (int32 i = 0; i < Segs; ++i)
	{
		const float T = (float)(i + 1) / Segs;
		const FVector N = At + FVector(FMath::Sin(Phase + T * 4.f) * H * 0.09f, FMath::Cos(Phase * 1.3f + T * 3.5f) * H * 0.07f, T * H * 0.62f);
		const float Thick = FMath::Lerp(H * 0.075f, H * 0.035f, T);
		AddShape(EStronkieShape::Cylinder, (P + N) * 0.5f, FVector(Thick, Thick, (N - P).Size() + Thick * 0.5f), FRotationMatrix::MakeFromZ((N - P).GetSafeNormal()).Rotator(), Bark, true);
		P = N; Top = N;
	}
	// a few branches and the crown of round purple clumps
	BeginSway(4.f);
	for (int32 b = 0; b < 4; ++b)
	{
		const FRotator BR(R.FRandRange(25.f, 50.f), R.FRandRange(0.f, 360.f), 0);
		const FVector BE = Top - FVector(0, 0, H * 0.08f) + BR.Vector() * H * 0.25f + FVector(0, 0, H * 0.08f);
		AddShape(EStronkieShape::Cylinder, (Top + BE) * 0.5f, FVector(H * 0.025f, H * 0.025f, (BE - Top).Size()), FRotationMatrix::MakeFromZ((BE - Top).GetSafeNormal()).Rotator(), Bark, false);
		for (int32 k = 0; k < 3; ++k)
		{
			const float S = H * R.FRandRange(0.16f, 0.26f);
			AddShape(EStronkieShape::Sphere, BE + FVector(R.FRandRange(-1.f, 1.f), R.FRandRange(-1.f, 1.f), R.FRandRange(-0.3f, 0.6f)) * H * 0.1f, FVector(S, S, S * 0.8f),
				FRotator(0, R.FRandRange(0.f, 360.f), 0), (k == 0) ? Leaf1 : (k == 1 ? Leaf2 : Leaf3), false);
		}
	}
	for (int32 k = 0; k < 4; ++k)
	{
		const float S = H * R.FRandRange(0.2f, 0.3f);
		AddShape(EStronkieShape::Sphere, Top + FVector(R.FRandRange(-0.1f, 0.1f) * H, R.FRandRange(-0.1f, 0.1f) * H, R.FRandRange(0.05f, 0.15f) * H), FVector(S, S, S * 0.8f), FRotator::ZeroRotator, k % 2 ? Leaf1 : Leaf2, false);
	}
	EndSway();
	KeepClear(At, H * 0.12f + 60.f);
}

void AWoS2ChapterOneWorld::SpecialDoor(const FVector& Door, float FaceYaw, const FLinearColor& Glow, const TCHAR* Title, bool bWheel)
{
	// the houses you can go into stand out: a stone arch in front of the door, glowing lanterns, banners,
	// a carpet path to the square and a big sign - no other house has these
	const FRotator R(0, FaceYaw, 0);
	const FVector Fwd = R.Vector(), Side = FRotator(0, FaceYaw + 90.f, 0).Vector();
	AddPanel(DUN("Doors_And_Doorways", "SM_Archway_Arched"), Door + Fwd * 60.f, 330, 380, FaceYaw, false);
	for (int32 s = -1; s <= 1; s += 2)
	{
		const FVector L = Door + Fwd * 90.f + Side * s * 230.f;
		if (!AddMesh(FVP_MESH("props/light", "SM_PROP_lantern_02"), L, FVector(0, 0, 160), FaceYaw, true, EFit::Height)) AddCylinder(L + FVector(0, 0, 80), 16, 160, DarkWood);
		BeginGlow(2.5f, 0.3f);
		AddSphere(L + FVector(0, 0, 175), FVector(34, 34, 40), Glow, false);
		EndGlow();
		AddPointLight(L + FVector(0, 0, 180), Glow, 60.f, 500.f, 1);
		// a tall banner in the house colour
		AddCylinder(Door + Fwd * 40.f + Side * s * 330.f + FVector(0, 0, 230), 10, 460, DarkWood);
		BeginSway(5.f);
		AddBox(Door + Fwd * 48.f + Side * s * 330.f + FVector(0, 0, 330), FVector(6, 90, 200), Glow * 0.8f, R, false);
		EndSway();
	}
	// carpet from the square to the door
	AddBox(Door + Fwd * 300.f + FVector(0, 0, 2), FVector(520, 150, 3), Glow * 0.55f, R, false);
	// the sign over the arch
	AddSign(Door + Fwd * 75.f + FVector(0, 0, 420), R, FVector2D(300, 70), Title, FLinearColor(1.f, 0.95f, 0.8f), Glow * 0.45f);
	if (bWheel)
	{
		// Bix's big turning wheel beside the door (you hear the workshop from far)
		AddCylinder(Door + Fwd * 50.f - Side * 470.f + FVector(0, 0, 150), 30, 300, DarkWood);
		if (UStaticMeshComponent* Wh = AddMesh(FVP_MESH("buildings", "SM_BLD_waterwheel"), Door + Fwd * 60.f - Side * 470.f + FVector(0, 0, 120), FVector(0, 0, 330), FaceYaw, false, EFit::Height))
			AddSpin(Wh, 40.f);
	}
	else
	{
		// Elder Zooma: a glowing star floating over the door
		BeginGlow(3.f, 0.5f);
		AddSphere(Door + Fwd * 60.f + FVector(0, 0, 560), FVector(46, 46, 46), Glow * 1.2f, false);
		EndGlow();
		AddPointLight(Door + Fwd * 60.f + FVector(0, 0, 560), Glow, 80.f, 700.f, 2);
	}
	KeepClear(Door + Fwd * 200.f, 420.f);
}

void AWoS2ChapterOneWorld::Townsfolk()
{
	// the walking rounds of the villagers (they stop on every point for a few seconds)
	auto Route = [this](std::initializer_list<FVector> Pts)
	{
		TArray<FVector> L;
		for (const FVector& P : Pts) L.Add(Lift(P));
		TownsfolkRoutes.Add(L);
	};
	Route({ FVector(-900, -1700, 0), FVector(1050, -1550, 0), FVector(1900, 300, 0), FVector(600, 1650, 0), FVector(-1700, 900, 0) });   // round the square
	Route({ FVector(1600, 1500, 0), FVector(-1200, 1900, 0), FVector(-1900, -700, 0), FVector(900, -1900, 0) });
	Route({ FVector(-2500, -250, 0), FVector(-5200, -150, 0), FVector(-7000, 300, 0), FVector(-4200, 1400, 0) });                    // to the meadow
	Route({ FVector(2400, 150, 0), FVector(5200, 250, 0), FVector(7600, -150, 0), FVector(4300, -900, 0) });                         // to the gorge
	Route({ FVector(150, 2500, 0), FVector(-200, 4800, 0), FVector(150, 6700, 0), FVector(500, 7700, 0) });                          // to the garden
	Route({ FVector(2900, 600, 0), FVector(3300, -2700, 0), FVector(1500, -3600, 0), FVector(400, -2400, 0) });
	Route({ FVector(-2900, 600, 0), FVector(-2900, -2700, 0), FVector(-1500, -3400, 0), FVector(-700, -2300, 0) });
}

void AWoS2ChapterOneWorld::DecoratePaths()
{
	// along every path: grass tufts, ferns, little flowers and stones on both edges, now and then a barrel,
	// a fence piece or a signpost - and street lamps that light up in the evening
	FRandomStream R(31337);
	static const TCHAR* const Props[6] = { FVP_MESH("props/container", "SM_PROP_barrel_01"), FVP_MESH("props/natural", "SM_PROP_hay_04"),
		FVP_MESH("props/construction", "SM_PROP_fence_v01_02"), FVP_MESH("props/container", "SM_PROP_box_02"), FVP_MESH("props/natural", "SM_PROP_stone_02"),
		FVP_MESH("props/natural", "SM_PROP_PLANT_pot_v3_02") };
	static const float PropH[6] = { 90.f, 110.f, 120.f, 60.f, 60.f, 90.f };
	auto SpotFree = [this](const FVector& P, float Rad)
	{
		for (const FVector4& C : Clear) if (FVector::DistSquared2D(P, FVector(C.X, C.Y, 0)) < FMath::Square(C.Z + Rad)) return false;
		return FMath::Abs(P.X - GorgeX) > GorgeRim + 100.f || FMath::Abs(P.Y) > 13000.f;
	};
	int32 Lamps = 0;
	for (int32 p = 0; p < PathLines.Num(); ++p)
	{
		const TArray<FVector>& L = PathLines[p];
		const float Half = PathWidths[p] * 0.5f;
		float Along = 0.f, NextLamp = 500.f, NextProp = R.FRandRange(600.f, 1400.f);
		int32 LampSide = (p % 2) ? 1 : -1;
		for (int32 i = 1; i + 1 < L.Num(); ++i)
		{
			Along += FVector::Dist2D(L[i - 1], L[i]);
			const FVector Dir = (L[i + 1] - L[i - 1]).GetSafeNormal2D();
			const FVector Side(-Dir.Y, Dir.X, 0.f);
			// plants on both edges, every metre a little something
			for (int32 s = -1; s <= 1; s += 2)
			{
				const FVector E = L[i] + Side * s * (Half + R.FRandRange(10.f, 110.f)) + Dir * R.FRandRange(-40.f, 40.f);
				if (!SpotFree(E, 30.f) || R.FRand() < 0.08f) continue;
				const float Roll = R.FRand();
				if (Roll < 0.55f)
				{
					const FPlant& Pl = PickPlant(R, false);
					AddMeshI(Pl.Mesh, E, FVector(0, 0, R.FRandRange(Pl.Min, Pl.Max) * 0.8f), R.FRandRange(0.f, 360.f), false, EFit::Height);
				}
				else if (Roll < 0.7f)
				{
					const float S = R.FRandRange(25.f, 70.f);
					AddMeshI(RockMeshes[R.RandRange(0, 5)], E - FVector(0, 0, S * 0.35f), FVector(S, S, S), R.FRandRange(0.f, 360.f), false, EFit::Uniform);
				}
				else if (Roll < 0.8f) FlowerPatch(E, 45.f, R.RandRange(2, 5), 40000 + i * 3 + p * 1000 + (s > 0));
			}
			// a lamp every 12 - 15 metres, on alternating sides
			if (Along >= NextLamp)
			{
				const FVector LP = L[i] + Side * LampSide * (Half + 90.f);
				if (SpotFree(LP, 80.f) && Lamps < 70)
				{
					Lamp(LP, Side.Rotation().Yaw + (LampSide > 0 ? 180.f : 0.f));
					++Lamps;
					LampSide = -LampSide;
					NextLamp = Along + R.FRandRange(1200.f, 1500.f);
				}
				else NextLamp = Along + 200.f;
			}
			// now and then a barrel, a hay bale, a fence piece, a pot ...
			if (Along >= NextProp)
			{
				const int32 K = R.RandRange(0, 5);
				const FVector PP = L[i] + Side * (R.FRand() < 0.5f ? -1.f : 1.f) * (Half + R.FRandRange(80.f, 160.f));
				if (SpotFree(PP, 90.f))
				{
					AddMesh(Props[K], PP, FVector(0, 0, PropH[K] * R.FRandRange(0.85f, 1.15f)), K == 2 ? Dir.Rotation().Yaw + R.FRandRange(-8.f, 8.f) : R.FRandRange(0.f, 360.f), K != 5 && K != 4, EFit::Height);
					KeepClear(PP, 70.f);
				}
				NextProp = Along + R.FRandRange(800.f, 1800.f);
			}
		}
	}
}

bool AWoS2ChapterOneWorld::IsClear(const FVector& P, float Margin) const
{
	if (FMath::Abs(P.X - GorgeX) < GorgeRim + 150.f && FMath::Abs(P.Y) < 13000.f) return false;   // the gorge
	for (const FVector4& C : Clear)
		if (FVector::DistSquared2D(P, FVector(C.X, C.Y, 0)) < FMath::Square(C.Z + Margin)) return false;
	for (const TArray<FVector>& L : PathLines)
		for (int32 i = 0; i + 1 < L.Num(); ++i)
		{
			const FVector A = L[i], B = L[i + 1];
			const FVector2D Q = FMath::ClosestPointOnSegment2D(FVector2D(P), FVector2D(A), FVector2D(B));
			if (FVector2D::DistSquared(FVector2D(P), Q) < FMath::Square(300.f + Margin)) return false;
		}
	return true;
}

void AWoS2ChapterOneWorld::Path(const TArray<FVector>& Points, float Width)
{
	// a smooth curve (Catmull-Rom) through the points, every metre; it is painted into the ground
	TArray<FVector> P = Points;
	P.Insert(Points[0] * 2.f - Points[1], 0);
	P.Add(Points.Last() * 2.f - Points[Points.Num() - 2]);
	TArray<FVector> Dense;
	for (int32 i = 1; i + 2 < P.Num(); ++i)
	{
		const FVector P0 = P[i - 1], P1 = P[i], P2 = P[i + 1], P3 = P[i + 2];
		const int32 Steps = FMath::Max(2, FMath::CeilToInt(FVector::Dist2D(P1, P2) / 100.f));
		for (int32 k = 0; k < Steps; ++k)
		{
			const float t = (float)k / Steps, t2 = t * t, t3 = t2 * t;
			Dense.Add(0.5f * ((2.f * P1) + (-P0 + P2) * t + (2.f * P0 - 5.f * P1 + 4.f * P2 - P3) * t2 + (-P0 + 3.f * P1 - 3.f * P2 + P3) * t3));
		}
	}
	Dense.Add(Points.Last());
	// extra S-bends: a gentle wave sideways along the whole path (not at the very ends, they must meet their places)
	{
		float Along = 0.f, Total = 0.f;
		for (int32 i = 1; i < Dense.Num(); ++i) Total += FVector::Dist2D(Dense[i - 1], Dense[i]);
		TArray<FVector> Wavy = Dense;
		for (int32 i = 1; i + 1 < Dense.Num(); ++i)
		{
			Along += FVector::Dist2D(Dense[i - 1], Dense[i]);
			const FVector Dir = (Dense[i + 1] - Dense[i - 1]).GetSafeNormal2D();
			const FVector Side(-Dir.Y, Dir.X, 0.f);
			const float Fade = FMath::Clamp(FMath::Min(Along, Total - Along) / 500.f, 0.f, 1.f);
			Wavy[i] = Dense[i] + Side * Fade * (140.f * FMath::Sin(Along / 700.f + Points[0].X * 0.001f) + 45.f * FMath::Sin(Along / 260.f));
		}
		Dense = Wavy;
	}
	PathLines.Add(Dense);
	PathWidths.Add(Width);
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
		if (!AddMeshI(RockMeshes[R.RandRange(0, 5)], FVector(P.X, P.Y, C.Z - Bury(P, S) - S * R.FRandRange(0.1f, 0.25f)), FVector(S, S, S), R.FRandRange(0.f, 360.f), bCollision, EFit::Uniform, R.FRandRange(-12.f, 12.f), R.FRandRange(-12.f, 12.f)))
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
	// Yaw = where the lamp head must hang (over the road). The lamp's arm sticks out to one side of its post:
	// turn it so that side points that way.
	const TCHAR* LampMesh = FVP_MESH("props/light", "SM_PROP_streetlamp_v01_01");
	const FVector Off = MeshCenter(LampMesh);
	const float ArmYaw = FVector2D(Off).Size() > 3.f ? FVector(Off.X, Off.Y, 0.f).Rotation().Yaw : 0.f;
	const FVector Sz = MeshSize(LampMesh);
	const float Scale = Sz.Z > 1.f ? 380.f / Sz.Z : 1.f;
	FVector Head = At + FVector(0, 0, 330);
	if (AddMesh(LampMesh, At, FVector(0, 0, 380), Yaw - ArmYaw, true, EFit::Height))
		Head = At + FRotator(0, Yaw, 0).Vector() * FVector2D(Off).Size() * 2.f * Scale + FVector(0, 0, 320);
	else AddCylinder(At + FVector(0, 0, 170), 14, 340, DarkWood);
	BeginGroup(TEXT("lantern_lights"));
	AddPointLight(Head, FLinearColor(1.f, 0.66f, 0.38f), 45.f, 850.f, 1);   // a soft warm glow, it flickers a little
	EndGroup();
	KeepClear(At, 120.f);
}

void AWoS2ChapterOneWorld::ClothesLine(const FVector& InA, const FVector& InB)
{
	// two posts in the ground, a sagging rope between them, washing hanging from it (flapping in the wind)
	for (const FVector& P : { InA, InB })
		if (!AddMesh(FVP_MESH("props/construction", "SM_PROP_wall_wood_post_03"), P - FVector(0, 0, 10), FVector(0, 0, 240), 0.f, true, EFit::Height))
			AddCylinder(P + FVector(0, 0, 115), 14, 240, DarkWood);
	const FVector A = Lift(InA) + FVector(0, 0, 215), B = Lift(InB) + FVector(0, 0, 215);
	const bool bOld = bFollowGround;
	bFollowGround = false;
	const FVector D = B - A;
	auto At = [&A, &D](float T) { return A + D * T - FVector(0, 0, 40.f * 4.f * T * (1.f - T)); };
	for (int32 i = 0; i < 10; ++i)
	{
		const FVector P0 = At(i / 10.f), P1 = At((i + 1) / 10.f);
		AddBox((P0 + P1) / 2, FVector((P1 - P0).Size() + 2.f, 2, 2), FLinearColor(0.75f, 0.68f, 0.55f), (P1 - P0).Rotation(), false);
	}
	static const FLinearColor Cloth[5] = { FLinearColor(0.95f, 0.92f, 0.85f), FLinearColor(0.62f, 0.45f, 0.85f), FLinearColor(0.9f, 0.55f, 0.65f), FLinearColor(0.55f, 0.7f, 0.9f), FLinearColor(0.95f, 0.85f, 0.45f) };
	BeginSway(6.f);
	for (int32 k = 1; k <= 4; ++k)
	{
		const float T = k / 5.f;
		const FVector P = At(T);
		const float Hh = 55.f + (k % 2) * 20.f;
		AddBox(P - FVector(0, 0, Hh / 2 + 2.f), FVector(45 + (k % 3) * 12, 3, Hh), Cloth[(k + (int32)InA.X) % 5 < 0 ? 0 : (k + (int32)InA.X) % 5], FRotator(0, D.Rotation().Yaw, 0), false);
	}
	EndSway();
	bFollowGround = bOld;
	KeepClear((InA + InB) / 2, D.Size() * 0.5f + 60.f);
}

void AWoS2ChapterOneWorld::Bunting(const FVector& InA, const FVector& InB, int32 Flags)
{
	const FVector A = Lift(InA), B = Lift(InB);
	const bool bOld = bFollowGround;
	bFollowGround = false;   // the rope hangs between the poles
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
	bFollowGround = bOld;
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

void AWoS2ChapterOneWorld::VillagePaths()
{
	// curved gravel paths - never a straight line, never a cross
	Path({ FVector(-2150, -150, 0), FVector(-3700, 350, 0), FVector(-5400, -250, 0), FVector(-7100, 300, 0), FVector(-8700, 50, 0), FVector(-9600, -100, 0) }, 430.f);   // meadow
	Path({ FVector(-80, 2250, 0), FVector(200, 3500, 0), FVector(-250, 4800, 0), FVector(120, 5900, 0), FVector(0, 6700, 0) }, 400.f);                                   // garden
	Path({ FVector(2150, 120, 0), FVector(3700, -420, 0), FVector(5300, 250, 0), FVector(7000, -200, 0), FVector(8400, 100, 0), FVector(9150, 0, 0) }, 420.f);           // gorge
	Path({ FVector(-3700, 350, 0), FVector(-4150, 1300, 0), FVector(-4450, 2050, 0) }, 300.f);                                                                             // lookout tower
	Path({ FVector(12250, 0, 0), FVector(13200, 250, 0), FVector(14100, -50, 0), FVector(14500, 0, 0) }, 360.f);                                                           // cave
	Path({ FVector(0, 6250, 0), FVector(250, 6900, 0), FVector(-200, 7500, 0), FVector(0, 7900, 0) }, 300.f);                                                              // garden, inside the gate
	// a little road from the square to the front door of every house
	for (int32 h = 0; h < 10; ++h)
	{
		const FHouseSite& H = HouseSites[h];
		const FVector ToSq = (FVector::ZeroVector - H.At).GetSafeNormal2D();
		const FVector Door = H.At + ToSq * (H.Size * 0.5f + 40.f);
		const FVector Start = FVector::ZeroVector - ToSq * FMath::Min(2150.f, FVector::Dist2D(H.At, FVector::ZeroVector) * 0.55f);
		const FVector Side(-ToSq.Y, ToSq.X, 0.f);
		const FVector Mid = (Door + Start) * 0.5f + Side * ((h % 2) ? 90.f : -90.f);
		Path({ Start, Mid, Door }, h < 2 ? 330.f : 220.f);
	}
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
	// wild flowers all over the meadow (butterflies land on them)
	{
		FRandomStream FR(7070);
		for (int32 c = 0; c < 30; ++c)
		{
			const FVector Cl = FVector(-9000, 0, 0) + FRotator(0, FR.FRandRange(0.f, 360.f), 0).RotateVector(FVector(FR.FRandRange(900.f, 4600.f), 0, 0));
			if (IsClear(Cl, 60.f)) FlowerPatch(Cl, FR.FRandRange(100.f, 260.f), FR.RandRange(6, 14), 7100 + c);
		}
	}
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
	PurpleTree(FVector(-11800, 2100, 0), 1500.f, 77);
	// lavender fields and twisted purple trees all over the meadow (like the old painting of Stronkie)
	LavenderField(FVector(-7800, -2700, 0), 1500.f, 900.f, 15.f, 801);
	LavenderField(FVector(-11500, -2600, 0), 1200.f, 800.f, -10.f, 802);
	LavenderField(FVector(-8000, 2900, 0), 1600.f, 850.f, 5.f, 803);
	LavenderField(FVector(-12600, 600, 0), 900.f, 1300.f, 0.f, 804);
	LavenderField(FVector(-5600, 2700, 0), 900.f, 600.f, 30.f, 805);
	LavenderField(FVector(-5600, -2600, 0), 1000.f, 650.f, -25.f, 806);
	{
		const FVector Trees[12] = { FVector(-9800, -3600, 0), FVector(-6400, -1500, 0), FVector(-12600, -1800, 0), FVector(-10900, 3700, 0), FVector(-6900, 3900, 0),
			FVector(-13400, 2900, 0), FVector(-8600, -4400, 0), FVector(-4700, -3900, 0), FVector(-4300, 3600, 0), FVector(-13800, -400, 0), FVector(-7600, 1300, 0), FVector(-11000, 900, 0) };
		for (int32 i = 0; i < 12; ++i) if (IsClear(Trees[i], 150.f)) PurpleTree(Trees[i], 900.f + (i * 137 % 5) * 120.f, 90 + i);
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
	KeepClear(FVector::ZeroVector, 2400.f);
	Fountain(FVector::ZeroVector, 1.f, true);
	Spot(TEXT("square_safe"), -1150, 1650, 0, -90);             // safe spawn: in front of Elder Zooma's hut
	// the Old Well (corner of the square) with bucket and rope
	const FVector W(-1300, 900, 0);
	{
		// stone ring (the pack's well) - or our own - with dark water deep inside
		if (!AddMesh(FVP_MESH("props/deco", "SM_PROP_well"), W, FVector(220, 220, 0), 20.f, true, EFit::Uniform))
		{
			BeginTexture(TexStone, 2.f, false);
			AddCylinder(W + FVector(0, 0, 45), 220, 90, StoneTint);
			EndTexture();
		}
		AddCylinder(W + FVector(0, 0, 30), 150, 4, FLinearColor(0.02f, 0.04f, 0.07f), false);   // the dark water down there
		// two posts, the crank beam with its handle, a little shingle roof
		BeginTexture(FVP_TEX("T_wood_planks_01_BC"), 100.f);
		for (int32 s = -1; s <= 1; s += 2)
		{
			AddBox(W + FRotator(0, 20, 0).RotateVector(FVector(0, s * 118.f, 125.f)), FVector(18, 18, 250), FLinearColor(0.55f, 0.38f, 0.24f), FRotator(0, 20, 0));
			AddBox(W + FRotator(0, 20, 0).RotateVector(FVector(0, s * 62.f, 292.f)), FVector(150, 135, 8), FLinearColor(0.5f, 0.25f, 0.2f), FRotator(0, 20, 0) + FRotator(0, 0, s * 30.f), false);   // roof
		}
		EndTexture();
		AddShape(EStronkieShape::Cylinder, W + FVector(0, 0, 195), FVector(16, 16, 250), FRotator(0, 20, 90), DarkWood, false);                   // the beam
		AddShape(EStronkieShape::Cylinder, W + FRotator(0, 20, 0).RotateVector(FVector(0, 138.f, 195.f)), FVector(8, 8, 30), FRotator(0, 20, 90), DarkWood, false);
		AddBox(W + FRotator(0, 20, 0).RotateVector(FVector(0, 152.f, 180.f)), FVector(6, 6, 34), DarkWood, FRotator(0, 20, 0), false);           // crank handle
		AddShape(EStronkieShape::Cylinder, W + FVector(0, 0, 160), FVector(2, 2, 70), FRotator::ZeroRotator, FLinearColor(0.7f, 0.6f, 0.45f), false);   // rope
		if (!AddMesh(FVP_MESH("props/container", "SM_PROP_bucket_04"), W + FVector(0, 0, 100), FVector(0, 0, 40), 0.f, false, EFit::Height))
			AddCylinder(W + FVector(0, 0, 112), 34, 32, Wood, false);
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
	Spot(TEXT("rabbit_enter"), -3150, -2300, 0, 60);    // the White Rabbit comes from behind the house in the south-west ...
	Spot(TEXT("rabbit_exit"), -4300, 2150, 0, 120);     // ... and runs off behind the house in the north-west
	Spot(TEXT("dance"), 0, -1100);
	Spot(TEXT("square_dance_start"), 300, -1500, 0, 120);
	Spot(TEXT("lyra_square"), -150, -1250, 0, 0);
}

void AWoS2ChapterOneWorld::Houses()
{
	// 10 houses on their own terraces (higher and lower) round the square, every front door turned to the fountain
	for (const FHouseSite& H : HouseSites) House(H.At, H.Size, YawTo(H.At, FVector(0, 0, 0)), H.Variant);
	SpecialDoor(FVector(-1580, 2230, 0), YawTo(FVector(-1580, 2230, 0), FVector(-600, 0, 0)), FLinearColor(0.6f, 0.35f, 1.f), TEXT("ELDER ZOOMA - LIBRARY"), false);
	SpecialDoor(FVector(1430, 2260, 0), YawTo(FVector(1430, 2260, 0), FVector(600, 0, 0)), FLinearColor(1.f, 0.55f, 0.15f), TEXT("BIX'S WORKSHOP"), true);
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
	ClothesLine(FVector(-3300, 2550, 0), FVector(-2700, 2780, 0));
	ClothesLine(FVector(2850, -650, 0), FVector(3050, -50, 0));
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
	// wild flower patches between the houses (real flowers: stem, leaves, petals) and the animals' homes
	for (int32 c = 0; c < 22; ++c)
	{
		const FVector Cl = FRotator(0, R.FRandRange(0.f, 360.f), 0).RotateVector(FVector(R.FRandRange(2500.f, 5600.f), 0, 0));
		if (IsClear(Cl, 80.f)) FlowerPatch(Cl, R.FRandRange(90.f, 200.f), R.RandRange(5, 12), 900 + c);
	}
	AnimalHomes.Add(FVector(-2650, 2350, 0));    // chickens by the cart and the hay
	AnimalHomes.Add(FVector(-3050, 1900, 0));
	AnimalHomes.Add(FVector(-7600, 1800, 0));    // a rabbit on the meadow
	AnimalHomes.Add(FVector(3150, -2650, 0));    // chickens by the other cart
	AnimalHomes.Add(FVector(2850, 300, 0));
	AnimalHomes.Add(FVector(2200, 6300, 0));     // a rabbit by the garden
}

// ----------------------------------------------------------------- flowers

void AWoS2ChapterOneWorld::Flower(const FVector& At, const FLinearColor& Petals, float H, float Size, int32 Kind)
{
	// a real little flower: green stem, two leaves, petals round a yellow heart (Kind 1 = tulip cup, 2 = daisy)
	const FLinearColor Stem(0.22f, 0.5f, 0.15f), Leaf(0.27f, 0.58f, 0.18f), Heart(1.f, 0.78f, 0.15f);
	const float Lean = FMath::FRandRange(-8.f, 8.f), Turn = FMath::FRandRange(0.f, 360.f);
	const FRotator R(Lean, Turn, 0.f);
	const FVector Top = At + R.RotateVector(FVector(0, 0, H));
	AddShape(EStronkieShape::Cylinder, (At + Top) * 0.5f, FVector(2.2f, 2.2f, H), R, Stem, false);
	for (int32 s = -1; s <= 1; s += 2)
		AddShape(EStronkieShape::Sphere, At + R.RotateVector(FVector(0, s * Size * 0.45f, H * (s < 0 ? 0.3f : 0.45f))), FVector(Size * 0.35f, Size * 0.9f, 1.5f),
			R + FRotator(0, 0, s * -30.f), Leaf, false);
	if (Kind == 1)
	{
		// tulip: a closed cup of petals
		for (int32 k = 0; k < 4; ++k)
			AddShape(EStronkieShape::Sphere, Top + FRotator(0, Turn + k * 90.f, 0).RotateVector(FVector(Size * 0.16f, 0, Size * 0.3f)), FVector(Size * 0.32f, Size * 0.2f, Size * 0.75f),
				FRotator(0, Turn + k * 90.f, 0) + FRotator(-10.f, 0, 0), Petals, false);
		return;
	}
	const int32 N = Kind == 2 ? 9 : 5;
	for (int32 k = 0; k < N; ++k)
	{
		const FRotator PR(0, Turn + k * 360.f / N, 0);
		AddShape(EStronkieShape::Sphere, Top + PR.RotateVector(FVector(Size * 0.36f, 0, 0)), FVector(Size * (Kind == 2 ? 0.55f : 0.5f), Size * (Kind == 2 ? 0.16f : 0.32f), 1.6f),
			PR + FRotator(14.f, 0, 0), Petals, false);
	}
	AddShape(EStronkieShape::Sphere, Top + FVector(0, 0, 1.f), FVector(Size * 0.28f, Size * 0.28f, Size * 0.16f), FRotator::ZeroRotator, Heart, false);
	FlowerPoints.Add(Lift(Top + FVector(0, 0, 3.f)));
}

void AWoS2ChapterOneWorld::FlowerPatch(const FVector& C, float Radius, int32 Count, int32 FSeed)
{
	FRandomStream R(FSeed);
	static const FLinearColor Cols[6] = { FLinearColor(0.55f, 0.35f, 0.9f), FLinearColor(1.f, 1.f, 1.f), FLinearColor(0.72f, 0.5f, 0.98f),
		FLinearColor(0.42f, 0.25f, 0.75f), FLinearColor(1.f, 0.85f, 0.25f), FLinearColor(0.9f, 0.45f, 0.7f) };
	const int32 Main = R.RandRange(0, 5);
	BeginSway(7.f);
	for (int32 k = 0; k < Count; ++k)
	{
		const FVector P = C + FVector(R.FRandRange(-1.f, 1.f), R.FRandRange(-1.f, 1.f), 0) * Radius;
		const int32 Kind = R.RandRange(0, 2);
		Flower(P, Cols[R.FRand() < 0.7f ? Main : R.RandRange(0, 5)], R.FRandRange(22.f, 48.f), R.FRandRange(9.f, 15.f), Kind);
	}
	EndSway();
	for (int32 k = 0; k < Count / 2; ++k)   // grass between them
	{
		const FVector P = C + FVector(R.FRandRange(-1.f, 1.f), R.FRandRange(-1.f, 1.f), 0) * Radius * 1.2f;
		AddMeshI(FVP_MESH("environment", "SM_ENV_PLANT_grass_village"), P, FVector(0, 0, R.FRandRange(35.f, 60.f)), R.FRandRange(0.f, 360.f), false, EFit::Height);
	}
}

void AWoS2ChapterOneWorld::Lavender(const FVector& At, int32 Stems, FRandomStream& R)
{
	// a lavender bush: thin stems fanning out, each with a long purple flower spike
	BeginSway(9.f);
	for (int32 k = 0; k < Stems; ++k)
	{
		const FRotator D(R.FRandRange(-22.f, 22.f), R.FRandRange(0.f, 360.f), 0.f);
		const float H = R.FRandRange(40.f, 62.f);
		const FVector Base = At + FVector(R.FRandRange(-8.f, 8.f), R.FRandRange(-8.f, 8.f), 0);
		const FVector Top = Base + D.RotateVector(FVector(0, 0, H));
		AddShape(EStronkieShape::Cylinder, (Base + Top) * 0.5f, FVector(1.6f, 1.6f, H), D, FLinearColor(0.35f, 0.5f, 0.3f), false);
		AddShape(EStronkieShape::Sphere, Top + D.RotateVector(FVector(0, 0, 8.f)), FVector(4.5f, 4.5f, 19.f), D, (k % 3) ? FLinearColor(0.52f, 0.38f, 0.82f) : FLinearColor(0.6f, 0.45f, 0.9f), false);
		if (k % 4 == 0) FlowerPoints.Add(Lift(Top + D.RotateVector(FVector(0, 0, 18.f))));
	}
	EndSway();
}

void AWoS2ChapterOneWorld::Garden()
{
	const FVector C(0, 8200, 0);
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
	// flower beds: brown soil (painted into the ground) with real flowers and lavender growing out of it
	FRandomStream R(4242);
	FVector Beds[4]; FVector2D BedR[4];
	for (int32 b = 0; b < 4; ++b)   // the same numbers as Layout() (the soil)
	{
		Beds[b] = C + FRotator(0, 45.f + b * 90.f + R.FRandRange(-12.f, 12.f), 0).RotateVector(FVector(R.FRandRange(1000.f, 1250.f), 0, 0));
		BedR[b].X = R.FRandRange(420.f, 520.f); BedR[b].Y = R.FRandRange(300.f, 380.f);
	}
	static const FLinearColor BedCols[5] = { FLinearColor(0.95f, 0.3f, 0.5f), FLinearColor(1.f, 0.85f, 0.2f), FLinearColor(1.f, 1.f, 1.f), FLinearColor(0.62f, 0.4f, 0.95f), FLinearColor(0.85f, 0.15f, 0.15f) };
	for (int32 b = 0; b < 4; ++b)
	{
		const FVector BC = Beds[b];
		// irregular clusters inside the bed
		for (int32 c = 0; c < 12; ++c)
		{
			const FVector Cl = BC + FVector(R.FRandRange(-0.75f, 0.75f) * BedR[b].X, R.FRandRange(-0.75f, 0.75f) * BedR[b].Y, 0);
			const FLinearColor Col = BedCols[(b + c) % 5];
			const int32 Kind = (b + c) % 3;
			BeginSway(7.f);
			for (int32 k = 0, N = R.RandRange(12, 20); k < N; ++k)
				Flower(Cl + FVector(R.FRandRange(-85.f, 85.f), R.FRandRange(-85.f, 85.f), -2.f), Col, R.FRandRange(28.f, 60.f), R.FRandRange(11.f, 18.f), Kind);
			EndSway();
		}
		for (int32 k = 0; k < 3; ++k)
			Lavender(BC + FVector(R.FRandRange(-0.8f, 0.8f) * BedR[b].X, R.FRandRange(-0.8f, 0.8f) * BedR[b].Y, -2.f), R.RandRange(9, 15), R);
		for (int32 k = 0; k < 6; ++k)
		{
			const FVector P = BC + FVector(R.FRandRange(-1.1f, 1.1f) * BedR[b].X, R.FRandRange(-1.1f, 1.1f) * BedR[b].Y, 0);
			const FPlant& Pl = PickPlant(R, false);
			AddMeshI(Pl.Mesh, P, FVector(0, 0, R.FRandRange(Pl.Min, Pl.Max)), R.FRandRange(0.f, 360.f), false, EFit::Height);
		}
		KeepClear(BC, FMath::Max(BedR[b].X, BedR[b].Y) + 60.f);
	}
	// lavender patches along the wall, one potted flower by the gate
	for (int32 k = 0; k < 8; ++k)
	{
		const float A = R.FRandRange(0.f, 360.f);
		if (A > 240.f && A < 300.f) continue;
		Lavender(C + FRotator(0, A, 0).RotateVector(FVector(R.FRandRange(1500.f, 1750.f), 0, 0)), R.RandRange(10, 16), R);
	}
	AddMesh(FVP_MESH("props/natural", "SM_PROP_PLANT_pot_v2_03"), C + FVector(380, -1850, 0), FVector(0, 0, 100), 20.f, true, EFit::Height);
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
	// the lawn between the beds: wild flowers, lavender, ferns and bushes everywhere (but not on the path)
	for (int32 i = 0; i < 46; ++i)
	{
		const FVector P = C + FRotator(0, R.FRandRange(0.f, 360.f), 0).RotateVector(FVector(R.FRandRange(500.f, 1850.f), 0, 0));
		if (!IsClear(P, 40.f)) continue;
		if (i % 3 == 0) Lavender(P, R.RandRange(10, 16), R);
		else FlowerPatch(P, R.FRandRange(80.f, 170.f), R.RandRange(6, 12), 9000 + i);
	}
	// pots with flowers round the Moonflower
	for (int32 k = 0; k < 6; ++k)
		AddMesh(k % 2 ? FVP_MESH("props/natural", "SM_PROP_PLANT_pot_v1_02") : FVP_MESH("props/natural", "SM_PROP_PLANT_pot_v3_03"),
			M + FRotator(0, 30.f + k * 60.f, 0).RotateVector(FVector(420, 0, 0)), FVector(0, 0, R.FRandRange(80.f, 110.f)), R.FRandRange(0.f, 360.f), true, EFit::Height);
	ScatterTrees(C + FVector(0, 600, 0), 1500, 4, 991);
	ScatterPlants(C, 1900, 520, 992, 1.6f);
}

void AWoS2ChapterOneWorld::Gorge()
{
	// a real narrow gorge: the ground itself drops in a deep V (GroundHeight), rock painted on the steep sides;
	// rocks sit IN the slopes, a stream runs along the bottom between wet stones, a dark tunnel in the east wall
	FRandomStream R(5150);
	// rocks buried in both walls, overlapping
	for (int32 i = 0; i < 150; ++i)
	{
		const float Y = R.FRandRange(-10500.f, 10500.f);
		const float Side = R.FRand() < 0.5f ? -1.f : 1.f;
		const float DX = R.FRandRange(GorgeFloor + 120.f, GorgeRim - 60.f);
		const float S = DX > GorgeRim - 350.f ? R.FRandRange(350.f, 700.f) : R.FRandRange(180.f, 520.f);
		const FVector P0(GorgeX + Side * DX, Y, 0.f);
		const FVector P(P0.X, P0.Y, -Bury(P0, S) - S * 0.15f);   // sunk into the slope: no side floats
		if (FMath::Abs(Y) < 500.f && DX > GorgeRim - 500.f) continue;   // keep the zip line posts free
		AddMeshI(DX > GorgeRim - 350.f ? CliffMeshes[R.RandRange(0, 3)] : RockMeshes[R.RandRange(0, 5)], P, FVector(S, S, S), R.FRandRange(0.f, 360.f), true, EFit::Uniform,
			R.FRandRange(-20.f, 20.f), R.FRandRange(-20.f, 20.f));
	}
	// wet stones and ferns on the stream banks
	for (int32 i = 0; i < 140; ++i)
	{
		const float Y = R.FRandRange(-9600.f, 9600.f);
		const float Side = R.FRand() < 0.5f ? -1.f : 1.f;
		const float S = R.FRandRange(35.f, 140.f);
		const FVector WS(GorgeX + Side * R.FRandRange(250.f, 380.f), Y, 0);
		AddMeshI(RockMeshes[R.RandRange(0, 5)], WS - FVector(0, 0, Bury(WS, S) + S * 0.2f), FVector(S, S, S), R.FRandRange(0.f, 360.f), false, EFit::Uniform);
	}
	// green walls: ferns, bushes, grass and little trees clinging to the slopes, reeds by the stream
	for (int32 i = 0; i < 520; ++i)
	{
		const float Y = R.FRandRange(-10500.f, 10500.f);
		const float Side = R.FRand() < 0.5f ? -1.f : 1.f;
		const float DX = R.FRandRange(GorgeFloor - 80.f, GorgeRim + 250.f);
		const FVector P(GorgeX + Side * DX, Y, -4.f);
		if (FMath::Abs(Y) < 350.f && DX > GorgeRim - 300.f) continue;
		const float Roll = R.FRand();
		if (DX < GorgeFloor + 60.f) AddMeshI(Roll < 0.5f ? FROST("SM_Grass_A") : FROST("SM_Grass_B"), P, FVector(0, 0, R.FRandRange(50.f, 90.f)), R.FRandRange(0.f, 360.f), false, EFit::Height);   // reeds
		else if (Roll < 0.45f) AddMeshI(Roll < 0.22f ? FROST("SM_Fern_A") : FROST("SM_Fern_C"), P, FVector(0, 0, R.FRandRange(60.f, 120.f)), R.FRandRange(0.f, 360.f), false, EFit::Height, R.FRandRange(-15.f, 15.f), R.FRandRange(-15.f, 15.f));
		else if (Roll < 0.7f) AddMeshI(Roll < 0.58f ? FROST("SM_Bush_A") : FROST("SM_Bush_B"), P, FVector(0, 0, R.FRandRange(90.f, 180.f)), R.FRandRange(0.f, 360.f), false, EFit::Height);
		else if (Roll < 0.93f) AddMeshI(FVP_MESH("environment", "SM_ENV_PLANT_grass_village"), P, FVector(0, 0, R.FRandRange(40.f, 70.f)), R.FRandRange(0.f, 360.f), false, EFit::Height);
		else AddMeshI(PineMeshes[R.RandRange(0, 5)], P - FVector(0, 0, 20.f), FVector(0, 0, R.FRandRange(350.f, 700.f)), R.FRandRange(0.f, 360.f), false, EFit::Height);
	}
	// the stream (a real water surface along the bottom)
	const bool bOld = bFollowGround;
	bFollowGround = false;   // absolute heights from here: the water, the cable, the tunnel
	const float WaterZ = GorgeBottomZ + 26.f, WaterW = 2.f * GorgeFloor - 90.f;
	AddBox(FVector(GorgeX, 0, WaterZ - 4.f), FVector(WaterW, 19400, 6), FLinearColor(0.05f, 0.2f, 0.3f), FRotator::ZeroRotator, false);   // deep river water
	// wild water rushing downstream: long pale streaks, rolling waves, white foam (too fast and deep to wade through)
	AddStream(FVector(GorgeX, -9700, WaterZ), FVector(GorgeX, 9700, WaterZ), WaterW * 0.95f, 700, 650.f, FLinearColor(0.25f, 0.5f, 0.62f), FVector(2.2f, 0.12f, 0.03f));   // streaks
	AddStream(FVector(GorgeX, -9700, WaterZ + 1.f), FVector(GorgeX, 9700, WaterZ + 1.f), WaterW * 0.9f, 420, 520.f, FLinearColor(0.12f, 0.33f, 0.45f), FVector(0.5f, 1.6f, 0.08f));  // rolling waves across
	AddStream(FVector(GorgeX, -9700, WaterZ + 2.f), FVector(GorgeX, 9700, WaterZ + 2.f), WaterW * 0.9f, 520, 700.f);                                                          // white foam
	AddStream(FVector(GorgeX - WaterW * 0.3f, -9700, WaterZ + 3.f), FVector(GorgeX - WaterW * 0.3f, 9700, WaterZ + 3.f), 50.f, 200, 760.f);
	AddStream(FVector(GorgeX + WaterW * 0.25f, -9700, WaterZ + 3.f), FVector(GorgeX + WaterW * 0.25f, 9700, WaterZ + 3.f), 50.f, 200, 720.f);
	bFollowGround = true;
	for (int32 i = 0; i < 60; ++i)   // rocks in the stream: the water breaks white on them
	{
		const float S = R.FRandRange(60.f, 170.f);
		AddMeshI(RockMeshes[R.RandRange(0, 5)], FVector(GorgeX + R.FRandRange(-0.4f, 0.4f) * WaterW, R.FRandRange(-9500.f, 9500.f), -S * 0.45f), FVector(S, S, S), R.FRandRange(0.f, 360.f), true, EFit::Uniform);
	}
	// banks: flowers (purple, white), lavender, reeds and ferns
	for (int32 i = 0; i < 70; ++i)
	{
		const float Side = (i % 2) ? -1.f : 1.f;
		const FVector P(GorgeX + Side * R.FRandRange(GorgeFloor + 20.f, GorgeFloor + 420.f), R.FRandRange(-9600.f, 9600.f), 0);
		if (i % 3 == 0) Lavender(P, R.RandRange(8, 14), R);
		else FlowerPatch(P, R.FRandRange(50.f, 120.f), R.RandRange(3, 7), 6100 + i);
	}
	for (int32 i = 0; i < 160; ++i)
	{
		const float Side = (i % 2) ? -1.f : 1.f;
		AddMeshI(i % 3 ? FROST("SM_Grass_A") : FROST("SM_Grass_B"), FVector(GorgeX + Side * R.FRandRange(WaterW * 0.5f - 20.f, GorgeFloor + 80.f), R.FRandRange(-9600.f, 9600.f), -3.f),
			FVector(0, 0, R.FRandRange(70.f, 120.f)), R.FRandRange(0.f, 360.f), false, EFit::Height);   // reeds right at the water
	}
	// a water wheel on the west bank, turning in the stream
	{
		const TCHAR* Wheel = FVP_MESH("buildings", "SM_BLD_waterwheel");
		const FVector WS = MeshSize(Wheel);
		const float WYaw = WS.Y < WS.X ? 90.f : 0.f;   // its axle across the stream
		bFollowGround = false;
		if (UStaticMeshComponent* WW = AddMesh(Wheel, FVector(GorgeX - WaterW * 0.5f + 60.f, 2600.f, WaterZ - 120.f), FVector(0, 0, 480), WYaw, false, EFit::Height))
			AddSpin(WW, -28.f);
		bFollowGround = true;
	}
	bFollowGround = false;
	AddZoneBox(TEXT("water"), FVector(GorgeX, 0, GorgeBottomZ), FVector(1500, 9000, 2500));
	// a dark tunnel low in the east wall: stone arch, black inside
	const float TY = -2700.f, TX = GorgeX + GorgeFloor + 40.f;
	const float TZ = GroundHeight(TX, TY);
	if (!AddPanel(DUN("Doors_And_Doorways", "SM_Archway_Arched"), FVector(TX, TY, TZ - 10.f), 340, 380, 180.f, true))
	{
		BeginTexture(TexStone, 1.f, false);
		for (int32 sgn = -1; sgn <= 1; sgn += 2) AddBox(FVector(TX, TY + sgn * 150.f, TZ + 150.f), FVector(80, 60, 320), StoneTint * 0.8f);
		AddBox(FVector(TX, TY, TZ + 330.f), FVector(80, 360, 60), StoneTint * 0.8f);
		EndTexture();
	}
	AddBox(FVector(TX + 220.f, TY, TZ + 140.f), FVector(400, 230, 300), FLinearColor(0.004f, 0.004f, 0.006f), FRotator::ZeroRotator, false);
	// zip line: two grounded posts, the cable sagging between them
	const FVector PA = Lift(FVector(9300, 0, 0)), PB = Lift(FVector(12200, 0, 0));
	bFollowGround = true;
	if (!AddMesh(FVP_MESH("props/construction", "SM_PROP_wall_wood_post_02"), FVector(9300, 0, -15), FVector(0, 0, 490), 0.f, true, EFit::Height)) AddCylinder(FVector(9300, 0, 230), 40, 490, DarkWood);
	if (!AddMesh(FVP_MESH("props/construction", "SM_PROP_wall_wood_post_02"), FVector(12200, 0, -15), FVector(0, 0, 430), 0.f, true, EFit::Height)) AddCylinder(FVector(12200, 0, 200), 40, 430, DarkWood);
	bFollowGround = false;
	const FVector A = PA + FVector(0, 0, 440), B = PB + FVector(0, 0, 380);
	for (int32 i = 0; i < 24; ++i)
	{
		const float T0 = i / 24.f, T1 = (i + 1) / 24.f;
		const FVector P0 = FMath::Lerp(A, B, T0) - FVector(0, 0, 260.f * 4.f * T0 * (1.f - T0));
		const FVector P1 = FMath::Lerp(A, B, T1) - FVector(0, 0, 260.f * 4.f * T1 * (1.f - T1));
		AddShape(EStronkieShape::Cylinder, (P0 + P1) / 2, FVector(5, 5, (P1 - P0).Size() + 1.f), FRotationMatrix::MakeFromZ((P1 - P0).GetSafeNormal()).Rotator(), FLinearColor(0.2f, 0.16f, 0.1f), false);
	}
	bFollowGround = true;
	// a bucket and a coil of rope next to the start post
	AddMesh(FVP_MESH("props/container", "SM_PROP_bucket_02"), FVector(9120, 170, 0), FVector(0, 0, 55), 30.f, true, EFit::Height);
	for (int32 Layer = 0; Layer < 3; ++Layer)
		for (int32 k = 0; k < 16; ++k)
		{
			const float Ang = k * 22.5f + Layer * 11.f, Rr = 32.f - Layer * 5.f;
			AddShape(EStronkieShape::Cylinder, FVector(9130, -210, 4 + Layer * 7) + FRotator(0, Ang, 0).RotateVector(FVector(Rr, 0, 0)), FVector(7, 7, 14.f),
				FRotator(90.f, Ang + 90.f, 0), FLinearColor(0.55f, 0.42f, 0.25f), false);
		}
	AddMesh(FVP_MESH("props/deco", "SM_PROP_sign_01"), FVector(9050, -500, 0), FVector(0, 0, 200), 180.f, true, EFit::Height);
	AddSign(FVector(9020, -500, 175), FRotator(0, 180, 0), FVector2D(160, 60), TEXT("DANGER!\nDEEP GORGE"), FLinearColor(0.95f, 0.15f, 0.1f), FLinearColor(0.98f, 0.95f, 0.85f));
	// grass tufts and little wild flowers along the uneven rims
	for (int32 i = 0; i < 26; ++i)
	{
		const float Side = (i % 2) ? -1.f : 1.f;
		const FVector P(GorgeX + Side * R.FRandRange(GorgeRim + 80.f, GorgeRim + 500.f), R.FRandRange(-9500.f, 9500.f), 0);
		if (FMath::Abs(P.Y) < 600.f) continue;
		FlowerPatch(P, R.FRandRange(60.f, 140.f), R.RandRange(3, 7), 5300 + i);
	}
	ScatterPlants(FVector(9000, 0, 0), 4000, 220, 5151);
	ScatterPlants(FVector(12600, 0, 0), 3000, 160, 5152);
	// you can't fall in: invisible walls at both rims (and if you ever do, you come back up)
	AddInvisibleWall(FVector(GorgeX - GorgeRim + 60.f, 0, 600), FVector(60, 27000, 3000), FRotator::ZeroRotator);
	AddInvisibleWall(FVector(GorgeX + GorgeRim - 60.f, 0, 600), FVector(60, 27000, 3000), FRotator::ZeroRotator);
	bFollowGround = bOld;
	KeepClear(FVector(9300, 0, 0), 500.f);
	KeepClear(FVector(12200, 0, 0), 500.f);
	Spot(TEXT("gorge_c"), 8800, 0);
	Spot(TEXT("zip_start"), 9250, 0, 150);
	Spot(TEXT("zip_start_stand"), 9100, 0, 0, 0);
	Spot(TEXT("gorge_edge"), 9400, 1000, 60);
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
	AddMeshI(RockMeshes[2], C + FVector(-1700, 0, 380), FVector(1200, 1200, 1200), 40.f, true, EFit::Uniform, 8.f, 0.f);   // the rock over the entrance
	BeginTexture(TexRock, 500.f);
	AddSphere(C + FVector(0, 0, 1050), FVector(3200, 3200, 1100), RockTint * 0.5f);   // roof (inside the ring of rocks)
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

UStaticMeshComponent* AWoS2ChapterOneWorld::FlushToWall(UStaticMeshComponent* M, const FVector& Inner, const FVector& IntoWall)
{
	// moves a placed mesh so its back is 2 cm in front of the wall's inner face (never inside the wall)
	if (!M) return nullptr;
	const FBox B = M->Bounds.GetBox();
	const float Back = FVector::DotProduct(IntoWall, IntoWall.X != 0.f ? FVector(IntoWall.X > 0 ? B.Max.X : B.Min.X, 0, 0) : FVector(0, IntoWall.Y > 0 ? B.Max.Y : B.Min.Y, 0));
	const float Face = FVector::DotProduct(IntoWall, Inner);
	M->SetWorldLocation(M->GetComponentLocation() + IntoWall * (Face - 2.f - Back));
	return M;
}

void AWoS2ChapterOneWorld::Room(const FVector& C, float SX, float SY, float H, const FLinearColor& Wall, const FLinearColor& Floor, bool bStoneFloor)
{
	// a closed room: one clean floor (purple tiles or wooden planks, no gaps), stone walls, a ceiling,
	// and a real door opening in the south wall (door 220 wide, 270 high) with a door in it
	if (bStoneFloor) BeginTexture(FVP_TEX("T_ENV_pavingstone_02_BC"), 220.f);
	else BeginTexture(FVP_TEX("T_wood_planks_02_BC"), 260.f);
	AddBox(C + FVector(0, 0, -10), FVector(SX + 40, SY + 40, 20), Floor);
	EndTexture();
	AddBox(C + FVector(0, 0, H + 10), FVector(SX + 80, SY + 80, 20), Wall * 0.6f);
	const TCHAR* StoneWall = DUN("Walls", "SM_Stone_Wall_2x1");
	const bool bStone = HasMesh(StoneWall);
	const FLinearColor Back = bStone ? Wall * 0.5f : Wall;
	const float DoorW = 220.f, DoorH = 270.f, T = 30.f;
	// solid walls (their inner faces are exactly at +-SX/2, +-SY/2)
	const float G = bStone ? 13.f : 0.f;   // the solid walls stand behind the 12 cm stone tiles
	AddBox(C + FVector(0, SY / 2 + G + T / 2, H / 2), FVector(SX + 2 * (T + G), T, H), Back);
	AddBox(C + FVector(SX / 2 + G + T / 2, 0, H / 2), FVector(T, SY + 2 * G, H), Back);
	AddBox(C + FVector(-SX / 2 - G - T / 2, 0, H / 2), FVector(T, SY + 2 * G, H), Back);
	const float SideW = (SX - DoorW) / 2;
	for (int32 s = -1; s <= 1; s += 2) AddBox(C + FVector(s * (DoorW / 2 + (SideW + T + G) / 2), -SY / 2 - G - T / 2, H / 2), FVector(SideW + T + G, T, H), Back);
	AddBox(C + FVector(0, -SY / 2 - G - T / 2, DoorH + (H - DoorH) / 2), FVector(DoorW, T, H - DoorH), Back);
	if (bStone)
	{
		AddTiled(StoneWall, C + FVector(0, SY / 2 + 6, H / 2), FVector(SX, 12, H), 0.f, false);
		AddTiled(StoneWall, C + FVector(SX / 2 + 6, 0, H / 2), FVector(12, SY, H), 0.f, false);
		AddTiled(StoneWall, C + FVector(-SX / 2 - 6, 0, H / 2), FVector(12, SY, H), 0.f, false);
		for (int32 s = -1; s <= 1; s += 2) AddTiled(StoneWall, C + FVector(s * (DoorW / 2 + SideW / 2), -SY / 2 - 6, H / 2), FVector(SideW, 12, H), 0.f, false);
		AddTiled(StoneWall, C + FVector(0, -SY / 2 - 6, DoorH + (H - DoorH) / 2), FVector(DoorW, 12, H - DoorH), 0.f, false);
	}
	// door frame + door, set into the opening (the exit hotspot stands right in front of it: walk through)
	if (!AddPanel(DUN("Doors_And_Doorways", "SM_Doorway_Arched"), C + FVector(0, -SY / 2 - T / 2, 0), DoorW + 70, DoorH + 40, 90.f, false))
	{
		BeginTexture(TexStone, 1.f, false);
		for (int32 s = -1; s <= 1; s += 2) AddBox(C + FVector(s * (DoorW / 2 + 12), -SY / 2 + 4, DoorH / 2), FVector(24, 14, DoorH), StoneTint * 0.8f, FRotator::ZeroRotator, false);
		AddBox(C + FVector(0, -SY / 2 + 4, DoorH + 10), FVector(DoorW + 48, 14, 24), StoneTint * 0.8f, FRotator::ZeroRotator, false);
		EndTexture();
	}
	if (!AddPanel(DUN("Doors_And_Doorways", "SM_Door_Arched"), C + FVector(0, -SY / 2 - T / 2, 0), DoorW - 10, DoorH - 10, 90.f, true))
		AddBox(C + FVector(0, -SY / 2 - T / 2, DoorH / 2), FVector(DoorW - 10, 10, DoorH - 10), DarkWood);
	AddPointLight(C + FVector(0, 0, H - 60), FLinearColor(1.f, 0.82f, 0.6f), 400.f, FMath::Max(SX, SY) * 1.4f, 1);   // a candle-warm room light
	AddZoneBox(TEXT("indoor"), C + FVector(0, 0, H / 2), FVector(SX / 2 + 100, SY / 2 + 100, H));
	AddZoneBox(TEXT("wood"), C + FVector(0, 0, H / 2), FVector(SX / 2 + 100, SY / 2 + 100, H));
}


void AWoS2ChapterOneWorld::Library()
{
	// Elder Zooma's hut inside: the library (far away under the world, reached through the door)
	const FVector C(0, -40000, 0);
	const float SX = 1600, SY = 1100;
	Room(C, SX, SY, 520, FLinearColor(0.42f, 0.3f, 0.2f), FLinearColor(0.72f, 0.55f, 0.95f), true);   // purple tiles
	const FVector North(0, 1, 0);
	const FVector NorthFace = C + FVector(0, SY / 2, 0);
	const FLinearColor Books[6] = { FLinearColor(0.6f, 0.1f, 0.1f), FLinearColor(0.15f, 0.35f, 0.6f), FLinearColor(0.2f, 0.5f, 0.2f), FLinearColor(0.75f, 0.6f, 0.2f), FLinearColor(0.45f, 0.2f, 0.5f), FLinearColor(0.8f, 0.75f, 0.65f) };
	// two bookshelves standing flush against the north wall
	for (int32 s = 0; s < 2; ++s)
	{
		const FVector SC = C + FVector(s == 0 ? -560.f : 560.f, SY / 2 - 40.f, 0);
		if (FlushToWall(AddPanel(s == 0 ? DUN("Furniture", "SM_Bookshelf_A") : DUN("Furniture", "SM_Bookshelf_B"), SC, 320, 420, -90.f), NorthFace, North)) continue;
		const FVector B0 = C + FVector(SC.X - C.X, SY / 2 - 32, 0);
		AddBox(B0 + FVector(0, 0, 200), FVector(280, 60, 400), DarkWood);
		for (int32 r = 0; r < 4; ++r)
			for (int32 b = 0; b < 9; ++b)
				AddBox(B0 + FVector(-115 + b * 28, -31, 55 + r * 95 + (35 + (b % 3) * 3)), FVector(22, 8, 70 + (b % 3) * 6), Books[(b + r + s) % 6], FRotator::ZeroRotator, false);
	}
	Spot(TEXT("games_shelf"), C.X - 560, C.Y + 400, 200);
	Spot(TEXT("zork_book"), C.X + 560, C.Y + 400, 200);
	// the painting of the three-headed monkey: a gold frame 3 cm in front of the wall, the picture on it
	const float WallY = C.Y + SY / 2;
	AddBox(FVector(C.X, WallY - 6, 300), FVector(270, 6, 310), FLinearColor(0.75f, 0.58f, 0.2f), FRotator::ZeroRotator, false);
	AddPicture(FVector(C.X, WallY - 10, 300), FRotator(0, -90, 0), FVector2D(230, 270), TEXT("WoS2/cards/monkey_painting.png"));
	Spot(TEXT("monkey_painting"), C.X, C.Y + 440, 280);
	// table with a chair, a red book and a candle; the small table with the Garden Lore book
	if (AddMesh(DUN("Furniture", "SM_Table_Large"), C + FVector(-200, 0, 0), FVector(300, 140, 0), 0.f, true, EFit::Uniform))
	{
		AddMesh(DUN("Furniture", "SM_Chair"), C + FVector(-200, -150, 0), FVector(0, 0, 110), 90.f, true, EFit::Height);
		const FVector TableTop = C + FVector(-200, 0, MeshSize(DUN("Furniture", "SM_Table_Large")).Z * (300.f / FMath::Max(1.f, MeshSize(DUN("Furniture", "SM_Table_Large")).GetMax())));
		AddMesh(DUN("Props", "SM_Book_Red"), TableTop + FVector(-40, 20, 0), FVector(0, 0, 10), 30.f, false, EFit::Height);
		AddMesh(DUN("Lighting", "SM_Candle_Dish"), TableTop + FVector(80, 20, 0), FVector(0, 0, 30), 0.f, false, EFit::Height);
	}
	else
	{
		AddBox(C + FVector(-200, 0, 45), FVector(260, 90, 90), DarkWood);
		AddBox(C + FVector(-200, 0, 95), FVector(240, 80, 14), FLinearColor(0.7f, 0.08f, 0.08f), FRotator::ZeroRotator, false);
	}
	if (AddMesh(DUN("Furniture", "SM_Table_Small"), C + FVector(450, 50, 0), FVector(100, 100, 0), 0.f, true, EFit::Uniform))
	{
		const FVector Sz = MeshSize(DUN("Furniture", "SM_Table_Small"));
		const float Top = Sz.Z * (100.f / FMath::Max(1.f, FMath::Max(Sz.X, Sz.Y)));
		AddMesh(DUN("Props", "SM_Book_Green"), C + FVector(450, 50, Top), FVector(0, 0, 14), 0.f, false, EFit::Height);   // Garden Lore
	}
	else
	{
		AddBox(C + FVector(450, 50, 60), FVector(70, 70, 120), DarkWood);
		AddBox(C + FVector(450, 50, 126), FVector(80, 70, 10), FLinearColor(0.55f, 0.35f, 0.15f), FRotator(0, 0, -15), false);
	}
	AddMesh(DUN("Lighting", "SM_Fire_Dish"), C + FVector(650, -380, 0), FVector(0, 0, 120), 0.f, true, EFit::Height);
	AddPointLight(C + FVector(650, -380, 140), FLinearColor(1.f, 0.6f, 0.25f), 160.f, 700.f, 1);
	Spot(TEXT("garden_lore"), C.X + 450, C.Y + 50, 130);
	// the brass lamp on a little wooden chest
	AddBox(C + FVector(-600, -300, 20), FVector(120, 120, 40), DarkWood);
	BeginGroup(TEXT("brass_lamp"));
	AddCylinder(C + FVector(-600, -300, 55), 40, 30, FLinearColor(0.8f, 0.6f, 0.2f), false);
	AddSphere(C + FVector(-600, -300, 85), FVector(30, 30, 40), FLinearColor(0.85f, 0.65f, 0.25f), false);
	EndGroup();
	Spot(TEXT("brass_lamp"), C.X - 600, C.Y - 300, 80);
	Spot(TEXT("library_exit"), C.X, C.Y - SY / 2 + 40, 110);
	Spot(TEXT("library_in"), C.X, C.Y - 300, 0, 90);
	Spot(TEXT("library_c"), C.X, C.Y);
	Spot(TEXT("zooma_spot"), C.X + 250, C.Y + 250, 0, -90);
}

void AWoS2ChapterOneWorld::Workshop()
{
	// Bix's workshop inside: clean and tidy-ish. One plank floor, everything stands on it or hangs flat on a wall.
	const FVector C(6000, -40000, 0);
	const float SX = 1600, SY = 1100;
	Room(C, SX, SY, 480, FLinearColor(0.33f, 0.2f, 0.11f), FLinearColor(0.85f, 0.7f, 0.55f), false);
	const float NorthY = C.Y + SY / 2, WestX = C.X - SX / 2, EastX = C.X + SX / 2;
	const FLinearColor Plank(0.75f, 0.55f, 0.38f);
	// the workbench against the north wall: thick planked top, four legs, a low shelf
	const float BenchY = NorthY - 2 - 80, BenchTop = 96;
	BeginTexture(FVP_TEX("T_wood_planks_01_BC"), 120.f);
	AddBox(FVector(C.X - 150, BenchY, BenchTop - 7), FVector(760, 160, 14), Plank);
	AddBox(FVector(C.X - 150, BenchY, 28), FVector(720, 140, 8), Plank * 0.85f, FRotator::ZeroRotator, false);
	EndTexture();
	for (int32 x = -1; x <= 1; x += 2) for (int32 y = -1; y <= 1; y += 2)
		AddBox(FVector(C.X - 150 + x * 355, BenchY + y * 65, (BenchTop - 14) / 2), FVector(14, 14, BenchTop - 14), DarkWood, FRotator::ZeroRotator, false);
	// on the bench: coloured blocks, the GURU MEDITATION tablet standing on its foot, tools
	const FLinearColor Blk[4] = { FLinearColor(0.95f, 0.95f, 0.95f), FLinearColor(1.f, 0.8f, 0.1f), FLinearColor(0.4f, 0.75f, 0.95f), FLinearColor(0.9f, 0.2f, 0.15f) };
	for (int32 i = 0; i < 4; ++i) AddBox(FVector(C.X - 480 + i * 70, BenchY - 20, BenchTop + 20), FVector(40, 40, 40), Blk[i], FRotator(0, i * 9.f, 0), false);
	BeginTexture(TexStone, 1.f, false);
	AddBox(FVector(C.X + 60, BenchY + 40, BenchTop + 8), FVector(110, 40, 16), StoneTint * 0.6f, FRotator::ZeroRotator, false);
	AddBox(FVector(C.X + 60, BenchY + 40, BenchTop + 16 + 50), FVector(120, 14, 100), StoneTint * 0.5f, FRotator::ZeroRotator, false);
	EndTexture();
	AddSign(FVector(C.X + 60, BenchY + 32, BenchTop + 66), FRotator(0, -90, 0), FVector2D(110, 90), TEXT("GURU MEDITATION\n#00000004"), FLinearColor(0.95f, 0.1f, 0.05f), FLinearColor(0.02f, 0.02f, 0.02f));
	Spot(TEXT("guru_tablet"), C.X + 60, BenchY - 60, 150);
	AddMesh(FVP_MESH("props/deco", "SM_PROP_pan"), FVector(C.X + 250, BenchY - 10, BenchTop), FVector(45, 45, 0), 30.f, false, EFit::Uniform);
	AddMesh(FVP_MESH("props/deco", "SM_PROP_knife_01"), FVector(C.X + 180, BenchY - 40, BenchTop), FVector(30, 30, 0), 70.f, false, EFit::Uniform);
	AddMesh(FVP_MESH("props/container", "SM_PROP_bucket_02"), FVector(C.X - 380, BenchY + 20, 32), FVector(0, 0, 45), 0.f, false, EFit::Height);   // on the low shelf
	// the Competition Pro joystick on the bench
	BeginGroup(TEXT("competition_pro"));
	AddBox(FVector(C.X - 180, BenchY - 30, BenchTop + 6), FVector(50, 50, 12), FLinearColor(0.05f, 0.05f, 0.05f), FRotator::ZeroRotator, false);
	AddCylinder(FVector(C.X - 180, BenchY - 30, BenchTop + 30), 10, 40, FLinearColor(0.1f, 0.1f, 0.1f), false);
	AddSphere(FVector(C.X - 200, BenchY - 50, BenchTop + 16), FVector(12, 12, 8), FLinearColor(0.9f, 0.1f, 0.1f), false);
	EndGroup();
	Spot(TEXT("competition_pro"), C.X - 180, BenchY - 30, 120);
	// gears mounted flat on the north wall above the bench (with a bolt in the middle)
	for (int32 i = 0; i < 3; ++i)
	{
		const float D = 150.f - i * 30.f;
		const FVector G(C.X - 480 + i * 330, NorthY - 2 - 10, 300 + (i % 2) * 50);
		AddShape(EStronkieShape::Cylinder, G, FVector(D, D, 20), FRotator(0, 0, 90), FLinearColor(0.6f, 0.45f, 0.2f), false);
		AddShape(EStronkieShape::Cylinder, G - FVector(0, 12, 0), FVector(D * 0.3f, D * 0.3f, 8), FRotator(0, 0, 90), FLinearColor(0.35f, 0.25f, 0.1f), false);
		for (int32 t = 0; t < 8; ++t)   // teeth, in the same flat plane
			AddBox(G + FVector(FMath::Cos(t * PI / 4) * D * 0.55f, 0, FMath::Sin(t * PI / 4) * D * 0.55f), FVector(D * 0.16f, 20, D * 0.16f), FLinearColor(0.55f, 0.4f, 0.18f), FRotator(-t * 45.f, 0, 0), false);
	}
	// a shelf on the west wall (brackets into the wall) with Kickstart disks
	BeginTexture(FVP_TEX("T_wood_planks_01_BC"), 120.f);
	AddBox(FVector(WestX + 2 + 30, C.Y + 100, 150), FVector(60, 320, 10), Plank);
	EndTexture();
	for (int32 s = -1; s <= 1; s += 2) AddBox(FVector(WestX + 2 + 20, C.Y + 100 + s * 130, 130), FVector(40, 8, 30), DarkWood, FRotator::ZeroRotator, false);
	for (int32 i = 0; i < 5; ++i) AddBox(FVector(WestX + 2 + 30, C.Y - 20 + i * 40, 175), FVector(40, 6, 40), FLinearColor(0.15f, 0.2f, 0.7f), FRotator::ZeroRotator, false);
	Spot(TEXT("kickstart_shelf"), WestX + 120, C.Y + 100, 170);
	// a tall shelf flush on the east wall
	FlushToWall(AddPanel(FVP_MESH("props/furniture", "SM_PROP_market_shelf_01"), FVector(EastX - 60, C.Y + 120, 0), 280, 260, 180.f), FVector(EastX, 0, 0), FVector(1, 0, 0));
	// crates stacked like falling blocks (Stronkie's Blocks), standing on the floor
	const int32 Shape[7][2] = { {0,0},{1,0},{2,0},{1,1}, {4,0},{4,1},{5,1} };
	const FLinearColor TC[2] = { FLinearColor(0.6f, 0.2f, 0.75f), FLinearColor(0.2f, 0.7f, 0.25f) };
	for (int32 i = 0; i < 7; ++i)
		AddBox(FVector(C.X - 650 + Shape[i][0] * 61, C.Y - 300, 30 + Shape[i][1] * 60), FVector(60, 60, 60), TC[i < 4 ? 0 : 1]);
	Spot(TEXT("block_crates"), C.X - 500, C.Y - 300, 80);
	// the junk pile in the north-east corner: every piece on the floor, none inside another
	struct FJunk { const TCHAR* Mesh; FVector At; float H; float Yaw; bool bCol; };
	const FJunk Junk[7] = {
		{ FVP_MESH("props/container", "SM_PROP_barrel_03"), FVector(EastX - 90, NorthY - 90, 0), 105.f, 10.f, true },
		{ FVP_MESH("props/container", "SM_PROP_barrel_04"), FVector(EastX - 220, NorthY - 80, 0), 95.f, 70.f, true },
		{ FVP_MESH("props/container", "SM_PROP_crate_01"), FVector(EastX - 100, NorthY - 250, 0), 85.f, 20.f, true },
		{ FVP_MESH("props/container", "SM_PROP_box_03"), FVector(EastX - 260, NorthY - 230, 0), 60.f, 55.f, true },
		{ FVP_MESH("props/food", "SM_PROP_sack_05"), FVector(EastX - 360, NorthY - 120, 0), 65.f, 140.f, false },
		{ FVP_MESH("props/container", "SM_PROP_basket_02"), FVector(EastX - 340, NorthY - 300, 0), 45.f, 30.f, false },
		{ FVP_MESH("props/container", "SM_PROP_bucket_01"), FVector(EastX - 120, NorthY - 380, 0), 45.f, 0.f, false } };
	for (const FJunk& J : Junk) AddMesh(J.Mesh, J.At, FVector(0, 0, J.H), J.Yaw, J.bCol, EFit::Height);
	AddMesh(FVP_MESH("props/vehicles", "SM_PROP_cart_wheel_small"), FVector(EastX - 250, NorthY - 400, 0), FVector(90, 90, 0), 25.f, false, EFit::Uniform, 0.f, 90.f);   // a wheel lying flat
	Spot(TEXT("junk_pile"), EastX - 230, NorthY - 260, 80);
	// the little RC car on the floor
	AddBox(C + FVector(300, -350, 20), FVector(80, 45, 25), FLinearColor(0.9f, 0.4f, 0.05f), FRotator::ZeroRotator, false);
	for (int32 x = -1; x <= 1; x += 2) for (int32 y = -1; y <= 1; y += 2) AddCylinder(C + FVector(300 + x * 30, -350 + y * 24, 11), 22, 10, FLinearColor(0.05f, 0.05f, 0.05f), false);
	Spot(TEXT("rc_car"), C.X + 300, C.Y - 350, 40);
	AddMesh(FVP_MESH("props/container", "SM_PROP_barrel_05"), FVector(WestX + 70, C.Y - SY / 2 + 70, 0), FVector(0, 0, 110), 0.f, true, EFit::Height);
	AddMesh(FVP_MESH("props/furniture", "SM_PROP_stool_01"), C + FVector(-200, 250, 0), FVector(0, 0, 60), 0.f, true, EFit::Height);
	Spot(TEXT("workshop_exit"), C.X, C.Y - SY / 2 + 40, 110);
	Spot(TEXT("workshop_in"), C.X, C.Y - 300, 0, 90);
	Spot(TEXT("workshop_c"), C.X, C.Y);
	Spot(TEXT("bix_spot"), C.X + 200, C.Y + 80, 0, -90);
}
