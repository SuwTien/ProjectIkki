#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "IkkiCombatStateComponent.generated.h"

/**
 * Dit si l'avion est en combat : un ennemi l'a visé ou touché, ou il en a touché un, il y a peu.
 * Le serveur décide ; le pilote le sait aussi.
 */
UCLASS(ClassGroup = (Ikki), meta = (BlueprintSpawnableComponent))
class PROJECTIKKI_API UIkkiCombatStateComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UIkkiCombatStateComponent();

	/** Le combat dure encore ce temps après le dernier signe d'un ennemi, en s. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ikki")
	float CombatDuration = 10.f;

	/** Serveur : cet acteur vise, touche ou est touché (sans effet s'il n'a pas ce composant, comme un mob). */
	static void Notify(const AActor* Actor);

	bool IsInCombat() const { return bInCombat; }

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	void HandleDamaged(AActor* DamageInstigator);

	UPROPERTY(Replicated)
	bool bInCombat = false;

	/** Serveur : temps de combat restant, en s. */
	float TimeLeft = 0.f;
};
