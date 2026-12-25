#include "UI/SIkkiPauseMenu.h"

#include "UI/Kit/IkkiUiStyle.h"
#include "UI/Kit/SIkkiButton.h"
#include "UI/Kit/SIkkiPanel.h"
#include "Widgets/SBoxPanel.h"

void SIkkiPauseMenu::Construct(const FArguments& InArgs)
{
	const TSharedRef<SVerticalBox> Buttons = SNew(SVerticalBox);
	auto AddButton = [&Buttons](const TCHAR* Label, const FSimpleDelegate& OnClicked)
	{
		Buttons->AddSlot().AutoHeight().Padding(0.f, IkkiUiStyle::Spacing * 0.5f)
		[
			SNew(SIkkiButton).Text(FText::FromString(Label)).OnClicked(OnClicked)
		];
	};
	AddButton(TEXT("Reprendre"), InArgs._OnResume);
	AddButton(TEXT("Retour \u00E0 l'accueil"), InArgs._OnHome);
	AddButton(TEXT("Quitter le jeu"), InArgs._OnQuit);

	ChildSlot
	[
		SNew(SIkkiPanel)
		.Title(FText::FromString(TEXT("MENU")))
		[
			Buttons
		]
	];
}
