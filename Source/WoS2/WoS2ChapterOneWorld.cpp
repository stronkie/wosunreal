// World of Stronkie 2 - Chapter One world. See WoS2ChapterOneWorld.h
#include "WoS2ChapterOneWorld.h"

namespace
{
	const FLinearColor Grass(0.16f, 0.32f, 0.1f), Lavender(0.42f, 0.28f, 0.72f), Lavender2(0.52f, 0.36f, 0.82f);
	const FLinearColor Cobble(0.5f, 0.48f, 0.47f), Stone(0.55f, 0.54f, 0.55f), Wood(0.36f, 0.22f, 0.11f), DarkWood(0.22f, 0.13f, 0.06f);
	const FLinearColor Thatch(0.62f, 0.45f, 0.24f), Water(0.18f, 0.45f, 0.85f), Path(0.45f, 0.36f, 0.26f), Rocky(0.4f, 0.39f, 0.38f);
	const FLinearColor Warm(1.f, 0.78f, 0.42f), White(0.95f, 0.95f, 0.95f);
}

void AWoS2ChapterOneWorld::Build_Implementation()
{
	FMath::RandInit(Seed);
	Ground();
	Meadow();
	Square();
	Garden();
	GorgeAndCave();
	Library();
	Workshop();
	PlayerStart = FVector(-9500, 0, 120);
	PlayerStartYaw = 0.f;
}

// ----------------------------------------------------------------- helpers

void AWoS2ChapterOneWorld::Rock(const FVector& At, const FVector& Size, float Shade)
{
	AddSphere(At, Size, Rocky * Shade);
}

void AWoS2ChapterOneWorld::PurpleTree(const FVector& At, float S)
{
	AddCylinder(At + FVector(0, 0, 160 * S), 45 * S, 320 * S, DarkWood);
	AddCylinder(At + FVector(40 * S, 0, 330 * S), 26 * S, 140 * S, DarkWood, false);
	const FLinearColor Leaf(0.45f, 0.25f, 0.62f), Leaf2(0.55f, 0.32f, 0.72f);
	BeginSway(2.2f);   // the crown moves in the wind
	AddSphere(At + FVector(0, 0, 400 * S), FVector(320, 300, 200) * S, Leaf, false);
	AddSphere(At + FVector(110 * S, 60 * S, 450 * S), FVector(220, 200, 150) * S, Leaf2, false);
	AddSphere(At + FVector(-90 * S, -70 * S, 440 * S), FVector(200, 220, 140) * S, Leaf2, false);
	EndSway();
}

void AWoS2ChapterOneWorld::LavenderField(const FVector2D& Min, const FVector2D& Max, float Step, const FVector2D& PathHalf)
{
	FRandomStream R(Seed + (int32)Min.X);
	BeginSway(6.f);
	for (float X = Min.X; X <= Max.X; X += Step)
		for (float Y = Min.Y; Y <= Max.Y; Y += Step * 1.25f)
		{
			if (FMath::Abs(Y) < PathHalf.Y && FMath::Abs(X) < PathHalf.X + 20000.f && PathHalf.Y > 0.f) continue;   // keep the path free
			const FVector P(X + R.FRandRange(-40, 40), Y + R.FRandRange(-30, 30), 0);
			const float S = R.FRandRange(0.8f, 1.2f);
			AddSphere(P + FVector(0, 0, 28 * S), FVector(90, 70, 60) * S, R.FRand() < 0.5f ? Lavender : Lavender2, false);
		}
	EndSway();
}

void AWoS2ChapterOneWorld::RoundHut(const FVector& At, float Radius, float Height, float DoorYaw, const FLinearColor& W, const FLinearColor& T)
{
	// round wooden hut with a thatched roof (like the PC art)
	AddCylinder(At + FVector(0, 0, Height / 2), Radius * 2, Height, W);
	for (int32 i = 0; i < 12; ++i)   // vertical planks
	{
		const FVector P = FRotator(0, i * 30.f, 0).RotateVector(FVector(Radius + 2, 0, Height / 2));
		AddBox(At + P, FVector(8, 18, Height), DarkWood, FRotator(0, i * 30.f, 0), false);
	}
	AddCone(At + FVector(0, 0, Height + Radius * 0.55f), Radius * 2.6f, Radius * 1.3f, T);
	AddCone(At + FVector(0, 0, Height + Radius * 1.18f), Radius * 0.6f, Radius * 0.3f, T * 0.85f, false);
	AddCylinder(At + FVector(0, 0, Height + 8), Radius * 2.55f, 16, T * 0.8f, false);   // roof edge
	// dark arched doorway
	const FRotator D(0, DoorYaw, 0);
	AddBox(At + D.RotateVector(FVector(Radius + 4, 0, 105)), FVector(10, 110, 210), FLinearColor(0.05f, 0.04f, 0.04f), D, false);
	AddSphere(At + D.RotateVector(FVector(Radius + 4, 0, 210)), FVector(10, 110, 60), FLinearColor(0.05f, 0.04f, 0.04f), false);
}

void AWoS2ChapterOneWorld::Lantern(const FVector& At)
{
	AddCylinder(At + FVector(0, 0, 160), 14, 320, DarkWood);
	AddSphere(At + FVector(0, 0, 330), FVector(38, 38, 46), Warm, false);
	BeginGroup(TEXT("lantern_lights"));
	BeginGlow(2.5f, 0.12f);
	AddSphere(At + FVector(0, 0, 330), FVector(40, 40, 48), FLinearColor(1.f, 0.72f, 0.35f), false);
	EndGlow();
	AddPointLight(At + FVector(0, 0, 330), FLinearColor(1.f, 0.7f, 0.35f), 220.f, 1400.f, 1);   // flickers
	EndGroup();
}

void AWoS2ChapterOneWorld::Bunting(const FVector& A, const FVector& B, int32 Flags)
{
	const FLinearColor Cols[6] = { FLinearColor(0.9f, 0.15f, 0.15f), FLinearColor(1.f, 0.75f, 0.1f), FLinearColor(0.15f, 0.65f, 0.25f),
		FLinearColor(0.15f, 0.45f, 0.95f), FLinearColor(0.85f, 0.3f, 0.75f), FLinearColor(0.2f, 0.85f, 0.85f) };
	const FVector D = B - A;
	AddBox((A + B) / 2 - FVector(0, 0, 25), FVector(D.Size(), 2, 2), DarkWood, D.Rotation(), false);
	BeginSway(9.f);
	for (int32 i = 1; i < Flags; ++i)
	{
		const float T = (float)i / Flags;
		const float Sag = 60.f * 4.f * T * (1.f - T);
		const FVector P = A + D * T - FVector(0, 0, 25 + Sag + 28);
		AddCone(P, 42, 56, Cols[i % 6], false);   // little flag (a flat triangle)
	}
	EndSway();
}

void AWoS2ChapterOneWorld::Room(const FVector& C, float SX, float SY, float H, const FLinearColor& Wall, const FLinearColor& Floor)
{
	AddBox(C + FVector(0, 0, -10), FVector(SX, SY, 20), Floor);
	AddBox(C + FVector(0, 0, H + 10), FVector(SX, SY, 20), Wall * 0.7f);
	AddBox(C + FVector(0, SY / 2 + 10, H / 2), FVector(SX + 40, 20, H), Wall);
	AddBox(C + FVector(0, -SY / 2 - 10, H / 2), FVector(SX + 40, 20, H), Wall);
	AddBox(C + FVector(SX / 2 + 10, 0, H / 2), FVector(20, SY, H), Wall);
	AddBox(C + FVector(-SX / 2 - 10, 0, H / 2), FVector(20, SY, H), Wall);
	AddPointLight(C + FVector(0, 0, H - 60), FLinearColor(1.f, 0.82f, 0.6f), 400.f, FMath::Max(SX, SY) * 1.4f, 1);   // a candle-warm room light
	AddZoneBox(TEXT("indoor"), C + FVector(0, 0, H / 2), FVector(SX / 2 + 100, SY / 2 + 100, H));
	AddZoneBox(TEXT("wood"), C + FVector(0, 0, H / 2), FVector(SX / 2 + 100, SY / 2 + 100, H));
}

// ----------------------------------------------------------------- the land

void AWoS2ChapterOneWorld::Ground()
{
	// main land: meadow (west) - village - garden (north) - gorge (east)
	AddBox(FVector(-3500, 2500, -50), FVector(24000, 26000, 100), Grass);
	AddBox(FVector(-9000, 0, -45), FVector(8400, 8400, 100), FLinearColor(0.22f, 0.2f, 0.12f));   // meadow soil
	// paths
	AddBox(FVector(-4000, 0, -2), FVector(9000, 380, 8), Path);
	AddBox(FVector(0, 4400, -2), FVector(380, 5200, 8), Path);
	AddBox(FVector(5300, 0, -2), FVector(7000, 380, 8), Path);
	// far side of the gorge
	AddBox(FVector(15500, 0, -50), FVector(7000, 7000, 100), FLinearColor(0.3f, 0.3f, 0.26f));
	// mountains all around, snowy tops, and two moons in the sky
	for (int32 i = 0; i < 14; ++i)
	{
		const FVector P = FRotator(0, i * 25.7f, 0).RotateVector(FVector(30000, 0, 0)) + FVector(0, 2500, 0);
		AddCone(P + FVector(0, 0, 3500), 15000, 8000, FLinearColor(0.32f, 0.3f, 0.42f), false);
		AddCone(P + FVector(0, 0, 6700), 5200, 2400, FLinearColor(0.93f, 0.94f, 1.f), false);
	}
	AddSphere(FVector(-20000, 60000, 26000), FVector(7000, 7000, 7000), FLinearColor(0.9f, 0.9f, 0.88f), false);
	AddSphere(FVector(-3000, 65000, 21000), FVector(4200, 4200, 4200), FLinearColor(0.86f, 0.87f, 0.9f), false);
	// the edge of the world: invisible walls
	const float XMin = -15500, XMax = 19000, YMin = -10500, YMax = 15500;
	AddInvisibleWall(FVector((XMin + XMax) / 2, YMin, 500), FVector(XMax - XMin, 50, 2000), FRotator::ZeroRotator);
	AddInvisibleWall(FVector((XMin + XMax) / 2, YMax, 500), FVector(XMax - XMin, 50, 2000), FRotator::ZeroRotator);
	AddInvisibleWall(FVector(XMin, (YMin + YMax) / 2, 500), FVector(50, YMax - YMin, 2000), FRotator::ZeroRotator);
	AddInvisibleWall(FVector(XMax, (YMin + YMax) / 2, 500), FVector(50, YMax - YMin, 2000), FRotator::ZeroRotator);
}

void AWoS2ChapterOneWorld::Meadow()
{
	LavenderField(FVector2D(-12800, -3800), FVector2D(-5600, 3800), 170.f, FVector2D(0, 300));
	// the STARRAVEN (silver rocket, red stripe, round window, three fins)
	const FVector S(-10400, -900, 0);
	const FLinearColor Silver(0.72f, 0.74f, 0.78f), Red(0.75f, 0.06f, 0.05f);
	AddCylinder(S + FVector(0, 0, 900), 520, 1400, Silver);
	AddCone(S + FVector(0, 0, 1900), 520, 600, Silver);
	AddCylinder(S + FVector(0, 0, 1080), 530, 70, Red, false);
	AddSphere(S + FVector(245, 0, 1450), FVector(60, 150, 150), FLinearColor(0.15f, 0.35f, 0.8f), false);
	for (int32 i = 0; i < 3; ++i)
	{
		const FRotator R(0, i * 120.f + 20.f, 0);
		AddBox(S + R.RotateVector(FVector(330, 0, 330)), FVector(320, 24, 520), Silver * 0.9f, R + FRotator(-15, 0, 0));
	}
	AddCylinder(S + FVector(0, 0, 120), 380, 240, FLinearColor(0.2f, 0.2f, 0.22f));   // engine
	Spot(TEXT("starraven"), S.X + 450, S.Y + 150, 100);
	Spot(TEXT("ship_plate"), S.X + 270, S.Y - 120, 300);
	// red mushroom with white spots
	const FVector M(-8400, 1500, 0);
	AddCylinder(M + FVector(0, 0, 90), 70, 180, FLinearColor(0.93f, 0.9f, 0.82f));
	AddSphere(M + FVector(0, 0, 200), FVector(300, 300, 150), FLinearColor(0.82f, 0.08f, 0.05f));
	for (int32 i = 0; i < 7; ++i)
		AddSphere(M + FRotator(0, i * 51.f, 0).RotateVector(FVector(95, 0, 240)), FVector(40, 40, 20), White, false);
	Spot(TEXT("mushroom"), M.X, M.Y, 150);
	PurpleTree(FVector(-11800, 2100, 0), 1.2f);
	PurpleTree(FVector(-7400, -2300, 0), 1.0f);
	PurpleTree(FVector(-12600, -2600, 0), 0.9f);
	Spot(TEXT("purple_tree"), -11800, 2100, 200);
	// a Kickstart disk lost in the lavender (tribute)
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
}

void AWoS2ChapterOneWorld::Square()
{
	AddCylinder(FVector(0, 0, -5), 3800, 16, Cobble);
	LavenderField(FVector2D(-5200, -5200), FVector2D(-2400, -2200), 200.f, FVector2D(0, 0));
	LavenderField(FVector2D(2400, -5200), FVector2D(5200, -2200), 200.f, FVector2D(0, 0));
	// fountain
	AddCylinder(FVector(0, 0, 35), 520, 70, Stone);
	AddWater(FVector(0, 0, 67), 460, Water, 10);
	AddCylinder(FVector(0, 0, 140), 60, 220, Stone);
	AddCylinder(FVector(0, 0, 245), 200, 26, Stone);
	AddWater(FVector(0, 0, 259), 170, Water, 4);
	AddSphere(FVector(0, 0, 290), FVector(18, 18, 60), FLinearColor(0.6f, 0.8f, 1.f), false);
	AddFountainJet(FVector(0, 0, 320), 230, 72, FLinearColor(0.7f, 0.85f, 1.f));
	// round thatched huts: Elder Zooma (north-west), Bix's workshop (north-east), others
	RoundHut(FVector(-1500, 2700, 0), 420, 380, -80.f, Wood, Thatch);
	RoundHut(FVector(1500, 2700, 0), 380, 340, -100.f, Wood, Thatch);
	RoundHut(FVector(-2900, -900, 0), 360, 320, 15.f, Wood, Thatch);
	RoundHut(FVector(3000, -500, 0), 360, 320, 175.f, Wood, Thatch);
	RoundHut(FVector(-700, -3100, 0), 340, 300, 80.f, Wood, Thatch);
	Spot(TEXT("elder_door"), -1580, 2190, 120);
	Spot(TEXT("workshop_door"), 1430, 2240, 120);
	Spot(TEXT("square_from_library"), -1550, 1900, 0, -90);
	Spot(TEXT("square_from_workshop"), 1450, 1950, 0, -90);
	// the Old Well with its little roof
	const FVector W(-1300, 900, 0);
	AddCylinder(W + FVector(0, 0, 50), 220, 100, Stone);
	AddWater(W + FVector(0, 0, 96), 170, FLinearColor(0.05f, 0.1f, 0.2f), 12);
	for (int32 s = -1; s <= 1; s += 2) AddBox(W + FVector(0, s * 100, 150), FVector(14, 14, 300), DarkWood);
	AddBox(W + FVector(0, 0, 255), FVector(14, 220, 14), DarkWood, FRotator::ZeroRotator, false);
	AddBox(W + FVector(-50, 0, 320), FVector(120, 260, 10), Thatch, FRotator(30, 0, 0), false);
	AddBox(W + FVector(50, 0, 320), FVector(120, 260, 10), Thatch, FRotator(-30, 0, 0), false);
	Spot(TEXT("well"), W.X, W.Y, 120);
	// Gobbo's stall (pink + teal awning, NO REFUNDS)
	const FVector G(1300, -1000, 0);
	AddBox(G + FVector(0, 0, 55), FVector(320, 110, 110), Wood);
	for (int32 x = -1; x <= 1; x += 2) for (int32 y = -1; y <= 1; y += 2) AddBox(G + FVector(x * 150, y * 60, 140), FVector(12, 12, 280), DarkWood, FRotator::ZeroRotator, false);
	for (int32 i = 0; i < 8; ++i)
		AddBox(G + FVector(-140 + i * 40, 20, 285), FVector(40, 200, 8), (i % 2) ? FLinearColor(0.95f, 0.45f, 0.65f) : FLinearColor(0.25f, 0.8f, 0.78f), FRotator(0, 0, -14), false);
	AddSign(G + FVector(0, 58, 175), FRotator(0, 90, 0), FVector2D(240, 50), TEXT("NO REFUNDS"), FLinearColor(0.95f, 0.1f, 0.1f), FLinearColor(0.95f, 0.9f, 0.75f));
	AddSphere(G + FVector(-90, 0, 125), FVector(50, 40, 30), FLinearColor(0.85f, 0.65f, 0.95f), false);   // goods
	AddCylinder(G + FVector(60, 0, 130), 22, 40, FLinearColor(0.2f, 0.45f, 0.15f), false);                 // a bottle of grog
	Spot(TEXT("gobbo_stall"), G.X - 120, G.Y + 90, 150);
	Spot(TEXT("gobbo_spot"), G.X + 40, G.Y - 150, 0, 90);
	Spot(TEXT("monolith_coupon"), G.X + 120, G.Y + 30, 120);
	// posters: Grand Theft Glider VI + the notice board with other Stronkie Soft games
	const FVector P(-1900, -600, 0);
	AddBox(P + FVector(0, 0, 130), FVector(20, 260, 260), DarkWood);
	for (int32 s = -1; s <= 1; s += 2) AddBox(P + FVector(0, s * 125, 100), FVector(16, 16, 200), DarkWood, FRotator::ZeroRotator, false);
	AddSign(P + FVector(14, 0, 160), FRotator(0, 0, 0), FVector2D(230, 190), TEXT("GRAND THEFT GLIDER VI\n\nCOMING SOON\n\"Steal the sky.\""), FLinearColor(1.f, 0.85f, 0.2f), FLinearColor(0.15f, 0.05f, 0.25f));
	Spot(TEXT("gtg_poster"), P.X + 120, P.Y, 150);
	const FVector N(-2000, 500, 0);
	AddBox(N + FVector(0, 0, 130), FVector(20, 240, 200), DarkWood);
	AddSign(N + FVector(14, 0, 140), FRotator(0, 0, 0), FVector2D(220, 160), TEXT("NOTICES\nLOST: 20 Lemmings\nGHOST ZAPPERS\nDarts tonight\nStation Tycoon hiring"), FLinearColor(0.1f, 0.07f, 0.05f), FLinearColor(0.95f, 0.9f, 0.78f));
	Spot(TEXT("notice_board"), N.X + 120, N.Y, 150);
	// festival: lanterns and bunting around the square
	for (int32 i = 0; i < 8; ++i)
	{
		const FVector A = FRotator(0, i * 45.f + 22.5f, 0).RotateVector(FVector(1700, 0, 0));
		const FVector B = FRotator(0, (i + 1) * 45.f + 22.5f, 0).RotateVector(FVector(1700, 0, 0));
		Lantern(A);
		Bunting(A + FVector(0, 0, 330), B + FVector(0, 0, 330), 9);
	}
	// flowers along the huts (they sway)
	BeginSway(7.f);
	for (int32 i = 0; i < 40; ++i)
	{
		const FVector F = FRotator(0, i * 9.f, 0).RotateVector(FVector(2050, 0, 18));
		const FLinearColor C = (i % 3 == 0) ? FLinearColor(0.95f, 0.4f, 0.6f) : (i % 3 == 1 ? FLinearColor(1.f, 0.85f, 0.25f) : FLinearColor(0.95f, 0.95f, 1.f));
		AddSphere(F, FVector(30, 30, 24), C, false);
	}
	EndSway();
	// Alive zones: leaves fall, fireflies at night, water sounds, cobble steps
	AddZone(TEXT("leaves"), FVector(0, 0, 0), 4600);
	AddZone(TEXT("fireflies"), FVector(0, 0, 0), 4000);
	AddZone(TEXT("butterflies"), FVector(0, 0, 0), 2600);
	AddZone(TEXT("water"), FVector(0, 0, 0), 1500);
	AddZone(TEXT("water"), FVector(-1300, 900, 0), 700);
	AddZone(TEXT("stone"), FVector(0, 0, 0), 1950);
	// the White Rabbit's pocket watch on the cobbles
	BeginGroup(TEXT("pocket_watch"));
	AddCylinder(FVector(-700, -1450, 4), 30, 6, FLinearColor(0.95f, 0.75f, 0.2f), false);
	EndGroup();
	Spot(TEXT("pocket_watch"), -700, -1450, 40);
	Spot(TEXT("square_c"), 0, 0);
	Spot(TEXT("pip_square"), 450, -400, 0, -120);
	Spot(TEXT("rabbit_square"), -300, -1500, 0, 160);
	Spot(TEXT("dance"), 0, -1100);
	Spot(TEXT("square_dance_start"), 300, -1500, 0, 120);
	Spot(TEXT("lyra_square"), -150, -1250, 0, 0);
}

void AWoS2ChapterOneWorld::Garden()
{
	const FVector C(0, 8200, 0);
	AddCylinder(C + FVector(0, 0, -4), 4200, 10, FLinearColor(0.18f, 0.38f, 0.12f));
	// low stone wall with the gate in the south
	for (int32 i = 0; i < 36; ++i)
	{
		const float A = i * 10.f;
		if (A > 255.f && A < 285.f) continue;   // the gate
		const FRotator R(0, A, 0);
		AddBox(C + R.RotateVector(FVector(2000, 0, 60)), FVector(70, 360, 120), Stone * 0.85f, R);
	}
	for (int32 s = -1; s <= 1; s += 2) AddBox(C + FVector(s * 220, -2000, 110), FVector(60, 60, 220), Stone * 0.75f);
	AddBox(C + FVector(0, -2000, 210), FVector(500, 40, 30), DarkWood, FRotator::ZeroRotator, false);
	Spot(TEXT("garden_gate"), 0, C.Y - 2000, 120);
	// flower beds
	const FLinearColor Fl[4] = { FLinearColor(0.95f, 0.35f, 0.55f), FLinearColor(1.f, 0.9f, 0.3f), FLinearColor(0.6f, 0.4f, 0.95f), FLinearColor(1.f, 1.f, 1.f) };
	for (int32 b = 0; b < 4; ++b)
	{
		const FVector BC = C + FRotator(0, 45.f + b * 90.f, 0).RotateVector(FVector(1100, 0, 0));
		AddCylinder(BC + FVector(0, 0, 8), 520, 16, FLinearColor(0.25f, 0.16f, 0.09f));
		BeginSway(8.f);
		for (int32 i = 0; i < 22; ++i)
			AddSphere(BC + FRotator(0, i * 37.f, 0).RotateVector(FVector(40 + (i % 5) * 45, 0, 30)), FVector(34, 34, 28), Fl[(i + b) % 4], false);
		EndSway();
	}
	// the Great Moonflower: closed blue bud ... or blooming and glowing like a little moon
	const FVector M = C + FVector(0, 250, 0);
	AddCylinder(M + FVector(0, 0, 8), 360, 16, Stone);
	AddCylinder(M + FVector(0, 0, 160), 24, 320, FLinearColor(0.2f, 0.5f, 0.15f));
	for (int32 s = -1; s <= 1; s += 2) AddSphere(M + FVector(0, s * 110, 90), FVector(40, 200, 16), FLinearColor(0.25f, 0.55f, 0.18f), false);
	BeginGroup(TEXT("moonflower_closed"));
	AddSphere(M + FVector(0, 0, 360), FVector(90, 90, 160), FLinearColor(0.2f, 0.35f, 0.85f));
	AddCone(M + FVector(0, 0, 450), 70, 80, FLinearColor(0.25f, 0.4f, 0.9f), false);
	EndGroup();
	BeginGroup(TEXT("moonflower_open"));
	for (int32 i = 0; i < 8; ++i)
		AddSphere(M + FVector(0, 0, 360) + FRotator(0, i * 45.f, 0).RotateVector(FVector(95, 0, 0)), FVector(150, 60, 30), FLinearColor(0.8f, 0.9f, 1.f), false);
	BeginGlow(3.f, 0.25f);
	AddSphere(M + FVector(0, 0, 370), FVector(80, 80, 60), FLinearColor(1.f, 0.97f, 0.75f), false);
	EndGlow();
	AddPointLight(M + FVector(0, 0, 400), FLinearColor(0.75f, 0.85f, 1.f), 900.f, 2200.f, 2);   // pulses like a little moon
	EndGroup();
	// moonlight on the Moonflower at night
	BeginGroup(TEXT("lantern_lights"));
	AddPointLight(M + FVector(-300, -300, 1400), FLinearColor(0.6f, 0.7f, 1.f), 600.f, 2600.f);
	EndGroup();
	AddZone(TEXT("leaves"), C, 3200);
	AddZone(TEXT("butterflies"), C, 2600);
	AddZone(TEXT("fireflies"), C, 2800);
	Spot(TEXT("moonflower"), M.X, M.Y, 300);
	Spot(TEXT("moonflower_stand"), M.X, M.Y - 380, 0, 90);
	// the travelling gnome, a standing stone, the Sierra sign, a clover
	AddBox(C + FVector(1300, 600, 160), FVector(110, 70, 320), Stone * 0.7f, FRotator(0, 20, 4));
	Spot(TEXT("standing_stone"), 1300, C.Y + 600, 160);
	AddBox(C + FVector(-1500, 1100, 110), FVector(14, 14, 220), DarkWood);
	AddSign(C + FVector(-1500, 1090, 230), FRotator(0, -90, 0), FVector2D(200, 110), TEXT("THIS IS A SIERRA DEAD END"), FLinearColor(0.95f, 0.15f, 0.1f), FLinearColor(0.98f, 0.95f, 0.85f));
	Spot(TEXT("sierra_sign"), -1500, C.Y + 1000, 180);
	BeginGroup(TEXT("clover"));
	for (int32 i = 0; i < 4; ++i) AddSphere(C + FVector(800, -900, 8) + FRotator(0, i * 90.f, 0).RotateVector(FVector(10, 0, 0)), FVector(14, 14, 4), FLinearColor(0.2f, 0.7f, 0.2f), false);
	EndGroup();
	Spot(TEXT("clover"), 800, C.Y - 900, 30);
	PurpleTree(C + FVector(-2600, 1500, 0), 1.1f);
	PurpleTree(C + FVector(2700, 1300, 0), 1.2f);
	Spot(TEXT("garden_c"), 0, C.Y);
	Spot(TEXT("lyra_garden"), 380, C.Y - 60, 0, -120);
	Spot(TEXT("gnome_spot"), -1000, C.Y - 500, 0, 0);
}

void AWoS2ChapterOneWorld::GorgeAndCave()
{
	// the gorge: steep rock edges, a long drop, a zip line across
	for (int32 i = 0; i < 16; ++i)
	{
		const float Y = -4000 + i * 520.f;
		Rock(FVector(9600, Y, -300), FVector(500, 560, 900), 0.9f);
		Rock(FVector(11900, Y, -300), FVector(500, 560, 900), 0.8f);
	}
	AddBox(FVector(10750, 0, -2600), FVector(2600, 9000, 100), FLinearColor(0.12f, 0.11f, 0.1f), FRotator::ZeroRotator, false);
	AddInvisibleWall(FVector(9500, 0, 500), FVector(60, 9000, 2000), FRotator::ZeroRotator);
	AddInvisibleWall(FVector(12000, 0, 500), FVector(60, 9000, 2000), FRotator::ZeroRotator);
	// zip line posts + cable
	AddCylinder(FVector(9300, 0, 230), 40, 460, DarkWood);
	AddCylinder(FVector(12200, 0, 200), 40, 400, DarkWood);
	const FVector A(9300, 0, 440), B(12200, 0, 380);
	// the cable: a thin cylinder laid along the line from post to post
	AddShape(EStronkieShape::Cylinder, (A + B) / 2, FVector(6, 6, (B - A).Size()), FRotationMatrix::MakeFromZ((B - A).GetSafeNormal()).Rotator(), FLinearColor(0.15f, 0.15f, 0.15f), false);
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

	// the Crystal Cave: a dark rock dome with glowing crystals
	const FVector C(15600, 0, 0);
	for (int32 i = 0; i < 24; ++i)
	{
		const float Ang = i * 15.f;
		if (Ang > 160.f && Ang < 200.f) continue;   // the entrance (west)
		Rock(C + FRotator(0, Ang, 0).RotateVector(FVector(1500, 0, 300)), FVector(700, 700, 1100), 0.55f);
	}
	AddSphere(C + FVector(0, 0, 900), FVector(3200, 3200, 900), Rocky * 0.4f);   // roof
	AddCylinder(C + FVector(0, 0, -2), 3000, 10, FLinearColor(0.1f, 0.09f, 0.11f));
	const FLinearColor CrystalCol[4] = { FLinearColor(0.95f, 0.35f, 0.85f), FLinearColor(0.3f, 0.95f, 0.5f), FLinearColor(0.3f, 0.8f, 1.f), FLinearColor(0.75f, 0.5f, 1.f) };
	for (int32 i = 0; i < 9; ++i)
	{
		const FVector P = C + FRotator(0, 40.f * i + 15.f, 0).RotateVector(FVector(1050, 0, 60));
		BeginGlow(1.6f, 0.35f);
		AddCone(P, 70, 160, CrystalCol[i % 4], false);
		AddCone(P + FVector(40, 30, -20), 45, 100, CrystalCol[(i + 1) % 4], false);
		EndGlow();
		AddPointLight(P + FVector(0, 0, 80), CrystalCol[i % 4], 160.f, 900.f, 2);
	}
	BeginGroup(TEXT("crystal_loose"));
	BeginGlow(2.2f, 0.4f);
	AddCone(C + FVector(-200, 500, 50), 60, 110, FLinearColor(0.4f, 0.75f, 1.f), false);
	EndGlow();
	AddPointLight(C + FVector(-200, 500, 120), FLinearColor(0.4f, 0.75f, 1.f), 250.f, 700.f, 2);
	EndGroup();
	AddZone(TEXT("cave"), C, 3300);
	Spot(TEXT("crystal_loose"), C.X - 200, 500, 80);
	BeginGroup(TEXT("crystal_little"));
	BeginGlow(2.f, 0.4f);
	AddCone(C + FVector(700, -1050, 150), 30, 60, FLinearColor(0.45f, 0.65f, 1.f), false);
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
	AddBox(C + FVector(-200, 0, 45), FVector(260, 90, 90), DarkWood);
	AddBox(C + FVector(-200, 0, 95), FVector(240, 80, 14), FLinearColor(0.7f, 0.08f, 0.08f), FRotator::ZeroRotator, false);
	AddBox(C + FVector(450, 50, 60), FVector(70, 70, 120), DarkWood);
	AddBox(C + FVector(450, 50, 126), FVector(80, 70, 10), FLinearColor(0.55f, 0.35f, 0.15f), FRotator(0, 0, -15), false);
	Spot(TEXT("garden_lore"), C.X + 450, C.Y + 50, 130);
	BeginGroup(TEXT("brass_lamp"));
	AddCylinder(C + FVector(-600, -300, 60), 40, 30, FLinearColor(0.8f, 0.6f, 0.2f), false);
	AddSphere(C + FVector(-600, -300, 90), FVector(30, 30, 40), FLinearColor(0.85f, 0.65f, 0.25f), false);
	EndGroup();
	AddBox(C + FVector(-600, -300, 20), FVector(120, 120, 40), DarkWood);
	Spot(TEXT("brass_lamp"), C.X - 600, C.Y - 300, 80);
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
	Room(C, 1600, 1100, 480, FLinearColor(0.33f, 0.2f, 0.11f), FLinearColor(0.3f, 0.18f, 0.09f));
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
	// the junk pile
	for (int32 i = 0; i < 16; ++i)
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
	AddBox(C + FVector(0, -560, 110), FVector(160, 10, 220), DarkWood, FRotator::ZeroRotator, false);
	Spot(TEXT("workshop_exit"), C.X, C.Y - 500, 110);
	Spot(TEXT("workshop_in"), C.X, C.Y - 380, 0, 90);
	Spot(TEXT("workshop_c"), C.X, C.Y);
	Spot(TEXT("bix_spot"), C.X + 200, C.Y + 80, 0, -90);
}
