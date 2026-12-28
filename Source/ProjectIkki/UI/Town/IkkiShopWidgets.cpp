#include "UI/Town/IkkiShopWidgets.h"

#include "Core/IkkiLevelText.h"
#include "Engine/GameInstance.h"
#include "Inventory/IkkiInventory.h"
#include "Inventory/IkkiItemCatalog.h"
#include "Inventory/IkkiRecipeCatalog.h"
#include "UI/Inventory/IkkiItemInfo.h"
#include "UI/Kit/IkkiUiStyle.h"
#include "UI/Kit/SIkkiButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	constexpr float ShopActionWidth = 180.f;
}

FText IkkiShopWidgets::MakePrice(int32 Price)
{
	return FText::FromString(FString::Printf(TEXT("%d cr\u00E9dits"), Price));
}

FText IkkiShopWidgets::MakeRequiredLevel(int32 Level)
{
	return FText::FromString(FString::Printf(TEXT("Pilote %s requis"), *IkkiLevelText::Make(Level)));
}

TSharedRef<SWidget> IkkiShopWidgets::MakeLine(const FText& Label, const TAttribute<FText>& Value)
{
	return SNew(SBorder)
		.BorderImage(IkkiUiStyle::SolidBrush())
		.BorderBackgroundColor(IkkiUiStyle::Card())
		.Padding(FMargin(IkkiUiStyle::Spacing, 6.f))
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
			[
				SNew(STextBlock).Text(Label).Font(IkkiUiStyle::BodyFont()).ColorAndOpacity(IkkiUiStyle::TextDim())
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				SNew(STextBlock).Text(Value).Font(IkkiUiStyle::BodyFont()).ColorAndOpacity(IkkiUiStyle::Text())
			]
		];
}

TSharedRef<SWidget> IkkiShopWidgets::MakeIngredients(const FIkkiRecipe& Cost, UIkkiInventory* Inventory)
{
	const TSharedRef<SVerticalBox> Lines = SNew(SVerticalBox);
	const UIkkiItemCatalog* Catalog = Inventory ? Inventory->GetGameInstance()->GetSubsystem<UIkkiItemCatalog>() : nullptr;
	for (const TPair<FName, int32>& Ingredient : Cost.Ingredients)
	{
		const FIkkiItemDefinition* Item = Catalog ? Catalog->Find(Ingredient.Key) : nullptr;
		Lines->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 4.f)
		[
			SNew(SBox).ToolTip(IkkiItemInfo::MakeToolTip(Ingredient.Key, Inventory))
			[
				MakeLine(FText::FromString(Item ? Item->Name : Ingredient.Key.ToString()),
					TAttribute<FText>::CreateLambda([WeakInventory = TWeakObjectPtr<UIkkiInventory>(Inventory), Id = Ingredient.Key, Needed = Ingredient.Value]()
					{
						return FText::FromString(FString::Printf(TEXT("%d / %d"), WeakInventory.IsValid() ? WeakInventory->CountOf(Id) : 0, Needed));
					}))
			]
		];
	}
	return Lines;
}

TSharedRef<SWidget> IkkiShopWidgets::MakeAction(const TAttribute<FText>& Price, const TCHAR* ActionLabel, const FSimpleDelegate& OnAction,
	const TAttribute<bool>& CanAct, const TAttribute<bool>& IsOwned)
{
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
		[
			SNew(STextBlock).Text(Price).Font(IkkiUiStyle::HeadingFont())
			.ColorAndOpacity_Lambda([IsOwned]() { return FSlateColor(IsOwned.Get() ? IkkiUiStyle::Gain() : IkkiUiStyle::Accent()); })
		]
		+ SHorizontalBox::Slot().AutoWidth()
		[
			SNew(SIkkiButton).Text(FText::FromString(ActionLabel)).Primary(true).Width(ShopActionWidth).OnClicked(OnAction)
			.Visibility_Lambda([CanAct]() { return CanAct.Get() ? EVisibility::Visible : EVisibility::Hidden; })
		];
}
