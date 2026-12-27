#pragma once

#include "CoreMinimal.h"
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

	/** Un identifiant par type d'objet (None = case vide). */
	UPROPERTY()
	TArray<FName> Equipped;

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

	/** Vaisseau piloté (None = aucun). */
	FName GetShipId() const;
};

namespace IkkiLoadoutCheck
{
	/**
	 * Serveur : ne garde de l'équipement demandé que ce qui est permis. La classe vient du vaisseau, chaque pièce doit
	 * exister et aller dans sa case et à la classe, le niveau, les points et les compétences rester dans les règles.
	 */
	FIkkiLoadout Validate(const FIkkiLoadout& Requested, const UGameInstance& GameInstance);
}
