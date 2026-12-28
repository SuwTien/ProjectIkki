#pragma once

#include "CoreMinimal.h"
#include "IkkiFormationFlightSettings.generated.h"

/** Réglages du vol en formation (accroché au chef). Centimètres, secondes, degrés. */
USTRUCT(BlueprintType)
struct PROJECTIKKI_API FIkkiFormationFlightSettings
{
	GENERATED_BODY()

	/** Il faut être à moins de cette distance du chef pour s'accrocher ; au-delà, on se décroche. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ikki")
	float MaxDistance = 100000.f;

	/** Écart entre deux rangs du V, vers l'arrière et sur le côté. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ikki")
	float BackSpacing = 1400.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ikki")
	float SideSpacing = 1800.f;

	/** Vitesse maximale pour rejoindre sa place, en plus de celle du chef. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ikki")
	float JoinSpeed = 12000.f;

	/** Douceur de l'arrivée à sa place : plus grand = plus vif. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ikki")
	float JoinInterpSpeed = 3.f;

	/** Temps pour prendre l'orientation du chef. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ikki")
	float AlignTime = 1.f;

	/** Saut du chef en une image qui décroche tout le monde (il réapparaît ailleurs). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ikki")
	float LeaderJumpDistance = 10000.f;

	/** Rotation du chef, en degrés/s, au-delà de laquelle c'est une volte-face : on rejoint sa nouvelle place en douceur. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ikki")
	float LeaderFlipRate = 500.f;

	/** Visée pendant le vol en formation : angle maximal de la vue par rapport au nez. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ikki")
	float MaxAimYaw = 40.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ikki")
	float MaxAimPitch = 25.f;
};
