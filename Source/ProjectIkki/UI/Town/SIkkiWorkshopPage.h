#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class UIkkiInventory;
class UIkkiItemCatalog;
class UIkkiRecipeCatalog;
struct FIkkiItemDefinition;
struct FIkkiRecipe;
struct FIkkiTownShop;

/**
 * Atelier de la ville : une ligne par recette (Data/Recettes.csv) dans un SIkkiItemBrowser ; sous l'objet, ce qu'on a et ce qu'il faut,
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
	/** Sous l'image : ce qu'il faut, le prix et le bouton Fabriquer. */
	TSharedRef<SWidget> MakeFooter(int32 RecipeIndex);
	/** Ce qui empêche de fabriquer, ou nullptr si tout est là. */
	const TCHAR* GetProblem(int32 RecipeIndex) const;
	void CraftRecipe(int32 RecipeIndex);

	TWeakObjectPtr<UIkkiInventory> Inventory;
	TWeakObjectPtr<UIkkiItemCatalog> Catalog;
	TWeakObjectPtr<UIkkiRecipeCatalog> Recipes;
	/** Résultat de la dernière fabrication (« Il manque des matériaux »...). */
	FString LastResult;
};
