#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class UIkkiInventory;

/** Fenêtre d'inventaire : pièces du vaisseau piloté à gauche (une case par type), sac à cases à droite. */
class PROJECTIKKI_API SIkkiInventoryWindow : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiInventoryWindow) : _AllowSell(false), _Framed(true) {}
		SLATE_ARGUMENT(UIkkiInventory*, Inventory)
		/** Vrai dans la boutique Vendre : clic droit sur le sac vend. */
		SLATE_ARGUMENT(bool, AllowSell)
		/** Dans son propre panneau (boutique Vendre) ; sinon nue, comme onglet de la fenêtre de l'avion. */
		SLATE_ARGUMENT(bool, Framed)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

private:
	TSharedRef<SWidget> MakeEquipment(UIkkiInventory* Inventory) const;

	bool bAllowSell = false;
};
