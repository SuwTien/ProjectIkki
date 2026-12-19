#pragma once

#include "CoreMinimal.h"
#include "IkkiFlightSettings.generated.h"

/**
 * Réglages du vol de base. Unités Unreal : centimètres, secondes, degrés.
 * Plus tard, chaque classe d'avion (C, B, S, T) aura ses propres valeurs dans un Data Asset.
 */
USTRUCT(BlueprintType)
struct PROJECTIKKI_API FIkkiFlightSettings
{
	GENERATED_BODY()

	/** Vitesse lente (S maintenu), en cm/s. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vitesse")
	float SlowSpeed = 2500.f;

	/** Vitesse normale (aucune touche), en cm/s. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vitesse")
	float NormalSpeed = 5000.f;

	/** Vitesse rapide (Z maintenu), en cm/s. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vitesse")
	float FastSpeed = 9000.f;

	/** Accélération et freinage vers la vitesse visée, en cm/s². */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vitesse")
	float Acceleration = 4000.f;

	/** Vitesse de virage maximale (lacet), en degrés/s. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pilotage")
	float MaxYawRate = 70.f;

	/** Vitesse de montée/descente maximale (tangage), en degrés/s. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pilotage")
	float MaxPitchRate = 70.f;

	/** Angle maximal du nez vers le haut ou le bas, en degrés. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pilotage")
	float MaxPitchAngle = 80.f;

	/** Inclinaison maximale dans les virages, en degrés. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pilotage")
	float MaxBankAngle = 60.f;

	/** Rapidité avec laquelle l'avion prend son inclinaison. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pilotage")
	float BankInterpSpeed = 4.f;

	/** Sensibilité de la souris : part du cercle de pilotage parcourue par unité de mouvement. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Souris")
	float MouseSensitivity = 0.0055f;

	/** Zone morte au centre du cercle de pilotage (0 à 1). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Souris")
	float DeadZone = 0.08f;

	/** Après un choc contre le sol, le nez remonte au moins à cet angle (degrés). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Collision")
	float GroundBouncePitch = 15.f;

	/** Part de la vitesse conservée après un choc de face (0 à 1) ; un choc rasant en coûte moins. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Collision")
	float ImpactSpeedFactor = 0.6f;

	/** Un choc contre un mur fait rebondir l'avion s'il est au moins aussi frontal que ça (0 = rasant, 1 = de face). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Collision")
	float WallBounceMinFrontal = 0.25f;

	/** Inverse l'axe vertical de la souris. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Souris")
	bool bInvertPitch = false;
};
