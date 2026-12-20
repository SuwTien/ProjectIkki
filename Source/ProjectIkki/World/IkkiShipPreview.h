#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "IkkiShipPreview.generated.h"

class UStaticMeshComponent;

/** Le vaisseau du joueur exposé au hangar : il tourne lentement sur lui-même, sans rien faire d'autre. */
UCLASS()
class PROJECTIKKI_API AIkkiShipPreview : public AActor
{
	GENERATED_BODY()

public:
	AIkkiShipPreview();

	/** Vitesse de rotation, en degrés par seconde. */
	UPROPERTY(EditAnywhere, Category = "Ikki")
	float TurnRate = 20.f;

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

private:
	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TArray<TObjectPtr<UStaticMeshComponent>> Blocks;
};
