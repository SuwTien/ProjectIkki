#pragma once

#include "CoreMinimal.h"
#include "Skills/IkkiSkillOwnershipSave.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "IkkiSkillOwnership.generated.h"

struct FIkkiSkillDefinition;

DECLARE_MULTICAST_DELEGATE(FIkkiOnSkillsOwnedChanged);

/**
 * Compétences achetées, gardées sur le PC, pour chaque avion (classe). Un rang s'achète en crédits (colonne Prix)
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
	int32 GetOwnedRank(TCHAR Class, FName SkillId) const;

	/** Toutes les compétences possédées par cette classe et leur rang. */
	void GetOwned(TCHAR Class, TArray<FName>& OutIds, TArray<int32>& OutRanks) const;

	enum class EBuyResult : uint8 { Bought, MaxRank, LevelTooLow, NotEnoughCredits, WrongClass };

	/** Ce qui empêcherait d'acheter le rang suivant (Bought = possible). */
	EBuyResult CanBuyNext(TCHAR Class, FName SkillId) const;

	/** Achète le rang suivant : retire son prix en crédits. */
	EBuyResult BuyNext(TCHAR Class, FName SkillId);

	FIkkiOnSkillsOwnedChanged OnChanged;

private:
	void Load();
	void Save() const;
	/** Un autre personnage est choisi : relire sa sauvegarde. */
	void Reload();

	UPROPERTY()
	TObjectPtr<UIkkiSkillOwnershipSave> Saved;
};
