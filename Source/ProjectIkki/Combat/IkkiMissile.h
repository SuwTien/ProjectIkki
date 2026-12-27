#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Data/IkkiMissileSettings.h"
#include "IkkiMissile.generated.h"

class UStaticMeshComponent;
class UIkkiTargetableComponent;

/**
 * Missile : avance tout droit, ou suit sa cible s'il en a une (cible ciblée au moment du tir).
 * Quand il passe assez près de la cible, un tirage dit s'il touche (IkkiHitRoll) ; un tonneau de la cible au dernier moment
 * le fait perdre (il ne touche plus personne). Disparaît au bout de sa durée de vie
 * ou contre le décor. Garde quelques positions passées pour la traînée dessinée par le HUD.
 */
UCLASS()
class PROJECTIKKI_API AIkkiMissile : public AActor
{
	GENERATED_BODY()

public:
	AIkkiMissile();

	/** À appeler juste après l'apparition. Target peut être nullptr (tir tout droit). */
	void Launch(const FIkkiMissileSettings& InSettings, UIkkiTargetableComponent* InTarget, const FVector& Direction);

	const TArray<FVector>& GetTrail() const { return Trail; }

protected:
	virtual void Tick(float DeltaTime) override;

private:
	void SteerTowardTarget(float DeltaTime);
	bool CheckTargetHit(const FVector& PreviousLocation);
	void AddTrailPoint();

	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UStaticMeshComponent> Body;

	FIkkiMissileSettings Settings;
	TWeakObjectPtr<UIkkiTargetableComponent> Target;
	FVector Velocity = FVector::ZeroVector;
	float Age = 0.f;

	TArray<FVector> Trail;
	float TrailTimer = 0.f;
};
