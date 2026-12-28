#pragma once

#include "CoreMinimal.h"
#include "Data/IkkiItemInstance.h"
#include "Progression/IkkiBonusStats.h"

class UGameInstance;
struct FIkkiItemDefinition;

/** Une ligne de fiche : « Attaque (redoutable) », « +4 % ». */
struct FIkkiBonusLine
{
	FString Name;
	FString Value;
};

/** Bonus de toutes les pièces montées. L'attaque, la précision, la cadence, l'angle et la portée d'une arme ne servent qu'à elle ; tout le reste va à l'avion. */
struct FIkkiEquipmentBonuses
{
	FIkkiBonusTotals Aircraft;
	FIkkiBonusTotals Cannon;
	FIkkiBonusTotals Missile;
};

/** Seul endroit qui calcule et écrit ce que valent les préfixes, suffixes et enchantements d'un exemplaire (UIkkiAffixCatalog, UIkkiEnchantRules). Tout s'additionne. */
namespace IkkiItemBonusMath
{
	PROJECTIKKI_API FIkkiBonusTotals Sum(const UGameInstance& GameInstance, const FIkkiItemDefinition& Item, const FIkkiItemBonuses& Bonuses);

	/** Equipped : une case par type, vaisseau compris. */
	PROJECTIKKI_API FIkkiEquipmentBonuses SumEquipment(const UGameInstance& GameInstance, const TArray<FIkkiItemInstance>& Equipped);

	/** Nom complet : « Canon standard redoutable du Faucon +2 ». */
	PROJECTIKKI_API FString MakeName(const UGameInstance* GameInstance, const FIkkiItemDefinition& Item, const FIkkiItemBonuses& Bonuses);

	/** Préfixe, suffixe, puis une ligne par stat enchantée. */
	PROJECTIKKI_API TArray<FIkkiBonusLine> MakeLines(const UGameInstance& GameInstance, const FIkkiItemDefinition& Item, const FIkkiItemBonuses& Bonuses);

	/** Serveur : ne garde que ce que les tableaux permettent sur cet objet. */
	PROJECTIKKI_API FIkkiItemBonuses Validate(const UGameInstance& GameInstance, const FIkkiItemDefinition& Item, const FIkkiItemBonuses& Requested);
}
