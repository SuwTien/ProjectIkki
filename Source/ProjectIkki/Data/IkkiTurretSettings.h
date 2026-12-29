#pragma once

#include "CoreMinimal.h"
#include "IkkiTurretSettings.generated.h"

/** Réglages du mode tourelle. Dégâts en plus et Flux par seconde : Data/Competences.csv ; portée, cadence et précision : le canon monté. */
USTRUCT(BlueprintType)
struct PROJECTIKKI_API FIkkiTurretSettings
{
	GENERATED_BODY()

	/** Vitesse maximale du canon, en degrés/s : un demi-tour prend un peu plus d'une seconde. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tourelle")
	float TurnRate = 150.f;

	/** Angles limites du canon vers le bas et vers le haut, en degrés. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tourelle")
	float MinPitch = -65.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tourelle")
	float MaxPitch = 85.f;

	/** Degrés parcourus par unité de mouvement de la souris. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tourelle")
	float MouseSensitivity = 0.2f;

	/** Une cible à moins de cet angle du viseur est accrochée toute seule, en degrés. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Accrochage")
	float CatchAngle = 8.f;

	/** Écart qu'il faut forcer à la souris pour décrocher, en degrés. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Accrochage")
	float BreakAngle = 10.f;

	/** Rapidité du retour sur la cible quand on ne force plus. Plus grand = plus dur à décrocher. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Accrochage")
	float EffortRecovery = 4.f;

	/** Temps pendant lequel la cible qu'on vient de lâcher n'est pas reprise toute seule, en s. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Accrochage")
	float ReleaseDelay = 1.f;

	/** Le canon ne touche que s'il est à moins de cet angle du viseur : il doit avoir fini de tourner. En degrés. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tourelle")
	float AlignAngle = 3.f;

	/** Freinage quand l'avion se fige, en cm/s². */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tourelle")
	float BrakeDeceleration = 20000.f;

	/** Rapidité avec laquelle l'avion figé se remet à plat. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tourelle")
	float LevelSpeed = 5.f;

	/** Hauteur de la tourelle au-dessus du centre de l'avion, et longueur du canon, en cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tourelle")
	float PivotHeight = 110.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tourelle")
	float BarrelLength = 320.f;

	/** Envois par seconde de la direction du canon aux autres joueurs. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Reseau")
	float SendRate = 15.f;
};
