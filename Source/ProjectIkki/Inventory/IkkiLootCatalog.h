#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "IkkiLootCatalog.generated.h"

/** Ce que contient une caisse tombée : des crédits et des objets. */
struct FIkkiLoot
{
	int32 Credits = 0;
	TArray<FName> Items;

	bool IsEmpty() const { return Credits <= 0 && Items.Num() == 0; }
};

/**
 * Tables de butin, lues au démarrage dans Data/Butin.csv (éditable dans Excel) :
 * Source;Objet;Chance;Min;Max. Source = qui lâche (MOB_VOLANT, CIBLE ; plus tard chaque fiche de mob
 * nommera sa table). Objet = CREDITS ou l'identifiant d'un objet. Chance en %, Min et Max = quantité.
 */
UCLASS()
class PROJECTIKKI_API UIkkiLootCatalog : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/** Valeur de la colonne Objet pour des crédits. */
	static FName GetCreditsName();

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	/** Tire au hasard le contenu d'une caisse de cette source (vide si la source n'existe pas). */
	FIkkiLoot Roll(FName Source, FRandomStream& Random) const;

private:
	struct FLootLine
	{
		FName Object;
		float Chance = 100.f;
		int32 Min = 1;
		int32 Max = 1;
	};

	TMap<FName, TArray<FLootLine>> Tables;
};
