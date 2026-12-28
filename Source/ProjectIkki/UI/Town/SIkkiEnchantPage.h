#pragma once

#include "CoreMinimal.h"
#include "Inventory/IkkiInventory.h"
#include "Progression/IkkiBonusStats.h"
#include "UI/Inventory/SIkkiItemBrowser.h"
#include "Widgets/SCompoundWidget.h"

struct FIkkiTownShop;

/**
 * Enchanteur de la ville : l'avion piloté, ses pièces et celles du sac dans un SIkkiItemBrowser ; à droite, les bonus de l'exemplaire
 * choisi ; sous l'image, la stat à améliorer, les chances, le prix et le bouton Enchanter (IkkiEnchanting).
 */
class PROJECTIKKI_API SIkkiEnchantPage : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiEnchantPage) : _Shop(nullptr), _Inventory(nullptr) {}
		SLATE_ARGUMENT(const FIkkiTownShop*, Shop)
		SLATE_ARGUMENT(UIkkiInventory*, Inventory)
		SLATE_EVENT(FSimpleDelegate, OnClose)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

private:
	/** Relit l'avion et le sac : une ligne par exemplaire qu'on peut enchanter, et sa case dans Slots. */
	TArray<FIkkiBrowserEntry> ReadEntries();
	/** Panneau de droite : ce que l'exemplaire a en plus, stat par stat, et d'où ça vient. */
	FIkkiStatBarSheet MakeStats(int32 Index) const;
	/** Sous l'image : stats au choix, chances, matériaux, prix et bouton. */
	TSharedRef<SWidget> MakeFooter(int32 Index);
	TSharedRef<SWidget> MakeStatButtons(EIkkiItemType Type);
	void Enchant(int32 Index);

	TWeakObjectPtr<UIkkiInventory> Inventory;
	TSharedPtr<SIkkiItemBrowser> Browser;
	/** La case de chaque ligne de la liste. */
	TArray<FIkkiSlotRef> Slots;
	EIkkiBonusStat ChosenStat = EIkkiBonusStat::Attack;
	/** Résultat du dernier essai. */
	FString LastResult;
};
