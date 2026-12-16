// Stronkie Soft Unreal Kit - Alive System. See StronkieAlive.h
#include "World/StronkieAlive.h"
#include "World/StronkieWorld.h"
#include "Core/StronkieSubsystem.h"
#include "Audio/StronkieAudio.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Camera/PlayerCameraManager.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	FVector RandIn2D(float R) { const float A = FMath::FRand() * 2.f * PI, D = R * FMath::Sqrt(FMath::FRand()); return FVector(FMath::Cos(A) * D, FMath::Sin(A) * D, 0.f); }
}

AStronkieAlive::AStronkieAlive()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cyl(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sph(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cone(TEXT("/Engine/BasicShapes/Cone.Cone"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> M(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	Meshes = { Cube.Object, Cyl.Object, Sph.Object, Cone.Object };
	BaseMat = M.Object;
}

UInstancedStaticMeshComponent* AStronkieAlive::MakeISM(int32 Shape, const FLinearColor& Color, bool bGlow, float Glow, bool bShadow)
{
	UInstancedStaticMeshComponent* I = NewObject<UInstancedStaticMeshComponent>(this, NAME_None, RF_Transient);
	I->SetupAttachment(RootComponent);
	I->SetMobility(EComponentMobility::Movable);
	I->SetStaticMesh(Meshes[Shape]);
	const bool bUseGlow = bGlow && GlowMat;
	UMaterialInstanceDynamic* MI = UMaterialInstanceDynamic::Create(bUseGlow ? GlowMat.Get() : BaseMat.Get(), this);
	MI->SetVectorParameterValue(TEXT("Color"), Color);
	if (bUseGlow) MI->SetScalarParameterValue(TEXT("Glow"), Glow);
	I->SetMaterial(0, MI);
	I->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	I->SetCanEverAffectNavigation(false);
	I->SetCastShadow(bShadow);
	I->RegisterComponent();
	return I;
}

UStaticMeshComponent* AStronkieAlive::MakePart(USceneComponent* Parent, int32 Shape, const FVector& Loc, const FVector& Size, const FLinearColor& Color)
{
	UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this, NAME_None, RF_Transient);
	C->SetupAttachment(Parent);
	C->SetMobility(EComponentMobility::Movable);
	C->SetStaticMesh(Meshes[Shape]);
	C->SetRelativeLocation(Loc);
	C->SetRelativeScale3D(Size / 100.f);
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->SetCastShadow(false);
	UMaterialInstanceDynamic* MI = UMaterialInstanceDynamic::Create(BaseMat, this);
	MI->SetVectorParameterValue(TEXT("Color"), Color);
	C->SetMaterial(0, MI);
	C->RegisterComponent();
	return C;
}

void AStronkieAlive::BeginPlay()
{
	Super::BeginPlay();
	GlowMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/StronkieKit/M_StronkieGlow.M_StronkieGlow"));
	for (TActorIterator<AStronkieSky> It(GetWorld()); It; ++It) { Sky = *It; break; }

	// clouds: soft white puffs high up, they drift and their shadows move over the land
	Clouds = MakeISM(2, FLinearColor(0.95f, 0.95f, 0.97f), false, 0.f, true);
	CloudMat = Cast<UMaterialInstanceDynamic>(Clouds->GetMaterial(0));
	for (int32 c = 0; c < 16; ++c)
	{
		FCloud Cl;
		Cl.Base = FVector(FMath::FRandRange(-24000.f, 24000.f), FMath::FRandRange(-24000.f, 24000.f), FMath::FRandRange(8500.f, 11500.f));
		const int32 N = FMath::RandRange(4, 7);
		for (int32 p = 0; p < N; ++p) Cl.Puffs.Add(FVector(FMath::FRandRange(-900.f, 900.f), FMath::FRandRange(-500.f, 500.f), FMath::FRandRange(-120.f, 160.f)));
		for (int32 p = 0; p < N; ++p) Clouds->AddInstance(FTransform(FRotator::ZeroRotator, Cl.Base, FVector(FMath::FRandRange(9.f, 16.f), FMath::FRandRange(7.f, 12.f), FMath::FRandRange(3.f, 5.f))), true);
		CloudData.Add(Cl);
	}
	if (!bClouds) Clouds->SetVisibility(false);

	// stars (night)
	Stars = MakeISM(2, FLinearColor(1.f, 0.97f, 0.9f), true, 6.f);
	for (int32 i = 0; i < 420; ++i)
	{
		FVector D = FMath::VRand(); D.Z = FMath::Abs(D.Z) * 0.85f + 0.12f; D.Normalize();
		StarDirs.Add(D); StarPhase.Add(FMath::FRand() * 20.f);
		Stars->AddInstance(FTransform(FRotator::ZeroRotator, D * 60000.f, FVector(0.f)), true);
	}
	Stars->SetVisibility(false);

	// falling leaves in three autumn colours, snow
	const FLinearColor LeafCols[3] = { FLinearColor(0.85f, 0.45f, 0.08f), FLinearColor(0.9f, 0.75f, 0.15f), FLinearColor(0.55f, 0.25f, 0.6f) };
	for (int32 s = 0; s < 3; ++s)
	{
		UInstancedStaticMeshComponent* L = MakeISM(0, LeafCols[s], false);
		for (int32 i = 0; i < 22; ++i) { L->AddInstance(FTransform(FRotator::ZeroRotator, FVector(0, 0, -100000), FVector(0.f)), true); Leaves.AddDefaulted(); }
		LeafSets.Add(L);
	}
	Snow = MakeISM(2, FLinearColor(0.97f, 0.98f, 1.f), false);
	for (int32 i = 0; i < 280; ++i) { Snow->AddInstance(FTransform(FRotator::ZeroRotator, FVector(0, 0, -100000), FVector(0.f)), true); Flakes.AddDefaulted(); }

	// birds: dark body + two wings that flap
	for (int32 b = 0; b < 7; ++b)
	{
		USceneComponent* Pivot = NewObject<USceneComponent>(this, NAME_None, RF_Transient);
		Pivot->SetupAttachment(RootComponent);
		Pivot->SetMobility(EComponentMobility::Movable);
		Pivot->RegisterComponent();
		const FLinearColor Ink(0.06f, 0.06f, 0.08f);
		MakePart(Pivot, 2, FVector::ZeroVector, FVector(46, 16, 14), Ink);
		MakePart(Pivot, 0, FVector(26, 0, 0), FVector(10, 5, 4), FLinearColor(0.85f, 0.6f, 0.1f));   // beak
		for (int32 s = -1; s <= 1; s += 2)
		{
			UStaticMeshComponent* W = MakePart(Pivot, 0, FVector(0, s * 26.f, 0), FVector(22, 48, 2), Ink);
			BirdWings.Add(W);
		}
		Pivot->SetVisibility(false, true);
		Birds.Add(Pivot);
		FBird BD; BD.Offset = FVector(-b * 160.f - FMath::FRand() * 60.f, (b % 2 ? 1 : -1) * (b * 90.f), FMath::FRandRange(-80.f, 80.f)); BD.Phase = FMath::FRand() * 6.f;
		BirdData.Add(BD);
	}

	// butterflies: a thin dark body, two antennae, and on each side a hinged wing of two rounded lobes
	// (fore wing + hind wing) that flap; white, yellow, purple, orange, a pale blue one
	const FLinearColor FlyCols[5] = { FLinearColor(1.f, 0.97f, 0.92f), FLinearColor(1.f, 0.84f, 0.15f), FLinearColor(0.62f, 0.38f, 0.92f), FLinearColor(0.98f, 0.5f, 0.1f), FLinearColor(0.55f, 0.75f, 1.f) };
	for (int32 f = 0; f < 14; ++f)
	{
		USceneComponent* Pivot = NewObject<USceneComponent>(this, NAME_None, RF_Transient);
		Pivot->SetupAttachment(RootComponent);
		Pivot->SetMobility(EComponentMobility::Movable);
		Pivot->RegisterComponent();
		const FLinearColor Body(0.07f, 0.05f, 0.04f), Col = FlyCols[f % 5], Edge = Col * 0.55f;
		MakePart(Pivot, 2, FVector::ZeroVector, FVector(7.f, 1.6f, 1.6f), Body);                       // body
		MakePart(Pivot, 2, FVector(3.6f, 0, 0.2f), FVector(1.8f, 1.8f, 1.8f), Body);                   // head
		for (int32 s = -1; s <= 1; s += 2)
		{
			MakePart(Pivot, 1, FVector(5.2f, s * 0.9f, 1.4f), FVector(0.25f, 0.25f, 3.2f), Body)->SetRelativeRotation(FRotator(-55.f, 0.f, s * 18.f));   // antenna
			USceneComponent* Hinge = NewObject<USceneComponent>(this, NAME_None, RF_Transient);
			Hinge->SetupAttachment(Pivot);
			Hinge->SetMobility(EComponentMobility::Movable);
			Hinge->SetRelativeLocation(FVector(0.5f, s * 0.6f, 0.4f));
			Hinge->RegisterComponent();
			MakePart(Hinge, 2, FVector(1.5f, s * 3.2f, 0), FVector(5.2f, 6.f, 0.25f), Col)->SetRelativeRotation(FRotator(0.f, s * -22.f, 0.f));   // fore wing
			MakePart(Hinge, 2, FVector(1.6f, s * 4.6f, 0.05f), FVector(2.2f, 2.f, 0.2f), Edge);                                                    // wing spot
			MakePart(Hinge, 2, FVector(-1.8f, s * 2.4f, -0.05f), FVector(3.8f, 4.2f, 0.25f), Col)->SetRelativeRotation(FRotator(0.f, s * 25.f, 0.f)); // hind wing
			FlyWings.Add(Hinge);
		}
		Pivot->SetRelativeScale3D(FVector(1.8f));   // wingspan about 20 cm: small, but you see them
		Pivot->SetVisibility(false, true);
		Flies.Add(Pivot);
		FFly F; F.Phase = FMath::FRand() * 6.f; FlyData.Add(F);
	}

	// fireflies: glowing dots, a few carry a real little light
	FireflyDots = MakeISM(2, FLinearColor(1.f, 0.9f, 0.35f), true, 8.f);
	for (int32 i = 0; i < 26; ++i) { FireflyDots->AddInstance(FTransform(FRotator::ZeroRotator, FVector(0, 0, -100000), FVector(0.f)), true); FFly F; F.Phase = FMath::FRand() * 20.f; Firefly.Add(F); }
	for (int32 i = 0; i < 6; ++i)
	{
		UPointLightComponent* L = NewObject<UPointLightComponent>(this, NAME_None, RF_Transient);
		L->SetupAttachment(RootComponent);
		L->SetMobility(EComponentMobility::Movable);
		L->SetIntensityUnits(ELightUnits::Candelas);
		L->SetIntensity(0.f);
		L->SetLightColor(FLinearColor(1.f, 0.85f, 0.35f));
		L->SetAttenuationRadius(260.f);
		L->SetCastShadows(false);
		L->RegisterComponent();
		FireflyLights.Add(L);
	}
	FireflyDots->SetVisibility(false);

	// ambience loops (all start silent, faded in where they belong)
	if (bAmbience)
		if (UStronkieSubsystem* K = UStronkieSubsystem::Get(this))
			for (const TCHAR* Name : { TEXT("amb_birds"), TEXT("amb_wind"), TEXT("amb_night"), TEXT("amb_water"), TEXT("amb_cave"), TEXT("amb_room"), TEXT("amb_snow") })
			{
				Loops.Add(Name, K->GetAudio()->PlayLoop(Name, 0.f));
				LoopVol.Add(Name, 0.f);
			}
}

void AStronkieAlive::EndPlay(const EEndPlayReason::Type Reason)
{
	if (UStronkieSubsystem* K = UStronkieSubsystem::Get(this))
		for (const auto& L : Loops) K->GetAudio()->StopSound(L.Value);
	Loops.Reset();
	Super::EndPlay(Reason);
}

bool AStronkieAlive::IsNight() const
{
	return Sky && Sky->IsNight();
}

float AStronkieAlive::Zone(const TCHAR* Kind, const FVector& Where) const
{
	return Scene ? Scene->ZoneWeight(FName(Kind), Where) : 0.f;
}

void AStronkieAlive::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	const float Dt = FMath::Min(DeltaTime, 0.1f);
	Time += Dt;
	APawn* Pawn = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!Pawn) return;
	const FVector P = Pawn->GetActorLocation();
	const float FeetZ = P.Z - 90.f;
	const bool bNight = IsNight();
	const float Inside = FMath::Max(Zone(StronkieZone::Indoor, P), Zone(StronkieZone::Cave, P));
	const bool bOutdoor = Inside < 0.5f;

	if (bClouds) TickClouds(Time, P, bNight);
	TickStars(Time, P, bStars && bNight && bOutdoor);
	TickBirds(Dt, P, bBirds && bOutdoor && !bNight && Zone(StronkieZone::Snow, P) < 0.5f);
	if (bCritters)
	{
		TickLeaves(Dt, P, FeetZ, bOutdoor ? Zone(StronkieZone::Leaves, P) : 0.f, bOutdoor ? Zone(StronkieZone::Snow, P) : 0.f);
		TickButterflies(Dt, P, FeetZ, bOutdoor && !bNight && Zone(StronkieZone::Butterflies, P) > 0.f);
		TickAnimals(Dt, P);
		TickFireflies(Dt, P, FeetZ, bOutdoor && bNight && Zone(StronkieZone::Fireflies, P) > 0.f);
	}
	TickSound(Dt, P, bNight);

	// footsteps
	ACharacter* Ch = Cast<ACharacter>(Pawn);
	if (bFootsteps && Ch && Ch->GetCharacterMovement() && Ch->GetCharacterMovement()->IsMovingOnGround())
	{
		const float Speed = Ch->GetVelocity().Size2D();
		if (Speed > 60.f)
		{
			StepTimer -= Dt;
			if (StepTimer <= 0.f)
			{
				StepTimer = FMath::Clamp(150.f / Speed, 0.26f, 0.6f);
				const TCHAR* Kind = TEXT("grass");
				if (Zone(StronkieZone::Snow, P) > 0.5f) Kind = TEXT("snow");
				else if (Zone(StronkieZone::Wood, P) > 0.5f) Kind = TEXT("wood");
				else if (Zone(StronkieZone::Stone, P) > 0.5f || Zone(StronkieZone::Cave, P) > 0.5f) Kind = TEXT("stone");
				else if (Zone(StronkieZone::Indoor, P) > 0.5f) Kind = TEXT("wood");
				if (UStronkieSubsystem* K = UStronkieSubsystem::Get(this))
					K->GetAudio()->PlaySfx(FString::Printf(TEXT("step_%s%d"), Kind, FMath::RandRange(1, 3)), 0.32f, 0.f, FMath::FRandRange(0.9f, 1.1f));
			}
		}
		else StepTimer = 0.05f;
	}
}

void AStronkieAlive::TickClouds(float T, const FVector& P, bool bNight)
{
	// the clouds drift with the wind; the field wraps around the player so there are always clouds
	TArray<FTransform> Out;
	const int32 N = Clouds->GetInstanceCount();
	Out.Reserve(N);
	int32 k = 0;
	for (const FCloud& Cl : CloudData)
	{
		FVector C = Cl.Base + FVector(T * 140.f, T * 45.f, 0.f);
		C.X = P.X + FMath::Fmod(FMath::Fmod(C.X - P.X + 26000.f, 52000.f) + 52000.f, 52000.f) - 26000.f;
		C.Y = P.Y + FMath::Fmod(FMath::Fmod(C.Y - P.Y + 26000.f, 52000.f) + 52000.f, 52000.f) - 26000.f;
		for (const FVector& Off : Cl.Puffs)
		{
			if (k >= N) break;
			FTransform Tr;
			Clouds->GetInstanceTransform(k, Tr, true);
			Tr.SetLocation(C + Off + FVector(0, 0, 40.f * FMath::Sin(T * 0.2f + k)));
			Out.Add(Tr);
			++k;
		}
	}
	if (Out.Num() == N) Clouds->BatchUpdateInstancesTransforms(0, Out, true, true, true);
	if (CloudMat) CloudMat->SetVectorParameterValue(TEXT("Color"), bNight ? FLinearColor(0.18f, 0.2f, 0.28f) : FLinearColor(0.95f, 0.95f, 0.97f));
}

void AStronkieAlive::TickStars(float T, const FVector& P, bool bShow)
{
	if (bShow != bStarsShown) { Stars->SetVisibility(bShow); bStarsShown = bShow; }
	if (!bShow) return;
	TArray<FTransform> Out;
	Out.SetNum(StarDirs.Num());
	for (int32 i = 0; i < StarDirs.Num(); ++i)
	{
		const float Tw = 0.6f + 0.4f * FMath::Sin(T * (1.3f + (i % 7) * 0.4f) + StarPhase[i]);   // twinkle
		const float S = (i % 11 == 0 ? 2.6f : 1.4f) * Tw;
		Out[i] = FTransform(FRotator::ZeroRotator, FVector(P.X, P.Y, 0.f) + StarDirs[i] * 60000.f, FVector(S));
	}
	Stars->BatchUpdateInstancesTransforms(0, Out, true, true, true);
}

void AStronkieAlive::TickBirds(float Dt, const FVector& P, bool bShow)
{
	UStronkieSubsystem* K = UStronkieSubsystem::Get(this);
	if (FlockTime < 0.f)
	{
		NextFlock -= Dt;
		if (NextFlock > 0.f || !bShow) return;
		// a new flock crosses the sky
		NextFlock = FMath::FRandRange(20.f, 40.f);
		FlockSize = FMath::RandRange(3, Birds.Num());
		const float Yaw = FMath::FRand() * 360.f;
		FlockDir = FRotator(0.f, Yaw, 0.f).Vector();
		const FVector Side = FRotator(0.f, Yaw + 90.f, 0.f).Vector();
		FlockFrom = P - FlockDir * 7000.f + Side * FMath::FRandRange(-2200.f, 2200.f);
		FlockFrom.Z = P.Z + FMath::FRandRange(1400.f, 2400.f);
		FlockDur = 14000.f / 950.f;
		FlockTime = 0.f;
		for (int32 b = 0; b < Birds.Num(); ++b) Birds[b]->SetVisibility(b < FlockSize, true);
		if (K) K->GetAudio()->PlaySfx(FString::Printf(TEXT("bird_call%d"), FMath::RandRange(1, 3)), 0.28f, FMath::FRandRange(-0.6f, 0.6f));
	}
	FlockTime += Dt;
	const float A = FlockTime / FlockDur;
	if (A >= 1.f)
	{
		FlockTime = -1.f;
		for (USceneComponent* B : Birds) B->SetVisibility(false, true);
		return;
	}
	if (K && FMath::Abs(A - 0.45f) < Dt / FlockDur) K->GetAudio()->PlaySfx(FString::Printf(TEXT("bird_call%d"), FMath::RandRange(1, 3)), 0.4f, 0.f, FMath::FRandRange(0.9f, 1.15f));
	const FVector Lead = FlockFrom + FlockDir * 14000.f * A;
	const FRotator R = FlockDir.Rotation();
	for (int32 b = 0; b < FlockSize && b < Birds.Num(); ++b)
	{
		const FBird& BD = BirdData[b];
		const FVector Pos = Lead + R.RotateVector(BD.Offset) + FVector(0, 0, 60.f * FMath::Sin(FlockTime * 0.8f + BD.Phase));
		Birds[b]->SetWorldLocationAndRotation(Pos, R);
		const float Flap = 38.f * FMath::Sin(FlockTime * 11.f + BD.Phase) * (FMath::Fmod(FlockTime + BD.Phase, 3.f) < 2.f ? 1.f : 0.15f);   // flap, glide
		BirdWings[b * 2]->SetRelativeRotation(FRotator(0.f, 0.f, -Flap));
		BirdWings[b * 2 + 1]->SetRelativeRotation(FRotator(0.f, 0.f, Flap));
	}
}

void AStronkieAlive::TickLeaves(float Dt, const FVector& P, float FeetZ, float LeafW, float SnowW)
{
	// leaves
	const bool bLeaves = LeafW > 0.f;
	int32 Idx = 0;
	for (int32 s = 0; s < LeafSets.Num(); ++s)
	{
		UInstancedStaticMeshComponent* L = LeafSets[s];
		const int32 N = L->GetInstanceCount();
		TArray<FTransform> Out; Out.SetNum(N);
		for (int32 i = 0; i < N; ++i, ++Idx)
		{
			FLeaf& Lf = Leaves[Idx];
			if (!Lf.bLive || FVector::Dist2D(Lf.Pos, P) > 2400.f)
			{
				if (!bLeaves || FMath::FRand() > LeafW) { Out[i] = FTransform(FRotator::ZeroRotator, FVector(0, 0, -100000), FVector(0.f)); Lf.bLive = false; continue; }
				Lf.Pos = P + RandIn2D(1800.f); Lf.Pos.Z = FeetZ + FMath::FRandRange(250.f, 1100.f);
				Lf.Fall = FMath::FRandRange(45.f, 85.f); Lf.Phase = FMath::FRand() * 6.f; Lf.Rest = 0.f; Lf.bLive = true;
			}
			if (Lf.Pos.Z > FeetZ + 2.f)
			{
				Lf.Phase += Dt;
				Lf.Pos += FVector(30.f + 40.f * FMath::Sin(Lf.Phase * 1.6f), 22.f * FMath::Cos(Lf.Phase * 1.2f), -Lf.Fall) * Dt;
				Lf.Spin += Dt * 160.f;
			}
			else
			{
				Lf.Rest += Dt;   // lies on the ground for a moment
				if (Lf.Rest > 3.f) Lf.bLive = false;
			}
			const bool bDown = Lf.Pos.Z <= FeetZ + 2.f;
			Out[i] = FTransform(bDown ? FRotator(0.f, Lf.Spin, 0.f) : FRotator(35.f * FMath::Sin(Lf.Phase * 2.f), Lf.Spin, 40.f * FMath::Cos(Lf.Phase * 1.7f)), Lf.Pos, FVector(0.12f, 0.08f, 0.006f));
		}
		L->BatchUpdateInstancesTransforms(0, Out, true, true, true);
	}

	// snow
	const int32 NS = Snow->GetInstanceCount();
	TArray<FTransform> SOut; SOut.SetNum(NS);
	for (int32 i = 0; i < NS; ++i)
	{
		FLeaf& F = Flakes[i];
		if (!F.bLive || F.Pos.Z < FeetZ - 20.f || FVector::Dist2D(F.Pos, P) > 2600.f)
		{
			if (SnowW <= 0.f || FMath::FRand() > SnowW) { SOut[i] = FTransform(FRotator::ZeroRotator, FVector(0, 0, -100000), FVector(0.f)); F.bLive = false; continue; }
			F.Pos = P + RandIn2D(2200.f); F.Pos.Z = FeetZ + FMath::FRandRange(100.f, 1500.f);
			F.Fall = FMath::FRandRange(110.f, 190.f); F.Phase = FMath::FRand() * 6.f; F.bLive = true;
		}
		F.Phase += Dt;
		F.Pos += FVector(55.f + 30.f * FMath::Sin(F.Phase * 1.3f), 20.f * FMath::Sin(F.Phase * 0.9f), -F.Fall) * Dt;
		SOut[i] = FTransform(FRotator::ZeroRotator, F.Pos, FVector(0.035f));
	}
	Snow->BatchUpdateInstancesTransforms(0, SOut, true, true, true);
}

void AStronkieAlive::TickButterflies(float Dt, const FVector& P, float FeetZ, bool bShow)
{
	// they flutter in slow loops over the flowers, sometimes land on one, sit with slowly opening wings,
	// then fly on - and they never fly into the camera
	FVector Cam = P;
	if (APlayerCameraManager* CM = UGameplayStatics::GetPlayerCameraManager(this, 0)) Cam = CM->GetCameraLocation();
	const TArray<FVector>* Flowers = Scene ? &Scene->FlowerPoints : nullptr;
	for (int32 f = 0; f < Flies.Num(); ++f)
	{
		USceneComponent* B = Flies[f];
		FFly& F = FlyData[f];
		if (!bShow) { if (B->IsVisible()) B->SetVisibility(false, true); F.Retarget = 0.f; continue; }
		if (!B->IsVisible() || FVector::Dist2D(F.Pos, P) > 2000.f)
		{
			F.Pos = P + RandIn2D(1300.f); F.Pos.Z = FeetZ + FMath::FRandRange(50.f, 170.f);
			if (FVector::Dist2D(F.Pos, P) < 400.f) F.Pos += (F.Pos - P).GetSafeNormal2D() * 400.f;
			F.Target = F.Pos; F.Retarget = 0.f; F.Sit = 0.f;
			B->SetVisibility(true, true);
		}
		F.Phase += Dt;
		float Flap;
		if (F.Sit > 0.f)
		{
			// resting on a flower: wings open and close slowly
			F.Sit -= Dt;
			Flap = 8.f + 32.f * (0.5f + 0.5f * FMath::Sin(F.Phase * 2.2f));
			if (F.Sit <= 0.f) { F.Retarget = 0.f; F.bFlower = false; }
		}
		else
		{
			F.Retarget -= Dt;
			if (F.Retarget <= 0.f || FVector::Dist(F.Pos, F.Target) < 14.f)
			{
				if (F.bFlower && FVector::Dist(F.Pos, F.Target) < 14.f) { F.Sit = FMath::FRandRange(2.f, 5.f); F.Pos = F.Target; }
				else
				{
					F.bFlower = false;
					if (Flowers && Flowers->Num() > 0 && FMath::FRand() < 0.4f)
					{
						// pick a flower close by
						for (int32 Try = 0; Try < 6 && !F.bFlower; ++Try)
						{
							const FVector& Fl = (*Flowers)[FMath::RandRange(0, Flowers->Num() - 1)];
							if (FVector::Dist2D(Fl, F.Pos) < 900.f && FVector::Dist2D(Fl, P) > 250.f) { F.Target = Fl; F.bFlower = true; }
						}
					}
					if (!F.bFlower) { F.Target = F.Pos + RandIn2D(700.f); F.Target.Z = FeetZ + FMath::FRandRange(40.f, 190.f); }
					F.Retarget = FMath::FRandRange(3.f, 7.f);
				}
			}
			if (F.Sit <= 0.f)
			{
				FVector Dir = (F.Target - F.Pos).GetSafeNormal();
				// gentle loops on the way
				const FVector Loop(FMath::Sin(F.Phase * 1.7f) * 45.f, FMath::Cos(F.Phase * 1.3f) * 45.f, FMath::Sin(F.Phase * 4.f) * 25.f);
				FVector Vel = Dir * 85.f + Loop;
				// never into the camera (or the player's face)
				const float CamD = FVector::Dist(F.Pos, Cam);
				if (CamD < 220.f) { Vel += (F.Pos - Cam).GetSafeNormal() * (220.f - CamD) * 4.f; F.Retarget = FMath::Min(F.Retarget, 0.3f); }
				F.Pos += Vel * Dt;
				B->SetWorldRotation(FRotator(0.f, FMath::FixedTurn(B->GetComponentRotation().Yaw, Vel.Rotation().Yaw, 240.f * Dt), 0.f));
			}
			Flap = 15.f + 55.f * (0.5f + 0.5f * FMath::Sin(F.Phase * 16.f));
		}
		B->SetWorldLocation(F.Pos);
		FlyWings[f * 2]->SetRelativeRotation(FRotator(0.f, 0.f, -Flap));
		FlyWings[f * 2 + 1]->SetRelativeRotation(FRotator(0.f, 0.f, Flap));
	}
}

bool AStronkieAlive::GroundZ(const FVector& At, float& OutZ) const
{
	FHitResult Hit;
	FCollisionObjectQueryParams Obj(ECC_WorldStatic);
	FCollisionQueryParams Q(TEXT("AliveGround"), false, this);
	if (!GetWorld()->LineTraceSingleByObjectType(Hit, At + FVector(0, 0, 400.f), At - FVector(0, 0, 800.f), Obj, Q)) return false;
	OutZ = Hit.ImpactPoint.Z;
	return true;
}

void AStronkieAlive::BuildAnimals()
{
	bAnimalsBuilt = true;
	if (!Scene) return;
	for (int32 i = 0; i < Scene->AnimalHomes.Num(); ++i)
	{
		FAnimal A;
		A.Kind = (i % 3 == 2) ? 1 : 0;   // two chickens, then a rabbit ...
		A.Home = A.Pos = A.Target = Scene->AnimalHomes[i];
		A.Phase = FMath::FRand() * 10.f;
		A.Wait = FMath::FRandRange(0.5f, 3.f);
		auto Pivot = [this](USceneComponent* Parent, const FVector& Loc) -> USceneComponent*
		{
			USceneComponent* C = NewObject<USceneComponent>(this, NAME_None, RF_Transient);
			C->SetupAttachment(Parent);
			C->SetMobility(EComponentMobility::Movable);
			C->SetRelativeLocation(Loc);
			C->RegisterComponent();
			AnimalParts.Add(C);
			return C;
		};
		A.Root = Pivot(RootComponent, FVector::ZeroVector);
		if (A.Kind == 0)
		{
			// chicken: round body, tail, head with beak, red comb and wattle, two orange legs that step
			const FLinearColor Feather = (i % 2) ? FLinearColor(0.95f, 0.93f, 0.88f) : FLinearColor(0.55f, 0.3f, 0.12f);
			const FLinearColor Red(0.85f, 0.08f, 0.05f), Orange(0.95f, 0.55f, 0.1f);
			MakePart(A.Root, 2, FVector(0, 0, 30), FVector(36, 26, 28), Feather);
			MakePart(A.Root, 2, FVector(-17, 0, 40), FVector(14, 10, 22), Feather * 0.9f)->SetRelativeRotation(FRotator(-35.f, 0, 0));   // tail
			for (int32 s = -1; s <= 1; s += 2) MakePart(A.Root, 2, FVector(-2, s * 12.f, 32), FVector(22, 5, 14), Feather * 0.85f);      // wings
			A.Head = Pivot(A.Root, FVector(13, 0, 40));
			MakePart(A.Head, 2, FVector(3, 0, 10), FVector(13, 12, 14), Feather);
			MakePart(A.Head, 0, FVector(11, 0, 9), FVector(6, 3, 3), Orange);                         // beak
			MakePart(A.Head, 2, FVector(3, 0, 18), FVector(8, 2.5f, 6), Red);                          // comb
			MakePart(A.Head, 2, FVector(9, 0, 4), FVector(3, 2, 5), Red);                              // wattle
			for (int32 s = -1; s <= 1; s += 2) MakePart(A.Head, 2, FVector(7, s * 5.2f, 12), FVector(2.2f, 1.f, 2.2f), FLinearColor(0.02f, 0.02f, 0.02f));   // eyes
			A.LegL = Pivot(A.Root, FVector(2, -6, 19));
			A.LegR = Pivot(A.Root, FVector(2, 6, 19));
			for (USceneComponent* L : { A.LegL, A.LegR })
			{
				MakePart(L, 1, FVector(0, 0, -9), FVector(2.2f, 2.2f, 18), Orange);
				MakePart(L, 0, FVector(3, 0, -18), FVector(8, 5, 1.5f), Orange);                     // foot
			}
		}
		else
		{
			// rabbit: soft body, head, long ears, white tail - it hops
			const FLinearColor Fur(0.55f, 0.45f, 0.36f), Light(0.85f, 0.8f, 0.74f);
			MakePart(A.Root, 2, FVector(0, 0, 16), FVector(34, 20, 24), Fur);
			MakePart(A.Root, 2, FVector(-17, 0, 18), FVector(8, 8, 8), Light);                        // tail
			for (int32 s = -1; s <= 1; s += 2) MakePart(A.Root, 2, FVector(-8, s * 7.f, 6), FVector(16, 6, 9), Fur);   // back legs
			A.Head = Pivot(A.Root, FVector(14, 0, 22));
			MakePart(A.Head, 2, FVector(4, 0, 6), FVector(16, 13, 13), Fur);
			MakePart(A.Head, 2, FVector(11, 0, 4), FVector(4, 3, 3), FLinearColor(0.75f, 0.45f, 0.45f));   // nose
			for (int32 s = -1; s <= 1; s += 2)
			{
				MakePart(A.Head, 2, FVector(0, s * 3.5f, 20), FVector(4, 3, 20), Fur)->SetRelativeRotation(FRotator(-12.f, 0, s * -10.f));   // ear
				MakePart(A.Head, 2, FVector(8, s * 5.f, 8), FVector(2, 1, 2), FLinearColor(0.02f, 0.02f, 0.02f));                          // eye
			}
		}
		Animals.Add(A);
	}
	UE_LOG(LogTemp, Log, TEXT("Stronkie Alive: %d animals, %d flowers for butterflies"), Animals.Num(), Scene->FlowerPoints.Num());
}

void AStronkieAlive::TickAnimals(float Dt, const FVector& P)
{
	if (!bAnimalsBuilt && Scene && Scene->AnimalHomes.Num() > 0) BuildAnimals();
	for (FAnimal& A : Animals)
	{
		const bool bNear = FVector::Dist2D(A.Home, P) < 5000.f;
		if (A.Root->IsVisible() != bNear) A.Root->SetVisibility(bNear, true);
		if (!bNear) continue;
		A.Phase += Dt;
		if (!A.bWalking)
		{
			A.Wait -= Dt;
			// standing: chickens peck, rabbits sniff and look around
			const float Look = FMath::Sin(A.Phase * 1.3f) * 35.f;
			const float PeckP = (A.Kind == 0 && FMath::Fmod(A.Phase, 2.4f) < 0.35f) ? 50.f : 0.f;
			if (A.Head) A.Head->SetRelativeRotation(FRotator(-PeckP, Look, 0.f));
			if (A.Wait <= 0.f)
			{
				// pick a new place near home that is not behind a fence or a wall
				for (int32 Try = 0; Try < 5; ++Try)
				{
					FVector T = A.Home + RandIn2D(A.Kind == 0 ? 450.f : 650.f);
					T.Z = A.Pos.Z;
					FHitResult Hit;
					FCollisionObjectQueryParams Obj(ECC_WorldStatic);
					FCollisionQueryParams Q(TEXT("AliveWalk"), false, this);
					if (GetWorld()->LineTraceSingleByObjectType(Hit, A.Pos + FVector(0, 0, 25), T + FVector(0, 0, 25), Obj, Q)) continue;
					if (FVector::Dist2D(T, P) < 150.f) continue;
					A.Target = T; A.bWalking = true; break;
				}
				if (!A.bWalking) A.Wait = 1.f;
			}
		}
		else
		{
			FVector D = A.Target - A.Pos; D.Z = 0.f;
			const float Dist = D.Size();
			// shy: step away when the player comes very close
			if (FVector::Dist2D(A.Pos, P) < 140.f) { D = A.Pos - P; D.Z = 0.f; }
			if (Dist < 12.f) { A.bWalking = false; A.Wait = FMath::FRandRange(1.f, 4.5f); }
			else
			{
				const float Speed = A.Kind == 0 ? 55.f : 110.f;
				A.Yaw = FMath::FixedTurn(A.Yaw, D.Rotation().Yaw, 260.f * Dt);
				const FVector Fwd = FRotator(0.f, A.Yaw, 0.f).Vector();
				const FVector Next = A.Pos + Fwd * Speed * Dt;
				// stop at anything solid in front (fences, walls, barrels)
				FHitResult Hit;
				FCollisionObjectQueryParams Obj(ECC_WorldStatic);
				FCollisionQueryParams Q(TEXT("AliveStep"), false, this);
				if (GetWorld()->LineTraceSingleByObjectType(Hit, A.Pos + FVector(0, 0, 25), Next + Fwd * 25.f + FVector(0, 0, 25), Obj, Q)) { A.bWalking = false; A.Wait = 0.5f; }
				else A.Pos = Next;
			}
			if (A.Head) A.Head->SetRelativeRotation(FRotator(0.f, 0.f, 0.f));
		}
		float Z = A.Pos.Z;
		if (GroundZ(A.Pos, Z)) A.Pos.Z = Z;
		float Bob = 0.f;
		if (A.bWalking)
		{
			if (A.Kind == 0)
			{
				const float Swing = FMath::Sin(A.Phase * 14.f) * 28.f;
				if (A.LegL) A.LegL->SetRelativeRotation(FRotator(Swing, 0.f, 0.f));
				if (A.LegR) A.LegR->SetRelativeRotation(FRotator(-Swing, 0.f, 0.f));
				Bob = FMath::Abs(FMath::Sin(A.Phase * 14.f)) * 2.f;
				if (A.Head) A.Head->SetRelativeLocation(FVector(13.f + FMath::Sin(A.Phase * 14.f) * 3.f, 0.f, 40.f));   // the chicken head bob
			}
			else Bob = FMath::Abs(FMath::Sin(A.Phase * 9.f)) * 14.f;                                                       // hop
		}
		else if (A.LegL && A.LegR) { A.LegL->SetRelativeRotation(FRotator::ZeroRotator); A.LegR->SetRelativeRotation(FRotator::ZeroRotator); }
		A.Root->SetWorldLocationAndRotation(A.Pos + FVector(0, 0, Bob), FRotator(0.f, A.Yaw, 0.f));
	}
}

void AStronkieAlive::TickFireflies(float Dt, const FVector& P, float FeetZ, bool bShow)
{
	if (bFirefliesShown != bShow)
	{
		bFirefliesShown = bShow;
		FireflyDots->SetVisibility(bShow);
		for (UPointLightComponent* L : FireflyLights) { L->SetIntensity(0.f); L->SetVisibility(bShow); }
		for (FFly& F : Firefly) F.Retarget = 0.f;
	}
	if (!bShow) return;
	TArray<FTransform> Out; Out.SetNum(Firefly.Num());
	for (int32 i = 0; i < Firefly.Num(); ++i)
	{
		FFly& F = Firefly[i];
		if (F.Retarget <= 0.f || FVector::Dist2D(F.Pos, P) > 1700.f)
		{
			F.Pos = P + RandIn2D(1300.f); F.Pos.Z = FeetZ + FMath::FRandRange(40.f, 320.f);
			F.Retarget = 1.f;
		}
		F.Phase += Dt;
		F.Pos += FVector(FMath::Sin(F.Phase * 0.7f + i), FMath::Cos(F.Phase * 0.6f + i * 2.f), 0.6f * FMath::Sin(F.Phase * 1.1f + i)) * 45.f * Dt;
		const float Blink = FMath::Max(0.f, FMath::Sin(F.Phase * 1.6f + i * 1.3f));   // glow on, glow off
		Out[i] = FTransform(FRotator::ZeroRotator, F.Pos, FVector(0.045f * (0.25f + Blink)));
		if (FireflyLights.IsValidIndex(i))
		{
			FireflyLights[i]->SetWorldLocation(F.Pos);
			FireflyLights[i]->SetIntensity(2.5f * Blink);
		}
	}
	FireflyDots->BatchUpdateInstancesTransforms(0, Out, true, true, true);
}

void AStronkieAlive::TickSound(float Dt, const FVector& P, bool bNight)
{
	UStronkieSubsystem* K = UStronkieSubsystem::Get(this);
	if (!K || Loops.Num() == 0) return;
	const float Room = Zone(StronkieZone::Indoor, P), Cave = Zone(StronkieZone::Cave, P), SnowW = Zone(StronkieZone::Snow, P), Water = Zone(StronkieZone::Water, P);
	const float Out = FMath::Clamp(1.f - FMath::Max(Room, Cave), 0.f, 1.f);
	TMap<FString, float> Want;
	Want.Add(TEXT("amb_birds"), bNight ? 0.f : Out * (1.f - SnowW) * 0.5f);
	Want.Add(TEXT("amb_night"), bNight ? Out * (1.f - SnowW) * 0.45f : 0.f);
	Want.Add(TEXT("amb_wind"), Out * (1.f - SnowW) * 0.22f);
	Want.Add(TEXT("amb_snow"), Out * SnowW * 0.55f);
	Want.Add(TEXT("amb_water"), Water * 0.55f);
	Want.Add(TEXT("amb_cave"), Cave * 0.6f);
	Want.Add(TEXT("amb_room"), Room * 0.35f);
	for (const auto& W : Want)
	{
		float& V = LoopVol.FindOrAdd(W.Key);
		const float NewV = FMath::FInterpConstantTo(V, W.Value, Dt, 0.35f);
		if (FMath::Abs(NewV - V) > 0.001f || (W.Value == 0.f && V != 0.f))
		{
			V = NewV;
			if (const int32* Id = Loops.Find(W.Key)) K->GetAudio()->SetSoundVolume(*Id, V);
		}
	}
}
