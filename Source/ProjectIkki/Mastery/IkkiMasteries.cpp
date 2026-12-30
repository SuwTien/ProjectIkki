#include "Mastery/IkkiMasteries.h"

#include "Characters/IkkiCharacterRoster.h"
#include "Engine/GameInstance.h"
#include "Mastery/IkkiMasteryCatalog.h"

void UIkkiMasteries::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Collection.InitializeDependency<UIkkiMasteryCatalog>();
	Collection.InitializeDependency<UIkkiCharacterRoster>();
	Load();
	GetGameInstance()->GetSubsystem<UIkkiCharacterRoster>()->OnCharacterChanged.AddUObject(this, &UIkkiMasteries::Load);
}

void UIkkiMasteries::Load()
{
	Saved = GetGameInstance()->GetSubsystem<UIkkiCharacterRoster>()->LoadOrCreateSave<UIkkiMasterySave>(IkkiCharacterSaves::Masteries);
	bChanged = false;
}

void UIkkiMasteries::SaveIfChanged()
{
	if (bChanged)
	{
		GetGameInstance()->GetSubsystem<UIkkiCharacterRoster>()->StoreSave(Saved, IkkiCharacterSaves::Masteries);
		bChanged = false;
	}
}

int32 UIkkiMasteries::GetLevel(FName Id) const
{
	const FIkkiMasteryProgress* Progress = Saved->Masteries.Find(Id);
	return Progress ? Progress->Level : 0;
}

float UIkkiMasteries::GetProgress(FName Id) const
{
	const float Needed = GetGameInstance()->GetSubsystem<UIkkiMasteryCatalog>()->GetXpToNext(GetLevel(Id));
	const FIkkiMasteryProgress* Progress = Saved->Masteries.Find(Id);
	return Needed > 0.f ? FMath::Clamp((Progress ? Progress->Xp : 0.f) / Needed, 0.f, 1.f) : 1.f;
}

TArray<FIkkiMasteryLevel> UIkkiMasteries::GetLevels() const
{
	TArray<FIkkiMasteryLevel> Levels;
	for (const TPair<FName, FIkkiMasteryProgress>& Mastery : Saved->Masteries)
	{
		if (Mastery.Value.Level > 0)
		{
			FIkkiMasteryLevel& Level = Levels.AddDefaulted_GetRef();
			Level.Id = Mastery.Key;
			Level.Level = Mastery.Value.Level;
		}
	}
	return Levels;
}

void UIkkiMasteries::AddXp(FName Id, float Amount)
{
	const UIkkiMasteryCatalog* Catalog = GetGameInstance()->GetSubsystem<UIkkiMasteryCatalog>();
	if (!Catalog->Find(Id) || Amount <= 0.f || GetLevel(Id) >= Catalog->GetMaxLevel())
	{
		return;
	}
	FIkkiMasteryProgress& Progress = Saved->Masteries.FindOrAdd(Id);
	const int32 OldLevel = Progress.Level;
	Progress.Xp += Amount;
	while (Progress.Level < Catalog->GetMaxLevel() && Progress.Xp >= Catalog->GetXpToNext(Progress.Level))
	{
		Progress.Xp -= Catalog->GetXpToNext(Progress.Level);
		++Progress.Level;
	}
	if (Progress.Level >= Catalog->GetMaxLevel())
	{
		Progress.Xp = 0.f;
	}
	bChanged = true;
	const int32 NewLevel = Progress.Level;
	if (NewLevel > OldLevel)
	{
		SaveIfChanged();
		OnLevelGained.Broadcast(Id, NewLevel);
	}
}

void UIkkiMasteries::AddLevels(int32 Count)
{
	const UIkkiMasteryCatalog* Catalog = GetGameInstance()->GetSubsystem<UIkkiMasteryCatalog>();
	for (const FIkkiMasteryDefinition& Mastery : Catalog->GetAll())
	{
		const int32 First = GetLevel(Mastery.Id);
		float Missing = 0.f;
		for (int32 Level = First; Level < First + Count; ++Level)
		{
			Missing += Catalog->GetXpToNext(Level);
		}
		AddXp(Mastery.Id, Missing);
	}
}
