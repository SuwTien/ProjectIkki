#include "UI/Inventory/SIkkiItemBrowser.h"

#include "Core/IkkiLevelText.h"
#include "Data/IkkiItemDefinition.h"
#include "Data/IkkiSkillDefinition.h"
#include "Engine/GameInstance.h"
#include "Inventory/IkkiInventory.h"
#include "UI/Inventory/IkkiItemInfo.h"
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
#include "Widgets/SNullWidget.h"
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
	constexpr float ItemBrowserSmallPortraitSize = 150.f;
	constexpr float ItemBrowserRowIconSize = 60.f;
	/** Deux filtres de front. */
	constexpr float ItemBrowserFilterWidth = (ItemBrowserListWidth - IkkiUiStyle::Spacing) * 0.5f;

	TSharedRef<SWidget> MakeItemBrowserIcon(const FIkkiBrowserEntry& Entry)
	{
		return SNew(SIkkiIcon)
			.Size(ItemBrowserRowIconSize)
			.Color(FSlateColor(Entry.Color))
			.PhotoTint(Entry.Tint)
			.ShortName(SIkkiItemSlot::MakeShortName(Entry.Name, Entry.Letters))
			.IconName(Entry.Icon);
	}
}

FIkkiBrowserEntry FIkkiBrowserEntry::FromItem(const FIkkiItemDefinition& Item, const FString& Name)
{
	const bool bMaterial = Item.Type == EIkkiItemType::Material;
	FIkkiBrowserEntry Entry;
	Entry.Id = Item.Id;
	Entry.Name = Name;
	Entry.Level = bMaterial ? FString() : IkkiLevelText::Make(Item.Level);
	Entry.Classes = Item.AircraftClasses;
	// Un vaisseau porte déjà le nom de ses classes.
	Entry.Subtitle = bMaterial || Item.Type == EIkkiItemType::Ship ? FString() : IkkiAircraftClass::DescribeClasses(Item.AircraftClasses);
	Entry.Description = Item.Description;
	Entry.Icon = Item.Icon;
	Entry.Letters = Item.Letters;
	Entry.Color = Item.Color;
	Entry.Tint = Item.Tint;
	return Entry;
}

FIkkiBrowserEntry FIkkiBrowserEntry::FromSkill(const FIkkiSkillDefinition& Skill)
{
	FIkkiBrowserEntry Entry;
	Entry.Id = Skill.Id;
	Entry.Name = Skill.Name;
	Entry.Level = IkkiLevelText::Make(Skill.Rank);
	Entry.Classes = Skill.AircraftClasses;
	Entry.Subtitle = IkkiAircraftClass::DescribeClasses(Skill.AircraftClasses);
	Entry.Description = Skill.Description;
	Entry.Icon = Skill.Icon;
	Entry.Letters = Skill.Letters;
	Entry.Color = Skill.Color;
	return Entry;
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
	MakeStats = InArgs._MakeStats;
	bPreviewOnHover = InArgs._PreviewOnHover;
	bSmallPortrait = InArgs._SmallPortrait;
	bCommonApart = InArgs._CommonApart;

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
					+ SVerticalBox::Slot().FillHeight(1.f)[ SAssignNew(ListBox, SScrollBox) ]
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
	FillList();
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

void SIkkiItemBrowser::FillList()
{
	ListBox->ClearChildren();
	for (int32 Index = 0; Index < Entries.Num(); ++Index)
	{
		if (Entries[Index].Id.IsNone())
		{
			continue;
		}
		const TSharedRef<SIkkiCard> Card = SNew(SIkkiCard)
			.Icon(MakeItemBrowserIcon(Entries[Index]))
			.Name(FText::FromString(Entries[Index].Name))
			.Corner(FText::FromString(Entries[Index].Level))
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
		else if (GameInstance.IsValid())
		{
			// La fiche au survol, comme dans l'inventaire (rien pour une compétence, qui n'est pas un objet).
			Card->SetToolTip(IkkiItemInfo::MakeToolTip(Entries[Index].Id, GameInstance->GetSubsystem<UIkkiInventory>(), Entries[Index].Bonuses));
		}
		ListBox->AddSlot().Padding(0.f, 0.f, 0.f, IkkiUiStyle::Spacing * 0.5f)[ Card ];
	}
}

TSharedRef<SWidget> SIkkiItemBrowser::MakeDetail(int32 Index)
{
	const FIkkiBrowserEntry& Entry = Entries[Index];
	const float PlaceSize = bSmallPortrait ? ItemBrowserSmallPortraitSize : ItemBrowserPortraitSize;
	const TSharedRef<SVerticalBox> Detail = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
		[
			SNew(STextBlock)
			.Text(FText::FromString(Entry.Name + TEXT(" ") + Entry.Level))
			.Font(IkkiUiStyle::HeadingFont())
			.ColorAndOpacity(IkkiUiStyle::Accent())
			.Justification(ETextJustify::Center).AutoWrapText(true)
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
		[
			SNew(STextBlock).Text(FText::FromString(Entry.Subtitle)).Font(IkkiUiStyle::SmallFont()).ColorAndOpacity(IkkiUiStyle::Text())
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
		[
			SNew(SBox).HeightOverride(PlaceSize).VAlign(VAlign_Center)
			[
				SNew(SIkkiItemPortrait)
				.Size(IkkiIconLibrary::IsColored(Entry.Icon) ? PlaceSize : FMath::Min(PlaceSize, ItemBrowserIconPortraitSize))
				.IconName(Entry.Icon)
				.Color(Entry.Color)
				.PhotoTint(Entry.Tint)
			]
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, IkkiUiStyle::Spacing)
		[
			SNew(STextBlock).Text(FText::FromString(Entry.Description)).Font(IkkiUiStyle::BodyFont()).ColorAndOpacity(IkkiUiStyle::TextDim())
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
	if (!Entries.IsValidIndex(Index) || Entries[Index].Id.IsNone())
	{
		return false;
	}
	const bool bCommon = Entries[Index].Classes == TEXT("*");
	if (bCommonApart && (bCommon || Filter == TEXT("*")))
	{
		return bCommon && Filter == TEXT("*");
	}
	return bCommon || IkkiClassListFits(Filter, Entries[Index].Classes);
}

void SIkkiItemBrowser::SetFilter(FString Classes)
{
	Filter = Classes;
	if (!PassesFilter(SelectedIndex))
	{
		SelectFirst();
	}
}

void SIkkiItemBrowser::SelectFirst()
{
	for (int32 Index = 0; Index < Entries.Num(); ++Index)
	{
		if (PassesFilter(Index))
		{
			Select(Index);
			return;
		}
	}
	SelectedIndex = INDEX_NONE;
	DetailBox->SetContent(SNullWidget::NullWidget);
	StatBars->Show(FIkkiStatBarSheet());
}

void SIkkiItemBrowser::SetEntries(const TArray<FIkkiBrowserEntry>& InEntries)
{
	const FName SelectedId = Entries.IsValidIndex(SelectedIndex) ? Entries[SelectedIndex].Id : NAME_None;
	Entries = InEntries;
	FillList();
	SelectedIndex = Entries.IndexOfByPredicate([SelectedId](const FIkkiBrowserEntry& Entry) { return !SelectedId.IsNone() && Entry.Id == SelectedId; });
	if (PassesFilter(SelectedIndex))
	{
		Show(SelectedIndex);
	}
	else
	{
		SelectFirst();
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
	if (Entries.IsValidIndex(Index) && !Entries[Index].Id.IsNone())
	{
		DetailBox->SetContent(MakeDetail(Index));
		StatBars->Show(MakeStats ? MakeStats(Index) : IkkiStatComparison::Make(GameInstance.Get(), Entries[Index].Id));
	}
}
