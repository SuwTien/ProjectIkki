#include "UI/Town/SIkkiWorkshopPage.h"

#include "Inventory/IkkiCrafting.h"
#include "Inventory/IkkiInventory.h"
#include "Inventory/IkkiItemCatalog.h"
#include "Inventory/IkkiRecipeCatalog.h"
#include "UI/Inventory/IkkiItemInfo.h"
#include "UI/Inventory/SIkkiItemBrowser.h"
#include "UI/Kit/IkkiUiStyle.h"
#include "UI/Town/IkkiShopWidgets.h"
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

	// Les recettes dont l'objet existe, dans l'ordre du tableau.
	TArray<FIkkiBrowserEntry> Entries;
	TArray<int32> RecipeIndices;
	const int32 RecipeCount = Recipes.IsValid() ? Recipes->GetAll().Num() : 0;
	for (int32 Index = 0; Index < RecipeCount; ++Index)
	{
		if (const FIkkiItemDefinition* Result = GetResult(Index))
		{
			Entries.Add(FIkkiBrowserEntry::FromItem(*Result, Result->Name));
			RecipeIndices.Add(Index);
		}
	}

	TSharedPtr<SIkkiItemBrowser> Browser;
	ChildSlot
	[
		SNew(SIkkiShopFrame)
		.Shop(InArgs._Shop)
		.Inventory(InArgs._Inventory)
		.Centered(true)
		.Status_Lambda([this]() { return FText::FromString(LastResult); })
		.OnClose(InArgs._OnClose)
		[
			SAssignNew(Browser, SIkkiItemBrowser)
			.GameInstance(InArgs._Inventory ? InArgs._Inventory->GetGameInstance() : nullptr)
			.Entries(Entries)
			.Bottom([this, RecipeIndices](int32 Index)
			{
				const TCHAR* Problem = GetProblem(RecipeIndices[Index]);
				return FText::FromString(Problem ? Problem : TEXT("Pr\u00EAt"));
			})
			.IsDimmed([this, RecipeIndices](int32 Index) { return GetProblem(RecipeIndices[Index]) != nullptr; })
			.MakeFooter([this, RecipeIndices](int32 Index) { return MakeFooter(RecipeIndices[Index]); })
		]
	];
	Browser->Select(0);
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

TSharedRef<SWidget> SIkkiWorkshopPage::MakeFooter(int32 RecipeIndex)
{
	const FIkkiRecipe& Recipe = *GetRecipe(RecipeIndex);
	// « Ferraille 3 / 5 » : ce qu'on a sur ce qu'il faut.
	const TSharedRef<SVerticalBox> Lines = SNew(SVerticalBox);
	for (const TPair<FName, int32>& Ingredient : Recipe.Ingredients)
	{
		const FIkkiItemDefinition* Item = Catalog.IsValid() ? Catalog->Find(Ingredient.Key) : nullptr;
		Lines->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 4.f)
		[
			SNew(SBox).ToolTip(IkkiItemInfo::MakeToolTip(Ingredient.Key, Inventory.Get()))
			[
				IkkiShopWidgets::MakeLine(FText::FromString(Item ? Item->Name : Ingredient.Key.ToString()),
					TAttribute<FText>::CreateLambda([WeakInventory = Inventory, Id = Ingredient.Key, Needed = Ingredient.Value]()
					{
						return FText::FromString(FString::Printf(TEXT("%d / %d"), WeakInventory.IsValid() ? WeakInventory->CountOf(Id) : 0, Needed));
					}))
			]
		];
	}
	Lines->AddSlot().AutoHeight().Padding(0.f, IkkiUiStyle::Spacing, 0.f, 0.f)
	[
		IkkiShopWidgets::MakeAction(IkkiShopWidgets::MakePrice(Recipe.Credits), TEXT("Fabriquer"),
			FSimpleDelegate::CreateSP(this, &SIkkiWorkshopPage::CraftRecipe, RecipeIndex))
	];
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
