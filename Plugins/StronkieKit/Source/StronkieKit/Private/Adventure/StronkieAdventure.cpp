// Stronkie Soft Unreal Kit - Adventure. See StronkieAdventure.h
#include "Adventure/StronkieAdventure.h"
#include "AIController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "Core/StronkieSubsystem.h"
#include "Core/StronkieKitSettings.h"
#include "Audio/StronkieAudio.h"
#include "Input/StronkieInput.h"
#include "Save/StronkieSaveGame.h"
#include "DevMenu/StronkieDevMenu.h"
#include "UI/StronkieUI.h"
#include "UI/StronkieWidgets.h"
#include "Player/StronkieCharacter.h"
#include "World/StronkieWorld.h"
#include "StronkieKit.h"
#include "Components/SphereComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Misc/App.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/Pawn.h"
#include "ImageUtils.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "UObject/ConstructorHelpers.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Text/STextBlock.h"
#include "Styling/CoreStyle.h"
#include "Styling/SlateBrush.h"

#define LOCTEXT_NAMESPACE "StronkieKit"

namespace
{
	FString JStr(const TSharedPtr<FJsonValue>& V)
	{
		return (V.IsValid() && V->Type == EJson::String) ? V->AsString() : (V.IsValid() && V->Type == EJson::Number ? FString::SanitizeFloat(V->AsNumber()) : FString());
	}
	FString JField(const TSharedPtr<FJsonObject>& O, const TCHAR* Key)
	{
		FString S;
		if (O.IsValid()) O->TryGetStringField(Key, S);
		return S;
	}
	FLinearColor JColor(const TArray<TSharedPtr<FJsonValue>>& A)
	{
		auto N = [&A](int32 i, float D) { return A.IsValidIndex(i) ? (float)A[i]->AsNumber() : D; };
		return FLinearColor(N(0, 1.f), N(1, 1.f), N(2, 1.f), 1.f);
	}
	TArray<TSharedPtr<FJsonValue>> MakeAction(std::initializer_list<FString> Parts)
	{
		TArray<TSharedPtr<FJsonValue>> A;
		for (const FString& P : Parts) A.Add(MakeShared<FJsonValueString>(P));
		return A;
	}
}

// ======================================================================= hotspot

AStronkieHotspot::AStronkieHotspot()
{
	PrimaryActorTick.bCanEverTick = true;
	Click = CreateDefaultSubobject<USphereComponent>(TEXT("Click"));
	RootComponent = Click;
	Click->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Click->SetCollisionResponseToAllChannels(ECR_Ignore);
	Click->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);   // the mouse finds it
	Click->SetGenerateOverlapEvents(false);
	Click->SetCanEverAffectNavigation(false);
}

void AStronkieHotspot::Setup(const FString& InId, const FString& InName, float InRadius, float ClickRadius)
{
	Id = InId; DisplayName = InName; Radius = InRadius;
	Click->SetSphereRadius(ClickRadius);
}

void AStronkieHotspot::SetActive(bool bOn)
{
	bActive = bOn;
	Click->SetCollisionEnabled(bOn ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
}

void AStronkieHotspot::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (Follow.IsValid()) SetActorLocation(Follow->GetActorLocation() + FVector(0, 0, FollowZ));
}

// ======================================================================= plush characters

AStronkiePlush::AStronkiePlush()
{
	PrimaryActorTick.bCanEverTick = true;
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;
	BodyPivot = CreateDefaultSubobject<USceneComponent>(TEXT("Body"));
	BodyPivot->SetupAttachment(Root);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cyl(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sph(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cone(TEXT("/Engine/BasicShapes/Cone.Cone"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> M(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	Meshes = { Cube.Object, Cyl.Object, Sph.Object, Cone.Object };
	Mat = M.Object;
}

UStaticMeshComponent* AStronkiePlush::Part(int32 Shape, const FVector& Loc, const FVector& Size, const FLinearColor& Col, const FRotator& Rot, bool bEar)
{
	UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this, NAME_None, RF_Transient);
	C->SetStaticMesh(Meshes[Shape]);
	C->SetupAttachment(BodyPivot);
	C->SetRelativeLocationAndRotation(Loc, Rot);
	C->SetRelativeScale3D(Size / 100.f);
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->SetCanEverAffectNavigation(false);
	UMaterialInstanceDynamic* MI = UMaterialInstanceDynamic::Create(Mat, this);
	MI->SetVectorParameterValue(TEXT("Color"), Col);
	C->SetMaterial(0, MI);
	if (bEar) { EarMats.Add(MI); EarParts.Add(C); EarRot.Add(Rot); }
	C->RegisterComponent();
	Parts.Add(C);
	return C;
}

void AStronkiePlush::Build()
{
	if (bBuilt || !Mat) return;
	bBuilt = true;
	if (Look.bBeast) { BuildBeast(); return; }
	if (Look.bGlider) { BuildGlider(); return; }
	const float H = Look.Height;
	const float W = H * 0.72f;
	const FLinearColor Dark(0.03f, 0.025f, 0.02f), White(0.97f, 0.97f, 0.97f), Brass(0.78f, 0.58f, 0.22f);
	// soft egg body, lighter belly, little feet
	const float BodyH = Look.bBunnyHead ? H * 0.58f : H * 0.86f;
	Part(2, FVector(0, 0, BodyH * 0.5f + H * 0.05f), FVector(W, W * 0.92f, BodyH), Look.Body);
	Part(2, FVector(W * 0.22f, 0, BodyH * 0.42f + H * 0.05f), FVector(W * 0.62f, W * 0.66f, BodyH * 0.62f), Look.Belly);
	for (int32 s = -1; s <= 1; s += 2)
		Part(2, FVector(W * 0.12f, s * W * 0.22f, H * 0.05f), FVector(W * 0.36f, W * 0.26f, H * 0.12f), Look.Body);

	// head: eyes on the egg (Stronkie) or a bunny head on top (Zooma, the White Rabbit)
	FVector EyeC(W * 0.42f, 0, BodyH * 0.72f + H * 0.05f);
	float HeadTop = BodyH + H * 0.05f;
	if (Look.bBunnyHead)
	{
		const float HS = H * 0.42f;
		const FVector HC(W * 0.08f, 0, BodyH + H * 0.05f + HS * 0.38f);
		Part(2, HC, FVector(HS, HS * 0.96f, HS * 0.9f), Look.Body);
		Part(2, HC + FVector(HS * 0.36f, 0, -HS * 0.16f), FVector(HS * 0.4f, HS * 0.5f, HS * 0.3f), Look.Belly);  // snout
		Part(2, HC + FVector(HS * 0.55f, 0, -HS * 0.1f), FVector(HS * 0.1f, HS * 0.12f, HS * 0.08f), Look.EarInner); // nose
		EyeC = HC + FVector(HS * 0.36f, 0, HS * 0.08f);
		HeadTop = HC.Z + HS * 0.4f;
	}
	const float ES = Look.bBunnyHead ? H * 0.11f : H * 0.17f;
	for (int32 s = -1; s <= 1; s += 2)
	{
		const FVector E = EyeC + FVector(0, s * ES * 0.62f, 0);
		if (Look.bSleeping)
		{
			Part(2, E + FVector(ES * 0.2f, 0, 0), FVector(ES * 0.3f, ES * 0.8f, ES * 0.12f), Dark);   // closed eye
			continue;
		}
		for (UStaticMeshComponent* EP : {
			Part(2, E, FVector(ES * 0.5f, ES, ES), White),
			Part(2, E + FVector(ES * 0.2f, 0, 0), FVector(ES * 0.3f, ES * 0.66f, ES * 0.7f), FLinearColor(0.2f, 0.12f, 0.05f)),
			Part(2, E + FVector(ES * 0.3f, 0, 0), FVector(ES * 0.2f, ES * 0.4f, ES * 0.42f), Dark),
			Part(2, E + FVector(ES * 0.38f, -ES * 0.12f, ES * 0.16f), FVector(ES * 0.08f, ES * 0.14f, ES * 0.14f), White) })
		{
			EyeParts.Add(EP); EyeScale.Add(EP->GetRelativeScale3D());
		}
		if (Look.bGoggles)
			Part(1, E + FVector(ES * 0.1f, 0, 0), FVector(ES * 1.22f, ES * 1.22f, ES * 0.5f), Brass, FRotator(90, 0, 0));
	}
	if (Look.bGoggles) Part(1, EyeC + FVector(-W * 0.3f, 0, 0), FVector(W * 1.02f, W * 0.96f, ES * 0.35f), FLinearColor(0.3f, 0.17f, 0.08f));
	if (Look.bGlasses)
	{
		// thick round frames + a little bridge
		for (int32 s = -1; s <= 1; s += 2)
		{
			const FVector E = EyeC + FVector(ES * 0.42f, s * ES * 0.66f, 0);
			Part(1, E, FVector(ES * 1.35f, ES * 1.35f, ES * 0.22f), Look.GlassesColor, FRotator(90, 0, 0));
			Part(1, E + FVector(ES * 0.04f, 0, 0), FVector(ES * 1.1f, ES * 1.1f, ES * 0.24f), FLinearColor(0.75f, 0.85f, 0.95f) * 0.6f, FRotator(90, 0, 0));
		}
		Part(0, EyeC + FVector(ES * 0.45f, 0, ES * 0.1f), FVector(ES * 0.12f, ES * 0.3f, ES * 0.1f), Look.GlassesColor);
	}
	// smile
	Part(2, EyeC + FVector(ES * 0.05f, 0, -ES * 1.05f), FVector(ES * 0.3f, ES * 0.9f, ES * 0.22f), FLinearColor(0.12f, 0.06f, 0.08f));

	// ears
	if (Look.Ears == 1)
	{
		for (int32 s = -1; s <= 1; s += 2)
		{
			// long, a bit twisted: four soft segments, each turned a little more
			FVector P(-W * 0.05f, s * W * 0.22f, HeadTop - H * 0.04f);
			for (int32 k = 0; k < 4; ++k)
			{
				const float L = H * 0.17f;
				P += FVector(-L * 0.08f, s * L * 0.16f, L * 0.78f);
				Part(2, P, FVector(H * 0.1f, H * 0.085f, L * 1.15f), Look.Body, FRotator(0, 25.f * k, s * -12.f + 8.f * (k % 2 ? 1 : -1)), true);
			}
		}
	}
	else if (Look.Ears == 2)
	{
		for (int32 s = -1; s <= 1; s += 2)
		{
			const FVector P(-W * 0.02f, s * H * 0.1f, HeadTop + H * 0.17f);
			Part(2, P, FVector(H * 0.1f, H * 0.12f, H * 0.4f), Look.Body, FRotator(0, 0, s * -8.f), true);
			Part(2, P + FVector(H * 0.035f, 0, 0), FVector(H * 0.05f, H * 0.075f, H * 0.32f), Look.EarInner, FRotator(0, 0, s * -8.f));
		}
	}

	// clothes / extras
	if (Look.bApron)
		Part(2, FVector(W * 0.34f, 0, BodyH * 0.34f + H * 0.05f), FVector(W * 0.3f, W * 0.7f, BodyH * 0.4f), Look.ApronColor);
	if (Look.bScarf)
		Part(1, FVector(0, 0, BodyH * 0.66f + H * 0.05f), FVector(W * 1.02f, W * 0.96f, H * 0.08f), Look.ScarfColor);
	if (Look.bWaistcoat)
		Part(2, FVector(0, W * 0.38f, BodyH * 0.45f + H * 0.05f), FVector(W * 0.5f, W * 0.24f, BodyH * 0.45f), FLinearColor(0.12f, 0.28f, 0.7f));
	if (Look.bHat)
	{
		Part(1, FVector(0, 0, HeadTop - H * 0.02f), FVector(W * 1.45f, W * 1.45f, H * 0.04f), Look.HatColor);
		Part(2, FVector(0, 0, HeadTop + H * 0.06f), FVector(W * 0.8f, W * 0.8f, H * 0.3f), Look.HatColor);
		Part(1, FVector(0, 0, HeadTop + H * 0.03f), FVector(W * 0.82f, W * 0.82f, H * 0.05f), FLinearColor(0.2f, 0.1f, 0.04f));
	}
	if (Look.bGnome)
	{
		Part(3, FVector(0, 0, HeadTop + H * 0.18f), FVector(W * 0.8f, W * 0.8f, H * 0.5f), FLinearColor(0.85f, 0.08f, 0.06f));
		Part(2, FVector(W * 0.32f, 0, BodyH * 0.5f), FVector(W * 0.32f, W * 0.6f, BodyH * 0.5f), White);
	}
	if (Look.bStick)
		Part(1, FVector(W * 0.2f, W * 0.62f, H * 0.5f), FVector(H * 0.05f, H * 0.05f, H * 1.0f), FLinearColor(0.35f, 0.2f, 0.08f), FRotator(0, 0, -6));
	if (Look.bSatchel)
	{
		const FLinearColor Leather(0.42f, 0.24f, 0.1f);
		Part(1, FVector(0, 0, BodyH * 0.55f + H * 0.05f), FVector(W * 1.0f, W * 0.94f, H * 0.035f), Leather, FRotator(0, 0, 32));   // strap
		Part(0, FVector(W * 0.05f, -W * 0.48f, BodyH * 0.3f + H * 0.05f), FVector(W * 0.42f, W * 0.14f, W * 0.34f), Leather);     // bag
		Part(0, FVector(W * 0.05f, -W * 0.56f, BodyH * 0.38f + H * 0.05f), FVector(W * 0.42f, W * 0.04f, W * 0.18f), Leather * 0.8f); // flap
	}
}

void AStronkiePlush::BuildBeast()
{
	// a big sleeping beast lying down, head on its paws in front (+X), a golden horn. Height = its length.
	const float L = Look.Height;
	const FLinearColor Body = Look.Body, Belly = Look.Belly, Dark(0.05f, 0.05f, 0.06f), Gold(0.85f, 0.65f, 0.2f);
	Part(2, FVector(-L * 0.08f, 0, L * 0.2f), FVector(L * 0.82f, L * 0.56f, L * 0.42f), Body);           // back
	Part(2, FVector(-L * 0.5f, L * 0.1f, L * 0.1f), FVector(L * 0.36f, L * 0.18f, L * 0.16f), Body);      // tail curled
	for (int32 s = -1; s <= 1; s += 2)
	{
		Part(2, FVector(L * 0.3f, s * L * 0.16f, L * 0.05f), FVector(L * 0.3f, L * 0.13f, L * 0.1f), Belly); // front paws
		Part(2, FVector(-L * 0.28f, s * L * 0.22f, L * 0.07f), FVector(L * 0.24f, L * 0.14f, L * 0.12f), Body); // back paws
	}
	const FVector HC(L * 0.42f, 0, L * 0.15f);
	Part(2, HC, FVector(L * 0.3f, L * 0.3f, L * 0.24f), Body);                                             // head on the paws
	Part(2, HC + FVector(L * 0.12f, 0, -L * 0.04f), FVector(L * 0.14f, L * 0.16f, L * 0.1f), Belly);       // snout
	for (int32 s = -1; s <= 1; s += 2)
	{
		Part(2, HC + FVector(L * 0.11f, s * L * 0.07f, L * 0.05f), FVector(L * 0.02f, L * 0.07f, L * 0.012f), Dark);  // closed eyes
		Part(2, HC + FVector(-L * 0.05f, s * L * 0.12f, L * 0.1f), FVector(L * 0.06f, L * 0.04f, L * 0.08f), Body);   // little ears
	}
	Part(3, HC + FVector(L * 0.02f, 0, L * 0.17f), FVector(L * 0.06f, L * 0.06f, L * 0.16f), Gold, FRotator(-18, 0, 0)); // horn
}

void AStronkiePlush::BuildGlider()
{
	// Glider Mark Two: two seats, long wings, and a sail made of festival bunting
	const FLinearColor Wood(0.5f, 0.32f, 0.15f), Cloth(0.92f, 0.88f, 0.78f), Brass(0.78f, 0.58f, 0.22f);
	const FLinearColor Flags[6] = { FLinearColor(0.9f, 0.15f, 0.15f), FLinearColor(1.f, 0.75f, 0.1f), FLinearColor(0.15f, 0.65f, 0.25f),
		FLinearColor(0.15f, 0.45f, 0.95f), FLinearColor(0.85f, 0.3f, 0.75f), FLinearColor(0.2f, 0.85f, 0.85f) };
	Part(2, FVector(0, 0, 40), FVector(420, 95, 70), Wood);                                // body (a boat with wings)
	Part(2, FVector(10, 0, 62), FVector(300, 70, 30), FLinearColor(0.2f, 0.12f, 0.06f));   // the two seats
	Part(3, FVector(250, 0, 45), FVector(70, 70, 120), Brass, FRotator(-90, 0, 0));        // nose
	Part(0, FVector(0, 0, 150), FVector(110, 980, 8), Cloth);                              // wing
	for (int32 i = 0; i < 9 && Look.bSail; ++i)
		Part(0, FVector(-20, -440 + i * 110, 152), FVector(70, 100, 9), Flags[i % 6]);     // bunting sail on the wing
	for (int32 s = -1; s <= 1; s += 2)
		Part(1, FVector(0, s * 120, 95), FVector(8, 8, 110), Wood, FRotator(0, 0, s * 20)); // struts
	Part(0, FVector(-230, 0, 70), FVector(60, 260, 6), Cloth);                             // tail
	Part(0, FVector(-240, 0, 110), FVector(50, 6, 80), Flags[0]);                          // fin
	Part(1, FVector(60, 0, 75), FVector(22, 22, 14), Brass);                               // the cup holder
}

void AStronkiePlush::BeginPlay()
{
	Super::BeginPlay();
	Build();
	T = FMath::FRand() * 10.f;
	if (!bHomeSet) { HomeYaw = IdleYaw = GetActorRotation().Yaw; }
	BlinkTimer = FMath::FRandRange(1.f, 4.f); HopTimer = FMath::FRandRange(6.f, 14.f); EarTimer = FMath::FRandRange(3.f, 9.f);
}

void AStronkiePlush::SetGlow(bool bOn)
{
	bGlow = bOn;
	for (UMaterialInstanceDynamic* M : EarMats)
		if (M) M->SetVectorParameterValue(TEXT("Color"), bOn ? FLinearColor(0.6f, 0.95f, 1.f) * 2.f : Look.Body);
}

void AStronkiePlush::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	T += DeltaTime;
	// soft idle bounce, like a plush toy breathing (slow and deep for a sleeping beast, none for a glider)
	const float S = Look.bGlider ? 1.f : (Look.bBeast ? 1.f + 0.04f * FMath::Sin(T * 1.1f) : 1.f + 0.025f * FMath::Sin(T * 2.6f));
	BodyPivot->SetRelativeScale3D(FVector(1.f / FMath::Sqrt(S), 1.f / FMath::Sqrt(S), S));
	if (bGlow)
		for (UMaterialInstanceDynamic* M : EarMats)
			if (M) M->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.5f, 0.9f, 1.f) * (1.6f + 0.6f * FMath::Sin(T * 5.f)));
	if (Look.bGlider || Look.bBeast || IsHidden()) return;

	// --- Alive: weight shift (a slow lean), sometimes a little hop, ears wiggle, eyes blink
	const float H = Look.Height;
	float HopZ = 0.f;
	HopTimer -= DeltaTime;
	if (HopTimer <= 0.f) { HopLeft = 0.42f; HopTimer = FMath::FRandRange(7.f, 15.f); }
	if (HopLeft > 0.f) { HopLeft -= DeltaTime; HopZ = H * 0.1f * FMath::Sin(PI * FMath::Clamp(1.f - HopLeft / 0.42f, 0.f, 1.f)); }
	BodyPivot->SetRelativeLocationAndRotation(FVector(0.f, 0.f, HopZ), FRotator(1.5f * FMath::Sin(T * 0.45f), 0.f, 2.6f * FMath::Sin(T * 0.6f)));
	EarTimer -= DeltaTime;
	if (EarTimer <= 0.f) { EarLeft = 0.9f; EarTimer = FMath::FRandRange(4.f, 10.f); }
	if (EarLeft > 0.f || EarParts.Num() == 0)
	{
		EarLeft -= DeltaTime;
		const float W = EarLeft > 0.f ? 12.f * FMath::Sin(T * 22.f) * EarLeft : 0.f;
		for (int32 i = 0; i < EarParts.Num(); ++i)
			if (EarParts[i] && EarRot.IsValidIndex(i)) EarParts[i]->SetRelativeRotation(EarRot[i] + FRotator(0.f, 0.f, W));
	}
	BlinkTimer -= DeltaTime;
	if (BlinkTimer <= 0.f) { BlinkLeft = 0.14f; BlinkTimer = FMath::FRandRange(2.f, 5.5f); }
	if (BlinkLeft > 0.f) BlinkLeft -= DeltaTime;
	const bool bClose = BlinkLeft > 0.f && !Look.bSleeping;
	if (bClose != bEyesClosed)
	{
		bEyesClosed = bClose;
		for (int32 i = 0; i < EyeParts.Num(); ++i)
			if (EyeParts[i]) EyeParts[i]->SetRelativeScale3D(bClose ? EyeScale[i] * FVector(1.f, 1.f, 0.1f) : EyeScale[i]);
	}

	// --- Alive: look at the player when close, glance around when not, talk = face the speaker
	float Want = IdleYaw;
	const APawn* Pl = UGameplayStatics::GetPlayerPawn(this, 0);
	if (FaceHold > 0.f && bFace) { FaceHold -= DeltaTime; const FVector D = FaceTarget - GetActorLocation(); if (D.SizeSquared2D() > 1.f) Want = D.Rotation().Yaw; }
	else if (Pl && FVector::DistSquared2D(Pl->GetActorLocation(), GetActorLocation()) < 520.f * 520.f && !Look.bSleeping)
		Want = (Pl->GetActorLocation() - GetActorLocation()).Rotation().Yaw;
	else
	{
		IdleTimer -= DeltaTime;
		if (IdleTimer <= 0.f) { IdleYaw = HomeYaw + FMath::FRandRange(-40.f, 40.f); IdleTimer = FMath::FRandRange(2.5f, 6.f); }
		Want = IdleYaw;
	}
	const FRotator R = GetActorRotation();
	SetActorRotation(FRotator(0.f, FMath::FixedTurn(R.Yaw, Want, 150.f * DeltaTime), 0.f));
}

// ======================================================================= adventure: story file

AStronkieAdventureGameMode::AStronkieAdventureGameMode()
{
}

bool AStronkieAdventureGameMode::LoadStory()
{
	if (ChapterFiles.Num() > 0)
	{
		LoadedChapter = FMath::Clamp(CurrentChapter(), 1, ChapterFiles.Num());
		StoryFile = ChapterFiles[LoadedChapter - 1];
	}
	if (Story.IsValid() && LoadedName == StoryFile) return true;
	const FString Path = FPaths::ProjectContentDir() / TEXT("StronkieData/Story") / StoryFile;
	FString Text;
	if (!FFileHelper::LoadFileToString(Text, *Path))
	{
		UE_LOG(LogStronkie, Error, TEXT("Story file not found: %s"), *Path);
		return false;
	}
	TSharedPtr<FJsonObject> Obj;
	if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Obj) || !Obj.IsValid())
	{
		UE_LOG(LogStronkie, Error, TEXT("Story file has a JSON error: %s"), *Path);
		return false;
	}
	Story = Obj;
	LoadedName = StoryFile;
	ItemDefs.Reset(); HotspotDefs.Reset(); NpcDefs.Reset(); Dialogues.Reset(); TributeIds.Reset();
	const TSharedPtr<FJsonObject>* Sub = nullptr;
	if (Story->TryGetObjectField(TEXT("items"), Sub))
		for (const auto& P : (*Sub)->Values) ItemDefs.Add(FString(*P.Key), P.Value->AsObject());
	if (Story->TryGetObjectField(TEXT("dialogues"), Sub))
		for (const auto& P : (*Sub)->Values) Dialogues.Add(FString(*P.Key), P.Value->AsObject());
	if (Story->TryGetObjectField(TEXT("characters"), Sub))
		for (const auto& P : (*Sub)->Values) NpcDefs.Add(FString(*P.Key), P.Value->AsObject());
	const TArray<TSharedPtr<FJsonValue>>* Arr = nullptr;
	if (Story->TryGetArrayField(TEXT("hotspots"), Arr))
		for (const auto& V : *Arr)
		{
			const TSharedPtr<FJsonObject> H = V->AsObject();
			if (H.IsValid()) HotspotDefs.Add(JField(H, TEXT("id")), H);
		}
	ScanTributes(MakeShared<FJsonValueObject>(Story));
	// tributes are counted over the whole game: every chapter's file
	for (const FString& Other : ChapterFiles)
	{
		if (Other == StoryFile) continue;
		FString OtherText;
		TSharedPtr<FJsonObject> OtherObj;
		if (FFileHelper::LoadFileToString(OtherText, *(FPaths::ProjectContentDir() / TEXT("StronkieData/Story") / Other)) &&
			FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(OtherText), OtherObj) && OtherObj.IsValid())
			ScanTributes(MakeShared<FJsonValueObject>(OtherObj));
	}
	UE_LOG(LogStronkie, Log, TEXT("Story %s: %d items, %d hotspots, %d characters, %d dialogues, %d tributes"),
		*StoryFile, ItemDefs.Num(), HotspotDefs.Num(), NpcDefs.Num(), Dialogues.Num(), TributeIds.Num());
	return true;
}

int32 AStronkieAdventureGameMode::CurrentChapter() const
{
	UStronkieSubsystem* K = Kit();
	if (!K || K->bNewGame) return 1;
	int32 N = K->GetSave()->GetProgress(TEXT("story.chapter"));
	if (N <= 0) N = K->GetSave()->GetProgress(TEXT("story.chapter_done")) > 0 ? 2 : 1;   // saves from before chapters
	return N;
}

void AStronkieAdventureGameMode::GoToChapter(int32 N)
{
	UStronkieSubsystem* K = Kit();
	if (!K) return;
	K->GetSave()->SetProgress(TEXT("story.chapter"), FMath::Max(1, N), false);
	K->GetSave()->Data.StorySpot.Reset();
	K->GetSave()->Data.bHasPlayerPos = false;
	bHaveSafe = false;
	K->GetSave()->Save();
	K->bNewGame = false;
	Queue.Reset();
	K->StartGame();
}

void AStronkieAdventureGameMode::ScanTributes(const TSharedPtr<FJsonValue>& V)
{
	// every ["tribute", id, name] action and every hotspot/character with "tribute": id counts
	if (!V.IsValid()) return;
	if (V->Type == EJson::Array)
	{
		const TArray<TSharedPtr<FJsonValue>>& A = V->AsArray();
		if (A.Num() >= 2 && JStr(A[0]) == TEXT("tribute"))
			TributeIds.Add(JStr(A[1]), A.IsValidIndex(2) ? JStr(A[2]) : JStr(A[1]));
		for (const auto& E : A) ScanTributes(E);
	}
	else if (V->Type == EJson::Object)
	{
		const TSharedPtr<FJsonObject> O = V->AsObject();
		FString T;
		if (O->TryGetStringField(TEXT("tribute"), T))
		{
			FString N = JField(O, TEXT("tribute_name"));
			TributeIds.Add(T, N.IsEmpty() ? JField(O, TEXT("name")) : N);
		}
		for (const auto& P : O->Values) ScanTributes(P.Value);
	}
}

FTransform AStronkieAdventureGameMode::GetPlayerSpawn() const
{
	AStronkieAdventureGameMode* Self = const_cast<AStronkieAdventureGameMode*>(this);
	Self->LoadStory();
	// CONTINUE: the exact place you were standing (same chapter), checked so you never start inside something
	if (UStronkieSubsystem* KS = Kit())
	{
		const FStronkieSaveData& SD = KS->GetSave()->Data;
		if (!KS->bNewGame && SD.bHasPlayerPos && SD.PlayerChapter == LoadedChapter && Scene)
		{
			const FVector Safe = FindSafe(SD.PlayerPos);
			UE_LOG(LogStronkie, Log, TEXT("Continue at the saved position %s -> %s"), *SD.PlayerPos.ToCompactString(), *Safe.ToCompactString());
			return FTransform(FRotator(0.f, SD.PlayerYaw, 0.f), Safe);
		}
	}
	FString SpotName;
	if (UStronkieSubsystem* K = Kit()) SpotName = K->GetSave()->Data.StorySpot;
	if (SpotName.IsEmpty() && Story.IsValid())
	{
		const TSharedPtr<FJsonObject>* Start = nullptr;
		if (Story->TryGetObjectField(TEXT("start"), Start)) SpotName = JField(*Start, TEXT("spot"));
	}
	FTransform T;
	if (Scene && !SpotName.IsEmpty() && Scene->FindSpot(FName(*SpotName), T))
	{
		T.SetLocation(FindSafe(T.GetLocation()));
		return T;
	}
	float Yaw = 0.f;
	const FVector Safe = SafeSpotLocation(&Yaw);
	return FTransform(FRotator(0.f, Yaw, 0.f), Safe);
}

// ======================================================================= safe spawn / unstuck

bool AStronkieAdventureGameMode::IsSafeSpot(const FVector& Where, FVector& OutCenter) const
{
	UWorld* W = GetWorld();
	if (!W) return false;
	if (Scene && Scene->ZoneWeight(TEXT("nospawn"), Where) > 0.f) return false;
	// find the ground under it
	FHitResult Hit;
	FCollisionQueryParams Q(TEXT("StronkieSafe"), false);
	if (APawn* Pl = UGameplayStatics::GetPlayerPawn(this, 0)) Q.AddIgnoredActor(Pl);
	if (!W->LineTraceSingleByChannel(Hit, Where + FVector(0, 0, 250.f), Where - FVector(0, 0, 600.f), ECC_WorldStatic, Q)) return false;
	if (Scene && Scene->ZoneWeight(TEXT("nospawn"), Hit.ImpactPoint) > 0.f) return false;
	OutCenter = Hit.ImpactPoint + FVector(0, 0, 100.f);
	// is there room for the player's body?
	return !W->OverlapBlockingTestByChannel(OutCenter, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(44.f, 92.f), Q);
}

FVector AStronkieAdventureGameMode::SafeSpotLocation(float* OutYaw) const
{
	FString Name = TEXT("safe_spawn");
	if (Story.IsValid())
	{
		const FString S = JField(Story, TEXT("safe_spot"));
		if (!S.IsEmpty()) Name = S;
		// "safe_spots": [{"if": [...], "spot": "x"}, ...] first match wins (e.g. up in the mountains after the flight)
		const TArray<TSharedPtr<FJsonValue>>* List = nullptr;
		if (Story->TryGetArrayField(TEXT("safe_spots"), List))
			for (const auto& V : *List)
			{
				const TSharedPtr<FJsonObject> O = V->AsObject();
				const TArray<TSharedPtr<FJsonValue>>* C = nullptr;
				if (O.IsValid() && (!O->TryGetArrayField(TEXT("if"), C) || CheckConds(C))) { Name = JField(O, TEXT("spot")); break; }
			}
	}
	FTransform T;
	if (Scene && Scene->FindSpot(FName(*Name), T))
	{
		if (OutYaw) *OutYaw = T.Rotator().Yaw;
		return T.GetLocation() + FVector(0, 0, 100.f);
	}
	if (OutYaw) *OutYaw = 0.f;
	return Scene ? Scene->PlayerStart : FVector(0, -1200, 120);
}

FVector AStronkieAdventureGameMode::FindSafe(const FVector& InWant) const
{
	FVector C, Want = InWant;
	// a save inside a no-spawn place (the fountain) goes to the safe spawn spot (Village Square, in front of Elder Zooma's hut)
	if (Scene && Scene->ZoneWeight(TEXT("nospawn"), Want) > 0.f)
	{
		UE_LOG(LogStronkie, Warning, TEXT("Saved position %s is inside a no-spawn place - moved to the safe spawn spot"), *Want.ToCompactString());
		Want = SafeSpotLocation();
	}
	if (IsSafeSpot(Want, C)) return C;
	// look around it, closest first
	for (float R = 120.f; R <= 1200.f; R += 120.f)
		for (int32 a = 0; a < 16; ++a)
		{
			const FVector P = Want + FRotator(0.f, a * 22.5f, 0.f).Vector() * R;
			if (IsSafeSpot(P, C)) return C;
		}
	UE_LOG(LogStronkie, Warning, TEXT("No safe ground near %s - using the safe spawn spot"), *Want.ToCompactString());
	return SafeSpotLocation();
}

void AStronkieAdventureGameMode::Unstuck(bool bToVillage)
{
	AStronkieCharacter* P = Player();
	if (!P) return;
	float Yaw = P->GetActorRotation().Yaw;
	FVector To = (bHaveSafe && !bToVillage) ? LastSafe : SafeSpotLocation(&Yaw);
	To = FindSafe(To);
	P->StopWalking();
	P->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	P->TeleportToSpot(To, Yaw);
	if (UStronkieSubsystem* K = Kit())
	{
		K->GetUI()->FadeTo(1.f, 0.f); K->GetUI()->FadeTo(0.f, 0.6f);
		K->GetUI()->ShowMessage(TEXT("UNSTUCK!"), FLinearColor(0.6f, 0.9f, 1.f), 2.f);
	}
	AreaCheck = 0.f;
}

void AStronkieAdventureGameMode::RememberPosition(float Dt)
{
	AStronkieCharacter* P = Player();
	UStronkieSubsystem* K = Kit();
	if (!P || !K || Wait == EWait::Fly || Wait == EWait::Dance) return;
	SafeTimer -= Dt;
	if (SafeTimer <= 0.f)
	{
		SafeTimer = 0.75f;
		FVector C;
		if (P->GetCharacterMovement()->IsMovingOnGround() && IsSafeSpot(P->GetActorLocation(), C))
		{
			LastSafe = C; LastSafeYaw = P->GetActorRotation().Yaw; bHaveSafe = true;
		}
	}
	SaveTimer -= Dt;
	if (SaveTimer <= 0.f && bHaveSafe && FVector::Dist(LastSafe, LastSaved) > 150.f)
	{
		SaveTimer = 4.f;
		FStronkieSaveData& D = K->GetSave()->Data;
		D.bHasPlayerPos = true; D.PlayerPos = LastSafe; D.PlayerYaw = LastSafeYaw; D.PlayerChapter = LoadedChapter;
		K->GetSave()->Save();
		LastSaved = LastSafe;
	}
}

void AStronkieAdventureGameMode::EndPlay(const EEndPlayReason::Type Reason)
{
	if (UStronkieSubsystem* K = Kit())
		if (bHaveSafe && Wait != EWait::Fly && !HasFlag(TEXT("chapter_moving")))
		{
			FStronkieSaveData& D = K->GetSave()->Data;
			if (D.PlayerChapter == LoadedChapter || !D.bHasPlayerPos)
			{
				D.bHasPlayerPos = true; D.PlayerPos = LastSafe; D.PlayerYaw = LastSafeYaw; D.PlayerChapter = LoadedChapter;
				K->GetSave()->Save();
			}
		}
	Super::EndPlay(Reason);
}

// ======================================================================= flags, items, conditions

bool AStronkieAdventureGameMode::HasFlag(const FString& Flag) const
{
	UStronkieSubsystem* K = Kit();
	return K && K->GetSave()->GetProgress(TEXT("story.") + Flag) > 0;
}

void AStronkieAdventureGameMode::SetFlag(const FString& Flag, bool bOn)
{
	if (UStronkieSubsystem* K = Kit()) K->GetSave()->SetProgress(TEXT("story.") + Flag, bOn ? 1 : 0);
	RefreshWorld();
}

bool AStronkieAdventureGameMode::HasItem(const FString& Item) const
{
	UStronkieSubsystem* K = Kit();
	return K && K->GetSave()->Data.Inventory.Contains(Item);
}

void AStronkieAdventureGameMode::GiveItem(const FString& Item)
{
	UStronkieSubsystem* K = Kit();
	if (!K || HasItem(Item)) return;
	K->GetSave()->Data.Inventory.Add(Item);
	K->GetSave()->Save();
	K->GetAudio()->PlaySfx(TEXT("coin"), 0.6f, 0.f, 1.25f);
	K->GetUI()->ShowMessage(FString::Printf(TEXT("+ %s"), *ItemName(Item)), StronkieStyle::Gold(), 2.f);
	RebuildInventory();
	RefreshWorld();
}

void AStronkieAdventureGameMode::TakeItem(const FString& Item)
{
	UStronkieSubsystem* K = Kit();
	if (!K) return;
	K->GetSave()->Data.Inventory.Remove(Item);
	K->GetSave()->Save();
	if (SelectedItem == Item) SelectedItem.Reset();
	RebuildInventory();
	RefreshWorld();
}

bool AStronkieAdventureGameMode::CheckCond(const FString& C0) const
{
	FString C = C0.TrimStartAndEnd();
	bool bNot = false;
	if (C.StartsWith(TEXT("!"))) { bNot = true; C.RightChopInline(1); }
	bool bR = false;
	if (C.IsEmpty()) bR = true;
	else if (C.StartsWith(TEXT("has:"))) bR = HasItem(C.RightChop(4));
	else if (C.StartsWith(TEXT("tribute:"))) { UStronkieSubsystem* K = Kit(); bR = K && K->GetSave()->GetProgress(TEXT("tribute.") + C.RightChop(8)) > 0; }
	else bR = HasFlag(C);
	return bNot ? !bR : bR;
}

bool AStronkieAdventureGameMode::CheckConds(const TArray<TSharedPtr<FJsonValue>>* Conds) const
{
	if (!Conds) return true;
	for (const auto& V : *Conds) if (!CheckCond(JStr(V))) return false;
	return true;
}

FString AStronkieAdventureGameMode::ItemName(const FString& Item) const
{
	if (const TSharedPtr<FJsonObject>* D = ItemDefs.Find(Item))
	{
		const FString N = JField(*D, TEXT("name"));
		if (!N.IsEmpty()) return N;
	}
	return Item;
}

int32 AStronkieAdventureGameMode::TributesFound() const
{
	UStronkieSubsystem* K = Kit();
	if (!K) return 0;
	int32 N = 0;
	for (const auto& P : TributeIds) if (K->GetSave()->GetProgress(TEXT("tribute.") + P.Key) > 0) ++N;
	return N;
}

void AStronkieAdventureGameMode::MarkTribute(const FString& Id, const FString& Name)
{
	UStronkieSubsystem* K = Kit();
	if (!K || Id.IsEmpty() || K->GetSave()->GetProgress(TEXT("tribute.") + Id) > 0) return;
	K->GetSave()->SetProgress(TEXT("tribute.") + Id, 1);
	const int32 Found = TributesFound();
	K->GetUI()->ShowMessage(FString::Printf(TEXT("TRIBUTE FOUND  %d / %d\n%s"), Found, TributesTotal(), *(Name.IsEmpty() ? Id : Name)), StronkieStyle::Cyan(), 3.f);
	K->GetAudio()->PlaySfx(TEXT("menu_select"), 0.7f);
	if (Found >= 1) K->GetSave()->AwardMedal(TEXT("tribute_first"));
	if (Found >= 10) K->GetSave()->AwardMedal(TEXT("tribute_hunter"));
	if (Found >= TributesTotal() && TributesTotal() > 0) K->GetSave()->AwardMedal(TEXT("tribute_master"));
}

// ======================================================================= world state from flags

void AStronkieAdventureGameMode::RefreshWorld()
{
	if (!Story.IsValid()) return;
	// world groups: "groups": { "moonflower_open": ["moonflower_bloomed"], ... }
	const TSharedPtr<FJsonObject>* Groups = nullptr;
	if (Scene && Story->TryGetObjectField(TEXT("groups"), Groups))
	{
		for (const auto& P : (*Groups)->Values)
		{
			const TArray<TSharedPtr<FJsonValue>>* C = nullptr;
			if (P.Value->TryGetArray(C)) Scene->SetGroupVisible(FName(*P.Key), CheckConds(C));
		}
	}
	// hotspots: "if": [...] = only there when true
	for (const auto& P : Hotspots)
	{
		if (!P.Value) continue;
		const TSharedPtr<FJsonObject>* D = HotspotDefs.Find(P.Key);
		const TArray<TSharedPtr<FJsonValue>>* C = nullptr;
		const bool bOn = !(D && (*D)->TryGetArrayField(TEXT("if"), C)) || CheckConds(C);
		P.Value->SetActive(bOn);
	}
	// characters: "places": [ {"if": [...], "spot": "x"}, ... ] first match wins, "hidden" spot hides them
	for (const auto& P : Npcs)
	{
		AActor* A = P.Value;
		const TSharedPtr<FJsonObject>* D = NpcDefs.Find(P.Key);
		if (!A || !D) continue;
		const TArray<TSharedPtr<FJsonValue>>* Places = nullptr;
		if (!(*D)->TryGetArrayField(TEXT("places"), Places)) continue;
		FString Want = TEXT("hidden");
		for (const auto& PV : *Places)
		{
			const TSharedPtr<FJsonObject> PO = PV->AsObject();
			const TArray<TSharedPtr<FJsonValue>>* C = nullptr;
			if (PO.IsValid() && (!PO->TryGetArrayField(TEXT("if"), C) || CheckConds(C))) { Want = JField(PO, TEXT("spot")); break; }
		}
		if (NpcSpotNow.FindRef(P.Key) == Want) continue;
		NpcSpotNow.Add(P.Key, Want);
		FTransform T;
		const bool bNotHere = Want == TEXT("hidden") || !Scene || !Scene->FindSpot(FName(*Want), T);
		A->SetActorHiddenInGame(bNotHere);
		if (AStronkieHotspot* H = Hotspots.FindRef(P.Key)) H->SetActive(!bNotHere);
		if (!bNotHere)
		{
			float Z = 0.f;
			if (AStronkieCharacter* C = Cast<AStronkieCharacter>(A)) Z = 92.f * C->GetActorScale3D().Z;
			A->SetActorLocationAndRotation(T.GetLocation() + FVector(0, 0, Z), T.Rotator());
			if (AStronkiePlush* PL = Cast<AStronkiePlush>(A)) PL->SetHomeYaw(T.Rotator().Yaw);
			HumanHome.Add(P.Key, T.Rotator().Yaw);
		}
	}
	ApplyNight(HasFlag(TEXT("night")));
	ApplyLooks();
}

void AStronkieAdventureGameMode::ApplyNight(bool bNight)
{
	if (bNightApplied == bNight) return;
	bNightApplied = bNight;
	for (TActorIterator<AStronkieSky> It(GetWorld()); It; ++It) It->SetNight(bNight);
}

// ======================================================================= spawning

void AStronkieAdventureGameMode::ResetStory()
{
	UStronkieSubsystem* K = Kit();
	if (!K) return;
	FStronkieSaveData& D = K->GetSave()->Data;
	TArray<FString> Keys;
	for (const auto& P : D.Progress) if (P.Key.StartsWith(TEXT("story."))) Keys.Add(P.Key);
	for (const FString& Key : Keys) D.Progress.Remove(Key);
	D.Inventory.Reset();
	D.StorySpot.Reset();
	D.bHasPlayerPos = false;
	D.Progress.Add(TEXT("story.started"), 1);
	K->GetSave()->Save();
}

void AStronkieAdventureGameMode::SpawnPickups()
{
	// (no coins in an adventure) - load the story and put its characters and hotspots in the world
	LoadStory();
	SpawnStoryActors();
}

void AStronkieAdventureGameMode::SpawnStoryActors()
{
	if (!Story.IsValid() || !Scene) return;
	UWorld* W = GetWorld();
	FActorSpawnParameters SP;
	SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	// characters
	for (const auto& P : NpcDefs)
	{
		const TSharedPtr<FJsonObject>& D = P.Value;
		AActor* A = nullptr;
		const FTransform Hidden(FVector(0, 0, -50000));
		if (JField(D, TEXT("type")) == TEXT("human"))
		{
			AStronkieCharacter* C = W->SpawnActorDeferred<AStronkieCharacter>(AStronkieCharacter::StaticClass(), Hidden, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
			if (!C) continue;
			C->bShowcase = true;
			C->AutoPossessAI = EAutoPossessAI::Disabled;
			C->LookMesh = JField(D, TEXT("mesh"));
			const TArray<TSharedPtr<FJsonValue>>* Cols = nullptr;
			if (D->TryGetArrayField(TEXT("colors"), Cols))
				for (const auto& CV : *Cols) C->LookColors.Add(JColor(CV->AsArray()));
			double Scale = 1.0;
			if (D->TryGetNumberField(TEXT("scale"), Scale)) C->LookScale = (float)Scale;
			C->GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
			C->FinishSpawning(Hidden);
			A = C;
		}
		else
		{
			AStronkiePlush* PL = W->SpawnActorDeferred<AStronkiePlush>(AStronkiePlush::StaticClass(), Hidden, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
			if (!PL) continue;
			const TSharedPtr<FJsonObject>* L = nullptr;
			if (D->TryGetObjectField(TEXT("plush"), L))
			{
				double N = 0; bool B = false;
				const TArray<TSharedPtr<FJsonValue>>* CA = nullptr;
				if ((*L)->TryGetNumberField(TEXT("height"), N)) PL->Look.Height = (float)N;
				if ((*L)->TryGetArrayField(TEXT("body"), CA)) PL->Look.Body = JColor(*CA);
				if ((*L)->TryGetArrayField(TEXT("belly"), CA)) PL->Look.Belly = JColor(*CA);
				if ((*L)->TryGetArrayField(TEXT("hat_color"), CA)) PL->Look.HatColor = JColor(*CA);
				if ((*L)->TryGetArrayField(TEXT("apron_color"), CA)) PL->Look.ApronColor = JColor(*CA);
				if ((*L)->TryGetArrayField(TEXT("scarf_color"), CA)) PL->Look.ScarfColor = JColor(*CA);
				if ((*L)->TryGetNumberField(TEXT("ears"), N)) PL->Look.Ears = (int32)N;
				if ((*L)->TryGetBoolField(TEXT("goggles"), B)) PL->Look.bGoggles = B;
				if ((*L)->TryGetBoolField(TEXT("hat"), B)) PL->Look.bHat = B;
				if ((*L)->TryGetBoolField(TEXT("apron"), B)) PL->Look.bApron = B;
				if ((*L)->TryGetBoolField(TEXT("scarf"), B)) PL->Look.bScarf = B;
				if ((*L)->TryGetBoolField(TEXT("stick"), B)) PL->Look.bStick = B;
				if ((*L)->TryGetBoolField(TEXT("bunny_head"), B)) PL->Look.bBunnyHead = B;
				if ((*L)->TryGetBoolField(TEXT("waistcoat"), B)) PL->Look.bWaistcoat = B;
				if ((*L)->TryGetBoolField(TEXT("gnome"), B)) PL->Look.bGnome = B;
				if ((*L)->TryGetBoolField(TEXT("glasses"), B)) PL->Look.bGlasses = B;
				if ((*L)->TryGetArrayField(TEXT("glasses_color"), CA)) PL->Look.GlassesColor = JColor(*CA);
				if ((*L)->TryGetBoolField(TEXT("satchel"), B)) PL->Look.bSatchel = B;
				if ((*L)->TryGetBoolField(TEXT("sleeping"), B)) PL->Look.bSleeping = B;
				if ((*L)->TryGetBoolField(TEXT("beast"), B)) PL->Look.bBeast = B;
				if ((*L)->TryGetBoolField(TEXT("glider"), B)) PL->Look.bGlider = B;
				if ((*L)->TryGetBoolField(TEXT("sail"), B)) PL->Look.bSail = B;
				if ((*L)->TryGetArrayField(TEXT("ear_inner"), CA)) PL->Look.EarInner = JColor(*CA);
			}
			PL->FinishSpawning(Hidden);
			PL->Build();
			A = PL;
		}
		Npcs.Add(P.Key, A);
		// every character is also a hotspot
		AStronkieHotspot* H = W->SpawnActor<AStronkieHotspot>(AStronkieHotspot::StaticClass(), Hidden, SP);
		if (H)
		{
			double R = 170.0, CR = 70.0;
			D->TryGetNumberField(TEXT("radius"), R);
			D->TryGetNumberField(TEXT("click"), CR);
			H->Setup(P.Key, JField(D, TEXT("name")), (float)R, (float)CR);
			H->Follow = A;
			H->FollowZ = JField(D, TEXT("type")) == TEXT("human") ? 0.f : 50.f;
			Hotspots.Add(P.Key, H);
		}
	}
	// hotspots (objects, doors, tributes)
	for (const auto& P : HotspotDefs)
	{
		const TSharedPtr<FJsonObject>& D = P.Value;
		FTransform T;
		const FString SpotName = JField(D, TEXT("spot"));
		FVector Loc;
		const TArray<TSharedPtr<FJsonValue>>* At = nullptr;
		if (D->TryGetArrayField(TEXT("at"), At) && At->Num() >= 3)
			Loc = FVector((*At)[0]->AsNumber(), (*At)[1]->AsNumber(), (*At)[2]->AsNumber());
		else if (Scene->FindSpot(FName(*(SpotName.IsEmpty() ? P.Key : SpotName)), T))
			Loc = T.GetLocation();
		else
		{
			UE_LOG(LogStronkie, Warning, TEXT("Hotspot %s has no place (spot / at)"), *P.Key);
			continue;
		}
		AStronkieHotspot* H = W->SpawnActor<AStronkieHotspot>(AStronkieHotspot::StaticClass(), FTransform(Loc), SP);
		if (!H) continue;
		double R = 180.0, CR = 90.0;
		D->TryGetNumberField(TEXT("radius"), R);
		D->TryGetNumberField(TEXT("click"), CR);
		H->Setup(P.Key, JField(D, TEXT("name")), (float)R, (float)CR);
		const FString Stand = JField(D, TEXT("stand"));
		if (!Stand.IsEmpty() && Scene->FindSpot(FName(*Stand), T)) { H->bHasStand = true; H->StandAt = T.GetLocation(); }
		double Touch = 0.0;
		if (D->TryGetNumberField(TEXT("touch"), Touch) && Touch > 0.0) TouchDist.Add(P.Key, (float)Touch);
		Hotspots.Add(P.Key, H);
	}
	if (UStronkieSubsystem* K = Kit()) K->GetSave()->SetProgress(TEXT("tributes_total"), TributeIds.Num(), false);
	RefreshWorld();
	SpawnTownsfolk();
}

void AStronkieAdventureGameMode::SpawnTownsfolk()
{
	UWorld* W = GetWorld();
	if (!W || !Scene) return;
	// villagers in their own colours (cloth, never shiny): they walk their rounds, stop, look around, walk on
	static const FLinearColor Shirts[8] = { FLinearColor(0.55f, 0.18f, 0.12f), FLinearColor(0.2f, 0.35f, 0.55f), FLinearColor(0.35f, 0.45f, 0.2f), FLinearColor(0.6f, 0.45f, 0.2f),
		FLinearColor(0.45f, 0.25f, 0.55f), FLinearColor(0.7f, 0.6f, 0.45f), FLinearColor(0.25f, 0.3f, 0.32f), FLinearColor(0.65f, 0.3f, 0.4f) };
	for (int32 i = 0; i < Scene->TownsfolkRoutes.Num(); ++i)
	{
		const TArray<FVector>& Route = Scene->TownsfolkRoutes[i];
		if (Route.Num() < 2) continue;
		const FTransform T(FRotator::ZeroRotator, Route[0] + FVector(0, 0, 100.f));
		AStronkieCharacter* C = W->SpawnActorDeferred<AStronkieCharacter>(AStronkieCharacter::StaticClass(), T, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
		if (!C) continue;
		C->bShowcase = true;
		C->AutoPossessAI = EAutoPossessAI::Spawned;
		C->AIControllerClass = AAIController::StaticClass();
		C->LookMesh = (i % 2) ? TEXT("quinn") : TEXT("manny");
		C->LookColors = { Shirts[i % 8], Shirts[(i * 3 + 2) % 8] * 0.6f };
		C->LookScale = 0.94f + 0.03f * (i % 4);
		C->GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
		C->FinishSpawning(T);
		if (!C->GetController()) C->SpawnDefaultController();
		UCharacterMovementComponent* M = C->GetCharacterMovement();
		M->MaxWalkSpeed = 120.f + 15.f * (i % 3);
		M->bOrientRotationToMovement = true;
		M->RotationRate = FRotator(0.f, 300.f, 0.f);
		C->bUseControllerRotationYaw = false;
		FTownie Tn; Tn.C = C; Tn.Route = Route; Tn.Wait = FMath::FRandRange(0.f, 3.f); Tn.Last = T.GetLocation();
		Townsfolk.Add(Tn);
	}
	UE_LOG(LogStronkie, Log, TEXT("Townspeople: %d"), Townsfolk.Num());
}

void AStronkieAdventureGameMode::TickTownsfolk(float Dt)
{
	AStronkieCharacter* P = Player();
	for (FTownie& T : Townsfolk)
	{
		AStronkieCharacter* C = T.C.Get();
		if (!C) continue;
		const FVector Pos = C->GetActorLocation();
		if (T.Wait > 0.f)
		{
			// standing still: look around a little
			T.Wait -= Dt;
			if (FMath::Fmod(T.Wait, 2.5f) < Dt) C->SetActorRotation(FRotator(0.f, C->GetActorRotation().Yaw + FMath::FRandRange(-70.f, 70.f), 0.f));
			continue;
		}
		const FVector Target = T.Route[T.Next % T.Route.Num()];
		FVector D = Target - Pos; D.Z = 0.f;
		if (D.Size() < 90.f)
		{
			T.Next = (T.Next + 1) % T.Route.Num();
			T.Wait = FMath::FRandRange(2.5f, 8.f);   // stop at the stall, the well, a door ...
			continue;
		}
		// let the player pass
		if (P && FVector::Dist2D(P->GetActorLocation(), Pos) < 160.f && FVector::DotProduct((P->GetActorLocation() - Pos).GetSafeNormal2D(), D.GetSafeNormal2D()) > 0.5f) continue;
		C->AddMovementInput(D.GetSafeNormal(), 0.6f);
		// stuck at something: on to the next place
		T.Check += Dt;
		if (T.Check > 3.f)
		{
			if (FVector::Dist2D(Pos, T.Last) < 40.f) T.Next = (T.Next + 1) % T.Route.Num();
			T.Last = Pos; T.Check = 0.f;
		}
	}
}

// ======================================================================= begin play / tick

void AStronkieAdventureGameMode::BeginPlay()
{
	UStronkieSubsystem* K = Kit();
	const bool bNew = K ? (K->bNewGame || K->GetSave()->GetProgress(TEXT("story.started")) == 0) : true;
	if (K && bNew) ResetStory();
	Super::BeginPlay();
	if (!K) return;
	K->bAdventureCursor = true;
	bStartIntro = bNew;
	K->bNewGame = false;   // a restart from the pause menu continues
	// a chapter's start actions run once: chapter 1 on NEW GAME, later chapters the first time you get there
	const FString StartFlag = FString::Printf(TEXT("chapter%d_started"), LoadedChapter);
	const bool bRunStart = Story.IsValid() && (LoadedChapter <= 1 ? bNew : !HasFlag(StartFlag));
	if (Story.IsValid()) K->GetSave()->SetProgress(TEXT("story.") + StartFlag, 1);
	if (bRunStart)
	{
		const TSharedPtr<FJsonObject>* Start = nullptr;
		const TArray<TSharedPtr<FJsonValue>>* Do = nullptr;
		if (Story->TryGetObjectField(TEXT("start"), Start) && (*Start)->TryGetArrayField(TEXT("do"), Do)) Enqueue(*Do);
	}
	RebuildInventory();
	RefreshWorld();
}

AStronkieCharacter* AStronkieAdventureGameMode::Player() const
{
	return Cast<AStronkieCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
}

AActor* AStronkieAdventureGameMode::NpcActor(const FString& Id) const
{
	const TObjectPtr<AActor>* A = Npcs.Find(Id.ToLower());
	if (!A) A = Npcs.Find(Id);
	return A ? A->Get() : nullptr;
}

AStronkieHotspot* AStronkieAdventureGameMode::HotspotFromActor(AActor* A) const
{
	if (!A) return nullptr;
	if (AStronkieHotspot* H = Cast<AStronkieHotspot>(A)) return H->bActive ? H : nullptr;
	for (const auto& P : Npcs)
		if (P.Value == A)
		{
			AStronkieHotspot* H = Hotspots.FindRef(P.Key);
			return (H && H->bActive) ? H : nullptr;
		}
	return nullptr;
}

bool AStronkieAdventureGameMode::IsBusy() const
{
	return Wait != EWait::None || Queue.Num() > 0;
}

void AStronkieAdventureGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UStronkieSubsystem* K = Kit();
	if (!K || bWaitShaders) return;
	const float Dt = FMath::Min((float)FApp::GetDeltaTime(), 0.1f);
	if (AreaShow > 0.f) AreaShow -= Dt;
	if (bPaused || K->GetUI()->WantsCursor()) return;   // pause menu / DEV menu open

	AStronkieCharacter* P = Player();
	if (P) P->bControlsLocked = IsBusy();
	TickTownsfolk(Dt);
	// events: the camera turns to what happens (who speaks, who runs, what drops)
	if (P && IsBusy() && Wait != EWait::Fly && Wait != EWait::Dance && Wait != EWait::Card)
	{
		FVector Tgt = FVector::ZeroVector;
		bool bTgt = false;
		if (Wait == EWait::Run && RunActor.IsValid()) { Tgt = RunActor->GetActorLocation() + FVector(0, 0, 35.f); bTgt = true; }
		else if (bFocusPoint) { Tgt = FocusPoint; bTgt = true; }
		else if (FocusActor.IsValid()) { Tgt = FocusActor->GetActorLocation() + FVector(0, 0, 35.f); bTgt = true; }
		APlayerController* PCF = UGameplayStatics::GetPlayerController(this, 0);
		if (bTgt && PCF && PCF->PlayerCameraManager)
		{
			const FVector Cam = PCF->PlayerCameraManager->GetCameraLocation();
			FRotator Want = (Tgt - Cam).Rotation();
			Want.Pitch = FMath::Clamp(FRotator::NormalizeAxis(Want.Pitch), -55.f, 40.f);
			FRotator CR = PCF->GetControlRotation();
			CR.Pitch = FRotator::NormalizeAxis(CR.Pitch);
			CR = FMath::RInterpTo(CR, Want, Dt, 4.5f);
			CR.Roll = 0.f;
			PCF->SetControlRotation(CR);
		}
	}
	else if (!IsBusy()) { FocusActor.Reset(); bFocusPoint = false; }
	UStronkieInput* In = K->GetInput();
	RememberPosition(Dt);
	// stuck? hold the right stick in (R3, or both sticks) - or F9 - for 3 seconds: back to the last safe place
	if (In->IsDown(EKeys::Gamepad_RightThumbstick) || In->IsDown(EKeys::F9))
	{
		StuckHold += Dt;
		if (StuckHold >= 3.f) { StuckHold = -999.f; if (Wait != EWait::Fly && Wait != EWait::Dance) Unstuck(false); }
	}
	else StuckHold = 0.f;

	// --- the story runs
	StepQueue(Dt);

	// --- Alive: people (Lyra ...) look at you when you come close, and glance around when you don't
	if (P && Wait != EWait::Dance && Wait != EWait::Fly)
		for (const auto& NP : Npcs)
		{
			AStronkieCharacter* Ch = Cast<AStronkieCharacter>(NP.Value.Get());
			if (!Ch || Ch->IsHidden()) continue;
			float& Glance = HumanGlance.FindOrAdd(NP.Key);
			float& Timer = HumanTimer.FindOrAdd(NP.Key);
			const float Home = HumanHome.FindRef(NP.Key);
			float Want;
			const FVector D = P->GetActorLocation() - Ch->GetActorLocation();
			if (D.SizeSquared2D() < 560.f * 560.f) Want = D.Rotation().Yaw;
			else
			{
				Timer -= Dt;
				if (Timer <= 0.f) { Glance = Home + FMath::FRandRange(-45.f, 45.f); Timer = FMath::FRandRange(3.f, 7.f); }
				Want = Glance;
			}
			const FRotator R = Ch->GetActorRotation();
			Ch->SetActorRotation(FRotator(0.f, FMath::FixedTurn(R.Yaw, Want, 110.f * Dt), 0.f));
		}

	// --- mouse: free look (aim with the middle of the screen) or the pointer (TAB / middle mouse button)
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (In->WasPressed(EKeys::Tab) || In->WasPressed(EKeys::MiddleMouseButton)) bPointerMode = !bPointerMode;
	const bool bFree = !bPointerMode && Wait != EWait::Choice && Wait != EWait::Card;
	if (UStronkieSubsystem* KF = Kit()) KF->bAdventureFreeLook = bFree;
	if (bFree && PC && !IsBusy())
	{
		// verbs without the pointer: 1 - 4 or the mouse wheel
		static const EVerb Verbs[4] = { EVerb::Walk, EVerb::Talk, EVerb::Look, EVerb::Use };
		static const FKey VK[4] = { EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four };
		for (int32 i = 0; i < 4; ++i) if (In->WasPressed(VK[i])) { Verb = Verbs[i]; SelectedItem.Reset(); }
		const int32 Cur = (int32)Verb;
		if (PC->WasInputKeyJustPressed(EKeys::MouseScrollDown)) { Verb = Verbs[(Cur + 1) % 4]; SelectedItem.Reset(); }
		if (PC->WasInputKeyJustPressed(EKeys::MouseScrollUp)) { Verb = Verbs[(Cur + 3) % 4]; SelectedItem.Reset(); }
	}
	HoverText.Reset();
	AStronkieHotspot* Hover = nullptr;
	FHitResult Hit;
	bool bHit = false;
	if (PC && bFree)
	{
		int32 VX = 0, VY = 0;
		PC->GetViewportSize(VX, VY);
		FVector WL, WD;
		if (VX > 0 && PC->DeprojectScreenPositionToWorld(VX * 0.5f, VY * 0.5f, WL, WD))
		{
			FCollisionQueryParams Q(TEXT("AdventureAim"), false);
			if (P) Q.AddIgnoredActor(P);
			bHit = GetWorld()->LineTraceSingleByChannel(Hit, WL, WL + WD * 20000.f, ECC_Visibility, Q);
		}
	}
	else if (PC) bHit = PC->GetHitResultUnderCursor(ECC_Visibility, false, Hit);
	if (bHit) Hover = HotspotFromActor(Hit.GetActor());
	if (Hover) HoverText = Hover->DisplayName;

	if (Wait == EWait::Say)
	{
		if (In->WasPressed(EKeys::LeftMouseButton) || In->State.bConfirm || In->WasPressed(EKeys::E) || In->WasPressed(EKeys::RightMouseButton)) Advance();
	}
	else if (Wait == EWait::Choice)
	{
		// keys / pad / joystick for the choices (the mouse clicks them directly)
		const FStronkieInputState& S = In->State;
		if (S.bMenuUp) ChoiceSel = (ChoiceSel + Choices.Num() - 1) % FMath::Max(1, Choices.Num());
		if (S.bMenuDown) ChoiceSel = (ChoiceSel + 1) % FMath::Max(1, Choices.Num());
		if (S.bConfirm || In->WasPressed(EKeys::E)) PickChoice(ChoiceSel);
		static const FKey Digits[9] = { EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five, EKeys::Six, EKeys::Seven, EKeys::Eight, EKeys::Nine };
		for (int32 i = 0; i < 9 && Wait == EWait::Choice; ++i) if (In->WasPressed(Digits[i])) PickChoice(i);
	}
	else if (Wait == EWait::Card)
	{
		if (SayAge > 0.6f && (In->WasPressed(EKeys::LeftMouseButton) || In->State.bConfirm)) Advance();
	}
	else if (!IsBusy() && P)
	{
		const bool bL = In->WasPressed(EKeys::LeftMouseButton);
		const bool bR = In->WasPressed(EKeys::RightMouseButton);
		if ((bL || bR) && Hover)
		{
			EVerb V = bR ? EVerb::Look : Verb;
			FString Item = bR ? FString() : SelectedItem;
			if (!Item.IsEmpty()) V = EVerb::Use;
			Interact(Hover->Id, V, Item);
		}
		else if (bL && bHit)
		{
			P->WalkTo(Hit.Location, 60.f);
			SelectedItem.Reset();
			Verb = EVerb::Walk;
		}
		// pad / joystick: action button = use the nearest hotspot
		if (In->State.bAction && !bL && !bR)
		{
			AStronkieHotspot* Best = nullptr; float BestD = 400.f;
			for (const auto& HP : Hotspots)
			{
				if (!HP.Value || !HP.Value->bActive) continue;
				const float D = FVector::Dist2D(HP.Value->GetActorLocation(), P->GetActorLocation());
				if (D < BestD) { BestD = D; Best = HP.Value; }
			}
			if (Best) Interact(Best->Id, SelectedItem.IsEmpty() ? EVerb::Walk : EVerb::Use, SelectedItem);
		}
	}
	// doors you simply walk through (library, workshop)
	if (P && !IsBusy())
		for (const auto& TD : TouchDist)
		{
			AStronkieHotspot* H = Hotspots.FindRef(TD.Key);
			if (!H || !H->bActive) continue;
			const float D = FVector::Dist2D(H->GetActorLocation(), P->GetActorLocation());
			if (D > TD.Value + 120.f) TouchArmed.Add(TD.Key);
			else if (D < TD.Value && TouchArmed.Contains(TD.Key))
			{
				TouchArmed.Remove(TD.Key);
				DoInteraction(TD.Key, EVerb::Use, FString());
				break;
			}
		}
	// fell somewhere deep (the gorge): back to the last safe place
	if (P && Wait != EWait::Fly && P->GetActorLocation().Z < -1000.f && P->GetActorLocation().Y > -30000.f) Unstuck(false);
	// somehow under the hills: straight back up on top of the ground
	if (P && Scene && Wait != EWait::Fly && P->GetActorLocation().Y > -30000.f)
	{
		const FVector L = P->GetActorLocation();
		const float G = Scene->GroundHeight(L.X, L.Y);
		if (L.Z - 92.f < G - 60.f && L.Z > -1000.f)
		{
			P->TeleportToSpot(FVector(L.X, L.Y, G + 100.f), P->GetActorRotation().Yaw);
			UE_LOG(LogStronkie, Warning, TEXT("Player was under the ground at %s - put back on top"), *L.ToCompactString());
		}
	}
	SayAge += Dt;
	SayChars += Dt * 55.f;
	UpdateArea(Dt);
}

void AStronkieAdventureGameMode::UpdateArea(float Dt)
{
	AreaCheck -= Dt;
	if (AreaCheck > 0.f || !Story.IsValid() || !Scene) return;
	AreaCheck = 0.5f;
	AStronkieCharacter* P = Player();
	const TArray<TSharedPtr<FJsonValue>>* Areas = nullptr;
	if (!P || !Story->TryGetArrayField(TEXT("areas"), Areas)) return;
	// story events that start when you come close to the middle of a place ("enter" + "enter_radius")
	if (!IsBusy() && Wait != EWait::Fly)
		for (const auto& AV : *Areas)
		{
			const TSharedPtr<FJsonObject> A = AV->AsObject();
			double ER = 0.0;
			FTransform T;
			if (!A.IsValid() || !A->TryGetNumberField(TEXT("enter_radius"), ER) || !Scene->FindSpot(FName(*JField(A, TEXT("spot"))), T)) continue;
			if (FVector::Dist2D(T.GetLocation(), P->GetActorLocation()) > ER) continue;
			const TSharedPtr<FJsonValue> Enter = A->TryGetField(TEXT("enter"));
			if (Enter.IsValid() && RunRules(Enter, FString())) break;
		}
	for (const auto& AV : *Areas)
	{
		const TSharedPtr<FJsonObject> A = AV->AsObject();
		FTransform T;
		double R = 3000.0;
		A->TryGetNumberField(TEXT("radius"), R);
		if (!Scene->FindSpot(FName(*JField(A, TEXT("spot"))), T)) continue;
		if (FVector::Dist2D(T.GetLocation(), P->GetActorLocation()) > R) continue;
		const FString Name = JField(A, TEXT("name"));
		if (Name != AreaName)
		{
			AreaName = Name; AreaShow = 3.5f;
			if (UStronkieSubsystem* K = Kit())
			{
				K->GetSave()->Data.StorySpot = JField(A, TEXT("spot"));
				K->GetSave()->Save();
				FString Music = JField(A, HasFlag(TEXT("night")) ? TEXT("night_music") : TEXT("music"));
				if (Music.IsEmpty()) Music = JField(A, TEXT("music"));
				if (!Music.IsEmpty() && Wait != EWait::Dance) K->GetAudio()->PlayMusic(Music, true, 1.5f);
			}
			// story events when you come into a place ("enter": rules, e.g. the White Rabbit runs past once)
			const TSharedPtr<FJsonValue> Enter = A->TryGetField(TEXT("enter"));
			if (Enter.IsValid() && Wait != EWait::Fly && !A->HasField(TEXT("enter_radius"))) RunRules(Enter, FString());
		}
		return;
	}
}

// ======================================================================= interaction

void AStronkieAdventureGameMode::Interact(const FString& HotspotId, EVerb V, const FString& Item)
{
	AStronkieHotspot* H = Hotspots.FindRef(HotspotId);
	AStronkieCharacter* P = Player();
	if (!H || !P) return;
	const FVector Target = H->bHasStand ? H->StandAt : H->GetActorLocation();
	const float R = H->bHasStand ? 60.f : H->Radius;
	TWeakObjectPtr<AStronkieAdventureGameMode> Self(this);
	P->WalkTo(Target, R, [Self, HotspotId, V, Item]()
	{
		if (Self.IsValid()) Self->DoInteraction(HotspotId, V, Item);
	});
}

void AStronkieAdventureGameMode::FaceNpc(const FString& NpcId)
{
	AActor* A = NpcActor(NpcId);
	AStronkieCharacter* P = Player();
	if (!A || !P) return;
	if (AStronkiePlush* PL = Cast<AStronkiePlush>(A)) PL->FaceTowards(P->GetActorLocation());
	else
	{
		FVector D = P->GetActorLocation() - A->GetActorLocation(); D.Z = 0;
		if (!D.IsNearlyZero()) A->SetActorRotation(FRotator(0, D.Rotation().Yaw, 0));
	}
	FVector D2 = A->GetActorLocation() - P->GetActorLocation(); D2.Z = 0;
	if (!D2.IsNearlyZero()) P->SetActorRotation(FRotator(0, D2.Rotation().Yaw, 0));
}

void AStronkieAdventureGameMode::DoInteraction(const FString& HotspotId, EVerb V, const FString& Item)
{
	AStronkieHotspot* H = Hotspots.FindRef(HotspotId);
	AStronkieCharacter* P = Player();
	if (!H) return;
	if (P)
	{
		FVector D = H->GetActorLocation() - P->GetActorLocation(); D.Z = 0;
		if (!D.IsNearlyZero()) P->SetActorRotation(FRotator(0, D.Rotation().Yaw, 0));
	}
	const bool bNpc = NpcDefs.Contains(HotspotId);
	const TSharedPtr<FJsonObject> D = bNpc ? NpcDefs.FindRef(HotspotId) : HotspotDefs.FindRef(HotspotId);
	if (!D.IsValid()) return;
	if (bNpc) FaceNpc(HotspotId);

	// Walk to = the obvious thing: talk to people, use / look at things
	if (V == EVerb::Walk)
	{
		if (bNpc) V = EVerb::Talk;
		else V = D->HasField(TEXT("use")) ? EVerb::Use : EVerb::Look;
	}
	// tributes count the first time you do anything with them
	FString TribId;
	if (D->TryGetStringField(TEXT("tribute"), TribId))
	{
		FString TN = JField(D, TEXT("tribute_name"));
		MarkTribute(TribId, TN.IsEmpty() ? JField(D, TEXT("name")) : TN);
	}

	const FString Name = JField(D, TEXT("name"));
	bool bDone = false;
	if (V == EVerb::Look) bDone = RunRules(D->TryGetField(TEXT("look")), TEXT("Pilot"));
	else if (V == EVerb::Talk) bDone = RunRules(D->TryGetField(TEXT("talk")), TEXT("Pilot"));
	else if (V == EVerb::Use && Item.IsEmpty()) bDone = RunRules(D->TryGetField(TEXT("use")), TEXT("Pilot"));
	else if (V == EVerb::Use)
	{
		const TSharedPtr<FJsonObject>* Items = nullptr;
		if (D->TryGetObjectField(TEXT("items"), Items))
		{
			bDone = RunRules((*Items)->TryGetField(Item), TEXT("Pilot"));
			if (!bDone) bDone = RunRules((*Items)->TryGetField(TEXT("*")), TEXT("Pilot"));
		}
	}
	if (!bDone)
	{
		// friendly defaults - never a dead end, just a line
		if (V == EVerb::Look) Say(TEXT("Pilot"), FString::Printf(TEXT("It's %s."), *Name));
		else if (V == EVerb::Talk) Say(TEXT("Pilot"), bNpc ? TEXT("Uh. Hi.") : FString::Printf(TEXT("I don't think %s wants to talk."), *Name));
		else if (Item.IsEmpty()) Say(TEXT("Pilot"), TEXT("I can't do anything with that."));
		else Say(TEXT("Pilot"), FString::Printf(TEXT("Using the %s on that won't help."), *ItemName(Item)));
	}
	SelectedItem.Reset();
	Verb = EVerb::Walk;
}

bool AStronkieAdventureGameMode::RunRules(const TSharedPtr<FJsonValue>& Rules, const FString& DefaultSpeaker)
{
	if (!Rules.IsValid()) return false;
	if (Rules->Type == EJson::String) { Say(DefaultSpeaker, Rules->AsString()); return true; }
	TArray<TSharedPtr<FJsonValue>> List;
	if (Rules->Type == EJson::Object) List.Add(Rules);
	else if (Rules->Type == EJson::Array)
	{
		const TArray<TSharedPtr<FJsonValue>>& A = Rules->AsArray();
		if (A.Num() > 0 && A[0]->Type == EJson::Array) { Enqueue(A); return true; }   // plain list of actions
		List = A;
	}
	for (const auto& RV : List)
	{
		const TSharedPtr<FJsonObject> R = RV->AsObject();
		if (!R.IsValid()) continue;
		const TArray<TSharedPtr<FJsonValue>>* C = nullptr;
		if (R->TryGetArrayField(TEXT("if"), C) && !CheckConds(C)) continue;
		FString Line;
		if (R->TryGetStringField(TEXT("say"), Line)) Say(DefaultSpeaker, Line);
		const TArray<TSharedPtr<FJsonValue>>* Do = nullptr;
		if (R->TryGetArrayField(TEXT("do"), Do)) Enqueue(*Do);
		return true;
	}
	return false;
}

void AStronkieAdventureGameMode::Say(const FString& Speaker, const FString& Text)
{
	TArray<TSharedPtr<FJsonValue>> A;
	A.Add(MakeShared<FJsonValueArray>(MakeAction({ TEXT("say"), Speaker, Text })));
	Enqueue(A);
}

void AStronkieAdventureGameMode::LookAtItem(const FString& Item)
{
	const TSharedPtr<FJsonObject>* D = ItemDefs.Find(Item);
	if (!D || !RunRules((*D)->TryGetField(TEXT("look")), TEXT("Pilot"))) Say(TEXT("Pilot"), FString::Printf(TEXT("My %s."), *ItemName(Item)));
}

void AStronkieAdventureGameMode::Combine(const FString& A, const FString& B)
{
	for (int32 Pass = 0; Pass < 2; ++Pass)
	{
		const FString X = Pass == 0 ? A : B, Y = Pass == 0 ? B : A;
		const TSharedPtr<FJsonObject>* D = ItemDefs.Find(X);
		const TSharedPtr<FJsonObject>* Comb = nullptr;
		if (D && (*D)->TryGetObjectField(TEXT("combine"), Comb) && RunRules((*Comb)->TryGetField(Y), TEXT("Pilot"))) return;
	}
	Say(TEXT("Pilot"), FString::Printf(TEXT("The %s and the %s don't go together."), *ItemName(A), *ItemName(B)));
}

void AStronkieAdventureGameMode::ClickItem(const FString& Item, bool bRight)
{
	if (IsBusy()) return;
	if (UStronkieSubsystem* K = Kit()) K->GetAudio()->PlaySfx(TEXT("menu_move"), 0.6f);
	if (bRight || Verb == EVerb::Look) { SelectedItem.Reset(); Verb = EVerb::Walk; LookAtItem(Item); return; }
	if (SelectedItem == Item) { SelectedItem.Reset(); return; }
	if (!SelectedItem.IsEmpty()) { const FString First = SelectedItem; SelectedItem.Reset(); Verb = EVerb::Walk; Combine(First, Item); return; }
	SelectedItem = Item;
	Verb = EVerb::Use;
	bPointerMode = false;   // aim at what to use it on
}

// ======================================================================= the action queue

void AStronkieAdventureGameMode::Enqueue(const TArray<TSharedPtr<FJsonValue>>& Actions, bool bFront)
{
	if (bFront) Queue.Insert(Actions, 0);
	else Queue.Append(Actions);
}

void AStronkieAdventureGameMode::RunActions(const TArray<TSharedPtr<FJsonValue>>& Actions)
{
	Enqueue(Actions);
}

bool AStronkieAdventureGameMode::TraceGround(const FVector& At, float& OutZ) const
{
	FHitResult Hit;
	FCollisionObjectQueryParams Obj(ECC_WorldStatic);
	FCollisionQueryParams Q(TEXT("AdventureGround"), false);
	if (!GetWorld()->LineTraceSingleByObjectType(Hit, At + FVector(0, 0, 400.f), At - FVector(0, 0, 1200.f), Obj, Q)) return false;
	OutZ = Hit.ImpactPoint.Z;
	return true;
}

void AStronkieAdventureGameMode::StepRun(float Dt)
{
	AActor* Who = RunActor.Get();
	if (!Who) { Wait = EWait::None; return; }
	RunT += Dt / RunDur;
	const float T = FMath::Min(RunT, 1.f);
	FVector Pos = FMath::Lerp(RunFrom, RunTo, T);
	float Z = Pos.Z;
	if (TraceGround(Pos, Z)) Pos.Z = Z;
	Pos.Z += FMath::Abs(FMath::Sin(RunT * RunDur * 13.f)) * 20.f * (1.f - T * T);   // nervous hops
	const FVector D = RunTo - RunFrom;
	const float Yaw = D.SizeSquared2D() > 1.f ? D.Rotation().Yaw : Who->GetActorRotation().Yaw;
	Who->SetActorLocationAndRotation(Pos, FRotator(0.f, Yaw, 0.f));
	if (AStronkiePlush* PL = Cast<AStronkiePlush>(Who)) PL->SetHomeYaw(Yaw);
	if (RunT >= 1.f) Wait = EWait::None;
}

void AStronkieAdventureGameMode::StepQueue(float Dt)
{
	if (Wait == EWait::Run) { StepRun(Dt); if (Wait == EWait::Run) return; }
	// waits
	if (Wait == EWait::Time || Wait == EWait::Walk)
	{
		WaitTime -= Dt;
		AStronkieCharacter* P = Player();
		const bool bWalking = Wait == EWait::Walk && P && P->IsWalkingToTarget();
		if (WaitTime > 0.f && (Wait == EWait::Time || bWalking)) return;
		Wait = EWait::None;
	}
	if (Wait == EWait::Dance)
	{
		DanceTime -= Dt;
		DanceAngle += 55.f * Dt;
		FTransform C;
		AStronkieCharacter* P = Player();
		AActor* Partner = nullptr;
		const TSharedPtr<FJsonObject>* DD = nullptr;
		if (Story->TryGetObjectField(TEXT("dance"), DD)) Partner = NpcActor(JField(*DD, TEXT("partner")));
		if (Scene && Scene->FindSpot(TEXT("dance"), C) && P)
		{
			const FVector Ctr = C.GetLocation();
			const FVector Off = FRotator(0, DanceAngle, 0).RotateVector(FVector(110, 0, 0));
			P->SetActorLocation(Ctr + Off + FVector(0, 0, 95));
			P->SetActorRotation(FRotator(0, (-Off).Rotation().Yaw, 0));
			if (Partner)
			{
				Partner->SetActorLocation(Ctr - Off + FVector(0, 0, Cast<AStronkieCharacter>(Partner) ? 92.f * Partner->GetActorScale3D().Z : 0.f));
				Partner->SetActorRotation(FRotator(0, Off.Rotation().Yaw, 0));
			}
		}
		// the song's words
		LyricTime -= Dt;
		const TArray<TSharedPtr<FJsonValue>>* Lyrics = nullptr;
		if (LyricTime <= 0.f && DD && (*DD)->TryGetArrayField(TEXT("lyrics"), Lyrics) && Lyrics->IsValidIndex(LyricIndex))
		{
			if (UStronkieSubsystem* K = Kit()) K->GetUI()->ShowMessage((*Lyrics)[LyricIndex]->AsString(), FLinearColor(0.75f, 0.85f, 1.f), 3.4f);
			++LyricIndex; LyricTime = 3.6f;
		}
		if (DanceTime > 0.f) return;
		Wait = EWait::None;
		NpcSpotNow.Reset();   // put everybody back where the story wants them
	}
	if (Wait == EWait::Fly) StepFly(Dt);
	if (Wait != EWait::None) return;
	int32 Guard = 0;
	while (Queue.Num() > 0 && Wait == EWait::None && ++Guard < 200)
	{
		const TSharedPtr<FJsonValue> V = Queue[0];
		Queue.RemoveAt(0);
		if (V.IsValid() && V->Type == EJson::Array) Exec(V->AsArray());
	}
}

void AStronkieAdventureGameMode::StepFly(float Dt)
{
	AStronkieCharacter* P = Player();
	if (!P) { Wait = EWait::None; return; }
	FlyTime += Dt;
	const float A = FMath::Clamp(FlyTime / FlyDur, 0.f, 1.f);
	const float S = FMath::InterpEaseInOut(0.f, 1.f, A, 2.f);
	const FVector Pos = FMath::Lerp(FlyFrom, FlyTo, S) + FVector(0, 0, FMath::Sin(PI * S) * FlyHeight);
	const float Yaw = (FlyTo - FlyFrom).GetSafeNormal2D().Rotation().Yaw;
	const FRotator R(0.f, Yaw + 6.f * FMath::Sin(FlyTime * 0.9f), 0.f);
	P->SetActorLocationAndRotation(Pos, R);
	if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0)) PC->SetControlRotation(FRotator(-12.f, Yaw, 0.f));
	if (AActor* Partner = NpcActor(FlyPartner)) Partner->SetActorLocationAndRotation(Pos + R.RotateVector(FVector(-110.f, 0.f, 0.f)), R);
	if (AActor* Prop = NpcActor(FlyProp))
		Prop->SetActorLocationAndRotation(Pos + R.RotateVector(FVector(-40.f, 0.f, -150.f)), FRotator(0.f, R.Yaw, 8.f * FMath::Sin(FlyTime * 1.3f)));
	if (A < 1.f) return;
	// landed
	P->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	P->TeleportToSpot(FlyTo, Yaw);
	if (UStronkieSubsystem* K = Kit())
	{
		FStronkieSaveData& D = K->GetSave()->Data;
		D.StorySpot = FlySpot; D.bHasPlayerPos = true; D.PlayerPos = FlyTo; D.PlayerYaw = Yaw; D.PlayerChapter = LoadedChapter;
		K->GetSave()->Save();
	}
	Wait = EWait::None;
	NpcSpotNow.Reset();
	RefreshWorld();
	AreaCheck = 0.f;
}

void AStronkieAdventureGameMode::ApplyLooks()
{
	// "looks": [ {"who": "player" | <character>, "if": [...], "colors": [[r,g,b], ...]} ]  first match per who wins
	const TArray<TSharedPtr<FJsonValue>>* Looks = nullptr;
	if (!Story.IsValid() || !Story->TryGetArrayField(TEXT("looks"), Looks)) return;
	TMap<FString, int32> Pick;
	for (int32 i = 0; i < Looks->Num(); ++i)
	{
		const TSharedPtr<FJsonObject> O = (*Looks)[i]->AsObject();
		if (!O.IsValid()) continue;
		const FString Who = JField(O, TEXT("who"));
		if (Pick.Contains(Who)) continue;
		const TArray<TSharedPtr<FJsonValue>>* C = nullptr;
		if (O->TryGetArrayField(TEXT("if"), C) && !CheckConds(C)) continue;
		Pick.Add(Who, i);
	}
	for (const auto& P : Pick)
	{
		const FString Key = FString::FromInt(P.Value);
		if (LookNow.FindRef(P.Key) == Key) continue;
		AStronkieCharacter* Ch = P.Key == TEXT("player") ? Player() : Cast<AStronkieCharacter>(NpcActor(P.Key));
		if (!Ch) continue;
		TArray<FLinearColor> Cols;
		const TArray<TSharedPtr<FJsonValue>>* CA = nullptr;
		if ((*Looks)[P.Value]->AsObject()->TryGetArrayField(TEXT("colors"), CA))
			for (const auto& CV : *CA) Cols.Add(JColor(CV->AsArray()));
		Ch->SetLookColors(Cols);
		LookNow.Add(P.Key, Key);
	}
}

bool AStronkieAdventureGameMode::Exec(const TArray<TSharedPtr<FJsonValue>>& A)
{
	UStronkieSubsystem* K = Kit();
	if (!K || A.Num() == 0) return false;
	const FString Op = JStr(A[0]);
	const FString A1 = A.IsValidIndex(1) ? JStr(A[1]) : FString();
	const FString A2 = A.IsValidIndex(2) ? JStr(A[2]) : FString();

	if (Op == TEXT("say"))
	{
		SayName = A1; SayText = A2; SayPortrait = SpeakerPortrait(A1);
		SayChars = 0.f; SayAge = 0.f;
		if (NpcDefs.Contains(A1.ToLower())) FaceNpc(A1.ToLower());
		// the camera looks at whoever speaks (characters are found by id or by their name)
		{
			FString Id = NpcDefs.Contains(A1.ToLower()) ? A1.ToLower() : FString();
			if (Id.IsEmpty())
				for (const auto& ND : NpcDefs)
					if (ND.Value.IsValid() && JField(ND.Value, TEXT("name")).Equals(A1, ESearchCase::IgnoreCase)) { Id = ND.Key; break; }
			if (AActor* Sp = Id.IsEmpty() ? nullptr : NpcActor(Id)) if (Sp->IsHidden() == false) { FocusActor = Sp; bFocusPoint = false; }
		}
		Wait = EWait::Say;
		return true;
	}
	if (Op == TEXT("give")) { GiveItem(A1); return false; }
	if (Op == TEXT("take")) { TakeItem(A1); return false; }
	if (Op == TEXT("set")) { SetFlag(A1, true); return false; }
	if (Op == TEXT("unset")) { SetFlag(A1, false); return false; }
	if (Op == TEXT("medal")) { K->GetSave()->AwardMedal(A1); return false; }
	if (Op == TEXT("tribute")) { MarkTribute(A1, A2); return false; }
	if (Op == TEXT("music")) { K->GetAudio()->PlayMusic(A1, true, 1.2f); return false; }
	if (Op == TEXT("sfx")) { K->GetAudio()->PlaySfx(A1); return false; }
	if (Op == TEXT("night")) { SetFlag(TEXT("night"), true); return false; }
	if (Op == TEXT("day")) { SetFlag(TEXT("night"), false); return false; }
	if (Op == TEXT("glow"))
	{
		if (AStronkiePlush* PL = Cast<AStronkiePlush>(NpcActor(A1))) PL->SetGlow(A2 != TEXT("0"));
		return false;
	}
	if (Op == TEXT("wait")) { WaitTime = FCString::Atof(*A1); Wait = EWait::Time; return true; }
	if (Op == TEXT("look"))
	{
		// ["look", spot, seconds]: the camera turns to a place (the two moons rising ...)
		FTransform T;
		if (Scene && Scene->FindSpot(FName(*A1), T)) { FocusPoint = T.GetLocation(); bFocusPoint = true; FocusActor.Reset(); }
		WaitTime = A2.IsEmpty() ? 2.5f : FCString::Atof(*A2);
		Wait = EWait::Time;
		return true;
	}
	if (Op == TEXT("dialogue")) { StartNode(A1, A2.IsEmpty() ? TEXT("start") : A2); return false; }
	if (Op == TEXT("__choices")) { ShowChoices(A1, A2); return Wait != EWait::None; }
	if (Op == TEXT("travel"))
	{
		Travel(A1, true);
		WaitTime = 0.9f; Wait = EWait::Time;
		return true;
	}
	if (Op == TEXT("run"))
	{
		// a character runs (hops) to a spot or right in front of the player, then the story goes on
		AActor* Who = NpcActor(A1);
		if (!Who) return false;
		FTransform T;
		FVector To;
		if (A2 == TEXT("@player") && Player())
		{
			const FVector Pl = Player()->GetActorLocation();
			FVector Dir = (Who->GetActorLocation() - Pl).GetSafeNormal2D();
			if (Dir.IsNearlyZero()) Dir = Player()->GetActorForwardVector();
			To = Pl + Dir * 210.f;
		}
		else if (Scene && Scene->FindSpot(FName(*A2), T)) To = T.GetLocation();
		else return false;
		RunActor = Who; RunFrom = Who->GetActorLocation(); RunTo = To; RunT = 0.f;
		RunDur = A.IsValidIndex(3) ? FMath::Max(0.2f, FCString::Atof(*JStr(A[3]))) : 1.5f;
		Wait = EWait::Run;
		return true;
	}
	if (Op == TEXT("drop"))
	{
		// ["drop", thing, who]: the story group + hotspot "thing" falls on the ground in front of "who"
		AActor* Who = NpcActor(A2);
		FVector At = Who ? Who->GetActorLocation() + Who->GetActorForwardVector() * 45.f : (Player() ? Player()->GetActorLocation() : FVector::ZeroVector);
		float Z = At.Z;
		if (TraceGround(At, Z)) At.Z = Z;
		if (Scene) Scene->MoveGroup(FName(*A1), At + FVector(0, 0, 1.f));
		FocusPoint = At; bFocusPoint = true;   // the camera looks at what fell
		if (AStronkieHotspot* H = Hotspots.FindRef(A1)) H->SetActorLocation(At + FVector(0, 0, 30.f));
		return false;
	}
	if (Op == TEXT("walk"))
	{
		FTransform T;
		if (Scene && Scene->FindSpot(FName(*A1), T) && Player())
		{
			Player()->WalkTo(T.GetLocation(), 50.f);
			WaitTime = 8.f; Wait = EWait::Walk;
			return true;
		}
		return false;
	}
	if (Op == TEXT("card") || Op == TEXT("end"))
	{
		CardArt = Op == TEXT("card") ? A1 : FString();
		CardText = Op == TEXT("card") ? A2 : A1;
		bCardEndsGame = Op == TEXT("end");
		SayAge = 0.f;
		Wait = EWait::Card;
		if (bCardEndsGame)
		{
			SetFlag(TEXT("chapter_done"), true);
			// ["end", text, "2"]: the save goes on in chapter 2 (CONTINUE starts there)
			NextChapter = A2.IsEmpty() ? 0 : FCString::Atoi(*A2);
			if (NextChapter > 0)
			{
				K->GetSave()->SetProgress(TEXT("story.chapter"), NextChapter, false);
				K->GetSave()->Data.StorySpot.Reset();
				K->GetSave()->Data.bHasPlayerPos = false;
				bHaveSafe = false;
				K->GetSave()->Save();
			}
		}
		return true;
	}
	if (Op == TEXT("chapter"))
	{
		GoToChapter(FMath::Max(1, FCString::Atoi(*A1)));
		WaitTime = 999.f; Wait = EWait::Time;
		return true;
	}
	if (Op == TEXT("fly"))
	{
		// ["fly", to_spot, seconds, height, partner, prop]: a short scripted flight (glider), you + partner + prop
		FTransform T;
		AStronkieCharacter* P = Player();
		if (!Scene || !P || !Scene->FindSpot(FName(*A1), T)) { UE_LOG(LogStronkie, Warning, TEXT("fly: unknown spot %s"), *A1); return false; }
		const FString A3 = A.IsValidIndex(3) ? JStr(A[3]) : FString();
		FlyPartner = A.IsValidIndex(4) ? JStr(A[4]) : FString();
		FlyProp = A.IsValidIndex(5) ? JStr(A[5]) : FString();
		FlySpot = A1;
		FlyFrom = P->GetActorLocation();
		FlyTo = T.GetLocation() + FVector(0, 0, 100);
		FlyDur = A2.IsEmpty() ? 10.f : FMath::Max(1.f, FCString::Atof(*A2));
		FlyHeight = A3.IsEmpty() ? 3000.f : FCString::Atof(*A3);
		FlyTime = 0.f;
		P->StopWalking();
		P->GetCharacterMovement()->SetMovementMode(MOVE_Flying);
		for (const FString& Id : { FlyPartner, FlyProp })
			if (AActor* Npc = NpcActor(Id)) Npc->SetActorHiddenInGame(false);
		Wait = EWait::Fly;
		return true;
	}
	if (Op == TEXT("dance"))
	{
		DanceTime = A1.IsEmpty() ? 20.f : FCString::Atof(*A1);
		DanceAngle = 0.f; LyricTime = 1.f; LyricIndex = 0;
		const TSharedPtr<FJsonObject>* DD = nullptr;
		if (Story->TryGetObjectField(TEXT("dance"), DD))
		{
			const FString M = JField(*DD, TEXT("music"));
			if (!M.IsEmpty()) K->GetAudio()->PlayMusic(M, true, 1.f);
		}
		Wait = EWait::Dance;
		return true;
	}
	UE_LOG(LogStronkie, Warning, TEXT("Unknown story action: %s"), *Op);
	return false;
}

void AStronkieAdventureGameMode::Travel(const FString& Spot, bool bFade)
{
	FTransform T;
	AStronkieCharacter* P = Player();
	if (!Scene || !P || !Scene->FindSpot(FName(*Spot), T))
	{
		UE_LOG(LogStronkie, Warning, TEXT("Travel: unknown spot %s"), *Spot);
		return;
	}
	if (UStronkieSubsystem* K = Kit())
	{
		if (bFade) { K->GetUI()->FadeTo(1.f, 0.f); K->GetUI()->FadeTo(0.f, 0.8f); }
		K->GetSave()->Data.StorySpot = Spot;
		K->GetSave()->Data.bHasPlayerPos = true;
		K->GetSave()->Data.PlayerPos = T.GetLocation() + FVector(0, 0, 100);
		K->GetSave()->Data.PlayerYaw = T.Rotator().Yaw;
		K->GetSave()->Data.PlayerChapter = LoadedChapter;
		K->GetSave()->Save();
	}
	P->StopWalking();
	P->TeleportToSpot(T.GetLocation() + FVector(0, 0, 100), T.Rotator().Yaw);
	AreaCheck = 0.f;
}

void AStronkieAdventureGameMode::Advance()
{
	if (Wait == EWait::Say)
	{
		if (SayChars < SayText.Len()) { SayChars = 1000.f; return; }   // first click: show the whole line
		Wait = EWait::None;
		SayText.Reset(); SayName.Reset();
	}
	else if (Wait == EWait::Card)
	{
		Wait = EWait::None;
		const bool bEnd = bCardEndsGame;
		CardText.Reset(); CardArt.Reset(); bCardEndsGame = false;
		if (bEnd)
		{
			if (NextChapter > 0 && ChapterFiles.IsValidIndex(NextChapter - 1)) GoToChapter(NextChapter);
			else if (UStronkieSubsystem* K = Kit()) K->GoToTitle();
		}
	}
	if (UStronkieSubsystem* K = Kit()) K->GetInput()->Consume();
}

// ======================================================================= dialogue trees

void AStronkieAdventureGameMode::StartNode(const FString& Dlg, const FString& Node)
{
	const TSharedPtr<FJsonObject>* D = Dialogues.Find(Dlg);
	const TSharedPtr<FJsonObject>* N = nullptr;
	if (!D || !(*D)->TryGetObjectField(Node, N))
	{
		UE_LOG(LogStronkie, Warning, TEXT("Dialogue %s / %s not found"), *Dlg, *Node);
		return;
	}
	TArray<TSharedPtr<FJsonValue>> Run;
	// a node can jump elsewhere when a condition is true: "goto": [{"if": [...], "node": "x"}]
	const TArray<TSharedPtr<FJsonValue>>* Goto = nullptr;
	if ((*N)->TryGetArrayField(TEXT("goto"), Goto))
		for (const auto& GV : *Goto)
		{
			const TSharedPtr<FJsonObject> G = GV->AsObject();
			const TArray<TSharedPtr<FJsonValue>>* C = nullptr;
			if (G.IsValid() && (!G->TryGetArrayField(TEXT("if"), C) || CheckConds(C))) { StartNode(Dlg, JField(G, TEXT("node"))); return; }
		}
	const TArray<TSharedPtr<FJsonValue>>* Do = nullptr;
	if ((*N)->TryGetArrayField(TEXT("do"), Do)) Run.Append(*Do);
	Run.Add(MakeShared<FJsonValueArray>(MakeAction({ TEXT("__choices"), Dlg, Node })));
	Enqueue(Run, true);
}

void AStronkieAdventureGameMode::ShowChoices(const FString& Dlg, const FString& Node)
{
	Choices.Reset();
	const TSharedPtr<FJsonObject>* D = Dialogues.Find(Dlg);
	const TSharedPtr<FJsonObject>* N = nullptr;
	if (!D || !(*D)->TryGetObjectField(Node, N)) return;
	const TArray<TSharedPtr<FJsonValue>>* List = nullptr;
	if ((*N)->TryGetArrayField(TEXT("choices"), List))
	{
		for (int32 i = 0; i < List->Num(); ++i)
		{
			const TSharedPtr<FJsonObject> C = (*List)[i]->AsObject();
			if (!C.IsValid()) continue;
			const TArray<TSharedPtr<FJsonValue>>* Cond = nullptr;
			if (C->TryGetArrayField(TEXT("if"), Cond) && !CheckConds(Cond)) continue;
			const FString Key = FString::Printf(TEXT("said.%s.%s.%d"), *Dlg, *Node, i);
			bool bOnce = false;
			if (C->TryGetBoolField(TEXT("once"), bOnce) && bOnce && HasFlag(Key)) continue;
			FChoice Ch; Ch.Text = JField(C, TEXT("text")); Ch.Obj = C; Ch.Dlg = Dlg; Ch.Key = Key;
			Choices.Add(Ch);
		}
	}
	if (Choices.Num() > 0)
	{
		Wait = EWait::Choice;
		ChoiceSel = 0;
		RebuildChoices();
		return;
	}
	const FString Next = JField(*N, TEXT("next"));
	if (!Next.IsEmpty()) StartNode(Dlg, Next);
}

void AStronkieAdventureGameMode::PickChoice(int32 Index)
{
	if (Wait != EWait::Choice || !Choices.IsValidIndex(Index)) return;
	const FChoice Ch = Choices[Index];
	Choices.Reset();
	RebuildChoices();
	Wait = EWait::None;
	if (UStronkieSubsystem* K = Kit()) { K->GetAudio()->PlaySfx(TEXT("menu_select"), 0.6f); K->GetInput()->Consume(); }
	bool bOnce = false;
	if (Ch.Obj->TryGetBoolField(TEXT("once"), bOnce) && bOnce) SetFlag(Ch.Key, true);
	TArray<TSharedPtr<FJsonValue>> Run;
	// the Pilot says what you picked (unless the choice says "quiet")
	bool bQuiet = false;
	Ch.Obj->TryGetBoolField(TEXT("quiet"), bQuiet);
	FString Line = JField(Ch.Obj, TEXT("line"));
	if (Line.IsEmpty() && !bQuiet) Line = Ch.Text;
	if (!Line.IsEmpty()) Run.Add(MakeShared<FJsonValueArray>(MakeAction({ TEXT("say"), TEXT("Pilot"), Line })));
	const TArray<TSharedPtr<FJsonValue>>* Do = nullptr;
	if (Ch.Obj->TryGetArrayField(TEXT("do"), Do)) Run.Append(*Do);
	const FString Next = JField(Ch.Obj, TEXT("next"));
	if (!Next.IsEmpty()) Run.Add(MakeShared<FJsonValueArray>(MakeAction({ TEXT("dialogue"), Ch.Dlg, Next })));
	Enqueue(Run, true);
}

// ======================================================================= pictures

const FSlateBrush* AStronkieAdventureGameMode::Brush(const FString& ArtFile)
{
	if (ArtFile.IsEmpty()) return nullptr;
	if (const TSharedPtr<FSlateBrush>* B = Brushes.Find(ArtFile)) return B->Get();
	UTexture2D* Tex = FImageUtils::ImportFileAsTexture2D(FPaths::ProjectContentDir() / TEXT("StronkieData/Art") / ArtFile);
	TSharedPtr<FSlateBrush> B = MakeShared<FSlateBrush>();
	if (Tex)
	{
		Textures.Add(ArtFile, Tex);
		B->SetResourceObject(Tex);
		B->ImageSize = FVector2D(Tex->GetSizeX(), Tex->GetSizeY());
	}
	else
	{
		UE_LOG(LogStronkie, Warning, TEXT("Picture not found: %s"), *ArtFile);
		B->DrawAs = ESlateBrushDrawType::NoDrawType;
	}
	Brushes.Add(ArtFile, B);
	return B.Get();
}

FString AStronkieAdventureGameMode::SpeakerPortrait(const FString& Speaker) const
{
	const TSharedPtr<FJsonObject>* P = nullptr;
	FString Art;
	if (Story.IsValid() && Story->TryGetObjectField(TEXT("portraits"), P)) (*P)->TryGetStringField(Speaker, Art);
	return Art;
}

// ======================================================================= the screen: verbs, inventory, dialogue

FText AStronkieAdventureGameMode::SentenceText() const
{
	if (Wait != EWait::None) return FText::GetEmpty();
	FString S;
	if (!SelectedItem.IsEmpty()) S = FString::Printf(TEXT("Use %s with %s"), *ItemName(SelectedItem), *HoverText);
	else if (Verb == EVerb::Talk) S = TEXT("Talk to ") + HoverText;
	else if (Verb == EVerb::Look) S = TEXT("Look at ") + HoverText;
	else if (Verb == EVerb::Use) S = TEXT("Use ") + HoverText;
	else S = HoverText.IsEmpty() ? FString(TEXT("Walk to")) : HoverText;
	return FText::FromString(S);
}

void AStronkieAdventureGameMode::RebuildInventory()
{
	if (!InvBox.IsValid()) return;
	InvBox->ClearChildren();
	UStronkieSubsystem* K = Kit();
	if (!K) return;
	TWeakObjectPtr<AStronkieAdventureGameMode> Self(this);
	for (const FString& Item : K->GetSave()->Data.Inventory)
	{
		FString Icon;
		if (const TSharedPtr<FJsonObject>* D = ItemDefs.Find(Item)) Icon = JField(*D, TEXT("icon"));
		const FSlateBrush* B = Brush(Icon);
		InvBox->AddSlot().AutoWidth().Padding(4, 0)
		[
			SNew(SBorder)
			.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
			.BorderBackgroundColor_Lambda([Self, Item]() { return FSlateColor(Self.IsValid() && Self->SelectedItem == Item ? StronkieStyle::Gold() : FLinearColor(0.15f, 0.12f, 0.25f, 0.9f)); })
			.Padding(3)
			.ToolTipText(FText::FromString(ItemName(Item)))
			.OnMouseButtonDown_Lambda([Self, Item](const FGeometry&, const FPointerEvent& E)
			{
				if (Self.IsValid()) Self->ClickItem(Item, E.GetEffectingButton() == EKeys::RightMouseButton);
				return FReply::Handled();
			})
			[
				SNew(SBox).WidthOverride(84).HeightOverride(84)
				[
					SNew(SOverlay)
					+ SOverlay::Slot()[SNew(SImage).Image(B)]
					+ SOverlay::Slot().VAlign(VAlign_Bottom).HAlign(HAlign_Center)
					[
						SNew(STextBlock).Text(FText::FromString(ItemName(Item))).Font(StronkieStyle::Font(9)).ShadowOffset(FVector2D(1, 1))
					]
				]
			]
		];
	}
}

void AStronkieAdventureGameMode::RebuildChoices()
{
	if (!ChoiceBox.IsValid()) return;
	ChoiceBox->ClearChildren();
	TWeakObjectPtr<AStronkieAdventureGameMode> Self(this);
	for (int32 i = 0; i < Choices.Num(); ++i)
	{
		ChoiceBox->AddSlot().AutoHeight().Padding(0, 3)
		[
			SNew(SBorder)
			.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
			.BorderBackgroundColor_Lambda([Self, i]() { return FSlateColor(FLinearColor(1.f, 0.8f, 0.2f, Self.IsValid() && Self->ChoiceSel == i ? 0.22f : 0.f)); })
			.Padding(FMargin(10, 4))
			.OnMouseMove_Lambda([Self, i](const FGeometry&, const FPointerEvent&) { if (Self.IsValid()) Self->ChoiceSel = i; return FReply::Unhandled(); })
			.OnMouseButtonDown_Lambda([Self, i](const FGeometry&, const FPointerEvent&) { if (Self.IsValid()) Self->PickChoice(i); return FReply::Handled(); })
			[
				SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("%d.  %s"), i + 1, *Choices[i].Text)))
				.Font(StronkieStyle::Font(19, false)).ColorAndOpacity(StronkieStyle::Gold()).AutoWrapText(true)
			]
		];
	}
}

void AStronkieAdventureGameMode::BuildHud()
{
	UStronkieSubsystem* K = Kit();
	if (!K) return;
	TWeakObjectPtr<AStronkieAdventureGameMode> Self(this);
	const FSlateBrush* White = FCoreStyle::Get().GetBrush("WhiteBrush");

	auto VerbButton = [Self, White](const TCHAR* Label, EVerb V) -> TSharedRef<SWidget>
	{
		return SNew(SBorder).BorderImage(White)
			.BorderBackgroundColor_Lambda([Self, V]() { return FSlateColor(Self.IsValid() && Self->Verb == V && Self->SelectedItem.IsEmpty() ? FLinearColor(0.55f, 0.35f, 0.08f, 0.95f) : FLinearColor(0.12f, 0.1f, 0.22f, 0.95f)); })
			.Padding(FMargin(14, 6)).HAlign(HAlign_Center)
			.OnMouseButtonDown_Lambda([Self, V](const FGeometry&, const FPointerEvent&)
			{
				if (Self.IsValid() && !Self->IsBusy()) { Self->Verb = V; Self->SelectedItem.Reset(); Self->bPointerMode = false; if (UStronkieSubsystem* KK = Self->Kit()) KK->GetAudio()->PlaySfx(TEXT("menu_move"), 0.5f); }
				return FReply::Handled();
			})
			[SNew(STextBlock).Text(FText::FromString(Label)).Font(StronkieStyle::Font(16)).ColorAndOpacity(FLinearColor(0.95f, 0.93f, 1.f))];
	};

	TSharedRef<SWidget> Hud = SNew(SOverlay)
		// --- where you are
		// --- free look: a small aiming dot in the middle (gold when it is on something you can use)
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SNew(STextBlock).Text(FText::FromString(TEXT("+"))).Font(StronkieStyle::Font(22))
			.ShadowOffset(FVector2D(1, 1)).ShadowColorAndOpacity(FLinearColor(0, 0, 0, 0.8f))
			.ColorAndOpacity_Lambda([Self]() { return FSlateColor(Self.IsValid() && !Self->HoverText.IsEmpty() ? FLinearColor(1.f, 0.8f, 0.25f) : FLinearColor(1.f, 1.f, 1.f, 0.75f)); })
			.Visibility_Lambda([Self]()
			{
				UStronkieSubsystem* KK = Self.IsValid() ? Self->Kit() : nullptr;
				return KK && KK->bAdventureFreeLook && Self->Wait != EWait::Card ? EVisibility::HitTestInvisible : EVisibility::Collapsed;
			})
		]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0, 24, 0, 0)
		[
			SNew(STextBlock).Font(StronkieStyle::Font(30)).ShadowOffset(FVector2D(2, 2)).ShadowColorAndOpacity(FLinearColor(0, 0, 0, 0.9f))
			.Text_Lambda([Self]() { return FText::FromString(Self.IsValid() ? Self->AreaName : FString()); })
			.ColorAndOpacity_Lambda([Self]() { return FSlateColor(FLinearColor(1.f, 0.85f, 0.4f, Self.IsValid() ? FMath::Clamp(Self->AreaShow, 0.f, 1.f) : 0.f)); })
			.Visibility(EVisibility::HitTestInvisible)
		]
		// --- dialogue: portrait, name, text, choices
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0, 0, 0, 158)
		[
			SNew(SBox).WidthOverride(1100)
			.Visibility_Lambda([Self]() { return Self.IsValid() && (Self->Wait == EWait::Say || Self->Wait == EWait::Choice) ? EVisibility::Visible : EVisibility::Collapsed; })
			[
				SNew(SBorder).BorderImage(White).BorderBackgroundColor(FLinearColor(0.03f, 0.02f, 0.08f, 0.88f)).Padding(14)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Top).Padding(0, 0, 16, 0)
					[
						SNew(SBox).WidthOverride(150).HeightOverride(160)
						.Visibility_Lambda([Self]() { return Self.IsValid() && Self->Wait == EWait::Say && !Self->SayPortrait.IsEmpty() ? EVisibility::Visible : EVisibility::Collapsed; })
						[
							SNew(SScaleBox).Stretch(EStretch::ScaleToFill)
							[
								SNew(SImage)
								.Image_Lambda([Self]() { return Self.IsValid() ? Self->Brush(Self->SayPortrait) : nullptr; })
								.RenderTransform_Lambda([Self]()
								{
									// a little bob while the line is being "spoken"
									const bool bTalk = Self.IsValid() && Self->SayChars < Self->SayText.Len();
									return FSlateRenderTransform(FVector2D(0.f, bTalk ? 3.f * FMath::Sin(Self->SayAge * 18.f) : 0.f));
								})
							]
						]
					]
					+ SHorizontalBox::Slot().FillWidth(1.f)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()
						[
							SNew(STextBlock).Font(StronkieStyle::Font(20)).ColorAndOpacity(StronkieStyle::Cyan())
							.Text_Lambda([Self]() { return FText::FromString(Self.IsValid() && Self->Wait == EWait::Say ? Self->SayName : FString()); })
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0, 6, 0, 0)
						[
							SNew(STextBlock).Font(StronkieStyle::Font(21, false)).ColorAndOpacity(FLinearColor::White).AutoWrapText(true)
							.Text_Lambda([Self]() { return FText::FromString(Self.IsValid() && Self->Wait == EWait::Say ? Self->SayText.Left(FMath::FloorToInt(Self->SayChars)) : FString()); })
						]
						+ SVerticalBox::Slot().AutoHeight()[SAssignNew(ChoiceBox, SVerticalBox)]
						+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)
						[
							SNew(STextBlock).Font(StronkieStyle::Font(12, false)).ColorAndOpacity(FLinearColor(0.6f, 0.6f, 0.75f))
							.Text(LOCTEXT("AdvClick", "click / ENTER / fire to go on"))
							.Visibility_Lambda([Self]() { return Self.IsValid() && Self->Wait == EWait::Say ? EVisibility::Visible : EVisibility::Collapsed; })
						]
					]
				]
			]
		]
		// --- the bar: sentence, verbs, inventory (clicks on it never go to the world)
		+ SOverlay::Slot().HAlign(HAlign_Fill).VAlign(VAlign_Bottom)
		[
			SNew(SBorder).BorderImage(White).BorderBackgroundColor(FLinearColor(0.02f, 0.015f, 0.06f, 0.82f)).Padding(FMargin(16, 6, 16, 10))
			.OnMouseButtonDown_Lambda([](const FGeometry&, const FPointerEvent&) { return FReply::Handled(); })
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 0, 0, 6)
				[
					SNew(STextBlock).Font(StronkieStyle::Font(18)).ColorAndOpacity(StronkieStyle::Gold())
					.Text_Lambda([Self]() { return Self.IsValid() ? Self->SentenceText() : FText::GetEmpty(); })
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight().Padding(2)
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().FillWidth(1.f).Padding(2)[VerbButton(TEXT("Walk to"), EVerb::Walk)]
							+ SHorizontalBox::Slot().FillWidth(1.f).Padding(2)[VerbButton(TEXT("Talk to"), EVerb::Talk)]
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(2)
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().FillWidth(1.f).Padding(2)[VerbButton(TEXT("Look at"), EVerb::Look)]
							+ SHorizontalBox::Slot().FillWidth(1.f).Padding(2)[VerbButton(TEXT("Use"), EVerb::Use)]
						]
					]
					+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center).Padding(20, 0, 0, 0)
					[
						SAssignNew(InvBox, SHorizontalBox)
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
					[
						SNew(STextBlock).Font(StronkieStyle::Font(12, false)).ColorAndOpacity(FLinearColor(0.6f, 0.6f, 0.75f))
						.Text(LOCTEXT("AdvHelp", "MOUSE: look around\nLEFT CLICK: walk / do\nRIGHT CLICK: look at\n1-4 / WHEEL: verb\nTAB: mouse pointer\nV: camera   ESC: menu"))
					]
				]
			]
		]
		// --- full screen cards (fake death, end of chapter)
		+ SOverlay::Slot()
		[
			SNew(SBorder).BorderImage(White).BorderBackgroundColor(FLinearColor(0, 0, 0, 0.94f))
			.Visibility_Lambda([Self]() { return Self.IsValid() && Self->Wait == EWait::Card ? EVisibility::Visible : EVisibility::Collapsed; })
			.HAlign(HAlign_Center).VAlign(VAlign_Center)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
				[
					SNew(SBox).MaxDesiredHeight(480).MaxDesiredWidth(900)
					[
						SNew(SImage).Image_Lambda([Self]() { return Self.IsValid() ? Self->Brush(Self->CardArt) : nullptr; })
						.Visibility_Lambda([Self]() { return Self.IsValid() && !Self->CardArt.IsEmpty() ? EVisibility::Visible : EVisibility::Collapsed; })
					]
				]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(40, 24)
				[
					SNew(STextBlock).Font(StronkieStyle::Font(30)).ColorAndOpacity(StronkieStyle::Gold()).Justification(ETextJustify::Center).AutoWrapText(true)
					.Text_Lambda([Self]() { return FText::FromString(Self.IsValid() ? Self->CardText : FString()); })
				]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
				[
					SNew(STextBlock).Font(StronkieStyle::Font(14, false)).ColorAndOpacity(FLinearColor(0.7f, 0.7f, 0.8f))
					.Text(LOCTEXT("AdvCard", "click / ENTER / fire"))
				]
			]
		];
	K->GetUI()->SetHud(Hud);
	RebuildInventory();
}

// ======================================================================= DEV menu cheats

void AStronkieAdventureGameMode::ListTributes()
{
	UStronkieSubsystem* K = Kit();
	if (!K) return;
	TArray<TArray<FString>> Rows;
	TArray<FString> Ids;
	TributeIds.GetKeys(Ids);
	Ids.Sort();
	for (const FString& Id : Ids)
	{
		const bool bFound = K->GetSave()->GetProgress(TEXT("tribute.") + Id) > 0;
		Rows.Add({ FString(bFound ? TEXT("[*]") : TEXT("[ ]")), TributeIds[Id], Id });
	}
	K->GetDevMenu()->Close();
	TWeakObjectPtr<UStronkieSubsystem> WK(K);
	TSharedRef<SStronkieTable> T = SNew(SStronkieTable)
		.Title(FText::FromString(FString::Printf(TEXT("TRIBUTES  %d / %d"), TributesFound(), TributesTotal())))
		.Rows(Rows)
		.Kit(WK)
		.OnClose([WK]() { if (WK.IsValid()) WK->GetUI()->ClearScreen(); });
	K->GetUI()->SetScreen(T, T, true);
}

void AStronkieAdventureGameMode::AddCheats()
{
	UStronkieSubsystem* K = Kit();
	if (!K) return;
	TWeakObjectPtr<AStronkieAdventureGameMode> Self(this);
	UStronkieDevMenu* D = K->GetDevMenu();
	D->AddCheat(TEXT("List all tributes found"), [Self]() { if (Self.IsValid()) Self->ListTributes(); },
		[Self]() { return Self.IsValid() ? FString::Printf(TEXT("%d / %d"), Self->TributesFound(), Self->TributesTotal()) : FString(); });
	D->AddCheat(TEXT("Give all items of this chapter"), [Self]()
	{
		if (!Self.IsValid()) return;
		TArray<FString> Ids; Self->ItemDefs.GetKeys(Ids);
		for (const FString& I : Ids) Self->GiveItem(I);
	});
	D->AddCheat(TEXT("Unstuck - Teleport to ") + (JField(Story, TEXT("safe_spot_name")).IsEmpty() ? FString(TEXT("the safe spot")) : JField(Story, TEXT("safe_spot_name"))),
		[Self]() { if (Self.IsValid()) Self->Unstuck(true); });
	D->AddCheat(TEXT("Night / day"), [Self]() { if (Self.IsValid()) Self->SetFlag(TEXT("night"), !Self->HasFlag(TEXT("night"))); });
	D->AddCheat(TEXT("Clear the dialogue / actions (unstick)"), [Self]()
	{
		if (!Self.IsValid()) return;
		Self->Queue.Reset(); Self->Wait = EWait::None; Self->Choices.Reset(); Self->RebuildChoices();
	});
	// story cheats from the file: "cheats": [{"name": "...", "do": [...]}]
	const TArray<TSharedPtr<FJsonValue>>* Cheats = nullptr;
	if (Story.IsValid() && Story->TryGetArrayField(TEXT("cheats"), Cheats))
		for (const auto& CV : *Cheats)
		{
			const TSharedPtr<FJsonObject> C = CV->AsObject();
			const TArray<TSharedPtr<FJsonValue>>* Do = nullptr;
			if (!C.IsValid() || !C->TryGetArrayField(TEXT("do"), Do)) continue;
			const TArray<TSharedPtr<FJsonValue>> Actions = *Do;
			D->AddCheat(JField(C, TEXT("name")), [Self, Actions]() { if (Self.IsValid()) Self->RunActions(Actions); });
		}
	// travel to every place
	const TArray<TSharedPtr<FJsonValue>>* Areas = nullptr;
	if (Story.IsValid() && Story->TryGetArrayField(TEXT("areas"), Areas))
		for (const auto& AV : *Areas)
		{
			const TSharedPtr<FJsonObject> A = AV->AsObject();
			const FString Spot = JField(A, TEXT("spot"));
			D->AddCheat(TEXT("Go to: ") + JField(A, TEXT("name")), [Self, Spot]() { if (Self.IsValid()) Self->Travel(Spot, true); });
		}
}

#undef LOCTEXT_NAMESPACE
