#include "Skills/IkkiSkillOwnership.h"

#include "Characters/IkkiCharacterRoster.h"
#include "Engine/GameInstance.h"
#include "Inventory/IkkiInventory.h"
#include "Progression/IkkiProgression.h"
#include "Skills/IkkiSkillCatalog.h"

void UIkkiSkillOwnership::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Collection.InitializeDependency<UIkkiSkillCatalog>();
	Collection.InitializeDependency<UIkkiInventory>();
	Collection.InitializeDependency<UIkkiProgression>();
	Collection.InitializeDependency<UIkkiCharacterRoster>();
	Load();
	GetGameInstance()->GetSubsystem<UIkkiCharacterRoster>()->OnCharacterChanged.AddUObject(this, &UIkkiSkillOwnership::Reload);
}

void UIkkiSkillOwnership::Load()
{
	Saved = GetGameInstance()->GetSubsystem<UIkkiCharacterRoster>()->LoadOrCreateSave<UIkkiSkillOwnershipSave>(IkkiCharacterSaves::Skills);
}

void UIkkiSkillOwnership::Reload()
{
	Load();
	OnChanged.Broadcast();
}

int32 UIkkiSkillOwnership::GetBoughtRank(TCHAR Class, FName SkillId) const
{
	const FIkkiOwnedSkills* Owned = Saved->Classes.Find(FString::Chr(Class));
	const int32* Bought = Owned ? Owned->Ranks.Find(SkillId) : nullptr;
	return Bought ? *Bought : 0;
}

TCHAR UIkkiSkillOwnership::FindBuyingClass(const FString& Classes, const FIkkiSkillDefinition& Skill) const
{
	TCHAR Best = 0;
	int32 BestRank = -1;
	for (const TCHAR Class : Classes)
	{
		const int32 Rank = GetBoughtRank(Class, Skill.Id);
		if (Skill.FitsClass(FString::Chr(Class)) && Rank > BestRank)
		{
			Best = Class;
			BestRank = Rank;
		}
	}
	return Best;
}

int32 UIkkiSkillOwnership::GetOwnedRank(const FString& Classes, FName SkillId) const
{
	const UIkkiSkillCatalog* Catalog = GetGameInstance()->GetSubsystem<UIkkiSkillCatalog>();
	int32 Rank = 0;
	for (const TCHAR Class : Classes)
	{
		Rank = FMath::Max(Rank, GetBoughtRank(Class, SkillId));
	}
	// Les rangs offerts comptent même sans achat.
	TArray<const FIkkiSkillDefinition*> Ranks;
	if (Catalog)
	{
		Catalog->GetRanks(SkillId, Ranks);
	}
	for (const FIkkiSkillDefinition* Skill : Ranks)
	{
		if (Skill->bFree && Skill->FitsClass(Classes))
		{
			Rank = FMath::Max(Rank, Skill->Rank);
		}
	}
	// Rang retiré du tableau depuis l'achat : le plus haut qui reste.
	return FMath::Min(Rank, Ranks.Num());
}

void UIkkiSkillOwnership::GetOwned(const FString& Classes, TArray<FName>& OutIds, TArray<int32>& OutRanks) const
{
	const UIkkiSkillCatalog* Catalog = GetGameInstance()->GetSubsystem<UIkkiSkillCatalog>();
	TArray<const FIkkiSkillDefinition*> Skills;
	if (Catalog)
	{
		Catalog->GetForClass(Classes, Skills);
	}
	for (const FIkkiSkillDefinition* Skill : Skills)
	{
		const int32 Rank = GetOwnedRank(Classes, Skill->Id);
		if (Rank > 0)
		{
			OutIds.Add(Skill->Id);
			OutRanks.Add(Rank);
		}
	}
}

UIkkiSkillOwnership::EBuyResult UIkkiSkillOwnership::CanBuyNext(const FString& Classes, FName SkillId) const
{
	const UIkkiSkillCatalog* Catalog = GetGameInstance()->GetSubsystem<UIkkiSkillCatalog>();
	const FIkkiSkillDefinition* Next = Catalog ? Catalog->FindNextRank(SkillId, GetOwnedRank(Classes, SkillId)) : nullptr;
	if (!Next)
	{
		return EBuyResult::MaxRank;
	}
	if (!Next->FitsClass(Classes))
	{
		return EBuyResult::WrongClass;
	}
	const UIkkiProgression* Progression = GetGameInstance()->GetSubsystem<UIkkiProgression>();
	if (!Progression || Progression->GetLevel() < Next->Level)
	{
		return EBuyResult::LevelTooLow;
	}
	const UIkkiInventory* Inventory = GetGameInstance()->GetSubsystem<UIkkiInventory>();
	if (!Inventory || Inventory->GetCredits() < Next->Price)
	{
		return EBuyResult::NotEnoughCredits;
	}
	return EBuyResult::Bought;
}

UIkkiSkillOwnership::EBuyResult UIkkiSkillOwnership::BuyNext(const FString& Classes, FName SkillId)
{
	const EBuyResult Result = CanBuyNext(Classes, SkillId);
	if (Result != EBuyResult::Bought)
	{
		return Result;
	}
	const FIkkiSkillDefinition* Next = GetGameInstance()->GetSubsystem<UIkkiSkillCatalog>()->FindNextRank(SkillId, GetOwnedRank(Classes, SkillId));
	GetGameInstance()->GetSubsystem<UIkkiInventory>()->AddCredits(-Next->Price);
	Saved->Classes.FindOrAdd(FString::Chr(FindBuyingClass(Classes, *Next))).Ranks.Add(SkillId, Next->Rank);
	Save();
	OnChanged.Broadcast();
	return Result;
}

void UIkkiSkillOwnership::Save() const
{
	GetGameInstance()->GetSubsystem<UIkkiCharacterRoster>()->StoreSave(Saved, IkkiCharacterSaves::Skills);
}
