#pragma once

#include "CoreMinimal.h"
#include "Data/IkkiItemDefinition.h"
#include "Data/IkkiItemInstance.h"
#include "IkkiOwnedShip.generated.h"

/** Un vaisseau acheté, avec les pièces montées dessus : chacun garde les siennes quand on en change. */
USTRUCT()
struct FIkkiOwnedShip
{
	GENERATED_BODY()

	/** Identifiant dans Data/Objets/Vaisseaux.csv. */
	UPROPERTY()
	FName Id;

	/** Identifiants montés, une case par type d'objet (celle du vaisseau contient son propre Id). */
	UPROPERTY()
	TArray<FName> Equipped;

	/** Leurs préfixes, suffixes et enchantements, dans le même ordre (absents des anciennes sauvegardes). Passer par GetPart et SetPart. */
	UPROPERTY()
	TArray<FIkkiItemBonuses> Bonuses;

	FIkkiItemInstance GetPart(int32 Type) const
	{
		return Equipped.IsValidIndex(Type) ? FIkkiItemInstance(Equipped[Type], Bonuses.IsValidIndex(Type) ? Bonuses[Type] : FIkkiItemBonuses()) : FIkkiItemInstance();
	}

	void SetPart(int32 Type, const FIkkiItemInstance& Part)
	{
		Equipped.SetNum(IkkiEquipmentSlotCount);
		Bonuses.SetNum(IkkiEquipmentSlotCount);
		Equipped[Type] = Part.Id;
		Bonuses[Type] = Part.Bonuses;
	}

	TArray<FIkkiItemInstance> GetParts() const { return IkkiItemInstances::Join(Equipped, Bonuses); }
	void SetParts(const TArray<FIkkiItemInstance>& Parts) { IkkiItemInstances::Split(Parts, Equipped, Bonuses); }
};
