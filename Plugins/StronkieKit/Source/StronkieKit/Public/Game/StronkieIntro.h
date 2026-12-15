// Stronkie Soft Unreal Kit - plays the Stronkie Soft intro movie over the whole screen.
// Used by the Title screen (first time the game starts) and by the Intro map.
// Created By Mark Stronks, Stronkie Soft (c) 2026
#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Styling/SlateBrush.h"
#include "StronkieIntro.generated.h"

class UStronkieSubsystem;
class UMediaPlayer;
class UMediaTexture;
class UFileMediaSource;
class UTexture2D;

UCLASS()
class STRONKIEKIT_API UStronkieIntroPlayer : public UObject
{
	GENERATED_BODY()

public:
	/** Shows the intro screen and starts the movie. */
	void Start(UStronkieSubsystem* Kit);
	/** Call every frame; returns true when the intro is over (ended or skipped). */
	bool Tick(float DeltaTime);
	void Stop();

private:
	TWeakObjectPtr<UStronkieSubsystem> Kit;
	UPROPERTY() TObjectPtr<UMediaPlayer> Player;
	UPROPERTY() TObjectPtr<UMediaTexture> Texture;
	UPROPERTY() TObjectPtr<UFileMediaSource> Source;
	UPROPERTY() TObjectPtr<UTexture2D> Logo;
	FSlateBrush VideoBrush, LogoBrush;
	float Time = 0.f, PlayTime = 0.f;
	bool bStarted = false, bDone = false, bLogoOnly = false;
	int32 SoundId = -1;
};
