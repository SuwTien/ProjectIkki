#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "IkkiExplosion.generated.h"

class UStaticMeshComponent;

/** Image d'une explosion : une boule de feu qui gonfle puis se referme. Aucun dégât ici (IkkiBlast). Propre à chaque machine. */
UCLASS()
class PROJECTIKKI_API AIkkiExplosion : public AActor
{
	GENERATED_BODY()

public:
	AIkkiExplosion();

	/** Montre une explosion ; Radius = rayon des dégâts, en cm. */
	static void Show(UWorld& World, const FVector& Center, float Radius);

protected:
	virtual void Tick(float DeltaTime) override;

private:
	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UStaticMeshComponent> Ball;

	float FullRadius = 0.f;
	float Age = 0.f;
};
