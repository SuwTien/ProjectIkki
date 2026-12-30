#include "UI/Skills/SIkkiTestButtons.h"

#include "Engine/GameInstance.h"
#include "Inventory/IkkiAffixCards.h"
#include "Inventory/IkkiInventory.h"
#include "Mastery/IkkiMasteries.h"
#include "Progression/IkkiProgression.h"
#include "Progression/IkkiProgressionRules.h"
#include "UI/Kit/IkkiUiStyle.h"
#include "UI/Kit/SIkkiButton.h"
#include "Widgets/SBoxPanel.h"

namespace
{
	constexpr int32 TestLevels = 10;
	constexpr int32 TestCredits = 50000;
	constexpr int32 TestCards = 10;
	constexpr int32 TestMasteryLevels = 10;
	constexpr float TestButtonWidth = 240.f;
}

void SIkkiTestButtons::Construct(const FArguments& InArgs)
{
	GameInstance = InArgs._GameInstance;
	ChildSlot
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, IkkiUiStyle::Spacing)
		[
			SNew(SIkkiButton)
			.Text(FText::FromString(FString::Printf(TEXT("Test : +%d niveaux"), TestLevels)))
			.Width(TestButtonWidth)
			.OnClicked(FSimpleDelegate::CreateSP(this, &SIkkiTestButtons::GainLevels))
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SIkkiButton)
			.Text(FText::FromString(FString::Printf(TEXT("Test : +%d cr\u00E9dits"), TestCredits)))
			.Width(TestButtonWidth)
			.OnClicked(FSimpleDelegate::CreateSP(this, &SIkkiTestButtons::GainCredits))
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, IkkiUiStyle::Spacing, 0.f, 0.f)
		[
			SNew(SIkkiButton)
			.Text(FText::FromString(FString::Printf(TEXT("Test : +%d cartes"), TestCards * 2)))
			.Width(TestButtonWidth)
			.OnClicked(FSimpleDelegate::CreateSP(this, &SIkkiTestButtons::GainCards))
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, IkkiUiStyle::Spacing, 0.f, 0.f)
		[
			SNew(SIkkiButton)
			.Text(FText::FromString(FString::Printf(TEXT("Test : +%d ma\u00EEtrises"), TestMasteryLevels)))
			.Width(TestButtonWidth)
			.OnClicked(FSimpleDelegate::CreateSP(this, &SIkkiTestButtons::GainMasteries))
		]
	];
}

void SIkkiTestButtons::GainLevels()
{
	UIkkiProgression* Progression = GameInstance.IsValid() ? GameInstance->GetSubsystem<UIkkiProgression>() : nullptr;
	const UIkkiProgressionRules* Rules = GameInstance.IsValid() ? GameInstance->GetSubsystem<UIkkiProgressionRules>() : nullptr;
	if (!Progression || !Rules)
	{
		return;
	}
	const int32 Target = FMath::Min(Progression->GetLevel() + TestLevels, Rules->GetMaxLevel());
	int32 Missing = -Progression->GetXp();
	for (int32 Level = Progression->GetLevel(); Level < Target; ++Level)
	{
		Missing += Rules->GetXpToNext(Level);
	}
	Progression->AddXp(Missing);
}

void SIkkiTestButtons::GainCredits()
{
	if (UIkkiInventory* Inventory = GameInstance.IsValid() ? GameInstance->GetSubsystem<UIkkiInventory>() : nullptr)
	{
		Inventory->AddCredits(TestCredits);
	}
}

void SIkkiTestButtons::GainCards()
{
	if (UIkkiInventory* Inventory = GameInstance.IsValid() ? GameInstance->GetSubsystem<UIkkiInventory>() : nullptr)
	{
		Inventory->AddItem(IkkiAffixCards::GetCardId(true), TestCards);
		Inventory->AddItem(IkkiAffixCards::GetCardId(false), TestCards);
	}
}

void SIkkiTestButtons::GainMasteries()
{
	if (UIkkiMasteries* Masteries = GameInstance.IsValid() ? GameInstance->GetSubsystem<UIkkiMasteries>() : nullptr)
	{
		Masteries->AddLevels(TestMasteryLevels);
	}
}
