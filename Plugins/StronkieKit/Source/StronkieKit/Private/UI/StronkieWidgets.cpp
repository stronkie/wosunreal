// Stronkie Soft Unreal Kit - UI widgets. See StronkieWidgets.h
#include "UI/StronkieWidgets.h"
#include "Core/StronkieSubsystem.h"
#include "Input/StronkieInput.h"
#include "Audio/StronkieAudio.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SGridPanel.h"
#include "Styling/CoreStyle.h"

#define LOCTEXT_NAMESPACE "StronkieKit"

namespace StronkieStyle
{
	FSlateFontInfo Font(int32 Size, bool bBold)
	{
		return FCoreStyle::GetDefaultFontStyle(bBold ? "Bold" : "Regular", Size);
	}
	FLinearColor Gold() { return FLinearColor(1.f, 0.78f, 0.1f); }
	FLinearColor Cyan() { return FLinearColor(0.35f, 0.9f, 1.f); }
	FLinearColor Panel() { return FLinearColor(0.02f, 0.03f, 0.09f, 0.82f); }
}

namespace
{
	TSharedRef<SWidget> Title(const FText& Text, int32 Size)
	{
		return SNew(STextBlock).Text(Text).Font(StronkieStyle::Font(Size)).ColorAndOpacity(StronkieStyle::Gold())
			.ShadowOffset(FVector2D(3, 3)).ShadowColorAndOpacity(FLinearColor(0, 0, 0, 0.85f)).Justification(ETextJustify::Center);
	}

	TSharedRef<SWidget> Small(const FText& Text)
	{
		return SNew(STextBlock).Text(Text).Font(StronkieStyle::Font(15, false)).ColorAndOpacity(FLinearColor(0.75f, 0.8f, 0.9f))
			.ShadowOffset(FVector2D(1, 1)).Justification(ETextJustify::Center).AutoWrapText(true);
	}

	void Sfx(const TWeakObjectPtr<UStronkieSubsystem>& Kit, const TCHAR* Name)
	{
		if (Kit.IsValid() && Kit->GetAudio()) Kit->GetAudio()->PlaySfx(Name, 0.7f);
	}

	TSharedRef<SWidget> PanelAround(TSharedRef<SWidget> Content, bool bPanel)
	{
		return SNew(SBorder)
			.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
			.BorderBackgroundColor(bPanel ? StronkieStyle::Panel() : FLinearColor::Transparent)
			.Padding(FMargin(48, 28))
			[Content];
	}
}

// ======================================================================= menu

void SStronkieMenu::Construct(const FArguments& InArgs)
{
	Items = InArgs._Items;
	Kit = InArgs._Kit;
	OnBack = InArgs._OnBack;

	TSharedRef<SVerticalBox> Box = SNew(SVerticalBox);
	if (!InArgs._Title.IsEmpty())
	{
		Box->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0, 0, 0, 22)[Title(InArgs._Title, InArgs._TitleSize)];
	}
	const int32 ItemSize = InArgs._ItemSize;
	for (int32 i = 0; i < Items.Num(); ++i)
	{
		Box->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0, 3)
		[
			SNew(SButton)
			.ButtonStyle(&FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder"))
			.IsFocusable(false)
			.OnHovered_Lambda([this, i]() { if (Selected != i) { Selected = i; Sfx(Kit, TEXT("menu_move")); } })
			.OnClicked_Lambda([this, i]() { Activate(i); return FReply::Handled(); })
			[
				SNew(STextBlock)
				.Font(StronkieStyle::Font(ItemSize))
				.ShadowOffset(FVector2D(2, 2))
				.ShadowColorAndOpacity(FLinearColor(0, 0, 0, 0.8f))
				.Text_Lambda([this, i]()
				{
					if (!Items.IsValidIndex(i)) return FText::GetEmpty();
					const FStronkieMenuItem& It = Items[i];
					FText T = It.GetValue ? FText::Format(LOCTEXT("MenuVal", "{0}:  {1}"), It.Label, It.GetValue()) : It.Label;
					if (Selected == i) return It.OnAdjust ? FText::Format(LOCTEXT("SelAdj", "<  {0}  >"), T) : FText::Format(LOCTEXT("Sel", ">  {0}  <"), T);
					return T;
				})
				.ColorAndOpacity_Lambda([this, i]()
				{
					if (Selected != i) return FSlateColor(FLinearColor(0.85f, 0.88f, 0.95f));
					const float Pulse = 0.8f + 0.2f * FMath::Sin(Age * 8.f);
					return FSlateColor(StronkieStyle::Gold() * Pulse);
				})
			]
		];
	}
	if (!InArgs._Footer.IsEmpty())
	{
		Box->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0, 22, 0, 0)[Small(InArgs._Footer)];
	}
	ChildSlot.HAlign(HAlign_Center).VAlign(VAlign_Center)[PanelAround(Box, InArgs._bPanel)];
}

void SStronkieMenu::Move(int32 Step)
{
	if (Items.Num() == 0) return;
	Selected = (Selected + Step + Items.Num()) % Items.Num();
	Sfx(Kit, TEXT("menu_move"));
}

void SStronkieMenu::Activate(int32 Index)
{
	if (!Items.IsValidIndex(Index) || Age < 0.15f) return;
	Selected = Index;
	if (Kit.IsValid() && Kit->GetInput()) Kit->GetInput()->Consume();
	const FStronkieMenuItem It = Items[Index]; // copy: OnSelect may close this menu
	if (It.OnSelect) { Sfx(Kit, TEXT("menu_select")); It.OnSelect(); }
	else if (It.OnAdjust) { It.OnAdjust(1); Sfx(Kit, TEXT("menu_move")); }
}

void SStronkieMenu::Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime)
{
	SCompoundWidget::Tick(AllottedGeometry, InCurrentTime, InDeltaTime);
	Age += InDeltaTime;
	if (Age < 0.15f || !Kit.IsValid() || !Kit->GetInput() || !Kit->IsTopWidget(SharedThis(this))) return;
	UStronkieInput* In = Kit->GetInput();
	const FStronkieInputState& S = In->State;
	if (S.bMenuUp) Move(-1);
	else if (S.bMenuDown) Move(1);
	else if ((S.bMenuLeft || S.bMenuRight) && Items.IsValidIndex(Selected) && Items[Selected].OnAdjust)
	{
		Items[Selected].OnAdjust(S.bMenuLeft ? -1 : 1);
		Sfx(Kit, TEXT("menu_move"));
	}
	else if (S.bConfirm) Activate(Selected);
	else if (S.bBack && OnBack)
	{
		In->Consume();
		Sfx(Kit, TEXT("menu_back"));
		TFunction<void()> Back = OnBack;
		Back();
	}
}

// ======================================================================= table

void SStronkieTable::Construct(const FArguments& InArgs)
{
	Kit = InArgs._Kit;
	OnClose = InArgs._OnClose;

	TSharedRef<SGridPanel> Grid = SNew(SGridPanel);
	for (int32 r = 0; r < InArgs._Rows.Num(); ++r)
	{
		const TArray<FString>& Row = InArgs._Rows[r];
		const bool bHi = r == InArgs._Highlight;
		for (int32 c = 0; c < Row.Num(); ++c)
		{
			const bool bNumber = c == Row.Num() - 1 && Row.Num() > 2;
			Grid->AddSlot(c, r).Padding(14, 4).HAlign(bNumber ? HAlign_Right : HAlign_Left)
			[
				SNew(STextBlock).Text(FText::FromString(Row[c])).Font(StronkieStyle::Font(22, c == 1))
				.ShadowOffset(FVector2D(2, 2))
				.ColorAndOpacity(bHi ? StronkieStyle::Gold() : (c == 0 ? StronkieStyle::Cyan() : FLinearColor(0.92f, 0.94f, 1.f)))
			];
		}
	}
	TSharedRef<SVerticalBox> Box = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 0, 0, 20)[Title(InArgs._Title, 40)]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[Grid]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 22, 0, 0)
		[Small(InArgs._Footer.IsEmpty() ? LOCTEXT("TableBack", "Press FIRE / ENTER / click to go back") : InArgs._Footer)];
	ChildSlot.HAlign(HAlign_Center).VAlign(VAlign_Center)[PanelAround(Box, true)];
}

void SStronkieTable::Close()
{
	if (bClosed || Age < 0.25f) return;
	bClosed = true;
	if (Kit.IsValid() && Kit->GetInput()) Kit->GetInput()->Consume();
	Sfx(Kit, TEXT("menu_back"));
	if (OnClose) { TFunction<void()> F = OnClose; F(); }
}

void SStronkieTable::Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime)
{
	SCompoundWidget::Tick(AllottedGeometry, InCurrentTime, InDeltaTime);
	Age += InDeltaTime;
	if (!Kit.IsValid() || !Kit->GetInput() || !Kit->IsTopWidget(SharedThis(this))) return;
	const FStronkieInputState& S = Kit->GetInput()->State;
	if (S.bConfirm || S.bBack || S.bJump) Close();
}

FReply SStronkieTable::OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	Close();
	return FReply::Handled();
}

// ======================================================================= name entry

void SStronkieNameEntry::Construct(const FArguments& InArgs)
{
	Kit = InArgs._Kit;
	OnDone = InArgs._OnDone;
	Name = InArgs._StartName.Left(MaxLen).ToUpper();
	if (Name.IsEmpty()) Name = TEXT("A");
	Cursor = FMath::Max(0, Name.Len() - 1);

	TSharedRef<SVerticalBox> Box = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 0, 0, 18)[Title(InArgs._Title, 40)]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
		[
			SNew(STextBlock).Font(StronkieStyle::Font(46)).ColorAndOpacity(FLinearColor::White).ShadowOffset(FVector2D(3, 3))
			.Text_Lambda([this]() { return NameText(); })
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 22, 0, 0)
		[Small(LOCTEXT("NameHelp", "Type your name, or UP / DOWN to change a letter, LEFT / RIGHT to move.\nENTER / FIRE / pad A when done."))];
	ChildSlot.HAlign(HAlign_Center).VAlign(VAlign_Center)[PanelAround(Box, true)];
}

FText SStronkieNameEntry::NameText() const
{
	FString Shown;
	for (int32 i = 0; i < FMath::Max(Name.Len(), Cursor + 1); ++i)
	{
		const TCHAR Ch = i < Name.Len() ? Name[i] : TEXT(' ');
		if (i == Cursor && FMath::Fmod(Blink, 0.6f) < 0.3f) Shown += TEXT("_");
		else Shown.AppendChar(Ch == TEXT(' ') ? TEXT('.') : Ch);
		Shown += TEXT(" ");
	}
	return FText::FromString(Shown);
}

void SStronkieNameEntry::Done()
{
	if (bDone) return;
	bDone = true;
	if (Kit.IsValid() && Kit->GetInput()) Kit->GetInput()->Consume();
	Sfx(Kit, TEXT("menu_select"));
	FString Final = Name.TrimStartAndEnd();
	if (Final.IsEmpty()) Final = TEXT("STRONKIE");
	if (OnDone) { TFunction<void(const FString&)> F = OnDone; F(Final); }
}

void SStronkieNameEntry::Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime)
{
	SCompoundWidget::Tick(AllottedGeometry, InCurrentTime, InDeltaTime);
	Age += InDeltaTime; Blink += InDeltaTime;
	if (Age < 0.3f || bDone || !Kit.IsValid() || !Kit->GetInput() || !Kit->IsTopWidget(SharedThis(this))) return;
	UStronkieInput* In = Kit->GetInput();
	const FStronkieInputState& S = In->State;
	static const FString Abc = TEXT("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 ");

	const FString Typed = In->TypedChar();
	if (!Typed.IsEmpty())
	{
		while (Name.Len() <= Cursor) Name.AppendChar(TEXT(' '));
		Name[Cursor] = Typed[0];
		Cursor = FMath::Min(Cursor + 1, MaxLen - 1);
		Blink = 0.f;
		return;
	}
	if (In->WasPressed(EKeys::BackSpace))
	{
		if (Cursor < Name.Len() && Name[Cursor] != TEXT(' ')) Name[Cursor] = TEXT(' ');
		else if (Cursor > 0) { --Cursor; if (Cursor < Name.Len()) Name[Cursor] = TEXT(' '); }
		Name.TrimEndInline();
		return;
	}
	if (In->WasPressed(EKeys::Enter) || In->WasPressed(EKeys::Gamepad_FaceButton_Bottom) || In->WasPressed(EKeys::LeftMouseButton)
		|| (S.bConfirm && !In->WasPressed(EKeys::SpaceBar)))
	{
		Done();
		return;
	}
	if (S.bMenuUp || S.bMenuDown)
	{
		while (Name.Len() <= Cursor) Name.AppendChar(TEXT(' '));
		int32 Idx = 0;
		Abc.FindChar(Name[Cursor], Idx);
		Idx = (Idx + (S.bMenuUp ? 1 : -1) + Abc.Len()) % Abc.Len();
		Name[Cursor] = Abc[Idx];
		Sfx(Kit, TEXT("menu_move"));
	}
	else if (S.bMenuRight) { Cursor = FMath::Min(Cursor + 1, MaxLen - 1); Sfx(Kit, TEXT("menu_move")); }
	else if (S.bMenuLeft) { Cursor = FMath::Max(Cursor - 1, 0); Sfx(Kit, TEXT("menu_move")); }
}

#undef LOCTEXT_NAMESPACE
