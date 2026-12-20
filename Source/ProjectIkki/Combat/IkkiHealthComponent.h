#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "IkkiHealthComponent.generated.h"

DECLARE_MULTICAST_DELEGATE_OneParam(FIkkiOnDeath, AActor* /*DeadActor*/);

/** Points de vie. Prévient quand ils tombent à zéro ; ce que devient l'acteur est décidé ailleurs. */
UCLASS(ClassGroup = (Ikki), meta = (BlueprintSpawnableComponent))
class PROJECTIKKI_API UIkkiHealthComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ikki")
	float MaxHealth = 200.f;

	void ApplyDamage(float Amount);
	void ResetHealth();

	bool IsDead() const { return Health <= 0.f; }
	float GetHealthRatio() const { return MaxHealth > 0.f ? Health / MaxHealth : 0.f; }

	FIkkiOnDeath OnDeath;

protected:
	virtual void BeginPlay() override;

private:
	float Health = 0.f;
};
