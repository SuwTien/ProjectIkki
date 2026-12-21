#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "IkkiHealthComponent.generated.h"

DECLARE_MULTICAST_DELEGATE_OneParam(FIkkiOnDeath, AActor* /*DeadActor*/);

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

	void ApplyDamage(float Amount);
	void ResetHealth();

	/** Change le maximum (blindage monté) en gardant la même part de vie. Appelé sur toutes les machines. */
	void SetMaxHealth(float NewMax);
	float GetHealth() const { return Health; }

	bool IsDead() const { return Health <= 0.f; }
	float GetHealthRatio() const { return MaxHealth > 0.f ? Health / MaxHealth : 0.f; }

	FIkkiOnDeath OnDeath;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY(Replicated)
	float Health = 0.f;
};
