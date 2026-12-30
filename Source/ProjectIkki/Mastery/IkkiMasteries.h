#pragma once

#include "CoreMinimal.h"
#include "Mastery/IkkiMasteryLevel.h"
#include "Mastery/IkkiMasterySave.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "IkkiMasteries.generated.h"

DECLARE_MULTICAST_DELEGATE_TwoParams(FIkkiOnMasteryLevel, FName /*Id*/, int32 /*NewLevel*/);

/**
 * Maîtrises du pilote : les niveaux gagnés en se servant de ses armes et de ses compétences, gardés sur le PC avec son
 * personnage et valables dans tous ses avions. À ne pas confondre avec le rang acheté d'une compétence (UIkkiSkillOwnership).
 * Qui gagne quoi : UIkkiMasteryXpComponent ; ce que les niveaux apportent : IkkiMasteryEffects.
 */
UCLASS()
class PROJECTIKKI_API UIkkiMasteries : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	int32 GetLevel(FName Id) const;

	/** Avancée dans le niveau en cours, de 0 à 1 (1 au niveau maximum). */
	float GetProgress(FName Id) const;

	/** Tous les niveaux au-dessus de zéro, pour le serveur. */
	TArray<FIkkiMasteryLevel> GetLevels() const;

	/** Ajoute de l'XP. Un niveau gagné est enregistré tout de suite ; le reste attend SaveIfChanged. */
	void AddXp(FName Id, float Amount);

	/** Monte d'un coup toutes les maîtrises (bouton d'essai). */
	void AddLevels(int32 Count);

	/** Écrit sur le disque l'XP gagnée depuis la dernière fois. */
	void SaveIfChanged();

	FIkkiOnMasteryLevel OnLevelGained;

private:
	/** Relit la sauvegarde du personnage choisi. */
	void Load();

	UPROPERTY()
	TObjectPtr<UIkkiMasterySave> Saved;

	bool bChanged = false;
};
