#pragma once

#include "CoreMinimal.h"
#include "IkkiLandingSettings.generated.h"

/** Réglages pour se poser, rouler au sol et redécoller. Unités : cm, s, degrés. */
USTRUCT(BlueprintType)
struct PROJECTIKKI_API FIkkiLandingSettings
{
	GENERATED_BODY()

	/** Hauteur maximale au-dessus du pad ou du sol pour demander à se poser. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Atterrissage")
	float MaxHeight = 40000.f;

	/** Vitesse de descente : la durée en découle, entre les deux limites. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Atterrissage")
	float DescentSpeed = 6000.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Atterrissage")
	float MinDuration = 1.2f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Atterrissage")
	float MaxDuration = 4.f;

	/** Pente la plus raide où le Tank peut se poser et monter. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Atterrissage")
	float MaxSlope = 50.f;

	/** Le Tank voit « C : se poser » quand il vole plus bas que ça. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Atterrissage")
	float TankHintHeight = 8000.f;

	/** Décollage : montée et durée. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Decollage")
	float TakeOffHeight = 2500.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Decollage")
	float TakeOffDuration = 1.2f;

	/** Montée tout droit quand un obstacle est devant. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Decollage")
	float VerticalTakeOffHeight = 5000.f;

	/** Tank au sol : vitesse en arrière (S) et sur le côté (Q, D). En avant (Z), c'est la vitesse normale de son moteur. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sol")
	float BackwardSpeed = 1500.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sol")
	float SideSpeed = 1500.f;

	/** Les autres avions sur leur pad : vitesse en avant (Z) et en arrière (S), en cm/s. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sol")
	float PadForwardSpeed = 900.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sol")
	float PadBackwardSpeed = 450.f;

	/** Ils tournent avec Q et D, en degrés/s. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sol")
	float PadTurnRate = 90.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sol")
	float GroundAcceleration = 4000.f;

	/** Vitesse maximale à laquelle le Tank posé tourne sur lui-même avec la souris, en degrés/s. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sol")
	float TurnRate = 180.f;

	/** Chute quand le Tank roule dans le vide (bord d'un pad, falaise), en cm/s². */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sol")
	float Gravity = 3000.f;

	/** Rapidité avec laquelle l'avion épouse la pente. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sol")
	float SlopeInterpSpeed = 8.f;

	/** Posé, la souris tourne la vue : degrés par unité de mouvement, et limites vers le bas et le haut. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vue")
	float MouseSensitivity = 0.2f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vue")
	float MinViewPitch = -30.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vue")
	float MaxViewPitch = 60.f;
};
