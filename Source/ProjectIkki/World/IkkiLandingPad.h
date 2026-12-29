#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "IkkiLandingPad.generated.h"

class UStaticMeshComponent;

/**
 * Pad d'atterrissage : un gros bloc rectangulaire où tous les avions peuvent se poser (UIkkiLandingComponent),
 * racheter vie, bouclier, Flux et munitions, et changer leurs pièces. Places : Data/Pads.csv.
 * Le centre de l'acteur est au milieu du dessus. Créé par l'arène sur chaque machine, sans réseau.
 */
UCLASS()
class PROJECTIKKI_API AIkkiLandingPad : public AActor
{
	GENERATED_BODY()

public:
	AIkkiLandingPad();

	/** Demi-longueur et demi-largeur du dessus, en cm. */
	static constexpr float HalfLength = 6000.f;
	static constexpr float HalfWidth = 4000.f;

	/** Épaisseur du bloc, pour qu'il descende jusque dans le sol, en cm. */
	void SetDepth(float Depth);

	/** Ce point ramené sur le pad, assez loin du bord pour un avion (hauteur inchangée). */
	FVector ClampInside(const FVector& Location) const;

	/** Pad survolé, au plus à MaxHeight au-dessus ; nul s'il n'y en a pas. */
	static AIkkiLandingPad* FindUnder(const UWorld* World, const FVector& Location, float MaxHeight);

	/** Vrai si l'avion est sur un pad ou juste au-dessus. Marche aussi sur le serveur, avec la position reçue. */
	static bool IsParkedOnPad(const AActor& Plane);

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UStaticMeshComponent> Body;

	/** Bords et marque au centre, lumineux et sans collision. */
	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TArray<TObjectPtr<UStaticMeshComponent>> Marks;
};
