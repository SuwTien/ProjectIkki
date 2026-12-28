#include "Skills/IkkiSkillOwnership.h"

#include "Characters/IkkiCharacterRoster.h"
#include "Engine/GameInstance.h"
#include "Inventory/IkkiInventory.h"
#include "Progression/IkkiProgression.h"
#include "Skills/IkkiSkillCatalog.h"

namespace
{
	/** Sous cette clé, un achat vaut pour tous les avions. */
	const TCHAR* const SkillOwnedByPilot = TEXT("*");
}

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

int32 UIkkiSkillOwnership::GetOwnedRank(FName SkillId) const
{
	int32 Rank = 0;
	// Le meilleur rang, qu'il ait été acheté pour tous les avions ou, autrefois, pour une seule classe.
	for (const TPair<FString, FIkkiOwnedSkills>& Owned : Saved->Classes)
	{
		if (const int32* Bought = Owned.Value.Ranks.Find(SkillId))
		{
			Rank = FMath::Max(Rank, *Bought);
		}
	}
	// Les rangs offerts comptent même sans achat.
	const UIkkiSkillCatalog* Catalog = GetGameInstance()->GetSubsystem<UIkkiSkillCatalog>();
	TArray<const FIkkiSkillDefinition*> Ranks;
	if (Catalog)
	{
		Catalog->GetRanks(SkillId, Ranks);
	}
	for (const FIkkiSkillDefinition* Skill : Ranks)
	{
		if (Skill->bFree)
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
		const int32 Rank = GetOwnedRank(Skill->Id);
		if (Rank > 0)
		{
			OutIds.Add(Skill->Id);
			OutRanks.Add(Rank);
		}
	}
}

UIkkiSkillOwnership::EBuyResult UIkkiSkillOwnership::CanBuyNext(FName SkillId) const
{
	const UIkkiSkillCatalog* Catalog = GetGameInstance()->GetSubsystem<UIkkiSkillCatalog>();
	const FIkkiSkillDefinition* Next = Catalog ? Catalog->FindNextRank(SkillId, GetOwnedRank(SkillId)) : nullptr;
	if (!Next)
	{
		return EBuyResult::MaxRank;
	}
	if (Next->bSoon)
	{
		return EBuyResult::NotReleased;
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

UIkkiSkillOwnership::EBuyResult UIkkiSkillOwnership::BuyNext(FName SkillId)
{
	const EBuyResult Result = CanBuyNext(SkillId);
	if (Result != EBuyResult::Bought)
	{
		return Result;
	}
	const FIkkiSkillDefinition* Next = GetGameInstance()->GetSubsystem<UIkkiSkillCatalog>()->FindNextRank(SkillId, GetOwnedRank(SkillId));
	GetGameInstance()->GetSubsystem<UIkkiInventory>()->AddCredits(-Next->Price);
	Saved->Classes.FindOrAdd(SkillOwnedByPilot).Ranks.Add(SkillId, Next->Rank);
	Save();
	OnChanged.Broadcast();
	return Result;
}

void UIkkiSkillOwnership::Save() const
{
	GetGameInstance()->GetSubsystem<UIkkiCharacterRoster>()->StoreSave(Saved, IkkiCharacterSaves::Skills);
}
