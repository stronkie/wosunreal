// Stronkie Soft Unreal Kit - Player character. See StronkieCharacter.h
#include "Player/StronkieCharacter.h"
#include "Core/StronkieSubsystem.h"
#include "Input/StronkieInput.h"
#include "Audio/StronkieAudio.h"
#include "Save/StronkieSaveGame.h"
#include "DevMenu/StronkieDevMenu.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

AStronkieCharacter::AStronkieCharacter()
{
	PrimaryActorTick.bCanEverTick = true;
	GetCapsuleComponent()->InitCapsuleSize(38.f, 92.f);

	bUseControllerRotationYaw = false;
	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;

	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->bOrientRotationToMovement = true;
	Move->RotationRate = FRotator(0.f, 600.f, 0.f);
	Move->MaxWalkSpeed = WalkSpeed;
	Move->MaxAcceleration = 2400.f;
	Move->BrakingDecelerationWalking = 2600.f;
	Move->GroundFriction = 9.f;
	Move->JumpZVelocity = 560.f;
	Move->AirControl = 0.4f;
	Move->GravityScale = 1.6f;
	Move->MaxFlySpeed = 1400.f;
	Move->BrakingDecelerationFlying = 3000.f;
	Move->bUseFlatBaseForFloorChecks = true;

	// smooth 3rd person camera: lag on position + rotation, collision so it never goes into walls
	CameraArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraArm"));
	CameraArm->SetupAttachment(RootComponent);
	CameraArm->TargetArmLength = 430.f;
	CameraArm->SocketOffset = FVector(0.f, 0.f, 70.f);
	CameraArm->SetRelativeLocation(FVector(0.f, 0.f, 50.f));
	CameraArm->bUsePawnControlRotation = true;
	CameraArm->bEnableCameraLag = true;
	CameraArm->CameraLagSpeed = 11.f;
	CameraArm->CameraLagMaxDistance = 220.f;
	CameraArm->bEnableCameraRotationLag = true;
	CameraArm->CameraRotationLagSpeed = 20.f;
	CameraArm->bDoCollisionTest = true;
	CameraArm->ProbeSize = 14.f;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(CameraArm, USpringArmComponent::SocketName);
	Camera->bUsePawnControlRotation = false;
	Camera->SetFieldOfView(80.f);

	// placeholder Stronkie made of basic shapes (engine content, always there)
	Body = CreateDefaultSubobject<USceneComponent>(TEXT("Body"));
	Body->SetupAttachment(RootComponent);
	Body->SetRelativeLocation(FVector(0.f, 0.f, -92.f)); // feet at the bottom of the capsule

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cyl(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sph(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cone(TEXT("/Engine/BasicShapes/Cone.Cone"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	const FLinearColor Skin(0.95f, 0.72f, 0.55f), Jeans(0.12f, 0.2f, 0.45f), Dark(0.03f, 0.03f, 0.04f), Hair(0.25f, 0.14f, 0.06f);
	AddPart(TEXT("LegL"), Cyl.Object, FVector(0, -13, 42), FVector(0.2f, 0.2f, 0.84f)); PartColors.Add(Jeans);
	AddPart(TEXT("LegR"), Cyl.Object, FVector(0, 13, 42), FVector(0.2f, 0.2f, 0.84f)); PartColors.Add(Jeans);
	AddPart(TEXT("Shirt"), Cyl.Object, FVector(0, 0, 112), FVector(0.56f, 0.5f, 0.66f)); PartColors.Add(FLinearColor::White); // shirt colour later
	AddPart(TEXT("ArmL"), Cyl.Object, FVector(0, -34, 108), FVector(0.16f, 0.16f, 0.6f), FRotator(0, 0, 8)); PartColors.Add(Skin);
	AddPart(TEXT("ArmR"), Cyl.Object, FVector(0, 34, 108), FVector(0.16f, 0.16f, 0.6f), FRotator(0, 0, -8)); PartColors.Add(Skin);
	AddPart(TEXT("Head"), Sph.Object, FVector(0, 0, 166), FVector(0.42f, 0.42f, 0.44f)); PartColors.Add(Skin);
	AddPart(TEXT("Hair"), Sph.Object, FVector(-3, 0, 176), FVector(0.44f, 0.44f, 0.3f)); PartColors.Add(Hair);
	AddPart(TEXT("Nose"), Cone.Object, FVector(21, 0, 164), FVector(0.08f, 0.08f, 0.12f), FRotator(-90, 0, 0)); PartColors.Add(Skin);
	AddPart(TEXT("EyeL"), Sph.Object, FVector(18, -8, 172), FVector(0.06f, 0.06f, 0.07f)); PartColors.Add(Dark);
	AddPart(TEXT("EyeR"), Sph.Object, FVector(18, 8, 172), FVector(0.06f, 0.06f, 0.07f)); PartColors.Add(Dark);
	AddPart(TEXT("ShoeL"), Cube.Object, FVector(6, -13, 5), FVector(0.32f, 0.17f, 0.1f)); PartColors.Add(Dark);
	AddPart(TEXT("ShoeR"), Cube.Object, FVector(6, 13, 5), FVector(0.32f, 0.17f, 0.1f)); PartColors.Add(Dark);
}

UStaticMeshComponent* AStronkieCharacter::AddPart(const TCHAR* Name, UStaticMesh* PartMesh, const FVector& Loc, const FVector& Scale, const FRotator& Rot)
{
	UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(Name);
	C->SetupAttachment(Body);
	C->SetStaticMesh(PartMesh);
	C->SetRelativeLocation(Loc);
	C->SetRelativeRotation(Rot);
	C->SetRelativeScale3D(Scale);
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->SetGenerateOverlapEvents(false);
	C->CastShadow = true;
	Parts.Add(C);
	return C;
}

void AStronkieCharacter::ColorParts()
{
	UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (!Base) return;
	for (int32 i = 0; i < Parts.Num(); ++i)
	{
		if (!Parts[i]) continue;
		UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(Base, this);
		const FLinearColor C = (Parts[i]->GetFName() == TEXT("Shirt")) ? ShirtColor : (PartColors.IsValidIndex(i) ? PartColors[i] : FLinearColor::White);
		M->SetVectorParameterValue(TEXT("Color"), C);
		Parts[i]->SetMaterial(0, M);
	}
}

void AStronkieCharacter::BeginPlay()
{
	Super::BeginPlay();
	ColorParts();
	StartLocation = GetActorLocation();
	StartYaw = GetActorRotation().Yaw;
	LastLocation = StartLocation;
	if (UStronkieSubsystem* Kit = UStronkieSubsystem::Get(this))
	{
		SetThirdPerson(Kit->GetSave()->Data.Options.bThirdPerson);
	}
}

void AStronkieCharacter::SetThirdPerson(bool bOn)
{
	bThirdPerson = bOn;
	UCharacterMovementComponent* Move = GetCharacterMovement();
	if (bOn)
	{
		CameraArm->TargetArmLength = 430.f;
		CameraArm->SocketOffset = FVector(0.f, 0.f, 70.f);
		CameraArm->SetRelativeLocation(FVector(0.f, 0.f, 50.f));
		CameraArm->bEnableCameraLag = true;
		CameraArm->bEnableCameraRotationLag = true;
		CameraArm->bDoCollisionTest = true;
		Move->bOrientRotationToMovement = true;
		bUseControllerRotationYaw = false;
		Body->SetVisibility(true, true);
	}
	else
	{
		CameraArm->TargetArmLength = 0.f;
		CameraArm->SocketOffset = FVector::ZeroVector;
		CameraArm->SetRelativeLocation(FVector(0.f, 0.f, 70.f)); // eye height
		CameraArm->bEnableCameraLag = false;
		CameraArm->bEnableCameraRotationLag = false;
		CameraArm->bDoCollisionTest = false;
		Move->bOrientRotationToMovement = false;
		bUseControllerRotationYaw = true;
		Body->SetVisibility(false, true);
	}
}

void AStronkieCharacter::TeleportToSpot(const FVector& Location, float Yaw)
{
	SetActorLocation(Location, false, nullptr, ETeleportType::TeleportPhysics);
	SetActorRotation(FRotator(0.f, Yaw, 0.f));
	if (AController* C = GetController()) C->SetControlRotation(FRotator(-12.f, Yaw, 0.f));
	GetCharacterMovement()->StopMovementImmediately();
	LastLocation = Location;
}

void AStronkieCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UStronkieSubsystem* Kit = UStronkieSubsystem::Get(this);
	if (!Kit || !Controller) return;
	const FStronkieInputState& In = Kit->GetInput()->State;
	const UStronkieDevMenu* Dev = Kit->GetDevMenu();
	UCharacterMovementComponent* Move = GetCharacterMovement();
	const bool bMenus = Kit->WantsCursor();

	// ---- DEV cheats: fly through walls, super speed
	if (Dev->bFlyMode != bFlying)
	{
		bFlying = Dev->bFlyMode;
		Move->SetMovementMode(bFlying ? MOVE_Flying : MOVE_Falling);
		SetActorEnableCollision(!bFlying);
	}
	const float SpeedMul = Dev->bSuperSpeed ? 2.5f : 1.f;
	Move->MaxWalkSpeed = (In.bRunHeld ? RunSpeed : WalkSpeed) * SpeedMul;
	Move->MaxFlySpeed = 1400.f * SpeedMul * (In.bRunHeld ? 2.f : 1.f);

	if (!bControlsLocked && !bMenus)
	{
		// ---- look (360 degrees)
		// (set directly, so it does not depend on Unreal's input scale settings)
		FRotator CR = Controller->GetControlRotation();
		CR.Yaw = FRotator::NormalizeAxis(CR.Yaw + In.Look.X);
		CR.Pitch = FRotator::NormalizeAxis(CR.Pitch) + In.Look.Y;   // mouse / stick up = look up
		CR.Pitch = FMath::Clamp(CR.Pitch, bThirdPerson ? -60.f : -80.f, bThirdPerson ? 35.f : 80.f);

		// joystick players have no look stick: the camera slowly swings behind the walking player
		if (In.Look.IsNearlyZero()) NoLookTime += DeltaTime; else NoLookTime = 0.f;
		if (bThirdPerson && NoLookTime > 1.2f && GetVelocity().Size2D() > 150.f && In.Move.Y >= -0.2f)
		{
			CR.Yaw = FMath::FixedTurn(CR.Yaw, GetActorRotation().Yaw, 70.f * DeltaTime);
		}
		Controller->SetControlRotation(CR);

		// ---- move, relative to where the camera looks
		const FRotator YawRot(0.f, CR.Yaw, 0.f);
		const FVector Fwd = FRotationMatrix(YawRot).GetUnitAxis(EAxis::X);
		const FVector Right = FRotationMatrix(YawRot).GetUnitAxis(EAxis::Y);
		AddMovementInput(Fwd, In.Move.Y);
		AddMovementInput(Right, In.Move.X);

		if (bFlying)
		{
			if (In.bJumpHeld) AddMovementInput(FVector::UpVector, 1.f);
			if (In.bDownHeld) AddMovementInput(FVector::UpVector, -1.f);
		}
		else if (In.bJump && CanJump())
		{
			Jump();
			Kit->GetAudio()->PlaySfx(TEXT("jump"), 0.5f);
		}
		else if (!In.bJumpHeld)
		{
			StopJumping();
		}
		if (In.bCamera) Kit->ToggleCamera();
	}

	// first person: a little head bob while walking
	if (!bThirdPerson)
	{
		const float Speed = GetVelocity().Size2D();
		BobTime += DeltaTime * (Speed > 10.f ? Speed / 55.f : 0.f);
		const float Bob = Move->IsMovingOnGround() ? FMath::Sin(BobTime) * FMath::Min(Speed / 400.f, 1.f) * 2.5f : 0.f;
		CameraArm->SetRelativeLocation(FVector(0.f, 0.f, 70.f + Bob));
	}

	// fell off the world? back to the start
	if (GetActorLocation().Z < KillZ) TeleportToSpot(StartLocation, StartYaw);

	MetresWalked += FVector::Dist2D(GetActorLocation(), LastLocation) / 100.f;
	LastLocation = GetActorLocation();
}
