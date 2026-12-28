#pragma once

#include "CoreMinimal.h"
#include "Data/IkkiItemDefinition.h"

/** Ce qu'ouvre une boutique de la ville. */
enum class EIkkiShopKind : uint8
{
	/** Vend les objets de ses types. */
	Items,
	/** Vend les compétences de l'avion monté. */
	Skills,
	/** Coffre commun à tous les personnages. */
	Chest,
	/** Rachète les objets du sac. */
	Sell,
	Workshop,
	/** Enchante les pièces et l'avion. */
	Enchant,
	/** Fenêtre de l'avion, où l'on choisit son vaisseau. */
	Hangar,
	/** Emmène vers une map. */
	Warp,
	/** Rachète la vie, le bouclier, le Flux et les munitions de l'avion. */
	Supply
};

/** Une boutique de la ville : une ligne de Data/Boutiques.csv. */
struct FIkkiTownShop
{
	/** Emplacement (à partir de 1, voir AIkkiTown) ; 0 = au milieu de la place, sans mur ni marchand. */
	int32 Place = 0;
	FString Name;
	EIkkiShopKind Kind = EIkkiShopKind::Items;
	/** Types vendus (genre Items). */
	TArray<EIkkiItemType> ItemTypes;
	FLinearColor Color = FLinearColor::White;
	/** Ce que dit le marchand, sous le nom de la boutique (peut être vide). */
	FString Phrase;
	/** Apparence du marchand (Id de Personnages.csv). */
	FName LookId;
};
