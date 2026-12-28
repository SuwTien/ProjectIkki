#pragma once

#include "CoreMinimal.h"
#include "IkkiCannonSettings.generated.h"

/** Réglages du canon (clic gauche). La portée de verrouillage est dans FIkkiAimSettings. L'arme montée les remplace (Canons.csv). */
USTRUCT(BlueprintType)
struct PROJECTIKKI_API FIkkiCannonSettings
{
	GENERATED_BODY()

	/** Temps entre deux balles, en secondes. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Canon")
	float FireInterval = 0.1f;

	/** Portée du canon, en cm : la cible verrouillée doit être plus près pour être touchée. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Canon")
	float Range = 40000.f;

	/** Dégâts d'une balle qui touche. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Canon")
	float Damage = 10.f;

	/** Durée d'affichage d'une traînée de balle, en secondes. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Canon")
	float TracerLifetime = 0.08f;

	/** Tirs à chaque appui, et munitions à chaque tir. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Canon")
	int32 Shots = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Canon")
	int32 Rounds = 1;

	/** Probabilité de toucher en %, précision du pilote comprise, avant l'évasion de la cible (IkkiHitRoll). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Canon")
	float HitChance = 100.f;

	/** Demi-angle du cercle de visée : la cible doit y être pour être touchée, en degrés. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Canon")
	float AimHalfAngle = 4.f;

	/** Attaque de l'arme elle-même (préfixe, suffixe, enchantements), en %. S'ajoute à celle de l'avion, du pilote et des buffs. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Canon")
	float AttackBonus = 0.f;
};
