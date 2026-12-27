#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class SIkkiShopBrowser;
class UGameInstance;
class UIkkiInventory;
class UIkkiItemCatalog;
class UIkkiProgression;
struct FIkkiItemDefinition;

/** Onglet Vaisseaux : les vaisseaux achetés en cartes, la fiche du choisi et ses pièces. En ville, cliquer sur un vaisseau le pilote. */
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
	/** En ville, un clic suffit pour piloter ce vaisseau. */
	void ClickShip(FName ShipId);
	bool IsCurrent(FName ShipId) const;
	/** Sous la description : niveau du pilote, fiche et pièces montées. */
	TSharedRef<SWidget> MakeShipDetails(const FIkkiItemDefinition& Ship) const;

	TWeakObjectPtr<UIkkiInventory> Inventory;
	TWeakObjectPtr<UIkkiItemCatalog> Catalog;
	TWeakObjectPtr<UIkkiProgression> Progression;
	TSharedPtr<SIkkiShopBrowser> Browser;
	FName SelectedId;
	bool bCanChange = false;
};
