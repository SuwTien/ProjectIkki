#pragma once

#include "CoreMinimal.h"
#include "Data/IkkiItemInstance.h"
#include "Mastery/IkkiMasteryLevel.h"
#include "IkkiLoadout.generated.h"

class UGameInstance;

/** Classe, équipement monté et pilote d'un avion, tels qu'envoyés au serveur puis recopiés à tous. */
USTRUCT()
struct FIkkiLoadout
{
	GENERATED_BODY()

	/** Classes de l'avion (lettres C, B, T, S ; deux pour un hybride), déduites du vaisseau par le serveur ; vide sans vaisseau. */
	UPROPERTY()
	FString AircraftClasses;

	/** Un exemplaire par type d'objet, avec ses bonus (None = case vide). */
	UPROPERTY()
	TArray<FIkkiItemInstance> Equipped;

	/** Niveau du pilote. */
	UPROPERTY()
	int32 PilotLevel = 1;

	/** Points placés par le pilote dans chaque stat (ordre de EIkkiStat). */
	UPROPERTY()
	TArray<int32> StatPoints;

	/** Compétences achetées pour cette classe et leur rang (deux listes de même taille). */
	UPROPERTY()
	TArray<FName> SkillIds;

	UPROPERTY()
	TArray<int32> SkillRanks;

	/** Maîtrises du pilote (niveaux gagnés à l'usage) ; absente = niveau 0. */
	UPROPERTY()
	TArray<FIkkiMasteryLevel> Masteries;

	/** Vaisseau piloté (None = aucun). */
	FName GetShipId() const;

	int32 GetMasteryLevel(FName MasteryId) const;
};

namespace IkkiLocalLoadout
{
	/** Le pilote de ce PC avec ces pièces (une case par type, vaisseau compris) : son niveau, ses points, ses compétences et ses maîtrises. */
	FIkkiLoadout Make(const UGameInstance& GameInstance, const TArray<FIkkiItemInstance>& Equipped);
}

namespace IkkiLoadoutCheck
{
	/**
	 * Serveur : ne garde de l'équipement demandé que ce qui est permis. La classe vient du vaisseau, chaque pièce doit
	 * exister et aller dans sa case et à la classe, le niveau, les points et les compétences rester dans les règles.
	 */
	FIkkiLoadout Validate(const FIkkiLoadout& Requested, const UGameInstance& GameInstance);
}
