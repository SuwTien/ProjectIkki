#include "UI/Menu/SIkkiMainPage.h"

#include "UI/Kit/IkkiUiStyle.h"
#include "UI/Kit/SIkkiButton.h"
#include "UI/Kit/SIkkiPanel.h"
#include "Widgets/SBoxPanel.h"

void SIkkiMainPage::Construct(const FArguments& InArgs)
{
	auto Row = [](const TCHAR* Label, const FSimpleDelegate& Action) -> TSharedRef<SWidget>
	{
		return SNew(SIkkiButton).Text(FText::FromString(Label)).OnClicked(Action);
	};

	ChildSlot
	[
		SNew(SIkkiPanel)
		.Title(FText::FromString(TEXT("PROJECT IKKI")))
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, IkkiUiStyle::Spacing * 0.5f)[ Row(TEXT("H\u00E9berger"), InArgs._OnHost) ]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, IkkiUiStyle::Spacing * 0.5f)[ Row(TEXT("Rejoindre"), InArgs._OnJoin) ]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, IkkiUiStyle::Spacing * 0.5f)[ Row(TEXT("Jouer seul"), InArgs._OnSolo) ]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, IkkiUiStyle::Spacing * 0.5f)[ Row(TEXT("Hangar"), InArgs._OnHangar) ]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, IkkiUiStyle::Spacing * 0.5f)[ Row(TEXT("R\u00E9glages"), InArgs._OnSettings) ]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, IkkiUiStyle::Spacing * 0.5f)[ Row(TEXT("Quitter"), InArgs._OnQuit) ]
		]
	];
}
