#include "UI/Skills/SIkkiStatPoints.h"

#include "Core/IkkiLevelText.h"
#include "Data/IkkiItemDefinition.h"
#include "Engine/GameInstance.h"
#include "Inventory/IkkiInventory.h"
#include "Inventory/IkkiItemCatalog.h"
#include "Progression/IkkiProgression.h"
#include "Progression/IkkiProgressionRules.h"
#include "UI/Inventory/SIkkiItemSlot.h"
#include "UI/Kit/IkkiUiStyle.h"
#include "UI/Kit/SIkkiButton.h"
#include "UI/Kit/SIkkiIcon.h"
#include "UI/Kit/SIkkiInfoToolTip.h"
#include "UI/Skills/IkkiStatPointInfo.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	/** Une ligne : icône, nom, puis le nombre de points entre les boutons « - » et « + ». */
	constexpr float StatIconSize = 48.f;
	constexpr float StatTextWidth = 380.f;
	constexpr float StatButtonWidth = 50.f;
	constexpr float StatCountWidth = 72.f;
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
			.Width(StatButtonWidth * 3.f)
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
	const UIkkiProgressionRules* Rules = GameInstance.IsValid() ? GameInstance->GetSubsystem<UIkkiProgressionRules>() : nullptr;
	const FIkkiStatDefinition Definition = Rules ? Rules->GetStat(Stat) : FIkkiStatDefinition();
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			// Un fond invisible : la fiche s'ouvre sur toute la ligne, pas seulement sur ses textes.
			SNew(SBorder)
			.BorderImage(IkkiUiStyle::SolidBrush())
			.BorderBackgroundColor(FLinearColor::Transparent)
			.Padding(0.f)
			.ToolTip(SIkkiInfoToolTip::Make(FIkkiOnMakeInfo::CreateSP(this, &SIkkiStatPoints::MakeInfo, Stat)))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, IkkiUiStyle::Spacing, 0.f)
				[
					SNew(SIkkiIcon).Color(FSlateColor(Definition.Color)).IconName(Definition.Icon)
					.ShortName(SIkkiItemSlot::MakeShortName(Definition.Name)).Size(StatIconSize)
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[
					SNew(SBox).WidthOverride(StatTextWidth)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()
						[
							SNew(STextBlock).Text(FText::FromString(Definition.Name)).Font(IkkiUiStyle::BodyFont()).ColorAndOpacity(IkkiUiStyle::Text())
						]
						+ SVerticalBox::Slot().AutoHeight()
						[
							SNew(STextBlock).Text(FText::FromString(Definition.Description)).Font(IkkiUiStyle::SmallFont()).ColorAndOpacity(IkkiUiStyle::TextDim())
						]
					]
				]
			]
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(SBox)
			.Visibility(bCanRefund ? EVisibility::Visible : EVisibility::Hidden)
			[
				SNew(SIkkiButton)
				.IsEnabled_Lambda([this]() { return bRestatMode; })
				.Text(FText::FromString(TEXT("-")))
				.Width(StatButtonWidth)
				.OnClicked(FSimpleDelegate::CreateSP(this, &SIkkiStatPoints::RefundPoint, Stat))
			]
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(SBox)
			.WidthOverride(StatCountWidth)
			.HAlign(HAlign_Center)
			[
				SNew(STextBlock)
				.Font(IkkiUiStyle::HeadingFont())
				.ColorAndOpacity(IkkiUiStyle::Pilot())
				.Text_Lambda([this, Stat]()
				{
					const UIkkiProgression* Progression = GetProgression();
					return FText::AsNumber(Progression ? Progression->GetStatPoints(Stat) : 0);
				})
			]
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(SIkkiButton)
			.Text(FText::FromString(TEXT("+")))
			.Width(StatButtonWidth)
			.OnClicked(FSimpleDelegate::CreateSP(this, &SIkkiStatPoints::AddPoint, Stat))
		];
}

UIkkiProgression* SIkkiStatPoints::GetProgression() const
{
	return GameInstance.IsValid() ? GameInstance->GetSubsystem<UIkkiProgression>() : nullptr;
}

FString SIkkiStatPoints::DescribeLevel() const
{
	const UIkkiProgression* Progression = GetProgression();
	const UIkkiProgressionRules* Rules = GameInstance.IsValid() ? GameInstance->GetSubsystem<UIkkiProgressionRules>() : nullptr;
	if (!Progression || !Rules)
	{
		return FString();
	}
	const int32 Level = Progression->GetLevel();
	const FString Xp = Level >= Rules->GetMaxLevel()
		? FString(TEXT("niveau maximum"))
		: FString::Printf(TEXT("XP %d / %d"), Progression->GetXp(), Rules->GetXpToNext(Level));
	return FString::Printf(TEXT("Pilote %s   (%s)\nPoints \u00E0 placer : %d, les m\u00EAmes pour tous tes avions"),
		*IkkiLevelText::Make(Level), *Xp, Progression->GetFreePoints());
}

TOptional<FIkkiInfoCard> SIkkiStatPoints::MakeInfo(EIkkiStat Stat) const
{
	return GameInstance.IsValid() ? IkkiStatPointInfo::Make(*GameInstance, Stat) : TOptional<FIkkiInfoCard>();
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
	const FIkkiRefundCost Cost = Progression->GetNextRefundCost();
	FString Price = Cost.Quantity > 0 ? FString::Printf(TEXT("%d cr\u00E9dits"), Cost.Quantity) : FString(TEXT("gratuit"));
	if (Cost.Quantity > 0 && !Cost.ItemId.IsNone())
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
		Progression->AddPoint(Stat);
	}
}

void SIkkiStatPoints::RefundPoint(EIkkiStat Stat)
{
	Feedback.Reset();
	UIkkiProgression* Progression = GetProgression();
	if (Progression && Progression->RefundPoint(Stat) == UIkkiProgression::ERefundResult::CannotPay)
	{
		Feedback = TEXT("Pas de quoi payer");
	}
}
