#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Data/IkkiWalkSettings.h"
#include "IkkiWalkComponent.generated.h"

/**
 * Marche du personnage de la ville : avance selon la caméra, la souris tourne la caméra. Pas de saut.
 * Le déplacement et le réseau (serveur qui fait autorité, prédiction) sont ceux du personnage d'Unreal.
 */
UCLASS(ClassGroup = (Ikki))
class PROJECTIKKI_API UIkkiWalkComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UIkkiWalkComponent();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ikki")
	FIkkiWalkSettings Settings;

	/** X = vers l'avant de la caméra, Y = vers la droite (-1 à 1). Gardé jusqu'au prochain appel. */
	void SetMoveInput(const FVector2D& InMoveInput) { MoveInput = InMoveInput; }

	void AddLookInput(const FVector2D& MouseDelta);

protected:
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	FVector2D MoveInput = FVector2D::ZeroVector;
};
