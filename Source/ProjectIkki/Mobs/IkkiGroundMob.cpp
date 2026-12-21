#include "Mobs/IkkiGroundMob.h"

#include "Mobs/IkkiMobWander.h"
#include "World/IkkiTerrainComponent.h"

namespace
{
	/** Distance devant le mob pour mesurer la pente, en cm. */
	constexpr float GroundMobSlopeProbe = 600.f;
	/** Pente maximale affichée (le mob ne se cabre pas à la verticale), en degrés. */
	constexpr float GroundMobMaxPitch = 35.f;
}

AIkkiGroundMob::AIkkiGroundMob()
{
	// Silhouette trapue posée sur le sol (origine au ras du sol) : corps, tourelle, quatre pattes.
	CreateBlock(TEXT("Body"), FVector(0.f, 0.f, 120.f), FVector(4.f, 3.f, 1.2f));
	CreateBlock(TEXT("Turret"), FVector(-40.f, 0.f, 260.f), FVector(1.6f, 1.6f, 0.8f));
	CreateBlock(TEXT("Cannon"), FVector(140.f, 0.f, 270.f), FVector(2.2f, 0.3f, 0.3f));
	CreateBlock(TEXT("LegFL"), FVector(150.f, 170.f, 40.f), FVector(0.9f, 0.6f, 0.8f));
	CreateBlock(TEXT("LegFR"), FVector(150.f, -170.f, 40.f), FVector(0.9f, 0.6f, 0.8f));
	CreateBlock(TEXT("LegBL"), FVector(-150.f, 170.f, 40.f), FVector(0.9f, 0.6f, 0.8f));
	CreateBlock(TEXT("LegBR"), FVector(-150.f, -170.f, 40.f), FVector(0.9f, 0.6f, 0.8f));
}

FIkkiMobLeg AIkkiGroundMob::PickNextLeg(const UIkkiTerrainComponent& Ground, const FVector& From, float Now)
{
	return IkkiMobWander::PickGroundLeg(Ground, Settings, ZoneHalfSize, Roam, From, Now, Random);
}

FVector AIkkiGroundMob::PickSpawnPoint(const UIkkiTerrainComponent& Ground)
{
	return IkkiMobWander::PickGroundSpawnPoint(Ground, Settings, ZoneHalfSize, Roam, Random);
}

float AIkkiGroundMob::GetGroundZ(const FVector& Point) const
{
	const UIkkiTerrainComponent* Ground = GetTerrain();
	return Ground ? Ground->GetHeightAt(Point.X, Point.Y) : Point.Z;
}

FVector AIkkiGroundMob::GetLocationAt(float Now) const
{
	FVector Location = Leg.GetLocation(Now);
	Location.Z = GetGroundZ(Location);
	return Location;
}

FRotator AIkkiGroundMob::GetWantedRotation() const
{
	// Cap vers la fin du chemin, nez qui suit la pente du relief.
	FVector Direction = FVector(Leg.End) - FVector(Leg.Start);
	Direction.Z = 0.f;
	if (Direction.IsNearlyZero())
	{
		return GetActorRotation();
	}
	Direction.Normalize();
	const FVector Here = GetActorLocation();
	const float Rise = GetGroundZ(Here + Direction * GroundMobSlopeProbe) - GetGroundZ(Here - Direction * GroundMobSlopeProbe);
	FRotator Wanted = Direction.Rotation();
	Wanted.Pitch = FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(Rise, 2.f * GroundMobSlopeProbe)), -GroundMobMaxPitch, GroundMobMaxPitch);
	return Wanted;
}
