#pragma once

#include "CoreMinimal.h"
#include "Inventory/IkkiItemBag.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "IkkiChest.generated.h"

/**
 * Le coffre de la ville, commun à tous les personnages du joueur. Sa sauvegarde n'est pas dans IkkiCharacterSaves :
 * réinitialiser ou effacer un personnage n'y touche pas. Les échanges avec le sac passent par UIkkiInventory (Move, Transfer).
 */
UCLASS()
class PROJECTIKKI_API UIkkiChest : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static constexpr int32 Columns = 8;
	static constexpr int32 Rows = 6;
	static constexpr int32 Size = Columns * Rows;

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	FIkkiItemBag& GetBag() { return Bag; }
	void Save() const;

private:
	FIkkiItemBag Bag;
};
