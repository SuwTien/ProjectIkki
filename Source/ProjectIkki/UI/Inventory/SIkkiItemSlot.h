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
	FName IconName;
	FText ShortName;
};

/**
 * Une case d'inventaire : icône provisoire (carré de couleur et initiales), détails au survol,
 * glisser pour prendre l'objet, déposer pour le poser (ou l'échanger).
 */
class PROJECTIKKI_API SIkkiItemSlot : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiItemSlot) : _ArmorChange(false), _AllowSell(false), _ChestOpen(false) {}
		SLATE_ARGUMENT(UIkkiInventory*, Inventory)
		SLATE_ARGUMENT(FIkkiSlotRef, SlotRef)
		/** Vrai en ville (à pied) : l'armure peut y être changée (jamais en vol). */
		SLATE_ARGUMENT(bool, ArmorChange)
		/** Vrai dans la boutique Vendre : clic droit sur une case du sac vend un exemplaire. */
		SLATE_ARGUMENT(bool, AllowSell)
		/** Vrai dans la fenêtre du coffre commun : double-clic passe l'objet du sac au coffre, ou l'inverse. */
		SLATE_ARGUMENT(bool, ChestOpen)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/** Taille d'une case, en pixels. */
	static constexpr float Size = 64.f;

	/** Icône commune d'une case (SIkkiIcon) : image ou initiales, petit texte en bas facultatif. */
	static TSharedRef<SWidget> MakeIcon(const TAttribute<FSlateColor>& Color, const TAttribute<FText>& Text,
		const TAttribute<FName>& IconName = TAttribute<FName>(), const TAttribute<FText>& BottomText = TAttribute<FText>(), const TAttribute<FText>& TopLeftText = TAttribute<FText>());

	/** Lettres de l'icône : Letters si rempli (« - » = aucune), sinon initiales du nom (« Canon jumelé » -> « CJ »). */
	static FText MakeShortName(const FString& Name, const FString& Letters = FString());

	virtual FReply OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnMouseButtonDoubleClick(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnDragDetected(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnDrop(const FGeometry& MyGeometry, const FDragDropEvent& DragDropEvent) override;

private:
	const FIkkiItemDefinition* GetItem() const;
	FSlateColor GetIconColor() const;
	FText GetShortName() const;
	FText GetBottomText() const;
	FText GetTooltip() const;
	bool FitsAircraft(const FIkkiItemDefinition& Item) const;

	TWeakObjectPtr<UIkkiInventory> Inventory;
	FIkkiSlotRef SlotRef;
	bool bArmorChange = false;
	bool bAllowSell = false;
	bool bChestOpen = false;
};
