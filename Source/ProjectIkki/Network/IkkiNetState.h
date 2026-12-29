#pragma once

#include "CoreMinimal.h"
#include "Engine/NetSerialization.h"
#include "IkkiNetState.generated.h"

/** État compact d'un avion, envoyé plusieurs fois par seconde. */
USTRUCT()
struct PROJECTIKKI_API FIkkiNetState
{
	GENERATED_BODY()

	/** Heure de l'envoi, sur l'horloge du joueur qui pilote, en s. */
	UPROPERTY()
	float Time = 0.f;

	UPROPERTY()
	FVector_NetQuantize Location = FVector::ZeroVector;

	UPROPERTY()
	FVector_NetQuantize Velocity = FVector::ZeroVector;

	/** Orientation de l'avion (le nez), sans l'inclinaison visuelle. */
	UPROPERTY()
	FRotator Rotation = FRotator::ZeroRotator;

	/** Inclinaison visuelle (virage, strafe, tonneau), en degrés. */
	UPROPERTY()
	float VisualRoll = 0.f;

	/** Nez du modèle levé ou baissé (montée, descente), en degrés. */
	UPROPERTY()
	float VisualPitch = 0.f;

	/** Nez du modèle tourné vers le côté du virage, en degrés. */
	UPROPERTY()
	float VisualYaw = 0.f;
};
