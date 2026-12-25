#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "IkkiHealthComponent.generated.h"

DECLARE_MULTICAST_DELEGATE_OneParam(FIkkiOnDeath, AActor* /*DeadActor*/);
DECLARE_MULTICAST_DELEGATE_OneParam(FIkkiOnDamaged, AActor* /*DamageInstigator : qui a tiré, peut être nul*/);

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

	/** Serveur : retire des points. DamageInstigator = l'acteur qui a tiré (un mob qui riposte s'en sert). */
	void ApplyDamage(float Amount, AActor* DamageInstigator = nullptr);
	/** Serveur : pareil, sans tenir compte de la défense (choc contre le décor). Le bouclier absorbe quand même. */
	void ApplyRawDamage(float Amount, AActor* DamageInstigator = nullptr);
	void ResetHealth();

	/** Serveur : rend des points de vie (sans dépasser le maximum). */
	void Heal(float Amount);

	/** Serveur : bouclier qui absorbe les dégâts avant la vie (compétence BOUCLIER). */
	void SetShield(float Points);
	float GetShield() const { return Shield; }

	/** Serveur : multiplie les dégâts reçus (compétence DEFENSE). */
	void SetDamageTakenFactor(float Factor) { DamageTakenFactor = FMath::Max(0.f, Factor); }

	/** Change le maximum (blindage monté) en gardant la même part de vie. Appelé sur toutes les machines. */
	void SetMaxHealth(float NewMax);
	float GetHealth() const { return Health; }

	bool IsDead() const { return Health <= 0.f; }
	float GetHealthRatio() const { return MaxHealth > 0.f ? Health / MaxHealth : 0.f; }

	FIkkiOnDeath OnDeath;
	FIkkiOnDamaged OnDamaged;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY(Replicated)
	float Health = 0.f;

	UPROPERTY(Replicated)
	float Shield = 0.f;

	float DamageTakenFactor = 1.f;
};
