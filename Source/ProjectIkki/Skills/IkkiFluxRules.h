#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "IkkiFluxRules.generated.h"

/**
 * Recharge du Flux, lue dans Data/Flux.csv (Classe;Recharge) : Flux regagné par seconde en vol, pour chaque
 * classe (C, B, T, S, ou * pour toutes). La taille de la jauge vient de la stat FLUX (Stats.csv).
 */
UCLASS()
class PROJECTIKKI_API UIkkiFluxRules : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	/** Flux regagné par seconde pour cette classe. */
	float GetRecharge(TCHAR Class) const;

private:
	TMap<TCHAR, float> RechargeByClass;
};
