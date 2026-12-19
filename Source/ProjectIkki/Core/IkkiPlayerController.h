#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "IkkiPlayerController.generated.h"

struct FInputActionValue;
class UIkkiFlightComponent;
class UIkkiInputSetup;

/**
 * Reçoit les touches (Enhanced Input) et les transmet aux composants de l'avion possédé.
 * Ne contient aucune logique de jeu.
 */
UCLASS()
class PROJECTIKKI_API AIkkiPlayerController : public APlayerController
{
	GENERATED_BODY()

protected:
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;

private:
	UIkkiFlightComponent* GetFlight() const;

	void OnSteer(const FInputActionValue& Value);
	void OnFastPressed();
	void OnFastReleased();
	void OnSlowPressed();
	void OnSlowReleased();
	void PushThrottle();

	UPROPERTY()
	TObjectPtr<UIkkiInputSetup> InputSetup;

	bool bFastHeld = false;
	bool bSlowHeld = false;
};
