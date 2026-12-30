#include "UI/Menu/Home/SIkkiHomePage.h"

#include "Characters/IkkiCharacterRoster.h"
#include "Characters/IkkiLookCatalog.h"
#include "UI/Kit/IkkiUiStyle.h"
#include "UI/Kit/SIkkiButton.h"
#include "UI/Kit/SIkkiConfirm.h"
#include "UI/Kit/SIkkiPanel.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SNullWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	/** Boutons de la barre du bas : plus étroits, il y en a cinq. */
	constexpr float HomeBarButtonWidth = 200.f;
}

void SIkkiHomePage::Construct(const FArguments& InArgs)
{
	Roster = InArgs._Roster;
	Looks = InArgs._Looks;
	OnShowLook = InArgs._OnShowLook;

	ChildSlot
	.Padding(IkkiUiStyle::PanelPadding)
	[
		SNew(SOverlay)
		+ SOverlay::Slot()
		[
			SAssignNew(Home, SVerticalBox)
			+ SVerticalBox::Slot().FillHeight(1.f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[
					SNew(SIkkiPanel).Title(FText::FromString(TEXT("PERSONNAGES")))[ SAssignNew(CharacterList, SVerticalBox) ]
				]
				// Centre libre : on y voit le personnage qui tourne, son nom dessous.
				+ SHorizontalBox::Slot().FillWidth(1.f).HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0.f, IkkiUiStyle::Spacing * 2.f)
				[
					SNew(STextBlock).Text(this, &SIkkiHomePage::GetActiveName).Font(IkkiUiStyle::TitleFont()).ColorAndOpacity(IkkiUiStyle::Text())
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[ MakePlayPanel(InArgs) ]
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[ MakeBottomBar(InArgs) ]
			// Auteurs des icônes, avions, police et personnages du jeu (licences et détail dans CREDITS.md).
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, IkkiUiStyle::Spacing, 0.f, 0.f)
			[
				SNew(STextBlock)
				.Text(FText::FromString(TEXT("Auteur : SueTien  -  D\u00E9veloppeur : Claude (Anthropic)  -  Testeur : Bodydream\nIc\u00F4nes : Lorc, Delapouite, Sbed et PriorBlue, game-icons.net (CC BY 3.0)\nAvions : Star Sparrow Modular Spaceship, Ebal Studios ; Practica, MatiasMyma (CC BY 4.0)\nVaisseaux ennemis : Ultimate Spaceships, Quaternius (CC0)\nTextures du sol : Nobiax (yughues), CryHam, BrightSoul, opengameart.org (CC0)\nPolice : Chakra Petch (OFL 1.1)  -  Personnages : Manny et Quinn, Epic Games")))
				.Justification(ETextJustify::Center)
				.Font(IkkiUiStyle::BodyFont())
				.ColorAndOpacity(IkkiUiStyle::TextDim())
			]
		]
		+ SOverlay::Slot()[ SAssignNew(Popup, SBox).Visibility(EVisibility::Collapsed) ]
	];
	RebuildList();
}

TSharedRef<SWidget> SIkkiHomePage::MakePlayPanel(const FArguments& InArgs) const
{
	TSharedRef<SVerticalBox> List = SNew(SVerticalBox);
	auto AddButton = [this, &List](const TCHAR* Label, const FSimpleDelegate& Action)
	{
		List->AddSlot().AutoHeight().Padding(0.f, IkkiUiStyle::Spacing * 0.5f)
		[
			SNew(SIkkiButton).Text(FText::FromString(Label)).IsEnabled(this, &SIkkiHomePage::HasCharacter).OnClicked(Action)
		];
	};
	AddButton(TEXT("Solo"), InArgs._OnSolo);
	AddButton(TEXT("H\u00E9berger"), InArgs._OnHost);
	AddButton(TEXT("Rejoindre"), InArgs._OnJoin);
	return SNew(SIkkiPanel).Title(FText::FromString(TEXT("JOUER")))[ List ];
}

TSharedRef<SWidget> SIkkiHomePage::MakeBottomBar(const FArguments& InArgs)
{
	TSharedRef<SHorizontalBox> Bar = SNew(SHorizontalBox);
	auto AddButton = [&Bar](const TCHAR* Label, const TAttribute<bool>& Enabled, const FSimpleDelegate& Action)
	{
		Bar->AddSlot().AutoWidth().Padding(IkkiUiStyle::Spacing * 0.5f, 0.f)
		[
			SNew(SIkkiButton).Text(FText::FromString(Label)).Width(HomeBarButtonWidth).IsEnabled(Enabled).OnClicked(Action)
		];
	};
	const TAttribute<bool> WithCharacter = TAttribute<bool>::CreateSP(this, &SIkkiHomePage::HasCharacter);
	const TAttribute<bool> WithRoom = TAttribute<bool>::CreateSP(this, &SIkkiHomePage::CanAddCharacter);

	AddButton(TEXT("Nouveau"), WithRoom, FSimpleDelegate::CreateSP(this, &SIkkiHomePage::OpenForm));
	AddButton(TEXT("R\u00E9initialiser"), WithCharacter, FSimpleDelegate::CreateSP(this, &SIkkiHomePage::AskReset));
	AddButton(TEXT("Effacer"), WithCharacter, FSimpleDelegate::CreateSP(this, &SIkkiHomePage::AskErase));
	Bar->AddSlot().AutoWidth()[ SNew(SBox).WidthOverride(IkkiUiStyle::PanelPadding) ];
	AddButton(TEXT("R\u00E9glages"), true, InArgs._OnSettings);
	AddButton(TEXT("Quitter"), true, InArgs._OnQuit);
	return Bar;
}

void SIkkiHomePage::Open()
{
	ClosePopup();
	if (!HasCharacter())
	{
		OpenForm();
	}
}

void SIkkiHomePage::RebuildList()
{
	CharacterList->ClearChildren();
	if (!Roster.IsValid())
	{
		return;
	}
	for (const FIkkiCharacter& Character : Roster->GetAll())
	{
		CharacterList->AddSlot().AutoHeight().Padding(0.f, IkkiUiStyle::Spacing * 0.25f)
		[
			SNew(SIkkiButton)
			.Text(FText::FromString(Character.Name))
			.IsSelected(this, &SIkkiHomePage::IsActive, Character.Id)
			.OnClicked(FSimpleDelegate::CreateSP(this, &SIkkiHomePage::SelectCharacter, Character.Id))
		];
	}
}

void SIkkiHomePage::SelectCharacter(int32 Id)
{
	if (Roster.IsValid())
	{
		Roster->Select(Id);
		if (const FIkkiCharacter* Active = Roster->GetActive())
		{
			OnShowLook.ExecuteIfBound(Active->LookId);
		}
	}
}

bool SIkkiHomePage::IsActive(int32 Id) const
{
	const FIkkiCharacter* Active = Roster.IsValid() ? Roster->GetActive() : nullptr;
	return Active && Active->Id == Id;
}

bool SIkkiHomePage::HasCharacter() const
{
	return Roster.IsValid() && Roster->GetActive();
}

bool SIkkiHomePage::CanAddCharacter() const
{
	return Roster.IsValid() && !Roster->IsFull();
}

FText SIkkiHomePage::GetActiveName() const
{
	const FIkkiCharacter* Active = Roster.IsValid() ? Roster->GetActive() : nullptr;
	return Active ? FText::FromString(Active->Name) : FText::GetEmpty();
}

void SIkkiHomePage::OpenForm()
{
	const TSharedRef<SIkkiCharacterForm> Form = SNew(SIkkiCharacterForm)
		.Roster(Roster.Get())
		.Looks(Looks.Get())
		.OnLookPicked(OnShowLook)
		.OnCreated(FSimpleDelegate::CreateSP(this, &SIkkiHomePage::ClosePopup))
		.OnCancel(FSimpleDelegate::CreateSP(this, &SIkkiHomePage::ClosePopup));
	// À gauche : le personnage proposé reste visible au milieu.
	OpenPopup(Form, HAlign_Left);
	OnShowLook.ExecuteIfBound(Form->GetPickedLook());
}

void SIkkiHomePage::AskReset()
{
	OpenPopup(SNew(SIkkiConfirm)
		.Title(FText::FromString(TEXT("R\u00C9INITIALISER ?")))
		.Message(FText::FromString(FString::Printf(
			TEXT("%s garde son nom et son apparence, mais perd tout le reste :\nniveaux, cr\u00E9dits, objets et comp\u00E9tences. On ne peut pas revenir en arri\u00E8re."),
			*GetActiveName().ToString())))
		.ConfirmText(FText::FromString(TEXT("R\u00E9initialiser")))
		.OnConfirm(FSimpleDelegate::CreateSP(this, &SIkkiHomePage::ResetCharacter))
		.OnCancel(FSimpleDelegate::CreateSP(this, &SIkkiHomePage::ClosePopup)), HAlign_Center);
}

void SIkkiHomePage::AskErase()
{
	OpenPopup(SNew(SIkkiConfirm)
		.Title(FText::FromString(TEXT("EFFACER ?")))
		.Message(FText::FromString(FString::Printf(
			TEXT("%s sera effac\u00E9 avec toute sa progression.\nOn ne peut pas revenir en arri\u00E8re."), *GetActiveName().ToString())))
		.ConfirmText(FText::FromString(TEXT("Effacer")))
		.OnConfirm(FSimpleDelegate::CreateSP(this, &SIkkiHomePage::EraseCharacter))
		.OnCancel(FSimpleDelegate::CreateSP(this, &SIkkiHomePage::ClosePopup)), HAlign_Center);
}

void SIkkiHomePage::ResetCharacter()
{
	if (Roster.IsValid())
	{
		Roster->ResetActive();
	}
	ClosePopup();
}

void SIkkiHomePage::EraseCharacter()
{
	if (Roster.IsValid())
	{
		Roster->EraseActive();
	}
	Open();
}

void SIkkiHomePage::OpenPopup(const TSharedRef<SWidget>& Content, EHorizontalAlignment Alignment)
{
	Popup->SetHAlign(Alignment);
	Popup->SetVAlign(VAlign_Center);
	Popup->SetContent(Content);
	Popup->SetVisibility(EVisibility::SelfHitTestInvisible);
	Home->SetVisibility(EVisibility::Collapsed);
}

void SIkkiHomePage::ClosePopup()
{
	Popup->SetContent(SNullWidget::NullWidget);
	Popup->SetVisibility(EVisibility::Collapsed);
	Home->SetVisibility(EVisibility::SelfHitTestInvisible);
	RebuildList();
	const FIkkiCharacter* Active = Roster.IsValid() ? Roster->GetActive() : nullptr;
	OnShowLook.ExecuteIfBound(Active ? Active->LookId : NAME_None);
}
