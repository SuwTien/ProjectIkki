#include "UI/Inventory/SIkkiShipBrowser.h"

#include "Core/IkkiLevelText.h"
#include "Engine/GameInstance.h"
#include "Inventory/IkkiItemCatalog.h"
#include "UI/Inventory/SIkkiShipCompareView.h"
#include "UI/Inventory/SIkkiShipPortrait.h"
#include "UI/Kit/IkkiUiStyle.h"
#include "UI/Kit/SIkkiButton.h"
#include "UI/Kit/SIkkiCard.h"
#include "UI/Town/SIkkiShopBrowser.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSpacer.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	constexpr float ShipBrowserHeight = 720.f;
	constexpr float ShipBrowserListWidth = 372.f;
	constexpr float ShipBrowserDetailWidth = 500.f;
	constexpr float ShipBrowserStatsWidth = 520.f;
	constexpr float ShipBrowserPortraitSize = 380.f;
	constexpr float ShipBrowserRowIconSize = 60.f;
	/** Deux filtres de front. */
	constexpr float ShipBrowserFilterWidth = (ShipBrowserListWidth - IkkiUiStyle::Spacing) * 0.5f;
}

void SIkkiShipBrowser::Construct(const FArguments& InArgs)
{
	Ships = InArgs._Ships;
	Bottom = InArgs._Bottom;
	MakeFooter = InArgs._MakeFooter;
	OnClicked = InArgs._OnClicked;
	Catalog = InArgs._GameInstance ? InArgs._GameInstance->GetSubsystem<UIkkiItemCatalog>() : nullptr;

	ChildSlot
	[
		SNew(SBox).HeightOverride(ShipBrowserHeight)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SBox).WidthOverride(ShipBrowserListWidth)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()[ MakeFilters() ]
					+ SVerticalBox::Slot().FillHeight(1.f)[ MakeList(InArgs._PreviewOnHover) ]
				]
			]
			+ SHorizontalBox::Slot().AutoWidth().Padding(IkkiUiStyle::PanelPadding, 0.f)
			[
				SAssignNew(DetailBox, SBox).WidthOverride(ShipBrowserDetailWidth)
			]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SBox).WidthOverride(ShipBrowserStatsWidth)
				[
					SAssignNew(CompareView, SIkkiShipCompareView).GameInstance(InArgs._GameInstance)
				]
			]
		]
	];
}

TSharedRef<SWidget> SIkkiShipBrowser::MakeFilters()
{
	const TSharedRef<SVerticalBox> Rows = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, IkkiUiStyle::Spacing)
		[
			MakeFilterButton(TEXT("Tous"), TEXT("*"), ShipBrowserListWidth)
		];
	TSharedPtr<SHorizontalBox> Row;
	for (const TCHAR Class : IkkiAircraftClass::All)
	{
		const bool bFirstOfRow = !Row.IsValid();
		if (bFirstOfRow)
		{
			Rows->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, IkkiUiStyle::Spacing)[ SAssignNew(Row, SHorizontalBox) ];
		}
		Row->AddSlot().AutoWidth().Padding(bFirstOfRow ? 0.f : IkkiUiStyle::Spacing, 0.f, 0.f, 0.f)
		[
			MakeFilterButton(IkkiAircraftClass::GetName(Class), FString::Chr(Class), ShipBrowserFilterWidth)
		];
		if (!bFirstOfRow)
		{
			Row.Reset();
		}
	}
	return Rows;
}

TSharedRef<SWidget> SIkkiShipBrowser::MakeFilterButton(const FString& Label, const FString& Classes, float Width)
{
	return SNew(SIkkiButton)
		.Text(FText::FromString(Label))
		.Width(Width)
		.IsSelected_Lambda([this, Classes]() { return Filter == Classes; })
		.OnClicked(FSimpleDelegate::CreateSP(this, &SIkkiShipBrowser::SetFilter, Classes));
}

TSharedRef<SWidget> SIkkiShipBrowser::MakeList(bool bPreviewOnHover)
{
	const TSharedRef<SScrollBox> List = SNew(SScrollBox);
	for (int32 Index = 0; Index < Ships.Num(); ++Index)
	{
		const FIkkiItemDefinition* Ship = FindShip(Index);
		if (!Ship)
		{
			continue;
		}
		const TSharedRef<SIkkiCard> Card = SNew(SIkkiCard)
			.Row(true)
			.Icon(SIkkiShopBrowser::MakeItemIcon(*Ship, ShipBrowserRowIconSize))
			.Name(FText::FromString(Ships[Index].Name))
			.Corner(FText::FromString(IkkiLevelText::Make(Ship->Level)))
			.Bottom_Lambda([this, Index]() { return Bottom ? Bottom(Index) : FText::GetEmpty(); })
			.IsSelected_Lambda([this, Index]() { return SelectedIndex == Index; })
			.IsDimmed(Ships[Index].bDimmed)
			.Visibility_Lambda([this, Index]() { return PassesFilter(Index) ? EVisibility::Visible : EVisibility::Collapsed; })
			.OnClicked(FSimpleDelegate::CreateSP(this, &SIkkiShipBrowser::Click, Index));
		if (bPreviewOnHover)
		{
			Card->SetOnMouseEnter(FNoReplyPointerEventHandler::CreateSPLambda(this, [this, Index](const FGeometry&, const FPointerEvent&) { Show(Index); }));
			Card->SetOnMouseLeave(FSimpleNoReplyPointerEventHandler::CreateSPLambda(this, [this](const FPointerEvent&) { Show(SelectedIndex); }));
		}
		List->AddSlot().Padding(0.f, 0.f, 0.f, IkkiUiStyle::Spacing * 0.5f)[ Card ];
	}
	return List;
}

TSharedRef<SWidget> SIkkiShipBrowser::MakeDetail(int32 Index, const FIkkiItemDefinition& Ship)
{
	const TSharedRef<SVerticalBox> Detail = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
		[
			SNew(STextBlock)
			.Text(FText::FromString(FString::Printf(TEXT("%s %s"), *Ships[Index].Name, *IkkiLevelText::Make(Ship.Level))))
			.Font(IkkiUiStyle::HeadingFont())
			.ColorAndOpacity(IkkiUiStyle::Accent())
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
		[
			SNew(SIkkiShipPortrait).Size(ShipBrowserPortraitSize).Ship_Lambda([this, Index]() { return FindShip(Index); })
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, IkkiUiStyle::Spacing)
		[
			SNew(STextBlock).Text(FText::FromString(Ship.Description)).Font(IkkiUiStyle::BodyFont()).ColorAndOpacity(IkkiUiStyle::TextDim())
			.Justification(ETextJustify::Center).AutoWrapText(true)
		]
		+ SVerticalBox::Slot().FillHeight(1.f)[ SNew(SSpacer) ];
	if (MakeFooter)
	{
		Detail->AddSlot().AutoHeight()[ MakeFooter(Index) ];
	}
	return Detail;
}

bool SIkkiShipBrowser::PassesFilter(int32 Index) const
{
	const FIkkiItemDefinition* Ship = FindShip(Index);
	return Ship && IkkiClassListFits(Filter, Ship->AircraftClasses);
}

void SIkkiShipBrowser::SetFilter(FString Classes)
{
	Filter = Classes;
	for (int32 Index = 0; Index < Ships.Num() && !PassesFilter(SelectedIndex); ++Index)
	{
		if (PassesFilter(Index))
		{
			Select(Index);
		}
	}
}

void SIkkiShipBrowser::Click(int32 Index)
{
	if (OnClicked)
	{
		OnClicked(Index);
	}
	Select(Index);
}

void SIkkiShipBrowser::Select(int32 Index)
{
	SelectedIndex = Index;
	Show(Index);
}

void SIkkiShipBrowser::Show(int32 Index)
{
	if (const FIkkiItemDefinition* Ship = FindShip(Index))
	{
		DetailBox->SetContent(MakeDetail(Index, *Ship));
		CompareView->Show(Ship->Id);
	}
}

const FIkkiItemDefinition* SIkkiShipBrowser::FindShip(int32 Index) const
{
	return Catalog.IsValid() && Ships.IsValidIndex(Index) ? Catalog->Find(Ships[Index].ShipId) : nullptr;
}
