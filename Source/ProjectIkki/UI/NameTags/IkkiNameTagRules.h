#pragma once

#include "CoreMinimal.h"
#include "Data/IkkiNameTagSettings.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "IkkiNameTagRules.generated.h"

/**
 * Réglages des noms affichés au-dessus des joueurs et des mobs :
 * - Data/Etiquettes.csv (Genre;TaillePres;TailleLoin;Pres;Loin;Disparait;Hauteur ; distances en mètres) ;
 * - Data/CouleursNiveau.csv (Ecart;Couleur) : couleur d'un mob selon son niveau moins celui du joueur ;
 *   une ligne vaut à partir de son écart, jusqu'à la suivante.
 */
UCLASS()
class PROJECTIKKI_API UIkkiNameTagRules : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	const FIkkiNameTagSettings& GetSettings(EIkkiNameTagKind Kind) const;

	/** LevelGap : niveau du mob moins niveau du joueur. */
	FLinearColor GetLevelColor(int32 LevelGap) const;

private:
	void ReadSettings();
	void ReadLevelColors();

	TMap<EIkkiNameTagKind, FIkkiNameTagSettings> SettingsByKind;

	/** Écart à partir duquel la couleur vaut, du plus petit au plus grand. */
	TArray<TPair<int32, FLinearColor>> LevelColors;
};
