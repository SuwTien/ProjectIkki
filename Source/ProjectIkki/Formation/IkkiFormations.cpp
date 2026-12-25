#include "Formation/IkkiFormations.h"

#include "Core/IkkiPlayerState.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"

void IkkiFormations::GetPlayers(const UWorld& World, TArray<AIkkiPlayerState*>& OutPlayers)
{
	OutPlayers.Reset();
	const AGameStateBase* GameState = World.GetGameState();
	if (!GameState)
	{
		return;
	}
	for (APlayerState* State : GameState->PlayerArray)
	{
		if (AIkkiPlayerState* Player = Cast<AIkkiPlayerState>(State))
		{
			OutPlayers.Add(Player);
		}
	}
}

void IkkiFormations::GetAll(const UWorld& World, TArray<FIkkiFormation>& OutFormations)
{
	OutFormations.Reset();
	TArray<AIkkiPlayerState*> Players;
	GetPlayers(World, Players);
	Players.StableSort([](const AIkkiPlayerState& A, const AIkkiPlayerState& B)
	{
		return A.GetFormation().Rank < B.GetFormation().Rank;
	});
	for (AIkkiPlayerState* Player : Players)
	{
		const FIkkiFormationMembership& Membership = Player->GetFormation();
		if (Membership.Id == 0)
		{
			continue;
		}
		FIkkiFormation* Formation = OutFormations.FindByPredicate([&](const FIkkiFormation& Other) { return Other.Id == Membership.Id; });
		if (!Formation)
		{
			Formation = &OutFormations.AddDefaulted_GetRef();
			Formation->Id = Membership.Id;
			Formation->bLocked = Membership.bLocked;
		}
		Formation->Members.Add(Player);
	}
	OutFormations.Sort([](const FIkkiFormation& A, const FIkkiFormation& B) { return A.Id < B.Id; });
}

FIkkiFormation IkkiFormations::GetFormationOf(const AIkkiPlayerState* Player)
{
	if (Player && Player->GetWorld() && Player->GetFormation().Id != 0)
	{
		TArray<FIkkiFormation> Formations;
		GetAll(*Player->GetWorld(), Formations);
		for (const FIkkiFormation& Formation : Formations)
		{
			if (Formation.Id == Player->GetFormation().Id)
			{
				return Formation;
			}
		}
	}
	return FIkkiFormation();
}

bool IkkiFormations::AreTogether(const AIkkiPlayerState* A, const AIkkiPlayerState* B)
{
	return A && B && A->GetFormation().Id != 0 && A->GetFormation().Id == B->GetFormation().Id;
}

bool IkkiFormations::IsLeader(const AIkkiPlayerState* Player)
{
	return Player && GetFormationOf(Player).GetLeader() == Player;
}

FString IkkiFormations::Create(AIkkiPlayerState& Player, const FString& Password)
{
	if (Player.GetFormation().Id != 0)
	{
		return TEXT("Vous \u00EAtes d\u00E9j\u00E0 dans une formation.");
	}
	TArray<FIkkiFormation> Formations;
	GetAll(*Player.GetWorld(), Formations);

	FIkkiFormationMembership Membership;
	Membership.Id = Formations.IsEmpty() ? 1 : Formations.Last().Id + 1;
	Membership.Password = Password.TrimStartAndEnd().Left(MaxPasswordLength);
	Membership.bLocked = !Membership.Password.IsEmpty();
	Player.SetFormation(Membership);
	return FString();
}

FString IkkiFormations::Join(AIkkiPlayerState& Player, int32 FormationId, const FString& Password, bool bInvited)
{
	if (Player.GetFormation().Id != 0)
	{
		return TEXT("Vous \u00EAtes d\u00E9j\u00E0 dans une formation.");
	}
	TArray<FIkkiFormation> Formations;
	GetAll(*Player.GetWorld(), Formations);
	const FIkkiFormation* Formation = Formations.FindByPredicate([&](const FIkkiFormation& Other) { return Other.Id == FormationId; });
	if (!Formation)
	{
		return TEXT("Cette formation n'existe plus.");
	}
	if (Formation->Members.Num() >= MaxMembers)
	{
		return TEXT("Cette formation est compl\u00E8te.");
	}
	// Le dernier rang : le nouveau venu passe après tous les autres.
	FIkkiFormationMembership Membership = Formation->Members.Last()->GetFormation();
	if (Membership.bLocked && !bInvited && !Membership.Password.Equals(Password.TrimStartAndEnd(), ESearchCase::CaseSensitive))
	{
		return Password.IsEmpty() ? TEXT("Cette formation demande un mot de passe.") : TEXT("Mauvais mot de passe.");
	}
	++Membership.Rank;
	Player.SetFormation(Membership);
	return FString();
}

void IkkiFormations::Leave(AIkkiPlayerState& Player)
{
	Player.SetFormation(FIkkiFormationMembership());
}

void IkkiFormations::MakeLeader(AIkkiPlayerState& Member)
{
	const AIkkiPlayerState* Leader = GetFormationOf(&Member).GetLeader();
	if (Leader && Leader != &Member)
	{
		FIkkiFormationMembership Membership = Member.GetFormation();
		Membership.Rank = Leader->GetFormation().Rank - 1;
		Member.SetFormation(Membership);
	}
}
