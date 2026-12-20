#pragma once

#include "CoreMinimal.h"
#include "IkkiCannonSettings.generated.h"

/** Réglages du canon (clic gauche). La portée et le cercle de visée sont dans FIkkiAimSettings. */
USTRUCT(BlueprintType)
struct PROJECTIKKI_API FIkkiCannonSettings
{
	GENERATED_BODY()

	/** Temps entre deux balles, en secondes. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Canon")
	float FireInterval = 0.1f;

	/** Dégâts d'une balle qui touche. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Canon")
	float Damage = 10.f;

	/** Durée d'affichage d'une traînée de balle, en secondes. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Canon")
	float TracerLifetime = 0.08f;
};
