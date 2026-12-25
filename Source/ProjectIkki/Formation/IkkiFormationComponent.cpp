#include "Formation/IkkiFormationComponent.h"

#include "Core/IkkiPlayerController.h"
#include "Core/IkkiPlayerState.h"
#include "Formation/IkkiFormations.h"
#include "Network/IkkiWarpComponent.h"

namespace
{
	/** Durée des messages de formation, en s. */
	constexpr float FormationMessageDuration = 5.f;
}

UIkkiFormationComponent::UIkkiFormationComponent()
{
	SetIsReplicatedByDefault(true);
}

AIkkiPlayerState* UIkkiFormationComponent::GetPlayer() const
{
	const APlayerController* Controller = Cast<APlayerController>(GetOwner());
	return Controller ? Controller->GetPlayerState<AIkkiPlayerState>() : nullptr;
}

void UIkkiFormationComponent::Tell(const AIkkiPlayerState* Player, const FString& Text)
{
	const APlayerController* Controller = Player ? Player->GetPlayerController() : nullptr;
	if (UIkkiWarpComponent* Messages = Controller ? Controller->FindComponentByClass<UIkkiWarpComponent>() : nullptr)
	{
		Messages->ClientShowMessage(Text, FormationMessageDuration);
	}
}

void UIkkiFormationComponent::TellAll(const FIkkiFormation& Formation, const FString& Text)
{
	for (const AIkkiPlayerState* Member : Formation.Members)
	{
		Tell(Member, Text);
	}
}

bool UIkkiFormationComponent::HasPendingInvite() const
{
	return InviteFormationId != 0 && FPlatformTime::Seconds() < InviteDeadline;
}

bool UIkkiFormationComponent::CanCommand(const AIkkiPlayerState* Member) const
{
	const AIkkiPlayerState* Player = GetPlayer();
	return Player && Member && Member != Player && Member->GetFormation().Id == Player->GetFormation().Id && IkkiFormations::IsLeader(Player);
}

void UIkkiFormationComponent::ServerCreate_Implementation(const FString& Password)
{
	if (AIkkiPlayerState* Player = GetPlayer())
	{
		const FString Error = IkkiFormations::Create(*Player, Password);
		Tell(Player, Error.IsEmpty() ? FString(TEXT("Formation cr\u00E9\u00E9e.")) : Error);
	}
}

void UIkkiFormationComponent::ServerJoin_Implementation(int32 FormationId, const FString& Password)
{
	AIkkiPlayerState* Player = GetPlayer();
	if (!Player)
	{
		return;
	}
	const FString Error = IkkiFormations::Join(*Player, FormationId, Password, false);
	if (!Error.IsEmpty())
	{
		Tell(Player, Error);
		return;
	}
	TellAll(IkkiFormations::GetFormationOf(Player), FString::Printf(TEXT("%s a rejoint la formation."), *Player->GetPlayerName()));
}

void UIkkiFormationComponent::LeaveAndTell(AIkkiPlayerState& Player, const TCHAR* Reason)
{
	const int32 FormationId = Player.GetFormation().Id;
	if (FormationId == 0)
	{
		return;
	}
	const FIkkiFormation Before = IkkiFormations::GetFormationOf(&Player);
	IkkiFormations::Leave(Player);

	FString Text = FString::Printf(TEXT("%s %s"), *Player.GetPlayerName(), Reason);
	if (Before.GetLeader() == &Player && Before.Members.Num() > 1)
	{
		Text += FString::Printf(TEXT(" %s devient chef."), *Before.Members[1]->GetPlayerName());
	}
	TellAll(Before, Text);
}

void UIkkiFormationComponent::ServerLeave_Implementation()
{
	NotifyPlayerLeft();
}

void UIkkiFormationComponent::NotifyPlayerLeft()
{
	if (AIkkiPlayerState* Player = GetPlayer())
	{
		LeaveAndTell(*Player, TEXT("a quitt\u00E9 la formation."));
	}
}

void UIkkiFormationComponent::ServerKick_Implementation(AIkkiPlayerState* Member)
{
	if (CanCommand(Member))
	{
		LeaveAndTell(*Member, TEXT("a \u00E9t\u00E9 exclu de la formation."));
	}
}

void UIkkiFormationComponent::ServerMakeLeader_Implementation(AIkkiPlayerState* Member)
{
	if (CanCommand(Member))
	{
		IkkiFormations::MakeLeader(*Member);
		TellAll(IkkiFormations::GetFormationOf(Member), FString::Printf(TEXT("%s devient chef de la formation."), *Member->GetPlayerName()));
	}
}

void UIkkiFormationComponent::ServerInvite_Implementation(AIkkiPlayerState* Invited)
{
	AIkkiPlayerState* Player = GetPlayer();
	APlayerController* InvitedController = Invited ? Invited->GetPlayerController() : nullptr;
	UIkkiFormationComponent* InvitedFormation = InvitedController ? InvitedController->FindComponentByClass<UIkkiFormationComponent>() : nullptr;
	if (!Player || !InvitedFormation || Invited == Player)
	{
		return;
	}
	const FString& Name = Invited->GetPlayerName();
	if (Invited->GetFormation().Id != 0)
	{
		Tell(Player, FString::Printf(TEXT("%s est d\u00E9j\u00E0 dans une formation."), *Name));
		return;
	}
	if (InvitedFormation->HasPendingInvite() || !InvitedController->HasClientLoadedCurrentWorld())
	{
		Tell(Player, FString::Printf(TEXT("%s ne peut pas r\u00E9pondre pour l'instant."), *Name));
		return;
	}
	if (Player->GetFormation().Id == 0)
	{
		IkkiFormations::Create(*Player, FString());
	}
	const FIkkiFormation Formation = IkkiFormations::GetFormationOf(Player);
	if (Formation.GetLeader() != Player || Formation.Members.Num() >= IkkiFormations::MaxMembers)
	{
		Tell(Player, Formation.GetLeader() != Player ? TEXT("Seul le chef peut inviter.") : TEXT("La formation est compl\u00E8te."));
		return;
	}

	InvitedFormation->InviteFormationId = Formation.Id;
	InvitedFormation->InviteDeadline = FPlatformTime::Seconds() + InviteDuration;
	InvitedFormation->Inviter = Player;
	Tell(Player, FString::Printf(TEXT("Invitation envoy\u00E9e \u00E0 %s."), *Name));
	InvitedFormation->ClientAskJoin(Player->GetPlayerName());
}

void UIkkiFormationComponent::ClientAskJoin_Implementation(const FString& InviterName)
{
	AIkkiPlayerController* Controller = Cast<AIkkiPlayerController>(GetOwner());
	if (!Controller || Controller->HasQuestion())
	{
		ServerAnswerInvite(false); // Déjà une question ouverte (portail) : on ne répond pas à sa place.
		return;
	}
	Controller->OpenQuestion(FText::FromString(TEXT("FORMATION")),
		FText::FromString(FString::Printf(TEXT("%s vous invite dans sa formation.\nAcceptez-vous ?"), *InviterName)),
		[WeakThis = TWeakObjectPtr<UIkkiFormationComponent>(this)](bool bAccepted)
		{
			if (UIkkiFormationComponent* Self = WeakThis.Get())
			{
				Self->ServerAnswerInvite(bAccepted);
			}
		});
}

void UIkkiFormationComponent::ServerAnswerInvite_Implementation(bool bAccepted)
{
	AIkkiPlayerState* Player = GetPlayer();
	const int32 FormationId = InviteFormationId;
	const bool bInTime = HasPendingInvite();
	InviteFormationId = 0;
	if (!Player || FormationId == 0)
	{
		return;
	}
	if (!bAccepted)
	{
		Tell(Inviter.Get(), FString::Printf(TEXT("%s n'a pas accept\u00E9 l'invitation."), *Player->GetPlayerName()));
		return;
	}
	const FString Error = bInTime ? IkkiFormations::Join(*Player, FormationId, FString(), true) : FString(TEXT("L'invitation a expir\u00E9."));
	if (!Error.IsEmpty())
	{
		Tell(Player, Error);
		return;
	}
	TellAll(IkkiFormations::GetFormationOf(Player), FString::Printf(TEXT("%s a rejoint la formation."), *Player->GetPlayerName()));
}
