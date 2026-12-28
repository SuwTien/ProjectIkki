#pragma once

#include "CoreMinimal.h"
#include "Data/IkkiItemInstance.h"

class UIkkiItemCatalog;

/**
 * Des cases d'objets avec leur nombre : le sac du personnage et le coffre commun. Les matériaux s'empilent jusqu'à MaxStack,
 * tout autre objet prend une case. N'enregistre rien : c'est le rôle de son propriétaire.
 */
struct PROJECTIKKI_API FIkkiItemBag
{
	/** Taille maximale d'une pile de matériaux. */
	static constexpr int32 MaxStack = 99;

	/** Vide toutes les cases. */
	void Init(const UIkkiItemCatalog* InCatalog, int32 Size);

	/** Contenu enregistré ; les objets retirés des listes disparaissent. Un nombre absent compte 1. */
	void Load(const TArray<FIkkiItemInstance>& SavedItems, const TArray<int32>& SavedCounts);

	const TArray<FIkkiItemInstance>& GetItems() const { return Items; }
	const TArray<int32>& GetCounts() const { return Counts; }

	bool IsValidIndex(int32 Index) const { return Items.IsValidIndex(Index); }

	/** Objet de cette case (None = vide). */
	FName GetId(int32 Index) const { return Items.IsValidIndex(Index) ? Items[Index].Id : FName(); }

	/** L'exemplaire de cette case, avec ses bonus. */
	FIkkiItemInstance GetInstance(int32 Index) const { return Items.IsValidIndex(Index) ? Items[Index] : FIkkiItemInstance(); }

	/** Nombre d'objets de cette case (0 = vide). */
	int32 GetCount(int32 Index) const;

	/** Remplace le contenu d'une case ; sans objet ou à 0, elle se vide. */
	void Set(int32 Index, const FIkkiItemInstance& Item, int32 Count);

	/** Vrai pour un matériau. */
	bool IsStackable(FName ItemId) const;

	/** Première case vide, ou INDEX_NONE. */
	int32 FindEmpty() const { return Items.IndexOfByPredicate([](const FIkkiItemInstance& Item) { return Item.IsNone(); }); }

	/** Nombre total de cet objet. */
	int32 CountOf(FName ItemId) const;

	/** Vrai si Quantity exemplaires de cet objet peuvent entrer. */
	bool HasRoomFor(FName ItemId, int32 Quantity) const;

	/** Range des objets : complète les piles, puis prend des cases libres. Renvoie ce qui n'a pas pu entrer. */
	int32 Add(const FIkkiItemInstance& Item, int32 Quantity);

	/** Retire des objets (rien, et faux, si on n'en a pas assez). */
	bool Remove(FName ItemId, int32 Quantity);

private:
	TWeakObjectPtr<const UIkkiItemCatalog> Catalog;
	TArray<FIkkiItemInstance> Items;
	TArray<int32> Counts;
};
