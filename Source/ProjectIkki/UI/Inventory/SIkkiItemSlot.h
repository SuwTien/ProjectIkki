#pragma once

#include "CoreMinimal.h"
#include "Input/DragAndDrop.h"
#include "Inventory/IkkiInventory.h"
#include "Widgets/SCompoundWidget.h"

/** Objet en cours de glisser-déposer : d'où il vient, et son icône sous la souris. */
class FIkkiItemDragOp : public FDragDropOperation
{
public:
	DRAG_DROP_OPERATOR_TYPE(FIkkiItemDragOp, FDragDropOperation)

	static TSharedRef<FIkkiItemDragOp> New(const FIkkiSlotRef& InSource, const FIkkiItemDefinition& Item);
	virtual TSharedPtr<SWidget> GetDefaultDecorator() const override;

	FIkkiSlotRef Source;
	FLinearColor Color;
	FText ShortName;
};

/**
 * Une case d'inventaire : icône provisoire (carré de couleur et initiales), détails au survol,
 * glisser pour prendre l'objet, déposer pour le poser (ou l'échanger).
 */
class PROJECTIKKI_API SIkkiItemSlot : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiItemSlot) : _AtHangar(false), _AllowSell(false) {}
		SLATE_ARGUMENT(UIkkiInventory*, Inventory)
		SLATE_ARGUMENT(FIkkiSlotRef, SlotRef)
		/** Vrai au hangar : l'armure peut y être changée (jamais en vol). */
		SLATE_ARGUMENT(bool, AtHangar)
		/** Vrai dans la boutique Vendre : clic droit sur une case du sac vend un exemplaire. */
		SLATE_ARGUMENT(bool, AllowSell)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/** Taille d'une case, en pixels. */
	static constexpr float Size = 64.f;

	/** Icône provisoire : carré de couleur avec des initiales (objets et compétences). */
	static TSharedRef<SWidget> MakeIcon(const TAttribute<FSlateColor>& Color, const TAttribute<FText>& Text);

	/** Initiales d'un nom (« Canon jumelé » -> « CJ »). */
	static FText MakeShortName(const FString& Name);

	virtual FReply OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnMouseButtonDoubleClick(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnDragDetected(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnDrop(const FGeometry& MyGeometry, const FDragDropEvent& DragDropEvent) override;

private:
	const FIkkiItemDefinition* GetItem() const;
	FSlateColor GetIconColor() const;
	FText GetShortName() const;
	FText GetCountText() const;
	FText GetTooltip() const;
	bool FitsAircraft(const FIkkiItemDefinition& Item) const;

	TWeakObjectPtr<UIkkiInventory> Inventory;
	FIkkiSlotRef SlotRef;
	bool bAtHangar = false;
	bool bAllowSell = false;
};
