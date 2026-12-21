#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "IkkiZoneBoundsComponent.generated.h"

class UBoxComponent;

/**
 * Bords de la zone : quatre murs invisibles et un plafond, qui bloquent comme le décor.
 * L'avion rebondit dessus (UIkkiFlightComponent), les mobs ne choisissent jamais de chemin au-delà.
 * Construits sur chaque machine (comme le terrain), rien ne passe par le réseau.
 */
UCLASS(ClassGroup = (Ikki))
class PROJECTIKKI_API UIkkiZoneBoundsComponent : public USceneComponent
{
	GENERATED_BODY()

public:
	/** Hauteur du plafond, en cm (sous le plafond de secours de UIkkiRecoveryComponent). */
	UPROPERTY(EditAnywhere, Category = "Ikki")
	float CeilingHeight = 450000.f;

	/** Épaisseur des murs et du plafond, en cm. */
	UPROPERTY(EditAnywhere, Category = "Ikki")
	float Thickness = 5000.f;

	/** Pose les murs : leur face intérieure est à HalfSize - Inset du centre. */
	void Build(float HalfSize);

	/** Demi-côté intérieur (ce qui reste jouable), en cm. */
	float GetInnerHalfSize() const { return InnerHalfSize; }

private:
	void AddWall(const FVector& Center, const FVector& HalfExtent);

	/** Les murs sont un peu à l'intérieur du bord du sol, pour que l'avion rebondisse avant d'en sortir. */
	static constexpr float Inset = 2000.f;

	float InnerHalfSize = 0.f;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UBoxComponent>> Walls;
};
