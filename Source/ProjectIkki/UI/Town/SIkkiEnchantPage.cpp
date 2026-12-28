#include "UI/Town/SIkkiEnchantPage.h"

#include "Core/IkkiNumberText.h"
#include "Data/IkkiTownShop.h"
#include "Engine/GameInstance.h"
#include "Inventory/IkkiAffixCards.h"
#include "Inventory/IkkiEnchanting.h"
#include "Inventory/IkkiEnchantRules.h"
#include "Inventory/IkkiItemBonusMath.h"
#include "Progression/IkkiProgressionRules.h"
#include "UI/Kit/IkkiUiStyle.h"
#include "UI/Kit/SIkkiButton.h"
#include "UI/Kit/SIkkiConfirm.h"
#include "UI/Town/IkkiShopWidgets.h"
#include "UI/Town/SIkkiShopFrame.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SNullWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	/** Deux stats de front sous l'image. */
	constexpr float EnchantStatButtonWidth = 244.f;

	/** Message d'un essai impossible. */
	const TCHAR* DescribeEnchantProblem(IkkiEnchanting::EResult Result)
	{
		switch (Result)
		{
		case IkkiEnchanting::EResult::MissingIngredients: return TEXT("Il manque des mat\u00E9riaux");
		case IkkiEnchanting::EResult::NotEnoughCredits: return TEXT("Pas assez de cr\u00E9dits");
		case IkkiEnchanting::EResult::MaxLevel: return TEXT("Enchantement au maximum");
		default: return TEXT("Cette stat ne s'enchante pas ici");
		}
	}
}

void SIkkiEnchantPage::Construct(const FArguments& InArgs)
{
	Inventory = InArgs._Inventory;
	if (!Inventory.IsValid())
	{
		return;
	}
	ChildSlot
	[
		SNew(SOverlay)
		+ SOverlay::Slot()
		[
			SNew(SIkkiShopFrame)
			.Shop(InArgs._Shop)
			.Inventory(InArgs._Inventory)
			.Centered(true)
			.Status_Lambda([this]() { return FText::FromString(LastResult); })
			.OnClose(InArgs._OnClose)
			[
				SAssignNew(Browser, SIkkiItemBrowser)
				.GameInstance(InArgs._Inventory->GetGameInstance())
				.Entries(ReadEntries())
				.SmallPortrait(true)
				.MakeStats([this](int32 Index) { return MakeStats(Index); })
				.Bottom([this](int32 Index)
				{
					return FText::FromString(Slots.IsValidIndex(Index) && Slots[Index].IsEquipment() ? TEXT("Sur ton avion") : TEXT("Dans ton sac"));
				})
				.MakeFooter([this](int32 Index) { return MakeFooter(Index); })
			]
		]
		+ SOverlay::Slot()
		[
			// Voile sombre : rien à cliquer derrière la question.
			SAssignNew(ConfirmBox, SBorder)
			.BorderImage(IkkiUiStyle::SolidBrush())
			.BorderBackgroundColor(FLinearColor(0.f, 0.f, 0.f, 0.6f))
			.HAlign(HAlign_Center)
			.VAlign(VAlign_Center)
			.Visibility(EVisibility::Collapsed)
		]
	];
	Browser->Select(0);
}

TArray<FIkkiBrowserEntry> SIkkiEnchantPage::ReadEntries()
{
	TArray<FIkkiBrowserEntry> Entries;
	Slots.Reset();
	auto AddSlot = [this, &Entries](const FIkkiSlotRef& Slot)
	{
		const FIkkiItemDefinition* Item = Inventory->GetItem(Slot);
		if (Item && Item->Type != EIkkiItemType::Material)
		{
			Entries.Add(FIkkiBrowserEntry::FromItem(*Item, DescribePart(Slot)));
			Slots.Add(Slot);
		}
	};
	// Le vaisseau d'abord, puis ses pièces, puis le sac.
	constexpr int32 ShipIndex = static_cast<int32>(EIkkiItemType::Ship);
	AddSlot({ EIkkiSlotPlace::Equipment, ShipIndex });
	for (int32 Type = 0; Type < IkkiEquipmentSlotCount; ++Type)
	{
		if (Type != ShipIndex)
		{
			AddSlot({ EIkkiSlotPlace::Equipment, Type });
		}
	}
	for (int32 Index = 0; Index < UIkkiInventory::BagSize; ++Index)
	{
		AddSlot({ EIkkiSlotPlace::Bag, Index });
	}
	return Entries;
}

FIkkiStatBarSheet SIkkiEnchantPage::MakeStats(int32 Index) const
{
	FIkkiStatBarSheet Sheet;
	const FIkkiItemDefinition* Item = Inventory.IsValid() && Slots.IsValidIndex(Index) ? Inventory->GetItem(Slots[Index]) : nullptr;
	if (!Item)
	{
		return Sheet;
	}
	const UGameInstance& GameInstance = *Inventory->GetGameInstance();
	const UIkkiProgressionRules& Names = *GameInstance.GetSubsystem<UIkkiProgressionRules>();
	const FIkkiItemBonuses Bonuses = Inventory->GetInstance(Slots[Index]).Bonuses;
	const FIkkiBonusTotals Totals = IkkiItemBonusMath::Sum(GameInstance, *Item, Bonuses);

	Sheet.Title = TEXT("Bonus de cette pi\u00E8ce");
	Sheet.Caption = TEXT("Tout s'additionne : pr\u00E9fixe, suffixe et enchantements");
	Sheet.ValueTitle = TEXT("Total");
	Sheet.ExtraTitle = TEXT("Par niveau");
	for (const FIkkiEnchantChoice& Choice : GameInstance.GetSubsystem<UIkkiEnchantRules>()->GetChoices(Item->Type))
	{
		FIkkiStatBar& Bar = Sheet.Bars.AddDefaulted_GetRef();
		Bar.Name = IkkiBonusStats::GetName(Choice.Stat, Names);
		Bar.Text = IkkiBonusStats::MakeValueText(Choice.Stat, Totals.Get(Choice.Stat), Names);
		Bar.bIsBonus = Totals.Get(Choice.Stat) > 0.f;
		Bar.Extra = IkkiBonusStats::MakeValueText(Choice.Stat, Choice.GetGain(Item->Level), Names);
	}
	bool bFirst = true;
	for (const FIkkiBonusLine& Line : IkkiItemBonusMath::MakeLines(GameInstance, *Item, Bonuses))
	{
		FIkkiStatBar& Bar = Sheet.Bars.AddDefaulted_GetRef();
		Bar.Name = Line.Name;
		Bar.Text = Line.Value;
		Bar.bIsBonus = true;
		Bar.Group = bFirst ? FString(TEXT("D'o\u00F9 ils viennent")) : FString();
		bFirst = false;
	}
	return Sheet;
}

TSharedRef<SWidget> SIkkiEnchantPage::MakeStatButtons(EIkkiItemType Type)
{
	const TSharedRef<SVerticalBox> Rows = SNew(SVerticalBox);
	const UGameInstance* GameInstance = Inventory->GetGameInstance();
	const TArray<FIkkiEnchantChoice>& Choices = GameInstance->GetSubsystem<UIkkiEnchantRules>()->GetChoices(Type);
	// La stat choisie reste d'une pièce à l'autre, si elle y existe.
	if (!Choices.IsEmpty() && !Choices.ContainsByPredicate([this](const FIkkiEnchantChoice& Choice) { return Choice.Stat == ChosenStat; }))
	{
		ChosenStat = Choices[0].Stat;
	}
	TSharedPtr<SHorizontalBox> Row;
	for (int32 Index = 0; Index < Choices.Num(); ++Index)
	{
		const bool bFirstOfRow = Index % 2 == 0;
		if (bFirstOfRow)
		{
			Rows->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, IkkiUiStyle::Spacing * 0.5f)[ SAssignNew(Row, SHorizontalBox) ];
		}
		const EIkkiBonusStat Stat = Choices[Index].Stat;
		Row->AddSlot().AutoWidth().Padding(bFirstOfRow ? 0.f : IkkiUiStyle::Spacing, 0.f, 0.f, 0.f)
		[
			SNew(SIkkiButton)
			.Text(FText::FromString(IkkiBonusStats::GetName(Stat, *GameInstance->GetSubsystem<UIkkiProgressionRules>())))
			.Width(EnchantStatButtonWidth)
			.IsSelected_Lambda([this, Stat]() { return ChosenStat == Stat; })
			.OnClicked(FSimpleDelegate::CreateSPLambda(this, [this, Stat]() { ChosenStat = Stat; }))
		];
	}
	return Rows;
}

TSharedRef<SWidget> SIkkiEnchantPage::MakeCardButtons(int32 Index)
{
	auto MakeButton = [this, Index](const TCHAR* Label, bool bPrefix)
	{
		return SNew(SIkkiButton)
			.Text(FText::FromString(FString::Printf(TEXT("%s (%d)"), Label, Inventory->CountOf(IkkiAffixCards::GetCardId(bPrefix)))))
			.Width(EnchantStatButtonWidth)
			.OnClicked(FSimpleDelegate::CreateSP(this, &SIkkiEnchantPage::AskUseCard, Index, bPrefix));
	};
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth()[ MakeButton(TEXT("Carte de pr\u00E9fixe"), true) ]
		+ SHorizontalBox::Slot().AutoWidth().Padding(IkkiUiStyle::Spacing, 0.f, 0.f, 0.f)[ MakeButton(TEXT("Carte de suffixe"), false) ];
}

TSharedRef<SWidget> SIkkiEnchantPage::MakeFooter(int32 Index)
{
	const TSharedRef<SVerticalBox> Lines = SNew(SVerticalBox);
	const FIkkiItemDefinition* Item = Inventory.IsValid() && Slots.IsValidIndex(Index) ? Inventory->GetItem(Slots[Index]) : nullptr;
	if (!Item)
	{
		return Lines;
	}
	const int32 NextLevel = Inventory->GetInstance(Slots[Index]).Bonuses.Enchants.Num() + 1;
	const FIkkiEnchantLevel* Next = Inventory->GetGameInstance()->GetSubsystem<UIkkiEnchantRules>()->GetLevel(NextLevel);
	if (!Next)
	{
		Lines->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, IkkiUiStyle::Spacing)[ MakeCardButtons(Index) ];
		Lines->AddSlot().AutoHeight().HAlign(HAlign_Center)
		[
			SNew(STextBlock).Text(FText::FromString(TEXT("Enchantement au maximum"))).Font(IkkiUiStyle::HeadingFont()).ColorAndOpacity(IkkiUiStyle::Gain())
		];
		return Lines;
	}
	const FString Risk = Next->LevelsLost > 0 ? FString::Printf(TEXT(" (rat\u00E9 : -%d)"), Next->LevelsLost) : FString();
	Lines->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, IkkiUiStyle::Spacing)[ MakeCardButtons(Index) ];
	Lines->AddSlot().AutoHeight()[ MakeStatButtons(Item->Type) ];
	Lines->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 4.f)
	[
		IkkiShopWidgets::MakeLine(FText::FromString(FString::Printf(TEXT("Chances de r\u00E9ussir le +%d"), NextLevel)),
			FText::FromString(IkkiNumberText::Make(Next->Chance) + TEXT(" %") + Risk))
	];
	Lines->AddSlot().AutoHeight()[ IkkiShopWidgets::MakeIngredients(Next->Cost, Inventory.Get()) ];
	Lines->AddSlot().AutoHeight().Padding(0.f, IkkiUiStyle::Spacing * 0.5f, 0.f, 0.f)
	[
		IkkiShopWidgets::MakeAction(IkkiShopWidgets::MakePrice(Next->Cost.Credits), TEXT("Enchanter"),
			FSimpleDelegate::CreateSP(this, &SIkkiEnchantPage::Enchant, Index))
	];
	return Lines;
}

void SIkkiEnchantPage::Enchant(int32 Index)
{
	if (!Inventory.IsValid() || !Slots.IsValidIndex(Index))
	{
		return;
	}
	const FIkkiSlotRef Slot = Slots[Index];
	const int32 LevelBefore = Inventory->GetInstance(Slot).Bonuses.Enchants.Num();
	const IkkiEnchanting::EResult Result = IkkiEnchanting::Enchant(*Inventory, Slot, ChosenStat);
	if (Result != IkkiEnchanting::EResult::Success && Result != IkkiEnchanting::EResult::Failed)
	{
		LastResult = DescribeEnchantProblem(Result);
		return;
	}
	const int32 Lost = LevelBefore - Inventory->GetInstance(Slot).Bonuses.Enchants.Num();
	Refresh(Index);
	LastResult = Result == IkkiEnchanting::EResult::Success ? TEXT("R\u00E9ussi : ") + DescribePart(Slot)
		: Lost > 0 ? FString::Printf(TEXT("Rat\u00E9 : %d niveau(x) perdu(s)"), Lost)
		: FString(TEXT("Rat\u00E9 : la pi\u00E8ce n'a rien perdu"));
}

void SIkkiEnchantPage::AskUseCard(int32 Index, bool bPrefix)
{
	if (!Inventory.IsValid() || !Slots.IsValidIndex(Index))
	{
		return;
	}
	const FIkkiItemBonuses Bonuses = Inventory->GetInstance(Slots[Index]).Bonuses;
	const bool bReplaces = !(bPrefix ? Bonuses.Prefix : Bonuses.Suffix).IsNone();
	if (!bReplaces || Inventory->CountOf(IkkiAffixCards::GetCardId(bPrefix)) == 0)
	{
		UseCard(Index, bPrefix);
		return;
	}
	const TCHAR* Kind = bPrefix ? TEXT("pr\u00E9fixe") : TEXT("suffixe");
	ConfirmBox->SetContent(
		SNew(SIkkiConfirm)
		.Title(FText::FromString(FString::Printf(TEXT("REMPLACER LE %s ?"), *FString(Kind).ToUpper())))
		.Message(FText::FromString(FString::Printf(TEXT("%s\nSon %s sera effac\u00E9, et le nouveau est tir\u00E9 au hasard."), *DescribePart(Slots[Index]), Kind)))
		.ConfirmText(FText::FromString(TEXT("Remplacer")))
		.OnConfirm(FSimpleDelegate::CreateSP(this, &SIkkiEnchantPage::UseCard, Index, bPrefix))
		.OnCancel(FSimpleDelegate::CreateSP(this, &SIkkiEnchantPage::CloseConfirm)));
	ConfirmBox->SetVisibility(EVisibility::Visible);
}

void SIkkiEnchantPage::CloseConfirm()
{
	ConfirmBox->SetVisibility(EVisibility::Collapsed);
	ConfirmBox->SetContent(SNullWidget::NullWidget);
}

void SIkkiEnchantPage::UseCard(int32 Index, bool bPrefix)
{
	CloseConfirm();
	if (!Inventory.IsValid() || !Slots.IsValidIndex(Index))
	{
		return;
	}
	const FIkkiSlotRef Slot = Slots[Index];
	switch (IkkiAffixCards::Use(*Inventory, Slot, bPrefix))
	{
	case IkkiAffixCards::EResult::Applied:
		Refresh(Index);
		LastResult = TEXT("Carte utilis\u00E9e : ") + DescribePart(Slot);
		break;
	case IkkiAffixCards::EResult::NoCard:
		LastResult = TEXT("Tu n'as pas cette carte : elle se trouve en d\u00E9truisant des ennemis");
		break;
	default:
		LastResult = TEXT("Cette carte ne va pas sur cette pi\u00E8ce");
		break;
	}
}

FString SIkkiEnchantPage::DescribePart(const FIkkiSlotRef& Slot) const
{
	const FIkkiItemDefinition* Item = Inventory->GetItem(Slot);
	return Item ? IkkiItemBonusMath::MakeName(Inventory->GetGameInstance(), *Item, Inventory->GetInstance(Slot).Bonuses) : FString();
}

void SIkkiEnchantPage::Refresh(int32 Index)
{
	Browser->SetEntries(ReadEntries());
	Browser->Select(Index);
}
