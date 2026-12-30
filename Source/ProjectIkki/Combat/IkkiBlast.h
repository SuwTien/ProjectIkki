#pragma once

#include "CoreMinimal.h"
#include "Combat/IkkiShotSource.h"

class AActor;
class UIkkiTargetableComponent;
class UWorld;

/** Un tir qui explose : rayon en cm, dégâts au centre, et de quoi savoir qui il blesse. */
struct FIkkiBlast
{
	float Radius = 0.f;
	float Damage = 0.f;
	/** Probabilité de toucher en %, avant l'évasion de chaque cible (IkkiHitRoll). */
	float HitChance = 100.f;
	/** Celui qui a tiré : jamais blessé par son tir, ni les membres de sa formation. */
	AActor* Shooter = nullptr;
	FIkkiShotSource Source;
};

/** Seul endroit des règles d'explosion (dégâts de zone). Le missile dit quand et où, l'image est dans AIkkiExplosion. */
namespace IkkiBlast
{
	/** Vrai si l'explosion peut blesser cette cible : présente, ni le tireur, ni un membre de sa formation. */
	PROJECTIKKI_API bool IsEnemy(const AActor* Shooter, const UIkkiTargetableComponent& Target);

	/** Vrai si la cible est en plein tonneau. */
	PROJECTIKKI_API bool IsDodging(const UIkkiTargetableComponent& Target);

	/** Pareil, au moment où un missile arrive : le tonneau qui l'esquive compte pour son pilote. */
	PROJECTIKKI_API bool DodgesMissile(const UIkkiTargetableComponent& Target);

	/** Blesse tous les ennemis du rayon, un peu moins au bord ; un tonneau esquive, sinon un tirage par cible. Montre l'explosion. */
	PROJECTIKKI_API void Explode(UWorld& World, const FVector& Center, const FIkkiBlast& Blast);
}
