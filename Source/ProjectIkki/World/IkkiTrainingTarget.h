#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "IkkiTrainingTarget.generated.h"

class UStaticMeshComponent;
class UIkkiHealthComponent;
class UIkkiTargetableComponent;

/** Cible d'entraînement immobile en forme d'avion : elle a des points de vie, disparaît à zéro et réapparaît. */
UCLASS()
class PROJECTIKKI_API AIkkiTrainingTarget : public AActor
{
	GENERATED_BODY()

public:
	AIkkiTrainingTarget();

protected:
	virtual void BeginPlay() override;

private:
	UStaticMeshComponent* CreateBlock(const TCHAR* Name, const FVector& Location, const FVector& Scale);
	void HandleDeath(AActor* DeadActor);
	void Reappear();

	/** Temps avant de réapparaître après avoir été détruite, en secondes. */
	UPROPERTY(EditAnywhere, Category = "Ikki")
	float RespawnDelay = 5.f;

	FTimerHandle RespawnTimer;

	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TArray<TObjectPtr<UStaticMeshComponent>> Blocks;

	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UIkkiTargetableComponent> Targetable;

	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UIkkiHealthComponent> Health;
};
