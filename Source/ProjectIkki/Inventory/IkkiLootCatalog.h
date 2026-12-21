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
 * Source;Objet;Chance;Min;Max. Source = nom de la table (celle d'un mob est nommée dans Data/Mobs.csv).
 * Objet = CREDITS, l'identifiant d'un objet, ou le nom d'une autre table (un groupe, ex. PIECES_NIV1).
 * Chance en %, Min et Max = quantité. Pour un groupe : Min à Max tirages d'UN élément du groupe, choisi
 * au hasard en pesant la Chance de ses lignes (une ligne à 4 sort deux fois plus qu'une à 2), avec sa quantité.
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

	/** Ajoute à Loot ce que donne une ligne qui est tombée (quantité tirée ; un groupe tire ses éléments). */
	void AddLine(const FLootLine& Line, FRandomStream& Random, FIkkiLoot& Loot, int32 Depth) const;

	/** Un élément d'une table, choisi en pesant la Chance des lignes. */
	const FLootLine* PickWeighted(const TArray<FLootLine>& Lines, FRandomStream& Random) const;

	TMap<FName, TArray<FLootLine>> Tables;
};
