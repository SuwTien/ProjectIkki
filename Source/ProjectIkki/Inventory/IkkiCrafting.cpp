#include "Inventory/IkkiCrafting.h"

#include "Inventory/IkkiInventory.h"
#include "Inventory/IkkiRecipeCatalog.h"

IkkiCrafting::EResult IkkiCrafting::Check(const UIkkiInventory& Inventory, const FIkkiRecipe& Recipe)
{
	for (const TPair<FName, int32>& Ingredient : Recipe.Ingredients)
	{
		if (Inventory.CountOf(Ingredient.Key) < Ingredient.Value)
		{
			return EResult::MissingIngredients;
		}
	}
	if (Inventory.GetCredits() < Recipe.Credits)
	{
		return EResult::NotEnoughCredits;
	}
	// Les ingrédients libéreront peut-être une case, mais on reste simple : il faut de la place avant.
	return Inventory.HasRoomFor(Recipe.Result, 1) ? EResult::Crafted : EResult::BagFull;
}

IkkiCrafting::EResult IkkiCrafting::Craft(UIkkiInventory& Inventory, const FIkkiRecipe& Recipe)
{
	const EResult Result = Check(Inventory, Recipe);
	if (Result != EResult::Crafted)
	{
		return Result;
	}
	for (const TPair<FName, int32>& Ingredient : Recipe.Ingredients)
	{
		Inventory.RemoveItems(Ingredient.Key, Ingredient.Value);
	}
	Inventory.AddCredits(-Recipe.Credits);
	Inventory.AddItem(Recipe.Result);
	return EResult::Crafted;
}
