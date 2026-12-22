#pragma once

#include "CoreMinimal.h"
#include "Data/IkkiSkillDefinition.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "IkkiSkillCatalog.generated.h"

/**
 * Toutes les compétences, lues au démarrage dans Data/Competences.csv
 * (Id;Niveau;Nom;Classe;Effet;Puissance;Duree;Recharge;Couleur;Description). Une ligne = une compétence
 * à un niveau : elle assemble une brique (Effet) et ses réglages. Plusieurs lignes du même Id = ses niveaux.
 */
UCLASS()
class PROJECTIKKI_API UIkkiSkillCatalog : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	/** La compétence de cet identifiant au plus haut niveau atteint (<= Level), ou nullptr (ligne retirée du fichier). */
	const FIkkiSkillDefinition* Find(FName Id, int32 Level = 1) const;

	/** Les compétences d'une classe (leur premier niveau), dans l'ordre du fichier. */
	void GetForClass(TCHAR Class, TArray<const FIkkiSkillDefinition*>& OutSkills) const;

	/** Effet en une ligne, pour les bulles d'aide (« +30 % de dégâts pendant 10 s »). */
	static FString GetEffectText(const FIkkiSkillDefinition& Skill);

private:
	TArray<FIkkiSkillDefinition> Skills;
	/** Pour chaque Id, ses lignes (une par niveau), triées par niveau. */
	TMap<FName, TArray<int32>> IndexById;
};
