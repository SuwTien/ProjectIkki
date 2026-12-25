#include "UI/Formation/SIkkiFormationWindow.h"

#include "Core/IkkiPlayerState.h"
#include "Formation/IkkiFormationComponent.h"
#include "Formation/IkkiFormations.h"
#include "Network/IkkiWarpComponent.h"
#include "UI/Kit/IkkiUiStyle.h"
#include "UI/Kit/SIkkiButton.h"
#include "UI/Kit/SIkkiPanel.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	constexpr float FormationWindowWidth = 640.f;
	constexpr float FormationButtonWidth = 170.f;
	constexpr float FormationRefreshInterval = 0.25f;
}

void SIkkiFormationWindow::Construct(const FArguments& InArgs)
{
	Component = InArgs._Formation;

	ChildSlot
	[
		SNew(SIkkiPanel)
		.Title(FText::FromString(TEXT("FORMATION")))
		[
			SNew(SBox)
			.WidthOverride(FormationWindowWidth)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, IkkiUiStyle::Spacing)
				[
					SNew(STextBlock)
					.Text(this, &SIkkiFormationWindow::GetMessage)
					.Font(IkkiUiStyle::BodyFont())
					.ColorAndOpacity(IkkiUiStyle::Accent())
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SHorizontalBox)
					.Visibility(this, &SIkkiFormationWindow::GetCreateVisibility)
					+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center).Padding(0.f, 0.f, IkkiUiStyle::Spacing, 0.f)
					[
						SAssignNew(PasswordBox, SEditableTextBox)
						.HintText(FText::FromString(TEXT("Mot de passe (facultatif), pour cr\u00E9er ou rejoindre")))
						.Font(IkkiUiStyle::BodyFont())
					]
					+ SHorizontalBox::Slot().AutoWidth()
					[
						SNew(SIkkiButton)
						.Text(FText::FromString(TEXT("Cr\u00E9er")))
						.Width(FormationButtonWidth)
						.OnClicked(FSimpleDelegate::CreateSP(this, &SIkkiFormationWindow::Create))
					]
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SBox)
					.MaxDesiredHeight(480.f)
					[
						SNew(SScrollBox)
						+ SScrollBox::Slot()[ SAssignNew(Lists, SVerticalBox) ]
					]
				]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, IkkiUiStyle::Spacing * 2.f, 0.f, 0.f)
				[
					SNew(SBox)
					.Visibility(this, &SIkkiFormationWindow::GetLeaveVisibility)
					[
						SNew(SIkkiButton)
						.Text(FText::FromString(TEXT("Quitter la formation")))
						.OnClicked(FSimpleDelegate::CreateSP(this, &SIkkiFormationWindow::Leave))
					]
				]
			]
		]
	];

	Rebuild();
	RegisterActiveTimer(FormationRefreshInterval, FWidgetActiveTimerDelegate::CreateSP(this, &SIkkiFormationWindow::RefreshIfChanged));
}

FReply SIkkiFormationWindow::OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent)
{
	const bool bTyping = PasswordBox->HasKeyboardFocus() || PasswordBox->HasFocusedDescendants();
	return bTyping && InKeyEvent.GetKey() != EKeys::Escape ? FReply::Handled() : FReply::Unhandled();
}

EActiveTimerReturnType SIkkiFormationWindow::RefreshIfChanged(double InCurrentTime, float InDeltaTime)
{
	if (DescribeState() != ShownState)
	{
		Rebuild();
	}
	return EActiveTimerReturnType::Continue;
}

FString SIkkiFormationWindow::DescribeState() const
{
	FString State;
	const UIkkiFormationComponent* Formation = Component.Get();
	if (Formation && Formation->GetWorld())
	{
		TArray<AIkkiPlayerState*> Players;
		IkkiFormations::GetPlayers(*Formation->GetWorld(), Players);
		for (const AIkkiPlayerState* Player : Players)
		{
			const FIkkiFormationMembership& Membership = Player->GetFormation();
			State += FString::Printf(TEXT("%u:%s:%d:%d:%d|"), Player->GetUniqueID(), *Player->GetPlayerName(), Membership.Id, Membership.Rank, Membership.bLocked ? 1 : 0);
		}
	}
	return State;
}

void SIkkiFormationWindow::Rebuild()
{
	ShownState = DescribeState();
	Lists->ClearChildren();
	const UIkkiFormationComponent* Formation = Component.Get();
	const AIkkiPlayerState* Player = Formation ? Formation->GetPlayer() : nullptr;
	if (!Player)
	{
		ShownState.Reset(); // Joueur pas encore reçu du serveur : on réessaie au prochain passage.
		return;
	}

	const FIkkiFormation Mine = IkkiFormations::GetFormationOf(Player);
	if (Mine.Members.IsEmpty())
	{
		TArray<FIkkiFormation> Formations;
		IkkiFormations::GetAll(*Player->GetWorld(), Formations);
		AddOtherFormations(Formations);
		AddInvitations(*Player);
		return;
	}
	AddMembers(Mine, *Player);
	if (Mine.GetLeader() == Player && Mine.Members.Num() < IkkiFormations::MaxMembers)
	{
		AddInvitations(*Player);
	}
}

void SIkkiFormationWindow::AddOtherFormations(const TArray<FIkkiFormation>& Formations)
{
	AddTitle(TEXT("Formations de la partie"));
	if (Formations.IsEmpty())
	{
		AddRow(TEXT("Aucune pour l'instant."));
	}
	for (const FIkkiFormation& Formation : Formations)
	{
		const TSharedRef<SHorizontalBox> Row = AddRow(FString::Printf(TEXT("%s   %d/%d%s"), *Formation.GetLeader()->GetPlayerName(),
			Formation.Members.Num(), IkkiFormations::MaxMembers, Formation.bLocked ? TEXT("   mot de passe") : TEXT("")));
		if (Formation.Members.Num() < IkkiFormations::MaxMembers)
		{
			Row->AddSlot().AutoWidth()
			[
				SNew(SIkkiButton)
				.Text(FText::FromString(TEXT("Rejoindre")))
				.Width(FormationButtonWidth)
				.OnClicked(FSimpleDelegate::CreateSP(this, &SIkkiFormationWindow::Join, Formation.Id))
			];
		}
	}
}

void SIkkiFormationWindow::AddMembers(const FIkkiFormation& Mine, const AIkkiPlayerState& Player)
{
	AddTitle(FString::Printf(TEXT("Membres   %d/%d%s"), Mine.Members.Num(), IkkiFormations::MaxMembers, Mine.bLocked ? TEXT("   mot de passe") : TEXT("")));
	const bool bLeader = Mine.GetLeader() == &Player;
	for (AIkkiPlayerState* Member : Mine.Members)
	{
		const TSharedRef<SHorizontalBox> Row = AddRow(Member->GetPlayerName() + (Member == Mine.GetLeader() ? TEXT("   (chef)") : TEXT("")));
		if (bLeader && Member != &Player)
		{
			AddPlayerButton(Row, TEXT("Nommer chef"), Member, &UIkkiFormationComponent::ServerMakeLeader);
			AddPlayerButton(Row, TEXT("Exclure"), Member, &UIkkiFormationComponent::ServerKick);
		}
	}
}

void SIkkiFormationWindow::AddInvitations(const AIkkiPlayerState& Player)
{
	AddTitle(TEXT("Joueurs sans formation"));
	TArray<AIkkiPlayerState*> Players;
	IkkiFormations::GetPlayers(*Player.GetWorld(), Players);
	bool bAny = false;
	for (AIkkiPlayerState* Other : Players)
	{
		if (Other != &Player && Other->GetFormation().Id == 0)
		{
			AddPlayerButton(AddRow(Other->GetPlayerName()), TEXT("Inviter"), Other, &UIkkiFormationComponent::ServerInvite);
			bAny = true;
		}
	}
	if (!bAny)
	{
		AddRow(TEXT("Personne d'autre \u00E0 inviter."));
	}
}

void SIkkiFormationWindow::AddTitle(const FString& Text)
{
	Lists->AddSlot().AutoHeight().Padding(0.f, IkkiUiStyle::Spacing * 1.5f, 0.f, IkkiUiStyle::Spacing * 0.5f)
	[
		SNew(STextBlock).Text(FText::FromString(Text)).Font(IkkiUiStyle::ButtonFont()).ColorAndOpacity(IkkiUiStyle::TextDim())
	];
}

TSharedRef<SHorizontalBox> SIkkiFormationWindow::AddRow(const FString& Text)
{
	const TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
		[
			SNew(STextBlock).Text(FText::FromString(Text)).Font(IkkiUiStyle::BodyFont()).ColorAndOpacity(IkkiUiStyle::Text())
		];
	Lists->AddSlot().AutoHeight().Padding(0.f, IkkiUiStyle::Spacing * 0.25f)[ Row ];
	return Row;
}

void SIkkiFormationWindow::AddPlayerButton(const TSharedRef<SHorizontalBox>& Row, const TCHAR* Label, AIkkiPlayerState* Target,
	void (UIkkiFormationComponent::*Action)(AIkkiPlayerState*))
{
	UIkkiFormationComponent* Formation = Component.Get();
	Row->AddSlot().AutoWidth().Padding(IkkiUiStyle::Spacing * 0.5f, 0.f, 0.f, 0.f)
	[
		SNew(SIkkiButton)
		.Text(FText::FromString(Label))
		.Width(FormationButtonWidth)
		.OnClicked(FSimpleDelegate::CreateWeakLambda(Formation, [Formation, Action, WeakTarget = TWeakObjectPtr<AIkkiPlayerState>(Target)]()
		{
			if (AIkkiPlayerState* Player = WeakTarget.Get())
			{
				(Formation->*Action)(Player);
			}
		}))
	];
}

void SIkkiFormationWindow::Create()
{
	if (UIkkiFormationComponent* Formation = Component.Get())
	{
		Formation->ServerCreate(GetPassword());
	}
}

void SIkkiFormationWindow::Join(int32 FormationId)
{
	if (UIkkiFormationComponent* Formation = Component.Get())
	{
		Formation->ServerJoin(FormationId, GetPassword());
	}
}

void SIkkiFormationWindow::Leave()
{
	if (UIkkiFormationComponent* Formation = Component.Get())
	{
		Formation->ServerLeave();
	}
}

FString SIkkiFormationWindow::GetPassword() const
{
	return PasswordBox->GetText().ToString().TrimStartAndEnd().Left(IkkiFormations::MaxPasswordLength);
}

FText SIkkiFormationWindow::GetMessage() const
{
	const UIkkiFormationComponent* Formation = Component.Get();
	const UIkkiWarpComponent* Messages = Formation ? Formation->GetOwner()->FindComponentByClass<UIkkiWarpComponent>() : nullptr;
	return Messages ? FText::FromString(Messages->GetRecentMessage()) : FText::GetEmpty();
}

bool SIkkiFormationWindow::HasFormation() const
{
	const AIkkiPlayerState* Player = Component.IsValid() ? Component->GetPlayer() : nullptr;
	return Player && Player->GetFormation().Id != 0;
}

EVisibility SIkkiFormationWindow::GetCreateVisibility() const
{
	return HasFormation() ? EVisibility::Collapsed : EVisibility::Visible;
}

EVisibility SIkkiFormationWindow::GetLeaveVisibility() const
{
	return HasFormation() ? EVisibility::Visible : EVisibility::Collapsed;
}
