#include "Mobs/IkkiMobWander.h"

#include "CollisionQueryParams.h"
#include "Engine/World.h"
#include "World/IkkiTerrainComponent.h"

namespace
{
	/** Pas entre deux mesures du relief le long d'un chemin, en cm. */
	constexpr float MobPathSampleStep = 3000.f;
	/** Rayon du mob pour ne pas frôler le décor (piliers), en cm. */
	constexpr float MobSweepRadius = 800.f;
	constexpr int32 MobLegAttempts = 8;

	float GetHighestGroundOnPath(const UIkkiTerrainComponent& Terrain, const FVector& From, const FVector& To)
	{
		const int32 Steps = FMath::Max(1, FMath::CeilToInt(FVector::Dist2D(From, To) / MobPathSampleStep));
		float Highest = -BIG_NUMBER;
		for (int32 Step = 0; Step <= Steps; ++Step)
		{
			const FVector Point = FMath::Lerp(From, To, float(Step) / Steps);
			Highest = FMath::Max(Highest, Terrain.GetHeightAt(Point.X, Point.Y));
		}
		return Highest;
	}

	bool IsPathClear(const UWorld& World, const FVector& From, const FVector& To)
	{
		// Seulement le décor fixe (piliers, relief, murs des bords) : ni les avions ni les autres mobs.
		FHitResult Hit;
		return !World.SweepSingleByObjectType(Hit, From, To, FQuat::Identity, FCollisionObjectQueryParams(ECC_WorldStatic), FCollisionShape::MakeSphere(MobSweepRadius));
	}

	FIkkiMobLeg MakeLeg(const FVector& From, const FVector& To, float Speed, float Now)
	{
		FIkkiMobLeg Leg;
		Leg.Start = From;
		Leg.End = To;
		Leg.StartTime = Now;
		Leg.Duration = FMath::Max(1.f, FVector::Dist(From, To) / FMath::Max(1.f, Speed));
		return Leg;
	}
}

FVector IkkiMobWander::PickSpawnPoint(const UIkkiTerrainComponent& Terrain, const FIkkiMobSettings& Settings, float ZoneHalfSize, FRandomStream& Random)
{
	const float Limit = FMath::Max(0.f, ZoneHalfSize - Settings.EdgeMargin);
	const float X = Random.FRandRange(-Limit, Limit);
	const float Y = Random.FRandRange(-Limit, Limit);
	const float Ground = Terrain.GetMaxHeightAround(X, Y, MobSweepRadius * 4.f);
	return FVector(X, Y, Ground + Settings.MinClearance + Random.FRandRange(0.f, Settings.ExtraHeight));
}

FIkkiMobLeg IkkiMobWander::PickLeg(const UWorld& World, const UIkkiTerrainComponent& Terrain, const FIkkiMobSettings& Settings,
	float ZoneHalfSize, const FVector& From, float Now, FRandomStream& Random)
{
	const float Limit = FMath::Max(0.f, ZoneHalfSize - Settings.EdgeMargin);
	for (int32 Attempt = 0; Attempt < MobLegAttempts; ++Attempt)
	{
		const FVector2D Offset = FVector2D(Random.FRandRange(-1.f, 1.f), Random.FRandRange(-1.f, 1.f)).GetSafeNormal() * Random.FRandRange(0.3f, 1.f) * Settings.WanderDistance;
		FVector To(FMath::Clamp(From.X + Offset.X, -Limit, Limit), FMath::Clamp(From.Y + Offset.Y, -Limit, Limit), 0.f);

		// Le chemin reste au-dessus du plus haut relief rencontré.
		const float Floor = GetHighestGroundOnPath(Terrain, From, To) + Settings.MinClearance;
		To.Z = Floor + Random.FRandRange(0.f, Settings.ExtraHeight);
		if (From.Z < Floor)
		{
			// Trop bas pour ce chemin : d'abord monter sur place.
			return MakeLeg(From, FVector(From.X, From.Y, To.Z), Settings.Speed, Now);
		}
		if (IsPathClear(World, From, To))
		{
			return MakeLeg(From, To, Settings.Speed, Now);
		}
	}
	// Rien de libre autour (piliers) : monter un peu, puis réessayer.
	return MakeLeg(From, From + FVector(0.f, 0.f, Settings.MinClearance), Settings.Speed, Now);
}

FIkkiMobLeg IkkiMobWander::PickGroundLeg(const UIkkiTerrainComponent& Terrain, const FIkkiMobSettings& Settings,
	float ZoneHalfSize, const FVector& From, float Now, FRandomStream& Random)
{
	const float Limit = FMath::Max(0.f, ZoneHalfSize - Settings.EdgeMargin);
	const FVector2D Offset = FVector2D(Random.FRandRange(-1.f, 1.f), Random.FRandRange(-1.f, 1.f)).GetSafeNormal() * Random.FRandRange(0.3f, 1.f) * Settings.WanderDistance;
	FVector To(FMath::Clamp(From.X + Offset.X, -Limit, Limit), FMath::Clamp(From.Y + Offset.Y, -Limit, Limit), 0.f);
	To.Z = Terrain.GetHeightAt(To.X, To.Y);
	// Durée selon la distance vue du ciel : le relief ne ralentit pas le mob.
	FIkkiMobLeg Leg = MakeLeg(From, To, Settings.Speed, Now);
	Leg.Duration = FMath::Max(1.f, FVector::Dist2D(From, To) / FMath::Max(1.f, Settings.Speed));
	return Leg;
}

FVector IkkiMobWander::PickGroundSpawnPoint(const UIkkiTerrainComponent& Terrain, const FIkkiMobSettings& Settings, float ZoneHalfSize, FRandomStream& Random)
{
	const float Limit = FMath::Max(0.f, ZoneHalfSize - Settings.EdgeMargin);
	const float X = Random.FRandRange(-Limit, Limit);
	const float Y = Random.FRandRange(-Limit, Limit);
	return FVector(X, Y, Terrain.GetHeightAt(X, Y));
}
