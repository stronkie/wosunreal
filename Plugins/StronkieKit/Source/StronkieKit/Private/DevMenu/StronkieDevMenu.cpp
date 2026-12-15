// Stronkie Soft Unreal Kit - DEV menu. See StronkieDevMenu.h
#include "DevMenu/StronkieDevMenu.h"
#include "Core/StronkieSubsystem.h"
#include "Core/StronkieKitSettings.h"
#include "UI/StronkieUI.h"
#include "UI/StronkieWidgets.h"
#include "Save/StronkieSaveGame.h"
#include "Audio/StronkieAudio.h"
#include "Player/StronkieCharacter.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

#define LOCTEXT_NAMESPACE "StronkieKit"

void UStronkieDevMenu::Init(UStronkieSubsystem* InKit)
{
	Kit = InKit;
}

void UStronkieDevMenu::Toggle()
{
	if (bOpen) Close(); else Open();
}

void UStronkieDevMenu::Open()
{
	if (!Kit.IsValid()) return;
	Kit->SetDevMode(true);
	bOpen = true;
	UWorld* World = Kit->GetWorld();
	if (World && !UGameplayStatics::IsGamePaused(World))
	{
		bPausedByMe = UGameplayStatics::SetGamePaused(World, true);
	}
	Rebuild();
}

void UStronkieDevMenu::Close()
{
	if (!bOpen) return;
	bOpen = false;
	if (Menu.IsValid()) LastSelected = Menu->Selected;
	Menu.Reset();
	if (Kit.IsValid())
	{
		Kit->GetUI()->SetDevLayer(nullptr, nullptr);
		UWorld* World = Kit->GetWorld();
		if (World && bPausedByMe) UGameplayStatics::SetGamePaused(World, false);
	}
	bPausedByMe = false;
}

void UStronkieDevMenu::AddCheat(const FString& Name, TFunction<void()> Run, TFunction<FString()> State)
{
	FCheat C;
	C.Name = Name; C.Run = MoveTemp(Run); C.State = MoveTemp(State);
	GameCheats.Add(MoveTemp(C));
	if (bOpen) Rebuild();
}

void UStronkieDevMenu::AddCheatEvent(const FString& Name, FStronkieCheatEvent Event)
{
	const int32 Index = BlueprintEvents.Add(Event);
	TWeakObjectPtr<UStronkieDevMenu> Self(this);
	AddCheat(Name, [Self, Index]()
	{
		if (Self.IsValid() && Self->BlueprintEvents.IsValidIndex(Index)) Self->BlueprintEvents[Index].ExecuteIfBound();
	});
}

void UStronkieDevMenu::ClearGameCheats()
{
	GameCheats.Reset();
	BlueprintEvents.Reset();
}

void UStronkieDevMenu::Rebuild()
{
	if (!Kit.IsValid() || !bOpen) return;
	TWeakObjectPtr<UStronkieSubsystem> K = Kit;
	TWeakObjectPtr<UStronkieDevMenu> Self(this);
	auto OnOff = [](bool b) { return b ? FText::FromString(TEXT("ON")) : FText::FromString(TEXT("OFF")); };

	TArray<FStronkieMenuItem> Items;
	auto AddToggle = [&Items, OnOff, Self](const TCHAR* Label, bool UStronkieDevMenu::* Flag)
	{
		FStronkieMenuItem It;
		It.Label = FText::FromString(Label);
		It.GetValue = [Self, Flag, OnOff]() { return Self.IsValid() ? OnOff(Self.Get()->*Flag) : FText::GetEmpty(); };
		It.OnSelect = [Self, Flag]() { if (Self.IsValid()) Self.Get()->*Flag = !(Self.Get()->*Flag); };
		It.OnAdjust = [Self, Flag](int32) { if (Self.IsValid()) Self.Get()->*Flag = !(Self.Get()->*Flag); };
		Items.Add(It);
	};

	// --- the game's own cheats first
	for (const FCheat& C : GameCheats)
	{
		FStronkieMenuItem It;
		It.Label = FText::FromString(C.Name);
		if (C.State) { TFunction<FString()> St = C.State; It.GetValue = [St]() { return FText::FromString(St()); }; }
		TFunction<void()> Run = C.Run;
		It.OnSelect = [Run, Self]() { if (Run) Run(); if (Self.IsValid()) Self->Rebuild(); };
		Items.Add(It);
	}

	AddToggle(TEXT("God mode"), &UStronkieDevMenu::bGodMode);
	AddToggle(TEXT("Fly (through walls)"), &UStronkieDevMenu::bFlyMode);
	AddToggle(TEXT("Super speed"), &UStronkieDevMenu::bSuperSpeed);
	AddToggle(TEXT("Show FPS"), &UStronkieDevMenu::bShowFps);
	{
		FStronkieMenuItem It;
		It.Label = LOCTEXT("DevSpeed", "Game speed");
		It.GetValue = [Self]() { return FText::FromString(Self.IsValid() ? FString::Printf(TEXT("x%.2f"), Self->GameSpeed) : FString()); };
		It.OnAdjust = [Self, K](int32 Dir)
		{
			if (!Self.IsValid() || !K.IsValid()) return;
			static const float Speeds[] = { 0.25f, 0.5f, 1.f, 1.5f, 2.f, 4.f };
			int32 Idx = 2;
			for (int32 i = 0; i < 6; ++i) if (FMath::IsNearlyEqual(Speeds[i], Self->GameSpeed)) Idx = i;
			Idx = FMath::Clamp(Idx + Dir, 0, 5);
			Self->GameSpeed = Speeds[Idx];
			UGameplayStatics::SetGlobalTimeDilation(K->GetWorld(), Self->GameSpeed);
		};
		Items.Add(It);
	}
	{
		FStronkieMenuItem It;
		It.Label = LOCTEXT("DevCam", "Camera");
		It.GetValue = [K]() { return FText::FromString(K.IsValid() && K->GetSave()->Data.Options.bThirdPerson ? TEXT("3RD PERSON") : TEXT("1ST PERSON")); };
		It.OnSelect = [K]() { if (K.IsValid()) K->ToggleCamera(); };
		It.OnAdjust = [K](int32) { if (K.IsValid()) K->ToggleCamera(); };
		Items.Add(It);
	}
	Items.Add(FStronkieMenuItem(LOCTEXT("DevSound", "Sound test (coin + medal)"), [K]()
	{
		if (!K.IsValid()) return;
		K->GetAudio()->PlaySfx(TEXT("coin"));
		K->GetAudio()->PlaySfx(TEXT("medal"), 0.8f, 0.f, 1.f);
		K->GetUI()->ShowMessage(FString::Printf(TEXT("MUSIC: %s"), K->GetAudio()->CurrentMusic().IsEmpty() ? TEXT("none") : *K->GetAudio()->CurrentMusic()), FLinearColor::White, 2.f);
	}));
	Items.Add(FStronkieMenuItem(LOCTEXT("DevMedals", "Give all medals"), [K]()
	{
		if (!K.IsValid()) return;
		UStronkieSave* S = K->GetSave();
		const bool bOld = S->bBlockRecords;
		S->bBlockRecords = false;
		for (const FStronkieMedalDef& M : GetDefault<UStronkieKitSettings>()->Medals) S->AwardMedal(M.Id);
		S->bBlockRecords = bOld;
	}));
	Items.Add(FStronkieMenuItem(LOCTEXT("DevReset", "Reset save (scores, medals, progress)"), [K]()
	{
		if (!K.IsValid()) return;
		K->GetSave()->ResetAll();
		K->GetUI()->ShowMessage(TEXT("SAVE RESET"), FLinearColor(1.f, 0.4f, 0.3f), 2.f);
	}));
	Items.Add(FStronkieMenuItem(LOCTEXT("DevDevOff", "DEV mode OFF + close"), [K, Self]()
	{
		if (!Self.IsValid() || !K.IsValid()) return;
		Self->bGodMode = Self->bFlyMode = Self->bSuperSpeed = Self->bShowFps = false;
		Self->GameSpeed = 1.f;
		UGameplayStatics::SetGlobalTimeDilation(K->GetWorld(), 1.f);
		Self->Close();
		K->SetDevMode(false);
	}));
	Items.Add(FStronkieMenuItem(LOCTEXT("DevTitle", "Back to title screen"), [K, Self]()
	{
		if (Self.IsValid()) Self->Close();
		if (K.IsValid()) K->GoToTitle();
	}));
	Items.Add(FStronkieMenuItem(LOCTEXT("DevQuit", "Quit game"), [K]()
	{
		if (K.IsValid()) UKismetSystemLibrary::QuitGame(K->GetWorld(), nullptr, EQuitPreference::Quit, false);
	}));
	Items.Add(FStronkieMenuItem(LOCTEXT("DevClose", "Close"), [Self]() { if (Self.IsValid()) Self->Close(); }));

	const int32 Keep = Menu.IsValid() ? Menu->Selected : LastSelected;
	SAssignNew(Menu, SStronkieMenu)
		.Title(LOCTEXT("DevTitleText", "DEV MENU"))
		.Footer(LOCTEXT("DevFooter", "CTRL + ALT + D  open / close     Hi-scores and medals are not saved in DEV mode"))
		.Items(Items)
		.Kit(K)
		.TitleSize(34)
		.ItemSize(20)
		.OnBack([Self]() { if (Self.IsValid()) Self->Close(); });
	Menu->Selected = FMath::Clamp(Keep, 0, Items.Num() - 1);
	Kit->GetUI()->SetDevLayer(Menu, Menu);
}

#undef LOCTEXT_NAMESPACE
