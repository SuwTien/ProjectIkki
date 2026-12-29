#pragma once

#include "CoreMinimal.h"
#include "Input/DragAndDrop.h"
#include "UI/Kit/IkkiInfoCard.h"
#include "Widgets/SCompoundWidget.h"

class UGameInstance;
struct FIkkiSkillDefinition;

/** Compétence en cours de glisser-déposer : laquelle, et de quelle case de la barre elle vient (-1 = de la liste). */
class FIkkiSkillDragOp : public FDragDropOperation
{
public:
	DRAG_DROP_OPERATOR_TYPE(FIkkiSkillDragOp, FDragDropOperation)

	static TSharedRef<FIkkiSkillDragOp> New(const FIkkiSkillDefinition& Skill, int32 InFromBarIndex);
	virtual TSharedPtr<SWidget> GetDefaultDecorator() const override;

	FName SkillId;
	int32 FromBarIndex = INDEX_NONE;
	FLinearColor Color;
	FText ShortName;
	FName IconName;
};

/**
 * Une case de compétence : dans la liste de la classe (BarIndex = -1, toujours la même compétence)
 * ou sur la barre de raccourcis (BarIndex 0..9). On glisse de la liste vers la barre, ou d'une case
 * de la barre à une autre ; clic droit sur la barre, ou glisser hors de la barre, pour la retirer.
 */
class PROJECTIKKI_API SIkkiSkillSlot : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiSkillSlot) : _GameInstance(nullptr), _BarIndex(INDEX_NONE) {}
		SLATE_ARGUMENT(UGameInstance*, GameInstance)
		/** Classe de l'avion (lettre). */
		SLATE_ARGUMENT(FString, Classes)
		/** Case de la barre (0..9), ou -1 pour une case de la liste. */
		SLATE_ARGUMENT(int32, BarIndex)
		/** Compétence montrée par une case de la liste. */
		SLATE_ARGUMENT(FName, SkillId)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	virtual FReply OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnDragDetected(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnDrop(const FGeometry& MyGeometry, const FDragDropEvent& DragDropEvent) override;

	/** Touche d'une case de la barre (« 1 »... « 0 »). */
	static FText GetKeyText(int32 BarIndex);

private:
	const FIkkiSkillDefinition* GetSkill() const;
	/** Rang acheté de la compétence montrée (0 = pas achetée). */
	int32 GetOwnedRank() const;
	FSlateColor GetIconColor() const;
	FText GetShortName() const;
	/** Fiche au survol ; rien si la case est vide. */
	TOptional<FIkkiInfoCard> MakeInfo() const;
	FText GetLevelText() const;
	bool IsBarSlot() const { return BarIndex != INDEX_NONE; }

	TWeakObjectPtr<UGameInstance> GameInstance;
	FString Classes;
	int32 BarIndex = INDEX_NONE;
	FName FixedSkillId;
};
