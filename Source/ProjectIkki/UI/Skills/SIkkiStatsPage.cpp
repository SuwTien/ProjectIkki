#include "UI/Skills/SIkkiStatsPage.h"

#include "Engine/GameInstance.h"
#include "GameFramework/Pawn.h"
#include "Inventory/IkkiInventory.h"
#include "UI/Kit/IkkiUiStyle.h"
#include "UI/Skills/IkkiAircraftStats.h"
#include "UI/Skills/SIkkiStatPoints.h"
#include "UI/Skills/SIkkiTestButtons.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

void SIkkiStatsPage::Construct(const FArguments& InArgs)
{
	// Relu à chaque image : buffs en cours, vaisseau changé au hangar.
	auto Describe = [WeakPawn = TWeakObjectPtr<APawn>(InArgs._Pawn), WeakInstance = TWeakObjectPtr<UGameInstance>(InArgs._GameInstance)]()
	{
		const UIkkiInventory* Inventory = WeakInstance.IsValid() ? WeakInstance->GetSubsystem<UIkkiInventory>() : nullptr;
		return FText::FromString(IkkiAircraftStats::Describe(WeakPawn.Get(), Inventory ? Inventory->GetAircraftClasses() : FString()));
	};
	ChildSlot
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, IkkiUiStyle::PanelPadding, 0.f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, IkkiUiStyle::PanelPadding)
			[
				SNew(STextBlock).Font(IkkiUiStyle::BodyFont()).ColorAndOpacity(IkkiUiStyle::Text()).Text_Lambda(Describe)
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left)
			[
				SNew(SIkkiTestButtons).GameInstance(InArgs._GameInstance)
			]
		]
		+ SHorizontalBox::Slot().AutoWidth()
		[
			SNew(SIkkiStatPoints).GameInstance(InArgs._GameInstance).AtHangar(InArgs._AtHangar)
		]
	];
}
