#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Data/IkkiBoostSettings.h"
#include "IkkiBoostComponent.generated.h"

/**
 * Boost (Espace maintenu) : vitesse bien plus haute tant que la réserve n'est pas vide.
 * La réserve se recharge peu à peu quand on ne boost plus : on donne de petits coups de boost.
 * Ne déplace rien lui-même : UIkkiFlightComponent lit IsBoosting() et Settings.
 */
UCLASS(ClassGroup = (Ikki), meta = (BlueprintSpawnableComponent))
class PROJECTIKKI_API UIkkiBoostComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UIkkiBoostComponent();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ikki")
	FIkkiBoostSettings Settings;

	void SetBoostHeld(bool bHeld);

	bool IsBoosting() const { return bHeld && !bBlocked && !bExhausted && Reserve > 0.f; }

	/** Réserve restante, de 0 (vide) à 1 (pleine). */
	float GetReserveRatio() const;

	/** Vrai pendant la recharge forcée qui suit une réserve vidée (jauge en rouge). */
	bool IsExhausted() const { return bExhausted; }

	/** Remplace les réglages (moteur monté) ; la réserve garde sa part. */
	void SetSettings(const FIkkiBoostSettings& NewSettings);

	/** Réserve pleine (réapparition). */
	void ResetBoost();

protected:
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	bool bHeld = false;

	/** Mode tourelle, ou avion qui se pose, posé ou qui décolle : la réserve n'est pas dépensée. */
	bool bBlocked = false;

	/** Réserve vidée à zéro : plus de boost avant le seuil de reprise (Settings.RestartFraction). */
	bool bExhausted = false;
	float Reserve = 0.f;
	float TimeSinceBoost = 0.f;
};
