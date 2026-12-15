// Stronkie Soft Unreal Kit - Save. See StronkieSaveGame.h
#include "Save/StronkieSaveGame.h"
#include "Core/StronkieKitSettings.h"
#include "StronkieKit.h"
#include "Kismet/GameplayStatics.h"
#include "JsonObjectConverter.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/DateTime.h"
#include "Misc/App.h"

FString UStronkieSave::SlotName() const
{
	return TEXT("StronkieSave");
}

FString UStronkieSave::JsonPath() const
{
	FString Name = FApp::GetProjectName();
	return FPaths::ProjectSavedDir() / TEXT("StronkieSave") / (Name + TEXT(".json"));
}

void UStronkieSave::SeedTable(const FString& Table)
{
	if (Data.HiScores.Contains(Table)) return;
	// a starting table, like the old arcade machines
	static const TCHAR* Names[TableSize] = { TEXT("STRONKIE"), TEXT("MARK"), TEXT("WURTEL"), TEXT("GHOST"), TEXT("ROBOT"),
		TEXT("SANTA"), TEXT("KRAMPUS"), TEXT("CAT"), TEXT("AMIGA"), TEXT("C64") };
	FStronkieScoreTable T;
	for (int32 i = 0; i < TableSize; ++i)
	{
		FStronkieScore S;
		S.Name = Names[i];
		S.Score = (TableSize - i) * 500;
		S.Date = TEXT("2026-12-15");
		T.Scores.Add(S);
	}
	Data.HiScores.Add(Table, T);
}

void UStronkieSave::Load()
{
	Data = FStronkieSaveData();
	if (UGameplayStatics::DoesSaveGameExist(SlotName(), 0))
	{
		if (UStronkieSaveGame* G = Cast<UStronkieSaveGame>(UGameplayStatics::LoadGameFromSlot(SlotName(), 0)))
		{
			Data = G->Data;
		}
	}
	Data.Game = GetDefault<UStronkieKitSettings>()->GameTitle;
	SeedTable(GetDefault<UStronkieKitSettings>()->MainScoreTable);
	UE_LOG(LogStronkie, Log, TEXT("Save loaded: %d medals, %d progress values, save file %s"), Data.Medals.Num(), Data.Progress.Num(), *JsonPath());
}

void UStronkieSave::Save()
{
	UStronkieSaveGame* G = Cast<UStronkieSaveGame>(UGameplayStatics::CreateSaveGameObject(UStronkieSaveGame::StaticClass()));
	if (!G) return;
	G->Data = Data;
	if (!UGameplayStatics::SaveGameToSlot(G, SlotName(), 0))
	{
		UE_LOG(LogStronkie, Warning, TEXT("Could not save the game"));
	}
	FString Json;
	if (FJsonObjectConverter::UStructToJsonObjectString(Data, Json))
	{
		FFileHelper::SaveStringToFile(Json, *JsonPath(), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	}
}

void UStronkieSave::ResetAll()
{
	const FStronkieOptions Keep = Data.Options;
	Data = FStronkieSaveData();
	Data.Options = Keep;
	Data.Game = GetDefault<UStronkieKitSettings>()->GameTitle;
	SeedTable(GetDefault<UStronkieKitSettings>()->MainScoreTable);
	Save();
}

bool UStronkieSave::IsHighScore(const FString& Table, int32 Score) const
{
	const FStronkieScoreTable* T = Data.HiScores.Find(Table);
	if (!T || T->Scores.Num() < TableSize) return Score > 0;
	return Score > T->Scores.Last().Score;
}

int32 UStronkieSave::SubmitScore(const FString& Table, const FString& Name, int32 Score)
{
	if (bBlockRecords)
	{
		if (OnNotify) OnNotify(TEXT("DEV MODE - SCORE NOT SAVED"));
		return 0;
	}
	SeedTable(Table);
	if (!IsHighScore(Table, Score)) return 0;
	FStronkieScoreTable& T = Data.HiScores.FindOrAdd(Table);
	FStronkieScore S;
	S.Name = Name.Left(12).ToUpper();
	S.Score = Score;
	S.Date = FDateTime::Now().ToString(TEXT("%Y-%m-%d"));
	int32 Place = T.Scores.Num();
	for (int32 i = 0; i < T.Scores.Num(); ++i)
	{
		if (Score > T.Scores[i].Score) { Place = i; break; }
	}
	T.Scores.Insert(S, Place);
	if (T.Scores.Num() > TableSize) T.Scores.SetNum(TableSize);
	Data.Options.LastName = S.Name;
	Save();
	return Place + 1;
}

TArray<FStronkieScore> UStronkieSave::GetScores(const FString& Table) const
{
	const FStronkieScoreTable* T = Data.HiScores.Find(Table);
	return T ? T->Scores : TArray<FStronkieScore>();
}

void UStronkieSave::SetProgress(const FString& Key, int32 Value, bool bSaveNow)
{
	Data.Progress.Add(Key, Value);
	if (bSaveNow) Save();
}

int32 UStronkieSave::GetProgress(const FString& Key, int32 DefaultValue) const
{
	const int32* V = Data.Progress.Find(Key);
	return V ? *V : DefaultValue;
}

bool UStronkieSave::AwardMedal(const FString& Id)
{
	if (Id.IsEmpty() || Data.Medals.Contains(Id) || bBlockRecords) return false;
	Data.Medals.Add(Id, FDateTime::Now().ToString(TEXT("%Y-%m-%d")));
	Save();
	FString Name = Id;
	for (const FStronkieMedalDef& M : GetDefault<UStronkieKitSettings>()->Medals)
		if (M.Id == Id) Name = M.Name;
	if (OnNotify) OnNotify(FString::Printf(TEXT("MEDAL: %s"), *Name.ToUpper()));
	OnMedal.Broadcast(Id);
	return true;
}

bool UStronkieSave::HasMedal(const FString& Id) const
{
	return Data.Medals.Contains(Id);
}
