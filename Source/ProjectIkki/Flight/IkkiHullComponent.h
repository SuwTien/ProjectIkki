#pragma once

#include "CoreMinimal.h"
#include "Components/StaticMeshComponent.h"
#include "IkkiHullComponent.generated.h"

/**
 * Coque visible de l'avion : le modèle 3D de la classe donnée par l'armure montée (Data/Avions.csv).
 * Purement visuel, sans collision. Tant que la classe est inconnue ou que le modèle manque
 * (fichiers hors du dépôt, voir CREDITS.md), la silhouette en blocs reste affichée.
 */
UCLASS(ClassGroup = (Ikki))
class PROJECTIKKI_API UIkkiHullComponent : public UStaticMeshComponent
{
	GENERATED_BODY()

public:
	UIkkiHullComponent();

	/** Appelé sur chaque machine quand l'équipement est appliqué. */
	void SetAircraftClass(TCHAR AircraftClass);

	/** Silhouette à montrer quand il n'y a pas de modèle. */
	void SetPlaceholder(const TArray<TObjectPtr<UStaticMeshComponent>>& Blocks);

private:
	void RefreshPlaceholder();

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> PlaceholderBlocks;

	TCHAR ShownClass = 0;
};
