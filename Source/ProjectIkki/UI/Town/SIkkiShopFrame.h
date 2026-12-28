#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class UIkkiInventory;
struct FIkkiTownShop;

/**
 * Cadre commun de toutes les boutiques de la ville, à droite de l'écran pour laisser voir le marchand : nom et phrase
 * de la boutique (Data/Boutiques.csv), crédits, contenu propre à chaque genre, message du bas et bouton Fermer.
 */
class PROJECTIKKI_API SIkkiShopFrame : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiShopFrame) : _Shop(nullptr), _Inventory(nullptr), _Centered(false) {}
		SLATE_ARGUMENT(const FIkkiTownShop*, Shop)
		SLATE_ARGUMENT(UIkkiInventory*, Inventory)
		/** Résultat de la dernière action (« Pas assez de crédits »...). */
		SLATE_ATTRIBUTE(FText, Status)
		/** Au milieu de l'écran : fenêtre trop large pour laisser voir le marchand. */
		SLATE_ARGUMENT(bool, Centered)
		SLATE_EVENT(FSimpleDelegate, OnClose)
		SLATE_DEFAULT_SLOT(FArguments, Content)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

private:
	FText GetCreditsText() const;

	TWeakObjectPtr<UIkkiInventory> Inventory;
};
