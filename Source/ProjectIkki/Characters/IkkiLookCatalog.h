#pragma once

#include "CoreMinimal.h"
#include "Data/IkkiCharacterLook.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "IkkiLookCatalog.generated.h"

/**
 * Apparences proposées à la création d'un personnage, lues au démarrage dans Data/Personnages.csv
 * (éditable dans Excel) : Id;Nom;Modele;Animation. Une ligne de plus = un personnage de plus à choisir.
 */
UCLASS()
class PROJECTIKKI_API UIkkiLookCatalog : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	const TArray<FIkkiCharacterLook>& GetAll() const { return Looks; }

	/** Apparence de cet identifiant, ou nullptr. */
	const FIkkiCharacterLook* Find(FName Id) const;

	/** Apparence de cet identifiant, sinon la première du tableau (nullptr si le tableau est vide). */
	const FIkkiCharacterLook* FindOrDefault(FName Id) const;

private:
	TArray<FIkkiCharacterLook> Looks;
};
