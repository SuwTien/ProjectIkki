#include "UI/SIkkiAircraftWindow.h"

#include "Engine/GameInstance.h"
#include "Flight/IkkiLandingComponent.h"
#include "GameFramework/Pawn.h"
#include "Town/IkkiWalkComponent.h"
#include "UI/Inventory/SIkkiMyShipPage.h"
#include "UI/Inventory/SIkkiShipsPage.h"
#include "UI/Kit/IkkiUiStyle.h"
#include "UI/Kit/SIkkiPanel.h"
#include "UI/Kit/SIkkiTabs.h"
#include "UI/Skills/SIkkiMasteriesPage.h"
#include "UI/Skills/SIkkiSkillsPage.h"
#include "UI/Skills/SIkkiStatsPage.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

void SIkkiAircraftWindow::Construct(const FArguments& InArgs)
{
	GameInstance = InArgs._GameInstance;
	bAtHangar = InArgs._AtHangar;

	// On change de vaisseau et de pièces partout en ville (à pied), pas seulement chez le marchand du hangar ; jamais en vol.
	// Posé sur un pad : les pièces seulement, pas le vaisseau (Ced).
	bInTown = bAtHangar || (InArgs._Pawn && InArgs._Pawn->FindComponentByClass<UIkkiWalkComponent>());

	SAssignNew(Tabs, SIkkiTabs).OnTabSelected(FIkkiOnTabSelected::CreateSP(this, &SIkkiAircraftWindow::HandleTabSelected));
	Tabs->AddTab(FText::FromString(TEXT("Vaisseaux")), SAssignNew(ShipsBox, SBox));
	Tabs->AddTab(FText::FromString(TEXT("Mon avion (I)")),
		SNew(SIkkiMyShipPage).GameInstance(InArgs._GameInstance).CanEquip(bInTown || UIkkiLandingComponent::IsOnPad(InArgs._Pawn)));
	Tabs->AddTab(FText::FromString(TEXT("Comp\u00E9tences (K)")), SAssignNew(SkillsBox, SBox));
	Tabs->AddTab(FText::FromString(TEXT("Niveau et stats")),
		SNew(SIkkiStatsPage).GameInstance(InArgs._GameInstance).Pawn(InArgs._Pawn).AtHangar(InArgs._AtHangar));
	Tabs->AddTab(FText::FromString(TEXT("Ma\u00EEtrises")), SAssignNew(MasteriesBox, SBox));

	ChildSlot
	[
		// Fenêtre large : rétrécie si l'écran est plus étroit qu'elle.
		SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
		[
			SNew(SIkkiPanel)
			.Title(FText::FromString(TEXT("INVENTAIRE")))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[ Tabs.ToSharedRef() ]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, IkkiUiStyle::Spacing, 0.f, 0.f)
				[
					SNew(STextBlock)
					.Text(FText::FromString(TEXT("I ou K sur l'onglet ouvert pour fermer")))
					.Font(IkkiUiStyle::BodyFont())
					.ColorAndOpacity(IkkiUiStyle::TextDim())
				]
			]
		]
	];
	SelectTab(InArgs._InitialTab);
}

void SIkkiAircraftWindow::SelectTab(int32 Tab)
{
	Tabs->Select(Tab);
}

bool SIkkiAircraftWindow::WantsCloseFor(int32 Tab) const
{
	return Tabs->GetActiveIndex() == Tab;
}

void SIkkiAircraftWindow::HandleTabSelected(int32 Tab)
{
	if (Tab == TabShips && ShipsBox.IsValid())
	{
		ShipsBox->SetContent(SNew(SIkkiShipsPage).GameInstance(GameInstance.Get()).CanChange(bInTown));
	}
	if (Tab == TabSkills && SkillsBox.IsValid())
	{
		SkillsBox->SetContent(SNew(SIkkiSkillsPage).GameInstance(GameInstance.Get()).AtHangar(bAtHangar));
	}
	if (Tab == TabMasteries && MasteriesBox.IsValid())
	{
		MasteriesBox->SetContent(SNew(SIkkiMasteriesPage).GameInstance(GameInstance.Get()));
	}
}
