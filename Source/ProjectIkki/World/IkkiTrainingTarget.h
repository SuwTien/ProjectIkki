#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "IkkiTrainingTarget.generated.h"

class UStaticMeshComponent;
class UIkkiTargetableComponent;

/** Cible d'entraînement immobile en forme d'avion, pour tester la visée et le HUD. */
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

	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TArray<TObjectPtr<UStaticMeshComponent>> Blocks;

	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UIkkiTargetableComponent> Targetable;
};
