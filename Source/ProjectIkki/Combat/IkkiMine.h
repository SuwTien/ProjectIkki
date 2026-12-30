#pragma once

#include "CoreMinimal.h"
#include "Combat/IkkiBlast.h"
#include "Data/IkkiMineSettings.h"
#include "GameFramework/Actor.h"
#include "IkkiMine.generated.h"

class APawn;
class UStaticMeshComponent;

/**
 * Mine : reste sur place et explose au passage d'un ennemi (IkkiBlast). Un avion en plein tonneau ne la déclenche pas.
 * En ligne, chaque machine a sa copie (UIkkiMineLayerComponent), comme les missiles ; laquelle blesse : UIkkiMissileHitComponent.
 */
UCLASS()
class PROJECTIKKI_API AIkkiMine : public AActor
{
	GENERATED_BODY()

public:
	AIkkiMine();

	/** Pose une mine sur cette machine. */
	static void Spawn(APawn& Shooter, const FVector& Location, const FIkkiMineSettings& Settings, float Damage, const FIkkiShotSource& Source);

protected:
	virtual void Tick(float DeltaTime) override;

private:
	bool IsEnemyNear() const;

	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UStaticMeshComponent> Body;

	FIkkiMineSettings Settings;
	FIkkiShotSource Source;
	float Damage = 0.f;
	float Age = 0.f;
};
