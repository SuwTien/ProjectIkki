#include "Mobs/IkkiFlyingMob.h"

#include "Mobs/IkkiMobWander.h"

AIkkiFlyingMob::AIkkiFlyingMob()
{
	// Petite silhouette d'avion, plus petite que celle du joueur.
	CreateBlock(TEXT("Fuselage"), FVector(0.f, 0.f, 0.f), FVector(3.5f, 0.9f, 0.7f));
	CreateBlock(TEXT("Wings"), FVector(-30.f, 0.f, 0.f), FVector(1.2f, 5.5f, 0.12f));
	CreateBlock(TEXT("Fin"), FVector(-150.f, 0.f, 60.f), FVector(0.7f, 0.1f, 1.0f));
}

FIkkiMobLeg AIkkiFlyingMob::PickNextLeg(const UIkkiTerrainComponent& Ground, const FVector& From, float Now)
{
	return IkkiMobWander::PickLeg(*GetWorld(), Ground, Settings, ZoneHalfSize, Roam, From, Now, Random);
}

FVector AIkkiFlyingMob::PickSpawnPoint(const UIkkiTerrainComponent& Ground)
{
	return IkkiMobWander::PickSpawnPoint(Ground, Settings, ZoneHalfSize, Roam, Random);
}
