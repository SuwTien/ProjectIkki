#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class SIkkiShopBrowser;
class UGameInstance;
class UIkkiInventory;
class UIkkiItemCatalog;
class UIkkiProgression;
struct FIkkiItemDefinition;

/** Onglet Vaisseaux : les vaisseaux achetés en cartes, le détail du choisi (niveau, pièces montées) et le bouton pour le piloter. */
class PROJECTIKKI_API SIkkiShipsPage : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiShipsPage) : _GameInstance(nullptr), _CanChange(false) {}
		SLATE_ARGUMENT(UGameInstance*, GameInstance)
		/** Vrai en ville (à pied ou au hangar) ; jamais en vol. */
		SLATE_ARGUMENT(bool, CanChange)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

private:
	void AddShipCard(const FIkkiItemDefinition& Ship);
	void SelectShip(FName ShipId);
	void PilotShip(FName ShipId);
	bool IsCurrent(FName ShipId) const;
	/** Sous la description : effet, niveau de sa classe et pièces montées. */
	TSharedRef<SWidget> MakeShipDetails(const FIkkiItemDefinition& Ship) const;

	TWeakObjectPtr<UIkkiInventory> Inventory;
	TWeakObjectPtr<UIkkiItemCatalog> Catalog;
	TWeakObjectPtr<UIkkiProgression> Progression;
	TSharedPtr<SIkkiShopBrowser> Browser;
	FName SelectedId;
	bool bCanChange = false;
};
