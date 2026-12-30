#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "IkkiHealthComponent.generated.h"

DECLARE_MULTICAST_DELEGATE_OneParam(FIkkiOnDeath, AActor* /*DeadActor*/);
DECLARE_MULTICAST_DELEGATE_OneParam(FIkkiOnDamaged, AActor* /*DamageInstigator : qui a tiré, peut être nul*/);
DECLARE_MULTICAST_DELEGATE_OneParam(FIkkiOnShieldAbsorbed, float /*Points*/);

/**
 * Points de vie. Prévient quand ils tombent à zéro ; ce que devient l'acteur est décidé ailleurs.
 * En ligne : seul le serveur (ou la machine qui possède l'acteur) change les points, qui sont recopiés aux joueurs.
 */
UCLASS(ClassGroup = (Ikki), meta = (BlueprintSpawnableComponent))
class PROJECTIKKI_API UIkkiHealthComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UIkkiHealthComponent();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ikki")
	float MaxHealth = 200.f;

	/**
	 * Serveur : retire des points, après la défense (moins la pénétration du tireur au moment de l'impact) et, pour un mob,
	 * l'écart de niveau. DamageInstigator = l'acteur qui a tiré (un mob qui riposte s'en sert).
	 */
	void ApplyDamage(float Amount, AActor* DamageInstigator = nullptr);
	/** Serveur : pareil, sans tenir compte de la défense (choc contre le décor). Le bouclier absorbe quand même. */
	void ApplyRawDamage(float Amount, AActor* DamageInstigator = nullptr);
	void ResetHealth();

	/** Serveur : rend des points de vie (sans dépasser le maximum). Renvoie ce qui a vraiment été rendu. */
	float Heal(float Amount);

	/** Serveur : rend du bouclier de l'avion (sans dépasser le maximum). Renvoie ce qui a vraiment été rendu. */
	float HealHullShield(float Amount);

	/** Serveur : ce qui remonte tout seul (vie, et bouclier de l'avion), sans dépasser les maximums. */
	void Regenerate(float HealthPoints, float HullShieldPoints);

	/** Serveur : bouclier de la compétence BOUCLIER, usé avant celui de l'avion. */
	void SetSkillShield(float Points);
	float GetSkillShield() const { return SkillShield; }

	/** Bouclier de l'avion : remonte doucement en vol (Regenerate), se rachète en ville. Part restante, de 0 à 1. */
	float GetHullShieldRatio() const { return MaxHullShield > 0.f ? HullShield / MaxHullShield : 1.f; }
	/** Taille du bouclier de l'avion (0 = aucun, comme les mobs), en gardant la même part. Appelé sur toutes les machines. */
	void SetMaxHullShield(float NewMax);

	/** Tout ce qui absorbe les dégâts avant la vie : compétence et avion. */
	float GetShield() const { return SkillShield + HullShield; }
	/** Bouclier plein, pour les jauges : celui de l'avion, plus grand quand la compétence dépasse. */
	float GetShieldRatio() const { return MaxHullShield > 0.f ? FMath::Min(1.f, GetShield() / MaxHullShield) : 0.f; }

	/** Serveur : remet l'avion dans l'état où il a quitté la map d'avant (parts de 0 à 1 ; jamais mort). */
	void RestoreRatios(float HealthRatio, float HullShieldRatio);

	/** Serveur : multiplie les dégâts reçus (défense de l'avion ou du mob). */
	void SetDamageTakenFactor(float Factor) { DamageTakenFactor = FMath::Max(0.f, Factor); }

	/** Change le maximum (vaisseau piloté) en gardant la même part de vie. Appelé sur toutes les machines. */
	void SetMaxHealth(float NewMax);
	float GetHealth() const { return Health; }

	bool IsDead() const { return Health <= 0.f; }
	float GetHealthRatio() const { return MaxHealth > 0.f ? Health / MaxHealth : 0.f; }

	FIkkiOnDeath OnDeath;
	FIkkiOnDamaged OnDamaged;
	/** Serveur : dégâts pris par le bouclier de la compétence. */
	FIkkiOnShieldAbsorbed OnSkillShieldAbsorbed;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY(Replicated)
	float Health = 0.f;

	UPROPERTY(Replicated)
	float SkillShield = 0.f;

	UPROPERTY(Replicated)
	float HullShield = 0.f;

	float MaxHullShield = 0.f;

	float DamageTakenFactor = 1.f;
};
