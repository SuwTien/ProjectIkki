#pragma once

#include "CoreMinimal.h"
#include "Skills/IkkiSkillOwnershipSave.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "IkkiSkillOwnership.generated.h"

DECLARE_MULTICAST_DELEGATE(FIkkiOnSkillsOwnedChanged);

/**
 * Compétences achetées par le pilote, gardées sur le PC. Un achat sert dans tous les avions qui peuvent lancer la compétence. Un rang s'achète en crédits (colonne Prix)
 * quand le pilote a atteint son niveau ; les lignes Offert = OUI sont données d'office. Le serveur reçoit les rangs
 * avec l'équipement (UIkkiLoadoutComponent) et lance chaque compétence au rang acheté.
 */
UCLASS()
class PROJECTIKKI_API UIkkiSkillOwnership : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	/** Rang acheté (ou offert) de cette compétence ; 0 = pas achetée. */
	int32 GetOwnedRank(FName SkillId) const;

	/** Les compétences achetées qu'un avion de ces classes peut lancer, et leur rang. */
	void GetOwned(const FString& Classes, TArray<FName>& OutIds, TArray<int32>& OutRanks) const;

	enum class EBuyResult : uint8 { Bought, MaxRank, NotReleased, LevelTooLow, NotEnoughCredits };

	/** Ce qui empêcherait d'acheter le rang suivant (Bought = possible). */
	EBuyResult CanBuyNext(FName SkillId) const;

	/** Achète le rang suivant : retire son prix en crédits. */
	EBuyResult BuyNext(FName SkillId);

	FIkkiOnSkillsOwnedChanged OnChanged;

private:
	void Load();
	void Save() const;
	/** Un autre personnage est choisi : relire sa sauvegarde. */
	void Reload();

	UPROPERTY()
	TObjectPtr<UIkkiSkillOwnershipSave> Saved;
};
