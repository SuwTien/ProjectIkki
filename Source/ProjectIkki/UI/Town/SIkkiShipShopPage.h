#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class SBox;
class SIkkiShipCompareView;
class UIkkiInventory;
class UIkkiItemCatalog;
struct FIkkiItemDefinition;
struct FIkkiTownShop;

/**
 * Boutique de vaisseaux, en grande fenêtre : à gauche un filtre par classe (les hybrides sortent pour chacune des leurs)
 * et la liste sur une colonne ; au milieu le vaisseau choisi en grand et l'achat ; à droite ses stats comparées au nôtre.
 */
class PROJECTIKKI_API SIkkiShipShopPage : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiShipShopPage) : _Shop(nullptr), _Catalog(nullptr), _Inventory(nullptr) {}
		SLATE_ARGUMENT(const FIkkiTownShop*, Shop)
		SLATE_ARGUMENT(UIkkiItemCatalog*, Catalog)
		SLATE_ARGUMENT(UIkkiInventory*, Inventory)
		SLATE_EVENT(FSimpleDelegate, OnClose)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

private:
	TSharedRef<SWidget> MakeFilters();
	/** Classes : une lettre, ou « * » pour tout montrer. */
	TSharedRef<SWidget> MakeFilterButton(const FString& Label, const FString& Classes, float Width);
	TSharedRef<SWidget> MakeShipList();
	/** Colonne du milieu : nom, image, description, exemplaires possédés, prix et bouton Acheter. */
	TSharedRef<SWidget> MakeDetail(const FIkkiItemDefinition& Ship);

	bool PassesFilter(FName ShipId) const;
	/** Change le filtre ; si le vaisseau choisi n'est plus dans la liste, prend le premier qui y est. */
	void SetFilter(FString Classes);
	void SelectShip(FName ShipId);
	void BuyShip(FName ShipId);
	const FIkkiItemDefinition* FindShip(FName ShipId) const;

	TWeakObjectPtr<UIkkiItemCatalog> Catalog;
	TWeakObjectPtr<UIkkiInventory> Inventory;
	TSharedPtr<SBox> DetailBox;
	TSharedPtr<SIkkiShipCompareView> CompareView;
	TArray<FName> ShipIds;
	FString Filter = TEXT("*");
	FName SelectedId;
	/** Résultat du dernier achat (« Pas assez de crédits »...). */
	FString LastResult;
};
