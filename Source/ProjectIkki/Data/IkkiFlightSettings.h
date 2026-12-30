#pragma once

#include "CoreMinimal.h"
#include "IkkiFlightSettings.generated.h"

/**
 * Réglages du vol de base. Unités Unreal : centimètres, secondes, degrés.
 * Le moteur monté (Moteurs.csv) remplace les vitesses et les maniabilités ; la fiche de l'avion les multiplie.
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

	/** Accélération, et freinage quand S est maintenu, en cm/s². */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vitesse")
	float Acceleration = 4000.f;

	/** Inertie : boost ou Z relâché, l'avion met ce temps, en s, pour redescendre de la vitesse de boost à la vitesse normale (0 = freine comme avec S). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vitesse", meta = (ClampMin = "0"))
	float CoastTime = 4.f;

	/** Pour passer de la marche avant à la marche arrière et revenir, en cm/s² (compétence MARCHE_ARRIERE). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vitesse")
	float ReverseAcceleration = 8000.f;

	/** Maniabilité : virage maximal (lacet et tangage) à vitesse lente, en degrés/s. Entre deux vitesses, elle glisse de l'une à l'autre. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pilotage")
	float SlowTurnRate = 60.f;

	/** La même à vitesse normale. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pilotage")
	float NormalTurnRate = 70.f;

	/** La même à vitesse rapide. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pilotage")
	float FastTurnRate = 45.f;

	/** La même à pleine vitesse de boost. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pilotage")
	float BoostTurnRate = 25.f;

	/** Quand l'avion accélère, sa maniabilité baisse en douceur, sur environ cette durée, en s (0 = tout de suite). Elle remonte sans attendre. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pilotage", meta = (ClampMin = "0"))
	float TurnRateDropTime = 0.5f;

	/** En haut-bas, l'avion tourne ce nombre de fois plus vite qu'à gauche ou à droite (1 = pareil). Trajectoire seulement : le nez et la caméra ne bougent pas plus. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pilotage")
	float PitchRateFactor = 1.3f;

	/** Inclinaison maximale dans les virages, en degrés. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pilotage")
	float MaxBankAngle = 80.f;

	/** Le nez du modèle se lève ou plonge jusqu'à cet angle quand on monte ou descend, en degrés. Visuel seulement. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pilotage")
	float MaxVisualPitch = 15.f;

	/** Dans un virage à la souris, le nez du modèle pointe en plus vers le côté du virage, jusqu'à cet angle, en degrés. Visuel seulement. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pilotage")
	float MaxVisualYaw = 10.f;

	/** Répartition de cet angle : 1 = suit la souris, plus grand = vient surtout en fin de mouvement. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pilotage")
	float VisualYawCurve = 1.5f;

	/** Précocité du roulis dans un virage à la souris : 1 = suit la souris, plus petit = penche fort dès un petit mouvement. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pilotage")
	float TurnBankCurve = 0.45f;

	/** Rapidité de ce roulis (plus grand = plus vif). Le strafe a la sienne. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pilotage")
	float TurnBankInterpSpeed = 8.f;

	/** Lourdeur du virage, donnée par le vaisseau (Fiches.csv, 1 = normal) : retarde la direction, que l'inclinaison suit, et ralentit la caméra. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pilotage")
	float TurnHeaviness = 1.f;

	/** Petit retard, en s, avant que l'avion se penche et lève le nez à la souris : le départ est doux au lieu d'être instantané. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pilotage")
	float LeanDelay = 0.12f;

	/** Vaisseau lourd : retard, en s, avec lequel sa direction suit la souris, pour chaque tranche de 100 % de lourdeur au-dessus de la normale. L'inclinaison suit cette direction. Le virage maximal ne change pas. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pilotage")
	float HeavyTurnDelay = 0.6f;

	/** Précocité du nez qui se lève ou plonge (montées et descentes) : 1 = suit la souris, plus petit = penche fort dès un petit mouvement. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pilotage")
	float BankCurve = 0.6f;

	/** Rapidité du nez du modèle, et du retour à plat en formation ou à l'atterrissage. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pilotage")
	float BankInterpSpeed = 6.f;

	/** Sensibilité de la souris : part du cercle de pilotage parcourue par unité de mouvement. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Souris")
	float MouseSensitivity = 0.0045f;

	/** Zone morte au centre du cercle de pilotage (0 à 1). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Souris")
	float DeadZone = 0.0375f;

	/** Réponse du pilotage au-delà de la zone morte : 1 = proportionnelle, plus haut = plus douce près du centre. Le bord du cercle reste le virage maximal. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Souris", meta = (ClampMin = "1.0"))
	float SteerCurve = 1.6f;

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
