#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Combat/IkkiShotSource.h"
#include "IkkiMissileHitComponent.generated.h"

/**
 * Seul endroit qui dit quelle machine décide qu'un missile de joueur (ou son explosion) blesse, et qui l'applique.
 * Chaque missile vole sur toutes les machines ; toutes appellent ApplyHit, une seule compte :
 * - mob : le serveur ;
 * - avion d'un joueur : la machine de son pilote, pour que son tonneau et ses virages comptent tels qu'il les voit. Elle l'annonce au serveur.
 */
UCLASS(ClassGroup = (Ikki), meta = (BlueprintSpawnableComponent))
class PROJECTIKKI_API UIkkiMissileHitComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UIkkiMissileHitComponent();

	/** Un missile de Shooter a touché Target sur cette machine : retire la vie si c'est elle qui décide, sinon rien. */
	static void ApplyHit(AActor& Target, float Damage, AActor* Shooter, const FIkkiShotSource& Source);

private:
	/** Pilote touché vers serveur : ce missile m'a eu. */
	UFUNCTION(Server, Reliable)
	void ServerReportHit(AActor* Shooter, float Damage, const FIkkiShotSource& Source);

	/** Serveur : XP de maîtrise du tireur, puis dégâts. */
	static void Hurt(AActor& Target, float Damage, AActor* Shooter, const FIkkiShotSource& Source);
};
