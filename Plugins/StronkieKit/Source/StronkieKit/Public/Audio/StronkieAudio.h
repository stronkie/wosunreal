// Stronkie Soft Unreal Kit - Audio.
// Music = real ProTracker MODs (Content/StronkieData/Music/*.mod), sound effects = WAVs
// (Content/StronkieData/Sfx/*.wav). Everything goes through one mixer and one Unreal
// synth component, so music keeps playing over menus, pauses and screen changes.
// Created By Mark Stronks, Stronkie Soft (c) 2026
#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Components/SynthComponent.h"
#include "GameFramework/Actor.h"
#include "Audio/StronkieAudioCore.h"
#include "StronkieAudio.generated.h"

typedef TSharedPtr<StronkieAudio::FMixer, ESPMode::ThreadSafe> FStronkieMixerPtr;

/** Unreal's end of the stream: asks the kit mixer for sound. */
UCLASS(ClassGroup = (StronkieKit), meta = (BlueprintSpawnableComponent))
class STRONKIEKIT_API UStronkieSynthComponent : public USynthComponent
{
	GENERATED_BODY()

public:
	UStronkieSynthComponent(const FObjectInitializer& ObjectInitializer);
	FStronkieMixerPtr Mixer;

protected:
	virtual bool Init(int32& SampleRate) override;
	virtual int32 OnGenerateAudio(float* OutAudio, int32 NumSamples) override;
};

/** Spawned in every level by the kit; carries the synth component. */
UCLASS(NotPlaceable)
class STRONKIEKIT_API AStronkieAudioActor : public AActor
{
	GENERATED_BODY()

public:
	AStronkieAudioActor();
	UPROPERTY(VisibleAnywhere, Category = "Audio") TObjectPtr<UStronkieSynthComponent> Synth;
};

UCLASS(BlueprintType)
class STRONKIEKIT_API UStronkieAudio : public UObject
{
	GENERATED_BODY()

public:
	void Init();
	/** Called for every new level: makes sure sound is coming out. */
	void AttachToWorld(UWorld* World);

	/** Plays Content/StronkieData/Music/<File> (a .mod). Same song again = keeps playing. */
	UFUNCTION(BlueprintCallable, Category = "Stronkie|Audio") void PlayMusic(const FString& File, bool bLoop = true, float FadeSeconds = 1.0f);
	UFUNCTION(BlueprintCallable, Category = "Stronkie|Audio") void StopMusic(float FadeSeconds = 1.0f);
	/** Plays Content/StronkieData/Sfx/<Name>.wav (or a full path). Returns a voice id. */
	UFUNCTION(BlueprintCallable, Category = "Stronkie|Audio") int32 PlaySfx(const FString& Name, float Volume = 1.0f, float Pan = 0.0f, float Pitch = 1.0f);
	/** Like PlaySfx but on the music volume (jingles, the intro sound). */
	UFUNCTION(BlueprintCallable, Category = "Stronkie|Audio") int32 PlayJingle(const FString& Name, float Volume = 1.0f);
	UFUNCTION(BlueprintCallable, Category = "Stronkie|Audio") void StopSound(int32 VoiceId);
	/** Starts a looping sound effect (ambience: birds, wind, water ...). Returns a voice id. */
	UFUNCTION(BlueprintCallable, Category = "Stronkie|Audio") int32 PlayLoop(const FString& Name, float Volume = 0.0f);
	/** Volume / pan of a playing voice (fade ambience in and out). */
	UFUNCTION(BlueprintCallable, Category = "Stronkie|Audio") void SetSoundVolume(int32 VoiceId, float Volume, float Pan = 0.0f);
	UFUNCTION(BlueprintCallable, Category = "Stronkie|Audio") void SetVolumes(float Music, float Sfx);

	FString CurrentMusic() const { return Playing; }

private:
	std::shared_ptr<const StronkieAudio::FSample> LoadSample(const FString& Name);

	FStronkieMixerPtr Mixer;
	TMap<FString, std::shared_ptr<const StronkieAudio::FSample>> Cache;
	FString Playing;
	TWeakObjectPtr<AStronkieAudioActor> Actor;
};
