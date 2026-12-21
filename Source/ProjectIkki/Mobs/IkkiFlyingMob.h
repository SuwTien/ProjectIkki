#pragma once

#include "CoreMinimal.h"
#include "Mobs/IkkiMob.h"
#include "IkkiFlyingMob.generated.h"

/** Mob volant : petite silhouette d'avion qui se balade au-dessus du relief (IkkiMobWander). */
UCLASS()
class PROJECTIKKI_API AIkkiFlyingMob : public AIkkiMob
{
	GENERATED_BODY()

public:
	AIkkiFlyingMob();

protected:
	virtual FIkkiMobLeg PickNextLeg(const UIkkiTerrainComponent& Ground, const FVector& From, float Now) override;
	virtual FVector PickSpawnPoint(const UIkkiTerrainComponent& Ground) override;
};
