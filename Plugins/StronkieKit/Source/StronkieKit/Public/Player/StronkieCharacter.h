// Stronkie Soft Unreal Kit - Player character: walk / run / jump in 360 degrees with
// keyboard + mouse, gamepad or joystick. Smooth 3rd person camera (with lag, no stutter)
// or 1st person (V / TAB / right stick click). The body is Unreal's smooth Manny with his
// animations (set in Project Settings > Game > Stronkie Kit > Player), coloured like Mark.
// Created By Mark Stronks, Stronkie Soft (c) 2026
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "StronkieCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UStaticMeshComponent;

UCLASS(Blueprintable)
class STRONKIEKIT_API AStronkieCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AStronkieCharacter();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	UFUNCTION(BlueprintCallable, Category = "Stronkie|Player") void SetThirdPerson(bool bOn);
	UFUNCTION(BlueprintPure, Category = "Stronkie|Player") bool IsThirdPerson() const { return bThirdPerson; }
	/** Puts the player back at a place (respawn, teleport). */
	UFUNCTION(BlueprintCallable, Category = "Stronkie|Player") void TeleportToSpot(const FVector& Location, float Yaw);
	/** Stop the player from moving (menus, talking ...). */
	UPROPERTY(BlueprintReadWrite, Category = "Stronkie|Player") bool bControlsLocked = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stronkie|Player") float WalkSpeed = 420.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stronkie|Player") float RunSpeed = 720.f;
	/** Below this height the player is put back at the start. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stronkie|Player") float KillZ = -3000.f;
	/** Title screen figure / story character (NPC): always shows the body, no player control. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stronkie|Player") bool bShowcase = false;

	// Look of this character (empty = the player look from the Stronkie Kit settings).
	// Set before BeginPlay (spawn deferred). "manny" / "quinn" are short names for the template characters.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stronkie|Look") FString LookMesh;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stronkie|Look") TArray<FLinearColor> LookColors;
	/** New colours while playing (e.g. the Pilot gives Lyra his jacket). */
	UFUNCTION(BlueprintCallable, Category = "Stronkie|Look") void SetLookColors(const TArray<FLinearColor>& NewColors);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stronkie|Look") float LookScale = 1.f;

	/** Point and click: walk to a place; OnArrive runs when there (or when the way is blocked - never stuck). */
	void WalkTo(const FVector& Target, float AcceptRadius, TFunction<void()> OnArrive = nullptr);
	UFUNCTION(BlueprintCallable, Category = "Stronkie|Player") void StopWalking();
	UFUNCTION(BlueprintPure, Category = "Stronkie|Player") bool IsWalkingToTarget() const { return bHasTarget; }

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Stronkie|Player") TObjectPtr<USpringArmComponent> CameraArm;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Stronkie|Player") TObjectPtr<UCameraComponent> Camera;

	/** Distance walked this session in metres (for medals / progress). */
	UPROPERTY(BlueprintReadOnly, Category = "Stronkie|Player") float MetresWalked = 0.f;

private:
	/** Puts the player mesh, animation and colours on (from the Stronkie Kit settings). */
	void ApplyLook();
	bool bThirdPerson = true;
	bool bFlying = false;
	float NoLookTime = 0.f;
	FVector StartLocation = FVector::ZeroVector;
	float StartYaw = 0.f;
	FVector LastLocation = FVector::ZeroVector;
	float BobTime = 0.f;
	bool bHasTarget = false;
	FVector Target = FVector::ZeroVector;
	float TargetRadius = 100.f, StuckTime = 0.f, LastTargetDist = 0.f;
	TFunction<void()> OnArriveFn;
};
