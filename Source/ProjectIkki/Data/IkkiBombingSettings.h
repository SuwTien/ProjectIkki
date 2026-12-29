#pragma once

#include "CoreMinimal.h"
#include "IkkiBombingSettings.generated.h"

/** Réglages des deux bombardements. Munitions et dégâts en plus, Flux par seconde : Data/Competences.csv ; le reste vient du missile monté. */
USTRUCT(BlueprintType)
struct PROJECTIKKI_API FIkkiBombingSettings
{
	GENERATED_BODY()

	/** Bombardement au sol : angle de chute sous l'horizon, en degrés, toujours le même quelle que soit la position de l'avion (Ced). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bombardement")
	float GroundAngle = 60.f;

	/** Demi-angle du cône dans lequel la salve s'ouvre, en degrés : pas très large (Ced). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bombardement")
	float AirConeHalfAngle = 4.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bombardement")
	float GroundConeHalfAngle = 6.f;

	/** Les deux points de départ des missiles, à cette distance de chaque côté de l'avion, en cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bombardement")
	float LaunchPointOffset = 180.f;

	/** Vitesse des bombes, en cm/s (en l'air : celle du missile monté). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bombardement")
	float GroundSpeed = 25000.f;

	/** Rayon d'explosion, en cm. En l'air, c'est celui du missile monté ; cette valeur ne sert que s'il n'en a pas. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bombardement")
	float AirBlastRadius = 1500.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bombardement")
	float GroundBlastRadius = 2500.f;

	/** Durée de vie des bombes, en s : le temps d'arriver au sol même lâchées du plafond de la zone. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bombardement")
	float GroundLifetime = 30.f;
};
