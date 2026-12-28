#pragma once

#include "CoreMinimal.h"
#include "Data/IkkiItemDefinition.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "IkkiItemCatalog.generated.h"

/**
 * Tous les objets du jeu, lus au démarrage dans Data/Objets/ (racine du projet) : une liste par type
 * (Canons.csv, Missiles.csv, Moteurs.csv, Vaisseaux.csv, Electronique.csv), éditables dans Excel
 * (séparateur « ; » ou « , », enregistrer en « CSV UTF-8 »). Une ligne = un objet.
 */
UCLASS()
class PROJECTIKKI_API UIkkiItemCatalog : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	/** L'objet de cet identifiant, ou nullptr s'il n'existe pas (ligne retirée du fichier). */
	const FIkkiItemDefinition* Find(FName Id) const;
	const TArray<FIkkiItemDefinition>& GetAll() const { return Items; }

	/** Nom affiché d'un type d'emplacement (Canon, Moteur...). */
	static FString GetTypeName(EIkkiItemType Type);

	/** Types d'une case de tableau : « CANON », « ELECTRONIQUE+MATERIAUX ». Un mot inconnu est ignoré et signalé dans le journal. */
	static TArray<EIkkiItemType> ReadTypes(const FString& Field);

private:
	void LoadFromFile(const FString& Path, EIkkiItemType Type);

	TArray<FIkkiItemDefinition> Items;
	TMap<FName, int32> IndexById;
};
