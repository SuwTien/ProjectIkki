#pragma once

#include "CoreMinimal.h"
#include "Data/IkkiItemDefinition.h"
#include "Inventory/IkkiInventory.h"
#include "Widgets/SCompoundWidget.h"

class SIkkiStatBreakdownView;
class UGameInstance;

/**
 * Onglet Mon avion : l'avion piloté au centre, ses quatre pièces autour, le sac en dessous et ses stats à droite.
 * Passer la souris sur une pièce du sac montre ce que les stats deviendraient si on la montait.
 */
class PROJECTIKKI_API SIkkiMyShipPage : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiMyShipPage) : _GameInstance(nullptr), _CanEquip(false) {}
		SLATE_ARGUMENT(UGameInstance*, GameInstance)
		/** Vrai en ville et sur un pad ; en vol on regarde et on range le sac, sans toucher aux pièces de l'avion. */
		SLATE_ARGUMENT(bool, CanEquip)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

private:
	/** Ce que le sac montre ; le reste est estompé, chaque objet reste à sa place. */
	enum class EBagFilter : uint8 { All, Parts, Materials };

	TSharedRef<SWidget> MakePartColumn(EIkkiItemType Top, EIkkiItemType Bottom);
	TSharedRef<SWidget> MakeBagHeader();
	TSharedRef<SWidget> MakeFilterButton(const TCHAR* Label, EBagFilter Value);
	bool PassesFilter(const FIkkiItemDefinition& Item) const;
	FText DescribeBag() const;

	void HandleSlotHovered(const FIkkiSlotRef& Slot, bool bHovered);
	/** Pièce du sac sous la souris, ou nullptr (rien, matériau, vaisseau). */
	const FIkkiItemDefinition* GetHoveredPart() const;
	bool IsHoveredFor(EIkkiItemType Type) const;
	/** Quelques fois par seconde : refait les stats quand un buff démarre ou finit. */
	EActiveTimerReturnType WatchBuffs(double CurrentTime, float DeltaTime);
	/** Recalcule les stats : pièce montée, points placés, vaisseau changé, ou souris sur une pièce. */
	void RefreshStats();

	TWeakObjectPtr<UGameInstance> GameInstance;
	TWeakObjectPtr<UIkkiInventory> Inventory;
	TSharedPtr<SIkkiStatBreakdownView> StatsView;
	TOptional<FIkkiSlotRef> HoveredSlot;
	/** Les buffs comptés dans les stats affichées. */
	TArray<FName> ShownBuffs;
	EBagFilter Filter = EBagFilter::All;
	bool bCanEquip = false;
};
