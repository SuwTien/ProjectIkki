#pragma once

#include "CoreMinimal.h"

class AIkkiPlayerState;
class UWorld;

/** Une formation vue de n'importe quelle machine : ses membres, le chef en premier. */
struct FIkkiFormation
{
	int32 Id = 0;
	bool bLocked = false;
	TArray<AIkkiPlayerState*> Members;

	AIkkiPlayerState* GetLeader() const { return Members.IsEmpty() ? nullptr : Members[0]; }
};

/**
 * Règles des formations : un chef et jusqu'à cinq autres joueurs. Une formation n'est pas un objet à part :
 * elle existe tant que des joueurs portent son numéro (AIkkiPlayerState), et survit donc au changement de map.
 */
namespace IkkiFormations
{
	constexpr int32 MaxMembers = 6;
	constexpr int32 MaxPasswordLength = 16;

	// Lecture, sur toutes les machines.
	PROJECTIKKI_API void GetPlayers(const UWorld& World, TArray<AIkkiPlayerState*>& OutPlayers);
	PROJECTIKKI_API void GetAll(const UWorld& World, TArray<FIkkiFormation>& OutFormations);
	/** Formation de ce joueur ; sans membre s'il n'en a pas. */
	PROJECTIKKI_API FIkkiFormation GetFormationOf(const AIkkiPlayerState* Player);
	/** Vrai si les deux joueurs sont dans la même formation. */
	PROJECTIKKI_API bool AreTogether(const AIkkiPlayerState* A, const AIkkiPlayerState* B);
	PROJECTIKKI_API bool IsLeader(const AIkkiPlayerState* Player);

	// Changements, sur le serveur. Retour : ce qui empêche l'action, vide = faite.
	PROJECTIKKI_API FString Create(AIkkiPlayerState& Player, const FString& Password);
	/** bInvited : pas de mot de passe à donner. */
	PROJECTIKKI_API FString Join(AIkkiPlayerState& Player, int32 FormationId, const FString& Password, bool bInvited);
	/** Si c'est le chef qui part, le plus ancien membre prend sa place. */
	PROJECTIKKI_API void Leave(AIkkiPlayerState& Player);
	PROJECTIKKI_API void MakeLeader(AIkkiPlayerState& Member);
}
