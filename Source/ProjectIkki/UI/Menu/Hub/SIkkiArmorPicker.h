#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class SVerticalBox;
class UIkkiInventory;

/**
 * Choix de l'armure au hangar : un bouton par armure possédée, la montée en couleur pleine.
 * L'armure donne la classe de l'avion (affichée dessous). Se met à jour quand l'inventaire change.
 */
class PROJECTIKKI_API SIkkiArmorPicker : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiArmorPicker) : _Width(260.f) {}
		SLATE_ARGUMENT(UIkkiInventory*, Inventory)
		SLATE_ARGUMENT(float, Width)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	virtual ~SIkkiArmorPicker() override;

private:
	void Rebuild();
	FText GetClassText() const;

	TWeakObjectPtr<UIkkiInventory> Inventory;
	TSharedPtr<SVerticalBox> ArmorList;
	FDelegateHandle ChangedHandle;
	float Width = 260.f;
};
