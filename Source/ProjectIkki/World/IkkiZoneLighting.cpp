#include "World/IkkiZoneLighting.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SkyLightComponent.h"
#include "Data/IkkiZoneSettings.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/SkyLight.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Components/SkyAtmosphereComponent.h"

namespace
{
	/** Acteur du niveau de ce type, ou un nouveau, propre à cette machine. */
	template <typename TActor>
	TActor* FindOrSpawnLocal(UWorld* World, const FTransform& Transform, TFunctionRef<void(TActor*)> SetupBeforeSpawn)
	{
		if (TActorIterator<TActor> Existing(World); Existing)
		{
			return *Existing;
		}
		TActor* Actor = World->SpawnActorDeferred<TActor>(TActor::StaticClass(), Transform);
		Actor->SetReplicates(false); // Sinon doublé chez les joueurs.
		SetupBeforeSpawn(Actor);
		Actor->FinishSpawning(Transform);
		return Actor;
	}
}

void IkkiZoneLighting::Apply(UWorld* World, const FIkkiZoneSettings& Zone)
{
	const FRotator SunRotation(-Zone.SunHeight, Zone.SunDirection, 0.f);
	ADirectionalLight* Sun = FindOrSpawnLocal<ADirectionalLight>(World, FTransform(SunRotation), [](ADirectionalLight* NewSun)
	{
		if (UDirectionalLightComponent* SunLight = Cast<UDirectionalLightComponent>(NewSun->GetLightComponent()))
		{
			SunLight->SetMobility(EComponentMobility::Movable);
			SunLight->SetAtmosphereSunLight(true);
		}
	});
	if (UDirectionalLightComponent* SunLight = Cast<UDirectionalLightComponent>(Sun->GetLightComponent()))
	{
		if (SunLight->Mobility == EComponentMobility::Movable)
		{
			Sun->SetActorRotation(SunRotation);
			SunLight->SetLightColor(Zone.SunColor);
			SunLight->SetIntensity(Zone.SunIntensity);
		}
	}

	FindOrSpawnLocal<ASkyAtmosphere>(World, FTransform::Identity, [](ASkyAtmosphere*) {});

	FindOrSpawnLocal<ASkyLight>(World, FTransform::Identity, [](ASkyLight* NewSky)
	{
		if (USkyLightComponent* SkyLight = NewSky->GetLightComponent())
		{
			SkyLight->SetMobility(EComponentMobility::Movable);
			SkyLight->bRealTimeCapture = true;
		}
	});

	if (Zone.FogDensity > 0.f)
	{
		AExponentialHeightFog* Fog = FindOrSpawnLocal<AExponentialHeightFog>(World, FTransform::Identity, [](AExponentialHeightFog*) {});
		if (UExponentialHeightFogComponent* FogComponent = Fog->GetComponent())
		{
			FogComponent->SetFogDensity(Zone.FogDensity);
			FogComponent->SetFogInscatteringColor(Zone.FogColor);
		}
	}
}
