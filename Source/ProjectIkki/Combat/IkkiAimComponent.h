#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Data/IkkiAimSettings.h"
#include "IkkiAimComponent.generated.h"

class UIkkiTargetableComponent;

/**
 * Visée arcade et ciblage (CONCEPTION.md, section 4).
 * - Cherche la cible la plus proche dans le cône central (centre de l'écran) et à portée.
 * - Maj (ToggleLock) cible l'ennemi du cercle, change de cible, ou annule si le cercle est vide.
 * - Une cible ciblée le reste hors du cercle, jusqu'à sortir de portée ou disparaître.
 * Ne dessine rien (le HUD lit l'état) ; aucun calcul ne dépend de l'écran, pour pouvoir
 * être refait par le serveur plus tard.
 */
UCLASS(ClassGroup = (Ikki), meta = (BlueprintSpawnableComponent))
class PROJECTIKKI_API UIkkiAimComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ikki")
	FIkkiAimSettings Settings;

	UIkkiAimComponent();

	/** Cible dans le cercle de visée (cône central de la vue) et à portée, ou nullptr. */
	UIkkiTargetableComponent* FindAimedTarget() const;

	/** Cible la plus proche du centre de la vue, à moins de HalfAngle degrés et de Range cm, parmi celles que CanPick accepte ; sinon nullptr. */
	UIkkiTargetableComponent* FindClosestToCenter(float HalfAngle, float Range, TFunctionRef<bool(const AActor&)> CanPick) const;

	/** Cible choisie sans passer par Maj (accrochage de la tourelle) ; nullptr = plus de cible. */
	void SetLockedTarget(UIkkiTargetableComponent* Target) { LockedTarget = Target; }

	/** Maj : cible l'ennemi du cercle, change de cible, ou annule si le cercle est vide. */
	void ToggleLock();

	UIkkiTargetableComponent* GetLockedTarget() const { return LockedTarget.Get(); }

	/** Vrai si une arme peut viser la cible ciblée : à moins de Range (cm) et de HalfAngle (degrés) du centre de l'écran. */
	bool IsLockedTargetInAimWithin(float Range, float HalfAngle) const;

	/** Vrai si la cible est à portée de verrouillage (Maj). */
	bool IsInLockRange(const UIkkiTargetableComponent& Target) const;

	/** Point de vue du joueur (caméra) : origine et direction du centre de l'écran. */
	void GetView(FVector& OutLocation, FVector& OutDirection) const;

protected:
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	/** Vrai si la cible est à portée de verrouillage et dans le cône autour du centre de l'écran. */
	bool IsInAim(const UIkkiTargetableComponent& Target, const FVector& ViewLocation, const FVector& ViewDirection, float HalfAngle) const;

	TWeakObjectPtr<UIkkiTargetableComponent> LockedTarget;
};
