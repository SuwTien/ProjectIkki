#pragma once

#include "CoreMinimal.h"
#include "Data/IkkiItemDefinition.h"
#include "Inventory/IkkiRecipeCatalog.h"
#include "Progression/IkkiBonusStats.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "IkkiEnchantRules.generated.h"

/** Une stat qu'on peut enchanter sur un type d'objet, et ce qu'y gagne chaque niveau. */
struct FIkkiEnchantChoice
{
	EIkkiBonusStat Stat = EIkkiBonusStat::Attack;
	/** Pour un objet de niveau 1 et de niveau 100. */
	float Gain1 = 0.f;
	float Gain100 = 0.f;

	float GetGain(int32 ItemLevel) const { return IkkiBonusStats::Round(IkkiBonusStats::ScaleToLevel(Gain1, Gain100, ItemLevel)); }
};

/** Passer à un niveau d'enchantement. */
struct FIkkiEnchantLevel
{
	/** Chances de réussir, en %. */
	float Chance = 100.f;
	/** Niveaux perdus si c'est raté. */
	int32 LevelsLost = 0;
	/** Crédits et matériaux, dépensés dans tous les cas (Result ne sert pas). */
	FIkkiRecipe Cost;
};

/**
 * Règles des enchantements, lues au démarrage dans Data/ :
 * - Enchantements.csv (Type;Stat;Gain1;Gain100) : une ligne par stat au choix sur un type d'objet.
 * - NiveauxEnchantement.csv (Niveau;Reussite;Perte;Credits;Objet1;Quantite1;...) : une ligne par niveau, dans l'ordre ; la dernière est le maximum.
 */
UCLASS()
class PROJECTIKKI_API UIkkiEnchantRules : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	int32 GetMaxLevel() const { return Levels.Num(); }

	/** Règle pour atteindre ce niveau (à partir de 1), ou nullptr au-delà du maximum. */
	const FIkkiEnchantLevel* GetLevel(int32 Level) const { return Levels.IsValidIndex(Level - 1) ? &Levels[Level - 1] : nullptr; }

	/** Stats au choix sur ce type d'objet, dans l'ordre du tableau. */
	const TArray<FIkkiEnchantChoice>& GetChoices(EIkkiItemType Type) const { return Choices[static_cast<int32>(Type)]; }
	const FIkkiEnchantChoice* FindChoice(EIkkiItemType Type, EIkkiBonusStat Stat) const;

private:
	TArray<FIkkiEnchantChoice> Choices[static_cast<int32>(EIkkiItemType::Count)];
	TArray<FIkkiEnchantLevel> Levels;
};
