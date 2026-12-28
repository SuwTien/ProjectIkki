#include "UI/Town/IkkiShopWidgets.h"

#include "Core/IkkiLevelText.h"
#include "UI/Kit/IkkiUiStyle.h"
#include "UI/Kit/SIkkiButton.h"
#include "Widgets/Layout/SBorder.h"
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
