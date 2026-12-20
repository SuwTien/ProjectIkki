#pragma once

#include "CoreMinimal.h"
#include "IkkiCameraSettings.generated.h"

/** Réglages de la caméra : vue arrière et rotation autour de l'avion (R maintenu). Unités : degrés, s. */
USTRUCT(BlueprintType)
struct PROJECTIKKI_API FIkkiCameraSettings
{
	GENERATED_BODY()

	/** Rapidité du passage en vue arrière et de la rotation à la souris (plus grand = plus rapide). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	float LookBackSpeed = 45.f;

	/** Rapidité du retour en vue normale. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	float TransitionSpeed = 18.f;

	/** Degrés de rotation de la caméra par unité de mouvement de la souris. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	float OrbitSensitivity = 0.35f;

	/** Inverse le haut et le bas de la souris quand on tourne la caméra (essai demandé par Ced). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	bool bInvertOrbitPitch = true;

	/** Angle maximal vers le haut ou le bas quand on tourne la caméra, en degrés. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	float MaxOrbitPitch = 80.f;

	/** Retard de rotation de la caméra en vue normale (comme avant l'étape 4). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	float FollowRotationLagSpeed = 6.f;
};
