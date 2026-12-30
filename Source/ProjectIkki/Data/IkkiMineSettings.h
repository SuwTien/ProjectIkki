#pragma once

#include "CoreMinimal.h"
#include "IkkiMineSettings.generated.h"

/** Réglages des mines du Bombardier. Leur nombre et leurs dégâts : Data/Competences.csv. */
USTRUCT(BlueprintType)
struct PROJECTIKKI_API FIkkiMineSettings
{
	GENERATED_BODY()

	/** Première mine à cette distance derrière l'avion, puis une tous les Spacing, en cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mines")
	float FirstDistance = 1500.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mines")
	float Spacing = 3000.f;

	/** Écart sur le côté, une fois à droite, une fois à gauche, en cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mines")
	float SideOffset = 1000.f;

	/** Temps avant qu'une mine puisse exploser, puis temps avant qu'elle disparaisse, en s. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mines")
	float ArmingTime = 0.4f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mines")
	float Lifetime = 20.f;

	/** Un ennemi qui passe à cette distance la fait exploser, en cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mines")
	float TriggerRadius = 4000.f;

	/** Rayon des dégâts, en cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mines")
	float BlastRadius = 6000.f;
};
