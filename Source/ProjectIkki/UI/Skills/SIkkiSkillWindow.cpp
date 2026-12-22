#include "UI/Skills/SIkkiSkillWindow.h"

#include "Engine/GameInstance.h"
#include "Inventory/IkkiInventory.h"
#include "Skills/IkkiSkillBar.h"
#include "Skills/IkkiSkillCatalog.h"
#include "UI/Kit/IkkiUiStyle.h"
#include "UI/Kit/SIkkiPanel.h"
#include "UI/Skills/SIkkiSkillSlot.h"
#include "UI/Skills/SIkkiStatPoints.h"
#include "UI/Skills/IkkiAircraftStats.h"
#include "Widgets/Layout/SUniformGridPanel.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	/** Compétences par ligne dans la liste. */
	constexpr int32 SkillListColumns = 5;

	TSharedRef<SWidget> MakeSkillCaption(const FString& Text)
	{
		return SNew(STextBlock).Text(FText::FromString(Text)).Font(IkkiUiStyle::BodyFont()).ColorAndOpacity(IkkiUiStyle::Text());
	}
}

void SIkkiSkillWindow::Construct(const FArguments& InArgs)
{
	UGameInstance* GameInstance = InArgs._GameInstance;
	const UIkkiInventory* Inventory = GameInstance ? GameInstance->GetSubsystem<UIkkiInventory>() : nullptr;
	const TCHAR Class = Inventory ? Inventory->GetAircraftClass() : 0;

	ChildSlot
	[
		SNew(SIkkiPanel)
		.Title(FText::FromString(TEXT("COMP\u00C9TENCES")))
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, IkkiUiStyle::PanelPadding, 0.f)[ MakeStats(InArgs._Pawn, Class) ]
				+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, IkkiUiStyle::PanelPadding, 0.f)[ SNew(SIkkiStatPoints).GameInstance(GameInstance).AtHangar(InArgs._AtHangar) ]
				+ SHorizontalBox::Slot().AutoWidth()
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, IkkiUiStyle::Spacing)
					[
						MakeSkillCaption(FString::Printf(TEXT("Comp\u00E9tences du %s"), *IkkiAircraftClass::GetName(Class).ToLower()))
					]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left)[ MakeSkillList(GameInstance, Class) ]
				]
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, IkkiUiStyle::Spacing * 2.f, 0.f, IkkiUiStyle::Spacing)
			[
				MakeSkillCaption(TEXT("Barre de raccourcis"))
			]
			+ SVerticalBox::Slot().AutoHeight()[ MakeBar(GameInstance, Class) ]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, IkkiUiStyle::Spacing * 2.f, 0.f, 0.f)
			[
				SNew(STextBlock)
				.Text(FText::FromString(TEXT("Glisser une comp\u00E9tence sur la barre - clic droit pour la retirer - K pour fermer")))
				.Font(IkkiUiStyle::BodyFont())
				.ColorAndOpacity(IkkiUiStyle::TextDim())
			]
		]
	];
}

TSharedRef<SWidget> SIkkiSkillWindow::MakeSkillList(UGameInstance* GameInstance, TCHAR Class) const
{
	TArray<const FIkkiSkillDefinition*> Skills;
	if (const UIkkiSkillCatalog* Catalog = GameInstance ? GameInstance->GetSubsystem<UIkkiSkillCatalog>() : nullptr)
	{
		Catalog->GetForClass(Class, Skills);
	}
	TSharedRef<SUniformGridPanel> Grid = SNew(SUniformGridPanel).SlotPadding(2.f);
	for (int32 Index = 0; Index < Skills.Num(); ++Index)
	{
		Grid->AddSlot(Index % SkillListColumns, Index / SkillListColumns)
		[
			SNew(SIkkiSkillSlot).GameInstance(GameInstance).Class(Class).SkillId(Skills[Index]->Id)
		];
	}
	return Grid;
}

TSharedRef<SWidget> SIkkiSkillWindow::MakeStats(APawn* Pawn, TCHAR Class) const
{
	// Relu à chaque image : les buffs en cours se voient tout de suite.
	return SNew(STextBlock)
		.Font(IkkiUiStyle::BodyFont())
		.ColorAndOpacity(IkkiUiStyle::Text())
		.Text_Lambda([WeakPawn = TWeakObjectPtr<APawn>(Pawn), Class]()
		{
			return FText::FromString(IkkiAircraftStats::Describe(WeakPawn.Get(), Class));
		});
}

TSharedRef<SWidget> SIkkiSkillWindow::MakeBar(UGameInstance* GameInstance, TCHAR Class) const
{
	TSharedRef<SHorizontalBox> Bar = SNew(SHorizontalBox);
	for (int32 Index = 0; Index < UIkkiSkillBar::SlotCount; ++Index)
	{
		Bar->AddSlot().AutoWidth().Padding(2.f)
		[
			SNew(SIkkiSkillSlot).GameInstance(GameInstance).Class(Class).BarIndex(Index)
		];
	}
	return Bar;
}
