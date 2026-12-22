#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class UIkkiInventory;
class UIkkiItemCatalog;
class UIkkiRecipeCatalog;
struct FIkkiRecipe;

/**
 * Atelier de la ville : une ligne par recette (Data/Recettes.csv) avec ce qu'on a et ce qu'il faut,
 * et un bouton Fabriquer (IkkiCrafting). Le résultat va dans le sac.
 */
class PROJECTIKKI_API SIkkiWorkshopPage : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiWorkshopPage) {}
		SLATE_ARGUMENT(UIkkiInventory*, Inventory)
		SLATE_ARGUMENT(UIkkiItemCatalog*, Catalog)
		SLATE_ARGUMENT(UIkkiRecipeCatalog*, Recipes)
		SLATE_EVENT(FSimpleDelegate, OnClose)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

private:
	TSharedRef<SWidget> MakeRecipeRow(int32 RecipeIndex);
	const FIkkiRecipe* GetRecipe(int32 RecipeIndex) const;
	FText GetIngredientsText(int32 RecipeIndex) const;
	FText GetStatusText() const;
	void CraftRecipe(int32 RecipeIndex);

	TWeakObjectPtr<UIkkiInventory> Inventory;
	TWeakObjectPtr<UIkkiItemCatalog> Catalog;
	TWeakObjectPtr<UIkkiRecipeCatalog> Recipes;
	/** Résultat de la dernière fabrication (« Il manque des matériaux »...). */
	FString LastResult;
};
