#include "UI/Skills/SIkkiSkillsPage.h"

#include "Engine/GameInstance.h"
#include "Inventory/IkkiInventory.h"
#include "Skills/IkkiSkillBar.h"
#include "Skills/IkkiSkillCatalog.h"
#include "UI/Kit/IkkiUiStyle.h"
#include "UI/Skills/SIkkiSkillRow.h"
#include "UI/Skills/SIkkiSkillSlot.h"
#include "Widgets/Layout/SUniformGridPanel.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	TSharedRef<SWidget> MakeSkillCaption(const FString& Text)
	{
		return SNew(STextBlock).Text(FText::FromString(Text)).Font(IkkiUiStyle::BodyFont()).ColorAndOpacity(IkkiUiStyle::Text());
	}
}

void SIkkiSkillsPage::Construct(const FArguments& InArgs)
{
	UGameInstance* GameInstance = InArgs._GameInstance;
	bAtHangar = InArgs._AtHangar;
	const UIkkiInventory* Inventory = GameInstance ? GameInstance->GetSubsystem<UIkkiInventory>() : nullptr;
	const FString Classes = Inventory ? Inventory->GetAircraftClasses() : FString();

	ChildSlot
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, IkkiUiStyle::Spacing)
		[
			MakeSkillCaption(FString::Printf(TEXT("Comp\u00E9tences du %s"), *IkkiAircraftClass::GetShipName(Classes).ToLower()))
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left)[ MakeSkillList(GameInstance, Classes) ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, IkkiUiStyle::Spacing * 2.f, 0.f, IkkiUiStyle::Spacing)
		[
			MakeSkillCaption(TEXT("Barre de raccourcis"))
		]
		+ SVerticalBox::Slot().AutoHeight()[ MakeBar(GameInstance, Classes) ]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, IkkiUiStyle::Spacing * 2.f, 0.f, 0.f)
		[
			SNew(STextBlock)
			.Text(FText::FromString(bAtHangar
				? TEXT("Glisser une comp\u00E9tence achet\u00E9e sur la barre - clic droit pour la retirer")
				: TEXT("Glisser une comp\u00E9tence achet\u00E9e sur la barre - on les ach\u00E8te en ville")))
			.Font(IkkiUiStyle::BodyFont())
			.ColorAndOpacity(IkkiUiStyle::TextDim())
		]
	];
}

TSharedRef<SWidget> SIkkiSkillsPage::MakeSkillList(UGameInstance* GameInstance, const FString& Classes) const
{
	// Toutes les compétences de la classe, achetées ou non (grisées).
	TArray<const FIkkiSkillDefinition*> Skills;
	if (const UIkkiSkillCatalog* Catalog = GameInstance ? GameInstance->GetSubsystem<UIkkiSkillCatalog>() : nullptr)
	{
		Catalog->GetForClass(Classes, Skills);
	}
	TSharedRef<SVerticalBox> List = SNew(SVerticalBox);
	for (const FIkkiSkillDefinition* Skill : Skills)
	{
		if (Skill->bSoon)
		{
			continue; // Pas encore codée en vol : visible seulement à la boutique.
		}
		List->AddSlot().AutoHeight().Padding(0.f, 2.f)
		[
			SNew(SIkkiSkillRow).GameInstance(GameInstance).Classes(Classes).SkillId(Skill->Id).AtHangar(bAtHangar)
		];
	}
	return List;
}

TSharedRef<SWidget> SIkkiSkillsPage::MakeBar(UGameInstance* GameInstance, const FString& Classes) const
{
	TSharedRef<SHorizontalBox> Bar = SNew(SHorizontalBox);
	for (int32 Index = 0; Index < UIkkiSkillBar::SlotCount; ++Index)
	{
		Bar->AddSlot().AutoWidth().Padding(2.f)
		[
			SNew(SIkkiSkillSlot).GameInstance(GameInstance).Classes(Classes).BarIndex(Index)
		];
	}
	return Bar;
}
