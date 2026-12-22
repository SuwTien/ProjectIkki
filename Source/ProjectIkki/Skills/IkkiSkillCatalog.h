#pragma once

#include "CoreMinimal.h"
#include "Data/IkkiSkillDefinition.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "IkkiSkillCatalog.generated.h"

/**
 * Toutes les compétences, lues au démarrage dans Data/Competences.csv
 * (Id;Niveau;Nom;Classe;Effet;Puissance;Duree;Recharge;Couleur;Description;Flux;Groupe;Prix;Offert). Une ligne = une
 * compétence à un rang : elle assemble une brique (Effet) et ses réglages. Plusieurs lignes du même Id = ses rangs ;
 * Niveau = rang = niveau d'avion requis pour l'acheter.
 */
UCLASS()
class PROJECTIKKI_API UIkkiSkillCatalog : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	/** La compétence de cet identifiant au plus haut niveau atteint (<= Level), ou nullptr (ligne retirée du fichier). */
	const FIkkiSkillDefinition* Find(FName Id, int32 Level = 1) const;

	/** Le premier rang au-dessus de OwnedRank (0 = pas encore achetée), ou nullptr au rang maximum. */
	const FIkkiSkillDefinition* FindNextRank(FName Id, int32 OwnedRank) const;

	/** Tous les rangs d'une compétence, du plus bas au plus haut. */
	void GetRanks(FName Id, TArray<const FIkkiSkillDefinition*>& OutRanks) const;

	/** Les compétences d'une classe (leur premier niveau), dans l'ordre du fichier. */
	void GetForClass(TCHAR Class, TArray<const FIkkiSkillDefinition*>& OutSkills) const;

	/** Effet en une ligne, pour les bulles d'aide (« +30 % de dégâts pendant 10 s »). */
	static FString GetEffectText(const FIkkiSkillDefinition& Skill);

private:
	TArray<FIkkiSkillDefinition> Skills;
	/** Pour chaque Id, ses lignes (une par niveau), triées par niveau. */
	TMap<FName, TArray<int32>> IndexById;
};
