#pragma once

#include "CoreMinimal.h"
#include "Town/IkkiTownCharacter.h"
#include "IkkiCharacterPreview.generated.h"

class UPointLightComponent;
class UStaticMeshComponent;

/** Le personnage exposé sur la page d'accueil : celui de la ville, sur un socle éclairé, qui tourne lentement. */
UCLASS()
class PROJECTIKKI_API AIkkiCharacterPreview : public AIkkiTownCharacter
{
	GENERATED_BODY()

public:
	AIkkiCharacterPreview();

	/** Vitesse de rotation, en degrés par seconde. */
	UPROPERTY(EditAnywhere, Category = "Ikki")
	float TurnRate = 30.f;

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

private:
	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UStaticMeshComponent> Pedestal;

	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UPointLightComponent> FrontLight;
};
