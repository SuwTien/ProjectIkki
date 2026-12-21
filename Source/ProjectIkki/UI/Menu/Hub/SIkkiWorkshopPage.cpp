#include "UI/Menu/Hub/SIkkiWorkshopPage.h"

#include "Inventory/IkkiCrafting.h"
#include "Inventory/IkkiInventory.h"
#include "Inventory/IkkiItemCatalog.h"
#include "Inventory/IkkiRecipeCatalog.h"
#include "UI/Kit/IkkiUiStyle.h"
#include "UI/Kit/SIkkiButton.h"
#include "UI/Kit/SIkkiPanel.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

void SIkkiWorkshopPage::Construct(const FArguments& InArgs)
{
	Inventory = InArgs._Inventory;
	Catalog = InArgs._Catalog;
	Recipes = InArgs._Recipes;

	TSharedRef<SVerticalBox> List = SNew(SVerticalBox);
	const int32 RecipeCount = Recipes.IsValid() ? Recipes->GetAll().Num() : 0;
	for (int32 Index = 0; Index < RecipeCount; ++Index)
	{
		List->AddSlot().AutoHeight().Padding(0.f, 3.f)[ MakeRecipeRow(Index) ];
	}

	ChildSlot
	[
		SNew(SIkkiPanel)
		.Title(FText::FromString(TEXT("ATELIER")))
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SBox).WidthOverride(820.f).MaxDesiredHeight(400.f)
				[
					SNew(SScrollBox) + SScrollBox::Slot()[ List ]
				]
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, IkkiUiStyle::Spacing, 0.f, 0.f)
			[
				SNew(STextBlock).Text(this, &SIkkiWorkshopPage::GetStatusText).Font(IkkiUiStyle::BodyFont()).ColorAndOpacity(IkkiUiStyle::Text())
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, IkkiUiStyle::Spacing * 2.f, 0.f, 0.f)
			[
				SNew(SIkkiButton).Text(FText::FromString(TEXT("Retour au hangar"))).OnClicked(InArgs._OnBack)
			]
		]
	];
}

const FIkkiRecipe* SIkkiWorkshopPage::GetRecipe(int32 RecipeIndex) const
{
	return Recipes.IsValid() && Recipes->GetAll().IsValidIndex(RecipeIndex) ? &Recipes->GetAll()[RecipeIndex] : nullptr;
}

TSharedRef<SWidget> SIkkiWorkshopPage::MakeRecipeRow(int32 RecipeIndex)
{
	const FIkkiRecipe* Recipe = GetRecipe(RecipeIndex);
	const FIkkiItemDefinition* Result = Recipe && Catalog.IsValid() ? Catalog->Find(Recipe->Result) : nullptr;
	const FString ResultName = Result ? Result->Name : (Recipe ? Recipe->Result.ToString() : FString());
	const FLinearColor ResultColor = Result ? Result->Color : FLinearColor::Gray;

	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, IkkiUiStyle::Spacing, 0.f)
		[
			SNew(SBox).WidthOverride(28.f).HeightOverride(28.f)
			[
				SNew(SBorder).BorderImage(IkkiUiStyle::SolidBrush()).BorderBackgroundColor(ResultColor)
			]
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, IkkiUiStyle::Spacing, 0.f)
		[
			SNew(SBox).WidthOverride(220.f)
			[
				SNew(STextBlock).Text(FText::FromString(ResultName)).Font(IkkiUiStyle::ButtonFont()).ColorAndOpacity(IkkiUiStyle::Text())
			]
		]
		+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
		[
			SNew(STextBlock)
			.Text(this, &SIkkiWorkshopPage::GetIngredientsText, RecipeIndex)
			.Font(IkkiUiStyle::BodyFont())
			.ColorAndOpacity(IkkiUiStyle::TextDim())
			.AutoWrapText(true)
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(IkkiUiStyle::Spacing, 0.f, 0.f, 0.f)
		[
			SNew(SIkkiButton)
			.Text(FText::FromString(TEXT("Fabriquer")))
			.Width(140.f)
			.OnClicked(FSimpleDelegate::CreateSP(this, &SIkkiWorkshopPage::CraftRecipe, RecipeIndex))
		];
}

FText SIkkiWorkshopPage::GetIngredientsText(int32 RecipeIndex) const
{
	// « Ferraille 3/5, Circuit 0/2, 100 crédits » : ce qu'on a sur ce qu'il faut.
	const FIkkiRecipe* Recipe = GetRecipe(RecipeIndex);
	const UIkkiInventory* Owner = Inventory.Get();
	if (!Recipe || !Owner)
	{
		return FText::GetEmpty();
	}
	TArray<FString> Parts;
	for (const TPair<FName, int32>& Ingredient : Recipe->Ingredients)
	{
		const FIkkiItemDefinition* Item = Catalog.IsValid() ? Catalog->Find(Ingredient.Key) : nullptr;
		Parts.Add(FString::Printf(TEXT("%s %d/%d"), Item ? *Item->Name : *Ingredient.Key.ToString(), Owner->CountOf(Ingredient.Key), Ingredient.Value));
	}
	if (Recipe->Credits > 0)
	{
		Parts.Add(FString::Printf(TEXT("%d cr\u00E9dits"), Recipe->Credits));
	}
	return FText::FromString(FString::Join(Parts, TEXT(", ")));
}

FText SIkkiWorkshopPage::GetStatusText() const
{
	const UIkkiInventory* Owner = Inventory.Get();
	const FString Credits = Owner ? FString::Printf(TEXT("Cr\u00E9dits : %d"), Owner->GetCredits()) : FString();
	return FText::FromString(LastResult.IsEmpty() ? Credits : Credits + TEXT("  -  ") + LastResult);
}

void SIkkiWorkshopPage::CraftRecipe(int32 RecipeIndex)
{
	UIkkiInventory* Owner = Inventory.Get();
	const FIkkiRecipe* Recipe = GetRecipe(RecipeIndex);
	if (!Owner || !Recipe)
	{
		return;
	}
	switch (IkkiCrafting::Craft(*Owner, *Recipe))
	{
	case IkkiCrafting::EResult::Crafted:
		LastResult = TEXT("Fabriqu\u00E9, rang\u00E9 dans le sac.");
		break;
	case IkkiCrafting::EResult::MissingIngredients:
		LastResult = TEXT("Il manque des mat\u00E9riaux.");
		break;
	case IkkiCrafting::EResult::NotEnoughCredits:
		LastResult = TEXT("Pas assez de cr\u00E9dits.");
		break;
	case IkkiCrafting::EResult::BagFull:
		LastResult = TEXT("Le sac est plein.");
		break;
	}
}
