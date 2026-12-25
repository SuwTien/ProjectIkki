#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class SIkkiShopBrowser;
class UIkkiInventory;
class UIkkiItemCatalog;
class UIkkiRecipeCatalog;
struct FIkkiItemDefinition;
struct FIkkiRecipe;
struct FIkkiTownShop;

/**
 * Atelier de la ville : une carte par recette (Data/Recettes.csv) ; le détail montre ce qu'on a et ce qu'il faut,
 * avec un bouton Fabriquer (IkkiCrafting). Le résultat va dans le sac.
 */
class PROJECTIKKI_API SIkkiWorkshopPage : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiWorkshopPage) : _Shop(nullptr), _Inventory(nullptr), _Catalog(nullptr), _Recipes(nullptr) {}
		SLATE_ARGUMENT(const FIkkiTownShop*, Shop)
		SLATE_ARGUMENT(UIkkiInventory*, Inventory)
		SLATE_ARGUMENT(UIkkiItemCatalog*, Catalog)
		SLATE_ARGUMENT(UIkkiRecipeCatalog*, Recipes)
		SLATE_EVENT(FSimpleDelegate, OnClose)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

private:
	const FIkkiRecipe* GetRecipe(int32 RecipeIndex) const;
	/** L'objet fabriqué, ou nullptr si la recette ou l'objet n'existe pas. */
	const FIkkiItemDefinition* GetResult(int32 RecipeIndex) const;
	void AddRecipeCard(int32 RecipeIndex);
	TSharedRef<SWidget> MakeIngredients(const FIkkiRecipe& Recipe) const;
	/** Ce qui empêche de fabriquer, ou nullptr si tout est là. */
	const TCHAR* GetProblem(int32 RecipeIndex) const;
	void SelectRecipe(int32 RecipeIndex);
	void CraftRecipe(int32 RecipeIndex);

	TWeakObjectPtr<UIkkiInventory> Inventory;
	TWeakObjectPtr<UIkkiItemCatalog> Catalog;
	TWeakObjectPtr<UIkkiRecipeCatalog> Recipes;
	TSharedPtr<SIkkiShopBrowser> Browser;
	int32 SelectedIndex = INDEX_NONE;
	/** Résultat de la dernière fabrication (« Il manque des matériaux »...). */
	FString LastResult;
};
