#pragma once

#include "CoreMinimal.h"
#include "IkkiMissileSettings.generated.h"

/** Réglages d'un lance-missiles (clic droit) et de ses missiles. L'arme montée les remplace (Missiles.csv). Unités : cm, s, degrés. */
USTRUCT(BlueprintType)
struct PROJECTIKKI_API FIkkiMissileSettings
{
	GENERATED_BODY()

	/** Temps de recharge entre deux tirs, en secondes. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Missile")
	float Cooldown = 1.5f;

	/** Portée de poursuite, en cm : cible plus loin au tir, le missile part tout droit ; plus loin en vol, il ne la suit plus. Missile explosif : il explose au bout de cette distance. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Missile")
	float Range = 80000.f;

	/** Vitesse du missile, en cm/s. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Missile")
	float Speed = 16000.f;

	/** Vitesse de virage du missile vers sa cible, en degrés/s. 0 = non guidé : il file droit vers l'endroit où était la cible au tir, et ne part pas sans cible. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Missile")
	float TurnRate = 180.f;

	/** Dégâts à l'impact. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Missile")
	float Damage = 70.f;

	/** Distance à la cible qui compte comme un impact, en cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Missile")
	float HitRadius = 500.f;

	/** Rayon d'explosion, en cm : explose seul près d'un ennemi et blesse tous ceux du rayon. 0 = missile normal, une seule cible. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Missile")
	float BlastRadius = 0.f;

	/**
	 * Si la cible fait un tonneau quand le missile est à moins de cette distance, le missile est perdu :
	 * il ne suit plus personne et ne touchera plus (CONCEPTION.md : un tonneau à temps esquive toujours).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Missile")
	float DodgeDistance = 3000.f;

	/** Durée de vie du missile avant de disparaître, en secondes. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Missile")
	float Lifetime = 6.f;

	/** Tirs à chaque appui, et munitions à chaque tir. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Missile")
	int32 Shots = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Missile")
	int32 Rounds = 1;

	/** Probabilité de toucher en %, précision du pilote comprise, avant l'évasion de la cible (IkkiHitRoll). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Missile")
	float HitChance = 100.f;

	/** Demi-angle d'acquisition : la cible verrouillée doit y être au moment du tir, en degrés. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Missile")
	float AimHalfAngle = 4.f;

	/** Attaque de l'arme elle-même (préfixe, suffixe, enchantements), en %. S'ajoute à celle de l'avion, du pilote et des buffs. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Missile")
	float AttackBonus = 0.f;
};
