#pragma once

#include "CoreMinimal.h"
#include "Data/IkkiItemDefinition.h"
#include "Inventory/IkkiInventory.h"
#include "Widgets/SCompoundWidget.h"

/** Un emplacement de l'avion : la case de la pièce (on y dépose un objet), son type, son nom et ce qu'elle apporte. */
class PROJECTIKKI_API SIkkiPartCard : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiPartCard) : _Inventory(nullptr), _Type(EIkkiItemType::Cannon), _CanEquip(true), _IsHighlighted(false) {}
		SLATE_ARGUMENT(UIkkiInventory*, Inventory)
		SLATE_ARGUMENT(EIkkiItemType, Type)
		/** Faux en vol (voir SIkkiItemSlot). */
		SLATE_ARGUMENT(bool, CanEquip)
		/** Allumée : la pièce du sac sous la souris irait ici. */
		SLATE_ATTRIBUTE(bool, IsHighlighted)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	static constexpr float Width = 270.f;
	static constexpr float Height = 192.f;

private:
	FIkkiSlotRef GetSlotRef() const { return { EIkkiSlotPlace::Equipment, static_cast<int32>(Type) }; }
	const FIkkiItemDefinition* GetPart() const;
	/** Nom complet, préfixe, suffixe et niveau d'enchantement compris. */
	FText GetPartName() const;

	TWeakObjectPtr<UIkkiInventory> Inventory;
	EIkkiItemType Type = EIkkiItemType::Cannon;
	TAttribute<bool> IsHighlighted;
};
