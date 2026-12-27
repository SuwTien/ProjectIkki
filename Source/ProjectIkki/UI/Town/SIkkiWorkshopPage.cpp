#include "UI/Town/SIkkiWorkshopPage.h"

#include "Core/IkkiLevelText.h"
#include "Inventory/IkkiCrafting.h"
#include "Inventory/IkkiInventory.h"
#include "Inventory/IkkiItemCatalog.h"
#include "Inventory/IkkiRecipeCatalog.h"
#include "UI/Inventory/IkkiItemInfo.h"
#include "UI/Kit/SIkkiCard.h"
#include "UI/Town/SIkkiShopBrowser.h"
#include "UI/Town/SIkkiShopFrame.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"

namespace
{
	/** Message d'une fabrication impossible, ou nullptr si rien ne manque. */
	const TCHAR* DescribeCraftProblem(IkkiCrafting::EResult Result)
	{
		switch (Result)
		{
		case IkkiCrafting::EResult::MissingIngredients: return TEXT("Il manque des mat\u00E9riaux");
		case IkkiCrafting::EResult::NotEnoughCredits: return TEXT("Pas assez de cr\u00E9dits");
		case IkkiCrafting::EResult::BagFull: return TEXT("Le sac est plein");
		default: return nullptr;
		}
	}
}

void SIkkiWorkshopPage::Construct(const FArguments& InArgs)
{
	Inventory = InArgs._Inventory;
	Catalog = InArgs._Catalog;
	Recipes = InArgs._Recipes;

	ChildSlot
	[
		SNew(SIkkiShopFrame)
		.Shop(InArgs._Shop)
		.Inventory(InArgs._Inventory)
		.Status_Lambda([this]() { return FText::FromString(LastResult); })
		.OnClose(InArgs._OnClose)
		[
			SAssignNew(Browser, SIkkiShopBrowser)
		]
	];

	const int32 RecipeCount = Recipes.IsValid() ? Recipes->GetAll().Num() : 0;
	for (int32 Index = 0; Index < RecipeCount; ++Index)
	{
		if (GetResult(Index))
		{
			AddRecipeCard(Index);
			if (SelectedIndex == INDEX_NONE)
			{
				SelectRecipe(Index);
			}
		}
	}
}

const FIkkiRecipe* SIkkiWorkshopPage::GetRecipe(int32 RecipeIndex) const
{
	return Recipes.IsValid() && Recipes->GetAll().IsValidIndex(RecipeIndex) ? &Recipes->GetAll()[RecipeIndex] : nullptr;
}

const FIkkiItemDefinition* SIkkiWorkshopPage::GetResult(int32 RecipeIndex) const
{
	const FIkkiRecipe* Recipe = GetRecipe(RecipeIndex);
	return Recipe && Catalog.IsValid() ? Catalog->Find(Recipe->Result) : nullptr;
}

const TCHAR* SIkkiWorkshopPage::GetProblem(int32 RecipeIndex) const
{
	const FIkkiRecipe* Recipe = GetRecipe(RecipeIndex);
	return Recipe && Inventory.IsValid() ? DescribeCraftProblem(IkkiCrafting::Check(*Inventory, *Recipe)) : nullptr;
}

void SIkkiWorkshopPage::AddRecipeCard(int32 RecipeIndex)
{
	const FIkkiItemDefinition& Result = *GetResult(RecipeIndex);
	Browser->AddCard(
		SNew(SIkkiCard)
		.ToolTip(IkkiItemInfo::MakeToolTip(Result.Id, Inventory.Get()))
		.Icon(SIkkiShopBrowser::MakeItemIcon(Result, SIkkiShopBrowser::CardIconSize))
		.Name(FText::FromString(Result.Name))
		.Corner(FText::FromString(IkkiLevelText::Make(Result.Level)))
		.Bottom_Lambda([this, RecipeIndex]()
		{
			const TCHAR* Problem = GetProblem(RecipeIndex);
			return FText::FromString(Problem ? Problem : TEXT("Pr\u00EAt"));
		})
		.IsSelected_Lambda([this, RecipeIndex]() { return SelectedIndex == RecipeIndex; })
		.IsDimmed_Lambda([this, RecipeIndex]() { return GetProblem(RecipeIndex) != nullptr; })
		.OnClicked(FSimpleDelegate::CreateSP(this, &SIkkiWorkshopPage::SelectRecipe, RecipeIndex)));
}

void SIkkiWorkshopPage::SelectRecipe(int32 RecipeIndex)
{
	const FIkkiRecipe* Recipe = GetRecipe(RecipeIndex);
	const FIkkiItemDefinition* Result = GetResult(RecipeIndex);
	if (!Recipe || !Result)
	{
		return;
	}
	SelectedIndex = RecipeIndex;
	Browser->SetDetail(SIkkiShopBrowser::MakeDetail(*Result, MakeIngredients(*Recipe), SIkkiShopBrowser::MakePrice(Recipe->Credits), TEXT("Fabriquer"),
		FSimpleDelegate::CreateSP(this, &SIkkiWorkshopPage::CraftRecipe, RecipeIndex)));
}

TSharedRef<SWidget> SIkkiWorkshopPage::MakeIngredients(const FIkkiRecipe& Recipe) const
{
	// « Ferraille 3 / 5 » : ce qu'on a sur ce qu'il faut.
	const TSharedRef<SVerticalBox> Lines = SNew(SVerticalBox);
	for (const TPair<FName, int32>& Ingredient : Recipe.Ingredients)
	{
		const FIkkiItemDefinition* Item = Catalog.IsValid() ? Catalog->Find(Ingredient.Key) : nullptr;
		Lines->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 4.f)
		[
			SNew(SBox).ToolTip(IkkiItemInfo::MakeToolTip(Ingredient.Key, Inventory.Get()))
			[
				SIkkiShopBrowser::MakeLine(FText::FromString(Item ? Item->Name : Ingredient.Key.ToString()),
					TAttribute<FText>::CreateLambda([WeakInventory = Inventory, Id = Ingredient.Key, Needed = Ingredient.Value]()
					{
						return FText::FromString(FString::Printf(TEXT("%d / %d"), WeakInventory.IsValid() ? WeakInventory->CountOf(Id) : 0, Needed));
					}))
			]
		];
	}
	return Lines;
}

void SIkkiWorkshopPage::CraftRecipe(int32 RecipeIndex)
{
	const FIkkiRecipe* Recipe = GetRecipe(RecipeIndex);
	if (!Recipe || !Inventory.IsValid())
	{
		return;
	}
	const TCHAR* Problem = DescribeCraftProblem(IkkiCrafting::Craft(*Inventory, *Recipe));
	LastResult = Problem ? Problem : TEXT("Fabriqu\u00E9, rang\u00E9 dans le sac");
}
