#pragma once

#include "CoreMinimal.h"
#include "Input/DragAndDrop.h"
#include "Inventory/IkkiInventory.h"
#include "UI/Kit/IkkiInfoCard.h"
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

/** La souris entre (vrai) ou sort (faux) d'une case. */
DECLARE_DELEGATE_TwoParams(FIkkiOnSlotHovered, const FIkkiSlotRef& /*Slot*/, bool /*bHovered*/);

/**
 * Une case d'inventaire : icône provisoire (carré de couleur et initiales), détails au survol,
 * glisser pour prendre l'objet, déposer pour le poser (ou l'échanger).
 */
class PROJECTIKKI_API SIkkiItemSlot : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiItemSlot) : _AllowSell(false), _ChestOpen(false), _CanEquip(true) {}
		SLATE_ARGUMENT(UIkkiInventory*, Inventory)
		SLATE_ARGUMENT(FIkkiSlotRef, SlotRef)
		/** Vrai dans la boutique Vendre : clic droit sur une case du sac vend un exemplaire. */
		SLATE_ARGUMENT(bool, AllowSell)
		/** Vrai dans la fenêtre du coffre commun : double-clic passe l'objet du sac au coffre, ou l'inverse. */
		SLATE_ARGUMENT(bool, ChestOpen)
		/** Faux en vol : les pièces de l'avion ne se changent qu'en ville ou sur un pad ; ranger le sac reste permis. */
		SLATE_ARGUMENT(bool, CanEquip)
		/** Filtre facultatif : un objet refusé est estompé, mais reste à sa place et utilisable. */
		SLATE_ARGUMENT(TFunction<bool(const FIkkiItemDefinition&)>, IsShown)
		SLATE_EVENT(FIkkiOnSlotHovered, OnHovered)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/** Taille d'une case, en pixels. */
	static constexpr float Size = 64.f;

	/** Icône commune d'une case (SIkkiIcon) : image ou initiales, petit texte en bas facultatif. */
	static TSharedRef<SWidget> MakeIcon(const TAttribute<FSlateColor>& Color, const TAttribute<FText>& Text,
		const TAttribute<FName>& IconName = TAttribute<FName>(), const TAttribute<FText>& BottomText = TAttribute<FText>(), const TAttribute<FText>& TopLeftText = TAttribute<FText>());

	/** Lettres de l'icône : Letters si rempli (« - » = aucune), sinon initiales du nom (« Canon jumelé » -> « CJ »). */
	static FText MakeShortName(const FString& Name, const FString& Letters = FString());

	virtual void OnMouseEnter(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual void OnMouseLeave(const FPointerEvent& MouseEvent) override;
	virtual FReply OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnMouseButtonDoubleClick(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnDragDetected(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnDrop(const FGeometry& MyGeometry, const FDragDropEvent& DragDropEvent) override;

private:
	const FIkkiItemDefinition* GetItem() const;
	FSlateColor GetIconColor() const;
	FText GetShortName() const;
	FText GetBottomText() const;
	/** En haut de l'icône : une étoile par préfixe ou suffixe, puis « +2 » pour deux enchantements. */
	FText GetBonusText() const;
	/** Fiche au survol, avec les gestes possibles dans cette case ; rien si elle est vide. */
	TOptional<FIkkiInfoCard> MakeInfo() const;
	bool FitsAircraft(const FIkkiItemDefinition& Item) const;
	/** Déplace un objet, si l'inventaire l'accepte et si on a le droit de toucher à l'avion ici. */
	void MoveItem(const FIkkiSlotRef& From, const FIkkiSlotRef& To);

	TWeakObjectPtr<UIkkiInventory> Inventory;
	FIkkiSlotRef SlotRef;
	bool bAllowSell = false;
	bool bChestOpen = false;
	bool bCanEquip = true;
	TFunction<bool(const FIkkiItemDefinition&)> IsShown;
	FIkkiOnSlotHovered OnHovered;
};
