#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Data/IkkiRollSettings.h"
#include "IkkiRollComponent.generated.h"

/**
 * Tonneau d'esquive : double appui sur Q ou D, un tour complet avec un écart sur le côté.
 * Ne déplace rien lui-même : UIkkiFlightComponent lit GetLateralSpeed() et GetVisualRoll().
 * IsRolling() fait perdre les missiles (et kamikazes) tout proches ; il n'arrête ni balle ni boule (CONCEPTION.md, section 4).
 */
UCLASS(ClassGroup = (Ikki), meta = (BlueprintSpawnableComponent))
class PROJECTIKKI_API UIkkiRollComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UIkkiRollComponent();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ikki")
	FIkkiRollSettings Settings;

	/** Appui sur une touche de côté : -1 = Q (gauche), 1 = D (droite). Le second appui rapide lance le tonneau. */
	void NotifySideTap(float Direction);

	bool IsRolling() const { return RollDirection != 0.f; }

	/** Temps de recharge restant, en secondes (0 = prêt). */
	float GetCooldownLeft() const { return CooldownLeft; }

	/** Écart sur le côté, en cm/s (positif = vers la droite de l'avion). */
	float GetLateralSpeed() const;

	/** Angle du tonneau à ajouter au visuel, en degrés. */
	float GetVisualRoll() const;

	/** Ce tonneau vient de faire rater un missile, vu de cette machine. Chez le pilote, sa maîtrise monte : une fois par tonneau. */
	void NotifyMissileDodged();

	/** Annule le tonneau en cours (réapparition). */
	void ResetRoll();

protected:
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	void StartRoll(float Direction);
	/** Compétence Tonneaux infinis en marche. */
	bool HasFreeRolls() const;

	float LastTapDirection = 0.f;
	float LastTapTime = -1000.f;
	float RollDirection = 0.f;
	float RollElapsed = 0.f;
	float CooldownLeft = 0.f;
	bool bDodgeCounted = false;
	/** Tonneaux infinis : double appui fait pendant un tonneau, lancé dès qu'il finit (0 = aucun). */
	float QueuedDirection = 0.f;
};
