#pragma once

#include "CoreMinimal.h"

class UIkkiInventory;
struct FIkkiSlotRef;

/** Cartes trouvées en butin (Data/Objets/Materiaux.csv) : une carte donne à une pièce un préfixe, ou un suffixe, tiré au hasard (UIkkiAffixCatalog). */
namespace IkkiAffixCards
{
	enum class EResult : uint8 { Applied, NoCard, NotAllowed };

	/** L'objet carte de préfixe (ou de suffixe). */
	PROJECTIKKI_API FName GetCardId(bool bPrefix);

	/** Dépense une carte du sac sur l'exemplaire de cette case ; le nouveau préfixe (ou suffixe) remplace l'ancien. */
	PROJECTIKKI_API EResult Use(UIkkiInventory& Inventory, const FIkkiSlotRef& Slot, bool bPrefix);
}
