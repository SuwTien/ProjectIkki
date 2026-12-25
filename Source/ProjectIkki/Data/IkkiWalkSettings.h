#pragma once

#include "CoreMinimal.h"
#include "IkkiWalkSettings.generated.h"

/** Réglages du personnage de la ville : marche et caméra. Unités : cm, degrés, s. */
USTRUCT(BlueprintType)
struct PROJECTIKKI_API FIkkiWalkSettings
{
	GENERATED_BODY()

	/** Vitesse de marche, en cm/s. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Marche")
	float WalkSpeed = 650.f;

	/** Vitesse de course (touche gardée enfoncée), en cm/s. Au moins la vitesse de marche. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Marche")
	float RunSpeed = 1200.f;

	/** Vitesse à laquelle le personnage se tourne vers où il marche, en degrés/s. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Marche")
	float TurnSpeed = 720.f;

	/** Degrés de rotation de la caméra par unité de mouvement de la souris. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	float LookSensitivity = 0.2f;

	/** Limites de la vue vers le bas et vers le haut. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	float MinPitch = -70.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	float MaxPitch = 30.f;
};
