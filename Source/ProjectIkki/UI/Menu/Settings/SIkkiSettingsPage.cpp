#include "UI/Menu/Settings/SIkkiSettingsPage.h"

#include "UI/Kit/IkkiUiStyle.h"
#include "UI/Kit/SIkkiButton.h"
#include "UI/Kit/SIkkiPanel.h"
#include "UI/Kit/SIkkiTabs.h"
#include "UI/Menu/Settings/SIkkiGameplayTab.h"
#include "UI/Menu/Settings/SIkkiGraphicsTab.h"
#include "UI/Menu/Settings/SIkkiKeysTab.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"

void SIkkiSettingsPage::Construct(const FArguments& InArgs)
{
	TSharedRef<SIkkiTabs> Tabs = SNew(SIkkiTabs);
	Tabs->AddTab(FText::FromString(TEXT("Graphismes")), SNew(SIkkiGraphicsTab));
	Tabs->AddTab(FText::FromString(TEXT("Gameplay")), SNew(SIkkiGameplayTab));
	Tabs->AddTab(FText::FromString(TEXT("Touches")), SNew(SIkkiKeysTab));

	ChildSlot
	[
		SNew(SIkkiPanel)
		.Title(FText::FromString(TEXT("R\u00C9GLAGES")))
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()
			[
				// Hauteur fixe : la fenêtre ne saute pas d'un onglet à l'autre.
				SNew(SBox)
				.MinDesiredWidth(660.f)
				.MinDesiredHeight(420.f)
				[
					Tabs
				]
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, IkkiUiStyle::Spacing * 2.f, 0.f, 0.f)
			[
				SNew(SIkkiButton)
				.Text(FText::FromString(TEXT("Retour")))
				.OnClicked(InArgs._OnBack)
			]
		]
	];
}
