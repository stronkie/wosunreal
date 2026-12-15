// Stronkie Soft Unreal Kit - UI widgets (Slate, made in code, so no editor assets are needed).
// SStronkieMenu: menu that works with keyboard, mouse, gamepad and joystick.
// SStronkieTable: hi-scores / medals / any list.  SStronkieNameEntry: arcade name entry.
// Created By Mark Stronks, Stronkie Soft (c) 2026
#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "Fonts/SlateFontInfo.h"

class UStronkieSubsystem;

namespace StronkieStyle
{
	STRONKIEKIT_API FSlateFontInfo Font(int32 Size, bool bBold = true);
	STRONKIEKIT_API FLinearColor Gold();
	STRONKIEKIT_API FLinearColor Cyan();
	STRONKIEKIT_API FLinearColor Panel();
}

struct FStronkieMenuItem
{
	FText Label;
	/** Optional value shown after the label ("80%", "ON"). */
	TFunction<FText()> GetValue;
	TFunction<void()> OnSelect;
	/** Optional: left / right changes the value (-1 / +1). */
	TFunction<void(int32)> OnAdjust;

	FStronkieMenuItem() {}
	FStronkieMenuItem(const FText& InLabel, TFunction<void()> InSelect) : Label(InLabel), OnSelect(MoveTemp(InSelect)) {}
};

class STRONKIEKIT_API SStronkieMenu : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SStronkieMenu) : _TitleSize(44), _ItemSize(28), _bPanel(true) {}
		SLATE_ARGUMENT(FText, Title)
		SLATE_ARGUMENT(FText, Footer)
		SLATE_ARGUMENT(TArray<FStronkieMenuItem>, Items)
		SLATE_ARGUMENT(TWeakObjectPtr<UStronkieSubsystem>, Kit)
		SLATE_ARGUMENT(TFunction<void()>, OnBack)
		SLATE_ARGUMENT(int32, TitleSize)
		SLATE_ARGUMENT(int32, ItemSize)
		SLATE_ARGUMENT(bool, bPanel)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	virtual void Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime) override;

	int32 Selected = 0;

private:
	void Activate(int32 Index);
	void Move(int32 Step);

	TArray<FStronkieMenuItem> Items;
	TWeakObjectPtr<UStronkieSubsystem> Kit;
	TFunction<void()> OnBack;
	float Age = 0.f;
};

class STRONKIEKIT_API SStronkieTable : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SStronkieTable) : _Highlight(-1) {}
		SLATE_ARGUMENT(FText, Title)
		SLATE_ARGUMENT(TArray<TArray<FString>>, Rows)
		SLATE_ARGUMENT(int32, Highlight)          // row to light up (-1 none)
		SLATE_ARGUMENT(FText, Footer)
		SLATE_ARGUMENT(TWeakObjectPtr<UStronkieSubsystem>, Kit)
		SLATE_ARGUMENT(TFunction<void()>, OnClose)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	virtual void Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime) override;
	virtual FReply OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;

private:
	void Close();
	TWeakObjectPtr<UStronkieSubsystem> Kit;
	TFunction<void()> OnClose;
	float Age = 0.f;
	bool bClosed = false;
};

class STRONKIEKIT_API SStronkieNameEntry : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SStronkieNameEntry) {}
		SLATE_ARGUMENT(FText, Title)
		SLATE_ARGUMENT(FString, StartName)
		SLATE_ARGUMENT(TWeakObjectPtr<UStronkieSubsystem>, Kit)
		SLATE_ARGUMENT(TFunction<void(const FString&)>, OnDone)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	virtual void Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime) override;

private:
	FText NameText() const;
	void Done();
	FString Name;
	int32 Cursor = 0;
	TWeakObjectPtr<UStronkieSubsystem> Kit;
	TFunction<void(const FString&)> OnDone;
	float Age = 0.f, Blink = 0.f;
	bool bDone = false;
	static constexpr int32 MaxLen = 10;
};
