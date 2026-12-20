#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Data/IkkiGroundSkimSettings.h"
#include "IkkiGroundSkimComponent.generated.h"

/**
 * Rase-mottes : mesure la hauteur au-dessus du sol (ou d'un obstacle) sous l'avion
 * et donne un bonus de vitesse, complet au ras du sol, nul en altitude.
 * Ne déplace rien lui-même : UIkkiFlightComponent ajoute GetSpeedBonus() à la vitesse visée.
 */
UCLASS(ClassGroup = (Ikki), meta = (BlueprintSpawnableComponent))
class PROJECTIKKI_API UIkkiGroundSkimComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UIkkiGroundSkimComponent();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ikki")
	FIkkiGroundSkimSettings Settings;

	/** Bonus de vitesse actuel, en cm/s. */
	float GetSpeedBonus() const;

	/** Hauteur au-dessus du sol, en cm (très grande si rien n'est trouvé sous l'avion). */
	float GetHeight() const { return Height; }

protected:
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	float Height = TNumericLimits<float>::Max();
};
