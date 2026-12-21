#pragma once

#include "CoreMinimal.h"
#include "IkkiCannonSettings.generated.h"

/** Réglages du canon (clic gauche). Le cercle de visée et la portée de verrouillage sont dans FIkkiAimSettings. */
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
};
