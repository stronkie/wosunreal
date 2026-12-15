// Stronkie Soft Unreal Kit - Audio. See StronkieAudio.h
#include "Audio/StronkieAudio.h"
#include "StronkieKit.h"
#include "Engine/World.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

// ----------------------------------------------------------------- synth component

UStronkieSynthComponent::UStronkieSynthComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	bAutoActivate = false;      // started by UStronkieAudio::AttachToWorld
	bIsUISound = true;          // keeps playing while the game is paused (menus, DEV menu)
	bAllowSpatialization = false;
	NumChannels = 2;
}

bool UStronkieSynthComponent::Init(int32& SampleRate)
{
	NumChannels = 2;
	if (Mixer.IsValid() && SampleRate > 0 && Mixer->GetRate() != SampleRate && !Mixer->IsModulePlaying())
	{
		Mixer->SetRate(SampleRate);
	}
	if (Mixer.IsValid()) SampleRate = Mixer->GetRate();
	UE_LOG(LogStronkie, Log, TEXT("Stronkie audio stream started: %d Hz stereo"), SampleRate);
	return true;
}

int32 UStronkieSynthComponent::OnGenerateAudio(float* OutAudio, int32 NumSamples)
{
	if (Mixer.IsValid()) Mixer->RenderFloat(OutAudio, NumSamples / 2);
	else FMemory::Memzero(OutAudio, sizeof(float) * NumSamples);
	return NumSamples;
}

AStronkieAudioActor::AStronkieAudioActor()
{
	PrimaryActorTick.bCanEverTick = false;
	Synth = CreateDefaultSubobject<UStronkieSynthComponent>(TEXT("Synth"));
	RootComponent = Synth;
}

// ----------------------------------------------------------------- audio

void UStronkieAudio::Init()
{
	Mixer = MakeShared<StronkieAudio::FMixer, ESPMode::ThreadSafe>();
	Mixer->SetRate(48000);
}

void UStronkieAudio::AttachToWorld(UWorld* World)
{
	if (!World || !Mixer.IsValid()) return;
	if (Actor.IsValid() && Actor->GetWorld() == World) return;
	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	P.ObjectFlags |= RF_Transient;
	AStronkieAudioActor* A = World->SpawnActor<AStronkieAudioActor>(FVector::ZeroVector, FRotator::ZeroRotator, P);
	if (!A) return;
	A->Synth->Mixer = Mixer;
	A->Synth->Start();
	Actor = A;
}

void UStronkieAudio::PlayMusic(const FString& File, bool bLoop, float FadeSeconds)
{
	if (!Mixer.IsValid() || File.IsEmpty()) return;
	if (File == Playing && Mixer->IsModulePlaying()) return;
	const FString Path = FPaths::IsRelative(File) ? FPaths::ProjectContentDir() / TEXT("StronkieData/Music") / File : File;
	TArray<uint8> Bytes;
	if (!FFileHelper::LoadFileToArray(Bytes, *Path))
	{
		UE_LOG(LogStronkie, Warning, TEXT("Music not found: %s"), *Path);
		return;
	}
	if (Mixer->PlayModule(Bytes.GetData(), Bytes.Num(), bLoop, FadeSeconds))
	{
		Playing = File;
		UE_LOG(LogStronkie, Log, TEXT("Music: %s"), *File);
	}
	else UE_LOG(LogStronkie, Warning, TEXT("Not a MOD file: %s"), *Path);
}

void UStronkieAudio::StopMusic(float FadeSeconds)
{
	if (Mixer.IsValid()) Mixer->StopModule(FadeSeconds);
	Playing.Reset();
}

std::shared_ptr<const StronkieAudio::FSample> UStronkieAudio::LoadSample(const FString& Name)
{
	if (const auto* Found = Cache.Find(Name)) return *Found;
	FString Path = Name;
	if (FPaths::IsRelative(Path))
	{
		Path = FPaths::ProjectContentDir() / TEXT("StronkieData/Sfx") / Name;
		if (FPaths::GetExtension(Path).IsEmpty()) Path += TEXT(".wav");
	}
	TArray<uint8> Bytes;
	auto S = std::make_shared<StronkieAudio::FSample>();
	if (!FFileHelper::LoadFileToArray(Bytes, *Path) || !StronkieAudio::ParseWav(Bytes.GetData(), Bytes.Num(), *S))
	{
		UE_LOG(LogStronkie, Warning, TEXT("Sound not found or not a PCM wav: %s"), *Path);
		S.reset();
	}
	Cache.Add(Name, S);
	return S;
}

int32 UStronkieAudio::PlaySfx(const FString& Name, float Volume, float Pan, float Pitch)
{
	if (!Mixer.IsValid()) return -1;
	return Mixer->PlaySample(LoadSample(Name), Volume, Pan, Pitch, false, false);
}

int32 UStronkieAudio::PlayJingle(const FString& Name, float Volume)
{
	if (!Mixer.IsValid()) return -1;
	return Mixer->PlaySample(LoadSample(Name), Volume, 0.f, 1.f, false, true);
}

int32 UStronkieAudio::PlayLoop(const FString& Name, float Volume)
{
	if (!Mixer.IsValid()) return -1;
	return Mixer->PlaySample(LoadSample(Name), Volume, 0.f, 1.f, true, false);
}

void UStronkieAudio::SetSoundVolume(int32 VoiceId, float Volume, float Pan)
{
	if (Mixer.IsValid()) Mixer->SetVoiceVolume(VoiceId, Volume, Pan);
}

void UStronkieAudio::StopSound(int32 VoiceId)
{
	if (Mixer.IsValid()) Mixer->StopVoice(VoiceId);
}

void UStronkieAudio::SetVolumes(float Music, float Sfx)
{
	if (!Mixer.IsValid()) return;
	Mixer->SetMusicVolume(FMath::Clamp(Music, 0.f, 1.f));
	Mixer->SetSfxVolume(FMath::Clamp(Sfx, 0.f, 1.f));
}
