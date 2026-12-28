#pragma once

#include "CoreMinimal.h"
#include "IkkiItemInstance.generated.h"

/** Ce qu'un exemplaire a en plus de son modèle : préfixe, suffixe et enchantements. Ne garde que des identifiants et des tirages, les valeurs viennent des tableaux de Data/. */
USTRUCT()
struct FIkkiItemBonuses
{
	GENERATED_BODY()

	/** Ids de Data/Affixes.csv (None = aucun). */
	UPROPERTY()
	FName Prefix;

	UPROPERTY()
	FName Suffix;

	/** Qualité du tirage, de 0 (le minimum du tableau) à 100 (le maximum). */
	UPROPERTY()
	uint8 PrefixRoll = 0;

	UPROPERTY()
	uint8 SuffixRoll = 0;

	/** La stat choisie à chaque niveau d'enchantement (Id de IkkiBonusStats) : autant d'éléments que de niveaux. */
	UPROPERTY()
	TArray<FName> Enchants;

	bool IsEmpty() const { return Prefix.IsNone() && Suffix.IsNone() && Enchants.IsEmpty(); }
};

/** Un exemplaire d'un objet : son modèle (Data/Objets/) et ses bonus à lui. Un simple Id suffit pour un objet sans bonus. */
USTRUCT()
struct FIkkiItemInstance
{
	GENERATED_BODY()

	FIkkiItemInstance() = default;
	FIkkiItemInstance(FName InId) : Id(InId) {}
	FIkkiItemInstance(FName InId, const FIkkiItemBonuses& InBonuses) : Id(InId), Bonuses(InBonuses) {}

	/** None = case vide. */
	UPROPERTY()
	FName Id;

	UPROPERTY()
	FIkkiItemBonuses Bonuses;

	bool IsNone() const { return Id.IsNone(); }
};

/** Les sauvegardes gardent les identifiants et les bonus dans deux listes : celles d'avant les bonus se relisent telles quelles. */
namespace IkkiItemInstances
{
	inline void Split(const TArray<FIkkiItemInstance>& Items, TArray<FName>& OutIds, TArray<FIkkiItemBonuses>& OutBonuses)
	{
		OutIds.Reset();
		OutBonuses.Reset();
		for (const FIkkiItemInstance& Item : Items)
		{
			OutIds.Add(Item.Id);
			OutBonuses.Add(Item.Bonuses);
		}
	}

	inline TArray<FIkkiItemInstance> Join(const TArray<FName>& Ids, const TArray<FIkkiItemBonuses>& Bonuses)
	{
		TArray<FIkkiItemInstance> Items;
		for (int32 Index = 0; Index < Ids.Num(); ++Index)
		{
			Items.Emplace(Ids[Index], Bonuses.IsValidIndex(Index) ? Bonuses[Index] : FIkkiItemBonuses());
		}
		return Items;
	}
}
