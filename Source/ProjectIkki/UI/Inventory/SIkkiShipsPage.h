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

	/** Nom d'un vaisseau acheté, suivi de son numéro si on en a plusieurs exemplaires (« Chasseur n°2 »). */
	static FString MakeShipName(const UIkkiInventory& Inventory, int32 ShipIndex, const FIkkiItemDefinition& Ship);

private:
	// Un exemplaire se désigne par sa place dans UIkkiInventory::GetShips.
	void AddShipCard(int32 ShipIndex, const FIkkiItemDefinition& Ship);
	void SelectShip(int32 ShipIndex);
	/** En ville, un clic suffit pour piloter ce vaisseau. */
	void ClickShip(int32 ShipIndex);
	bool IsCurrent(int32 ShipIndex) const;
	/** Sous la description : niveau du pilote, fiche et pièces montées. */
	TSharedRef<SWidget> MakeShipDetails(int32 ShipIndex, const FIkkiItemDefinition& Ship) const;

	TWeakObjectPtr<UIkkiInventory> Inventory;
	TWeakObjectPtr<UIkkiItemCatalog> Catalog;
	TWeakObjectPtr<UIkkiProgression> Progression;
	TSharedPtr<SIkkiShopBrowser> Browser;
	int32 SelectedIndex = INDEX_NONE;
	bool bCanChange = false;
};
