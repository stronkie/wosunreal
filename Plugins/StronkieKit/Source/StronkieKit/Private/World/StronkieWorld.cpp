// Stronkie Soft Unreal Kit - World building. See StronkieWorld.h
#include "World/StronkieWorld.h"
#include "Core/StronkieSubsystem.h"
#include "Audio/StronkieAudio.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"
#include "Components/PointLightComponent.h"
#include "Components/WidgetComponent.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"
#include "Misc/Paths.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Text/STextBlock.h"
#include "Styling/CoreStyle.h"
#include "Styling/SlateBrush.h"

// ======================================================================= sky

AStronkieSky::AStronkieSky()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	Sun = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Sun"));
	Sun->SetupAttachment(RootComponent);
	Sun->SetMobility(EComponentMobility::Movable);
	Sun->SetIntensity(8.f);
	Sun->SetLightColor(FLinearColor(1.f, 0.95f, 0.86f));
	Sun->SetAtmosphereSunLight(true);
	Sun->SetDynamicShadowDistanceMovableLight(9000.f);
	Sun->SetDynamicShadowCascades(3);
	Sun->SetRelativeRotation(FRotator(-42.f, 35.f, 0.f));

	Atmosphere = CreateDefaultSubobject<USkyAtmosphereComponent>(TEXT("Atmosphere"));
	Atmosphere->SetupAttachment(RootComponent);

	SkyLight = CreateDefaultSubobject<USkyLightComponent>(TEXT("SkyLight"));
	SkyLight->SetupAttachment(RootComponent);
	SkyLight->SetMobility(EComponentMobility::Movable);
	SkyLight->SetIntensity(1.2f);
	SkyLight->bLowerHemisphereIsBlack = false;

	Fog = CreateDefaultSubobject<UExponentialHeightFogComponent>(TEXT("Fog"));
	Fog->SetupAttachment(RootComponent);
	Fog->SetFogDensity(0.006f);
	Fog->SetFogHeightFalloff(0.25f);
	Fog->SetStartDistance(2500.f);
	CaptureFrames = 3;
}

void AStronkieSky::SetSun(float Pitch, float Yaw, float Intensity)
{
	Sun->SetWorldRotation(FRotator(Pitch, Yaw, 0.f));
	Sun->SetIntensity(Intensity);
	CaptureFrames = 2;
}

void AStronkieSky::SetNight(bool bNight)
{
	if (bNight)
	{
		Sun->SetWorldRotation(FRotator(-12.f, 200.f, 0.f));
		Sun->SetIntensity(0.8f);
		Sun->SetLightColor(FLinearColor(0.55f, 0.65f, 1.f));
		SkyLight->SetIntensity(0.35f);
		Fog->SetFogDensity(0.012f);
	}
	else
	{
		Sun->SetWorldRotation(FRotator(-42.f, 35.f, 0.f));
		Sun->SetIntensity(8.f);
		Sun->SetLightColor(FLinearColor(1.f, 0.95f, 0.86f));
		SkyLight->SetIntensity(1.2f);
		Fog->SetFogDensity(0.006f);
	}
	CaptureFrames = 2;
}

void AStronkieSky::BeginPlay()
{
	Super::BeginPlay();
	CaptureFrames = 3;   // capture the sky for the ambient light once everything is there
}

void AStronkieSky::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (CaptureFrames > 0 && --CaptureFrames == 0) SkyLight->RecaptureSky();
}

// ======================================================================= builder

AStronkieWorldBuilder::AStronkieWorldBuilder()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cyl(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sph(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cone(TEXT("/Engine/BasicShapes/Cone.Cone"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Mat(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	Meshes = { Cube.Object, Cyl.Object, Sph.Object, Cone.Object };
	BaseMaterial = Mat.Object;
}

void AStronkieWorldBuilder::BeginPlay()
{
	Super::BeginPlay();
	EnsureBuilt();
}

void AStronkieWorldBuilder::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
#if WITH_EDITOR
	UWorld* W = GetWorld();
	if (W && !W->IsGameWorld() && !IsTemplate())
	{
		ClearBuilt();
		EnsureBuilt();
	}
#endif
}

void AStronkieWorldBuilder::RegisterInGroup(USceneComponent* Comp)
{
	if (CurrentGroup.IsNone() || !Comp) return;
	GroupComps.Add(Comp);
	GroupOfComp.Add(CurrentGroup);
}

void AStronkieWorldBuilder::SetGroupVisible(FName Group, bool bVisible)
{
	for (int32 i = 0; i < GroupComps.Num(); ++i)
	{
		if (GroupOfComp.IsValidIndex(i) && GroupOfComp[i] == Group && GroupComps[i])
		{
			GroupComps[i]->SetVisibility(bVisible, true);
			// solid parts (walls, the closed gate ...) stop being solid when hidden
			UPrimitiveComponent* P = Cast<UPrimitiveComponent>(GroupComps[i]);
			if (P && P->GetCollisionProfileName() == TEXT("BlockAll"))
				P->SetCollisionEnabled(bVisible ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
		}
	}
}

TArray<FName> AStronkieWorldBuilder::GetGroups() const
{
	TArray<FName> Out;
	for (const FName& G : GroupOfComp) Out.AddUnique(G);
	return Out;
}

bool AStronkieWorldBuilder::FindSpot(FName Name, FTransform& Out) const
{
	if (const FTransform* T = Spots.Find(Name)) { Out = *T; return true; }
	return false;
}

UPointLightComponent* AStronkieWorldBuilder::AddPointLight(const FVector& Loc, const FLinearColor& Color, float Intensity, float Radius)
{
	UPointLightComponent* L = NewObject<UPointLightComponent>(this, NAME_None, RF_Transient | RF_TextExportTransient);
	L->SetupAttachment(RootComponent);
	L->SetMobility(EComponentMobility::Movable);
	L->SetWorldLocation(Loc);
	L->SetIntensityUnits(ELightUnits::Candelas);
	L->SetIntensity(Intensity);
	L->SetLightColor(Color);
	L->SetAttenuationRadius(Radius);
	L->SetCastShadows(false);
	L->RegisterComponent();
	L->SetWorldLocation(Loc);
	RegisterInGroup(L);
	Lights.Add(L);
	return L;
}

void AStronkieWorldBuilder::AddPicture(const FVector& Loc, const FRotator& Rot, const FVector2D& Size, const FString& File)
{
	UTexture2D* Tex = FImageUtils::ImportFileAsTexture2D(FPaths::ProjectContentDir() / TEXT("StronkieData/Art") / File);
	if (!Tex) { UE_LOG(LogTemp, Warning, TEXT("Picture not found: %s"), *File); return; }
	KeepAlive.Add(Tex);
	TSharedPtr<FSlateBrush> Brush = MakeShared<FSlateBrush>();
	Brush->SetResourceObject(Tex);
	Brush->ImageSize = FVector2D(Tex->GetSizeX(), Tex->GetSizeY());
	Brushes.Add(Brush);
	UWidgetComponent* W = NewObject<UWidgetComponent>(this, NAME_None, RF_Transient | RF_TextExportTransient);
	W->SetupAttachment(RootComponent);
	W->SetWidgetSpace(EWidgetSpace::World);
	W->SetDrawSize(Size * 2.f);
	W->SetWorldScale3D(FVector(0.5f));
	W->SetTwoSided(false);
	W->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	W->RegisterComponent();
	W->SetWorldLocationAndRotation(Loc, Rot);
	W->SetSlateWidget(SNew(SImage).Image(Brush.Get()));
	RegisterInGroup(W);
	Widgets.Add(W);
}

void AStronkieWorldBuilder::AddSign(const FVector& Loc, const FRotator& Rot, const FVector2D& Size, const FString& Text, const FLinearColor& TextColor, const FLinearColor& Back)
{
	TSharedPtr<FSlateBrush> Brush = MakeShared<FSlateBrush>();
	Brushes.Add(Brush);
	UWidgetComponent* W = NewObject<UWidgetComponent>(this, NAME_None, RF_Transient | RF_TextExportTransient);
	W->SetupAttachment(RootComponent);
	W->SetWidgetSpace(EWidgetSpace::World);
	W->SetDrawSize(Size * 2.f);
	W->SetWorldScale3D(FVector(0.5f));
	W->SetTwoSided(false);
	W->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	W->RegisterComponent();
	W->SetWorldLocationAndRotation(Loc, Rot);
	W->SetSlateWidget(
		SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(Back)
		.HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SNew(STextBlock).Text(FText::FromString(Text)).ColorAndOpacity(TextColor)
			.Font(FCoreStyle::GetDefaultFontStyle("Bold", FMath::Clamp((int32)(Size.Y * 0.9f), 12, 120)))
			.Justification(ETextJustify::Center).AutoWrapText(true)
		]);
	RegisterInGroup(W);
	Widgets.Add(W);
}

void AStronkieWorldBuilder::ClearBuilt()
{
	for (UPointLightComponent* L : Lights) if (L) L->DestroyComponent();
	Lights.Reset();
	for (UWidgetComponent* W : Widgets) if (W) W->DestroyComponent();
	Widgets.Reset();
	GroupComps.Reset(); GroupOfComp.Reset(); KeepAlive.Reset(); Brushes.Reset(); Spots.Reset();
	for (auto& Pair : Batches)
		if (Pair.Value) Pair.Value->DestroyComponent();
	Batches.Reset();
	if (InvisibleWalls) InvisibleWalls->DestroyComponent();
	InvisibleWalls = nullptr;
	Parts = 0;
	bBuilt = false;
	ResetBuild();
}

void AStronkieWorldBuilder::EnsureBuilt()
{
	if (bBuilt) return;
	bBuilt = true;
	Build();
}

UInstancedStaticMeshComponent* AStronkieWorldBuilder::GetBatch(EStronkieShape Shape, const FLinearColor& Color, bool bCollision)
{
	const FColor C = Color.ToFColor(false);
	const FString Key = FString::Printf(TEXT("%d_%02x%02x%02x_%d_%s"), (int32)Shape, C.R, C.G, C.B, bCollision ? 1 : 0, *CurrentGroup.ToString());
	if (TObjectPtr<UInstancedStaticMeshComponent>* Found = Batches.Find(Key)) return *Found;

	UInstancedStaticMeshComponent* ISM = NewObject<UInstancedStaticMeshComponent>(this, NAME_None, RF_Transient | RF_TextExportTransient);
	ISM->SetupAttachment(RootComponent);
	ISM->SetMobility(EComponentMobility::Movable);
	ISM->SetStaticMesh(Meshes[(int32)Shape]);
	UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(BaseMaterial, this);
	M->SetVectorParameterValue(TEXT("Color"), Color);
	ISM->SetMaterial(0, M);
	ISM->SetCollisionEnabled(bCollision ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
	ISM->SetCollisionProfileName(bCollision ? TEXT("BlockAll") : TEXT("NoCollision"));
	ISM->SetGenerateOverlapEvents(false);
	ISM->SetCanEverAffectNavigation(false);
	ISM->RegisterComponent();
	Batches.Add(Key, ISM);
	RegisterInGroup(ISM);
	return ISM;
}

void AStronkieWorldBuilder::AddShape(EStronkieShape Shape, FVector Location, FVector Size, FRotator Rotation, FLinearColor Color, bool bCollision)
{
	UInstancedStaticMeshComponent* ISM = GetBatch(Shape, Color, bCollision);
	ISM->AddInstance(FTransform(Rotation, Location, Size / 100.f), true);
	++Parts;
}

void AStronkieWorldBuilder::AddInvisibleWall(FVector Location, FVector Size, FRotator Rotation)
{
	if (!InvisibleWalls)
	{
		InvisibleWalls = NewObject<UInstancedStaticMeshComponent>(this, NAME_None, RF_Transient | RF_TextExportTransient);
		InvisibleWalls->SetupAttachment(RootComponent);
		InvisibleWalls->SetStaticMesh(Meshes[0]);
		InvisibleWalls->SetCollisionProfileName(TEXT("BlockAll"));
		InvisibleWalls->SetVisibility(false);   // invisible in game and editor, still solid
		InvisibleWalls->SetCastShadow(false);
		InvisibleWalls->RegisterComponent();
		RegisterInGroup(InvisibleWalls);
	}
	InvisibleWalls->AddInstance(FTransform(Rotation, Location, Size / 100.f), true);
}

void AStronkieWorldBuilder::AddLocal(const FTransform& Space, EStronkieShape Shape, const FVector& Loc, const FVector& Size, const FLinearColor& Color, const FRotator& Rot, bool bCollision)
{
	const FTransform Local(Rot, Loc);
	const FTransform WT = Local * Space;
	AddShape(Shape, WT.GetLocation(), Size, WT.Rotator(), Color, bCollision);
}

// ======================================================================= village

namespace
{
	FLinearColor Vary(FRandomStream& R, const FLinearColor& C, float Amount = 0.06f)
	{
		return FLinearColor(
			FMath::Clamp(C.R + R.FRandRange(-Amount, Amount), 0.f, 1.f),
			FMath::Clamp(C.G + R.FRandRange(-Amount, Amount), 0.f, 1.f),
			FMath::Clamp(C.B + R.FRandRange(-Amount, Amount), 0.f, 1.f));
	}
}

void AStronkieVillage::House(const FTransform& T, float W, float D, float H, const FLinearColor& Wall, const FLinearColor& Roof)
{
	// local space: +X = front (door side), Y = width, Z = up, origin on the ground
	const FLinearColor Wood(0.28f, 0.15f, 0.07f), Glass(1.f, 0.86f, 0.45f), Frame(0.92f, 0.9f, 0.84f), Stone(0.42f, 0.4f, 0.38f);
	AddLocal(T, EStronkieShape::Box, FVector(0, 0, 15), FVector(D + 30, W + 30, 30), Stone);                  // base
	AddLocal(T, EStronkieShape::Box, FVector(0, 0, H / 2), FVector(D, W, H), Wall);                          // walls
	// gable roof at 45 degrees: a turned block fills the gables, two slabs make the roof
	const float Half = D / 2.f;
	AddLocal(T, EStronkieShape::Box, FVector(0, 0, H), FVector(D * 0.7071f, W - 2, D * 0.7071f), Wall, FRotator(45, 0, 0));
	const float Slab = (Half + 45.f) * 1.4142f;
	const float Off = (Half + 45.f) / 2.f - 22.f;
	AddLocal(T, EStronkieShape::Box, FVector(Off, 0, H + Half - Off + 14.f), FVector(Slab, W + 70, 26), Roof, FRotator(-45, 0, 0));
	AddLocal(T, EStronkieShape::Box, FVector(-Off, 0, H + Half - Off + 14.f), FVector(Slab, W + 70, 26), Roof, FRotator(45, 0, 0));
	AddLocal(T, EStronkieShape::Box, FVector(-D * 0.2f, W * 0.28f, H + Half * 0.9f), FVector(55, 55, Half * 1.2f), FLinearColor(0.45f, 0.18f, 0.12f)); // chimney
	// door + step
	AddLocal(T, EStronkieShape::Box, FVector(Half + 3, 0, 115), FVector(10, 115, 220), Wood);
	AddLocal(T, EStronkieShape::Box, FVector(Half + 25, 0, 8), FVector(50, 150, 16), Stone);
	// windows front + sides (warm light inside)
	for (int32 s = -1; s <= 1; s += 2)
	{
		AddLocal(T, EStronkieShape::Box, FVector(Half + 2, s * W * 0.3f, H * 0.58f), FVector(8, 100, 100), Frame, FRotator::ZeroRotator, false);
		AddLocal(T, EStronkieShape::Box, FVector(Half + 4, s * W * 0.3f, H * 0.58f), FVector(8, 80, 80), Glass, FRotator::ZeroRotator, false);
		AddLocal(T, EStronkieShape::Box, FVector(0, s * (W / 2 + 2), H * 0.58f), FVector(100, 8, 100), Frame, FRotator::ZeroRotator, false);
		AddLocal(T, EStronkieShape::Box, FVector(0, s * (W / 2 + 4), H * 0.58f), FVector(80, 8, 80), Glass, FRotator::ZeroRotator, false);
		AddLocal(T, EStronkieShape::Box, FVector(Half + 12, s * W * 0.3f, H * 0.58f - 58), FVector(26, 110, 14), Wood, FRotator::ZeroRotator, false); // flower box
		AddLocal(T, EStronkieShape::Sphere, FVector(Half + 14, s * W * 0.3f, H * 0.58f - 42), FVector(30, 100, 26), FLinearColor(0.85f, 0.15f, 0.25f), FRotator::ZeroRotator, false);
	}
}

void AStronkieVillage::Tree(const FVector& At, float S, bool bPine, const FLinearColor& Leaf)
{
	const FLinearColor Bark(0.3f, 0.18f, 0.08f);
	if (bPine)
	{
		AddCylinder(At + FVector(0, 0, 90 * S), 40 * S, 180 * S, Bark);
		AddCone(At + FVector(0, 0, 300 * S), 300 * S, 340 * S, Leaf);
		AddCone(At + FVector(0, 0, 470 * S), 210 * S, 260 * S, Leaf * 1.1f, false);
	}
	else
	{
		AddCylinder(At + FVector(0, 0, 150 * S), 50 * S, 300 * S, Bark);
		AddSphere(At + FVector(0, 0, 360 * S), FVector(330, 330, 280) * S, Leaf);
		AddSphere(At + FVector(30, -20, 500 * S), FVector(220, 220, 190) * S, Leaf * 1.12f, false);
	}
}

void AStronkieVillage::Stall(const FTransform& T, const FLinearColor& Cloth)
{
	const FLinearColor Wood(0.4f, 0.24f, 0.11f);
	for (int32 x = -1; x <= 1; x += 2)
		for (int32 y = -1; y <= 1; y += 2)
			AddLocal(T, EStronkieShape::Box, FVector(x * 80, y * 130, 130), FVector(12, 12, 260), Wood);
	AddLocal(T, EStronkieShape::Box, FVector(0, 0, 90), FVector(170, 270, 14), Wood);                                // counter
	AddLocal(T, EStronkieShape::Box, FVector(10, 0, 268), FVector(220, 300, 10), Cloth, FRotator(-12, 0, 0), false);   // awning
	const FLinearColor Goods[3] = { FLinearColor(0.9f, 0.2f, 0.1f), FLinearColor(1.f, 0.7f, 0.1f), FLinearColor(0.3f, 0.7f, 0.15f) };
	for (int32 i = 0; i < 3; ++i)
		AddLocal(T, EStronkieShape::Sphere, FVector(0, -80 + i * 80, 112), FVector(60, 60, 36), Goods[i], FRotator::ZeroRotator, false);
}

void AStronkieVillage::Build_Implementation()
{
	FRandomStream R(Seed);
	const FLinearColor Grass(0.2f, 0.42f, 0.12f), Cobble(0.56f, 0.54f, 0.5f), Sand(0.62f, 0.52f, 0.36f), Water(0.15f, 0.45f, 0.8f);
	const FLinearColor Stone(0.6f, 0.6f, 0.62f), Iron(0.08f, 0.08f, 0.1f), Lamp(1.f, 0.85f, 0.5f);

	// ground, square, roads
	AddBox(FVector(0, 0, -50), FVector(40000, 40000, 100), Grass);
	AddCylinder(FVector(0, 0, -6), 3400, 20, Cobble);
	AddCylinder(FVector(0, 0, -5), 3600, 16, Stone * 0.85f);   // kerb ring
	for (int32 i = 0; i < 4; ++i)
	{
		const FRotator Dir(0, i * 90.f, 0);
		AddBox(Dir.RotateVector(FVector(5800, 0, -8)), FVector(8400, 420, 20), Sand, Dir);
	}

	// fountain
	AddCylinder(FVector(0, 0, 35), 560, 70, Stone);
	AddCylinder(FVector(0, 0, 62), 500, 20, Water, false);
	AddCylinder(FVector(0, 0, 140), 70, 220, Stone);
	AddCylinder(FVector(0, 0, 245), 230, 30, Stone);
	AddCylinder(FVector(0, 0, 258), 200, 10, Water, false);
	AddSphere(FVector(0, 0, 285), FVector(60, 60, 60), Stone);
	AddSphere(FVector(0, 0, 330), FVector(26, 26, 70), Water, false);

	// benches and lamp posts around the fountain
	for (int32 i = 0; i < 8; ++i)
	{
		const FRotator Dir(0, 22.5f + i * 45.f, 0);
		const FVector P = Dir.RotateVector(FVector(1650, 0, 0));
		AddCylinder(P + FVector(0, 0, 175), 22, 350, Iron);
		AddBox(P + FVector(0, 0, 355), FVector(50, 50, 10), Iron);
		AddSphere(P + FVector(0, 0, 385), FVector(46, 46, 56), Lamp, false);
		if (i % 2 == 0)
		{
			const FVector B = Dir.RotateVector(FVector(900, 0, 0));
			AddBox(B + FVector(0, 0, 45), FVector(70, 200, 12), FLinearColor(0.45f, 0.26f, 0.12f), Dir);
			AddBox(B + Dir.RotateVector(FVector(30, 0, 85)), FVector(12, 200, 70), FLinearColor(0.45f, 0.26f, 0.12f), Dir);
			AddBox(B + FVector(0, 0, 20), FVector(60, 180, 40), Iron, Dir, false);
		}
	}

	// houses in a ring, between the roads, facing the fountain
	const FLinearColor Walls[6] = { FLinearColor(0.95f, 0.9f, 0.75f), FLinearColor(0.98f, 0.85f, 0.55f), FLinearColor(0.95f, 0.75f, 0.7f),
		FLinearColor(0.8f, 0.88f, 0.95f), FLinearColor(0.9f, 0.9f, 0.9f), FLinearColor(0.75f, 0.85f, 0.65f) };
	const FLinearColor Roofs[3] = { FLinearColor(0.55f, 0.16f, 0.1f), FLinearColor(0.25f, 0.25f, 0.3f), FLinearColor(0.7f, 0.32f, 0.15f) };
	for (int32 i = 0; i < 12; ++i)
	{
		const float Angle = 15.f + i * 30.f;
		if (FMath::Fmod(Angle, 90.f) < 20.f || FMath::Fmod(Angle, 90.f) > 70.f) continue;   // keep the roads free
		const float Dist = 2650.f + R.FRandRange(0.f, 250.f);
		const FRotator Dir(0, Angle, 0);
		const FTransform T(FRotator(0, Angle + 180.f, 0), Dir.RotateVector(FVector(Dist, 0, 0)));
		House(T, R.FRandRange(700, 900), R.FRandRange(600, 760), R.FRandRange(430, 560),
			Walls[R.RandRange(0, 5)], Roofs[R.RandRange(0, 2)]);
	}
	// a second ring further out
	for (int32 i = 0; i < 10; ++i)
	{
		const float Angle = 9.f + i * 36.f + R.FRandRange(-6.f, 6.f);
		if (FMath::Fmod(Angle, 90.f) < 14.f || FMath::Fmod(Angle, 90.f) > 76.f) continue;
		const FRotator Dir(0, Angle, 0);
		const FTransform T(FRotator(0, Angle + 180.f + R.FRandRange(-20.f, 20.f), 0), Dir.RotateVector(FVector(4700 + R.FRandRange(0, 600), 0, 0)));
		House(T, R.FRandRange(650, 850), R.FRandRange(560, 720), R.FRandRange(400, 520), Walls[R.RandRange(0, 5)], Roofs[R.RandRange(0, 2)]);
	}

	// market stalls on the square
	const FLinearColor Cloths[3] = { FLinearColor(0.8f, 0.1f, 0.1f), FLinearColor(0.1f, 0.35f, 0.8f), FLinearColor(0.95f, 0.75f, 0.1f) };
	for (int32 i = 0; i < 3; ++i)
	{
		const FRotator Dir(0, 200.f + i * 22.f, 0);
		Stall(FTransform(FRotator(0, Dir.Yaw + 180.f, 0), Dir.RotateVector(FVector(1300, 0, 0))), Cloths[i]);
	}

	// trees and bushes outside the village
	for (int32 i = 0; i < 70; ++i)
	{
		const float Angle = R.FRandRange(0.f, 360.f);
		const float Mod = FMath::Fmod(Angle, 90.f);
		if (Mod < 6.f || Mod > 84.f) continue;
		const float Dist = R.FRandRange(3700.f, 15000.f);
		const FVector P = FRotator(0, Angle, 0).RotateVector(FVector(Dist, 0, 0));
		if (Dist > 4300.f && Dist < 5700.f) continue; // second ring of houses
		Tree(P, R.FRandRange(0.8f, 1.35f), R.FRand() < 0.4f, Vary(R, FLinearColor(0.18f, 0.48f, 0.15f)));
	}
	for (int32 i = 0; i < 40; ++i)
	{
		const FVector P = FRotator(0, R.FRandRange(0.f, 360.f), 0).RotateVector(FVector(R.FRandRange(1900.f, 3300.f), 0, 0));
		if (FMath::Abs(P.X) < 330.f || FMath::Abs(P.Y) < 330.f) continue;
		AddSphere(P + FVector(0, 0, 25), FVector(120, 120, 80) * R.FRandRange(0.7f, 1.3f), Vary(R, FLinearColor(0.16f, 0.4f, 0.12f)), false);
	}

	// hills and mountains far away (no collision: the fence keeps you in)
	for (int32 i = 0; i < 18; ++i)
	{
		const FVector P = FRotator(0, i * 20.f + R.FRandRange(-6.f, 6.f), 0).RotateVector(FVector(R.FRandRange(17000.f, 19000.f), 0, 0));
		const float S = R.FRandRange(6000.f, 11000.f);
		AddSphere(P + FVector(0, 0, -S * 0.3f), FVector(S, S, S * 0.75f), Vary(R, FLinearColor(0.2f, 0.38f, 0.14f), 0.04f), false);
	}
	for (int32 i = 0; i < 8; ++i)
	{
		const FVector P = FRotator(0, i * 45.f + 20.f, 0).RotateVector(FVector(26000.f, 0, 0));
		AddCone(P + FVector(0, 0, 4000), 16000, 9000, FLinearColor(0.45f, 0.45f, 0.5f), false);
		AddCone(P + FVector(0, 0, 7600), 5200, 2600, FLinearColor(0.95f, 0.96f, 1.f), false);
	}

	// a fence around the village so you cannot walk away
	const float FenceR = 16000.f;
	for (int32 i = 0; i < 64; ++i)
	{
		const FRotator Dir(0, i * (360.f / 64.f), 0);
		const FVector P = Dir.RotateVector(FVector(FenceR, 0, 0));
		AddBox(P + FVector(0, 0, 70), FVector(30, 30, 140), FLinearColor(0.42f, 0.27f, 0.12f));
		AddBox(P + FVector(0, 0, 90), FVector(20, FenceR * 2.f * PI / 64.f + 10.f, 16), FLinearColor(0.5f, 0.32f, 0.15f), FRotator(0, Dir.Yaw, 0));
		AddInvisibleWall(P + FVector(0, 0, 1000), FVector(40, FenceR * 2.f * PI / 64.f + 40.f, 2000), FRotator(0, Dir.Yaw, 0));
	}

	// pickup spots: on the square and along the roads
	for (int32 i = 0; i < 6; ++i) PickupSpots.Add(FRotator(0, 30.f + i * 60.f, 0).RotateVector(FVector(1150, 0, 90)));
	for (int32 i = 0; i < 4; ++i)
	{
		PickupSpots.Add(FRotator(0, i * 90.f, 0).RotateVector(FVector(3200, 0, 90)));
		PickupSpots.Add(FRotator(0, i * 90.f, 0).RotateVector(FVector(6500, 0, 90)));
	}
	PickupSpots.Add(FVector(0, 0, 400));   // on top of the fountain: jump!
	PlayerStart = FVector(0, -2200, 120);
	PlayerStartYaw = 90.f;
}

// ======================================================================= pickup

AStronkiePickup::AStronkiePickup()
{
	PrimaryActorTick.bCanEverTick = true;
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	RootComponent = Mesh;
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cyl(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	Mesh->SetStaticMesh(Cyl.Object);
	Mesh->SetRelativeScale3D(FVector(0.6f, 0.6f, 0.1f));
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetGenerateOverlapEvents(false);
}

void AStronkiePickup::BeginPlay()
{
	Super::BeginPlay();
	Home = GetActorLocation();
	if (UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")))
	{
		UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(Base, this);
		M->SetVectorParameterValue(TEXT("Color"), Color);
		Mesh->SetMaterial(0, M);
	}
}

void AStronkiePickup::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (bTaken) return;
	Time += DeltaTime;
	// stand on its edge and spin, bob up and down
	SetActorLocationAndRotation(Home + FVector(0, 0, FMath::Sin(Time * 2.5f) * 12.f), FRotator(90.f, Time * 160.f, 0.f));

	APawn* P = UGameplayStatics::GetPlayerPawn(this, 0);
	if (P && FVector::DistSquared(P->GetActorLocation(), GetActorLocation()) < PickupRadius * PickupRadius)
	{
		bTaken = true;
		if (UStronkieSubsystem* Kit = UStronkieSubsystem::Get(this)) Kit->GetAudio()->PlaySfx(Sound, 0.8f);
		OnPickedUp.Broadcast(this);
		Destroy();
	}
}
