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
#include "Engine/SkeletalMesh.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimInstance.h"
#include "Core/StronkieKitSettings.h"
#include "UI/StronkieUI.h"
#include "StronkieKit.h"
#include "Materials/MaterialInterface.h"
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

	// the visible player = the character's skeletal mesh (Manny), feet at the bottom of the capsule
	GetMesh()->SetRelativeLocation(FVector(0.f, 0.f, -92.f));
	GetMesh()->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
}

void AStronkieCharacter::ApplyLook()
{
	const UStronkieKitSettings* S = GetDefault<UStronkieKitSettings>();
	FString MeshPath = LookMesh.IsEmpty() ? S->PlayerMesh : LookMesh;
	if (MeshPath.Equals(TEXT("manny"), ESearchCase::IgnoreCase)) MeshPath = TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple");
	if (MeshPath.Equals(TEXT("quinn"), ESearchCase::IgnoreCase)) MeshPath = TEXT("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple.SKM_Quinn_Simple");
	const TArray<FLinearColor>& Colors = LookColors.Num() > 0 ? LookColors : S->PlayerColors;
	if (!FMath::IsNearlyEqual(LookScale, 1.f)) SetActorScale3D(FVector(LookScale));
	USkeletalMesh* SkMesh = LoadObject<USkeletalMesh>(nullptr, *MeshPath);
	UClass* Anim = LoadObject<UClass>(nullptr, *S->PlayerAnim);
	if (!SkMesh)
	{
		UE_LOG(LogStronkie, Warning, TEXT("Character mesh not found: %s - run OPEN_IN_UNREAL.bat (it copies Manny into Content/Characters)"), *MeshPath);
		if (UStronkieSubsystem* Kit = UStronkieSubsystem::Get(this))
			Kit->GetUI()->ShowMessage(TEXT("PLAYER MESH MISSING - RUN OPEN_IN_UNREAL.BAT"), FLinearColor(1.f, 0.3f, 0.2f), 6.f);
		return;
	}
	GetMesh()->SetSkeletalMesh(SkMesh);
	if (Anim) GetMesh()->SetAnimInstanceClass(Anim);
	else UE_LOG(LogStronkie, Warning, TEXT("Player animation not found: %s"), *S->PlayerAnim);

	// Mark's colours on the smooth body (materials only)
	for (int32 i = 0; i < GetMesh()->GetNumMaterials() && i < Colors.Num(); ++i)
	{
		UMaterialInterface* Base = GetMesh()->GetMaterial(i);
		if (!Base) continue;
		UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(Base, this);
		const FLinearColor Col = Colors[i];
		M->SetVectorParameterValue(TEXT("Paint Tint"), Col);    // Manny's colour
		M->SetVectorParameterValue(TEXT("LogoTint"), Col);
		M->SetVectorParameterValue(TEXT("Tint"), Col);
		M->SetVectorParameterValue(TEXT("Color"), Col);
		M->SetScalarParameterValue(TEXT("MetalPaintMetallic"), 0.f); // cloth, not metal
		M->SetScalarParameterValue(TEXT("MetalPaintRoughness"), 0.85f);
		GetMesh()->SetMaterial(i, M);
	}
}

void AStronkieCharacter::SetLookColors(const TArray<FLinearColor>& NewColors)
{
	LookColors = NewColors;
	if (HasActorBegunPlay()) ApplyLook();
}

void AStronkieCharacter::BeginPlay()
{
	Super::BeginPlay();
	ApplyLook();
	if (bShowcase) return;   // title screen figure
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
		GetMesh()->SetVisibility(true, true);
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
		GetMesh()->SetVisibility(false, true);
	}
}

void AStronkieCharacter::WalkTo(const FVector& InTarget, float AcceptRadius, TFunction<void()> OnArrive)
{
	Target = InTarget;
	TargetRadius = FMath::Max(40.f, AcceptRadius);
	OnArriveFn = MoveTemp(OnArrive);
	bHasTarget = true;
	StuckTime = 0.f;
	FVector ToT = Target - GetActorLocation(); ToT.Z = 0.f;
	LastTargetDist = ToT.Size() + 1000.f;
}

void AStronkieCharacter::StopWalking()
{
	bHasTarget = false;
	OnArriveFn = nullptr;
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
	if (!Kit || !Controller || bShowcase) return;   // showcase / townspeople: not the player
	const FStronkieInputState& In = Kit->GetInput()->State;
	const UStronkieDevMenu* Dev = Kit->GetDevMenu();
	UCharacterMovementComponent* Move = GetCharacterMovement();
	const bool bMenus = Kit->GetUI()->WantsCursor();           // a menu is open (not the adventure pointer)
	const bool bPointer = Kit->bAdventureCursor && !Kit->bAdventureFreeLook;   // free look: the mouse turns the camera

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
		FVector2D Look = In.Look;
		if (bPointer)
		{
			// point and click: the mouse is the pointer; turn the camera with Q / E (or the right stick)
			if (In.bLookFromMouse) Look = FVector2D::ZeroVector;
			if (Kit->GetInput()->IsDown(EKeys::Q)) Look.X -= 90.f * DeltaTime;
			if (Kit->GetInput()->IsDown(EKeys::E)) Look.X += 90.f * DeltaTime;
			CR.Pitch = FMath::FInterpTo(FRotator::NormalizeAxis(CR.Pitch), -22.f, DeltaTime, 2.f);
		}
		CR.Yaw = FRotator::NormalizeAxis(CR.Yaw + Look.X);
		CR.Pitch = FRotator::NormalizeAxis(CR.Pitch) + Look.Y;   // mouse / stick up = look up
		// adventure free look: Q / E turn too (A / D step sideways)
		const bool bAdventure = Kit->bAdventureCursor && !bPointer;
		if (bAdventure)
		{
			if (Kit->GetInput()->IsDown(EKeys::Q)) CR.Yaw = FRotator::NormalizeAxis(CR.Yaw - 110.f * DeltaTime);
			if (Kit->GetInput()->IsDown(EKeys::E)) CR.Yaw = FRotator::NormalizeAxis(CR.Yaw + 110.f * DeltaTime);
		}
		CR.Pitch = FMath::Clamp(CR.Pitch, bThirdPerson ? -65.f : -80.f, bThirdPerson ? 60.f : 80.f);

		// joystick players have no look stick: the camera slowly swings behind the walking player
		if (Look.IsNearlyZero()) NoLookTime += DeltaTime; else NoLookTime = 0.f;
		if (bThirdPerson && NoLookTime > 1.2f && GetVelocity().Size2D() > 150.f && In.Move.Y >= -0.2f)
		{
			CR.Yaw = FMath::FixedTurn(CR.Yaw, GetActorRotation().Yaw, 70.f * DeltaTime);
		}
		Controller->SetControlRotation(CR);

		// ---- move, relative to where the camera looks
		const FRotator YawRot(0.f, CR.Yaw, 0.f);
		const FVector Fwd = FRotationMatrix(YawRot).GetUnitAxis(EAxis::X);
		const FVector Right = FRotationMatrix(YawRot).GetUnitAxis(EAxis::Y);
		// adventure in third person: the player faces where you look, S walks backwards
		// (clicking somewhere to walk there still turns him towards it)
		if (bThirdPerson)
		{
			const bool bFaceLook = bAdventure && !bHasTarget;
			Move->bOrientRotationToMovement = !bFaceLook;
			bUseControllerRotationYaw = bFaceLook;
		}
		AddMovementInput(Fwd, In.Move.Y);
		AddMovementInput(Right, In.Move.X);

		// point and click walking (keys / stick take over at once)
		if (bHasTarget)
		{
			if (!In.Move.IsNearlyZero()) { StopWalking(); }
			else
			{
				FVector ToT = Target - GetActorLocation(); ToT.Z = 0.f;
				const float Dist = ToT.Size();
				if (Dist <= TargetRadius)
				{
					bHasTarget = false;
					TFunction<void()> Fn = MoveTemp(OnArriveFn); OnArriveFn = nullptr;
					if (Fn) Fn();
				}
				else
				{
					AddMovementInput(ToT / Dist, 1.f);
					// blocked (wall, house)? after a moment do it anyway - the player never gets stuck
					StuckTime = (LastTargetDist - Dist < 30.f * DeltaTime) ? StuckTime + DeltaTime : 0.f;
					LastTargetDist = Dist;
					if (StuckTime > 0.9f)
					{
						bHasTarget = false;
						TFunction<void()> Fn = MoveTemp(OnArriveFn); OnArriveFn = nullptr;
						if (Fn) Fn();
					}
				}
			}
		}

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
