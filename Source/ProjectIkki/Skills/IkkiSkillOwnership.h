#pragma once

#include "CoreMinimal.h"
#include "Skills/IkkiSkillOwnershipSave.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "IkkiSkillOwnership.generated.h"

struct FIkkiSkillDefinition;

DECLARE_MULTICAST_DELEGATE(FIkkiOnSkillsOwnedChanged);

/**
 * Compétences achetées, gardées sur le PC, pour chaque classe. Un hybride a celles de ses deux classes : le meilleur rang des deux. Un rang s'achète en crédits (colonne Prix)
 * quand le pilote a atteint son niveau ; les lignes Offert = OUI sont données d'office. Le serveur reçoit les rangs
 * avec l'équipement (UIkkiLoadoutComponent) et lance chaque compétence au rang acheté.
 */
UCLASS()
class PROJECTIKKI_API UIkkiSkillOwnership : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	/** Rang acheté (ou offert) de cette compétence pour cette classe ; 0 = pas achetée. */
	int32 GetOwnedRank(const FString& Classes, FName SkillId) const;

	/** Toutes les compétences possédées par cette classe et leur rang. */
	void GetOwned(const FString& Classes, TArray<FName>& OutIds, TArray<int32>& OutRanks) const;

	enum class EBuyResult : uint8 { Bought, MaxRank, LevelTooLow, NotEnoughCredits, WrongClass };

	/** Ce qui empêcherait d'acheter le rang suivant (Bought = possible). */
	EBuyResult CanBuyNext(const FString& Classes, FName SkillId) const;

	/** Achète le rang suivant : retire son prix en crédits. */
	EBuyResult BuyNext(const FString& Classes, FName SkillId);

	FIkkiOnSkillsOwnedChanged OnChanged;

private:
	/** Classe sous laquelle un achat est rangé : celle qui a déjà le meilleur rang, sinon la première qui peut avoir la compétence. */
	TCHAR FindBuyingClass(const FString& Classes, const FIkkiSkillDefinition& Skill) const;
	int32 GetBoughtRank(TCHAR Class, FName SkillId) const;
	void Load();
	void Save() const;
	/** Un autre personnage est choisi : relire sa sauvegarde. */
	void Reload();

	UPROPERTY()
	TObjectPtr<UIkkiSkillOwnershipSave> Saved;
};
