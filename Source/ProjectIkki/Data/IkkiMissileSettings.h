#pragma once

#include "CoreMinimal.h"
#include "IkkiMissileSettings.generated.h"

/** Réglages d'un lance-missiles (clic droit) et de ses missiles. Unités : cm, s, degrés. */
USTRUCT(BlueprintType)
struct PROJECTIKKI_API FIkkiMissileSettings
{
	GENERATED_BODY()

	/** Temps de recharge entre deux tirs, en secondes. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Missile")
	float Cooldown = 1.5f;

	/** Portée de tir guidé, en cm : au-delà, le missile part tout droit même si la cible verrouillée est dans le cercle. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Missile")
	float Range = 80000.f;

	/** Vitesse du missile, en cm/s. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Missile")
	float Speed = 16000.f;

	/** Vitesse de virage du missile vers sa cible, en degrés/s. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Missile")
	float TurnRate = 180.f;

	/** Dégâts à l'impact. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Missile")
	float Damage = 70.f;

	/** Distance à la cible qui compte comme un impact, en cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Missile")
	float HitRadius = 500.f;

	/**
	 * Si la cible fait un tonneau quand le missile est à moins de cette distance, le missile est perdu :
	 * il ne suit plus personne et ne touchera plus (CONCEPTION.md : un tonneau à temps esquive toujours).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Missile")
	float DodgeDistance = 3000.f;

	/** Durée de vie du missile avant de disparaître, en secondes. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Missile")
	float Lifetime = 6.f;
};
