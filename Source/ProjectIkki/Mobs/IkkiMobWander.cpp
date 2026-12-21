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

	/** Point au hasard dans un disque. */
	FVector2D RandomInDisc(const FVector2D& Center, float Radius, FRandomStream& Random)
	{
		const float Angle = Random.FRandRange(0.f, 2.f * PI);
		const float Distance = Radius * FMath::Sqrt(Random.FRand());
		return Center + FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * Distance;
	}

	/** Prochain point vu du ciel : fuite, autour du point du groupe, ou balade libre. Toujours dans la zone. */
	FVector2D PickTarget2D(const FVector& From, const FIkkiMobSettings& Settings, float Limit, const FIkkiMobRoam& Roam, FRandomStream& Random)
	{
		const FVector2D From2D(From.X, From.Y);
		FVector2D Target;
		if (Roam.bFleeing)
		{
			FVector2D Away = (From2D - Roam.FleeFrom).GetSafeNormal();
			if (Away.IsNearlyZero())
			{
				Away = FVector2D(1.f, 0.f);
			}
			Target = From2D + Away.GetRotated(Random.FRandRange(-30.f, 30.f)) * Settings.WanderDistance;
		}
		else if (Roam.Radius > 0.f)
		{
			Target = RandomInDisc(Roam.Home, Roam.Radius, Random);
		}
		else
		{
			Target = From2D + FVector2D(Random.FRandRange(-1.f, 1.f), Random.FRandRange(-1.f, 1.f)).GetSafeNormal() * Random.FRandRange(0.3f, 1.f) * Settings.WanderDistance;
		}
		return FVector2D(FMath::Clamp(Target.X, -Limit, Limit), FMath::Clamp(Target.Y, -Limit, Limit));
	}

	/** Point de départ vu du ciel : près du point du groupe, ou n'importe où dans la zone. */
	FVector2D PickSpawn2D(float Limit, const FIkkiMobRoam& Roam, FRandomStream& Random)
	{
		const FVector2D Spot = Roam.Radius > 0.f ? RandomInDisc(Roam.Home, Roam.Radius, Random)
			: FVector2D(Random.FRandRange(-Limit, Limit), Random.FRandRange(-Limit, Limit));
		return FVector2D(FMath::Clamp(Spot.X, -Limit, Limit), FMath::Clamp(Spot.Y, -Limit, Limit));
	}

	float GetRoamSpeed(const FIkkiMobSettings& Settings, const FIkkiMobRoam& Roam)
	{
		return Settings.Speed * (Roam.bFleeing ? FIkkiMobRoam::FleeSpeedFactor : 1.f);
	}
}

FVector IkkiMobWander::PickSpawnPoint(const UIkkiTerrainComponent& Terrain, const FIkkiMobSettings& Settings, float ZoneHalfSize,
	const FIkkiMobRoam& Roam, FRandomStream& Random)
{
	const FVector2D Spot = PickSpawn2D(FMath::Max(0.f, ZoneHalfSize - Settings.EdgeMargin), Roam, Random);
	const float Ground = Terrain.GetMaxHeightAround(Spot.X, Spot.Y, MobSweepRadius * 4.f);
	return FVector(Spot.X, Spot.Y, Ground + Settings.MinClearance + Random.FRandRange(0.f, Settings.ExtraHeight));
}

FIkkiMobLeg IkkiMobWander::PickLeg(const UWorld& World, const UIkkiTerrainComponent& Terrain, const FIkkiMobSettings& Settings,
	float ZoneHalfSize, const FIkkiMobRoam& Roam, const FVector& From, float Now, FRandomStream& Random)
{
	const float Limit = FMath::Max(0.f, ZoneHalfSize - Settings.EdgeMargin);
	const float Speed = GetRoamSpeed(Settings, Roam);
	for (int32 Attempt = 0; Attempt < MobLegAttempts; ++Attempt)
	{
		const FVector2D Target = PickTarget2D(From, Settings, Limit, Roam, Random);
		FVector To(Target.X, Target.Y, 0.f);

		// Le chemin reste au-dessus du plus haut relief rencontré.
		const float Floor = GetHighestGroundOnPath(Terrain, From, To) + Settings.MinClearance;
		To.Z = Floor + Random.FRandRange(0.f, Settings.ExtraHeight);
		if (From.Z < Floor)
		{
			// Trop bas pour ce chemin : d'abord monter sur place.
			return MakeLeg(From, FVector(From.X, From.Y, To.Z), Speed, Now);
		}
		if (IsPathClear(World, From, To))
		{
			return MakeLeg(From, To, Speed, Now);
		}
	}
	// Rien de libre autour (piliers) : monter un peu, puis réessayer.
	return MakeLeg(From, From + FVector(0.f, 0.f, Settings.MinClearance), Speed, Now);
}

FIkkiMobLeg IkkiMobWander::PickGroundLeg(const UIkkiTerrainComponent& Terrain, const FIkkiMobSettings& Settings,
	float ZoneHalfSize, const FIkkiMobRoam& Roam, const FVector& From, float Now, FRandomStream& Random)
{
	const FVector2D Target = PickTarget2D(From, Settings, FMath::Max(0.f, ZoneHalfSize - Settings.EdgeMargin), Roam, Random);
	const FVector To(Target.X, Target.Y, Terrain.GetHeightAt(Target.X, Target.Y));
	// Durée selon la distance vue du ciel : le relief ne ralentit pas le mob.
	const float Speed = GetRoamSpeed(Settings, Roam);
	FIkkiMobLeg Leg = MakeLeg(From, To, Speed, Now);
	Leg.Duration = FMath::Max(1.f, FVector::Dist2D(From, To) / FMath::Max(1.f, Speed));
	return Leg;
}

FVector IkkiMobWander::PickGroundSpawnPoint(const UIkkiTerrainComponent& Terrain, const FIkkiMobSettings& Settings, float ZoneHalfSize,
	const FIkkiMobRoam& Roam, FRandomStream& Random)
{
	const FVector2D Spot = PickSpawn2D(FMath::Max(0.f, ZoneHalfSize - Settings.EdgeMargin), Roam, Random);
	return FVector(Spot.X, Spot.Y, Terrain.GetHeightAt(Spot.X, Spot.Y));
}
