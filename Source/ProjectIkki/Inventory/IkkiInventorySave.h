#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "Inventory/IkkiOwnedShip.h"
#include "IkkiInventorySave.generated.h"

/** Inventaire enregistré sur le PC (identifiants des objets, case par case ; vide = None). */
UCLASS()
class PROJECTIKKI_API UIkkiInventorySave : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY()
	TArray<FName> Bag;

	/** Nombre d'objets par case du sac (absent dans les anciennes sauvegardes = 1). */
	UPROPERTY()
	TArray<int32> BagCounts;

	/** Préfixes, suffixes et enchantements des objets du sac et des pièces montées (absents dans les anciennes sauvegardes = aucun). */
	UPROPERTY()
	TArray<FIkkiItemBonuses> BagBonuses;

	UPROPERTY()
	TArray<FIkkiItemBonuses> EquippedBonuses;

	/** Pièces du vaisseau piloté, et lui-même. */
	UPROPERTY()
	TArray<FName> Equipped;

	/** Vaisseaux achetés (absents des anciennes sauvegardes : ils étaient des armures du sac). */
	UPROPERTY()
	TArray<FIkkiOwnedShip> Ships;

	/** Place du vaisseau piloté dans Ships ; -1 = ancienne sauvegarde (un seul exemplaire de chaque : on le retrouve par son identifiant). */
	UPROPERTY()
	int32 CurrentShip = INDEX_NONE;

	/** Crédits ; -1 = ancienne sauvegarde sans crédits (on donne ceux de départ). */
	UPROPERTY()
	int32 Credits = -1;

	/** Ancienne classe choisie par bouton (C, B, S ou T) : lue une fois pour choisir le vaisseau. La classe vient maintenant du vaisseau. */
	UPROPERTY()
	FString AircraftClass;
};
