#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Combat/IkkiShotSource.h"
#include "Data/IkkiMissileSettings.h"
#include "IkkiMissile.generated.h"

class APawn;
class UStaticMeshComponent;
class UIkkiTargetableComponent;

/**
 * Missile : avance tout droit, ou suit sa cible s'il en a une (cible ciblée au moment du tir).
 * Quand il passe assez près de la cible, un tirage dit s'il touche (IkkiHitRoll) ; un tonneau de la cible au dernier moment
 * le fait perdre (il ne touche plus personne).
 * Missile explosif (BlastRadius > 0 : Tank, et bombardements du Bombardier) : chacun surveille seul ce qu'il croise et explose au plus près du premier
 * ennemi passé dans son rayon, contre le décor, ou au bout de sa portée (IkkiBlast). Un tonneau l'esquive, mais il continue vers les cibles suivantes.
 * En ligne, chaque machine a sa copie, lancée pareil (UIkkiMissileLauncherComponent) ; laquelle blesse : UIkkiMissileHitComponent.
 * Disparaît au bout de sa durée de vie
 * ou contre le décor. Garde quelques positions passées pour la traînée dessinée par le HUD.
 */
UCLASS()
class PROJECTIKKI_API AIkkiMissile : public AActor
{
	GENERATED_BODY()

public:
	AIkkiMissile();

	/**
	 * Fait apparaître un missile sur cette machine et le lance. Target peut être nullptr (tir tout droit).
	 * Luck = tirage de sa touche (0 à 1), le même sur toutes les machines ; un missile explosif ne s'en sert pas.
	 */
	static void Spawn(APawn& Shooter, const FVector& Start, const FVector& Direction, const FIkkiMissileSettings& Settings, UIkkiTargetableComponent* Target, float Luck, const FIkkiShotSource& Source);

	/** Vrai s'il explose à proximité : plus gros, traînée orange. */
	bool IsExplosive() const { return Settings.BlastRadius > 0.f; }

	const TArray<FVector>& GetTrail() const { return Trail; }

protected:
	virtual void Tick(float DeltaTime) override;

private:
	void Launch(const FIkkiMissileSettings& InSettings, UIkkiTargetableComponent* InTarget, const FVector& Direction);
	void SteerTowardTarget(float DeltaTime);
	bool CheckTargetHit(const FVector& PreviousLocation);
	/** Missile explosif : vrai si un ennemi est au plus près sur le trajet de cette image ; OutCenter = où exploser. */
	bool CheckProximity(const FVector& PreviousLocation, FVector& OutCenter);
	void Explode(const FVector& Center);
	void AddTrailPoint();

	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UStaticMeshComponent> Body;

	FIkkiMissileSettings Settings;
	FIkkiShotSource Source;
	TWeakObjectPtr<UIkkiTargetableComponent> Target;
	/** Missile explosif : ennemis dans le rayon dont il s'approche encore, avec la dernière distance ; et ceux qui l'ont esquivé. */
	TMap<TWeakObjectPtr<const UIkkiTargetableComponent>, float> Approaching;
	TSet<TWeakObjectPtr<const UIkkiTargetableComponent>> Dodged;
	FVector Velocity = FVector::ZeroVector;
	float Age = 0.f;
	float Luck = 0.f;

	TArray<FVector> Trail;
	float TrailTimer = 0.f;
};
