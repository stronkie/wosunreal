// Stronkie Soft Unreal Kit - screens. See StronkieGameModes.h
#include "Misc/App.h"
#include "Game/StronkieGameModes.h"
#include "Core/StronkieSubsystem.h"
#include "Core/StronkieKitSettings.h"
#include "Audio/StronkieAudio.h"
#include "Input/StronkieInput.h"
#include "Save/StronkieSaveGame.h"
#include "DevMenu/StronkieDevMenu.h"
#include "UI/StronkieUI.h"
#include "UI/StronkieWidgets.h"
#include "Player/StronkiePlayerController.h"
#include "Player/StronkieCharacter.h"
#include "World/StronkieWorld.h"
#include "StronkieKit.h"
#include "MediaPlayer.h"
#include "MediaTexture.h"
#include "FileMediaSource.h"
#include "ImageUtils.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Text/STextBlock.h"
#include "Styling/CoreStyle.h"

#define LOCTEXT_NAMESPACE "StronkieKit"

// ======================================================================= base

AStronkieGameModeBase::AStronkieGameModeBase()
{
	PlayerControllerClass = AStronkiePlayerController::StaticClass();
	DefaultPawnClass = nullptr;
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bTickEvenWhenPaused = true;
}

UStronkieSubsystem* AStronkieGameModeBase::Kit() const
{
	return UStronkieSubsystem::Get(this);
}

void AStronkieGameModeBase::BeginPlay()
{
	Super::BeginPlay();
	if (UStronkieSubsystem* K = Kit()) K->StartWorld(GetWorld());
}

void AStronkieGameModeBase::RestartPlayer(AController* NewPlayer)
{
	if (!NewPlayer || !PlayerClass) return;          // screens without a player
	if (!bWorldReady) { WaitingPlayers.AddUnique(NewPlayer); return; }
	if (APawn* Old = NewPlayer->GetPawn()) Old->Destroy();
	const FTransform T = GetPlayerSpawn();
	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	AStronkieCharacter* C = GetWorld()->SpawnActor<AStronkieCharacter>(PlayerClass, T, P);
	if (!C) return;
	NewPlayer->Possess(C);
	NewPlayer->SetControlRotation(FRotator(-12.f, T.Rotator().Yaw, 0.f));
}

void AStronkieGameModeBase::SpawnPlayers()
{
	bWorldReady = true;
	for (const TWeakObjectPtr<AController>& C : WaitingPlayers)
		if (C.IsValid()) RestartPlayer(C.Get());
	WaitingPlayers.Reset();
}

// ======================================================================= intro

AStronkieIntroGameMode::AStronkieIntroGameMode() {}

void AStronkieIntroGameMode::BeginPlay()
{
	Super::BeginPlay();
	UStronkieSubsystem* K = Kit();
	if (!K) return;
	K->GetUI()->FadeTo(0.f, 0.f);
	if (FParse::Param(FCommandLine::Get(), TEXT("skipintro"))) { Finish(); return; }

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
	K->GetUI()->SetScreen(Screen, Screen, false);
}

void AStronkieIntroGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UStronkieSubsystem* K = Kit();
	if (!K || bDone) return;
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
	const bool bVideoEnd = bStarted && (!Player->IsPlaying() || (Duration > 1.0 && PlayTime >= Duration - 0.05));
	const bool bLogoEnd = bLogoOnly && PlayTime > 6.f;
	if (bVideoEnd || bLogoEnd || Time > 16.f || (Time > 0.4f && K->GetInput()->State.bAny))
	{
		Finish();
	}
}

void AStronkieIntroGameMode::Finish()
{
	if (bDone) return;
	bDone = true;
	if (UStronkieSubsystem* K = Kit())
	{
		K->GetInput()->Consume();
		if (SoundId >= 0) K->GetAudio()->StopSound(SoundId);
		K->GoToTitle();
	}
}

void AStronkieIntroGameMode::EndPlay(const EEndPlayReason::Type Reason)
{
	if (Player) Player->Close();
	if (UStronkieSubsystem* K = Kit()) K->GetUI()->ClearScreen();
	Super::EndPlay(Reason);
}

// ======================================================================= title

AStronkieTitleGameMode::AStronkieTitleGameMode()
{
	SceneClass = AStronkieVillage::StaticClass();
}

void AStronkieTitleGameMode::BeginPlay()
{
	Super::BeginPlay();
	UStronkieSubsystem* K = Kit();
	if (!K) return;
	GetWorld()->SpawnActor<AStronkieSky>();
	if (SceneClass)
	{
		if (AStronkieWorldBuilder* B = GetWorld()->SpawnActor<AStronkieWorldBuilder>(SceneClass)) B->EnsureBuilt();
	}
	FlyCam = GetWorld()->SpawnActor<ACameraActor>(FVector(0, -3000, 900), FRotator(-14, 90, 0));
	if (FlyCam) FlyCam->GetCameraComponent()->SetFieldOfView(70.f);
	if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0)) PC->SetViewTarget(FlyCam);
	K->GetAudio()->PlayMusic(GetDefault<UStronkieKitSettings>()->TitleMusic);
	ShowMainMenu();
}

void AStronkieTitleGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!FlyCam) return;
	// slow flight around the village square
	Orbit += DeltaSeconds * 5.f;
	const FRotator Dir(0.f, Orbit - 90.f, 0.f);
	const FVector Pos = Dir.RotateVector(FVector(3300.f, 0, 0)) + FVector(0, 0, 820.f + 120.f * FMath::Sin(Orbit * 0.02f));
	FlyCam->SetActorLocationAndRotation(Pos, (FVector(0, 0, 250) - Pos).Rotation());
}

void AStronkieTitleGameMode::ShowMainMenu()
{
	UStronkieSubsystem* K = Kit();
	if (!K) return;
	TWeakObjectPtr<AStronkieTitleGameMode> Self(this);
	TWeakObjectPtr<UStronkieSubsystem> WK(K);
	auto Back = [Self]() { if (Self.IsValid()) Self->ShowMainMenu(); };

	TArray<FStronkieMenuItem> Items;
	Items.Add(FStronkieMenuItem(LOCTEXT("Start", "START GAME"), [WK]() { if (WK.IsValid()) WK->StartGame(); }));
	Items.Add(FStronkieMenuItem(LOCTEXT("Hi", "HI-SCORES"), [WK, Self, Back]()
	{
		if (Self.IsValid()) Self->MainSelected = 1;
		if (WK.IsValid()) WK->ShowHiScores(GetDefault<UStronkieKitSettings>()->MainScoreTable, 0, Back);
	}));
	Items.Add(FStronkieMenuItem(LOCTEXT("Medals", "MEDALS"), [WK, Self, Back]()
	{
		if (Self.IsValid()) Self->MainSelected = 2;
		if (WK.IsValid()) WK->ShowMedals(Back);
	}));
	Items.Add(FStronkieMenuItem(LOCTEXT("Options", "OPTIONS"), [Self]() { if (Self.IsValid()) { Self->MainSelected = 3; Self->ShowOptions(); } }));
	Items.Add(FStronkieMenuItem(LOCTEXT("Itch", "STRONKIE SOFT ON ITCH.IO"), [WK]() { if (WK.IsValid()) WK->OpenItch(); }));
	Items.Add(FStronkieMenuItem(LOCTEXT("Discord", "DISCORD"), [WK]() { if (WK.IsValid()) WK->OpenDiscord(); }));
	Items.Add(FStronkieMenuItem(LOCTEXT("Quit", "QUIT"), [Self]()
	{
		if (Self.IsValid()) UKismetSystemLibrary::QuitGame(Self.Get(), nullptr, EQuitPreference::Quit, false);
	}));

	const UStronkieKitSettings* S = GetDefault<UStronkieKitSettings>();
	TSharedRef<SStronkieMenu> Menu = SNew(SStronkieMenu).Items(Items).Kit(WK).ItemSize(26);
	Menu->Selected = MainSelected;
	TSharedRef<SWidget> Screen = SNew(SOverlay)
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0, 50, 0, 0)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				SNew(STextBlock).Text(FText::FromString(S->GameTitle.ToUpper())).Font(StronkieStyle::Font(64))
				.ColorAndOpacity(StronkieStyle::Gold()).ShadowOffset(FVector2D(4, 4)).ShadowColorAndOpacity(FLinearColor(0.15f, 0.03f, 0.f, 0.9f))
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 4, 0, 0)
			[
				SNew(STextBlock).Text(FText::FromString(S->Subtitle)).Font(StronkieStyle::Font(24, false))
				.ColorAndOpacity(StronkieStyle::Cyan()).ShadowOffset(FVector2D(2, 2))
			]
		]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(0, 120, 0, 0)[Menu]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0, 0, 0, 18)
		[
			SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("%s   -   %s   -   (c) 2026"), *K->VersionText(), *K->CreditText())))
			.Font(StronkieStyle::Font(16, false)).ColorAndOpacity(FLinearColor(0.9f, 0.9f, 0.95f)).ShadowOffset(FVector2D(2, 2))
		];
	K->GetUI()->SetScreen(Screen, Menu, true);
}

void AStronkieTitleGameMode::ShowOptions()
{
	UStronkieSubsystem* K = Kit();
	if (!K) return;
	TWeakObjectPtr<AStronkieTitleGameMode> Self(this);
	auto Back = [Self]() { if (Self.IsValid()) Self->ShowMainMenu(); };
	TSharedRef<SStronkieMenu> Menu = SNew(SStronkieMenu)
		.Title(LOCTEXT("OptTitle", "OPTIONS"))
		.Footer(LOCTEXT("OptFoot", "LEFT / RIGHT to change"))
		.Items(K->MakeOptionItems(Back))
		.Kit(TWeakObjectPtr<UStronkieSubsystem>(K))
		.OnBack(Back);
	K->GetUI()->SetScreen(Menu, Menu, true);
}

// ======================================================================= play (kit test: the village)

AStronkiePlayGameMode::AStronkiePlayGameMode()
{
	PlayerClass = AStronkieCharacter::StaticClass();
	WorldClass = AStronkieVillage::StaticClass();
}

FTransform AStronkiePlayGameMode::GetPlayerSpawn() const
{
	if (Scene) return FTransform(FRotator(0, Scene->PlayerStartYaw, 0), Scene->PlayerStart);
	return Super::GetPlayerSpawn();
}

void AStronkiePlayGameMode::BeginPlay()
{
	Super::BeginPlay();
	UStronkieSubsystem* K = Kit();
	if (!K) return;
	GetWorld()->SpawnActor<AStronkieSky>();
	Scene = WorldClass ? GetWorld()->SpawnActor<AStronkieWorldBuilder>(WorldClass) : nullptr;
	if (Scene) Scene->EnsureBuilt();
	SpawnPlayers();
	SpawnPickups();
	BuildHud();
	AddCheats();
	K->GetAudio()->PlayMusic(GetDefault<UStronkieKitSettings>()->GameMusic);
	UStronkieSave* Save = K->GetSave();
	Save->SetProgress(TEXT("games_played"), Save->GetProgress(TEXT("games_played")) + 1);
	if (Scene) UE_LOG(LogStronkie, Log, TEXT("World built: %d parts"), Scene->PartCount());
}

void AStronkiePlayGameMode::SpawnPickups()
{
	AStronkieVillage* V = Cast<AStronkieVillage>(Scene);
	if (!V) return;
	for (const FVector& P : V->PickupSpots)
	{
		AStronkiePickup* C = GetWorld()->SpawnActor<AStronkiePickup>(P, FRotator::ZeroRotator);
		if (!C) continue;
		C->OnPickedUp.AddDynamic(this, &AStronkiePlayGameMode::OnPickup);
		Pickups.Add(C);
	}
	CoinsTotal = Pickups.Num();
}

void AStronkiePlayGameMode::OnPickup(AStronkiePickup* Pickup)
{
	if (bFinished) return;
	++Coins;
	AddScore(Pickup ? Pickup->Value : 100);
	if (UStronkieSubsystem* K = Kit()) K->GetSave()->AwardMedal(TEXT("first_coin"));
	if (Coins >= CoinsTotal) FinishGame(true);
}

void AStronkiePlayGameMode::AddScore(int32 Points)
{
	Score = FMath::Max(0, Score + Points);
}

void AStronkiePlayGameMode::AddCheats()
{
	UStronkieSubsystem* K = Kit();
	if (!K) return;
	TWeakObjectPtr<AStronkiePlayGameMode> Self(this);
	K->GetDevMenu()->AddCheat(TEXT("Collect all coins"), [Self]()
	{
		if (!Self.IsValid()) return;
		for (const TWeakObjectPtr<AStronkiePickup>& P : Self->Pickups)
			if (P.IsValid()) { AStronkiePickup* Pk = P.Get(); Self->OnPickup(Pk); Pk->Destroy(); }
	});
	K->GetDevMenu()->AddCheat(TEXT("Add 1000 points"), [Self]() { if (Self.IsValid()) Self->AddScore(1000); },
		[Self]() { return Self.IsValid() ? FString::FromInt(Self->Score) : FString(); });
	K->GetDevMenu()->AddCheat(TEXT("Teleport to start"), [Self]()
	{
		if (!Self.IsValid()) return;
		if (AStronkieCharacter* C = Cast<AStronkieCharacter>(UGameplayStatics::GetPlayerPawn(Self.Get(), 0)))
		{
			const FTransform T = Self->GetPlayerSpawn();
			C->TeleportToSpot(T.GetLocation(), T.Rotator().Yaw);
		}
	});
}

void AStronkiePlayGameMode::BuildHud()
{
	UStronkieSubsystem* K = Kit();
	if (!K) return;
	TWeakObjectPtr<AStronkiePlayGameMode> Self(this);
	TWeakObjectPtr<UStronkieSubsystem> WK(K);
	auto Line = [](TFunction<FText()> Get, int32 Size, FLinearColor Color) -> TSharedRef<SWidget>
	{
		return SNew(STextBlock).Font(StronkieStyle::Font(Size)).ColorAndOpacity(Color)
			.ShadowOffset(FVector2D(2, 2)).ShadowColorAndOpacity(FLinearColor(0, 0, 0, 0.9f))
			.Text_Lambda([Get]() { return Get(); });
	};
	TSharedRef<SWidget> Hud = SNew(SOverlay).Visibility(EVisibility::HitTestInvisible)
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(24, 16, 0, 0)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[Line([Self]() { return FText::FromString(Self.IsValid() ? FString::Printf(TEXT("SCORE  %07d"), Self->Score) : FString()); }, 26, StronkieStyle::Gold())]
			+ SVerticalBox::Slot().AutoHeight()[Line([Self]() { return FText::FromString(Self.IsValid() ? FString::Printf(TEXT("COINS  %d / %d"), Self->Coins, Self->CoinsTotal) : FString()); }, 20, FLinearColor::White)]
			+ SVerticalBox::Slot().AutoHeight()[Line([Self]()
			{
				if (!Self.IsValid()) return FText::GetEmpty();
				const int32 S = FMath::FloorToInt(Self->PlayTime);
				return FText::FromString(FString::Printf(TEXT("TIME   %02d:%02d"), S / 60, S % 60));
			}, 20, FLinearColor::White)]
		]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0, 0, 0, 26)
		[
			SNew(STextBlock).Font(StronkieStyle::Font(17, false)).Justification(ETextJustify::Center).ShadowOffset(FVector2D(2, 2))
			.Text(LOCTEXT("Hint", "WALK: WASD / arrows / left stick / joystick     LOOK: mouse / right stick     JUMP: SPACE / A / fire\nRUN: SHIFT / left trigger     CAMERA: V / TAB / right stick click     PAUSE: ESC / START     Collect all the coins!"))
			.ColorAndOpacity_Lambda([Self]() { return FSlateColor(FLinearColor(1, 1, 1, Self.IsValid() ? FMath::Clamp(Self->HintTime, 0.f, 1.f) : 0.f)); })
		];
	K->GetUI()->SetHud(Hud);
}

void AStronkiePlayGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UStronkieSubsystem* K = Kit();
	if (!K) return;
	if (!bPaused && !bFinished)
	{
		PlayTime += DeltaSeconds;
		HintTime -= DeltaSeconds;
		if (AStronkieCharacter* C = Cast<AStronkieCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)))
		{
			if (C->MetresWalked > 1000.f) K->GetSave()->AwardMedal(TEXT("explorer"));
		}
	}
	if (!bPaused && !bFinished && !K->GetDevMenu()->IsOpen() && K->GetInput()->State.bPause)
	{
		K->GetInput()->Consume();
		Pause(true);
	}
}

void AStronkiePlayGameMode::Pause(bool bOn)
{
	UStronkieSubsystem* K = Kit();
	if (!K) return;
	bPaused = bOn;
	UGameplayStatics::SetGamePaused(this, bOn);
	if (bOn) ShowPauseMenu();
	else K->GetUI()->ClearScreen();
}

void AStronkiePlayGameMode::ShowPauseMenu()
{
	UStronkieSubsystem* K = Kit();
	if (!K) return;
	TWeakObjectPtr<AStronkiePlayGameMode> Self(this);
	TWeakObjectPtr<UStronkieSubsystem> WK(K);
	auto Resume = [Self]() { if (Self.IsValid()) Self->Pause(false); };
	auto BackToPause = [Self]() { if (Self.IsValid()) Self->ShowPauseMenu(); };
	TArray<FStronkieMenuItem> Items;
	Items.Add(FStronkieMenuItem(LOCTEXT("Resume", "RESUME"), Resume));
	Items.Add(FStronkieMenuItem(LOCTEXT("POpt", "OPTIONS"), [WK, BackToPause]()
	{
		if (!WK.IsValid()) return;
		TSharedRef<SStronkieMenu> M = SNew(SStronkieMenu).Title(LOCTEXT("OptTitle2", "OPTIONS"))
			.Items(WK->MakeOptionItems(BackToPause)).Kit(WK).OnBack(BackToPause);
		WK->GetUI()->SetScreen(M, M, true);
	}));
	Items.Add(FStronkieMenuItem(LOCTEXT("Restart", "RESTART"), [WK]() { if (WK.IsValid()) WK->StartGame(); }));
	Items.Add(FStronkieMenuItem(LOCTEXT("ToTitle", "QUIT TO TITLE"), [WK]() { if (WK.IsValid()) WK->GoToTitle(); }));
	TSharedRef<SStronkieMenu> Menu = SNew(SStronkieMenu).Title(LOCTEXT("Paused", "PAUSED")).Items(Items).Kit(WK).OnBack(Resume);
	K->GetUI()->SetScreen(Menu, Menu, true);
}

void AStronkiePlayGameMode::FinishGame(bool bWon)
{
	UStronkieSubsystem* K = Kit();
	if (!K || bFinished) return;
	bFinished = true;
	if (AStronkieCharacter* C = Cast<AStronkieCharacter>(UGameplayStatics::GetPlayerPawn(this, 0))) C->bControlsLocked = true;

	UStronkieSave* Save = K->GetSave();
	if (bWon)
	{
		const int32 Bonus = FMath::Max(0, 300 - FMath::FloorToInt(PlayTime)) * 10;
		AddScore(Bonus);
		K->GetUI()->ShowMessage(FString::Printf(TEXT("ALL COINS!  TIME BONUS %d"), Bonus), StronkieStyle::Gold(), 3.f);
		K->GetAudio()->PlayJingle(TEXT("medal"));
		Save->AwardMedal(TEXT("all_coins"));
		if (PlayTime < 120.f) Save->AwardMedal(TEXT("speedy"));
		const int32 Best = Save->GetProgress(TEXT("best_time_seconds"), 0);
		if (Best == 0 || PlayTime < Best) Save->SetProgress(TEXT("best_time_seconds"), FMath::CeilToInt(PlayTime), false);
	}
	Save->SetProgress(TEXT("coins_total"), Save->GetProgress(TEXT("coins_total")) + Coins);

	const FString Table = GetDefault<UStronkieKitSettings>()->MainScoreTable;
	TWeakObjectPtr<AStronkiePlayGameMode> Self(this);
	if (Save->IsHighScore(Table, Score) && !K->IsDevMode())
	{
		TSharedRef<SStronkieNameEntry> E = SNew(SStronkieNameEntry)
			.Title(FText::Format(LOCTEXT("NewHi", "NEW HI-SCORE!  {0}"), FText::AsNumber(Score)))
			.StartName(Save->Data.Options.LastName)
			.Kit(TWeakObjectPtr<UStronkieSubsystem>(K))
			.OnDone([Self](const FString& Name) { if (Self.IsValid()) Self->AfterNameEntry(Name); });
		K->GetUI()->SetScreen(E, E, true);
	}
	else
	{
		AfterNameEntry(FString());
	}
}

void AStronkiePlayGameMode::AfterNameEntry(const FString& Name)
{
	UStronkieSubsystem* K = Kit();
	if (!K) return;
	const FString Table = GetDefault<UStronkieKitSettings>()->MainScoreTable;
	const int32 Place = Name.IsEmpty() ? 0 : K->GetSave()->SubmitScore(Table, Name, Score);
	TWeakObjectPtr<AStronkiePlayGameMode> Self(this);
	K->ShowHiScores(Table, Place, [Self, Place]() { if (Self.IsValid()) Self->ShowEndMenu(Place); });
}

void AStronkiePlayGameMode::ShowEndMenu(int32 Place)
{
	UStronkieSubsystem* K = Kit();
	if (!K) return;
	TWeakObjectPtr<UStronkieSubsystem> WK(K);
	TArray<FStronkieMenuItem> Items;
	Items.Add(FStronkieMenuItem(LOCTEXT("Again", "PLAY AGAIN"), [WK]() { if (WK.IsValid()) WK->StartGame(); }));
	Items.Add(FStronkieMenuItem(LOCTEXT("Title", "TITLE SCREEN"), [WK]() { if (WK.IsValid()) WK->GoToTitle(); }));
	TSharedRef<SStronkieMenu> Menu = SNew(SStronkieMenu)
		.Title(FText::Format(LOCTEXT("EndTitle", "SCORE {0}"), FText::AsNumber(Score)))
		.Footer(Place > 0 ? FText::Format(LOCTEXT("EndPlace", "You are number {0} on the hi-score table!"), Place) : FText::GetEmpty())
		.Items(Items).Kit(WK);
	K->GetUI()->SetScreen(Menu, Menu, true);
}

#undef LOCTEXT_NAMESPACE
