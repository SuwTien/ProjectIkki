#include "UI/Skills/SIkkiStatPoints.h"

#include "Core/IkkiLevelText.h"
#include "Data/IkkiItemDefinition.h"
#include "Engine/GameInstance.h"
#include "Inventory/IkkiInventory.h"
#include "Inventory/IkkiItemCatalog.h"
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
	constexpr float StatTextWidth = 380.f;
}

void SIkkiStatPoints::Construct(const FArguments& InArgs)
{
	GameInstance = InArgs._GameInstance;
	// Reprendre un point : au hangar ; partout hors release, pour tester.
	bCanRefund = InArgs._AtHangar || !UE_BUILD_SHIPPING;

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
	// Restat : enfoncé, les « − » marchent ; relâché, impossible de payer par erreur.
	if (bCanRefund)
	{
		Box->AddSlot().AutoHeight().Padding(0.f, IkkiUiStyle::Spacing, 0.f, 0.f)
		[
			SNew(SIkkiButton)
			.Text(FText::FromString(TEXT("Restat")))
			.Width(StatPlusWidth * 3.f)
			.IsSelected_Lambda([this]() { return bRestatMode; })
			.OnClicked(FSimpleDelegate::CreateLambda([this]() { bRestatMode = !bRestatMode; Feedback.Reset(); }))
		];
	}
	// Prix du prochain point repris, et dernier refus.
	Box->AddSlot().AutoHeight().Padding(0.f, IkkiUiStyle::Spacing, 0.f, 0.f)
	[
		SNew(STextBlock)
		.Font(IkkiUiStyle::BodyFont())
		.ColorAndOpacity(IkkiUiStyle::TextDim())
		.Text_Lambda([this]() { return FText::FromString(DescribeRefund()); })
	];
	ChildSlot[ Box ];
}

TSharedRef<SWidget> SIkkiStatPoints::MakeStatRow(EIkkiStat Stat)
{
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, IkkiUiStyle::Spacing, 0.f)
		[
			SNew(SBox)
			.Visibility(bCanRefund ? EVisibility::Visible : EVisibility::Hidden)
			[
				SNew(SIkkiButton)
				.IsEnabled_Lambda([this]() { return bRestatMode; })
				.Text(FText::FromString(TEXT("-")))
				.Width(StatPlusWidth)
				.OnClicked(FSimpleDelegate::CreateSP(this, &SIkkiStatPoints::RefundPoint, Stat))
			]
		]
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
	ArmorSlot.Place = EIkkiSlotPlace::Equipment;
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
	return FString::Printf(TEXT("%s %s   (%s)\nPoints \u00E0 placer : %d"),
		*IkkiAircraftClass::GetName(Class), *IkkiLevelText::Make(Level), *Xp, Progression->GetFreePoints(ArmorId, Class));
}

FString SIkkiStatPoints::DescribeStat(EIkkiStat Stat) const
{
	const UIkkiProgression* Progression = GetProgression();
	const UIkkiProgressionRules* Rules = GameInstance.IsValid() ? GameInstance->GetSubsystem<UIkkiProgressionRules>() : nullptr;
	if (!Progression || !Rules)
	{
		return FString();
	}
	const TCHAR Class = GetClass();
	const FIkkiStatDefinition& Definition = Rules->GetStat(Class, Stat);
	const int32 Points = Progression->GetStatPoints(GetArmorId(), Stat);
	return FString::Printf(TEXT("%s : %d pt  (%s %s, max %s)"), *Definition.Name, Points,
		*FString::SanitizeFloat(FMath::RoundToFloat(Rules->GetStatValue(Class, Stat, Points) * 10.f) / 10.f, 0), *Definition.Unit,
		*FString::SanitizeFloat(Definition.ValueAtMax, 0));
}

FString SIkkiStatPoints::DescribeRefund() const
{
	const UIkkiProgression* Progression = GetProgression();
	if (!Progression)
	{
		return FString();
	}
	if (!bCanRefund)
	{
		return TEXT("Reprendre un point : au hangar");
	}
	const FIkkiRefundCost Cost = Progression->GetNextRefundCost(GetArmorId());
	FString Price = FString::Printf(TEXT("%d cr\u00E9dits"), Cost.Quantity);
	if (!Cost.ItemId.IsNone())
	{
		const UIkkiItemCatalog* Catalog = GameInstance.IsValid() ? GameInstance->GetSubsystem<UIkkiItemCatalog>() : nullptr;
		const FIkkiItemDefinition* Item = Catalog ? Catalog->Find(Cost.ItemId) : nullptr;
		Price = FString::Printf(TEXT("%d x %s"), Cost.Quantity, Item ? *Item->Name : *Cost.ItemId.ToString());
	}
	const FString Line = FString::Printf(TEXT("%s - reprendre un point : %s"), bRestatMode ? TEXT("Restat actif") : TEXT("Restat pour reprendre"), *Price);
	return Feedback.IsEmpty() ? Line : Line + TEXT("\n") + Feedback;
}

void SIkkiStatPoints::AddPoint(EIkkiStat Stat)
{
	Feedback.Reset();
	if (UIkkiProgression* Progression = GetProgression())
	{
		Progression->AddPoint(GetArmorId(), GetClass(), Stat);
	}
}

void SIkkiStatPoints::RefundPoint(EIkkiStat Stat)
{
	Feedback.Reset();
	UIkkiProgression* Progression = GetProgression();
	if (Progression && Progression->RefundPoint(GetArmorId(), Stat) == UIkkiProgression::ERefundResult::CannotPay)
	{
		Feedback = TEXT("Pas de quoi payer");
	}
}
