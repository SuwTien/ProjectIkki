#pragma once

#include "CoreMinimal.h"
#include "Inventory/IkkiInventory.h"
#include "Progression/IkkiBonusStats.h"
#include "UI/Inventory/SIkkiItemBrowser.h"
#include "Widgets/SCompoundWidget.h"

class SBorder;
struct FIkkiTownShop;

/**
 * Enchanteur de la ville : l'avion piloté, ses pièces et celles du sac dans un SIkkiItemBrowser ; à droite, les bonus de l'exemplaire
 * choisi ; sous l'image, la stat à améliorer, les chances, le prix et le bouton Enchanter (IkkiEnchanting),
 * puis les cartes de préfixe et de suffixe (IkkiAffixCards).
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
	/** Une carte de préfixe et une de suffixe, avec le nombre qu'on en a. */
	TSharedRef<SWidget> MakeCardButtons(int32 Index);
	void Enchant(int32 Index);
	/** Clic sur une carte : demande d'abord confirmation si elle efface un préfixe ou un suffixe. */
	void AskUseCard(int32 Index, bool bPrefix);
	void UseCard(int32 Index, bool bPrefix);
	void CloseConfirm();
	/** Nom complet de l'exemplaire de cette case. */
	FString DescribePart(const FIkkiSlotRef& Slot) const;
	/** L'exemplaire a changé : refait la liste, le nom, les bonus et le prix ; la même ligne reste choisie. */
	void Refresh(int32 Index);

	TWeakObjectPtr<UIkkiInventory> Inventory;
	TSharedPtr<SIkkiItemBrowser> Browser;
	/** Question par-dessus la page, cachée sinon. */
	TSharedPtr<SBorder> ConfirmBox;
	/** La case de chaque ligne de la liste. */
	TArray<FIkkiSlotRef> Slots;
	EIkkiBonusStat ChosenStat = EIkkiBonusStat::Attack;
	/** Résultat du dernier essai. */
	FString LastResult;
};
