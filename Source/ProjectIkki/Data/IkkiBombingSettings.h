#pragma once

#include "CoreMinimal.h"
#include "IkkiBombingSettings.generated.h"

/** Réglages des deux bombardements. Munitions et dégâts en plus, Flux par seconde : Data/Competences.csv ; le reste vient du missile monté. */
USTRUCT(BlueprintType)
struct PROJECTIKKI_API FIkkiBombingSettings
{
	GENERATED_BODY()

	/** Bombardement au sol : angle de chute sous l'horizon, en degrés, toujours le même quelle que soit la position de l'avion (Ced).
	 * Assez plat pour que la salve reste visible devant l'avion ; plus il est plat, plus il faut voler bas pour toucher le sol avant la fin de la portée. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bombardement")
	float GroundAngle = 20.f;

	/** Rayon de la zone couverte au bout de la portée du missile monté, en cm : la salve s'ouvre en cône jusque-là. Petite, pas dispersée (Ced). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bombardement")
	float SpreadAtRange = 4000.f;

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
};
