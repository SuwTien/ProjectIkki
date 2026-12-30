#include "UI/Inventory/IkkiItemInfo.h"

#include "Core/IkkiLevelText.h"
#include "Core/IkkiNumberText.h"
#include "Engine/GameInstance.h"
#include "Inventory/IkkiInventory.h"
#include "Inventory/IkkiItemBonusMath.h"
#include "Inventory/IkkiItemCatalog.h"
#include "Inventory/IkkiItemEffects.h"
#include "Progression/IkkiProgressionRules.h"
#include "UI/Inventory/IkkiShipSheetInfo.h"
#include "UI/Inventory/IkkiStatSums.h"
#include "UI/Inventory/SIkkiItemSlot.h"
#include "UI/Kit/SIkkiInfoToolTip.h"

namespace
{
	/** Les effets d'une pièce ; à côté, l'écart avec les mêmes effets de la pièce montée (nullptr = pas de comparaison). */
	void AddItemEffectLines(FIkkiInfoCard& Info, const FIkkiItemDefinition& Item, const FIkkiItemDefinition* Mounted)
	{
		const TArray<FIkkiItemEffect> MountedEffects = Mounted ? IkkiItemEffects::GetEffects(*Mounted) : TArray<FIkkiItemEffect>();
		for (const FIkkiItemEffect& Effect : IkkiItemEffects::GetEffects(Item))
		{
			FIkkiInfoLine Line;
			Line.Name = Effect.Name;
			Line.Value = Effect.GetValueText();
			const FIkkiItemEffect* Other = MountedEffects.FindByPredicate([&Effect](const FIkkiItemEffect& Candidate) { return Candidate.Name == Effect.Name && Candidate.Column == Effect.Column; });
			const float Change = Other ? Effect.Value - Other->Value : 0.f;
			if (!FMath::IsNearlyZero(Change))
			{
				Line.Extra = IkkiNumberText::MakeSigned(Change);
				Line.ExtraColor = (Change > 0.f) != Effect.bLowerIsBetter ? IkkiUiStyle::Gain() : IkkiUiStyle::Loss();
			}
			if (Effect.Column.IsEmpty())
			{
				Info.Lines.Add(Line);
				continue;
			}
			// Case de tableau : à la suite de sa ligne, sous sa colonne.
			Info.TableColumns.AddUnique(Effect.Column);
			if (Info.TableRows.IsEmpty() || Info.TableRows.Last().Name != Effect.Name)
			{
				Info.TableRows.Add(FIkkiInfoRow{ Effect.Name });
			}
			Info.TableRows.Last().Cells.Add(Line);
		}
	}

	/** Chaque bonus à côté de la stat qu'il améliore, préfixe, suffixe et enchantements additionnés ; une stat que la pièce n'a pas (évasion sur un moteur) prend sa ligne. */
	void AddItemBonuses(FIkkiInfoCard& Info, const FIkkiItemDefinition& Item, const FIkkiBonusTotals& Totals, const UIkkiProgressionRules& Rules)
	{
		const TArray<FIkkiItemEffect> Effects = IkkiItemEffects::GetEffects(Item);
		for (int32 Index = 0; Index < IkkiBonusStatCount; ++Index)
		{
			const EIkkiBonusStat Stat = static_cast<EIkkiBonusStat>(Index);
			const FString Bonus = IkkiBonusStats::MakeBonusText(Stat, Totals, Rules);
			if (Bonus.IsEmpty())
			{
				continue;
			}
			const FIkkiItemEffect* Improved = IkkiItemEffects::FindImproved(Effects, Stat);
			FIkkiInfoLine* Line = Improved && Improved->Column.IsEmpty()
				? Info.Lines.FindByPredicate([Improved](const FIkkiInfoLine& Candidate) { return Candidate.Name == Improved->Name; }) : nullptr;
			if (!Line)
			{
				Line = &Info.Lines.AddDefaulted_GetRef();
				Line->Name = IkkiBonusStats::GetName(Stat, Rules);
			}
			Line->Bonus = Bonus;
		}
	}
}

FIkkiInfoCard IkkiItemInfo::Make(const FIkkiItemDefinition& Item, const UIkkiInventory* Inventory, const FIkkiItemBonuses* Bonuses)
{
	const bool bPart = Item.Type < EIkkiItemType::Material && Item.Type != EIkkiItemType::Ship;
	const FIkkiItemDefinition* Mounted = bPart && Inventory ? Inventory->GetItem({ EIkkiSlotPlace::Equipment, static_cast<int32>(Item.Type) }) : nullptr;
	const bool bFits = !bPart || !Inventory || Inventory->FitsAircraft(Item);
	const bool bCompare = Mounted && Mounted->Id != Item.Id && bFits;

	const UGameInstance* GameInstance = Inventory ? Inventory->GetGameInstance() : nullptr;
	const FString Name = Bonuses ? IkkiItemBonusMath::MakeName(GameInstance, Item, *Bonuses) : Item.Name;

	FIkkiInfoCard Info;
	Info.Key = Item.Id.ToString() + TEXT("|") + Name + TEXT("|") + (Mounted ? Mounted->Id.ToString() : FString());
	Info.Title = Item.Type == EIkkiItemType::Material ? Name : Name + TEXT(" ") + IkkiLevelText::Make(Item.Level);
	Info.IconName = Item.Icon;
	Info.IconColor = Item.Color;
	Info.IconPhotoTint = Item.Tint;
	Info.IconLetters = SIkkiItemSlot::MakeShortName(Item.Name, Item.Letters);
	Info.Description = Item.Description;
	Info.Subtitle = UIkkiItemCatalog::GetTypeName(Item.Type);

	const FIkkiBonusTotals Totals = GameInstance && Bonuses ? IkkiItemBonusMath::Sum(*GameInstance, Item, *Bonuses) : FIkkiBonusTotals();
	if (Item.Type == EIkkiItemType::Ship)
	{
		Info.Lines = IkkiShipSheetInfo::MakeLines(GameInstance, Item.Id, Totals);
	}
	else
	{
		AddItemEffectLines(Info, Item, bCompare ? Mounted : nullptr);
		if (const UIkkiProgressionRules* Rules = GameInstance ? GameInstance->GetSubsystem<UIkkiProgressionRules>() : nullptr)
		{
			AddItemBonuses(Info, Item, Totals, *Rules);
		}
	}
	if (Inventory && bFits)
	{
		IkkiStatSums::Add(Info, *Inventory, Item, Bonuses ? *Bonuses : FIkkiItemBonuses());
	}
	if (Item.Price > 0)
	{
		Info.Lines.Add({ TEXT("Prix"), FString::Printf(TEXT("%d cr\u00E9dits"), Item.Price) });
	}

	if (bPart && Info.Lines.Num() == 1 && Info.TableRows.IsEmpty())
	{
		Info.Notes.Add({ IkkiItemEffects::GetEffectText(Item) }); // « Effet à venir ».
	}
	if (bCompare)
	{
		Info.Notes.Add({ FString::Printf(TEXT("Compar\u00E9 \u00E0 : %s %s"), *Mounted->Name, *IkkiLevelText::Make(Mounted->Level)) });
	}
	if (bPart)
	{
		Info.Notes.Add({ IkkiAircraftClass::DescribeClasses(Item.AircraftClasses), bFits ? IkkiUiStyle::Text() : IkkiUiStyle::Loss() });
	}
	return Info;
}

TSharedPtr<IToolTip> IkkiItemInfo::MakeToolTip(FName ItemId, const UIkkiInventory* Inventory, const FIkkiItemBonuses& Bonuses)
{
	return SIkkiInfoToolTip::Make(FIkkiOnMakeInfo::CreateLambda([ItemId, Bonuses, WeakInventory = TWeakObjectPtr<const UIkkiInventory>(Inventory)]()
	{
		const UIkkiItemCatalog* Catalog = WeakInventory.IsValid() ? WeakInventory->GetGameInstance()->GetSubsystem<UIkkiItemCatalog>() : nullptr;
		const FIkkiItemDefinition* Item = Catalog ? Catalog->Find(ItemId) : nullptr;
		return Item ? TOptional<FIkkiInfoCard>(Make(*Item, WeakInventory.Get(), &Bonuses)) : TOptional<FIkkiInfoCard>();
	}));
}
