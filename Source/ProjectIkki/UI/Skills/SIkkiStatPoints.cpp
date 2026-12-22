#include "UI/Skills/SIkkiStatPoints.h"

#include "Data/IkkiItemDefinition.h"
#include "Engine/GameInstance.h"
#include "Inventory/IkkiInventory.h"
#include "Progression/IkkiProgression.h"
#include "Progression/IkkiProgressionRules.h"
#include "UI/Kit/IkkiUiStyle.h"
#include "UI/Kit/SIkkiButton.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	/** Largeur du bouton « + » et de la colonne des stats. */
	constexpr float StatPlusWidth = 50.f;
	constexpr float StatTextWidth = 300.f;
}

void SIkkiStatPoints::Construct(const FArguments& InArgs)
{
	GameInstance = InArgs._GameInstance;

	TSharedRef<SVerticalBox> Box = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, IkkiUiStyle::Spacing)
		[
			SNew(STextBlock)
			.Font(IkkiUiStyle::BodyFont())
			.ColorAndOpacity(IkkiUiStyle::Text())
			.Text_Lambda([this]() { return FText::FromString(DescribeLevel()); })
		];
	for (int32 Index = 0; Index < IkkiStatCount; ++Index)
	{
		Box->AddSlot().AutoHeight().Padding(0.f, 2.f)[ MakeStatRow(static_cast<EIkkiStat>(Index)) ];
	}
	// Rendre ses points : au hangar ; partout hors release, pour tester.
	const bool bCanReset = InArgs._AtHangar || !UE_BUILD_SHIPPING;
	Box->AddSlot().AutoHeight().Padding(0.f, IkkiUiStyle::Spacing, 0.f, 0.f)
	[
		bCanReset
			? StaticCastSharedRef<SWidget>(SNew(SIkkiButton)
				.Text(FText::FromString(TEXT("Rendre les points")))
				.Width(StatTextWidth)
				.OnClicked(FSimpleDelegate::CreateSP(this, &SIkkiStatPoints::ResetPoints)))
			: StaticCastSharedRef<SWidget>(SNew(STextBlock)
				.Text(FText::FromString(TEXT("Rendre les points : au hangar")))
				.Font(IkkiUiStyle::BodyFont())
				.ColorAndOpacity(IkkiUiStyle::TextDim()))
	];
	ChildSlot[ Box ];
}

TSharedRef<SWidget> SIkkiStatPoints::MakeStatRow(EIkkiStat Stat)
{
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(SBox)
			.WidthOverride(StatTextWidth)
			[
				SNew(STextBlock)
				.Font(IkkiUiStyle::BodyFont())
				.ColorAndOpacity(IkkiUiStyle::Text())
				.Text_Lambda([this, Stat]() { return FText::FromString(DescribeStat(Stat)); })
			]
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(SIkkiButton)
			.Text(FText::FromString(TEXT("+")))
			.Width(StatPlusWidth)
			.OnClicked(FSimpleDelegate::CreateSP(this, &SIkkiStatPoints::AddPoint, Stat))
		];
}

UIkkiProgression* SIkkiStatPoints::GetProgression() const
{
	return GameInstance.IsValid() ? GameInstance->GetSubsystem<UIkkiProgression>() : nullptr;
}

TCHAR SIkkiStatPoints::GetClass() const
{
	const UIkkiInventory* Inventory = GameInstance.IsValid() ? GameInstance->GetSubsystem<UIkkiInventory>() : nullptr;
	return Inventory ? Inventory->GetAircraftClass() : 0;
}

FName SIkkiStatPoints::GetArmorId() const
{
	const UIkkiInventory* Inventory = GameInstance.IsValid() ? GameInstance->GetSubsystem<UIkkiInventory>() : nullptr;
	FIkkiSlotRef ArmorSlot;
	ArmorSlot.bEquipment = true;
	ArmorSlot.Index = static_cast<int32>(EIkkiItemType::Armor);
	const FIkkiItemDefinition* Armor = Inventory ? Inventory->GetItem(ArmorSlot) : nullptr;
	return Armor ? Armor->Id : NAME_None;
}

FString SIkkiStatPoints::DescribeLevel() const
{
	const UIkkiProgression* Progression = GetProgression();
	const UIkkiProgressionRules* Rules = GameInstance.IsValid() ? GameInstance->GetSubsystem<UIkkiProgressionRules>() : nullptr;
	const TCHAR Class = GetClass();
	if (!Progression || !Rules || !IkkiAircraftClass::IsValid(Class))
	{
		return TEXT("Pas d'armure mont\u00E9e");
	}
	const int32 Level = Progression->GetLevel(Class);
	const FName ArmorId = GetArmorId();
	const FString Xp = Level >= Rules->GetMaxLevel()
		? FString(TEXT("niveau maximum"))
		: FString::Printf(TEXT("XP %d / %d"), Progression->GetXp(Class), Rules->GetXpToNext(Level));
	return FString::Printf(TEXT("%s niveau %d   (%s)\nNiveau de joueur %d\nPoints libres : %d de classe, %d de joueur"),
		*IkkiAircraftClass::GetName(Class), Level, *Xp, Progression->GetPlayerPoints(),
		Progression->GetFreeClassPoints(ArmorId, Class), Progression->GetFreePlayerPoints(ArmorId));
}

FString SIkkiStatPoints::DescribeStat(EIkkiStat Stat) const
{
	const UIkkiProgression* Progression = GetProgression();
	const UIkkiProgressionRules* Rules = GameInstance.IsValid() ? GameInstance->GetSubsystem<UIkkiProgressionRules>() : nullptr;
	if (!Progression || !Rules)
	{
		return FString();
	}
	const FIkkiStatDefinition& Definition = Rules->GetStat(Stat);
	const int32 Points = Progression->GetStatPoints(GetArmorId(), Stat);
	return FString::Printf(TEXT("%s : %d pt  (+%s %s)"), *Definition.Name, Points,
		*FString::SanitizeFloat(FMath::RoundToFloat(Rules->GetStatValue(Stat, Points) * 10.f) / 10.f, 0), *Definition.Unit);
}

void SIkkiStatPoints::AddPoint(EIkkiStat Stat) const
{
	if (UIkkiProgression* Progression = GetProgression())
	{
		Progression->AddPoint(GetArmorId(), GetClass(), Stat);
	}
}

void SIkkiStatPoints::ResetPoints() const
{
	if (UIkkiProgression* Progression = GetProgression())
	{
		Progression->ResetPoints(GetArmorId());
	}
}
