#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "IkkiRecipeCatalog.generated.h"

/** Une recette de l'atelier : ce qu'on fabrique, avec quels objets et combien de crédits. */
struct FIkkiRecipe
{
	FName Result;
	int32 Credits = 0;
	/** Identifiant d'objet (souvent un matériau) et quantité. */
	TArray<TPair<FName, int32>> Ingredients;
};

/**
 * Recettes de l'atelier, lues au démarrage dans Data/Recettes.csv (éditable dans Excel) :
 * Resultat;Credits;Ingredient1;Quantite1;Ingredient2;Quantite2;... (autant de paires que voulu).
 */
UCLASS()
class PROJECTIKKI_API UIkkiRecipeCatalog : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	const TArray<FIkkiRecipe>& GetAll() const { return Recipes; }

private:
	TArray<FIkkiRecipe> Recipes;
};
