#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "IkkiLevelGapRules.generated.h"

/** Ce qu'un mob gagne contre un joueur de niveau plus bas, en %. */
struct FIkkiLevelGapEffect
{
	/** Dégâts en moins. */
	float DamageCut = 0.f;
	/** Esquive en plus : se retire de la précision du tireur, comme une évasion. */
	float Evasion = 0.f;

	/** 100 dans une des deux colonnes : aucun tir ne le touche, quelle que soit la précision. */
	bool IsUntouchable() const { return DamageCut >= 100.f || Evasion >= 100.f; }
};

/**
 * Data/EcartNiveau.csv (Ecart;DegatsEnMoins;Esquive) : ce que change l'écart de niveau quand un joueur tire sur un mob.
 * Ecart = niveau du mob moins niveau du pilote ; une ligne vaut à partir de son écart, jusqu'à la suivante.
 * Jamais entre joueurs, ni quand un mob tire (Ced). Appliqué par UIkkiMobGuardComponent.
 */
UCLASS()
class PROJECTIKKI_API UIkkiLevelGapRules : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	/** Rien sous le plus petit écart du tableau. */
	FIkkiLevelGapEffect GetEffect(int32 LevelGap) const;

private:
	/** Écart à partir duquel la ligne vaut, du plus petit au plus grand. */
	TArray<TPair<int32, FIkkiLevelGapEffect>> Lines;
};
