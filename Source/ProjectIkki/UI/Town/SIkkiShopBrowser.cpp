#include "UI/Town/SIkkiShopBrowser.h"

#include "Core/IkkiLevelText.h"
#include "Data/IkkiItemDefinition.h"
#include "UI/Inventory/SIkkiItemSlot.h"
#include "UI/Kit/IkkiUiStyle.h"
#include "UI/Kit/SIkkiButton.h"
#include "UI/Kit/SIkkiCard.h"
#include "UI/Kit/SIkkiIcon.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SNullWidget.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	constexpr float BrowserHeight = 520.f;
	constexpr float BrowserDetailWidth = 340.f;
	constexpr float BrowserIconSize = 132.f;
	/** Deux cartes de front, leurs écarts et la barre de défilement. */
	constexpr float BrowserListWidth = 2.f * (SIkkiCard::Width + IkkiUiStyle::Spacing) + 16.f;

	TSharedRef<STextBlock> MakeBrowserText(const FString& Text, const FSlateFontInfo& Font, const FLinearColor& Color)
	{
		return SNew(STextBlock).Text(FText::FromString(Text)).Font(Font).ColorAndOpacity(Color).AutoWrapText(true);
	}
}

void SIkkiShopBrowser::Construct(const FArguments& InArgs)
{
	ChildSlot
	[
		SNew(SBox).HeightOverride(BrowserHeight)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SBox).WidthOverride(BrowserListWidth)
				[
					SNew(SScrollBox) + SScrollBox::Slot()
					[
						SAssignNew(Cards, SWrapBox)
						.PreferredSize(BrowserListWidth - 16.f)
						.InnerSlotPadding(FVector2D(IkkiUiStyle::Spacing, IkkiUiStyle::Spacing))
					]
				]
			]
			+ SHorizontalBox::Slot().AutoWidth().Padding(IkkiUiStyle::Spacing, 0.f, 0.f, 0.f)
			[
				SAssignNew(DetailBox, SBox).WidthOverride(BrowserDetailWidth)
			]
		]
	];
}

void SIkkiShopBrowser::AddCard(const TSharedRef<SWidget>& Card)
{
	Cards->AddSlot()[ Card ];
}

void SIkkiShopBrowser::SetDetail(const TSharedRef<SWidget>& Detail)
{
	DetailBox->SetContent(Detail);
}

TSharedRef<SWidget> SIkkiShopBrowser::MakeItemIcon(const FIkkiItemDefinition& Item, float Size)
{
	return SNew(SIkkiIcon)
		.Size(Size)
		.Color(FSlateColor(Item.Color))
		.PhotoTint(Item.Tint)
		.ShortName(SIkkiItemSlot::MakeShortName(Item.Name, Item.Letters))
		.IconName(Item.Icon);
}

TSharedRef<SWidget> SIkkiShopBrowser::MakeDetail(const FIkkiItemDefinition& Item, const TSharedRef<SWidget>& Extra, const FText& Footer,
	const TCHAR* ActionLabel, const FSimpleDelegate& OnAction)
{
	const FString Origin = Item.Type == EIkkiItemType::Material ? FString(TEXT("Mat\u00E9riau"))
		: FString::Printf(TEXT("%s, %s"), *IkkiAircraftClass::DescribeClasses(Item.AircraftClasses), *IkkiLevelText::Make(Item.Level));

	TSharedRef<SWidget> Action = SNullWidget::NullWidget;
	if (ActionLabel)
	{
		Action = SNew(SIkkiButton).Text(FText::FromString(ActionLabel)).Primary(true).Width(150.f).OnClicked(OnAction);
	}

	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SBorder)
			.BorderImage(IkkiUiStyle::ButtonBrush())
			.BorderBackgroundColor(IkkiUiStyle::Card())
			.HAlign(HAlign_Center)
			.Padding(IkkiUiStyle::Spacing)
			[
				MakeItemIcon(Item, BrowserIconSize)
			]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, IkkiUiStyle::Spacing, 0.f, 0.f)
		[
			MakeBrowserText(Item.Name, IkkiUiStyle::HeadingFont(), IkkiUiStyle::Text())
		]
		+ SVerticalBox::Slot().AutoHeight()[ MakeBrowserText(Origin, IkkiUiStyle::BodyFont(), IkkiUiStyle::Accent()) ]
		+ SVerticalBox::Slot().AutoHeight()[ MakeBrowserText(Item.Description, IkkiUiStyle::BodyFont(), IkkiUiStyle::TextDim()) ]
		+ SVerticalBox::Slot().FillHeight(1.f).Padding(0.f, IkkiUiStyle::Spacing, 0.f, 0.f)[ Extra ]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
			[
				MakeBrowserText(Footer.ToString(), IkkiUiStyle::ButtonFont(), IkkiUiStyle::Accent())
			]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				Action
			]
		];
}

FText SIkkiShopBrowser::MakePrice(int32 Price)
{
	return FText::FromString(FString::Printf(TEXT("%d cr\u00E9dits"), Price));
}

TSharedRef<SWidget> SIkkiShopBrowser::MakeLine(const FText& Label, const TAttribute<FText>& Value)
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
