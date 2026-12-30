#pragma once

#include "CoreMinimal.h"
#include "Core/IkkiNumberText.h"
#include "Data/IkkiItemDefinition.h"
#include "Inventory/IkkiItemBonusMath.h"
#include "Inventory/IkkiLoadout.h"
#include "Skills/IkkiOwnedSkillSet.h"

class UGameInstance;

/** Tout ce qu'il faut pour calculer les stats d'une pièce comme si elle était montée (IkkiStatSums, IkkiStatReals). */
struct FIkkiStatSumInput
{
	const UGameInstance& GameInstance;
	const FIkkiItemDefinition& Item;
	/** Le pilote et son avion, avec cette pièce montée. */
	FIkkiLoadout Loadout;
	FIkkiOwnedSkillSet Skills;
	/** Bonus de toutes les pièces, et ceux de cette pièce part par part. */
	FIkkiEquipmentBonuses Equipment;
	FIkkiBonusParts Own;

	bool IsWeapon() const { return Item.Type != EIkkiItemType::Ship; }
};

/** « 15 % », ou « +15 % » avec son signe. */
inline FString MakeStatSumPercent(float Value, bool bSigned)
{
	return IkkiNumberText::WithUnit(bSigned ? IkkiNumberText::MakeSigned(Value) : IkkiNumberText::Make(Value), TEXT("%"));
}
