// Stronkie Soft Unreal Kit - UI manager. See StronkieUI.h
#include "UI/StronkieUI.h"
#include "UI/StronkieWidgets.h"
#include "Core/StronkieSubsystem.h"
#include "DevMenu/StronkieDevMenu.h"
#include "Engine/GameViewportClient.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Text/STextBlock.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Core/StronkieKitSettings.h"
#include "ImageUtils.h"
#include "Engine/Texture2D.h"
#include "Misc/Paths.h"

void UStronkieUI::Init(UStronkieSubsystem* InKit)
{
	Kit = InKit;
}

void UStronkieUI::Build()
{
	if (Root.IsValid()) return;
	TWeakObjectPtr<UStronkieSubsystem> K = Kit;
	const FString Pic = GetDefault<UStronkieKitSettings>()->LoadingScreen;
	if (!Pic.IsEmpty())
	{
		LoadingTexture = FImageUtils::ImportFileAsTexture2D(FPaths::ProjectContentDir() / TEXT("StronkieData/Art") / Pic);
		if (LoadingTexture)
		{
			LoadingBrush.SetResourceObject(LoadingTexture);
			LoadingBrush.ImageSize = FVector2D(LoadingTexture->GetSizeX(), LoadingTexture->GetSizeY());
		}
	}
	SAssignNew(Root, SOverlay).Visibility(EVisibility::SelfHitTestInvisible)
		+ SOverlay::Slot()[SAssignNew(ScreenSlot, SBox).Visibility(EVisibility::SelfHitTestInvisible)]
		+ SOverlay::Slot()[SAssignNew(HudSlot, SBox).Visibility(EVisibility::SelfHitTestInvisible)]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(0, 0, 0, 260)
		[SAssignNew(MessageBox, SVerticalBox).Visibility(EVisibility::HitTestInvisible)]
		+ SOverlay::Slot()[SAssignNew(DevSlot, SBox).Visibility(EVisibility::SelfHitTestInvisible)]
		+ SOverlay::Slot()
		[
			SNew(SBorder).Visibility(EVisibility::HitTestInvisible)
			.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
			.BorderBackgroundColor_Lambda([this]() { return FSlateColor(FLinearColor(0, 0, 0, Fade)); })
		]
		+ SOverlay::Slot()
		[
			SNew(SScaleBox).Stretch(EStretch::ScaleToFit).Visibility(EVisibility::HitTestInvisible)
			[
				SNew(SImage).Image(&LoadingBrush)
				.ColorAndOpacity_Lambda([this]() { return FSlateColor(FLinearColor(1, 1, 1, Fade)); })
				.Visibility_Lambda([this]() { return bLoading && LoadingTexture && Fade > 0.f ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
			]
		]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(0, 10, 16, 0)
		[
			SNew(SVerticalBox).Visibility(EVisibility::HitTestInvisible)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)
			[
				SNew(STextBlock).Text(FText::FromString(TEXT("DEV"))).Font(StronkieStyle::Font(26))
				.ColorAndOpacity(FLinearColor(1.f, 0.15f, 0.1f)).ShadowOffset(FVector2D(2, 2))
				.Visibility_Lambda([K]() { return K.IsValid() && K->IsDevMode() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)
			[
				SNew(STextBlock).Font(StronkieStyle::Font(16)).ColorAndOpacity(FLinearColor(0.4f, 1.f, 0.4f)).ShadowOffset(FVector2D(1, 1))
				.Text_Lambda([K]() { return K.IsValid() ? FText::FromString(FString::Printf(TEXT("%.0f FPS  %.1f ms"), K->GetFps(), 1000.f / FMath::Max(1.f, K->GetFps()))) : FText::GetEmpty(); })
				.Visibility_Lambda([K]() { return K.IsValid() && K->GetDevMenu() && K->GetDevMenu()->bShowFps ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
			]
		];
}

void UStronkieUI::AttachToViewport(UGameViewportClient* Viewport)
{
	Build();
	if (!Viewport) return;
	// (re)add: some level changes clear the viewport's widgets
	if (AttachedTo.IsValid()) AttachedTo->RemoveViewportWidgetContent(Root.ToSharedRef());
	Viewport->AddViewportWidgetContent(Root.ToSharedRef(), 50);
	AttachedTo = Viewport;
}

void UStronkieUI::Detach()
{
	if (AttachedTo.IsValid() && Root.IsValid()) AttachedTo->RemoveViewportWidgetContent(Root.ToSharedRef());
	AttachedTo.Reset();
}

void UStronkieUI::SetScreen(TSharedPtr<SWidget> Content, TSharedPtr<SWidget> Focus, bool bWantsCursor)
{
	Build();
	ScreenSlot->SetContent(Content.IsValid() ? Content.ToSharedRef() : SNullWidget::NullWidget);
	ScreenFocus = Focus.IsValid() ? Focus : Content;
	bScreenWantsCursor = Content.IsValid() && bWantsCursor;
}

void UStronkieUI::ClearScreen()
{
	SetScreen(nullptr);
}

void UStronkieUI::SetHud(TSharedPtr<SWidget> Content)
{
	Build();
	HudSlot->SetContent(Content.IsValid() ? Content.ToSharedRef() : SNullWidget::NullWidget);
}

void UStronkieUI::SetDevLayer(TSharedPtr<SWidget> Content, TSharedPtr<SWidget> Focus)
{
	Build();
	DevSlot->SetContent(Content.IsValid() ? Content.ToSharedRef() : SNullWidget::NullWidget);
	DevFocus = Focus.IsValid() ? Focus : Content;
}

bool UStronkieUI::IsTopWidget(const TSharedRef<SWidget>& Widget) const
{
	if (DevFocus.IsValid()) return DevFocus.Pin() == Widget;
	return ScreenFocus.IsValid() && ScreenFocus.Pin() == Widget;
}

bool UStronkieUI::WantsCursor() const
{
	return DevFocus.IsValid() || (ScreenFocus.IsValid() && bScreenWantsCursor);
}

void UStronkieUI::ShowMessage(const FString& Text, FLinearColor Color, float Seconds)
{
	Build();
	FMessage M;
	M.Time = Seconds;
	M.Widget = SNew(SBorder)
		.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
		.BorderBackgroundColor(FLinearColor(0, 0, 0, 0.55f))
		.Padding(FMargin(26, 10))
		[
			SNew(STextBlock).Text(FText::FromString(Text)).Font(StronkieStyle::Font(30)).ColorAndOpacity(Color)
			.ShadowOffset(FVector2D(2, 2)).Justification(ETextJustify::Center)
		];
	MessageBox->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0, 4)[M.Widget.ToSharedRef()];
	Messages.Add(M);
}

void UStronkieUI::FadeTo(float Alpha, float Seconds)
{
	FadeTarget = FMath::Clamp(Alpha, 0.f, 1.f);
	FadeSpeed = Seconds > 0.f ? 1.f / Seconds : 1000.f;
}

void UStronkieUI::Tick(float DeltaTime)
{
	Fade = FMath::FInterpConstantTo(Fade, FadeTarget, DeltaTime, FadeSpeed);
	if (Fade <= 0.f && FadeTarget <= 0.f) bLoading = false;
	for (int32 i = Messages.Num() - 1; i >= 0; --i)
	{
		Messages[i].Time -= DeltaTime;
		if (Messages[i].Time <= 0.f)
		{
			if (MessageBox.IsValid()) MessageBox->RemoveSlot(Messages[i].Widget.ToSharedRef());
			Messages.RemoveAt(i);
		}
	}
}
