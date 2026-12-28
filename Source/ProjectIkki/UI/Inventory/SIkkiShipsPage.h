#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class UGameInstance;
class UIkkiInventory;
class UIkkiItemCatalog;
class UIkkiProgression;
struct FIkkiItemDefinition;

/** Onglet Vaisseaux : les vaisseaux achetés, présentés comme à la boutique (SIkkiShipBrowser), avec leurs pièces. En ville, cliquer sur un vaisseau le pilote ; passer la souris dessus le compare. */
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
	/** En ville, un clic suffit pour piloter ce vaisseau. */
	void PilotShip(int32 ShipIndex);
	bool IsCurrent(int32 ShipIndex) const;
	/** Sous l'image : pièces montées, niveau du pilote, et si on le pilote. */
	TSharedRef<SWidget> MakeFooter(int32 ShipIndex) const;

	TWeakObjectPtr<UIkkiInventory> Inventory;
	TWeakObjectPtr<UIkkiItemCatalog> Catalog;
	TWeakObjectPtr<UIkkiProgression> Progression;
	bool bCanChange = false;
};
