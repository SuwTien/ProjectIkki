#pragma once

#include "CoreMinimal.h"
#include "Components/StaticMeshComponent.h"
#include "IkkiHullComponent.generated.h"

struct FIkkiHullDefinition;

/**
 * Coque visible de l'avion : le modèle 3D nommé par le vaisseau piloté (Data/Avions.csv).
 * Purement visuel, sans collision. Tant que le vaisseau est inconnu ou que le modèle manque
 * (fichiers hors du dépôt, voir CREDITS.md), la silhouette en blocs reste affichée.
 */
UCLASS(ClassGroup = (Ikki))
class PROJECTIKKI_API UIkkiHullComponent : public UStaticMeshComponent
{
	GENERATED_BODY()

public:
	UIkkiHullComponent();

	/** Appelé sur chaque machine quand l'équipement est appliqué. Tint : teinte du vaisseau (blanc = couleurs d'origine). */
	void SetHull(FName HullId, const FLinearColor& Tint);

	/** Fiche du modèle affiché, ou nullptr si c'est la silhouette en blocs. */
	const FIkkiHullDefinition* GetShownDefinition() const;

	/** Le modèle affiché vient de changer. */
	FSimpleMulticastDelegate OnHullChanged;

	/** Silhouette à montrer quand il n'y a pas de modèle. */
	void SetPlaceholder(const TArray<TObjectPtr<UStaticMeshComponent>>& Blocks);

	/** Distance du centre de l'avion au dessous de ce qui est affiché, en cm : sa hauteur une fois posé. */
	float GetBellyDepth() const;

private:
	const FIkkiHullDefinition* FindDefinition(FName HullId) const;
	/** Colore tous les matériaux du modèle. */
	void ApplyTint(const FLinearColor& Tint);
	void RefreshPlaceholder();

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> PlaceholderBlocks;

	FName ShownHull;
	FLinearColor ShownTint = FLinearColor::White;
};
