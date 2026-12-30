#pragma once

#include "CoreMinimal.h"
#include "Data/IkkiSkillDefinition.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "IkkiSkillCatalog.generated.h"

/**
 * Toutes les compétences, lues au démarrage dans Data/Competences.csv
 * (Id;Niveau;Nom;Classe;Effet;Puissance;Duree;Recharge;Couleur;Description;Flux;Groupe;Prix;Offert;Icone;Lettres;Cible;Nombre;Precision;Bientot;Penetration). Une ligne = une
 * compétence à un rang : elle assemble une brique (Effet) et ses réglages. Plusieurs lignes du même Id = ses rangs ;
 * Niveau = niveau du pilote requis pour acheter ce rang ; les rangs se comptent 1, 2, 3… dans l'ordre des niveaux.
 */
UCLASS()
class PROJECTIKKI_API UIkkiSkillCatalog : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	/** La compétence de cet identifiant au plus haut niveau atteint (<= Level), ou nullptr (ligne retirée du fichier). */
	const FIkkiSkillDefinition* Find(FName Id, int32 Level = 1) const;

	/** La compétence à ce rang (1, 2, 3…), ou nullptr si Rank <= 0 ; au-delà du tableau, son dernier rang. */
	const FIkkiSkillDefinition* FindRank(FName Id, int32 Rank) const;

	/** Le rang après OwnedRank (0 = pas encore achetée), ou nullptr au rang maximum. */
	const FIkkiSkillDefinition* FindNextRank(FName Id, int32 OwnedRank) const;

	/** Tous les rangs d'une compétence, du plus bas au plus haut. */
	void GetRanks(FName Id, TArray<const FIkkiSkillDefinition*>& OutRanks) const;

	/** Les compétences d'une classe (leur premier niveau), dans l'ordre du fichier. */
	void GetForClass(const FString& Classes, TArray<const FIkkiSkillDefinition*>& OutSkills) const;

	/** Effet en une ligne, pour les bulles d'aide (« +30 % de dégâts pendant 10 s »). */
	static FString GetEffectText(const FIkkiSkillDefinition& Skill);

private:
	TArray<FIkkiSkillDefinition> Skills;
	/** Pour chaque Id, ses lignes (une par niveau), triées par niveau. */
	TMap<FName, TArray<int32>> IndexById;
};
