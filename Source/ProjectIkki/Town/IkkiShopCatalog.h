#pragma once

#include "CoreMinimal.h"
#include "Data/IkkiTownShop.h"

/** Les boutiques de la ville, lues dans Data/Boutiques.csv : Place;Nom;Genre;Types;Couleur;Personnage. */
namespace IkkiShops
{
	PROJECTIKKI_API const TArray<FIkkiTownShop>& GetAll();

	/** Boutique de cet emplacement, ou nullptr. */
	PROJECTIKKI_API const FIkkiTownShop* FindAt(int32 Place);
}
