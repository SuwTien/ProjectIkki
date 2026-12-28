#include "UI/Inventory/SIkkiItemBrowser.h"

#include "Core/IkkiLevelText.h"
#include "Engine/GameInstance.h"
#include "Inventory/IkkiItemCatalog.h"
#include "UI/Inventory/IkkiStatComparison.h"
#include "UI/Inventory/SIkkiItemPortrait.h"
#include "UI/Inventory/SIkkiItemSlot.h"
#include "UI/Kit/IkkiIconLibrary.h"
#include "UI/Kit/IkkiUiStyle.h"
#include "UI/Kit/SIkkiButton.h"
#include "UI/Kit/SIkkiCard.h"
#include "UI/Kit/SIkkiIcon.h"
#include "UI/Kit/SIkkiStatBars.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSpacer.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	constexpr float ItemBrowserHeight = 720.f;
	constexpr float ItemBrowserListWidth = 372.f;
	constexpr float ItemBrowserDetailWidth = 500.f;
	constexpr float ItemBrowserStatsWidth = 520.f;
	/** Place de l'image, remplie par une photo d'avion ; une icône, plus petite et moins fine, y est centrée. */
	constexpr float ItemBrowserPortraitSize = 380.f;
	constexpr float ItemBrowserIconPortraitSize = 210.f;
	constexpr float ItemBrowserRowIconSize = 60.f;
	/** Deux filtres de front. */
	constexpr float ItemBrowserFilterWidth = (ItemBrowserListWidth - IkkiUiStyle::Spacing) * 0.5f;

	TSharedRef<SWidget> MakeItemBrowserIcon(const FIkkiItemDefinition& Item)
	{
		return SNew(SIkkiIcon)
			.Size(ItemBrowserRowIconSize)
			.Color(FSlateColor(Item.Color))
			.PhotoTint(Item.Tint)
			.ShortName(SIkkiItemSlot::MakeShortName(Item.Name, Item.Letters))
			.IconName(Item.Icon);
	}

	/** « Lv10 », ou rien pour un matériau. */
	FString DescribeItemLevel(const FIkkiItemDefinition& Item)
	{
		return Item.Type == EIkkiItemType::Material ? FString() : IkkiLevelText::Make(Item.Level);
	}

	/** Sous le nom d'une pièce, les avions qui peuvent la monter ; un vaisseau porte déjà le nom de ses classes. */
	FString DescribeItemClasses(const FIkkiItemDefinition& Item)
	{
		return Item.Type == EIkkiItemType::Ship || Item.Type == EIkkiItemType::Material ? FString() : IkkiAircraftClass::DescribeClasses(Item.AircraftClasses);
	}
}

void SIkkiItemBrowser::Construct(const FArguments& InArgs)
{
	Entries = InArgs._Entries;
	GameInstance = InArgs._GameInstance;
	Bottom = InArgs._Bottom;
	IsDimmed = InArgs._IsDimmed;
	IsOwned = InArgs._IsOwned;
	MakeFooter = InArgs._MakeFooter;
	OnClicked = InArgs._OnClicked;
	Catalog = InArgs._GameInstance ? InArgs._GameInstance->GetSubsystem<UIkkiItemCatalog>() : nullptr;

	ChildSlot
	[
		SNew(SBox).HeightOverride(ItemBrowserHeight)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SBox).WidthOverride(ItemBrowserListWidth)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()[ MakeFilters() ]
					+ SVerticalBox::Slot().FillHeight(1.f)[ MakeList(InArgs._PreviewOnHover) ]
				]
			]
			+ SHorizontalBox::Slot().AutoWidth().Padding(IkkiUiStyle::PanelPadding, 0.f)
			[
				SAssignNew(DetailBox, SBox).WidthOverride(ItemBrowserDetailWidth)
			]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SBox).WidthOverride(ItemBrowserStatsWidth)
				[
					SAssignNew(StatBars, SIkkiStatBars)
				]
			]
		]
	];
}

TSharedRef<SWidget> SIkkiItemBrowser::MakeFilters()
{
	const TSharedRef<SVerticalBox> Rows = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, IkkiUiStyle::Spacing)
		[
			MakeFilterButton(TEXT("Tous"), TEXT("*"), ItemBrowserListWidth)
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
			MakeFilterButton(IkkiAircraftClass::GetName(Class), FString::Chr(Class), ItemBrowserFilterWidth)
		];
		if (!bFirstOfRow)
		{
			Row.Reset();
		}
	}
	return Rows;
}

TSharedRef<SWidget> SIkkiItemBrowser::MakeFilterButton(const FString& Label, const FString& Classes, float Width)
{
	return SNew(SIkkiButton)
		.Text(FText::FromString(Label))
		.Width(Width)
		.IsSelected_Lambda([this, Classes]() { return Filter == Classes; })
		.OnClicked(FSimpleDelegate::CreateSP(this, &SIkkiItemBrowser::SetFilter, Classes));
}

TSharedRef<SWidget> SIkkiItemBrowser::MakeList(bool bPreviewOnHover)
{
	const TSharedRef<SScrollBox> List = SNew(SScrollBox);
	for (int32 Index = 0; Index < Entries.Num(); ++Index)
	{
		const FIkkiItemDefinition* Item = FindItem(Index);
		if (!Item)
		{
			continue;
		}
		const TSharedRef<SIkkiCard> Card = SNew(SIkkiCard)
			.Icon(MakeItemBrowserIcon(*Item))
			.Name(FText::FromString(Entries[Index].Name))
			.Corner(FText::FromString(DescribeItemLevel(*Item)))
			.Bottom_Lambda([this, Index]() { return Bottom ? Bottom(Index) : FText::GetEmpty(); })
			.IsSelected_Lambda([this, Index]() { return SelectedIndex == Index; })
			.IsDimmed_Lambda([this, Index]() { return IsDimmed && IsDimmed(Index); })
			.IsOwned_Lambda([this, Index]() { return IsOwned && IsOwned(Index); })
			.Visibility_Lambda([this, Index]() { return PassesFilter(Index) ? EVisibility::Visible : EVisibility::Collapsed; })
			.OnClicked(FSimpleDelegate::CreateSP(this, &SIkkiItemBrowser::Click, Index));
		if (bPreviewOnHover)
		{
			Card->SetOnMouseEnter(FNoReplyPointerEventHandler::CreateSPLambda(this, [this, Index](const FGeometry&, const FPointerEvent&) { Show(Index); }));
			Card->SetOnMouseLeave(FSimpleNoReplyPointerEventHandler::CreateSPLambda(this, [this](const FPointerEvent&) { Show(SelectedIndex); }));
		}
		List->AddSlot().Padding(0.f, 0.f, 0.f, IkkiUiStyle::Spacing * 0.5f)[ Card ];
	}
	return List;
}

TSharedRef<SWidget> SIkkiItemBrowser::MakeDetail(int32 Index, const FIkkiItemDefinition& Item)
{
	const TSharedRef<SVerticalBox> Detail = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
		[
			SNew(STextBlock)
			.Text(FText::FromString(Entries[Index].Name + TEXT(" ") + DescribeItemLevel(Item)))
			.Font(IkkiUiStyle::HeadingFont())
			.ColorAndOpacity(IkkiUiStyle::Accent())
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
		[
			SNew(STextBlock).Text(FText::FromString(DescribeItemClasses(Item))).Font(IkkiUiStyle::SmallFont()).ColorAndOpacity(IkkiUiStyle::Text())
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
		[
			SNew(SBox).HeightOverride(ItemBrowserPortraitSize).VAlign(VAlign_Center)
			[
				SNew(SIkkiItemPortrait)
				.Size(IkkiIconLibrary::IsColored(Item.Icon) ? ItemBrowserPortraitSize : ItemBrowserIconPortraitSize)
				.Item_Lambda([this, Index]() { return FindItem(Index); })
			]
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, IkkiUiStyle::Spacing)
		[
			SNew(STextBlock).Text(FText::FromString(Item.Description)).Font(IkkiUiStyle::BodyFont()).ColorAndOpacity(IkkiUiStyle::TextDim())
			.Justification(ETextJustify::Center).AutoWrapText(true)
		]
		+ SVerticalBox::Slot().FillHeight(1.f)[ SNew(SSpacer) ];
	if (MakeFooter)
	{
		Detail->AddSlot().AutoHeight()[ MakeFooter(Index) ];
	}
	return Detail;
}

bool SIkkiItemBrowser::PassesFilter(int32 Index) const
{
	const FIkkiItemDefinition* Item = FindItem(Index);
	return Item && (Item->AircraftClasses == TEXT("*") || IkkiClassListFits(Filter, Item->AircraftClasses));
}

void SIkkiItemBrowser::SetFilter(FString Classes)
{
	Filter = Classes;
	for (int32 Index = 0; Index < Entries.Num() && !PassesFilter(SelectedIndex); ++Index)
	{
		if (PassesFilter(Index))
		{
			Select(Index);
		}
	}
}

void SIkkiItemBrowser::Click(int32 Index)
{
	if (OnClicked)
	{
		OnClicked(Index);
	}
	Select(Index);
}

void SIkkiItemBrowser::Select(int32 Index)
{
	SelectedIndex = Index;
	Show(Index);
}

void SIkkiItemBrowser::Show(int32 Index)
{
	if (const FIkkiItemDefinition* Item = FindItem(Index))
	{
		DetailBox->SetContent(MakeDetail(Index, *Item));
		StatBars->Show(IkkiStatComparison::Make(GameInstance.Get(), Item->Id));
	}
}

const FIkkiItemDefinition* SIkkiItemBrowser::FindItem(int32 Index) const
{
	return Catalog.IsValid() && Entries.IsValidIndex(Index) ? Catalog->Find(Entries[Index].ItemId) : nullptr;
}
