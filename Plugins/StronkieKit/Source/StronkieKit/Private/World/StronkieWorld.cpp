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
#include "GameFramework/Pawn.h"
#include "UObject/ConstructorHelpers.h"
#include "Components/PointLightComponent.h"
#include "Components/WidgetComponent.h"
#include "Engine/Texture2D.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#include "Components/PostProcessComponent.h"
#include "Materials/MaterialInterface.h"
#include "Core/StronkieKitSettings.h"
#include "ImageUtils.h"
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
	Sun->SetLightColor(FLinearColor(1.f, 0.9f, 0.76f));   // warm sunlight
	Sun->SetAtmosphereSunLight(true);
	Sun->SetDynamicShadowDistanceMovableLight(12000.f);
	Sun->SetDynamicShadowCascades(3);
	Sun->SetRelativeRotation(FRotator(-42.f, 35.f, 0.f));

	Atmosphere = CreateDefaultSubobject<USkyAtmosphereComponent>(TEXT("Atmosphere"));
	Atmosphere->SetupAttachment(RootComponent);

	SkyLight = CreateDefaultSubobject<USkyLightComponent>(TEXT("SkyLight"));
	SkyLight->SetupAttachment(RootComponent);
	SkyLight->SetMobility(EComponentMobility::Movable);
	SkyLight->SetIntensity(1.2f);
	SkyLight->bLowerHemisphereIsBlack = false;

	Post = CreateDefaultSubobject<UPostProcessComponent>(TEXT("Post"));
	Post->SetupAttachment(RootComponent);
	Post->bUnbound = true;

	Fog = CreateDefaultSubobject<UExponentialHeightFogComponent>(TEXT("Fog"));
	Fog->SetupAttachment(RootComponent);
	Fog->SetFogDensity(0.0015f);   // light haze: far mountains stay visible
	Fog->SetFogHeightFalloff(0.2f);
	Fog->SetStartDistance(6000.f);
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
	bIsNight = bNight;
	if (bNight)
	{
		Sun->SetWorldRotation(FRotator(-38.f, 200.f, 0.f));   // moonlight from high up
		Sun->SetIntensity(0.45f);
		Sun->SetLightColor(FLinearColor(0.55f, 0.65f, 1.f));
		Sun->SetAtmosphereSunLight(false);                     // the sky goes dark: stars and the two moons
		SkyLight->SetIntensity(0.3f);
		Fog->SetFogDensity(0.0009f);
		Fog->SetFogInscatteringColor(FLinearColor(0.05f, 0.05f, 0.12f));
	}
	else
	{
		Sun->SetWorldRotation(DaySun);
		Sun->SetAtmosphereSunLight(true);
		if (GetDefault<UStronkieKitSettings>()->bDuskSky) Fog->SetFogInscatteringColor(FLinearColor(0.36f, 0.26f, 0.52f));
		Sun->SetIntensity(DayIntensity);
		Sun->SetLightColor(DayColor);
		SkyLight->SetIntensity(DaySkyLight);
		Fog->SetFogDensity(DayFog);
	}
	CaptureFrames = 2;
}

void AStronkieSky::BeginPlay()
{
	Super::BeginPlay();
	if (GetDefault<UStronkieKitSettings>()->bDuskSky)
	{
		// dusk: low warm sun, purple-pink sky, soft violet haze (the lanterns do the rest)
		DayPitch = -5.f; DayIntensity = 2.6f; DaySkyLight = 0.55f; DayFog = 0.0032f;
		DayColor = FLinearColor(1.f, 0.55f, 0.62f);                       // low pink evening sun
		Fog->SetFogInscatteringColor(FLinearColor(0.36f, 0.26f, 0.52f));  // purple haze, mist low over the land
		Fog->SetFogHeightFalloff(0.35f);
		Fog->SetStartDistance(2500.f);
		Atmosphere->SetRayleighScattering(FLinearColor(0.42f, 0.3f, 0.85f));   // a lavender sky
		Atmosphere->SetMieScatteringScale(0.006f);
		if (Post)
		{
			Post->Settings.bOverride_AutoExposureBias = true;
			Post->Settings.AutoExposureBias = -0.9f;             // the eye does not open up so much: not too bright
			Post->Settings.bOverride_ColorSaturation = true;
			Post->Settings.ColorSaturation = FVector4(1.08f, 1.f, 1.12f, 1.f);
		}
		DaySun.Pitch = DayPitch;
		if (!bIsNight) SetNight(false);
	}
	CaptureFrames = 3;   // capture the sky for the ambient light once everything is there
}

void AStronkieSky::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (CaptureFrames > 0 && --CaptureFrames == 0) SkyLight->RecaptureSky();
	// Alive: by day the sun creeps along very slowly, so shadows move
	if (!bIsNight && SunDriftPerMinute > 0.f && GetWorld() && GetWorld()->IsGameWorld())
	{
		SunTime += DeltaTime;
		DaySun.Yaw = 35.f + FMath::Fmod(SunTime * SunDriftPerMinute / 60.f, 360.f);
		DaySun.Pitch = DayPitch + (DayPitch < -20.f ? 6.f : 1.5f) * FMath::Sin(SunTime * 0.004f);
		Sun->SetWorldRotation(DaySun);
	}
}

// ======================================================================= builder

AStronkieWorldBuilder::AStronkieWorldBuilder()
{
	PrimaryActorTick.bCanEverTick = true;   // Alive System: sway, water, lights (only in the game)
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
	for (int32 i = 0; i < PackActors.Num(); ++i)
		if (GroupOfActor.IsValidIndex(i) && GroupOfActor[i] == Group && PackActors[i])
		{
			PackActors[i]->SetActorHiddenInGame(!bVisible);
			PackActors[i]->SetActorEnableCollision(bVisible);
		}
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

UPointLightComponent* AStronkieWorldBuilder::AddPointLight(const FVector& InLoc, const FLinearColor& Color, float Intensity, float Radius, int32 Kind)
{
	const FVector Loc = Lift(InLoc);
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
	if (Kind != 0)
	{
		FAliveLight A; A.Light = L; A.Base = Intensity; A.Kind = Kind; A.Phase = FMath::FRand() * 10.f;
		AliveLights.Add(A);
	}
	return L;
}

void AStronkieWorldBuilder::AddPicture(const FVector& InLoc, const FRotator& Rot, const FVector2D& Size, const FString& File)
{
	const FVector Loc = Lift(InLoc);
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

void AStronkieWorldBuilder::AddSign(const FVector& InLoc, const FRotator& Rot, const FVector2D& Size, const FString& Text, const FLinearColor& TextColor, const FLinearColor& Back)
{
	const FVector Loc = Lift(InLoc);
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
	for (UStaticMeshComponent* C : AliveComps) if (C) C->DestroyComponent();
	AliveComps.Reset();
	for (UStaticMeshComponent* C : PackComps) if (C) C->DestroyComponent();
	PackComps.Reset();
	for (auto& Pair : PackBatches) if (Pair.Value) Pair.Value->DestroyComponent();
	PackBatches.Reset();
	for (UProceduralMeshComponent* T : Terrains) if (T) T->DestroyComponent();
	Terrains.Reset();
	for (UInstancedStaticMeshComponent* T : SolidGround) if (T) T->DestroyComponent();
	SolidGround.Reset();
	FlowerPoints.Reset(); AnimalHomes.Reset(); TownsfolkRoutes.Reset();
	Spins.Reset();
	for (FStream& St : Streams) if (St.Foam.IsValid()) St.Foam->DestroyComponent();
	Streams.Reset();
	for (AActor* A : PackActors) if (A) A->Destroy();
	PackActors.Reset(); GroupOfActor.Reset();
	SwayBatches.Reset(); SwayOfBatch.Reset(); PulseMats.Reset(); AliveLights.Reset(); Waters.Reset(); Jets.Reset(); Zones.Reset();
	CurrentSway = CurrentGlow = CurrentPulse = 0.f;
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
	if (CurrentSway > 0.f) bCollision = false;   // swaying plants are never solid
	const FString Key = FString::Printf(TEXT("%d_%02x%02x%02x_%d_%s_s%.1f_g%.1f_%.2f_t%s%.0f%d"), (int32)Shape, C.R, C.G, C.B, bCollision ? 1 : 0, *CurrentGroup.ToString(), CurrentSway, CurrentGlow, CurrentPulse, *CurrentTex, CurrentTile, bCurrentWorldTex ? 1 : 0);
	if (TObjectPtr<UInstancedStaticMeshComponent>* Found = Batches.Find(Key)) return *Found;

	UInstancedStaticMeshComponent* ISM = NewObject<UInstancedStaticMeshComponent>(this, NAME_None, RF_Transient | RF_TextExportTransient);
	ISM->SetupAttachment(RootComponent);
	ISM->SetMobility(EComponentMobility::Movable);
	ISM->SetStaticMesh(Meshes[(int32)Shape]);
	if (CurrentGlow > 0.f && !GlowMaterial) GlowMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/StronkieKit/M_StronkieGlow.M_StronkieGlow"));
	const bool bGlow = CurrentGlow > 0.f && GlowMaterial;
	// textured shapes (grass, dirt, paving, snow, stone) - plain colour when the texture or material is missing
	UTexture* Tex = nullptr;
	UMaterialInterface* TexMat = nullptr;
	if (!bGlow && !CurrentTex.IsEmpty())
	{
		FString TP = CurrentTex;
		if (!TP.Contains(TEXT("."))) TP += TEXT(".") + FPaths::GetBaseFilename(TP);
		Tex = LoadObject<UTexture>(nullptr, *TP, nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (bCurrentWorldTex && !WorldTexMaterial) WorldTexMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/StronkieKit/M_StronkieWorldTex.M_StronkieWorldTex"), nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (!bCurrentWorldTex && !UVTexMaterial) UVTexMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/StronkieKit/M_StronkieTex.M_StronkieTex"), nullptr, LOAD_NoWarn | LOAD_Quiet);
		TexMat = bCurrentWorldTex ? WorldTexMaterial.Get() : UVTexMaterial.Get();
		if (!Tex || !TexMat) { Tex = nullptr; TexMat = nullptr; }
	}
	UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(bGlow ? GlowMaterial.Get() : (TexMat ? TexMat : BaseMaterial.Get()), this);
	M->SetVectorParameterValue(TEXT("Color"), Color);
	if (TexMat)
	{
		M->SetTextureParameterValue(TEXT("Tex"), Tex);
		M->SetScalarParameterValue(bCurrentWorldTex ? TEXT("Tile") : TEXT("UVScale"), CurrentTile);
	}
	if (bGlow)
	{
		M->SetScalarParameterValue(TEXT("Glow"), CurrentGlow);
		ISM->SetCastShadow(false);
		if (CurrentPulse > 0.f) { FPulseMat PM; PM.Mat = M; PM.Glow = CurrentGlow; PM.Pulse = CurrentPulse; PM.Phase = FMath::FRand() * 6.f; PulseMats.Add(PM); }
	}
	ISM->SetMaterial(0, M);
	ISM->SetCollisionEnabled(bCollision ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
	ISM->SetCollisionProfileName(bCollision ? TEXT("BlockAll") : TEXT("NoCollision"));
	ISM->SetGenerateOverlapEvents(false);
	ISM->SetCanEverAffectNavigation(false);
	ISM->RegisterComponent();
	Batches.Add(Key, ISM);
	RegisterInGroup(ISM);
	if (CurrentSway > 0.f)
	{
		FSwayBatch SB; SB.ISM = ISM; SB.Degrees = CurrentSway;
		SwayOfBatch.Add(Key, SwayBatches.Add(SB));
	}
	return ISM;
}

void AStronkieWorldBuilder::AddShape(EStronkieShape Shape, FVector Location, FVector Size, FRotator Rotation, FLinearColor Color, bool bCollision)
{
	Location = Lift(Location);
	UInstancedStaticMeshComponent* ISM = GetBatch(Shape, Color, bCollision);
	const FTransform T(Rotation, Location, Size / 100.f);
	ISM->AddInstance(T, true);
	++Parts;
	if (CurrentSway > 0.f)
	{
		for (FSwayBatch& SB : SwayBatches)
		{
			if (SB.ISM.Get() != ISM) continue;
			SB.Base.Add(T); SB.Now.Add(T);
			SB.Pivot.Add(Location - Rotation.RotateVector(FVector(0, 0, Size.Z * 0.5f)));   // sways around its foot
			SB.Phase.Add(Location.X * 0.0021f + Location.Y * 0.0017f + FMath::FRand() * 0.6f);
			break;
		}
	}
}

// ======================================================================= asset packs

UStaticMesh* AStronkieWorldBuilder::PackMesh(const TCHAR* Path)
{
	FString P(Path);
	if (!P.Contains(TEXT("."))) P += TEXT(".") + FPaths::GetBaseFilename(P);
	if (TObjectPtr<UStaticMesh>* Found = PackMeshes.Find(P)) return Found->Get();
	if (MissingPack.Contains(P)) return nullptr;
	UStaticMesh* M = LoadObject<UStaticMesh>(nullptr, *P, nullptr, LOAD_NoWarn | LOAD_Quiet);
	if (!M) { MissingPack.Add(P); UE_LOG(LogTemp, Warning, TEXT("Stronkie world: pack mesh not found (placeholder used): %s"), *P); return nullptr; }
	PackMeshes.Add(P, M);
	return M;
}

bool AStronkieWorldBuilder::HasMesh(const TCHAR* Path)
{
	return PackMesh(Path) != nullptr;
}

FVector AStronkieWorldBuilder::MeshSize(const TCHAR* Path)
{
	UStaticMesh* M = PackMesh(Path);
	return M ? M->GetBoundingBox().GetSize() : FVector::ZeroVector;
}

UStaticMeshComponent* AStronkieWorldBuilder::AddPanel(const TCHAR* Path, const FVector& Bottom, float Width, float Height, float FaceYaw, bool bCollision)
{
	const FVector E = MeshSize(Path);
	if (E.IsZero()) return nullptr;
	// thin along X: it faces +X already; thin along Y: turn it a quarter
	const bool bThinX = E.X < E.Y;
	const float Yaw = bThinX ? FaceYaw : FaceYaw - 90.f;
	return AddMesh(Path, Bottom, bThinX ? FVector(0.f, Width, Height) : FVector(Width, 0.f, Height), Yaw, bCollision, EFit::Uniform);
}

UMaterialInterface* AStronkieWorldBuilder::TexturedMaterial(const FString& TexPath, float Tile, const FLinearColor& Tint, bool bUV)
{
	if (bUV)
	{
		if (!UVTexMaterial) UVTexMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/StronkieKit/M_StronkieTex.M_StronkieTex"), nullptr, LOAD_NoWarn | LOAD_Quiet);
		FString UP = TexPath;
		if (!UP.Contains(TEXT("."))) UP += TEXT(".") + FPaths::GetBaseFilename(UP);
		UTexture* UT = LoadObject<UTexture>(nullptr, *UP, nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (UVTexMaterial && UT)
		{
			UMaterialInstanceDynamic* MU = UMaterialInstanceDynamic::Create(UVTexMaterial, this);
			MU->SetVectorParameterValue(TEXT("Color"), Tint);
			MU->SetTextureParameterValue(TEXT("Tex"), UT);
			MU->SetScalarParameterValue(TEXT("UVScale"), 1.f);   // the UVs are already in tiles
			return MU;
		}
	}
	FString TP = TexPath;
	if (!TP.IsEmpty() && !TP.Contains(TEXT("."))) TP += TEXT(".") + FPaths::GetBaseFilename(TP);
	UTexture* Tex = TP.IsEmpty() ? nullptr : LoadObject<UTexture>(nullptr, *TP, nullptr, LOAD_NoWarn | LOAD_Quiet);
	if (!WorldTexMaterial) WorldTexMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/StronkieKit/M_StronkieWorldTex.M_StronkieWorldTex"), nullptr, LOAD_NoWarn | LOAD_Quiet);
	UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create((Tex && WorldTexMaterial) ? WorldTexMaterial.Get() : BaseMaterial.Get(), this);
	M->SetVectorParameterValue(TEXT("Color"), (Tex && WorldTexMaterial) ? Tint : Tint * FLinearColor(0.3f, 0.5f, 0.2f));
	if (Tex && WorldTexMaterial) { M->SetTextureParameterValue(TEXT("Tex"), Tex); M->SetScalarParameterValue(TEXT("Tile"), Tile); }
	return M;
}

void AStronkieWorldBuilder::AddTerrain(const FVector2D& Min, const FVector2D& Max, float Step, const TArray<FStronkieTerrainLayer>& GroundLayers,
	TFunctionRef<int32(const FVector& Center, const FVector& Normal)> Classify)
{
	if (GroundLayers.Num() == 0 || Step < 10.f) return;
	const int32 NX = FMath::CeilToInt((Max.X - Min.X) / Step), NY = FMath::CeilToInt((Max.Y - Min.Y) / Step);
	const int32 W = NX + 1;
	TArray<FVector> Pos, Nrm;
	Pos.SetNum(W * (NY + 1)); Nrm.SetNum(W * (NY + 1));
	const float E = Step * 0.5f;
	for (int32 j = 0; j <= NY; ++j)
		for (int32 i = 0; i <= NX; ++i)
		{
			const float X = FMath::Min(Min.X + i * Step, Max.X), Y = FMath::Min(Min.Y + j * Step, Max.Y);
			Pos[j * W + i] = FVector(X, Y, GroundHeight(X, Y));
			const float DX = (GroundHeight(X + E, Y) - GroundHeight(X - E, Y)) / (2.f * E);
			const float DY = (GroundHeight(X, Y + E) - GroundHeight(X, Y - E)) / (2.f * E);
			Nrm[j * W + i] = FVector(-DX, -DY, 1.f).GetSafeNormal();
		}
	struct FSec { TArray<FVector> V, N; TArray<FVector2D> UV; TArray<int32> T; TMap<int32, int32> Map; };
	TArray<FSec> Secs; Secs.SetNum(GroundLayers.Num());
	int32 SecIndex = 0;
	auto Idx = [&Pos, &Nrm, &GroundLayers, &SecIndex](FSec& S, int32 G) -> int32
	{
		if (const int32* F = S.Map.Find(G)) return *F;
		const int32 N = S.V.Add(Pos[G]);
		S.N.Add(Nrm[G]);
		const FStronkieTerrainLayer& Ly = GroundLayers[SecIndex];
		const float T = FMath::Max(10.f, Ly.Tile);
		if (Ly.bSide)   // walls: the texture seen from the side (from X or from Y, whichever faces it)
			S.UV.Add(FMath::Abs(Nrm[G].X) > FMath::Abs(Nrm[G].Y) ? FVector2D(Pos[G].Y / T, -Pos[G].Z / T) : FVector2D(Pos[G].X / T, -Pos[G].Z / T));
		else S.UV.Add(FVector2D(Pos[G].X / T, Pos[G].Y / T));
		S.Map.Add(G, N);
		return N;
	};
	for (int32 j = 0; j < NY; ++j)
		for (int32 i = 0; i < NX; ++i)
		{
			const int32 A = j * W + i, B = A + 1, C = A + W, D = C + 1;   // B: +X, C: +Y
			const FVector Ctr = (Pos[A] + Pos[B] + Pos[C] + Pos[D]) * 0.25f;
			const FVector Nm = (Nrm[A] + Nrm[B] + Nrm[C] + Nrm[D]).GetSafeNormal();
			SecIndex = FMath::Clamp(Classify(Ctr, Nm), 0, Secs.Num() - 1);
			FSec& S = Secs[SecIndex];
			// Unreal draws the side where the corners go clockwise: (A, C, B) and (B, C, D) face up
			const int32 a = Idx(S, A), b = Idx(S, B), c = Idx(S, C), d = Idx(S, D);
			S.T.Append({ a, c, b, b, c, d });
		}
	UProceduralMeshComponent* PM = NewObject<UProceduralMeshComponent>(this, NAME_None, RF_Transient | RF_TextExportTransient);
	PM->SetupAttachment(RootComponent);
	PM->SetMobility(EComponentMobility::Movable);
	PM->bUseAsyncCooking = false;
	PM->SetCollisionProfileName(TEXT("NoCollision"));   // you walk on the solid ground blocks below (always reliable)
	PM->SetCanEverAffectNavigation(false);
	PM->RegisterComponent();
	PM->SetWorldTransform(FTransform::Identity);
	const TArray<FLinearColor> NoColors;
	const TArray<FProcMeshTangent> NoTangents;
	for (int32 s = 0; s < Secs.Num(); ++s)
	{
		if (Secs[s].T.Num() == 0) continue;
		PM->CreateMeshSection_LinearColor(s, Secs[s].V, Secs[s].T, Secs[s].N, Secs[s].UV, NoColors, NoTangents, false);
		PM->SetMaterial(s, TexturedMaterial(GroundLayers[s].Texture, GroundLayers[s].Tile, GroundLayers[s].Tint, GroundLayers[s].bSide));
	}
	PM->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Terrains.Add(PM);
	// the solid ground: invisible blocks, each tilted like the hill under it, its top exactly on the ground
	if (Meshes.Num() > 0 && Meshes[0])
	{
		UInstancedStaticMeshComponent* Solid = NewObject<UInstancedStaticMeshComponent>(this, NAME_None, RF_Transient | RF_TextExportTransient);
		Solid->SetupAttachment(RootComponent);
		Solid->SetMobility(EComponentMobility::Movable);
		Solid->SetStaticMesh(Meshes[0]);
		Solid->SetCollisionProfileName(TEXT("BlockAll"));
		Solid->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		Solid->SetCanEverAffectNavigation(false);
		Solid->SetVisibility(false);
		Solid->SetHiddenInGame(true);
		Solid->SetCastShadow(false);
		Solid->RegisterComponent();
		Solid->SetWorldTransform(FTransform::Identity);
		const float Cell = 300.f, Thick = 150.f;
		TArray<FTransform> Blocks;
		for (float Y = Min.Y + Cell * 0.5f; Y < Max.Y; Y += Cell)
			for (float X = Min.X + Cell * 0.5f; X < Max.X; X += Cell)
			{
				const float H = GroundHeight(X, Y);
				const float DX = (GroundHeight(X + Cell * 0.5f, Y) - GroundHeight(X - Cell * 0.5f, Y)) / Cell;
				const float DY = (GroundHeight(X, Y + Cell * 0.5f) - GroundHeight(X, Y - Cell * 0.5f)) / Cell;
				const FVector N = FVector(-DX, -DY, 1.f).GetSafeNormal();
				const FQuat Q = FQuat::FindBetweenNormals(FVector::UpVector, N);
				const float Grow = 1.f / FMath::Max(0.3f, N.Z);   // a little wider on slopes, so there are no gaps
				Blocks.Add(FTransform(Q, FVector(X, Y, H) - N * (Thick * 0.5f), FVector(Cell * 1.04f * Grow / 100.f, Cell * 1.04f * Grow / 100.f, Thick / 100.f)));
			}
		Solid->AddInstances(Blocks, false, true);
		SolidGround.Add(Solid);
		UE_LOG(LogTemp, Log, TEXT("Stronkie terrain: %d ground blocks"), Blocks.Num());
	}
	Parts += Pos.Num() / 50;
}

FVector AStronkieWorldBuilder::MeshCenter(const TCHAR* Path)
{
	UStaticMesh* M = PackMesh(Path);
	return M ? M->GetBoundingBox().GetCenter() : FVector::ZeroVector;
}

void AStronkieWorldBuilder::SetMeshMaterial(UStaticMeshComponent* Mesh, const TCHAR* MaterialPath)
{
	if (!Mesh) return;
	FString MP = MaterialPath;
	if (!MP.Contains(TEXT("."))) MP += TEXT(".") + FPaths::GetBaseFilename(MP);
	if (UMaterialInterface* Mat = LoadObject<UMaterialInterface>(nullptr, *MP, nullptr, LOAD_NoWarn | LOAD_Quiet))
		for (int32 i = 0; i < FMath::Max(1, Mesh->GetNumMaterials()); ++i) Mesh->SetMaterial(i, Mat);
}

void AStronkieWorldBuilder::AddSpin(UStaticMeshComponent* Mesh, float DegPerSec)
{
	if (!Mesh || !Mesh->GetStaticMesh()) return;
	const FBox B = Mesh->GetStaticMesh()->GetBoundingBox();
	const FVector E = B.GetSize();
	FVector Axis = FVector::XAxisVector;   // the thinnest side is the axle
	if (E.Y <= E.X && E.Y <= E.Z) Axis = FVector::YAxisVector;
	else if (E.Z <= E.X && E.Z <= E.Y) Axis = FVector::ZAxisVector;
	FSpin S;
	S.C = Mesh; S.Base = Mesh->GetComponentTransform(); S.LocalCenter = B.GetCenter(); S.Axis = Axis; S.Speed = DegPerSec;
	Mesh->SetMobility(EComponentMobility::Movable);
	Spins.Add(S);
}

UProceduralMeshComponent* AStronkieWorldBuilder::NewSurface(const TArray<FVector>& V, const TArray<int32>& T, const FString& Texture, float Tile, const FLinearColor& Tint)
{
	UProceduralMeshComponent* PM = NewObject<UProceduralMeshComponent>(this, NAME_None, RF_Transient | RF_TextExportTransient);
	PM->SetupAttachment(RootComponent);
	PM->SetMobility(EComponentMobility::Movable);
	PM->SetCollisionProfileName(TEXT("NoCollision"));
	PM->SetCanEverAffectNavigation(false);
	PM->RegisterComponent();
	PM->SetWorldTransform(FTransform::Identity);
	TArray<FVector> N; N.Init(FVector::UpVector, V.Num());
	TArray<FVector2D> UV; UV.Reserve(V.Num());
	for (const FVector& P : V) UV.Add(FVector2D(P.X / 400.f, P.Y / 400.f));
	PM->CreateMeshSection_LinearColor(0, V, T, N, UV, TArray<FLinearColor>(), TArray<FProcMeshTangent>(), false);
	PM->SetMaterial(0, TexturedMaterial(Texture, Tile, Tint));
	PM->SetCastShadow(false);
	Terrains.Add(PM);
	return PM;
}

void AStronkieWorldBuilder::AddRibbon(const TArray<FVector>& Points, float Width, const FString& Texture, float Tile, const FLinearColor& Tint, float Above)
{
	if (Points.Num() < 2) return;
	// resample every 40 cm, then a strip of quads across, 5 points wide so it bends with the ground
	TArray<FVector> L;
	for (int32 i = 0; i + 1 < Points.Num(); ++i)
	{
		const int32 N = FMath::Max(1, FMath::CeilToInt(FVector::Dist2D(Points[i], Points[i + 1]) / 40.f));
		for (int32 k = 0; k < N; ++k) L.Add(FMath::Lerp(Points[i], Points[i + 1], (float)k / N));
	}
	L.Add(Points.Last());
	const int32 Across = 5;
	TArray<FVector> V; TArray<int32> T;
	float Along = 0.f;
	for (int32 i = 0; i < L.Num(); ++i)
	{
		if (i > 0) Along += FVector::Dist2D(L[i - 1], L[i]);
		const FVector Dir = (L[FMath::Min(i + 1, L.Num() - 1)] - L[FMath::Max(i - 1, 0)]).GetSafeNormal2D();
		const FVector Side(-Dir.Y, Dir.X, 0.f);
		const float Wl = Width * 0.5f * (0.9f + 0.1f * FMath::Sin(Along / 170.f) + 0.05f * FMath::Sin(Along / 53.f));
		const float Wr = Width * 0.5f * (0.9f + 0.1f * FMath::Cos(Along / 190.f) + 0.05f * FMath::Sin(Along / 61.f + 1.f));
		for (int32 a = 0; a < Across; ++a)
		{
			const float U = (float)a / (Across - 1);   // 0 = left edge, 1 = right edge
			const FVector P = L[i] + Side * FMath::Lerp(Wl, -Wr, U);
			V.Add(FVector(P.X, P.Y, GroundHeight(P.X, P.Y) + Above));
		}
		if (i > 0)
			for (int32 a = 0; a + 1 < Across; ++a)
			{
				const int32 A0 = (i - 1) * Across + a, A1 = A0 + 1, B0 = i * Across + a, B1 = B0 + 1;
				// both windings: it does not matter which way the road runs
				T.Append({ A0, B0, A1, A1, B0, B1, A0, A1, B0, A1, B1, B0 });
			}
	}
	NewSurface(V, T, Texture, Tile, Tint);
}

void AStronkieWorldBuilder::AddGroundDisc(const FVector& C, float Radius, const FString& Texture, float Tile, const FLinearColor& Tint, float Above)
{
	const int32 Rings = 24, Segs = 96;
	TArray<FVector> V; TArray<int32> T;
	V.Add(FVector(C.X, C.Y, GroundHeight(C.X, C.Y) + Above));
	for (int32 r = 1; r <= Rings; ++r)
		for (int32 s = 0; s < Segs; ++s)
		{
			const float A = s * 2.f * PI / Segs;
			const float Rr = Radius * r / Rings * (r == Rings ? (1.f + 0.03f * FMath::Sin(A * 7.f) + 0.015f * FMath::Sin(A * 19.f)) : 1.f);
			const FVector P = C + FVector(FMath::Cos(A), FMath::Sin(A), 0.f) * Rr;
			V.Add(FVector(P.X, P.Y, GroundHeight(P.X, P.Y) + Above));
		}
	for (int32 s = 0; s < Segs; ++s)
	{
		const int32 a = 1 + s, b = 1 + (s + 1) % Segs;
		T.Append({ 0, a, b, 0, b, a });
	}
	for (int32 r = 1; r < Rings; ++r)
		for (int32 s = 0; s < Segs; ++s)
		{
			const int32 a = 1 + (r - 1) * Segs + s, b = 1 + (r - 1) * Segs + (s + 1) % Segs, c = a + Segs, d = b + Segs;
			T.Append({ a, c, b, b, c, d, a, b, c, b, d, c });
		}
	NewSurface(V, T, Texture, Tile, Tint);
}

void AStronkieWorldBuilder::AddStream(const FVector& InA, const FVector& InB, float Width, int32 Count, float Speed, const FLinearColor& Color, const FVector& BitScale)
{
	if (Meshes.Num() < 3 || !Meshes[2]) return;
	UInstancedStaticMeshComponent* Foam = NewObject<UInstancedStaticMeshComponent>(this, NAME_None, RF_Transient | RF_TextExportTransient);
	Foam->SetupAttachment(RootComponent);
	Foam->SetMobility(EComponentMobility::Movable);
	Foam->SetStaticMesh(Meshes[2]);
	Foam->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Foam->SetCastShadow(false);
	UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(BaseMaterial, this);
	M->SetVectorParameterValue(TEXT("Color"), Color);
	Foam->SetMaterial(0, M);
	Foam->RegisterComponent();
	Foam->SetWorldTransform(FTransform::Identity);
	FStream St; St.Foam = Foam; St.A = InA; St.B = InB; St.Width = Width; St.Speed = Speed; St.Scale = BitScale;
	FRandomStream R(Count * 7 + (int32)InA.Y);
	TArray<FTransform> T;
	for (int32 i = 0; i < Count; ++i)
	{
		St.Bits.Add(FVector(R.FRand(), R.FRandRange(-0.5f, 0.5f), R.FRandRange(0.5f, 1.5f)));   // along, across, size
		T.Add(FTransform::Identity);
	}
	Foam->AddInstances(T, false, true);
	Streams.Add(St);
	Parts += Count;
}

void AStronkieWorldBuilder::TickSpinsAndStreams(float Dt)
{
	for (FSpin& S : Spins)
	{
		USceneComponent* C = S.C.Get();
		if (!C) continue;
		S.Angle = FMath::Fmod(S.Angle + S.Speed * Dt, 360.f);
		const FQuat Rot = S.Base.GetRotation() * FQuat(S.Axis, FMath::DegreesToRadians(S.Angle));
		const FVector Scale = S.Base.GetScale3D();
		const FVector WorldCenter = S.Base.TransformPosition(S.LocalCenter);
		C->SetWorldLocationAndRotation(WorldCenter - Rot.RotateVector(S.LocalCenter * Scale), Rot);
	}
	for (FStream& St : Streams)
	{
		UInstancedStaticMeshComponent* F = St.Foam.Get();
		if (!F) continue;
		const FVector D = St.B - St.A;
		const float Len = FMath::Max(1.f, D.Size());
		const FVector Dir = D / Len, Side = FVector(-Dir.Y, Dir.X, 0.f).GetSafeNormal();
		const float T = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
		TArray<FTransform> Xf;
		Xf.Reserve(St.Bits.Num());
		for (int32 i = 0; i < St.Bits.Num(); ++i)
		{
			FVector& Bt = St.Bits[i];
			Bt.X += Dt * St.Speed * (0.7f + 0.3f * Bt.Z) / Len;
			if (Bt.X > 1.f) Bt.X -= 1.f;
			const float Wob = FMath::Sin(T * 2.3f + i * 1.7f);
			const FVector P = St.A + D * Bt.X + Side * (Bt.Y * St.Width + Wob * 18.f) + FVector(0, 0, 3.f + FMath::Abs(Wob) * 4.f);
			const float Sz = Bt.Z * (0.55f + 0.25f * FMath::Abs(FMath::Sin(T * 3.f + i)));
			Xf.Add(FTransform(FRotator(0.f, Dir.Rotation().Yaw, 0.f), P, FVector(St.Scale.X * Sz, St.Scale.Y * Sz, St.Scale.Z)));
		}
		F->BatchUpdateInstancesTransforms(0, Xf, true, true, true);
	}
}

void AStronkieWorldBuilder::MoveGroup(FName Group, const FVector& NewBottom)
{
	FBox Box(ForceInit);
	TArray<USceneComponent*> Comps;
	for (int32 i = 0; i < GroupComps.Num(); ++i)
		if (GroupOfComp.IsValidIndex(i) && GroupOfComp[i] == Group && GroupComps[i])
		{
			Comps.Add(GroupComps[i]);
			if (UPrimitiveComponent* P = Cast<UPrimitiveComponent>(GroupComps[i])) Box += P->Bounds.GetBox();
			else Box += GroupComps[i]->GetComponentLocation();
		}
	if (Comps.Num() == 0 || !Box.IsValid) return;
	const FVector Delta = NewBottom - FVector(Box.GetCenter().X, Box.GetCenter().Y, Box.Min.Z);
	for (USceneComponent* C : Comps) C->SetWorldLocation(C->GetComponentLocation() + Delta);
}

bool AStronkieWorldBuilder::FitTransform(UStaticMesh* M, const FVector& Bottom, const FVector& Size, float Yaw, EFit Fit, float Pitch, float Roll, FTransform& Out) const
{
	const FBox B = M->GetBoundingBox();
	const FVector Ext = B.GetSize().ComponentMax(FVector(1.f));
	FVector S(1.f);
	if (Fit == EFit::Native) S = FVector(Size.X > 0.f ? Size.X : 1.f);
	else if (Fit == EFit::Height) S = FVector(Size.Z / Ext.Z);
	else
	{
		float U = 1e9f;
		if (Size.X > 0.f && Size.Y <= 0.f && Size.Z <= 0.f) U = Size.X / FMath::Max(Ext.X, Ext.Y);   // only a length: the longest side on the ground
		else for (int32 a = 0; a < 3; ++a) if (Size[a] > 0.f) U = FMath::Min(U, Size[a] / Ext[a]);
		if (U > 1e8f) U = 1.f;
		S = FVector(U);
		if (Fit == EFit::Stretch) for (int32 a = 0; a < 3; ++a) if (Size[a] > 0.f) S[a] = Size[a] / Ext[a];
	}
	const FRotator R(Pitch, Yaw, Roll);
	const FVector LocalFoot(B.GetCenter().X, B.GetCenter().Y, B.Min.Z);
	Out = FTransform(R, Bottom - R.RotateVector(LocalFoot * S), S);
	return true;
}

bool AStronkieWorldBuilder::AddMeshI(const TCHAR* Path, const FVector& InBottom, const FVector& Size, float Yaw, bool bCollision, EFit Fit, float Pitch, float Roll)
{
	const FVector Bottom = Lift(InBottom);
	UStaticMesh* M = PackMesh(Path);
	if (!M) return false;
	const FString Key = FString::Printf(TEXT("%s_%d_%s"), Path, bCollision ? 1 : 0, *CurrentGroup.ToString());
	UInstancedStaticMeshComponent* ISM = nullptr;
	if (TObjectPtr<UInstancedStaticMeshComponent>* Found = PackBatches.Find(Key)) ISM = Found->Get();
	if (!ISM)
	{
		ISM = NewObject<UInstancedStaticMeshComponent>(this, NAME_None, RF_Transient | RF_TextExportTransient);
		ISM->SetupAttachment(RootComponent);
		ISM->SetMobility(EComponentMobility::Movable);
		ISM->SetStaticMesh(M);
		ISM->SetCanEverAffectNavigation(false);
		if (bCollision) { ISM->SetCollisionProfileName(TEXT("BlockAll")); ISM->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics); }
		else { ISM->SetCollisionProfileName(TEXT("NoCollision")); ISM->SetCollisionEnabled(ECollisionEnabled::NoCollision); }
		ISM->SetCullDistances(0, 60000);
		ISM->RegisterComponent();
		PackBatches.Add(Key, ISM);
		RegisterInGroup(ISM);
	}
	FTransform T;
	FitTransform(M, Bottom, Size, Yaw, Fit, Pitch, Roll, T);
	ISM->AddInstance(T, true);
	++Parts;
	return true;
}

void AStronkieWorldBuilder::AddPath(const TArray<FVector>& Points, float Width, const FLinearColor& Color, float Wobble)
{
	// Catmull-Rom through the points, then discs every ~third of the width: a soft, curved, natural path
	if (Points.Num() < 2) return;
	FRandomStream R(Points.Num() * 131 + (int32)Points[0].X);
	TArray<FVector> P = Points;
	P.Insert(Points[0] * 2.f - Points[1], 0);
	P.Add(Points.Last() * 2.f - Points[Points.Num() - 2]);
	for (int32 i = 1; i + 2 < P.Num(); ++i)
	{
		const FVector P0 = P[i - 1], P1 = P[i], P2 = P[i + 1], P3 = P[i + 2];
		const int32 Steps = FMath::Max(2, FMath::CeilToInt(FVector::Dist2D(P1, P2) / (Width * 0.3f)));
		for (int32 s = 0; s < Steps; ++s)
		{
			const float t = (float)s / Steps, t2 = t * t, t3 = t2 * t;
			const FVector Q = 0.5f * ((2.f * P1) + (-P0 + P2) * t + (2.f * P0 - 5.f * P1 + 4.f * P2 - P3) * t2 + (-P0 + 3.f * P1 - 3.f * P2 + P3) * t3);
			const float W = Width * R.FRandRange(1.f - Wobble, 1.f + Wobble);
			AddShape(EStronkieShape::Cylinder, FVector(Q.X + R.FRandRange(-0.1f, 0.1f) * Width, Q.Y + R.FRandRange(-0.1f, 0.1f) * Width, Q.Z + 1.5f + R.FRandRange(0.f, 2.5f)),
				FVector(W, W * R.FRandRange(0.8f, 1.f), 3.f), FRotator(0.f, R.FRandRange(0.f, 360.f), 0.f), Color, false);
		}
	}
}

UStaticMeshComponent* AStronkieWorldBuilder::AddMesh(const TCHAR* Path, const FVector& InBottom, const FVector& Size, float Yaw, bool bCollision, EFit Fit, float Pitch, float Roll)
{
	const FVector Bottom = Lift(InBottom);
	UStaticMesh* M = PackMesh(Path);
	if (!M) return nullptr;
	const FBox B = M->GetBoundingBox();
	const FVector Ext = B.GetSize().ComponentMax(FVector(1.f));
	FVector S(1.f);
	if (Fit == EFit::Native) S = FVector(Size.X > 0.f ? Size.X : 1.f);
	else if (Fit == EFit::Height) S = FVector(Size.Z / Ext.Z);
	else
	{
		float U = 1e9f;
		if (Size.X > 0.f && Size.Y <= 0.f && Size.Z <= 0.f) U = Size.X / FMath::Max(Ext.X, Ext.Y);   // only a length: the longest side on the ground
		else for (int32 a = 0; a < 3; ++a) if (Size[a] > 0.f) U = FMath::Min(U, Size[a] / Ext[a]);
		if (U > 1e8f) U = 1.f;
		S = FVector(U);
		if (Fit == EFit::Stretch) for (int32 a = 0; a < 3; ++a) if (Size[a] > 0.f) S[a] = Size[a] / Ext[a];
	}
	const FRotator R(Pitch, Yaw, Roll);
	const FVector LocalFoot(B.GetCenter().X, B.GetCenter().Y, B.Min.Z);
	const FVector Loc = Bottom - R.RotateVector(LocalFoot * S);
	UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this, NAME_None, RF_Transient | RF_TextExportTransient);
	C->SetupAttachment(RootComponent);
	C->SetMobility(EComponentMobility::Movable);
	C->SetStaticMesh(M);
	C->SetCanEverAffectNavigation(false);
	if (bCollision) { C->SetCollisionProfileName(TEXT("BlockAll")); C->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics); }
	else { C->SetCollisionProfileName(TEXT("NoCollision")); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); }
	C->RegisterComponent();
	C->SetWorldTransform(FTransform(R, Loc, S));
	RegisterInGroup(C);
	PackComps.Add(C);
	++Parts;
	return C;
}

AActor* AStronkieWorldBuilder::AddBlueprint(const TCHAR* ClassPath, const FVector& InBottom, const FVector& Size, float Yaw)
{
	const FVector Bottom = Lift(InBottom);
	UWorld* W = GetWorld();
	if (!W || !W->IsGameWorld()) return nullptr;   // the editor view shows the placeholder
	FString P(ClassPath);
	if (!P.EndsWith(TEXT("_C"))) P += TEXT(".") + FPaths::GetBaseFilename(P) + TEXT("_C");
	UClass* Cls = LoadClass<AActor>(nullptr, *P, nullptr, LOAD_NoWarn | LOAD_Quiet);
	if (!Cls) { UE_LOG(LogTemp, Warning, TEXT("Stronkie world: blueprint not found (placeholder used): %s"), *P); return nullptr; }
	FActorSpawnParameters SP;
	SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AActor* A = W->SpawnActor<AActor>(Cls, FTransform(FRotator::ZeroRotator, Bottom), SP);
	if (!A) return nullptr;
	// bounds of the meshes only (lights, effects and helpers would make it look huge)
	auto MeshBounds = [A](FVector& Orig, FVector& Ext)
	{
		FBox Box(ForceInit);
		TArray<UStaticMeshComponent*> SMs;
		A->GetComponents<UStaticMeshComponent>(SMs);
		for (UStaticMeshComponent* SC : SMs) if (SC && SC->GetStaticMesh() && SC->IsVisible()) Box += SC->Bounds.GetBox();
		if (!Box.IsValid) { A->GetActorBounds(false, Orig, Ext, true); return; }
		Orig = Box.GetCenter(); Ext = Box.GetExtent();
	};
	FVector O, E;
	MeshBounds(O, E);
	const FVector Sz = (E * 2.f).ComponentMax(FVector(1.f));
	float U = 1e9f;
	for (int32 a = 0; a < 3; ++a) if (Size[a] > 0.f) U = FMath::Min(U, Size[a] / Sz[a]);
	if (U < 1e8f) A->SetActorScale3D(A->GetActorScale3D() * U);
	MeshBounds(O, E);
	A->AddActorWorldOffset(Bottom - FVector(O.X, O.Y, O.Z - E.Z));
	// turn it around its own foot so that its front door (if it has one) faces Yaw
	float DoorYaw = 0.f;
	TArray<UStaticMeshComponent*> Comps;
	A->GetComponents<UStaticMeshComponent>(Comps);
	for (UStaticMeshComponent* SC : Comps)
		if (SC && SC->GetStaticMesh() && SC->GetStaticMesh()->GetName().Contains(TEXT("door")))
		{
			const FVector D = SC->Bounds.Origin - Bottom;
			if (D.SizeSquared2D() > 1.f) { DoorYaw = D.Rotation().Yaw; break; }
		}
	const FQuat Q = FRotator(0.f, Yaw - DoorYaw, 0.f).Quaternion();
	A->SetActorLocationAndRotation(Bottom + Q.RotateVector(A->GetActorLocation() - Bottom), Q);
	// windmill sails and water wheels in a house: they turn
	for (UStaticMeshComponent* SC : Comps)
	{
		const FString N = SC && SC->GetStaticMesh() ? SC->GetStaticMesh()->GetName() : FString();
		if (N.Contains(TEXT("windmill_sail"))) AddSpin(SC, 22.f);
		else if (N.Contains(TEXT("waterwheel")) && !N.Contains(TEXT("construct"))) AddSpin(SC, 35.f);
	}
	PackActors.Add(A);
	GroupOfActor.Add(CurrentGroup);
	return A;
}

int32 AStronkieWorldBuilder::AddTiled(const TCHAR* Path, const FVector& Center, const FVector& Size, float Yaw, bool bCollision)
{
	UStaticMesh* M = PackMesh(Path);
	if (!M) return 0;
	FVector Ext = M->GetBoundingBox().GetSize().ComponentMax(FVector(1.f));
	// the mesh's thin side must follow the box's thin side
	bool bTurn = false;
	if ((Size.X < Size.Y) != (Ext.X < Ext.Y) && FMath::Abs(Size.X - Size.Y) > 1.f && FMath::Abs(Ext.X - Ext.Y) > 1.f) { bTurn = true; Swap(Ext.X, Ext.Y); }
	const int32 NX = FMath::Clamp(FMath::RoundToInt(Size.X / Ext.X), 1, 30);
	const int32 NY = FMath::Clamp(FMath::RoundToInt(Size.Y / Ext.Y), 1, 30);
	const int32 NZ = FMath::Clamp(FMath::RoundToInt(Size.Z / Ext.Z), 1, 10);
	const FVector Cell(Size.X / NX, Size.Y / NY, Size.Z / NZ);
	const FRotator BoxRot(0.f, Yaw, 0.f);
	int32 N = 0;
	for (int32 i = 0; i < NX; ++i)
		for (int32 j = 0; j < NY; ++j)
			for (int32 k = 0; k < NZ && N < 600; ++k)
			{
				const FVector Local(-Size.X / 2 + Cell.X * (i + 0.5f), -Size.Y / 2 + Cell.Y * (j + 0.5f), -Size.Z / 2 + Cell.Z * k);
				const FVector Foot = Center + BoxRot.RotateVector(Local);
				const FVector CellMesh = bTurn ? FVector(Cell.Y, Cell.X, Cell.Z) : Cell;
				if (AddMesh(Path, Foot, CellMesh, Yaw + (bTurn ? 90.f : 0.f), bCollision, EFit::Stretch)) ++N;
			}
	return N;
}

void AStronkieWorldBuilder::SnapSpotToGround(FName Name, float Above)
{
	FTransform* T = Spots.Find(Name);
	UWorld* W = GetWorld();
	if (!T || !W) return;
	const FVector From = T->GetLocation() + FVector(0, 0, 3000.f), To = T->GetLocation() - FVector(0, 0, 3000.f);
	FHitResult Hit;
	FCollisionQueryParams Q(TEXT("StronkieSnap"), true);
	if (W->LineTraceSingleByChannel(Hit, From, To, ECC_WorldStatic, Q))
		T->SetLocation(Hit.ImpactPoint + FVector(0, 0, Above));
}

// ======================================================================= Alive System (world part)

void AStronkieWorldBuilder::AddWater(const FVector& InLoc, float Diameter, const FLinearColor& Color, float Depth)
{
	const FVector Loc = Lift(InLoc);
	UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this, NAME_None, RF_Transient | RF_TextExportTransient);
	C->SetupAttachment(RootComponent);
	C->SetMobility(EComponentMobility::Movable);
	C->SetStaticMesh(Meshes[1]);
	C->SetWorldLocation(Loc);
	C->SetWorldScale3D(FVector(Diameter, Diameter, Depth) / 100.f);
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->SetCastShadow(false);
	UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(BaseMaterial, this);
	M->SetVectorParameterValue(TEXT("Color"), Color);
	C->SetMaterial(0, M);
	C->RegisterComponent();
	C->SetWorldLocation(Loc);
	RegisterInGroup(C);
	AliveComps.Add(C);
	FWater W; W.Comp = C; W.Mat = M; W.Color = Color; W.Loc = Loc; W.Phase = FMath::FRand() * 6.f;
	Waters.Add(W);
	++Parts;
}

void AStronkieWorldBuilder::AddFountainJet(const FVector& InSpout, float PoolRadius, float InPoolZ, const FLinearColor& Color)
{
	const FVector Spout = Lift(InSpout);
	const float PoolZ = InPoolZ + (Spout.Z - InSpout.Z);
	UInstancedStaticMeshComponent* D = NewObject<UInstancedStaticMeshComponent>(this, NAME_None, RF_Transient | RF_TextExportTransient);
	D->SetupAttachment(RootComponent);
	D->SetMobility(EComponentMobility::Movable);
	D->SetStaticMesh(Meshes[2]);
	UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(BaseMaterial, this);
	M->SetVectorParameterValue(TEXT("Color"), Color);
	D->SetMaterial(0, M);
	D->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	D->SetCastShadow(false);
	D->RegisterComponent();
	for (int32 i = 0; i < 60; ++i) D->AddInstance(FTransform(FRotator::ZeroRotator, Spout, FVector(0.08f)), true);
	RegisterInGroup(D);
	FJet J; J.Drops = D; J.Spout = Spout; J.PoolR = PoolRadius; J.PoolZ = PoolZ;
	Jets.Add(J);
}

void AStronkieWorldBuilder::AddZone(FName Kind, const FVector& InCenter, float Radius, float Height)
{
	const FVector Center = Lift(InCenter);
	FStronkieZone Z; Z.Kind = Kind; Z.Center = Center; Z.Extent = FVector(Radius, 0.f, Height); Z.bBox = false;
	Zones.Add(Z);
}

void AStronkieWorldBuilder::AddZoneBox(FName Kind, const FVector& InCenter, const FVector& HalfSize)
{
	const FVector Center = Lift(InCenter);
	FStronkieZone Z; Z.Kind = Kind; Z.Center = Center; Z.Extent = HalfSize; Z.bBox = true;
	Zones.Add(Z);
}

float AStronkieWorldBuilder::ZoneWeight(FName Kind, const FVector& Where) const
{
	float Best = 0.f;
	for (const FStronkieZone& Z : Zones)
	{
		if (Z.Kind != Kind) continue;
		const FVector D = Where - Z.Center;
		if (Z.bBox)
		{
			if (FMath::Abs(D.X) <= Z.Extent.X && FMath::Abs(D.Y) <= Z.Extent.Y && FMath::Abs(D.Z) <= Z.Extent.Z) return 1.f;
			continue;
		}
		if (FMath::Abs(D.Z) > Z.Extent.Z) continue;
		const float R = Z.Extent.X, Dist = D.Size2D();
		if (Dist >= R) continue;
		Best = FMath::Max(Best, FMath::Clamp((R - Dist) / (R * 0.25f), 0.f, 1.f));
	}
	return Best;
}

void AStronkieWorldBuilder::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (GetWorld() && GetWorld()->IsGameWorld()) TickSpinsAndStreams(FMath::Min(DeltaTime, 0.1f));
	UWorld* W = GetWorld();
	if (!W || !W->IsGameWorld()) return;
	AliveTime += DeltaTime;
	const float T = AliveTime;
	const APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0);
	const FVector PP = PlayerPawn ? PlayerPawn->GetActorLocation() : FVector(1e9f);

	// --- wind: grass, flowers, leaves sway (30 times a second); things bend away from the player
	SwayAccum += DeltaTime;
	if (SwayAccum >= 1.f / 30.f)
	{
		SwayAccum = 0.f;
		const float Wind = 0.7f + 0.3f * FMath::Sin(T * 0.21f) + 0.18f * FMath::Sin(T * 0.73f + 1.3f);
		for (FSwayBatch& SB : SwayBatches)
		{
			UInstancedStaticMeshComponent* ISM = SB.ISM.Get();
			if (!ISM || !ISM->IsVisible() || SB.Base.Num() == 0) continue;
			for (int32 i = 0; i < SB.Base.Num(); ++i)
			{
				const float Ph = SB.Phase[i];
				float Roll = SB.Degrees * Wind * (FMath::Sin(T * 1.7f + Ph) + 0.35f * FMath::Sin(T * 3.3f + Ph * 1.9f));
				float Pitch = SB.Degrees * 0.45f * Wind * FMath::Sin(T * 1.3f + Ph * 1.4f);
				const FVector Away = SB.Pivot[i] - PP;
				const float D2 = Away.SizeSquared2D();
				if (D2 < 180.f * 180.f)
				{
					// the player brushes past: bend away
					const float Push = (1.f - FMath::Sqrt(D2) / 180.f) * 22.f;
					const FVector Dir = Away.GetSafeNormal2D();
					Roll += Dir.Y * Push; Pitch -= Dir.X * Push;
				}
				const FQuat Q = FRotator(Pitch, 0.f, Roll).Quaternion();
				const FTransform& B = SB.Base[i];
				FTransform& N = SB.Now[i];
				N.SetRotation(Q * B.GetRotation());
				N.SetLocation(SB.Pivot[i] + Q.RotateVector(B.GetLocation() - SB.Pivot[i]));
			}
			ISM->BatchUpdateInstancesTransforms(0, SB.Now, true, true, true);
		}
	}

	// --- lights: lanterns flicker, crystals pulse
	for (FAliveLight& L : AliveLights)
	{
		UPointLightComponent* Light = L.Light.Get();
		if (!Light || !Light->IsVisible()) continue;
		float F = 1.f;
		if (L.Kind == 1) F = 0.86f + 0.09f * FMath::Sin(T * 13.f + L.Phase) + 0.05f * FMath::Sin(T * 23.f + L.Phase * 2.f) + 0.04f * FMath::Sin(T * 3.1f + L.Phase);
		else F = 0.7f + 0.3f * FMath::Sin(T * 1.25f + L.Phase);
		Light->SetIntensity(L.Base * F);
	}
	for (FPulseMat& PM : PulseMats)
		if (UMaterialInstanceDynamic* M = PM.Mat.Get())
			M->SetScalarParameterValue(TEXT("Glow"), PM.Glow * (1.f + PM.Pulse * FMath::Sin(T * 1.25f + PM.Phase)));

	// --- water shimmers and moves a little
	for (FWater& Wa : Waters)
	{
		UStaticMeshComponent* C = Wa.Comp.Get();
		if (!C || !C->IsVisible()) continue;
		const float S = 0.5f + 0.5f * FMath::Sin(T * 2.2f + Wa.Phase) * FMath::Sin(T * 0.9f + Wa.Phase * 0.5f);
		if (UMaterialInstanceDynamic* M = Wa.Mat.Get())
			M->SetVectorParameterValue(TEXT("Color"), FMath::Lerp(Wa.Color, Wa.Color * 1.45f + FLinearColor(0.06f, 0.08f, 0.1f), S));
		C->SetWorldLocation(Wa.Loc + FVector(0, 0, 0.8f * FMath::Sin(T * 1.6f + Wa.Phase)));
	}

	// --- fountain jets: drops arc out of the spout and fall into the pool, ripples spread
	for (FJet& J : Jets)
	{
		UInstancedStaticMeshComponent* D = J.Drops.Get();
		if (!D || !D->IsVisible()) continue;
		TArray<FTransform> Out;
		Out.SetNum(D->GetInstanceCount());
		const int32 NDrops = FMath::Min(36, Out.Num());
		for (int32 i = 0; i < Out.Num(); ++i)
		{
			if (i < NDrops)
			{
				const float Life = 1.15f, Age = FMath::Fmod(T + i * (Life / NDrops) * 1.7f, Life) ;
				const float Ang = i * 2.399963f;   // golden angle: drops all around
				const float Speed = J.PoolR * 0.62f / Life;
				const FVector Dir(FMath::Cos(Ang), FMath::Sin(Ang), 0.f);
				const float Up = 260.f, G = 2.f * (Up * Life + (J.Spout.Z - J.PoolZ)) / (Life * Life);
				const FVector P = J.Spout + Dir * Speed * Age + FVector(0, 0, Up * Age - 0.5f * G * Age * Age);
				Out[i] = FTransform(FRotator::ZeroRotator, P, FVector(0.055f, 0.055f, 0.09f));
			}
			else
			{
				// ripple rings: sparkles in a circle that grow and sink away
				const int32 k = i - NDrops, Ring = k / 12, Dot = k % 12;
				const float Age = FMath::Fmod(T * 0.6f + Ring * 0.5f, 1.f);
				const float R = J.PoolR * (0.25f + 0.6f * Age);
				const float A = Dot * PI / 6.f + Ring;
				const FVector P(J.Spout.X + FMath::Cos(A) * R, J.Spout.Y + FMath::Sin(A) * R, J.PoolZ + 1.f - 3.f * Age);
				Out[i] = FTransform(FRotator::ZeroRotator, P, FVector(0.09f * (1.f - Age), 0.09f * (1.f - Age), 0.015f));
			}
		}
		D->BatchUpdateInstancesTransforms(0, Out, true, true, true);
	}
}

void AStronkieWorldBuilder::AddInvisibleWall(FVector Location, FVector Size, FRotator Rotation)
{
	Location = Lift(Location);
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
		BeginSway(1.5f);
		AddCone(At + FVector(0, 0, 300 * S), 300 * S, 340 * S, Leaf, false);
		AddCone(At + FVector(0, 0, 470 * S), 210 * S, 260 * S, Leaf * 1.1f, false);
		EndSway();
	}
	else
	{
		AddCylinder(At + FVector(0, 0, 150 * S), 50 * S, 300 * S, Bark);
		BeginSway(2.f);
		AddSphere(At + FVector(0, 0, 360 * S), FVector(330, 330, 280) * S, Leaf, false);
		AddSphere(At + FVector(30, -20, 500 * S), FVector(220, 220, 190) * S, Leaf * 1.12f, false);
		EndSway();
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
	// Alive System zones for the test village: leaves, butterflies by day, fireflies at night
	AddZone(StronkieZone::Leaves, FVector::ZeroVector, 7000.f);
	AddZone(StronkieZone::Butterflies, FVector::ZeroVector, 5000.f);
	AddZone(StronkieZone::Fireflies, FVector::ZeroVector, 6000.f);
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
