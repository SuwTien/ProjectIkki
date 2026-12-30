#pragma once

#include "CoreMinimal.h"
#include "Data/IkkiItemInstance.h"
#include "Progression/IkkiBonusStats.h"

class UGameInstance;
struct FIkkiItemDefinition;

/** Bonus de toutes les pièces montées. L'attaque, la précision, la cadence, l'angle et la portée d'une arme ne servent qu'à elle ; tout le reste va à l'avion. */
struct FIkkiEquipmentBonuses
{
	FIkkiBonusTotals Aircraft;
	FIkkiBonusTotals Cannon;
	FIkkiBonusTotals Missile;
};

/** Les bonus d'un exemplaire, séparés selon leur provenance. Un nom vide = pas de préfixe ou de suffixe. */
struct FIkkiBonusParts
{
	FIkkiBonusTotals Enchants;
	FIkkiBonusTotals Prefix;
	FIkkiBonusTotals Suffix;
	FString PrefixName;
	FString SuffixName;
};

/** Seul endroit qui calcule ce que valent les préfixes, suffixes et enchantements d'un exemplaire (UIkkiAffixCatalog, UIkkiEnchantRules). Tout s'additionne. */
namespace IkkiItemBonusMath
{
	PROJECTIKKI_API FIkkiBonusParts Split(const UGameInstance& GameInstance, const FIkkiItemDefinition& Item, const FIkkiItemBonuses& Bonuses);

	/** Les trois parts de Split additionnées. */
	PROJECTIKKI_API FIkkiBonusTotals Sum(const UGameInstance& GameInstance, const FIkkiItemDefinition& Item, const FIkkiItemBonuses& Bonuses);

	/** Equipped : une case par type, vaisseau compris. */
	PROJECTIKKI_API FIkkiEquipmentBonuses SumEquipment(const UGameInstance& GameInstance, const TArray<FIkkiItemInstance>& Equipped);

	/** Nom complet : « Canon standard +2 redoutable du Faucon ». */
	PROJECTIKKI_API FString MakeName(const UGameInstance* GameInstance, const FIkkiItemDefinition& Item, const FIkkiItemBonuses& Bonuses);

	/** Serveur : ne garde que ce que les tableaux permettent sur cet objet. */
	PROJECTIKKI_API FIkkiItemBonuses Validate(const UGameInstance& GameInstance, const FIkkiItemDefinition& Item, const FIkkiItemBonuses& Requested);
}
