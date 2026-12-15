// World of Stronkie 2 - Chapter Two places: the Lookout Tower and the glider, the festival bunting high up,
// the Crystal Mountains plateau (Frostscape) with the Snowy Ledge, the Ice Cave (dungeon + ice) and the
// Sky Temple (Stylised Dungeon Pack): Museum of the Old Ones, Hall of the Hero, Computer Lab of the First Age,
// observatory with the great telescope. All placeholders built from shapes when a pack is missing.
// Created By Mark Stronks, Stronkie Soft (c) 2026
#include "WoS2ChapterOneWorld.h"
#include "Engine/World.h"

#define FVP_MESH(Sub, Name) TEXT("/Game/Fantastic_Village_Pack/meshes/" Sub "/" Name)
#define DUN(Sub, Name) TEXT("/Game/Stylised_Dungeon_Pack/Meshes/" Sub "/" Name)
#define FROST(Name) TEXT("/Game/Frostscape/Meshes/" Name)
#define FROST_TEX(Name) TEXT("/Game/Frostscape/Textures/" Name)

namespace
{
	const FLinearColor SnowCol(0.9f, 0.93f, 0.98f), Ice(0.55f, 0.8f, 1.f), IceDeep(0.25f, 0.5f, 0.85f), TempleWhite(0.88f, 0.88f, 0.92f);
	const FLinearColor Wood2(0.36f, 0.22f, 0.11f), Dark(0.05f, 0.05f, 0.06f), Beige(0.82f, 0.78f, 0.66f), Brass(0.8f, 0.6f, 0.22f);
	const FVector PlateauC(0, 60000, 0), LedgeC(0, 55600, 0), IceC(-3800, 61200, 0), TempleC(3800, 64200, 0);
	const TCHAR* const Hemlocks[6] = { FROST("SM_Hemlock_A"), FROST("SM_Hemlock_B"), FROST("SM_Hemlock_C"), FROST("SM_Hemlock_D"), FROST("SM_Hemlock_E"), FROST("SM_Hemlock_F") };
	const TCHAR* const Rocks[6] = { FROST("SM_Rock_A"), FROST("SM_Rock_B"), FROST("SM_Rock_C"), FROST("SM_Rock_D"), FROST("SM_Rock_E"), FROST("SM_Rock_F") };
	const TCHAR* const Cliffs[4] = { FROST("SM_Cliff_01"), FROST("SM_Cliff_02"), FROST("SM_Cliff_03"), FROST("SM_Cliff_04") };
}

void AWoS2ChapterOneWorld::SnapToFloor(FName SpotName, const FVector& XY, float MaxZ)
{
	// find the first floor above the ground here (a tower platform) and put the spot on top of it
	UWorld* W = GetWorld();
	float Z = MaxZ * 0.5f;
	if (W)
	{
		FHitResult Up, Down;
		FCollisionQueryParams Q(TEXT("WoS2Floor"), true);
		float From = MaxZ;
		if (W->LineTraceSingleByChannel(Up, FVector(XY.X, XY.Y, 30.f), FVector(XY.X, XY.Y, MaxZ), ECC_WorldStatic, Q)) From = Up.ImpactPoint.Z + 160.f;
		if (W->LineTraceSingleByChannel(Down, FVector(XY.X, XY.Y, From), FVector(XY.X, XY.Y, 0.f), ECC_WorldStatic, Q)) Z = Down.ImpactPoint.Z;
	}
	const bool bOld = bFollowGround;
	bFollowGround = false;   // Z is measured already
	AddSpot(SpotName, FVector(XY.X, XY.Y, Z), XY.Z);   // XY.Z = facing
	bFollowGround = bOld;
}

void AWoS2ChapterOneWorld::Footprints(const FVector& From, const FVector& To, float Size, int32 Count, bool bSki)
{
	const FVector D = (To - From) / FMath::Max(1, Count);
	const FVector Side = FRotator(0, D.Rotation().Yaw + 90.f, 0).Vector();
	const FLinearColor Print(0.62f, 0.68f, 0.8f);
	for (int32 i = 0; i < Count; ++i)
	{
		const FVector P = From + D * i + Side * ((i % 2) ? Size * 0.45f : -Size * 0.45f);
		if (bSki)
		{
			for (int32 s = -1; s <= 1; s += 2)
				AddBox(From + D * (i + 0.5f) + Side * (s * 14.f) + FVector(0, 0, 1), FVector(D.Size(), 7, 2), Print, D.Rotation(), false);
			continue;
		}
		AddSphere(P + FVector(0, 0, 1), FVector(Size, Size * 0.55f, 4), Print, false);
		for (int32 t = -1; t <= 1; ++t)   // toes
			AddSphere(P + D.GetSafeNormal() * Size * 0.6f + Side * t * Size * 0.22f + FVector(0, 0, 1), FVector(Size * 0.2f, Size * 0.16f, 4), Print, false);
	}
}

void AWoS2ChapterOneWorld::Computer(const FVector& At, int32 Kind, float FaceYaw)
{
	// the four computers of the First Age on their desks (+ their screens)
	const FRotator R(0, FaceYaw, 0);
	float DeskTop = 82.f;
	const TCHAR* Table = FVP_MESH("props/furniture", "SM_PROP_table_02");
	const FVector TE = MeshSize(Table);
	if (!TE.IsZero() && AddMesh(Table, At, FVector(240, 140, 0), FaceYaw + 90.f, true, EFit::Uniform))
		DeskTop = TE.Z * FMath::Min(240.f / FMath::Max(TE.X, TE.Y), 140.f / FMath::Max(1.f, FMath::Min(TE.X, TE.Y)));
	else AddBox(At + FVector(0, 0, 40), FVector(140, 240, 80), Wood2, R);
	const FVector Top = At + FVector(0, 0, DeskTop);
	auto L = [&](float X, float Y, float Z) { return Top + R.RotateVector(FVector(X, Y, Z)); };
	const FLinearColor Grey(0.55f, 0.55f, 0.58f), Brown(0.42f, 0.32f, 0.22f);
	const TCHAR* ScreenText[4] = { TEXT("AMIGA 500\n\nINSERT DISK"), TEXT("**** COMMODORE 64 ****\n64K RAM SYSTEM\nREADY."), TEXT("ATARI ST\n\nGEM DESKTOP"), TEXT("C:\\>_") };
	const FLinearColor ScreenFg[4] = { FLinearColor(1, 1, 1), FLinearColor(0.6f, 0.6f, 1.f), FLinearColor(0.05f, 0.05f, 0.05f), FLinearColor(0.75f, 0.75f, 0.75f) };
	const FLinearColor ScreenBg[4] = { FLinearColor(0.1f, 0.3f, 0.7f), FLinearColor(0.2f, 0.2f, 0.65f), FLinearColor(0.85f, 0.85f, 0.85f), FLinearColor(0.02f, 0.02f, 0.02f) };
	const FLinearColor Case = Kind == 1 ? Brown : (Kind == 2 ? Grey : Beige);
	// keyboard / computer (A500, C64, ST are all "computer in the keyboard"; the PC has a tower)
	AddBox(L(30, 0, 6), FVector(70, Kind == 1 ? 170 : 200, 12), Case, R, false);
	AddBox(L(42, 0, 13), FVector(40, Kind == 1 ? 150 : 180, 3), Case * 0.6f, R, false);   // keys
	if (Kind == 3) AddBox(L(-10, 120, 45), FVector(70, 30, 90), Beige, R, false);       // PC tower
	// monitor
	AddBox(L(-25, 0, 45), FVector(55, 70, 60), Kind == 2 ? FLinearColor(0.9f, 0.9f, 0.88f) : Beige, R, false);
	AddSign(L(3, 0, 48), R, FVector2D(56, 42), ScreenText[Kind], ScreenFg[Kind], ScreenBg[Kind]);
	if (Kind == 0) AddBox(L(30, -75, 2), FVector(14, 22, 4), Beige, R, false);           // the Amiga's two-button mouse
}

// ----------------------------------------------------------------- the village (Chapter Two bits)

void AWoS2ChapterOneWorld::ChapterTwoVillage()
{
	// Lookout Tower west of the square (FANTASTIC Village Pack watchtower)
	const FVector TW(-4600, 2400, 0);
	if (!AddMesh(FVP_MESH("props/construction", "SM_PROP_watchtower_wood_01"), TW, FVector(0, 0, 1100), 90.f, true, EFit::Height))
	{
		for (int32 x = -1; x <= 1; x += 2) for (int32 y = -1; y <= 1; y += 2) AddBox(TW + FVector(x * 170, y * 170, 380), FVector(30, 30, 760), Wood2);
		AddBox(TW + FVector(0, 0, 700), FVector(460, 460, 24), Wood2);
		for (int32 s = 0; s < 4; ++s) AddBox(TW + FRotator(0, s * 90.f, 0).RotateVector(FVector(225, 0, 760)), FVector(12, 460, 90), Wood2, FRotator(0, s * 90.f, 0), false);
	}
	Spot(TEXT("tower"), TW.X + 350, TW.Y - 350, 150);
	Spot(TEXT("tower_base"), TW.X + 420, TW.Y - 520, 0, 120);
	SnapToFloor(TEXT("tower_top"), FVector(TW.X - 60, TW.Y + 20, -45.f), 1600.f);
	SnapToFloor(TEXT("tower_glider"), FVector(TW.X + 60, TW.Y - 40, 0.f), 1600.f);
	SnapToFloor(TEXT("bix_tower"), FVector(TW.X + 80, TW.Y + 110, -100.f), 1600.f);
	SnapToFloor(TEXT("tower_down"), FVector(TW.X - 110, TW.Y - 110, 0.f), 1600.f);
	{
		FTransform T;
		if (FindSpot(TEXT("tower_down"), T)) AddSpot(TEXT("tower_down"), T.GetLocation() + FVector(0, 0, 60), 0.f);
	}
	AddZone(TEXT("wood"), TW + FVector(0, 0, 900), 400.f, 500.f);

	// the festival bunting, high up between two tall poles near Gobbo's stall (Pip climbs for it)
	const FVector BA(2150, -2250, 0), BB(2850, -1650, 0);
	for (const FVector& Pole : { BA, BB })
		if (!AddMesh(FVP_MESH("props/construction", "SM_PROP_wall_wood_post_01"), Pole, FVector(0, 0, 620), 0.f, true, EFit::Height))
			AddCylinder(Pole + FVector(0, 0, 310), 24, 620, Wood2);
	BeginGroup(TEXT("c2_bunting_high"));
	Bunting(BA + FVector(0, 0, 600), BB + FVector(0, 0, 600), 8);
	EndGroup();
	Spot(TEXT("bunting_high"), 2500, -1950, 520);
	Spot(TEXT("pip_bunting"), 2300, -1750, 0, -60);
	Spot(TEXT("pip_bunting_top"), 2500, -1950, 470, -90);

	// Kickstart disks 1.3, 2.0 and 3.1 in Bix's junk (tribute)
	const FVector WS(6000, -40000, 0);
	const FLinearColor DiskCol[3] = { FLinearColor(0.15f, 0.2f, 0.7f), FLinearColor(0.2f, 0.2f, 0.22f), FLinearColor(0.75f, 0.15f, 0.15f) };
	for (int32 i = 0; i < 3; ++i)
	{
		AddBox(WS + FVector(690 + i * 14, 300, 88 + i * 3), FVector(36, 36, 3), DiskCol[i], FRotator(0, i * 25.f, 0), false);   // on top of the crate
		AddBox(WS + FVector(690 + i * 14, 300, 90 + i * 3), FVector(16, 24, 2), FLinearColor(0.85f, 0.85f, 0.85f), FRotator(0, i * 25.f, 0), false);
	}
	Spot(TEXT("kickstart_junk"), WS.X + 700, WS.Y + 300, 100);

	// Chapter Two places in the village
	Spot(TEXT("square_ch2_start"), -350, -1450, 0, 60);
	Spot(TEXT("lyra_square2"), 50, -1250, 0, -150);
	Spot(TEXT("zooma_square"), -600, -1100, 0, -40);
	Spot(TEXT("gobbo_ch2"), 1340, -1250, 0, 90);
}

// ----------------------------------------------------------------- the Crystal Mountains (Frostscape)

void AWoS2ChapterOneWorld::Plateau()
{
	// snow ground, its edge, snowy hemlocks and rocks, cliffs and peaks all round
	// snow land to the horizon (it starts where the green land ends), soft snow drifts
	BeginTexture(FROST_TEX("T_Snow_BaseColor"), 600.f);
	AddBox(PlateauC + FVector(0, 0, -100), FVector(46000, 46000, 200), FLinearColor(1.f, 1.f, 1.f));
	EndTexture();
	KeepClear(TempleC + FVector(0, -200, 0), 2800.f);
	KeepClear(LedgeC, 1500.f);
	KeepClear(IceC, 1900.f);
	Mounds(PlateauC, 7000, 26, true);
	const float E = 7900.f;
	AddInvisibleWall(PlateauC + FVector(0, -E, 500), FVector(2 * E, 60, 3000), FRotator::ZeroRotator);
	AddInvisibleWall(PlateauC + FVector(0, E, 500), FVector(2 * E, 60, 3000), FRotator::ZeroRotator);
	AddInvisibleWall(PlateauC + FVector(-E, 0, 500), FVector(60, 2 * E, 3000), FRotator::ZeroRotator);
	AddInvisibleWall(PlateauC + FVector(E, 0, 500), FVector(60, 2 * E, 3000), FRotator::ZeroRotator);
	FRandomStream R(777);
	for (int32 i = 0; i < 46; ++i)
	{
		const float A = R.FRandRange(0.f, 360.f), D = R.FRandRange(5200.f, 7600.f);
		const FVector P = PlateauC + FRotator(0, A, 0).RotateVector(FVector(D, 0, 0));
		if (FVector::Dist2D(P, LedgeC) < 1500.f) continue;
		if (!AddMesh(Hemlocks[i % 6], P, FVector(0, 0, R.FRandRange(700.f, 1300.f)), R.FRandRange(0.f, 360.f), true, EFit::Height))
		{
			AddCylinder(P + FVector(0, 0, 100), 50, 200, Wood2);
			AddSphere(P + FVector(0, 0, 600), FVector(420, 420, 800), FLinearColor(0.12f, 0.25f, 0.18f), false);
		}
	}
	for (int32 i = 0; i < 26; ++i)
	{
		const FVector P = PlateauC + FVector(R.FRandRange(-7000.f, 7000.f), R.FRandRange(-7000.f, 7000.f), 0);
		if (FVector::Dist2D(P, TempleC) < 2800.f || FVector::Dist2D(P, LedgeC) < 1300.f || FVector::Dist2D(P, IceC) < 1900.f) continue;
		const float S = R.FRandRange(120.f, 380.f);
		if (!AddMesh(Rocks[i % 6], P - FVector(0, 0, S * 0.35f), FVector(S, S, S), R.FRandRange(0.f, 360.f), true, EFit::Uniform, R.FRandRange(-12.f, 12.f), R.FRandRange(-12.f, 12.f)))
			AddSphere(P, FVector(S, S * 0.8f, S * 0.6f), FLinearColor(0.5f, 0.5f, 0.55f));
	}
	// the Crystal Mountains all round: cliffs close by, high snowy peaks behind
	for (int32 i = 0; i < 16; ++i)
	{
		const float A = i * 22.5f;
		if (A > 235.f && A < 305.f) continue;   // the pass in the south: the glider comes in this way
		const FVector P = PlateauC + FRotator(0, A, 0).RotateVector(FVector(9800, 0, 0));
		if (!AddMesh(Cliffs[i % 4], P - FVector(0, 0, 400), FVector(5000, 5000, 5000), A + 180.f + R.FRandRange(-20.f, 20.f), false, EFit::Uniform))
			AddSphere(P + FVector(0, 0, 1200), FVector(5000, 4000, 3600), FLinearColor(0.42f, 0.44f, 0.52f), false);
		// high mountains behind, standing on the snow land, pines at their feet
		const FVector Q = PlateauC + FRotator(0, A + 11.f, 0).RotateVector(FVector(R.FRandRange(16000.f, 20000.f), 0, 0));
		const float QS = R.FRandRange(11000.f, 16000.f);
		AddMeshI(Cliffs[(i + 2) % 4], Q - FVector(0, 0, QS * 0.08f), FVector(QS, QS, QS), R.FRandRange(0.f, 360.f), false, EFit::Uniform);
		for (int32 k = 0; k < 6; ++k)
		{
			const FVector H = Q + FRotator(0, R.FRandRange(0.f, 360.f), 0).RotateVector(FVector(R.FRandRange(QS * 0.45f, QS * 0.7f), 0, 0));
			AddMeshI(Hemlocks[R.RandRange(0, 5)], H - FVector(0, 0, 10), FVector(0, 0, R.FRandRange(1100.f, 2000.f)), R.FRandRange(0.f, 360.f), false, EFit::Height);
		}
	}
	// glowing sky crystals on the high ridges (why they are the Crystal Mountains)
	for (int32 i = 0; i < 10; ++i)
	{
		const FVector P = PlateauC + FRotator(0, i * 36.f + 8.f, 0).RotateVector(FVector(8600, 0, 0)) + FVector(0, 0, 900);
		BeginGlow(1.6f, 0.3f);
		for (int32 k = 0; k < 3; ++k)   // a cluster of tilted crystal prisms
			AddBox(P + FVector(R.FRandRange(-60.f, 60.f), R.FRandRange(-60.f, 60.f), 0), FVector(90, 90, k == 0 ? 520.f : 300.f), i % 2 ? FLinearColor(0.5f, 0.75f, 1.f) : FLinearColor(0.75f, 0.55f, 1.f), FRotator(R.FRandRange(-20.f, 20.f), R.FRandRange(0.f, 90.f), R.FRandRange(-20.f, 20.f)), false);
		EndGlow();
	}
	// snowy bushes and ferns in loose clumps, a few rocks in the snow
	ScatterPlants(PlateauC, 7200, 380, 6060, 1.f, true);
	AddZone(TEXT("snow"), PlateauC, 9500.f, 4000.f);
}

void AWoS2ChapterOneWorld::Ledge()
{
	// the glider lands here: Vex's old tent, a FOR SALE sign, Bix's DO NOT SHOUT sign, huge footprints
	const FVector L = LedgeC;
	// the rocky lip of the ledge: rocks half in the snow
	for (int32 i = 0; i < 9; ++i)
	{
		const FVector P = L + FVector(-1300 + i * 330, -1900 + (i % 3) * 120, 0);
		const float S = 350.f + (i * 97 % 5) * 60.f;
		AddMesh(Rocks[i % 6], P - FVector(0, 0, S * 0.35f), FVector(S, S, S), i * 47.f, true, EFit::Uniform, (i % 3) * 6.f, (i % 2) * 8.f);
	}
	// Vex's old A-frame tent (two canvas sides, a back, a dark opening)
	const FVector Tent = L + FVector(-800, 600, 0);
	for (int32 s = -1; s <= 1; s += 2)
		AddBox(Tent + FVector(0, s * 95, 110), FVector(380, 14, 260), FLinearColor(0.2f, 0.32f, 0.22f), FRotator(0, 0, s * 36.f));
	AddBox(Tent + FVector(-185, 0, 95), FVector(12, 250, 180), FLinearColor(0.18f, 0.28f, 0.2f), FRotator::ZeroRotator, false);
	AddBox(Tent + FVector(186, 0, 70), FVector(6, 110, 130), Dark, FRotator::ZeroRotator, false);   // the opening
	AddBox(Tent + FVector(0, 0, 222), FVector(390, 60, 14), SnowCol, FRotator::ZeroRotator, false);  // snow on the ridge
	if (!AddMesh(FVP_MESH("props/deco", "SM_PROP_sign_02"), Tent + FVector(260, -260, 0), FVector(0, 0, 160), 0.f, true, EFit::Height))
		AddCylinder(Tent + FVector(260, -260, 70), 10, 140, Wood2);
	AddSign(Tent + FVector(275, -260, 140), FRotator(0, 0, 0), FVector2D(120, 50), TEXT("FOR SALE\nslightly evil"), FLinearColor(0.7f, 0.05f, 0.05f), FLinearColor(0.95f, 0.92f, 0.82f));
	const FVector Shout = L + FVector(700, 300, 0);
	if (!AddMesh(FVP_MESH("props/deco", "SM_PROP_signpost_01"), Shout, FVector(0, 0, 190), 180.f, true, EFit::Height))
		AddCylinder(Shout + FVector(0, 0, 90), 12, 180, Wood2);
	AddSign(Shout + FVector(-15, 0, 165), FRotator(0, 180, 0), FVector2D(150, 60), TEXT("DO NOT SHOUT!\n(avalanches) - Bix"), FLinearColor(0.1f, 0.1f, 0.1f), FLinearColor(1.f, 0.85f, 0.2f));
	// huge footprints going from the ledge to the Ice Cave
	Footprints(L + FVector(400, 900, 0), IceC + FVector(900, -900, 0), 70.f, 14);
	Spot(TEXT("ledge_c"), L.X, L.Y + 200);
	Spot(TEXT("ledge_land"), L.X, L.Y - 100, 0, 90);
	Spot(TEXT("ledge_sledge"), L.X + 380, L.Y - 350, 0, 70);
	Spot(TEXT("lyra_ledge"), L.X - 260, L.Y + 150, 0, -40);
	Spot(TEXT("vex_tent"), Tent.X + 140, Tent.Y, 140);
	Spot(TEXT("for_sale"), Tent.X + 270, Tent.Y - 260, 140);
	Spot(TEXT("do_not_shout"), Shout.X, Shout.Y, 160);
	Spot(TEXT("footprints"), L.X + 700, L.Y + 1500, 20);
}

void AWoS2ChapterOneWorld::IceCave()
{
	// a cave of rock and blue ice; icicles; the big white beast sleeps with its head on the telescope lens
	const FVector C = IceC;
	for (int32 i = 0; i < 22; ++i)
	{
		const float A = i * (360.f / 22.f);
		if (A > 245.f && A < 295.f) continue;   // the way in (south)
		for (int32 Row = 0; Row < 2; ++Row)   // piled rocks (natural shape, never stretched)
		{
			const FVector P = C + FRotator(0, A + Row * 7.f, 0).RotateVector(FVector(Row == 0 ? 1450.f : 1300.f, 0, 0));
			const float S = Row == 0 ? 1150.f + (i % 3) * 120.f : 950.f + (i % 4) * 80.f;
			if (!AddMeshI(Rocks[(i + Row) % 6], FVector(P.X, P.Y, Row == 0 ? -250.f : 600.f), FVector(S, S, S), A * 3.7f + Row * 90.f, true, EFit::Uniform, (i % 5) * 4.f - 8.f, (i % 3) * 5.f - 5.f))
				AddSphere(P + FVector(0, 0, 400), FVector(S, S * 0.8f, S), FLinearColor(0.55f, 0.6f, 0.7f));
		}
	}
	BeginTexture(FROST_TEX("T_Rocks_Basecolor"), 500.f);
	AddSphere(C + FVector(0, 0, 1000), FVector(3200, 3200, 950), FLinearColor(0.6f, 0.68f, 0.8f));   // roof
	EndTexture();
	AddCylinder(C + FVector(0, 0, 2), 2600, 6, FLinearColor(0.75f, 0.88f, 1.f));                      // blue ice floor
	AddTiled(DUN("Floors", "SM_Stone_Floor_3x3"), C + FVector(0, 300, 6), FVector(1000, 1000, 4), 0.f, false);
	// icicles hanging from the roof + blue ice walls
	for (int32 i = 0; i < 24; ++i)
	{
		const FVector P = C + FRotator(0, i * 15.f, 0).RotateVector(FVector(FMath::FRandRange(500.f, 1050.f), 0, 0)) + FVector(0, 0, 700);
		BeginGlow(0.8f, 0.2f);
		const float IH = FMath::FRandRange(120.f, 260.f);
		AddBox(P - FVector(0, 0, IH * 0.4f), FVector(22, 22, IH), Ice, FRotator(FMath::FRandRange(-6.f, 6.f), i * 31.f, 45.f), false);   // an icicle
		EndGlow();
	}
	for (int32 i = 0; i < 6; ++i)
		AddBox(C + FRotator(0, 40.f + i * 50.f, 0).RotateVector(FVector(1050, 0, 220)), FVector(120, 320, 440), IceDeep, FRotator(0, 40.f + i * 50.f, 0));
	for (int32 i = 0; i < 4; ++i)
		AddPointLight(C + FRotator(0, i * 90.f + 45.f, 0).RotateVector(FVector(700, 0, 300)), Ice, 120.f, 1100.f, 2);
	// the lens under the beast's head (the beast is a character: "beast")
	BeginGroup(TEXT("lens_on_beast"));
	AddShape(EStronkieShape::Cylinder, C + FVector(0, -330, 18), FVector(70, 70, 14), FRotator(0, 0, 0), Brass, false);
	BeginGlow(1.2f, 0.3f);
	AddShape(EStronkieShape::Cylinder, C + FVector(0, -330, 26), FVector(56, 56, 4), FRotator(0, 0, 0), FLinearColor(0.6f, 0.85f, 1.f), false);
	EndGlow();
	EndGroup();
	// a red cap frozen in the ice (tribute)
	const FVector Cap = C + FVector(-950, -500, 0);
	AddBox(Cap + FVector(0, 0, 90), FVector(150, 150, 180), Ice, FRotator(0, 20, 0));
	AddSphere(Cap + FVector(40, 30, 175), FVector(50, 50, 30), FLinearColor(0.85f, 0.05f, 0.05f), false);
	AddBox(Cap + FVector(75, 30, 168), FVector(45, 40, 6), FLinearColor(0.85f, 0.05f, 0.05f), FRotator(0, 20, 0), false);
	// outside: footprints chasing a skier (tribute)
	Footprints(C + FVector(1600, -1800, 0), C + FVector(3200, -2600, 0), 55.f, 10);
	Footprints(C + FVector(1900, -1600, 0), C + FVector(3600, -2500, 0), 30.f, 8, true);
	AddZone(TEXT("cave"), C, 1500.f, 1500.f);
	AddZone(TEXT("stone"), C, 1500.f, 1500.f);
	Spot(TEXT("icecave_c"), C.X, C.Y);
	Spot(TEXT("icecave_in"), C.X, C.Y - 1000, 0, 90);
	Spot(TEXT("beast_spot"), C.X, C.Y, 0, -90);
	Spot(TEXT("beast_lens"), C.X, C.Y - 330, 40);
	Spot(TEXT("beast_stand"), C.X + 60, C.Y - 750, 0, 90);
	Spot(TEXT("lyra_cave"), C.X + 380, C.Y - 700, 0, 120);
	Spot(TEXT("red_cap"), Cap.X, Cap.Y, 150);
	Spot(TEXT("skier_tracks"), C.X + 2400, C.Y - 2200, 20);
}

void AWoS2ChapterOneWorld::Temple()
{
	// the Sky Temple of the Old Ones: white stone and crystal, a gate with a star-shaped lock.
	// Inside: Museum of the Old Ones (west, with the Hall of the Hero), Computer Lab (east), Observatory (north, open sky).
	const FVector T = TempleC;
	const float X0 = T.X - 1700, X1 = T.X + 1700, Y0 = T.Y - 2000, Y1 = T.Y + 1800;
	const float Hh = 560.f;
	AddBox(FVector(T.X, (Y0 + Y1) / 2, 15), FVector(X1 - X0 + 400, Y1 - Y0 + 400, 30), TempleWhite);                    // platform
	AddBox(FVector(T.X, Y0 - 350, 8), FVector(1400, 300, 16), TempleWhite * 0.95f);                                     // steps
	AddTiled(DUN("Floors", "SM_Tiled_Floor_3x3"), FVector(T.X, (Y0 + Y1) / 2, 32), FVector(X1 - X0, Y1 - Y0, 4), 0.f, false);
	const TCHAR* WallM = DUN("Walls", "SM_Stone_Wall_2x1");
	auto Wall = [&](const FVector& C, const FVector& S)
	{
		AddBox(C, S, TempleWhite);
		AddTiled(WallM, C - FVector(0, 0, S.Z / 2) + FVector(0, 0, S.Z / 2), S + FVector(4, 4, 0), 0.f, false);
	};
	// outer walls (south wall has the gate in the middle)
	Wall(FVector(T.X, Y1, Hh / 2), FVector(X1 - X0, 60, Hh));
	Wall(FVector(X0, (Y0 + Y1) / 2, Hh / 2), FVector(60, Y1 - Y0, Hh));
	Wall(FVector(X1, (Y0 + Y1) / 2, Hh / 2), FVector(60, Y1 - Y0, Hh));
	Wall(FVector((X0 + T.X - 300) / 2, Y0, Hh / 2), FVector(T.X - 300 - X0, 60, Hh));
	Wall(FVector((X1 + T.X + 300) / 2, Y0, Hh / 2), FVector(X1 - T.X - 300, 60, Hh));
	// inner walls: museum | lab, and both | observatory (with openings)
	const float YM = T.Y - 100;
	Wall(FVector(T.X, (Y0 + YM) / 2 + 300, Hh / 2), FVector(60, YM - Y0 - 600, Hh));
	Wall(FVector((X0 + T.X - 350) / 2, YM, Hh / 2), FVector(T.X - 350 - X0, 60, Hh));
	Wall(FVector((X1 + T.X + 350) / 2, YM, Hh / 2), FVector(X1 - T.X - 350, 60, Hh));
	// roof over museum + lab; the observatory is open to the stars
	AddBox(FVector(T.X, (Y0 + YM) / 2, Hh + 15), FVector(X1 - X0 + 60, YM - Y0 + 60, 30), TempleWhite * 0.8f);
	// pillars, white crystal spires on the corners, the gate
	for (int32 s = -1; s <= 1; s += 2)
	{
		if (!AddMesh(DUN("Columns_And_Pillars", "SM_Stone_Pillar"), FVector(T.X + s * 520, Y0 - 120, 30), FVector(0, 0, 640), 0.f, true, EFit::Height))
			AddCylinder(FVector(T.X + s * 520, Y0 - 120, 330), 110, 600, TempleWhite);
	}
	for (const FVector& Corner : { FVector(X0, Y0, 0), FVector(X1, Y0, 0), FVector(X0, Y1, 0), FVector(X1, Y1, 0) })
	{
		BeginGlow(1.4f, 0.25f);
		AddBox(Corner + FVector(0, 0, Hh + 420), FVector(150, 150, 840), FLinearColor(0.85f, 0.9f, 1.f), FRotator(0, 45, 0), false);   // crystal spire
		AddBox(Corner + FVector(60, 40, Hh + 200), FVector(80, 80, 380), FLinearColor(0.75f, 0.85f, 1.f), FRotator(14, 20, 8), false);
		EndGlow();
	}
	if (!AddPanel(DUN("Portals", "SM_Stone_Portal_Complete_A"), FVector(T.X, Y0 - 60, 30), 760, 820, -90.f, false))
	{
		for (int32 s = -1; s <= 1; s += 2) AddBox(FVector(T.X + s * 330, Y0 - 60, 330), FVector(80, 120, 600), TempleWhite);
		AddBox(FVector(T.X, Y0 - 60, 640), FVector(740, 120, 80), TempleWhite);
	}
	// the gate: a crystal slab with a star-shaped hollow, until Lyra's shard opens it
	BeginGroup(TEXT("temple_gate_closed"));
	BeginGlow(0.9f, 0.15f);
	AddBox(FVector(T.X, Y0, 290), FVector(560, 40, 520), FLinearColor(0.6f, 0.8f, 1.f));
	EndGlow();
	AddBox(FVector(T.X, Y0, 290), FVector(600, 80, 560), FLinearColor(0.6f, 0.8f, 1.f));   // solid
	EndGroup();
	BeginGlow(3.f, 0.4f);
	for (int32 p = 0; p < 5; ++p)   // the star lock
		AddShape(EStronkieShape::Box, FVector(T.X, Y0 - 50, 330) + FRotator(0, 0, p * 72.f).RotateVector(FVector(0, 0, 28)), FVector(18, 8, 34), FRotator(0, 0, p * 72.f), FLinearColor(1.f, 0.95f, 0.7f), false);
	EndGlow();
	AddPointLight(FVector(T.X, Y0 - 150, 340), FLinearColor(0.8f, 0.9f, 1.f), 300.f, 900.f, 2);

	// ---- Museum of the Old Ones + the Hall of the Hero (west)
	const FVector M((X0 + T.X) / 2, (Y0 + YM) / 2, 32);
	if (!AddPanel(DUN("Furniture", "SM_Bookshelf_A"), FVector(X0 + 60, M.Y + 600, 32), 300, 400, 0.f)) AddBox(FVector(X0 + 60, M.Y + 600, 230), FVector(60, 280, 400), Wood2);
	// Hall of the Hero: plinths along the west wall
	const TCHAR* Exhibit[7] = { TEXT("hero_glasses"), TEXT("hero_kite"), TEXT("hero_plug"), TEXT("hero_fragments"), TEXT("hero_portrait"), TEXT("hero_bucket"), TEXT("hero_sandwich") };
	for (int32 i = 0; i < 7; ++i)
	{
		const FVector Pl(X0 + 170, Y0 + 320 + i * 230, 32);
		AddBox(Pl + FVector(0, 0, 50), FVector(100, 100, 100), TempleWhite * 0.92f);
		Spot(Exhibit[i], Pl.X, Pl.Y, 150);
	}
	auto On = [&](int32 i) { return FVector(X0 + 170, Y0 + 320 + i * 230, 132); };
	// Groucho glasses (glasses + nose + moustache)
	for (int32 s = -1; s <= 1; s += 2) AddShape(EStronkieShape::Cylinder, On(0) + FVector(10, s * 14, 20), FVector(22, 22, 4), FRotator(90, 0, 0), Dark, false);
	AddSphere(On(0) + FVector(18, 0, 10), FVector(14, 12, 16), FLinearColor(0.95f, 0.7f, 0.6f), false);
	AddBox(On(0) + FVector(18, 0, 0), FVector(8, 36, 6), Dark, FRotator::ZeroRotator, false);
	// Pip's kite
	AddBox(On(1) + FVector(0, 0, 40), FVector(4, 70, 70), FLinearColor(0.95f, 0.3f, 0.2f), FRotator(0, 0, 45), false);
	AddBox(On(1) + FVector(0, 0, 5), FVector(2, 2, 40), FLinearColor(0.9f, 0.9f, 0.9f), FRotator::ZeroRotator, false);
	// the plug of Vex's machine
	AddBox(On(2) + FVector(0, 0, 14), FVector(30, 40, 28), Dark, FRotator::ZeroRotator, false);
	for (int32 s = -1; s <= 1; s += 2) AddBox(On(2) + FVector(22, s * 9, 18), FVector(18, 4, 4), Brass, FRotator::ZeroRotator, false);
	// all 16 star fragments
	BeginGlow(2.5f, 0.3f);
	for (int32 k = 0; k < 16; ++k) AddShape(EStronkieShape::Sphere, On(3) + FVector((k % 4 - 1.5f) * 18, (k / 4 - 1.5f) * 18, 8), FVector(10, 10, 16), FRotator::ZeroRotator, FLinearColor(1.f, 0.9f, 0.5f), false);
	EndGlow();
	// Edmund's portrait
	AddBox(FVector(X0 + 40, Y0 + 320 + 4 * 230, 300), FVector(10, 160, 200), Brass, FRotator::ZeroRotator, false);
	AddSign(FVector(X0 + 50, Y0 + 320 + 4 * 230, 300), FRotator(0, 0, 0), FVector2D(140, 180), TEXT("SIR EDMUND\n\n(a very\nserious face)"), FLinearColor(0.15f, 0.1f, 0.05f), FLinearColor(0.8f, 0.72f, 0.55f));
	// Roger's bucket, "on loan"
	if (!AddMesh(FVP_MESH("props/container", "SM_PROP_bucket_01"), On(5), FVector(0, 0, 50), 0.f, false, EFit::Height))
		AddCylinder(On(5) + FVector(0, 0, 25), 50, 50, FLinearColor(0.55f, 0.55f, 0.6f), false);
	AddSign(On(5) + FVector(55, 0, -30), FRotator(0, 0, 0), FVector2D(80, 30), TEXT("ON LOAN"), FLinearColor(0.7f, 0.05f, 0.05f), FLinearColor(0.95f, 0.92f, 0.82f));
	// the Pilot's half-eaten sandwich
	AddBox(On(6) + FVector(0, 0, 6), FVector(50, 40, 6), FLinearColor(0.85f, 0.7f, 0.45f), FRotator(0, 15, 0), false);
	AddBox(On(6) + FVector(0, 0, 12), FVector(46, 36, 6), FLinearColor(0.3f, 0.6f, 0.2f), FRotator(0, 15, 0), false);
	AddBox(On(6) + FVector(-6, 0, 18), FVector(36, 40, 6), FLinearColor(0.85f, 0.7f, 0.45f), FRotator(0, 15, 0), false);
	AddSign(FVector(X0 + 60, Y0 + 180, 420), FRotator(0, 0, 0), FVector2D(300, 50), TEXT("HALL OF THE HERO"), FLinearColor(1.f, 0.85f, 0.3f), FLinearColor(0.2f, 0.1f, 0.3f));
	// the tiny city model (with a tiny museum, with a tiny city model, with ...)
	const FVector City(M.X + 350, M.Y + 300, 32);
	if (!AddMesh(DUN("Furniture", "SM_Table_Large"), City, FVector(300, 200, 0), 0.f, true, EFit::Uniform)) AddBox(City + FVector(0, 0, 45), FVector(300, 200, 90), Wood2);
	for (int32 h = 0; h < 9; ++h)
		AddBox(City + FVector((h % 3 - 1) * 70.f, (h / 3 - 1) * 50.f, 100 + (h % 2) * 6), FVector(30, 30, 20 + (h % 3) * 8), h == 4 ? TempleWhite : FLinearColor(0.6f, 0.4f, 0.3f), FRotator::ZeroRotator, false);
	Spot(TEXT("city_model"), City.X, City.Y, 130);
	// Ghost Zappers poster
	AddSign(FVector(T.X - 40, M.Y + 200, 300), FRotator(0, 180, 0), FVector2D(200, 260), TEXT("GHOST ZAPPERS\n\nWho you gonna\nzap?\n\nC64 + AMIGA"), FLinearColor(0.3f, 1.f, 0.4f), FLinearColor(0.05f, 0.05f, 0.1f));
	Spot(TEXT("ghost_poster"), T.X - 120, M.Y + 200, 300);
	AddMesh(DUN("Lighting", "SM_Fire_Dish"), FVector(M.X - 400, YM - 200, 32), FVector(0, 0, 130), 0.f, true, EFit::Height);
	AddPointLight(FVector(M.X, M.Y, 450), FLinearColor(1.f, 0.85f, 0.65f), 350.f, 2200.f, 1);
	Spot(TEXT("museum_c"), M.X, M.Y);
	Spot(TEXT("quill_spot"), M.X - 200, M.Y - 300, 32, -90);

	// ---- Computer Lab of the First Age (east)
	const FVector Lb((X1 + T.X) / 2, (Y0 + YM) / 2, 32);
	for (int32 k = 0; k < 4; ++k)
	{
		const FVector D(Lb.X - 520 + k * 350, YM - 260, 32);
		Computer(D, k, -90.f);
	}
	Spot(TEXT("amiga"), Lb.X - 520, YM - 330, 130);
	Spot(TEXT("c64"), Lb.X - 170, YM - 330, 130);
	Spot(TEXT("atari"), Lb.X + 180, YM - 330, 130);
	Spot(TEXT("dos_pc"), Lb.X + 530, YM - 330, 130);
	// the printer (it takes 11 minutes) and the ASTRO CHICKEN arcade machine with its high score
	AddBox(FVector(X1 - 200, Lb.Y - 250, 70), FVector(120, 90, 76), Beige);
	AddBox(FVector(X1 - 200, Lb.Y - 250, 112), FVector(90, 70, 6), FLinearColor(0.95f, 0.95f, 0.95f), FRotator::ZeroRotator, false);
	Spot(TEXT("printer"), X1 - 200, Lb.Y - 250, 120);
	const FVector Arc(X1 - 120, Lb.Y + 350, 32);
	AddBox(Arc + FVector(0, 0, 100), FVector(90, 110, 200), FLinearColor(0.25f, 0.1f, 0.35f));
	AddSign(Arc + FVector(-48, 0, 140), FRotator(0, 180, 0), FVector2D(90, 80), TEXT("ASTRO CHICKEN\nHI-SCORE\n1. ROGER 999990\n2. PILOT     40"), FLinearColor(1.f, 0.9f, 0.2f), FLinearColor(0.02f, 0.02f, 0.08f));
	Spot(TEXT("astro_chicken"), Arc.X - 60, Arc.Y, 140);
	AddPointLight(FVector(Lb.X, Lb.Y, 450), FLinearColor(0.8f, 0.85f, 1.f), 350.f, 2200.f, 0);
	Spot(TEXT("lab_c"), Lb.X, Lb.Y);
	AddZoneBox(TEXT("indoor"), FVector(T.X, (Y0 + YM) / 2, 300), FVector((X1 - X0) / 2, (YM - Y0) / 2, 400));
	AddZoneBox(TEXT("stone"), FVector(T.X, (Y0 + Y1) / 2, 300), FVector((X1 - X0) / 2, (Y1 - Y0) / 2, 400));

	// ---- Observatory (north, under the open sky): the great telescope and its wheel
	const FVector O(T.X, (YM + Y1) / 2 + 100, 32);
	AddCylinder(O + FVector(0, 0, 60), 400, 120, TempleWhite * 0.9f);                                       // round base
	AddCylinder(O + FVector(0, 0, 240), 80, 260, Brass);                                                      // mount
	AddShape(EStronkieShape::Cylinder, O + FVector(0, 120, 470), FVector(110, 110, 600), FRotator(-48, 90, 0), Brass);   // the tube, pointing up north
	AddShape(EStronkieShape::Cylinder, O + FVector(0, 330, 700), FVector(130, 130, 40), FRotator(-48, 90, 0), Brass * 0.8f, false);
	BeginGroup(TEXT("lens_in_scope"));
	BeginGlow(1.5f, 0.3f);
	AddShape(EStronkieShape::Cylinder, O + FVector(0, 345, 717), FVector(100, 100, 6), FRotator(-48, 90, 0), FLinearColor(0.6f, 0.85f, 1.f), false);
	EndGlow();
	EndGroup();
	AddShape(EStronkieShape::Cylinder, O + FVector(260, -40, 160), FVector(140, 140, 16), FRotator(0, 0, 90), Brass * 0.9f);   // the wheel
	for (int32 k = 0; k < 6; ++k) AddBox(O + FVector(270, -40, 160) + FRotator(k * 30.f, 0, 0).RotateVector(FVector(0, 0, 0)), FVector(8, 140, 8), Brass, FRotator(0, 0, k * 30.f), false);
	AddSign(FVector(X0 + 50, O.Y, 300), FRotator(0, 0, 0), FVector2D(220, 160), TEXT("STAR CHART\nof the Old Ones\n\n* . * . *"), FLinearColor(0.9f, 0.9f, 1.f), FLinearColor(0.05f, 0.08f, 0.2f));
	AddPointLight(O + FVector(0, 0, 500), FLinearColor(0.7f, 0.8f, 1.f), 200.f, 1800.f, 2);
	Spot(TEXT("telescope"), O.X, O.Y + 120, 300);
	Spot(TEXT("telescope_stand"), O.X - 50, O.Y - 400, 32, 90);
	Spot(TEXT("scope_wheel"), O.X + 260, O.Y - 40, 160);
	Spot(TEXT("obs_c"), O.X, O.Y);
	Spot(TEXT("lyra_obs"), O.X - 380, O.Y - 380, 32, 45);
	Spot(TEXT("star_chart"), X0 + 90, O.Y, 300);

	// outside
	Spot(TEXT("temple_c"), T.X, Y0 - 900);
	Spot(TEXT("temple_gate"), T.X, Y0 - 120, 300);
	Spot(TEXT("gate_stand"), T.X, Y0 - 450, 0, 90);
	Spot(TEXT("lyra_gate"), T.X - 280, Y0 - 520, 0, 70);
	Spot(TEXT("temple_in"), T.X, Y0 + 300, 32, 90);
}
