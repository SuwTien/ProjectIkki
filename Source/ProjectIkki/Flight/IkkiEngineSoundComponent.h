#pragma once

#include "CoreMinimal.h"
#include "Audio/IkkiSoundCatalog.h"
#include "Components/ActorComponent.h"
#include "Data/IkkiEngineSoundSettings.h"
#include "IkkiEngineSoundComponent.generated.h"

class UIkkiBoostComponent;
class UIkkiFlightComponent;
class UIkkiHealthComponent;

/**
 * Sons de son propre avion : réacteur permanent, qui bouge un peu avec la vitesse,
 * et souffle du boost (un « pchit » à chaque départ, puis un souffle tant qu'il dure).
 * Rien pour les avions des autres joueurs. Ne change rien au vol, il le lit seulement.
 */
UCLASS(ClassGroup = (Ikki), meta = (BlueprintSpawnableComponent))
class PROJECTIKKI_API UIkkiEngineSoundComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UIkkiEngineSoundComponent();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ikki")
	FIkkiEngineSoundSettings Settings;

protected:
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	void CreateSounds();

	/** Régime du réacteur : -1 = vol lent, 0 = normal, 1 = rapide et au-delà. */
	float GetRegime() const;

	TWeakObjectPtr<UIkkiFlightComponent> Flight;
	TWeakObjectPtr<UIkkiBoostComponent> Boost;
	TWeakObjectPtr<UIkkiHealthComponent> Health;

	UPROPERTY(Transient)
	FIkkiSound Engine;

	UPROPERTY(Transient)
	FIkkiSound BoostBurst;

	UPROPERTY(Transient)
	FIkkiSound BoostHold;

	bool bCreated = false;
	bool bWasBoosting = false;

	/** Niveaux en cours de fondu, de 0 à 1. */
	float EngineLevel = 0.f;
	float BoostLevel = 0.f;
};
