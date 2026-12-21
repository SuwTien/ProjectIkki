#pragma once

#include "CoreMinimal.h"
#include "Mobs/IkkiMob.h"
#include "IkkiGroundMob.generated.h"

/**
 * Mob au sol : une bête trapue qui roule sur le relief et suit la pente. Son chemin est en ligne droite vu du ciel ;
 * chaque machine pose le mob sur le relief (reconstruit chez chacun), rien de plus ne passe par le réseau.
 */
UCLASS()
class PROJECTIKKI_API AIkkiGroundMob : public AIkkiMob
{
	GENERATED_BODY()

public:
	AIkkiGroundMob();

protected:
	virtual FIkkiMobLeg PickNextLeg(const UIkkiTerrainComponent& Ground, const FVector& From, float Now) override;
	virtual FVector PickSpawnPoint(const UIkkiTerrainComponent& Ground) override;
	virtual FVector GetLocationAt(float Now) const override;
	virtual FRotator GetWantedRotation() const override;

private:
	/** Hauteur du sol sous ce point (relief), ou celle du chemin si le relief n'est pas encore là. */
	float GetGroundZ(const FVector& Point) const;
};
