#include "Inventory/IkkiCrafting.h"

#include "Engine/GameInstance.h"
#include "Inventory/IkkiAffixCatalog.h"
#include "Inventory/IkkiInventory.h"
#include "Inventory/IkkiItemCatalog.h"
#include "Inventory/IkkiRecipeCatalog.h"

IkkiCrafting::EResult IkkiCrafting::CheckCost(const UIkkiInventory& Inventory, const FIkkiRecipe& Cost)
{
	for (const TPair<FName, int32>& Ingredient : Cost.Ingredients)
	{
		if (Inventory.CountOf(Ingredient.Key) < Ingredient.Value)
		{
			return EResult::MissingIngredients;
		}
	}
	return Inventory.GetCredits() < Cost.Credits ? EResult::NotEnoughCredits : EResult::Crafted;
}

void IkkiCrafting::Pay(UIkkiInventory& Inventory, const FIkkiRecipe& Cost)
{
	for (const TPair<FName, int32>& Ingredient : Cost.Ingredients)
	{
		Inventory.RemoveItems(Ingredient.Key, Ingredient.Value);
	}
	Inventory.AddCredits(-Cost.Credits);
}

IkkiCrafting::EResult IkkiCrafting::Check(const UIkkiInventory& Inventory, const FIkkiRecipe& Recipe)
{
	const EResult Cost = CheckCost(Inventory, Recipe);
	if (Cost != EResult::Crafted)
	{
		return Cost;
	}
	// Les ingrédients libéreront peut-être une case, mais on reste simple : il faut de la place avant.
	return Inventory.HasRoomFor(Recipe.Result, 1) ? EResult::Crafted : EResult::BagFull;
}

IkkiCrafting::EResult IkkiCrafting::Craft(UIkkiInventory& Inventory, const FIkkiRecipe& Recipe, FIkkiItemInstance& OutMade)
{
	const EResult Result = Check(Inventory, Recipe);
	if (Result != EResult::Crafted)
	{
		return Result;
	}
	Pay(Inventory, Recipe);
	const UGameInstance* GameInstance = Inventory.GetGameInstance();
	const FIkkiItemDefinition* Item = GameInstance->GetSubsystem<UIkkiItemCatalog>()->Find(Recipe.Result);
	OutMade = Item ? GameInstance->GetSubsystem<UIkkiAffixCatalog>()->MakeItem(*Item, UIkkiAffixCatalog::GetWorkshopSource()) : FIkkiItemInstance(Recipe.Result);
	Inventory.AddItem(OutMade);
	return EResult::Crafted;
}
