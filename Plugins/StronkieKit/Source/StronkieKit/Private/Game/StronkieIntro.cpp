// Stronkie Soft Unreal Kit - intro movie player. See StronkieIntro.h
#include "Game/StronkieIntro.h"
#include "Core/StronkieSubsystem.h"
#include "Audio/StronkieAudio.h"
#include "Input/StronkieInput.h"
#include "UI/StronkieUI.h"
#include "StronkieKit.h"
#include "MediaPlayer.h"
#include "MediaTexture.h"
#include "FileMediaSource.h"
#include "ImageUtils.h"
#include "Engine/Texture2D.h"
#include "Misc/App.h"
#include "Misc/Paths.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Styling/CoreStyle.h"

void UStronkieIntroPlayer::Start(UStronkieSubsystem* InKit)
{
	Kit = InKit;
	if (!InKit) { bDone = true; return; }
	InKit->bIntroShown = true;

	Player = NewObject<UMediaPlayer>(this);
	Player->PlayOnOpen = true;
	Player->SetLooping(false);
	Texture = NewObject<UMediaTexture>(this);
	Texture->AutoClear = true;
	Texture->ClearColor = FLinearColor::Black;
	Texture->SetMediaPlayer(Player);
	Texture->UpdateResource();
	Source = NewObject<UFileMediaSource>(this);
	Source->SetFilePath(FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir() / TEXT("Movies/StronkieSoftIntro.mp4")));
	if (!Player->OpenSource(Source)) UE_LOG(LogStronkie, Warning, TEXT("Intro movie could not be opened"));

	VideoBrush.SetResourceObject(Texture);
	VideoBrush.ImageSize = FVector2D(1280, 720);
	Logo = FImageUtils::ImportFileAsTexture2D(FPaths::ProjectContentDir() / TEXT("StronkieData/Art/stronkie_soft_logo_screen.png"));
	if (Logo)
	{
		LogoBrush.SetResourceObject(Logo);
		LogoBrush.ImageSize = FVector2D(Logo->GetSizeX(), Logo->GetSizeY());
	}

	TSharedRef<SWidget> Screen = SNew(SOverlay)
		+ SOverlay::Slot()[SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(FLinearColor::Black)]
		+ SOverlay::Slot()
		[
			SNew(SScaleBox).Stretch(EStretch::ScaleToFit)
			[
				SNew(SImage).Image_Lambda([this]() { return bLogoOnly ? &LogoBrush : &VideoBrush; })
				.Visibility_Lambda([this]() { return (bStarted || bLogoOnly) ? EVisibility::HitTestInvisible : EVisibility::Hidden; })
			]
		];
	InKit->GetUI()->SetScreen(Screen, Screen, false);
	InKit->GetUI()->FadeTo(0.f, 0.f);
}

bool UStronkieIntroPlayer::Tick(float DeltaTime)
{
	UStronkieSubsystem* K = Kit.Get();
	if (!K || bDone) return true;
	const float Dt = FMath::Min((float)FApp::GetDeltaTime(), 0.1f);
	Time += Dt;

	if (!bStarted && !bLogoOnly)
	{
		if (Player && Player->IsPlaying() && Player->GetTime().GetTotalSeconds() > 0.0)
		{
			bStarted = true;
			SoundId = K->GetAudio()->PlayJingle(TEXT("stronkie_intro"));   // the intro's sound, in sync
		}
		else if (Time > 2.5f)
		{
			// no video on this PC: show the Stronkie Soft logo with the sound instead
			bLogoOnly = true;
			PlayTime = 0.f;
			SoundId = K->GetAudio()->PlayJingle(TEXT("stronkie_intro"));
			UE_LOG(LogStronkie, Warning, TEXT("Intro movie did not start - showing the logo"));
		}
	}
	if (bStarted || bLogoOnly) PlayTime += Dt;

	const double Duration = Player ? Player->GetDuration().GetTotalSeconds() : 0.0;
	const bool bVideoEnd = bStarted && Player && (!Player->IsPlaying() || (Duration > 1.0 && PlayTime >= Duration - 0.05));
	const bool bLogoEnd = bLogoOnly && PlayTime > 6.f;
	if (bVideoEnd || bLogoEnd || Time > 16.f || (Time > 0.4f && K->GetInput()->State.bAny))
	{
		K->GetInput()->Consume();
		Stop();
		return true;
	}
	return false;
}

void UStronkieIntroPlayer::Stop()
{
	if (bDone) return;
	bDone = true;
	if (UStronkieSubsystem* K = Kit.Get())
	{
		if (SoundId >= 0) K->GetAudio()->StopSound(SoundId);
	}
	if (Player) Player->Close();
}
