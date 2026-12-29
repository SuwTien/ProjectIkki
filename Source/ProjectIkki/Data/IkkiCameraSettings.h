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

	/** Inverse le haut et le bas de la souris quand on tourne la caméra (choisi par Ced). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	bool bInvertOrbitPitch = true;

	/** Distance de départ de la caméra en vue arrière, en cm (vue normale : 1400). La molette la change. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	float LookBackArmLength = 1800.f;

	/** Distance gagnée ou perdue par cran de molette en vue arrière, en cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	float ZoomStep = 200.f;

	/** Distances minimale et maximale du zoom en vue arrière, en cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	float MinZoomDistance = 700.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	float MaxZoomDistance = 5000.f;

	/**
	 * Retard de suivi (position) en vue arrière : très faible, pour que la caméra tourne autour
	 * de l'avion lui-même et pas autour d'un point resté derrière lui. Plus grand = plus collé.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	float LookBackLocationLagSpeed = 80.f;

	/** Angle maximal vers le haut ou le bas quand on tourne la caméra, en degrés. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	float MaxOrbitPitch = 80.f;

	/** Retard de rotation de la caméra en vue normale (comme avant l'étape 4). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	float FollowRotationLagSpeed = 6.f;

	/** La caméra tourne un peu vers le côté où l'avion tourne : angle à fond de virage, en degrés (0 = jamais). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	float TurnLookYaw = 30.f;

	/** La même chose vers le haut et le bas, quand l'avion monte ou descend. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	float TurnLookPitch = 18.f;

	/** En montant à fond, la caméra descend d'autant (en cm) pour que l'avion ne sorte pas par le bas de l'écran ; en piquant, elle monte. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	float TurnLookHeight = 200.f;

	/** Rapidité de cette rotation (plus petit = plus progressif). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	float TurnLookSpeed = 5.5f;

	/** Douceur en plus à gauche et à droite : le mouvement démarre et s'arrête moins sec (plus petit = plus doux). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	float TurnLookYawSmoothSpeed = 8.f;

	/** En vol à vitesse normale, la caméra est plus proche de l'avion, en cm. Entre deux vitesses, l'écart glisse de l'un à l'autre. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	float CloseFollowDistance = 600.f;

	/** La même chose à vitesse rapide et en boost. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	float FastCloseFollowDistance = 250.f;

	/** La même chose à vitesse lente. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	float SlowCloseFollowDistance = 700.f;

	/** Rapidité de ce rapprochement (plus petit = plus progressif). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	float CloseFollowSpeed = 3.f;

	/** Durée du passage à la vue de la tourelle (l'horizon se redresse), en s. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	float FreeViewBlendTime = 0.35f;

	/** Avion posé : hauteur de la caméra en plus, en cm, pour que l'avion ne gêne pas la vue. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	float GroundExtraHeight = 70.f;

	/** Durée du passage à cette hauteur en se posant, et du retour en décollant, en s. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	float GroundBlendTime = 0.6f;
};
