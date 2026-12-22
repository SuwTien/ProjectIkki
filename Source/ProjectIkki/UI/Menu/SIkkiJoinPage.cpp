#include "UI/Menu/SIkkiJoinPage.h"

#include "Network/IkkiOnlineSessions.h"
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
	/** Relecture automatique de la liste d'amis, en s. */
	constexpr float JoinPageRefreshInterval = 5.f;
}

void SIkkiJoinPage::Construct(const FArguments& InArgs)
{
	Sessions = InArgs._Sessions;
	// La liste se relit toute seule pendant qu'on est sur la page (Steam la met à jour avec du retard).
	RegisterActiveTimer(JoinPageRefreshInterval, FWidgetActiveTimerDelegate::CreateSP(this, &SIkkiJoinPage::AutoRefresh));

	ChildSlot
	[
		SNew(SIkkiPanel)
		.Title(FText::FromString(TEXT("REJOINDRE UN AMI")))
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SBox)
				.WidthOverride(IkkiUiStyle::ButtonWidth * 1.6f)
				.MaxDesiredHeight(320.f)
				[
					SNew(SScrollBox)
					+ SScrollBox::Slot()[ SAssignNew(FriendList, SVerticalBox) ]
				]
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, IkkiUiStyle::Spacing)
			[
				SNew(STextBlock)
				.Text(this, &SIkkiJoinPage::GetStatusText)
				.Font(IkkiUiStyle::BodyFont())
				.ColorAndOpacity(IkkiUiStyle::TextDim())
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, IkkiUiStyle::Spacing * 0.5f)
			[
				SNew(SIkkiButton)
				.Text(FText::FromString(TEXT("Actualiser")))
				.OnClicked(FSimpleDelegate::CreateSP(this, &SIkkiJoinPage::Refresh))
			]
			// Pour les tests sur un même PC ou en réseau local, sans Steam.
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, IkkiUiStyle::Spacing * 2.f, 0.f, 0.f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, IkkiUiStyle::Spacing, 0.f)
				[
					SNew(SBox)
					.WidthOverride(200.f)
					[
						SAssignNew(AddressBox, SEditableTextBox)
						.Text(FText::FromString(TEXT("127.0.0.1")))
						.Font(IkkiUiStyle::BodyFont())
					]
				]
				+ SHorizontalBox::Slot().AutoWidth()
				[
					SNew(SIkkiButton)
					.Text(FText::FromString(TEXT("Rejoindre par IP")))
					.OnClicked(FSimpleDelegate::CreateSP(this, &SIkkiJoinPage::JoinByAddress))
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

EActiveTimerReturnType SIkkiJoinPage::AutoRefresh(double InCurrentTime, float InDeltaTime)
{
	Refresh();
	return EActiveTimerReturnType::Continue;
}

void SIkkiJoinPage::Refresh()
{
	if (UIkkiOnlineSessions* Online = Sessions.Get())
	{
		Online->RefreshFriends(FIkkiOnFriendsUpdated::CreateSP(this, &SIkkiJoinPage::RebuildFriendList));
	}
}

void SIkkiJoinPage::RebuildFriendList()
{
	FriendList->ClearChildren();
	UIkkiOnlineSessions* Online = Sessions.Get();
	if (!Online)
	{
		return;
	}

	for (const FIkkiFriendEntry& Friend : Online->GetFriends())
	{
		const FUniqueNetIdPtr FriendId = Friend.Id;
		TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
			[
				SNew(STextBlock)
				.Text(FText::FromString(Friend.Name))
				.Font(IkkiUiStyle::BodyFont())
				.ColorAndOpacity(Friend.bInGame ? IkkiUiStyle::Text() : IkkiUiStyle::TextDim())
			];

		// Steam met parfois du temps à dire qu'un ami joue (test du 22/12) : on propose toujours de le rejoindre ;
		// s'il n'héberge pas, un message le dit.
		Row->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, IkkiUiStyle::Spacing, 0.f)
		[
			SNew(STextBlock)
			.Text(FText::FromString(Friend.bInGame ? TEXT("en jeu") : TEXT("en ligne")))
			.Font(IkkiUiStyle::BodyFont())
			.ColorAndOpacity(IkkiUiStyle::TextDim())
		];
		Row->AddSlot().AutoWidth()
		[
			SNew(SIkkiButton)
			.Text(FText::FromString(TEXT("Rejoindre")))
			.OnClicked(FSimpleDelegate::CreateWeakLambda(Online, [Online, FriendId]() { Online->JoinFriend(FriendId); }))
		];

		FriendList->AddSlot().AutoHeight().Padding(0.f, IkkiUiStyle::Spacing * 0.25f)[ Row ];
	}
}

FText SIkkiJoinPage::GetStatusText() const
{
	const UIkkiOnlineSessions* Online = Sessions.Get();
	return Online ? Online->GetStatus() : FText::GetEmpty();
}

void SIkkiJoinPage::JoinByAddress()
{
	if (UIkkiOnlineSessions* Online = Sessions.Get())
	{
		Online->JoinAddress(AddressBox->GetText().ToString().TrimStartAndEnd());
	}
}
