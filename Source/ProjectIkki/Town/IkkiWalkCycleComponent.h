#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "IkkiWalkCycleComponent.generated.h"

/** Balance les bras et les jambes du personnage provisoire selon sa vitesse. Visuel seulement, rien sur le réseau. */
UCLASS(ClassGroup = (Ikki))
class PROJECTIKKI_API UIkkiWalkCycleComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UIkkiWalkCycleComponent();

	/** Membre qui pivote autour de son point d'attache ; Side = 1 ou -1 (les opposés vont en sens contraire). */
	void AddLimb(USceneComponent* Pivot, float Side);

	/** Distance parcourue en deux pas, en cm. */
	UPROPERTY(EditAnywhere, Category = "Ikki")
	float StrideLength = 260.f;

	/** Angle maximal des membres, en degrés, et vitesse (cm/s) à laquelle il est atteint. */
	UPROPERTY(EditAnywhere, Category = "Ikki")
	float MaxSwing = 40.f;

	UPROPERTY(EditAnywhere, Category = "Ikki")
	float FullSwingSpeed = 400.f;

protected:
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	TArray<TPair<TWeakObjectPtr<USceneComponent>, float>> Limbs;
	float Phase = 0.f;
};
