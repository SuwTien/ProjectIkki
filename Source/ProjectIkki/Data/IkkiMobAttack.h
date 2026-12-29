#pragma once

#include "CoreMinimal.h"
#include "IkkiMobAttack.generated.h"

/** Brique d'attaque programmée (colonne Type de Data/Attaques.csv). Une brique sert à plusieurs attaques. */
UENUM(BlueprintType)
enum class EIkkiMobAttackType : uint8
{
	/** Aucune attaque. */
	None,
	/** BOULE : boule lente et bien visible, tirée là où sera la cible ; on l'esquive en virant ; le tonneau n'y fait rien. */
	Orb,
	/** MISSILE : tir à tête chercheuse qui vire vers l'avion (colonne Virage) ; un tonneau près de lui le fait décrocher. */
	Missile,
	/** KAMIKAZE : le mob fonce lui-même sur l'avion et explose ; on peut le verrouiller et l'abattre pendant qu'il fonce. Arrivé ou raté, il disparaît sans butin, puis réapparaît. */
	Kamikaze
};

/** Une attaque de mob, lue dans Data/Attaques.csv (Id;Type;Degats;Portee;Cadence;VitesseTir;Virage). Unités : cm, s, degrés. */
USTRUCT(BlueprintType)
struct PROJECTIKKI_API FIkkiMobAttack
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attaque")
	FName Id;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attaque")
	EIkkiMobAttackType Type = EIkkiMobAttackType::None;

	/** Dégâts d'un tir qui touche. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attaque")
	float Damage = 20.f;

	/** Portée : un mob agressif repère un joueur plus près, et tire tant qu'il est à cette distance, en cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attaque")
	float Range = 60000.f;

	/** Temps entre deux tirs, en s. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attaque")
	float FireInterval = 2.f;

	/** Vitesse du tir, en cm/s (l'avion vole à 5000, 14000 en boost). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attaque")
	float ShotSpeed = 9000.f;

	/** Rayon dans lequel le tir touche l'avion, en cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attaque")
	float HitRadius = 500.f;

	/** Virage du tir à tête chercheuse, en degrés par seconde (0 = tout droit). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attaque")
	float TurnRate = 0.f;

	bool IsHoming() const { return TurnRate > 0.f; }

	/** Durée de vie d'un tir : de quoi parcourir une fois et demie la portée. */
	float GetShotLifetime() const { return ShotSpeed > 0.f ? 1.5f * Range / ShotSpeed : 0.f; }
};
