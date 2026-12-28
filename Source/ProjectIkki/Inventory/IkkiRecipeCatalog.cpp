#include "Inventory/IkkiRecipeCatalog.h"

#include "Core/IkkiCsv.h"

DEFINE_LOG_CATEGORY_STATIC(LogIkkiRecipes, Log, All);

namespace
{
	/** Colonnes de Recettes.csv : résultat, crédits, puis des paires (ingrédient, quantité). */
	enum ERecipeColumn : int32 { RecipeResult, RecipeCredits, RecipeFirstIngredient };
}

void FIkkiRecipe::ReadIngredients(const TArray<FString>& Fields, int32 FirstColumn)
{
	for (int32 Column = FirstColumn; Column + 1 < Fields.Num(); Column += 2)
	{
		const int32 Quantity = FCString::Atoi(*Fields[Column + 1]);
		if (!Fields[Column].IsEmpty() && Quantity > 0)
		{
			Ingredients.Emplace(FName(*Fields[Column]), Quantity);
		}
	}
}

void UIkkiRecipeCatalog::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	TArray<TArray<FString>> Rows;
	IkkiCsv::ReadRows(IkkiCsv::GetDataPath(TEXT("Recettes.csv")), Rows);
	for (const TArray<FString>& Fields : Rows)
	{
		if (Fields.Num() <= RecipeCredits || Fields[RecipeResult].IsEmpty())
		{
			continue;
		}
		FIkkiRecipe Recipe;
		Recipe.Result = FName(*Fields[RecipeResult]);
		Recipe.Credits = FMath::Max(0, FCString::Atoi(*Fields[RecipeCredits]));
		Recipe.ReadIngredients(Fields, RecipeFirstIngredient);
		Recipes.Add(Recipe);
	}
	UE_LOG(LogIkkiRecipes, Log, TEXT("%d recettes lues"), Recipes.Num());
}
