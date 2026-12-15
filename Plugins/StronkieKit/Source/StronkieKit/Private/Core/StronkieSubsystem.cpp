// Stronkie Soft Unreal Kit - the kit itself. See StronkieSubsystem.h
#include "Core/StronkieSubsystem.h"
#include "Core/StronkieKitSettings.h"
#include "Audio/StronkieAudio.h"
#include "Input/StronkieInput.h"
#include "Save/StronkieSaveGame.h"
#include "DevMenu/StronkieDevMenu.h"
#include "UI/StronkieUI.h"
#include "Player/StronkieCharacter.h"
#include "StronkieKit.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/GameUserSettings.h"
#include "GeneralProjectSettings.h"
#include "Kismet/GameplayStatics.h"
#include "HAL/PlatformProcess.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"
#include "Misc/App.h"
#include "Misc/PackageName.h"
#include "ShaderPipelineCache.h"
#include "PipelineStateCache.h"

#define LOCTEXT_NAMESPACE "StronkieKit"

UStronkieSubsystem* UStronkieSubsystem::Get(const UObject* WorldContextObject)
{
	if (!WorldContextObject || !GEngine) return nullptr;
	UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull);
	UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
	return GI ? GI->GetSubsystem<UStronkieSubsystem>() : nullptr;
}

void UStronkieSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Audio = NewObject<UStronkieAudio>(this);
	Audio->Init();
	Input = NewObject<UStronkieInput>(this);
	SaveData = NewObject<UStronkieSave>(this);
	SaveData->Load();
	DevMenu = NewObject<UStronkieDevMenu>(this);
	DevMenu->Init(this);
	UI = NewObject<UStronkieUI>(this);
	UI->Init(this);
	TWeakObjectPtr<UStronkieSubsystem> Self(this);
	SaveData->OnNotify = [Self](const FString& Text)
	{
		if (!Self.IsValid()) return;
		Self->GetUI()->ShowMessage(Text, StronkieStyle::Gold(), 3.f);
		Self->GetAudio()->PlaySfx(Text.StartsWith(TEXT("MEDAL")) ? TEXT("medal") : TEXT("menu_back"));
	};
	ApplyOptions();
	bReady = true;
	UE_LOG(LogStronkie, Log, TEXT("Stronkie Kit %s ready - %s %s"), STRONKIE_KIT_VERSION, *GameTitle(), *VersionText());
}

void UStronkieSubsystem::Deinitialize()
{
	bReady = false;
	if (UI) UI->Detach();
	if (Audio) Audio->StopMusic(0.f);
	Super::Deinitialize();
}

void UStronkieSubsystem::StartWorld(UWorld* World)
{
	if (!World) return;
	bTravelling = false;
	DevMenu->Close();
	DevMenu->ClearGameCheats();
	Audio->AttachToWorld(World);
	UI->AttachToViewport(World->GetGameViewport());
	UI->SetScreen(nullptr);
	UI->SetHud(nullptr);
	bAdventureCursor = false;
	bAdventureFreeLook = false;
	UI->FadeTo(0.f, 0.6f);
	SaveData->bBlockRecords = bDevMode;
	if (DevMenu->GameSpeed != 1.f) UGameplayStatics::SetGlobalTimeDilation(World, DevMenu->GameSpeed);
}

void UStronkieSubsystem::UpdateInput(APlayerController* PC, float DeltaTime)
{
	if (InputFrame == GFrameCounter) return;
	InputFrame = GFrameCounter;
	Input->Update(PC, DeltaTime);
}

void UStronkieSubsystem::Tick(float DeltaTime)
{
	UWorld* World = GetWorld();
	if (!World) return;
	// raw (not slowed down) frame time for UI and input
	const float RealDt = FMath::Clamp((float)FApp::GetDeltaTime(), 0.0001f, 0.1f);
	Fps = FMath::Lerp(Fps, 1.f / RealDt, 0.05f);

	UpdateInput(GetGameInstance()->GetFirstLocalPlayerController(World), RealDt);
	UI->Tick(RealDt);

	// CTRL + ALT + D = DEV menu (the same in every Stronkie Soft Unreal game)
	const bool bCtrl = Input->IsDown(EKeys::LeftControl) || Input->IsDown(EKeys::RightControl);
	const bool bAlt = Input->IsDown(EKeys::LeftAlt) || Input->IsDown(EKeys::RightAlt);
	if (bCtrl && bAlt && Input->WasPressed(EKeys::D))
	{
		DevMenu->Toggle();
		Input->Consume();
	}
	if (Input->WasPressed(EKeys::F11)) ToggleFullscreen();

	// screen change after the fade
	if (!PendingTravel.IsEmpty() && UI->GetFade() >= 0.99f)
	{
		const FString Options = FString::Printf(TEXT("game=%s"), *PendingTravel);
		FString Map = PendingMap;
		if (Map.IsEmpty() || !FPackageName::DoesPackageExist(Map))
		{
			UE_LOG(LogStronkie, Warning, TEXT("Map %s not found - using the empty map"), *Map);
			Map = GetDefault<UStronkieKitSettings>()->GameMap;
		}
		PendingTravel.Reset();
		PendingMap.Reset();
		UGameplayStatics::SetGamePaused(World, false);
		UGameplayStatics::OpenLevel(World, FName(*Map), true, Options);
	}
}

int32 UStronkieSubsystem::ShadersCompiling() const
{
	// bundled PSO cache (if the game ships one) + PSOs precached for what is in the level now
	return (int32)FShaderPipelineCache::NumPrecompilesRemaining() + PipelineStateCache::GetNumActivePipelinePrecompileTasks();
}

FString UStronkieSubsystem::GameTitle() const
{
	return GetDefault<UStronkieKitSettings>()->GameTitle;
}

FString UStronkieSubsystem::VersionText() const
{
	FString V = GetDefault<UGeneralProjectSettings>()->ProjectVersion;
	if (V.IsEmpty()) V = TEXT("1.0");
	while (V.EndsWith(TEXT(".0.0"))) V.LeftChopInline(2);
	return TEXT("V") + V + (IsDemo() ? TEXT(" DEMO") : TEXT(""));
}

bool UStronkieSubsystem::IsDemo() const
{
	static const bool bDemo = FParse::Param(FCommandLine::Get(), TEXT("demo"))
		|| FPaths::FileExists(FPaths::ProjectContentDir() / TEXT("StronkieData/demo.txt"));
	return bDemo;
}

void UStronkieSubsystem::OpenItch() const
{
	FPlatformProcess::LaunchURL(*GetDefault<UStronkieKitSettings>()->ItchUrl, nullptr, nullptr);
}

void UStronkieSubsystem::OpenDiscord() const
{
	FPlatformProcess::LaunchURL(*GetDefault<UStronkieKitSettings>()->DiscordUrl, nullptr, nullptr);
}

void UStronkieSubsystem::SetDevMode(bool bOn)
{
	bDevMode = bOn;
	SaveData->bBlockRecords = bOn;
}

void UStronkieSubsystem::GoToScreen(const FString& MapPath, const FString& GameModePath)
{
	if (GameModePath.IsEmpty() || bTravelling) return;
	bTravelling = true;
	PendingTravel = GameModePath;
	PendingMap = MapPath;
	UI->SetLoading(true);
	UI->FadeTo(1.f, 0.35f);
}

void UStronkieSubsystem::GoToTitle()
{
	GoToScreen(GetDefault<UStronkieKitSettings>()->TitleMap, GetDefault<UStronkieKitSettings>()->TitleGameMode);
}

void UStronkieSubsystem::StartGame()
{
	GoToScreen(GetDefault<UStronkieKitSettings>()->PlayMap, GetDefault<UStronkieKitSettings>()->PlayGameMode);
}

bool UStronkieSubsystem::IsTopWidget(const TSharedRef<SWidget>& Widget) const
{
	return UI && UI->IsTopWidget(Widget) && !bTravelling;
}

bool UStronkieSubsystem::WantsCursor() const
{
	return (bAdventureCursor && !bAdventureFreeLook) || (UI && UI->WantsCursor());
}

void UStronkieSubsystem::ApplyOptions()
{
	const FStronkieOptions& O = SaveData->Data.Options;
	Audio->SetVolumes(O.MusicVolume, O.SfxVolume);
	Input->MouseSensitivity = O.MouseSensitivity;
	Input->bInvertY = O.bInvertY;
}

void UStronkieSubsystem::ToggleFullscreen()
{
	FStronkieOptions& O = SaveData->Data.Options;
	O.bFullscreen = !O.bFullscreen;
	SaveData->Save();
#if WITH_EDITOR
	if (GIsEditor) { UI->ShowMessage(TEXT("FULL SCREEN: only in the real game"), FLinearColor::White, 2.f); return; }
#endif
	if (UGameUserSettings* S = GEngine ? GEngine->GetGameUserSettings() : nullptr)
	{
		S->SetFullscreenMode(O.bFullscreen ? EWindowMode::WindowedFullscreen : EWindowMode::Windowed);
		if (!O.bFullscreen) S->SetScreenResolution(FIntPoint(1280, 720));
		S->ApplySettings(false);
	}
}

void UStronkieSubsystem::ToggleCamera()
{
	FStronkieOptions& O = SaveData->Data.Options;
	O.bThirdPerson = !O.bThirdPerson;
	SaveData->Save();
	if (UWorld* World = GetWorld())
	{
		if (AStronkieCharacter* C = Cast<AStronkieCharacter>(UGameplayStatics::GetPlayerPawn(World, 0)))
		{
			C->SetThirdPerson(O.bThirdPerson);
		}
	}
}

TArray<FStronkieMenuItem> UStronkieSubsystem::MakeOptionItems(TFunction<void()> OnBack)
{
	TWeakObjectPtr<UStronkieSubsystem> K(this);
	auto Pct = [](float V) { return FText::FromString(FString::Printf(TEXT("%d%%"), FMath::RoundToInt(V * 100.f))); };
	auto Changed = [K]() { if (K.IsValid()) { K->ApplyOptions(); K->GetSave()->Save(); } };
	TArray<FStronkieMenuItem> Items;

	FStronkieMenuItem Music;
	Music.Label = LOCTEXT("OptMusic", "Music");
	Music.GetValue = [K, Pct]() { return K.IsValid() ? Pct(K->GetSave()->Data.Options.MusicVolume) : FText::GetEmpty(); };
	Music.OnAdjust = [K, Changed](int32 D) { if (!K.IsValid()) return; float& V = K->GetSave()->Data.Options.MusicVolume; V = FMath::Clamp(V + D * 0.1f, 0.f, 1.f); Changed(); };
	Items.Add(Music);

	FStronkieMenuItem Sound;
	Sound.Label = LOCTEXT("OptSound", "Sound effects");
	Sound.GetValue = [K, Pct]() { return K.IsValid() ? Pct(K->GetSave()->Data.Options.SfxVolume) : FText::GetEmpty(); };
	Sound.OnAdjust = [K, Changed](int32 D) { if (!K.IsValid()) return; float& V = K->GetSave()->Data.Options.SfxVolume; V = FMath::Clamp(V + D * 0.1f, 0.f, 1.f); Changed(); };
	Items.Add(Sound);

	FStronkieMenuItem Mouse;
	Mouse.Label = LOCTEXT("OptMouse", "Mouse speed");
	Mouse.GetValue = [K, Pct]() { return K.IsValid() ? Pct(K->GetSave()->Data.Options.MouseSensitivity) : FText::GetEmpty(); };
	Mouse.OnAdjust = [K, Changed](int32 D) { if (!K.IsValid()) return; float& V = K->GetSave()->Data.Options.MouseSensitivity; V = FMath::Clamp(V + D * 0.1f, 0.2f, 3.f); Changed(); };
	Items.Add(Mouse);

	FStronkieMenuItem Invert;
	Invert.Label = LOCTEXT("OptInvert", "Invert up / down");
	Invert.GetValue = [K]() { return FText::FromString(K.IsValid() && K->GetSave()->Data.Options.bInvertY ? TEXT("ON") : TEXT("OFF")); };
	Invert.OnSelect = [K, Changed]() { if (!K.IsValid()) return; bool& B = K->GetSave()->Data.Options.bInvertY; B = !B; Changed(); };
	Invert.OnAdjust = [K, Changed](int32) { if (!K.IsValid()) return; bool& B = K->GetSave()->Data.Options.bInvertY; B = !B; Changed(); };
	Items.Add(Invert);

	FStronkieMenuItem Cam;
	Cam.Label = LOCTEXT("OptCam", "Camera");
	Cam.GetValue = [K]() { return FText::FromString(K.IsValid() && K->GetSave()->Data.Options.bThirdPerson ? TEXT("3RD PERSON") : TEXT("1ST PERSON")); };
	Cam.OnSelect = [K]() { if (K.IsValid()) K->ToggleCamera(); };
	Cam.OnAdjust = [K](int32) { if (K.IsValid()) K->ToggleCamera(); };
	Items.Add(Cam);

	FStronkieMenuItem Full;
	Full.Label = LOCTEXT("OptFull", "Full screen (F11)");
	Full.GetValue = [K]() { return FText::FromString(K.IsValid() && K->GetSave()->Data.Options.bFullscreen ? TEXT("ON") : TEXT("OFF")); };
	Full.OnSelect = [K]() { if (K.IsValid()) K->ToggleFullscreen(); };
	Full.OnAdjust = [K](int32) { if (K.IsValid()) K->ToggleFullscreen(); };
	Items.Add(Full);

	Items.Add(FStronkieMenuItem(LOCTEXT("OptBack", "Back"), OnBack));
	return Items;
}

void UStronkieSubsystem::ShowHiScores(const FString& Table, int32 Highlight, TFunction<void()> OnClose)
{
	TArray<TArray<FString>> Rows;
	const TArray<FStronkieScore> Scores = SaveData->GetScores(Table);
	for (int32 i = 0; i < Scores.Num(); ++i)
	{
		Rows.Add({ FString::Printf(TEXT("%2d."), i + 1), Scores[i].Name, Scores[i].Date, FString::Printf(TEXT("%07d"), Scores[i].Score) });
	}
	TSharedRef<SStronkieTable> W = SNew(SStronkieTable)
		.Title(LOCTEXT("HiTitle", "HI-SCORES"))
		.Rows(Rows)
		.Highlight(Highlight - 1)
		.Kit(TWeakObjectPtr<UStronkieSubsystem>(this))
		.OnClose(OnClose);
	UI->SetScreen(W, W);
}

void UStronkieSubsystem::ShowMedals(TFunction<void()> OnClose)
{
	TArray<TArray<FString>> Rows;
	for (const FStronkieMedalDef& M : GetDefault<UStronkieKitSettings>()->Medals)
	{
		const FString* When = SaveData->Data.Medals.Find(M.Id);
		Rows.Add({ FString(When ? TEXT("[*]") : TEXT("[ ]")), M.Name, When ? *When : M.Description });
	}
	// your records (progress numbers saved by the game)
	const FStronkieSaveData& D = SaveData->Data;
	auto Num = [&D](const TCHAR* Key) { const int32* V = D.Progress.Find(Key); return V ? *V : 0; };
	Rows.Add({ FString(), FString(), FString() });
	Rows.Add({ FString(TEXT("")), FString(TEXT("YOUR RECORDS")), FString() });
	Rows.Add({ FString(), FString(TEXT("Games played")), FString::FromInt(Num(TEXT("games_played"))) });
	Rows.Add({ FString(), FString(TEXT("Games finished")), FString::FromInt(Num(TEXT("games_won"))) });
	Rows.Add({ FString(), FString(TEXT("Coins collected")), FString::FromInt(Num(TEXT("coins_total"))) });
	Rows.Add({ FString(), FString(TEXT("Best score")), FString::FromInt(Num(TEXT("best_score"))) });
	int32 Tributes = 0;
	for (const auto& P : D.Progress) if (P.Key.StartsWith(TEXT("tribute.")) && P.Value > 0) ++Tributes;
	if (Num(TEXT("tributes_total")) > 0)
		Rows.Add({ FString(), FString(TEXT("Tributes found")), FString::Printf(TEXT("%d / %d"), Tributes, Num(TEXT("tributes_total"))) });
	const int32 Best = Num(TEXT("best_time_seconds"));
	Rows.Add({ FString(), FString(TEXT("Best time")), Best > 0 ? FString::Printf(TEXT("%d:%02d"), Best / 60, Best % 60) : FString(TEXT("-")) });
	const int32 Total = GetDefault<UStronkieKitSettings>()->Medals.Num();
	TSharedRef<SStronkieTable> W = SNew(SStronkieTable)
		.Title(FText::Format(LOCTEXT("MedTitle", "MEDALS  {0} / {1}"), SaveData->MedalCount(), Total))
		.Rows(Rows)
		.Kit(TWeakObjectPtr<UStronkieSubsystem>(this))
		.OnClose(OnClose);
	UI->SetScreen(W, W);
}

#undef LOCTEXT_NAMESPACE
