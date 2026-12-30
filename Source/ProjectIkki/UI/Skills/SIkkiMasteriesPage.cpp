#include "UI/Skills/SIkkiMasteriesPage.h"

#include "Core/IkkiLevelText.h"
#include "Data/IkkiItemDefinition.h"
#include "Engine/GameInstance.h"
#include "Inventory/IkkiInventory.h"
#include "Mastery/IkkiMasteries.h"
#include "Mastery/IkkiMasteryCatalog.h"
#include "UI/Inventory/SIkkiItemSlot.h"
#include "UI/Kit/IkkiUiStyle.h"
#include "UI/Kit/SIkkiGauge.h"
#include "UI/Kit/SIkkiIcon.h"
#include "UI/Kit/SIkkiInfoToolTip.h"
#include "UI/Skills/IkkiMasteryInfo.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	constexpr float MasteryIconSize = 48.f;
	constexpr float MasteryTextWidth = 500.f;
	constexpr float MasteryGaugeHeight = 6.f;
	/** Lumière d'une maîtrise qui ne sert pas à l'avion piloté. */
	constexpr float MasteryDimmedOpacity = 0.35f;
}

void SIkkiMasteriesPage::Construct(const FArguments& InArgs)
{
	GameInstance = InArgs._GameInstance;
	const UIkkiMasteryCatalog* Catalog = GameInstance.IsValid() ? GameInstance->GetSubsystem<UIkkiMasteryCatalog>() : nullptr;

	// Deux colonnes, dans l'ordre du tableau.
	const TSharedRef<SVerticalBox> Left = SNew(SVerticalBox);
	const TSharedRef<SVerticalBox> Right = SNew(SVerticalBox);
	const int32 Count = Catalog ? Catalog->GetAll().Num() : 0;
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const TSharedRef<SVerticalBox>& Column = Index < (Count + 1) / 2 ? Left : Right;
		Column->AddSlot().AutoHeight().Padding(0.f, 5.f)[ MakeRow(Catalog->GetAll()[Index]) ];
	}
	ChildSlot
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, IkkiUiStyle::Spacing)
		[
			SNew(STextBlock)
			.Text(FText::FromString(TEXT("Tes ma\u00EEtrises montent quand tu t'en sers, et te suivent dans tous tes avions")))
			.Font(IkkiUiStyle::BodyFont())
			.ColorAndOpacity(IkkiUiStyle::Text())
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, IkkiUiStyle::PanelPadding, 0.f)[ Left ]
			+ SHorizontalBox::Slot().AutoWidth()[ Right ]
		]
	];
}

TSharedRef<SWidget> SIkkiMasteriesPage::MakeRow(const FIkkiMasteryDefinition& Mastery) const
{
	const TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(SIkkiIcon).Color(FSlateColor(Mastery.Color)).IconName(Mastery.Icon)
			.ShortName(SIkkiItemSlot::MakeShortName(Mastery.Name, Mastery.Letters)).Size(MasteryIconSize)
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(IkkiUiStyle::Spacing, 0.f, 0.f, 0.f)
		[
			SNew(SBox).WidthOverride(MasteryTextWidth)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.f)
					[
						SNew(STextBlock).Text(FText::FromString(Mastery.Name)).Font(IkkiUiStyle::BodyFont()).ColorAndOpacity(IkkiUiStyle::Text())
					]
					+ SHorizontalBox::Slot().AutoWidth()
					[
						SNew(STextBlock).Text(this, &SIkkiMasteriesPage::GetLevelText, Mastery.Id).Font(IkkiUiStyle::BodyFont()).ColorAndOpacity(IkkiUiStyle::Pilot())
					]
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 2.f)
				[
					SNew(SIkkiGauge).Color(IkkiUiStyle::Pilot()).Height(MasteryGaugeHeight).Ratio(this, &SIkkiMasteriesPage::GetProgress, Mastery.Id)
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(STextBlock).Text(FText::FromString(Mastery.Description)).Font(IkkiUiStyle::SmallFont()).ColorAndOpacity(IkkiUiStyle::TextDim())
				]
			]
		];
	Row->SetRenderOpacity(FitsShip(Mastery.AircraftClasses) ? 1.f : MasteryDimmedOpacity);
	// Un fond invisible : la fiche s'ouvre sur toute la ligne, pas seulement sur ses textes.
	return SNew(SBorder)
		.BorderImage(IkkiUiStyle::SolidBrush())
		.BorderBackgroundColor(FLinearColor::Transparent)
		.Padding(0.f)
		.ToolTip(SIkkiInfoToolTip::Make(FIkkiOnMakeInfo::CreateSP(this, &SIkkiMasteriesPage::MakeInfo, Mastery.Id)))
		[
			Row
		];
}

FText SIkkiMasteriesPage::GetLevelText(FName MasteryId) const
{
	const UIkkiMasteries* Masteries = GameInstance.IsValid() ? GameInstance->GetSubsystem<UIkkiMasteries>() : nullptr;
	return Masteries ? FText::FromString(IkkiLevelText::Make(Masteries->GetLevel(MasteryId))) : FText::GetEmpty();
}

float SIkkiMasteriesPage::GetProgress(FName MasteryId) const
{
	const UIkkiMasteries* Masteries = GameInstance.IsValid() ? GameInstance->GetSubsystem<UIkkiMasteries>() : nullptr;
	return Masteries ? Masteries->GetProgress(MasteryId) : 0.f;
}

TOptional<FIkkiInfoCard> SIkkiMasteriesPage::MakeInfo(FName MasteryId) const
{
	return GameInstance.IsValid() ? IkkiMasteryInfo::Make(*GameInstance, MasteryId) : TOptional<FIkkiInfoCard>();
}

bool SIkkiMasteriesPage::FitsShip(const FString& Classes) const
{
	const UIkkiInventory* Inventory = GameInstance.IsValid() ? GameInstance->GetSubsystem<UIkkiInventory>() : nullptr;
	return Inventory && IkkiClassListFits(Classes, Inventory->GetAircraftClasses());
}
