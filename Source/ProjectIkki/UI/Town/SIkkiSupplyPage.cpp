#include "UI/Town/SIkkiSupplyPage.h"

#include "Engine/GameInstance.h"
#include "Inventory/IkkiInventory.h"
#include "Styling/SlateTypes.h"
#include "Supply/IkkiSupplyRules.h"
#include "UI/IkkiHUDColors.h"
#include "UI/Kit/IkkiUiStyle.h"
#include "UI/Kit/SIkkiButton.h"
#include "UI/Kit/SIkkiIcon.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Notifications/SProgressBar.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	constexpr float SupplyIconSize = 56.f;
	constexpr float SupplyGaugeWidth = 320.f;
	constexpr float SupplyGaugeHeight = 12.f;
	constexpr float SupplyPriceWidth = 130.f;
	constexpr float SupplyBuyWidth = 140.f;

	/** Nom, image (Data/Icones) et couleur d'un élément. */
	struct FSupplyLook
	{
		const TCHAR* Name;
		const TCHAR* Icon;
		FLinearColor Color;
	};

	const FSupplyLook& GetSupplyLook(EIkkiSupply Supply)
	{
		// Dans l'ordre de EIkkiSupply, aux couleurs du cadran de vol.
		static const FSupplyLook Looks[IkkiSupplyCount] = {
			{ TEXT("Vie"), TEXT("heart-bottle"), IkkiHudColors::Red },
			{ TEXT("Bouclier"), TEXT("checked-shield"), IkkiHudColors::Blue },
			{ TEXT("Flux"), TEXT("crystal-growth"), IkkiHudColors::Violet },
			{ TEXT("Balles du canon"), TEXT("cannon"), IkkiHudColors::Yellow },
			{ TEXT("Missiles"), TEXT("missile-swarm"), IkkiHudColors::Orange } };
		return Looks[static_cast<int32>(Supply)];
	}

	const FProgressBarStyle& GetSupplyGaugeStyle()
	{
		static const FProgressBarStyle Style = []()
		{
			FSlateBrush Background = *IkkiUiStyle::SolidBrush();
			Background.TintColor = FSlateColor(IkkiUiStyle::Card());
			return FProgressBarStyle()
				.SetBackgroundImage(Background)
				.SetFillImage(*IkkiUiStyle::SolidBrush())
				.SetMarqueeImage(*IkkiUiStyle::SolidBrush());
		}();
		return Style;
	}

	TSharedRef<STextBlock> MakeSupplyText(const TAttribute<FText>& Text, const FSlateFontInfo& Font, const FLinearColor& Color)
	{
		return SNew(STextBlock).Text(Text).Font(Font).ColorAndOpacity(Color);
	}

	FText MakeSupplyPrice(int32 Price)
	{
		return FText::FromString(FString::Printf(TEXT("%d cr\u00E9dits"), Price));
	}
}

void SIkkiSupplyPage::Construct(const FArguments& InArgs)
{
	GameInstance = InArgs._GameInstance;
	Condition = InArgs._GameInstance->GetSubsystem<UIkkiAircraftCondition>();

	const TSharedRef<SVerticalBox> Rows = SNew(SVerticalBox);
	for (int32 Index = 0; Index < IkkiSupplyCount; ++Index)
	{
		Rows->AddSlot().AutoHeight().Padding(0.f, IkkiUiStyle::Spacing * 0.5f)[ MakeRow(static_cast<EIkkiSupply>(Index)) ];
	}
	// Total et bouton principal ; le message du dernier achat à gauche.
	Rows->AddSlot().AutoHeight().Padding(0.f, IkkiUiStyle::Spacing * 2.f, 0.f, 0.f)
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
		[
			MakeSupplyText(TAttribute<FText>::CreateLambda([this]() { return FText::FromString(LastResult); }), IkkiUiStyle::BodyFont(), IkkiUiStyle::Text())
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(IkkiUiStyle::Spacing, 0.f)
		[
			MakeSupplyText(TAttribute<FText>::CreateLambda([this]()
			{
				return Condition.IsValid() && Condition->NeedsSupply() ? MakeSupplyPrice(Condition->GetTotalPrice()) : FText::FromString(TEXT("Le plein est fait"));
			}), IkkiUiStyle::HeadingFont(), IkkiUiStyle::Accent())
		]
		+ SHorizontalBox::Slot().AutoWidth()
		[
			SNew(SBox)
			.Visibility_Lambda([this]() { return Condition.IsValid() && Condition->NeedsSupply() ? EVisibility::Visible : EVisibility::Hidden; })
			[
				SNew(SIkkiButton).Text(FText::FromString(TEXT("Tout racheter"))).Width(200.f).Primary(true).OnClicked(FSimpleDelegate::CreateSP(this, &SIkkiSupplyPage::BuyAll))
			]
		]
	];
	ChildSlot[ Rows ];
}

TSharedRef<SWidget> SIkkiSupplyPage::MakeRow(EIkkiSupply Supply)
{
	const FSupplyLook& Look = GetSupplyLook(Supply);
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(SIkkiIcon).Color(FSlateColor(Look.Color)).IconName(FName(Look.Icon)).Size(SupplyIconSize)
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(IkkiUiStyle::Spacing, 0.f)
		[
			SNew(SBox).WidthOverride(SupplyGaugeWidth)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.f)[ MakeSupplyText(FText::FromString(Look.Name), IkkiUiStyle::BodyFont(), IkkiUiStyle::Text()) ]
					+ SHorizontalBox::Slot().AutoWidth()
					[
						MakeSupplyText(TAttribute<FText>::CreateLambda([this, Supply]() { return GetAmountText(Supply); }), IkkiUiStyle::BodyFont(), IkkiUiStyle::TextDim())
					]
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f, 0.f, 0.f)
				[
					SNew(SBox).HeightOverride(SupplyGaugeHeight)
					[
						SNew(SProgressBar)
						.Style(&GetSupplyGaugeStyle())
						.FillColorAndOpacity(FSlateColor(Look.Color))
						.Percent_Lambda([this, Supply]() -> TOptional<float> { return Condition.IsValid() ? Condition->GetRatio(Supply) : 0.f; })
					]
				]
			]
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(SupplyPriceWidth).HAlign(HAlign_Center)
			[
				MakeSupplyText(TAttribute<FText>::CreateLambda([this, Supply]()
				{
					return Condition.IsValid() && !Condition->IsFull(Supply) ? MakeSupplyPrice(Condition->GetPrice(Supply)) : FText::FromString(TEXT("Plein"));
				}), IkkiUiStyle::BodyFont(), IkkiUiStyle::Accent())
			]
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			// Caché mais toujours à sa place : la ligne ne bouge pas quand le plein est fait.
			SNew(SBox)
			.Visibility_Lambda([this, Supply]() { return Condition.IsValid() && !Condition->IsFull(Supply) ? EVisibility::Visible : EVisibility::Hidden; })
			[
				SNew(SIkkiButton).Text(FText::FromString(TEXT("Racheter"))).Width(SupplyBuyWidth).OnClicked(FSimpleDelegate::CreateSP(this, &SIkkiSupplyPage::Buy, Supply))
			]
		];
}

FText SIkkiSupplyPage::GetAmountText(EIkkiSupply Supply) const
{
	if (!GameInstance.IsValid() || !Condition.IsValid())
	{
		return FText::GetEmpty();
	}
	const float Ratio = Condition->GetRatio(Supply);
	const FString Classes = GameInstance->GetSubsystem<UIkkiInventory>()->GetAircraftClasses();
	const int32 Maximum = GameInstance->GetSubsystem<UIkkiSupplyRules>()->Get(Supply, Classes).Maximum;
	return FText::FromString(Maximum > 0
		? FString::Printf(TEXT("%d / %d"), FMath::RoundToInt(Ratio * Maximum), Maximum)
		: FString::Printf(TEXT("%d %%"), FMath::RoundToInt(Ratio * 100.f)));
}

void SIkkiSupplyPage::Buy(EIkkiSupply Supply)
{
	if (Condition.IsValid())
	{
		ShowResult(Condition->Buy(Supply));
	}
}

void SIkkiSupplyPage::BuyAll()
{
	if (Condition.IsValid())
	{
		ShowResult(Condition->BuyAll());
	}
}

void SIkkiSupplyPage::ShowResult(UIkkiAircraftCondition::EBuyResult Result)
{
	switch (Result)
	{
	case UIkkiAircraftCondition::EBuyResult::NoCredits: LastResult = TEXT("Pas assez de cr\u00E9dits"); break;
	case UIkkiAircraftCondition::EBuyResult::PartlyFilled: LastResult = TEXT("Rempli selon tes cr\u00E9dits"); break;
	default: LastResult.Reset(); break;
	}
}
