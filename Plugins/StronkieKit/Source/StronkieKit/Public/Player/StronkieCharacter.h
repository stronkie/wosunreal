// Stronkie Soft Unreal Kit - Player character: walk / run / jump in 360 degrees with
// keyboard + mouse, gamepad or joystick. Smooth 3rd person camera (with lag, no stutter)
// or 1st person (V / TAB / right stick click). Placeholder body made of simple shapes until a
// game gives it a real model (set BodyVisible false and add a skeletal mesh in Blueprint).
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
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stronkie|Player") FLinearColor ShirtColor = FLinearColor(0.9f, 0.35f, 0.08f);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Stronkie|Player") TObjectPtr<USpringArmComponent> CameraArm;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Stronkie|Player") TObjectPtr<UCameraComponent> Camera;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Stronkie|Player") TObjectPtr<USceneComponent> Body;

	/** Distance walked this session in metres (for medals / progress). */
	UPROPERTY(BlueprintReadOnly, Category = "Stronkie|Player") float MetresWalked = 0.f;

private:
	UStaticMeshComponent* AddPart(const TCHAR* Name, UStaticMesh* PartMesh, const FVector& Loc, const FVector& Scale, const FRotator& Rot = FRotator::ZeroRotator);
	void ColorParts();

	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Parts;
	TArray<FLinearColor> PartColors;
	bool bThirdPerson = true;
	bool bFlying = false;
	float NoLookTime = 0.f;
	FVector StartLocation = FVector::ZeroVector;
	float StartYaw = 0.f;
	FVector LastLocation = FVector::ZeroVector;
	float BobTime = 0.f;
};
