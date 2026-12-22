#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class SBox;
class UIkkiInventory;

DECLARE_DELEGATE_OneParam(FIkkiOnOpenShop, int32 /*ItemType : index de EIkkiItemType*/);

/**
 * Hangar du hub : classe (donnée par l'armure) et équipements à gauche, boutiques à droite, le centre reste libre
 * pour voir le vaisseau (AIkkiShipPreview, placé dans le décor). Inventaire (I ou bouton) : la fenêtre à cases s'ouvre
 * au centre ; c'est le seul endroit où l'on change d'armure. Compétences (K ou bouton) : la même
 * fenêtre qu'en vol (barre, niveau, points) ; on ne rend ses points qu'ici. Décoller et Retour en bas.
 */
class PROJECTIKKI_API SIkkiHangarPage : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiHangarPage) {}
		SLATE_ARGUMENT(UIkkiInventory*, Inventory)
		SLATE_EVENT(FIkkiOnOpenShop, OnOpenShop)
		SLATE_EVENT(FSimpleDelegate, OnOpenWorkshop)
		SLATE_EVENT(FSimpleDelegate, OnOpenSell)
		SLATE_EVENT(FSimpleDelegate, OnLaunch)
		SLATE_EVENT(FSimpleDelegate, OnBack)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;

private:
	/** Ce qui s'ouvre au centre (un seul à la fois) ; sinon on voit le vaisseau. */
	enum class ECenterPanel : uint8 { None, Inventory, Skills };
	void TogglePanel(ECenterPanel Panel) { OpenPanel = OpenPanel == Panel ? ECenterPanel::None : Panel; }
	void ToggleInventory() { TogglePanel(ECenterPanel::Inventory); }
	void ToggleSkills();
	EVisibility GetPanelVisibility(ECenterPanel Panel) const { return OpenPanel == Panel ? EVisibility::Visible : EVisibility::Collapsed; }
	TSharedRef<SWidget> MakeClassText(UIkkiInventory* Inventory) const;
	TSharedRef<SWidget> MakeEquipmentList(UIkkiInventory* Inventory) const;
	TSharedRef<SWidget> MakeShopList(const FIkkiOnOpenShop& OnOpenShop) const;

	ECenterPanel OpenPanel = ECenterPanel::None;
	TWeakObjectPtr<UIkkiInventory> HangarInventory;
	/** Reçoit la fenêtre des compétences, refaite à chaque ouverture. */
	TSharedPtr<SBox> SkillsBox;
};
